// SPDX-License-Identifier: GPL-3.0-or-later
// Eight one-second bars. All links and strings are ordinary Tracker cells.
#include "../src/engine/presets.h"
static void llanos_grid(Song *song, int tracks) {
    song_init(song);
    song->bpm=180;
    song->rhythm.meter=THREE_FOUR;
    song->enabled=(1<<tracks)-1;
    song->seed=6701;
    for (int t=0; t<tracks; t++) {
        song->order[0][t]=t;
        for (int i=0; i<6; i++) song->chain[t][i]=t*STEPS+i;
    }
}

static void llanos_cell(Song *song, int t, int pos, int k, int note, int inst, int level, int gate) {
    song->phrase[t*STEPS+pos/STEPS][pos%STEPS][k]=make_step(note,inst,level,GATE,gate,0);
}

static void strings(Song *song, int t, int pos, int inst, int shape, int ms, bool up, bool stop, bool palm) {
    int notes[4];
    shape_notes(song->instrument[inst].fret,shape,notes,NULL);
    for (int k=0; k<4; k++) llanos_cell(song,t,pos,k,notes[k],inst,stop ? 84 : up ? 50 : 62,stop ? 2 : 8);
    if (ms) song->strum[t*STEPS+pos/STEPS][pos%STEPS]=ms|up*STRUM_UP|(palm && stop)*STRUM_STOP;
}

static inline void llanos_study(Song *song, bool derecho) {
    llanos_grid(song,6);
    const int ids[]={ARPA,CUATRO,MARACAS,BAJO,ARPA,BANDOLA,TIPLE};
    for (int i=0; i<7; i++) song->instrument[i]=preset_sound(ids[i]);
    song->instrument[4].param[TRIM]=4;
    song->instrument[4].snap=86;
    song->instrument[5].snap=70;
    for (int t=0; t<6; t++) song->volume[t]=(int[]){45,23,45,40,36,46}[t];
    const int roots[]={38,43,33,38,38,43,33,38}, shapes[]={0,1,2,0,3,4,2,0};
    const int lead[][6]={{74,78,81,78,76,74},{71,74,79,83,81,79},
        {76,79,81,85,83,79},{78,76,74,69,73,74},{77,81,77,76,74,69},
        {67,70,74,79,77,74},{73,76,79,81,79,76},{78,81,78,76,74,74}};
    for (int b=0; b<8; b++) {
        int pos=b*12;
        for (int i=0; i<6; i++) {
            bool stop=i%3==(derecho ? 0 : 2);
            int j=pos+2*i;
            strings(song,1,j,b>=4 && b<7 ? 6 : 1,shapes[b],9,i&1,stop,true);
            if (b==7) {
                if (!i) llanos_cell(song,2,j,0,66,2,67,62);
                if (stop) llanos_cell(song,2,j,1,65,2,94,5);
            } else llanos_cell(song,2,j,stop,stop ? 65 : 60+i%2,2,stop ? 94 : 66,5);
            if (b==4 || b==5)
                llanos_cell(song,5,j,i%2,lead[b][i]-12,5,i%2 ? 97 : 74,i%2 ? 4 : 9);
            else if (b!=3 && (b!=7 || i<5))
                llanos_cell(song,0,j,i%3,lead[b][i],0,i%3 ? 69 : 84,15);
        }
        llanos_cell(song,3,pos+(derecho ? 4 : 0),0,roots[b],3,80,15);
        llanos_cell(song,3,pos+8,0,roots[b]-5,3,72,12);
        if (b==3 || b==7) for (int i=0; i<4; i++)
            llanos_cell(song,4,pos+3*i,i%2,(int[]){38,45,50,38}[i],4,i%2 ? 76 : 100,12);
    }
}
