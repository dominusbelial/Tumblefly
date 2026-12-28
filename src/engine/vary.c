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

unsigned vary_groups(int scope) {
    unsigned notes=(1u<<V_NOTES)|(1u<<V_GROOVE);
    switch (scope) {
    case VS_SONG: return V_ALL;
    case VS_SOUND: return 1u<<V_SOUNDS;
    case VS_TOOL: return 1u<<V_TOOLS;
    case VS_PHRASE: case VS_CHAIN: return notes;
    case VS_TRACK: return V_DEFAULT & ~(1u<<V_CHORDS);
    case VS_SCENE: return V_DEFAULT & ~(notes|(1u<<V_CHORDS));
    default: return 0;
    }
}

bool vary_valid(Variation v) {
    static const unsigned count[]={1,TRACKS,INSTRUMENTS,PHRASES,CHAINS,SCENES,TRACKS};
    return (unsigned)v.scope<VS_COUNT && (unsigned)v.id<count[v.scope] &&
        (unsigned)v.track<TRACKS && (unsigned)v.row<ROWS && (unsigned)v.link<STEPS &&
        (unsigned)v.scene<=SCENES && (unsigned)v.inherit<=SCENES && (unsigned)v.copy<=V_EVERYWHERE;
}

// Mark both sides of the selected edge(s), including otherwise unlinked
// chains. Reserve every destination before changing any part of the graph.
static int isolate(const Song *s, Variation *v, Song *out) {
    bool track=v->scope==VS_TRACK, phrase=v->scope==VS_PHRASE;
    if (!track && !phrase && v->scope!=VS_CHAIN) return V_PRIVATE;
    int t=track ? v->id : v->track, c=s->order[v->row][t];
    if (!track && (c<0 || (phrase ? s->chain[c][v->link] : c)!=v->id)) return V_PRIVATE;
    enum { HERE=1, OTHER=2, BOTH=3 };
    int chains[CHAINS]={0}, phrases[PHRASES]={0}, dest[CHAINS], copy[PHRASES];
    for (int r=0; r<ROWS; r++) for (int j=0; j<TRACKS; j++) {
        int id=s->order[r][j];
        if (id>=0) chains[id]|=j==t && (track || r==v->row) ? HERE : OTHER;
    }
    for (int i=0; i<CHAINS; i++) for (int j=0; j<STEPS; j++) {
        int p=s->chain[i][j];
        if (p<0) continue;
        if (!chains[i]) chains[i]=OTHER;
        phrases[p]|=phrase && j!=v->link ? OTHER : chains[i];
    }
    bool shared=false;
    // Replay legacy recipes in the same 16 slots first. Spill into the
    // shared extension without consuming another track's original slots.
    int start=t*STEPS, end=start+STEPS, nc=start, np=start;
    for (int i=0; i<CHAINS; i++) {
        dest[i]=i;
        if (chains[i]!=BOTH) continue;
        for (; nc<CHAINS; nc++) {
            if (nc==end) nc=LEGACY_IDS;
            if (!chains[nc]) break;
        }
        if (nc==CHAINS) return V_FULL;
        dest[i]=nc++;
        shared=true;
    }
    for (int p=0; p<PHRASES; p++) {
        copy[p]=p;
        if (phrases[p]!=BOTH) continue;
        for (; np<PHRASES; np++) {
            if (np==end) np=LEGACY_IDS;
            if (phrases[np]) continue;
            bool clean=true;
            for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++)
                if (s->strum[np][j] || has_rule(s->rule[np][j][k]) || memcmp(&s->phrase[np][j][k],&empty_step,sizeof empty_step)) clean=false;
            if (clean) break;
        }
        if (np==PHRASES) return V_FULL;
        copy[p]=np++;
        shared=true;
    }
    if (!shared) return V_PRIVATE;
    if (!out) return V_SHARED;
    for (int p=0; p<PHRASES; p++) if (p!=copy[p]) {
        memcpy(out->phrase[copy[p]],s->phrase[p],sizeof s->phrase[p]);
        memcpy(out->rule[copy[p]],s->rule[p],sizeof s->rule[p]);
        memcpy(out->strum[copy[p]],s->strum[p],sizeof s->strum[p]);
    }
    for (int i=0; i<CHAINS; i++) if (chains[i]&HERE) for (int j=0; j<STEPS; j++) {
        int p=s->chain[i][j];
        out->chain[dest[i]][j]=p>=0 && (!phrase || j==v->link) ? copy[p] : p;
    }
    for (int r=0; r<ROWS; r++) if ((track || r==v->row) && s->order[r][t]>=0)
        out->order[r][t]=dest[s->order[r][t]];
    if (!track) v->id=phrase ? copy[v->id] : dest[c];
    return V_SHARED;
}

