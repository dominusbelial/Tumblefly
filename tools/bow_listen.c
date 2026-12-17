// SPDX-License-Identifier: GPL-3.0-or-later
// Share the exact factory meter and pre-quantization buffer.
#define main levels_main
#include "levels.c"
#undef main
#include "bow_texture.h"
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
    assert(a->field[NOTE]==EMPTY);
    *a=(Step){{key,patch,level,GATE,gate,offset}};
}

static void pressure(int rate, bool pitch) {
    s.lfo[0][HZ100]=rate;
    s.lfo[0][SYNC_STEPS]=0;
    s.lfo[0][SHAPE]=LFO_SINE;
    s.mod[0][DEST]=pitch ? MOD_PITCH : MOD_BRIGHT;
    s.mod[0][AMOUNT]=pitch ? 1 : 100;
}

static void write_take(const char *name, int seconds, bool save) {
    char path[128];
    if (save) {
        snprintf(path,sizeof path,"build/m56a/%s.tfly",name);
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
    assert(isfinite(l.full) && l.peak<0 && !e.steals);
    static int16_t pcm[2*MAX_FRAMES];
    for (int i=0; i<2*n; i++) pcm[i]=out[i]*32767;
    snprintf(path,sizeof path,"build/m56a/%s.wav",name);
    remove(path);
    assert(sample_save(&(Sample){RATE,2,n,pcm},path));
    printf("%s\t%d\t%.2f\t%.2f\t%.2f\t%llu\t%d\n",name,seconds,l.peak,l.full,l.small,
           (unsigned long long)e.serial,peak);
}

enum { STOCK, RESIN, SOLO, BOUNCE, SLUR, DOUBLE, TRILL, VIB, PRESS, AMP, TUTTI,
       ALTO, TENOR, LOW, AMORE, PIZZ, GROUP };
static Instrument old(int index) {
    if (index==PIZZ) {
        Instrument a=preset_sound(57);
        a.param[GAIN]=99;
        return a;
    }
    Instrument a=preset_sound(index==STOCK || index==ALTO || index==AMORE ? 52 :
                              index==TENOR || index==LOW ? 53 : 55);
    int *p=a.param;
    if (index==ALTO || index==AMORE) {
        p[ATTACK]=9;
        p[RELEASE]=index==AMORE ? 880 : 60;
    } else if (index==TENOR || index==LOW) {
        p[ATTACK]=12;
        p[RELEASE]=85;
        p[CUTOFF]=index==LOW ? 820 : 1700;
    } else if (index>=SOLO) {
        p[ATTACK]=index==BOUNCE ? 2 : 5;
        p[RELEASE]=index==BOUNCE ? 16 : 38;
        p[SECTION_SPREAD]=index==TUTTI ? 32 : 0;
        p[CHORUS]=index==TUTTI ? 14 : 0;
        p[BITE]=75;
        p[FILTER_TYPE]=LP;
        p[CUTOFF]=3200;
    }
    return a;
}

// Reconstruct the M56 probes from the original recipes. Only the linked
// cases require a change to note data (one tick of overlap).
static void probes(void) {
    static const char *const names[]={"stock","rosin","solo","bounce","slur","double","trill","vib",
        "pressure","amp","tutti","viola","cello","violone","amore","pizz","group"};
    static const int patch[]={VIOLIN_SECTION,SOLO_VIOLIN,SOLO_VIOLIN,VIOLIN_SPICCATO,SOLO_VIOLIN,
        SOLO_VIOLIN,SOLO_VIOLIN,SOLO_VIOLIN,SOLO_VIOLIN,SOLO_VIOLIN,VIOLIN_SECTION,VIOLA,CELLO,VIOLONE,VIOLA_AMORE,57};
    static const int turn[]={0,0,0,0,2,3,5,7,7,5,3,2,0,2,3,0};
    for (int test=0; test<=GROUP; test++) for (int b=0; b<2; b++) {
        if (test==GROUP) {
            bow_texture(&s);
            if (!b) for (int i=0; i<7; i++) if (i!=5) {
                int pan=s.instrument[i].param[PAN];
                s.instrument[i]=old((int[]){SOLO,TUTTI,TUTTI,ALTO,TENOR,0,LOW}[i]);
                s.instrument[i].param[PAN]=pan;
            }
        } else {
            grid(1,3,120);
            s.instrument[0]=b ? preset_sound(patch[test]) : old(test);
            if (test==AMP) s.amp[0]=amp_preset[matching_amp(GLASS_CLEAN)];
            if (test==VIB || test==PRESS) pressure(550,test==VIB);
            if (test==AMORE && !b) s.send[0][1]=40;
            if (b && (test==TRILL || test==SLUR)) s.instrument[1]=preset_sound(VIOLIN_LEGATO);
            int root=test<ALTO ? 72 : (int[]){55,43,31,62,72}[test-ALTO];
            for (int i=0; i<=24; i++) {
                if (i>15 && i!=16 && i!=24) continue;
                int gate=i>=16 ? 36 : test==BOUNCE ? 2 : test==SLUR ? 6+b : 4;
                int key=root+turn[i%16];
                if (test==TRILL && i<16) {
                    cell(0,i,1,root+2,b,76,3+b,3);
                    key=root;
                    gate=3+b;
                }
                int linked=b && i && i<=16 && (test==TRILL || test==SLUR);
                cell(0,i,0,key,linked,i%4 ? 75 : 90,gate,0);
                if (test==DOUBLE) cell(0,i,2,key+7,0,i%4 ? 75 : 90,gate,0);
            }
        }
        char name[48];
        snprintf(name,sizeof name,"%s-%c",names[test],'A'+b);
        write_take(name,5,b && test==GROUP);
    }
}

static void line(bool desk) {
    grid(1,5,120);
    for (int i=0; i<STROKES; i++) {
        s.instrument[i]=preset_sound(desk ? VIOLIN_SECTION : SOLO_VIOLIN+i);
        s.instrument[i].orch.value[STROKE]=i;
    }
    static const int key[]={72,72,74,75,77,79,80,77,75,74,72,70,68,70,72,74};
    for (int i=0; i<16; i++) {
        int stroke=i<8 ? DETACHE : i<12 ? SPICCATO : SAUTILLE;
        cell(0,i,0,key[i],stroke,i%4 ? 76 : 92,i<8 ? 4 : 2,0);
        cell(0,i+16,0,key[i],i%8 ? LEGATO : DETACHE,84,i%8==7 ? 5 : 7,0);
    }
    for (int i=32; i<40; i++) {
        cell(0,i,0,75,i==32 ? DETACHE : LEGATO,80,4,0);
        cell(0,i,1,77,LEGATO,79,i==39 ? 2 : 4,3);
    }
    for (int i=40; i<48; i++) for (int k=0; k<2; k++)
        cell(0,i,2*k,key[i%16]+7*k,i<44 ? DETACHE : BRIDGE,70,4,0);
    cell(0,48,0,77,DETACHE,90,84,0);
    pressure(35,false);
    write_take(desk ? "section-line" : "solo-line",9,true);
}

// RV 297 I, Le Cène plate 520, first eight bars, repeated eighths.
// Each pair of numbers is the pitch for beats 1-2 and 3-4. The print
// shares the last line between organ and cello. See CREDITS.
static void winter(void) {
    static const int part[][16]={
        { 0, 0, 0, 0, 0, 0,82,82,82,82,80,80,74,74,75,75}, // principale p14
        { 0, 0, 0, 0, 0, 0,82,82,82,82,80,80,74,74,75,75}, // primo p12
        { 0, 0, 0, 0,74,74,74,74,74,74,72,72,70,70,72,72}, // secondo p12
        { 0, 0,67,67,67,67,67,67,67,67,68,65,65,65,69,69}, // alto p8
        {53,53,53,53,53,53,53,53,52,52,53,53,53,53,53,53}  // basso p9
    };
    grid(6,9,76);
    for (int t=0; t<6; t++) {
        s.instrument[t]=preset_sound((int[]){VIOLIN_BRIDGE,VIOLIN_SECTION,VIOLIN_SECTION,VIOLA,CELLO,HARPSICHORD}[t]);
        s.instrument[t].param[PAN]=(int[]){0,-32,30,-13,9,17}[t];
        s.volume[t]=(int[]){59,43,50,54,56,29}[t];
        s.send[t][1]=16;
        for (int i=0; i<64; i++) {
            int key=part[t==5 ? 4 : t][i/4];
            if (key) cell(t,2*i,0,key,t,(i%2 ? 64 : 77)+i/8,i%2 ? 6 : 8,0);
        }
    }
    write_take("winter-I-1-8",26,true);
    assert(e.serial==312);
}

// Original two-bar E-flat exercise, not a transcription of the Largo.
static void rain(void) {
    grid(6,3,40);
    int patch[]={SOLO_VIOLIN,57,57,VIOLA,CELLO,HARPSICHORD,VIOLIN_LEGATO};
    for (int t=0; t<7; t++) {
        s.instrument[t]=preset_sound(patch[t]);
        if (t==6) break;
        s.instrument[t].param[PAN]=(int[]){0,-34,32,-9,6,14}[t];
        s.volume[t]=(int[]){77,25,24,24,27,16}[t];
        s.send[t][1]=23;
    }
    pressure(24,false);
    for (int i=0; i<8; i++) {
        cell(0,4*i,0,(int[]){79,82,80,79,77,74,75,79}[i],i%4 ? 6 : 0,88,i%4==3 ? 22 : 25,0);
        cell(4,4*i,0,i==4 || i==5 ? 46 : 51,4,64,16,0);
        if (!(i%2)) cell(5,4*i,0,i==4 ? 46 : 51,5,65,25,0);
        for (int k=0; k<2; k++) {
            cell(1,4*i+2*k,0,(int[]){70,67,70,75,68,65,67,70}[i],1,67,4,0);
            cell(2,4*i+2*k+1,0,(int[]){63,58,63,67,62,58,63,58}[i],2,65,4,0);
        }
    }
    cell(3,0,0,58,3,67,188,0);
    write_take("rain-II",13,true);
}

int main(void) {
    puts("take\tseconds\tpeak\tfull\tHP150\tevents\tvoices");
    probes();
    for (int i=0; i<2; i++) {
        grid(1,3,120);
        s.instrument[0]=preset_sound(VIOLA_AMORE);
        if (!i) s.instrument[0].orch.value[BOW_RING]=0;
        for (int j=0; j<4; j++) cell(0,j*8,0,(int[]){62,63,69,70}[j],0,80,19,0);
        write_take(i ? "open-on" : "open-off",5,false);
    }
    line(false);
    line(true);
    winter();
    rain();
    return 0;
}
