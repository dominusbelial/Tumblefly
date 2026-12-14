// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { BAR=2*RATE, SLOT_ID=63 };
static Engine e;
static Bank bank;
static Song song;
static int16_t pcm[4*BAR];
static float audio[4*BAR];
static LoopPlayer *const player=&e.player[0];

static int *setup(int frames, int fit) {
    song_init(&song);
    song.enabled=1;
    song.root=60;
    int *p=song.source[0].param;
    p[SOURCE_TYPE]=LOOP;
    p[L_FIT]=fit;
    p[L_LENGTH]=1;
    int *v=song.instrument[0].param;
    v[TYPE]=SAMPLE; v[SLOT]=SLOT_ID; v[CUTOFF]=16000;
    bank.slot[SLOT_ID]=(Sample){RATE,1,frames,pcm};
    for (int i=0; i<frames; i++) pcm[i]=20000*sin(6.283185307179586*440*i/RATE);
    return p;
}

static void start(void) {
    engine_init(&e,&song,&bank);
    engine_play(&e,0,0,EMPTY);
}

static void advance(int n) {
    while (n>0) {
        int k=n>377 ? 377 : n;
        engine_render(&e,audio,k);
        n-=k;
    }
}

static void timing(void) {
    const Sample wav={44100,1,0,NULL};
    assert(loop_bars(&song,&wav,500,60)==1);
    assert(loop_bars(&song,&wav,44100*3-1,120)==1);
    assert(loop_bars(&song,&wav,44100*3,120)==2);
    assert(loop_bars(&song,&wav,44100*6,120)==3);
    assert(loop_bars(&song,&wav,44100*24,240)==24);
    int *p=setup(BAR*2,FIT_REPITCH);
    p[L_LENGTH]=0;
    start(); advance(1);
    assert(player->end==bar_units(&song)*2);
    p[L_START]=250; p[L_END]=750;
    start(); advance(1);
    assert(player->end==bar_units(&song) && player->first==BAR/2 && player->limit==BAR*3/2);

    for (int length=1; length<=6; length++) {
        p[L_LENGTH]=length;
        start(); advance(1);
        assert(player->end==bar_units(&song)*(1u<<(length-1))/2);
    }
    int tempos[]={97,137,233};
    for (int f=FIT_TRIM; f<=FIT_REPITCH; f++) for (int j=0; j<3; j++) {
        p=setup(BAR*2,f); p[L_LENGTH]=2;
        song.bpm=tempos[j];
        start();
        for (int bar=1; bar<=64; bar++) {
            uint64_t goal=bar*bar_units(&song);
            if (bar==29) {
                advance(8407);
                e.bpm=173;
            }
            int n=(goal-e.tempo_clock+e.bpm-1)/e.bpm;
            advance(n);
            assert(e.tempo_clock>=goal && e.tempo_clock-goal<(unsigned)e.bpm);
            assert(player->pass==(unsigned)(bar-1) && player->end==goal);
            if (f!=FIT_TRIM) assert(fabs(player->position-2*BAR*(1+(e.tempo_clock-goal)/(double)bar_units(&song)))<1e-5);
            advance(1);
            assert(player->pass==(unsigned)bar && player->start==goal);
            assert(player->position>0 && player->position<12);
        }
    }
    p=setup(2*BAR,FIT_TRIM);
    p[L_LENGTH]=4;
    start(); advance(10000); e.bpm=180; advance(10000);
    assert(player->position==20000 && player->end==bar_units(&song));
    advance((bar_units(&song)-e.tempo_clock+179)/180+1);
    assert(player->position==1 && player->pass==1);
    puts("AUTO, exact FIT deadlines and phase at 97/137/233 BPM through 64 bars with change to 173 passed");
}

