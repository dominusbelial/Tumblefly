// SPDX-License-Identifier: GPL-3.0-or-later
// M52a and M53 listening probes. Include after kitdemo.c.
static void string_phrase(Song *s, int k, bool wet) {
    song_init(s);
    s->enabled=1;
    s->volume[0]=80;
    memset(s->send,0,sizeof s->send);
    s->bpm=220;
    s->instrument[0]=preset_sound(COLD_TREMOLO+k);
    if (wet) s->amp[0]=amp_preset[k];
    for (int i=0; i<32; i++) {
        int key=i<8 ? 40 : i<16 ? 38 : i<24 ? 33 : 88;
        if ((i<16 || i>=24) && i%4) continue;
        hit(s,0,0,i,0,0,key,88,i>=16 && i<24 ? 3 : 22);
        if (i>=8 && i<24) hit(s,0,0,i,1,0,key+7,76,i<16 ? 22 : 3);
    }
}

static void rock_phrase(Song *s, int i, bool wet) {
    int t=solo_track(i);
    s->enabled=1<<t;
    int *chain=s->chain[s->order[SOLOS][t]];
    chain[0]=chain[2*i];
    chain[1]=chain[2*i+1];
    if (!wet) s->amp[t]=(Amp){0};
}
