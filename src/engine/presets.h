// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_PRESETS_H
#define TUMBLEFLY_PRESETS_H
#include "engine.h"

enum { CAT_BASS, CAT_LEAD, CAT_PAD, CAT_KEYS, CAT_PLUCK, CAT_MALLET, CAT_DRUMS, CAT_FX,
       CAT_STRINGS, CAT_CHOIR, CAT_BRASS, CAT_TEXTURE, CAT_808, CAT_ROOM, CAT_LOFI, CAT_GLITCH, CAT_LIVE, RECORDINGS, CAT_MAPS, MY_SOUNDS };
enum { REED, SUB, RUBBER, LEAD, FLUTE, PAD, HAZE, SUN_BELL, ICE_BELL, OAK, KEYS, MARIMBA,
       OLD_KICK, OLD_SNARE, HAT, ARPEG_BELLS=120, CHIP_ARPEG, PLUCK_CASCADE, PRESETS, ALL_PRESETS=PRESETS+24 };
typedef struct {
    const char *name;
    int category, core[V4_PARAMS], extra[7], filter, trim;
} Preset;
extern const Preset preset[ALL_PRESETS];
extern const char *const category_name[];
static inline int categories(const Bank *b) { return b && b->pack ? RECORDINGS : CAT_LIVE; }
int preset_group(const Bank *bank, int category, int list[ALL_PRESETS]);
int pack_preset(int slot);
Instrument preset_sound(int id);
void load_preset(Song *s, int t, Instrument *inst, int id);
int preset_id(const Instrument *inst);
int preset_category(const Instrument *inst);
#endif
