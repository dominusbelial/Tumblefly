// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static Song song, loaded;
static Engine e, ref, plain;
static Queue q;
static Bank bank;
static int16_t clip[2*RATE];
static float samples[2*RATE], replay[2*RATE];

static unsigned xy(int x, int y, int echo, int room, unsigned flags) {
    unsigned v=pad_set(flags,0,x);
    v=pad_set(v,1,y);
    v=pad_set(v,2,echo);
    return pad_set(v,3,room);
}

static void start(Engine *a, Song *s) {
    engine_init(a,s,&bank);
    engine_play(a,0,0,EMPTY);
}

static void phrase(void) {
    song_init(&song);
    song.enabled=3;
    song.order[0][1]=song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0]=make_step(48,0,74,NONE,0,0);
    song.instrument[0].param[CUTOFF]=800;
    song.send[0][0]=song.send[0][1]=10;
}

static void glide(void) {
    phrase();
    start(&e,&song);
    start(&ref,&song);
    float peak=0, peak_wet=0, prev=0, wet=0;
    int changed=0;
    for (int i=0; i<RATE; i++) {
        if (i==4800 || i==14400 || i==24000) {
            unsigned v=i==4800 ? xy(-63,40,63,55,0) : i==14400 ? xy(63,-63,-63,-63,0) : 0;
            atomic_store(&q.pad[0],v);
            process_commands(&q,&e);
        }
        engine_render(&e,samples,1);
        engine_render(&ref,replay,1);
        assert(!memcmp(e.stem[1],ref.stem[1],sizeof e.stem[1]));
        if (fabsf(e.stem[0][0]-ref.stem[0][0])>0.01f) changed++;
        if (i==9600) {
            assert(e.mod[0][MOD_CUTOFF]<-0.99f && e.mod[0][MOD_RES]>0.6f);
            assert(e.bus.send[0][0]==1 && e.bus.send[0][1]>0.95f);
        }
        if (i==20000) assert(!e.bus.send[0][0] && !e.bus.send[0][1]);
        peak=fmaxf(peak,fabsf(e.stem[0][0]-prev));
        peak_wet=fmaxf(peak_wet,fabsf(samples[0]-wet));
        prev=e.stem[0][0];
        wet=samples[0];
    }
    printf("Pad reversals, peak dry step %.6f wet %.6f, %d changed frames\n",peak,peak_wet,changed);
    assert(changed>5000 && peak<0.02f && peak_wet<0.04f);
    assert(fabsf(e.mod[0][MOD_CUTOFF])<1e-6f && e.bus.send[0][0]==ref.bus.send[0][0]);
    assert(!memcmp(&e.song,&song,sizeof song));
}

