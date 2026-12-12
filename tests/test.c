// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void start(Engine *e, int bpm, int fx, int value) {
    Song s;
    song_init(&s);
    s.bpm=bpm;
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][0]=(Step){{60,0,80,fx,value}};
    engine_init(e,&s,NULL);
    engine_play(e,0,0,EMPTY);
}

static void advance(Engine *e, int frames) {
    float out[2*317];
    while (frames>0) {
        int n=frames>317 ? 317 : frames;
        engine_render(e,out,n);
        frames-=n;
    }
}

static void timing(void) {
    const int tempos[]={40,97,120,137,299,300};
    for (int i=0; i<6; i++) {
        Engine e;
        int bpm=tempos[i], frame=0;
        start(&e,bpm,NONE,0);
        for (int step=0; step<129; step++) {
            int at=(step*RATE*15+bpm-1)/bpm;
            advance(&e,at-frame);
            assert(e.step==(step ? (step-1)%16 : -1));
            advance(&e,1);
            assert(e.step==step%16 && e.tick==0);
            frame=at+1;
        }
    }
    Engine a,b;
    start(&a,120,NONE,0);
    start(&b,300,NONE,0);
    a.song.chain[0][1]=1;
    a.song.order[1][1]=2;
    a.song.chain[2][0]=3;
    advance(&a,96001);
    assert(a.row==0 && a.chain_row==1 && a.step==0);
    advance(&a,96000);
    assert(a.row==1 && a.chain_row==0);
    assert(b.step==-1);
    engine_play(&a,0,2,0);
    advance(&a,96001);
    assert(a.row==0 && !a.chain_row && a.voice[2].stage && !a.voice[0].stage);
    engine_stop(&a);
    float data[2];
    engine_render(&a,data,1);
    assert(data[0]==0 && data[1]==0);
    puts("timing, traversal, loop, stop and independent engines passed");
}

static void envelopes(void) {
    Engine e;
    start(&e,120,NONE,0);
    int *p=e.song.instrument[0].param;
    p[ATTACK]=p[DECAY]=p[RELEASE]=10;
    p[SUSTAIN]=50;
    Voice *v=&e.voice[0];
    advance(&e,240);
    assert(v->stage==RISE && v->env==0.5f);
    advance(&e,240);
    assert(v->stage==FALL && v->env==1);
    advance(&e,480);
    assert(v->stage==HOLD && v->env==0.5f);
    note_off(&e,0);
    advance(&e,240);
    assert(v->stage==TAIL && v->env==0.25f);
    advance(&e,240);
    assert(v->stage==IDLE && v->env==0);
    p[ATTACK]=p[DECAY]=p[RELEASE]=0;
    note_on(&e,0,70,0,100);
    advance(&e,1);
    assert(v->stage==HOLD);
    note_off(&e,0);
    advance(&e,1);
    assert(!v->stage);
    puts("ADSR including zero times passed");
}

static void effects(void) {
    Engine e;
    Voice *v=&e.voice[0];
    start(&e,120,ARP,0x47);
    advance(&e,1);
    double root=v->increment;
    advance(&e,1000);
    assert(v->arp==4 && v->increment>root);
    advance(&e,1000);
    assert(v->arp==7);
    advance(&e,4000);
    assert(v->arp==0 && v->increment==root);
    start(&e,120,PITCH,20);
    advance(&e,5001);
    assert(v->pitch==100 && v->increment>root);
    start(&e,120,VOLUME,0xfc);
    advance(&e,5001);
    assert(v->level==60);
    start(&e,120,RETRIG,2);
    advance(&e,2000);
    assert(v->stage==FALL);
    advance(&e,1);
    assert(v->stage==RISE && v->age==1);
    advance(&e,2000);
    assert(v->age==1);
    start(&e,120,CUT,3);
    advance(&e,3000);
    assert(v->stage);
    advance(&e,1);
    assert(v->stage==IDLE);
    start(&e,120,TEMPO,200);
    advance(&e,3600);
    assert(e.step==0 && e.bpm==200);
    advance(&e,1);
    assert(e.step==1);
    puts("ARP PIT VOL RTR CUT BPM passed");
}

