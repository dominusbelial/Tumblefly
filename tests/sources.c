// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include "../src/engine/midi_out.h"
#include <stdlib.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { BAR=RATE*240, EVENTS=4096 };
static Song song;
static Engine e;
typedef struct { uint64_t frame; Step step; } Event;
static Event logbook[EVENTS], reference[EVENTS];
static int events, streams[EVENTS];

// The test linker wraps the shared trigger so simultaneous notes and
// stolen voices still count, without adding hooks to the audio callback.
void __real_generate_note(Engine *, int, Step, int);
void __wrap_generate_note(Engine *engine, int track, Step note, int stream) {
    assert(events<EVENTS);
    streams[events]=stream;
    logbook[events++]=(Event){engine->frame,note};
    __real_generate_note(engine,track,note,stream);
    if (engine->song.harmony[track].follow==FOLLOW_CHORD) {
        // Check the pitch actually assigned, even on a simultaneous
        // collision whose lane will be taken again in the same frame.
        const Chord *c=current_chord(engine);
        assert(c && c->quality==MIN);
        int key=engine->song.root+c->degree;
        int k=0;
        while (k<VOICES && engine->voice[track][k].serial!=engine->serial) k++;
        assert(k<VOICES);
        int pitch=engine->voice[track][k].note;
        int interval=(pitch-key+144)%12;
        assert((unsigned)pitch<128 && (interval==0 || interval==3 || interval==7));
    }
}

#include "battle_list.h"

static int *setup(int type) {
    song_init(&song);
    song.enabled=1;
    song.seed=739;
    song.scale=DORIAN;
    song.bpm=137;
    song.instrument[7]=preset_sound(SUN_BELL);
    int *p=song.source[0].param;
    p[SOURCE_TYPE]=type; p[PATCH_ID]=7;
    if (type==BATTLE) battle_list(&song);
    if (type==PLANT) p[PLANT_GROW]=1;
    if (type==MARKOV) {
        p[LEARN_MODE]=IMPROVISE;
        p[TEMPERATURE]=65;
        for (int j=0; j<32; j++) learn_note(song.source,(j*j+5*j)%17,1,64+j);
    }
    return p;
}

static void start(void) {
    events=0;
    engine_init(&e,&song,NULL);
    engine_play(&e,0,0,EMPTY);
}

static void render(int frames, int block, float *dst) {
    float buf[2*509];
    while (frames) {
        int n=frames<block ? frames : block;
        engine_render(&e,dst ? dst : buf,n);
        if (dst) dst+=2*n;
        frames-=n;
    }
}

static void all_chords(void) {
    int notes=0;
    for (int type=TUMBLER; type<SOURCES; type++) {
        if (type==LOOP) continue;
        int *p=setup(type);
        p[N_BALLS]=4;
        p[TWIN]=1;
        song.root=127;
        song.progression=progressions[5]; // i, iv, v
        song.harmony[0].follow=FOLLOW_CHORD;
        start();
        render(RATE*7,317,NULL);
        assert(events && events==(int)e.serial && !e.chord);
        notes+=events;
    }
    printf("CHORD on all generators, %d rendered attacks over a minor progression passed\n",notes);
}

static void all_scales(void) {
    unsigned total=0;
    for (int type=0; type<SOURCES; type++) if (type!=LOOP) for (int i=0; i<SCALES; i++) {
        int *p=setup(type);
        song.scale=i;
        song.root=127;
        song.instrument[7]=default_instrument;
        p[LOCK]=1;
        p[N_SIDES]=SIDES; p[N_BALLS]=4; p[SPREAD]=4; p[TIMING]=SIXTEENTH;
        p[OCTAVES]=4; p[TWIN]=1; p[NOTE_SPREAD]=7; p[N_PLANETS]=PLANETS;
        p[N_BOBS]=BOBS; p[INTERVAL]=4; p[DEGREE]=24;
        song.order[0][0]=song.chain[0][0]=0;
        for (int j=0; j<STEPS; j++) song.phrase[0][j][0]=make_step(j*8,7,80,GATE,TICKS,0);
        start();
        for (int frame=0; frame<30*RATE; frame+=256) {
            events=0;
            render(256,256,NULL);
            for (int j=0; j<events; j++) {
                int note=logbook[j].step.note;
                assert((unsigned)note<128 && snap_note(&song,note)==note);
            }
            if (type==PHRASE_SOURCE) {
                int note=e.voice[0][0].note;
                assert((unsigned)note<128 && note==snap_note(&song,song.phrase[0][e.step][0].note));
            }
        }
        assert(e.serial && e.frame==30*RATE);
        total+=e.serial;
    }
    printf("%d sources x %d scales x 30 seconds, %u triggers in range and in scale passed\n",SOURCES-1,SCALES,total);

    // A collision queued before a preview must respect both the new
    // intervals and the new number of degrees per octave at playback.
    int *p=setup(TUMBLER);
    p[TIMING]=SIXTEENTH;
    start();
    e.generator[0].hit[0]=(WallHit){2,1,7,90};
    e.generator[0].pending=1;
    e.song.scale=IWATO;
    render(1,1,NULL);
    assert(events==1 && logbook[0].step.note==song.root+12+5);
}

static void repeat(int type, int mode) {
    static float pcm[2*RATE*6], other[2*RATE*6];
    int *p=setup(type);
    p[N_PLANETS]=PLANETS; p[PICKUPS]=4; p[SWING]=37; p[RATIO_SET]=mode;
    p[N_FLIES]=FLIES; p[FLASH_GRID]=mode%3;
    p[GENERATION]=0; p[RULE]=mode%3; p[NOTE_CAP]=VOICES;
    int source=type==ORRERY ? ALIGNMENT : type==FIREFLIES ? ORDER_PARAM : POPULATION;
    p[EXTREMES]=mode%2; p[SECOND_PAIR]=1;
    p[RAIN_GRID]=p[FLOCK_GRID]=mode%3; p[DROP_RATE]=33; p[N_BOIDS]=48; p[FLOCK_SPEED]=90;
    p[N_RINGS]=LOOPS; p[TIDE_MOON1]=1; p[TIDE_MOON2]=2; p[STORM_FAR]=2; p[STORM_BUILD]=8;
    const int signal[]={IN_PHASE,ENERGY,RIPPLE_ENERGY,COMPACTNESS,HIT_DENSITY};
    song.mod[0][FROM]=type==DNA ? dna_base(0) : type>=BAMBOO ? weather_base(0)+2*(type-BAMBOO) : type>=LIGHTNING ? nature_base(0)+2*(type-LIGHTNING) : type>=MARBLES ? game_base(0)+2*(type-MARBLES) : type>=GEARS ? machine_base(0)+2*(type-GEARS) : type==BATTLE ? battle_base(0)+FIGHT_HEAT : type>=PREDATOR_PREY ? duet_base(0)+2*(type-PREDATOR_PREY) :
                      type>=SPRING_CHAIN ? force_base(0)+2*(type-SPRING_CHAIN) :
                      type>=BOUNCING_BALL ? model_base(0)+2*(type-BOUNCING_BALL) :
                      type>=PENDULUMS ? motion_base(0)+signal[type-PENDULUMS] : signal_base(0)+source;
    song.mod[0][DEST]=MOD_PAN;
    song.mod[0][AMOUNT]=60;
    start();
    engine_record(&e,0,32,1);
    render(6*RATE,1,pcm);
    assert(events>10 && e.recording.count==32 && (type>=BOUNCING_BALL || e.mod[0][MOD_PAN]>0));
    int n=events;
    for (int i=0; i<n; i++) {
        const Step *f=&logbook[i].step;
        assert(f->note==snap_note(&song,f->note) && f->instrument==7);
        assert(f->level>0 && f->level<=100 && f->fx==GATE);
        int hold=type==BATTLE ? p[FIGHT_HOLD] : type==GEARS ? p[GEAR_HOLD] : type==PLANT ? p[PLANT_HOLD] :
                 type==MARBLES ? p[RUN_HOLD] : type==BILLIARDS ? p[CUE_HOLD] : type==DRUM_SKIN ? p[SKIN_HOLD] :
                 type==LIGHTNING ? p[BOLT_HOLD] : type==TIDES ? p[TIDE_HOLD] : type==SLIME ? p[SLIME_HOLD] : type==BAMBOO ? p[TUBE_HOLD] : 1;
        // Drops, thunder, a burst and a foghorn have lengths of their own.
        if (type==DNA) { assert(f->value>0 && f->value<=48); continue; }
        if (type>=SEASHORE) hold=f->value/TICKS;
        // The return stroke rings longer than the run.
        if (type==LIGHTNING && f->value!=hold*TICKS) hold=p[BOLT_RING];
        assert(type==BATTLE ? f->value>0 && f->value<=hold*TICKS && f->value%TICKS==0 : f->value==hold*TICKS);
        if (type==FIREFLIES && p[FLASH_GRID]) {
            unsigned units=RATE*15*p[FLASH_GRID];
            assert(logbook[i].frame*song.bpm%units<(unsigned)song.bpm);
        }
    }
    memcpy(reference,logbook,n*sizeof(Event));
    start();
    engine_record(&e,0,32,1);
    render(6*RATE,509,other);
    assert(!memcmp(pcm,other,sizeof pcm) && n==events && !memcmp(reference,logbook,n*sizeof(Event)));
    assert(song_insert(&song,&e.recording,0)==0);
    int notes=0;
    for (int i=0; i<32; i++) for (int j=0; j<VOICES; j++) {
        const Step *a=&song.phrase[i/STEPS][i%STEPS][j];
        assert(!memcmp(a,&e.recording.step[i][j],sizeof *a));
        if (a->note!=EMPTY) notes++;
    }
    assert(notes>0);
    p[SOURCE_TYPE]=PHRASE_SOURCE;
    start();
    render(6*RATE,137,NULL);
    assert(e.serial>=(unsigned)notes);
    printf("Source %d mode %d: %d frame-exact triggers, %d captured notes, PCM identical 1/509\n",type,mode,n,notes);
}

