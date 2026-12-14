// SPDX-License-Identifier: GPL-3.0-or-later
#include "master.h"
#include <string.h>

static float clean(float x) {
    return fabsf(x)<1e-20f ? 0 : x;
}

static float peak(const float *x) {
    float l=fabsf(x[0]), r=fabsf(x[1]);
    return l>r ? l : r;
}

// The control interval is shared with modulation and the original sends.
void master_controls(Bus *b, const int *fx) {
    Master *m=&b->master;
    if (memcmp(m->setting,fx,sizeof m->setting)) {
        bool change=m->setting[REVERB]!=fx[REVERB];
        if (b->room_left && (change || (fx[REVERB]==HALL &&
            (m->setting[HALL_SIZE]!=fx[HALL_SIZE] || m->setting[PRE_DELAY]!=fx[PRE_DELAY])))) {
            memcpy(m->previous,m->wet,sizeof m->previous);
            m->smooth=256;
        }
        if (change) {
            // Retire the old tank. Never run both networks during a switch.
            if (fx[REVERB]==HALL) {
                memset(b->room,0,sizeof b->room);
                memset(b->damp,0,sizeof b->damp);
            } else memset(&m->hall,0,sizeof m->hall);
            b->room_left=0;
        }
        if (m->setting[DUCK_KEY]!=fx[DUCK_KEY] || !fx[DUCK_AMOUNT] || !fx[DUCK_MASK]) {
            m->depth=m->target=0;
            m->hold=0;
        }
        // Time controls are milliseconds to within one percent.
        const float k=-4.6051702f*1000/RATE;
        m->attack=fx[DUCK_ATTACK] ? 1-expf(k/fx[DUCK_ATTACK]) : 1;
        m->release=1-expf(k/fx[DUCK_RELEASE]);
        m->eq=fx[EQ_LOW] || fx[EQ_MID] || fx[EQ_HIGH];
        if (!fx[PUMP_ON] || !fx[PUMP_DEPTH] || !fx[PUMP_MASK] ||
            m->setting[PUMP_KEY]!=fx[PUMP_KEY] || m->setting[PUMP_MODE]!=fx[PUMP_MODE]) m->pump=0;
        Compressor *c=&m->comp;
        if (fx[COMP_ON]) {
            c->threshold=exp2f(-fx[COMP_AMOUNT]*0.1660964f);
            c->attack=1-expf(-1000.f/(RATE*fx[COMP_ATTACK]));
            c->release=1-expf(-1000.f/(RATE*fx[COMP_RELEASE]));
            // Auto restores half of the static reduction at full scale.
            float db=fx[COMP_AUTO] ? 0.5f*fx[COMP_AMOUNT]*(1-1.f/(2<<fx[COMP_RATIO])) : fx[COMP_MAKEUP];
            float target=exp2f(db*0.1660964f);
            if (!c->mix) {
                c->makeup=target;
                if (!b->frames) c->mix=1;
            }
            if (target!=c->target) { c->target=target; c->ramp=256; }
        }
        if (m->eq) {
            for (int i=0; i<3; i++) m->band[i]=exp2f(fx[EQ_LOW+i]*0.1660964f);
        } else m->low[0]=m->low[1]=m->high[0]=m->high[1]=0;
        if (!fx[GLUE]) m->compression=0;
        if (!fx[LIMITER]) m->reduction=0;
        memcpy(m->setting,fx,sizeof m->setting);
    }
    m->processing=m->eq || fx[GLUE] || fx[LIMITER] || fx[WARMTH] || fx[COMP_ON] || m->comp.mix;
    Hall *h=&m->hall;
    if (fx[REVERB]!=HALL) return;
    h->pole=0.04f+0.91f*fx[HALL_DAMP]*0.01f;
    h->predelay=fx[PRE_DELAY]*(RATE/1000);
    float decay=0.3f+5.7f*b->param[ROOM_DECAY];
    if (h->size==fx[HALL_SIZE] && h->decay==decay) return;
    h->size=fx[HALL_SIZE];
    h->decay=decay;
    // Each line loses 60 dB over the same elapsed time, independent of size.
    static const int length[]={1429,1669,1987,2273,2609,3019,3469,3989};
    for (int i=0; i<8; i++) {
        h->length[i]=(length[i]*(100+3*h->size)/400)|1;
        h->gain[i]=expf(-6.9077553f*h->length[i]/(RATE*decay));
    }
}

