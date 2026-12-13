// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_PRESETS_H
#define TUMBLEFLY_PRESETS_H
#include "engine.h"

enum { CAT_BASS, CAT_LEAD, CAT_PAD, CAT_KEYS, CAT_PLUCK, CAT_MALLET, CAT_DRUMS, CAT_FX, RECORDINGS };
enum { REED, SUB, RUBBER, LEAD, FLUTE, PAD, HAZE, SUN_BELL, ICE_BELL, OAK, KEYS, MARIMBA,
       OLD_KICK, OLD_SNARE, HAT, PRESETS=52 };
typedef struct {
    const char *name;
    int category, core[V4_PARAMS], extra[7];
} Preset;
extern const Preset preset[PRESETS];
extern const char *const category_name[];
Instrument preset_sound(int id);
int preset_id(const Instrument *inst);
int preset_category(const Instrument *inst);
#endif
