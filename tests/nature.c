// SPDX-License-Identifier: GPL-3.0-or-later
// LIGHTNING, TIDES and SLIME: a bolt that lands on the bar, water against the
// formula of two moons, paths that settle and move with the food, the sticks,
// long runs and the example song.
//   nature-test app/songs/nature.tfly
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX=120*RATE, HOP=RATE/10, NOTES=120000 };
static float audio[2*MAX];
#define PI 3.141592653589793
#include "tutorial_meter.h"

typedef struct { uint64_t frame, clock; Step step; int track; } Heard;
static Song song, loaded, plain;
static Engine e;
static Queue q;
static Heard heard[NOTES], first[NOTES];
static int notes;
static bool dry; // Count the notes without playing them

void __real_generate_note(Engine *, int, Step, int);
void __wrap_generate_note(Engine *a, int t, Step note, int stream) {
    assert(notes<NOTES && stream==EMPTY);
    assert(note.level>0 && note.level<=100);
    heard[notes++]=(Heard){a->frame,a->tempo_clock,note,t};
    if (!dry) __real_generate_note(a,t,note,stream);
}

static void run(int frames, int block) {
    float buf[2*1024];
    while (frames>0) {
        int n=frames<block ? frames : block;
        engine_render(&e,buf,n);
        for (int i=0; i<2*n; i++) assert(isfinite(buf[i]));
        frames-=n;
    }
}

static void begin(const Song *s) {
    notes=0;
    engine_init(&e,s,NULL);
    engine_play(&e,0,0,EMPTY);
}

static int *only(int type) {
    song_init(&plain);
    plain.enabled=1;
    plain.seed=77;
    plain.source[0].param[SOURCE_TYPE]=type;
    return plain.source[0].param;
}

static void steer(int x, int y) {
    e.pads_active=true;
    e.pad[0].live=x || y ? pad_set(pad_set(PAD_STEER,0,x),1,y) : 0;
}

static int keep(void) { memcpy(first,heard,notes*sizeof *heard); return notes; }
static bool same(int n) { return n==notes && !memcmp(first,heard,n*sizeof *heard); }

static void sync(void) {
    assert(enqueue(&q,(Command){.type=SYNC,.phrase=EMPTY,.id=1},&plain));
    process_commands(&q,&e);
}

static void seeds(int type) {
    // One seed, one figure in every block size. Another seed, another figure.
    int *p=only(type);
    begin(&plain); run(30*RATE,256);
    int n=keep();
    assert(n>(type==TIDES ? 15 : 40));
    for (int i=0; i<3; i++) { begin(&plain); run(30*RATE,(int[]){1,64,509}[i]); assert(same(n)); }
    int other=0;
    for (int i=0; i<4; i++) { plain.seed++; begin(&plain); run(30*RATE,256); other+=!same(n); }
    assert(other>=3);
    // The next sky, tide or set of places is another one too.
    plain.seed=77;
    other=0;
    for (int i=0; i<4; i++) {
        p[(int[]){BOLT_SKY,TIDE_PHASE,SLIME_PLACES}[type-LIGHTNING]]++;
        begin(&plain); run(30*RATE,256);
        other+=!same(n);
    }
    assert(other>=3);
}

