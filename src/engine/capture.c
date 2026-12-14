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

// After CAP_DONE. Compact mono in place before publishing to the bank.
Sample capture_finish(Capture *c) {
    int mode=atomic_load(&c->mode);
    if (mode==INPUT_AUTO) {
        int peak[2]={0};
        take_peaks(c,peak);
        mode=detect(peak[0]>=ACTIVE,peak[1]>=ACTIVE);
    }
    int channels=mode==INPUT_STEREO ? 2 : 1;
    // Keep every take saveable: a WAV may not exceed WAV_LIMIT (about 43 s stereo, 87 s mono).
    int most=(WAV_LIMIT-44)/(2*channels);
    if (c->frames>most) c->frames=most;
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
    InputStream *stream=c->stream;
    if (stream) {
        unsigned write=atomic_load(&stream->head);
        if (write-atomic_load(&stream->tail)+(unsigned)frames>STREAM_FRAMES)
            atomic_store(&stream->overflow,1);
        else {
            for (int i=0; i<frames; i++) for (int k=0; k<2; k++)
                stream->pcm[2*((write+i)%STREAM_FRAMES)+k]=(int16_t)(bound(src[2*i+k])*32767);
            atomic_store(&stream->head,write+frames);
        }
    }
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

// Consume the same SPSC monitor stream whether or not input is audible.
// In looper mode, pull once before rendering and reuse for monitoring.
void capture_pull(Capture *c, float *dst, int frames) {
    unsigned tail=atomic_load(&c->tail), head=atomic_load(&c->head);
    if (head-tail>2048) tail=head-1024;
    int mode=capture_mode(c);
    float input=capture_multiplier(c);
    for (int i=0; i<frames; i++,dst+=2) {
        if (tail==head) { dst[0]=dst[1]=0; continue; }
        unsigned j=2*(tail++%MONITOR_FRAMES);
        dst[0]=bound(input*c->monitor[j+(mode==INPUT_RIGHT)]);
        dst[1]=bound(input*c->monitor[j+(mode!=INPUT_LEFT)]);
    }
    atomic_store(&c->tail,tail);
}

static void duck_mix(Capture *c, float *dst, int frames) {
    // Ramp the song only, after threshold crossing and before adding input.
    bool duck=atomic_load(&c->duck) && atomic_load(&c->state)==CAP_ARMED && atomic_load(&c->progress);
    if (duck || c->duck_frames) for (int i=0; i<frames; i++) {
        if (duck && c->duck_frames<BLOCK) c->duck_frames++;
        if (!duck && c->duck_frames) c->duck_frames--;
        float scale=1-(1-0.25118864f)*c->duck_frames/BLOCK;
        dst[2*i]*=scale;
        dst[2*i+1]*=scale;
    }
}

void monitor_pulled(Capture *c, const float *src, float *dst, int frames) {
    duck_mix(c,dst,frames);
    float gain=atomic_load(&c->gain)*.01f;
    if (gain) for (int i=0; i<2*frames; i++) dst[i]=bound(dst[i]+gain*src[i]);
}

void monitor_mix(Capture *c, float *dst, int frames) {
    duck_mix(c,dst,frames);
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

// Offline, on immutable source PCM. Preserve stereo pairs and scale both
// channels together. Round only once, after applying gain and linear fades.
Sample sample_process(const Sample *s, SampleEdit e, atomic_int *progress) {
    if (!s->pcm || e.start<0 || e.start>=e.end || e.end>s->frames) return (Sample){0};
    int len=e.end-e.start, ch=s->channels, peak=0;
    Sample a={s->rate,ch,len,malloc(sizeof *s->pcm*ch*len)};
    if (!a.pcm) return (Sample){0};
    if (e.normalise) for (int i=e.start*ch; i<e.end*ch; i++) {
        int v=abs(s->pcm[i]);
        if (v>peak) peak=v;
    }
    double gain=pow(10,e.db/20.);
    if (e.fade_in>len) e.fade_in=len;
    if (e.fade_out>len) e.fade_out=len;
    for (int i=0; i<len; i++) {
        if (progress && !(i%16384)) atomic_store(progress,10+60*i/len);
        int j=e.reverse ? e.end-1-i : e.start+i;
        double g=gain;
        if (i<e.fade_in) g*=e.fade_in==1 ? 0 : (double)i/(e.fade_in-1);
        if (len-i<=e.fade_out) g*=e.fade_out==1 ? 0 : (double)(len-i-1)/(e.fade_out-1);
        for (int k=0; k<ch; k++) {
            int x=s->pcm[ch*j+k];
            double v=g*(peak ? x*32767/peak : x);
            a.pcm[ch*i+k]=v>32767 ? 32767 : v< -32768 ? -32768 : (int)v;
        }
    }
    return a;
}

Sample sample_trim(const Sample *s, int start, int end, bool normalise) {
    return sample_process(s,(SampleEdit){.start=start,.end=end,.normalise=normalise},NULL);
}

void sample_wave(const Sample *s, int start, int end, uint8_t *wave, int width) {
    for (int x=0; x<width; x++) {
        int lo=start+(int64_t)(end-start)*x/width;
        int hi=start+(int64_t)(end-start)*(x+1)/width;
        int peak=0;
        if (hi==lo) hi++;
        for (int i=lo*s->channels; i<hi*s->channels; i++) {
            int v=abs(s->pcm[i]);
            if (v>peak) peak=v;
        }
        wave[x]=peak*255/32768;
    }
}

static int magnitude(const Sample *s, int frame) {
    int l=abs(s->pcm[frame*s->channels]), r=s->channels==2 ? abs(s->pcm[2*frame+1]) : 0;
    return l>r ? l : r;
}

// Compare with the envelope 2 ms earlier so an attack starting near a zero
// crossing has time to rise. Use the file's native clock for both windows.
int sample_detect(const Sample *s, int start, int end, int n, int sensitivity, int *cuts) {
    if (start<0 || start>=end || end>s->frames || n<1) return 0;
    if (n>end-start) n=end-start;
    cuts[0]=start;
    if (sensitivity) {
        float env=0, decay=powf(.999f,(float)RATE/s->rate);
        int found=1, floor=2000-20*sensitivity, delay=(s->rate+499)/500;
        for (int i=start+delay; i<end && found<n; i++) {
            env=fmaxf(env*decay,magnitude(s,i-delay));
            if (i-cuts[found-1]<(s->rate+24)/25) continue;
            int v=magnitude(s,i);
            if (v>floor && v>env*(3.8f-.026f*sensitivity)) cuts[found++]=i;
        }
        n=found;
    } else for (int i=1; i<n; i++) cuts[i]=start+(end-start)*i/n;
    cuts[n]=end;
    return n;
}

int sample_cuts(const Sample *s, int start, int end, int n, bool transient, int *cuts) {
    return sample_detect(s,start,end,n,transient ? 50 : 0,cuts);
}

void sample_trim_silence(Sample *s) {
    // Loudness in 10 ms windows: a window counts as sound when it is within 30 dB of the loudest
    // window (and above -55 dBFS), so steady mic noise before and after the sound is dropped.
    if (!s->pcm || s->frames<1 || s->rate<100) return;
    const int ch=s->channels, w=s->rate/100, n=(s->frames+w-1)/w;
    double loudest=0;
    for (int k=0; k<n; k++) {
        double sum=0;
        int end=(k+1)*w<s->frames ? (k+1)*w : s->frames;
        for (int i=k*w; i<end; i++) for (int c=0; c<ch; c++) sum+=(double)s->pcm[i*ch+c]*s->pcm[i*ch+c];
        double rms=sqrt(sum/((end-k*w)*ch));
        if (rms>loudest) loudest=rms;
    }
    double floor=loudest*0.0316; // -30 dB
    if (floor<58) floor=58;      // about -55 dBFS
    if (loudest<=floor) return;
    int first=-1, last=-1;
    for (int k=0; k<n; k++) {
        double sum=0;
        int end=(k+1)*w<s->frames ? (k+1)*w : s->frames;
        for (int i=k*w; i<end; i++) for (int c=0; c<ch; c++) sum+=(double)s->pcm[i*ch+c]*s->pcm[i*ch+c];
        if (sqrt(sum/((end-k*w)*ch))>=floor) { if (first<0) first=k*w; last=end-1; }
    }
    if (first<0) return;
    int from=first-s->rate/100, to=last+s->rate/10;
    if (from<0) from=0;
    if (to>s->frames-1) to=s->frames-1;
    if (from==0 && to==s->frames-1) return;
    memmove(s->pcm,s->pcm+(size_t)from*ch,(size_t)(to-from+1)*ch*sizeof *s->pcm);
    s->frames=to-from+1;
}
