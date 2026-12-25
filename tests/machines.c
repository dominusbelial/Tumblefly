// SPDX-License-Identifier: GPL-3.0-or-later
// GEARS, PINBALL and PLANT: exact wheels, a ball that stays on its table, a
// plant that grows by its rule, the sticks, long runs and the example song.
//   machines-test app/songs/machines.tfly
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX=95*RATE, HOP=RATE/10, NOTES=60000 };
static float audio[2*MAX];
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
    plain.seed=75;
    plain.source[0].param[SOURCE_TYPE]=type;
    return plain.source[0].param;
}

static void steer(int axis, int value) {
    e.pads_active=true;
    e.pad[0].live=value ? pad_set(PAD_STEER,axis,value) : 0;
}

static int keep(void) { memcpy(first,heard,notes*sizeof *heard); return notes; }
static bool same(int n) { return n==notes && !memcmp(first,heard,n*sizeof *heard); }

static void seeds(int type) {
    // One seed, one figure in every block size. Another seed, another figure.
    int *p=only(type);
    if (type==PLANT) p[PLANT_GROW]=1;
    begin(&plain); run(20*RATE,256);
    int n=keep();
    assert(n>40);
    for (int i=0; i<3; i++) { begin(&plain); run(20*RATE,(int[]){1,64,509}[i]); assert(same(n)); }
    plain.seed++;
    begin(&plain); run(20*RATE,256);
    // The ratios of the wheels are the setting. There is no luck in them.
    assert(type==GEARS ? same(n) : !same(n));
    if (type==GEARS) return;
    plain.seed--;
    p[type==PINBALL ? PIN_TABLE : PLANT_SEED]++;
    begin(&plain); run(20*RATE,256);
    assert(!same(n));
}

// Every hit of every wheel against plain division, from the first to the
// last tooth of the time asked for.
static void ratios(const int *teeth, int wheels, int rate, int speed, int seconds) {
    int *p=only(GEARS);
    plain.bpm=240;
    plain.feel[0].speed=speed;
    p[GEAR_WHEELS]=wheels;
    p[GEAR_RATE]=rate;
    memcpy(p+GEAR_TEETH,teeth,wheels*sizeof *teeth);
    dry=true;
    begin(&plain); run(seconds*RATE,512);
    dry=false;
    int unit=grid_units[rate]*4/track_rate(&plain,0), at=0;
    for (int line=0; (uint64_t)line*unit+240<e.tempo_clock; line++) {
        int count=0;
        for (int i=0; i<wheels; i++) count+=!(line%teeth[i]);
        for (int i=0; i<wheels; i++) if (!(line%teeth[i])) {
            const Heard *h=heard+at++;
            assert(at<=notes && h->clock>=(uint64_t)line*unit && h->clock-(uint64_t)line*unit<240);
            assert(h->step.note==snap_note(&plain,scale_note(&plain,p[GEAR_NOTE+i])));
            assert(h->step.level==100-(int)lroundf(.4f*p[GEAR_ACCENT]*(wheels-count)/(wheels-1)));
        }
    }
    assert(notes-at<=wheels);
}

