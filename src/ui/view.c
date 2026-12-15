// SPDX-License-Identifier: GPL-3.0-or-later
#include "view.h"
#include <math.h>

typedef struct { float x,y; } Complex;

// One table for the UI thread. Every eighth frequency is the centre of
// a third-octave LED column, from 31.25 Hz through 1 kHz to 16 kHz.
static struct {
    unsigned reverse[FFT_N];
    float hann[FFT_N], bin[FREQS];
    Complex root[FFT_N/2];
} table;

static void prepare(void) {
    for (int i=0; i<FFT_N; i++) {
        unsigned j=0;
        for (int n=1; n<FFT_N; n*=2) j=2*j+!!(i&n);
        table.reverse[i]=j;
        float angle=6.28318530718f*i/FFT_N;
        table.hann[i]=.5f-.5f*cosf(angle);
        if (i<FFT_N/2) table.root[i]=(Complex){cosf(angle),-sinf(angle)};
    }
    for (int i=0; i<FREQS; i++) table.bin[i]=31.25f*FFT_N/RATE*exp2f(i/24.f);
}

// Pack L+iR. Summing the powers of conjugate bin partners cancels the
// cross terms, retaining anti-phase material without a second FFT.
static void spectrum(const float *pcm, float *power) {
    Complex z[FFT_N];
    if (!table.reverse[1]) prepare();
    for (int i=0; i<FFT_N; i++) {
        float w=table.hann[i];
        z[table.reverse[i]]=(Complex){pcm[2*i]*w,pcm[2*i+1]*w};
    }
    for (int half=1; half<FFT_N; half*=2) {
        int stride=FFT_N/(2*half);
        for (int i=0; i<FFT_N; i+=2*half) for (int j=0; j<half; j++) {
            Complex a=z[i+j], b=z[i+j+half], w=table.root[j*stride];
            float x=b.x*w.x-b.y*w.y, y=b.x*w.y+b.y*w.x;
            z[i+j]=(Complex){a.x+x,a.y+y};
            z[i+j+half]=(Complex){a.x-x,a.y-y};
        }
    }
    for (int i=1; i<FFT_N/2; i++) {
        Complex a=z[i], b=z[FFT_N-i];
        power[i]=(a.x*a.x+a.y*a.y+b.x*b.x+b.y*b.y)*(4.f/(FFT_N*FFT_N));
    }
}

// Interpolate below one bin per pixel. Above that, include narrow lines
// anywhere between pixel centres. Calibrated for a full-scale stereo sine.
static float decibels(const float *power, int i, int width) {
    float x=table.bin[i];
    int k=x;
    float p=power[k]+(power[k+1]-power[k])*(x-k);
    int lo=(int)ceilf(i ? (x+table.bin[i-width])*.5f : 1.f);
    int hi=(int)(i==FREQS-1 ? x+.5f : (x+table.bin[i+width])*.5f);
    for (int j=lo; j<=hi; j++) if (power[j]>p) p=power[j];
    return fmaxf(-DB_RANGE,10*log10f(fmaxf(1e-9f,p)));
}

void view_analyse(Analysis *a, float seconds) {
    float power[FFT_N/2];
    spectrum(a->pcm,power);
    float attack=1-expf(-seconds*48), release=1-expf(-seconds*6);
    for (int i=0; i<VIEW_BANDS; i++) {
        a->db[i]=decibels(power,8*i,8);
        float target=fminf(1,1+a->db[i]/DB_RANGE);
        a->level[i]+=(target-a->level[i])*(target>a->level[i] ? attack : release);
        if (a->level[i]<.0001f) a->level[i]=0;
        if (a->hold[i]>0) a->hold[i]-=seconds;
        else {
            a->speed[i]+=seconds*2.2f;
            a->cap[i]-=a->speed[i]*seconds;
        }
        if (a->cap[i]<=a->level[i]) {
            a->cap[i]=a->level[i];
            a->speed[i]=0;
            a->hold[i]=.32f;
        }
    }
    unsigned char *row=a->waterfall[a->row];
    for (int i=0; i<FREQS; i++) row[i]=255*fminf(1,1+decibels(power,i,1)/DB_RANGE);
    a->row=(a->row+1)%HISTORY_ROWS;

    // Start on a rising mid crossing when available, keeping periodic
    // notes steady. Scale both axes together so stereo width is preserved.
    int start=FFT_N-TRACE_LEN;
    for (int i=start; i>start-TRACE_LEN; i--) {
        const float *p=a->pcm+2*i;
        if (p[-2]+p[-1]<=0 && p[0]+p[1]>0) { start=i; break; }
    }
    float (*trace)[2]=a->trace[a->trace_at];
    for (int i=0; i<TRACE_LEN; i++) {
        const float *p=a->pcm+2*(start+i);
        trace[i][0]=.5f*(p[1]-p[0]);
        trace[i][1]=.5f*(p[0]+p[1]);
    }
    a->trace_at=(a->trace_at+1)%TRAILS;
}
