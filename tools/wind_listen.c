// SPDX-License-Identifier: GPL-3.0-or-later
// Share the exact factory meter and pre-quantization buffer.
#define main levels_main
#include "levels.c"
#undef main
#include "bright_calls.h"
#include <assert.h>

static void grid(int tracks, int bars, int bpm) {
    reset();
    s.enabled=(1<<tracks)-1;
    s.seed=5601;
    s.tuning=tuning_builtin(VALLOTTI,415);
    s.bpm=bpm;
    for (int t=0; t<tracks; t++) {
        s.order[0][t]=t;
        for (int i=0; i<bars; i++) s.chain[t][i]=t*STEPS+i;
    }
}

static void cell(int t, int pos, int lane, int key, int patch, int level, int gate, int offset) {
    Step *a=&s.phrase[t*STEPS+pos/STEPS][pos%STEPS][lane];
    assert(a->note==EMPTY);
    *a=make_step(key,patch,level,GATE,gate,offset);
}

static void pressure(int rate) {
    s.lfo[0][HZ100]=rate;
    s.lfo[0][SYNC_STEPS]=0;
    s.lfo[0][SHAPE]=LFO_SINE;
    s.mod[0][DEST]=MOD_BRIGHT;
    s.mod[0][AMOUNT]=100;
}

static void write_take(const char *name, int seconds, bool save) {
    char path[128];
    if (save) {
        snprintf(path,sizeof path,"build/m56b/%s.tfly",name);
        assert(song_save(&s,path));
        char error[128];
        assert(song_load(&s,path,error,sizeof error));
    }
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int n=seconds*RATE, peak=0;
    assert(n<=MAX_FRAMES);
    for (int i=0; i<n; i+=256) {
        engine_render(&e,out+2*i,n-i>256 ? 256 : n-i);
        int count=0;
        for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) count+=!!e.voice[t][k].stage;
        if (count>peak) peak=count;
    }
    Level l=measure(n,0,n);
    assert(isfinite(l.full) && l.peak<0 && !e.steals && !e.bus.master.reduction);
    static int16_t pcm[2*MAX_FRAMES];
    for (int i=0; i<2*n; i++) pcm[i]=out[i]*32767;
    snprintf(path,sizeof path,"build/m56b/%s.wav",name);
    remove(path);
    assert(sample_save(&(Sample){RATE,2,n,pcm},path));
    printf("%s\t%d\t%.2f\t%.2f\t%.2f\t%llu\t%d\n",name,seconds,l.peak,l.full,l.small,
           (unsigned long long)e.serial,peak);
}

#include "wind_ranges.h"
static const char *const names[]={"flautino","alto","traverso","flute","piccolo","oboe",
    "bassoon","clarinet","contra","clarino","horn","valve-t","valve-h","bone"};
static const int roots[]={84,72,67,72,84,67,46,60,34,72,48,65,53,46};

static Instrument previous(int id) {
    static const int legacy[]={81,79,80,79,81,20,REED,LEAD,REED,66,67,66,67,70};
    Instrument a=preset_sound(legacy[id-SOPRANINO]);
    int *p=a.param;
    switch (id) {
    case SOPRANINO: p[BREATH]=18; p[OVERBLOW]=32; break;
    case ALTO_RECORDER: p[BREATH]=10; p[OVERBLOW]=12; p[ATTACK]=11; break;
    case TRAVERSO: p[BREATH]=44; p[OVERBLOW]=9; p[FILTER_TYPE]=LP; p[CUTOFF]=3300; break;
    case OBOE: p[BAR2]=65; p[BAR3]=83; p[KEY_CLICK]=p[ROTARY]=0; break;
    case CONTRABASSOON: case BASSOON: p[CUTOFF]=1450; p[SUSTAIN]=75; break;
    case CLARINET: p[WIDTH]=50; p[CUTOFF]=2100; break;
    }
    if (id>=NATURAL_TRUMPET) {
        p[SECTION_SPREAD]=p[CHORUS]=0;
        p[ATTACK]=id==TRUMPET || id==NATURAL_TRUMPET ? 6 : 21;
        p[RELEASE]=90;
        if (id==TRUMPET || id==HORN) p[CUTOFF]+=800;
    }
    return a;
}