static void timing(void) {
    int *p=setup(ORRERY);
    enum { CHANGE=123457, END=8*BAR };
    start();
    render(CHANGE,127,NULL);
    e.bpm=91;
    render((END-CHANGE*137+90)/91,256,NULL);
    assert(events==8*(3+4+5));
    for (int i=0; i<3; i++) {
        int seen=0;
        for (int j=0; j<events; j++) if (logbook[j].step.note==scale_note(&song,2*i)) {
            int target=BAR/(3+i)*seen++;
            int frame=target<=CHANGE*137 ? (target+136)/137 : CHANGE+(target-CHANGE*137+90)/91;
            assert(logbook[j].frame==(unsigned)frame);
        }
        assert(seen==8*(3+i));
    }
    p[N_PLANETS]=1; p[PICKUPS]=4; p[SWING]=50; song.bpm=120;
    start(); render(96000,317,NULL);
    assert(events==12);
    for (int i=0; i<12; i++) assert(logbook[i].frame==(unsigned)(8000*i+4000*(i&1)));
    p[RATIO_SET]=GOLDEN;
    start(); render(96000,317,NULL);
    memcpy(reference,logbook,events*sizeof(Event));
    song.bpm=250;
    start(); render(96000,17,NULL);
    assert(events==4 && !memcmp(reference,logbook,events*sizeof(Event)));
    setup(ORRERY);
    song.enabled=0;
    start();
    int bar=(BAR+136)/137;
    render(bar-100,128,NULL);
    e.song.enabled=1;
    render(101,101,NULL);
    assert(events==3 && logbook[0].frame==(unsigned)bar);
    puts("Orrery 96 crossings over 8 bars, 137 to 91 BPM at frame 123457, four pickups, swing, free rate and reactivation passed");
}

static void synchrony(void) {
    int *p=setup(FIREFLIES);
    p[N_FLIES]=FLIES;
    p[FREQ_SPREAD]=100;
    double mean[3]={0};
    for (int k=0; k<3; k++) {
        p[COUPLING]=k==0 ? 0 : k==1 ? 32 : 100;
        start();
        for (int i=0; i<600; i++) {
            render(960,320,NULL);
            if (i>=200) mean[k]+=e.input[signal_base(0)+ORDER_PARAM]/400;
        }
    }
    printf("Fireflies mean order at coupling 0 / 32 / 100: %.4f / %.4f / %.4f\n",mean[0],mean[1],mean[2]);
    assert(mean[0]>0.06 && mean[0]<0.30 && mean[1]>mean[0]+0.2 && mean[2]>mean[1] && mean[2]>0.97);
    double old=e.generator[0].phase[0];
    Source before=e.song.source[0];
    e.song.source[0].param[SCATTER]++;
    generator_edit(&e,0,&before,false);
    render(64,64,NULL);
    assert(fabs(old-e.generator[0].phase[0])>0.02 && e.generator[0].scene.order<0.5f);
}

static void patterns(void) {
    uint8_t a[STEPS]={1,1}, b[STEPS]={0};
    a[15]=1;
    memcpy(b,a,STEPS);
    assert(life_evolve(a,CONWAY)==2 && a[0]==131 && !a[15] && !a[1]);
    assert(life_evolve(a,CONWAY)==2 && !memcmp(a,b,STEPS));
    int *p=setup(LIFE);
    p[PATTERN]=GLIDER;
    life_seed(&song,0,0,a);
    for (int i=0; i<4; i++) assert(life_evolve(a,CONWAY)==2);
    assert(a[7]==2 && a[8]==10 && a[9]==6);
    memset(a,0,STEPS); a[0]=a[15]=129;
    memcpy(b,a,STEPS);
    assert(!life_evolve(a,CONWAY) && !memcmp(a,b,STEPS));
    memset(a,0,STEPS); a[0]=a[2]=7;
    memcpy(b,a,STEPS);
    life_evolve(a,CONWAY); life_evolve(b,HIGHLIFE);
    assert(!(a[1]&2) && (b[1]&2));
    memset(a,0,STEPS); a[0]=a[1]=1;
    assert(life_evolve(a,SEEDS)==4 && a[0]==130 && a[1]==130);
    p[PATTERN]=MIRROR;
    life_seed(&song,0,0,a);
    for (int i=0; i<STEPS; i++) assert(a[i]==a[15-i]);
    p[PATTERN]=RANDOM_GRID;
    p[DRAWN]=1; p[GENERATION]=0;
    song.bpm=120;
    uint8_t *cells=song.source[0].cells;
    for (int still=0; still<2; still++) {
        cells[0]=still ? 3 : 1; cells[1]=still ? 3 : 0;
        start();
        render(6001,256,NULL);
        assert(e.generator[0].generation==1 && e.generator[0].scene.population>4);
        p[AUTO_SEED]=0;
        start();
        render(6001,256,NULL);
        assert(!e.generator[0].generation && e.generator[0].scene.population==4*still);
        p[AUTO_SEED]=1;
    }
    for (int rate=0; rate<=3; rate++) {
        p[GENERATION]=rate;
        start();
        render((rate ? 96000<<(rate-1) : 6000),256,NULL);
        assert(!e.generator[0].generation);
        render(1,1,NULL);
        assert(e.generator[0].generation==1);
    }
    memset(cells,255,STEPS);
    p[GENERATION]=1;
    for (int cap=1; cap<=VOICES; cap++) {
        p[NOTE_CAP]=cap;
        start();
        render(96000,123,NULL);
        assert(events==cap*STEPS);
        for (int i=0; i<events; i++) {
            assert(logbook[i].step.note==scale_note(&song,i%cap));
            assert(logbook[i].frame==(unsigned)(i/cap*6000));
        }
    }
    for (song.scale=0; song.scale<SCALES; song.scale++) for (song.root=0; song.root<128; song.root++) {
        int prev=-1;
        for (int j=0; j<LIFE_ROWS; j++) {
            int key=life_note(&song,j);
            assert(key>prev && key<=127 && key==snap_note(&song,key));
            prev=key;
        }
    }
    puts("Life pitches strictly ascending at all 128 roots in all scales passed");
    puts("Wrapped blinker and block, translated glider, HighLife, Seeds, symmetry, re-seed, periods, caps and pitch passed");
}

