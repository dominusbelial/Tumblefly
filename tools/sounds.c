// SPDX-License-Identifier: GPL-3.0-or-later
// Rebuild with gcc -O2 tools/sounds.c src/engine/*.c -lm -o build/sounds
// Run build/sounds > app/songs/sounds.tfly
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>

static Song song;

static void patch(int id, const char *name) {
    for (int i=0; i<PRESETS; i++) if (!strcmp(preset[i].name,name)) {
        song.instrument[id]=preset_sound(i);
        return;
    }
    assert(0);
}

static void hit(int track, int bar, int step, int lane, int id, int note, int level, int gate) {
    int phrase=song.chain[track][bar];
    song.phrase[phrase][step][lane]=make_step(note,id,level,gate ? GATE : NONE,gate,0);
}

int main(void) {
    song_init(&song);
    song.root=50;
    song.scale=HIRAJOSHI;
    song.bpm=106;
    const char *name[]={"Koto","Hill bell","Clay kick","Palm bass","Porch keys","Warm mist",
                        "Frost dust","Ember","Ash snare","Shut hat","Open hat","Stick rim","Ember tom"};
    const int level[]={64,62,63,68,48,55,48,52};
    for (int i=0; i<13; i++) patch(i,name[i]);
    for (int t=0; t<TRACKS; t++) {
        song.volume[t]=level[t];
        song.source[t].param[PATCH_ID]=t;
        song.order[0][t]=t;
        for (int j=0; j<8; j++) song.chain[t][j]=8*t+j;
        song.send[t][0]=t<2 ? 26 : t==7 ? 21 : 0;
        song.send[t][1]=t==2 || t==3 ? 4 : 37;
    }
    song.lfo[0][SYNC_STEPS]=32;
    song.lfo[1][SHAPE]=LFO_TRIANGLE;
    song.lfo[1][SYNC_STEPS]=12;
    song.mod[0][TARGET]=7; song.mod[0][DEST]=MOD_POSITION; song.mod[0][AMOUNT]=49;
    song.mod[1][FROM]=1; song.mod[1][TARGET]=6; song.mod[1][DEST]=MOD_GRAIN_POS; song.mod[1][AMOUNT]=32;
    // Two answers to the opening figure. Let the last bell ring into the repeat.
    const int chord[][3]={{50,53,57},{46,50,53},{53,57,64},{45,52,58}};
    const int progression[]={0,1,2,3,0,2,1,0};
    const int answer[][4]={{69,70,69,65},{62,65,64,62},{76,74,69,65},{64,65,58,57}};
    for (int j=0; j<8; j++) {
        const int *c=chord[progression[j]], *mel=answer[j%4];
        int end=j==7;
        for (int i=0; i<(end ? 3 : 6); i++) {
            const int time[]={0,3,6,8,11,14}, degree[]={0,2,1,0,2,1};
            hit(0,j,time[i],i%3,0,c[degree[i]]+12*(i==3),j<4 ? 89-i*4 : 54,14);
        }
        if (j<4 || end) {
            hit(1,j,2,0,1,end ? 74 : mel[0],94,32);
            if (!end) for (int i=1; i<4; i++) hit(1,j,4+3*i,i,1,mel[i],79,19);
        }
        if (j>=1) {
            hit(3,j,0,0,3,c[0]-12,96,37);
            if (!end) {
                hit(3,j,7,0,3,c[0],75,11);
                hit(3,j,10,0,3,c[0]-12,92,28);
            }
        }
        if (j>=2) {
            hit(2,j,0,0,2,60,94,0);
            if (!end) {
                hit(2,j,10,0,2,60,84,0);
                for (int i=0; i<16; i+=2) {
                    if (i%8==4) hit(2,j,i,1,j<4 ? 11 : 8,60,72,0);
                    hit(2,j,i,2,i==14 && j%2 ? 10 : 9,60,i%4 ? 61 : 33,0);
                }
                if (j==3 || j==6) for (int i=0; i<3; i++) hit(2,j,13+i,3,12,64-3*i,65+i*9,0);
            }
        }
        if (j>=2 && !end) for (int i=0; i<3; i++) {
            hit(4,j,5,i,4,c[i]+12,58,14);
            hit(4,j,12,i,4,c[i]+12,64,13);
        }
        if (j>=4 || j==1) for (int i=0; i<3; i++) hit(5,j,0,i,5,c[i],68,end ? 41 : 80);
        if (j==1 || j==3 || j==6) hit(6,j,11,0,6,57,86,26);
        if (j>=4 && !end) {
            for (int i=0; i<4; i++) hit(7,j,1+3*i,0,7,mel[i],79,15);
            hit(7,j,14,0,7,mel[3]+12,65,9);
        }
    }
    if (!song_save(&song,"build/sounds.tfly")) return 1;
    FILE *in=fopen("build/sounds.tfly","r");
    if (!in) return 1;
    fputs("# SPDX-License-Identifier: GPL-3.0-or-later\n",stdout);
    for (int c; (c=fgetc(in))!=EOF;) putchar(c);
    return ferror(in) || ferror(stdout);
}
