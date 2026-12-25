// SPDX-License-Identifier: GPL-3.0-or-later
// MARBLES, BILLIARDS and DRUM_SKIN: a run that is back after a known number of
// marbles, breaks that come to rest, a wave that stays stable, the sticks,
// long runs and the example song.
//   games-test app/songs/games.tfly
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX=100*RATE, HOP=RATE/10, NOTES=120000 };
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
    plain.seed=76;
    plain.source[0].param[SOURCE_TYPE]=type;
    return plain.source[0].param;
}

static void steer(int x, int y) {
    e.pads_active=true;
    e.pad[0].live=x || y ? pad_set(pad_set(PAD_STEER,0,x),1,y) : 0;
}

static int keep(void) { memcpy(first,heard,notes*sizeof *heard); return notes; }
static bool same(int n) { return n==notes && !memcmp(first,heard,n*sizeof *heard); }

static void seeds(int type) {
    // One seed, one figure in every block size. Another seed, another figure.
    int *p=only(type);
    if (type==MARBLES) p[RUN_START]=1;
    begin(&plain); run(20*RATE,256);
    int n=keep();
    assert(n>40);
    for (int i=0; i<3; i++) { begin(&plain); run(20*RATE,(int[]){1,64,509}[i]); assert(same(n)); }
    int other=0;
    for (int i=0; i<4; i++) { plain.seed++; begin(&plain); run(20*RATE,256); other+=!same(n); }
    assert(other>=3);
    if (type==DRUM_SKIN) return;
    // The next setting of the switches or the next break is another one too.
    plain.seed=76;
    other=0;
    for (int i=0; i<4; i++) { p[type==MARBLES ? RUN_START : CUE_SHOT]++; begin(&plain); run(20*RATE,256); other+=!same(n); }
    assert(other>=3);
}

// The rule itself, written another way: each marble alone, from top to bottom.
typedef struct { int set[RUN_ROWS_MAX][RUN_ROWS_MAX], passed[RUN_ROWS_MAX][RUN_ROWS_MAX]; } Switches;
static int fall(Switches *w, int rows, int after) {
    int col=0;
    for (int i=0; i<rows; i++) {
        int at=col;
        col+=w->set[i][at];
        if (++w->passed[i][at]==after) { w->passed[i][at]=0; w->set[i][at]^=1; }
    }
    return col;
}

