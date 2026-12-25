// SPDX-License-Identifier: GPL-3.0-or-later
// Two moons pull the water with their own periods. The sum of two sines is
// exact at every moment, and so is a start in the middle of a song. Wind adds
// two small waves of its own.
// The water passes the marks of a pole and every pass is a note.
#include "tools.h"
#include <math.h>

#define TAU 6.283185307179586
#define PULL_SPEED .5 // Rounds a second with the stick at its end

// The seed of the song decides where the waves of the wind are.
static double wind(const Song *s, int t, double bars, double *steepest) {
    uint32_t seed=((uint32_t)s->seed*0x9e3779b9u)^((t+1)*0x85ebca6bu)^0x27d4eb2fu;
    if (!seed) seed=1;
    random_word(&seed);
    double sum=0;
    *steepest=0;
    for (int i=0; i<2; i++) {
        double period=(i ? 1.6 : .8)*(1+.5*(random_word(&seed)>>8&0xffff)/65536.), turn=bars/period+(random_word(&seed)>>8&0xffff)/65536.;
        sum+=.5*sin(TAU*(turn-floor(turn)));
        *steepest+=.5/period;
    }
    return sum;
}

// From -1 to 1. Both moons together reach the ends, against each other the
// water stays near the middle. An aligned start rises through the middle.
static double sea(const Song *s, int t, double bars, const double offset[2], double *steepest) {
    const int *p=s->source[t].param;
    double pull=p[TIDE_PULL]*.01, blow=p[TIDE_WIND]*.0025, sum=0, steep=0;
    for (int i=0; i<2; i++) {
        double turn=bars/p[TIDE_MOON1+i]+(i ? p[TIDE_PHASE]/16. : 0)+offset[i], force=i ? pull : 1;
        sum+=force*sin(TAU*(turn-floor(turn)));
        steep+=force/p[TIDE_MOON1+i];
    }
    if (blow>0) {
        double more;
        sum+=blow*wind(s,t,bars,&more);
        steep+=blow*more;
    }
    *steepest=TAU*steep/(1+pull+blow);
    return sum/(1+pull+blow);
}

double tide_height(const Song *s, int t, double bars, const double offset[2]) {
    double steepest;
    return sea(s,t,bars,offset,&steepest);
}

double tide_mark(const int *p, int mark) {
    return .01*p[TIDE_REACH]*(2*mark/(double)(p[TIDE_MARKS]-1)-1);
}

int tide_note(const Song *s, int t, int mark) {
    const int *p=s->source[t].param;
    return snap_note(s,wrap_note(s,scale_note(s,mark*p[TIDE_SPREAD])+p[TIDE_OCTAVE]*s->tuning.n));
}

static double height(const Engine *e, int t, double units) {
    return tide_height(&e->song,t,units/(double)bar_units(&e->song),e->generator[t].tide.offset);
}

// How fast the water moves, against the fastest it can.
static double flow(const Engine *e, int t, double units) {
    const double step=1/128., *offset=e->generator[t].tide.offset;
    double bars=units/(double)bar_units(&e->song), steepest;
    double v=sea(&e->song,t,bars+step,offset,&steepest)-sea(&e->song,t,bars-step,offset,&steepest);
    v/=2*step*steepest;
    return v<-1 ? -1 : v>1 ? 1 : v;
}

static void seek(Engine *e, int t) {
    Generator *g=e->generator+t;
    int unit=grid_units[e->song.source[t].param[TIDE_GRID]];
    grid_seek(e,t,unit);
    g->tide.last=height(e,t,(double)(g->grid.line-1)*unit);
}

void tides_reset(Engine *e, int t) { seek(e,t); }

void tides_edit(Engine *e, int t, const Source *old, bool reseed) {
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed) { generator_reset(e,t); return; }
    bool jump=p[TIDE_MOON1]!=q[TIDE_MOON1] || p[TIDE_MOON2]!=q[TIDE_MOON2] || p[TIDE_PULL]!=q[TIDE_PULL] || p[TIDE_PHASE]!=q[TIDE_PHASE] || p[TIDE_WIND]!=q[TIDE_WIND];
    // New moons or wind put the water elsewhere. That jump is not a tide.
    if (jump || grid_moved(e,t,grid_units[p[TIDE_GRID]])) seek(e,t);
}

void tides_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    for (int k=0; k<4 && e->tempo_clock>=g->grid.due; k++) {
        double units=(double)g->grid.line*g->grid.unit;
        // Very fast lines are put together, so that no mark gets lost.
        if (e->frame>=g->ready[0]) {
            double now=height(e,t,units), last=g->tide.last, speed=fabs(flow(e,t,units));
            bool up=now>last;
            int level=lround(100-.65*p[TIDE_ACCENT]*(1-speed)), count=0, n=p[TIDE_MARKS];
            // The marks next to the water come first.
            for (int j=0; j<n && count<TIDE_AT_ONCE; j++) {
                int i=up ? n-1-j : j;
                double mark=tide_mark(p,i)-1e-9;
                if ((last<mark)==(now<mark)) continue;
                g->scene.glow[i]=1;
                if (p[TIDE_WAY]==(up ? TIDE_FALLING : TIDE_RISING)) continue;
                generate_note(e,t,make_step(tide_note(&e->song,t,i),p[PATCH_ID],level,GATE,p[TIDE_HOLD]*TICKS,0),EMPTY);
                count++;
            }
            g->tide.last=now;
            if (count) g->ready[0]=e->frame+RATE/32;
        }
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void tides_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    // Sideways carries the second moon along, up and down the first one. They
    // stay where they are let go.
    float push[]={e->pad[t].y,e->pad[t].x};
    s->tide.held=false;
    for (int i=0; i<2; i++) {
        if (fabsf(push[i])<.08f) continue;
        s->tide.held=true;
        g->tide.offset[i]+=push[i]*PULL_SPEED*CONTROL/RATE;
        g->tide.offset[i]-=floor(g->tide.offset[i]);
    }
    for (int i=0; i<TIDE_MARKS_MAX; i++) dim_light(s->glow+i,3);
    double units=e->tempo_clock*(double)track_rate(&e->song,t)/4;
    s->tide.bars=units/bar_units(&e->song);
    for (int i=0; i<2; i++) s->tide.offset[i]=g->tide.offset[i];
    s->tide.height=height(e,t,units);
    s->tide.flow=flow(e,t,units);
    float *out=e->input+nature_base(t), level=.5f+.5f*s->tide.height;
    out[TIDE_HEIGHT]=level<1e-6f ? 0 : level>1 ? 1 : level;
    out[TIDE_FLOW]=fabsf(s->tide.flow)<1e-6f ? 0 : fabsf(s->tide.flow);
}
