// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/platform/queue.h"
#include "../tools/bow_texture.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

static Queue q;
static Engine e;
static Song s;
enum { STATIC, SLUR, PRESSURE, RESTART, SLIDE, RELEASES, TEXTURE, BOW_BLOCKS=750 };
static const char *const label[]={"static","slur","pressure","32nds","slide","release","texture"};
static double us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1e6+t.tv_nsec*.001;
}
static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

static void prepare(int id, int voices, int test) {
    if (test==TEXTURE) { bow_texture(&s); return; }
    song_init(&s);
    s.instrument[0]=preset_sound(id);
    s.instrument[1]=s.instrument[0];
    s.instrument[1].orch.value[STROKE]=LEGATO;
    for (int t=0; t<TRACKS; t++) {
        s.order[0][t]=s.chain[t][0]=t;
        if (test==PRESSURE) {
            s.mod[t][DEST]=MOD_BRIGHT;
            s.mod[t][TARGET]=t;
            s.mod[t][AMOUNT]=100;
        }
    }
    for (int j=0; j<voices; j++) {
        int t=j%TRACKS, k=j/TRACKS, key=(id==VIOLONE ? 24 : id==CELLO ? 36 : 55)+t+k*5;
        for (int i=0; i<STEPS; i++) {
            Step *f=&s.phrase[t][i][k];
            if (test==SLUR) *f=make_step(key+i%4,1,80,GATE,7,0);
            else if (test==RESTART) {
                *f=make_step(key,0,80,GATE,3,0);
                s.rule[t][i][k].hits=2;
            } else if (test==RELEASES && !(i%4)) *f=make_step(key,0,80,GATE,20,0);
            else if (!i) *f=make_step(key,0,80,NONE,0,0);
            else if (test==SLIDE) *f=make_step(EMPTY,0,0,PITCH,i&1 ? 8 : 248,0);
        }
    }
}

typedef struct { double mean, p95, max, entry; int peak, late, steals, drops; } Timing;
static Timing run(int texture) {
    float out[512], input[512]={0}, view[4096];
    double dt[BOW_BLOCKS];
    Timing a={0};
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    atomic_store(&q.view.enabled,texture);
    atomic_store(&q.jam.enabled,texture ? JAM_RUNNING : 0);
    atomic_store(&q.jam.drops,0);
    for (int i=0; i<BOW_BLOCKS; i++) {
        if (texture) capture_feed(&q.input,input,256);
        double start=us();
        if (texture) render_block(&q,&e,out,256);
        else engine_render(&e,out,256);
        dt[i]=us()-start;
        a.mean+=dt[i]/BOW_BLOCKS;
        a.late+=dt[i]>256e6/RATE;
        int count=0;
        for (int t=0; t<TRACKS; t++) for (int j=0; j<VOICES; j++) count+=!!e.voice[t][j].stage;
        if (count>a.peak) a.peak=count;
        for (int j=0; j<512; j++) assert(isfinite(out[j]));
        if (texture) {
            if (i%6==5) view_pull(&q.view,view,2048);
            atomic_store(&q.jam.tail,atomic_load(&q.jam.head));
            atomic_store(&q.read,atomic_load(&q.write));
        }
    }
    a.entry=dt[0];
    qsort(dt,BOW_BLOCKS,sizeof(double),compare);
    a.max=dt[BOW_BLOCKS-1];
    a.p95=dt[BOW_BLOCKS*95/100];
    a.steals=e.steals;
    a.drops=atomic_load(&q.jam.drops);
    return a;
}

static void sweep(int id, int voices, int test) {
    double cost[3];

    for (int i=0; i<3; i++) {
        double idle=0;
        if (voices) { prepare(id,0,test); idle=run(0).mean; }
        prepare(id,voices,test);
        Timing a=run(test==TEXTURE);
        assert(a.peak==(voices ? voices : 11));
        cost[i]=voices ? (a.mean-idle)/voices : a.mean;
        printf("%d %s %d %d %.3f %.3f %.3f %.3f %.3f %d %d %d %d\n",
               id,label[test],voices,i,cost[i],a.mean,a.p95,a.max,a.entry,a.peak,a.steals,a.late,a.drops);
    }
    qsort(cost,3,sizeof(double),compare);
    printf("median %d %s %d %.3f\n",id,label[test],voices,cost[1]);
    fflush(stdout);
}
int main(void) {
    puts("id case voices run net_us_per_voice mean_us p95_us max_us entry_us peak steals late drops");
    for (int id=SOLO_VIOLIN; id<PRESETS; id++)
        for (int test=STATIC; test<=(id==SOLO_VIOLIN || id==VIOLIN_SECTION ? RELEASES : STATIC); test++)
            for (int i=0; i<5; i++) sweep(id,i ? 8*i : 1,test);
    sweep(VIOLONE,32,RESTART);
    sweep(EMPTY,0,TEXTURE);
}