static void signals(void) {
    setup(ORRERY);
    song.source[0].param[N_PLANETS]=8;
    song.source[1].param[SOURCE_TYPE]=FIREFLIES;
    song.source[7].param[SOURCE_TYPE]=LIFE;
    song.source[7].param[GENERATION]=0;
    song.enabled=131;
    start();
    bool seen[SIGNALS]={0};
    for (int i=0; i<2000; i++) {
        render(CONTROL,CONTROL,NULL);
        for (int t=0; t<TRACKS; t++) for (int j=0; j<SIGNALS; j++) {
            float v=e.input[signal_base(t)+j];
            assert(v>=(j<ALIGNMENT ? -1 : 0) && v<=1);
            if (v) {
                assert(t==(j<=ALIGNMENT ? 0 : j<=MEAN_PHASE ? 1 : 7));
                seen[j]=true;
            }
        }
    }
    for (int j=0; j<SIGNALS; j++) assert(seen[j]);
    e.bus.live=(Performance){.mute=1,.solo=128};
    render(RATE,256,NULL);
    assert(!e.stem[0][0] && !e.stem[1][0] && e.generator[1].last_clock);
    e.song.enabled=0;
    uint64_t serial=e.serial;
    render(RATE,256,NULL);
    assert(e.serial==serial);
    for (int i=V5_INPUTS; i<INPUTS; i++) assert(!e.input[i]);
    for (int i=0; i<TRACKS; i++) assert(!e.generator[i].scene.type && !e.stem[i][0]);
    puts("All 22 signals active, bounded, track-local, mute/solo and disabled silence passed");
}

static void instruments(void) {
    Bank bank={0};
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    for (int type=ORRERY; type<SOURCES; type++) {
        if (type==LOOP) continue;
        int *p=setup(type);
        p[DRAWN]=1;
        p[TUBE_SOUNDS]=p[SEA_SOUNDS]=p[STORM_SOUNDS]=0; // Only what the instrument plays
        song.source[0].cells[0]=1;
        for (int i=0; i<TYPES; i++) {
            song.instrument[7]=default_instrument;
            song.instrument[7].param[TYPE]=i;
            start();
            e.bank=&bank;
            float pcm[512];
            float peak=0;
            for (int j=0; j<400 && !peak; j++) {
                engine_render(&e,pcm,256);
                for (int k=0; k<512; k++) {
                    assert(isfinite(pcm[k]));
                    peak=fmaxf(peak,fabsf(pcm[k]));
                }
            }
            assert(events && peak>0);
        }
    }
    bank_free(&bank);
    printf("All %d generator/instrument pairs produced finite nonzero audio\n",(SOURCES-ORRERY-1)*TYPES);
}

static void waves(void) {
    int *p=setup(PENDULUMS);
    p[N_BOBS]=BOBS;
    song.bpm=120;
    for (int cycle=0; cycle<=2; cycle++) {
        int bars=8<<cycle, frames=bars*(BAR/120);
        p[CYCLE]=cycle;
        start();
        render(1,1,NULL);
        assert(events==BOBS && e.generator[0].scene.order==1);
        render(frames/2,509,NULL);
        assert(e.generator[0].scene.order<1e-5);
        render(frames/2,509,NULL);
        assert(e.generator[0].scene.order==1);
        for (int i=0; i<BOBS; i++) {
            assert(!e.generator[0].scene.swing[i]);
            assert(logbook[events-BOBS+i].frame==(unsigned)frames);
            assert(logbook[events-BOBS+i].step.note==scale_note(&song,i*p[INTERVAL]));
        }
        assert(events==BOBS*(2*bars+BOBS));
    }
    p[CYCLE]=0; p[EXTREMES]=1;
    song.bpm=137;
    start();
    enum { CHANGE=123457 };
    render(CHANGE,509,NULL);
    e.bpm=91;
    render((8*BAR-CHANGE*137+90)/91,256,NULL);
    for (int i=0; i<BOBS; i++) {
        int k=0;
        for (int j=0; j<events; j++) if (logbook[j].step.note==scale_note(&song,i*p[INTERVAL])) {
            int div=4*(8+i);
            uint64_t target=((uint64_t)8*BAR*(2*k+1)+div-1)/div;
            uint64_t expected=target<=137*CHANGE ? (target+136)/137 : CHANGE+(target-137*CHANGE+90)/91;
            assert(logbook[j].frame==expected);
            k++;
        }
        assert(k==2*(8+i));
    }
    puts("Pendulums: all 16 realign at 8/16/32 bars, exact extreme crossings with tempo change");
}

static void chaos(void) {
    int *p=setup(DOUBLE_PENDULUM);
    p[SECOND_PAIR]=1;
    start();
    DoubleBob *z=e.generator[0].scene.pair;
    double initial=bob_energy(z[0],p), drift=0, separation=0;
    assert(fabs(z[0].b-z[1].b)<0.000011);
    for (int i=0; i<120*RATE/CONTROL; i++,e.frame+=CONTROL) {
        motion_control(&e,0);
        double energy=bob_energy(z[0],p);
        assert(isfinite(energy));
        drift=fmax(drift,fabs(energy/initial-1));
        if (i==20*RATE/CONTROL-1)
            separation=hypot(sin(z[0].b)-sin(z[1].b),cos(z[0].b)-cos(z[1].b));
    }
    printf("Double: peak relative drift %.9g over 120s, outer direction separation %.6f at 20s\n",drift,separation);
    assert(drift<1e-4 && separation>0.1);
    uint64_t next[2]={0};
    for (int i=0; i<events; i++) {
        int b=streams[i];
        assert((unsigned)b<2 && logbook[i].frame>=next[b]);
        next[b]=logbook[i].frame+RATE/p[NOTE_RATE];
    }
    assert(next[0] && next[1]);
    bool left=false, right=false;
    for (int k=0; k<VOICES; k++) {
        left|=e.voice[0][k].pan==-70;
        right|=e.voice[0][k].pan==70;
    }
    assert(left && right);
    double before=bob_energy(z[0],p);
    e.song.source[0].param[IMPULSE]++;
    generator_edit(&e,0,&song.source[0],false);
    assert(bob_energy(z[0],p)>before);
    e.song.source[0].param[FRICTION]=100;
    for (int i=0; i<10*RATE/CONTROL; i++,e.frame+=CONTROL) motion_control(&e,0);
    assert(bob_energy(z[0],p)<before*0.2);
}

static void showers(void) {
    int *p=setup(RAIN);
    p[N_STONES]=3; p[DROP_RATE]=20;
    start();
    Generator *g=e.generator;
    double mean=0, square=0;
    for (int second=0; second<400; second++) {
        int count=g->arrivals;
        for (int i=0; i<RATE/CONTROL; i++,e.frame+=CONTROL) motion_control(&e,0);
        count=g->arrivals-count;
        mean+=count/400.; square+=count*count/400.;
    }
    printf("Rain: %u drops over 400s, mean %.4f, variance %.4f\n",g->arrivals,mean,square-mean*mean);
    assert(fabs(mean-2)<0.25 && fabs(square-mean*mean-2)<0.55);
    p[RIPPLE_SPEED]=100;
    start();
    render(1,1,NULL);
    g->wait=100;
    g->scene.count=1;
    g->scene.wave[0]=(Ripple){0.19f,0.46f,0};
    render(RATE*2,256,NULL);
    assert(events==3);
    for (int i=0; i<3; i++) {
        int c=song.source[0].stone[i];
        double d=hypot((c%16+0.5)/8-0.19,(c/16+0.5)/8-0.46);
        int j=0;
        while (j<events && logbook[j].step.note!=scale_note(&song,5+i)) j++;
        assert(j<events && logbook[j].frame==CONTROL*(unsigned)ceil(d*RATE/CONTROL));
        assert(logbook[j].step.level==(int)(96/(1+2.05*d)));
    }
    p[RAIN_GRID]=2; p[DROP_RATE]=60;
    start();
    for (int i=1; i<=28; i++) {
        unsigned old=g->arrivals;
        unsigned frame=(i*RATE*30+song.bpm-1)/song.bpm;
        render(frame-e.frame,509,NULL);
        assert(g->arrivals==old);
        render(1,1,NULL);
    }
    assert(g->arrivals>15);
    puts("Rain: 3 isolated stone timings and distance velocities, eighth-grid drops passed");
}

