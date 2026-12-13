// SPDX-License-Identifier: GPL-3.0-or-later
// gcc -O2 tools/motion.c src/engine/*.c -lm -o build/compose-motion
// build/compose-motion > app/songs/motion.tfly
#include "../src/engine/presets.h"
#include <stdio.h>
#include <string.h>

int main(void) {
    static Song s;
    song_init(&s);
    s.enabled=31;
    s.bpm=128;
    s.root=40;
    s.scale=MINOR_PENT;
    s.seed=971;
    s.order[0][0]=0;
    for (int i=0; i<STEPS; i++) s.chain[0][i]=0;
    const char *patch[]={"Fir guitar","Warm bars","Glass drop","Rose keys","Tide bass"};
    const int level[]={52,47,60,45,74};
    const int delay[]={13,22,24,12,0}, room[]={26,31,47,22,8};
    for (int t=0; t<5; t++) {
        int i=0;
        while (i<PRESETS && strcmp(preset[i].name,patch[t])) i++;
        if (i==PRESETS) return 1;
        s.instrument[t]=preset_sound(i);
        s.volume[t]=level[t];
        s.source[t].param[SOURCE_TYPE]=PENDULUMS+t;
        s.source[t].param[PATCH_ID]=t;
        s.send[t][0]=delay[t]; s.send[t][1]=room[t];
    }
    int *p=s.source[0].param;
    p[N_BOBS]=6; p[WAVE_DAMP]=72; p[AMPLITUDE]=68;
    p=s.source[1].param;
    p[SECOND_PAIR]=1; p[NOTE_RATE]=3; p[ARM_RATIO]=83;
    p=s.source[2].param;
    p[DROP_RATE]=11; p[RAIN_GRID]=2; p[RIPPLE_SPEED]=110; p[WATER_DAMP]=41;
    p=s.source[3].param;
    p[N_BOIDS]=15; p[ZONE_RATE]=1; p[COHESION]=73; p[FLOCK_SPEED]=34; p[FLOCK_GRID]=2;
    // Anchor each half-bar. The third figure slips by four steps per bar.
    const int bass[][RING_FIELDS]={{8,2,0,0,84,100,16},{16,3,3,3,65,74,11},{12,2,5,5,52,66,15}};
    memcpy(s.source[4].param+R_STEPS,bass,sizeof bass);
    int routes[][4]={{motion_base(0)+MEAN_ANGLE,0,MOD_PAN,73},{motion_base(1)+INNER_SIN,2,MOD_PAN,52},
        {motion_base(2)+RIPPLE_ENERGY,1,MOD_HARDNESS,42},{motion_base(3)+COMPACTNESS,3,MOD_CUTOFF,-49},
        {motion_base(4)+RING_PHASE+2,4,MOD_POSITION,47},{motion_base(0)+IN_PHASE,0,MOD_ROOM_SEND,31}};
    memcpy(s.mod,routes,sizeof routes);
    if (!song_save(&s,"build/motion.tfly")) return 1;
    FILE *in=fopen("build/motion.tfly","r");
    if (!in) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    for (int c; (c=fgetc(in))!=EOF;) putchar(c);
    return ferror(in) || ferror(stdout);
}
