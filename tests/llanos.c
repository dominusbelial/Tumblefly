// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>

static Engine e, other;
static Song s, copy;
static MidiOut midi;
static NoteTake take;
static float x[2*RATE], y[2*RATE];
static int chord[VOICES];

static void init(int id) {
    song_init(&s);
    s.enabled=1;
    s.instrument[0]=preset_sound(id);
    s.chain[0][0]=s.order[0][0]=0;
    assert(shape_notes(s.instrument[0].fret,0,chord,NULL)==4);
}

static void stroke(int g, int gate, int offset) {
    s.strum[0][0]=g;
    for (int k=0; k<4; k++) s.phrase[0][0][k]=make_step(chord[k],0,80,GATE,gate,offset);
}

static void start(void) {
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
}
static void play(int n) { engine_render(&e,x,n); }

static void wire(void) {
    for (int up=0; up<2; up++) {
        init(CUATRO);
        assert(chord[1]==62 && chord[3]==62);
        stroke(9|up*STRUM_UP|STRUM_STOP,2,0);
        s.phrase[0][0][3].value=3;
        s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Wire"};
        start();
        memset(&midi,0,sizeof midi);
        e.midi=&midi;
        for (int j=0; j<4; j++) {
            play(j ? 144 : 1);
            Voice *v=&e.voice[0][up ? 3-j : j];
            assert(v->serial==(unsigned)j+1 && v->keyboard.upstroke==up);
            assert(v->patch.orch.value[PALM]==96 && v->patch.param[RELEASE]==17 && v->gate==(v==e.voice[0]+3 ? 3 : 2));
        }
        play(3000);
        int on=0, off=0;
        for (unsigned i=0; i<atomic_load(&midi.head); i++) {
            MidiPacket p=midi.packet[i];
            if (p.byte[0]==0x90) {
                assert(p.ns==3000000u*on && p.byte[1]==chord[up ? 3-on : on]);
                on++;
            }
            if (p.byte[0]==0x80) {
                assert(p.ns==(p.byte[1]==62 ? 62500000 : 41666666));
                off++;
            }
        }
        assert(on==4 && off==4 && !e.upstroke[0] && !memcmp(s.instrument,e.song.instrument,sizeof s.instrument));
        e.midi=NULL;
        for (int j=0; j<4; j++) {
            start(); play(144*j+1); engine_stop(&e);
            play(2048);
            assert(!e.stroke_due && !e.live_count);
            for (int i=0; i<4096; i++) assert(!x[i]);
            engine_play(&e,0,0,EMPTY); play(433); assert(e.serial==4);
        }
    }
}

static void scheduling(void) {
    init(TIPLE); stroke(24|STRUM_UP,8,0);
    start(); play(1100);
    assert(e.serial==3 && e.voice[0][1].gate==7 && !e.voice[0][0].stage);
    e.song.phrase[0][0][0].note=10;
    play(53);
    assert(e.voice[0][0].note==50 && e.voice[0][0].gate==7);
    play(64);
    for (int k=0; k<4; k++) assert(e.voice[0][k].string_index==k && e.voice[0][k].keyboard.phase[2]);
    s.rule[0][0][0].condition=s.rule[0][0][2].condition=ON_FILL;
    start(); play(1152); assert(e.serial==1 && e.voice[0][3].stage);
    play(1); assert(e.serial==2 && e.voice[0][1].string_index==1);
    s.rule[0][0][3].condition=ON_FILL;
    start(); play(1); assert(e.serial==1 && !e.stroke_due);
    start(); e.fill=true; play(1153); assert(e.serial==4);
    s.rule[0][0][1].hits=2;
    start(); e.fill=true; play(1); assert(e.serial==4 && !e.stroke_due);
    init(ARPA); stroke(24,1,5);
    s.bpm=300; s.feel[0].speed=QUAD_RATE;
    start(); play(500); assert(!e.serial);
    play(100); assert(e.serial==4 && !e.stroke_due);
    play(1); for (int i=0; i<4; i++) assert(e.voice[0][i].stage==TAIL);
    s.feel[0].timing=10; s.feel[0].swing=42;
    s.phrase[0][8][0]=make_step(EMPTY,0,0,TEMPO,185,0);
    s.strum[0][15]=9;
    memcpy(s.phrase[0][15],s.phrase[0][0],sizeof s.phrase[0][0]);
    start(); engine_init(&other,&s,NULL); engine_play(&other,0,0,EMPTY);
    for (int i=0; i<196; i++) {
        play(256);
        engine_render(&other,y,19); engine_render(&other,y+38,237);
        assert(!memcmp(x,y,512*sizeof(float)));
    }
    assert(e.serial>=20 && e.bpm==185 && !e.steals);
    init(CUATRO); stroke(9,8,0);
    s.phrase[0][0][3].offset=1;
    start(); play(1); assert(e.serial==3 && !e.stroke_due);
    stroke(9,8,0);
    s.phrase[0][0][4]=make_step(60,0,80,GATE,4,0);
    s.phrase[0][0][5]=make_step(48,0,80,GATE,4,0);
    start(); play(432); assert(e.serial==5); play(1); assert(e.serial==6);
    start(); play(1); note_off(&e,0); play(500); assert(e.serial==1);
}