static void bounds(void) {
    int *p=setup(SWARM);
    p[N_BOIDS]=BOIDS; p[FLOCK_SPEED]=100; p[BANDS]=8; p[ZONE_RATE]=5;
    for (int mode=0; mode<=2; mode++) {
        p[FLOCK_GRID]=mode; p[COHESION]=50*mode;
        start();
        for (int i=0; i<20*RATE/CONTROL; i++) {
            render(CONTROL,CONTROL,NULL);
            for (int j=0; j<BOIDS; j++) {
                Boid b=e.generator->scene.flock[j];
                assert(b.x>=0 && b.x<1 && b.y>=0 && b.y<1 && isfinite(b.vx) && isfinite(b.vy));
            }
        }
        assert(events>50);
        uint64_t next[128]={0};
        for (int i=0; i<events; i++) {
            int key=logbook[i].step.note;
            uint64_t frame=logbook[i].frame;
            assert(frame>=next[key]);
            next[key]=frame+RATE/5;
            if (mode) assert(frame*song.bpm%(RATE*15*mode)<(unsigned)song.bpm);
        }
    }
    puts("Swarm: 48 bounded boids, per-zone rate and free/16th/8th grids over 60 seconds passed");
}

static void euclidean(void) {
    for (int n=1; n<=32; n++) for (int k=0; k<=n; k++) for (int rot=0; rot<n; rot++) {
        bool reference[32]={0};
        // Place onset j at the next whole step after j*n/k.
        for (int j=0; j<k; j++) reference[((j*n+k-1)/k+rot)%n]=true;
        for (int j=0; j<n; j++) assert(euclidean_hit(j,n,k,rot)==reference[j]);
    }
    int *p=setup(RINGS);
    p[N_RINGS]=1; p[R_STEPS]=13; p[R_HITS]=5; p[ROTATION]=4;
    start();
    enum { CHANGE=123457 };
    render(CHANGE,256,NULL);
    e.bpm=91;
    render((8*BAR-CHANGE*137+90)/91,256,NULL);
    int hits=0;
    for (int i=0; i<128; i++) if (euclidean_hit(i%13,13,5,4)) {
        int target=i*RATE*15;
        int expected=target<=CHANGE*137 ? (target+136)/137 : CHANGE+(target-CHANGE*137+90)/91;
        assert(logbook[hits].frame==(unsigned)expected);
        assert(logbook[hits++].step.level==p[VELOCITY]+(i%13==4 ? p[ACCENT] : 0));
    }
    assert(hits==events);
    p[PROBABILITY]=0;
    start(); render(RATE,509,NULL);
    assert(!events);
    puts("Rings: every n, k and rotation through 32, 13-step phase across tempo change, accents and probability passed");
}

static void motion_signals(void) {
    char error[96];
    assert(song_load(&song,"app/songs/motion.tfly",error,sizeof error));
    song.source[4].param[N_RINGS]=LOOPS;
    start();
    bool seen[MOTION_SIGNALS]={0};
    for (int i=0; i<6*RATE/CONTROL; i++) {
        render(CONTROL,CONTROL,NULL);
        for (int t=0; t<TRACKS; t++) for (int j=0; j<MOTION_SIGNALS; j++) {
            float x=e.input[motion_base(t)+j];
            assert(x>=((j>=MEAN_ANGLE && j<=OUTER_SPEED) || j==HEADING ? -1 : 0) && x<=1);
            if (x) {
                assert(t==(j<INNER_SIN ? 0 : j<DROPLETS ? 1 : j<COMPACTNESS ? 2 : j<RING_PHASE ? 3 : 4));
                seen[j]=true;
            }
        }
    }
    for (int i=0; i<MOTION_SIGNALS; i++) assert(seen[i]);
    e.bus.live=(Performance){.mute=1,.solo=16};
    render(RATE,256,NULL);
    for (int i=0; i<4; i++) assert(!e.stem[i][0] && e.generator[i].scene.type);
    e.song.enabled=0;
    uint64_t count=e.serial;
    render(RATE,256,NULL);
    assert(count==e.serial);
    for (int j=V6_INPUTS; j<INPUTS; j++) assert(!e.input[j]);
    for (int t=0; t<TRACKS; t++) assert(!e.generator[t].scene.type);
    puts("All 17 motion signals bounded, isolated, mute/solo, disabled cleanup passed");
}

static void format(void) {
    static Song loaded;
    char error[96];
    const char *path="build/roundtrip.tfly";
    assert(song_load(&song,"app/songs/tools.tfly",error,sizeof error));
    assert(song_bars(&song)==12 && song.enabled==15);
    assert(song_load(&song,"app/songs/motion.tfly",error,sizeof error));
    assert(song.enabled==31 && song_bars(&song)==16);
    song.source[2].stone[0]=127;
    memcpy(song.source[7].param,source_max,sizeof source_max);
    song.dna[DNA_SLOTS-1].letters=DNA_LETTERS;
    memset(song.source[7].cells,255,STEPS);
    song.mod[7][FROM]=INPUTS-1;
    assert(song_save(&song,path) && song_load(&loaded,path,error,sizeof error));
    assert(!memcmp(&loaded,&song,sizeof song));
    for (int i=N_PLANETS; i<SETTINGS; i++) {
        song.source[7].param[i]++;
        assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
        song.source[7].param[i]--;
        if (i>=BALL_COUNT) {
            song.source[7].param[i]=source_min[i]-1;
            assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
            song.source[7].param[i]=source_max[i];
        }
        assert(!memcmp(&loaded,&song,sizeof song));
    }
    Source *src=&song.source[7];
    src->stone[0]=src->stone[1];
    assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
    src->stone[0]=128;
    assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
    src->stone[0]=default_source.stone[0];
    int *p=src->param;
    p[N_RINGS]=3;
    assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
    p[N_RINGS]=4; p[R_STEPS]=7;
    assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
    p[R_HITS]=7;
    assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
    p[R_STEPS]=p[R_HITS]=32;
    assert(!memcmp(&loaded,&song,sizeof song));
    const char *bad[]={"mod 0 50 0 0 100","source 0 3 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0",
        "mod 0 226 0 0 100","cells 0 1","cells 0 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 256",
        "source 0 6 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0 3 0 2 1 0 0 12 34 70 1 0 28 1 3 0 1 0 0 0",
        "motion 0 4", "rings 8", "mod 0 362 0 0 100", "#tf-model -1 0 13",
        "#tf-model-mod 0 361 0 0 100", "#tf-model-mod 0 410 0 0 100",
        "#tf-duet-mod 0 457 0 0 100", "#tf-duet-mod 0 490 0 0 100",
        "#tf-battle-mod 0 489 0 0 100", "#tf-battle-mod 0 506 0 0 100", "#tf-battle -1 0 23",
        "#tf-machine-mod 0 505 0 0 100", "#tf-machine-mod 0 554 0 0 100", "#tf-machine -1 0 37", "#tf-machine 0 0 36",
        "#tf-game-mod 0 553 0 0 100", "#tf-game-mod 0 602 0 0 100", "#tf-game -1 0 38", "#tf-game 0 0 37",
        "#tf-nature-mod 0 601 0 0 100", "#tf-nature-mod 0 650 0 0 100", "#tf-nature -1 0 40", "#tf-nature 0 0 40",
        "#tf-weather-mod 0 649 0 0 100", "#tf-weather-mod 0 698 0 0 100", "#tf-weather -1 0 52", "#tf-weather 0 0 52",
        "#tf-memory -1 0 0 127", "#tf-duet -1 0 17 50 50 8 50 0 0 2 50 64 100 2 0",
        "#tf-force-mod 0 409 0 0 100", "#tf-force-mod 0 458 0 0 100", "#tf-force -1 0 15",
        "#tf-force -1 0 14 10 42 45 30 2 50 3 60 30 2 8 2 0 3 0",
        "#tf-force 0 0 15 10 42 45 30 2 50 3 60 30 2 8 2 0 3 0"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *file=fopen(path,"w");
        assert(file);
        fprintf(file,"TUMBLEFLY %d\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",i<2 ? 5 : i<6 ? 6 : 7,bad[i]);
        assert(!fclose(file) && !song_load(&loaded,path,error,sizeof error) && strstr(error,"line 4"));
        assert(!memcmp(&loaded,&song,sizeof song));
    }
    remove(path);
    puts("v7 full source and drawn cells round trip, malformed v5/v6/v7 rejection passed");
}

