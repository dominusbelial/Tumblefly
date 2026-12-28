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
    atomic_store_explicit(&u->queue->pressure,0,memory_order_relaxed);
    Sticks *s=&u->sticks;
    s->direction=s->combo=s->linger=0;
    s->knob=(Encoder){0};
    for (int i=0; i<4; i++) {
        s->virtual[i]=s->smooth[i]=0;
        if (abs(s->axis[i]-s->centre[i])>4096) s->blocked[i/2]=true;
    }
    for (int t=0; t<TRACKS; t++) if (s->word[t]) {
        unsigned v=s->word[t];
        if (!(v&PAD_LEFT)) {
            v&=~0x3fffu;
            if (!(v&PAD_RIGHT)) v&=~PAD_STEER;
        }
        if (!(v&PAD_RIGHT)) v&=~(0x3fffu<<14);
        publish_pad(u,t,v);
    }
}

void stick_reset(UI *u) {
    stick_leave(u);
    for (int t=0; t<TRACKS; t++) publish_pad(u,t,0);
}

void stick_mode(UI *u) {
    u->prefs.steer=!u->prefs.steer;
    unsigned v=u->sticks.word[u->track];
    if (v) publish_pad(u,u->track,u->prefs.steer ? v|PAD_STEER : v&~PAD_STEER);
    u->sticks.linger=0;
    settings_save(u);
}