static void shapes(void) {
    // Every bolt in range: the run goes down line by line, a branch starts
    // later than its parent, is quieter and ends before the return stroke.
    static Bolt a, b;
    int differ=0, bolts=0;
    for (int i=0; i<4000; i++) {
        int *p=only(LIGHTNING);
        p[BOLT_STEPS]=4+i%13; p[BOLT_FORKS]=i%7; p[BOLT_ECHO]=(i*37)%101; p[BOLT_JAG]=(i*53)%101; p[BOLT_RANGE]=3+i%26; p[BOLT_SKY]=i%100;
        bolt_build(&plain,0,i,&a);
        bolt_build(&plain,0,i,&b);
        assert(!memcmp(&a,&b,sizeof a) && a.steps==p[BOLT_STEPS] && a.count<=BOLT_NODES);
        assert(a.count>=a.steps && (p[BOLT_FORKS] || a.count==a.steps));
        for (int k=0; k<a.count; k++) {
            const BoltNode *n=a.node+k;
            assert(n->parent<k && n->degree>=1 && n->degree<=p[BOLT_RANGE]);
            assert(n->x>=-1 && n->x<=1 && n->y>=0 && n->y<1.2f && n->level<=100 && n->line<a.steps);
            if (k<a.steps) assert(n->line==k && n->level>=58 && n->level<=88 && (!k || n->level>=a.node[k-1].level));
            else {
                const BoltNode *from=a.node+n->parent;
                assert(n->line>from->line && n->y>from->y && n->level*100<=p[BOLT_ECHO]*a.node[a.steps-1].level);
                if (n->parent>=a.steps) assert(n->level<=from->level);
            }
        }
        bolt_build(&plain,0,i+1,&b);
        differ+=memcmp(&a,&b,sizeof a)!=0;
        bolts++;
    }
    assert(differ==bolts);
}

static bool is_return(const Step *s, const int *p) { return s->value==(unsigned)p[BOLT_RING]*TICKS; }