static void model_run(int type) {
    int *p=setup(type);
    static NoteTake take;
    static MidiOut port;
    song.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Test.0"};
    song.arpeg[0]=(Arpeggiator){ARPEG_UP,ARPEG_GENERATOR,ARPEG_16,1,80,0,1,0};
    start();
    e.midi=&port;
    memset(&port,0,sizeof port);
    notes_arm(&e,&take,0,0,1);
    render(2*RATE,256,NULL);
    assert(take.done && take.count && e.serial && !port.drops);
    bool attack=false;
    for (unsigned i=0; i<port.head; i++) attack|=port.packet[i].byte[0]==0x90;
    assert(attack);
    Undo undo={0};
    int skipped;
    assert(notes_apply(&song,&take,&undo,&skipped) && skipped<take.count);
    assert(notes_undo(&song,&undo));
    undo_free(&undo);

    p=setup(type);
    p[BALL_COUNT]=4; p[RESTITUTION]=95; p[DROP_HEIGHT]=1; p[REDROP]=DROP_NOW;
    p[FLOOR_TILT]=-100; p[PITCH_DRIFT]=4;
    p[MAP_R]=4000; p[CELL_WIDTH]=32; p[CELL_RATE]=2; p[CELL_CAP]=VOICES;
    p[MASSES]=MAX_MASSES; p[SPRING_TENSION]=100; p[SPRING_DAMP]=1; p[PLUCK_RATE]=5;
    p[MAGNETS]=MAX_MAGNETS; p[MAGNET_PULL]=100; p[MAGNET_DRAG]=1;
    p[GRID_SIZE]=MAX_GRID; p[GRAIN_CAP]=VOICES;
    p[BIRTH_RATE]=100; p[PREDATION]=1; p[CHASE_BARS]=4; p[CHASE_NOISE]=100;
    p[FIGHT_GRID]=GRID_32; p[FIGHT_GAP]=1; p[FIGHT_CLOCK]=FIGHT_TEMPO; p[FIGHT_ACCENT]=100;
    p[GEAR_RATE]=p[PLANT_RATE]=GRID_32; p[PLANT_ORDER]=4; p[PLANT_GROW]=1;
    p[RUN_RATE]=GRID_32; p[RUN_EVERY]=1; p[CUE_BALLS]=CUE_MAX; p[CUE_POWER]=100; p[SKIN_EVERY]=1; p[SKIN_HEAR]=p[SKIN_RING]=100; p[SKIN_MARKS]=MARKS;
    p[BOLT_RATE]=p[TIDE_GRID]=p[SLIME_RATE]=GRID_32; p[BOLT_BUILD]=1; p[BOLT_ON]=NEXT_BEAT; p[BOLT_FORKS]=BOLT_FORKS_MAX; p[BOLT_AGAIN]=3;
    p[TIDE_MOON1]=1; p[TIDE_MOON2]=2; p[TIDE_MARKS]=TIDE_MARKS_MAX; p[SLIME_COUNT]=SLIME_MAX; p[SLIME_SPOTS]=SLIME_SPOTS_MAX;
    p[TUBE_COUNT]=TUBES_MAX; p[TUBE_FILL]=1; p[TUBE_GRID]=GRID_32+1; p[SEA_WEATHER]=SEA_STORM; p[SEA_GRID]=GRID_32; p[SEA_EVERY]=4;
    p[DNA_SPEED]=GRID_32; p[DNA_MUTATION]=95; p[DNA_SECOND]=1;
    p[STORM_FAR]=0; p[STORM_BUILD]=4; p[STORM_ON]=NEXT_BEAT; p[STORM_RAIN]=100;
    song.bpm=300;
    song.feel[0].speed=QUAD_RATE;
    song.instrument[7]=default_instrument;
    start();
    float audio[512];
    uint64_t seen=0;
    for (int i=0; i<600*RATE/256; i++) {
        events=0;
        engine_render(&e,audio,256);
        for (int j=0; j<512; j++) assert(isfinite(audio[j]));
        for (int j=0; j<MODEL_SIGNALS; j++) {
            float a=e.input[model_base(0)+j], b=e.input[force_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            assert(b>=(j==DISPLACEMENT ? -1 : 0) && b<=1 && fpclassify(b)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<j;
            if (b) seen|=(uint64_t)1<<(MODEL_SIGNALS+j);
        }
        Scene *s=&e.generator[0].scene;
        for (int j=0; j<DUET_SIGNALS; j++) {
            float a=e.input[duet_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(MODEL_SIGNALS+FORCE_SIGNALS+j);
        }
        for (int j=0; j<BATTLE_SIGNALS; j++) {
            float a=e.input[battle_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(MODEL_SIGNALS+FORCE_SIGNALS+DUET_SIGNALS+j);
        }
        for (int j=0; j<MACHINE_SIGNALS; j++) {
            float a=e.input[machine_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(MODEL_SIGNALS+FORCE_SIGNALS+DUET_SIGNALS+BATTLE_SIGNALS+j);
        }
        for (int j=0; j<GAME_SIGNALS; j++) {
            float a=e.input[game_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(MODEL_SIGNALS+FORCE_SIGNALS+DUET_SIGNALS+BATTLE_SIGNALS+MACHINE_SIGNALS+j);
        }
        for (int j=0; j<NATURE_SIGNALS; j++) {
            float a=e.input[nature_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(MODEL_SIGNALS+FORCE_SIGNALS+DUET_SIGNALS+BATTLE_SIGNALS+MACHINE_SIGNALS+GAME_SIGNALS+j);
        }
        for (int j=0; j<WEATHER_SIGNALS; j++) {
            float a=e.input[weather_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(MODEL_SIGNALS+FORCE_SIGNALS+DUET_SIGNALS+BATTLE_SIGNALS+MACHINE_SIGNALS+GAME_SIGNALS+NATURE_SIGNALS+j);
        }
        for (int j=0; j<DNA_SIGNALS; j++) {
            float a=e.input[dna_base(0)+j];
            assert(a>=0 && a<=1 && fpclassify(a)!=FP_SUBNORMAL);
            if (a) seen|=(uint64_t)1<<(2*(DNA-BOUNCING_BALL)+j);
        }
        if (type==BATTLE) assert(events<=2 && s->fight.ms>=0 && s->fight.ms<=song.battle.length);
        if (type==PREDATOR_PREY) {
            assert(s->chase.x>=.025 && s->chase.x<=6 && s->chase.y>=.025 && s->chase.y<=6);
            assert(events<=2);
        }
        if (type==MARKOV) assert(events<=1 && s->prediction.choices<=3);
        if (type==BOUNCING_BALL) for (int j=0; j<4; j++)
            assert(s->x[j]>=0 && s->x[j]<=1 && s->y[j]>=0 && s->y[j]<=1);
        if (type==LOGISTIC) assert(s->map.x[0]>=0 && s->map.x[0]<=1 && s->map.n<=MAP_HISTORY);
        if (type==AUTOMATON) assert(__builtin_popcount(s->ca.hits)<=p[CELL_CAP]);
        if (type==SPRING_CHAIN) {
            assert(!s->mass[0] && !s->mass[MAX_MASSES+1]);
            for (int j=1; j<=MAX_MASSES; j++) {
                double v=e.generator[0].velocity[j];
                assert(fabs(s->mass[j])<=3 && fabs(v)<=4);
                assert(fpclassify(s->mass[j])!=FP_SUBNORMAL && fpclassify(v)!=FP_SUBNORMAL);
            }
        } else if (type==MAGNET_PENDULUM) {
            MagnetBob z=s->magnet.bob;
            assert(fabs(z.x)<=1.25 && fabs(z.y)<=1.25 && fabs(z.vx)<=12 && fabs(z.vy)<=12);
            assert(s->magnet.count<=BOB_TRAIL && (unsigned)s->magnet.nearest<MAX_MAGNETS);
        } else if (type==SANDPILE) {
            int sum=0;
            for (int j=0; j<GRID_CELLS; j++) {
                assert(s->pile.sand[j]<=3);
                sum+=s->pile.sand[j];
            }
            assert(sum==s->pile.grains && events<=p[GRAIN_CAP]);
        }
    }
    unsigned limit=type==DNA ? 64 : type==BAMBOO ? 2*8*TUBES_MAX : type>=SEASHORE ? 4*32 : type==LIGHTNING ? 3*(32+16) : type==TIDES || type==SLIME ? 4*32 : type==GEARS ? 4*32 : type==PINBALL ? 64 : type==PLANT ? 32 : type==MARBLES ? 7*32 : type==BILLIARDS ? CUE_MAX*16 : type==DRUM_SKIN ? MARKS*16 : type==PREDATOR_PREY || type==BATTLE ? 160 : type==MARKOV ? 80 : type==BOUNCING_BALL ? 4*32 : type==LOGISTIC ? 80 :
                   type==SPRING_CHAIN || type==MAGNET_PENDULUM ? 24 : 80*VOICES;
    assert(seen==((uint64_t)3<<(2*(type-BOUNCING_BALL))) && e.serial && e.serial<=600*limit);
    printf("Model %d: 600s at 300 BPM x4, %llu notes, signals and finite PCM passed\n",
           type,(unsigned long long)e.serial);
    e.bus.live=(Performance){.mute=1,.solo=2};
    render(256,256,NULL);
    render(256,256,NULL);
    assert(!e.stem[0][0] && !e.stem[0][1]);
    e.song.enabled=0;
    engine_tracks(&e);
    assert(!e.generator[0].scene.type);
    for (int j=MODEL_BASE; j<INPUTS; j++) assert(!e.input[j]);
}

static void bounce_test(void) {
    int *p=setup(BOUNCING_BALL);
    song.bpm=120;
    p[BALL_COUNT]=1; p[RESTITUTION]=50; p[DROP_HEIGHT]=4; p[PITCH_DRIFT]=1;
    p[REDROP]=DROP_BAR;
    start();
    render(3*RATE,256,NULL);
    // 0.5 s fall, then 0.5, 0.25, 0.125, 0.0625, 0.03125. Bar two drops at 2 s.
    int expected[]={24000,48000,60000,66000,69000,70500};
    for (int i=0; i<5; i++) {
        assert(logbook[i].frame-expected[i]<CONTROL);
        assert(logbook[i].step.note==scale_note(&song,i));
        if (i) assert(logbook[i].step.level<logbook[i-1].step.level);
    }
    assert(events>=6 && logbook[events-1].frame-120000<CONTROL);
    p[HEIGHT_SYNC]=0; p[RESTITUTION]=70;
    for (int i=0; i<2; i++) {
        song.bpm=90+i*100;
        start(); render(RATE/2,256,NULL);
        assert(events==1 && logbook[0].frame-(RATE*4/10)<CONTROL);
    }
    p[FLOOR_TILT]=100; p[FLOOR_ZONES]=4; p[PITCH_DRIFT]=0;
    start(); render(2*RATE,256,NULL);
    bool changed=false;
    for (int i=1; i<events; i++) changed|=logbook[i].step.note!=logbook[0].step.note;
    assert(changed);
    puts("Geometric roll, level, drift, zones, free time and bar re-drop passed");
}

static void maps_test(void) {
    int *p=setup(LOGISTIC);
    const int r[]={2800,3200,3500,3550,3830}, periods[]={1,2,4,8,3};
    song.bpm=120;
    for (int i=0; i<5; i++) {
        p[MAP_R]=r[i]; p[MAP_PERIOD]=1;
        start();
        for (int j=0; j<400; j++) {
            double x=e.generator[0].scene.map.x[0];
            render(6000,256,NULL);
            assert(fabs(e.generator[0].scene.map.x[0]-.001*r[i]*x*(1-x))<1e-12);
        }
        assert(events==400 && e.generator[0].scene.map.period==periods[i]);
        for (int j=0; j<periods[i]; j++)
            assert(logbook[399-j].step.note==logbook[399-j-periods[i]].step.note);
    }
    for (int mode=MAP_RHYTHM; mode<=MAP_BOTH; mode++) {
        p[MAP_R]=3977; p[MAP_MODE]=mode;
        start();
        for (int i=0; i<64; i++) {
            int n=events;
            render(6000,256,NULL);
            const double *x=e.generator[0].scene.map.x;
            assert(events==n+(x[1]<.6 && x[0]>=.6));
            if (events!=n) assert((logbook[n].step.note==song.root)==(mode==MAP_RHYTHM));
        }
        assert(events>5);
    }
    puts("Logistic map periods 1, 2, 4, 8 and 3, quantisation and rising crossings passed");
}

static void cells_test(void) {
    assert(cell_next(1,8,90,true)==130 && cell_next(1,8,90,false)==2);
    assert(cell_next(1,32,90,true)==0x80000002u);
    for (int rule=0; rule<256; rule++) for (int k=0; k<8; k++) {
        unsigned row=(k&1)*8+(k&2)*2+(k&4)/2;
        assert(((cell_next(row,8,rule,false)>>2)&1)==(unsigned)((rule>>k)&1));
    }
    int *p=setup(AUTOMATON);
    p[CELL_WIDTH]=32; p[CELL_SEED]=CELL_PREVIOUS; p[ROW_HIGH]=p[ROW_LOW]=65535;
    p[CELL_DRUMS]=1; p[CELL_CAP]=6;
    song.pad_count[0]=4;
    for (int i=0; i<4; i++) song.pads[0][i]=i;
    start(); render(1,1,NULL);
    assert(events==4);
    for (int i=0; i<4; i++) assert(logbook[i].step.instrument==i);
    p[CELL_SEED]=CELL_SINGLE; p[CELL_DRUMS]=0; p[CELL_RULE]=90; p[CELL_CAP]=1;
    song.bpm=120;
    start(); render(12001,256,NULL);
    Scene *s=&e.generator[0].scene;
    assert(events==2 && s->ca.row[1]==65536 && s->ca.row[0]==(5u<<15));
    assert(s->ca.change==3/32.f && s->ca.density==2/32.f);
    puts("All elementary rules, fixed/wrap, 32-bit seeds, cap, drum groups and row history passed");
}

static void forces_test(void) {
    int *p=setup(SPRING_CHAIN);
    p[MASSES]=9; p[PLUCK_POS]=p[PROBE_POS]=50; p[PLUCK_RATE]=0;
    start();
    render(RATE/8,256,NULL);
    assert(!events && !e.input[force_base(0)+CHAIN_ENERGY]);
    e.pad[0].y=1;
    render(CONTROL,64,NULL);
    e.pad[0].y=0;
    Scene *s=&e.generator[0].scene;
    assert(s->mass[5]>.6 && s->mass[4]>0 && !s->mass[3]);
    float energy=e.input[force_base(0)+CHAIN_ENERGY];
    assert(energy>0 && e.input[force_base(0)+DISPLACEMENT]==(float)s->mass[5]);
    bool edge=false, reflected=false;
    for (int i=0; i<750; i++) {
        render(CONTROL,64,NULL);
        for (int j=0; j<5; j++) assert(s->mass[j]==s->mass[10-j]);
        if (s->mass[1]>.1) edge=true;
        if (edge && s->mass[1]<-.1) reflected=true;
    }
    assert(reflected && events && logbook[0].step.note==scale_note(&song,4));
    assert(e.input[force_base(0)+CHAIN_ENERGY]<energy);
    for (int scale=0; scale<SCALES; scale++) {
        song.scale=scale; song.root=127;
        int last=-1;
        for (int j=0; j<MAX_MASSES; j++) {
            int pitch=ascending_note(&song,j,MAX_MASSES);
            assert(pitch>last && pitch<=127 && snap_note(&song,pitch)==pitch);
            last=pitch;
        }
    }

    p=setup(MAGNET_PENDULUM);
    p[MAGNET_DRAG]=75; p[RELEASE_BARS]=8;
    song.bpm=120;
    start();
    uint32_t seed=e.generator[0].rng;
    for (int i=0; i<5*750 && !s->magnet.settled; i++) render(CONTROL,64,NULL);
    assert(s->magnet.settled && events>1 && e.generator[0].rng==seed);
    assert(logbook[events-1].step.level==100);
    assert(logbook[events-1].step.note==scale_note(&song,2*s->magnet.nearest));
    render(RATE/4,256,NULL);
    assert(seed!=e.generator[0].rng && !s->magnet.settled);
    p[MAGNET_DRAG]=1; p[RELEASE_BARS]=1;
    start();
    render(2*RATE,256,NULL);
    assert(seed==e.generator[0].rng);
    render(1,1,NULL);
    assert(seed!=e.generator[0].rng && !s->magnet.count);
    // A triad without Follow still assigns poles to the active chord.
    song.harmony[0].harmony=TRIAD;
    song.progression=progressions[5];
    start();
    render(RATE*2,256,NULL);
    assert(events);
    for (int i=0; i<events; i++) {
        int d=logbook[i].step.note-song.root;
        assert(d==0 || d==3 || d==7);
    }

    p=setup(SANDPILE);
    p[GRID_SIZE]=6; p[GRAIN_MAP]=GRAIN_DRUMS;
    song.pad_count[0]=4;
    for (int i=0; i<4; i++) song.pads[0][i]=i;
    start();
    memset(&s->pile,0,sizeof s->pile);
    s->pile.sand[21]=s->pile.grains=3;
    force_step(&e,0);
    assert(events==1 && s->pile.grains==4 && !s->pile.sand[21]);
    assert(s->pile.sand[15] && s->pile.sand[20] && s->pile.sand[22] && s->pile.sand[27]);
    assert(logbook[0].step.instrument==2);
    e.song.source[0].param[DROP_POS]=GRAIN_STICK;
    e.pad[0].x=-1; e.pad[0].y=1;
    force_step(&e,0);
    assert(s->pile.drop==0 && s->pile.grains==6 && s->pile.sand[1] && s->pile.sand[6]);
    assert(events==2 && logbook[1].step.instrument==0);

    // Stabilise an overfull board by repeated full scans as an independent
    // reference for the queue. Capping sound must leave every grain intact.
    int ref[GRID_CELLS], n=MAX_GRID, topples=0;
    for (int i=0; i<n*n; i++) ref[i]=3;
    ref[n/2*n+n/2]++;
    bool changed;
    do {
        changed=false;
        for (int i=0; i<n*n; i++) if (ref[i]>=4) {
            changed=true; topples++; ref[i]-=4;
            if (i%n) ref[i-1]++;
            if (i%n<n-1) ref[i+1]++;
            if (i>=n) ref[i-n]++;
            if (i<n*n-n) ref[i+n]++;
        }
    } while (changed);
    for (int cap=1; cap<=VOICES; cap++) {
        p[GRID_SIZE]=n; p[GRAIN_CAP]=cap;
        start();
        memset(s->pile.sand,3,sizeof s->pile.sand);
        s->pile.grains=3*n*n;
        force_step(&e,0);
        assert(events==cap && s->pile.topples==topples && topples>n*n);
        for (int i=0; i<n*n; i++) assert(s->pile.sand[i]==ref[i]);
    }
    printf("Reflected waves, settling and timed releases, chord tones, drum lanes, edge loss and %d topples at caps 1-6 passed\n",topples);
}

static void duets(void) {
    int *p=setup(PREDATOR_PREY);
    p[CHASE_BARS]=4;
    song.bpm=120;
    start();
    Scene *z=&e.generator[0].scene;
    double x=z->chase.x,y=z->chase.y;
    assert(x>1 && y<1);
    render(1,1,NULL);
    assert(events==2 && logbook[0].step.note>logbook[1].step.note);
    // The unperturbed normalised system conserves x+y-log(x*y).
    double invariant=x+y-log(x*y), high=0, low=10;
    for (int i=0; i<8*RATE/CONTROL; i++) {
        render(CONTROL,CONTROL,NULL);
        x=z->chase.x; y=z->chase.y;
        high=fmax(high,y);
        low=fmin(low,x);
        assert(fabs(x+y-log(x*y)-invariant)<1e-9);
    }
    assert(high>1.4 && low<.8 && z->chase.count>=80 && z->chase.count<=PLOT_POINTS);
    song.bpm=240;
    start(); render(4*RATE+1,317,NULL);
    assert(fabs(z->chase.x-x)<1e-8 && fabs(z->chase.y-y)<1e-8);
    p[CHASE_NOISE]=80;
    start(); render(4*RATE+1,317,NULL);
    assert(fabs(z->chase.x-x)>.001);
    p[BALANCE]=0;
    start(); render(1,1,NULL);
    assert(events==1 && logbook[0].step.note<song.root+12);
    p[BALANCE]=100;
    start(); render(1,1,NULL);
    assert(events==1 && logbook[0].step.note>=song.root+12);

    p=setup(MARKOV);
    Source *src=song.source;
    src->memory=(Memory){0};
    song.scale=CHROMATIC;
    song.bpm=120;
    p[TEMPERATURE]=0;
    start(); render(RATE,256,NULL);
    assert(!events);
    // The last 2,0 pair always continues with 7, while 0 alone
    // continues to 5 twice as often. Velocity follows the same contexts.
    const int sample[]={2,0,7,3,0,5,3,0,5,2,0};
    for (int i=0; i<11; i++) learn_note(src,sample[i],3,8*sample[i]);
    for (int order=1; order<=2; order++) {
        p[CHAIN_ORDER]=order;
        int next=order==1 ? 5 : 7;
        start();
        assert(z->prediction.next[0]==127+next && z->prediction.choices==3-order);
        render(RATE,317,NULL);
        assert(events==3 && logbook[0].step.note==song.root+next);
        assert(logbook[0].step.level==4+next*96/15);
        assert(logbook[1].frame==18000 && logbook[2].frame==36000);
        song.root+=7;
    }
    p[PLAY_DENSITY]=0;
    start(); render(RATE,256,NULL);
    assert(!events);
    p[PLAY_DENSITY]=100;
    for (int mode=LISTEN; mode<=RESPOND; mode+=2) {
        p[LEARN_MODE]=mode;
        start(); render(2*RATE,256,NULL);
        assert(!events);
    }
    p[LEARN_MODE]=IMPROVISE;
    start();
    e.pad[0].x=1;
    render(2*RATE,256,NULL);
    assert(!z->prediction.surprise && e.generator[0].pushed);
    render(CONTROL,64,NULL);
    assert(!z->prediction.surprise);
    e.pad[0].x=0;
    render(CONTROL,64,NULL);
    e.pad[0].y=-1;
    render(CONTROL,64,NULL);
    assert(z->prediction.surprise==16);
    p[LEARN_WINDOW]=MEMORY_NOTES;
    for (int i=0; i<300; i++) learn_note(src,i%255-127,i,127);
    assert(src->memory.count==256 && (src->memory.note[0]&255)==44);
    static Song copy;
    char error[80];
    const char *path="build/lesson.tfly";
    assert(song_save(&song,path) && song_load(&copy,path,error,sizeof error));
    assert(!memcmp(&copy,&song,sizeof song));
    p[LEARN_WINDOW]=16;
    trim_memory(src);
    assert(src->memory.count==16 && (src->memory.note[0]&255)==284%255);
    p[LEARN_WINDOW]=256;
    assert(song_save(&song,path) && song_load(&copy,path,error,sizeof error));
    assert(!memcmp(&copy,&song,sizeof song));
    const char *bad[]={"", "#tf-memory -1 0 0 255", "#tf-memory -1 0 1 42",
                       "#tf-memory -1 0 0 42 42", "#tf-memory -1 0 0 65536"};
    for (int i=0; i<5; i++) {
        FILE *f=fopen(path,"w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n"
                  "#tf-duet -1 0 19 50 50 8 50 0 0 2 50 64 100 2 1\n%s\nend\n",bad[i]);
        assert(!fclose(f) && !song_load(&copy,path,error,sizeof error));
        assert(!memcmp(&copy,&song,sizeof song));
    }
    puts("LV invariant, tempo, balance, noise, Markov orders, timing, velocity, modes, surprise and window passed");
}

static void model_files(int family) {
    bool forces=family==1;
    const char *name=family==2 ? "dialogue" : forces ? "forces" : "models";
    char path[64];
    int stems=family==2 ? 2 : 3;
    static Song copy;
    char error[96];
    snprintf(path,sizeof path,"app/songs/%s.tfly",name);
    assert(song_load(&song,path,error,sizeof error));
    song.output[STEMS]=1;
    song.output[LENGTH_MODE]=BY_TIME;
    Plan plan;
    assert(export_plan(&song,5,&plan));
    Sample base[4]={0};
    for (int run=0; run<3; run++) {
        if (run==2) song.seed++;
        engine_init(&e,&song,NULL);
        snprintf(path,sizeof path,"build/%s.wav",name);
        assert(export_wav(&e,path,&plan,NULL,NULL));
        for (int i=0; i<=stems; i++) {
            snprintf(path,sizeof path,"build/%s%s.wav",name,(const char *[]){"","-T1","-T2","-T3"}[i]);
            Sample sample={0};
            assert(sample_load(&sample,path) && sample.frames==5*RATE);
            if (!run) { base[i]=sample; continue; }
            assert(!!memcmp(base[i].pcm,sample.pcm,sample.frames*4)==(run==2));
            free(sample.pcm);
            if (run==2) free(base[i].pcm);
        }
    }
    Arrangement *a=&song.arrangement;
    a->length=a->count=1;
    a->scene[0]=(SongScene){.bars=1,.fade=1,.sounds=1};
    scene_capture(&a->scene[0].state,&song);
    song.source[2].param[SOURCE_TYPE]=LOOP;
    song.source[1].param[MAP_R]=2900;
    song.source[0].param[PLUCK_POS]=65;
    if (family==2) song.source[1].param[SOURCE_TYPE]=PHRASE_SOURCE;
    snprintf(path,sizeof path,"build/%s-scene.tfly",name);
    assert(song_save(&song,path) && song_load(&copy,path,error,sizeof error));
    assert(!memcmp(&copy,&song,sizeof song));
    start(); render(64,64,NULL);
    if (family==2) {
        assert(e.generator[0].scene.type==PREDATOR_PREY && e.generator[1].scene.type==MARKOV);
        assert(e.song.source[1].memory.count==32);
    } else if (forces) {
        assert(e.generator[0].scene.type==SPRING_CHAIN && e.song.source[0].param[PLUCK_POS]==25);
        assert(e.generator[1].scene.type==MAGNET_PENDULUM && e.generator[2].scene.type==SANDPILE);
    } else assert(e.generator[2].scene.type==AUTOMATON && e.generator[1].scene.map.r>3.8);
    printf("%s scene and inactive settings round trip, seeded master and %d stems passed\n",name,stems);
}

// Saved songs hold these numbers and record widths. Append, never insert.
_Static_assert(LOOP==11 && BOUNCING_BALL==12 && SPRING_CHAIN==15 && PREDATOR_PREY==18 && MARKOV==19 &&
               BATTLE==20 && GEARS==21 && PINBALL==22 && PLANT==23 && MARBLES==24 && BILLIARDS==25 && DRUM_SKIN==26 &&
               LIGHTNING==27 && TIDES==28 && SLIME==29 && BAMBOO==30 && SEASHORE==31 && THUNDERSTORM==32 && DNA==33,"Saved tools");
_Static_assert(V5_INPUTS==50 && V6_INPUTS==226 && MODEL_BASE==362 && FORCE_BASE==410 &&
               DUET_BASE==458 && BATTLE_BASE==490 && MACHINE_BASE==506 && GAME_BASE==554 &&
               NATURE_BASE==602 && WEATHER_BASE==650 && DNA_BASE==698 && INPUTS==714,"Saved signals");
_Static_assert(R_STEPS==64 && L_LENGTH==92 && BALL_COUNT==103 && MASSES==130 && BIRTH_RATE==145 &&
               PAUSE_BEATS==155 && HEAR_KIND==156 && FIGHT_CLOCK==165 && FIGHT_ACCENT==178 &&
               GEAR_WHEELS==179 && GEAR_DRUMS==192 && PIN_BUMPERS==193 && PIN_CALL==203 && PLANT_RULE==204 && PLANT_SEED==215 &&
               RUN_ROWS==216 && RUN_ACCENT==226 && CUE_BALLS==227 && CUE_HOLD==239 && SKIN_FROM==240 && SKIN_HOLD==253 &&
               BOLT_SKY==254 && BOLT_RING==268 && TIDE_MOON1==269 && TIDE_HOLD==281 && SLIME_PLACES==282 && SLIME_HOLD==293 &&
               TUBE_COUNT==294 && TUBE_KNOCK==309 && SEA_WEATHER==310 && SEA_DETAIL==325 && STORM_SKY==326 && STORM_THUNDER==344 && WEATHER_CALL==345 && DNA_GENE==346 && DNA_HBB==355,"Saved settings");

// The blocks cover every signal once, and a track clears only its own.
static void signal_blocks(void) {
    static unsigned char owner[INPUTS];
    int at=LFOS;
    for (int i=0; i<SIGNAL_BLOCKS; i++) {
        const SignalBlock *b=signal_block+i;
        assert(b->base==at);
        at+=TRACKS*b->count;
        for (int j=b->base; j<at; j++) {
            assert(signal_find(j)==i);
            owner[j]=1+(j-b->base)/b->count;
        }
    }
    assert(at==INPUTS && !signal_find(0));
    for (int t=0; t<TRACKS; t++) {
        for (int j=0; j<INPUTS; j++) e.input[j]=1;
        signals_clear(&e,t);
        for (int j=0; j<INPUTS; j++) assert(e.input[j]==(owner[j]!=t+1));
    }
}

int main(void) {
    signal_blocks();
    duets();
    for (int type=BOUNCING_BALL; type<SOURCES; type++) {
        repeat(type,0);
        model_run(type);
    }
    bounce_test();
    maps_test();
    cells_test();
    for (int i=0; i<3; i++) model_files(i);
    forces_test();
    all_scales();
    all_chords();
    for (int i=0; i<=GOLDEN; i++) repeat(ORRERY,i);
    for (int i=0; i<3; i++) {
        repeat(FIREFLIES,i);
        repeat(LIFE,i);
    }
    for (int type=PENDULUMS; type<=RINGS; type++) repeat(type,0);
    repeat(PENDULUMS,1); repeat(RAIN,2); repeat(SWARM,1);
    waves();
    chaos();
    showers();
    bounds();
    euclidean();
    motion_signals();
    timing();
    synchrony();
    patterns();
    signals();
    instruments();
    format();
}
