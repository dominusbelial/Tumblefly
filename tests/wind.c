// SPDX-License-Identifier: GPL-3.0-or-later
#include "../tools/bright_calls.h"
#include "../tools/wind_ranges.h"
#include <math.h>

static Song s, loaded;
static Engine e, other;
static float x[2*RATE], y[2*RATE];
static const double turn=4294967296.0;

static bool replace(const char *replacement) {
    FILE *src=fopen("build/wind.tfly","r"), *dst=tmpfile();
    char line[256], error[100];
    assert(src && dst);
    bool found=false;
    while (fgets(line,sizeof line,src)) {
        if (!found && !strncmp(line,"#tf-orch-wind ",14)) {
            fprintf(dst,"%s\n",replacement);
            found=true;
        } else fputs(line,dst);
    }
    assert(found && !fclose(src));
    rewind(dst);
    return song_read(&loaded,dst,error,sizeof error);
}

static void format(void) {
    song_init(&s);
    assert(SOPRANINO==189 && TROMBONE==202);
    for (int id=SOPRANINO; id<=TROMBONE; id++) {
        Instrument a=preset_sound(id);
        s.instrument[id-SOPRANINO]=a;
        int data[BOW_FIELDS+1]={a.orch.model};
        for (int j=0; j<BOW_FIELDS; j++) data[j+1]=a.orch.value[j];
        a.orch=(Orchestra){0};
        for (int j=0; j<=BOW_FIELDS; j++) {
            int old=data[j];
            data[j]=j==1 ? 2 : 101;
            assert(!orch_read(&a,data));
            data[j]=-1;
            assert(!orch_read(&a,data));
            data[j]=old;
        }
        assert(orch_read(&a,data) && !orch_read(&a,data));
        assert(preset_id(&a)==id);
    }
    assert(scene_add(&s,0)==0);
    s.arrangement.scene[0].sounds=1;
    char error[128];
    assert(song_save(&s,"build/wind.tfly") && song_load(&loaded,"build/wind.tfly",error,sizeof error));
    assert(!memcmp(&s,&loaded,sizeof s));
    assert(replace("#tf-orch-wind -1 0 0 0 0 0 0 0 0 0") && !loaded.instrument[0].orch.model);
    assert(replace("#tf-orch -1 0 2 1 16 48 74 77 0 6"));
    assert(loaded.instrument[0].orch.value[WIND_LINK]==SLURRED);
    assert(!replace("#tf-orch-wind -1 0 2 1 16 48 74 77 1 6"));
    assert(!replace("#tf-orch-wind -1 0 3 1 16 48 74 77 0 6"));
    assert(!replace("#tf-orch-wind -1 0 2 1 16 48 74 77 0"));
    assert(!replace("#tf-orch-wind 0 0 2 1 16 48 74 77 0 6"));
    assert(!replace("#tf-orch-wind -1 1 2 1 16 48 74 77 0 6"));
    assert(!replace("#tf-orch-wind -1 0 2 0 16 48 74 77 0 6\n#tf-orch -1 0 2 0 16 48 74 77 0 6"));
    song_variation(&s,&loaded,(Variation){.scope=VS_SOUND,.seed=3,.groups=1<<V_SOUNDS},NULL);
    assert(loaded.instrument[0].orch.value[TONGUE]!=s.instrument[0].orch.value[TONGUE]);
    assert(loaded.instrument[0].orch.value[WIND_LINK]==TONGUED);
}

static void play(void) {
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
}

static void attack(Instrument a, float *dst) {
    s.instrument[0]=a;
    engine_init(&e,&s,NULL);
    note_on(&e,0,69,0,86);
    for (int j=0; j<2400; j++) {
        float out[2];
        engine_render(&e,out,1);
        dst[j]=e.stem[0][0];
    }
}

static void controls(void) {
    song_init(&s);
    for (int id=SOPRANINO; id<=TROMBONE; id++) {
        Instrument base=preset_sound(id);
        int model=base.orch.model;
        attack(base,x);
        for (int field=WIND_COLOR; field<=WIND_EXTRA; field++) {
            if (field==WIND_EXTRA && model!=ORCH_REED) continue;
            Instrument a=base;
            a.orch.value[field]=a.orch.value[field]>50 ? 0 : 100;
            attack(a,y);
            assert(memcmp(x,y,2400*sizeof *x));
        }
        base.orch=(Orchestra){0};
        attack(base,y);
        assert(memcmp(x,y,2400*sizeof *x));
    }
}

