// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { BLOCK=256, EVENTS=1808, N=8 };
static Song s;
static Engine e;
static float audio[2*BLOCK];
static const int bars[N]={14,11,5,10,8,6,8,10};
static const int stops[N]={QUILL,DOUBLE_QUILL,QUILL,DOUBLE_QUILL,DOUBLE_QUILL,
                           QUILL,OCTAVE_QUILL,OCTAVE_QUILL};

#ifndef FUGUE_BENCH
#define FUGUE_TEST
#include "../tools/fugue.c"

static int order(const void *a, const void *b) {
    return ((const Note *)a)->tick-((const Note *)b)->tick;
}

// Check the opening seven sixteenths of each entry independently of
// the transcription, including the varied bass start and both half-bars.
static void subjects(void) {
    static const struct { int bar, step, track, first; } entries[]={
        {1,1,1,71}, {5,1,0,78}, {10,1,2,59}, {17,1,2,54}, {26,9,1,71},
        {31,1,2,66}, {41,9,0,78}, {55,1,1,59}, {63,1,2,47}
    };
    for (unsigned i=0; i<sizeof entries/sizeof *entries; i++) {
        int tick=((entries[i].bar-1)*STEPS+entries[i].step)*TICKS;
        int j=0;
        for (int n=0; n<count && j<7; n++) {
            Note a=ledger[n];
            if (a.tick<tick || a.track!=entries[i].track) continue;
            assert(a.tick==tick+j*TICKS && a.gate==TICKS);
            assert(a.key==entries[i].first+((int[]){0,-2,0,-4,-2,-5,-4})[j]);
            j++;
        }
        assert(j==7);
    }
}

static void render(int frames) {
    while (frames>0) {
        engine_render(&e,audio,frames>BLOCK ? BLOCK : frames);
        assert(!e.steals && !e.bus.master.reduction);
        frames-=BLOCK;
    }
}

// At 120 BPM each tick is exactly 1,000 frames. Check the first sample
// of every group, including the attacks halfway through a tracker step.
static void verify(void) {
    read_score();
    assert(count==EVENTS);
    qsort(ledger,count,sizeof *ledger,order);
    subjects();
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int frame=0, totals[3]={0};
    for (int n=0; n<count;) {
        int tick=ledger[n].tick, at=tick*(TICK_UNITS/120);
        render(at-frame);
        uint64_t before=e.serial;
        assert(before==(unsigned)n);
        render(1);
        do {
            Note a=ledger[n++];
            Voice *v=&e.voice[a.track][a.lane];
            assert(v->serial>before && v->stage && v->note==a.key && v->gate==a.gate);
            assert(v->instrument==a.track && v->level==100 && v->patch.piece.variant==stops[e.slot]);
            totals[a.track]++;
        } while (n<count && ledger[n].tick==tick);
        assert(e.serial==(unsigned)n);
        frame=at+1;
    }
    render(7104000-frame);
    assert(e.finished && e.serial==EVENTS);
    printf("Matched %d attacks: %d upper, %d middle, %d bass\n",count,totals[0],totals[1],totals[2]);
}
#endif

static double us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return 1e6*t.tv_sec+1e-3*t.tv_nsec;
}

static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

static void bench(void) {
    static double actual[6000], projected[6000];
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int frame=0,end=0;
    puts("scene blocks peak voices mean p95 max us late A53 mean p95 us");
    for (int i=0; i<N; i++) {
        int n=0,peak=0,late=0;
        double sum=0,forecast=0;
        end+=bars[i]*2*RATE;
        for (; frame<end; frame+=BLOCK) {
            double start=us();
            engine_render(&e,audio,BLOCK);
            double dt=us()-start;
            assert(!e.steals && !e.bus.master.reduction && n<6000);
            int voices=0,cost=450;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) {
                Voice *v=&e.voice[t][k];
                if (!v->stage) continue;
                assert(t<3);
                voices++;
                cost+=v->patch.piece.variant==QUILL ? 70 : 100;
            }
            if (voices>peak) peak=voices;
            late+=dt>1e6*BLOCK/RATE;
            sum+=actual[n]=dt;
            forecast+=projected[n++]=cost;
        }
        qsort(actual,n,sizeof *actual,compare);
        qsort(projected,n,sizeof *projected,compare);
        int p=(95*n-1)/100;
        printf("%c %d %d %.1f %.1f %.1f %d %.1f %.1f\n",'A'+i,n,peak,sum/n,actual[p],
               actual[n-1],late,forecast/n,projected[p]);
        fflush(stdout);
        assert(forecast/n<1760 && projected[p]<2550);
    }
    assert(e.serial==EVENTS);
}

int main(void) {
    char err[128];
    assert(song_load(&s,"app/songs/bach-fugue.tfly",err,sizeof err));
    assert(s.arrangement.length==N && !s.arrangement.loop && s.fx[LIMITER]);
    int captions=0,length;
    for (int i=0; i<N; i++) {
        SongScene *c=&s.arrangement.scene[i];
        assert(s.arrangement.order[i]==i && c->row==i && c->sounds && !c->mute);
        assert(c->bars==bars[i] && c->state.bpm==120 && c->state.enabled==7);
        assert(c->state.tuning.id==WERCKMEISTER && c->state.tuning.hz==415);
        for (int t=0; t<3; t++) {
            assert(c->state.instrument[t].piece.variant==stops[i]);
            assert(c->state.instrument[t].param[PAN]==(1-t)*14);
        }
        assert(c->caption[0].bar==1);
        for (int j=0; j<CAPTIONS && c->caption[j].bar; j++) {
            assert(c->caption[j].line[0][0] && strstr(c->caption[j].line[1],"PLAY A"));
            captions++;
        }
    }
    assert(captions==23 && arrangement_frames(&s,&length,true)==6912000 && length==72);
#ifndef FUGUE_BENCH
    assert(song_save(&s,"build/fugue-roundtrip.tfly"));
    verify();
#endif
    bench();
}
