// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/ui/view.h"
#include <assert.h>
#include <limits.h>
#include <math.h>
#include <stdio.h>

static Analysis a;

static void ring(void) {
    ViewTap tap={0};
    float pcm[2*TAP_FRAMES], dst[2*FFT_N]={0};
    for (int i=0; i<2*TAP_FRAMES; i++) pcm[i]=i;
    view_push(&tap,pcm,256);
    assert(!view_pull(&tap,dst,FFT_N));
    atomic_store(&tap.enabled,1);
    atomic_store(&tap.head,UINT_MAX-63);
    atomic_store(&tap.tail,UINT_MAX-63);
    view_push(&tap,pcm,256);
    assert(view_pull(&tap,dst,FFT_N)==256);
    assert(!memcmp(dst+2*(FFT_N-256),pcm,512*sizeof(float)));
    view_push(&tap,pcm+512,256);
    assert(view_pull(&tap,dst,FFT_N)==256);
    assert(!memcmp(dst+2*(FFT_N-512),pcm,1024*sizeof(float)));
    view_push(&tap,pcm,TAP_FRAMES);
    for (int i=0; i<10000; i++) view_push(&tap,pcm,256);
    assert(view_pull(&tap,dst,FFT_N)==FFT_N);
    assert(!memcmp(dst,pcm+2*(TAP_FRAMES-FFT_N),sizeof dst));
    view_push(&tap,pcm,FFT_N);
    assert(view_pull(&tap,dst,FFT_N)==FFT_N && !memcmp(dst,pcm,sizeof dst));
}

static void tone(float hz, int phase) {
    for (int i=0; i<FFT_N; i++) {
        float x=.5f*sinf(i*hz*6.28318530718f/RATE);
        a.pcm[2*i]=x;
        a.pcm[2*i+1]=x*phase;
    }
    view_analyse(&a,1.f/30);
}

int main(void) {
    ring();
    view_analyse(&a,1.f/30);
    for (int i=0; i<VIEW_BANDS; i++) assert(a.db[i]==-DB_RANGE && !a.level[i] && !a.cap[i]);
    for (int i=0; i<VIEW_BANDS; i++) {
        tone(31.25f*exp2f(i/3.f),1);
        assert(a.db[i]>-10 && a.db[i]<-5);
        int peak=0;
        for (int j=1; j<VIEW_BANDS; j++) if (a.db[j]>a.db[peak]) peak=j;
        // The first few third octaves are narrower than one FFT bin.
        assert(i<6 ? peak<7 : peak==i);
        assert(a.waterfall[(a.row+HISTORY_ROWS-1)%HISTORY_ROWS][8*i]>210);
    }
    // Deterministic pink noise, approximately 1/f power per bin.
    unsigned seed=7;
    float octave[12]={0};
    for (int i=0; i<FFT_N; i++) {
        float sum=0;
        for (int j=0; j<12; j++) {
            if (!(i% (1<<j))) {
                seed=1664525*seed+1013904223;
                octave[j]=((seed>>16)-32768.f)/500000;
            }
            sum+=octave[j];
        }
        a.pcm[2*i]=a.pcm[2*i+1]=sum;
    }
    view_analyse(&a,1.f/30);
    for (int i=0; i<VIEW_BANDS; i++) assert(a.db[i]>-65 && a.db[i]<0);
    assert(a.db[3]>a.db[24]);
    for (int side=0; side<2; side++) {
        tone(937.5f,side ? 1 : -1);
        assert(fabsf(a.db[15]+6.02f)<.02f);
        float (*p)[2]=a.trace[(a.trace_at+TRAILS-1)%TRAILS];
        float peak=0;
        for (int i=0; i<TRACE_LEN; i++) {
            assert(!p[i][1-side]);
            peak=fmaxf(peak,fabsf(p[i][side]));
        }
        assert(peak>.49f);
    }
    float cap=a.cap[15], top=a.level[15];
    memset(a.pcm,0,sizeof a.pcm);
    for (int i=0; i<6; i++) view_analyse(&a,1.f/30);
    assert(a.cap[15]==cap && a.level[15]<top);
    for (int i=0; i<8; i++) view_analyse(&a,1.f/30);
    float step=cap-a.cap[15];
    assert(step>0);
    for (int i=0; i<8; i++) view_analyse(&a,1.f/30);
    assert(cap-a.cap[15]>2*step);
    for (int i=0; i<50; i++) view_analyse(&a,1.f/30);
    assert(!a.cap[15] && !a.level[15]);
    puts("VIEW ring wrap, stall recovery, sweep, pink noise, floor, peak gravity and stereo axes passed");
}
