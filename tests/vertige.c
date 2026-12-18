// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { N=18, BLOCK=256, EVENTS=4183 };
static const char order[]="ABCDEFGHIJKLMNOCDP";
static const int first[]={1,5,24,26,26,34,48,54,67,79,91,95,98,1,5,26};
static const int bars[]={4,19,2,8,8,14,6,13,12,12,4,3,9,4,19,8};
static const int speed[]={92,96,62,132,136,104,84,108,98,124,104,64,136,78,96,136};
static const int stop[]={1,1,0,1,1,0,3,0,1,1,0,3,1,0,1,2};
static Song s;
static Engine e;
static float pcm[2*BLOCK];
static uint64_t start[N+1];
static int carry[N+1];

static uint64_t offset(int slot,int tick,int rem) {
    if (!tick) return 0;
    int bpm=speed[order[slot]-'A'];
    return ((uint64_t)tick*TICK_UNITS+bpm-1-rem)/bpm;
}

static void load(void) {
    char err[128];
    assert(song_load(&s,"app/songs/le-vertigo.tfly",err,sizeof err));
    assert(s.arrangement.length==N && s.arrangement.count==16 && !s.arrangement.loop && s.fx[LIMITER]);
    for (int i=0; i<N; i++) {
        int id=order[i]-'A', ticks=bars[id]*72;
        SongScene *c=s.arrangement.scene+id;
        assert(s.arrangement.order[i]==id && c->row==id && c->sounds && c->state.enabled==3);
        assert(c->bars==bars[id] && c->state.bpm==speed[id] && c->transition==SCENE_CUT);
        assert(c->state.tuning.id==VALLOTTI && c->state.tuning.hz==415 && !c->state.tuning.reference);
        assert(c->caption[0].bar==1 && c->caption[0].line[1][0]);
        for (int t=0; t<2; t++) {
            Instrument a=preset_sound(HARPSICHORD+stop[id]);
            assert(!memcmp(&a.piece,&c->state.instrument[t].piece,sizeof a.piece));
        }
        uint64_t span=offset(i,ticks,carry[i]);
        start[i+1]=start[i]+span;
        carry[i+1]=carry[i]+span*speed[id]-(uint64_t)ticks*TICK_UNITS;
    }
    int n;
    assert(start[N]==12883272 && arrangement_frames(&s,&n,true)==start[N] && n==155);
}

#ifndef VERTIGE_BENCH
typedef struct { int id,bar,tick,t,lane,key,gate,delay; } Event;
static Event events[4000];
static int count;
static int by_tick(const void *a,const void *b) {
    const Event *x=a,*y=b;
    return x->id!=y->id ? x->id-y->id : x->tick-y->tick;
}

static void ledger(void) {
    FILE *f=fopen("build/vertige.events","r");
    assert(f);
    Event a;
    while (fscanf(f,"%d%d%d%d%d%d%d%d",&a.id,&a.bar,&a.tick,&a.t,&a.lane,&a.key,&a.gate,&a.delay)==8) {
        assert(count<4000 && (unsigned)a.id<16 && (unsigned)a.t<2 && (unsigned)a.lane<VOICES);
        assert(a.tick/72+first[a.id]==a.bar && a.tick+a.gate<=bars[a.id]*72);
        events[count++]=a;
    }
    assert(feof(f) && !ferror(f) && count==3753);
    fclose(f);
    qsort(events,count,sizeof *events,by_tick);
}

static void render(int n) {
    while (n>0) {
        engine_render(&e,pcm,n>BLOCK ? BLOCK : n);
        assert(!e.steals && !e.bus.master.reduction);
        n-=BLOCK;
    }
}

// Stop one sample before each simultaneous group and inspect every voice
// immediately after dispatch. Check direct scene starts without tempo carry.
static void verify(int slot,bool full) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,slot);
    uint64_t frame=0,serial=0;
    int peak=0;
    for (int i=slot; i<(full ? N : slot+1); i++) {
        int id=order[i]-'A';
        for (int j=0; j<count;) {
            Event a=events[j];
            if (a.id!=id) { j++; continue; }
            if (!full && a.tick>=72) break;
            uint64_t at=full ? start[i]+offset(i,a.tick,carry[i]) : offset(i,a.tick,0);
            assert(at>=frame);
            render(at-frame);
            assert(e.serial==serial);
            render(1);
            int k=j;
            do {
                Event b=events[j++];
                Voice *v=&e.voice[b.t][b.lane];
                assert(e.slot==i && e.bpm==speed[id] && v->stage && v->serial>serial);
                assert(v->note==b.key && v->gate==b.gate && v->instrument==b.t && v->level==100);
                assert(v->patch.piece.variant==s.arrangement.scene[id].state.instrument[b.t].piece.variant);
            } while (j<count && events[j].id==id && events[j].tick==a.tick);
            serial+=j-k;
            assert(e.serial==serial);
            int active=0;
            for (int t=0; t<2; t++) for (int k=0; k<VOICES; k++)
                active+=e.voice[t][k].stage!=0;
            if (active>peak) peak=active;
            frame=at+1;
        }
    }
    if (full) {
        render(start[N]-frame+4*RATE);
        assert(e.finished && e.serial==EVENTS && peak==8);
        printf("%d attacks, peak %d voices, no steals or limiter reduction\n",EVENTS,peak);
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
            // M56c block reserve and continuo floor. Scale M54's
            // eight-key costs by 56.188/3.830 (see TF-M59 report).
            int active=0,cost=450;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) {
                    active++;
                    assert(t<2);
                    cost+=((int[]){60,65,65,60})[stop[e.letter]];
                }
            if (active>peak) peak=active;
            late+=dt>1e6*BLOCK/RATE;
            sum+=actual[n]=dt;
            forecast+=projected[n++]=cost;
        }
        qsort(actual,n,sizeof *actual,compare);
        qsort(projected,n,sizeof *projected,compare);
        int p=(95*n-1)/100;
        printf("%c %llu %.3f %d %d %.1f %.1f %.1f %d %.1f %.1f\n",order[i],
               (unsigned long long)start[i],(double)start[i]/RATE,peak,n,
               sum/n,actual[p],actual[n-1],late,forecast/n,projected[p]);
        fflush(stdout);
        assert(forecast/n<1760 && projected[p]<2550 && peak<=12);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    load();
#ifndef VERTIGE_BENCH
    assert(song_save(&s,"build/vertige-roundtrip.tfly"));
    ledger();
    for (int i=0; i<N; i++) verify(i,false);
    verify(0,true);
#else
    (void)first;
#endif
    bench();
}
