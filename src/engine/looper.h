// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_LOOPER_H
#define TUMBLEFLY_LOOPER_H
#include "audio_io.h"

// Leave room for a full stereo bounce, snapshots and bookkeeping under 64 MB.
enum { LIVE_LAYERS=8, LIVE_POOL=13600000, LIVE_MAX=(WAV_LIMIT-44)/4 };
enum { LP_STOP, LP_ARM, LP_REC, LP_PLAY, LP_WAIT, LP_DUB };
enum { LP_CYCLE, LP_HALT, LP_CLEAR, LP_UNDO, LP_REDO, LP_DELETE, LP_LEVEL, LP_MUTE,
       LP_VOLUME, LP_SILENT, LP_SEND };
enum { LP_OK, LP_LONG, LP_FULL, LP_BUSY, LP_LIMIT };
typedef struct {
    int slot, level, first, count;
    bool mute;
} LoopLayer;
typedef struct {
    int state, layers, total, frames, pos, bars, volume, send, error;
    bool mute;
    LoopLayer layer[LIVE_LAYERS];
    unsigned ack;
} LoopView;
typedef struct Looper {
    LoopView view;
    int16_t *pool;
    int bpm, offset, requested, written;
    uint64_t phase, bar, end, elapsed;
    const float *input; // One output block, audio thread only.
} Looper;

static inline bool looper_recording(const Looper *l) {
    return l && l->view.state!=LP_STOP && l->view.state!=LP_PLAY;
}
bool looper_init(Looper *l);
void looper_transport(Looper *l, bool play);
void looper_command(Looper *l, const Engine *e, int op, int index, int value);
void looper_downbeat(Engine *e);
void looper_mix(Engine *e, float *out, float echo[][2], float verb[][2], int n);
Sample looper_bounce(const LoopView *v, const int16_t *pool);
#endif
