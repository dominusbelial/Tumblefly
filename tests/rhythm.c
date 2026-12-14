// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Song song;
static Engine e, ref;
static Bank bank;
static NoteTake take;
static int16_t tape[4*RATE*2];
static float buf[1024];

static void setup(int type) {
    song_init(&song);
    song.enabled=1;
    int *p=song.source[0].param;
    p[SOURCE_TYPE]=type;
    if (type==RINGS) {
        p[N_RINGS]=1;
        p[R_STEPS]=p[R_HITS]=16;
        p[PROBABILITY]=100;
    }
    song.order[0][0]=song.chain[0][0]=0;
    for (int i=0; i<STEPS; i++) song.phrase[0][i][0]=(Step){{60+i,0,50,GATE,4}};
}

static void play(void) {
    engine_init(&e,&song,&bank);
    engine_play(&e,0,0,EMPTY);
}

static void until(uint64_t frame) {
    assert(e.frame<=frame);
    while (e.frame<frame) engine_render(&e,buf,frame-e.frame>511 ? 511 : frame-e.frame);
}

static uint64_t sample(uint64_t units) {
    return (units+song.bpm-1)/song.bpm;
}

static void swing(void) {
    const int bpm[]={53,120,137,299};
    for (int i=0; i<4; i++) for (int eighth=0; eighth<=1; eighth++)
        for (int amt=0; amt<=75; amt+=25) {
            setup(PHRASE_SOURCE);
            song.bpm=bpm[i];
            song.rhythm.swing=amt;
            song.rhythm.eighth=eighth;
            play();
            for (int step=0; step<8; step++) {
                int d=step%(2<<eighth);
                if (d==3) d=1;
                uint64_t at=sample((100*step+d*amt)*(STEP_UNITS/100));
                until(at);
                assert(e.serial==(unsigned)step);
                until(at+1);
                assert(e.serial==step+1u && e.voice[0][0].note==60+step);
            }
        }
    for (int i=0; i<3; i++) {
        setup(RINGS);
        song.rhythm.swing=50;
        song.feel[0].swing=(int[]){EMPTY,0,75}[i];
        play();
        int at=(int[]){9000,6000,10500}[i];
        until(at);
        assert(e.serial==1);
        until(at+1);
        assert(e.serial==2);
    }
    puts("Swing at 53/120/137/299 BPM, both grids, inherit/off/override passed");
}

static void meter(void) {
    const int steps[]={16,12,12,20,14,24};
    const int secondary[]={0x1010,0x110,0x40,0x1000,0x110,0x41040};
    for (int m=0; m<METERS; m++) {
        setup(PHRASE_SOURCE);
        song.bpm=137;
        song.rhythm=(Rhythm){.meter=m,.down=60,.back=40,.off=20};
        song.progression=progressions[0];
        song.output[LENGTH_MODE]=BY_BARS;
        song.output[BARS]=3;
        Plan p;
        assert(bar_steps(&song)==steps[m]);
        uint64_t bar=steps[m]*STEP_UNITS;
        assert(bar_units(&song)==bar);
        assert(export_plan(&song,0,&p) && p.frames==llround(3.*bar/137));
        song.output[LENGTH_MODE]=SCORE;
        assert(export_plan(&song,18,&p) && p.music==(p.bars*bar+p.bpm-1)/p.bpm);
        play();
        notes_arm(&e,&take,0,0,1);
        tape_arm(&e,tape,1);
        for (int k=0; k<4*steps[m]; k++) {
            int step=k%steps[m], chord=k/steps[m];
            until(sample((uint64_t)k*STEP_UNITS));
            if (!step && k) assert(e.chord==chord-1);
            until(e.frame+1);
            assert(e.chord==chord && e.bar_step==step);
            int level=!step ? 80 : secondary[m]&(1<<step) ? 70 :
                      step%2 || (meters[m].unit==4 && !(step%4)) ? 50 : 60;
            assert(e.voice[0][0].level==level);
        }
        assert(take.done && take.end==bar && e.tape.done && e.tape.frames==(int)sample(bar));
    }
    song.rhythm.meter=FIVE_FOUR;
    song.rhythm.group=1;
    assert(group_start(&song,8) && !group_start(&song,12));
    song.rhythm.meter=SEVEN_EIGHT;
    assert(group_start(&song,4) && group_start(&song,10) && !group_start(&song,8));
    song.rhythm.group=2;
    assert(group_start(&song,6) && group_start(&song,10));
    puts("Six meters, odd groupings, accents, chords, note takes, resample, Bars and Score passed");
}