static void takes(void) {
    phrase();
    song.pad_cc=1;
    song.automation.count=1;
    song.automation.move[0]=(Move){0,{.mute=2}};
    song.automation.lane[1]=(PadLane){1,{{0,PAD_LEFT|5}}};
    start(&e,&song);
    assert(enqueue(&q,(Command){.type=WRITE_FX,.length=1,.track=0},NULL));
    for (int i=0; i<48; i++) {
        unsigned flags=(i>9 && i<19 ? PAD_LEFT : 0) | (i>25 ? PAD_STEER|PAD_RIGHT : 0);
        unsigned v=xy(i<19 ? -40 : 50,i,20-i,63,flags);
        atomic_store(&q.pad[0],v);
        process_commands(&q,&e);
        engine_render(&e,samples+2000*i,1000);
    }
    engine_stop(&e);
    assert(e.pass_ready && e.pass.lane[0].count==49);
    assert(!memcmp(&e.pass.lane[1],&song.automation.lane[1],sizeof(PadLane)));
    assert(e.pass.count==1 && e.pass.move[0].fx.mute==2);
    song.automation=e.pass;
    assert(song_save(&song,"build/sticks.tfly"));
    char err[128];
    assert(song_load(&loaded,"build/sticks.tfly",err,sizeof err));
    assert(!memcmp(&song,&loaded,sizeof song));
    start(&ref,&loaded);
    for (int i=0; i<RATE; i+=317)
        engine_render(&ref,replay+2*i,i+317>RATE ? RATE-i : 317);
    assert(!memcmp(samples,replay,sizeof samples));
    // Old-style FX pass captures both pads too.
    atomic_store(&q.pad[0],PAD_LEFT|50);
    assert(enqueue(&q,(Command){.type=WRITE_FX},NULL));
    process_commands(&q,&e);
    engine_render(&e,samples,2000);
    engine_stop(&e);
    assert(e.pass.count==1 && e.pass.lane[0].point[0].word==(PAD_LEFT|50));
    const char *bad[]={"#tf-pad 8 0 0 0 0 0 1","#tf-pad 0 0 64 0 0 0 0","#tf-pad 0 0 0 0 0 0 8",
        "#tf-pad 1 20 0 0 0 0 0\n#tf-pad 1 20 0 0 0 0 1","#tf-pad2 0 0 0 0 0 64 4","#tf-pad2 0 0 0 0 0 0 4\n#tf-pad 0 3 0 0 0 0 4",
        "#tf-pad-cc 256","#tf-pad-cc 1\n#tf-pad-cc 1"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("build/bad-pad.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",bad[i]);
        assert(!fclose(f));
        assert(!song_load(&loaded,"build/bad-pad.tfly",err,sizeof err));
        assert(!memcmp(&song,&loaded,sizeof song));
    }
    puts("Single lane, full FX pass, 49 points, bit-exact playback, transactional rejection passed");
}

#include "battle_list.h"

static void sources(int side) {
    for (int type=0; type<SOURCES; type++) {
        song_init(&song);
        song.enabled=1;
        song.source[0].param[SOURCE_TYPE]=type;
        if (!type) {
            phrase();
            song.enabled=1;
            song.feel[0].speed=DOUBLE_RATE;
        }
        if (type==LOOP) {
            song.instrument[0].param[TYPE]=SAMPLE;
            song.instrument[0].param[SLOT]=0;
            song.instrument[0].slices=(SliceMap){3,{0,8000,25000,RATE}};
            song.source[0].param[L_FIT]=FIT_STRETCH;
            for (int j=0; j<2*RATE; j++) clip[j]=16000*sin(j*.000002*j);
            bank.slot[0]=(Sample){RATE,2,RATE,clip};
        }
        if (type==BATTLE) battle_list(&song);
        if (type==PLANT) song.source[0].param[PLANT_GROW]=1;
        // The stick aims the next break, so this one has to end soon.
        if (type==BILLIARDS) song.source[0].param[CUE_ROLL]=0;
        if (type==MARKOV) {
            song.source[0].param[LEARN_MODE]=IMPROVISE;
            song.source[0].param[TEMPERATURE]=0;
            for (int j=0; j<16; j++) learn_note(song.source,2*(j%5),1,90);
        }
        start(&plain,&song);
        PadLane *lane=&song.automation.lane[0];
        lane->count=4;
        lane->point[0]=(PadMove){0,xy(43,34,0,0,PAD_STEER)};
        lane->point[1]=(PadMove){20,xy(-56,-21,0,0,PAD_STEER|PAD_LEFT)};
        lane->point[2]=(PadMove){53,xy(63,-32,0,0,PAD_STEER)};
        lane->point[3]=(PadMove){74,0};
        if (side) for (int j=0; j<3; j++) {
            unsigned v=lane->point[j].word;
            lane->point[j].word=xy(0,0,pad_axis(v,0),pad_axis(v,1),PAD_STEER|(j==1 ? PAD_RIGHT : 0));
        }
        // Record the same gestures from the live mailbox and compare
        // the monitored master and dry stems to split-block playback.
        start(&ref,&song);
        loaded=song;
        memset(&loaded.automation,0,sizeof loaded.automation);
        start(&e,&loaded);
        assert(enqueue(&q,(Command){.type=WRITE_FX,.length=1,.track=0},NULL));
        int changed=0;
        for (int i=0; i<600; i++) {
            int tick=((317*i+316)/1000)%96;
            unsigned word=lane->point[tick<20 ? 0 : tick<53 ? 1 : tick<74 ? 2 : 3].word;
            atomic_store(&q.pad[0],i*317<96000 ? word : 0);
            process_commands(&q,&e);
            engine_render(&e,samples,317);
            engine_render(&ref,replay,113);
            engine_render(&ref,replay+226,204);
            assert(!memcmp(samples,replay,634*sizeof(float)));
            assert(!memcmp(e.stem,ref.stem,sizeof e.stem));
            engine_render(&plain,replay,317);
            if (memcmp(e.stem[0],plain.stem[0],sizeof e.stem[0])) changed++;
        }
        printf("Steer %s source %d, %d/600 dry blocks differ from neutral\n",side ? "right" : "left",type,changed);
        assert(changed>0);
        assert(e.pass.lane[0].count==4 && !memcmp(lane,&e.pass.lane[0],sizeof *lane));
    }
}