int vary_sharing(const Song *s, Variation v) {
    return vary_valid(v) ? isolate(s,&v,NULL) : V_FULL;
}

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
        [PREDATOR_PREY]={BIRTH_RATE,BALANCE}, [MARKOV]={TEMPERATURE,PLAY_DENSITY},
        [BATTLE]={FIGHT_RANGE,FIGHT_HOLD}, [GEARS]={GEAR_NOTE+2,GEAR_NOTE+3},
        [PINBALL]={PIN_SLOPE,PIN_KICK}, [PLANT]={PLANT_TURN,PLANT_CHANGE},
        [MARBLES]={RUN_START,RUN_ACCENT}, [BILLIARDS]={CUE_AIM,CUE_POWER}, [DRUM_SKIN]={SKIN_SPOT,SKIN_RING},
        [LIGHTNING]={BOLT_JAG,BOLT_ECHO}, [TIDES]={TIDE_PULL,TIDE_REACH}, [SLIME]={SLIME_FOLLOW,SLIME_ACCENT},
        [BAMBOO]={TUBE_UNEVEN,TUBE_ACCENT}, [SEASHORE]={SEA_SIZE,SEA_WIND}, [THUNDERSTORM]={STORM_UNEVEN,STORM_RAIN},
        [DNA]={DNA_RANGE,DNA_MUTATION}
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
        if (!k) continue; // Never vary the type of a tool missing above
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
    return type==DRUM || (type==MEMBRANE && !a->orch.model) || type==NOISE;
}

typedef struct {
    unsigned phrase[PHRASES], patch[INSTRUMENTS], written[INSTRUMENTS], drums;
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

static bool uses_sound(const SceneState *s, const Usage *u, int id) {
    for (int t=0; t<TRACKS; t++) if (s->enabled&(1<<t)) {
        const int *p=s->source[t].param;
        if (p[PATCH_ID]==id || (!p[SOURCE_TYPE] && (u->written[id]&(1u<<t)))) return true;
        for (int j=0; j<s->pad_count[t]; j++) if (s->pads[t][j]==id) return true;
    }
    return false;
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
            Roll r=stream(v,V_GROOVE,LEGACY_IDS+t);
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
        if (v->scope==VS_SOUND && i!=v->id) continue;
        if (v->scope==VS_TRACK && !(u->patch[i]&(1u<<v->id))) continue;
        if ((u->patch[i]&v->locks) || (v->scope!=VS_SOUND && !u->patch[i] && !memcmp(p,default_instrument.param,sizeof default_instrument.param))) continue;
        Roll r=stream(v,V_SOUNDS,i);
        Orchestra *o=&s->instrument[i].orch;
        if (fixed_pads(o->model)) continue;
        if (o->model>=ORCH_KETTLE) {
            int k=o->model==ORCH_KETTLE ? STRIKE : o->model==ORCH_HAMMER ? HAMMER : COURSE_PICK;
            if (k==STRIKE) p[k]=vary(&r,p[k],5*r.size,0,100);
            else o->value[k]=vary(&r,o->value[k],5*r.size,0,100);
            p[CUTOFF]=vary(&r,p[CUTOFF],p[CUTOFF]/6,param_min[CUTOFF],param_max[CUTOFF]);
            continue;
        } else if (o->model>=ORCH_JET) {
            o->value[WIND_EDGE]=vary(&r,o->value[WIND_EDGE],4*r.size,0,100);
            o->value[TONGUE]=vary(&r,o->value[TONGUE],5*r.size,0,100);
        } else if (o->model) {
            // Preserve stroke and desk identity across linked arrivals.
            o->value[BOW_POSITION]=vary(&r,o->value[BOW_POSITION],4*r.size,0,100);
            o->value[ROSIN]=vary(&r,o->value[ROSIN],5*r.size,0,100);
        }
        sound(p,r,u->hot);
    }
}

static bool pitched(const Usage *u, unsigned owners, const Variation *v, const Step *f) {
    int id=f->instrument;
    return (unsigned)f->note<OFF && !(owners&v->drums) && !u->kit[id] && !u->slices[id];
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
        Step *f=&s->phrase[p][j][k];
        if (!pitched(u,u->phrase[p],v,f)) continue;
        int note=f->note;
        bool chromatic=!degree && snap_pitch(scales+old_scale,s->root-key,note)!=note;
        if (key) {
            note=wrap_note(s,note+key);
            f->note=chromatic || degree ? note : snap_note(s,note);
        }
        if (chromatic) continue;
        index[n]=j;
        pitch[n++]=f->note;
        if (f->note<lo) lo=f->note;
        if (f->note>hi) hi=f->note;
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
        s->phrase[p][index[i]][k].note=prev=y;
    }
}

