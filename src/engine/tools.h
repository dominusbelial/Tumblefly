// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_TOOLS_H
#define TUMBLEFLY_TOOLS_H
#include "engine.h"

static inline uint32_t random_word(uint32_t *seed) {
    uint32_t x=*seed;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return *seed=x;
}

// Notes above this stream carry their own place: pan and darkness.
enum { PLACED=256 };
static inline int place(int pan, int dark) { return PLACED+(pan+100)*128+dark; }
void battle_reset(Engine *e, int t);
void battle_edit(Engine *e, int t);
void battle_control(Engine *e, int t);
void battle_hits(Engine *e, int t);
void duet_reset(Engine *e, int t);
void duet_control(Engine *e, int t);
void duet_step(Engine *e, int t);
void force_reset(Engine *e, int t);
void force_control(Engine *e, int t);
void force_step(Engine *e, int t);
void model_reset(Engine *e, int t);
void model_edit(Engine *e, int t, const Source *old, bool reseed);
void model_control(Engine *e, int t);
void model_step(Engine *e, int t);
void motion_reset(Engine *e, int t);
void motion_edit(Engine *e, int t, const Source *old, bool reseed);
void motion_control(Engine *e, int t);
void motion_step(Engine *e, int t);
void wave_hits(Engine *e, int t);
double bob_energy(DoubleBob z, const int *p);
void tools_reset(Engine *e, int t);
void tools_control(Engine *e, int t);
void orrery_hits(Engine *e);
void tools_step(Engine *e, int t);
#endif