static void gears(void) {
    const int set[][WHEELS]={{3,5,7,8},{3,4,5,6},{16,16,16,16},{3,3,3,3},{13,11,16,15}};
    for (int i=0; i<5; i++) ratios(set[i],WHEELS,GRID_16,NORMAL_RATE,60);
    for (int n=2; n<=WHEELS; n++) for (int rate=0; rate<FIGHT_GRIDS; rate++) ratios(set[0],n,rate,NORMAL_RATE,20);
    ratios(set[0],WHEELS,GRID_16,NORMAL_RATE,160); // Three whole cycles

    // The picture says when all wheels meet, and they do.
    int *p=only(GEARS);
    assert(gear_cycle(p)==840 && gear_bars(&plain,0,840)==52.5);
    begin(&plain);
    dry=true;
    double due=0;
    for (int i=0; i<130*RATE/256; i++) {
        int before=notes;
        run(256,256);
        const Scene *s=&e.generator[0].scene;
        int left=gear_meeting(p,s->gears.tooth);
        assert(left>0 && left<=840);
        double at=e.tempo_clock/(double)STEP_UNITS+left;
        if (!due) due=at;
        if (notes-before==WHEELS) due=at;
        assert(fabs(at-due)<1.01 || notes==before);
        for (int k=0; k<WHEELS; k++) assert(s->gears.turn[k]>=0 && s->gears.turn[k]<=1);
    }
    dry=false;
    const int apart[]={1,0,0,0};
    int even[SETTINGS];
    memcpy(even,p,sizeof even);
    even[GEAR_WHEELS]=2; even[GEAR_TEETH]=4; even[GEAR_TEETH+1]=6;
    assert(gear_cycle(even)==12 && !gear_meeting(even,apart) && gear_meeting(even,(int[]){0,0,0,0})==12);
    assert(gear_meeting(even,(int[]){2,4,0,0})==2);

    // A held wheel is silent and comes back late by what it missed.
    p=only(GEARS);
    p[GEAR_WHEELS]=2; p[GEAR_TEETH]=3; p[GEAR_TEETH+1]=4;
    int low=scale_note(&plain,p[GEAR_NOTE+1]), high=scale_note(&plain,p[GEAR_NOTE]);
    begin(&plain); run(2*RATE,64);
    steer(0,-PAD_RANGE); run(RATE/4,64);
    assert(e.generator[0].scene.gears.held==0);
    notes=0; run(2*RATE,64);
    assert(notes>=3);
    for (int i=0; i<notes; i++) assert(heard[i].step.note==low);
    steer(0,PAD_RANGE); run(RATE/4,64);
    notes=0; run(2*RATE,64);
    assert(notes>=3);
    for (int i=0; i<notes; i++) assert(heard[i].step.note==high);
    steer(0,0); run(RATE/2,64);
    assert(e.generator[0].scene.gears.held==EMPTY && e.generator[0].gears.slip[0]>10 && e.generator[0].gears.slip[1]>10);
    notes=0; run(4*RATE,64);
    for (int i=1; i<notes; i++) if (heard[i].step.note==high && heard[i-1].step.note==high)
        assert(heard[i].clock/STEP_UNITS-heard[i-1].clock/STEP_UNITS==3);

    // Up: twice the teeth for one bar. Down: back by the bar just played.
    for (int way=1; way>=-1; way-=2) {
        p=only(GEARS);
        plain.bpm=120;
        begin(&plain); run(2*RATE+100,64);
        int64_t from=e.generator[0].gears.tooth;
        assert(from==16);
        steer(1,way*PAD_RANGE); run(RATE,64);
        assert(e.generator[0].scene.gears.push==way);
        steer(1,0); run(3*RATE,64);
        assert(!e.generator[0].scene.gears.push);
        assert(e.generator[0].gears.tooth==from+(way>0 ? 32+16 : -16+16));
    }
    // Four drums from the kit of the track.
    p=only(GEARS);
    p[GEAR_DRUMS]=1;
    plain.pad_count[0]=3;
    for (int i=0; i<3; i++) plain.pads[0][i]=10+i;
    begin(&plain); run(RATE/4,64);
    assert(notes==4);
    for (int i=0; i<4; i++) assert(heard[i].step.instrument==(i<3 ? 10+i : 0));
    puts("Wheels: exact ratios on six grids, three whole cycles, the meeting, hold, push, reverse and drums passed");
}