static void lightning(void) {
    shapes();
    dry=true;
    // Even weather: the return stroke is on the beat it was asked for, and the
    // run before it comes line by line.
    const int beat[]={4*STEP_UNITS,STEPS*STEP_UNITS,2*STEPS*STEP_UNITS};
    for (int on=0; on<3; on++) for (int rate=GRID_16; rate<=GRID_32; rate++) for (int steps=4; steps<=16; steps+=6) {
        int *p=only(LIGHTNING);
        plain.bpm=120;
        p[BOLT_ON]=on; p[BOLT_RATE]=rate; p[BOLT_STEPS]=steps; p[BOLT_BUILD]=8; p[BOLT_AGAIN]=0; p[BOLT_RETURN]=RETURN_ROOT;
        begin(&plain); run(33*RATE,256);
        int returns=0;
        uint64_t last=0, unit=grid_units[rate];
        for (int i=0; i<notes; i++) {
            assert(heard[i].clock%unit<120);
            if (!is_return(&heard[i].step,p)) continue;
            assert(heard[i].clock%beat[on]<120 && heard[i].step.note==bolt_note(&plain,0,0) && heard[i].step.level==100);
            if (returns++) assert(heard[i].clock/unit-last/unit==2u*STEPS*STEP_UNITS/unit);
            last=heard[i].clock;
            // The run just before it
            int run_notes=0;
            for (int j=i-1; j>=0 && heard[j].clock+steps*unit+120>last; j--) run_notes++;
            assert(run_notes>=steps-1);
        }
        assert(returns>=7 && returns<=9);
    }
    // Uneven weather still lands on the beat, at different distances.
    int *p=only(LIGHTNING);
    p[BOLT_UNEVEN]=100; p[BOLT_ON]=NEXT_BEAT; p[BOLT_AGAIN]=0; p[BOLT_RETURN]=RETURN_ROOT;
    begin(&plain); run(60*RATE,256);
    unsigned distances=0;
    uint64_t last=0;
    for (int i=0; i<notes; i++) if (is_return(&heard[i].step,p)) {
        assert(heard[i].clock%beat[0]<(unsigned)plain.bpm);
        unsigned d=heard[i].clock/beat[0]-last/beat[0];
        if (last) { assert(d>=2 && d<=15); distances|=1u<<d; }
        last=heard[i].clock;
    }
    assert(__builtin_popcount(distances)>=4);
    // Loudness: branches under the run, the return on top, each flicker softer.
    p=only(LIGHTNING);
    p[BOLT_AGAIN]=3; p[BOLT_RETURN]=RETURN_OCTAVE; p[BOLT_FORKS]=6; p[BOLT_ECHO]=40;
    begin(&plain); run(20*RATE,256);
    int before=100, strokes=0;
    for (int i=0; i<notes; i++) {
        if (!is_return(&heard[i].step,p)) { assert(heard[i].step.level<=88); before=101; continue; }
        if (heard[i].step.note!=bolt_note(&plain,0,0)) continue;
        assert(heard[i].step.level<before && heard[i].step.level>=48);
        before=heard[i].step.level;
        strokes++;
    }
    assert(strokes>=16);
    // At the fastest: three notes a line, 32 lines and 16 strokes a second.
    p=only(LIGHTNING);
    plain.bpm=300;
    plain.feel[0].speed=QUAD_RATE;
    p[BOLT_BUILD]=1; p[BOLT_ON]=NEXT_BEAT; p[BOLT_FORKS]=6; p[BOLT_ECHO]=100; p[BOLT_AGAIN]=3; p[BOLT_STEPS]=16;
    begin(&plain); run(30*RATE,64);
    assert(notes>500);
    for (int i=0; i<notes; i++) {
        int runs=0, answers=0;
        for (int j=i; j<notes && heard[j].frame<heard[i].frame+RATE; j++) if (is_return(&heard[j].step,p)) answers++; else runs++;
        assert(runs<=33*BOLT_AT_ONCE && answers<=17*3);
        int near=0;
        for (int j=i; j<notes && heard[j].frame<heard[i].frame+RATE/33; j++) near+=!is_return(&heard[j].step,p);
        assert(near<=BOLT_AT_ONCE);
    }
    // The stick calls one bolt, wherever the beat is. With a half full cloud
    // it is a weak one, and it empties the cloud like any other.
    int loud[2];
    for (int full=0; full<2; full++) {
        p=only(LIGHTNING);
        plain.bpm=120;
        p[BOLT_BUILD]=32; p[BOLT_ON]=NEXT_TWO_BARS; p[BOLT_AGAIN]=0;
        begin(&plain); run(full ? RATE/10 : 6*RATE,64);
        const Scene *s=&e.generator[0].scene;
        int n=notes, number=e.generator[0].bolt.number;
        assert(s->bolt.at==EMPTY && (full ? s->bolt.charge==1 : s->bolt.charge>.05f && s->bolt.charge<.5f));
        if (full) assert(!n);
        steer(0,PAD_RANGE); run(RATE/8,64);
        assert(s->bolt.at!=EMPTY && s->bolt.called && notes>n);
        run(2*RATE,64); // Still pushed: no second bolt
        steer(0,0); run(RATE/4,64);
        assert(e.generator[0].bolt.number==number+1);
        loud[full]=0;
        for (int i=n; i<notes; i++) if (is_return(&heard[i].step,p) && heard[i].step.level>loud[full]) loud[full]=heard[i].step.level;
        steer(-PAD_RANGE,0); run(RATE/2,64);
        assert(e.generator[0].bolt.at!=EMPTY || e.generator[0].bolt.number==number+2);
        steer(0,0);
    }
    assert(loud[1]==100 && loud[0]>50 && loud[0]<80);
    dry=false;
    puts("Lightning: 4000 shapes, 27 timings, loudness, caps and the called bolt passed");
}

// Two moons, written another way.
static double moons(const int *p, double bars) {
    double a=.01*p[TIDE_PULL];
    return (sin(2*PI*bars/p[TIDE_MOON1])+a*sin(2*PI*(bars/p[TIDE_MOON2]+p[TIDE_PHASE]/16.)))/(1+a);
}

