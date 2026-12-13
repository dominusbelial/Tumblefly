// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio_io.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

// First PCM16 magnitude at or above -50 dBFS. Detect before software gain.
enum { ACTIVE=104 };

void capture_config(Capture *c, int mode, int db, bool duck) {
    atomic_store(&c->mode,mode);
    atomic_store(&c->input_gain,powf(10,db/20.f));
    atomic_store(&c->duck,duck);
}

float capture_multiplier(const Capture *c) {
    float g=atomic_load(&c->input_gain);
    return g ? g : 1; // Zero-initialized capture uses unity gain.
}

static int detect(bool left, bool right) {
    return left==right ? INPUT_STEREO : left ? INPUT_LEFT : INPUT_RIGHT;
}

int capture_mode(const Capture *c) {
    int mode=atomic_load(&c->mode);
    if (mode==INPUT_AUTO) mode=atomic_load(&c->detected);
    return mode ? mode : INPUT_STEREO;
}

static void take_peaks(const Capture *c, int peak[2]) {
    for (int i=0; i<2*c->frames; i++) {
        int x=abs(c->pcm[i]);
        if (x>peak[i%2]) peak[i%2]=x;
    }
}

// UI only, after CAP_DONE. Compact mono in place before publishing to the bank.
Sample capture_finish(Capture *c) {
    int mode=atomic_load(&c->mode);
    if (mode==INPUT_AUTO) {
        int peak[2]={0};
        take_peaks(c,peak);
        mode=detect(peak[0]>=ACTIVE,peak[1]>=ACTIVE);
    }
    int channels=mode==INPUT_STEREO ? 2 : 1;
    float g=capture_multiplier(c);
    if (channels==1 || g!=1) for (int i=0; i<c->frames*channels; i++) {
        float v=c->pcm[channels==2 ? i : 2*i+(mode==INPUT_RIGHT)]*g;
        c->pcm[i]=(int16_t)(v>32767 ? 32767 : v< -32768 ? -32768 : v);
    }
    return (Sample){RATE,channels,c->frames,c->pcm};
}

bool capture_level(const Capture *c, int *db) {
    int peak[2]={0}, mode=atomic_load(&c->mode);
    take_peaks(c,peak);
    int v=mode==INPUT_RIGHT || (mode!=INPUT_LEFT && peak[1]>peak[0]) ? peak[1] : peak[0];
    if (v<ACTIVE) return false;
    int target=lroundf(-6-20*log10f(v/32767.f));
    *db=target<MIN_DB ? MIN_DB : target>MAX_DB ? MAX_DB : target;
    return true;
}

void capture_arm(Capture *c, int16_t *pcm, int seconds, int threshold, int beats, int bpm) {
    c->pcm=pcm;
    c->frames=0;
    c->limit=RATE*seconds;
    c->threshold=threshold;
    c->wait=(beats*RATE*60+bpm-1)/bpm;
    atomic_store(&c->progress,0);
    atomic_store(&c->remaining,c->wait);
    atomic_store(&c->state,CAP_ARMED);
}

static float bound(float x) { return x>1 ? 1 : x< -1 ? -1 : x; }

