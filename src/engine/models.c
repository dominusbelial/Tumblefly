// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>
#include <string.h>

static double unit(double x) { return x<0 ? 0 : x>1 ? 1 : x; }

static void play(Engine *e, int t, int degree, int patch, int level) {
    generate_note(e,t,make_step(scale_note(&e->song,degree),patch,level,GATE,TICKS,0),EMPTY);
}

// In units of the initial fall time, gravity is 2. Time is signed
// distance from the apex, so y = speed^2 - time^2, with speed in units
// of the first impact. Carry the fraction beyond contact into the next arc.
static void drop(Generator *g, int i) {
    g->bounce[i].resting=false;
    g->bounce[i].hits=0;
    g->bounce[i].time=0;
    g->bounce[i].speed=i ? .64+.34*(random_word(&g->rng)&65535)/65535. : 1;
    g->scene.y[i]=g->bounce[i].speed*g->bounce[i].speed;
}

static void bounce(Engine *e, int t, float *out) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    double dt=p[HEIGHT_SYNC] ? (e->tempo_clock-g->last_clock)/(double)STEP_UNITS :
              (e->frame-g->last_clock)/(RATE*.1);
    g->last_clock=p[HEIGHT_SYNC] ? e->tempo_clock : e->frame;
    dt*=track_rate(&e->song,t)/(4.*p[DROP_HEIGHT]);
    const TrackPad *pad=e->pad+t;
    int target=unit(.5+.5*pad->x)*(p[BALL_COUNT]-.001);
    bool push=pad_flick(e,t,pad->y<-.18f,pad->y>=-.18f);
    for (int i=0; i<p[BALL_COUNT]; i++) {
        if (push && i==target && e->frame>=g->ready[i]) {
            // A downward throw also wakes a resting ball.
            if (g->bounce[i].resting) drop(g,i);
            g->bounce[i].speed=1.35;
            g->bounce[i].time=sqrt(1.35*1.35-s->y[i]);
        }
        if (g->bounce[i].resting) {
            if (p[REDROP]==DROP_NOW) drop(g,i);
            continue;
        }
        double v=g->bounce[i].speed, a=g->bounce[i].time+dt;
        double x=s->x[i]+g->bounce[i].drift*p[FLOOR_TILT]*.005*dt;
        if (x<0 || x>1) {
            g->bounce[i].drift=-g->bounce[i].drift;
            x=x<0 ? -x : 2-x;
        }
        s->x[i]=unit(x);
        if (a+1e-12>=v) {
            double hit=v;
            int degree=p[BALL_1+i]+p[PITCH_DRIFT]*g->bounce[i].hits;
            // Repeated throws can keep a roll going beyond the pitch range.
            if (g->bounce[i].hits<48) g->bounce[i].hits++;
            if (p[FLOOR_TILT]) degree+=(int)(s->x[i]*(p[FLOOR_ZONES]-.00001));
            if (degree<0) degree=0;
            if (degree>48) degree=48;
            if (e->frame>=g->ready[i]) {
                play(e,t,degree,p[PATCH_ID],12+(int)(88*unit(hit/1.35)));
                g->ready[i]=e->frame+RATE/32;
                s->glow[i]=1;
                g->energy=fmax(g->energy,unit(hit/1.35));
            }
            v*=p[RESTITUTION]*.01;
            a=fmax(0,a-hit)-v;
            // Stop before the next flight is shorter than the roll limit.
            if (2*v<=dt*RATE/(32*CONTROL) || v<.002) {
                g->bounce[i].resting=true;
                v=a=0;
            }
        }
        g->bounce[i].time=a;
        g->bounce[i].speed=v;
        s->y[i]=fmax(0,v*v-a*a);
        out[BALL_HEIGHT]=fmax(out[BALL_HEIGHT],unit(s->y[i]));
    }
    out[IMPACT_SPEED]=g->energy;
    g->energy=fmaxf(0,g->energy-8.f*CONTROL/RATE);
}

static int period(const double *x, int n) {
    // Require three whole matching cycles, including non-powers of two.
    for (int k=1; k<=n/3; k++) {
        int j=0;
        while (j<2*k && fabs(x[j]-x[j+k])<1e-6) j++;
        if (j==2*k) return k;
    }
    return 0;
}

static void logistic(Engine *e, int t) {
    Scene *s=&e->generator[t].scene;
    const int *p=e->song.source[t].param;
    double *x=s->map.x;
    memmove(x+1,x,(MAP_HISTORY-1)*sizeof *x);
    if (s->map.n<MAP_HISTORY) s->map.n++;
    x[0]=unit(s->map.r*x[1]*(1-x[1]));
    s->map.period=period(x,s->map.n);
    double threshold=.01*p[MAP_THRESHOLD];
    if (p[MAP_MODE]!=MAP_MELODY && !(x[1]<threshold && x[0]>=threshold)) return;
    int range=p[MAP_RANGE]*scale_size(&e->song);
    int degree=(int)(x[0]*range);
    if (p[MAP_PERIOD] && s->map.period) {
        // Order the orbit's distinct levels across the requested range.
        int rank=0;
        for (int i=1; i<s->map.period; i++) rank+=x[i]<x[0];
        degree=rank*range/s->map.period;
    }
    if (degree>=range) degree=range-1;
    play(e,t,p[MAP_MODE]==MAP_RHYTHM ? 0 : degree,p[PATCH_ID],44+(int)(52*x[0]));
    s->glow[0]=1;
}

