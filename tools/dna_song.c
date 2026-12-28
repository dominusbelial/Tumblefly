// SPDX-License-Identifier: GPL-3.0-or-later
// One uninterrupted pass of D, with E joining above the slower collagen.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

int main(void) {
    static Song s;
    song_init(&s);
    s.bpm=120; s.root=50; s.scale=MINOR_PENT; s.seed=174; s.enabled=3;
    for (int t=0; t<2; t++) {
        int *p=s.source[t].param;
        p[SOURCE_TYPE]=DNA; p[PATCH_ID]=t;
        p[DNA_GENE]=t ? COLLAGEN : PHIX_D;
        p[DNA_SECOND]=!t;
        p[DNA_SPEED]=t ? GRID_4 : GRID_8;
        p[DNA_RANGE]=t ? 2 : 5;
        s.instrument[t]=preset_sound(MARIMBA);
        if (!t) {
            int i=0;
            while (i<PRESETS && strcmp(preset[i].name,"Moon harp")) i++;
            assert(i<PRESETS);
            s.instrument[t]=preset_sound(i);
        }
        s.instrument[t].param[PAN]=t ? 22 : -15;
        s.volume[t]=t ? 54 : 84;
        s.send[t][1]=t ? 22 : 36;
        s.send[t][0]=t ? 0 : 15;
    }
    s.bus[ROOM_MIX]=32; s.bus[DELAY_MIX]=24; s.bus[FEEDBACK]=30;
    s.fx[PING_PONG]=s.fx[LIMITER]=1;
    s.rhythm.swing=10;
    s.order[0][0]=0;
    s.order[1][0]=1;
    for (int i=0; i<16; i++) s.chain[0][i]=0;
    for (int i=0; i<4; i++) s.chain[1][i]=0;
    return !song_save(&s,"build/dna.tfly");
}