// Two allpasses per input build early density. The feedback mixer is an
// orthonormal 8-point Walsh-Hadamard transform with unequal line losses.
void hall_frame(Bus *b, const float *in, float *out) {
    Hall *h=&b->master.hall;
    int p=h->pre_pos, read=p-h->predelay;
    if (read<0) read+=PRE_RING;
    int w=h->write;
    float feed[2], x[8];
    if (b->room_left) b->room_left--;
    for (int c=0; c<2; c++) {
        h->pre[p][c]=clean(in[c]);
        if (h->pre[p][c]) b->room_left=PRE_RING;
        float a=h->pre[read][c];
        static const int tap[2][2]={{149,211},{379,443}};
        for (int j=0; j<2; j++) {
            float *d=h->diffuser[j][c];
            float y=d[(w-tap[j][c])&511]-0.62f*a;
            d[w&511]=clean(a+0.62f*y);
            if (d[w&511] && b->room_left<512) b->room_left=512;
            a=y;
        }
        feed[c]=a*0.35f;
    }
    h->pre_pos=p+1==PRE_RING ? 0 : p+1;
    h->write=(w+1)&(HALL_RING-1);
    float energy=0;
    for (int i=0; i<8; i++) {
        float y=h->line[i][(w-h->length[i])&(HALL_RING-1)];
        h->damp[i]=clean(y+h->pole*(h->damp[i]-y));
        x[i]=h->damp[i]*h->gain[i];
        energy+=fabsf(x[i]);
    }
    float wet=0.36f*b->param[ROOM_MIX];
    out[0]+=wet*(x[0]-x[2]+x[5]-x[7]);
    out[1]+=wet*(x[1]+x[3]-x[4]-x[6]);
    for (int step=1; step<8; step*=2)
        for (int j=0; j<8; j+=2*step) for (int i=j; i<j+step; i++) {
            float a=x[i], d=x[i+step];
            x[i]=a+d;
            x[i+step]=a-d;
        }
    for (int i=0; i<8; i++)
        h->line[i][w]=clean(0.35355339f*x[i]+(i&2 ? -feed[i&1] : feed[i&1]));
    if ((energy || feed[0] || feed[1]) && b->room_left<HALL_RING) b->room_left=HALL_RING;
}

// Peak hold lets even a one-frame attack drive the full requested ramp.
// Pulse uses the incoming quarter-note clock and never enters the audio.
void duck_block(Engine *e, float key[][2], float *gain, int n) {
    Master *m=&e->bus.master;
    const int *fx=m->setting;
    bool pulse=fx[DUCK_KEY]==PULSE_KEY && e->playing && m->pulse;
    for (int i=0; i<n; i++) {
        float hit=key ? 4*peak(key[i]) : pulse && !i;
        if (hit>1) hit=1;
        if (hit && hit>=m->target) {
            m->target=hit;
            m->hold=fx[DUCK_ATTACK]*(RATE/1000)+1;
        }
        if (m->hold) m->hold--;
        else m->target=hit;
        float speed=m->target>m->depth ? m->attack : m->release;
        m->depth=clean(m->depth+speed*(m->target-m->depth));
        gain[i]=1-fx[DUCK_AMOUNT]*0.01f*m->depth;
    }
}

// Feed-forward gain is (threshold / peak)^(1 - 1/ratio).
// Successive square roots give all three ratios without a per-frame pow.
static float compressor(Compressor *c, const int *fx, float level) {
    float target=0;
    if (level>c->threshold) {
        float x=c->threshold/level;
        float gain=sqrtf(x);
        if (fx[COMP_RATIO]) gain=sqrtf(x*gain);
        if (fx[COMP_RATIO]==2) gain=sqrtf(x*gain);
        target=1-gain;
    }
    float k=target>c->reduction ? c->attack : c->release;
    c->reduction+=k*(target-c->reduction);
    if (c->reduction<1e-12) c->reduction=0;
    if (c->ramp) {
        c->makeup+=(c->target-c->makeup)/c->ramp;
        c->ramp--;
    }
    if (fx[COMP_ON]) {
        if (c->mix<1) c->mix+=1/256.f;
    } else if ((c->mix-=1/256.f)==0) c->reduction=0;
    return 1+c->mix*((1-c->reduction)*c->makeup-1);
}

// Complementary first-order splits near 200 Hz and 3.5 kHz. The three
// bands reconstruct the input at unity gain. Dynamics link the channels.
void output_block(Master *m, float *out, int n) {
    const int *fx=m->setting;
    float glue=fx[GLUE]*0.01f, drive=fx[WARMTH]*0.02f;
    for (int i=0; i<n; i++,out+=2) {
        if (m->eq) for (int c=0; c<2; c++) {
            float x=out[c];
            float lo=m->low[c]=clean(m->low[c]+0.02584f*(x-m->low[c]));
            float hi=m->high[c]=clean(m->high[c]+0.36755f*(x-m->high[c]));
            out[c]=m->band[0]*lo+m->band[1]*(hi-lo)+m->band[2]*(x-hi);
        }
        if (glue) {
            // 2:1 above -12 dBFS, 10 ms attack / 150 ms release, dry blend.
            float x=peak(out);
            float target=x>0.25f ? glue*(1-sqrtf(0.25f/x)) : 0;
            float k=target>m->compression ? 0.002081f : 0.00013888f;
            m->compression=clean(m->compression+k*(target-m->compression));
            for (int c=0; c<2; c++) out[c]*=1-m->compression;
        }
        if (drive) for (int c=0; c<2; c++) {
            float x=out[c];
            out[c]=x/sqrtf(1+drive*x*x);
        }
        if (fx[COMP_ON] || m->comp.mix) {
            float gain=compressor(&m->comp,fx,peak(out));
            out[0]*=gain;
            out[1]*=gain;
        }
        if (fx[LIMITER]) {
            // Instant downward gain, 80 ms recovery. Clamp rounding at the ceiling.
            float x=peak(out);
            float target=x>LIMIT_CEILING ? 1-LIMIT_CEILING/x : 0;
            m->reduction=clean(m->reduction*0.9997396f);
            if (target>m->reduction) m->reduction=target;
            for (int c=0; c<2; c++) {
                float y=out[c]*(1-m->reduction);
                out[c]=fabsf(y)>LIMIT_CEILING ? copysignf(LIMIT_CEILING,y) : y;
            }
        } else for (int c=0; c<2; c++) out[c]=soft_clip(out[c]);
    }
}
