// SPDX-License-Identifier: GPL-3.0-or-later
#include "midi.h"

bool midi_parse(MidiParser *p, uint8_t b, MidiEvent *event) {
    return midi_read(p,b,event,false);
}

bool midi_read(MidiParser *p, uint8_t b, MidiEvent *event, bool cc) {
    if (b>=0xf8) {
        if (b!=0xf8 && b!=0xfa && b!=0xfc) return false;
        *event=(MidiEvent){.type=b==0xf8 ? MIDI_CLOCK : b==0xfa ? MIDI_START : MIDI_STOP};
        return true;
    }
    if (b&128) {
        // System common and SysEx cancel running status. Ignore their data.
        *p=(MidiParser){.status=b<0xf0 ? b : 0};
        return false;
    }
    int type=p->status>>4;
    if (!type || type==12 || type==13) return false;
    if (!p->pending) { p->first=b; p->pending=true; return false; }
    p->pending=false;
    *event=(MidiEvent){MIDI_OFF,p->status&15,p->first,b};
    switch (type) {
    case 8: return true;
    case 9: if (b) event->type=MIDI_ON; return true;
    case 11:
        if (p->first!=64) { event->type=MIDI_CC; return cc; }
        event->type=MIDI_PEDAL;
        event->value=b>=64;
        return true;
    case 14:
        event->type=MIDI_BEND;
        event->value=(b<<7)+p->first-8192;
        return true;
    default: return false;
    }
}
