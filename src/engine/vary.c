// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <stdlib.h>
#include <string.h>

const char *const vary_group[V_GROUPS]={"KEY","TEMPO","GROOVE","NOTES","CHORDS","SOUNDS","TOOLS","MODS","FX","MOVES"};
const char *const vary_amount[3]={"SMALL","MEDIUM","WILD"};

// One stream per group and object. Skipping a locked object cannot roll
// another one. Repeated snapshots of a patch get the same edits.
typedef struct { uint32_t state; int size; } Roll;
static Roll stream(const Variation *v, int group, unsigned id) {
    uint32_t seed=v->overrides&(1u<<group) ? v->group[group] : v->seed;
    return (Roll){seed+0x9e3779b9u*(group+1)+0x85ebca6bu*id,1<<v->amount};
}
static int pick(Roll *r, int n) {
    uint32_t x=(r->state+=0x9e3779b9u);
    x=(x^(x>>16))*0x7feb352du;
    x=(x^(x>>15))*0x846ca68bu;
    return (x^(x>>16))%n;
}
static int clamp(int x, int lo, int hi) { return x<lo ? lo : x>hi ? hi : x; }
static int shift(Roll *r, int n) {
    int d=pick(r,2*n);
    return d<n ? d-n : d-n+1;
}
static int vary(Roll *r, int x, int range, int lo, int hi) {
    if (!range || lo==hi) return x;
    int d=shift(r,range);
    return clamp(x+((x==lo || x==hi) && (x+d<lo || x+d>hi) ? -d : d),lo,hi);
}
static bool on(const Variation *v, int g) { return v->groups&(1u<<g); }

static int mode(int scale, Roll r) {
    static const int minor[]={MINOR,DORIAN,PHRYGIAN,HARMONIC_MINOR,MELODIC_MINOR,HUNGARIAN_MINOR};
    static const int major[]={MAJOR,LYDIAN,MIXOLYDIAN};
    if (r.size==4) return (scale+1+pick(&r,SCALES-1))%SCALES;
    for (int i=0; i<6; i++) if (minor[i]==scale) return minor[(i+1+pick(&r,r.size+1))%6];
    for (int i=0; i<3; i++) if (major[i]==scale) return major[(i+1+pick(&r,r.size))%3];
    return scale;
}

static void chords(Progression *p, Roll r) {
    for (int i=0; i<p->count; i++) {
        Chord *c=p->chord+i;
        if (p->count>1 && i && pick(&r,4)>=r.size+1) continue;
        bool minor=c->quality==MIN || c->quality==MIN7;
        int choice=pick(&r,2+r.size);
        if (choice==5 && i+1<p->count) {
            c->degree=2; c->quality=MIN7;
            c++; c->degree=7; c->quality=DOM7; i++;
        } else if (choice==2) {
            c->degree=(c->degree+(minor ? 3 : 9))%12;
            c->quality=minor ? MAJ : MIN;
        } else if (choice==3) c->quality=minor ? MAJ : MIN;
        else if (choice) c->quality=c->quality==SUS4 ? SUS2 : SUS4;
        else c->quality=minor ? (c->quality==MIN ? MIN7 : MIN) :
                        c->quality==MAJ7 ? MAJ : c->degree==7 ? DOM7 : MAJ7;
    }
}

