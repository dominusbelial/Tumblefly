// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#define BACH_TEST
#include "../tools/bach.c"
#include <math.h>
#include <time.h>

static Song s;
static Engine e,f;
static float x[2*RATE], y[2*RATE];
static const int temperaments[]={TET,WERCKMEISTER,KIRNBERGER,VALLOTTI,YOUNG};
static const double turn=4294967296.;

static Voice *play(int id, int note, int velocity) {
    clear_lanes(e.voice[0]);
    e.song.instrument[0]=preset_sound(id);
    note_on(&e,0,note,0,velocity);
    assert(e.voice[0][0].stage);
    return e.voice[0];
}

static void tuning(void) {
    // Rounded cents relative to 12-TET, A fixed. Sources in TF-M54-REPORT.
    static const int offsets[][12]={
        {0}, {12,2,4,6,2,10,0,8,4,0,8,4}, {10,1,3,4,-3,8,1,7,2,0,6,-2},
        {6,0,2,4,-2,8,-2,4,2,0,6,-4}, {6,-4,2,0,-2,4,-6,4,-2,0,2,-4}
    };
    for (int i=0; i<5; i++) {
        Tuning a=tuning_builtin(temperaments[i],i ? 415 : 440);
        for (int j=0; j<12; j++) {
            double d=a.cents[j]-a.cents[9]-100*(j-9);
            assert(fabs(d-offsets[i][j])<1);
        }
        for (int ref=0; ref<(i ? 12 : 1); ref++) {
            a.reference=ref;
            e.song.tuning=a;
            for (int n=29; n<=89; n++) for (int j=0; j<2; j++) {
                Voice *v=play(j ? CLAVICHORD : HARPSICHORD,n,100);
                double hz=a.hz*exp2((degree_cents(&a,n-ref)-degree_cents(&a,69-ref))/1200);
                engine_render(&e,x,512);
                double cycles=hz*512/RATE;
                double phase=v->keyboard.phase[0]/turn;
                double cents=1200*log2((round(cycles-phase)+phase)/cycles);
                assert(fabs(cents)<1 && fabs(v->increment*RATE-hz)<.01);
                assert(fabs(e.stem[0][0])+fabs(e.stem[0][1])>0);
            }
        }
    }
    e.song.tuning=tuning_builtin(TET,440);
}

static double energy(float *a, int frames, bool diff) {
    double sum=0;
    for (int i=2; i<2*frames; i+=2) {
        double z=a[i]-(diff ? a[i-2] : 0);
        sum+=z*z;
    }
    return sum;
}

static void touch(void) {
    engine_init(&f,&s,NULL);
    for (int id=HARPSICHORD; id<=VIRGINAL; id++) {
        bool tangent=preset_sound(id).piece.variant>=TANGENT;
        e=f;
        play(id,60,25);
        engine_render(&e,x,4800);
        e=f;
        Voice *v=play(id,60,100);
        engine_render(&e,y,144);
        assert(!v->keyboard.phase[1]);
        engine_render(&e,y+288,1);
        double ratio=v->keyboard.phase[1]/turn/v->increment;
        if (id==HARPSICHORD_DOUBLE) assert(fabs(1200*log2(ratio)-4)<.01);
        else if (id==HARPSICHORD_OCTAVE) assert(fabs(ratio-2)<.0001);
        else assert(!ratio);
        engine_render(&e,y+290,4800-145);
        if (tangent) {
            double soft=energy(x,4800,false), hard=energy(y,4800,false);
            assert(hard>4*soft && energy(y,4800,true)/hard>energy(x,4800,true)/soft);
        } else assert(!memcmp(x,y,9600*sizeof(float)));
        note_off(&e,0);
        engine_render(&e,x,tangent ? 768 : 2400);
        assert(!v->stage);
    }
    e.song.instrument[0]=preset_sound(CLAVICHORD);
    live_event(&e,(MidiEvent){MIDI_ON,PAD_CHANNEL,60,127},0,0,60);
    Voice *v=&e.live[0].voice;
    engine_render(&e,x,128);
    assert(v->stage && !v->keyboard.tap);
    e.pressure=PAD_RANGE;
    double lo=0,hi=0;
    for (int i=0; i<RATE/2; i++) {
        uint32_t prev=v->keyboard.phase[0];
        engine_render(&e,x,1);
        double cents=1200*log2((uint32_t)(v->keyboard.phase[0]-prev)/turn/v->increment);
        lo=fmin(lo,cents); hi=fmax(hi,cents);
    }
    assert(lo>=-15 && lo<-5 && hi>13 && hi<=15);
    printf("Full Bebung %.2f to %.2f cents\n",lo,hi);
}

