// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { BLOCK=256, SPAN=16*12*TICKS, TICK_FRAMES=TICK_UNITS/120,
       FRAMES=SPAN*TICK_FRAMES, EVENTS=1107 };
_Static_assert(TICK_UNITS%120==0 && FRAMES%BLOCK==0,"exact block boundaries");
static Song s;
static Engine e;
static float pcm[BLOCK*2];

static void load(void) {
    char err[128];
    assert(song_load(&s,"app/songs/goldberg-1.tfly",err,sizeof err));
    int bars;
    assert(arrangement_frames(&s,&bars,true)==4*FRAMES && bars==64);
    assert(s.arrangement.length==4 && !s.arrangement.loop && s.enabled==3 && s.fx[LIMITER]);
    for (int i=0; i<4; i++) {
        SongScene *c=&s.arrangement.scene[i];
        assert(s.arrangement.order[i]==i && c->row==i && c->bars==16 && c->sounds);
        assert(c->state.bpm==120 && c->state.rhythm.meter==THREE_FOUR && !c->ramp);
        assert(c->state.tuning.id==WERCKMEISTER && c->state.tuning.hz==415 && !c->state.tuning.reference);
        assert(c->caption[0].bar==1 && c->caption[0].line[1][0]);
    }
}

#ifndef GOLDBERG_BENCH
typedef struct { int key,gate,lane; } Attack;
static Attack score[4][SPAN][2];

static void ledger(void) {
    FILE *f=fopen("build/goldberg.events","r");
    assert(f);
    int scene,tick,hand,lane,key,gate,totals[2]={0};
    while (fscanf(f,"%d%d%d%d%d%d",&scene,&tick,&hand,&lane,&key,&gate)==6) {
        assert((unsigned)scene<4 && (unsigned)tick<SPAN && (unsigned)hand<2);
        assert(key>0 && key<128 && lane==(tick%6!=0) && gate>0 && tick+gate<=SPAN);
        assert(!score[scene][tick][hand].key);
        score[scene][tick][hand]=(Attack){key,gate,lane};
        totals[hand]++;
    }
    assert(feof(f) && !ferror(f) && totals[0]==599 && totals[1]==508);
    fclose(f);
    // A repeats literally. Only the upper B4 of bar 20 changes in B.
    assert(!memcmp(score[0],score[1],sizeof score[0]));
    assert(score[2][240][0].key==71 && score[2][240][0].gate==53);
    for (int k=0; k<SPAN; k++) for (int t=0; t<2; t++) {
        Attack expected=score[2][k][t], actual=score[3][k][t];
        if (!t && k>=240 && k<=249 && k%3==0) {
            int j=(k-240)/3;
            expected=(Attack){72-j%2,j==3 ? 44 : 3,j%2};
        }
        assert(expected.key==actual.key && expected.gate==actual.gate && expected.lane==actual.lane);
    }
}

static void render(int n) {
    while (n>0) {
        engine_render(&e,pcm,n<BLOCK ? n : BLOCK);
        assert(!e.steals && !e.bus.master.reduction);
        n-=BLOCK;
    }
}

// Compare every stereo sample and the two hand outputs at each block end.
static void twice(void) {
    FILE *f=tmpfile();
    assert(f);
    for (int pass=0; pass<2; pass++) {
        engine_init(&e,&s,NULL);
        engine_play(&e,0,0,EMPTY);
        bool audible[2]={false,false};
        for (int frame=0; frame<4*FRAMES+4*RATE; frame+=BLOCK) {
            engine_render(&e,pcm,BLOCK);
            float data[BLOCK*2+4], other[BLOCK*2+4];
            memcpy(data,pcm,sizeof pcm);
            for (int t=0; t<2; t++) {
                memcpy(data+BLOCK*2+2*t,e.stem[t],sizeof e.stem[t]);
                audible[t]|=e.stem[t][0]!=0 || e.stem[t][1]!=0;
            }
            if (!pass) assert(fwrite(data,sizeof data,1,f)==1);
            else assert(fread(other,sizeof other,1,f)==1 && !memcmp(data,other,sizeof data));
        }
        assert(e.finished && audible[0] && audible[1]);
        rewind(f);
    }
    fclose(f);
}

static void verify(int first, int end) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,first);
    int frame=0;
    uint64_t serial=0;
    for (int i=first; i<end; i++) for (int k=0; k<SPAN; k++) {
        if (!score[i][k][0].key && !score[i][k][1].key) continue;
        int at=(i-first)*FRAMES+k*TICK_FRAMES;
        render(at-frame);
        assert(e.serial==serial);
        render(1);
        assert(e.slot==i);
        uint64_t before=serial;
        for (int t=0; t<2; t++) {
            Attack a=score[i][k][t];
            if (!a.key) continue;
            Voice *v=&e.voice[t][a.lane];
            assert(v->stage && v->serial>before && v->note==a.key && v->gate==a.gate);
            assert(v->instrument==t && v->level==100 && v->patch.piece.variant==QUILL);
            serial++;
        }
        assert(e.serial==serial);
        frame=at+1;
    }
    if (first==0 && end==4) {
        render(4*FRAMES-frame+4*RATE);
        assert(e.finished && e.serial==EVENTS);
    }
}
#endif

static double us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return 1e6*t.tv_sec+t.tv_nsec*.001;
}

static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

static void bench(void) {
    enum { N=FRAMES/BLOCK, P95=(95*N-1)/100 };
    static double measured[N], projected[N];
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    puts("scene voices blocks mean p95 max us late(5.33ms) projected mean/p95 us");
    for (int i=0; i<4; i++) {
        int peak=0,late=0;
        double sum=0,forecast=0;
        for (int n=0; n<N; n++) {
            double start=us();
            engine_render(&e,pcm,BLOCK);
            double dt=us()-start;
            assert(!e.steals && !e.bus.master.reduction);
            int active=0;
            for (int t=0; t<2; t++) for (int k=0; k<VOICES; k++) active+=!!e.voice[t][k].stage;
            if (active>peak) peak=active;
            late+=dt>1e6*BLOCK/RATE;
            sum+=measured[n]=dt;
            forecast+=projected[n]=450+73*active;
        }
        qsort(measured,N,sizeof *measured,compare);
        qsort(projected,N,sizeof *projected,compare);
        printf("%c %d %d %.1f %.1f %.1f %d %.1f %.1f\n",'A'+i,peak,N,
               sum/N,measured[P95],measured[N-1],late,forecast/N,projected[P95]);
        assert(forecast/N<1760 && projected[P95]<2550);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    load();
#ifndef GOLDBERG_BENCH
    assert(song_save(&s,"build/goldberg-roundtrip.tfly"));
    ledger();
    for (int i=0; i<4; i++) verify(i,i+1);
    verify(0,4);
    twice();
#endif
    bench();
}
