// SPDX-License-Identifier: GPL-3.0-or-later
// A table without pockets. One break, then the balls run in real time until
// all of them rest. The table is two units long and one wide. At 750 steps a
// second the fastest ball moves less than a sixth of its radius a step.
#include "tools.h"
#include <math.h>
#include <string.h>

#define STEP (CONTROL/(double)RATE)
#define RADIUS CUE_RADIUS
#define TOP_SPEED 5.2
#define PI 3.141592653589793

static double unit(double x) { return x<0 ? 0 : x>1 ? 1 : x; }
static double chance(uint32_t *seed) { return (random_word(seed)>>8&0xffff)/65536.; }

// The cue ball is the lowest note, the last ball the highest.
int cue_note(const Song *s, int t, int ball, int balls) {
    const int *p=s->source[t].param;
    int note=scale_note(s,ball*(p[CUE_RANGE]-1)/(balls-1))+p[CUE_OCTAVE]*s->tuning.n;
    return snap_note(s,wrap_note(s,note));
}

// Where the balls lie before a break. Returns the line from the cue ball to its
// target. The same seed, table and break number always give the same picture.
double cue_rack(const Song *s, int t, int turn, double x[CUE_MAX], double y[CUE_MAX]) {
    const int *p=s->source[t].param;
    int n=p[CUE_BALLS], row=0, col=0, target=1;
    uint32_t seed=((uint32_t)s->seed*0x9e3779b9u)^((p[CUE_SHOT]+1)*0x85ebca6bu)^(turn*0xc2b2ae35u);
    if (!seed) seed=1;
    random_word(&seed);
    x[0]=.45;
    y[0]=.5+.3*(chance(&seed)-.5);
    for (int i=1; i<n; i++) {
        double a, b;
        if (p[CUE_LAYOUT]==RACK_TRIANGLE) {
            a=1.3+row*RADIUS*1.76;
            b=.5+(2*col-row)*RADIUS*1.02;
            if (++col>row) { row++; col=0; }
        } else if (p[CUE_LAYOUT]==RACK_RING) {
            double turned=PI+2*PI*(i-1)/(n-1);
            a=1.3+.3*cos(turned);
            b=.5+.3*sin(turned);
        } else {
            // Best of a few places, so it always ends.
            double best=-1;
            a=b=0;
            for (int k=0; k<12; k++) {
                double c=.7+1.2*chance(&seed), d=.1+.8*chance(&seed), near=9;
                for (int j=0; j<i; j++) near=fmin(near,hypot(c-x[j],d-y[j]));
                if (near>best) { best=near; a=c; b=d; }
            }
        }
        // A rack is never perfect. This is what makes every break its own.
        x[i]=a+.003*(chance(&seed)-.5);
        y[i]=b+.003*(chance(&seed)-.5);
    }
    if (p[CUE_LAYOUT]!=RACK_TRIANGLE) target+=(int)(chance(&seed)*(n-1));
    return atan2(y[target]-y[0],x[target]-x[0])+.1*(chance(&seed)-.5);
}

// Repeat plays break zero every time.
static void rack(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    g->cue.number=p[CUE_BALLS];
    memset(g->cue.vx,0,sizeof g->cue.vx);
    memset(g->cue.vy,0,sizeof g->cue.vy);
    g->cue.line=cue_rack(&e->song,t,p[CUE_CHANGE] ? s->cue.number : 0,g->cue.x,g->cue.y);
    s->cue.racked=true;
}

// What the next break will do with the aim of the settings and the stick.
static double aim_angle(const Generator *g, const int *p) {
    return g->cue.line+PI/180*(p[CUE_AIM]+(g->cue.armed ? 45*g->cue.aim : 0));
}
static double aim_power(const Generator *g, const int *p) {
    return unit(p[CUE_POWER]*.01+(g->cue.armed ? .6*g->cue.power : 0));
}