// Scan 1 Hz DFT bins of an exported one-second dry stem.
static int dominant(const Sample *s, int lo, int hi) {
    double best=0;
    int hz=0;
    for (int f=lo; f<=hi; f++) {
        double w=2*cos(6.283185307179586*f/RATE), a=0,b=0;
        for (int i=0; i<RATE; i++) {
            double x=s->pcm[2*i]+w*a-b;
            b=a; a=x;
        }
        double power=a*a+b*b-w*a*b;
        if (power>best) { best=power; hz=f; }
    }
    assert(best>1e14);
    return hz;
}

static void pitch(int fit, int follow, int frames, double expected) {
    int *p=setup(frames,fit);
    p[L_FOLLOW]=follow;
    if (follow==KEY_SONG) song.root=64;
    if (follow==KEY_CHORD) song.progression=(Progression){2,{{3,MIN,1},{5,MAJ,1}}};
    start();
    advance(18000);
    if (fit==FIT_REPITCH) assert(fabs(player->position-18000.*expected/440)<1e-6);
    Plan plan={.stems=true,.frames=RATE,.rate=RATE,.bits=16};
    assert(export_wav(&e,"build/loop.wav",&plan,NULL,NULL));
    Sample stem={0},master={0};
    assert(sample_load(&stem,"build/loop-T1.wav") && stem.frames==RATE);
    assert(sample_load(&master,"build/loop.wav") && master.frames==RATE);
    int hz=dominant(&stem,100,1000);
    printf("FIT %d FOLLOW %d: %d -> %d frames, stem peak %d Hz (expected %.3f)\n",fit,follow,frames,stem.frames,hz,expected);
    assert(fabs(hz-expected)<expected*.01);
    assert(dominant(&master,hz-2,hz+2)==hz);
    free(stem.pcm); free(master.pcm);
    if (follow==KEY_CHORD) {
        advance(RATE+500);
        assert(player->shift==5);
    }
}

static void edges(void) {
    for (int f=FIT_TRIM; f<=FIT_REPITCH; f++) for (int ms=1; ms<=10; ms+=3) {
        int *p=setup(RATE,f);
        p[L_FADE]=ms;
        for (int i=0; i<RATE; i++) pcm[i]=30000-60000.*i/RATE;
        start();
        engine_render(&e,audio,RATE+600);
        float peak=0;
        for (int i=RATE-32; i<RATE+600; i++)
            peak=fmaxf(peak,fabsf(audio[2*i]-audio[2*i-2]));
        assert(peak<.015f && audio[2*(RATE-1)]<-.1 && audio[2*(RATE+599)]>.1);
        if (f==FIT_TRIM) printf("Seam %d ms peak step %.7f\n",ms,peak);
        p[L_RESTART]=RESTART_ONCE;
        start(); advance(RATE); assert(!player->done);
        engine_render(&e,audio,500);
        assert(player->done && !e.stem[0][0]);
    }
    // A single frame of padding must not expose a raw full-scale edge.
    setup(RATE-1,FIT_TRIM);
    for (int i=0; i<RATE; i++) pcm[i]=30000;
    start();
    engine_render(&e,audio,RATE+100);
    for (int i=RATE-200; i<RATE+100; i++) assert(fabsf(audio[2*i]-audio[2*i-2])<.005f);
    setup(RATE/3,FIT_TRIM); start(); advance(RATE/2);
    assert(!e.stem[0][0] && !player->pass);
    setup(BAR,FIT_TRIM); start(); advance(RATE+20);
    assert(player->position==20 && player->pass==1);
}

static unsigned pattern(int seed, int chance, int skip) {
    int *p=setup(RATE,FIT_REPITCH);
    song.seed=seed; song.bpm=300;
    p[L_CHANCE]=chance; p[L_SKIP]=skip;
    start();
    unsigned mask=0;
    for (int i=0; i<16; i++) {
        advance(2401);
        assert(player->pass==(unsigned)i);
        if (player->audible) mask|=1u<<i;
        assert((fabsf(e.stem[0][0])>.001f)==player->audible);
        advance(19200-2401);
    }
    return mask;
}