static void click(void) {
    for (int m=0; m<METERS; m++) {
        setup(PHRASE_SOURCE);
        song.enabled=0;
        song.rhythm.meter=m;
        song.rhythm.click=1;
        play();
        until(2);
        assert(!buf[2]); // Offline rendering never prints the click.
        play();
        e.metronome=true;
        const Meter *meter=&meters[m];
        for (int i=0; i<=meter->beats; i++) {
            until(sample((uint64_t)i*meter->unit*STEP_UNITS));
            engine_render(&e,buf,2);
            int step=(i%meter->beats)*meter->unit;
            assert(buf[2]>0 && e.click_pitch==(!step ? 10 : group_start(&song,step) ? 7 : 5));
            assert(!e.stem[0][0] && !e.serial);
        }
    }
    puts("Metered click, downbeats, groups and offline exclusion passed");
}

static Queue q;

static void click_audio(void) {
    setup(PHRASE_SOURCE);
    song.enabled=0;
    song.rhythm.click=1;
    float previous[960]={0};
    for (int sound=0; sound<CLICK_SOUNDS; sound++) {
        play();
        e.click.sound=sound;
        assert(e.click.level==50 && !e.click.practice && !e.click.record && !e.click.bars);
        e.click.level=0;
        render_block(&q,&e,buf,480);
        for (int i=0; i<960; i++) assert(!buf[i]);
        play();
        e.click.sound=sound;
        render_block(&q,&e,buf,480);
        assert(memcmp(previous,buf,sizeof previous));
        memcpy(previous,buf,sizeof previous);
        if (!sound) for (int i=0; i<480; i++) {
            float old=e.sine[i*10%SINE_SIZE]*(479-i)*0.0003f;
            assert(buf[2*i]==old && buf[2*i+1]==old);
        }
        play();
        e.click.sound=sound;
        e.click.level=100;
        render_block(&q,&e,buf,480);
        for (int i=0; i<960; i++) assert(buf[i]==2*previous[i] && fabsf(buf[i])<1);
    }
    engine_stop(&e);
    uint64_t stopped=e.tempo_clock;
    e.click.practice=1;
    e.song.bpm=song.bpm=137;
    e.song.rhythm.meter=SEVEN_EIGHT;
    int n=0;
    for (int beat=0; beat<=7; beat++) {
        int at=sample(beat*2*STEP_UNITS);
        while (n<at) {
            int count=at-n>256 ? 256 : at-n;
            render_block(&q,&e,buf,count);
            n+=count;
        }
        render_block(&q,&e,buf,2);
        assert(buf[2] && !e.playing && e.tempo_clock==stopped && e.click_pitch==(beat%7==0 ? 10 : beat==2 || beat==4 ? 7 : 5));
        n+=2;
    }
    e.song.rhythm.click=0;
    render_block(&q,&e,buf,256);
    for (int i=0; i<512; i++) assert(!buf[i]);
    e.song.rhythm.click=1;
    render_block(&q,&e,buf,2);
    assert(buf[2] && e.click_pitch==10);
    e.click.practice=0;
    render_block(&q,&e,buf,256);
    for (int i=0; i<512; i++) assert(!buf[i]);
    puts("Beep identity, Wood, Hat, level bounds and stopped 7/8 practice passed");
}

static void count_in(void) {
    const int bpm[]={53,120,137,299}, meter[]={FOUR_FOUR,SEVEN_EIGHT,TWELVE_EIGHT};
    for (int i=0; i<4; i++) for (int m=0; m<3; m++) for (int bars=1; bars<=2; bars++) {
        setup(PHRASE_SOURCE);
        song.bpm=bpm[i];
        song.rhythm.meter=meter[m];
        int frames=sample(bars*bar_units(&song));
        engine_init(&e,&song,NULL);
        assert(enqueue(&q,(Command){.type=PLAY,.phrase=EMPTY,.lead=LEAD_NOTES,.click.bars=bars,.length=1},NULL));
        assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,65,110}));
        for (int left=frames; left;) {
            int n=left>257 ? 257 : left;
            render_block(&q,&e,buf,n);
            if (left==frames) assert(buf[2]>0); // Count even with song click off.
            left-=n;
            assert(!e.frame && !e.serial && !e.live_count && !e.tempo_clock);
            assert(left ? !e.take && q.count.remaining : e.take==&q.take && !q.count.remaining);
        }
        assert(!q.take.start && !q.take.count && q.take.limit==bar_units(&song));
        assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,62,110}));
        render_block(&q,&e,buf,1);
        assert(e.frame==1 && q.take.count==1 && !q.take.note[0].start && q.take.note[0].note==62);
        notes_finish(&e);
        q.take.done=false;
    }
    puts("One/two bars at four tempos and three meters, MIDI rejection and downbeat overdub passed");
}

