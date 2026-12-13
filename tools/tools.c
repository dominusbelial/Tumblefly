// SPDX-License-Identifier: GPL-3.0-or-later
// gcc -O2 tools/tools.c src/engine/*.c -lm -o build/compose
// build/compose > app/songs/tools.tfly
#include "../src/engine/presets.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    static Song song;
    song_init(&song);
    song.enabled=15;
    song.bpm=96;
    song.root=45;
    song.scale=MINOR_PENT;
    song.seed=1867;
    const char *patch[]={"Moon harp","Glass drop","Wood rain","Tide bass"};
    const int type[]={ORRERY,FIREFLIES,LIFE,BUTTERFLY};
    const int level[]={72,50,63,68};
    const int delay[]={27,15,9,0}, room[]={27,44,23,14};
    for (int t=0; t<4; t++) {
        int i=0;
        while (i<PRESETS && strcmp(preset[i].name,patch[t])) i++;
        if (i==PRESETS) return 1;
        song.instrument[t]=preset_sound(i);
        song.volume[t]=level[t];
        song.source[t].param[SOURCE_TYPE]=type[t];
        song.source[t].param[PATCH_ID]=t;
        song.send[t][0]=delay[t];
        song.send[t][1]=room[t];
    }
    // Twelve bars for whole-song export. Let the orbits continue on wrap.
    song.order[0][0]=0;
    for (int i=0; i<12; i++) song.chain[0][i]=0;
    int *p=song.source[0].param;
    p[NOTE_SPREAD]=3; p[ECCENTRICITY]=63; p[SWING]=9;
    p=song.source[1].param;
    p[N_FLIES]=11; p[COUPLING]=13; p[FREQ_SPREAD]=83;
    // Two gliders and a blinker. The first glider crosses the bass pulse.
    p=song.source[2].param;
    p[DRAWN]=1; p[NOTE_CAP]=2;
    uint8_t cells[STEPS]={1,5,3,0,0,0,16,16,16,0,0,96,160,32};
    memcpy(song.source[2].cells,cells,STEPS);
    p=song.source[3].param;
    p[SPEED]=7; p[DIVISION]=1; p[DENSITY]=21; p[OCTAVES]=1;
    int routes[][4]={{signal_base(0),1,MOD_PAN,32},{signal_base(0)+ALIGNMENT,0,MOD_ROOM_SEND,22},
        {signal_base(1)+ORDER_PARAM,2,MOD_HARDNESS,35},{signal_base(2)+COLUMN_DENSITY,3,MOD_POSITION,63}};
    memcpy(song.mod,routes,sizeof routes);
    if (!song_save(&song,"build/tools.tfly")) return 1;
    FILE *in=fopen("build/tools.tfly","r");
    if (!in) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    for (int c; (c=fgetc(in))!=EOF;) putchar(c);
    return ferror(in) || ferror(stdout);
}