static void studies(int id) {
    int index=id-SOPRANINO, root=roots[index];
    char name[48];
    const int turn[]={0,0,0,0,2,3,5,7,7,5,3,2,0,2,3,0};
    const int call[]={0,0,0,0,4,7,12,7,7,12,7,4,0,4,7,0};
    const int *line=id==NATURAL_TRUMPET || id==NATURAL_HORN ? call : turn;
    for (int b=0; b<2; b++) {
        grid(1,3,120);
        s.instrument[0]=b ? preset_sound(id) : previous(id);
        for (int i=0; i<=24; i++) if (i<=16 || i==24)
            cell(0,i,0,root+line[i%16],0,i%4 ? 75 : 90,i<16 ? 4 : 36,0);
        snprintf(name,sizeof name,"%s-%c",names[index],'A'+b);
        write_take(name,5,true);
    }
    grid(1,6,120);
    s.instrument[0]=s.instrument[1]=preset_sound(id);
    s.instrument[1].orch.value[WIND_LINK]=SLURRED;
    int low=wind_ranges[index][0], high=wind_ranges[index][1];
    for (int i=0; i<16; i++) {
        cell(0,2*i,0,low+(high-low)*i/15,0,78,10,0);
        cell(0,32+i,0,root+line[i],0,80,4,0);
        cell(0,48+i,0,root+line[i],!!i,80,i<15 ? 7 : 5,0);
    }
    cell(0,64,0,root,0,63,112,0);
    for (int i=65; i<=80; i++)
        s.phrase[i/16][i%16][0]=make_step(EMPTY,0,0,VOLUME,i<73 ? 1 : 255,0);
    pressure(50);
    snprintf(name,sizeof name,"%s-line",names[index]);
    write_take(name,11,true);
}

static void details(void) {
    grid(3,4,120);
    for (int t=0; t<3; t++) {
        s.instrument[t]=preset_sound((int[]){ALTO_RECORDER,OBOE,NATURAL_TRUMPET}[t]);
        s.instrument[t].param[PAN]=(int[]){-45,43,0}[t];
        s.volume[t]=52;
        s.source[t].param[PATCH_ID]=t;
        for (int i=0; i<8; i++) {
            int key=(int[]){65,69,72,77,72,69,72,65}[i];
            cell(t,16*t+2*i,0,key,t,74,10,0);
            cell(t,48+2*i,0,(int[][8]){{77,76,74,72,70,69,67,65},
                {69,67,65,64,62,65,64,65},{65,72,69,72,77,72,72,77}}[t][i],t,71,10,0);
        }
    }
    write_take("trio",8,true);
    grid(1,3,120);
    s.instrument[0]=preset_sound(NATURAL_TRUMPET);
    s.instrument[1]=preset_sound(NATURAL_HORN);
    for (int i=0; i<8; i++) {
        int key=(int[]){65,69,72,77,72,69,72,65}[i];
        cell(0,2*i,0,key,0,78,9,0);
        cell(0,16+2*i,0,key-12,1,52,11,0);
    }
    write_take("reply",5,true);
    grid(1,3,120);
    s.instrument[0]=s.instrument[1]=preset_sound(TROMBONE);
    s.instrument[1].orch.value[WIND_LINK]=SLURRED;
    s.instrument[1].orch.value[WIND_EXTRA]=100;
    for (int i=0; i<5; i++) cell(0,i*5,0,i%2 ? 53 : 46,!!i,82,i==4 ? 48 : 31,0);
    for (int i=21; i<=26; i++) s.phrase[1][i-16][0]=make_step(EMPTY,0,0,PITCH,12,0);
    write_take("gliss",5,true);
    grid(1,3,120);
    s.instrument[0]=s.instrument[1]=preset_sound(CLARINET);
    s.instrument[1].orch.value[WIND_LINK]=SLURRED;
    for (int i=0; i<=24; i++) cell(0,i,0,62+(i>12 ? 24-i : i),!!i,80,i==24 ? 32 : 7,0);
    write_take("break",5,true);
    grid(1,3,120);
    s.instrument[0]=preset_sound(BASSOON);
    for (int i=0; i<32; i++) cell(0,i,0,34+(int[]){0,12,7,12,4,12,7,12}[i%8],0,i%4 ? 68 : 85,2,0);
    write_take("staccato",5,true);
}

int main(void) {
    puts("take\tseconds\tpeak_dBFS\tfull_LUFS\tHP150_LUFS\tstarts\tpeak_lanes");
    bright_calls(&s);
    write_take("bright-calls",23,true);
    for (int id=SOPRANINO; id<PRESETS; id++) studies(id);
    details();
}