// Keep clocks, population, polyphony, sample bounds and learned offsets.
// The root is added at playback (also to Markov's packed observations).
static void tool(Source *src, Arpeggiator *arp, Roll r) {
    static const int field[SOURCES][2]={
        [TUMBLER]={SPIN,GRAVITY}, [BUTTERFLY]={CHAOS,SPEED},
        [ORRERY]={ECCENTRICITY,SWING}, [FIREFLIES]={COUPLING,FREQ_SPREAD},
        [LIFE]={GENERATION,FILL}, [PENDULUMS]={AMPLITUDE,WAVE_DAMP},
        [DOUBLE_PENDULUM]={ARM_RATIO,START_ANGLE}, [RAIN]={RIPPLE_SPEED,WATER_DAMP},
        [SWARM]={COHESION,FLOCK_SPEED}, [LOOP]={L_FADE,L_CHANCE},
        [BOUNCING_BALL]={RESTITUTION,FLOOR_TILT}, [LOGISTIC]={MAP_R,MAP_THRESHOLD},
        [AUTOMATON]={CELL_RULE,CELL_RATE}, [SPRING_CHAIN]={SPRING_TENSION,PROBE_POS},
        [MAGNET_PENDULUM]={MAGNET_PULL,MAGNET_DRAG}, [SANDPILE]={DROP_POS,GRAIN_MAP},
        [PREDATOR_PREY]={BIRTH_RATE,BALANCE}, [MARKOV]={TEMPERATURE,PLAY_DENSITY}
    };
    int *p=src->param, type=p[SOURCE_TYPE];
    if (arp->mode) arp->gate=vary(&r,arp->gate,5*r.size,1,100);
    if (type==RINGS) for (int i=0; i<p[N_RINGS]; i++) {
        int *a=p+i*RING_FIELDS;
        a[ROTATION]=(a[ROTATION]+32*a[R_STEPS]+shift(&r,r.size))%a[R_STEPS];
        a[ACCENT]=vary(&r,a[ACCENT],5*r.size,0,100);
    }
    else if (type) for (int i=0; i<2; i++) {
        int k=field[type][i], lo=source_min[k], hi=source_max[k];
        if (k==GENERATION) lo=p[k]; // Life and automaton may slow, never speed up
        if (k==CELL_RATE) hi=p[k];
        if (k==PLAY_DENSITY || k==L_CHANCE) {
            if (!p[k]) continue;
            lo=1;
        }
        // Avoid a dead automaton and keep dedicated drum mappings.
        if (k==CELL_RULE) { if (!p[k]) continue; lo=1; }
        if (k==GRAIN_MAP) { if (p[k]==GRAIN_DRUMS) continue; hi=GRAIN_COLUMNS; }
        p[k]=vary(&r,p[k],1+(hi-lo)*r.size/24,lo,hi);
    }
}

// Frozen M48a K-weighted response deltas in centi-LU. Two 20-point
// spans (80 ms for decay, 4 for crush), then a 40% cutoff span. See
// tools/levels.c. Integer interpolation avoids libm/PCM dependence.
typedef struct { int a,b,da,db,cut; } Colour;
static const Colour colour[TYPES]={
    {RESONANCE,DECAY,5,55,1}, {WIDTH,RESONANCE,-1,22,18},
    {RESONANCE,DECAY,31,55,26}, {RESONANCE,DECAY,5,55,1},
    {RESONANCE,DECAY,133,53,245}, {INDEX,RESONANCE,-31,84,51},
    {RESONANCE,DECAY,72,25,126}, {BRIGHTNESS,PICK,6,-27,7},
    {CLICK,BODY,0,40,0}, {POSITION,RESONANCE,87,10,5},
    {DETUNE,SAW_MIX,-21,-169,27}, {BAR2,BAR3,-8,-37,5},
    {HARDNESS,RING,32,111,9}, {GRAIN_POS,SPRAY,-323,139,130},
    {SECTION_SPREAD,BITE,122,2,12}, {AIR,VOWEL,1,-215,24},
    {BREATH,OVERBLOW,-2,-112,1}, {TENSION,STRIKE,14,32,1},
    {SUB_LEVEL,SATURATION,7,134,3}, {CHIP_CRUSH,RESONANCE,0,22,18}
};

static int colour_edit(int *p, Roll *r, int k, int span, int response) {
    int old=p[k], range=(span*r->size+7)/8;
    if (k==DECAY && range>old/4) range=old/4;
    p[k]=vary(r,old,range,param_min[k],param_max[k]);
    return response*(p[k]-old)/span;
}