static void routes(void) {
    song_init(&s);
    s.instrument[0]=preset_sound(CLAVICHORD);
    s.lfo[0][SHAPE]=LFO_SQUARE;
    s.mod[0][TARGET]=s.mod[0][FROM]=0;
    s.mod[0][DEST]=MOD_BRIGHT;
    s.mod[0][AMOUNT]=100;
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(60,0,100,GATE,24,0);
    s.tuning=tuning_builtin(YOUNG,415);
    s.tuning.reference=7;
    char err[128];
    assert(song_save(&s,"build/baroque-test.tfly"));
    assert(song_load(&s,"build/baroque-test.tfly",err,sizeof err));
    assert(s.tuning.reference==7 && s.tuning.id==YOUNG && s.tuning.hz==415);
    assert(s.instrument[0].piece.variant==TANGENT && s.instrument[0].piece.detail==100);
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_render(&e,x,4096);
    assert(e.voice[0][0].keyboard.tap>.8f);
    Instrument a=preset_sound(HARPSICHORD);
    a.piece=(Piece){0};
    assert(!piece_read(&a,QUILL,0,1,0) && !piece_read(&a,BEBUNG+1,0,0,0));
    assert(!piece_read(&a,QUILL,0,0,101));
    assert(piece_read(&a,QUILL,45,0,75) && !piece_read(&a,TANGENT,0,0,0));
}

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1e3+t.tv_nsec*1e-6;
}

// Hold eight notes across two tracks. Re-articulate both chords every
// sixteenth at 132 BPM, with identical effects and mix for every stop.
static void cost(void) {
    song_init(&s);
    s.enabled=3;
    for (int id=HARPSICHORD; id<=HARPSICHORD_OCTAVE; id++) {
        s.instrument[0]=preset_sound(id);
        engine_init(&e,&s,NULL);
        int blocks=1500;
        double start=now(), peak=0;
        for (int j=0; j<blocks; j++) {
            if (!(j%21)) for (int t=0; t<2; t++) {
                if (j) note_off(&e,t);
                clear_lanes(e.voice[t]);
                for (int k=0; k<4; k++) note_on(&e,t,41+19*t+5*k+j/21%6,0,90);
            }
            double before=now();
            engine_render(&e,x,256);
            peak=fmax(peak,now()-before);
        }
        printf("%s eight notes %.4f ms mean, %.4f ms max\n",preset[id].name,(now()-start)/blocks,peak);
        assert(!e.steals);
    }
}

