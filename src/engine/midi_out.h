// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_MIDI_OUT_H
#define TUMBLEFLY_MIDI_OUT_H
#include "engine.h"
#include <stdatomic.h>

enum { MIDI_CAPACITY=1024, MIDI_PORTS=16 };
typedef struct {
    uint64_t ns;
    char device[MIDI_ID];
    uint8_t byte[3];
} MidiPacket;
typedef struct {
    MidiRoute route;
    int source, volume, pan, patch, pedal, filter[2];
    uint64_t serial[VOICES];
    unsigned char unison[128]; // Deferred releases for strummed unisons
    unsigned char key[VOICES]; // Key + 1, zero means no outstanding attack.
} MidiTrack;
typedef struct {
    int track, channel, key, sent;
} MidiHeld;
typedef struct MidiOut {
    // One audio producer, one rawmidi consumer. Panic bypasses a full ring.
    atomic_uint head, tail, panic, drops, thru;
    // Reverse SPSC lane: reconnect just the returning instrument.
    atomic_uint refresh, refreshed;
    char connected[MIDI_PORTS][MIDI_ID];
    MidiPacket packet[MIDI_CAPACITY];
    uint64_t start_ns, offset, released[TRACKS];
    unsigned revision;
    int active, clocks;
    char clock[TRACKS][MIDI_ID];
    MidiTrack track[TRACKS];
    MidiHeld live[VOICES];
    bool forward;
} MidiOut;
bool midi_conflict(const Song *s, int t);
void midi_out_sync(Engine *e);
void midi_out_span(Engine *e, bool tick);
void midi_out_stop(Engine *e);
void midi_out_live(Engine *e, MidiEvent event, int track, int note, int lane);
#endif
