// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>
#include <string.h>

#define TAU 6.283185307179586
enum { PERIOD=RATE*60/(4*TICKS), MS=RATE/1000 };

static int clamp(int x, int lo, int hi) {
    return x<lo ? lo : x>hi ? hi : x;
}

static void tune(Engine *e, Voice *v) {
    double key=v->note+v->arp+v->pitch/100.0;
    const int *p=v->patch.param;
    if (p[TYPE]==SAMPLE) {
        int rate=e->bank ? e->bank->slot[p[SLOT]].rate : 0;
        v->increment=exp2((key-60)/12)*rate/RATE;
    } else {
        v->increment=440*exp2((key-69)/12)/RATE;
    }
}

void note_on(Engine *e, int track, int note, int instrument, int level) {
    Voice *v=&e->voice[track];
    *v=(Voice){.stage=RISE,.note=note,.instrument=instrument,.level=level,
               .noise=0x12345678u+track};
    v->patch=e->song.instrument[instrument];
    const int *p=v->patch.param;
    // Trapezoidal state-variable filter. Damping stays positive at maximum Q.
    v->g=tanf((float)(TAU/2)*p[CUTOFF]/RATE);
    v->k=2-0.018f*p[RESONANCE];
    v->a=1/(1+v->g*(v->g+v->k));
    tune(e,v);
}

void note_off(Engine *e, int track) {
    Voice *v=&e->voice[track];
    if (v->stage==IDLE || v->stage==TAIL) return;
    v->release_start=v->env;
    v->stage=TAIL;
    v->age=0;
}

void engine_stop(Engine *e) {
    e->playing=false;
    memset(e->voice,0,sizeof e->voice);
}

void engine_init(Engine *e, const Song *song, const Bank *bank) {
    *e=(Engine){.song=*song,.bank=bank,.bpm=song->bpm,.loop_phrase=EMPTY};
}

void engine_play(Engine *e, int row, int track, int loop_phrase) {
    engine_stop(e);
    e->playing=true;
    e->bpm=e->song.bpm;
    e->row=row;
    e->chain_row=0;
    e->step=-1;
    e->tick=TICKS-1;
    e->clock=PERIOD;
    e->loop_phrase=loop_phrase;
    e->track=track;
}

static int phrase_at(const Engine *e, int track, int pos) {
    if (e->loop_phrase!=EMPTY) return track==e->track ? e->loop_phrase : EMPTY;
    int chain=e->song.order[e->row][track];
    return chain==EMPTY ? EMPTY : e->song.chain[chain][pos];
}

// Rows last as long as their longest chain. Preserve interior rests.
static void next_phrase(Engine *e) {
    if (e->loop_phrase!=EMPTY) return;
    e->chain_row++;
    for (int i=e->chain_row; i<ROWS; i++)
        for (int t=0; t<TRACKS; t++)
            if (phrase_at(e,t,i)!=EMPTY) return;
    e->chain_row=0;
    for (int i=e->row+1; i<ROWS; i++)
        for (int t=0; t<TRACKS; t++)
            if (e->song.order[i][t]!=EMPTY) { e->row++; return; }
    e->row=0;
}

static void start_step(Engine *e, int t) {
    Voice *v=&e->voice[t];
    int phrase=phrase_at(e,t,e->chain_row);
    if (phrase==EMPTY && e->step==0) note_off(e,t);
    const int *f=phrase==EMPTY ? empty_step.field : e->song.phrase[phrase][e->step].field;
    if (f[NOTE]==OFF) note_off(e,t);
    else if (f[NOTE]!=EMPTY) note_on(e,t,f[NOTE],f[INSTRUMENT],f[LEVEL]);
    if (v->arp) { v->arp=0; tune(e,v); }
    v->effect=f[FX];
    v->value=f[VALUE];
    if (v->effect==TEMPO) e->bpm=clamp(v->value,40,300);
}