static void marbles(void) {
    static Switches w, before;
    for (int rows=2; rows<=RUN_ROWS_MAX; rows++) for (int after=1; after<=4; after++) for (int start=0; start<8; start++) {
        int *p=only(MARBLES), count[RUN_ROWS_MAX+1]={0}, period;
        p[RUN_ROWS]=rows; p[RUN_AFTER]=after; p[RUN_START]=start;
        period=marble_period(p);
        assert(period==after<<rows);
        uint32_t set=marble_ways(&plain,0);
        assert(start || !set);
        memset(&w,0,sizeof w);
        for (int i=0,k=0; i<rows; i++) for (int j=0; j<=i; j++) w.set[i][j]=set>>k++&1;
        before=w;
        // Back after exactly this many marbles, never sooner, and the exits
        // share them like Pascal's triangle.
        for (int i=1; i<=period; i++) {
            count[fall(&w,rows,after)]++;
            assert(!memcmp(&w,&before,sizeof w)==(i==period));
        }
        for (int i=0,n=1; i<=rows; n=n*(rows-i)/(i+1),i++) assert(count[i]==after*n);
    }
    // The engine plays what the rule says, at the line the chute says.
    const int set[][5]={{4,1,2,1,0},{3,2,1,3,5},{6,1,1,2,9},{5,1,3,0,2},{2,3,8,3,40}};
    dry=true;
    for (int i=0; i<5; i++) for (int speed=0; speed<2; speed++) {
        int *p=only(MARBLES), rows=set[i][0], every=set[i][2], chute=set[i][3];
        static int due[20000][RUN_ROWS_MAX+1];
        plain.bpm=240;
        plain.feel[0].speed=speed ? DOUBLE_RATE : NORMAL_RATE;
        p[RUN_ROWS]=rows; p[RUN_AFTER]=set[i][1]; p[RUN_EVERY]=every; p[RUN_CHUTE]=chute; p[RUN_START]=set[i][4];
        begin(&plain); run(60*RATE,512);
        uint32_t ways=marble_ways(&plain,0);
        memset(&w,0,sizeof w);
        memset(due,0,sizeof due);
        for (int a=0,k=0; a<rows; a++) for (int b=0; b<=a; b++) w.set[a][b]=ways>>k++&1;
        int unit=STEP_UNITS*4/track_rate(&plain,0), lines=(e.tempo_clock-240)/unit, expected=0;
        for (int m=0; m*every<=lines; m++) {
            int out=fall(&w,rows,set[i][1]), line=m*every+chute*out;
            if (line<=lines) { due[line][out]++; expected++; }
        }
        assert(abs(notes-expected)<=rows+1);
        for (int j=0; j<notes && j<expected; j++) {
            int line=heard[j].clock/unit, found=0;
            assert(heard[j].clock%unit<240);
            for (int k=0; k<=rows; k++) if (due[line][k] && heard[j].step.note==marble_note(&plain,0,k)) { due[line][k]=0; found=1; break; }
            assert(found);
        }
    }
    // A track that joins later, or whose settings return, is in step again.
    int *p=only(MARBLES);
    p[RUN_ROWS]=5; p[RUN_START]=7; p[RUN_CHUTE]=2;
    begin(&plain); run(60*RATE,256);
    int n=keep();
    begin(&plain); run(41*RATE,256);
    for (int back=0; back<2; back++) {
        p[RUN_ROWS]=back ? 5 : 3;
        assert(enqueue(&q,(Command){.type=SYNC,.phrase=EMPTY,.id=1},&plain));
        process_commands(&q,&e);
        run(256,256);
    }
    int from=notes;
    run(19*RATE-512,256);
    int skip=0;
    while (first[skip].clock<heard[from].clock) skip++;
    for (int i=0; i<n-skip; i++) assert(heard[from+i].clock==first[skip+i].clock && heard[from+i].step.note==first[skip+i].step.note);

    // The stick: one push up is one more marble. The others flip a switch.
    const struct { int x, y, light; } way[]={{0,PAD_RANGE,-1},{0,-PAD_RANGE,0},{-PAD_RANGE,0,1},{PAD_RANGE,0,2}};
    p=only(MARBLES);
    p[RUN_EVERY]=8;
    int64_t dropped=0;
    for (int i=-1; i<4; i++) {
        begin(&plain); run(2*RATE,64);
        if (i>=0) steer(way[i].x,way[i].y);
        bool lit=false;
        for (int j=0; j<RATE/2; j+=64) { run(64,64); lit|=i>0 && e.generator[0].scene.run.light[way[i].light]>.9f; }
        steer(0,0); run(20*RATE,64);
        if (i<0) { dropped=e.generator[0].run.dropped; n=keep(); }
        else {
            assert(e.generator[0].run.dropped==dropped+!i && !same(n));
            assert(lit==(i>0));
        }
    }
    // Drums from the kit of the track, rare exits louder.
    p=only(MARBLES);
    p[RUN_NOTES]=RUN_DRUMS; p[RUN_ACCENT]=100;
    plain.pad_count[0]=3;
    for (int i=0; i<3; i++) plain.pads[0][i]=10+i;
    begin(&plain); run(20*RATE,64);
    int seen=0, low=100, high=0;
    for (int i=0; i<notes; i++) {
        seen|=1<<(heard[i].step.instrument-10);
        if (heard[i].step.level<low) low=heard[i].step.level;
        if (heard[i].step.level>high) high=heard[i].step.level;
    }
    assert(seen==7 && low==50 && high>90);
    dry=false;
    puts("Marbles: exact period and shares in 160 runs, ten against the rule, late entry, stick and drums passed");
}

// Follows one table. Checks the balls all the time, returns the breaks.
static int table_run(int seconds, double *longest) {
    const Scene *s=&e.generator[0].scene;
    int breaks=0, number=0, bar=bar_units(&plain)<<plain.source[0].param[CUE_NEXT];
    bool rolling=false;
    double since=0, before=0;
    for (int i=0; i<seconds*RATE/64; i++) {
        run(64,64);
        const Generator *g=e.generator;
        double power=0;
        for (int k=0; k<g->cue.number; k++) {
            assert(g->cue.x[k]>=CUE_RADIUS-1e-9 && g->cue.x[k]<=2-CUE_RADIUS+1e-9);
            assert(g->cue.y[k]>=CUE_RADIUS-1e-9 && g->cue.y[k]<=1-CUE_RADIUS+1e-9);
            power+=g->cue.vx[k]*g->cue.vx[k]+g->cue.vy[k]*g->cue.vy[k];
        }
        if (s->cue.number!=number) {
            number=s->cue.number;
            breaks++;
            assert((e.tempo_clock-1)%bar<64u*plain.bpm);
            since=0;
        } else if (rolling) assert(power<=before+1e-9); // Collisions never add energy
        before=power;
        since+=64./RATE;
        if (!s->cue.rolling) {
            assert(!power);
            if (rolling && longest) *longest=fmax(*longest,since);
        }
        rolling=s->cue.rolling;
    }
    return breaks;
}