static void boundaries(void) {
    for (int fade=0; fade<=1; fade++) {
        init(CUATRO); stroke(9,8,0);
        s.instrument[1]=preset_sound(MARACAS);
        s.phrase[0][1][0]=make_step(67,1,90,GATE,8,0);
        assert(scene_add(&s,0)==0 && scene_add(&s,0)==1);
        s.arrangement.scene[0].bars=1;
        s.arrangement.scene[0].transition=fade ? SCENE_FADE : SCENE_CUT;
        s.arrangement.scene[1].transpose=3;
        start(); e.outgoing=&other;
        play(RATE); play(RATE); play(1);
        assert(e.slot==1 && !!e.fade_units==fade && e.stroke_due);
        play(432);
        for (int k=0; k<4; k++) {
            assert(e.voice[0][k].note==chord[k]+3);
            if (fade) assert(other.voice[0][k].note==chord[k]);
        }
        // Seek during a stroke. The new cue gets its own deadlines and
        // deterministic hand seeds, independent of the previous fade.
        engine_play_slot(&e,0,0,EMPTY,0); play(170);
        engine_play_slot(&e,0,0,EMPTY,1); play(8000);
        assert(e.voice[0][0].note==67 && !e.stroke_due);
        engine_play_slot(&e,0,0,EMPTY,1); engine_render(&e,y,8000);
        assert(!memcmp(x,y,16000*sizeof(float)));
    }
    init(CUATRO); stroke(9,8,0);
    s.enabled=(1<<TRACKS)-1;
    start();
    // Give T1 the largest share and make its last lane the oldest
    // quiet tail. A steal of that lane also cancels the queued attack.
    for (int t=0; t<TRACKS; t++) for (int k=0; k<(t ? (t==7 ? 2 : 4) : 6); k++)
        note_on(&e,t,55,0,80);
    play(1);
    Voice *v=e.voice[0]+3;
    assert(v->pending.remaining);
    v->stage=TAIL; v->env=0;
    note_on(&e,7,57,0,80);
    assert(e.steals && !v->pending.remaining);
    play(433);
    assert(!v->stage);
}

