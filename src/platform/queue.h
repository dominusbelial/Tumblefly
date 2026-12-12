// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_QUEUE_H
#define BRICKSYNTH_QUEUE_H
#include "../engine/engine.h"
#include <stdatomic.h>

_Static_assert(ATOMIC_INT_LOCK_FREE==2, "Requires lock-free integer atomics");
enum { SYNC, PLAY, STOP, PREVIEW, RELEASE_KEY, RECORD, WRITE_FX, ARM, INSTALL, EXPORT_STOP };
typedef struct { int type, track, row, phrase, note, instrument, level, length; unsigned id; Sample sample; } Command;
enum { CAPACITY=16 };
typedef struct {
    unsigned position;
    uint64_t frame;
    Scene scene[TRACKS];
    float input[INPUTS], peak[TRACKS];
    int recorded, captured;
    Performance fx;
} Snapshot;
typedef struct {
    atomic_uint head, tail, write, read, ready;
    atomic_uint controls, tape_ready, pass_ready, stopped;
    Tape tape;
    Automation pass;
    Bank bank; // Audio-owned slot metadata, PCM remains immutable.
    Snapshot live[CAPACITY];
    Recording result;
    uint64_t preview[TRACKS];
    Command cmd[CAPACITY];
    Song snapshot[CAPACITY];
} Queue;

// Audio -> editor. Skip a visual update if the reader falls behind. A
// completed take has a separate mailbox and stays pending until delivered.
static inline void publish(Queue *q, Engine *e) {
    if (e->pass_ready && !atomic_load_explicit(&q->pass_ready,memory_order_acquire)) {
        q->pass=e->pass;
        e->pass_ready=false;
        atomic_store_explicit(&q->pass_ready,1,memory_order_release);
    }
    if (e->tape.done && !atomic_load_explicit(&q->tape_ready,memory_order_acquire)) {
        q->tape=e->tape;
        e->tape=(Tape){0};
        atomic_store_explicit(&q->tape_ready,1,memory_order_release);
    }
    Recording *r=&e->recording;
    if (r->length && r->count==r->length && !atomic_load_explicit(&q->ready,memory_order_acquire)) {
        q->result=*r;
        r->length=0;
        atomic_store_explicit(&q->ready,1,memory_order_release);
    }
    unsigned i=atomic_load_explicit(&q->write,memory_order_relaxed), next=(i+1)%CAPACITY;
    if (next==atomic_load_explicit(&q->read,memory_order_acquire)) return;
    Snapshot *s=&q->live[i];
    s->position=e->bpm<<16 | e->row<<8 | e->chain_row<<4 | (e->step&15);
    s->frame=e->frame;
    s->fx=e->bus.active;
    s->captured=e->tape.frames;
    s->recorded=r->length ? r->count : 0;
    for (int t=0; t<TRACKS; t++) {
        s->scene[t]=e->generator[t].scene;
        s->peak[t]=e->peak[t];
        e->peak[t]=0;
    }
    for (int j=0; j<INPUTS; j++) s->input[j]=e->input[j];
    atomic_store_explicit(&q->write,next,memory_order_release);
}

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
        case SYNC: {
            bool reseed=e->song.seed!=q->snapshot[i].seed;
            if (e->song.bpm!=q->snapshot[i].bpm) e->bpm=q->snapshot[i].bpm;
            e->song=q->snapshot[i];
            if (e->playing && e->loop_phrase==EMPTY) for (int t=0; t<TRACKS; t++) {
                if (e->generator[t].scene.type!=e->song.source[t].param[SOURCE_TYPE])
                    generator_reset(e,t);
                else if (reseed) {
                    // Redrop balls and reroll density without cutting ringing voices.
                    e->generator[t].rng=(0x9e3779b9u*(t+1))^e->song.seed;
                    e->generator[t].scene.count=e->generator[t].pending=0;
                }
            }
            break;
        }
        case PLAY:
            engine_play(e,c.row,c.track,c.phrase);
            for (int t=0; t<TRACKS; t++) q->preview[t]=0;
            break;
        case STOP: engine_stop(e); break;
        case PREVIEW:
            note_on(e,c.track,c.note,c.instrument,c.level);
            q->preview[c.track]=e->serial;
            break;
        case RELEASE_KEY:
            for (int k=0; k<VOICES; k++) {
                Voice *v=&e->voice[c.track][k];
                if (v->stage && v->serial==q->preview[c.track]) {
                    v->release_start=v->env; v->age=0; v->stage=TAIL;
                }
            }
            break;
        case WRITE_FX:
            engine_play(e,0,0,EMPTY);
            e->writing=true;
            e->pass=(Automation){0};
            break;
        case ARM: tape_arm(e,c.sample.pcm,c.length); break;
        case INSTALL:
            q->bank.slot[c.instrument]=c.sample;
            e->bank=&q->bank;
            break;
        case EXPORT_STOP:
            engine_stop(e);
            atomic_store_explicit(&q->stopped,1,memory_order_release);
            break;
        case RECORD: engine_record(e,c.track,c.length,c.id); break;
        }
        i=(i+1)%CAPACITY;
        atomic_store_explicit(&q->tail,i,memory_order_release);
    }
    // A dense stream of stick changes must never crowd out a button release.
    unsigned bits=atomic_load_explicit(&q->controls,memory_order_relaxed);
    int sweep=(bits>>6)&255;
    e->bus.live=(Performance){bits&7,(bits>>3)&7,sweep>127 ? sweep-256 : sweep,
                              (bits>>14)&15,(bits>>18)&15};
}
#endif