static void jam_click(void) {
    setup(PHRASE_SOURCE);
    song.bpm=137;
    song.rhythm.meter=SEVEN_EIGHT;
    song.rhythm.click=1;
    float dry[512], speaker[512];
    for (int record=0; record<=1; record++) {
        engine_init(&e,&song,NULL);
        e.click.record=record;
        engine_init(&ref,&song,NULL);
        engine_play(&ref,0,0,EMPTY);
        int frames=sample(bar_units(&song));
        Jam *j=&q.jam;
        atomic_store(&j->head,0);
        atomic_store(&j->elapsed,0);
        atomic_store(&j->enabled,JAM_WAITING);
        assert(enqueue(&q,(Command){.type=PLAY,.lead=LEAD_JAM,.click.bars=1,.phrase=EMPTY},NULL));
        for (int left=frames-93; left;) {
            int n=left>256 ? 256 : left;
            render_block(&q,&e,buf,n);
            assert(!atomic_load(&j->elapsed) && !e.serial);
            left-=n;
        }
        render_block(&q,&e,buf,256);
        assert(atomic_load(&j->elapsed)==163 && j->ring[0].count==163 && e.frame==163);
        engine_render(&ref,dry,163);
        float *out=buf+2*93;
        assert(memcmp(out,dry,326*sizeof(float)));
        if (!record) memcpy(speaker,out,326*sizeof(float));
        assert(!memcmp(out,speaker,326*sizeof(float)));
        assert(!memcmp(j->ring[0].pcm,record ? speaker : dry,326*sizeof(float)));
        atomic_store(&j->enabled,0);
    }
    play();
    e.metronome=true;
    tape_arm(&e,tape,1);
    engine_play(&ref,0,0,EMPTY);
    engine_render(&ref,dry,256);
    engine_render(&e,buf,256);
    assert(e.tape.frames==256 && memcmp(buf,dry,sizeof dry));
    for (int i=0; i<512; i++) assert(tape[i]==(int16_t)(dry[i]*32767));
    assert(!memcmp(e.stem,ref.stem,sizeof e.stem));
    puts("Mid-block Jam downbeat, dry/printed click, identical speakers, tape and stems passed");
}

static void speeds(void) {
    const int q[]={4,1,2,6,8,16};
    for (int rate=0; rate<RATES; rate++) for (int j=0; j<3; j++) {
        int type=(int[]){PHRASE_SOURCE,RINGS,ORRERY}[j];
        setup(type);
        song.bpm=231;
        song.rhythm.meter=SEVEN_EIGHT;
        song.feel[0].speed=rate;
        int *p=song.source[0].param;
        p[N_PLANETS]=1;
        p[PICKUPS]=1;
        p[RATIO_SET]=FRACTIONS;
        song.order[1][0]=song.chain[1][0]=1;
        for (int i=0; i<STEPS; i++) song.phrase[1][i][0]=(Step){{40+i,0,50,GATE,4}};
        play();
        uint64_t bar=14*STEP_UNITS, duration=bar*8;
        int events=type==ORRERY ? 1 : type==RINGS ? 16 : 14;
        for (int i=0; i<=8; i++) {
            uint64_t goal=i*bar;
            until(sample(goal));
            assert(e.serial==(i*events*q[rate]+3u)/4);
            if (i==8) {
                until(sample(duration)+1);
                assert(e.serial==1u+2*events*q[rate]);
                int last=(e.serial-1)%32;
                if (type==PHRASE_SOURCE) assert(e.voice[0][0].note==(last<16 ? 60 : 40)+last%16);
            }
        }
    }
    setup(PHRASE_SOURCE);
    song.rhythm.swing=50;
    song.feel[0].speed=TRIPLET_RATE;
    song.phrase[0][1][0]=(Step){{62,0,60,TEMPO,180}};
    song.output[LENGTH_MODE]=BY_BARS;
    song.output[BARS]=1;
    Plan plan;
    assert(export_plan(&song,0,&plan) && plan.frames==66000);
    play();
    until(6000); assert(e.bpm==120);
    until(66000); assert(e.bpm==180 && e.tempo_clock==bar_units(&song));
    setup(PHRASE_SOURCE);
    song.feel[0].speed=DOUBLE_RATE;
    song.order[0][0]=EMPTY;
    play();
    notes_arm(&e,&take,0,1,1);
    until(6000);
    live_event(&e,(MidiEvent){MIDI_ON,0,60,100},0,0,60);
    until(12000);
    live_event(&e,(MidiEvent){MIDI_OFF,0,60,0},0,0,0);
    until(96000);
    Undo undo={0};
    int skipped;
    assert(notes_apply(&song,&take,&undo,&skipped) && !skipped);
    int id=phrase_index(&song,0,0,0);
    assert(song.phrase[id][2][0].field[NOTE]==60 && song.phrase[id][2][0].field[VALUE]==12);
    undo_free(&undo);
    puts("All six speeds over eight 7/8 bars on Tracker, Rings and Orrery, swung tempo export passed");
}

