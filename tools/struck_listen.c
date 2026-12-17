// SPDX-License-Identifier: GPL-3.0-or-later
#define STUDY_DIR "build/m56c"
#define METER_SECONDS 43
#include "study.h"
#include "bright_calls.h"
#include "winter_opening.h"

static const int turn[]={0,0,0,0,2,3,5,7,7,5,3,2,0,2,3,0};

static Instrument probe(int id) {
    if (id==FORTEPIANO) return preset_sound(CLAVICHORD);
    if (id==GRAND) return preset_sound(KEYS);
    if (id==HARP) return preset_sound(31);
    if (id==CELESTA || id==GLOCKENSPIEL) return preset_sound(id==CELESTA ? 35 : 36);
    Instrument a;
    if (id==TIMPANI) {
        a=preset_sound(96); // Palm drum
        a.param[TENSION]=50;
        a.param[STRIKE]=95;
        a.param[SKIN_DAMP]=10;
        a.param[RELEASE]=680;
        a.param[TRIM]=0;
    } else if (id==ARCHLUTE) {
        a=preset_sound(30);
        a.piece.amount=22;
    } else if (id==MANDOLIN || id==THEORBO) {
        a=preset_sound(id==MANDOLIN ? HARPSICHORD_DOUBLE : LUTE);
        a.piece.detail=100;
        if (id==MANDOLIN) a.param[PICK]=10;
        else a.piece.amount=18;
    } else {
        a=preset_sound(id);
        a.param[GAIN]=preset[27].core[GAIN]; // Chapel with the same stops
    }
    return a;
}

static void comparisons(void) {
    static const char *const names[]={"timp","roll","forte","grand","mandolin","theorbo","archlute",
        "harp","gedackt","principal","two","organ","celesta","glock"};
    static const int ids[]={TIMPANI,TIMPANI,FORTEPIANO,GRAND,MANDOLIN,THEORBO,ARCHLUTE,HARP,
        GEDACKT,PRINCIPAL,FIFTEENTH,PLENUM,CELESTA,GLOCKENSPIEL};
    static const int roots[]={41,41,60,60,67,43,55,60,60,60,60,60,72,84};
    for (int j=0; j<14; j++) for (int b=0; b<2; b++) {
        grid(1,3,120);
        int id=ids[j];
        s.instrument[0]=b ? preset_sound(id) : probe(id);
        for (int i=0; i<=24; i++) if (i<=16 || i==24) {
            int step=id==TIMPANI ? (i/8%2)*7 : turn[i%16];
            int lane=j==1 ? i%4 : 0;
            cell(0,i,lane,roots[j]+step,0,i%4 ? 75 : 90,i<16 ? 4 : 36,0);
            if (i<16 && (id==MANDOLIN || j==1)) s.rule[0][i][lane].hits=2;
        }
        char name[32];
        snprintf(name,sizeof name,"%s-%c",names[j],'A'+b);
        write_take(name,5,true);
    }
}

static void rolls(int bpm) {
    grid(1,5,bpm);
    s.volume[0]=bpm==76 ? 54 : 43;
    s.instrument[0]=preset_sound(TIMPANI);
    s.instrument[1]=s.instrument[0];
    s.instrument[1].param[RELEASE]=18;
    s.instrument[2]=preset_sound(TIMPANI_SOFT);
    s.instrument[3]=preset_sound(TIMPANI_HARD);
    for (int i=0; i<4; i++) cell(0,4*i,0,41,2+i%2,79,18,0);
    for (int bar=1; bar<=3; bar++) for (int i=0; i<14; i++) {
        int lane=i%2, level=42+7*(i<7 ? i : 13-i);
        cell(0,16*bar+i,lane,bar==2 ? 48 : 41,bar==3,bar==3 ? 44+3*i : level,3,0);
        s.rule[bar][i][lane]=(StepRule){.hits=bar==1 ? 2 : 3,
            .ramp=i<7 || bar==3 ? RAMP_UP : RAMP_DOWN};
    }
    write_take(bpm==76 ? "roll-76" : "roll-156",bpm==76 ? 14 : 7,true);
}

