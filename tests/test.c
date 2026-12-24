// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// A rename may reach the card before the data does. Power lost in between
// would replace the last good song with an empty file.
static int flushed, unflushed;
int __real_fsync(int fd);
int __wrap_fsync(int fd) { flushed++; return __real_fsync(fd); }
int __real_rename(const char *from, const char *to);
int __wrap_rename(const char *from, const char *to) {
    if (!flushed) unflushed++;
    flushed=0;
    return __real_rename(from,to);
}
static void durable_save(void) {
    static Song s;
    song_init(&s);
    flushed=unflushed=0;
    assert(song_save(&s,"build/durable.tfly") && !unflushed);
    assert(!song_save(&s,"build/missing-folder/durable.tfly"));
    remove("build/durable.tfly");
}

static void start(Engine *e, int bpm, int fx, int value) {
    static Song s;
    song_init(&s);
    s.bpm=bpm;
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(60,0,80,fx,value,0);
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
        static Engine e;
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
    static Engine a,b;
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
    assert(a.row==0 && !a.chain_row && a.voice[2][0].stage && !a.voice[0][0].stage);
    engine_stop(&a);
    float data[2];
    engine_render(&a,data,1);
    assert(data[0]==0 && data[1]==0);
    puts("timing, traversal, loop, stop and independent engines passed");
}

static void envelopes(void) {
    static Engine e;
    start(&e,120,NONE,0);
    int *p=e.song.instrument[0].param;
    p[ATTACK]=p[DECAY]=p[RELEASE]=10;
    p[SUSTAIN]=50;
    Voice *v=&e.voice[0][0];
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
    static Engine e;
    Voice *v=&e.voice[0][0];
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
    static Engine e;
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
    Voice *v=&e.voice[0][0];
    assert(v->position==1 && out[0]==0 && out[3]==0);
    float expected=0.25f*v->coeff[A3]*80*70*80*0.00000045f;
    assert(fabsf(out[2]-expected)<1e-6f);
    advance(&e,3);
    assert(!v->stage);
    bank_free(&bank);
    puts("WAV mono/stereo, truncations, invalid headers, interpolation and pan passed");
}

static void mixer(void) {
    Song song;
    song_init(&song);
    static Engine e;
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
            engine_stop(&e);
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
    puts("all sources, filter extremes, eight-track clipping and mute passed");
}

static void songs(void) {
    static Song a,b;
    char error[128];
    assert(song_load(&a,"tests/fixtures/prism-drift.tfly",error,sizeof error));
    for (int t=4; t<TRACKS; t++) {
        assert(!a.source[t].param[SOURCE_TYPE] && !a.send[t][0] && !a.send[t][1]);
        for (int i=0; i<ROWS; i++) assert(a.order[i][t]==EMPTY);
    }
    a.chain[127][15]=127;
    a.phrase[127][15][0]=make_step(OFF,63,0,TEMPO,300,0);
    a.instrument[63].param[PAN]=-100;
    const char *path="build/test.tfly";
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
    static Engine e;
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
    // The next edit reuses the first slot. Include an unlinked rule,
    // a distant step and a subsequent clear in the same callback.
    s.rule[PHRASES-1][15][5].hits=3;
    assert(enqueue(q,(Command){.type=SYNC},&s));
    assert(q->cmd[0].grid==(UINT64_C(1)<<63));
    s.phrase[256][0][0]=make_step(60,0,100,GATE,65535,5);
    assert(enqueue(q,(Command){.type=SYNC},&s));
    s.rule[PHRASES-1][15][5].hits=0;
    assert(enqueue(q,(Command){.type=SYNC},&s));
    process_commands(q,&e);
    assert(!memcmp(&s,&e.song,sizeof s));
    assert(enqueue(q,(Command){.type=VARY_PREVIEW,.restore=true},&s));
    assert(enqueue(q,(Command){.type=SYNC},&s));
    assert(q->cmd[4].grid==UINT64_MAX);
    process_commands(q,&e);
    assert(!memcmp(&s,&e.song,sizeof s));
    pthread_t thread;
    assert(!pthread_create(&thread,NULL,producer,q));
    for (int n=0; n<100000; n++) {
        unsigned i=atomic_load(&q->tail);
        while (i==atomic_load_explicit(&q->head,memory_order_acquire)) {}
        assert(q->cmd[i].note==n%128);
        atomic_store_explicit(&q->tail,(i+1)%CAPACITY,memory_order_release);
    }
    assert(!pthread_join(thread,NULL));
    atomic_init(&q->read,0);
    atomic_init(&q->write,0);
    atomic_init(&q->ready,0);
    e.song.source[7].param[SOURCE_TYPE]=TUMBLER;
    engine_play(&e,255,0,EMPTY);
    for (int n=0; n<CAPACITY; n++) {
        advance(&e,512);
        publish(q,&e);
    }
    assert(atomic_load(&q->write)==CAPACITY-1 && q->live[0].frame==512);
    assert(((q->live[0].position>>8)&255)==255 && q->live[0].scene[7].count==1);
    engine_record(&e,7,16,42);
    advance(&e,RATE*3);
    publish(q,&e);
    assert(atomic_load(&q->ready) && q->result.id==42 && q->result.count==16);
    int notes=0;
    for (int i=0; i<16; i++) for (int k=0; k<VOICES; k++)
        if (q->result.step[i][k].note!=EMPTY) notes++;
    assert(notes>0 && q->result.track==7);
    assert(song_insert(&s,&q->result,0)==0 && s.order[0][7]>=0);
    atomic_store(&q->read,CAPACITY-1);
    publish(q,&e);
    assert(!atomic_load(&q->write) && q->live[CAPACITY-1].frame==e.frame);
    free(q);
    puts("Visual ring saturation and independent Tumbler take passed");
    puts("SPSC full, FIFO, snapshot, transport and threaded wraparound passed");
}

