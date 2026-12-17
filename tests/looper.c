// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <pthread.h>
#include <unistd.h>
#include <stdlib.h>

// Interpose the test executable's heap and mutex calls, including
// command processing and publication, with the feature running.
static bool rendering;
void *__real_malloc(size_t);
void *__real_calloc(size_t,size_t);
void *__real_realloc(void *,size_t);
void __real_free(void *);
int __real_pthread_mutex_lock(pthread_mutex_t *);
void *__wrap_malloc(size_t n) { assert(!rendering); return __real_malloc(n); }
void *__wrap_calloc(size_t n,size_t m) { assert(!rendering); return __real_calloc(n,m); }
void *__wrap_realloc(void *p,size_t n) { assert(!rendering); return __real_realloc(p,n); }
void __wrap_free(void *p) { assert(!rendering); __real_free(p); }
int __wrap_pthread_mutex_lock(pthread_mutex_t *m) { assert(!rendering); return __real_pthread_mutex_lock(m); }

static Engine e;
static Queue q;
static Song s;
static Looper loop;
static float out[2*BLOCK];

static void command(int op, int index, int value) {
    assert(enqueue(&q,(Command){.type=LIVE_LOOP,.looper=&loop,.row=op,.track=index,.level=value},NULL));
    rendering=true;
    process_commands(&q,&e);
    rendering=false;
}

static void run(int n, float signal) {
    while (n>0) {
        float src[2*BLOCK];
        int m=n>BLOCK ? BLOCK : n;
        for (int i=0; i<m; i++) { src[2*i]=signal; src[2*i+1]=-signal; }
        rendering=true;
        capture_feed(&q.input,src,m);
        render_block(&q,&e,out,m);
        rendering=false;
        float copy[2*BLOCK];
        assert(view_pull(&q.view,copy,m)==(unsigned)m);
        assert(!memcmp(copy,out,2*m*sizeof(float)));
        atomic_store(&q.read,atomic_load(&q.write));
        n-=m;
    }
}

static void start(int meter, int bpm) {
    song_init(&s);
    s.enabled=0;
    s.rhythm.meter=meter;
    s.bpm=bpm;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    command(LP_CLEAR,0,0);
}

static void timing(void) {
    int bpms[]={70,92,120,137,174,300};
    LoopView *v=&loop.view;
    for (int i=0; i<METERS; i++) {
        int bpm=bpms[i];
        start(i,bpm);
        int n=(2*bar_units(&s)+bpm-1)/bpm;
        command(LP_CYCLE,2,0);
        run(n-1,.25f);
        assert(v->state==LP_REC && !v->layers);
        run(1,.25f);
        assert(v->frames==n && v->state==LP_PLAY && v->layers==1 && !v->pos);
        run(41,0);
        assert(out[0]>.24f && out[1]<-.24f);
        engine_stop(&e);
        run(1,0);
        assert(v->state==LP_STOP && !v->pos && !out[0]);
        engine_play(&e,0,0,EMPTY);
        run(1,0);
        assert(v->pos==1 && out[0]>.24f);
        printf("%d BPM %s two bars %d frames\n",bpm,meters[i].name,n);
    }
    start(0,120);
    run(101,0);
    command(LP_CYCLE,0,0);
    run(96000-101,0);
    assert(v->state==LP_ARM);
    run(96000+57,.1f);
    command(LP_CYCLE,0,0);
    assert(v->state==LP_PLAY && v->frames==96000 && v->pos==57);
    start(0,120);
    assert(enqueue(&q,(Command){.type=PLAY,.phrase=EMPTY,.lead=LEAD_LOOP,.click.bars=1},NULL));
    command(LP_CYCLE,0,0);
    run(96000-17,0);
    assert(q.count.remaining==1 && v->state==LP_ARM);
    run(97,.2f);
    assert(!q.count.remaining && v->pos==80 && loop.pool[0]==6553);
    run(80000,.1f);
    command(LP_CYCLE,0,0);
    assert(v->frames==96000);
    run(15920,.3f);
    assert(loop.written==96000 && loop.pool[2*95999]==9830);
    assert(v->state==LP_PLAY && v->frames==96000);
    // Change tempo on the downbeat. Residual units from the preceding
    // bar can exceed the slower BPM, but must not defer the arm.
    start(0,299);
    run(1,0);
    command(LP_CYCLE,1,0);
    int bar=(bar_units(&s)+298)/299;
    run(bar-1,0);
    assert(v->state==LP_ARM);
    e.bpm=40;
    run(1,.5f);
    assert(v->state==LP_REC);
    start(5,40);
    command(LP_CYCLE,16,0);
    assert(v->error==LP_LONG && v->state==LP_STOP);

    // At 90 BPM the WAV ceiling fits 16 full bars and the pool fits
    // six such layers. Hit both limits independently of the 8-slot cap.
    start(FOUR_FOUR,90);
    command(LP_CYCLE,0,0);
    run(2048000,.1f);
    assert(v->state==LP_PLAY && v->error==LP_LIMIT && v->bars==16 && v->frames==2048000);
    for (int i=1; i<6; i++) {
        command(LP_CYCLE,0,0);
        run(1,.1f);
        command(LP_CYCLE,0,0);
        assert(v->layers==i+1);
        if (i<5) run(127999,0);
    }
    command(LP_CYCLE,0,0);
    assert(v->error==LP_FULL && v->layers==6 && v->state==LP_PLAY);
}