static void tides(void) {
    dry=true;
    static const int set[][8]={{4,5,60,0,7,90,GRID_16,TIDE_BOTH},{1,3,100,5,12,100,GRID_16,TIDE_BOTH},{3,2,30,9,5,70,GRID_8,TIDE_RISING},
                               {8,7,100,8,9,95,GRID_4,TIDE_FALLING},{2,2,100,8,6,80,GRID_16,TIDE_BOTH}};
    for (int i=0; i<5; i++) for (int speed=0; speed<2; speed++) {
        int *p=only(TIDES);
        plain.bpm=120;
        plain.feel[0].speed=speed ? DOUBLE_RATE : NORMAL_RATE;
        static const int field[]={TIDE_MOON1,TIDE_MOON2,TIDE_PULL,TIDE_PHASE,TIDE_MARKS,TIDE_REACH,TIDE_GRID,TIDE_WAY};
        for (int k=0; k<8; k++) p[field[k]]=set[i][k];
        p[TIDE_WIND]=0;
        begin(&plain); run(60*RATE,256);
        // Every mark between two lines, never more than four at once.
        int unit=grid_units[p[TIDE_GRID]], at=0;
        for (int64_t line=0; line*unit*4<(int64_t)e.tempo_clock*track_rate(&plain,0); line++) {
            double bar=unit/(double)(STEPS*STEP_UNITS), now=moons(p,line*bar), old=moons(p,(line-1)*bar);
            int passed=0;
            for (int k=0; k<p[TIDE_MARKS]; k++) {
                double mark=.01*p[TIDE_REACH]*(2.*k/(p[TIDE_MARKS]-1)-1)-1e-9;
                passed+=(old<mark)!=(now<mark) && !(p[TIDE_WAY]==TIDE_RISING && now<old) && !(p[TIDE_WAY]==TIDE_FALLING && now>old);
            }
            if (passed>TIDE_AT_ONCE) passed=TIDE_AT_ONCE;
            for (int k=0; k<passed; k++,at++) {
                assert(at<notes && (int64_t)(heard[at].clock*track_rate(&plain,0)/4/unit)==line);
                bool known=false;
                for (int m=0; m<p[TIDE_MARKS]; m++) known|=heard[at].step.note==tide_note(&plain,0,m);
                assert(known);
            }
        }
        assert(at==notes);
        assert(i==4 ? !notes : notes>10); // Equal moons against each other: still water
    }
    // Spring tide reaches the outer marks, neap tide does not.
    int *p=only(TIDES), reached[2]={0};
    plain.bpm=240;
    p[TIDE_MOON1]=4; p[TIDE_MOON2]=5; p[TIDE_PULL]=100; p[TIDE_WIND]=0; p[TIDE_REACH]=90; p[TIDE_PHASE]=0;
    begin(&plain); run(40*RATE,256);
    for (int i=0; i<notes; i++) {
        int bar=heard[i].clock/(STEPS*STEP_UNITS), part=bar%20;
        bool outer=heard[i].step.note==tide_note(&plain,0,0) || heard[i].step.note==tide_note(&plain,0,p[TIDE_MARKS]-1);
        if (part<4 || part>=16) reached[0]+=outer;
        if (part>=8 && part<12) reached[1]+=outer;
    }
    assert(reached[0]>=8 && !reached[1]);
    // Louder where the water is fast.
    p[TIDE_ACCENT]=100;
    begin(&plain); run(20*RATE,256);
    int low=100, high=0;
    for (int i=0; i<notes; i++) { if (heard[i].step.level<low) low=heard[i].step.level; if (heard[i].step.level>high) high=heard[i].step.level; }
    assert(low>=35 && low<70 && high>85);
    // Late entry: the same water as if the track had been there all the time.
    p=only(TIDES);
    begin(&plain); run(60*RATE,256);
    int n=keep();
    begin(&plain); run(23*RATE,256);
    p[TIDE_PULL]+=20; sync(); run(256,256);
    p[TIDE_PULL]-=20; sync(); run(256,256);
    int from=notes, skip=0;
    run(37*RATE-512,256);
    assert(notes-from>10);
    while (skip<n && first[skip].clock<heard[from].clock) skip++;
    assert(n-skip==notes-from);
    for (int i=0; i<n-skip; i++) assert(heard[from+i].clock==first[skip+i].clock && !memcmp(&heard[from+i].step,&first[skip+i].step,sizeof(Step)));
    // Wind is seeded: none, and every seed has the same tide.
    p[TIDE_WIND]=0;
    begin(&plain); run(30*RATE,256); n=keep();
    plain.seed=1234;
    begin(&plain); run(30*RATE,256); assert(same(n));
    // The stick moves one moon per axis. It stays where it was let go.
    for (int axis=0; axis<2; axis++) for (int way=-1; way<2; way+=2) {
        p=only(TIDES);
        begin(&plain); run(RATE,64);
        const Scene *s=&e.generator[0].scene;
        steer(axis ? 0 : way*PAD_RANGE,axis ? way*PAD_RANGE : 0); run(RATE/2,64);
        assert(s->tide.held);
        steer(0,0); run(RATE/2,64);
        assert(!s->tide.held);
        double moved=remainder(s->tide.offset[!axis],1), other=s->tide.offset[axis];
        assert(moved*way>.15 && moved*way<.35 && !other);
        double place=s->tide.offset[!axis];
        run(5*RATE,64);
        assert(s->tide.offset[!axis]==place);
    }
    dry=false;
    puts("Tides: ten runs against the formula, spring and neap, late entry, wind and both moons passed");
}

