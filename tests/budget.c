// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}

int main(void) {
    Song s;
    Bank bank={0};
    char error[96];
    assert(song_load(&s,"app/songs/demo.bsong",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    for (int pass=0; pass<2; pass++) {
        if (pass) {
            s.bpm=240;
            s.automation.count=0;
            s.bus[ROOM_DECAY]=100;
            s.bus[FEEDBACK]=95;
            for (int i=0; i<TRACKS; i++) s.send[i][0]=s.send[i][1]=100;
            for (int t=0; t<TRACKS; t++) {
                int *p=s.source[t].param;
                p[SOURCE_TYPE]=t<2 ? TUMBLER : BUTTERFLY;
                p[N_SIDES]=8; p[N_BALLS]=12; p[THRESHOLD]=0; p[TIMING]=FREE;
                p[GRAVITY]=2500; p[SPIN]=36;
                p[TWIN]=p[BASS]=1; p[SPEED]=30; p[CHAOS]=40;
                p[DIVISION]=2; p[DENSITY]=100; p[PATCH_ID]=1;
            }
            s.instrument[1].param[RELEASE]=3000;
            for (int i=0; i<MODS; i++) {
                int *m=s.mod[i];
                m[FROM]=i<2 ? i : LFOS+12+i;
                m[TARGET]=i%TRACKS; m[DEST]=i; m[AMOUNT]=40;
            }
        }
        Engine e;
        engine_init(&e,&s,&bank);
        engine_play(&e,0,0,EMPTY);
        float out[512];
        int full=0;
        const int seconds=20;
        double start=now();
        for (int i=0; i<seconds*RATE/256; i++) {
            if (pass) {
                // Re-arm the brake every other beat so its interpolator stays busy.
                e.bus.live=(Performance){4,CRUSH|THROW|((i%94)<80 ? TAPE_STOP : 0),i%200-100,0,0};
            }
            engine_render(&e,out,256);
            int count=0;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) count++;
            if (count==TRACKS*VOICES) full++;
            for (int j=0; j<512; j++) assert(isfinite(out[j]) && fabsf(out[j])<=1);
        }
        double elapsed=now()-start;
        printf("%s %ds in %.4fs = %.2fx realtime, %d full blocks, %llu notes\n",
               pass ? "worst" : "demo",seconds,elapsed,seconds/elapsed,full,(unsigned long long)e.serial);
        assert(e.serial && (!pass || full>3000));
    }
    bank_free(&bank);
}