static void clips(void) {
    static int16_t data[RATE];
    for (int i=0; i<RATE; i++) data[i]=12000*sin(.05*i);
    bank.slot[0]=(Sample){RATE,1,RATE,data};
    for (int fit=0; fit<=FIT_REPITCH; fit++) for (int speed=0; speed<RATES; speed++) {
        setup(LOOP);
        int *p=song.source[0].param;
        p[L_FIT]=fit;
        p[L_LENGTH]=1;
        song.instrument[0].param[TYPE]=SAMPLE;
        song.bpm=233;
        song.rhythm.meter=SEVEN_EIGHT;
        song.feel[0].speed=speed;
        engine_init(&ref,&song,&bank);
        engine_play(&ref,0,0,EMPTY);
        song.feel[0].timing=20;
        song.feel[0].velocity=30;
        song.rhythm.swing=75;
        song.rhythm.down=40;
        play();
        uint64_t duration=bar_units(&song)*2/(fit ? track_rate(&song,0) : 4);
        for (int i=0; i<400; i++) {
            float a[512];
            engine_render(&e,a,256);
            engine_render(&ref,buf,91);
            engine_render(&ref,buf+182,165);
            assert(!memcmp(a,buf,sizeof a));
            assert(e.player[0].pass==(e.tempo_clock-e.bpm)/duration);
        }
        assert(e.peak[0]>0 && e.player[0].end-e.player[0].start==duration);
    }
    assert(loop_bars(&song,&bank.slot[0],RATE*7,120)==4);
    puts("LOOP all fits and speeds, half-bar seams, Auto and exclusion from feel passed");
}

static void humanize(void) {
    static float first[2*RATE];
    for (int type=0; type<=RINGS; type+=RINGS) {
        setup(type);
        song.feel[0]=(Feel){TRIPLET_RATE,47,20,30};
        play();
        engine_render(&e,first,RATE);
        assert(e.serial && e.peak[0]>0);
        for (int pass=0; pass<2; pass++) {
            song.seed+=pass;
            play();
            int changed=0;
            for (int i=0; i<RATE; i+=250) {
                engine_render(&e,buf,250);
                if (memcmp(first+2*i,buf,500*sizeof(float))) changed++;
            }
            assert(pass ? changed>100 : !changed);
        }
    }
    setup(PHRASE_SOURCE);
    song.feel[0].timing=20;
    song.feel[0].velocity=30;
    song.rhythm.swing=50;
    song.output[LENGTH_MODE]=BY_BARS;
    song.output[BARS]=1;
    song.output[STEMS]=1;
    int levels=0;
    play();
    for (int i=0; i<16; i++) {
        int at=6000*i+3000*(i%2);
        until(at);
        assert(e.serial==(unsigned)i);
        until(at+961);
        int v=e.voice[0][0].level;
        assert(e.serial==i+1u && v>=35 && v<=65);
        if (v!=50) levels++;
    }
    assert(levels>8);
    song.enabled=3;
    song.order[0][1]=0;
    song.feel[1].swing=0;
    Plan p;
    assert(export_plan(&song,0,&p));
    play();
    assert(export_wav(&e,"build/rhythm.wav",&p,NULL,NULL));
    Sample a={0}, b={0};
    assert(sample_load(&a,"build/rhythm-T1.wav") && sample_load(&b,"build/rhythm-T2.wav"));
    assert(a.frames==96000 && a.frames==b.frames);
    int onset=0;
    while (onset<a.frames && !a.pcm[onset*2]) onset++;
    assert(onset>5 && onset<970 && b.pcm[10]);
    assert(memcmp(a.pcm,b.pcm,a.frames*4));
    free(a.pcm); free(b.pcm);
    puts("Human timing and velocity, seed repeatability, block splits and dry stems passed");
}

