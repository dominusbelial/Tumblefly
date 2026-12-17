// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_SOUND_H
#define TUMBLEFLY_SOUND_H
#include "engine.h"

void bow_start(const Engine *e, Voice *v);
void sound_tables(Engine *e);
void sound_control(Voice *v, const float *mod, double pitch, bool init);
int sound_frame(const Engine *e, Voice *v, float *out);
void sample_start(const Bank *bank, Voice *v);
int sample_frame(const Bank *bank, Voice *v, float *out);
#endif