static void rules(void) {
    unsigned a=pattern(512,52,1);
    assert(a && a!=65535 && a==pattern(512,52,1) && a!=pattern(513,52,1));
    assert(!pattern(1,0,1));
    assert(pattern(1,100,2)==0x5555 && pattern(1,100,3)==0x9249 && pattern(1,100,4)==0x1111);
    int *p=setup(RATE+777,FIT_STRETCH);
    p[L_RESTART]=RESTART_FREE;
    start(); advance(11777); e.bpm=77; advance(RATE*2);
    assert(player->position==11777-1554 && player->pass==2);
    p[L_RESTART]=RESTART_BARS; p[L_BARS]=2; p[L_LENGTH]=4;
    start(); advance(BAR*2); assert(!player->pass);
    advance(1); assert(player->pass==1 && player->start==2*bar_units(&song));
    p[L_RESTART]=RESTART_ONCE;
    song.bpm=137;
    song.enabled=2;
    start(); advance(18888);
    e.song.enabled=3;
    advance((bar_units(&song)+136)/137-18888);
    assert(!player->started && !e.stem[0][0]);
    advance(1000); assert(player->started && player->start==bar_units(&song));
    e.song.enabled=2; advance(1);
    e.song.enabled=3; advance(500);
    assert(!e.stem[0][0]);
    p[L_RESTART]=RESTART_LOOP; p[L_JOIN]=1; p[L_LENGTH]=2;
    start(); advance(18888); e.song.enabled=3; advance(500);
    assert(player->started && fabs(player->position-(RATE+777.)*e.tempo_clock/bar_units(&song))<1e-5);
    p[L_FIT]=FIT_REPITCH; p[L_FOLLOW]=KEY_SONG;
    song.root=64;
    start(); advance(18888); e.song.enabled=3; advance(500);
    assert(fabs(player->position-(RATE+777.)*e.tempo_clock/bar_units(&song)*exp2(4./12))<1e-5);
    puts("Seed chance, skip masks, FREE, every N, ONCE, bar and immediate rejoin passed");
}

static void mix_and_pool(void) {
    setup(RATE,FIT_REPITCH);
    song.enabled=TRACK_MASK;
    song.instrument[1].param[SUSTAIN]=100;
    song.instrument[0].param[PAN]=-100;
    song.send[0][0]=song.send[0][1]=80;
    song.harmony[0].role=ROLE_DRONE;
    start();
    for (int i=0; i<512; i++) {
        for (int t=1; t<TRACKS; t++) for (int k=0; k<VOICES; k++) note_on(&e,t,54+k,1,60);
        advance(257);
        int voices=0;
        for (int t=1; t<TRACKS; t++) for (int k=0; k<VOICES; k++) voices+=!!e.voice[t][k].stage;
        assert(voices==VOICE_BUDGET && !e.voice[0][0].stage);
        assert(player->position==e.frame%RATE && !e.stem[0][1] && e.stem[0][0]);
    }
    assert(e.bus.room_left && e.bus.echo_left);
    e.bus.live.mute=1; advance(7000); assert(!e.stem[0][0]);
    e.bus.live.mute=0; e.bus.live.solo=2; advance(7000); assert(!e.stem[0][0]);
    e.bus.live.solo=1; e.bus.live.flags=TAPE_STOP; advance(7000);
    assert(e.stem[0][0] && !e.stem[1][0] && e.bus.age && player->position==e.frame%RATE);
    e.song.volume[0]=0; advance(300); assert(!e.stem[0][0]);
    song.enabled=1;
    song.lfo[0][SHAPE]=LFO_SQUARE;
    for (int i=0; i<3; i++) {
        int dst[]={MOD_GAIN,MOD_CUTOFF,MOD_PAN};
        song.mod[i][DEST]=dst[i]; song.mod[i][AMOUNT]=i==2 ? 100 : -50;
    }
    start(); advance(4000);
    assert(player->filter.coeff[RIGHT_GAIN]>15 && player->filter.coeff[LEFT_GAIN]<25 && player->filter.coeff[A3]<.1);
    puts("Uninterrupted dry stem under 32-voice stealing, pan, volume, sends, mute/solo, FX and modulation passed");
}

