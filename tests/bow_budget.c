// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
enum { texture_blocks=750, texture_peak=11 };
#include "../tools/bow_texture.h"

static void texture_song(Song *song) { bow_texture(song); }
static int register_root(int id) { return id==VIOLONE ? 24 : id==CELLO ? 36 : 55; }
#include "voice_budget.h"

int main(void) {
    puts("id case voices run net_us_per_voice mean_us p95_us max_us entry_us peak steals late drops");
    for (int id=SOLO_VIOLIN; id<SOPRANINO; id++)
        for (int test=STATIC; test<=(id==SOLO_VIOLIN || id==VIOLIN_SECTION ? RELEASES : STATIC); test++)
            for (int i=0; i<5; i++) sweep(id,i ? 8*i : 1,test);
    sweep(VIOLONE,32,RESTART);
    sweep(EMPTY,0,TEXTURE);
}
