// SPDX-License-Identifier: GPL-3.0-or-later
// gcc -O2 tools/forces.c src/engine/*.c -lm -o build/compose-forces
// build/compose-forces > app/songs/forces.tfly
#include "../src/engine/presets.h"
#include <string.h>

int main(void) {
    static Song s;
    song_init(&s);
    s.enabled=7;
    s.bpm=104;
    s.root=50;
    s.scale=MINOR_PENT;
    s.seed=3901;
    s.order[0][0]=0;
    for (int i=0; i<12; i++) s.chain[0][i]=0;
    const int patch[]={OAK,SUN_BELL,MARIMBA};
    for (int t=0; t<3; t++) {
        s.instrument[t]=preset_sound(patch[t]);
        s.source[t].param[SOURCE_TYPE]=SPRING_CHAIN+t;
        s.source[t].param[PATCH_ID]=t;
        s.volume[t]=(int[]){42,70,47}[t];
        s.send[t][0]=t==1 ? 19 : 6;
        s.send[t][1]=24;
    }
    int *p=s.source[0].param;
    p[MASSES]=9; p[SPRING_TENSION]=22; p[SPRING_DAMP]=86;
    p[PLUCK_POS]=25; p[PLUCK_RATE]=1; p[PROBE_POS]=75;
    p=s.source[1].param;
    p[MAGNETS]=4; p[MAGNET_PULL]=65; p[MAGNET_DRAG]=53;
    s.progression=progressions[5];
    s.harmony[1].follow=FOLLOW_CHORD;
    p=s.source[2].param;
    p[GRID_SIZE]=7; p[GRAIN_CAP]=2; p[DROP_POS]=GRAIN_RANDOM;
    p[GRAIN_MAP]=GRAIN_COLUMNS;
    int mod[][4]={{force_base(0)+DISPLACEMENT,0,MOD_PAN,85},
                  {force_base(1)+BOB_SPEED,1,MOD_ROOM_SEND,30},
                  {force_base(2)+AVALANCHE,2,MOD_CUTOFF,35}};
    memcpy(s.mod,mod,sizeof mod);
    if (!song_save(&s,"build/forces.tfly")) return 1;
    FILE *f=fopen("build/forces.tfly","r");
    if (!f) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    for (int c; (c=fgetc(f))!=EOF;) putchar(c);
    return ferror(f) || ferror(stdout);
}
