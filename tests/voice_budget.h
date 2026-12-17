// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

static Queue q;
static Engine e;
static Song s;
enum { STATIC, SLUR, PRESSURE, RESTART, SLIDE, RELEASES, LOW_KEYS, KETTLE_ROLL, TREMOLO, TEXTURE, SWEEP_BLOCKS=750 };
static const char *const label[]={"static","slur","pressure","32nds","slide","release","low","roll","tremolo","texture"};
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
    if (test==TEXTURE) { texture_song(&s); return; }
    int root=register_root(id);
    if (test==LOW_KEYS) root=id==GRAND ? 21 : id==TIMPANI ? 32 : 24;
    song_init(&s);
    s.instrument[0]=preset_sound(id);
    s.instrument[1]=s.instrument[0];
    if (test==SLUR) s.instrument[1].orch.value[STROKE]=id<SOPRANINO ? LEGATO : SLURRED;
    for (int t=0; t<TRACKS; t++) {
        s.order[0][t]=s.chain[t][0]=t;
        if (test==PRESSURE) {
            s.mod[t][DEST]=MOD_BRIGHT;
            s.mod[t][TARGET]=t;
            s.mod[t][AMOUNT]=100;
        }
    }
    for (int j=0; j<voices; j++) {
        int t=j%TRACKS, k=j/TRACKS;
        if (test==KETTLE_ROLL) {
            t=j/2%TRACKS;
            k=j/(2*TRACKS)*2+j%2;
        }
        int key=root+t+k*5;
        for (int i=0; i<STEPS; i++) {
            Step *f=&s.phrase[t][i][k];
            if (test==SLUR) *f=make_step(key+i%4,1,80,GATE,7,0);
            else if (test==KETTLE_ROLL || test==TREMOLO) {
                // Alternate hands on adjacent lanes, ringing through the other
                // hand's hits. A single lane instead takes every attack.
                if (test==KETTLE_ROLL && voices>1 && i%2!=k%2) continue;
                *f=make_step(root+t,0,45+6*(i%8),GATE,2,0);
                s.rule[t][i][k]=(StepRule){.hits=3,.ramp=i<8 ? RAMP_UP : RAMP_DOWN};
            } else if (test==LOW_KEYS) {
                *f=make_step(root,0,80,GATE,3,0);
                s.rule[t][i][k].hits=2;
            } else if (test==RESTART) {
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
    double dt[4096];
    int blocks=texture ? texture : SWEEP_BLOCKS;
    assert(blocks<=4096);
    Timing a={0};
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    atomic_store(&q.view.enabled,!!texture);
    atomic_store(&q.jam.enabled,texture ? JAM_RUNNING : 0);
    atomic_store(&q.jam.drops,0);
    for (int i=0; i<blocks; i++) {
        if (texture) capture_feed(&q.input,input,256);
        double start=us();
        if (texture) render_block(&q,&e,out,256);
        else engine_render(&e,out,256);
        dt[i]=us()-start;
        a.mean+=dt[i]/blocks;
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
    qsort(dt,blocks,sizeof(double),compare);
    a.max=dt[blocks-1];
    a.p95=dt[blocks*95/100];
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
        Timing a=run(test==TEXTURE ? texture_blocks : 0);
        assert(a.peak==(voices ? voices : texture_peak));
        cost[i]=voices ? (a.mean-idle)/voices : a.mean;
        printf("%d %s %d %d %.3f %.3f %.3f %.3f %.3f %d %d %d %d\n",
               id,label[test],voices,i,cost[i],a.mean,a.p95,a.max,a.entry,a.peak,a.steals,a.late,a.drops);
    }
    qsort(cost,3,sizeof(double),compare);
    printf("median %d %s %d %.3f\n",id,label[test],voices,cost[1]);
    fflush(stdout);
}
