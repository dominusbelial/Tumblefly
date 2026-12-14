// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_MY_SOUNDS_H
#define TUMBLEFLY_MY_SOUNDS_H
#include "../engine/engine.h"

enum { SOUND_LIMIT=128, NAME_LEN=12 };
#define SOUND_KEYS "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -"
#define SOUND_FULL "My Sounds full - 128 saved"
typedef struct {
    Instrument patch;
    char name[NAME_LEN+1], file[256];
    struct { char file[256]; uint32_t hash; } sample[4];
    unsigned id; // Session only, stable across sorting and renaming.
} MySound;
typedef struct {
    MySound item[SOUND_LIMIT];
    int count;
    unsigned serial;
} MySounds;

bool sound_read(MySound *sound, const char *file, int fd);
void sounds_scan(MySounds *list);
int sound_find(const MySounds *list, const char *name);
void sound_suggest(const MySounds *list, const char *base, char name[NAME_LEN+1]);
// NULL on success. A load warning still returns a playable instrument.
const char *sound_save(MySounds *list, const char *name, const Instrument *a, const Bank *bank);
const char *sound_rename(MySounds *list, int index, const char *name);
const char *sound_delete(MySounds *list, int index);
const char *sound_load(const MySound *sound, Instrument *a, const Bank *bank);
#endif
