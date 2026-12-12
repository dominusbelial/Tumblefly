// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_MIDI_H
#define BRICKSYNTH_MIDI_H
#include <stdbool.h>
#include <stdint.h>

enum { MIDI_ON, MIDI_OFF, MIDI_PEDAL, MIDI_BEND, MIDI_CLOCK, MIDI_START, MIDI_STOP,
       MIDI_RESET, PAD_CHANNEL=16 };
typedef struct { int type, channel, key, value; } MidiEvent;
typedef struct { uint8_t status, first; bool pending; } MidiParser;
bool midi_parse(MidiParser *p, uint8_t b, MidiEvent *event);
#endif
