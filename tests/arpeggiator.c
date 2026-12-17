// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <unistd.h>

static Engine e, ref;
static Queue q;
static Song s, loaded;
static Bank bank;
static float out[1024];

static void init(int mode, int input) {
    song_init(&s);
    s.enabled=1;
    s.root=60;
    s.harmony[0].octave=4;
    s.arpeg[0].mode=mode;
    s.arpeg[0].input=input;
    s.instrument[0].param[SUSTAIN]=100;
}

static void play(void) {
    engine_init(&e,&s,&bank);
    engine_play(&e,0,0,EMPTY);
}

static void render(int frames) {
    while (frames>0) {
        int n=frames>512 ? 512 : frames;
        engine_render(&e,out,n);
        frames-=n;
    }
}

static Voice *latest(void) {
    for (int i=0; i<VOICES; i++) if (e.voice[0][i].serial==e.serial) return e.voice[0]+i;
    assert(0);
    return NULL;
}

static void key(int note, int on) {
    live_event(&e,(MidiEvent){on ? MIDI_ON : MIDI_OFF,2,note,127},0,0,note);
}

static void modes(void) {
    static const int order[][8]={
        [ARPEG_UP]={60,64,67,60,64,67,60,64},
        [ARPEG_DOWN]={67,64,60,67,64,60,67,64},
        [ARPEG_UP_DOWN]={60,64,67,64,60,64,67,64},
        [ARPEG_DOWN_UP]={67,64,60,64,67,64,60,64},
        [ARPEG_PLAYED]={64,60,67,64,60,67,64,60}
    };
    for (int mode=ARPEG_UP; mode<ARPEG_MODES; mode++) {
        init(mode,ARPEG_KEYS);
        s.arpeg[0].accent=1;
        play();
        key(64,1); key(60,1); key(67,1);
        for (int i=0; i<8; i++) {
            render(i ? 6000 : 1);
            Voice *v=latest();
            assert(v->level==(i%4 ? 75 : 100));
            if (mode==ARPEG_CHORD) {
                int mask=0;
                for (int k=0; k<VOICES; k++) {
                    Voice *a=e.voice[0]+k;
                    if (a->stage && a->stage!=TAIL) mask|=1<<(a->note-60);
                }
                assert(mask==145 && e.serial==3u*(i+1));
            } else if (mode==ARPEG_RANDOM) assert(v->note==60 || v->note==64 || v->note==67);
            else assert(v->note==order[mode][i]);
        }
    }
    init(ARPEG_DOWN,ARPEG_KEYS);
    s.arpeg[0].octaves=4;
    play(); key(60,1);
    for (int i=0; i<4; i++) { render(i ? 6000 : 1); assert(latest()->note==96-i*12); }
    puts("Seven modes, no repeated ends, AS PLAYED, CHORD, accent and octave order passed");
}

static void clocks(void) {
    const int ticks[]={24,16,12,8,6,4,3,2};
    for (int r=0; r<ARPEG_RATES; r++) for (int m=0; m<METERS; m++) {
        init(ARPEG_UP,ARPEG_HARMONY);
        s.bpm=137;
        s.rhythm=(Rhythm){.meter=m,.swing=50,.eighth=m%2};
        s.feel[0].speed=m%RATES;
        if (m==SEVEN_EIGHT) s.feel[0].swing=37;
        s.arpeg[0].rate=r;
        s.arpeg[0].gate=43;
        play();
        uint64_t due=0;
        for (unsigned i=0; i<40; i++) {
            uint64_t next=track_deadline(&s,0,(uint64_t)(i+1)*ticks[r]*TICK_UNITS);
            uint64_t end=due+((next-due)*43+99)/100;
            render((due+136)/137-e.frame);
            assert(e.serial==i);
            render(1); assert(e.serial==i+1 && latest()->stage==RISE);
            render((end+136)/137-e.frame);
            assert(latest()->stage!=TAIL);
            render(1); assert(latest()->stage==TAIL);
            due=next;
        }
    }
    init(ARPEG_UP,ARPEG_HARMONY);
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][1][0]=(Step){{EMPTY,0,0,TEMPO,240}};
    play();
    render(9000); assert(e.serial==2 && e.bpm==240);
    render(1); assert(e.serial==3);
    s.automation.lane[0]=(PadLane){1,{{0,pad_set(pad_set(0,2,63),3,63)}}};
    play(); render(2000);
    assert(e.serial==1 && latest()->stage!=TAIL && !e.mod[0][MOD_DELAY_SEND] && !e.mod[0][MOD_ROOM_SEND]);
    render(1); assert(e.serial==2);
    assert(arpeg_rate(s.arpeg,pad_set(0,2,-63))==ARPEG_4 && arpeg_gate(s.arpeg,pad_set(0,3,-63))==1);
    puts("All 8 rates x 6 meters, track speeds, swing, gate, tempo and stick automation passed");
}

