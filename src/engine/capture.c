// SPDX-License-Identifier: GPL-3.0-or-later
#include "audio_io.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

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
    unsigned state=atomic_load(&c->state);
    float peak=0;
    for (int i=0; i<frames; i++,src+=2) {
        float level=fmaxf(fabsf(src[0]),fabsf(src[1]));
        if (level>peak) peak=level;
        if (head-tail<MONITOR_FRAMES) {
            unsigned j=2*(head++%MONITOR_FRAMES);
            c->monitor[j]=src[0]; c->monitor[j+1]=src[1];
        }
        if (state!=CAP_ARMED || c->frames==c->limit) continue;
        if (c->wait) { c->wait--; continue; }
        if (!c->frames && level*100<c->threshold) continue;
        for (int k=0; k<2; k++) c->pcm[2*c->frames+k]=(int16_t)(bound(src[k])*32767);
        c->frames++;
    }
    atomic_store(&c->head,head);
    unsigned value=bound(peak)*1000;
    if (value>atomic_load(&c->peak)) atomic_store(&c->peak,value);
    if (state==CAP_ARMED || state==CAP_STOP) {
        atomic_store(&c->progress,c->frames);
        atomic_store(&c->remaining,c->wait);
        if (state==CAP_STOP || c->frames==c->limit) atomic_store(&c->state,CAP_DONE);
    }
}

void monitor_mix(Capture *c, float *dst, int frames) {
    unsigned tail=atomic_load(&c->tail), head=atomic_load(&c->head);
    float gain=atomic_load(&c->gain)*0.01f;
    if (!gain) tail=head;
    // Bound latency if the two physical clocks drift apart.
    if (head-tail>2048) tail=head-1024;
    for (int i=0; i<frames && tail!=head; i++,tail++,dst+=2) {
        unsigned j=2*(tail%MONITOR_FRAMES);
        for (int k=0; k<2; k++) dst[k]=bound(dst[k]+gain*c->monitor[j+k]);
    }
    atomic_store(&c->tail,tail);
}

Sample sample_trim(const Sample *s, int start, int end, bool normalise) {
    if (start<0 || start>=end || end>s->frames) return (Sample){0};
    Sample a={s->rate,2,end-start,malloc(4u*(end-start))};
    if (!a.pcm) return (Sample){0};
    memcpy(a.pcm,s->pcm+2*start,4u*a.frames);
    if (normalise) {
        int peak=0;
        for (int i=0; i<2*a.frames; i++) if (abs(a.pcm[i])>peak) peak=abs(a.pcm[i]);
        if (peak) for (int i=0; i<2*a.frames; i++) a.pcm[i]=a.pcm[i]*32767/peak;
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
            int v=abs(s->pcm[2*i]), r=abs(s->pcm[2*i+1]);
            if (r>v) v=r;
            if (v>1000 && v>env*2.5f && i-cuts[found-1]>=RATE/25) cuts[found++]=i;
            env=fmaxf(env*0.999f,v);
        }
        n=found;
    } else for (int i=1; i<n; i++) cuts[i]=start+(end-start)*i/n;
    cuts[n]=end;
    return n;
}
