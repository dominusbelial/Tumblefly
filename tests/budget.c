// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/audio_io.h"
#include <pthread.h>
#include <unistd.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <time.h>

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}

static Jam jam;
static Capture input;

static void *writer(void *arg) {
    (void)arg;
    while (atomic_load(&jam.enabled)) {
        assert(jam_drain(&jam));
        nanosleep(&(struct timespec){.tv_nsec=4000000},NULL);
    }
    assert(jam_end(&jam));
    return NULL;
}

int main(void) {
    Song s;
    Bank bank={0};
    char error[96];
    assert(song_load(&s,"tests/fixtures/prism-drift.tfly",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    for (int pass=0; pass<5; pass++) {
        int tracks=pass==4 ? 3 : pass==3 ? TRACKS : 4;
        // Last pass leaves five expensive generators in the song but switches them off.
        s.enabled=(1<<tracks)-1;
        if (pass) {
            s.bpm=240;
            s.automation.count=0;
            s.bus[ROOM_DECAY]=100;
            s.bus[FEEDBACK]=95;
            for (int i=0; i<tracks; i++) s.send[i][0]=s.send[i][1]=100;
            for (int t=0; t<tracks; t++) {
                int *p=s.source[t].param;
                p[SOURCE_TYPE]=t<tracks/2 ? TUMBLER : BUTTERFLY;
                p[N_SIDES]=8; p[N_BALLS]=12; p[THRESHOLD]=0; p[TIMING]=FREE;
                p[GRAVITY]=2500; p[SPIN]=36;
                p[TWIN]=p[BASS]=1; p[SPEED]=30; p[CHAOS]=40;
                p[DIVISION]=2; p[DENSITY]=100; p[PATCH_ID]=1;
            }
            s.instrument[1].param[RELEASE]=3000;
            for (int i=0; i<MODS; i++) {
                int *m=s.mod[i];
                m[FROM]=i<2 ? i : LFOS+3*tracks+i;
                m[TARGET]=i%tracks; m[DEST]=i; m[AMOUNT]=40;
            }
        }
        Engine e;
        engine_init(&e,&s,&bank);
        engine_play(&e,0,0,EMPTY);
        float out[512];
        int full=0;
        const int seconds=20;
        pthread_t thread;
        float src[512];
        for (int i=0; i<512; i++) src[i]=0.15f*sinf(0.025f*i);
        if (pass>=2) {
            if (pass==2) assert(!chdir("build/record-fixture"));
            assert(jam_begin(&jam));
            atomic_store(&input.gain,80);
            assert(!pthread_create(&thread,NULL,writer,NULL));
        }
        double start=now();
        for (int i=0; i<seconds*RATE/256; i++) {
            if (pass) {
                // Re-arm the brake every other beat so its interpolator stays busy.
                e.bus.live=(Performance){4,CRUSH|THROW|((i%94)<80 ? TAPE_STOP : 0),i%200-100,0,0};
            }
            engine_render(&e,out,256);
            if (pass>=2) {
                capture_feed(&input,src,256);
                monitor_mix(&input,out,256);
                jam_push(&jam,out,256);
            }
            int count=0;
            for (int t=0; t<tracks; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) count++;
            assert(count<=VOICE_BUDGET);
            if (count==(pass==3 ? VOICE_BUDGET : tracks*VOICES)) full++;
            for (int j=0; j<512; j++) assert(isfinite(out[j]) && fabsf(out[j])<=1);
        }
        double elapsed=now()-start;
        if (pass>=2) {
            atomic_store(&jam.enabled,0);
            assert(!pthread_join(thread,NULL));
            assert(!atomic_load(&jam.drops) && jam.frames==RATE*seconds);
            remove(jam.path);
        }
        printf("%s %ds in %.4fs = %.2fx realtime, %d full blocks, %llu notes\n",
               pass==4 ? "3-track worst + REC + monitor (0 drops)" :
               pass==3 ? "8-track worst + REC + monitor (0 drops)" :
               pass==2 ? "worst + REC + monitor (0 drops)" : pass ? "worst" : "demo",seconds,elapsed,seconds/elapsed,full,(unsigned long long)e.serial);
        assert(e.serial && (!pass || full>3000));
    }
    bank_free(&bank);
}
