// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_BOW_TEXTURE_H
#define TUMBLEFLY_BOW_TEXTURE_H
#include "../src/engine/presets.h"

// M56 group exercise. Two solo lanes, two desks, viola, both basses,
// four notes on the quill. Leave a silent third bar for the releases.
static void bow_texture(Song *s) {
    static const int patch[]={SOLO_VIOLIN,VIOLIN_SECTION,VIOLIN_SECTION,VIOLA,CELLO,HARPSICHORD_DOUBLE,VIOLONE};
    static const int root[]={72,67,60,55,43,48}, lanes[]={2,1,1,1,2,4};
    static const int pan[]={0,-30,28,-12,9,16};
    static const int turn[]={0,0,0,0,2,3,5,7,7,5,3,2,0,2,3,0};
    song_init(s);
    s->enabled=63;
    s->seed=5601;
    s->tuning=tuning_builtin(VALLOTTI,415);
    for (int t=0; t<7; t++) s->instrument[t]=preset_sound(patch[t]);
    for (int t=0; t<6; t++) {
        s->volume[t]=t ? 38 : 62;
        s->send[t][1]=16;
        s->instrument[t].param[PAN]=pan[t];
        s->order[0][t]=t;
        for (int i=0; i<3; i++) s->chain[t][i]=3*t+i;
        for (int k=0; k<lanes[t]; k++) for (int i=0; i<=24; i++) {
            if ((i>15 && i!=16 && i!=24) || (t==5 && i%4)) continue;
            int key=root[t]+turn[i%16]+(t==4 ? -12*k : t==5 ? (int[]){0,4,7,12}[k] : k*7);
            int gate=i>=16 ? 36 : t==5 ? 20 : 4;
            s->phrase[3*t+i/16][i%16][k]=make_step(key,t==4 && k ? 6 : t,i%4 ? 75 : 90,GATE,gate,0);
        }
    }
}
#endif