static void tick(Engine *e) {
    if (++e->tick==TICKS) {
        e->tick=0;
        if (++e->step==STEPS) { e->step=0; next_phrase(e); }
        for (int i=0; i<TRACKS; i++) start_step(e,i);
    }
    for (int t=0; t<TRACKS; t++) {
        Voice *v=&e->voice[t];
        if (!v->stage) continue;
        int x=v->value & 255, delta=x>=128 ? x-256 : x;
        if (v->effect==CUT && e->tick==x) { v->stage=IDLE; v->env=0; }
        if (!e->tick) continue;
        switch (v->effect) {
        case ARP:
            v->arp=e->tick%3==1 ? x>>4 : e->tick%3==2 ? x&15 : 0;
            tune(e,v);
            break;
        case PITCH:
            v->pitch=clamp(v->pitch+delta,-4800,4800);
            tune(e,v);
            break;
        case VOLUME: v->level=clamp(v->level+delta,0,100); break;
        case RETRIG:
            if (x && e->tick%x==0) {
                note_on(e,t,v->note,v->instrument,v->level);
                v->effect=RETRIG;
                v->value=x;
            }
            break;
        }
    }
}

static void envelope(Voice *v, const int *p) {
    int attack=p[ATTACK]*MS, decay=p[DECAY]*MS, release=p[RELEASE]*MS;
    float sustain=p[SUSTAIN]*0.01f;
    if (v->stage==RISE) {
        if (++v->age<attack) { v->env=(float)v->age/attack; return; }
        v->age=0;
        v->stage=FALL;
        v->env=1;
        if (attack) return;
    }
    if (v->stage==FALL) {
        if (++v->age<decay) { v->env=1-(1-sustain)*v->age/decay; return; }
        v->env=sustain;
        v->stage=HOLD;
    } else if (v->stage==TAIL) {
        if (++v->age<release) v->env=v->release_start*(1-(float)v->age/release);
        else { v->stage=IDLE; v->env=0; }
    }
}

static float oscillator(Voice *v, const int *p) {
    double x=v->phase;
    v->phase+=v->increment;
    v->phase-=floor(v->phase);
    switch (p[TYPE]) {
    case SINE: return sin(TAU*x);
    case PULSE: return x<p[WIDTH]*0.01 ? 1 : -1;
    case SAW: return 2*x-1;
    case TRIANGLE: return 1-4*fabs(x-0.5);
    case NOISE:
        v->noise^=v->noise<<13;
        v->noise^=v->noise>>17;
        v->noise^=v->noise<<5;
        return (v->noise&65535)/32767.5f-1;
    case FM: return sin(TAU*x+p[INDEX]*0.1*sin(TAU*x*p[RATIO]));
    default: return 0;
    }
}

static void mix(Engine *e, int t, float *out) {
    Voice *v=&e->voice[t];
    if (!v->stage) return;
    const int *p=v->patch.param;
    envelope(v,p);
    float src[2];
    if (p[TYPE]==SAMPLE) {
        const Sample *s=e->bank ? &e->bank->slot[p[SLOT]] : NULL;
        if (!s || v->position>=s->frames) { v->stage=IDLE; return; }
        int i=(int)v->position;
        float frac=v->position-i;
        for (int ch=0; ch<2; ch++) {
            int a=i*s->channels+(s->channels==1 ? 0 : ch);
            int b=i+1<s->frames ? a+s->channels : a;
            src[ch]=(s->pcm[a]+frac*(s->pcm[b]-s->pcm[a]))/32768;
        }
        v->position+=v->increment;
    } else src[0]=src[1]=oscillator(v,p);

    float gain=v->env*v->level*p[GAIN]*e->song.volume[t]*0.00000045f;
    for (int ch=0; ch<2; ch++) {
        float diff=src[ch]-v->low[ch];
        float band=v->a*(v->band[ch]+v->g*diff);
        float low=v->low[ch]+v->g*band;
        v->band[ch]=2*band-v->band[ch];
        v->low[ch]=2*low-v->low[ch];
        int pan=ch ? p[PAN] : -p[PAN];
        out[ch]+=low*gain*(pan<0 ? 1+pan*0.01f : 1);
    }
}

void engine_render(Engine *e, float *out, size_t frames) {
    for (size_t i=0; i<frames; i++,out+=2) {
        if (e->playing) {
            // Keep the fractional tick across callbacks and tempo changes.
            if (e->clock>=PERIOD) { e->clock-=PERIOD; tick(e); }
            e->clock+=e->bpm;
        }
        out[0]=out[1]=0;
        for (int t=0; t<TRACKS; t++) mix(e,t,out);
        for (int c=0; c<2; c++) out[c]=out[c]/(1+fabsf(out[c]));
    }
}
