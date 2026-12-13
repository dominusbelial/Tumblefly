// SPDX-License-Identifier: GPL-3.0-or-later
#include "sound.h"
#include <math.h>

void sample_start(const Bank *bank, Voice *v) {
    const int *p=v->patch.param;
    SampleVoice *a=&v->sample;
    int z=sample_zone(p,v->note);
    a->slot=p[zone_slot(z)];
    a->root=p[zone_slot(z)+1];
    const SliceMap *m=&v->patch.slices;
    if (m->count) {
        int k=((v->note-SLICE_C3)%m->count+m->count)%m->count;
        v->position=m->frame[k];
        a->stop=m->frame[k+1];
        return;
    }
    if (!bank || !p[LOOP_ON]) return;
    const Sample *s=&bank->slot[a->slot];
    // Per mille lets one pair of points work on different length recordings.
    a->start=(int64_t)s->frames*p[LOOP_START]/1000;
    a->end=((int64_t)s->frames*p[LOOP_END]+999)/1000;
    a->fade=(a->end-a->start)/4;
    if (a->fade>s->rate/250) a->fade=s->rate/250;
}

static float read_pcm(const Sample *s, int i, int ch, float frac) {
    int a=i*s->channels+ch;
    int b=i+1<s->frames ? a+s->channels : a;
    return (s->pcm[a]+frac*(s->pcm[b]-s->pcm[a]))/32768;
}

int sample_frame(const Bank *bank, Voice *v, float *out) {
    const SampleVoice *a=&v->sample;
    const Sample *s=bank ? &bank->slot[a->slot] : NULL;
    if (!s || v->position>=s->frames || (a->stop && v->position>=a->stop)) { v->stage=IDLE; return 0; }
    int i=(int)v->position;
    float frac=i+1==a->stop ? 0 : v->position-i;
    for (int c=0; c<s->channels; c++) out[c]=read_pcm(s,i,c,frac);
    if (a->end && i>=a->end-a->fade) {
        // Crossfade into the pre-roll, mirroring at frame zero. This keeps
        // the loop period exact even for single-cycle pitched waveforms.
        int j=a->start+i-a->end;
        float f=frac;
        if (j<0) { j=-j-1; f=1-f; }
        float w=1-(a->end-v->position)/a->fade;
        for (int c=0; c<s->channels; c++) out[c]+=w*(read_pcm(s,j,c,f)-out[c]);
    }
    v->position+=v->increment;
    if (a->end && v->position>=a->end)
        v->position=a->start+fmod(v->position-a->end,a->end-a->start);
    return s->channels;
}