static uint32_t mask(int width) { return UINT32_MAX>>(32-width); }

uint32_t cell_next(uint32_t row, int width, int rule, bool wrap) {
    uint32_t next=0;
    for (int i=0; i<width; i++) {
        int left=i ? i-1 : width-1, right=i+1==width ? 0 : i+1;
        int k=((row>>i)&1)*2;
        if (i || wrap) k+=((row>>left)&1)*4;
        if (i+1<width || wrap) k+=(row>>right)&1;
        next|=(uint32_t)((rule>>k)&1)<<i;
    }
    return next;
}

static void automaton(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    uint32_t *rows=s->ca.row, before=*rows;
    int w=p[CELL_WIDTH];
    if (g->steps) {
        memmove(rows+1,rows,(ROW_HISTORY-1)*sizeof *rows);
        *rows=cell_next(before,w,p[CELL_RULE],p[CELL_WRAP]);
    }
    const TrackPad *pad=e->pad+t;
    if (fabsf(pad->x)>.03f || fabsf(pad->y)>.03f)
        *rows^=1u<<(int)(unit(.5+.5*pad->x)*(w-.001));
    s->ca.change=__builtin_popcount(before^*rows)/(float)w;
    s->ca.density=__builtin_popcount(*rows)/(float)w;
    s->ca.hits=0;
    // Rotate priority to keep high columns audible in dense patterns.
    int count=0, lanes=0;
    for (int j=0; j<w && count<p[CELL_CAP]; j++) {
        int i=(g->steps+j)%w;
        if (!(*rows&(1u<<i))) continue;
        int degree=i, patch=p[PATCH_ID];
        if (p[CELL_DRUMS]) {
            int lane=i*4/w;
            if (lanes&(1<<lane)) continue;
            lanes|=1<<lane;
            if (lane<e->song.pad_count[t]) patch=e->song.pads[t][lane];
            degree=2*lane;
        }
        play(e,t,degree,patch,82-5*count++);
        s->ca.hits|=1u<<i;
    }
    if (s->ca.hits) s->glow[0]=1;
    g->steps=g->steps%w+1;
}

void model_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    if (s->type==DNA) dna_reset(e,t);
    else if (s->type==THUNDERSTORM) thunder_reset(e,t);
    else if (s->type==SEASHORE) seashore_reset(e,t);
    else if (s->type==BAMBOO) bamboo_reset(e,t);
    else if (s->type==SLIME) slime_reset(e,t);
    else if (s->type==TIDES) tides_reset(e,t);
    else if (s->type==LIGHTNING) lightning_reset(e,t);
    else if (s->type==DRUM_SKIN) skin_reset(e,t);
    else if (s->type==BILLIARDS) billiards_reset(e,t);
    else if (s->type==MARBLES) marbles_reset(e,t);
    else if (s->type==PLANT) plant_reset(e,t);
    else if (s->type==PINBALL) pinball_reset(e,t);
    else if (s->type==GEARS) gears_reset(e,t);
    else if (s->type==BATTLE) battle_reset(e,t);
    else if (s->type>=PREDATOR_PREY) duet_reset(e,t);
    else if (s->type>=SPRING_CHAIN) force_reset(e,t);
    else if (s->type==BOUNCING_BALL) {
        g->last_clock=p[HEIGHT_SYNC] ? e->tempo_clock : e->frame;
        for (int i=0; i<p[BALL_COUNT]; i++) {
            s->x[i]=(i+.2+.6*(random_word(&g->rng)&65535)/65535.)/p[BALL_COUNT];
            g->bounce[i].drift=1;
            drop(g,i);
        }
    } else if (s->type==LOGISTIC) {
        s->map.r=p[MAP_R]*.001;
        s->map.x[0]=.1+.8*random_word(&g->rng)/UINT32_MAX;
        s->map.n=1;
    } else {
        int w=p[CELL_WIDTH];
        uint32_t row=1u<<(w/2);
        if (p[CELL_SEED]==CELL_RANDOM) {
            uint32_t bits=random_word(&g->rng)&mask(w);
            if (bits) row=bits;
        } else if (p[CELL_SEED]==CELL_PREVIOUS)
            row=(p[ROW_LOW]|((uint32_t)p[ROW_HIGH]<<16))&mask(w);
        s->ca.row[0]=row;
        s->ca.density=__builtin_popcount(row)/(float)w;
    }
}