static void joins(void) {
    for (int id=SOPRANINO; id<=TROMBONE; id++) {
        song_init(&s);
        s.order[0][0]=s.chain[0][0]=0;
        s.instrument[0]=s.instrument[1]=preset_sound(id);
        s.instrument[1].orch.value[WIND_LINK]=SLURRED;
        s.phrase[0][0][0]=make_step(64,0,80,GATE,7,0);
        s.phrase[0][1][0]=make_step(71,1,75,GATE,7,0);
        play();
        engine_render(&e,x,6000);
        Voice *v=e.voice[0];
        assert(v->stage && v->wind.tongue<.0001f);
        uint32_t phase=v->bow.phase[0];
        engine_render(&e,x,1);
        assert(v->serial==2 && v->bow.cross==143 && v->wind.tongue<.0001f);
        assert(!v->wind.remaining && v->env>.6f);
        double hz=(uint32_t)(v->bow.phase[0]-phase)/turn*RATE;
        assert(fabs(hz-493.88)<.1);
        if (id==TROMBONE) {
            s.instrument[1].orch.value[WIND_EXTRA]=50;
            play();
            engine_render(&e,x,6000);
            phase=v->bow.phase[0];
            engine_render(&e,x,1);
            hz=(uint32_t)(v->bow.phase[0]-phase)/turn*RATE;
            assert(fabs(hz-329.63)<.1 && v->wind.remaining==7199);
            engine_render(&e,x,7199);
            assert(!v->wind.remaining);
            s.phrase[0][2][0]=make_step(EMPTY,0,0,PITCH,20,0);
            play();
            engine_render(&e,x,14800);
            assert(v->pitch>0);
        }
        s.phrase[0][0][0].value=6;
        play();
        engine_render(&e,x,6001);
        assert(!v->bow.cross && v->wind.tongue>.2f);
        s.phrase[0][0][0].value=7;
        s.instrument[0]=preset_sound(SOLO_VIOLIN);
        play();
        engine_render(&e,x,6001);
        assert(!v->bow.cross && v->wind.tongue>.2f);
    }
}

static void pressure(void) {
    for (int id=SOPRANINO; id<=TROMBONE; id++) {
        song_init(&s);
        s.instrument[0]=preset_sound(id);
        engine_init(&e,&s,NULL);
        live_event(&e,(MidiEvent){MIDI_ON,PAD_CHANNEL,67,110},0,0,67);
        engine_render(&e,x,9600);
        other=e;
        e.pressure=PAD_RANGE;
        engine_render(&e,x,12000);
        engine_render(&other,y,12000);
        assert(memcmp(x,y,24000*sizeof(float)));
        Voice *v=&e.live[0].voice;
        assert(v->bow.depth>.99f && !other.live[0].voice.bow.depth);
        double lo=0, hi=0, mean=0;
        for (int i=0; i<RATE*2; i+=8) {
            uint32_t prev=v->bow.phase[0];
            engine_render(&e,x,8);
            double cents=1200*log2((uint32_t)(v->bow.phase[0]-prev)/turn/(8*v->increment));
            lo=fmin(lo,cents); hi=fmax(hi,cents); mean+=cents;
        }
        double depth=.2*v->patch.orch.value[WIND_VIB];
        assert(fabs(mean/(RATE/4))<.01 && fabs(lo+depth)<.02 && fabs(hi-depth)<.02);
        if (id==CLARINET) assert(!depth);
        s.lfo[0][SHAPE]=LFO_SQUARE;
        s.mod[0][DEST]=MOD_BRIGHT;
        s.mod[0][AMOUNT]=100;
        for (int t=0; t<2; t++) s.order[0][t]=s.chain[0][0]=0;
        s.phrase[0][0][0]=make_step(60,0,80,GATE,18,0);
        play();
        engine_render(&e,x,3000);
        assert(e.voice[0][0].bow.depth>.9f && !e.voice[1][0].bow.depth);
    }
}

