// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>

// Seek by musical time. Lanes can be edited during playback and the
// tracker order restarts on scene entry, including manual cues.
static unsigned at_tick(const Engine *e, int t, int tick) {
    const PadLane *lane=&e->song.automation.lane[t];
    int lo=0, hi=lane->count;
    while (lo<hi) {
        int mid=(lo+hi)/2;
        int time=scene_time(e,t+1,lane->point[mid].tick,mid ? lane->point[mid-1].tick : 0,
                            mid+1<lane->count ? lane->point[mid+1].tick : MAX_STEPS*TICKS);
        if (time<=tick) lo=mid+1;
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
        } else p->playback=e->loop_phrase==EMPTY ? at_tick(e,t,tick) : 0;
        if (p->playback || p->live) e->pads_active=true;
    }
    if (full) {
        e->song.automation=e->pass;
        e->writing=false;
        e->pass_ready=true;
    }
}

// Resolve destinations independently. A live right pad must not turn a
// recorded filter sweep into a steering force (or vice versa).
enum { LEFT_PAIR=0x3fff|PAD_LEFT, RIGHT_PAIR=(0x3fff<<14)|PAD_RIGHT };
static unsigned pair(unsigned recorded, unsigned live, unsigned mask) {
    return live&mask ? live : recorded;
}

static bool legacy(const Engine *e, int t) {
    return !recording(e,t) && (e->song.automation.legacy_pads&(1u<<t));
}

// Tracker attacks precede performance_tick and pad_tick. Read this edge's
// quantized word here too, including the very first note and order wraps.
unsigned tracker_pad(const Engine *e, int t, bool boundary) {
    const PadLane *lane=&e->song.automation.lane[t];
    unsigned live=e->pad[t].live, v=0;
    if (recording(e,t) && !boundary) live=e->pad[t].playback;
    if (e->borrowed) v=legacy(e,t) ? 0 : e->pad[t].playback;
    else if (!recording(e,t) && lane->count && !legacy(e,t) && e->loop_phrase==EMPTY) {
        int step=e->song_step;
        if (boundary && !e->tick) {
            step++;
            if (order_start(e)) step=0;
        }
        v=at_tick(e,t,step*TICKS+e->tick);
    }
    unsigned l=pair(v,live,LEFT_PAIR), r=pair(v,live,RIGHT_PAIR);
    return ((l&PAD_STEER) ? l&LEFT_PAIR : 0) |
           ((r&PAD_STEER) && !arpeg_enabled(&e->song,t) ? r&RIGHT_PAIR : 0);
}

int steer_pitch(const Song *s, int note, int steps, int octaves) {
    if (degree_mode(&s->tuning)) note+=steps;
    else if (steps) {
        const Scale *scale=&scales[s->scale];
        note=snap_note(s,note);
        int key=(note-s->root+144)%12, i=0;
        while (i<scale->n && scale->semitone[i]!=key) i++;
        int d=i+steps;
        while (d<0) { d+=scale->n; note-=12; }
        while (d>=scale->n) { d-=scale->n; note+=12; }
        note+=scale->semitone[d]-key;
    }
    return wrap_note(s,note+octaves*s->tuning.n);
}

int tracker_pitch(const Song *s, int note, unsigned word) {
    return steer_pitch(s,note,lroundf(7.f*pad_axis(word,0)/PAD_RANGE),
                        lroundf(2.f*pad_axis(word,2)/PAD_RANGE));
}

int steer_level(int level, float y) {
    return y ? level+lroundf(y*(y<0 ? level-1 : 100-level)) : level;
}

// Require an actual return, not a crossing of zero in the audio slew.
// Original lanes retain each model's original release threshold.
bool pad_flick(Engine *e, int t, bool push, bool release) {
    TrackPad *p=e->pad+t;
    Generator *g=e->generator+t;
    unsigned axes=arpeg_enabled(&e->song,t) ? 0x3fff : 0xfffffff;
    if (!p->legacy) release=(!(p->target&PAD_STEER) || !(p->target&axes)) && fabsf(p->x)<.07f && fabsf(p->y)<.07f;
    bool fire=push && !g->pushed;
    if (push) g->pushed=true;
    else if (release) g->pushed=false;
    return fire;
}

