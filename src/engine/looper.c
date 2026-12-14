// SPDX-License-Identifier: GPL-3.0-or-later
#include "looper.h"
#include <stdlib.h>
#include <string.h>

bool looper_init(Looper *l) {
    *l=(Looper){.view.volume=100,.pool=malloc(4u*LIVE_POOL)};
    if (!l->pool) return false;
    // Fault in the pages before handing the buffer to audio.
    for (int i=0; i<2*LIVE_POOL; i+=1024) ((volatile int16_t *)l->pool)[i]=0;
    return true;
}

void looper_transport(Looper *l, bool play) {
    LoopView *v=&l->view;
    v->state=play && v->layers ? LP_PLAY : LP_STOP;
    if (!v->total) v->bars=v->frames=0;
    v->pos=0;
    l->phase=0;
}

static int frames(uint64_t units, int bpm) { return (units+bpm-1)/bpm; }

static void close_pass(Looper *l) {
    LoopView *v=&l->view;
    if (v->state==LP_REC) {
        l->end=l->bar*v->bars;
        v->frames=frames(l->end,l->bpm);
    }
    LoopLayer *a=v->layer+v->layers;
    a->count=l->written<v->frames ? l->written : v->frames;
    // Layer storage is chronological. Rotate its read origin instead of
    // copying the tail or clearing unused audio on a partial punch.
    a->first=(a->first+v->frames-l->offset%v->frames)%v->frames;
    v->total=++v->layers;
    v->state=LP_PLAY;
    if (l->phase>=l->end) l->phase-=l->end;
    v->pos=l->phase/l->bpm;
}

void looper_command(Looper *l, const Engine *e, int op, int index, int value) {
    LoopView *v=&l->view;
    v->error=LP_OK;
    if (op==LP_CLEAR) {
        *v=(LoopView){.volume=v->volume,.mute=v->mute,.send=v->send};
        l->phase=0;
    } else if (op==LP_HALT) looper_transport(l,false);
    else if (op==LP_VOLUME) v->volume=value;
    else if (op==LP_SILENT) v->mute=!v->mute;
    else if (op==LP_SEND) v->send=value;
    else if (op==LP_CYCLE) {
        if (v->state==LP_ARM || v->state==LP_WAIT) {
            v->state=v->layers ? LP_PLAY : LP_STOP;
        } else if (v->state==LP_REC) {
            if (!l->requested) {
                // Free rounds to nearest, minimum one. If already past
                // that boundary, join playback at the elapsed phase.
                int bars=(l->phase+l->bar/2)/l->bar;
                v->bars=bars ? bars : 1;
                l->requested=v->bars;
                v->frames=frames(l->bar*v->bars,l->bpm);
                if (l->phase>=v->bars*l->bar) close_pass(l);
            }
        } else if (v->state==LP_DUB) {
            if (l->written) close_pass(l);
            else v->state=LP_PLAY;
        } else if (v->state==LP_STOP && v->layers) {
            l->phase=e->tempo_clock%l->end;
            v->state=LP_PLAY;
        } else if (v->layers>=LIVE_LAYERS || (v->layers+1)*v->frames>LIVE_POOL) {
            v->error=LP_FULL;
        } else if (!v->layers && frames(index*bar_units(&e->song),e->bpm)>LIVE_MAX) {
            v->error=LP_LONG;
        } else {
            l->requested=index;
            l->offset=value*(RATE/1000);
            v->state=v->layers ? LP_WAIT : LP_ARM;
        }
    } else if (v->state!=LP_PLAY && v->state!=LP_STOP) v->error=LP_BUSY;
    else if (op==LP_UNDO && v->layers) {
        if (!--v->layers) looper_transport(l,false);
    } else if (op==LP_REDO && v->layers<v->total) {
        if (!v->layers++ && e->playing) {
            l->phase=e->tempo_clock%l->end;
            v->state=LP_PLAY;
        }
    } else if ((unsigned)index<(unsigned)v->layers) {
        LoopLayer *a=v->layer+index;
        if (op==LP_LEVEL) a->level=value;
        if (op==LP_MUTE) a->mute=!a->mute;
        if (op==LP_DELETE) {
            memmove(a,a+1,(v->layers-index-1)*sizeof *a);
            v->total=--v->layers;
            if (!v->layers) looper_transport(l,false);
        }
    }
}

