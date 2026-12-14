// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>

// Seek by musical time. Lanes can be edited during playback and the
// tracker order restarts on scene entry, including manual cues.
static unsigned at_tick(const PadLane *lane, int tick) {
    int lo=0, hi=lane->count;
    while (lo<hi) {
        int mid=(lo+hi)/2;
        if (lane->point[mid].tick<=tick) lo=mid+1;
        else hi=mid;
    }
    return lo ? lane->point[lo-1].word : 0;
}

static bool recording(const Engine *e, int t) {
    return e->writing && (!e->write_track || e->write_track==t+1);
}

static void append(PadLane *lane, int tick, unsigned word) {
    unsigned last=lane->count ? lane->point[lane->count-1].word : 0;
    if (last!=word && tick<MAX_STEPS*TICKS && lane->count<MOVES)
        lane->point[lane->count++]=(PadMove){tick,word};
}

void pad_finish(Engine *e) {
    for (int t=0; t<TRACKS; t++) if (recording(e,t))
        append(&e->pass.lane[t],e->song_step*TICKS+e->tick+1,0);
}

void pad_tick(Engine *e) {
    int tick=e->song_step*TICKS+e->tick;
    bool full=false;
    for (int t=0; t<TRACKS; t++) {
        TrackPad *p=e->pad+t;
        if (recording(e,t)) {
            // Monitor the quantized take through the exact replay path.
            PadLane *lane=&e->pass.lane[t];
            p->playback=track_enabled(&e->song,t) ? p->live : 0;
            append(lane,tick,p->playback);
            if (lane->count==MOVES) full=true;
        } else p->playback=e->loop_phrase==EMPTY ? at_tick(&e->song.automation.lane[t],tick) : 0;
        if (p->playback || p->live) e->pads_active=true;
    }
    if (full) {
        e->song.automation=e->pass;
        e->writing=false;
        e->pass_ready=true;
    }
}

// Each pad overrides just its own recorded pair. The modulation mixer
// slews the four FX destinations, then voices ramp coefficients per sample.
void pad_control(Engine *e, float sum[][DESTS]) {
    const unsigned left=0x3fff|PAD_LEFT|PAD_STEER, right=(0x3fffu<<14)|PAD_RIGHT;
    e->pads_active=false;
    for (int t=0; t<TRACKS; t++) {
        TrackPad *p=&e->pad[t];
        unsigned v=p->playback, live=recording(e,t) ? 0 : p->live;
        if (live&left) v=(v&right)|(live&left);
        if (live&right) v=(v&left)|(live&right);
        p->target=track_enabled(&e->song,t) ? v : 0;
        // Clear the exponential tail before it reaches subnormal values.
        // Only touch destinations this pad actually moved.
        for (unsigned mask=p->slew; mask; mask&=mask-1) {
            int i=__builtin_ctz(mask);
            if (fabsf(e->mod[t][i])<1e-7f) {
                e->mod[t][i]=0;
                p->slew&=~(1u<<i);
            }
        }
        if (!p->target && !p->x && !p->y && !p->slew) continue;
        e->pads_active=true;
        v=p->target;
        float x=pad_axis(v,0)/(float)PAD_RANGE, y=pad_axis(v,1)/(float)PAD_RANGE;
        // The three newer tools can also be played with the right pad.
        // An active arpeggiator retains that pad for rate and gate.
        bool steer_right=(v&PAD_STEER) && e->generator[t].scene.type>=BOUNCING_BALL &&
                         !arpeg_enabled(&e->song,t) && (v&right);
        if (steer_right) {
            x=pad_axis(v,2)/(float)PAD_RANGE;
            y=pad_axis(v,3)/(float)PAD_RANGE;
        }
        if (!(v&PAD_STEER)) {
            sum[t][MOD_CUTOFF]=x;
            sum[t][MOD_RES]=y;
            if (x) p->slew|=1u<<MOD_CUTOFF;
            if (y) p->slew|=1u<<MOD_RES;
            x=y=0;
        }
        p->x+=0.125f*(x-p->x);
        p->y+=0.125f*(y-p->y);
        if (fabsf(p->x)<0.0001f) p->x=0;
        if (fabsf(p->y)<0.0001f) p->y=0;
        if (steer_right || arpeg_enabled(&e->song,t)) continue;
        sum[t][MOD_DELAY_SEND]=pad_axis(v,2)/(float)PAD_RANGE;
        sum[t][MOD_ROOM_SEND]=pad_axis(v,3)/(float)PAD_RANGE;
        if (sum[t][MOD_DELAY_SEND]) p->slew|=1u<<MOD_DELAY_SEND;
        if (sum[t][MOD_ROOM_SEND]) p->slew|=1u<<MOD_ROOM_SEND;
    }
}