static void golden(void) {
    static Engine e;
    start(&e,120,ARP,0x47);
    e.song.phrase[0][1][0]=make_step(64,1,75,RETRIG,3,0);
    e.song.instrument[1].param[TYPE]=PULSE;
    e.song.instrument[1].param[WIDTH]=27;
    e.song.phrase[0][2][0]=make_step(OFF,0,100,NONE,0,0);
    assert(render_wav(&e,"build/golden.wav",1));
    Sample sample={0};
    assert(sample_load(&sample,"build/golden.wav"));
    assert(sample.frames==RATE && sample.channels==2 && sample.rate==RATE);
    uint32_t hash=2166136261u;
    for (int i=0; i<2*RATE; i++) hash=(hash^(uint16_t)sample.pcm[i])*16777619u;
    free(sample.pcm);
    printf("golden PCM hash %08x\n",hash);
    fflush(stdout);
    assert(hash==0xc29d9a0bu);
}

static void migration(void) {
    const char *path="build/migration.tfly";
    char error[128];
    const char *v1="BRICKSYNTH 1\nmix 120 80 70 60 50\norder 15 3 7\nchain 7 15 5\n"
                   "step 5 2 64 9 88 1 71\nend\n";
    static Song a,b;
    write_file(path,v1,strlen(v1));
    assert(song_load(&a,path,error,sizeof error));
    assert(a.enabled==8);
    assert(a.order[15][3]==7 && a.order[16][3]==EMPTY && a.order[255][3]==EMPTY);
    assert(a.chain[7][15]==5 && a.phrase[5][2][0].note==64);
    assert(!a.source[3].param[SOURCE_TYPE] && !a.scale && !a.mod[0][AMOUNT]);
    for (int t=4; t<TRACKS; t++)
        assert(a.order[15][t]==EMPTY && !a.source[t].param[SOURCE_TYPE]);
    a.enabled|=128;
    a.order[255][7]=127;
    a.mod[7][AMOUNT]=-100;
    a.mod[7][FROM]=INPUTS-1;
    a.mod[7][DEST]=MOD_SPEED;
    a.phrase[127][15][5]=make_step(127,63,100,GATE,255,0);
    a.source[2].param[SPIN]=-40;
    assert(song_save(&a,path) && song_load(&b,path,error,sizeof error));
    assert(!memcmp(&a,&b,sizeof a));
    const char *bad[]={"source -1","source 4 0 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0",
        "source 0 2 0 0 8 40 2500 13 70 100 1 1 45 10 2 1 0 1 1",
        "source 0 2 0 0 8 40 2500 12 70 100 1 1 46 10 2 1 0 1 1",
        "source 0 2 0 0 8 40 2500 12 70 100 0 1 45 10 2 1 0 1 1",
        "source 0 2 0 0 8 40 2500 12 70 100 1 1 45 10 2 1 0 1 1 2",
        "key 60 -1 1","key 128 1 1","key 0 0 0","order 256 1 1","chain 1 16 1",
        "mod 8 0 0 0 0","mod 0 26 0 0 100","mod 0 0 4 0 0","mod 0 0 1 11 90",
        "mod 0 0 0 0 -101","lfo 1 5 1 1","lfo 2 1 1 1","lfo 0 0 -1 0","lfo 0 0 1 65",
        "lane 0 0 6 60 0 0 0 0","lane 0 0 0 60 0 0 0 0","lane 0 0 5 60 0 0 7 256"};
    for (size_t i=0; i<sizeof bad/sizeof *bad; i++) {
        char buf[512];
        snprintf(buf,sizeof buf,"BRICKSYNTH 2\nmix 120 0 0 0 0\nkey 60 2 1\n%s\nend\n",bad[i]);
        write_file(path,buf,strlen(buf));
        assert(!song_load(&b,path,error,sizeof error) && strstr(error,"line 4"));
        assert(!memcmp(&a,&b,sizeof b));
    }
    static Engine e;
    engine_init(&e,&a,NULL);
    engine_play(&e,254,0,EMPTY);
    advance(&e,96001);
    assert(e.row==255);
    advance(&e,96000);
    assert(!e.row);
    puts("v1 migration, v4 boundary round-trip, malformed v2 and 256-row traversal passed");
}