static void billiards(void) {
    dry=true;
    double longest=0;
    int least=1<<30, most=0, silent=0;
    for (int i=0; i<100; i++) {
        int *p=only(BILLIARDS);
        p[CUE_SHOT]=i; p[CUE_BALLS]=3+i%8; p[CUE_LAYOUT]=i%3; p[CUE_CHANGE]=1;
        p[CUE_AIM]=(i*17)%91-45; p[CUE_POWER]=(i*37)%101; p[CUE_ROLL]=(i*53)%101; p[CUE_RAILS]=(i*29)%101;
        p[CUE_NEXT]=i%3;
        double x[CUE_MAX], y[CUE_MAX];
        cue_rack(&plain,0,i,x,y);
        for (int a=0; a<p[CUE_BALLS]; a++) for (int b=0; b<a; b++) assert(hypot(x[a]-x[b],y[a]-y[b])>1.9*CUE_RADIUS);
        begin(&plain);
        int breaks=table_run(45,&longest);
        assert(breaks>=2);
        silent+=notes<breaks;
        if (notes<least) least=notes;
        if (notes>most) most=notes;
        for (int j=0; j<notes; j++) assert(heard[j].clock%STEP_UNITS<2u*plain.bpm);
    }
    printf("100 tables, 45 seconds each: %d to %d notes, longest break %.1f s\n",least,most,longest);
    // A soft shot past every ball between silent cushions has no notes.
    assert(longest<20 && silent<=2);

    // The same break is the same line of notes. A new one each time is not.
    for (int change=0; change<2; change++) {
        int *p=only(BILLIARDS);
        p[CUE_CHANGE]=change;
        plain.bpm=120;
        begin(&plain);
        int at[4]={0}, breaks=0;
        for (int i=0; i<40*RATE/64 && breaks<3; i++) {
            int number=e.generator[0].scene.cue.number, before=notes;
            run(64,64);
            if (e.generator[0].scene.cue.number!=number) at[breaks++]=before;
        }
        assert(breaks==3);
        int n=at[1]-at[0], equal=n==at[2]-at[1];
        for (int i=0; equal && i<n; i++) equal=heard[at[0]+i].step.note==heard[at[1]+i].step.note &&
                                               abs(heard[at[0]+i].step.level-heard[at[1]+i].step.level)<=1;
        assert(n>8 && equal==!change);
    }
    // Harder is louder, the ball gives the note, and quiet cushions are quiet.
    int loud[2], count[2];
    for (int i=0; i<2; i++) {
        int *p=only(BILLIARDS);
        p[CUE_POWER]=100*i; p[CUE_GRID]=FREE;
        begin(&plain); run(3*RATE,64);
        loud[i]=0;
        for (int j=0; j<notes; j++) {
            bool ball=false;
            for (int k=0; k<p[CUE_BALLS]; k++) ball|=heard[j].step.note==cue_note(&plain,0,k,p[CUE_BALLS]);
            assert(ball);
            if (heard[j].step.level>loud[i]) loud[i]=heard[j].step.level;
        }
        p[CUE_RAILS]=100*i; p[CUE_POWER]=80;
        begin(&plain); run(3*RATE,64);
        count[i]=notes;
    }
    assert(loud[1]>loud[0]+5 && count[1]>count[0]);

    // The stick aims the next break, also after it was let go, and only that one.
    int *p=only(BILLIARDS);
    begin(&plain); run(RATE,64);
    const Scene *s=&e.generator[0].scene;
    assert(s->cue.rolling && !s->cue.armed);
    steer(PAD_RANGE,-PAD_RANGE/2); run(RATE/4,64);
    steer(PAD_RANGE/3,0); run(RATE/50,64); // The thumb on its way back
    steer(0,0); run(RATE/4,64);
    assert(s->cue.armed && e.generator[0].cue.aim==1 && e.generator[0].cue.power<-.4f);
    assert(fabsf(s->cue.power-(p[CUE_POWER]*.01f-.6f*31/63))<1e-4f);
    int number=s->cue.number;
    while (s->cue.number==number) run(64,64);
    double angle=atan2(e.generator[0].cue.vy[0],e.generator[0].cue.vx[0]);
    assert(fabs(remainder(angle-e.generator[0].cue.line-PI/4,2*PI))<.01 && !s->cue.armed);
    while (s->cue.number==number+1) run(64,64);
    angle=atan2(e.generator[0].cue.vy[0],e.generator[0].cue.vx[0]);
    assert(fabs(remainder(angle-e.generator[0].cue.line,2*PI))<.01);
    dry=false;
    puts("Billiards: breaks on the bar, energy, repeats, loudness, cushions and aim passed");
}

