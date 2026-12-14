// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <math.h>
#include <stdlib.h>

static float unit(float x) { return x>1 ? 1 : x< -1 ? -1 : x; }

// Clockwise is positive. Integrate sub-detent travel and take the shorter
// arc at the seam. Crossing the centre never counts as a half turn.
int encoder_turn(Encoder *k, float x, float y) {
    if (x*x+y*y<0.25f) { *k=(Encoder){0}; return 0; }
    float angle=atan2f(-y,x);
    float delta=remainderf(angle-k->angle,6.28318531f);
    k->angle=angle;
    if (!k->tracking) { k->tracking=true; return 0; }
    if (fabsf(delta)>1.6f) { k->remainder=0; return 0; }
    float speed=fabsf(delta);
    k->remainder+=delta*(speed>0.32f ? 3 : speed>0.16f ? 2 : 1);
    int steps=k->remainder/0.22f;
    k->remainder-=steps*0.22f;
    return steps>6 ? 6 : steps< -6 ? -6 : steps;
}

static void publish_pad(UI *u, int t, unsigned word) {
    u->sticks.word[t]=word;
    atomic_store_explicit(&u->queue->pad[t],word,memory_order_relaxed);
}

void stick_leave(UI *u) {
    Sticks *s=&u->sticks;
    s->direction=s->combo=0;
    s->knob=(Encoder){0};
    for (int i=0; i<4; i++) {
        s->virtual[i]=s->smooth[i]=0;
        if (abs(s->axis[i]-s->centre[i])>4096) s->blocked[i/2]=true;
    }
    for (int t=0; t<TRACKS; t++) if (s->word[t]) {
        unsigned v=s->word[t];
        if (!(v&PAD_LEFT)) {
            v&=~0x3fffu;
            if (!(v&PAD_RIGHT) || u->song.source[t].param[SOURCE_TYPE]<BOUNCING_BALL)
                v&=~PAD_STEER;
        }
        if (!(v&PAD_RIGHT)) v&=~(0x3fffu<<14);
        publish_pad(u,t,v);
    }
}

void stick_reset(UI *u) {
    stick_leave(u);
    for (int t=0; t<TRACKS; t++) publish_pad(u,t,0);
}

void stick_click(UI *u, int side) {
    if (!stick_home(u) || u->add_tile) return;
    Sticks *s=&u->sticks;
    unsigned v=s->word[u->track], flag=side ? PAD_RIGHT : PAD_LEFT;
    if (v&flag) {
        s->blocked[side]=true;
        for (int j=2*side; j<2*side+2; j++) {
            s->virtual[j]=0;
            s->smooth[j]=pad_axis(v,j)/(float)PAD_RANGE;
        }
    } else if (!side && u->prefs.steer) v|=PAD_STEER;
    publish_pad(u,u->track,v^flag);
}

void stick_direction(UI *u, int action) {
    Sticks *s=&u->sticks;
    int i=2*(s->combo-1)+(action<=DOWN);
    s->virtual[i]=unit(s->virtual[i]+(action==UP || action==RIGHT ? 0.06f : -0.06f));
}

static float calibrated(Sticks *s, int i) {
    int d=s->axis[i]-s->centre[i];
    // Follow slow centre drift only inside the dead band. Rescale each
    // half independently so a displaced centre still reaches both ends.
    if (abs(d)<=4096) {
        if (abs(s->axis[i])<8192) s->centre[i]+=d/32;
        return 0;
    }
    int span=32767+(d<0 ? s->centre[i] : -s->centre[i]);
    return copysignf(unit((abs(d)-4096.f)/(span-4096)),d);
}

void stick_tick(UI *u) {
    Sticks *s=&u->sticks;
    float a[4];
    for (int i=0; i<4; i++) a[i]=calibrated(s,i);
    for (int i=0; i<2; i++) if (s->blocked[i]) {
        if (!a[2*i] && !a[2*i+1]) s->blocked[i]=false;
        a[2*i]=a[2*i+1]=0;
    }
    if (u->job.pending || u->picker==STICK_SETUP || u->layer || (u->keys && !u->menu)) return;
    if (stick_home(u)) {
        if (u->add_tile) return;
        int t=u->track;
        unsigned v=s->word[t];
        if (s->combo) for (int j=UP; j<=RIGHT; j++) if (u->held[j]) stick_direction(u,j);
        if (u->held[R] && !u->consumed[R]) a[0]=a[1]=0;
        for (int i=0; i<4; i++) {
            if (v&(i<2 ? PAD_LEFT : PAD_RIGHT)) continue;
            float target=s->combo==1+i/2 ? s->virtual[i] : a[i];
            s->smooth[i]+=0.36f*(target-s->smooth[i]);
            if (fabsf(s->smooth[i])<0.001f) s->smooth[i]=0;
            v=pad_set(v,i,lroundf(PAD_RANGE*s->smooth[i]));
        }
        if (!(v&PAD_LEFT)) {
            v&=~PAD_STEER;
            bool right=u->song.source[t].param[SOURCE_TYPE]>=BOUNCING_BALL &&
                       !arpeg_enabled(&u->song,t) && (v&(0x3fffu<<14));
            if (((v&0x3fff) || right) && u->prefs.steer) v|=PAD_STEER;
        }
        if (v!=s->word[t]) publish_pad(u,t,v);
        return;
    }
    // Navigation repeats like the D-pad without taking ownership of its
    // held bits. The dominant axis wins on diagonals.
    int d=0;
    if (fabsf(a[0])>0.5f || fabsf(a[1])>0.5f)
        d=1+(fabsf(a[0])>fabsf(a[1]) ? (a[0]>0 ? RIGHT : LEFT) : (a[1]>0 ? UP : DOWN));
    if (d && (d!=s->direction || --s->repeat<=0)) {
        s->repeat=d!=s->direction ? 21 : 5;
        stick_edit(u,d-1,0);
    }
    s->direction=d;
    int steps=encoder_turn(&s->knob,a[2],a[3]);
    if ((u->history.gesture==TURN_GESTURE && !s->knob.tracking) ||
        (u->history.gesture>=MOVE_GESTURE && !d)) u->history.join=false;
    if (steps) stick_edit(u,steps>0 ? RIGHT : LEFT,abs(steps));
}
