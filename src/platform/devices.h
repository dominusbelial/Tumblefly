// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_DEVICES_H
#define TUMBLEFLY_DEVICES_H
#include "queue.h"
#include "../engine/auto_sample.h"
#include <SDL2/SDL.h>

enum { MIDI_LEAD=5, MIDI_MAX_DELAY=100 };
typedef struct { char id[MIDI_ID]; int ms; } MidiDelay;
typedef struct { char id[MIDI_ID], node[48]; bool open, failed; } MidiPort;
typedef struct { int count; MidiPort port[MIDI_PORTS]; } MidiList;
typedef struct {
    SDL_Thread *thread, *writer;
    MidiList list;
    MidiDelay delay[MIDI_PORTS];
    atomic_int rescan;
    // Worker -> MIDI writer, independent of the audio callback's SPSC queue.
    struct {
        char id[MIDI_ID];
        int channel, note, velocity;
        atomic_int request, lost;
    } sampling;
    SDL_mutex *lock;
    Queue *queue;
    atomic_int channel, stop;
    char name[48];
} MidiDevice;
bool midi_sample(MidiDevice *d, int command, int note, int velocity);
int midi_writer(void *data);
void midi_exit_handlers(void);
static inline uint64_t midi_ns(uint64_t ticks, uint64_t hz) {
    return ticks/hz*1000000000+ticks%hz*1000000000/hz;
}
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