static float wave(void) {
    float most=0;
    for (int j=0; j<SKIN_SIZE+2; j++) for (int i=0; i<SKIN_SIZE+2; i++) {
        float a=e.generator[0].skin.u[j][i];
        assert(isfinite(a) && (!a || fpclassify(a)==FP_NORMAL));
        // The rim and the corners outside it stay still.
        if (hypot(i-9,j-9)>8.6) assert(!a);
        most=fmaxf(most,fabsf(a));
    }
    return most;
}

// What the grid keeps exactly without damping: speeds squared, plus the slopes
// now times the slopes a step before.
static double energy(void) {
    const Generator *g=e.generator;
    double steps=plain.source[0].param[SKIN_CROSS]*4.*STEP_UNITS/(track_rate(&plain,0)*(double)plain.bpm*2*CONTROL);
    double speed=fmin(.67,(SKIN_SIZE-1)/steps), sum=0;
    for (int j=0; j<=SKIN_SIZE; j++) for (int i=0; i<=SKIN_SIZE; i++) {
        double u=g->skin.u[j][i], v=g->skin.v[j][i], old=u-v;
        sum+=v*v;
        for (int k=0; k<2; k++) {
            double a=g->skin.u[j+k][i+!k], b=a-g->skin.v[j+k][i+!k];
            sum+=speed*speed*(a-u)*(b-old);
        }
    }
    return sum;
}

