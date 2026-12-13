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
// Capture device names to try, best first. SDL's own list can be empty on handhelds whose ALSA
// configuration has no device hints, so ALSA cards with a capture PCM are added by name.
int capture_devices(char names[][256], int max);
#define CAPTURE_DEFAULT "default" // opened as SDL's default capture device (NULL name)
void capture_callback(void *data, Uint8 *stream, int bytes);
// Opens the system default device (NULL name). On the Brick a USB audio device (e.g. a digital
// piano) can capture ALSA's "default" and leave it unusable; then retry the stock asound.conf
// codec PCMs ("Playback"/"Capture") through AUDIODEV, which SDL reads for a NULL name.
SDL_AudioDeviceID open_default_audio(int capture, const SDL_AudioSpec *want, SDL_AudioSpec *have);
#endif