static void files(void) {
    static Song loaded;
    char error[128];
    int *p=setup(RATE,FIT_STRETCH);
    p[L_START]=-2; p[L_END]=800;
    song.instrument[0].slices=(SliceMap){2,{0,1234,RATE}};
    song.source[2].param[L_FADE]=10;
    assert(song_save(&song,"build/clip.tfly"));
    assert(song_load(&loaded,"build/clip.tfly",error,sizeof error) && !memcmp(&loaded,&song,sizeof song));
    assert(sample_reserved(&loaded,SLOT_ID));
    start(); advance(64);
    assert(player->first==1234 && player->limit==RATE*8/10);
    p[L_START]=800;
    assert(song_save(&song,"build/bad-loop.tfly") && !song_load(&loaded,"build/bad-loop.tfly",error,sizeof error));
    bank.slot[SLOT_ID]=(Sample){0};
    start(); advance(1000); assert(!e.stem[0][0]);
    puts("Slice bounds, active and inactive settings, silent missing file and sample reservation passed");
}

// Verify callback partition independence on a non-native stereo
// recording, also with note-granular playback selected for the patch.
static void stereo(void) {
    static float ref[4*BAR];
    int *p=setup(RATE,FIT_STRETCH);
    bank.slot[SLOT_ID]=(Sample){44100,2,55125,pcm};
    for (int i=0; i<55125; i++) {
        pcm[i*2]=12000*sin(i*.044);
        pcm[i*2+1]=-pcm[i*2];
    }
    song.instrument[0].param[TYPE]=GRANULAR;
    song.bpm=173;
    for (int mode=0; mode<=RESTART_FREE; mode++) {
        p[L_RESTART]=mode;
        start(); engine_render(&e,ref,BAR*2);
        start();
        for (int i=0; i<BAR*2; i+=32) engine_render(&e,audio+2*i,32);
        assert(!memcmp(audio,ref,sizeof ref));
        float peak=0;
        for (int i=0; i<BAR*2; i++) {
            if (audio[2*i]>peak) peak=audio[2*i];
            assert(audio[2*i]==-audio[2*i+1]);
        }
        assert(peak>.05f);
    }
    // Same stereo player, live changes through every filter. The control
    // block starts at frame zero and the crossfade takes exactly 64 frames.
    song.instrument[0].param[CUTOFF]=540;
    start();
    advance(4096);
    for (int f=HP; f<=FILTERS; f++) {
        e.song.instrument[0].param[FILTER_TYPE]=f%FILTERS;
        advance(32);
        assert(player->filter.filter.mode==f%FILTERS && player->filter.filter.fade==32);
        advance(32);
        assert(!player->filter.filter.fade && e.stem[0][0]==-e.stem[0][1]);
        assert(isfinite(e.stem[0][0]) && e.stem[0][0]!=0);
    }
    // Near the shortest possible slice, high sample rate and rapid wraps.
    p[L_START]=999;
    bank.slot[SLOT_ID]=(Sample){384000,2,10,pcm};
    start(); advance(600);
    assert(player->pass>4000);
    puts("44.1 kHz stereo block invariance, Granular patch and rapid FREE wraps passed");
}

int main(void) {
    stereo();
    timing();
    edges();
    rules();
    pitch(FIT_TRIM,KEY_OFF,RATE,440);
    pitch(FIT_STRETCH,KEY_OFF,RATE*3/2,440);
    pitch(FIT_STRETCH,KEY_OFF,RATE/2,440);
    pitch(FIT_STRETCH,KEY_SONG,RATE*3/2,440*exp2(4./12));
    pitch(FIT_STRETCH,KEY_CHORD,RATE*3/2,440*exp2(3./12));
    pitch(FIT_REPITCH,KEY_SONG,RATE,440*exp2(4./12));
    pitch(FIT_REPITCH,KEY_OFF,RATE*3/2,660);
    mix_and_pool();
    files();
}