void model_edit(Engine *e, int t, const Source *old, bool reseed) {
    const int *p=e->song.source[t].param, *q=old->param;
    if (p[SOURCE_TYPE]==DNA) dna_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==THUNDERSTORM) thunder_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==SEASHORE) seashore_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==BAMBOO) bamboo_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==SLIME) slime_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==TIDES) tides_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==LIGHTNING) lightning_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==DRUM_SKIN) skin_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==BILLIARDS) billiards_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==MARBLES) marbles_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==PLANT) plant_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==PINBALL) pinball_edit(e,t,old,reseed);
    else if (p[SOURCE_TYPE]==GEARS) gears_edit(e,t,old);
    else if (p[SOURCE_TYPE]==BATTLE) battle_edit(e,t);
    else if (reseed || (p[SOURCE_TYPE]==SPRING_CHAIN && p[MASSES]!=q[MASSES]) ||
        (p[SOURCE_TYPE]==MAGNET_PENDULUM && p[MAGNETS]!=q[MAGNETS]) ||
        (p[SOURCE_TYPE]==SANDPILE && p[GRID_SIZE]!=q[GRID_SIZE]) ||
        (p[SOURCE_TYPE]==BOUNCING_BALL &&
        (p[BALL_COUNT]!=q[BALL_COUNT] || p[HEIGHT_SYNC]!=q[HEIGHT_SYNC] || p[DROP_HEIGHT]!=q[DROP_HEIGHT])) ||
        (p[SOURCE_TYPE]==AUTOMATON && (p[CELL_WIDTH]!=q[CELL_WIDTH] || p[CELL_SEED]!=q[CELL_SEED] ||
         p[ROW_LOW]!=q[ROW_LOW] || p[ROW_HIGH]!=q[ROW_HIGH]))) generator_reset(e,t);
    else if (p[SOURCE_TYPE]==MARKOV) {
        Generator *g=e->generator+t;
        const Source *src=e->song.source+t;
        if (p[LEARN_MODE]!=q[LEARN_MODE] || !src->memory.count) duet_reset(e,t);
        else if (p[CHAIN_ORDER]!=q[CHAIN_ORDER] || memcmp(&src->memory,&old->memory,sizeof src->memory))
            markov_view(src,&g->scene.prediction);
    }
}

void model_control(Engine *e, int t) {
    Scene *s=&e->generator[t].scene;
    const int *p=e->song.source[t].param;
    if (s->type==DNA) { dna_control(e,t); return; }
    if (s->type==THUNDERSTORM) { thunder_control(e,t); return; }
    if (s->type==SEASHORE) { seashore_control(e,t); return; }
    if (s->type==BAMBOO) { bamboo_control(e,t); return; }
    if (s->type==SLIME) { slime_control(e,t); return; }
    if (s->type==TIDES) { tides_control(e,t); return; }
    if (s->type==LIGHTNING) { lightning_control(e,t); return; }
    if (s->type==DRUM_SKIN) { skin_control(e,t); return; }
    if (s->type==BILLIARDS) { billiards_control(e,t); return; }
    if (s->type==MARBLES) { marbles_control(e,t); return; }
    if (s->type==PLANT) { plant_control(e,t); return; }
    if (s->type==PINBALL) { pinball_control(e,t); return; }
    if (s->type==GEARS) { gears_control(e,t); return; }
    if (s->type==BATTLE) { battle_control(e,t); return; }
    if (s->type>=PREDATOR_PREY) { duet_control(e,t); return; }
    if (s->type>=SPRING_CHAIN) { force_control(e,t); return; }
    float *out=e->input+model_base(t);
    for (int i=0; i<4; i++) if (s->glow[i]>0) s->glow[i]=fmaxf(0,s->glow[i]-7.f*CONTROL/RATE);
    if (s->type==BOUNCING_BALL) bounce(e,t,out);
    else if (s->type==LOGISTIC) {
        double x=e->pad[t].x;
        double target=.001*p[MAP_R];
        target+=x*(x<0 ? target-2.8 : 4-target);
        s->map.r+=.04*(target-s->map.r);
        if (fabs(target-s->map.r)<1e-10) s->map.r=target;
        out[MAP_PARAMETER]=unit((s->map.r-2.8)/1.2);
        out[MAP_X]=s->map.x[0];
    } else {
        out[CELL_DENSITY]=s->ca.density;
        out[CELL_CHANGE]=s->ca.change;
    }
}

void model_step(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    if (g->scene.type>=BATTLE) return; // Their own deadlines, see orrery_hits
    if (g->scene.type>=PREDATOR_PREY) { duet_step(e,t); return; }
    if (g->scene.type>=SPRING_CHAIN) { force_step(e,t); return; }
    uint64_t step=local_step(e,t);
    if (g->scene.type==BOUNCING_BALL) {
        int unit=p[REDROP]==DROP_BAR ? bar_steps(&e->song) : meters[e->song.rhythm.meter].unit;
        if (p[REDROP] && !(step%unit))
            for (int i=0; i<p[BALL_COUNT]; i++) if (g->bounce[i].resting) drop(g,i);
    } else if (g->scene.type==LOGISTIC) {
        if (!(step%(4>>p[MAP_RATE]))) logistic(e,t);
    } else if (!(step%(4>>p[CELL_RATE]))) automaton(e,t);
}
