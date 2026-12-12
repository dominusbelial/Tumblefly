// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_QUEUE_H
#define BRICKSYNTH_QUEUE_H
#include "../engine/engine.h"
#include <stdatomic.h>

_Static_assert(ATOMIC_INT_LOCK_FREE==2, "Requires lock-free integer atomics");
enum { SYNC, PLAY, STOP, PREVIEW, RELEASE_KEY };
typedef struct { int type, track, row, phrase, note, instrument, level; } Command;
enum { CAPACITY=16 };
typedef struct {
    atomic_uint head, tail;
    Command cmd[CAPACITY];
    Song snapshot[CAPACITY];
} Queue;

// The producer owns an entry until publishing head. Only edits copy a song.
static inline bool enqueue(Queue *q, Command cmd, const Song *s) {
    unsigned i=atomic_load_explicit(&q->head,memory_order_relaxed);
    unsigned next=(i+1)%CAPACITY;
    if (next==atomic_load_explicit(&q->tail,memory_order_acquire)) return false;
    q->cmd[i]=cmd;
    if (cmd.type==SYNC) q->snapshot[i]=*s;
    atomic_store_explicit(&q->head,next,memory_order_release);
    return true;
}

// Consume at most one ring per callback, even under continuous input.
static inline void process_commands(Queue *q, Engine *e) {
    unsigned i=atomic_load_explicit(&q->tail,memory_order_relaxed);
    unsigned end=atomic_load_explicit(&q->head,memory_order_acquire);
    while (i!=end) {
        Command c=q->cmd[i];
        switch (c.type) {
        case SYNC:
            if (e->song.bpm!=q->snapshot[i].bpm) e->bpm=q->snapshot[i].bpm;
            e->song=q->snapshot[i];
            break;
        case PLAY: engine_play(e,c.row,c.track,c.phrase); break;
        case STOP: engine_stop(e); break;
        case PREVIEW: note_on(e,c.track,c.note,c.instrument,c.level); break;
        case RELEASE_KEY: note_off(e,c.track); break;
        }
        i=(i+1)%CAPACITY;
        atomic_store_explicit(&q->tail,i,memory_order_release);
    }
}
#endif