static void wait_break(Engine *e, int t, uint64_t from) {
    Generator *g=e->generator+t;
    int bars=1<<e->song.source[t].param[CUE_NEXT];
    g->cue.launch=grid_after(e,t,from,bars*bar_units(&e->song));
    g->cue.ready=true;
    if (g->cue.launch<e->next_orbit) e->next_orbit=g->cue.launch;
}

static void shoot(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    if (!s->cue.racked) rack(e,t);
    double a=aim_angle(g,p), v=2+3*aim_power(g,p);
    g->cue.vx[0]=v*cos(a);
    g->cue.vy[0]=v*sin(a);
    g->cue.armed=g->cue.ready=s->cue.racked=false;
    s->cue.rolling=true;
    s->cue.number++;
    g->simulation=0;
}

static void strike(Engine *e, int t, int ball, int level) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    generate_note(e,t,make_step(cue_note(&e->song,t,ball,g->cue.number),p[PATCH_ID],level,GATE,p[CUE_HOLD]*TICKS,0),EMPTY);
    g->scene.glow[ball]=1;
}

// Harder is louder. A ball that only leans on another one says nothing.
static void hit(Engine *e, int t, int ball, double blow, double loud) {
    Generator *g=e->generator+t;
    if (blow<.05 || loud<=0 || e->frame<g->cue.rest[ball]) return;
    g->cue.rest[ball]=e->frame+RATE/16;
    int level=(int)lround(loud*(28+72*sqrt(unit(blow/3))));
    if (level<1) level=1;
    if (grid_hit(e,t,ball,level,e->song.source[t].param[CUE_GRID],&g->cue.due)) strike(e,t,ball,level);
}

static void step(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    double *x=g->cue.x, *y=g->cue.y, *vx=g->cue.vx, *vy=g->cue.vy;
    int n=g->cue.number, moving=0;
    double slow=1-p[CUE_ROLL]*.01, drag=(1.2*slow*slow+.18)*STEP, air=1-(.7*slow+.1)*STEP;
    for (int i=0; i<n; i++) {
        double v=sqrt(vx[i]*vx[i]+vy[i]*vy[i]);
        if (v<=drag) { vx[i]=vy[i]=0; continue; }
        double k=air*(v-drag)/v;
        if (v>TOP_SPEED) k=TOP_SPEED/v;
        vx[i]*=k; vy[i]*=k;
        x[i]+=vx[i]*STEP;
        y[i]+=vy[i]*STEP;
        moving++;
    }
    for (int i=0; i<n; i++) for (int j=i+1; j<n; j++) {
        double dx=x[j]-x[i], dy=y[j]-y[i], d=dx*dx+dy*dy;
        if (d>=4*RADIUS*RADIUS || d<1e-14) continue;
        d=sqrt(d);
        dx/=d; dy/=d;
        double push=RADIUS-d/2;
        x[i]-=push*dx; y[i]-=push*dy;
        x[j]+=push*dx; y[j]+=push*dy;
        double in=(vx[i]-vx[j])*dx+(vy[i]-vy[j])*dy;
        if (in<=0) continue;
        // The slower ball is the one that was hit. It gives the note.
        bool first=vx[i]*vx[i]+vy[i]*vy[i]<vx[j]*vx[j]+vy[j]*vy[j];
        double swap=.5*1.95*in;
        vx[i]-=swap*dx; vy[i]-=swap*dy;
        vx[j]+=swap*dx; vy[j]+=swap*dy;
        hit(e,t,first ? i : j,in,1);
    }
    for (int i=0; i<n; i++) {
        double in=0;
        if (x[i]<RADIUS) { x[i]=RADIUS; if (vx[i]<0) { in=-vx[i]; vx[i]*=-.8; } }
        if (x[i]>2-RADIUS) { x[i]=2-RADIUS; if (vx[i]>0) { in=vx[i]; vx[i]*=-.8; } }
        if (y[i]<RADIUS) { y[i]=RADIUS; if (vy[i]<0) { in=fmax(in,-vy[i]); vy[i]*=-.8; } }
        if (y[i]>1-RADIUS) { y[i]=1-RADIUS; if (vy[i]>0) { in=fmax(in,vy[i]); vy[i]*=-.8; } }
        if (in>0) hit(e,t,i,in,p[CUE_RAILS]*.01);
    }
    if (moving) return;
    g->scene.cue.rolling=false;
    wait_break(e,t,e->tempo_clock);
}