// One table for a while. Returns the balls. The robot plays unless a stick does.
static int table_run(int seconds, int *most, int *tilts, double *lowest) {
    const Scene *s=&e.generator[0].scene;
    int balls=0, still=0;
    bool live=false, tilt=false;
    const int beat=4*STEP_UNITS;
    for (int i=0; i<seconds*RATE/64; i++) {
        int before=notes;
        run(64,64);
        const Generator *g=e.generator;
        assert(s->pin.x>=0 && s->pin.x<=1 && s->pin.y>=0 && s->pin.y<=PIN_LENGTH+.02);
        assert(hypot(g->pin.vx,g->pin.vy)<12);
        const float *in=e.input+machine_base(0);
        assert(in[PIN_HEIGHT]>=0 && in[PIN_HEIGHT]<=1 && in[PIN_RUSH]>=0 && in[PIN_RUSH]<=1);
        if (s->pin.live && !live) {
            balls++;
            // The ball starts on a beat, with its call.
            assert((e.tempo_clock-1)%beat<64u*plain.bpm);
            assert(notes>before || !(plain.source[0].param[PIN_CALL]&CALL_LAUNCH));
        }
        if (s->pin.tilt && !tilt && tilts) ++*tilts;
        still=s->pin.live && notes==before ? still+1 : 0;
        if (most && still>*most) *most=still;
        if (lowest && s->pin.live) *lowest=fmax(*lowest,s->pin.y);
        live=s->pin.live; tilt=s->pin.tilt;
    }
    return balls;
}

static void pinball(void) {
    // Every table with every number of bumpers: balls in play, notes, drains.
    int least=1<<30, longest=0;
    for (int i=0; i<100; i++) {
        int *p=only(PINBALL);
        p[PIN_TABLE]=i;
        p[PIN_BUMPERS]=3+i%6;
        p[PIN_SLOPE]=37*i%101;
        p[PIN_KICK]=53*i%101;
        p[PIN_SKILL]=71*i%101;
        p[PIN_CALL]=i&3;
        PinTable a;
        pin_table(&plain,0,&a);
        assert(a.count==3+i%6);
        for (int j=0; j<a.count; j++) {
            assert(!j || a.y[j]<=a.y[j-1]);
            for (int k=0; k<j; k++) assert(hypot(a.x[j]-a.x[k],a.y[j]-a.y[k])>2*(PIN_BUMPER+PIN_BALL));
        }
        dry=true;
        begin(&plain);
        int balls=table_run(60,&longest,NULL,NULL);
        dry=false;
        // Even a flat table without kick or player has a tune.
        assert(balls>=3 && notes>=10);
        if (notes<least) least=notes;
        // Quantised blows sit on their line, or one sample behind it if they
        // happen right there.
        for (int j=0; j<notes; j++) assert(heard[j].clock%STEP_UNITS<2u*plain.bpm);
    }
    printf("100 tables, a minute each: at least %d notes, longest quiet ball %.1f s\n",least,longest*64./RATE);
    assert(longest<8*RATE/64);

    // Bumpers higher up are higher notes, slingshots are the loudest.
    int *p=only(PINBALL);
    p[PIN_CALL]=CALL_OFF; p[PIN_GRID]=FREE;
    dry=true;
    begin(&plain); table_run(60,NULL,NULL,NULL);
    int loud=0, seen=0;
    for (int i=0; i<notes; i++) {
        assert(heard[i].step.level<=100 && heard[i].step.level>=48);
        if (heard[i].step.level==100) loud++;
        seen+=heard[i].clock%STEP_UNITS>=(unsigned)plain.bpm;
    }
    assert(loud>3 && seen>notes/2);

    // Skill: a robot that never hits loses the ball sooner.
    int balls[2];
    for (int i=0; i<2; i++) {
        p=only(PINBALL);
        p[PIN_SKILL]=100*i;
        begin(&plain); balls[i]=table_run(120,NULL,NULL,NULL);
    }
    printf("Two minutes: %d balls without skill, %d with\n",balls[0],balls[1]);
    assert(balls[0]>balls[1]);
    // A shaken table ends the longest ball.
    p[PIN_LONGEST]=1; p[PIN_NEXT]=NEXT_TWO_BARS;
    int tilts=0;
    begin(&plain); table_run(60,NULL,&tilts,NULL);
    assert(tilts>2);
    // The next ball waits for the bar.
    for (int next=NEXT_BAR; next<=NEXT_TWO_BARS; next++) {
        p=only(PINBALL);
        p[PIN_NEXT]=next; p[PIN_CALL]=CALL_LAUNCH;
        begin(&plain);
        bool live=false;
        int starts=0;
        for (int i=0; i<60*RATE/64; i++) {
            run(64,64);
            bool now=e.generator[0].scene.pin.live;
            if (now && !live) { starts++; assert((e.tempo_clock-1)%(next*bar_units(&plain))<64u*plain.bpm); }
            live=now;
        }
        assert(starts>3);
    }

    // The sticks. Each one up is its own flipper, left and right work both.
    const struct { int axis, value, side; } way[]={{1,PAD_RANGE,0},{3,PAD_RANGE,1},{0,-PAD_RANGE,0},{0,PAD_RANGE,1},{2,-PAD_RANGE,0},{2,PAD_RANGE,1}};
    p=only(PINBALL);
    for (int i=0; i<6; i++) {
        begin(&plain); run(RATE/2,64);
        steer(way[i].axis,way[i].value); run(RATE/4,64);
        const Scene *s=&e.generator[0].scene;
        assert(s->pin.played && s->pin.flip[way[i].side]==1 && !s->pin.flip[!way[i].side]);
        steer(0,0); run(RATE/2,64);
        assert(!s->pin.flip[0] && !s->pin.flip[1]);
        // Hands off: the ball drains, one more passes, then the robot returns.
        int ball=s->pin.ball;
        for (int j=0; j<60*RATE/64 && s->pin.played; j++) run(64,64);
        assert(!s->pin.played && s->pin.ball>=ball+1 && s->pin.ball<=ball+2);
    }
    // The flippers move the ball, so a played table goes another way.
    begin(&plain); run(20*RATE,64);
    int n=keep();
    begin(&plain); e.pads_active=true;
    for (int i=0; i<40; i++) { steer(i&1 ? 1 : 3,i%4<2 ? PAD_RANGE : 0); run(RATE/2,64); }
    assert(!same(n));
    dry=false;
    puts("Table: starts on the beat, drains, tilt, note order, skill and both flippers passed");
}

