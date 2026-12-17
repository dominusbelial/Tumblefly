// SPDX-License-Identifier: GPL-3.0-or-later
// Share the exact factory meter and pre-quantization buffer.
#define main levels_main
#include "levels.c"
#undef main

#include <assert.h>

static void grid(int tracks, int bars, int bpm) {
    reset();
    s.enabled=(1<<tracks)-1;
    s.seed=5601;
    s.tuning=tuning_builtin(VALLOTTI,415);
    s.bpm=bpm;
    for (int t=0; t<tracks; t++) {
        s.order[0][t]=t;
        for (int i=0; i<bars; i++) s.chain[t][i]=t*STEPS+i;
    }
}

static void cell(int t, int pos, int lane, int key, int patch, int level, int gate, int offset) {
    Step *a=&s.phrase[t*STEPS+pos/STEPS][pos%STEPS][lane];
    assert(a->note==EMPTY);
    *a=make_step(key,patch,level,GATE,gate,offset);
}

static void write_take(const char *name, int seconds, bool save) {
    char path[128];
    if (save) {
        snprintf(path,sizeof path,STUDY_DIR "/%s.tfly",name);
        assert(song_save(&s,path));
        char error[128];
        assert(song_load(&s,path,error,sizeof error));
    }
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int n=seconds*RATE, peak=0;
    assert(n<=MAX_FRAMES);
    for (int i=0; i<n; i+=256) {
        engine_render(&e,out+2*i,n-i>256 ? 256 : n-i);
        int count=0;
        for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) count+=!!e.voice[t][k].stage;
        if (count>peak) peak=count;
    }
    Level l=measure(n,0,n);
    assert(isfinite(l.full) && l.peak<0 && !e.steals && !e.bus.master.reduction);
    static int16_t pcm[2*MAX_FRAMES];
    for (int i=0; i<2*n; i++) pcm[i]=out[i]*32767;
    snprintf(path,sizeof path,STUDY_DIR "/%s.wav",name);
    remove(path);
    assert(sample_save(&(Sample){RATE,2,n,pcm},path));
    printf("%s\t%d\t%.2f\t%.2f\t%.2f\t%llu\t%d\n",name,seconds,l.peak,l.full,l.small,
           (unsigned long long)e.serial,peak);
}