static void live(void) {
    init(CUATRO);
    s.chain[0][1]=0;
    start(); notes_arm(&e,&take,0,1,0);
    assert(live_strum(&e,0,0,chord,4,41,80,true));
    strum_release(&e); assert(!take.count);
    assert(live_strum(&e,0,0,chord,4,41,80,false));
    play(7000); strum_release(&e); notes_finish(&e);
    assert(take.count==1 && take.note[0].end==e.tempo_clock);
    Undo undo={0};
    int skipped;
    assert(notes_apply(&s,&take,&undo,&skipped) && !skipped);
    int p=s.chain[0][0];
    assert(p!=0 && s.strum[p][0]==41 && !s.strum[0][0]);
    for (int k=0; k<4; k++) assert(s.phrase[p][0][k].note==chord[k] && s.phrase[p][0][k].value==6);
    assert(!notes_apply(&s,&take,&undo,&skipped) && skipped==1);
    assert(notes_undo(&s,&undo) && s.chain[0][0]==0);
    for (int i=0; i<PHRASES; i++) s.phrase[i][1][0]=make_step(60,0,90,GATE,3,0);
    copy=s;
    assert(!notes_apply(&s,&take,&undo,&skipped) && skipped==1 && !memcmp(&s,&copy,sizeof s));
    engine_stop(&e);
    for (int i=0; i<3; i++) live_event(&e,(MidiEvent){MIDI_ON,0,60+i,100},0,0,60+i);
    live_event(&e,(MidiEvent){MIDI_PEDAL,0,0,1},0,0,0);
    live_event(&e,(MidiEvent){MIDI_OFF,0,60,0},0,0,0);
    assert(!live_strum(&e,0,0,chord,4,9,80,false));
    live_event(&e,(MidiEvent){MIDI_PEDAL,0,0,0},0,0,0);
    assert(live_strum(&e,0,0,chord,4,9,80,false));
    play(1);
    uint64_t serial=e.serial;
    strum_release(&e); play(500); assert(e.serial==serial);
    assert(live_strum(&e,0,0,chord,4,9,80,false));
    play(145);
    assert(live_strum(&e,0,0,chord,4,41,80,false));
    play(500); assert(e.serial==serial+6);
}

static double dry(int id, int key, int level, int snap, float *dst, int n) {
    clear_lanes(e.voice[0]); e.upstroke[0]=false;
    e.song.instrument[0]=preset_sound(id);
    e.song.instrument[0].snap=snap;
    note_on(&e,0,key,0,level);
    double power=0;
    for (int i=0; i<n; i++) {
        float tmp[2];
        engine_render(&e,tmp,1);
        dst[i]=e.stem[0][0];
        assert(isfinite(dst[i]) && fabs(dst[i])<1 && dst[i]==e.stem[0][1]);
        power+=dst[i]*dst[i];
    }
    return power;
}

static void sounds(void) {
    init(ARPA); engine_init(&e,&s,NULL);
    const int ranges[][2]={{36,91},{57,78},{50,76},{45,76},{60,67},{28,55},{62,84},{54,91}};
    for (int id=ARPA; id<=ANDINA; id++) {
        if (id==MARACAS) continue;
        int lo=ranges[id-ARPA][0], hi=ranges[id-ARPA][1];
        double jump=0, min=1, peak=0, delta=0;
        for (int level=40; level<=100; level+=30) {
            double prev=0;
            for (int key=lo; key<=hi; key++) {
                double hz=440*exp2((key-69)/12.), w=6.283185307179586*hz/RATE;
                int n=lround(RATE*round(.12*hz)/hz);
                double power=dry(id,key,level,0,x,n), re=0, im=0;
                for (int j=0; j<n; j++) {
                    re+=x[j]*cos(j*w); im+=x[j]*sin(j*w);
                    peak=fmax(peak,fabs(x[j]));
                    if (j) delta=fmax(delta,fabs(x[j]-x[j-1]));
                }
                double rms=sqrt(power/n);
                assert(rms>.0001);
                if (prev) jump=fmax(jump,fabs(20*log10(rms/prev)));
                prev=rms;
                min=fmin(min,2*(re*re+im*im)/n/power);
            }
            e.serial=0; dry(id,lo,level,90,y,4800); e.serial=0; dry(id,lo,level,0,x,4800);
            assert((!memcmp(x,y,4800*sizeof(float)))==(level==40));
        }
        printf("%s min fundamental %.3f max step %.2f dB peak %.3f max delta %.3f\n",preset[id].name,min,jump,peak,delta);
        assert(min>.14 && jump<4);
    }
    dry(MARACAS,60,100,0,x,4000); dry(MARACAS,60,100,0,y,4000);
    assert(memcmp(x,y,4000*sizeof(float)));
    dry(MARACAS,66,100,0,x,24000);
    double power=0;
    for (int i=18000; i<24000; i++) power+=x[i]*x[i];
    assert(power>.01);
    note_on(&e,0,65,0,100); play(300); assert(e.voice[0][0].stage);
    note_on(&e,0,64,0,100); play(150); assert(!e.voice[0][0].stage && e.voice[0][1].stage);
}