static void scales_and_voices(void) {
    static Engine e;
    start(&e,120,NONE,0);
    Song *s=&e.song;
    // One character per semitone (A=10, B=11), in on-disk order.
    static const char *const expected[]={
        "0123456789AB","024579B","023578A","023579A","013578A","024679B",
        "02479","0357A","02378","02468A","024579A","013568A","023578B",
        "023579B","03567A","0157A","0156A","01378","014578A","023678B",
        "0134679A","0235689B"
    };
    _Static_assert(sizeof expected/sizeof *expected==SCALES,"Test each scale");
    const char *path="build/scales.tfly";
    char error[96];
    static Song loaded;
    for (int i=0; i<SCALES; i++) {
        s->scale=i;
        int n=strlen(expected[i]);
        assert(scales[i].n==n);
        for (s->root=0; s->root<128; s->root++) {
            for (int j=0; j<128; j++) {
                char c=expected[i][j%n];
                int pitch=s->root+12*(j/n)+(c>='A' ? c-'A'+10 : c-'0');
                while (pitch>127) pitch-=12;
                assert(scale_note(s,j)==pitch && snap_note(s,pitch)==pitch);
                int x=snap_note(s,j);
                assert((unsigned)x<128 && snap_note(s,x)==x);
                int offset=(x-s->root+132)%12;
                assert(strchr(expected[i],"0123456789AB"[offset]));
                assert(abs(x-j)<=3);
            }
        }
        s->root=61;
        assert(song_save(s,path) && song_load(&loaded,path,error,sizeof error));
        assert(!memcmp(s,&loaded,sizeof loaded));
    }
    s->scale=SCALES;
    assert(song_save(s,path) && song_load(&loaded,path,error,sizeof error));
    s->scale=CHROMATIC;
    assert(!memcmp(s,&loaded,sizeof loaded));
    remove(path);
    printf("%d scales, 128 roots, degree and snap checks, round trips and unknown scale fallback passed\n",SCALES);
    s->scale=MAJOR;
    s->source[0].param[LOCK]=1;
    s->phrase[0][0][0].note=62;
    advance(&e,1);
    assert(e.voice[0][0].note==61);
    s->source[0].param[LOCK]=0;
    engine_play(&e,0,0,EMPTY);
    advance(&e,1);
    assert(e.voice[0][0].note==62);
    for (int k=1; k<VOICES; k++) note_on(&e,0,62+k,0,90);
    note_on(&e,0,90,0,90);
    assert(e.voice[0][0].note==90 && e.voice[0][1].note==63);
    e.voice[0][3].stage=IDLE;
    note_on(&e,0,91,0,90);
    assert(e.voice[0][3].note==91);
    note_on(&e,0,92,0,90);
    assert(e.voice[0][1].note==92);
    puts("Opt-in phrase snapping, free and oldest voices passed");
}

static void polyphony(void) {
    static Engine e;
    start(&e,120,NONE,0);
    engine_stop(&e);
    // Fill the pool from six tracks, then ask the other two for their share.
    for (int i=0; i<VOICE_BUDGET; i++) note_on(&e,i/VOICES,48+i,0,90);
    advance(&e,512);
    e.voice[0][1].level=e.voice[0][2].level=1;
    e.voice[0][5].level=e.voice[1][5].level=0;
    note_on(&e,7,90,0,90);
    assert(!e.voice[0][1].stage && e.voice[0][0].stage && e.voice[0][2].stage);
    assert(e.voice[0][5].stage && e.voice[7][0].note==90);
    note_on(&e,6,91,0,90);
    assert(e.voice[1][5].stage && !e.voice[1][0].stage);
    for (int t=5; t<TRACKS; t++) for (int i=0; i<12; i++) note_on(&e,t,60+i,0,90);
    for (int t=0; t<TRACKS; t++) {
        int active=0, latest=0;
        for (int k=0; k<VOICES; k++) {
            Voice *v=&e.voice[t][k];
            active+=v->stage!=IDLE;
            latest+=v->stage && v->note==(t<5 ? 48+t*VOICES+5 : 71);
        }
        assert(active==VOICE_BUDGET/TRACKS && latest==1);
    }
    // A simultaneous Tracker chord on every lane must obey the same cap.
    for (int t=0; t<TRACKS; t++) e.song.order[0][t]=0;
    for (int k=0; k<VOICES; k++) e.song.phrase[0][0][k]=make_step(60+k,0,90,NONE,0,0);
    engine_play(&e,0,0,EMPTY);
    advance(&e,1);
    assert(e.serial==TRACKS*VOICES);
    for (int t=0; t<TRACKS; t++) {
        int active=0;
        for (int k=0; k<VOICES; k++) active+=e.voice[t][k].stage!=IDLE;
        assert(active==VOICE_BUDGET/TRACKS && e.voice[t][VOICES-1].stage);
    }
    puts("Global voice cap, quiet/old priority, newest protection and eight-way sharing passed");
}