static void move(Engine *a, unsigned word, int frames) {
    a->pad[0].live=word;
    a->pads_active=true;
    engine_render(a,samples,frames);
}

static void clip_axes(void) {
    song_init(&song);
    song.enabled=1;
    song.source[0].param[SOURCE_TYPE]=LOOP;
    song.instrument[0].param[TYPE]=SAMPLE;
    song.instrument[0].param[SLOT]=0;
    song.instrument[0].param[CUTOFF]=8000;
    song.instrument[0].slices=(SliceMap){3,{0,8000,25000,RATE}};
    for (int k=0; k<4; k++) {
        start(&e,&song);
        start(&plain,&song);
        move(&e,pad_set(PAD_STEER,k,k==3 ? -63 : 63),3500);
        engine_render(&plain,replay,3500);
        assert(memcmp(e.stem[0],plain.stem[0],sizeof e.stem[0]));
        const LoopPlayer *l=e.player;
        assert(l->position==plain.player[0].position && l->pass==plain.player[0].pass);
        if (!k) assert(l->cursor==RATE/2+3500);
        if (k==1) assert(l->repeat==32 && l->cursor==500);
        if (k==2) assert(l->slice==3 && l->cursor==28500);
        if (k==3) assert(e.mod[0][MOD_CUTOFF]<-.99f);
        move(&e,0,5000);
        assert(!l->repeat && !l->slice && !l->scrub && !l->blend);
    }
    song.instrument[0].slices=(SliceMap){0};
    start(&e,&song);
    move(&e,xy(0,0,63,0,PAD_STEER),500);
    assert(e.player[0].slice==8 && e.player[0].cursor==42500);
    assert(loop_repeat(-63)==4 && loop_repeat(-20)==8 && !loop_repeat(0) && loop_repeat(20)==16);
}

static void legacy_moves(void) {
    // A v7 lane keeps its old routing, even next to a newly replaced lane.
    phrase();
    song.bus[DELAY_MIX]=song.bus[ROOM_MIX]=0;
    song.automation.legacy_pads=3;
    for (int t=0; t<2; t++)
        song.automation.lane[t]=(PadLane){1,{{0,xy(63,63,63,63,PAD_STEER)}}};
    start(&e,&song);
    loaded=song;
    memset(&loaded.automation,0,sizeof loaded.automation);
    start(&plain,&loaded);
    engine_render(&e,samples,RATE);
    engine_render(&plain,replay,RATE);
    assert(!memcmp(samples,replay,sizeof samples));
    assert(!memcmp(e.stem,plain.stem,sizeof e.stem));
    assert(e.bus.send[0][0]==1 && e.bus.send[0][1]==1);
    assert(enqueue(&q,(Command){.type=WRITE_FX,.track=0,.length=1},NULL));
    atomic_store(&q.pad[0],xy(0,0,63,63,PAD_STEER));
    process_commands(&q,&e);
    engine_render(&e,samples,7000);
    assert(e.voice[0][0].note==72 && e.voice[1][0].note==48);
    engine_stop(&e);
    assert(e.pass.legacy_pads==2);
    song.automation=e.pass;
    assert(song_save(&song,"build/mixed-pads.tfly"));
    char err[128];
    assert(song_load(&loaded,"build/mixed-pads.tfly",err,sizeof err));
    assert(!memcmp(&song,&loaded,sizeof song));
    start(&ref,&loaded);
    engine_render(&ref,replay,7000);
    assert(!memcmp(samples,replay,14000*sizeof(float)));
    atomic_store(&q.pad[0],0);
}