static void layers(void) {
    // Arm after the first downbeat. Punch just one frame in bar two,
    // monitoring the right channel on both sides. The input must be
    // pulled once, and the unwritten area must hide older pool data.
    start(FOUR_FOUR,120);
    command(LP_CYCLE,2,0);
    run(192001,0);
    command(LP_CYCLE,2,0);
    run(95999,0);
    assert(loop.view.state==LP_WAIT);
    capture_config(&q.input,INPUT_RIGHT,0,false);
    atomic_store(&q.input.gain,50);
    run(1,-.5f);
    assert(out[0]==.25f && out[1]==.25f);
    command(LP_CYCLE,2,0);
    Sample punch=looper_bounce(&loop.view,loop.pool);
    for (int i=0; i<punch.frames; i++) for (int c=0; c<2; c++)
        assert(punch.pcm[2*i+c]==(i==96000 ? 16383 : 0));
    free(punch.pcm);
    capture_config(&q.input,INPUT_AUTO,0,false);
    atomic_store(&q.input.gain,0);

    start(0,120);
    LoopView *v=&loop.view;
    for (int i=1; i<=8; i++) {
        command(LP_CYCLE,1,10);
        run(480,0);
        run(1,.125f);
        run(96000-481,0);
        assert(v->layers==i && v->state==LP_PLAY);
        Sample b=looper_bounce(v,loop.pool);
        assert(b.frames==96000 && b.pcm[0]==4095*i && b.pcm[1]==-4095*i);
        for (int k=2; k<b.frames*2; k++) assert(b.pcm[k]==0);
        if (i==2) {
            assert(sample_save(&b,"build/looper.wav"));
            Sample file={0};
            assert(sample_load(&file,"build/looper.wav") && file.frames==b.frames);
            assert(!memcmp(b.pcm,file.pcm,4*b.frames));
            free(file.pcm);
            remove("build/looper.wav");
        }
        free(b.pcm);
    }
    command(LP_CYCLE,1,0);
    assert(v->error==LP_FULL);
    command(LP_MUTE,0,0);
    command(LP_LEVEL,1,50);
    command(LP_VOLUME,0,50);
    command(LP_UNDO,0,0);
    assert(v->layers==7);
    command(LP_REDO,0,0);
    assert(v->layers==8);
    command(LP_DELETE,2,0);
    assert(v->layers==7 && v->layer[2].slot==3);
    command(LP_SEND,0,40);
    atomic_store(&q.jam.enabled,JAM_RUNNING);
    run(1,0);
    atomic_store(&q.jam.enabled,0);
    assert(fabs(out[0]-5.5*4095/65536)<.0001 && q.jam.ring[0].pcm[0]==out[0]);
    assert(e.bus.echo_left && e.bus.room_left);
    for (int t=0; t<TRACKS; t++) assert(!e.stem[t][0]);
    command(LP_SILENT,0,0);
    Sample silent=looper_bounce(v,loop.pool);
    assert(!silent.pcm[0]);
    free(silent.pcm);
    command(LP_HALT,0,0);
    assert(!v->state && v->layers==7);
}

// A whole beat of the real factory/CC0 drum attack, repeated on a
// known grid. The pack itself contains no tempo-labelled drum loops.
static void beats(const Sample *hit, const char *name, int bpm) {
    int n=lround(16.*60*hit->rate/bpm);
    Sample a={hit->rate,hit->channels,n,calloc(n,2*hit->channels)};
    assert(a.pcm);
    for (int i=0; i<16; i++) {
        int start=lround(i*60.*hit->rate/bpm);
        int size=hit->rate*60/bpm;
        if (size>hit->frames) size=hit->frames;
        if (size>n-start) size=n-start;
        memcpy(a.pcm+start*a.channels,hit->pcm,size*2*a.channels);
    }
    Tempo t=tempo_detect(&a);
    int bars=loop_bars(&s,&a,a.frames,t.bpm);
    printf("%s grid %d -> %d BPM %d bars\n",name,bpm,t.bpm,bars);
    assert(abs(t.bpm-bpm)<=1 && bars==4);
    free(a.pcm);
}