static void upper_tracks(void) {
    static Engine e;
    start(&e,120,NONE,0);
    Song *s=&e.song;
    s->source[7].param[SOURCE_TYPE]=BUTTERFLY;
    s->source[7].param[TWIN]=1;
    s->mod[7][FROM]=V5_INPUTS-1;
    s->mod[7][TARGET]=7;
    s->mod[7][DEST]=MOD_PAN;
    s->mod[7][AMOUNT]=100;
    s->send[7][1]=75;
    engine_play(&e,0,0,EMPTY);
    e.bus.live=(Performance){.mute=0x7f,.solo=0x80};
    advance(&e,512);
    assert(e.input[49] && e.mod[7][MOD_PAN] && e.bus.send[7][1]==0.75f);
    assert(!e.stem[0][0] && e.stem[7][0]);
    e.bus.live=(Performance){.mute=0x80,.solo=0x81};
    advance(&e,6000);
    assert(e.stem[0][0] && !e.stem[7][0]);
    puts("T8 twin mod source and target, sends and high-bit mute/solo ramps passed");
}

static uint32_t tumbler(int seed, int timing) {
    static Engine e;
    start(&e,137,NONE,0);
    int *p=e.song.source[0].param;
    p[SOURCE_TYPE]=TUMBLER; p[N_BALLS]=12; p[TIMING]=timing; p[PATCH_ID]=9;
    e.song.seed=seed;
    e.song.scale=HIRAJOSHI;
    engine_play(&e,0,0,EMPTY);
    uint32_t hash=2166136261u;
    int half=0;
    for (int frame=0; frame<4*RATE; frame++) {
        uint64_t before=e.serial;
        float out[2];
        engine_render(&e,out,1);
        if (e.serial==before) continue;
        int grid=timing==THIRTY_SECOND ? 360000 : 720000;
        if (timing) {
            assert((frame*137)%grid<137);
            if (e.tick==3) half++;
        } else assert((frame+1)%PHYSICS==0);
        for (int k=0; k<VOICES; k++) {
            Voice *v=&e.voice[0][k];
            if (v->serial<=before) continue;
            assert(v->instrument==9 && v->note==snap_note(&e.song,v->note));
            hash=(hash^frame)*16777619u;
            hash=(hash^(v->note*256+v->level))*16777619u;
        }
    }
    assert(e.serial>25 && (timing!=THIRTY_SECOND || half));
    uint64_t serial=e.serial;
    Scene last=e.generator[0].scene;
    engine_play(&e,0,0,EMPTY);
    advance(&e,4*RATE);
    assert(e.serial==serial && !memcmp(&last,&e.generator[0].scene,sizeof last));
    engine_stop(&e);
    advance(&e,RATE);
    assert(e.serial==serial && !memcmp(&last,&e.generator[0].scene,sizeof last));
    return hash;
}

// Independent vector RK4 with a table of intermediate offsets.
static void reference(double x[3], double rho, double h) {
    const double offset[]={0,0.5,0.5,1};
    double d[4][3];
    for (int k=0; k<4; k++) {
        double a[3];
        for (int j=0; j<3; j++) a[j]=x[j]+(k ? h*offset[k]*d[k-1][j] : 0);
        d[k][0]=10*(a[1]-a[0]);
        d[k][1]=a[0]*(rho-a[2])-a[1];
        d[k][2]=a[0]*a[1]-8*a[2]/3;
    }
    for (int j=0; j<3; j++) x[j]+=h*(d[0][j]+2*(d[1][j]+d[2][j])+d[3][j])/6;
}