static void gestures(void) {
    const int keys[][4]={{57,62,66,59},{50,55,59,64},{62,67,71,64},{64,69,74,79}};
    // Pitch-class masks from C (bit zero), in the order D G A7 Dm Gm Em Am.
    const int chords[]={0x244,0x884,0x292,0x224,0x484,0x890,0x211};
    for (int fret=FRET_CUATRO; fret<=FRET_ANDINA; fret++) {
        int notes[4], frets[4];
        for (int shape=0; shape<STRUM_SHAPES; shape++) {
            assert(shape_notes(fret,shape,notes,frets)==4);
            int mask=0;
            for (int i=0; i<4; i++) {
                assert(notes[i]==keys[fret-1][i]+frets[i]);
                mask|=1<<(notes[i]%12);
            }
            if (shape<7) assert(mask==chords[shape]);
            else assert(!memcmp(notes,keys[fret-1],sizeof notes));
        }
    }
    init(MARACAS);
    s.source[0].param[LOCK]=1;
    s.harmony[0].follow=1;
    for (int i=0; i<8; i++) s.phrase[0][i][left_hand(i+60)]=make_step(i+60,0,100,GATE,6,0);
    start(); e.transpose=5;
    engine_init(&other,&s,NULL); engine_play(&other,0,0,EMPTY);
    for (int i=0; i<8; i++) {
        play(6000); engine_render(&other,y,19); engine_render(&other,y+38,5981);
        assert(!memcmp(x,y,12000*sizeof(float)) && e.serial==(unsigned)i+1);
        assert(e.voice[0][left_hand(i+60)].note==60+i);
        double power=0;
        for (int j=0; j<6000; j++) {
            assert(isfinite(x[2*j]) && fabs(x[2*j])<1 && x[2*j]==x[2*j+1]);
            power+=x[2*j]*x[2*j];
        }
        assert(power>.05);
    }
    for (int k=0; k<4; k++) {
        init(MARACAS);
        s.phrase[0][0][0]=make_step(67,0,100,GATE,6,0);
        start(); play(4800);
        s.instrument[0].orch.value[k]=100;
        start(); engine_render(&e,y,4800);
        assert(memcmp(x,y,9600*sizeof(float)));
    }
    init(MARACAS);
    s.phrase[0][0][0]=make_step(64,0,100,GATE,3,0);
    s.rule[0][0][0].hits=3;
    start(); play(6000);
    assert(e.serial==3 && e.voice[0][0].note==64);
}

static void extras(void) {
    assert(BAJO==225 && REQUINTO==226);
    for (int id=REQUINTO; id<=ANDINA; id++) {
        init(id); stroke(9,8,0);
        start(); play(600);
        for (int k=0; k<4; k++) {
            Voice *v=e.voice[0]+k;
            assert(v->note==chord[k] && v->keyboard.phase[2]);
            uint32_t a=v->keyboard.phase[0], b=v->keyboard.phase[2];
            play(1);
            double ratio=(v->keyboard.phase[2]-b)/(double)(v->keyboard.phase[0]-a);
            assert(ratio>.99 && ratio<1);
        }
        for (int key=54; key<=79; key+=5) {
            dry(id,key,100,0,x,250);
            assert(!!e.voice[0][0].keyboard.phase[2]==(id==REQUINTO || key>=64));
        }
    }
    for (int id=FURRUCO; id<=TAMBORA; id++) {
        init(id);
        s.source[0].param[LOCK]=s.harmony[0].follow=1;
        for (int i=0; i<8; i++) s.phrase[0][i][0]=make_step(60+i,0,100,GATE,5,0);
        start(); e.transpose=7;
        engine_init(&other,&s,NULL); engine_play(&other,0,0,EMPTY);
        for (int i=0; i<8; i++) {
            play(6000); engine_render(&other,y,19); engine_render(&other,y+38,5981);
            assert(!memcmp(x,y,12000*sizeof(float)) && e.voice[0][0].note==60+i);
            assert(e.voice[0][0].percussion.alternate==(id!=FURRUCO && (i&1)));
        }
        engine_init(&e,&s,NULL);
        double late[2]={0};
        for (int k=0; k<2; k++) {
            e.serial=0;
            assert(dry(id,60+k,100,0,x,RATE/2)>1);
            for (int j=18000; j<RATE/2; j++) late[k]+=x[j]*x[j];
            note_off(&e,0); play(8000);
            assert(!e.voice[0][0].stage);
        }
        assert((late[0]>.01)==(id==FURRUCO));
        assert((late[1]>.01)==(id!=TAMBORA));
        if (id==TAMBORA) continue;
        int slow=0;
        for (int level=40; level<=100; level+=60) {
            e.serial=0;
            dry(id,61,level,0,x,1);
            int events=0;
            for (int j=0; j<24000; j++) {
                struct Percussion *p=&e.voice[0][0].percussion;
                int wait=p->next;
                float strain=p->strain;
                play(1);
                events+=id==FURRUCO ? p->strain<strain : p->next>wait;
            }
            if (level==40) slow=events;
            else assert(slow>5 && (id==CARRACA ? events>slow : events<slow));
        }
    }
}