static void slime(void) {
    // Spots stay inside, apart, and where they are when one more is added.
    for (int seed=0; seed<500; seed++) {
        int8_t x[SLIME_SPOTS_MAX], y[SLIME_SPOTS_MAX];
        int *p=only(SLIME);
        plain.seed=seed; p[SLIME_PLACES]=seed%100;
        slime_spots(&plain,0,x,y);
        for (int i=0; i<SLIME_SPOTS_MAX; i++) {
            assert(x[i]>0 && x[i]<SLIME_W-1 && y[i]>0 && y[i]<SLIME_H-1);
            for (int j=0; j<i; j++) assert(abs(x[i]-x[j])>1 || abs(y[i]-y[j])>1);
        }
    }
    dry=true;
    // One forager, food at rest: from note to note as many lines as there are
    // cells between the spots, and never straight back.
    int *p=only(SLIME);
    p[SLIME_COUNT]=1; p[SLIME_MOVE]=0; p[SLIME_SPREAD]=1;
    begin(&plain); run(60*RATE,256);
    int8_t x[SLIME_SPOTS_MAX], y[SLIME_SPOTS_MAX];
    slime_spots(&plain,0,x,y);
    int past[3]={0,EMPTY,EMPTY}, unit=grid_units[GRID_16];
    int64_t line=-1;
    assert(notes>50);
    for (int i=0; i<notes; i++) {
        int spot=EMPTY, now=heard[i].clock/unit;
        for (int k=0; k<p[SLIME_SPOTS]; k++) if (heard[i].step.note==slime_note(&plain,0,k)) spot=k;
        assert(spot!=EMPTY && spot!=past[0] && spot!=past[1] && spot!=past[2]);
        int a=abs(x[spot]-x[past[0]]), b=abs(y[spot]-y[past[0]]);
        assert(now-line==(a>b ? a : b));
        line=now;
        past[2]=past[1]; past[1]=past[0]; past[0]=spot;
    }
    // It settles: after a while one round repeats. With no taste for the
    // trails it goes on wandering.
    int rounds[2]={0};
    double settled[2]={0};
    for (int follow=0; follow<2; follow++) for (int seed=0; seed<10; seed++) {
        p=only(SLIME);
        plain.seed=100+seed;
        plain.bpm=240;
        p[SLIME_COUNT]=1; p[SLIME_MOVE]=0; p[SLIME_FOLLOW]=100*follow;
        begin(&plain); run(80*RATE,256);
        settled[follow]+=.1*e.input[nature_base(0)+SLIME_SETTLED];
        for (int len=3; len<=6; len++) {
            bool again=true;
            for (int i=notes-3*len; i<notes; i++) again&=heard[i].step.note==heard[i-len].step.note;
            if (again) { rounds[follow]++; break; }
        }
    }
    printf("Slime paths: %d of 10 melodies in a round with trails, %d without, settled %.2f and %.2f\n",rounds[1],rounds[0],settled[1],settled[0]);
    assert(rounds[1]>=8 && rounds[0]<=1 && settled[1]>.8 && settled[0]<settled[1]-.2);
    // Food moves on the bar, one spot at a time, never without being asked.
    p=only(SLIME);
    p[SLIME_MOVE]=2;
    begin(&plain);
    int moves=0;
    for (int i=0; i<60*RATE/64; i++) {
        int8_t ox[SLIME_SPOTS_MAX], oy[SLIME_SPOTS_MAX];
        memcpy(ox,e.generator[0].slime.x,sizeof ox); memcpy(oy,e.generator[0].slime.y,sizeof oy);
        run(64,64);
        int changed=0;
        for (int k=0; k<p[SLIME_SPOTS]; k++) changed+=ox[k]!=e.generator[0].slime.x[k] || oy[k]!=e.generator[0].slime.y[k];
        if (i && changed) { assert(changed==1 && e.tempo_clock%(2*STEPS*STEP_UNITS)<65u*plain.bpm); moves++; }
    }
    assert(moves==(int)((e.tempo_clock-1)/(2*STEPS*STEP_UNITS)));
    // The busiest path is loudest, and accent off is even.
    for (int accent=0; accent<2; accent++) {
        p=only(SLIME);
        p[SLIME_ACCENT]=100*accent; p[SLIME_FOLLOW]=30;
        begin(&plain); run(30*RATE,256);
        int low=100, high=0;
        for (int i=0; i<notes; i++) { if (heard[i].step.level<low) low=heard[i].step.level; if (heard[i].step.level>high) high=heard[i].step.level; }
        assert(high==100 && (accent ? low>=25 && low<60 : low==100));
    }
    // Drum lanes: the spots play the kit of the track in turn.
    p=only(SLIME);
    p[SLIME_NOTES]=1;
    plain.pad_count[0]=3;
    for (int i=0; i<3; i++) plain.pads[0][i]=10+i;
    begin(&plain); run(20*RATE,64);
    int seen=0;
    for (int i=0; i<notes; i++) seen|=1<<(heard[i].step.instrument-10);
    assert(seen==7);
    // The stick carries the food of the busiest path and drops it there.
    p=only(SLIME);
    p[SLIME_MOVE]=0;
    begin(&plain); run(12*RATE,64); int n=keep();
    run(12*RATE,64); int all=notes;
    memcpy(first,heard,all*sizeof *heard);
    begin(&plain); run(12*RATE,64);
    assert(notes==n);
    const Scene *s=&e.generator[0].scene;
    int a=s->slime.a, b=s->slime.b;
    steer(PAD_RANGE,PAD_RANGE); run(RATE/2,64);
    int held=s->slime.held;
    assert((held==a || held==b) && s->slime.x[held]==SLIME_W-1 && !s->slime.y[held]);
    steer(PAD_RANGE/3,PAD_RANGE/3); run(RATE/20,64); // The thumb on its way back
    steer(0,0); run(RATE/4,64);
    assert(s->slime.held==EMPTY && s->slime.x[held]==SLIME_W-1 && !s->slime.y[held]);
    run(12*RATE-RATE/2-RATE/20-RATE/4,64);
    assert(!same(all));
    dry=false;
    puts("Slime paths: distances, food on the bar, loudness, drums and carried food passed");
}