void billiards_reset(Engine *e, int t) {
    rack(e,t);
    wait_break(e,t,e->tempo_clock-(e->pending&(1<<t) ? e->clock : 0));
    grid_seek(e,t,STEP_UNITS);
}

void billiards_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed || p[CUE_SHOT]!=q[CUE_SHOT]) { generator_reset(e,t); return; }
    if (p[CUE_GRID]!=q[CUE_GRID]) clock_reset(e,t);
    bool moved=grid_moved(e,t,STEP_UNITS);
    if (moved) grid_seek(e,t,STEP_UNITS);
    if (moved || p[CUE_GRID]!=q[CUE_GRID]) g->cue.due=e->tempo_clock;
    if (g->cue.ready && (moved || p[CUE_NEXT]!=q[CUE_NEXT])) wait_break(e,t,e->tempo_clock);
    // Balls on the move finish their break. Waiting ones are set up again.
    if (!g->scene.cue.rolling && (p[CUE_BALLS]!=q[CUE_BALLS] || p[CUE_LAYOUT]!=q[CUE_LAYOUT] || p[CUE_CHANGE]!=q[CUE_CHANGE]))
        rack(e,t);
    e->next_orbit=0;
}

void billiards_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    uint64_t now=e->tempo_clock;
    if (g->pending && now>=g->cue.due) {
        for (int i=0; i<g->pending; i++) if (g->hit[i].wall<g->cue.number) strike(e,t,g->hit[i].wall,g->hit[i].level);
        g->pending=0;
    }
    if (g->cue.ready && now>=g->cue.launch) shoot(e,t);
    if (g->pending && g->cue.due<e->next_orbit) e->next_orbit=g->cue.due;
    if (g->cue.ready && g->cue.launch<e->next_orbit) e->next_orbit=g->cue.launch;
}

// Remember where the stick pointed at its furthest, so that letting go keeps
// the aim until the break.
static void take_aim(Engine *e, int t) {
    Generator *g=e->generator+t;
    float x, y;
    if (!stick_target(e,t,&x,&y)) { g->cue.reach=0; return; }
    float far=fmaxf(fabsf(x),fabsf(y));
    if (far<.1f || far<.75f*g->cue.reach) return;
    g->cue.reach=fmaxf(far,g->cue.reach);
    g->cue.aim=x;
    g->cue.power=y;
    g->cue.armed=true;
}

void billiards_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    take_aim(e,t);
    // The balls lie where they stopped until a beat before the next break.
    if (!s->cue.rolling && !s->cue.racked &&
        g->cue.launch<=e->tempo_clock+meters[e->song.rhythm.meter].unit*STEP_UNITS) rack(e,t);
    g->simulation+=track_rate(&e->song,t);
    while (g->simulation>=4) {
        g->simulation-=4;
        if (s->cue.rolling) step(e,t);
    }
    double sum=0;
    s->cue.count=g->cue.number;
    s->cue.moving=0;
    for (int i=0; i<g->cue.number; i++) {
        s->cue.x[i]=g->cue.x[i]; s->cue.y[i]=g->cue.y[i];
        s->cue.vx[i]=g->cue.vx[i]; s->cue.vy[i]=g->cue.vy[i];
        double v=g->cue.vx[i]*g->cue.vx[i]+g->cue.vy[i]*g->cue.vy[i];
        sum+=v;
        s->cue.moving+=v>0;
        dim_light(s->glow+i,5);
    }
    s->cue.armed=g->cue.armed;
    s->cue.aim=aim_angle(g,p);
    s->cue.power=aim_power(g,p);
    float *out=e->input+game_base(t);
    out[CUE_ENERGY]=unit(sqrt(sum)/4);
    out[CUE_ROLLING]=s->cue.moving/(float)g->cue.number;
}
