// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { BLOCK=256, SCENES_PLAYED=4, STEPS_PLAYED=192, FRAMES=1280000, EVENTS=764 };
static Engine e;
static Song s;
static float out[BLOCK*2];

#ifndef COURANTE_BENCH
typedef struct { int key,level,gate; } Hit;
static Hit hit[SCENES_PLAYED][STEPS_PLAYED][2][VOICES];

static void ledger(void) {
    FILE *f=fopen("build/courante.events","r");
    assert(f);
    int count[4][2]={0};
    for (int i=0; i<EVENTS; i++) {
        int scene,step,t,k;
        Hit a;
        assert(fscanf(f,"%d%d%d%d%d%d%d",&scene,&step,&t,&k,&a.key,&a.level,&a.gate)==7);
        assert((unsigned)scene<4 && (unsigned)step<192 && (unsigned)t<2 && (unsigned)k<VOICES);
        assert(!hit[scene][step][t][k].key);
        if (t) assert(a.key==34 || a.key==36 || a.key==38 || a.key==40 || a.key==41);
        else assert(a.key>=48 && a.key<=91);
        hit[scene][step][t][k]=a;
        count[scene][t]++;
    }
    int extra;
    assert(fscanf(f,"%d",&extra)==EOF && !ferror(f));
    fclose(f);
    for (int i=0; i<4; i++) {
        assert(count[i][0]==(i<2 ? 186 : 184) && count[i][1]==(i<2 ? 5 : 7));
        assert(hit[i][0][0][0].key==(i<2 ? 74 : 76));
        assert(hit[i][189][0][0].key==(i<2 ? 69 : 50));
        // Both Cs in bar 16 are sharp. Bar 19 opens on B natural,
        // and the editorial low Bb waits for bar 30.
        if (i<2) assert(hit[i][183][0][0].key==61 && hit[i][186][0][0].key==61);
        else {
            assert(hit[i][25][0][1].key==71 && hit[i][33][0][0].key==71);
            assert(hit[i][157][1][0].key==34);
        }
        if (!(i%2)) continue;
        for (int j=0; j<192; j++) for (int t=0; t<2; t++) for (int k=0; k<VOICES; k++) {
            Hit a=hit[i][j][t][k], b=hit[i-1][j][t][k];
            assert(a.key==b.key && a.gate==b.gate);
        }
    }
}

static void render(int n) {
    while (n>0) {
        engine_render(&e,out,n>BLOCK ? BLOCK : n);
        assert(!e.steals && !e.bus.master.reduction);
        n-=BLOCK;
    }
}

// Check the exact attack group on the first sample of every sixteenth.
// Sixteenths last 6666 2/3 samples. Each scene lands on a whole sample.
static void verify(int first) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,first);
    int frame=0, count=0;
    for (int i=first; i<4; i++) for (int j=0; j<192; j++) {
        int at=(i-first)*FRAMES+(j*20000+2)/3;
        render(at-frame);
        assert(e.serial==(unsigned)count);
        render(1);
        frame=at+1;
        int before=count;
        for (int t=0; t<2; t++) for (int k=0; k<VOICES; k++) {
            Hit a=hit[i][j][t][k];
            if (!a.key) continue;
            Voice *v=&e.voice[t][k];
            assert(e.slot==i && v->stage && v->serial>(unsigned)before && v->note==a.key);
            assert(v->gate==a.gate && v->level==a.level && v->instrument==t);
            assert(preset_id(&v->patch)==ALTO_GUITAR && !v->keyboard.second);
            count++;
        }
        assert(e.serial==(unsigned)count);
        if (first && j==11) return;
    }
    render(4*FRAMES+4*RATE-frame);
    assert(e.finished && e.serial==EVENTS);
}
#endif

static double us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return 1e6*t.tv_sec+t.tv_nsec*.001;
}
static int compare(const void *x, const void *y) {
    double a=*(const double *)x,b=*(const double *)y;
    return (a>b)-(a<b);
}

static void bench(void) {
    enum { N=FRAMES/BLOCK };
    static double actual[N], projected[N];
#ifndef COURANTE_BENCH
    static Engine repeat;
    engine_init(&repeat,&s,NULL);
    engine_play(&repeat,0,0,EMPTY);
#endif
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    puts("Scene voices mean p95 max us late(5.33ms) A53 mean/p95 us");
    for (int i=0; i<4; i++) {
        double sum=0, forecast=0;
        int peak=0, late=0;
        for (int j=0; j<N; j++) {
            double t0=us();
            engine_render(&e,out,BLOCK);
            actual[j]=us()-t0;
            sum+=actual[j];
            late+=actual[j]>1e6*BLOCK/RATE;
            int active=0;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                active+=!!e.voice[t][k].stage;
            if (active>peak) peak=active;
            forecast+=projected[j]=450+60*active;
            assert(!e.steals && !e.bus.master.reduction);
#ifndef COURANTE_BENCH
            float other[BLOCK*2];
            engine_render(&repeat,other,19);
            engine_render(&repeat,other+38,BLOCK-19);
            assert(!memcmp(out,other,sizeof out) && !memcmp(e.stem,repeat.stem,sizeof e.stem));
#endif
        }
        qsort(actual,N,sizeof *actual,compare);
        qsort(projected,N,sizeof *projected,compare);
        int p=(95*N-1)/100;
        printf("%c %d %.1f %.1f %.1f %d %.1f %.1f\n",'A'+i,peak,sum/N,actual[p],
               actual[N-1],late,forecast/N,projected[p]);
        assert(peak<=8 && forecast/N<1760 && projected[p]<2550);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    char error[128];
    int bars;
    assert(song_load(&s,"app/songs/courante.tfly",error,sizeof error));
    assert(s.arrangement.length==4 && !s.arrangement.loop && s.fx[LIMITER]);
    assert(arrangement_frames(&s,&bars,true)==4*FRAMES && bars==64);
    for (int i=0; i<4; i++) {
        SongScene *c=s.arrangement.scene+i;
        assert(s.arrangement.order[i]==i && c->row==i && c->sounds && c->bars==16);
        assert(c->state.bpm==108 && c->state.tuning.id==TET && c->state.tuning.hz==440);
        assert(c->caption[0].bar==1 && c->caption[2].line[1][0]);
    }
#ifndef COURANTE_BENCH
    assert(song_save(&s,"build/courante-roundtrip.tfly"));
    ledger();
    for (int i=0; i<4; i++) verify(i);
#endif
    bench();
}