static void latch(void) {
    for (int restart=0; restart<2; restart++) {
        init(ARPEG_UP,ARPEG_KEYS);
        s.arpeg[0].latch=1;
        s.arpeg[0].retrigger=restart;
        play();
        key(60,1); key(67,1); render(1);
        key(60,0); key(67,0); render(12000);
        assert(e.serial==3 && latest()->note==60);
        key(62,1); key(65,1); render(6000);
        assert(latest()->note==(restart ? 62 : 65));
        key(62,0); key(65,0);
        e.song.arpeg[0].latch=0;
        render(6000); assert(e.serial==4 && !e.arpeggio[0].count);
    }
    engine_stop(&e);
    key(63,1); render(6001); assert(latest()->note==63 && !e.playing);
    key(63,0); assert(latest()->stage==TAIL);
    key(70,1); render(1); assert(latest()->note==70);
    live_event(&e,(MidiEvent){.type=MIDI_RESET},0,0,0);
    assert(!e.arpeggio[0].count && latest()->stage==TAIL);
    e.song.arpeg[0].latch=1;
    assert(enqueue(&q,(Command){.type=PAD_ON,.row=3,.note=67},NULL));
    assert(enqueue(&q,(Command){.type=PAD_LEAVE},NULL));
    process_commands(&q,&e);
    render(1); assert(latest()->note==67 && e.arpeggio[0].count==1);
    assert(enqueue(&q,(Command){.type=PAD_RESET},NULL));
    process_commands(&q,&e);
    assert(!e.arpeggio[0].count);
    puts("Latch, replacement, retrigger vs free run and stopped keyboard passed");
}

static void deterministic(void) {
    init(ARPEG_RANDOM,ARPEG_HARMONY);
    s.arpeg[0].octaves=3;
    s.arpeg[0].rate=ARPEG_32T;
    s.feel[0].velocity=24;
    s.feel[0].timing=12;
    s.rhythm.swing=63;
    s.progression=progressions[1];
    play();
    engine_init(&ref,&s,&bank);
    ref.offline=true;
    engine_play(&ref,0,0,EMPTY);
    float other[512];
    for (int j=0; j<1200; j++) {
        render(256);
        engine_render(&ref,other,103);
        engine_render(&ref,other+206,153);
        assert(!memcmp(out,other,sizeof other) && !memcmp(e.stem,ref.stem,sizeof e.stem));
    }
    s.seed++;
    play(); render(256*1200);
    assert(memcmp(out,other,sizeof other));
    puts("Seeded random, jitter and velocity repeat across offline block splits on master and stem");
}

static int wire(bool final) {
    MidiOut *m=&q.output;
    static int held[128];
    int count=0;
    while (atomic_load(&m->head)!=atomic_load(&m->tail)) {
        MidiPacket p=m->packet[atomic_fetch_add(&m->tail,1)%MIDI_CAPACITY];
        int key=p.byte[1];
        if (p.byte[0]==0x90) { assert(p.byte[2] && !held[key]); held[key]++; count++; }
        if (p.byte[0]==0x80) { assert(held[key]==1); held[key]--; }
        if (p.byte[0]==0xb0 && key==64) assert(!p.byte[2]);
        if (p.byte[0]==0xb0 && key==123)
            for (int i=0; i<128; i++) assert(!held[i]);
    }
    if (final) for (int i=0; i<128; i++) assert(!held[i]);
    assert(!atomic_load(&m->drops));
    return count;
}