static void generators(void) {
    setup(TUMBLER);
    song.source[0].param[N_BALLS]=4;
    song.source[0].param[THRESHOLD]=0;
    engine_init(&ref,&song,NULL);
    engine_play(&ref,0,0,EMPTY);
    song.rhythm.swing=75;
    play();
    float a[512];
    for (int j=0; j<750; j++) {
        engine_render(&ref,buf,256);
        engine_render(&e,a,256);
        assert(!memcmp(a,buf,sizeof a));
    }
    assert(e.serial);
    song.feel[0].speed=DOUBLE_RATE;
    play(); until(96000);
    assert(!memcmp(e.generator[0].ball,ref.generator[0].ball,sizeof e.generator[0].ball));

    // Inject pending events into each quantizer after the downbeat.
    const int type[]={TUMBLER,FIREFLIES,SWARM,LIFE,BUTTERFLY,RAIN,ORRERY};
    for (int j=0; j<7; j++) {
        setup(type[j]);
        int *p=song.source[0].param;
        p[FLASH_GRID]=p[RAIN_GRID]=p[FLOCK_GRID]=p[TIMING]=1;
        p[DRAWN]=1;
        p[N_BALLS]=0;
        p[DENSITY]=100;
        p[N_PLANETS]=1; p[RATIO_SET]=FOUR_TO_SEVEN; p[PICKUPS]=4;
        song.source[0].cells[1]=1;
        song.rhythm.swing=50;
        play(); until(1);
        Generator *g=&e.generator[0];
        if (type[j]==TUMBLER) { g->pending=1; g->hit[0]=(WallHit){0,0,0,80}; }
        if (type[j]==FIREFLIES || type[j]==SWARM) g->flashes=1;
        if (type[j]==RAIN) { g->wait=10; g->pending=1; }
        uint64_t n=e.serial;
        until(9000);
        assert(e.serial==n && (type[j]!=RAIN || !g->arrivals));
        if (type[j]==BUTTERFLY) g->scene.orbit[0].z=30;
        until(9001);
        assert(type[j]==RAIN ? g->arrivals==1 : e.serial>n);
    }
    puts("Free Tumbler isolation and simulation speed, seven clocked source grids passed");
}

static void format(void) {
    static Song other;
    setup(RINGS);
    song.rhythm=(Rhythm){SEVEN_EIGHT,2,75,1,80,55,25,1};
    song.feel[7]=(Feel){QUAD_RATE,0,20,30};
    song.feel[0]=(Feel){TRIPLET_RATE,75,5,15};
    char error[96];
    assert(song_save(&song,"build/rhythm.tfly"));
    assert(song_load(&other,"build/rhythm.tfly",error,sizeof error));
    assert(!memcmp(&song,&other,sizeof song));
    const char *bad[]={"#tf-rhythm 4 3 0 0 0 0 0 0","#tf-rhythm 6 0 0 0 0 0 0 0",
        "#tf-rhythm 0 0 76 0 0 0 0 0","#tf-feel 8 0 0 0 0","#tf-feel 0 6 0 0 0",
        "#tf-feel 0 0 -2 0 0","#tf-feel 0 0 0 21 0","#tf-feel 0 0 0 0 31"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("build/rhythm-bad.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 0 1\n%s\nend\n",bad[i]);
        fclose(f);
        assert(!song_load(&other,"build/rhythm-bad.tfly",error,sizeof error));
        assert(!memcmp(&song,&other,sizeof song));
    }
    puts("Rhythm tags, disabled tracks, invalid ranges and transactional read passed");
}

int main(void) {
    swing();
    meter();
    click();
    click_audio();
    count_in();
    jam_click();
    speeds();
    clips();
    humanize();
    generators();
    format();
}