static void write_file(const char *path, const void *data, size_t n) {
    FILE *f=fopen(path,"wb");
    assert(f && fwrite(data,1,n,f)==n && !fclose(f));
}

static void wav(void) {
    Bank bank={0};
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    assert(bank.slot[0].channels==1 && bank.slot[1].channels==2);
    const char *path="build/bad.wav";
    unsigned char wave[]={
        'R','I','F','F',40,0,0,0,'W','A','V','E','f','m','t',' ',16,0,0,0,
        1,0,1,0,192,93,0,0,128,187,0,0,2,0,16,0,'d','a','t','a',4,0,0,0,0,0,0,64};
    write_file(path,wave,sizeof wave);
    assert(sample_load(&bank.slot[2],path));
    for (size_t n=0; n<sizeof wave; n++) {
        write_file(path,wave,n);
        assert(!sample_load(&bank.slot[2],path));
    }
    const int corrupt[]={0,4,8,16,20,22,24,28,32,34,40};
    for (size_t i=0; i<sizeof corrupt/sizeof *corrupt; i++) {
        wave[corrupt[i]]^=255;
        write_file(path,wave,sizeof wave);
        assert(!sample_load(&bank.slot[2],path));
        wave[corrupt[i]]^=255;
    }
    Engine e;
    start(&e,120,NONE,0);
    e.bank=&bank;
    int *p=e.song.instrument[0].param;
    p[TYPE]=SAMPLE;
    p[SLOT]=2;
    p[ATTACK]=p[DECAY]=0;
    p[SUSTAIN]=100;
    p[PAN]=-100;
    float out[10];
    engine_render(&e,out,2);
    Voice *v=&e.voice[0];
    assert(v->position==1 && out[0]==0 && out[3]==0);
    float expected=0.25f*v->g*v->g*v->a*80*70*80*0.00000045f;
    assert(fabsf(out[2]-expected/(1+expected))<1e-6f);
    advance(&e,3);
    assert(!v->stage);
    bank_free(&bank);
    puts("WAV mono/stereo, truncations, invalid headers, interpolation and pan passed");
}

static void mixer(void) {
    Song song;
    song_init(&song);
    Engine e;
    Bank bank={0};
    assert(sample_load(&bank.slot[0],"app/samples/01.wav"));
    engine_init(&e,&song,&bank);
    float out[2048];
    for (int type=0; type<TYPES; type++) {
        int *p=e.song.instrument[0].param;
        p[TYPE]=type;
        p[GAIN]=p[RESONANCE]=p[SUSTAIN]=100;
        p[ATTACK]=0;
        for (int pass=0; pass<2; pass++) {
            p[CUTOFF]=pass ? 20000 : 30;
            for (int t=0; t<TRACKS; t++) {
                e.song.volume[t]=100;
                note_on(&e,t,60,0,100);
            }
            engine_render(&e,out,1024);
            float peak=0;
            for (int i=0; i<2048; i++) {
                assert(isfinite(out[i]) && fabsf(out[i])<=1);
                if (fabsf(out[i])>peak) peak=fabsf(out[i]);
            }
            assert(peak>0);
            for (int t=0; t<TRACKS; t++) e.song.volume[t]=0;
            engine_render(&e,out,1024);
            for (int i=0; i<2048; i++) assert(out[i]==0);
        }
    }
    bank_free(&bank);
    puts("all seven sources, filter extremes, four-track clipping and mute passed");
}