static void skin(void) {
    dry=true;
    // One blow in the middle of a ring: all markers together, the later the
    // slower the wave, and back from the rim after that.
    double when[2];
    for (int slow=0; slow<2; slow++) {
        int *p=only(DRUM_SKIN);
        plain.bpm=120;
        p[SKIN_EVERY]=32; p[SKIN_SPOT]=p[SKIN_WANDER]=0; p[SKIN_LAYOUT]=MARKS_RING; p[SKIN_MARKS]=4;
        p[SKIN_CROSS]=slow ? 16 : 8; p[SKIN_GRID]=FREE; p[SKIN_RING]=80;
        begin(&plain); run(3*RATE,64);
        assert(notes>=8);
        for (int i=1; i<4; i++) assert(heard[i].frame-heard[0].frame<RATE/60);
        when[slow]=heard[0].clock/(double)STEP_UNITS;
        // .6 of the way from the middle to the rim, that is .3 of a crossing.
        assert(fabs(when[slow]/p[SKIN_CROSS]-.3)<.1);
        assert(heard[4].frame>heard[0].frame+RATE/20);
    }
    assert(fabs(when[1]/when[0]-2)<.15);
    // The same at another tempo and speed: the wave keeps to the music.
    int *p=plain.source[0].param;
    plain.bpm=60; p[SKIN_CROSS]=8;
    begin(&plain); run(2*RATE,64);
    assert(fabs(heard[0].clock/(double)STEP_UNITS/when[0]-1)<.05);

    // Stable at every corner of the settings: a skin that nobody strikes any
    // more only gets quieter, and in the end it is still.
    int tried=0;
    float highest=0;
    for (int corner=0; corner<32; corner++) {
        p=only(DRUM_SKIN);
        plain.bpm=corner&1 ? 300 : 40;
        plain.feel[0].speed=corner&2 ? QUAD_RATE : QUARTER_RATE;
        p[SKIN_CROSS]=corner&4 ? 2 : 32; p[SKIN_RING]=corner&8 ? 100 : 0;
        p[SKIN_SPOT]=p[SKIN_WANDER]=p[SKIN_FORCE]=corner&16 ? 100 : 10; p[SKIN_EVERY]=1;
        begin(&plain);
        for (int i=0; i<40; i++) { run(RATE/8,512); highest=fmaxf(highest,wave()); }
        // Silence: strike by a track that has no notes.
        plain.source[0].param[SKIN_FROM]=2;
        assert(enqueue(&q,(Command){.type=SYNC,.phrase=EMPTY,.id=1},&plain));
        process_commands(&q,&e);
        double last=1e9;
        for (int i=0; i<200; i++) {
            run(480,480);
            wave();
            double now=energy();
            assert(now<=last*1.0001+1e-6);
            last=now;
        }
        if (!(corner&8) && corner&2 && corner&1) assert(!e.generator[0].skin.moving && !wave());
        tried++;
    }
    printf("Skin stable in %d corners of its settings, highest wave %.2f\n",tried,highest);
    assert(highest<=4);

    // Another track strikes, muted or not. A disabled one does not, and a
    // track cannot strike itself.
    int hits[4];
    for (int i=0; i<4; i++) {
        p=only(DRUM_SKIN);
        plain.bpm=120;
        plain.enabled=i==2 ? 1 : 3;
        p[SKIN_FROM]=2;
        for (int k=0; k<4; k++) plain.phrase[0][4*k][0]=make_step(60,1,i==3 ? 40 : 90,GATE,TICKS,0);
        plain.phrase[0][0][1]=make_step(64,1,30,GATE,TICKS,0); // A chord is one blow
        plain.order[0][1]=0; plain.chain[0][0]=0;
        begin(&plain);
        if (i==1) e.bus.live.mute=2;
        run(4*RATE-100,64);
        hits[i]=e.generator[0].scene.skin.strikes;
        if (i<2) assert(hits[i]==8 && notes>8);
    }
    assert(!hits[2] && hits[3]==8);
    p=only(DRUM_SKIN);
    begin(&plain); run(8*RATE,64); int n=keep();
    p[SKIN_FROM]=1;
    begin(&plain); run(8*RATE,64);
    assert(same(n) && n>10);

    // The stick strikes once where it points and moves the clock's blows there.
    p=only(DRUM_SKIN);
    p[SKIN_FROM]=2;
    begin(&plain); run(RATE/2,64);
    const Scene *s=&e.generator[0].scene;
    assert(!s->skin.strikes);
    steer(-45,30); run(RATE/2,64);
    assert(s->skin.strikes==1 && s->skin.held && fabsf(s->skin.x+45/63.f)<.01f && fabsf(s->skin.y+30/63.f)<.01f);
    steer(0,0); run(RATE/4,64);
    assert(s->skin.strikes==1 && !s->skin.held);
    steer(20,0); run(RATE/4,64);
    assert(s->skin.strikes==2);
    p[SKIN_FROM]=SKIN_CLOCK; p[SKIN_WANDER]=60; p[SKIN_EVERY]=2;
    begin(&plain); steer(40,-20); run(RATE,64);
    for (int i=0; i<20; i++) { run(RATE/20,64); assert(fabsf(s->skin.x-40/63.f)<.01f && fabsf(s->skin.y-20/63.f)<.01f); }

    // Markers keep their distance and lie on the skin.
    for (int layout=0; layout<4; layout++) for (int k=2; k<=MARKS; k++) for (int seed=0; seed<30; seed++) {
        float mark[MARKS][2];
        p=only(DRUM_SKIN);
        plain.seed=seed;
        p[SKIN_LAYOUT]=layout; p[SKIN_MARKS]=k;
        skin_marks(&plain,0,mark);
        for (int i=0; i<k; i++) {
            assert(hypot(mark[i][0],mark[i][1])<.86);
            for (int j=0; j<i; j++) assert(hypot(mark[i][0]-mark[j][0],mark[i][1]-mark[j][1])>.15);
        }
    }
    dry=false;
    puts("Drum skin: travel time, tempo, stability, strikes by clock, track and stick, markers passed");
}

// Disabled tracks cost nothing, muted ones go on, edits keep the beat.
static void tracks(void) {
    for (int type=MARBLES; type<=DRUM_SKIN; type++) {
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
        for (int f=RUN_ROWS; f<=SKIN_HOLD; f++) p[f]=source_max[f];
        begin(&plain); run(5*RATE,64);
        assert(same(n));
        for (int i=0; i<GAME_SIGNALS; i++) assert(!e.input[game_base(0)+i]);
    }
    puts("Muted, disabled and other tools passed");
}

