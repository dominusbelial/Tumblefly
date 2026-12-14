// SPDX-License-Identifier: GPL-3.0-or-later
// gcc -O2 tools/dialogue.c src/engine/*.c -lm -o build/compose-dialogue
// build/compose-dialogue > app/songs/dialogue.tfly
#include "../src/engine/presets.h"
#include <string.h>

int main(void) {
    static Song s;
    song_init(&s);
    s.enabled=3;
    s.bpm=112;
    s.root=48;
    s.scale=MINOR_PENT;
    s.seed=4007;
    s.order[0][0]=0;
    for (int i=0; i<12; i++) s.chain[0][i]=0;
    for (int t=0; t<2; t++) {
        s.instrument[t]=preset_sound(t ? SUN_BELL : OAK);
        s.source[t].param[SOURCE_TYPE]=PREDATOR_PREY+t;
        s.source[t].param[PATCH_ID]=t;
        s.volume[t]=t ? 52 : 67;
        s.send[t][0]=t ? 18 : 10;
        s.send[t][1]=24;
    }
    int *p=s.source[0].param;
    p[CHASE_BARS]=5; p[BIRTH_RATE]=62; p[PREDATION]=56;
    p[CHASE_NOISE]=28; p[BALANCE]=43;
    Source *src=s.source+1;
    src->param[LEARN_MODE]=IMPROVISE;
    src->param[TEMPERATURE]=59;
    src->param[PLAY_DENSITY]=89;
    const int motif[]={12,15,19,22,19,15,12,7,12,15,19,24,22,19,15,10,
                       12,15,19,22,24,19,15,12,7,10,12,15,19,15,10,7};
    for (int i=0; i<32; i++)
        learn_note(src,motif[i],(int[]){3,2,2,1,3,2,1,2}[i%8],(int[]){104,71,86,63}[i%4]);
    s.progression=progressions[5];
    s.harmony[1].follow=FOLLOW_CHORD;
    int mod[][4]={{duet_base(0)+PREY,0,MOD_PAN,55},
                  {duet_base(0)+PREDATORS,0,MOD_CUTOFF,30},
                  {duet_base(1)+NOVELTY,1,MOD_ROOM_SEND,38},
                  {duet_base(1)+NOTE_DENSITY,1,MOD_PAN,-62}};
    memcpy(s.mod,mod,sizeof mod);
    if (!song_save(&s,"build/dialogue.tfly")) return 1;
    FILE *f=fopen("build/dialogue.tfly","r");
    if (!f) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    for (int c; (c=fgetc(f))!=EOF;) putchar(c);
    return ferror(f) || ferror(stdout);
}