static bool rises(const Plant *a) {
    for (int i=0; i<a->count; i++) {
        const Stem *b=a->stem+i;
        assert(b->parent<i && b->rank>=0 && b->rank<a->count);
        if (b->parent!=EMPTY) assert(a->stem[b->parent].rank<b->rank && b->depth-a->stem[b->parent].depth<=1);
    }
    return a->count>=3 && a->count<=PLANT_STEMS;
}

static int imax(int a, int b) { return a>b ? a : b; }

// Largest interval between two notes in a row, up or down.
static int widest(void) {
    int wide=0;
    for (int i=1; i<notes; i++) wide=imax(wide,abs(heard[i].step.note-heard[i-1].step.note));
    return wide;
}

static void plant(void) {
    static Plant a, b;
    for (int rule=0; rule<PLANT_RULES; rule++) for (int order=2; order<=4; order++) for (int seed=0; seed<20; seed++) {
        int *p=only(PLANT);
        p[PLANT_RULE]=rule; p[PLANT_ORDER]=order; p[PLANT_SEED]=seed; p[PLANT_CHANGE]=seed*5;
        plant_build(&plain,0,seed%3,&a);
        assert(rises(&a) && a.deepest>0 && a.deepest<order);
        int lines=plant_lines(&plain,0,a.count);
        assert(lines>=a.count && lines<=4*PLANT_STEMS);
        // Without changes a branch is a copy: the same rule position, the same step.
        p[PLANT_CHANGE]=0;
        plant_build(&plain,0,0,&a);
        p[PLANT_SEED]++;
        plant_build(&plain,0,0,&b);
        assert(a.count==b.count);
        for (int i=0; i<a.count; i++) assert(a.stem[i].parent==b.stem[i].parent && a.stem[i].turn==b.stem[i].turn);
    }
    // Growth: more notes in every pass, then the same phrase again and again.
    int *p=only(PLANT);
    plain.bpm=120;
    p[PLANT_THEN]=GROWN_HOLD;
    plant_build(&plain,0,0,&a);
    int lines=plant_lines(&plain,0,a.count), pass=lines*RATE/8, last=0;
    begin(&plain);
    dry=true;
    for (int i=0; i<8*16/lines; i++) {
        notes=0; run(pass,64);
        assert(notes>=last && notes<=a.count);
        last=notes;
    }
    notes=0; run(pass,64);
    int full=keep();
    assert(full>=a.count/2 && full>last/2 && e.generator[0].scene.plant.grown==1);
    for (int i=0; i<3; i++) {
        notes=0; run(pass,64);
        assert(notes==full);
        for (int j=0; j<full; j++) assert(heard[j].step.note==first[j].step.note);
    }
    // The stick bends the turns. The straight plant returns with the thumb.
    int wide[3];
    for (int i=0; i<3; i++) {
        steer(0,(1-i)*PAD_RANGE); run(RATE/2,64);
        notes=0; run(4*pass,64);
        wide[i]=widest();
    }
    printf("FERN: %d stems in %d steps, widest interval %d, bent %d and %d\n",a.count,lines,wide[1],wide[0],wide[2]);
    assert(wide[0]>wide[1] && wide[2]!=wide[0]);
    steer(0,0); run(RATE/2,64);
    run(pass-(int)(e.tempo_clock/120%pass),64);
    // One flick, one cut, and it grows back.
    assert(e.generator[0].scene.plant.grown==1);
    steer(1,PAD_RANGE); run(RATE/2,64);
    float left=e.generator[0].scene.plant.grown;
    assert(left>.3f && left<.45f && e.generator[0].growth.plant.count==a.count);
    steer(1,0); run(RATE/4,64);
    run(16*RATE,64);
    assert(e.generator[0].scene.plant.grown==1);

    // After the stay it is pruned, or a new seedling starts.
    for (int then=GROWN_PRUNE; then<=GROWN_AGAIN; then++) {
        p=only(PLANT);
        p[PLANT_GROW]=2; p[PLANT_STAY]=2; p[PLANT_THEN]=then;
        begin(&plain);
        float grown=0;
        int falls=0;
        for (int i=0; i<60*RATE/64; i++) {
            run(64,64);
            const Scene *s=&e.generator[0].scene;
            if (s->plant.grown<grown) {
                falls++;
                assert(grown==1 && fabsf(s->plant.grown-(then==GROWN_PRUNE ? .35f : 0))<.05f);
            }
            grown=s->plant.grown;
            for (int j=0; j<2; j++) assert(e.input[machine_base(0)+PLANT_GROWN+j]>=0 && e.input[machine_base(0)+PLANT_GROWN+j]<=1);
        }
        assert(falls>3 && e.generator[0].scene.plant.crop==(then==GROWN_AGAIN ? falls : 0));
    }
    dry=false;
    puts("Plant: five rules in four sizes, growth, hold, bend, both ways to prune and the next crop passed");
}

