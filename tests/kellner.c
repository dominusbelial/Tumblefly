// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { N=5, BLOCK=256, EVENTS=707 };
static const int bars[]={11,6,7,30,11}, bpm[]={96,82,52,116,112};
static uint64_t start[N+1],carry[N+1];
static Song s;
static Engine e;
static float pcm[BLOCK*2];

static uint64_t offset(int i, int tick) {
    if (!tick) return 0;
    return ((uint64_t)tick*TICK_UNITS+bpm[i]-1-carry[i])/bpm[i];
}

static void load(void) {
    char err[128];
    assert(song_load(&s,"app/songs/kellner.tfly",err,sizeof err));
    assert(s.arrangement.length==N && !s.arrangement.loop && s.fx[LIMITER]);
    for (int i=0; i<N; i++) {
        SongScene *c=s.arrangement.scene+i;
        assert(s.arrangement.order[i]==i && c->row==i+(i==4) && !c->sounds);
        assert(c->bars==bars[i] && c->state.bpm==bpm[i] && c->transition==SCENE_CUT);
        assert(c->state.enabled==3 && c->state.rhythm.meter==(i==1 ? THREE_FOUR : FOUR_FOUR));
        assert(c->state.tuning.id==TET && c->state.tuning.hz==415);
        assert(c->caption[0].bar==1 && c->caption[1].line[1][0]);
        int ticks=bars[i]*(i==1 ? 72 : 96);
        uint64_t span=offset(i,ticks);
        start[i+1]=start[i]+span;
        carry[i+1]=carry[i]+span*bpm[i]-(uint64_t)ticks*TICK_UNITS;
    }
    int n;
    assert(start[N]==7613703 && arrangement_frames(&s,&n,true)==start[N] && n==65);
}

#ifndef KELLNER_BENCH
typedef struct { int scene,tick,track,lane,key,level,gate; uint64_t frame; } Event;
static Event event[EVENTS];

static int by_frame(const void *a, const void *b) {
    return (int)((const Event *)a)->frame-(int)((const Event *)b)->frame;
}

static void ledger(void) {
    FILE *f=fopen("build/kellner.events","r");
    assert(f);
    int totals[N]={0},bass=0,offsets=0;
    for (int j=0; j<EVENTS; j++) {
        Event *a=event+j;
        assert(fscanf(f,"%d%d%d%d%d%d%d",&a->scene,&a->tick,&a->track,&a->lane,
                      &a->key,&a->level,&a->gate)==7);
        int i=a->scene;
        assert((unsigned)i<N && (unsigned)a->track<2 && (unsigned)a->lane<(a->track ? 4u : 6u));
        int open=(int[]){65,62,57,53,50,45,43,42,40,38}[6*a->track+a->lane];
        assert(a->key>=open && a->key<=open+6);
        a->frame=start[i]+offset(i,a->tick);
        assert(a->frame<start[i+1]);
        totals[i]++;
        offsets+=a->tick%6!=0;
        bass+=a->track;
    }
    int extra;
    assert(fscanf(f,"%d",&extra)==EOF && !ferror(f));
    fclose(f);
    assert(!memcmp(totals,(int[]){164,70,148,179,146},sizeof totals));
    assert(bass==110 && offsets==48);
    qsort(event,EVENTS,sizeof *event,by_frame);
}

static void render(int n) {
    while (n>0) {
        engine_render(&e,pcm,n>BLOCK ? BLOCK : n);
        assert(!e.steals && !e.bus.master.reduction);
        n-=BLOCK;
    }
}

// A fresh cue starts with zero fractional carry. Test its first bar as
// well as continuous playback, including every note of the rolled chords.
static void verify(int cue) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,cue<0 ? 0 : cue);
    int frame=0,serial=0;
    for (int j=0; j<EVENTS;) {
        Event a=event[j];
        if (a.scene<cue) { j++; continue; }
        if (cue>=0 && (a.scene!=cue || a.tick>=(cue==1 ? 72 : 96))) break;
        int at=cue<0 ? (int)a.frame : (a.tick*TICK_UNITS+bpm[cue]-1)/bpm[cue];
        render(at-frame);
        assert(e.serial==(uint64_t)serial);
        render(1);
        int first=j;
        do {
            Event b=event[j++];
            Voice *v=&e.voice[b.track][b.lane];
            Instrument patch=preset_sound(b.track ? THEORBO : ARCHLUTE);
            assert(e.slot==b.scene && e.bpm==bpm[b.scene]);
            assert(v->stage && v->serial>(uint64_t)serial && v->note==b.key && v->gate==b.gate);
            assert(v->instrument==b.track && v->level==b.level);
            assert(!memcmp(&v->patch.orch,&patch.orch,sizeof patch.orch));
        } while (j<EVENTS && event[j].frame==a.frame);
        serial+=j-first;
        assert(e.serial==(uint64_t)serial);
        frame=at+1;
    }
    if (cue<0) {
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
    double x=*(const double *)a,y=*(const double *)b;
    return (x>y)-(x<y);
}

static void bench(void) {
    static double actual[13000], projected[13000];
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
            assert(!e.steals && !e.bus.master.reduction && n<13000);
            int active=0,cost=450;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) {
                    assert(t<2);
                    active++;
                    cost+=60; // M56c allowance above scaled Courses restart costs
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
        assert(forecast/n<1760 && projected[p]<2550 && peak<=10);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    load();
#ifndef KELLNER_BENCH
    assert(song_save(&s,"build/kellner-roundtrip.tfly"));
    ledger();
    for (int i=0; i<N; i++) verify(i);
    verify(-1);
#endif
    bench();
}
