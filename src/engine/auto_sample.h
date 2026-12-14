// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_AUTO_SAMPLE_H
#define TUMBLEFLY_AUTO_SAMPLE_H
#include "audio_io.h"

enum { AUTO_WAIT, AUTO_HOLD, AUTO_TAIL, AUTO_WRITE };
enum { MIDI_CLAIM, MIDI_ATTACK, MIDI_RELEASE, MIDI_FINISH };
typedef struct {
    int low, high, step, layers, hold, tail; // Durations in tenths of a second
    bool loop;
    char name[MAP_NAME+1];
} AutoPlan;
typedef struct {
    AutoPlan plan;
    int available;
    void *context;
    bool (*midi)(void *, int command, int note, int velocity);
    bool (*read)(void *, int16_t *stereo, int frames);
    atomic_int cancel, done, index, phase, progress, written;
    KeyMap *result;
    const char *error;
} AutoJob;
int auto_roots(const AutoPlan *p);
int auto_velocity(const AutoPlan *p, int layer);
int auto_bytes(const AutoPlan *p);
void auto_sample(AutoJob *j);
#endif