static void detect(void) {
    int bpm[]={70,92,120,140,174};
    Bank bank={0};
    song_init(&s);
    for (int j=0; j<5; j++) {
        int rate=j%2 ? RATE : 44100;
        int n=lround(16.*60*rate/bpm[j]);
        Sample *a=bank.slot+j;
        *a=(Sample){rate,2,n,calloc(n,4)};
        assert(a->pcm);
        for (int k=0; k<16; k++) a->pcm[2*lround(k*60.*rate/bpm[j])+1]=20000;
        Tempo t=bank_tempo(&bank,j);
        int bars=loop_bars(&s,a,n,t.bpm);
        printf("click %d -> %d BPM, %d bars\n",bpm[j],t.bpm,bars);
        assert(abs(t.bpm-bpm[j])<=1 && bars==4 && !t.weak);
        assert(tempo_choice(t,1)==2*t.bpm && tempo_choice(t,-1)==(t.bpm+1)/2);
        for (int i=0; i<2*n; i++) a->pcm[i]=10000*sin(440.*6.283185307*i/rate);
        assert(!tempo_detect(a).bpm && bank_tempo(&bank,j).bpm==t.bpm);
    }
    bank_free(&bank);
    for (int i=0; i<2; i++) {
        assert(sample_load(bank.slot+i,i ? "app/samples/01.wav" : "app/samples/00.wav"));
        assert(!bank_tempo(&bank,i).bpm);
        beats(bank.slot+i,i ? "Factory snare" : "Factory kick",i ? 92 : 70);
    }
    if (!access("build/soundpack/00.wav",F_OK)) {
        assert(pack_load(&bank,"build"));
        for (int i=SAMPLES; i<BANK_SLOTS; i++) assert(bank.tempo[i].cached && !bank.tempo[i].bpm);
        beats(bank.slot+SAMPLES+70,"CC0 live kick",120);
        beats(bank.slot+SAMPLES+71,"CC0 live snare",140);
        beats(bank.slot+SAMPLES+72,"CC0 live hat",174);
    }
    bank_free(&bank);
    int *p=s.source[0].param;
    p[SOURCE_TYPE]=LOOP;
    p[L_LENGTH]=LENGTH_DETECT;
    p[L_FIT]=FIT_REPITCH;
    s.instrument[p[PATCH_ID]].param[TYPE]=SAMPLE;
    s.bpm=120;
    s.enabled=1;
    bank.slot[0]=(Sample){RATE,1,4*RATE,calloc(4*RATE,2)};
    bank.tempo[0].bpm=60;
    engine_init(&e,&s,&bank);
    engine_play(&e,0,0,EMPTY);
    engine_render(&e,out,1);
    assert(e.player[0].end==bar_units(&s));
    bank.tempo[0]=(Tempo){.cached=true};
    engine_play(&e,0,0,EMPTY);
    engine_render(&e,out,1);
    assert(e.player[0].end==2*bar_units(&s));
    assert(song_save(&s,"build/detect.tfly"));
    Song read;
    char error[96];
    assert(song_load(&read,"build/detect.tfly",error,sizeof error));
    assert(read.source[0].param[L_LENGTH]==LENGTH_DETECT);
    s.instrument[0].param[SLOT]=SAMPLES+1;
    s.arrangement.count=s.arrangement.length=1;
    s.arrangement.scene[0].fade=1;
    scene_capture(&s.arrangement.scene[0].state,&s);
    assert(song_save(&s,"build/detect-scene.tfly"));
    assert(song_load(&read,"build/detect-scene.tfly",error,sizeof error));
    assert(read.instrument[0].param[SLOT]==SAMPLES+1);
    assert(read.arrangement.scene[0].state.source[0].param[L_LENGTH]==LENGTH_DETECT);
    bank_free(&bank);
}

static void midi(void) {
    MidiEvent m={MIDI_ON,0,60,100};
    assert(!loop_button(&q,m));
    atomic_store(&q.loop_map,61|(193<<16));
    assert(loop_button(&q,m) && atomic_exchange(&q.loop_buttons,0)==1);
    assert(loop_button(&q,m) && !atomic_load(&q.loop_buttons));
    assert(loop_button(&q,(MidiEvent){MIDI_OFF,0,60,0}));
    assert(loop_button(&q,(MidiEvent){MIDI_PEDAL,1,64,1}));
    assert(atomic_exchange(&q.loop_buttons,0)==2);
    MidiParser p={0};
    assert(!midi_read(&p,0xb1,&m,true) && !midi_read(&p,67,&m,true));
    assert(midi_read(&p,115,&m,true) && m.type==MIDI_CC);
    atomic_store(&q.loop_map,196);
    assert(loop_button(&q,m) && atomic_exchange(&q.loop_buttons,0)==1);
}

int main(void) {
    atomic_store(&q.view.enabled,1);
    assert(looper_init(&loop));
    assert(4*LIVE_POOL+WAV_LIMIT+sizeof loop+CAPACITY*sizeof(LoopView)<64000000);
    timing();
    layers();
    midi();
    detect();
    // Exercise the same callback guards on both sidechains and the master.
    song_init(&s);
    s.fx[COMP_ON]=s.fx[COMP_AUTO]=s.fx[PUMP_ON]=s.fx[PUMP_KEY]=1;
    s.fx[PUMP_MASK]=TRACK_MASK;
    for (int t=0; t<TRACKS; t++) s.order[0][t]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(60,0,100,NONE,0,0);
    for (int mode=0; mode<=1; mode++) {
        s.fx[PUMP_MODE]=mode;
        engine_init(&e,&s,NULL);
        engine_play(&e,0,0,EMPTY);
        run(2048,0);
        assert(e.bus.master.pump>0 && e.bus.master.comp.reduction>0);
    }
    free(loop.pool);
    puts("looper passed");
}
