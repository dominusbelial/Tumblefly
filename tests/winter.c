// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { N=15, BLOCK=256, EVENTS=8242 };
static Song s;
static Engine e;
static float pcm[2*BLOCK];
static uint64_t start[N+1], carry[N+1];
static const int bars[N]={16,16,15,16,10,8,20,27,13,12,16,12,19,17,17};
static const int speed[N]={76,76,76,76,40,40,156,156,156,156,156,156,92,156,156};

static uint64_t offset(int i, int tick, int rem) {
    if (!tick) return 0;
    return ((uint64_t)tick*TICK_UNITS+speed[i]-1-rem)/speed[i];
}

static void load(void) {
    char err[128];
    assert(song_load(&s,"app/songs/winter.tfly",err,sizeof err));
    assert(s.arrangement.length==N && !s.arrangement.loop && s.fx[LIMITER]);
    for (int i=0; i<N; i++) {
        SongScene *c=s.arrangement.scene+i;
        assert(s.arrangement.order[i]==i && c->row==i+(i>7) && c->sounds);
        assert(c->bars==bars[i] && c->state.bpm==speed[i] && c->transition==SCENE_CUT);
        assert(c->state.tuning.id==VALLOTTI && c->state.tuning.hz==415 && !c->state.tuning.reference);
        assert(c->caption[0].bar==1 && c->caption[0].line[1][0]);
        int ticks=bars[i]*(i<6 ? 96 : 72);
        uint64_t span=offset(i,ticks,carry[i]);
        start[i+1]=start[i]+span;
        carry[i+1]=carry[i]+span*speed[i]-(uint64_t)ticks*TICK_UNITS;
    }
    int n;
    assert(start[N]==23939360 && arrangement_frames(&s,&n,true)==start[N] && n==234);
}

#ifndef WINTER_BENCH
typedef struct { int scene,tick,track,lane,pitch,slot,level,gate,layer; uint64_t frame; } Event;
static Event events[EVENTS];

static int by_frame(const void *a, const void *b) {
    return (int)((const Event *)a)->frame-(int)((const Event *)b)->frame;
}

static void ledger(void) {
    FILE *f=fopen("build/winter.events","r");
    int totals[10]={0}, links=0;
    assert(f);
    for (int j=0; j<EVENTS; j++) {
        Event *a=events+j;
        assert(fscanf(f,"%d%d%d%d%d%d%d%d%d",&a->scene,&a->tick,&a->track,&a->lane,
                      &a->pitch,&a->slot,&a->level,&a->gate,&a->layer)==9);
        int i=a->scene;
        assert((unsigned)i<N && (unsigned)a->layer<10 && (unsigned)a->lane<VOICES);
        assert(a->track==((int[]){0,1,2,3,4,0,0,5,4,5})[a->layer]);
        assert(a->layer!=8 || (i!=4 && i!=5));
        assert(a->layer!=9 || (i!=6 && i!=7 && i!=9 && i!=10));
        totals[a->layer]++;
        links+=a->slot==7;
        a->frame=start[i]+offset(i,a->tick,carry[i]);
        assert(a->frame<start[i+1]);
    }
    int extra;
    assert(fscanf(f,"%d",&extra)==EOF && !ferror(f));
    fclose(f);
    const int expected[]={2106,1455,1415,887,886,45,110,886,242,210};
    assert(!memcmp(totals,expected,sizeof totals) && links==770);
    qsort(events,EVENTS,sizeof *events,by_frame);
}

static void render(int n) {
    while (n>0) {
        engine_render(&e,pcm,n>BLOCK ? BLOCK : n);
        assert(!e.steals && !e.bus.master.reduction);
        n-=BLOCK;
    }
}

static void check(Event a, uint64_t before) {
    Voice *v=&e.voice[a.track][a.lane];
    assert(e.slot==a.scene && e.bpm==speed[a.scene]);
    assert(v->stage && v->serial>before && v->note==a.pitch && v->gate==a.gate);
    assert(v->instrument==a.slot && v->level==a.level);
    assert(!memcmp(&v->patch.orch,&s.instrument[a.slot].orch,sizeof v->patch.orch));
    if (v->patch.orch.model==ORCH_BOW) assert((v->bow.prior_level!=0)==(a.slot==7));
}

// Render right up to each expected attack. One more sample must dispatch
// exactly that group, including continuations, with gates still at full value.
static void verify(int first, int last, bool cue) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,cue ? 0 : first);
    if (cue) {
        scene_queue(&e,first);
        render(offset(0,96,0));
    }
    uint64_t before=e.serial, frame=0;
    for (int j=0; j<EVENTS;) {
        Event a=events[j];
        if (a.scene<first) { j++; continue; }
        if (a.scene>last || (last==first && a.tick>=(first<6 ? 96 : 72))) break;
        uint64_t at=first==last ? offset(first,a.tick,cue ? offset(0,96,0)*speed[0]-96*TICK_UNITS : 0) : a.frame;
        render(at-frame);
        assert(e.serial==before);
        render(1);
        int k=j;
        do check(events[j++],before); while (j<EVENTS && events[j].frame==a.frame);
        before+=j-k;
        assert(e.serial==before);
        frame=at+1;
    }
    if (last!=first) {
        render(start[N]-frame+4*RATE);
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
    static double actual[12000], projected[12000];
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    uint64_t frame=0;
    puts("scene frame seconds voices blocks mean p95 max us late(5.33ms) projection mean/p95 us");
    for (int i=0; i<N; i++) {
        int n=0,peak=0,late=0;
        double sum=0,forecast=0;
        for (; frame<start[i+1]; frame+=BLOCK) {
            double t0=us();
            engine_render(&e,pcm,BLOCK);
            double dt=us()-t0;
            assert(!e.steals && !e.bus.master.reduction && n<12000);
            int active=0,cost=450;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) {
                    active++;
                    assert(t<6);
                    cost+=((int[]){73,70,70,46,46,60})[t];
                }
            if (active>peak) peak=active;
            late+=dt>1e6*BLOCK/RATE;
            sum+=actual[n]=dt;
            forecast+=projected[n++]=cost;
        }
        qsort(actual,n,sizeof *actual,compare);
        qsort(projected,n,sizeof *projected,compare);
        int p=(95*n-1)/100;
        printf("%c %llu %.3f %d %d %.1f %.1f %.1f %d %.1f %.1f\n",'A'+i,
               (unsigned long long)start[i],(double)start[i]/RATE,peak,n,
               sum/n,actual[p],actual[n-1],late,forecast/n,projected[p]);
        fflush(stdout);
        assert(forecast/n<1760 && projected[p]<2550 && peak<=16);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    load();
#ifndef WINTER_BENCH
    assert(song_save(&s,"build/winter-roundtrip.tfly"));
    ledger();
    for (int i=0; i<N; i++) verify(i,i,false);
    for (int i=4; i<=6; i+=2) verify(i,i,true);
    verify(0,N-1,false);
#endif
    bench();
}
