// SPDX-License-Identifier: GPL-3.0-or-later
#define STUDY_DIR "build/m67c"
#include "study.h"
#include "llanos.h"

// Twelve one-second bars. Each entrance is exposed before the ensemble.
static void study(void) {
    llanos_grid(&s,6);
    const int ids[]={REQUINTO,ANDINA,FURRUCO,CARRACA,TAMBORA,CLASSICAL_GUITAR,TIPLE};
    for (int i=0; i<7; i++) s.instrument[i]=preset_sound(ids[i]);
    s.instrument[1].snap=65;
    for (int t=0; t<6; t++) {
        s.volume[t]=(int[]){49,45,40,42,40,21}[t];
        for (int i=6; i<9; i++) s.chain[t][i]=t*STEPS+i;
    }
    const int call[][6]={{62,66,69,74,71,69},{67,71,74,79,76,74},
                         {69,73,76,79,76,73},{74,69,66,64,62,62}};
    for (int b=0; b<12; b++) {
        int j=b*12, shape=(int[]){0,1,2,0}[b%4];
        if (b==0 || b==1 || b>=8) {
            int t=b==1 || b==9 || b==11;
            for (int i=0; i<6; i++)
                cell(t,j+2*i,i%2,call[b%4][i],t,i%3 ? 71 : 94,i%3 ? 7 : 12,0);
            if (b==11) strings(&s,0,j+8,0,0,12,false,false,false);
        }
        if (b==2 || b>=6) {
            cell(2,j,0,60,2,91,25,0);
            cell(2,j+8,0,60,2,69,13,0);
        }
        if (b==3 || b>=6) {
            cell(3,j+2,0,60,3,75,6,0);
            cell(3,j+6,1,61,3,b%2 ? 89 : 54,22,0);
        }
        if (b==4 || b>=6) for (int i=0; i<6; i++) {
            int rim=i%3!=0;
            cell(4,j+2*i,rim,60+rim,4,rim ? 60 : 82,rim ? 5 : 15,0);
        }
        if (b>=5) for (int i=0; i<6; i++)
            strings(&s,5,j+2*i,b>=9 ? 6 : 5,shape,9,i&1,i%3==2,true);
    }
    write_take("extras",12,true);
}

int main(void) {
    puts("take\tseconds\tdBFS\tfull\tHP150\tstarts\tlanes");
    study();
    for (int i=0; i<4; i++) {
        grid(1,2,120);
        s.tuning=tuning_builtin(TET,440);
        s.instrument[0]=preset_sound((int[]){REQUINTO,TIPLE,ANDINA,MANDOLIN}[i]);
        for (int k=0; k<8; k++) {
            int note=(int[]){62,67,71,64,71,69,66,62}[k];
            cell(0,k*2,k%2,note,0,85,10,0);
            cell(0,16+k*2,k%2,note,0,85,10,0);
        }
        s.instrument[0].snap=76;
        s.instrument[1]=s.instrument[0];
        s.instrument[1].snap=0;
        for (int j=0; j<8; j++) s.phrase[0][2*j][j%2].instrument=1;
        write_take((const char *[]){"requinto","tiple","andina","mandolin"}[i],4,true);
    }
    for (int id=FURRUCO; id<=TAMBORA; id++) {
        grid(1,3,120);
        s.tuning=tuning_builtin(TET,440);
        s.instrument[0]=preset_sound(id);
        for (int j=0; j<3; j++) {
            int level=40+30*j;
            cell(0,16*j,0,60,0,level,6,0);
            cell(0,16*j+4,0,60,0,level,16,0);
            cell(0,16*j+8,1,61,0,level,41,0);
        }
        write_take((const char *[]){"furruco","carraca","tambora"}[id-FURRUCO],6,true);
    }
    llanos_grid(&s,1);
    s.volume[0]=30;
    s.instrument[0]=preset_sound(ANDINA);
    for (int j=0; j<4; j++) {
        for (int k=0; k<6; k++) cell(0,12*j+2*k,k,54+5*k,0,86,16,0);
        int pos=48+12*j;
        for (int k=0; k<6; k++) cell(0,pos,k,54+5*k,0,72,20,0);
        s.strum[pos/STEPS][pos%STEPS]=16|(j%2 ? STRUM_UP : 0);
    }
    write_take("six",8,true);
    return 0;
}