void capture_feed(Capture *c, const float *src, int frames) {
    unsigned head=atomic_load(&c->head), tail=atomic_load(&c->tail);
    unsigned state=atomic_load(&c->state), mode=atomic_load(&c->mode);
    float peak[2]={0}, g=capture_multiplier(c);
    for (int i=0; i<frames; i++,src+=2) {
        float l=fabsf(src[0]), r=fabsf(src[1]);
        if (l>peak[0]) peak[0]=l;
        if (r>peak[1]) peak[1]=r;
        if (head-tail<MONITOR_FRAMES) {
            unsigned j=2*(head++%MONITOR_FRAMES);
            c->monitor[j]=src[0]; c->monitor[j+1]=src[1];
        }
        if (state!=CAP_ARMED || c->frames==c->limit) continue;
        if (c->wait) { c->wait--; continue; }
        float level=mode==INPUT_LEFT ? l : mode==INPUT_RIGHT ? r : fmaxf(l,r);
        if (!c->frames && level*g*100<c->threshold) continue;
        for (int k=0; k<2; k++) c->pcm[2*c->frames+k]=(int16_t)(bound(src[k])*32767);
        c->frames++;
    }
    // Hold activity through short gaps so AUTO doesn't switch at every pause.
    for (int k=0; k<2; k++) {
        unsigned value=bound(peak[k])*32768;
        if (value>atomic_load(&c->peak[k])) atomic_store(&c->peak[k],value);
        if (peak[k]*32767>=ACTIVE) c->active[k]=RATE/4;
        else if (c->active[k]>0) c->active[k]-=frames;
    }
    atomic_store(&c->detected,detect(c->active[0]>0,c->active[1]>0));
    atomic_store(&c->head,head);
    if (state==CAP_ARMED || state==CAP_STOP) {
        atomic_store(&c->progress,c->frames);
        atomic_store(&c->remaining,c->wait);
        if (state==CAP_STOP || c->frames==c->limit) atomic_store(&c->state,CAP_DONE);
    }
}

void monitor_mix(Capture *c, float *dst, int frames) {
    // Ramp the song only, after threshold crossing and before adding input.
    bool duck=atomic_load(&c->duck) && atomic_load(&c->state)==CAP_ARMED && atomic_load(&c->progress);
    if (duck || c->duck_frames) for (int i=0; i<frames; i++) {
        if (duck && c->duck_frames<BLOCK) c->duck_frames++;
        if (!duck && c->duck_frames) c->duck_frames--;
        float scale=1-(1-0.25118864f)*c->duck_frames/BLOCK;
        dst[2*i]*=scale;
        dst[2*i+1]*=scale;
    }
    unsigned tail=atomic_load(&c->tail), head=atomic_load(&c->head);
    float gain=atomic_load(&c->gain)*0.01f;
    int mode=capture_mode(c);
    float input=capture_multiplier(c);
    if (!gain) tail=head;
    // Bound latency if the two physical clocks drift apart.
    if (head-tail>2048) tail=head-1024;
    for (int i=0; i<frames && tail!=head; i++,tail++,dst+=2) {
        unsigned j=2*(tail%MONITOR_FRAMES);
        float l=c->monitor[j+(mode==INPUT_RIGHT)], r=c->monitor[j+(mode!=INPUT_LEFT)];
        dst[0]=bound(dst[0]+gain*bound(input*l));
        dst[1]=bound(dst[1]+gain*bound(input*r));
    }
    atomic_store(&c->tail,tail);
}

Sample sample_trim(const Sample *s, int start, int end, bool normalise) {
    if (start<0 || start>=end || end>s->frames) return (Sample){0};
    size_t bytes=sizeof *s->pcm*s->channels*(end-start);
    Sample a={s->rate,s->channels,end-start,malloc(bytes)};
    if (!a.pcm) return (Sample){0};
    memcpy(a.pcm,s->pcm+s->channels*start,bytes);
    if (normalise) {
        int peak=0;
        for (int i=0; i<a.channels*a.frames; i++) if (abs(a.pcm[i])>peak) peak=abs(a.pcm[i]);
        if (peak) for (int i=0; i<a.channels*a.frames; i++) a.pcm[i]=a.pcm[i]*32767/peak;
    }
    return a;
}

// Transients: a fast rise above a decaying envelope, with a 40 ms holdoff.
int sample_cuts(const Sample *s, int start, int end, int n, bool transient, int *cuts) {
    if (n>end-start) n=end-start;
    cuts[0]=start;
    if (transient) {
        float env=0;
        int found=1;
        for (int i=start; i<end && found<n; i++) {
            int v=abs(s->pcm[s->channels*i]), r=s->channels==2 ? abs(s->pcm[2*i+1]) : 0;
            if (r>v) v=r;
            if (v>1000 && v>env*2.5f && i-cuts[found-1]>=RATE/25) cuts[found++]=i;
            env=fmaxf(env*0.999f,v);
        }
        n=found;
    } else for (int i=1; i<n; i++) cuts[i]=start+(end-start)*i/n;
    cuts[n]=end;
    return n;
}