static void format(void) {
    init(TIPLE); stroke(105,2,0);
    for (int id=ARPA; id<=TAMBORA; id++) {
        Instrument a=preset_sound(id);
        assert(preset_id(&a)==id);
        if (plucked(&a)) a.snap=90;
        s.instrument[id-ARPA+1]=a;
    }
    copy=s; copy.strum[2047][15]=9;
    assert(grid_changes(&s,&copy)==(UINT64_C(1)<<63));
    sync_song(&copy,&s,grid_changes(&s,&copy));
    assert(!memcmp(&s,&copy,sizeof s));
    assert(!scene_add(&s,0)); s.arrangement.scene[0].sounds=1;
    char error[128];
    assert(song_save(&s,"build/llanos.tfly") && song_load(&copy,"build/llanos.tfly",error,sizeof error));
    assert(!memcmp(&s,&copy,sizeof s));
    const char *bad[]={"#tf-strum 0 0 0 9 0","#tf-strum 0 0 2 9 1","#tf-strum 0 0 0 25 0",
        "#tf-strum 0 1 0 9 0","#tf-shaker -1 5 0 0 0 0","#tf-shaker -1 0 0 0 0 0",
        "#tf-shaker 0 5 0 0 0 0","#tf-shaker -1 5 0 101 0 0","#tf-strings -1 0 100 2",
        "#tf-courses -1 0 0 3","#tf-courses -1 7 0 4","#tf-courses -1 0 0 5",
        "#tf-perc -1 9 9","#tf-perc -1 5 10","#tf-perc -1 1 11","#tf-perc 0 9 9",
        "#tf-strings -1 5 50 0","#tf-strings -1 1 -1 0","#tf-strum 0 0 1 9"};
    for (unsigned j=0; j<sizeof bad/sizeof *bad; j++) {
        FILE *src=fopen("build/llanos.tfly","r"), *dst=tmpfile();
        assert(src && dst);
        char line[1024];
        while (fgets(line,sizeof line,src)) {
            if (!strncmp(line,"#tf-scene ",10)) fprintf(dst,"%s\n",bad[j]);
            fputs(line,dst);
        }
        fclose(src); rewind(dst);
        assert(!song_read(&copy,dst,error,sizeof error) && !memcmp(&s,&copy,sizeof s));
    }
}

int main(void) {
    printf("Song %zu Engine %zu Voice %zu Queue %zu Instrument %zu Step %zu Rule %zu\n",
        sizeof s,sizeof e,sizeof(Voice),sizeof(Queue),sizeof(Instrument),sizeof(Step),sizeof(StepRule));
    wire(); scheduling(); boundaries(); live(); format(); sounds(); gestures(); extras();
    puts("Strums, live groups, wire timing, format and dry stems passed");
}
