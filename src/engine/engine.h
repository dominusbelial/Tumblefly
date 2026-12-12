// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_ENGINE_H
#define BRICKSYNTH_ENGINE_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>

enum { RATE=48000, TRACKS=4, ROWS=16, CHAINS=128, PHRASES=128, STEPS=16,
       INSTRUMENTS=64, SAMPLES=64, TICKS=6, EMPTY=-1, OFF=128 };
enum { SINE, PULSE, SAW, TRIANGLE, NOISE, FM, SAMPLE, TYPES };
enum { NONE, ARP, PITCH, VOLUME, RETRIG, CUT, TEMPO, EFFECTS };
enum { TYPE, GAIN, PAN, ATTACK, DECAY, SUSTAIN, RELEASE, CUTOFF, RESONANCE,
       WIDTH, RATIO, INDEX, SLOT, PARAMS };
enum { NOTE, INSTRUMENT, LEVEL, FX, VALUE, FIELDS };
typedef struct { int field[FIELDS]; } Step;
typedef struct { int param[PARAMS]; } Instrument;
typedef struct {
    int bpm, volume[TRACKS];
    int order[ROWS][TRACKS], chain[CHAINS][ROWS];
    Step phrase[PHRASES][STEPS];
    Instrument instrument[INSTRUMENTS];
} Song;

extern const int param_min[PARAMS], param_max[PARAMS];
extern const int field_min[FIELDS], field_max[FIELDS];
extern const Instrument default_instrument;
extern const Step empty_step;
void song_init(Song *s);
bool song_load(Song *s, const char *path, char *error, size_t size);
bool song_save(const Song *s, const char *path);

typedef struct { int rate, channels, frames; int16_t *pcm; } Sample;
typedef struct { Sample slot[SAMPLES]; } Bank;
bool sample_load(Sample *out, const char *path);
void bank_free(Bank *bank);

enum { IDLE, RISE, FALL, HOLD, TAIL };
typedef struct {
    Instrument patch;
    int stage, age, note, instrument, level, effect, value, pitch, arp;
    double phase, position, increment;
    float env, release_start, g, k, a, low[2], band[2];
    uint32_t noise;
} Voice;
typedef struct {
    Song song;
    const Bank *bank;
    Voice voice[TRACKS];
    int bpm, row, chain_row, step, tick, loop_phrase, track;
    unsigned clock;
    bool playing;
} Engine;

void engine_init(Engine *e, const Song *song, const Bank *bank);
void engine_play(Engine *e, int row, int track, int loop_phrase);
void engine_stop(Engine *e);
void note_on(Engine *e, int track, int note, int instrument, int level);
void note_off(Engine *e, int track);
void engine_render(Engine *e, float *out, size_t frames);
bool render_wav(Engine *e, const char *path, unsigned seconds);
#endif