void stick_click(UI *u, int side) {
    if (!stick_home(u) || u->add_tile) return;
    if (u->screen==VIEW && u->view.fullscreen) u->view.reveal=SDL_GetTicks()+2400;
    Sticks *s=&u->sticks;
    unsigned v=s->word[u->track], flag=side ? PAD_RIGHT : PAD_LEFT;
    if (v&flag) {
        s->blocked[side]=true;
        for (int j=2*side; j<2*side+2; j++) {
            s->virtual[j]=0;
            s->smooth[j]=pad_axis(v,j)/(float)PAD_RANGE;
        }
    } else if (u->prefs.steer) v|=PAD_STEER;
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
    unsigned pressure=u->keys && !u->menu && a[1]>0 ? lroundf(PAD_RANGE*a[1]) : 0;
    atomic_store_explicit(&u->queue->pressure,pressure,memory_order_relaxed);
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
        if (!(v&(PAD_LEFT|PAD_RIGHT))) {
            v&=~PAD_STEER;
            if (v && u->prefs.steer) v|=PAD_STEER;
        }
        if (s->linger) s->linger--;
        if (v!=s->word[t]) {
            int change=0;
            for (int i=0; i<4; i++) {
                int delta=abs(pad_axis(v,i))-abs(pad_axis(s->word[t],i));
                if (delta>change) { change=delta; s->last_axis=i; }
            }
            if (change) { s->gesture=v; s->linger=42; }
            publish_pad(u,t,v);
        }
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

// Keep the four axes in pad_axis order. The later models share one
// destination between pads. The earlier tools have two independent pairs.
#define P(label) {label,-100,100,PAD_PERCENT,false}
#define D(label,n) {label,-n,n,PAD_STEPS,false}
#define F(label) {label,-100,100,PAD_PERCENT,true}
#define BOTH(x,y) {"STEER",{x,y,x,y}}
static const StickMap fx_map={"FX",{P("CUTOFF"),P("RESONANCE"),P("ECHO"),P("REVERB")}};
static const StickMap steer_maps[SOURCES]={
    [PHRASE_SOURCE]={"STEER",{D("STEPS",7),P("THIN/FILL"),D("OCTAVE",2),P("VELOCITY")}},
    [TUMBLER]={"STEER",{P("TILT X"),P("TILT Y"),P("SPIN"),P("GRAVITY")}},
    [BUTTERFLY]={"STEER",{P("CHAOS"),P("SPEED"),D("OCTAVE",2),P("VELOCITY")}},
    [ORRERY]={"STEER",{P("PACE"),P("FINE PACE"),D("OCTAVE",2),P("VELOCITY")}},
    [FIREFLIES]={"STEER",{P("COUPLING"),P("FLASH RATE"),D("OCTAVE",2),P("VELOCITY")}},
    [LIFE]={"STEER",{P("PLANT X"),P("PLANT Y"),P("ROW"),D("PAINT",8)}},
    [PENDULUMS]={"STEER",{P("SWING"),P("STRIKE"),D("SPREAD",3),P("THIN")}},
    [DOUBLE_PENDULUM]={"STEER",{P("INNER"),P("OUTER"),P("DAMPING"),P("VELOCITY")}},
    [RAIN]={"STEER",{P("WIND X"),P("WIND Y"),P("RIPPLE"),P("DROPS")}},
    [SWARM]={"STEER",{P("TARGET X"),P("TARGET Y"),P("COHESION"),P("SPEED")}},
    [RINGS]={"STEER",{P("ROTATE"),P("FINE TURN"),P("HITS"),P("CHANCE")}},
    [LOOP]={"STEER",{{"SCRUB",-50,50,PAD_PERCENT,false},{"REPEAT",4,32,PAD_REPEAT,false},
                     {"SLICE",1,SLICES,PAD_SLICE,false},P("CUTOFF")}},
    [BOUNCING_BALL]=BOTH(P("AIM"),F("THROW")),
    [LOGISTIC]={"STEER",{{"R",2800,4000,PAD_R,false},{"-",0,0,PAD_IDLE,false},
                         {"R",2800,4000,PAD_R,false},{"-",0,0,PAD_IDLE,false}}},
    [AUTOMATON]=BOTH(P("FLIP"),P("CENTRE")),
    [SPRING_CHAIN]=BOTH(P("AIM"),F("PLUCK")),
    [MAGNET_PENDULUM]=BOTH(F("NUDGE"),F("NUDGE")),
    [SANDPILE]=BOTH(P("DROP X"),P("DROP Y")),
    [PREDATOR_PREY]=BOTH(F("ADD POP"),F("ADD POP")),
    [MARKOV]=BOTH(F("SURPRISE"),F("SURPRISE")),
    [BATTLE]=BOTH(P("AIM"),F("BIG BLOW")),
    [GEARS]=BOTH(P("HOLD"),F("PUSH")),
    [PINBALL]={"STEER",{P("FLIP L/R"),P("LEFT FLIP"),P("FLIP L/R"),P("RIGHT FLIP")}},
    [PLANT]=BOTH(P("BEND"),F("PRUNE")),
    [MARBLES]=BOTH(F("FLIP"),F("DROP")),
    [BILLIARDS]=BOTH(P("AIM"),P("POWER")),
    [DRUM_SKIN]=BOTH(P("HIT X"),P("HIT Y")),
    [LIGHTNING]=BOTH(F("CALL BOLT"),F("CALL BOLT")),
    [TIDES]=BOTH(P("MOON 2"),P("MOON 1")),
    [SLIME]=BOTH(P("FOOD X"),P("FOOD Y")),
    [BAMBOO]=BOTH(P("TUBE"),P("WATER")),
    [SEASHORE]=BOTH(F("BIG WAVE"),F("BIG WAVE")),
    [THUNDERSTORM]=BOTH(F("CALL STRIKE"),F("CALL STRIKE")),
    [DNA]=BOTH(F("MUTATE"),F("MUTATE"))
};
#undef BOTH
#undef F
#undef D
#undef P

StickMap stick_map(const UI *u, int t, bool steer, bool legacy) {
    int type=u->song.source[t].param[SOURCE_TYPE];
    StickMap m=steer ? steer_maps[type] : fx_map;
    if (steer && legacy && type<BOUNCING_BALL) {
        m.axis[2]=fx_map.axis[2];
        m.axis[3]=fx_map.axis[3];
        if (!type || type==LOOP)
            m.axis[0]=m.axis[1]=(StickAxis){"OLD TAKE",0,0,PAD_IDLE,false};
    }
    if (arpeg_enabled(&u->song,t)) {
        m.axis[2]=(StickAxis){"RATE",0,ARPEG_RATES-1,PAD_RATE,false};
        m.axis[3]=(StickAxis){"GATE",1,100,PAD_GATE,false};
    }
    return m;
}

unsigned pad_display(const UI *u, int t) {
    return u->playing ? u->live.pad[t] : u->sticks.word[t];
}

bool stick_steer(const UI *u, int t) {
    unsigned v=u->sticks.word[t] ? u->sticks.word[t] : pad_display(u,t);
    return v ? !!(v&PAD_STEER) : u->prefs.steer;
}

void stick_readout(const UI *u, char out[32]) {
    int t=u->track;
    const Sticks *s=&u->sticks;
    const int *p=u->song.source[t].param;
    unsigned v=s->word[t] ? s->word[t] : pad_display(u,t);
    bool steer=stick_steer(u,t);
    bool legacy=!s->word[t] && !u->writing && (u->song.automation.legacy_pads&(1<<t));
    StickMap m=stick_map(u,t,steer,legacy);
    out[0]=0;
    if (!(v&0xfffffff) && s->linger && steer==!!(s->gesture&PAD_STEER)) v=s->gesture;
    if (!(v&0xfffffff)) return;
    if (steer && !u->playing) { snprintf(out,32,"PLAY TO STEER"); return; }
    int i=s->last_axis;
    if (!s->word[t] || !pad_axis(v,i)) {
        i=0;
        for (int j=1; j<4; j++) if (abs(pad_axis(v,j))>abs(pad_axis(v,i))) i=j;
    }
    if (steer && p[SOURCE_TYPE]>=BOUNCING_BALL && !arpeg_enabled(&u->song,t) &&
        (v&(0x3fffu<<14))) i=abs(pad_axis(v,2))>abs(pad_axis(v,3)) ? 2 : 3;
    if (steer && m.axis[1].flick && u->live.pushed[t] && (i<2 || !arpeg_enabled(&u->song,t))) {
        snprintf(out,32,"CENTRE TO REARM");
        return;
    }
    const StickAxis *a=m.axis+i;
    int x=pad_axis(v,i);
    float f=x/(float)PAD_RANGE;
    if (a->flick) {
        const char *name=a->name;
        if (p[SOURCE_TYPE]==DNA && (i&1) && x<0) name="RESTORE";
        if (p[SOURCE_TYPE]==PREDATOR_PREY) name=x>0 ? "ADD PREY" : "ADD PREDATOR";
        if (p[SOURCE_TYPE]==BOUNCING_BALL && x>0) name="DOWN TO THROW";
        if (p[SOURCE_TYPE]==GEARS && x<0) name="REVERSE";
        if (p[SOURCE_TYPE]==MARBLES) name=i&1 ? x>0 ? "DROP A MARBLE" : "FLIP FIRST SWITCH" : x>0 ? "FLIP RIGHT SWITCH" : "FLIP LEFT SWITCH";
        snprintf(out,32,"%s",name);
    } else if (a->unit==PAD_R) {
        int r=p[MAP_R];
        snprintf(out,32,"R %.3f",(r+f*(x<0 ? r-a->min : a->max-r))*.001);
    } else if (a->unit==PAD_IDLE) snprintf(out,32,"%s",p[SOURCE_TYPE]==LOGISTIC ? "LEFT/RIGHT FOR R" : "OLD TAKE");
    else if (a->unit==PAD_REPEAT) {
        int n=loop_repeat(x);
        if (n) snprintf(out,32,"REPEAT 1/%d",n);
        else snprintf(out,32,"REPEAT OFF");
    } else if (a->unit==PAD_SLICE) {
        const Instrument *patch=u->song.instrument+p[PATCH_ID];
        const Sample *sample=u->bank->slot+patch->param[SLOT];
        int first,limit;
        loop_region(patch,p,sample->frames,&first,&limit);
        int n=loop_cuts(&patch->slices,first,limit,NULL);
        int slice=loop_slice(x,n ? n : 8);
        if (slice) snprintf(out,32,"SLICE %d",slice);
        else snprintf(out,32,"SLICE OFF");
    } else if (a->unit==PAD_RATE || a->unit==PAD_GATE) {
        const Arpeggiator *arp=u->song.arpeg+t;
        snprintf(out,32,"%s  GATE %d%%",arpeg_rates[arpeg_rate(arp,v)],arpeg_gate(arp,v));
    } else if (p[SOURCE_TYPE]==GEARS && a->unit==PAD_PERCENT) {
        int n=p[GEAR_WHEELS], wheel=(int)((.5f+.5f*f)*n);
        if (fabsf(f)>.2f) snprintf(out,32,"HOLD WHEEL %d",1+(wheel<n ? wheel : n-1));
        else snprintf(out,32,"SIDE TO HOLD");
    } else snprintf(out,32,"%s %+ld%s",a->name,lroundf(f*a->max),a->unit==PAD_PERCENT ? "%" : "");
}