static void sound(int *p, Roll r, bool hot) {
    const Colour *c=colour+p[TYPE];
    int lu=colour_edit(p,&r,c->a,c->a==CHIP_CRUSH ? 4 : 20,c->da);
    lu+=colour_edit(p,&r,c->b,c->b==DECAY ? 80 : 20,c->db);
    lu+=colour_edit(p,&r,CUTOFF,p[CUTOFF]*2/5,c->cut);
    int correction=clamp((lu+(lu<0 ? -50 : 50))/100,-2,2);
    // Reserve transient headroom for newly coincident attacks.
    if (hot) {
        correction+=r.size==1 ? 1 : 2;
        if (p[TYPE]==DRUM && (p[DRUM_MODEL]==OPEN_HAT || p[DRUM_MODEL]==CLOSED_HAT)) correction++;
    }
    p[TRIM]=clamp(p[TRIM]-correction,param_min[TRIM],param_max[TRIM]);
}

static bool percussion(const Instrument *a) {
    int type=a->param[TYPE];
    return type==DRUM || type==MEMBRANE || type==NOISE;
}

typedef struct {
    unsigned phrase[PHRASES], patch[INSTRUMENTS], drums;
    bool kit[INSTRUMENTS], slices[INSTRUMENTS];
    int low, high, beat;
    bool hot;
} Usage;

static void tempo_range(Usage *u, int bpm) {
    if (bpm<u->low) u->low=bpm;
    if (bpm>u->high) u->high=bpm;
}

static void scan(Usage *u, const SceneState *s) {
    tempo_range(u,s->bpm);
    if (meters[s->rhythm.meter].unit==2) u->beat=2;
    for (int t=0; t<TRACKS; t++) {
        u->patch[s->source[t].param[PATCH_ID]]|=1u<<t;
        for (int i=0; i<s->pad_count[t]; i++) u->patch[s->pads[t][i]]|=1u<<t;
    }
    for (int i=0; i<INSTRUMENTS; i++) {
        u->kit[i]|=percussion(s->instrument+i);
        u->slices[i]|=s->instrument[i].slices.count!=0;
    }
}

static void state(SceneState *s, const Variation *v, const Usage *u, int key, int tempo) {
    s->bpm+=tempo;
    if (on(v,V_KEY)) {
        s->root+=key;
        if (s->root<0) s->root+=12;
        if (s->root>127) s->root-=12;
        if (!degree_mode(&s->tuning)) s->scale=mode(s->scale,stream(v,V_KEY,1));
    }
    if (on(v,V_CHORDS)) chords(&s->progression,stream(v,V_CHORDS,0));
    for (int t=0; t<TRACKS; t++) if (!(v->locks&(1u<<t))) {
        if (on(v,V_TOOLS)) tool(&s->source[t],&s->arpeg[t],stream(v,V_TOOLS,t));
        if (on(v,V_GROOVE) && (u->drums&(1u<<t))) {
            Roll r=stream(v,V_GROOVE,PHRASES+t);
            Feel *f=s->feel+t;
            int swing=f->swing<0 ? s->rhythm.swing : f->swing;
            f->swing=vary(&r,swing,3*r.size,0,75);
            f->timing=vary(&r,f->timing,r.size,0,20);
            f->velocity=vary(&r,f->velocity,2*r.size,0,30);
        }
        if (on(v,V_FX)) {
            Roll r=stream(v,V_FX,t+1);
            for (int i=0; i<2; i++) {
                int *x=s->send[t]+i;
                if (*x) *x=vary(&r,*x,3*r.size,1,100);
            }
        }
    }
    if (on(v,V_SOUNDS)) for (int i=0; i<INSTRUMENTS; i++) {
        int *p=s->instrument[i].param;
        if ((u->patch[i]&v->locks) || (!u->patch[i] && !memcmp(p,default_instrument.param,sizeof default_instrument.param))) continue;
        sound(p,stream(v,V_SOUNDS,i),u->hot);
    }
}