// Disabled tracks cost nothing, muted ones go on, edits keep the beat.
static void tracks(void) {
    for (int type=LIGHTNING; type<=SLIME; type++) {
        int *p=only(type);
        begin(&plain); run(10*RATE,64);
        int n=keep();
        begin(&plain); e.bus.live.mute=1; run(10*RATE,64);
        assert(same(n));
        plain.enabled=2;
        begin(&plain); run(2*RATE,64);
        assert(!notes && !e.generator[0].scene.type);
        // Older songs know nothing of these settings, so they keep still.
        plain.enabled=1;
        p[SOURCE_TYPE]=ORRERY;
        begin(&plain); run(5*RATE,64);
        n=keep();
        for (int f=BOLT_SKY; f<TUBE_COUNT; f++) p[f]=source_max[f];
        begin(&plain); run(5*RATE,64);
        assert(same(n));
        for (int i=0; i<NATURE_SIGNALS; i++) assert(!e.input[nature_base(0)+i]);
    }
    puts("Muted, disabled and other tools passed");
}

// Eleven minutes of each tool with everything at one end, then the other,
// then at random and changed while it plays.
static void long_run(int type) {
    const int first_of[]={BOLT_SKY,TIDE_MOON1,SLIME_PLACES,TUBE_COUNT};
    int from=first_of[type-LIGHTNING], to=first_of[type-LIGHTNING+1], busiest=0, total=0;
    uint32_t luck=type;
    for (int mode=0; mode<3; mode++) {
        int *p=only(type);
        plain.bpm=mode ? 300 : 40;
        plain.feel[0].speed=mode ? QUAD_RATE : QUARTER_RATE;
        for (int f=from; f<to; f++) p[f]=mode ? source_max[f] : source_min[f];
        if (mode==1) { p[BOLT_BUILD]=1; p[BOLT_ON]=NEXT_BEAT; p[TIDE_MOON1]=p[TIDE_MOON2]=1; p[TIDE_WAY]=TIDE_BOTH; p[TIDE_PHASE]=0; }
        begin(&plain);
        dry=mode<2;
        for (int second=0; second<(mode<2 ? 220 : 240); second++) {
            if (mode==2) {
                int f=from+(random_word(&luck)>>8)%(to-from);
                plain.source[0].param[f]=source_min[f]+(random_word(&luck)>>8)%(source_max[f]-source_min[f]+1);
                plain.bpm=40+(random_word(&luck)>>8)%200;
                if (second%9==0) plain.rhythm.meter=(random_word(&luck)>>8)%METERS;
                if (second%5==0) plain.feel[0].speed=(random_word(&luck)>>8)%RATES;
                if (second%7==0) plain.rhythm.swing=(random_word(&luck)>>8)%50;
                sync();
                steer((int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE,(int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE);
            }
            int before=notes;
            run(RATE,512);
            if (notes-before>busiest) busiest=notes-before;
            for (int i=0; i<NATURE_SIGNALS; i++) {
                float x=e.input[nature_base(0)+i];
                assert(x>=0 && x<=1 && (!x || fpclassify(x)==FP_NORMAL));
            }
            const Generator *g=e.generator;
            if (type==SLIME) {
                for (int i=0; i<SLIME_CELLS; i++) assert(g->slime.trail[i]>=0 && g->slime.trail[i]<=8 && (!g->slime.trail[i] || fpclassify(g->slime.trail[i])==FP_NORMAL));
                for (int i=0; i<SLIME_SPOTS_MAX; i++) for (int j=0; j<SLIME_SPOTS_MAX; j++) assert(g->slime.path[i][j]>=0 && g->slime.path[i][j]<=64 && g->slime.path[i][j]==g->slime.path[j][i]);
                for (int i=0; i<SLIME_MAX; i++) assert((unsigned)g->slime.forager[i].x<SLIME_W && (unsigned)g->slime.forager[i].y<SLIME_H);
            } else if (type==TIDES) assert(fabsf(g->scene.tide.height)<=1.0001f && fabsf(g->scene.tide.flow)<=1);
        }
        total+=notes;
        notes=0;
    }
    dry=false;
    printf("%s: 11 minutes at the limits and with live edits, %d notes, busiest second %d\n",
           (const char *[]){"LIGHTNING","TIDES","SLIME PATHS"}[type-LIGHTNING],total,busiest);
    assert(busiest<=(type==LIGHTNING ? 33*BOLT_AT_ONCE+17*3 : 33*4));
}

static void format(void) {
    char error[96];
    song_init(&plain);
    for (int i=0; i<3; i++) {
        int *p=plain.source[i].param;
        p[SOURCE_TYPE]=LIGHTNING+i;
        for (int f=BOLT_SKY; f<TUBE_COUNT; f++) p[f]=i&1 ? source_min[f] : source_max[f];
        for (int k=0; k<2; k++) {
            int *r=plain.mod[2*i+k];
            r[FROM]=nature_base(i)+2*i+k; r[TARGET]=i; r[DEST]=MOD_PAN; r[AMOUNT]=20;
        }
    }
    assert(song_save(&plain,"build/nature-round.tfly") && song_load(&loaded,"build/nature-round.tfly",error,sizeof error));
    for (int i=0; i<3; i++) assert(!memcmp(plain.source[i].param,loaded.source[i].param,sizeof plain.source[i].param));
    assert(!memcmp(plain.mod,loaded.mod,sizeof plain.mod));
    // A song without these tools has no line of theirs.
    song_init(&plain);
    assert(song_save(&plain,"build/nature-round.tfly"));
    FILE *f=fopen("build/nature-round.tfly","r");
    char line[4096];
    while (fgets(line,sizeof line,f)) assert(!strstr(line,"#tf-nature"));
    fclose(f);
    remove("build/nature-round.tfly");
    puts("Settings and routes in a song file passed");
}

static void example(const char *path) {
    char error[96];
    if (!song_load(&song,path,error,sizeof error)) { fprintf(stderr,"%s\n",error); exit(1); }
    int bars, length=arrangement_frames(&song,&bars,true);
    printf("%s: %d bars, %.1f s\n",path,bars,length/(double)RATE);
    assert(bars==40 && length<=MAX);
    begin(&song);
    float peak[TRACKS]={0};
    int count[TRACKS]={0}, bolts=0;
    for (int i=0; i<length; i+=64) {
        float flash=e.generator[3].scene.bolt.flash;
        engine_render(&e,audio+2*i,length-i<64 ? length-i : 64);
        bolts+=e.generator[3].scene.bolt.flash>.95f && flash<.9f;
        for (int t=0; t<TRACKS; t++) peak[t]=fmaxf(peak[t],e.peak[t]);
    }
    for (int i=0; i<notes; i++) count[heard[i].track]++;
    measure("  whole song",0,length);
    int at=0;
    for (int i=0; i<song.arrangement.length; i++) {
        char name[16];
        snprintf(name,sizeof name,"  scene %c",'A'+i);
        int n=length/40*song.arrangement.scene[song.arrangement.order[i]].bars;
        measure(name,at,at+n);
        at+=n;
    }
    for (int t=0; t<6; t++) printf("  T%d %d notes, peak %.1f dBFS\n",t+1,count[t],20*log10(peak[t]));
    int gap=0, longest=0;
    for (int i=0; i<length; i++) {
        gap=fabsf(audio[2*i])+fabsf(audio[2*i+1])<.001f ? gap+1 : 0;
        if (gap>longest) longest=gap;
    }
    printf("  longest silence %.2f s, %d bolts\n",longest/(double)RATE,bolts);
    double loud=lufs(0,length);
    assert(loud>-17 && loud<-12 && longest<RATE/2);
    assert(count[0]>40 && count[2]>40 && count[3]>40 && count[4]>20 && bolts>=5);
    // The same twice, to the sample.
    engine_init(&e,&song,NULL);
    engine_play(&e,0,0,EMPTY);
    float out[128];
    for (int i=0; i+64<=length; i+=64) { engine_render(&e,out,64); assert(!memcmp(out,audio+2*i,sizeof out)); }
}

int main(int argc, char **argv) {
    assert(argc>1);
    setvbuf(stdout,NULL,_IOLBF,0);
    calibration();
    for (int type=LIGHTNING; type<=SLIME; type++) seeds(type);
    lightning();
    tides();
    slime();
    tracks();
    format();
    for (int type=LIGHTNING; type<=SLIME; type++) long_run(type);
    example(argv[1]);
}
