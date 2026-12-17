// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>

static Engine e, reference;
static Queue q;
static Song song;
static MidiOut *const m=&q.output;
static float audio[512];

static unsigned available(void) { return atomic_load(&m->head)-atomic_load(&m->tail); }
static MidiPacket pop(void) {
    assert(available());
    return m->packet[atomic_fetch_add(&m->tail,1)%MIDI_CAPACITY];
}
static void expect(int status, int a, int b) {
    MidiPacket p=pop();
    assert(!strcmp(p.device,"Piano.0"));
    if (p.byte[0]!=status || p.byte[1]!=a || p.byte[2]!=b)
        fprintf(stderr,"Expected %02X %d %d, got %02X %d %d\n",status,a,b,p.byte[0],p.byte[1],p.byte[2]);
    assert(p.byte[0]==status && p.byte[1]==a && p.byte[2]==b);
}
static void init(void) {
    memset(m,0,sizeof *m);
    song_init(&song);
    song.enabled=1;
    song.order[0][0]=song.chain[0][0]=0;
    song.midi[0]=(MidiRoute){OUT_BOTH,16,5,"Piano.0"};
    engine_init(&e,&song,NULL);
    e.midi=m;
}
static void setup(void) {
    expect(0xcf,4,0);
    expect(0xbf,7,102);
    expect(0xbf,10,64);
}
static void off(void) {
    expect(0xbf,64,0);
    expect(0xbf,123,0);
}
static void render(int frames) {
    while (frames>0) {
        int n=frames>256 ? 256 : frames;
        engine_render(&e,audio,n);
        frames-=n;
    }
}
static void stops(void) {
    for (int i=0; i<11; i++) {
        init();
        engine_play(&e,0,0,EMPTY);
        note_on(&e,0,60,0,100);
        note_on(&e,0,60,0,50);
        render(1);
        setup();
        expect(0x9f,60,127); expect(0x9f,60,64);
        switch (i) {
        case 0: engine_stop(&e); break;
        case 1: engine_tail(&e); break;
        case 2: engine_play(&e,0,0,EMPTY); break;
        case 3: e.song.enabled=0; engine_tracks(&e); break;
        case 4: e.song.source[0].param[SOURCE_TYPE]=LOOP; render(1); break;
        case 5: e.song.midi[0].mode=OUT_INTERNAL; render(1); break;
        case 6: e.song.midi[0].channel=2; render(1); break;
        case 7: e.bus.active.mute=1; render(1); break;
        case 8: e.bus.active.solo=2; render(1); break;
        case 9: case 10:
            assert(enqueue(&q,(Command){.type=i==9 ? STOP : EXPORT_STOP},NULL));
            process_commands(&q,&e);
            break;
        }
        expect(0x8f,60,0); expect(0x8f,60,0); off();
        if (i!=6) assert(!available());
    }
    init();
    e.song.midi_clock=1;
    assert(scene_add(&e.song,0)==0);
    e.song.arrangement.scene[0].bars=1;
    e.song.arrangement.loop=0;
    engine_play(&e,0,0,EMPTY);
    note_on(&e,0,68,0,70);
    render(2*RATE+1);
    assert(e.finished);
    setup(); expect(0xfa,0,0); expect(0xf8,0,0); expect(0x9f,68,89);
    for (int i=1; i<96; i++) expect(0xf8,0,0);
    expect(0x8f,68,0); off(); expect(0xfc,0,0);
    puts("MIDI stop, tail, restart, disable, LOOP, reroute, mute, solo, export, scene end passed");
}

static void live(void) {
    init();
    render(1);
    setup();
    MidiEvent on={MIDI_ON,1,64,93}, up={MIDI_OFF,1,64,0}, pedal={MIDI_PEDAL,1,64,1};
    live_event(&e,on,0,0,64); live_event(&e,pedal,0,0,0); live_event(&e,up,0,0,64);
    render(256);
    assert(!available());
    atomic_store(&m->thru,1);
    live_event(&e,on,0,0,64); live_event(&e,pedal,0,0,0); live_event(&e,up,2,0,64);
    expect(0x9f,64,93); expect(0xbf,64,127); expect(0x8f,64,0);
    pedal.value=0;
    live_event(&e,pedal,2,0,0);
    expect(0xbf,64,0);
    live_event(&e,on,0,0,64);
    live_event(&e,(MidiEvent){.type=MIDI_RESET},0,0,0);
    expect(0x9f,64,93); expect(0x8f,64,0);
    live_event(&e,on,0,0,64);
    atomic_store(&m->thru,0);
    render(1);
    expect(0x9f,64,93); expect(0x8f,64,0);
    live_event(&e,(MidiEvent){MIDI_ON,PAD_CHANNEL,2,115},0,0,67);
    live_event(&e,(MidiEvent){.type=MIDI_RESET,.channel=PAD_CHANNEL},0,0,0);
    expect(0x9f,67,115); expect(0x8f,67,0);
    e.song.volume[0]=100; e.song.instrument[0].param[PAN]=-100;
    render(1);
    expect(0xbf,7,127); expect(0xbf,10,0);
    assert(!available());
    puts("MIDI no echo, Thru, pedal, changed destination, reset, pads and CC edits passed");
}