static bool pitched(const Usage *u, unsigned owners, const Variation *v, const int *f) {
    int id=f[INSTRUMENT];
    return (unsigned)f[NOTE]<OFF && !(owners&v->drums) && !u->kit[id] && !u->slices[id];
}

// Constrain each edit by both neighbours in its lane. Preserve extrema,
// direction, and chromatic passing tones. The existing follow_note resolves
// the actual chord on each visit, even on different bars of a repeat.
static void melody(Song *s, const Usage *u, int p, int k, int key, int old_scale) {
    const Variation *v=&s->vary;
    int index[STEPS], pitch[STEPS], n=0, lo=127, hi=0;
    bool degree=degree_mode(&s->tuning);
    Roll r=stream(v,V_NOTES,p*VOICES+k);
    for (int j=0; j<STEPS; j++) {
        int *f=s->phrase[p][j][k].field;
        if (!pitched(u,u->phrase[p],v,f)) continue;
        int note=f[NOTE];
        bool chromatic=!degree && snap_pitch(scales+old_scale,s->root-key,note)!=note;
        if (key) {
            note=wrap_note(s,note+key);
            f[NOTE]=chromatic || degree ? note : snap_note(s,note);
        }
        if (chromatic) continue;
        index[n]=j;
        pitch[n++]=f[NOTE];
        if (f[NOTE]<lo) lo=f[NOTE];
        if (f[NOTE]>hi) hi=f[NOTE];
    }
    if (!on(v,V_NOTES)) return;
    int prev=0;
    for (int i=0; i<n; i++) {
        int x=pitch[i], y=x;
        if (i && x==pitch[i-1]) y=prev;
        else if (x!=lo && x!=hi && pick(&r,4)<=r.size) {
            int d=shift(&r,r.size);
            for (int j=0; j<abs(d); j++) {
                do y+=d<0 ? -1 : 1; while (y>lo && y<hi && !degree && snap_note(s,y)!=y);
            }
            if (y<lo || y>hi || (i && (x-pitch[i-1])*(y-prev)<=0)) y=x;
            for (int j=i+1; j<n; j++) if (pitch[j]!=x) {
                if ((pitch[j]-x)*(pitch[j]-y)<=0) y=x;
                break;
            }
        }
        s->phrase[p][index[i]][k].field[NOTE]=prev=y;
    }
}

static void groove(Song *s, const Usage *u, int p) {
    Roll r=stream(&s->vary,V_GROOVE,p);
    for (int k=0; k<VOICES; k++) {
        unsigned moved=0;
        for (int j=0; j<STEPS; j++) {
            Step *a=&s->phrase[p][j][k];
            int *f=a->field;
            if ((unsigned)f[NOTE]>=OFF || pitched(u,u->phrase[p],&s->vary,f) ||
                !(u->kit[f[INSTRUMENT]] || (u->phrase[p]&s->vary.drums))) continue;
            if (f[LEVEL]) f[LEVEL]=vary(&r,f[LEVEL],4*r.size,1,100);
            // Swap complete hit/rule pairs, never a tempo or cut, never
            // a beat anchor. Density (including ratchets) is unchanged.
            if (!(j%u->beat) || f[FX]!=NONE || (moved&(1u<<j)) || pick(&r,8)>=r.size) continue;
            int b=j+shift(&r,r.size);
            if ((unsigned)b>=STEPS || !(b%u->beat) || (moved&(1u<<b))) continue;
            Step *other=&s->phrase[p][b][k];
            if (other->field[FX]!=NONE || other->field[NOTE]==OFF ||
                (other->field[NOTE]!=EMPTY && pitched(u,u->phrase[p],&s->vary,other->field))) continue;
            Step tmp=*a; *a=*other; *other=tmp;
            StepRule rule=s->rule[p][j][k];
            s->rule[p][j][k]=s->rule[p][b][k]; s->rule[p][b][k]=rule;
            moved|=1u<<b;
        }
    }
}