static void butterfly_test(void) {
    double x[]={1,1,20};
    Lorenz l={1,1,20};
    for (int k=0; k<1500; k++) {
        reference(x,28,0.002);
        lorenz_step(&l,28,0.002);
        assert(fabs(x[0]-l.x)<1e-9 && fabs(x[1]-l.y)<1e-9 && fabs(x[2]-l.z)<1e-9);
    }
    static Engine e;
    start(&e,120,NONE,0);
    int *p=e.song.source[0].param;
    p[SOURCE_TYPE]=BUTTERFLY; p[TWIN]=1; p[BASS]=0; p[SPEED]=15;
    for (int i=0; i<3; i++) {
        p[DIVISION]=i;
        engine_play(&e,0,0,EMPTY);
        advance(&e,6000*(4>>i));
        assert(e.serial==2 && e.voice[0][0].pan==-70 && e.voice[0][1].pan==70);
        Lorenz *a=e.generator[0].scene.orbit;
        assert(a[0].x!=a[1].x);
        for (int j=2; j<8; j++) assert(e.input[j]!=0 && fabs(e.input[j])<=1);
    }
    p[DENSITY]=0;
    engine_play(&e,0,0,EMPTY);
    advance(&e,1500*CONTROL);
    assert(!e.serial && fabs(e.generator[0].scene.orbit[0].x-x[0])<1e-9);
    p[BASS]=1;
    advance(&e,5*RATE);
    assert(e.serial && e.voice[0][0].note<e.song.root);
    printf("Lorenz RK4 reference %.9f %.9f %.9f, rates, twin, density and bass passed\n",l.x,l.y,l.z);
}

static void modulation(void) {
    static Engine e;
    start(&e,120,NONE,0);
    e.song.lfo[0][SHAPE]=LFO_SQUARE;
    for (int i=0; i<MODS; i++) {
        int *m=e.song.mod[i];
        m[DEST]=i; m[AMOUNT]=i%2 ? -50 : 50;
    }
    advance(&e,1);
    Voice *v=&e.voice[0][0];
    assert(e.mod[0][MOD_GAIN]==0.0625f && e.mod[0][MOD_PAN]==-0.0625f);
    assert(!e.mod[1][MOD_GAIN] && v->coeff[LEFT_GAIN]>70 && v->coeff[LEFT_GAIN]<71);
    assert(v->increment>v->base && v->coeff[DUTY]>0.5f && v->coeff[DEPTH]<2.5f);
    advance(&e,64*50);
    assert(e.mod[0][MOD_GAIN]>0.49f && e.mod[0][MOD_GAIN]<0.5f);
    e.song.mod[MOD_GAIN][AMOUNT]=0;
    advance(&e,64);
    assert(e.mod[0][MOD_GAIN]>0.4f && e.mod[0][MOD_GAIN]<0.45f);
    e.song.source[0].param[SOURCE_TYPE]=TUMBLER;
    e.song.source[0].param[SPIN]=0;
    e.song.source[1].param[SOURCE_TYPE]=BUTTERFLY;
    e.song.source[1].param[TWIN]=1;
    e.song.mod[0][FROM]=LFOS+6+4;
    e.song.mod[0][TARGET]=2;
    engine_play(&e,0,0,EMPTY);
    advance(&e,100);
    assert(e.generator[0].scene.angle<0 && e.mod[2][MOD_CUTOFF]>0);
    for (int i=0; i<SHAPES; i++) {
        e.song.lfo[0][SHAPE]=i;
        e.song.lfo[0][SYNC_STEPS]=4;
        engine_play(&e,0,0,EMPTY);
        advance(&e,1);
        float first=e.input[0];
        advance(&e,64*94);
        assert(fabs(e.lfo[0].phase-94/375.0)<1e-10);
        if (i==LFO_HOLD) assert(e.input[0]==first);
        if (i==LFO_SINE) assert(e.input[0]>0.99f);
        if (i==LFO_SAW) assert(fabsf(e.input[0]+0.5f)<0.01f);
        if (i==LFO_TRIANGLE) assert(fabsf(e.input[0])<0.01f);
        advance(&e,64*282);
        if (i==LFO_HOLD) assert(first!=e.input[0]);
    }
    e.song.lfo[0][SHAPE]=LFO_SAW;
    engine_play(&e,0,0,EMPTY);
    advance(&e,31);
    e.bpm=197;
    advance(&e,34);
    assert(fabs(e.lfo[0].phase-(31*120+33*197)/(double)(RATE*60))<1e-12);
    puts("all LFO shapes, sync, track routing, signed smoothing, twin and spin passed");
}