static void rolls(void) {
    for (int n=2; n<=4; n++) {
        memset(&q.output,0,sizeof q.output);
        init(ARPEG_OFF,ARPEG_KEYS);
        s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Fake"};
        s.order[0][0]=s.chain[0][0]=0;
        s.rhythm.swing=50;
        for (int i=0; i<4; i++) {
            s.phrase[0][i][i%2]=(Step){{60,0,90,GATE,6}};
            s.rule[0][i][i%2]=(StepRule){.hits=n,.ramp=RAMP_DOWN};
        }
        play(); e.midi=&q.output;
        render(24001);
        assert(wire(true)==4*n);
        render(72001);
        assert(wire(false)==1);
        engine_stop(&e); wire(true);
        s.phrase[0][0][0].field[FX]=NONE;
        memset(&q.output,0,sizeof q.output);
        play(); e.midi=&q.output;
        render(1); assert(wire(false)==1);
        e.song.rule[0][0][0]=(StepRule){0};
        render(8999); assert(!wire(false));
        e.song.phrase[0][1][1]=empty_step;
        render(1); assert(!wire(true));
        engine_stop(&e); wire(true);
        s.arpeg[0].mode=ARPEG_UP;
        s.rule[0][0][0].condition=ON_FILL;
        play(); render(9000);
        assert(!e.serial);
        render(15000);
        assert(e.serial==3 && latest()->level==90);
    }
    // A late straight step must leave room for all four hits on the short step.
    memset(&q.output,0,sizeof q.output);
    init(ARPEG_OFF,ARPEG_KEYS);
    s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Fake"};
    s.order[0][0]=s.chain[0][0]=0;
    s.bpm=300;
    s.rhythm.swing=75;
    s.feel[0].speed=QUAD_RATE;
    s.feel[0].timing=20;
    for (int i=0; i<STEPS; i++) {
        s.phrase[0][i][0]=(Step){{60,0,90,GATE,6,5}};
        if (i%2) s.rule[0][i][0].hits=4;
    }
    play(); e.midi=&q.output;
    unsigned attacks=0;
    for (int i=0; i<3750; i++) { render(256); attacks+=wire(false); }
    assert(attacks==e.serial && attacks==3995);
    engine_stop(&e); wire(true);
    memset(&q.output,0,sizeof q.output);
    puts("Strict MIDI roll pairs, mid-roll Stop, Tracker conditions and arpeggiator ownership passed");
}

static void midi_take(void) {
    init(ARPEG_PLAYED,ARPEG_KEYS);
    s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Fake"};
    s.arpeg[0].gate=100;
    play(); e.midi=&q.output;
    atomic_store(&q.output.thru,1);
    notes_arm(&e,&q.take,0,0,1);
    MidiParser parser={0};
    const uint8_t bytes[]={0x90,64,127,60,88,0xb0,64,127,0x80,64,0,60,0};
    for (size_t i=0; i<sizeof bytes; i++) {
        MidiEvent m;
        if (midi_parse(&parser,bytes[i],&m)) assert(midi_enqueue(&q,m));
    }
    assert(enqueue(&q,(Command){.type=PAD_ON,.row=3,.note=67},NULL));
    process_commands(&q,&e);
    assert(!e.live_count && e.arpeggio[0].count==3 && !wire(false));
    int notes[]={67,64,60,67,64,60};
    for (int i=0; i<6; i++) {
        render(6000);
        assert(latest()->note==notes[i] && wire(false)==1);
    }
    assert(enqueue(&q,(Command){.type=PAD_OFF,.row=3},NULL));
    assert(midi_enqueue(&q,(MidiEvent){MIDI_PEDAL,0,64,0}));
    process_commands(&q,&e);
    render(1); assert(!wire(true));
    engine_stop(&e); wire(true);
    assert(q.take.count==3 && q.take.done && q.take.note[0].end==36000*120);
    Undo undo={0};
    int skipped;
    assert(notes_apply(&s,&q.take,&undo,&skipped) && !skipped);
    undo_free(&undo);
    play();
    for (int i=0; i<6; i++) { render(6000); assert(latest()->note==notes[i]); }
    render(6000); assert(e.serial==6);
    puts("MIDI parser + pads + pedal, no dry Thru, source take replay, 100% gates and MIDI offs passed");
}

static void pedal_switch(void) {
    memset(&q.output,0,sizeof q.output);
    init(ARPEG_OFF,ARPEG_KEYS);
    s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Fake"};
    play(); e.midi=&q.output;
    atomic_store(&q.output.thru,1);
    live_event(&e,(MidiEvent){MIDI_PEDAL,2,64,127},0,0,0);
    assert(q.output.track[0].pedal && e.pedal[2]);
    e.song.arpeg[0].mode=ARPEG_UP;
    render(1);
    int pedals=0;
    while (atomic_load(&q.output.head)!=atomic_load(&q.output.tail)) {
        MidiPacket p=q.output.packet[atomic_fetch_add(&q.output.tail,1)%MIDI_CAPACITY];
        if (p.byte[0]==0xb0 && p.byte[1]==64) {
            assert(p.byte[2]==(pedals ? 0 : 127));
            pedals++;
        }
    }
    assert(pedals==2 && !q.output.track[0].pedal && e.pedal[2]);
    key(60,1); key(60,0); render(6000);
    assert(wire(false)==1);
    live_event(&e,(MidiEvent){MIDI_PEDAL,2,64,0},0,0,0);
    render(1); wire(true);
    engine_stop(&e); wire(true);
}