// Same edge as the metronome and resampler. The previous tempo may
// have been faster, so the tick residual can exceed the new BPM.
void looper_downbeat(Engine *e) {
    Looper *l=e->looper;
    LoopView *v=&l->view;
    if (v->state!=LP_ARM && v->state!=LP_WAIT) return;
    unsigned carry=e->clock;
    if (!v->layers) {
        l->bpm=e->bpm;
        l->bar=bar_units(&e->song);
        int max=(uint64_t)LIVE_MAX*l->bpm/l->bar;
        if (!max || l->requested>max) {
            v->error=LP_LONG;
            v->state=LP_STOP;
            return;
        }
        v->bars=l->requested ? l->requested : max;
        v->frames=frames(l->bar*v->bars,l->bpm);
        l->phase=carry;
    }
    v->total=v->layers; // A new take replaces redo history.
    int used=0, slot=0;
    for (int i=0; i<v->layers; i++) used|=1<<v->layer[i].slot;
    while (used&(1<<slot)) slot++;
    v->layer[v->layers]=(LoopLayer){slot,100,l->phase/l->bpm,0,false};
    v->state=v->layers ? LP_DUB : LP_REC;
    l->written=0;
    l->elapsed=carry;
}

static inline void mix_frame(const LoopView *v, const int16_t *pool, int pos, float x[2]) {
    if (v->mute) return;
    for (int j=0; j<v->layers; j++) {
        const LoopLayer *a=v->layer+j;
        if (a->mute) continue;
        int k=pos-a->first;
        if (k<0) k+=v->frames;
        if (k>=a->count) continue;
        const int16_t *p=pool+2*(a->slot*v->frames+k);
        float gain=a->level*.01f;
        x[0]+=gain*p[0];
        x[1]+=gain*p[1];
    }
    x[0]*=v->volume*.01f;
    x[1]*=v->volume*.01f;
}

static inline int16_t pcm(float x) {
    return x>32767 ? 32767 : x< -32768 ? -32768 : (int16_t)x;
}

void looper_mix(Engine *e, float *out, float echo[][2], float verb[][2], int n) {
    Looper *l=e->looper;
    LoopView *v=&l->view;
    if (!e->playing) { looper_transport(l,false); return; }
    if (v->state==LP_STOP) return;
    const float *input=l->input;
    if (input) l->input+=2*n;
    if (v->state==LP_ARM) return;
    for (int i=0; i<n; i++) {
        int pos=l->phase/l->bpm;
        if (v->layers) {
            float x[2]={0};
            mix_frame(v,l->pool,pos,x);
            for (int c=0; c<2; c++) {
                float y=x[c]*(1.f/32768);
                out[2*i+c]+=y;
                echo[i][c]+=y*(v->send*.01f);
                verb[i][c]+=y*(v->send*.01f);
            }
        }
        l->phase+=e->bpm;
        if (v->state==LP_REC || v->state==LP_DUB) {
            LoopLayer *a=v->layer+v->layers;
            l->elapsed+=e->bpm;
            // Write on layer one's grid if the song tempo changes. At
            // most ceil(300/40) source frames per output frame.
            int target=l->elapsed/l->bpm;
            uint64_t duration=l->bar*v->bars;
            if (l->elapsed>=duration) target=v->frames;
            for (int j=0; j<8 && l->written<target && l->written<v->frames; j++) {
                int k=2*(a->slot*v->frames+l->written++);
                for (int c=0; c<2; c++)
                    l->pool[k+c]=input ? pcm(input[2*i+c]*32767) : 0;
            }
            if (l->elapsed>=duration) {
                if (v->state==LP_REC && !l->requested) v->error=LP_LIMIT;
                close_pass(l);
            }
        }
        if (v->layers && l->phase>=l->end) l->phase-=l->end;
    }
    v->pos=l->phase/l->bpm;
}

Sample looper_bounce(const LoopView *v, const int16_t *pool) {
    Sample s={RATE,2,v->frames,malloc(4u*v->frames)};
    if (s.pcm) for (int i=0; i<s.frames; i++) {
        float x[2]={0};
        mix_frame(v,pool,i,x);
        s.pcm[2*i]=pcm(x[0]);
        s.pcm[2*i+1]=pcm(x[1]);
    }
    return s;
}