static void gestures(void) {
    const int tool[]={BOUNCING_BALL,SPRING_CHAIN,MAGNET_PENDULUM,PREDATOR_PREY,MARKOV,BATTLE,GEARS,PLANT,MARBLES,LIGHTNING,SEASHORE,THUNDERSTORM,DNA};
    for (unsigned j=0; j<sizeof tool/sizeof *tool; j++) {
        song_init(&song);
        song.enabled=1;
        song.source[0].param[SOURCE_TYPE]=tool[j];
        if (tool[j]==BATTLE) battle_list(&song);
        start(&e,&song);
        for (int side=0; side<2; side++) {
            unsigned hit=side ? xy(0,0,32,-60,PAD_STEER) : xy(32,-60,0,0,PAD_STEER);
            move(&e,hit,3000);
            assert(e.generator[0].pushed);
            // Keeping X aimed, dipping below threshold or reversing Y
            // without a neutral sample must not give another impulse.
            move(&e,side ? xy(0,0,32,0,PAD_STEER) : xy(32,0,0,0,PAD_STEER),3000);
            assert(e.generator[0].pushed);
            move(&e,xy(0,4,0,0,PAD_STEER),3000);
            assert(e.generator[0].pushed);
            move(&e,hit,3000);
            assert(e.generator[0].pushed);
            move(&e,0,3000);
            assert(!e.generator[0].pushed);
        }
    }
}

static void tracker(void) {
    phrase();
    song.scale=MAJOR;
    song.root=48;
    assert(tracker_pitch(&song,48,xy(-9,0,0,0,0))==47);
    assert(tracker_pitch(&song,48,xy(9,0,0,0,0))==50);
    start(&e,&song);
    move(&e,xy(9,63,32,63,PAD_STEER),1);
    assert(e.voice[0][0].note==62 && e.voice[0][0].level==100);
    engine_render(&e,samples,6000);
    assert(e.rhythm[0].fill.note==48 && e.serial==3);
    assert(!memcmp(&e.song,&song,sizeof song));
    song.enabled=1;
    start(&e,&song);
    move(&e,xy(0,-63,0,0,PAD_STEER),12000);
    assert(!e.serial);
    unsigned masks[2]={0};
    for (int j=0; j<2; j++) {
        song.seed=j+1;
        start(&e,&song);
        for (int i=0; i<16; i++) {
            move(&e,xy(0,32,0,0,PAD_STEER),6000);
            if (e.rhythm[0].fill.note!=EMPTY) masks[j]|=1u<<i;
        }
    }
    assert(masks[0] && masks[1] && masks[0]!=masks[1]);
}

