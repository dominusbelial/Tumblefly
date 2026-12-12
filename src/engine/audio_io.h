// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_AUDIO_IO_H
#define BRICKSYNTH_AUDIO_IO_H
#include "engine.h"
#include <stdatomic.h>

enum { BLOCK=256, BLOCKS=512, MONITOR_FRAMES=4096, MAX_SECONDS=30 };
typedef struct { unsigned count; float pcm[2*BLOCK]; } Block;
typedef struct {
    atomic_uint enabled, copying, head, tail, drops, failed;
    atomic_ullong elapsed;
    Block ring[BLOCKS];
    // Only the writer touches the file while running.
    int fd;
    uint64_t frames, checkpoint;
    char path[64], temp[72];
} Jam;
bool jam_begin(Jam *j);
void jam_push(Jam *j, const float *pcm, unsigned frames);
bool jam_drain(Jam *j);
bool jam_end(Jam *j);

enum { CAP_IDLE, CAP_ARMED, CAP_STOP, CAP_DONE };
typedef struct {
    atomic_uint gain, peak, head, tail, state, progress, remaining;
    float monitor[2*MONITOR_FRAMES];
    int16_t *pcm;
    int wait, frames, limit, threshold;
} Capture;
void capture_arm(Capture *c, int16_t *pcm, int seconds, int threshold, int beats, int bpm);
void capture_feed(Capture *c, const float *src, int frames);
void monitor_mix(Capture *c, float *dst, int frames);
Sample sample_trim(const Sample *s, int start, int end, bool normalise);
int sample_cuts(const Sample *s, int start, int end, int n, bool transient, int *cuts);
#endif