static void effects(Song *s) {
    Roll r=stream(&s->vary,V_FX,0);
    int *b=s->bus, *f=s->fx;
    if (f[DELAY_MODE]==D_MS) f[FREE_MS]=vary(&r,f[FREE_MS],25*r.size,1,1500);
    else if (f[DELAY_MODE]) f[DELAY_MODE]=vary(&r,f[DELAY_MODE],r.size,D16,D4T);
    else b[DELAY_TIME]=vary(&r,b[DELAY_TIME],r.size,0,2);
    b[FEEDBACK]=vary(&r,b[FEEDBACK],3*r.size,0,bus_max[FEEDBACK]-!!f[PING_PONG]);
    b[ROOM_DECAY]=vary(&r,b[ROOM_DECAY],4*r.size,0,100);
    b[FILTER]=vary(&r,b[FILTER],2*r.size,-100,100);
    f[HALL_SIZE]=vary(&r,f[HALL_SIZE],4*r.size,0,100);
    f[PUMP_DEPTH]=vary(&r,f[PUMP_DEPTH],3*r.size,0,100);
    f[WARMTH]=vary(&r,f[WARMTH],2*r.size,0,100);
    if (f[EQ_HIGH]>0) f[EQ_HIGH]=clamp(f[EQ_HIGH]-1-pick(&r,r.size),0,12);
}

static int relative(Roll *r, int x, int limit) {
    int d=abs(x)*r->size/8;
    return vary(r,x,d,-limit,limit);
}
static void mods(Song *s) {
    unsigned frozen=0;
    for (int i=0; i<MODS; i++) {
        int *m=s->mod[i];
        if (s->vary.locks&(1u<<m[TARGET])) {
            if (m[AMOUNT] && m[FROM]<LFOS) frozen|=1u<<m[FROM];
        } else {
            Roll r=stream(&s->vary,V_MODS,i);
            int depth=relative(&r,m[AMOUNT],100);
            if (m[DEST]!=MOD_DENSITY || abs(depth)<=abs(m[AMOUNT])) m[AMOUNT]=depth;
        }
    }
    for (int i=0; i<LFOS; i++) if (!(frozen&(1u<<i))) {
        Roll r=stream(&s->vary,V_MODS,MODS+i);
        int *l=s->lfo[i];
        l[HZ100]=relative(&r,l[HZ100],lfo_max[HZ100]);
        int period=l[SYNC_STEPS];
        l[SYNC_STEPS]=clamp(relative(&r,period,64),(2*period+2)/3,64);
        l[SHAPE]=(l[SHAPE]+1+pick(&r,r.size))%SHAPES;
    }
}

// Automation restarts with each scene. Intersect bar bounds for every
// meter that can read this pass. Keep sub-step offsets and strict order.
static int move_time(const Song *s, Roll *r, int x, int unit, int left, int right) {
    int y=x+shift(r,r->size)*unit;
    if (!x || y<=left || y>=right) return x;
    for (int i=-1; i<s->arrangement.count; i++) {
        const Rhythm *a=i<0 ? &s->rhythm : &s->arrangement.scene[i].state.rhythm;
        int bar=meters[a->meter].beats*meters[a->meter].unit*unit;
        if (x/bar!=y/bar) return x;
    }
    return y;
}
static void moves(Song *s) {
    Automation *a=&s->automation;
    Roll r=stream(&s->vary,V_MOVES,0);
    for (int i=0; i<a->count; i++) {
        Move *m=a->move+i;
        if (s->vary.locks && (m->fx.solo || (m->fx.mute&s->vary.locks) ||
            (i && (m[-1].fx.solo || (m[-1].fx.mute&s->vary.locks))))) continue;
        m->step=move_time(s,&r,m->step,1,i ? m[-1].step : -1,i+1<a->count ? m[1].step : MAX_STEPS);
    }
    for (int t=0; t<TRACKS; t++) if (!(s->vary.locks&(1u<<t))) {
        PadLane *l=a->lane+t;
        r=stream(&s->vary,V_MOVES,t+1);
        for (int i=0; i<l->count; i++) {
            PadMove *m=l->point+i;
            m->tick=move_time(s,&r,m->tick,TICKS,i ? m[-1].tick : -1,i+1<l->count ? m[1].tick : MAX_STEPS*TICKS);
        }
    }
}

