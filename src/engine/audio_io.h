// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_AUDIO_IO_H
#define TUMBLEFLY_AUDIO_IO_H
#include "engine.h"
#include <stdatomic.h>

enum { BLOCK=256, BLOCKS=512, MONITOR_FRAMES=4096, MAX_SECONDS=87 }; // mono 16-bit at 48 kHz fits the 8 MiB WAV limit; stereo takes are cut to fit
enum { JAM_RUNNING=1, JAM_WAITING };
typedef struct { unsigned count; float pcm[2*BLOCK]; } Block;
typedef struct {
    atomic_uint enabled, copying, head, tail, drops, failed;
    atomic_ullong elapsed;
    Block ring[BLOCKS];
    // Only the writer touches the file while running.
    bool counted;
    int fd;
    uint64_t frames, checkpoint;
    char path[64], temp[72];
} Jam;
bool jam_prepare(Jam *j, bool counted);
bool jam_begin(Jam *j);
void jam_push(Jam *j, const float *pcm, unsigned frames);
bool jam_drain(Jam *j);
bool jam_end(Jam *j);

enum { INPUT_AUTO, INPUT_LEFT, INPUT_RIGHT, INPUT_STEREO };
enum { MIN_DB=-24, MAX_DB=24, LEVEL_SECONDS=3 }; // +24 dB lets quiet line sources (USB piano peaks ~-22 dBFS) reach -6
enum { CAP_IDLE, CAP_ARMED, CAP_STOP, CAP_DONE };
enum { STREAM_FRAMES=16384 };
typedef struct {
    atomic_uint head, tail, overflow;
    int16_t pcm[2*STREAM_FRAMES];
} InputStream;
typedef struct {
    InputStream *stream; // Set/cleared with the capture device paused or locked.
    atomic_uint gain, peak[2], head, tail, state, progress, remaining;
    atomic_uint mode, detected, duck;
    _Atomic float input_gain;
    int active[2]; // Capture thread, recent activity in frames.
    int duck_frames; // Output thread, ramp position.
    float monitor[2*MONITOR_FRAMES];
    int16_t *pcm;
    int wait, frames, limit, threshold;
} Capture;
void capture_config(Capture *c, int mode, int db, bool duck);
float capture_multiplier(const Capture *c);
int capture_mode(const Capture *c);
Sample capture_finish(Capture *c);
bool capture_level(const Capture *c, int *db);
void capture_arm(Capture *c, int16_t *pcm, int seconds, int threshold, int beats, int bpm);
void capture_feed(Capture *c, const float *src, int frames);
void monitor_pulled(Capture *c, const float *src, float *dst, int frames);
void capture_pull(Capture *c, float *dst, int frames);
void monitor_mix(Capture *c, float *dst, int frames);
typedef struct {
    int start, end, fade_in, fade_out, db;
    bool normalise, reverse;
} SampleEdit;
Sample sample_process(const Sample *s, SampleEdit edit, atomic_int *progress);
void sample_wave(const Sample *s, int start, int end, uint8_t *wave, int width);
// Drop quiet lead-in and tail (10 ms windows more than 30 dB below the loudest, or below
// -55 dBFS), keeping 10 ms before and 100 ms after the sound. Leaves silent takes untouched.
void sample_trim_silence(Sample *s);
int sample_detect(const Sample *s, int start, int end, int n, int sensitivity, int *cuts);
Sample sample_trim(const Sample *s, int start, int end, bool normalise);
int sample_cuts(const Sample *s, int start, int end, int n, bool transient, int *cuts);
#endif
