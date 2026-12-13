// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_TOOLS_H
#define TUMBLEFLY_TOOLS_H
#include "engine.h"

static inline uint32_t random_word(uint32_t *seed) {
    uint32_t x=*seed;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return *seed=x;
}

void tools_reset(Engine *e, int t);
void tools_control(Engine *e, int t);
void orrery_hits(Engine *e);
void tools_step(Engine *e, int t);
#endif