static void piano(int id) {
    grid(1,5,120);
    s.instrument[0]=preset_sound(id);
    s.volume[0]=62;
    for (int i=0; i<3; i++) cell(0,5*i,0,64,0,40+30*i,24,0);
    for (int i=0; i<8; i++) cell(0,16+i,0,64,0,51+6*i,4,0);
    for (int i=0; i<2; i++) for (int j=0; j<2; j++)
        cell(0,24+4*i,j,33+7*i+12*j,0,78,22,0);
    for (int i=0; i<2; i++) for (int k=0; k<6; k++) {
        int key=(int[]){45,52,60,64,69,76}[k];
        cell(0,32+16*i+2*k,k,key,0,72,i ? 0 : 9,0);
        if (i) s.phrase[3][14][k]=make_step(OFF,0,0,NONE,0,0);
    }
    write_take(id==GRAND ? "grand-touch" : "forte-touch",9,true);
}

static void plucked(void) {
    grid(1,4,120);
    s.instrument[0]=preset_sound(MANDOLIN);
    for (int i=0; i<48; i++) {
        int key=(int[]){67,74,76,79,81,79,76,74,72,71,69,67}[i/4];
        cell(0,i,0,key,0,62+6*(i%4),3,0);
        s.rule[i/16][i%16][0].hits=i<16 ? 0 : i<32 ? 2 : 3;
    }
    write_take("tremolo",7,true);
    for (int id=THEORBO; id<=HARP; id++) {
        grid(1,4,120);
        s.volume[0]=55;
        s.instrument[0]=preset_sound(id);
        for (int i=0; i<12; i++) {
            int bass=(int[]){36,43,48,40,41,36,38,43,48,52,55,60}[i];
            cell(0,2*i,i%3,bass,0,78,32,0);
        }
        for (int i=0; i<2; i++) for (int k=0; k<6; k++)
            cell(0,24+12*i+k,k,(int[]){48,55,60,64,67,72}[k],0,70,i ? 60 : 5,0);
        write_take(id==THEORBO ? "theorbo-line" : id==ARCHLUTE ? "archlute-line" : "harp-sweep",7,true);
    }
}

static void ranks_and_bars(void) {
    grid(1,5,120);
    for (int i=0; i<4; i++) {
        s.instrument[i]=preset_sound(GEDACKT+i);
        for (int j=0; j<4; j++) cell(0,16*i+2*j,0,(int[]){36,60,72,96}[j],i,69,10,0);
        for (int j=0; j<4; j++) cell(0,16*i+8,j,(int[]){36,60,64,67}[j],i,69,38,0);
    }
    write_take("ranks",9,true);
    for (int id=CELESTA; id<=GLOCKENSPIEL; id++) {
        grid(1,7,120);
        s.volume[0]=42;
        s.instrument[0]=preset_sound(id);
        for (int j=0; j<3; j++) for (int k=0; k<=24; k++)
            cell(0,32*j+k,k%2,60+2*k,0,40+30*j,8,0);
        write_take(id==CELESTA ? "celesta-line" : "glock-line",13,true);
    }
}

static void bass(void) {
    for (int full=0; full<2; full++) for (int organ=0; organ<2; organ++) {
        winter_opening();
        s.root=53;
        s.scale=MINOR;
        if (!full) {
            s.enabled=organ ? 48 : 32;
            if (!organ) s.volume[5]=74;
        }
        if (organ) {
            s.instrument[5]=preset_sound(GEDACKT);
            s.instrument[5].param[PAN]=17;
        }
        for (int t=0; t<6; t++) s.source[t].param[PATCH_ID]=t;
        for (int i=0; i<64; i++) {
            Step a=s.phrase[s.chain[5][i/8]][2*(i%8)][0];
            assert(a.note==(i/8==4 ? 52 : 53));
        }
        write_take(full ? (organ ? "winter-organ" : "winter-quill") :
                   (organ ? "bass-organ-cello" : "bass-quill"),26,true);
        assert(e.serial==(unsigned)(full ? 312 : organ ? 128 : 64));
    }
}

int main(void) {
    puts("take\tseconds\tpeak_dBFS\tfull_LUFS\tHP150_LUFS\tstarts\tpeak_lanes");
    calls_pair(&s);
    write_take("bright-calls",43,true);
    bass();
    rolls(76);
    rolls(156);
    piano(FORTEPIANO);
    piano(GRAND);
    plucked();
    ranks_and_bars();
    comparisons();
}