static void recording(void) {
    static Engine e;
    start(&e,120,NONE,0);
    Song *s=&e.song;
    int *p=s->source[0].param;
    p[SOURCE_TYPE]=BUTTERFLY; p[TWIN]=1; p[BASS]=0; p[PATCH_ID]=5;
    s->chain[1][0]=1;
    s->phrase[2][15][5].level=0;
    engine_play(&e,0,0,EMPTY);
    engine_record(&e,0,17,11);
    advance(&e,96000);
    Recording *r=&e.recording;
    assert(r->count==16 && song_insert(s,r,0)==EMPTY);
    advance(&e,1);
    assert(r->count==17 && r->id==11 && song_insert(s,r,0)==1);
    assert(s->order[1][0]==2 && s->chain[2][0]==3 && s->chain[2][1]==4);
    assert(s->phrase[3][0][1].instrument==5 && s->phrase[3][0][0].fx==GATE);
    assert(s->phrase[3][1][0].note==EMPTY && s->phrase[3][1][2].note!=EMPTY);
    assert(!memcmp(s->phrase[4][0],r->step[16],sizeof r->step[16]));
    assert(s->phrase[4][1][0].note==EMPTY);
    p[SOURCE_TYPE]=PHRASE_SOURCE;
    engine_play(&e,1,0,EMPTY);
    advance(&e,1);
    assert(e.serial==2 && e.voice[0][1].instrument==5);
    r->length=r->count=17;
    for (int i=0; i<ROWS; i++) s->order[i][0]=0;
    Song copy=*s;
    assert(song_insert(s,r,0)==EMPTY && !memcmp(s,&copy,sizeof copy));
    puts("17-step polyphonic take, storage isolation, playback and full order passed");
}

