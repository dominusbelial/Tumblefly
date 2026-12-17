// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
enum { texture_blocks=4000, texture_peak=14 };
#include "../tools/bright_calls.h"

static void texture_song(Song *song) { bright_calls(song); }
static int register_root(int id) { return id==CONTRABASSOON ? 22 : id==TROMBONE ? 40 : id==ALTO_RECORDER ? 65 : 58; }
#include "voice_budget.h"

int main(void) {
    puts("id case voices run net_us_per_voice mean_us p95_us max_us entry_us peak steals late drops");
    for (int id=SOPRANINO; id<=TROMBONE; id++) {
        bool stress=id==ALTO_RECORDER || id==OBOE || id==CONTRABASSOON ||
                    id==NATURAL_TRUMPET || id==TROMBONE;
        for (int test=STATIC; test<=(stress ? RELEASES : STATIC); test++)
            for (int i=0; i<5; i++) sweep(id,i ? 8*i : 1,test);
    }
    sweep(EMPTY,0,TEXTURE);
}