static void groove(Song *s, const Usage *u, int p) {
    Roll r=stream(&s->vary,V_GROOVE,p<LEGACY_IDS ? p : p+TRACKS);
    for (int k=0; k<VOICES; k++) {
        unsigned moved=0;
        for (int j=0; j<STEPS; j++) {
            Step *f=&s->phrase[p][j][k];
            if ((unsigned)f->note>=OFF || pitched(u,u->phrase[p],&s->vary,f) ||
                !(u->kit[f->instrument] || (u->phrase[p]&s->vary.drums))) continue;
            // A local groove has no trim or bus headroom to spend.
            // In a hot mix vary accents down and avoid stacking attacks.
            if (u->hot && s->vary.scope) {
                if (f->level>1) f->level=clamp(f->level-1-pick(&r,4*r.size),1,100);
                continue;
            }
            if (f->level) f->level=vary(&r,f->level,4*r.size,1,100);
            // Swap complete hit/rule pairs, never a tempo or cut, never
            // a beat anchor. Density (including ratchets) is unchanged.
            if (!(j%u->beat) || f->fx!=NONE || (moved&(1u<<j)) || pick(&r,8)>=r.size) continue;
            int b=j+shift(&r,r.size);
            if ((unsigned)b>=STEPS || !(b%u->beat) || (moved&(1u<<b))) continue;
            Step *other=&s->phrase[p][b][k];
            if (other->fx!=NONE || other->note==OFF ||
                (other->note!=EMPTY && pitched(u,u->phrase[p],&s->vary,other))) continue;
            Step tmp=*f; *f=*other; *other=tmp;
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
static void mods(Song *s, const Variation *v, SongScene *scene) {
    unsigned frozen=0;
    for (int i=0; i<MODS; i++) {
        int *m=s->mod[i];
        if (v->scope && bus_dest(m[DEST])) continue;
        if (scene && !(scene->state.enabled&(1<<m[TARGET]))) continue;
        if (v->locks&(1u<<m[TARGET])) {
            if (m[AMOUNT] && m[FROM]<LFOS) frozen|=1u<<m[FROM];
        } else {
            Roll r=stream(&s->vary,V_MODS,i);
            int old=scene ? scene_depth(scene,m,i) : m[AMOUNT];
            int depth=relative(&r,old,100);
            if (m[DEST]==MOD_DENSITY && abs(depth)>abs(old)) continue;
            if (scene) scene->depth[i]=depth-m[AMOUNT];
            else m[AMOUNT]=depth;
        }
    }
    if (v->scope) return;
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
static void moves(Song *s, const Variation *v, SongScene *scene) {
    Automation *a=&s->automation;
    Roll r=stream(&s->vary,V_MOVES,0);
    if (scene) {
        // One displacement per lane. Playback checks neighbours against
        // the current pass, so later recordings remain ordered too.
        if (!v->locks && a->count) scene->shift[0]=shift(&r,r.size);
        for (int t=0; t<TRACKS; t++) if (a->lane[t].count &&
            (scene->state.enabled&(1<<t)) && !(v->locks&(1u<<t))) {
            r=stream(v,V_MOVES,t+1);
            scene->shift[t+1]=shift(&r,r.size);
        }
        return;
    }
    for (int i=0; v->scope==VS_SONG && i<a->count; i++) {
        Move *m=a->move+i;
        if (s->vary.locks && (m->fx.solo || (m->fx.mute&s->vary.locks) ||
            (i && (m[-1].fx.solo || (m[-1].fx.mute&s->vary.locks))))) continue;
        m->step=move_time(s,&r,m->step,1,i ? m[-1].step : -1,i+1<a->count ? m[1].step : MAX_STEPS);
    }
    for (int t=0; t<TRACKS; t++) if (!(v->locks&(1u<<t))) {
        PadLane *l=a->lane+t;
        r=stream(&s->vary,V_MOVES,t+1);
        for (int i=0; i<l->count; i++) {
            PadMove *m=l->point+i;
            m->tick=move_time(s,&r,m->tick,TICKS,i ? m[-1].tick : -1,i+1<l->count ? m[1].tick : MAX_STEPS*TICKS);
        }
    }
}

void song_variation(const Song *in, Song *s, Variation v, const char *name) {
    *s=*in;
    if (!vary_valid(v) || v.scene>s->arrangement.count || v.inherit>s->arrangement.count ||
        (v.scope==VS_SCENE && v.id>=s->arrangement.count)) return;
    v.groups&=vary_groups(v.scope); v.locks&=TRACK_MASK; v.drums&=TRACK_MASK;
    v.amount=clamp(v.amount,0,V_WILD);
    v.overrides&=V_ALL;
    v.hash=song_hash(in);
    Variation target=v;
    if (v.copy==V_HERE && isolate(s,&target,s)!=V_SHARED) return;
    if (*s->title && (!s->vary.result || s->vary.result==v.hash)) {
        if (s->prior_count==V_HISTORY-1) {
            memmove(s->prior,s->prior+1,(V_HISTORY-2)*sizeof v);
            s->prior_count--;
        }
        s->prior[s->prior_count++]=s->vary;
    } else {
        memset(s->prior,0,sizeof s->prior);
        s->prior_count=0;
    }
    s->vary=v;
    v.id=target.id;
    unsigned locks=v.locks;
    if (v.scope==VS_TRACK || v.scope==VS_TOOL) v.locks|=TRACK_MASK^(1u<<v.id);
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
        const Step *f=&s->phrase[p][j][k];
        if ((unsigned)f->note<OFF) {
            u.written[f->instrument]|=u.phrase[p];
            u.patch[f->instrument]|=u.phrase[p];
        }
        if (f->fx==TEMPO) tempo_range(&u,f->value);
    }
    for (int i=0; i<INSTRUMENTS; i++) if (u.kit[i]) u.drums|=u.patch[i];
    Roll kr=stream(&v,V_KEY,0), tr=stream(&v,V_TEMPO,0);
    int old=s->scale, root=s->root, key=on(&v,V_KEY) ? shift(&kr,kr.size+1) : 0;
    int tempo=on(&v,V_TEMPO) ? clamp(shift(&tr,6+3*v.amount),40-u.low,300-u.high) : 0;
    SongScene *scene=v.scope==VS_SCENE ? s->arrangement.scene+v.id : NULL;
    if (scene) state(&scene->state,&v,&u,0,0);
    else if (v.scene && (v.scope==VS_SOUND || v.scope==VS_TOOL)) {
        SongScene *c=s->arrangement.scene+v.scene-1;
        const SceneState *src=v.inherit ? &s->arrangement.scene[v.inherit-1].state : &base;
        SceneState edit=c->state;
        size_t offset=offsetof(SceneState,source), bytes=sizeof edit-offset;
        if (!c->sounds) {
            edit.seed=src->seed;
            memcpy((char *)&edit+offset,(const char *)src+offset,bytes);
        }
        SceneState old=edit;
        state(&edit,&v,&u,0,0);
        if (memcmp(&edit,&old,sizeof edit)) { c->state=edit; c->sounds=1; }
    } else if (v.scope!=VS_PHRASE && v.scope!=VS_CHAIN) {
        state(&base,&v,&u,key,tempo);
        scene_restore(s,&base,true,0);
        if (v.scope!=VS_TOOL) for (int i=0; i<s->arrangement.count; i++) {
            SongScene *c=s->arrangement.scene+i;
            if (v.scope==VS_SOUND && (!c->sounds || !uses_sound(&c->state,&u,v.id))) continue;
            state(&c->state,&v,&u,key,tempo);
        }
    }
    bool linked[PHRASES]={0};
    if (v.scope==VS_CHAIN) for (int j=0; j<STEPS; j++) {
        int p=s->chain[v.id][j];
        if (p>=0) linked[p]=true;
    }
    for (int p=0; p<PHRASES; p++) if (!(u.phrase[p]&locks)) {
        if (v.scope==VS_TRACK && (!(u.phrase[p]&(1u<<v.id)) ||
            (v.copy!=V_EVERYWHERE && (u.phrase[p]&v.locks)))) continue;
        if (v.scope==VS_CHAIN && !linked[p]) continue;
        if (v.scope==VS_PHRASE && p!=v.id) continue;
        for (int k=0; k<VOICES; k++) {
            if (tempo) for (int j=0; j<STEPS; j++) {
                Step *f=&s->phrase[p][j][k];
                if (f->fx==TEMPO) f->value+=tempo;
            }
            if (key || on(&v,V_NOTES)) melody(s,&u,p,k,s->root-root,old);
        }
        if (on(&v,V_GROOVE)) groove(s,&u,p);
    }
    if (on(&v,V_MODS)) mods(s,&v,scene);
    if (!v.scope && on(&v,V_FX)) effects(s);
    if (on(&v,V_MOVES)) moves(s,&v,scene);
    s->vary.result=song_hash(s);
}

// Recreate the first-free allocations against exactly the recorded input.
// Replay in place, without allocating a Song for every intermediate step.
bool vary_replay(const Song *base, const Song *recipe, Song *out, Variation last, const char *name) {
    *out=*base;
    memset(out->title,0,sizeof out->title);
    out->vary=(Variation){0};
    for (int i=0; i<=recipe->prior_count; i++) {
        Variation step=i<recipe->prior_count ? recipe->prior[i] : last;
        if (song_hash(out)!=step.hash) return false;
        song_variation(out,out,step,name);
        if (out->vary.hash!=step.hash || !*out->title) return false;
    }
    return true;
}

void song_vary(const Song *in, Song *out, uint32_t seed, unsigned groups, int amount) {
    song_variation(in,out,(Variation){.seed=seed,.groups=groups,.amount=amount},NULL);
}
