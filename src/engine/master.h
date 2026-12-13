// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_MASTER_H
#define TUMBLEFLY_MASTER_H
#include "engine.h"
#include <math.h>

void master_controls(Bus *b, const int *fx);
void hall_frame(Bus *b, const float *in, float *out);
void duck_block(Engine *e, float key[][2], float *gain, int n);
void output_block(Master *m, float *out, int n);

static inline float soft_clip(float x) {
    float over=fabsf(x)-0.75f;
    return over>0 ? copysignf(0.75f+over/(1+4*over),x) : x;
}
#endif
