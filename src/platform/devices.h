// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_DEVICES_H
#define TUMBLEFLY_DEVICES_H
#include "queue.h"
#include <SDL2/SDL.h>

typedef struct {
    SDL_Thread *thread;
    SDL_mutex *lock;
    Queue *queue;
    atomic_int channel, stop;
    char name[48];
} MidiDevice;
bool midi_start(MidiDevice *d, Queue *q, int channel);
void midi_stop(MidiDevice *d);
bool capture_builtin(const char *name);
void capture_callback(void *data, Uint8 *stream, int bytes);
#endif
