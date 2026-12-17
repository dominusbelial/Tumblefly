// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>
#include <string.h>

const int amp_min[]={1,30,0,0,0,0,0,0,0}, amp_max[]={100,160,100,100,100,100,100,1,24};
const Amp amp_preset[]={
    {{82,145,25,42,74,32,72,0,15}}, {{72,92,51,58,62,63,57,0,13}},
    {{68,80,44,61,58,70,60,0,13}}, {{14,42,50,54,59,55,43,1,4}},
    {{27,66,47,57,53,68,49,1,9}}, {{61,82,45,60,55,73,62,0,15}},
    {{9,48,50,50,62,53,57,1,1}}, {{46,98,49,51,55,50,53,0,11}},
    {{19,30,57,57,51,61,43,0,4}}
};

enum { BELL_EQ, HIGH_PASS, LOW_PASS, SHELF };
static SectionEQ design(int kind, float hz, float q, float db) {
    float w=6.28318531f*hz/RATE, c=cosf(w), alpha=sinf(w)/ (2*q);
    float a=exp2f(db/12.0412f), d=1+alpha/a;
    if (kind==BELL_EQ)
        return (SectionEQ){(1+alpha*a)/d,-2*c/d,(1-alpha*a)/d,-2*c/d,(1-alpha/a)/d};
    if (kind==SHELF) {
        float x=a+1,y=a-1,z=2*sqrtf(a)*alpha;
        d=x-y*c+z;
        return (SectionEQ){a*(x+y*c+z)/d,-2*a*(y+x*c)/d,a*(x+y*c-z)/d,
                           2*(y-x*c)/d,(x-y*c-z)/d};
    }
    d=1+alpha;
    float sign=kind==LOW_PASS ? 1 : -1, b=(1-sign*c)*.5f/d;
    return (SectionEQ){b,sign*2*b,b,-2*c/d,(1-alpha)/d};
}

// Crossfade complete old and new transfer functions, including their state.
// No time-varying poles. Coalesce fast edits until the previous ramp ends.
static void configure(AmpPath *a, Amp settings) {
    *a=(AmpPath){.settings=settings};
    const uint8_t *p=settings.value;
    if (!p[AMP_DRIVE]) return;
    float v=p[AMP_VOICING]*.01f, drive=p[AMP_DRIVE]*.01f;
    bool open=p[AMP_CAB];
    a->pre=1.4f*exp2f(5*drive);
    a->post=.78f*exp2f(3.6f*drive);
    a->level=.59f*exp2f(-p[AMP_OUTPUT]/6.0206f);
    SectionEQ *f=a->eq;
    f[0]=design(HIGH_PASS,p[AMP_TIGHT],.707f,0);
    f[1]=design(BELL_EQ,110,.81f,.18f*(p[AMP_BASS]-50));
    f[2]=design(BELL_EQ,500+450*v,.72f,.18f*(p[AMP_MID]-50)+(v-.5f)*(v<.5f ? 12 : 10));
    f[3]=design(BELL_EQ,3000,.8f,.18f*(p[AMP_TREBLE]-50));
    f[4]=design(SHELF,4000,.707f,.12f*(p[AMP_PRESENCE]-50));
    f[5]=design(BELL_EQ,100,1.3f,open ? 1 : 4);
    f[6]=design(BELL_EQ,385,1,open ? .8f : -3);
    f[7]=design(BELL_EQ,2850,1.2f,open ? 1 : 3.8f);
    f[8]=design(LOW_PASS,open ? 6800 : 5500,open ? .5412f : .5176f,0);
    f[9]=design(LOW_PASS,open ? 6800 : 5500,open ? 1.3066f : .7071f,0);
    f[10]=open ? (SectionEQ){.b0=1} : design(LOW_PASS,5500,1.9319f,0);
}

static inline float eq(SectionEQ f, float *z, float x) {
    float y=x*f.b0+z[0];
    z[0]=x*f.b1-y*f.a1+z[1];
    z[1]=x*f.b2-y*f.a2;
    return y;
}

static inline float soft(float x) {
    if (x>=3) return 1;
    if (x<=-3) return -1;
    float u=x*x;
    return x*(27+u)/(27+9*u);
}

static inline float valve(const AmpPath *a, AmpChannel *c, float x) {
    float y=soft(a->pre*x+.16f)-soft(.16f);
    y-=c->dc[0];
    c->dc[0]+=.0028f*y;
    return soft(a->post*y-.24f)-soft(-.24f);
}

// Symmetric polyphase half-band FIR. Even phase is a pure delay.
// Total latency of the two FIRs is five 48 kHz samples.
static inline float half(float *z, float x) {
    for (int i=5; i>0; i--) z[i]=z[i-1];
    z[0]=x;
    return .012f*(x+z[5])-.087f*(z[1]+z[4])+.575f*(z[2]+z[3]);
}

static inline float process(AmpPath *a, int ch, float x) {
    if (!a->settings.value[AMP_DRIVE]) return x;
    if (!a->active[ch]) {
        if (!x) return 0;
        a->active[ch]=true;
    }
    AmpChannel *c=a->side+ch;
    x=eq(a->eq[0],c->z[0],x);
    float odd=valve(a,c,half(c->up,x));
    float even=valve(a,c,c->up[2]);
    x=.5f*(half(c->down,odd)+c->even[2]);
    c->even[2]=c->even[1]; c->even[1]=c->even[0]; c->even[0]=even;
    x-=c->dc[1];
    c->dc[1]+=.0026f*x;
    for (int i=1; i<AMP_FILTERS; i++) x=eq(a->eq[i],c->z[i],x);
    return x*a->level;
}

// Compute a centred track once until the first stereo frame, then fork
// the complete filter history. A hard-panned take leaves the other side idle.
static inline void stereo(AmpPath *a, const float *x, float *y) {
    if (!a->stereo && x[0]!=x[1]) {
        a->side[1]=a->side[0];
        a->active[1]=a->active[0];
        a->stereo=true;
    }
    y[0]=process(a,0,x[0]);
    y[1]=a->stereo ? process(a,1,x[1]) : y[0];
}

void amp_block(AmpState *s, Amp settings, float audio[][2], int n) {
    for (int i=0; i<n; i++) {
        float *x=audio[i];
        if (!s->tail) {
            if (!settings.value[AMP_DRIVE]) {
                s->dry=x[0] || x[1];
                continue;
            }
            if (!(x[0] || x[1])) { s->dry=false; continue; }
            configure(s->path,settings);
            s->current=s->fade=0;
            if (s->dry) {
                configure(s->path+1,(Amp){0});
                s->fade=256;
                s->dry=false;
            }
        } else if (!s->fade && memcmp(&s->path[s->current].settings,&settings,sizeof settings)) {
            s->current^=1;
            configure(s->path+s->current,settings);
            s->fade=256;
        }
        if (x[0] || x[1]) s->tail=RATE/5;
        else s->tail--;
        float y[2], old[2];
        stereo(s->path+s->current,x,y);
        if (s->fade) {
            stereo(s->path+(s->current^1),x,old);
            for (int j=0; j<2; j++) y[j]+=(old[j]-y[j])*(s->fade/256.f);
        }
        x[0]=y[0]; x[1]=y[1];
        if (s->fade && !--s->fade && !s->path[s->current].settings.value[AMP_DRIVE]) {
            s->tail=0;
            s->dry=true;
        }
    }
}