static void returns(void) {
    for (int j=0; j<2; j++) {
        phrase();
        song.bus[DELAY_MIX]=song.bus[ROOM_MIX]=0;
        memset(song.send,0,sizeof song.send);
        start(&plain,&song);
        engine_render(&plain,replay,RATE);
        PadLane *lane=song.automation.lane;
        *lane=(PadLane){2,{{0,xy(0,0,j ? 0 : 63,j ? 63 : 0,0)},{4,0}}};
        start(&e,&song);
        engine_render(&e,samples,4000);
        assert(e.bus.param[j ? ROOM_MIX : DELAY_MIX]>.3f && !e.bus.param[j ? DELAY_MIX : ROOM_MIX]);
        engine_render(&e,samples+8000,RATE-4000);
        assert(memcmp(samples,replay,sizeof samples));
        assert(!memcmp(e.stem,plain.stem,sizeof e.stem));
        assert(!e.bus.param[ROOM_MIX] && !e.bus.param[DELAY_MIX]);
        song.automation.legacy_pads=1;
        assert(song_save(&song,"build/old-pads.tfly"));
        char err[128];
        assert(song_load(&loaded,"build/old-pads.tfly",err,sizeof err));
        assert(!memcmp(&loaded,&song,sizeof song));
        start(&e,&loaded);
        engine_render(&e,samples,RATE);
        assert(!memcmp(samples,replay,sizeof samples));
    }
}

static void arps(void) {
    for (int type=0; type<SOURCES; type++) {
        if (type==LOOP) continue; // Audio clips have no note arpeggiator.
        phrase();
        song.source[0].param[SOURCE_TYPE]=type;
        song.arpeg[0].mode=ARPEG_UP;
        start(&e,&song);
        move(&e,xy(0,0,63,-63,PAD_STEER),6000);
        unsigned v=e.pad[0].target;
        assert(arpeg_rate(song.arpeg,v)==ARPEG_32T && arpeg_gate(song.arpeg,v)==1);
        assert(!e.pad[0].x && !e.pad[0].y && !e.pad[0].rx && !e.pad[0].ry);
        assert(!e.mod[0][MOD_DELAY_SEND] && !e.mod[0][MOD_ROOM_SEND]);
    }
}

static void scenes(void) {
    phrase();
    song.automation.lane[0]=(PadLane){2,{{0,PAD_LEFT|42},{12,0}}};
    for (int i=0; i<2; i++) {
        assert(scene_add(&song,0)==i);
        song.arrangement.scene[i].bars=1;
    }
    song.arrangement.scene[0].transition=SCENE_FADE;
    start(&e,&song);
    e.outgoing=&q.outgoing;
    engine_init(e.outgoing,&song,NULL);
    for (int i=0; i<2; i++) {
        engine_render(&e,samples,5000);
        assert(e.slot==i && e.pad[0].target==(PAD_LEFT|42) && e.mod[0][MOD_CUTOFF]>0.6f);
        engine_render(&e,samples,43000);
        assert(!e.pad[0].target && fabsf(e.mod[0][MOD_CUTOFF])<1e-6f);
        engine_render(&e,samples,RATE);
    }
    puts("Scene restart including fade and latch release passed");
}

static void midi(int filter) {
    phrase();
    song.instrument[0].param[FILTER_TYPE]=filter;
    song.midi[0]=(MidiRoute){OUT_BOTH,3,0,"dummy"};
    start(&e,&song);
    static MidiOut out;
    memset(&out,0,sizeof out);
    e.midi=&out;
    e.pad[0].target=xy(42,-23,0,0,0);
    midi_out_sync(&e);
    unsigned n=atomic_load(&out.head);
    assert(n==2);
    e.song.pad_cc=1;
    midi_out_sync(&e);
    midi_out_sync(&e);
    assert(atomic_load(&out.head)==n+2);
    assert(!memcmp(out.packet[n].byte,(uint8_t[]){0xb2,74,106},3));
    assert(!memcmp(out.packet[n+1].byte,(uint8_t[]){0xb2,71,41},3));
    e.pad[0].target|=PAD_STEER;
    midi_out_sync(&e);
    assert(atomic_load(&out.head)==n+4);
    assert(out.packet[n+2].byte[2]==64 && out.packet[n+3].byte[2]==64);
    puts("Default-off, routed, deduplicated CC74/71 and return to centre passed");
}

int main(void) {
    glide();
    takes();
    gestures();
    tracker();
    returns();
    arps();
    sources(0);
    sources(1);
    clip_axes();
    legacy_moves();
    scenes();
    for (int f=LP; f<FILTERS; f++) midi(f);
}