// Measure an integer number of cycles of the actual dry stem. Check
// oscillator tuning separately so even a strong octave cannot mask drift.
static void registers(void) {
    song_init(&s);
    engine_init(&e,&s,NULL);
    for (int id=SOPRANINO; id<=TROMBONE; id++) {
        e.song.instrument[0]=preset_sound(id);
        const int *bounds=wind_ranges[id-SOPRANINO];
        double worst=0, min_fraction=1, jump=0, last=0;
        for (int key=bounds[0]; key<=bounds[1]; key++) {
            clear_lanes(e.voice[0]);
            note_on(&e,0,key,0,80);
            Voice *v=e.voice[0];
            engine_render(&e,x,12000);
            double hz=440*exp2((key-69)/12.);
            int n=lround(RATE*round(.20*hz)/hz);
            double sum=0, power=0, re=0, im=0, even=0, quad=0;
            uint32_t phase=v->bow.phase[0];
            for (int j=0; j<n; j++) {
                engine_render(&e,x,1);
                double a=e.stem[0][0], angle=6.283185307179586*hz*j/RATE;
                assert(isfinite(a) && fabs(a)<1);
                sum+=a;
                power+=a*a;
                re+=a*cos(angle); im+=a*sin(angle);
                even+=a*cos(2*angle); quad+=a*sin(2*angle);
            }
            double cycles=hz*n/RATE, delta=(uint32_t)(v->bow.phase[0]-phase)/turn;
            double cents=1200*log2((round(cycles-delta)+delta)/cycles);
            double fraction=2*(re*re+im*im)/(power*n);
            double rms=sqrt(power/n);
            worst=fmax(worst,fabs(cents));
            min_fraction=fmin(min_fraction,fraction);
            if (last) jump=fmax(jump,fabs(20*log10(rms/last)));
            last=rms;
            assert(rms>.01 && fabs(sum/n)<rms*.02 && fraction>.14);
            if (id==CLARINET) {
                double ratio=(even*even+quad*quad)/(re*re+im*im);
                if (key==60) assert(ratio<.0001);
                if (key==73) assert(ratio>.01);
            }
        }
        printf("%s %d..%d worst %.4f cent, min fundamental %.3f, adjacent %.2f dB\n",
               preset[id].name,bounds[0],bounds[1],worst,min_fraction,jump);
        assert(worst<.05 && jump<4);
    }
}

static void score(void) {
    calls_pair(&s);
    char error[128];
    assert(song_save(&s,"build/bright-calls.tfly") && song_load(&loaded,"build/bright-calls.tfly",error,sizeof error));
    assert(!memcmp(&s,&loaded,sizeof s));
    int bars;
    uint64_t frames=arrangement_frames(&s,&bars,true);
    assert(bars==18 && frames==1993847 && s.root==65 && s.bpm==104 && s.scale==MAJOR);
    assert(s.tuning.id==VALLOTTI && s.tuning.hz==415 && s.tuning.reference==0);
    assert(call_count==867 && tromba.pickup==65 && continuo.pickup==41);
    assert(!memcmp(s.order[0],s.order[1],sizeof s.order[0]));
    assert(s.arrangement.scene[1].row==1);
    static CallsEvent *events[18*16*TICKS][TRACKS][VOICES];
    for (int i=0; i<call_count; i++) {
        CallsEvent *a=calls+i;
        assert(!events[a->tick][a->track][a->lane]);
        events[a->tick][a->track][a->lane]=a;
        events[9*16*TICKS+a->tick][a->track][a->lane]=a;
    }
    play();
    engine_init(&other,&loaded,NULL);
    engine_play(&other,0,0,EMPTY);
    uint64_t serial[TRACKS][VOICES]={0};
    int count=0, peak=0;
    for (uint64_t i=0; i<frames+RATE; i+=256) {
        engine_render(&e,x,256);
        engine_render(&other,y,19);
        engine_render(&other,y+38,237);
        assert(!memcmp(x,y,512*sizeof(float)) && !memcmp(e.stem,other.stem,sizeof e.stem));
        assert(!e.steals && !e.bus.master.reduction);
        int active=0;
        for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) {
            Voice *v=&e.voice[t][k];
            if (!v->stage) continue;
            active++;
            if (serial[t][k]==v->serial) continue;
            serial[t][k]=v->serial;
            // A block is shorter than one tick. Its final sample belongs
            // to the same tick as any new dispatch it contains.
            int tick=(i+255)*104/TICK_UNITS;
            assert(tick<18*16*TICKS);
            if (t==7) assert(tick<9*16*TICKS ? v->patch.piece.variant==QUILL :
                             v->patch.orch.model==ORCH_COURSES);
            CallsEvent **slot=&events[tick][t][k], *a=*slot;
            assert(a && a->key==v->note && a->slot==v->instrument && a->gate==v->gate);
            assert(v->level && (a->slot<9 || v->env>.45f));
            *slot=NULL;
            count++;
        }
        if (active>peak) peak=active;
    }
    assert(e.finished && count==2*call_count && e.serial==(unsigned)count && peak==14);
    engine_play_slot(&e,0,0,EMPTY,1);
    assert(e.letter==1 && e.row==1 && e.song.instrument[7].orch.model==ORCH_COURSES);
    for (int i=0; i<5; i++) engine_render(&e,x,RATE/2);
    assert(e.voice[7][0].note==continuo.bar[0][1] && e.voice[7][0].patch.orch.model==ORCH_COURSES);
    printf("BWV 1047 scenes A+B, %d events, %d lanes, %llu frames\n",count,peak,(unsigned long long)frames);
}
int main(void) {
    format();
    controls();
    joins();
    pressure();
    registers();
    score();
}
