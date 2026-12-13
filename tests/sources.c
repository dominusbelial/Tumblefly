// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

enum { BAR=RATE*240, EVENTS=4096 };
static Song song;
static Engine e;
typedef struct { uint64_t frame; Step step; } Event;
static Event logbook[EVENTS], reference[EVENTS];
static int events;

// The test linker wraps the shared trigger so simultaneous notes and
// stolen voices still count, without adding hooks to the audio callback.
void __real_generate_note(Engine *, int, Step, int);
void __wrap_generate_note(Engine *engine, int track, Step note, int stream) {
    assert(events<EVENTS);
    logbook[events++]=(Event){engine->frame,note};
    __real_generate_note(engine,track,note,stream);
}

static int *setup(int type) {
    song_init(&song);
    song.enabled=1;
    song.seed=739;
    song.scale=DORIAN;
    song.bpm=137;
    song.instrument[7]=preset_sound(SUN_BELL);
    int *p=song.source[0].param;
    p[SOURCE_TYPE]=type; p[PATCH_ID]=7;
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

static void repeat(int type, int mode) {
    static float pcm[2*RATE*6], other[2*RATE*6];
    int *p=setup(type);
    p[N_PLANETS]=PLANETS; p[PICKUPS]=4; p[SWING]=37; p[RATIO_SET]=mode;
    p[N_FLIES]=FLIES; p[FLASH_GRID]=mode%3;
    p[GENERATION]=0; p[RULE]=mode%3; p[NOTE_CAP]=VOICES;
    int source=type==ORRERY ? ALIGNMENT : type==FIREFLIES ? ORDER_PARAM : POPULATION;
    song.mod[0][FROM]=signal_base(0)+source;
    song.mod[0][DEST]=MOD_PAN;
    song.mod[0][AMOUNT]=60;
    start();
    engine_record(&e,0,32,1);
    render(6*RATE,1,pcm);
    assert(events>10 && e.recording.count==32 && e.mod[0][MOD_PAN]>0);
    int n=events;
    for (int i=0; i<n; i++) {
        const int *f=logbook[i].step.field;
        assert(f[NOTE]==snap_note(&song,f[NOTE]) && f[INSTRUMENT]==7);
        assert(f[LEVEL]>0 && f[LEVEL]<=100 && f[FX]==GATE && f[VALUE]==TICKS);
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
        if (a->field[NOTE]!=EMPTY) notes++;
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
        for (int j=0; j<events; j++) if (logbook[j].step.field[NOTE]==scale_note(&song,2*i)) {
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
            assert(logbook[i].step.field[NOTE]==scale_note(&song,i%cap));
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
    puts("Life pitches strictly ascending at all 128 roots in all ten scales passed");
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
    for (int type=ORRERY; type<=LIFE; type++) {
        int *p=setup(type);
        p[DRAWN]=1;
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
    puts("All 42 generator/instrument pairs produced finite nonzero audio");
}

static void format(void) {
    static Song loaded;
    char error[96];
    const char *path="build/roundtrip.tfly";
    assert(song_load(&song,"app/songs/tools.tfly",error,sizeof error));
    assert(song_bars(&song)==12 && song.enabled==15);
    memcpy(song.source[7].param,source_max,sizeof source_max);
    memset(song.source[7].cells,255,STEPS);
    song.mod[7][FROM]=INPUTS-1;
    assert(song_save(&song,path) && song_load(&loaded,path,error,sizeof error));
    assert(!memcmp(&loaded,&song,sizeof song));
    for (int i=N_PLANETS; i<SETTINGS; i++) {
        song.source[7].param[i]++;
        assert(song_save(&song,path) && !song_load(&loaded,path,error,sizeof error));
        song.source[7].param[i]--;
        assert(!memcmp(&loaded,&song,sizeof song));
    }
    const char *bad[]={"mod 0 50 0 0 100","source 0 3 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0",
        "mod 0 226 0 0 100","cells 0 1","cells 0 0 1 2 3 4 5 6 7 8 9 10 11 12 13 14 256"};
    for (int i=0; i<5; i++) {
        FILE *file=fopen(path,"w");
        assert(file);
        fprintf(file,"TUMBLEFLY %d\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",i<2 ? 5 : 6,bad[i]);
        assert(!fclose(file) && !song_load(&loaded,path,error,sizeof error) && strstr(error,"line 4"));
        assert(!memcmp(&loaded,&song,sizeof song));
    }
    remove(path);
    puts("v6 full source and drawn cells round trip, malformed v5/v6 rejection passed");
}

int main(void) {
    for (int i=0; i<=GOLDEN; i++) repeat(ORRERY,i);
    for (int i=0; i<3; i++) {
        repeat(FIREFLIES,i);
        repeat(LIFE,i);
    }
    timing();
    synchrony();
    patterns();
    signals();
    instruments();
    format();
}