static void clock_rate(void) {
    int bpm[]={40,91,120,137,300};
    for (int i=0; i<5; i++) {
        init();
        e.song.midi[1]=(MidiRoute){OUT_MIDI,1,0,"Piano.0"};
        e.song.enabled=3;
        e.song.midi_clock=1;
        e.song.bpm=bpm[i];
        e.song.rhythm.swing=75;
        engine_play(&e,0,0,EMPTY);
        int ticks=0, starts=0;
        for (int frame=0; frame<60*RATE; frame+=256) {
            render(256);
            while (available()) {
                MidiPacket a=pop();
                if (a.byte[0]==0xfa) starts++;
                if (a.byte[0]!=0xf8) continue;
                uint64_t due=((uint64_t)ticks*TICK_UNITS+bpm[i]-1)/bpm[i];
                assert(a.ns==due*1000000000/RATE);
                ticks++;
            }
        }
        assert(ticks==24*bpm[i] && starts==1 && !atomic_load(&m->drops));
        printf("MIDI %d BPM 60s: %d clocks, one Start, all within one frame\n",bpm[i],ticks);
    }
}

static void pairing(void) {
    init();
    char error[96];
    assert(song_load(&song,"tests/fixtures/owner-4tools.tfly",error,sizeof error));
    engine_init(&reference,&song,NULL);
    for (int i=0; i<TRACKS; i++) song.midi[i]=(MidiRoute){OUT_BOTH,i+1,0,"Piano.0"};
    engine_init(&e,&song,NULL);
    e.midi=m;
    engine_play(&e,0,0,EMPTY);
    engine_play(&reference,0,0,EMPTY);
    int notes[16][128]={0}, total=0, panic=0;
    for (int frame=0; frame<=20*RATE; frame+=256) {
        if (frame==20*RATE) engine_stop(&e);
        else {
            float dry[512];
            engine_render(&reference,dry,256);
            render(256);
            assert(!memcmp(audio,dry,sizeof dry));
        }
        while (available()) {
            MidiPacket a=pop();
            int ch=a.byte[0]&15, k=a.byte[1];
            if (a.byte[0]>>4==9) { notes[ch][k]++; total++; assert(a.byte[2]); }
            if (a.byte[0]>>4==8) assert(--notes[ch][k]>=0);
            if (a.byte[0]>>4==11 && k==123) panic++;
        }
    }
    assert(total>1000 && panic==TRACKS);
    for (int i=0; i<16; i++) for (int k=0; k<128; k++) assert(!notes[i][k]);
    printf("MIDI owner: %d paired notes. BOTH and INTERNAL identical\n",total);
    init();
    e.song.midi[0].mode=OUT_MIDI;
    e.song.order[0][0]=CHAINS-1; e.song.chain[CHAINS-1][0]=PHRASES-1;
    e.song.phrase[PHRASES-1][0][0]=make_step(60,0,90,GATE,2,0);
    engine_play(&e,0,0,EMPTY);
    render(2001);
    setup();
    expect(0x9f,60,114); expect(0x8f,60,0);
    assert(e.peak[0]==0 && !e.stem[0][0] && !e.stem[0][1]);
    init();
    for (int i=0; i<MIDI_CAPACITY; i++) {
        note_on(&e,0,50+i%12,0,80);
        render(1);
    }
    assert(available()==MIDI_CAPACITY && atomic_load(&m->panic) && atomic_load(&m->drops));
}

static void changes(void) {
    init();
    e.song.enabled=3;
    e.song.midi[1]=e.song.midi[0];
    assert(midi_conflict(&e.song,1) && !midi_conflict(&e.song,0));
    strcpy(e.song.midi[1].device,"Other.0");
    note_on(&e,0,54,0,100);
    note_on(&e,1,61,0,100);
    render(1);
    assert(available()==8);
    while (available()) pop();
    strcpy(m->connected[0],"Piano.0");
    atomic_store(&m->refresh,1);
    render(1);
    expect(0x8f,54,0); off(); setup(); expect(0x9f,54,127);
    assert(!available()); // Replugging Piano never restarts Other.
    init();
    engine_play(&e,0,0,EMPTY);
    assert(enqueue(&q,(Command){.type=PREVIEW,.note=59,.level=100},NULL));
    render_block(&q,&e,audio,1);
    setup(); expect(0x9f,59,127);
    assert(enqueue(&q,(Command){.type=RELEASE_KEY},NULL));
    render_block(&q,&e,audio,1);
    expect(0x8f,59,0);
    note_on(&e,0,55,0,100);
    render(1);
    expect(0x9f,55,127);
    song.source[0].param[SOURCE_TYPE]=TUMBLER;
    assert(enqueue(&q,(Command){.type=SYNC},&song));
    render_block(&q,&e,audio,1);
    expect(0x8f,55,0); off(); setup();
    assert(!available());
    init();
    e.song.midi[0].mode=OUT_INTERNAL;
    engine_play(&e,0,0,EMPTY);
    note_on(&e,0,60,0,100);
    render(256);
    engine_stop(&e);
    assert(!available());
    puts("MIDI independent devices, channel conflict, preview release, source change and INTERNAL silence passed");
}

static void format(void) {
    init();
    song.midi_clock=1;
    song.midi[3]=(MidiRoute){OUT_MIDI,2,128,"Midi_2.3"};
    const char *name="build/test-midi.tfly";
    assert(song_save(&song,name));
    char error[96];
    assert(song_load(&e.song,name,error,sizeof error) && !memcmp(&song,&e.song,sizeof song));
    const char *bad[]={"#tf-clock 2","#tf-midi - 1 3 1 0","#tf-midi - 0 2 17 0",
        "#tf-midi - 0 1 1 129","#tf-midi A 0 1 1 0\n#tf-midi B 0 1 2 0","#tf-midi ../a 1 1 1 1"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen(name,"w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",bad[i]);
        assert(!fclose(f) && !song_load(&e.song,name,error,sizeof error));
        assert(!memcmp(&song,&e.song,sizeof song));
    }
    remove(name);
}

int main(void) {
    format(); stops(); live(); changes(); pairing(); clock_rate();
    return 0;
}