static void check(bool book) {
    compose(&s,book);
    char err[256];
    assert(song_load(&s,book ? "app/songs/bach-wtc.tfly" : "app/songs/bach.tfly",err,sizeof err));
    int bars, count=0;
    uint64_t frames=arrangement_frames(&s,&bars,true);
    assert(bars==(book ? WTC : SUITE+CODA));
    assert(s.rhythm.meter==THREE_FOUR && s.tuning.id==WERCKMEISTER && s.tuning.hz==415);
    engine_init(&e,&s,NULL); engine_init(&f,&s,NULL);
    engine_play(&e,0,0,EMPTY); engine_play(&f,0,0,EMPTY);
    static Event *events[(SUITE+CODA)*BAR][2][6];
    memset(events,0,sizeof events);
    for (int i=0; i<total; i++) {
        Event *a=notes+i;
        int t=book && a->voice%2, k=book ? a->voice/2 : a->voice;
        if (a->tick%TICKS) k=5;
        events[(a->bar-1)*BAR+a->tick][t][k]=a;
    }
    uint64_t serial[2][VOICES]={0};
    double sum=0, peak=0;
    int blocks=0, poly=0;
    for (uint64_t i=0; i<frames+RATE && !e.finished; i+=256) {
        double start=now();
        engine_render(&e,x,256);
        double cost=now()-start;
        engine_render(&f,y,256);
        assert(!memcmp(x,y,512*sizeof(float)) && !memcmp(e.stem,f.stem,sizeof e.stem));
        assert(!e.steals && !e.bus.master.reduction);
        int tick=e.tempo_clock/TICK_UNITS;
        for (int j=0; j<e.letter; j++) tick+=s.arrangement.scene[j].bars*BAR;
        int active=0;
        for (int t=0; t<=book; t++) for (int k=0; k<VOICES; k++) {
            Voice *v=&e.voice[t][k];
            if (!v->stage) continue;
            active++;
            if (v->serial==serial[t][k]) continue;
            serial[t][k]=v->serial;
            assert(k<6 && tick<bars*BAR);
            Event **a=&events[tick][t][k];
            if (!*a || (*a)->pitch!=v->note || (*a)->length!=v->gate) {
                fprintf(stderr,"bar %d tick %d track %d lane %d heard %d/%d expected %d/%d\n",
                    tick/BAR+1,tick%BAR,t,k,v->note,v->gate,*a ? (*a)->pitch : -1,*a ? (*a)->length : -1);
                assert(false);
            }
            *a=NULL;
            count++;
        }
        if (e.song.instrument[0].piece.variant==OCTAVE_QUILL) {
            sum+=cost; blocks++; peak=fmax(peak,cost);
            if (active>poly) poly=active;
        }
    }
    assert(e.finished && count==total && blocks && e.serial==(unsigned)total);
    printf("BWV %d %d attacks %d bars %.3f s, octave %d peak notes %.4f ms mean %.4f max (%d blocks)\n",
        book ? 875 : 807,count,bars,(double)frames/RATE,poly,sum/blocks,peak,blocks);
}

static int16_t pcm[24*RATE];
static int frames;
static void append(int n) {
    assert(n<=RATE && frames+n<=12*RATE);
    engine_render(&e,x,n);
    for (int j=0; j<2*n; j++) {
        assert(fabsf(x[j])<1);
        pcm[2*frames+j]=lrintf(x[j]*32767);
    }
    frames+=n;
}

static void write_take(const char *name) {
    char path[96];
    snprintf(path,sizeof path,"build/m54/%s.wav",name);
    remove(path);
    assert(sample_save(&(Sample){RATE,2,frames,pcm},path));
    frames=0;
}

static void hold(int tonic, int level, int n, bool chord) {
    note_on(&e,0,tonic,0,level);
    if (chord) {
        note_on(&e,0,tonic+4,0,level);
        note_on(&e,0,tonic+7,0,level);
    }
    append(n);
    note_off(&e,0);
    append(RATE/8);
}

static void listen(void) {
    const char *names[]={"01-single","02-double","03-octave","04-lute","05-clavichord",
        "06-bebung","07-spinet","08-virginal"};
    s.tuning=tuning_builtin(TET,415);
    s.volume[0]=70;
    memset(s.send,0,sizeof s.send);
    for (int id=HARPSICHORD; id<=VIRGINAL; id++) {
        s.instrument[0]=preset_sound(id);
        engine_init(&e,&s,NULL);
        for (int i=0; i<8; i++) hold(60+(int[]){0,2,4,5,7,9,11,12}[i],90,RATE/4,false);
        hold(60,90,RATE,true);
        write_take(names[id-HARPSICHORD]);
    }
    s.instrument[0]=preset_sound(HARPSICHORD);
    engine_init(&e,&s,NULL);
    for (int i=0; i<6; i++) hold(36+12*i,90,RATE/6,false);
    write_take("09-jacks");
    for (int i=0; i<3; i++) {
        s.instrument[0]=preset_sound(i==2 ? CLAVICHORD_BEBUNG : CLAVICHORD);
        engine_init(&e,&s,NULL);
        hold(64,i ? 100 : 35,RATE,false);
    }
    write_take("10-touch");
    s.instrument[0]=preset_sound(HARPSICHORD);
    for (int i=0; i<5; i++) {
        s.tuning=tuning_builtin(temperaments[i],415);
        engine_init(&e,&s,NULL);
        hold(60,90,RATE,true);
        hold(66,90,RATE,true);
    }
    write_take("11-thirds");
}

int main(int argc, char **argv) {
    song_init(&s);
    if (argc==2 && !strcmp(argv[1],"listen")) { listen(); return 0; }
    engine_init(&e,&s,NULL);
    tuning();
    touch();
    routes();
    cost();
    check(false); check(true);
}