// Where the thumb is now, without the glide. The right stick wins. Returns
// zero if neither steers.
unsigned stick_target(const Engine *e, int t, float *x, float *y) {
    unsigned v=e->pad[t].target;
    *x=*y=0;
    if (!(v&PAD_STEER)) return 0;
    if (arpeg_enabled(&e->song,t)) v&=0x3fff;
    int i=pad_axis(v,2) || pad_axis(v,3) ? 2 : 0;
    *x=pad_axis(v,i)/(float)PAD_RANGE;
    *y=pad_axis(v,i+1)/(float)PAD_RANGE;
    return *x || *y;
}

static float approach(float value, float target) {
    value+=.125f*(target-value);
    return fabsf(value)<.0001f ? 0 : value;
}

void pad_control(Engine *e, float sum[][DESTS]) {
    e->pads_active=false;
    for (int t=0; t<TRACKS; t++) {
        TrackPad *p=&e->pad[t];
        unsigned v=p->playback, live=recording(e,t) ? 0 : p->live;
        if (!track_enabled(&e->song,t)) v=live=0;
        unsigned l=pair(v,live,LEFT_PAIR), r=pair(v,live,RIGHT_PAIR);
        bool old=legacy(e,t), arp=arpeg_enabled(&e->song,t);
        int type=e->generator[t].scene.type;
        bool shared=type>=BOUNCING_BALL;
        bool left=l&PAD_STEER, old_right=old && !(live&RIGHT_PAIR);
        bool right=(r&PAD_STEER) && !arp && (shared || !old_right);
        p->target=(l&LEFT_PAIR)|(r&RIGHT_PAIR)|((live ? live : v)&PAD_STEER);
        p->legacy=old && !live;
        p->clip=type==LOOP ? ((left && (!old || (live&LEFT_PAIR)) ? l&LEFT_PAIR : 0) |
                             (right ? r&RIGHT_PAIR : 0)) : 0;
        p->assist[0]=p->assist[1]=false;
        // Clear the exponential tail before it reaches subnormal values.
        for (unsigned mask=p->slew; mask; mask&=mask-1) {
            int i=__builtin_ctz(mask);
            if (fabsf(e->mod[t][i])<1e-7f) {
                e->mod[t][i]=0;
                p->slew&=~(1u<<i);
            }
        }
        if (!p->target && !p->x && !p->y && !p->rx && !p->ry && !p->slew) continue;
        e->pads_active=true;
        float x=pad_axis(l,0)/(float)PAD_RANGE, y=pad_axis(l,1)/(float)PAD_RANGE;
        float rx=pad_axis(r,2)/(float)PAD_RANGE, ry=pad_axis(r,3)/(float)PAD_RANGE;
        if (!left) {
            sum[t][MOD_CUTOFF]=x;
            sum[t][MOD_RES]=y;
            if (x) p->slew|=1u<<MOD_CUTOFF;
            if (y) p->slew|=1u<<MOD_RES;
            x=y=0;
        }
        if (right && shared && (r&RIGHT_PAIR)) { x=rx; y=ry; }
        p->x=approach(p->x,x);
        p->y=approach(p->y,y);
        p->rx=approach(p->rx,right && !shared ? rx : 0);
        p->ry=approach(p->ry,right && !shared ? ry : 0);
        if (right && type==LOOP) {
            sum[t][MOD_CUTOFF]+=ry;
            if (ry) p->slew|=1u<<MOD_CUTOFF;
        }
        if (right || arp) continue;
        sum[t][MOD_DELAY_SEND]=rx;
        sum[t][MOD_ROOM_SEND]=ry;
        if (rx) p->slew|=1u<<MOD_DELAY_SEND;
        if (ry) p->slew|=1u<<MOD_ROOM_SEND;
        p->assist[0]=!old_right && rx>0;
        p->assist[1]=!old_right && ry>0;
    }
}
