// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_PRESETS_H
#define TUMBLEFLY_PRESETS_H
#include "engine.h"

enum { CAT_BASS, CAT_LEAD, CAT_PAD, CAT_KEYS, CAT_PLUCK, CAT_MALLET, CAT_DRUMS, CAT_FX,
       CAT_STRINGS, CAT_CHOIR, CAT_BRASS, CAT_TEXTURE, CAT_BAROQUE, CAT_808, CAT_ROOM, CAT_LOFI, CAT_GLITCH, CAT_ROCK, CAT_LIVE, RECORDINGS, CAT_MAPS, MY_SOUNDS };
enum { REED, SUB, RUBBER, LEAD, FLUTE, PAD, HAZE, SUN_BELL, ICE_BELL, OAK, KEYS, MARIMBA,
       OLD_KICK, OLD_SNARE, HAT, ARPEG_BELLS=120, CHIP_ARPEG, PLUCK_CASCADE,
       COLD_TREMOLO, TIGHT_RHYTHM, LOW_A_CHUG, GLASS_CLEAN, METAL_KICK, METAL_SNARE, DRY_SNARE,
       OCTOBAN, TOM8, TOM10, TOM12, TOM14, TOM16, TOM18, X_HAT, CRASH1, CRASH2, CRASH3,
       CRASH4, CRASH5, CRASH6, DARK_BOW, DARK_BELL, PING_BOW, PING_BELL, DARK_CHINA,
       SPLASH1, SPLASH2, SPLASH3, SHORT_STACK,
       CRUNCH, CLASSIC_LEAD, CLEAN_CHIME, POWER_CHORD, BASS_GRIT,
       NATURAL_KICK, ROCK_SNARE, ROCK_PEDAL, ROCK_TOM12, BRIGHT_CRASH1, ROCK_OPEN,
       ROCK_TOM8, ROCK_TOM10, ROCK_TOM14, ROCK_TOM16, ROCK_TOM18, BRIGHT_CRASH2, BRIGHT_RIDE,
       HARPSICHORD, HARPSICHORD_DOUBLE, HARPSICHORD_OCTAVE, LUTE, CLAVICHORD, CLAVICHORD_BEBUNG, SPINET, VIRGINAL,
       SOLO_VIOLIN, VIOLIN_SPICCATO, VIOLIN_SAUTILLE, VIOLIN_LEGATO, VIOLIN_BRIDGE,
       VIOLIN_SECTION, VIOLA, CELLO, VIOLONE, VIOLA_AMORE,
       PRESETS, ALL_PRESETS=PRESETS+24 };
typedef struct {
    const char *name;
    int category, core[V4_PARAMS], extra[7], filter, trim;
} Preset;
extern const Preset preset[ALL_PRESETS];
extern const char *const category_name[];
static inline int categories(const Bank *b) { return b && b->pack ? RECORDINGS : CAT_LIVE; }
int preset_group(const Bank *bank, int category, int list[ALL_PRESETS]);
extern const int amp_sound[AMP_PRESETS];
int matching_amp(int sound);
int pack_preset(int slot);
Instrument preset_sound(int id);
void load_preset(Song *s, int t, Instrument *inst, int id);
int preset_id(const Instrument *inst);
int preset_category(const Instrument *inst);
#endif
