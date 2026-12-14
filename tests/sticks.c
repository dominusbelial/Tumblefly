// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>

static Song song, loaded;
static Engine e, ref, plain;
static Queue q;
static float samples[2*RATE], replay[2*RATE];

static unsigned xy(int x, int y, int echo, int room, unsigned flags) {
    unsigned v=pad_set(flags,0,x);
    v=pad_set(v,1,y);
    v=pad_set(v,2,echo);
    return pad_set(v,3,room);
}

static void start(Engine *a, Song *s) {
    engine_init(a,s,NULL);
    engine_play(a,0,0,EMPTY);
}

static void phrase(void) {
    song_init(&song);
    song.enabled=3;
    song.order[0][1]=song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0]=(Step){{48,0,74,NONE,0}};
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
        "#tf-pad 1 20 0 0 0 0 0\n#tf-pad 1 20 0 0 0 0 1","#tf-pad-cc 256","#tf-pad-cc 1\n#tf-pad-cc 1"};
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

static void sources(int side) {
    for (int type=side ? BOUNCING_BALL : TUMBLER; type<SOURCES; type++) {
        if (type==LOOP) continue;
        song_init(&song);
        song.enabled=1;
        song.source[0].param[SOURCE_TYPE]=type;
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
        start(&e,&song);
        start(&ref,&song);
        int changed=0;
        for (int i=0; i<600; i++) {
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
    sources(0);
    sources(1);
    scenes();
    for (int f=LP; f<FILTERS; f++) midi(f);
}