static void scenes(void) {
    init(ARPEG_CHORD,ARPEG_HARMONY);
    s.arpeg[0].gate=100;
    s.progression=progressions[0];
    s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Fake"};
    assert(scene_add(&s,0)==0);
    s.arrangement.scene[0].bars=2;
    s.arrangement.scene[0].transition=SCENE_FADE;
    s.arpeg[0].mode=ARPEG_DOWN;
    s.harmony[0].octave=3;
    s.progression=(Progression){1,{{2,MIN7,1}}};
    s.rhythm.meter=SEVEN_EIGHT;
    s.bpm=180;
    assert(scene_add(&s,0)==1);
    s.arrangement.scene[1].transpose=2;
    s.arrangement.scene[1].ramp=1;
    s.arrangement.scene[1].bars=1;
    s.arrangement.loop=0;
    char error[128];
    assert(song_save(&s,"build/arpeg.tfly") && song_load(&loaded,"build/arpeg.tfly",error,sizeof error));
    assert(!memcmp(&s,&loaded,sizeof s));
    engine_init(&e,&s,&bank); e.midi=&q.output; e.outgoing=&q.outgoing; engine_play(&e,0,0,EMPTY);
    render(96000); assert(latest()->note==67 && wire(false)==48);
    render(96000); assert(latest()->note==74 && wire(false)==48);
    render(1); assert(e.slot==1 && latest()->note==62 && wire(false)==1);
    render(9000); assert(e.bpm>120 && e.fade_units && wire(false)>0);
    engine_stop(&e); wire(true);
    engine_init(&e,&s,&bank); e.midi=&q.output; e.outgoing=&q.outgoing; engine_play(&e,0,0,EMPTY);
    render(300000); assert(e.finished && wire(true)>96);
    const char *bad[]={"0 0 1 1 0 1 1 0 1 0","-1 0 8 1 0 1 1 0 1 0","-1 0 1 3 0 1 1 0 1 0",
      "-1 0 1 1 8 1 1 0 1 0","-1 0 1 1 0 5 1 0 1 0","-1 0 1 1 0 1 0 0 1 0","-1 0 1 1 0 1 1 0 1",
      "-1 0 1 1 0 1 1 0 1 0\n#tf-arpeg -1 0 1 1 0 1 1 0 1 0"};
    for (size_t i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("build/bad-arpeg.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 0 1\n#tf-arpeg %s\nend\n",bad[i]);
        assert(!fclose(f) && !song_load(&loaded,"build/bad-arpeg.tfly",error,sizeof error));
        assert(!memcmp(&s,&loaded,sizeof s));
    }
    puts("Harmony progression, scene change, transposition, ramp, fade, Stop and tagged records passed");
}

static void sources(void) {
    init(ARPEG_UP,ARPEG_GENERATOR);
    s.source[0].param[SOURCE_TYPE]=RINGS;
    play();
    engine_record(&e,0,1,1);
    render(1);
    assert(e.serial && e.recording.count==1 && e.recording.step[0][0].field[VALUE]==24);
    assert(song_insert(&s,&e.recording,0)==0);
    int first=latest()->note;
    s.source[0].param[SOURCE_TYPE]=PHRASE_SOURCE;
    play(); render(1); assert(latest()->note==first);
    render(24000); assert(e.serial==4);
    s.phrase[0][1][0]=(Step){{first+2,0,90,GATE,24}};
    play(); render(6001);
    assert(e.arpeggio[0].count==2 && latest()->note==first+2);
    render(18000); assert(e.arpeggio[0].count==1);
    render(6000); assert(!e.arpeggio[0].count);
    init(ARPEG_UP,ARPEG_HARMONY);
    for (int i=ARPEG_BELLS; i<=PLUCK_CASCADE; i++) {
        load_preset(&s,0,s.instrument,i);
        assert(!song_needs_pack(&s) && s.arpeg[0].mode);
        play(); render(RATE/2); assert(e.peak[0]>0 && e.serial>=2);
    }
    for (int i=0; i<TYPES+(bank.pack ? ALL_PRESETS-PRESETS : 0); i++) {
        s.instrument[0]=i<TYPES ? default_instrument : preset_sound(PRESETS+i-TYPES);
        if (i<TYPES) s.instrument[0].param[TYPE]=i;
        play();
        float peak=0;
        for (int k=0; k<200; k++) {
            render(128);
            float x=fabsf(e.stem[0][0]);
            assert(isfinite(x) && !e.stem[1][0]);
            if (x>peak) peak=x;
        }
        assert(peak>0 && e.serial>=3);
    }
    printf("Generator take, factory presets and stems for %d engines + %d pack patches passed\n",
           TYPES,bank.pack ? ALL_PRESETS-PRESETS : 0);
}

int main(void) {
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    if (!access("build/soundpack/00.wav",F_OK)) assert(pack_load(&bank,"build"));
    modes(); clocks(); latch(); deterministic(); rolls(); midi_take(); pedal_switch(); scenes(); sources();
    bank_free(&bank);
}
