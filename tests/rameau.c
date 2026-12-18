// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <time.h>

enum { N=4, BLOCK=256, EVENTS=683 };
static Song s;
static Engine e;
static float pcm[2*BLOCK];
static const int bars[]={13,9,10,9}, bpm[]={100,144,144,144};
static const uint64_t start[]={0,1497600,2577600,3777600,4857600};

static void load(void) {
    char err[128];
    assert(song_load(&s,"app/songs/rameau.tfly",err,sizeof err));
    assert(s.arrangement.length==N && !s.arrangement.loop && s.fx[LIMITER]);
    for (int i=0; i<N; i++) {
        SongScene *c=s.arrangement.scene+i;
        SceneState *a=&c->state;
        assert(s.arrangement.order[i]==i && c->row==i && c->sounds && a->enabled==3);
        assert(c->bars==bars[i] && a->bpm==bpm[i] && c->transition==SCENE_CUT);
        assert(a->rhythm.meter==(i ? TWELVE_EIGHT : FOUR_FOUR));
        assert(a->tuning.id==VALLOTTI && a->tuning.hz==415 && !a->tuning.reference);
        assert(c->caption[0].bar==1 && c->caption[0].line[1][0]);
        assert(c->caption[1].bar>1 && c->caption[1].line[1][0]);
    }
    int n;
    assert(arrangement_frames(&s,&n,true)==start[N] && n==41);
}

#ifndef RAMEAU_BENCH
typedef struct { int scene,tick,track,lane,key,slot,gate,group,head; uint64_t frame; } Event;
static Event events[EVENTS];

static void ledger(void) {
    FILE *f=fopen("build/rameau.events","r");
    assert(f);
    int totals[N]={0},free_notes=0,offsets=0;
    for (int j=0; j<EVENTS; j++) {
        Event *a=events+j;
        assert(fscanf(f,"%d%d%d%d%d%d%d%d%d",&a->scene,&a->tick,&a->track,&a->lane,
                      &a->key,&a->slot,&a->gate,&a->group,&a->head)==9);
        int i=a->scene;
        assert((unsigned)i<N && (unsigned)a->track<2 && (unsigned)a->lane<VOICES);
        assert(a->slot==a->track+(a->group>0 ? 0 : a->group==-27 ? 4 : 2));
        totals[i]++;
        free_notes+=a->group>0;
        offsets+=a->tick%6!=0;
        // Whole bars at both tempi have integral frame counts.
        a->frame=start[i]+((uint64_t)a->tick*TICK_UNITS+bpm[i]-1)/bpm[i];
        assert(a->frame<start[i+1] && (!j || events[j-1].frame<=a->frame));
    }
    int extra;
    assert(fscanf(f,"%d",&extra)==EOF && !ferror(f));
    fclose(f);
    assert(free_notes==256 && totals[0]==250 && totals[1]==115 && totals[2]==177 && totals[3]==141);
    // Independent spot checks for the pincé, spread and tenues into 12/8.
    for (int j=0; j<4; j++)
        assert(events[j].tick==3*j && events[j].key==(j%2 ? 55 : 57));
    const int when[]={0,2,4,7,10,13}, key[]={33,45,81,76,72,69};
    for (int j=0; j<6; j++) {
        Event a=events[totals[0]+j];
        assert(a.group==22 && a.key==key[j] && a.tick==when[j]);
        assert(a.tick+a.gate==(j<2 ? 432 : j==2 ? 156 : 144));
    }
    assert(offsets==220);
    printf("%d attacks, %d free, %d offsets\n",EVENTS,free_notes,offsets);
}

static void render(int n) {
    while (n>0) {
        engine_render(&e,pcm,n>BLOCK ? BLOCK : n);
        assert(!e.steals && !e.bus.master.reduction);
        n-=BLOCK;
    }
}

// Inspect each simultaneous group on the first sample, including ties
// across the double bar. No extra serial may appear between groups.
static void verify(int first,int last) {
    engine_init(&e,&s,NULL);
    engine_play_slot(&e,0,0,EMPTY,first);
    uint64_t frame=start[first],before=e.serial;
    for (int j=0; j<EVENTS;) {
        Event a=events[j];
        if (a.scene<first) { j++; continue; }
        if (a.scene>last) break;
        render(a.frame-frame);
        assert(e.serial==before);
        render(1);
        int k=j;
        do {
            Event b=events[j++];
            Voice *v=&e.voice[b.track][b.lane];
            assert(e.slot==b.scene && e.bpm==bpm[b.scene]);
            assert(v->stage && v->serial>before && v->note==b.key && v->gate==b.gate);
            assert(v->instrument==b.slot && v->level==100);
            assert(v->patch.piece.variant==(b.group>0 ? DOUBLE_QUILL : QUILL));
        } while (j<EVENTS && events[j].frame==a.frame);
        before+=j-k;
        assert(e.serial==before);
        frame=a.frame+1;
    }
    render(start[last+1]-frame);
    assert(e.serial==before);
    if (last!=first) {
        render(4*RATE);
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
    static double actual[6400], projected[6400];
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
            assert(!e.steals && !e.bus.master.reduction && n<6400);
            // Planning allowances in microseconds, not hardware readings.
            int active=0,cost=450;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) {
                    active++;
                    assert(t<2);
                    cost+=e.voice[t][k].patch.piece.variant==DOUBLE_QUILL ? 90 : 65;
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
        assert(forecast/n<1760 && projected[p]<2550 && peak<=12);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    load();
#ifndef RAMEAU_BENCH
    assert(song_save(&s,"build/rameau-roundtrip.tfly"));
    ledger();
    for (int i=0; i<N; i++) verify(i,i);
    verify(0,N-1);
#endif
    bench();
}