static void track_switches(void) {
    static Engine e, ref;
    static Queue q;
    Song s;
    song_init(&s);
    s.enabled=1;
    s.source[1].param[SOURCE_TYPE]=BUTTERFLY;
    s.source[2].param[SOURCE_TYPE]=TUMBLER;
    s.source[2].param[N_BALLS]=BALLS;
    s.send[1][0]=s.send[2][1]=100;
    s.order[0][7]=s.order[255][7]=0;
    s.chain[0][0]=s.chain[0][15]=0;
    s.phrase[0][0][0]=make_step(60,0,90,TEMPO,240,0);
    s.automation.count=1;
    s.automation.move[0].fx=(Performance){.mute=128,.solo=2};
    Plan plan;
    assert(export_plan(&s,0,&plan) && plan.frames==2*RATE && plan.bars==1);
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    note_on(&e,7,60,0,100);
    live_event(&e,(MidiEvent){MIDI_ON,0,60,100},1,0,60);
    engine_record(&e,2,16,1);
    float out[2];
    for (int i=0; i<2*RATE+1; i++) {
        engine_render(&e,out,1);
        assert(!out[0] && !out[1]);
        for (int t=1; t<TRACKS; t++) assert(!e.stem[t][0] && !e.stem[t][1]);
    }
    assert(!e.serial && !e.live_count && !e.recording.length && !e.row && !e.chain_row && !e.step);
    assert(!e.bus.active.solo && !e.bus.active.mute && !e.bus.send[1][0] && !e.bus.send[2][1]);
    assert(!e.generator[1].rng && !e.generator[2].rng && !e.generator[2].scene.count);
    assert(!e.input[LFOS+6] && e.bpm==120);

    // Rejoin in the middle of a non-integral step. Another SYNC before
    // the edge must not bypass the pending reset, even with a seed edit.
    s.bpm=137;
    s.instrument[0].param[TYPE]=PULSE;
    s.instrument[0].param[ATTACK]=s.instrument[0].param[DECAY]=0;
    s.instrument[0].param[SUSTAIN]=100;
    s.source[1].param[DIVISION]=2;
    s.source[1].param[BASS]=0;
    s.root=0;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    advance(&e,1234);
    s.enabled=7;
    assert(enqueue(&q,(Command){.type=SYNC},&s));
    s.seed++;
    assert(enqueue(&q,(Command){.type=SYNC},&s));
    process_commands(&q,&e);
    int edge=(RATE*15+s.bpm-1)/s.bpm;
    advance(&e,edge-1234);
    assert(!e.step && !e.serial && e.pending==6 && !e.generator[1].rng && !e.generator[2].rng);
    float prev=0, delta=0;
    for (int i=0; i<300; i++) {
        engine_render(&e,out,1);
        if (!i) assert(e.step==1 && !e.tick && e.serial==1 && e.generator[1].scene.orbit[0].x==1);
        delta=fmaxf(delta,fabsf(out[0]-prev));
        prev=out[0];
    }
    assert(!e.pending && e.generator[2].scene.count==BALLS && fabsf(prev)>0.05f);
    live_event(&e,(MidiEvent){MIDI_ON,PAD_CHANNEL,0,115},1,0,12);
    advance(&e,32);
    prev=e.stem[1][0];
    assert(fabsf(prev)>0.12f);
    s.enabled=1;
    assert(enqueue(&q,(Command){.type=SYNC},&s));
    process_commands(&q,&e);
    for (int i=0; i<300; i++) {
        engine_render(&e,out,1);
        delta=fmaxf(delta,fabsf(out[0]-prev));
        prev=out[0];
        assert(!e.stem[1][0] && !e.stem[1][1] && !e.peak[1]);
        if (i>=255) assert(!out[0] && !out[1]);
    }
    for (int k=0; k<VOICES; k++) assert(!e.voice[1][k].stage && !e.live[k].voice.stage);
    assert(!e.live_count && delta<0.005f);
    printf("Disabled voices, stems, sends, solo and tempo, synced restart and fade peak step %.6f passed\n",delta);

    s.enabled=0x82;
    engine_init(&e,&s,NULL);
    engine_init(&ref,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_play(&ref,0,0,EMPTY);
    float a[512], b[512];
    for (int block=0; block<128; block++) {
        engine_render(&e,a,256);
        for (int n=0; n<256; n++) engine_render(&ref,b+2*n,1);
        assert(!memcmp(a,b,sizeof a));
    }
    assert(!e.generator[2].rng && e.generator[1].rng && e.serial);
}

// Compare every dry sample, including cross-track modulation, tempo FX,
// shared voice pressure and a grid that falls between sample instants.
static void browsing(void) {
    static Engine e, ref;
    static Queue q;
    Song s;
    song_init(&s);
    s.bpm=137;
    s.root=36;
    s.scale=DORIAN;
    for (int t=0; t<TRACKS; t++) {
        s.order[0][t]=s.chain[t][0]=t;
        for (int i=0; i<STEPS; i++) for (int k=0; k<VOICES; k++)
            s.phrase[t][i][k]=make_step(48+t+k,0,85,GATE,9,0);
    }
    s.source[0].param[SOURCE_TYPE]=BUTTERFLY;
    s.source[0].param[PATCH_ID]=3;
    s.source[0].param[DIVISION]=2;
    s.source[0].param[DENSITY]=100;
    s.phrase[0][1][0]=make_step(60,0,85,TEMPO,208,0);
    s.mod[0][FROM]=LFOS;
    s.mod[0][TARGET]=1;
    s.mod[0][DEST]=MOD_PITCH;
    s.mod[0][AMOUNT]=66;
    engine_init(&e,&s,NULL);
    engine_init(&ref,&s,NULL);
    engine_init(&q.audition,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_play(&ref,0,0,EMPTY);
    float a[2], b[2];
    int changed=0;
    for (int i=0; i<30000; i++) {
        if (i==1379 || i==9100 || i==18641 || i==27000) {
            int type=i==1379 ? PHRASE_SOURCE : i==9100 ? ORRERY : i==18641 ? RINGS : EMPTY;
            assert(enqueue(&q,(Command){.type=BROWSE,.track=0,.row=type},NULL));
            process_commands(&q,&e);
        }
        engine_render(&e,a,1);
        engine_render(&ref,b,1);
        assert(e.frame==ref.frame && e.bpm==137 && e.tempo_clock==ref.tempo_clock);
        assert(!memcmp(&e.stem[1],&ref.stem[1],(TRACKS-1)*sizeof e.stem[0]));
        if (memcmp(e.stem[0],ref.stem[0],sizeof e.stem[0])) changed++;
        if (i>=27256) assert(!memcmp(a,b,sizeof a));
    }
    assert(changed>12000 && !e.audition && !memcmp(&s,&e.song,sizeof s));
    assert(!memcmp(e.generator,ref.generator,sizeof e.generator));
    // Exercise every source on a different lane, including switching away
    // from an orbital deadline and accepting a running, customized Rings.
    for (int i=0; i<SOURCES; i++) {
        int type=i==RINGS ? SOURCES-1 : i==SOURCES-1 ? RINGS : i;
        int t=type==RINGS ? 0 : 1;
        engine_browse(&e,&q.audition,t,type);
        advance(&e,13000);
        if (type) {
            assert(e.audition && e.audition->generator[t].scene.type==type);
            assert(e.audition->frame==e.frame && e.audition->tempo_clock==e.tempo_clock);
        }
        if (type!=RINGS) engine_browse(&e,&q.audition,t,EMPTY);
    }
    Generator before=e.audition->generator[0];
    s.source[0].param[SOURCE_TYPE]=RINGS;
    assert(enqueue(&q,(Command){.type=SYNC},&s));
    process_commands(&q,&e);
    assert(!e.audition && !memcmp(&before,&e.generator[0],sizeof before));
    advance(&e,12000);
    int voices=0;
    for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) voices+=!!e.voice[t][k].stage;
    assert(voices<=VOICE_BUDGET);

    // A silent Tracker previewing a custom ring must sound exactly like
    // that ring after the fade, including on a subsequent step and pick.
    song_init(&s);
    s.enabled=4;
    s.bpm=137; s.scale=DORIAN; s.root=49;
    int *ring=s.source[2].param;
    ring[N_RINGS]=1; ring[R_HITS]=ring[R_STEPS]; ring[DEGREE]=6;
    ring[PATCH_ID]=4; s.instrument[4].param[TYPE]=TRIANGLE;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,2,EMPTY);
    engine_browse(&e,&q.audition,2,RINGS);
    ring[SOURCE_TYPE]=RINGS;
    engine_init(&ref,&s,NULL);
    engine_play(&ref,0,2,EMPTY);
    float block[512], expected[512];
    for (int i=0; i<80; i++) {
        if (i==32) {
            assert(enqueue(&q,(Command){.type=SYNC},&s));
            process_commands(&q,&e);
            assert(!e.audition);
        }
        engine_render(&e,block,256);
        engine_render(&ref,expected,256);
        if (!i) {
            Voice *v=&e.audition->voice[2][0];
            assert(v->instrument==4 && v->note==scale_note(&s,6) && fabsf(e.stem[2][0])>0.0001f);
        } else assert(!memcmp(block,expected,sizeof block));
    }

    // A near-DC pulse makes any cut, even halfway through a fade, obvious.
    song_init(&s);
    s.enabled=1;
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(0,0,100,NONE,0,0);
    int *p=s.instrument[0].param;
    p[TYPE]=PULSE; p[ATTACK]=p[DECAY]=0; p[SUSTAIN]=100;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    advance(&e,320);
    float prev=e.stem[0][0], delta=0;
    assert(prev>0.15f);
    for (int i=0; i<1152; i++) {
        if (!i || i==128 || i==512 || i==800)
            engine_browse(&e,&q.audition,0,i==0 || i==512 ? RAIN : EMPTY);
        engine_render(&e,a,1);
        delta=fmaxf(delta,fabsf(prev-e.stem[0][0]));
        assert(fabsf(a[0]-prev)<0.005f);
        prev=e.stem[0][0];
        if (i==799) assert(!prev);
    }
    assert(prev>0.15f && delta<0.005f);
    // The audition can reach both an unlinked loop and a late order row.
    s.order[ROWS-1][0]=CHAINS-1;
    s.chain[CHAINS-1][STEPS-1]=PHRASES-2;
    s.phrase[PHRASES-2][0][0]=make_step(61,0,100,NONE,0,0);
    s.phrase[PHRASES-1][0][0]=make_step(62,0,100,GATE,65535,0);
    s.rule[PHRASES-1][0][0].hits=2;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,PHRASES-1);
    engine_browse(&e,&q.audition,0,PHRASE_SOURCE);
    assert(e.audition && e.audition->loop_phrase==PHRASES-1);
    assert(e.audition->song.phrase[PHRASES-2][0][0].note==61);
    assert(e.audition->song.phrase[PHRASES-1][0][0].value==65535);
    assert(e.audition->song.rule[PHRASES-1][0][0].hits==2);
    printf("Source audition: %d changed frames, seven identical stems, pulse peak step %.6f passed\n",changed,delta);
}