// Disabled tracks cost nothing, muted ones go on, edits keep the beat.
static void tracks(void) {
    for (int type=GEARS; type<=PLANT; type++) {
        int *p=only(type);
        if (type==PLANT) p[PLANT_GROW]=1;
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
        for (int f=GEAR_WHEELS; f<SETTINGS; f++) p[f]=source_max[f];
        begin(&plain); run(5*RATE,64);
        assert(same(n));
        for (int i=0; i<MACHINE_SIGNALS; i++) assert(!e.input[machine_base(0)+i]);
    }
    puts("Muted, disabled and other tools passed");
}

// Eleven minutes of each tool with everything at one end, then the other,
// then at random and changed while it plays.
static void long_run(int type) {
    int from=type==GEARS ? GEAR_WHEELS : type==PINBALL ? PIN_BUMPERS : PLANT_RULE;
    int to=type==GEARS ? PIN_BUMPERS : type==PINBALL ? PLANT_RULE : PLANT_SEED+1;
    int busiest=0, total=0;
    uint32_t luck=type;
    for (int mode=0; mode<3; mode++) {
        int *p=only(type);
        plain.bpm=mode ? 240 : 40;
        plain.feel[0].speed=mode ? QUAD_RATE : QUARTER_RATE;
        for (int f=from; f<to; f++) p[f]=mode ? source_max[f] : source_min[f];
        begin(&plain);
        dry=mode<2;
        for (int second=0; second<(mode<2 ? 220 : 240); second++) {
            if (mode==2) {
                int f=from+(random_word(&luck)>>8)%(to-from);
                plain.source[0].param[f]=source_min[f]+(random_word(&luck)>>8)%(source_max[f]-source_min[f]+1);
                plain.bpm=40+(random_word(&luck)>>8)%200;
                if (second%9==0) plain.rhythm.meter=(random_word(&luck)>>8)%METERS;
                if (second%5==0) plain.feel[0].speed=(random_word(&luck)>>8)%RATES;
                enqueue(&q,(Command){.type=SYNC,.phrase=EMPTY,.id=1},&plain);
                process_commands(&q,&e);
                steer((random_word(&luck)>>8)%4,(int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE);
            }
            int before=notes;
            run(RATE,512);
            if (notes-before>busiest) busiest=notes-before;
            for (int i=0; i<MACHINE_SIGNALS; i++) {
                float x=e.input[machine_base(0)+i];
                assert(x>=0 && x<=1);
            }
        }
        total+=notes;
    }
    dry=false;
    printf("%s: 11 minutes at the limits and with live edits, %d notes, busiest second %d\n",
           (const char *[]){"GEARS","PINBALL","PLANT"}[type-GEARS],total,busiest);
    assert(busiest<=(type==GEARS ? 4*32 : type==PINBALL ? 64 : 33));
}

static void format(void) {
    char error[96];
    song_init(&plain);
    for (int i=0; i<3; i++) {
        int *p=plain.source[i].param;
        p[SOURCE_TYPE]=GEARS+i;
        for (int f=GEAR_WHEELS; f<SETTINGS; f++) p[f]=i&1 ? source_min[f] : source_max[f];
        for (int k=0; k<2; k++) {
            int *r=plain.mod[2*i+k];
            r[FROM]=machine_base(i)+2*i+k; r[TARGET]=i; r[DEST]=MOD_PAN; r[AMOUNT]=20;
        }
    }
    assert(song_save(&plain,"build/machines-round.tfly") && song_load(&loaded,"build/machines-round.tfly",error,sizeof error));
    for (int i=0; i<3; i++) assert(!memcmp(plain.source[i].param,loaded.source[i].param,sizeof plain.source[i].param));
    assert(!memcmp(plain.mod,loaded.mod,sizeof plain.mod));
    // A song without these tools has no line of theirs.
    song_init(&plain);
    assert(song_save(&plain,"build/machines-round.tfly"));
    FILE *f=fopen("build/machines-round.tfly","r");
    char line[4096];
    while (fgets(line,sizeof line,f)) assert(!strstr(line,"#tf-machine"));
    fclose(f);
    remove("build/machines-round.tfly");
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
    int count[TRACKS]={0};
    float grown[2]={1,0};
    int crowd=0;
    for (int i=0; i<length; i+=64) {
        engine_render(&e,audio+2*i,length-i<64 ? length-i : 64);
        // The fern of the second scene grows through its first eight bars.
        const Generator *g=e.generator+3;
        int bar=(int)((int64_t)i*40/length);
        if (bar==7) grown[0]=fminf(grown[0],g->scene.plant.grown);
        if (bar==14) grown[1]=fmaxf(grown[1],g->scene.plant.grown);
        if (bar==14) crowd=g->growth.plant.count;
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
    printf("  longest silence %.2f s\n",longest/(double)RATE);
    printf("  fern from %.0f to %.0f %%, %d stems\n",100*grown[0],100*grown[1],crowd);
    assert(grown[0]<.3f && grown[1]>.95f && crowd==21);
    double loud=lufs(0,length);
    assert(loud>-17 && loud<-12 && longest<RATE/2);
    for (int t=0; t<4; t++) assert(count[t]>40);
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
    for (int type=GEARS; type<=PLANT; type++) seeds(type);
    gears();
    pinball();
    plant();
    tracks();
    format();
    for (int type=GEARS; type<=PLANT; type++) long_run(type);
    example(argv[1]);
}