static void songs(void) {
    Song a,b;
    char error[128];
    assert(song_load(&a,"app/songs/demo.bsong",error,sizeof error));
    a.chain[127][15]=127;
    a.phrase[127][15]=(Step){{OFF,63,0,TEMPO,300}};
    a.instrument[63].param[PAN]=-100;
    const char *path="build/test.bsong";
    assert(song_save(&a,path));
    assert(song_load(&b,path,error,sizeof error));
    assert(!memcmp(&a,&b,sizeof a));
    const char *bad[]={"","BRICKSYNTH 2\nend","BRICKSYNTH 1\nmix 120 0 0 0 0",
        "BRICKSYNTH 1\nend","BRICKSYNTH 1\nmix 120 0 0 0 0\nend\nextra"};
    for (size_t i=0; i<sizeof bad/sizeof *bad; i++) {
        write_file(path,bad[i],strlen(bad[i]));
        assert(!song_load(&b,path,error,sizeof error) && error[0]);
    }
    const char *records[]={"chain -1 0 0","chain 0 0 -2","order 0 0 -100","order 0 4 2",
        "step 128 0 60 0 80 0 0","step 0 0 60 0 80 6 39","step 0 0 60 0 80 1 256",
        "step 0 0 60 -1 80 0 0","step 0 0 -1 0 80 7 0","mix 120 0 0 0 101",
        "inst 0 7 70 0 5 140 60 180 12000 10 50 2 25 0","chain 1 0 999999999999999999999",
        "mix 39 1 1 1 1","chain 0 0 1 1","step x","mix 300 1 1 1 1junk","unknown"};
    for (size_t i=0; i<sizeof records/sizeof *records; i++) {
        char buf[512];
        snprintf(buf,sizeof buf,"BRICKSYNTH 1\nmix 120 0 0 0 0\n%s\nend\n",records[i]);
        write_file(path,buf,strlen(buf));
        assert(!song_load(&b,path,error,sizeof error));
    }
    assert(!memcmp(&a,&b,sizeof a));
    puts("song round-trip, malformed records and transactional load passed");
}

static void *producer(void *data) {
    Queue *q=data;
    for (int i=0; i<100000; i++)
        while (!enqueue(q,(Command){.type=PREVIEW,.note=i%128,.level=90},NULL)) {}
    return NULL;
}
static void queue_test(void) {
    Queue *q=calloc(1,sizeof *q);
    assert(q);
    atomic_init(&q->head,0);
    atomic_init(&q->tail,0);
    Engine e;
    start(&e,120,NONE,0);
    Song s=e.song;
    s.bpm=150;
    assert(enqueue(q,(Command){.type=SYNC},&s));
    s.bpm=200;
    for (int i=1; i<CAPACITY-1; i++) assert(enqueue(q,(Command){.type=STOP},NULL));
    assert(!enqueue(q,(Command){.type=STOP},NULL));
    process_commands(q,&e);
    assert(e.bpm==150 && !e.playing);
    assert(enqueue(q,(Command){.type=PLAY,.phrase=EMPTY},NULL));
    process_commands(q,&e);
    assert(e.playing && e.step==-1);
    pthread_t thread;
    assert(!pthread_create(&thread,NULL,producer,q));
    for (int n=0; n<100000; n++) {
        unsigned i=atomic_load(&q->tail);
        while (i==atomic_load_explicit(&q->head,memory_order_acquire)) {}
        assert(q->cmd[i].note==n%128);
        atomic_store_explicit(&q->tail,(i+1)%CAPACITY,memory_order_release);
    }
    assert(!pthread_join(thread,NULL));
    free(q);
    puts("SPSC full, FIFO, snapshot, transport and threaded wraparound passed");
}

static void golden(void) {
    Engine e;
    start(&e,120,ARP,0x47);
    e.song.phrase[0][1]=(Step){{64,1,75,RETRIG,3}};
    e.song.instrument[1].param[TYPE]=PULSE;
    e.song.instrument[1].param[WIDTH]=27;
    e.song.phrase[0][2]=(Step){{OFF,0,100,NONE,0}};
    assert(render_wav(&e,"build/golden.wav",1));
    Sample sample={0};
    assert(sample_load(&sample,"build/golden.wav"));
    assert(sample.frames==RATE && sample.channels==2 && sample.rate==RATE);
    uint32_t hash=2166136261u;
    for (int i=0; i<2*RATE; i++) hash=(hash^(uint16_t)sample.pcm[i])*16777619u;
    free(sample.pcm);
    printf("golden PCM hash %08x\n",hash);
    fflush(stdout);
    assert(hash==0xd45d7889u);
}

int main(void) {
    timing();
    envelopes();
    effects();
    wav();
    mixer();
    songs();
    queue_test();
    golden();
    return 0;
}