static void demo_golden(void) {
    Bank bank={0};
    Song s;
    char error[96];
    assert(song_load(&s,"tests/fixtures/prism-drift.tfly",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    static Engine e;
    engine_init(&e,&s,&bank);
    assert(s.enabled==15);
    assert(render_wav(&e,"build/prism.wav",8));
    Sample sample={0};
    assert(sample_load(&sample,"build/prism.wav") && sample.frames==8*RATE);
    uint32_t hash=2166136261u;
    for (int i=0; i<2*sample.frames; i++) hash=(hash^(uint16_t)sample.pcm[i])*16777619u;
    printf("v3 demo golden PCM %08x\n",hash);
    assert(hash==0xd8ff59a9u);
    assert(song_load(&s,"app/songs/demo.tfly",error,sizeof error) && s.enabled==7);
    engine_init(&e,&s,&bank);
    Plan plan;
    assert(export_plan(&s,0,&plan) && plan.frames==102857);
    assert(export_wav(&e,"build/startup.wav",&plan,NULL,NULL));
    assert(sample_load(&sample,"build/startup.wav") && sample.frames==102857);
    hash=2166136261u;
    for (int i=0; i<2*sample.frames; i++) hash=(hash^(uint16_t)sample.pcm[i])*16777619u;
    printf("startup demo golden PCM %08x\n",hash);
    assert(hash==0x63078316u);
    free(sample.pcm);
    bank_free(&bank);
}

int main(void) {
    durable_save();
    timing();
    envelopes();
    effects();
    wav();
    mixer();
    songs();
    queue_test();
    golden();
    migration();
    scales_and_voices();
    polyphony();
    upper_tracks();
    track_switches();
    browsing();
    for (int timing=FREE; timing<=THIRTY_SECOND; timing++) {
        uint32_t hash=tumbler(333,timing);
        assert(hash==tumbler(333,timing) && hash!=tumbler(334,timing));
        printf("Tumbler timing %d deterministic event hash %08x passed\n",timing,hash);
    }
    butterfly_test();
    modulation();
    recording();
    demo_golden();
    return 0;
}