void song_variation(const Song *in, Song *s, Variation v, const char *name) {
    v.groups&=V_ALL; v.locks&=TRACK_MASK; v.drums&=TRACK_MASK;
    v.amount=clamp(v.amount,0,V_WILD);
    v.overrides&=V_ALL;
    v.hash=song_hash(in);
    *s=*in;
    s->vary=v;
    memset(s->title,0,sizeof s->title);
    snprintf(s->title,sizeof s->title,"%.34s v%u",name && *name ? name : "Song",v.seed);
    for (char *p=s->title; *p; p++) if (*p<32 || *p>126) *p='_';

    Usage u={.drums=v.drums,.low=s->bpm,.high=s->bpm,.beat=4,
             .hot=s->fx[COMP_ON] && (s->fx[COMP_AUTO] || s->fx[COMP_MAKEUP]>0)};
    SceneState base;
    scene_capture(&base,s);
    scan(&u,&base);
    for (int i=0; i<s->arrangement.count; i++) scan(&u,&s->arrangement.scene[i].state);
    for (int i=0; i<ROWS; i++) for (int t=0; t<TRACKS; t++) {
        int c=s->order[i][t];
        if (c==EMPTY) continue;
        for (int j=0; j<STEPS; j++) {
            int p=s->chain[c][j];
            if (p!=EMPTY) u.phrase[p]|=1u<<t;
        }
    }
    for (int p=0; p<PHRASES; p++) for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
        const int *f=s->phrase[p][j][k].field;
        if ((unsigned)f[NOTE]<OFF) u.patch[f[INSTRUMENT]]|=u.phrase[p];
        if (f[FX]==TEMPO) tempo_range(&u,f[VALUE]);
    }
    for (int i=0; i<INSTRUMENTS; i++) if (u.kit[i]) u.drums|=u.patch[i];
    Roll kr=stream(&v,V_KEY,0), tr=stream(&v,V_TEMPO,0);
    int old=s->scale, root=s->root, key=on(&v,V_KEY) ? shift(&kr,kr.size+1) : 0;
    int tempo=on(&v,V_TEMPO) ? clamp(shift(&tr,6+3*v.amount),40-u.low,300-u.high) : 0;
    state(&base,&v,&u,key,tempo);
    scene_restore(s,&base,true,0);
    for (int i=0; i<s->arrangement.count; i++) state(&s->arrangement.scene[i].state,&v,&u,key,tempo);
    for (int p=0; p<PHRASES; p++) if (!(u.phrase[p]&v.locks)) {
        for (int k=0; k<VOICES; k++) {
            if (tempo) for (int j=0; j<STEPS; j++) {
                int *f=s->phrase[p][j][k].field;
                if (f[FX]==TEMPO) f[VALUE]+=tempo;
            }
            if (key || on(&v,V_NOTES)) melody(s,&u,p,k,s->root-root,old);
        }
        if (on(&v,V_GROOVE)) groove(s,&u,p);
    }
    if (on(&v,V_MODS)) mods(s);
    if (on(&v,V_FX)) effects(s);
    if (on(&v,V_MOVES)) moves(s);
}

void song_vary(const Song *in, Song *out, uint32_t seed, unsigned groups, int amount) {
    song_variation(in,out,(Variation){.seed=seed,.groups=groups,.amount=amount},NULL);
}