// Eleven minutes of each tool with everything at one end, then the other,
// then at random and changed while it plays.
static void long_run(int type) {
    const int first_of[]={RUN_ROWS,CUE_BALLS,SKIN_FROM,SKIN_HOLD+1};
    int from=first_of[type-MARBLES], to=first_of[type-MARBLES+1], busiest=0, total=0;
    uint32_t luck=type;
    for (int mode=0; mode<3; mode++) {
        int *p=only(type);
        plain.bpm=mode ? 240 : 40;
        plain.feel[0].speed=mode ? QUAD_RATE : QUARTER_RATE;
        for (int f=from; f<to; f++) p[f]=mode ? source_max[f] : source_min[f];
        if (type==DRUM_SKIN && mode==1) p[SKIN_FROM]=SKIN_CLOCK, p[SKIN_EVERY]=1; // The busiest end
        if (type==MARBLES && mode==1) p[RUN_EVERY]=1;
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
                enqueue(&q,(Command){.type=SYNC,.phrase=EMPTY,.id=1},&plain);
                process_commands(&q,&e);
                steer((int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE,(int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE);
            }
            int before=notes;
            run(RATE,512);
            if (type==DRUM_SKIN) assert(wave()<=4);
            if (notes-before>busiest) busiest=notes-before;
            for (int i=0; i<GAME_SIGNALS; i++) {
                float x=e.input[game_base(0)+i];
                assert(x>=0 && x<=1);
            }
        }
        total+=notes;
        notes=0;
    }
    dry=false;
    printf("%s: 11 minutes at the limits and with live edits, %d notes, busiest second %d\n",
           (const char *[]){"MARBLES","BILLIARDS","DRUM SKIN"}[type-MARBLES],total,busiest);
    assert(busiest<=(type==MARBLES ? 7*32 : type==BILLIARDS ? 17*CUE_MAX : 17*MARKS));
}

static void format(void) {
    char error[96];
    song_init(&plain);
    for (int i=0; i<3; i++) {
        int *p=plain.source[i].param;
        p[SOURCE_TYPE]=MARBLES+i;
        for (int f=RUN_ROWS; f<=SKIN_HOLD; f++) p[f]=i&1 ? source_min[f] : source_max[f];
        for (int k=0; k<2; k++) {
            int *r=plain.mod[2*i+k];
            r[FROM]=game_base(i)+2*i+k; r[TARGET]=i; r[DEST]=MOD_PAN; r[AMOUNT]=20;
        }
    }
    assert(song_save(&plain,"build/games-round.tfly") && song_load(&loaded,"build/games-round.tfly",error,sizeof error));
    for (int i=0; i<3; i++) assert(!memcmp(plain.source[i].param,loaded.source[i].param,sizeof plain.source[i].param));
    assert(!memcmp(plain.mod,loaded.mod,sizeof plain.mod));
    // A song without these tools has no line of theirs.
    song_init(&plain);
    assert(song_save(&plain,"build/games-round.tfly"));
    FILE *f=fopen("build/games-round.tfly","r");
    char line[4096];
    while (fgets(line,sizeof line,f)) assert(!strstr(line,"#tf-game"));
    fclose(f);
    remove("build/games-round.tfly");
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
    int count[TRACKS]={0}, breaks=0, strikes=0;
    for (int i=0; i<length; i+=64) {
        int number=e.generator[2].scene.cue.number, blows=e.generator[3].scene.skin.strikes;
        engine_render(&e,audio+2*i,length-i<64 ? length-i : 64);
        breaks+=e.generator[2].scene.cue.number>number;
        strikes+=e.generator[3].scene.skin.strikes>blows;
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
    printf("  longest silence %.2f s, %d breaks, %d blows on the skin\n",longest/(double)RATE,breaks,strikes);
    double loud=lufs(0,length);
    assert(loud>-17 && loud<-12 && longest<RATE/2);
    assert(count[0]>40 && count[2]>40 && count[3]>40 && breaks>=8 && strikes>=150);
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
    for (int type=MARBLES; type<=DRUM_SKIN; type++) seeds(type);
    marbles();
    billiards();
    skin();
    tracks();
    format();
    for (int type=MARBLES; type<=DRUM_SKIN; type++) long_run(type);
    example(argv[1]);
}
