// SPDX-License-Identifier: GPL-3.0-or-later
// gcc -O2 tools/models.c src/engine/*.c -lm -o build/compose-models
// build/compose-models > app/songs/models.tfly
#include "../src/engine/presets.h"
#include <string.h>

int main(void) {
    static Song s;
    song_init(&s);
    s.enabled=7;
    s.bpm=112;
    s.root=45;
    s.scale=MINOR_PENT;
    s.seed=389;
    s.order[0][0]=0;
    for (int i=0; i<12; i++) s.chain[0][i]=0;
    const int patch[]={MARIMBA,KEYS,OAK};
    for (int t=0; t<3; t++) {
        s.instrument[t]=preset_sound(patch[t]);
        s.source[t].param[SOURCE_TYPE]=BOUNCING_BALL+t;
        s.source[t].param[PATCH_ID]=t;
        s.volume[t]=64-9*t;
        s.send[t][0]=t==1 ? 19 : 6;
        s.send[t][1]=24;
    }
    int *p=s.source[0].param;
    p[RESTITUTION]=73; p[FLOOR_TILT]=66; p[DROP_HEIGHT]=2;
    p[BALL_1]=5; p[BALL_2]=7;
    p=s.source[1].param;
    p[MAP_R]=3867; p[MAP_RATE]=1;
    p=s.source[2].param;
    p[CELL_WIDTH]=12; p[CELL_CAP]=2; p[CELL_RULE]=110;
    int mod[][4]={{model_base(0)+BALL_HEIGHT,0,MOD_PAN,55},
                  {model_base(1)+MAP_X,1,MOD_ROOM_SEND,24},
                  {model_base(2)+CELL_CHANGE,2,MOD_CUTOFF,35}};
    memcpy(s.mod,mod,sizeof mod);
    if (!song_save(&s,"build/models.tfly")) return 1;
    FILE *f=fopen("build/models.tfly","r");
    if (!f) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    for (int c; (c=fgetc(f))!=EOF;) putchar(c);
    return ferror(f) || ferror(stdout);
}
