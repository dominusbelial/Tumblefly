// SPDX-License-Identifier: GPL-3.0-or-later
// An event list for tests that only need something to happen: every kind,
// side, distance and strength, on uneven milliseconds. Repeats after 10 s.
static void battle_list(Song *s) {
    Battle *b=&s->battle;
    memset(b,0,sizeof *b);
    b->count=100; b->length=10000; b->bpm=120; b->id=0x74;
    for (int i=0; i<b->count; i++)
        b->event[i]=(BattleEvent){100*i+i*i%37,i%4 ? SHOT_BURST : i/4%BATTLE_KINDS,40+37*i%88,53*i%128,29*i%128};
}
