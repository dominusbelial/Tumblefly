// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>
#include <stdlib.h>

// Offline, native-rate PCM. Sparse autocorrelation of attacks on a 5 ms
// envelope. Count matching *pairs*, not signal level, so loud downbeats
// don't outweigh the other beats. Compare both channels without summing.
Tempo tempo_detect(const Sample *s) {
    enum { HZ=200, MIN=40, MAX=300, LIMIT=HZ*60/MIN };
    Tempo none={.cached=true};
    if (!s->pcm || s->rate<1000 || s->frames<s->rate/2) return none;
    int n=((int64_t)s->frames*HZ+s->rate-1)/s->rate;
    float *rise=calloc(n,sizeof *rise);
    if (!rise) return (Tempo){0};
    float peak=0, envelope=0;
    for (int i=0; i<n; i++) {
        int start=(int64_t)i*s->rate/HZ, end=(int64_t)(i+1)*s->rate/HZ;
        if (end>s->frames) end=s->frames;
        float level=0;
        for (int j=start*s->channels; j<end*s->channels; j++) {
            float x=abs(s->pcm[j]);
            if (x>level) level=x;
        }
        if (level>peak) peak=level;
        rise[i]=level>1.4f*envelope ? level-envelope : 0;
        envelope=fmaxf(level,envelope*.94f);
    }
    // Keep distinct peaks, with at least 70 ms between attacks.
    int recent[32], hits=0, last=-100, hist[LIMIT+3]={0};
    for (int i=0; i<n; i++) {
        if (rise[i]<peak*.12f || rise[i]<16 || i-last<14) continue;
        if (i+1<n && rise[i+1]>rise[i]) continue;
        for (int j=hits-1; j>=0 && j>=hits-32; j--) {
            int gap=i-recent[j%32];
            if (gap>LIMIT+2) break;
            hist[gap]++;
        }
        recent[hits++%32]=last=i;
    }
    free(rise);
    if (hits<3) return none;
    // Also consider the next two pulses. For busy, subdivided material
    // favour plausible quarter notes and clips containing whole beats.
    double highest=0, bpm=0, seconds=s->frames/(double)s->rate;
    int score=0;
    for (int i=HZ*60/MAX; i<=LIMIT; i++) {
        int pairs=0, sum=0;
        for (int k=i-2; k<=i+2; k++) {
            pairs+=hist[k];
            sum+=k*hist[k];
        }
        if (pairs<3 || pairs*5<hits) continue;
        double period=(double)sum/pairs, candidate=HZ*60/period;
        if (candidate<MIN-.5 || candidate>MAX+.5) continue;
        double weight=pairs;
        for (int multiple=2; multiple<=3; multiple++) {
            int centre=lround(multiple*period);
            if (centre>LIMIT) break;
            for (int k=centre-2; k<=centre+2; k++) weight+=(double)hist[k]/multiple;
        }
        double beats=seconds*candidate/60;
        int whole=lround(beats);
        if (whole>=3 && fabs(whole-beats)<.25) {
            weight*=1.1;
            if (!(whole&(whole-1))) weight*=1.25;
            candidate=whole*60/seconds;
        }
        if (candidate>200 && 2*pairs<hits) weight*=.65;
        if (weight>highest) { score=pairs; highest=weight; bpm=candidate; }
    }
    if (!score || bpm<MIN-.5 || bpm>MAX+.5) return none;
    return (Tempo){.cached=true,.bpm=lround(bpm),.weak=hits<6 || score*2<hits};
}

Tempo bank_tempo(Bank *b, int slot) {
    Tempo *t=b->tempo+slot;
    if (!t->cached) *t=tempo_detect(&b->slot[slot]);
    return *t;
}

int tempo_choice(Tempo t, int octave) {
    return octave<0 ? (t.bpm+1)/2 : octave>0 ? t.bpm*2 : t.bpm;
}
