// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { N=14, BLOCK=256, EVENTS=4678, BPM=168, BAR=72 };
static Song s;
static Engine e;
static float pcm[2*BLOCK];
static uint64_t start[N+1], carry[N+1];
static const int bars[N]={16,22,17,13,15,19,11,15,17,16,9,13,6,17};

static uint64_t offset(int tick, int rem) {
    if (!tick) return 0;
    return ((uint64_t)tick*TICK_UNITS+BPM-1-rem)/BPM;
}

static void load(void) {
    char err[128];
    assert(song_load(&s,"app/songs/horn-rondo.tfly",err,sizeof err));
    assert(s.arrangement.length==N && !s.arrangement.loop && s.fx[LIMITER]);
    assert(s.enabled==127 && s.instrument[0].orch.model==ORCH_LIP);
    assert(s.instrument[0].param[PAN]==0 && s.instrument[7].orch.value[WIND_COLOR]==6);
    assert(s.instrument[7].orch.value[WIND_EDGE]==100);
    assert(s.instrument[1].orch.model==ORCH_REED && s.instrument[1].orch.value[WIND_LINK]==TONGUED);
    for (int i=0; i<N; i++) {
        SongScene *c=s.arrangement.scene+i;
        assert(s.arrangement.order[i]==i && c->row==i+(i>1) && c->sounds);
        assert(c->state.rhythm.meter==SIX_EIGHT);
        assert(c->bars==bars[i] && c->state.bpm==BPM && c->transition==SCENE_CUT);
        assert(c->state.tuning.id==YOUNG && c->state.tuning.hz==430 && !c->state.tuning.reference);
        assert(c->caption[0].bar==1 && c->caption[0].line[1][0]);
        int ticks=bars[i]*BAR;
        uint64_t span=offset(ticks,carry[i]);
        start[i+1]=start[i]+span;
        carry[i+1]=carry[i]+span*BPM-(uint64_t)ticks*TICK_UNITS;
    }
    int n;
    assert(start[N]==10594286 && arrangement_frames(&s,&n,true)==start[N] && n==206);
}

#ifndef RONDO_BENCH
typedef struct { int scene,tick,track,lane,pitch,slot,level,gate,layer; uint64_t frame; } Event;
static Event events[EVENTS];

static int by_frame(const void *a, const void *b) {
    return (int)((const Event *)a)->frame-(int)((const Event *)b)->frame;
}

static void ledger(void) {
    FILE *f=fopen("build/horn-rondo.events","r");
    int totals[10]={0}, links=0, stops=0;
    assert(f);
    for (int j=0; j<EVENTS; j++) {
        Event *a=events+j;
        assert(fscanf(f,"%d%d%d%d%d%d%d%d%d",&a->scene,&a->tick,&a->track,&a->lane,
                      &a->pitch,&a->slot,&a->level,&a->gate,&a->layer)==9);
        int i=a->scene;
        assert((unsigned)i<N && (unsigned)a->layer<10 && (unsigned)a->lane<VOICES);
        assert(a->track==((int[]){0,1,1,2,2,3,4,5,6,6})[a->layer]);
        if (a->track==1 || a->track==2) assert(a->lane==(a->layer-1)%2);
        if (a->layer==9) {
            assert(j);
            Event *bass=a-1;
            assert(bass->layer==8 && bass->pitch==a->pitch+12);
            assert(a->tick==bass->tick && a->gate==bass->gate && a->lane==1 && a->slot==8);
        }
        if (!a->track) {
            bool covered=false;
            switch (a->pitch) {
                case 60: case 62: case 64: case 66: case 68: case 69: case 71: case 72:
                    covered=true;
            }
            assert((a->slot==7)==covered);
            stops+=covered;
        }
        totals[a->layer]++;
        links+=a->slot==9;
        a->frame=start[i]+offset(a->tick,carry[i]);
        assert(a->frame<start[i+1]);
    }
    int extra;
    assert(fscanf(f,"%d",&extra)==EOF && !ferror(f));
    fclose(f);
    const int expected[]={655,159,158,181,176,865,871,715,449,449};
    assert(!memcmp(totals,expected,sizeof totals) && links==115 && stops==107);

    assert(events[0].tick==60 && events[0].pitch==58 && events[1].tick==72);
    assert(events[1].pitch==63 && events[1].track==0);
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
    assert(e.slot==a.scene && e.bpm==BPM);
    assert(v->stage && v->serial>before && v->note==a.pitch && v->gate==a.gate);
    assert(v->instrument==a.slot && v->level==a.level);
    assert(!memcmp(&v->patch.orch,&s.instrument[a.slot].orch,sizeof v->patch.orch));
    if (!a.track) assert((v->bow.prior_level!=0)==(a.slot==9));
}

// Render right up to each expected attack. One more sample must dispatch
// exactly that group, including continuations, with gates still at full value.
static void verify(int first, int last, bool cue) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,cue ? 0 : first);
    if (cue) {
        scene_queue(&e,first);
        render(offset(BAR,0));
    }
    uint64_t before=e.serial, frame=0;
    for (int j=0; j<EVENTS;) {
        Event a=events[j];
        if (a.scene<first) { j++; continue; }
        if (a.scene>last || (last==first && a.tick>=BAR)) break;
        uint64_t at=first==last ? offset(a.tick,cue ? offset(BAR,0)*BPM-BAR*TICK_UNITS : 0) : a.frame;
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
                    assert(t<7);
                    cost+=((int[]){65,65,65,71,71,46,57})[t];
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
        assert(forecast/n<1760 && projected[p]<2550 && peak<=VOICE_BUDGET);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    load();
#ifndef RONDO_BENCH
    assert(song_save(&s,"build/horn-rondo-roundtrip.tfly"));
    ledger();
    for (int i=0; i<N; i++) verify(i,i,false);
    for (int i=1; i<N; i++) verify(i,i,true);
    verify(0,N-1,false);
#endif
    bench();
}
