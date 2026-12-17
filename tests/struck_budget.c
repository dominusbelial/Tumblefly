// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
enum { texture_blocks=4000, texture_peak=14 };
#include "../tools/bright_calls.h"

static int scene;
static void texture_song(Song *song) {
    calls_pair(song);
    song->arrangement.order[0]=scene;
    song->arrangement.length=1;
}
static int register_root(int id) {
    if (id<=TIMPANI_HARD) return 36;
    if (id<=GRAND) return 48;
    if (id==MANDOLIN) return 55;
    if (id>=CELESTA) return 72;
    return id<=HARP ? 52 : 36;
}
#include "voice_budget.h"

int main(void) {
    puts("id case voices run net_us_per_voice mean_us p95_us max_us entry_us peak steals late drops");
    for (int id=TIMPANI; id<=GLOCKENSPIEL; id++) {
        for (int i=0; i<5; i++) {
            int n=i ? 8*i : 1;
            sweep(id,n,STATIC);
            sweep(id,n,RESTART);
            if (id==TIMPANI || id==GRAND || id==THEORBO || id==HARP) sweep(id,n,LOW_KEYS);
            if (id==TIMPANI) sweep(id,n,KETTLE_ROLL);
            if (id==MANDOLIN) sweep(id,n,TREMOLO);
        }
    }
    for (scene=0; scene<=1; scene++) sweep(EMPTY-scene,0,TEXTURE);
}
