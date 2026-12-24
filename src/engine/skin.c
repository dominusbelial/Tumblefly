// SPDX-License-Identifier: GPL-3.0-or-later
// The wave equation on a round skin with a still rim, 17 cells across and 375
// steps a second. A wave may cross at most .67 cells a step. The limit for a
// stable grid in two dimensions is .707, so no setting can make it grow.
#include "tools.h"
#include <math.h>
#include <string.h>

enum { N=SKIN_SIZE, MIDDLE=N/2+1, SKIN_STEP=2*CONTROL, DIRECT=2 };
#define LIMIT 4.f
#define FASTEST .67f

// First and last cell of each row inside the rim.
static const uint8_t from_cell[N+2]={0,7,5,4,3,2,2,1,1,1,1,1,2,2,3,4,5,7,0};

static double chance(Generator *g) { return (random_word(&g->rng)>>8&0xffff)/65536.; }

int skin_note(const Song *s, int t, int mark) {
    const int *p=s->source[t].param;
    return snap_note(s,wrap_note(s,scale_note(s,mark*p[SKIN_SPREAD])+p[SKIN_OCTAVE]*s->tuning.n));
}

// Places on a disc of radius one.
void skin_marks(const Song *s, int t, float mark[MARKS][2]) {
    const int *p=s->source[t].param;
    int n=p[SKIN_MARKS];
    uint32_t seed=(uint32_t)s->seed*0x9e3779b9u^(t+1)*0x85ebca6bu;
    if (!seed) seed=1;
    random_word(&seed);
    for (int i=0; i<MARKS; i++) {
        double r=0, a=0, part=i/(double)(n-1);
        if (p[SKIN_LAYOUT]==MARKS_LINE) r=1.6*part-.8;
        else if (p[SKIN_LAYOUT]==MARKS_RING) { r=.6; a=6.283185307179586*i/n; }
        else if (p[SKIN_LAYOUT]==MARKS_SPIRAL) { r=.12+.7*part; a=2.4*i; }
        else {
            double best=-1;
            for (int k=0; k<8; k++) {
                double x=.85*sqrt((random_word(&seed)>>8&0xffff)/65536.), y=(random_word(&seed)>>8&0xffff)*(6.283185307179586/65536), near=9;
                for (int j=0; j<i; j++) near=fmin(near,hypot(x*cos(y)-mark[j][0],x*sin(y)-mark[j][1]));
                if (near>best) { best=near; r=x; a=y; }
            }
        }
        if (i>=n) r=0;
        mark[i][0]=r*cos(a);
        mark[i][1]=r*sin(a);
    }
}

static int cell(float x) { return MIDDLE+(int)lroundf(x*(N/2)); }

static void strike(Engine *e, int t, int mark, int level) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    generate_note(e,t,make_step(skin_note(&e->song,t,mark),p[PATCH_ID],level,GATE,p[SKIN_HOLD]*TICKS,0),EMPTY);
    g->scene.glow[mark]=1;
}

// The wave passes a marker. A high crest is a loud note.
static void pass(Engine *e, int t, int mark, float height) {
    Generator *g=e->generator+t;
    if (e->frame<g->skin.rest[mark]) return;
    g->skin.rest[mark]=e->frame+RATE/16;
    int level=30+(int)lroundf(70*sqrtf(fminf(1,height/.6f)));
    if (grid_hit(e,t,mark,level,e->song.source[t].param[SKIN_GRID],&g->skin.due)) strike(e,t,mark,level);
}

// Press a round dent into the skin and let go. Force is 0 to 1.
static void blow(Engine *e, int t, float x, float y, float force) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    float r=sqrtf(x*x+y*y);
    if (r>.85f) { x*=.85f/r; y*=.85f/r; }
    for (int j=1; j<=N; j++) for (int i=from_cell[j]; i<=N+1-from_cell[j]; i++) {
        float a=i-MIDDLE-x*(N/2), b=j-MIDDLE-y*(N/2), d=(a*a+b*b)*(1/9.f);
        if (d>=1) continue;
        float *u=&g->skin.u[j][i];
        *u+=force*(1-d)*(1-d);
        if (*u>LIMIT) *u=LIMIT;
    }
    g->skin.moving=true;
    s->skin.x=x; s->skin.y=y;
    s->skin.light=1;
    s->skin.strikes++;
    // What lies under the stick sounds at once.
    for (int i=0; i<p[SKIN_MARKS]; i++) {
        float a=g->skin.mark[i][0]-x, b=g->skin.mark[i][1]-y;
        if ((a*a+b*b)*(N/2)*(N/2)<DIRECT*DIRECT) {
            pass(e,t,i,force);
            g->skin.rising[i]=0;
        }
    }
}

// The usual place: a distance from the middle, plus some seeded wander. While
// the stick is held it shows the place instead.
static void place_blow(Engine *e, int t, float force) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    float x, y;
    double r=sqrt(chance(g)), a=6.283185307179586*chance(g);
    if (stick_target(e,t,&x,&y)) blow(e,t,x,-y,force);
    else blow(e,t,.008*p[SKIN_WANDER]*r*cos(a),.0085*p[SKIN_SPOT]+.008*p[SKIN_WANDER]*r*sin(a),force);
}

static void step(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    float (*u)[N+2]=g->skin.u, (*v)[N+2]=g->skin.v;
    // Cells a step from the time a wave takes from rim to rim.
    float steps=p[SKIN_CROSS]*4.f*STEP_UNITS/(track_rate(&e->song,t)*(float)e->bpm*SKIN_STEP);
    float speed=(N-1)/steps;
    if (speed>FASTEST) speed=FASTEST;
    float ring=p[SKIN_RING]*.01f, k=speed*speed, keep=expf(-speed/((N-1)*(.25f+4*ring*ring))), sum=0;
    for (int j=1; j<=N; j++) for (int i=from_cell[j], end=N+1-i; i<=end; i++) {
        float a=(v[j][i]+k*(u[j-1][i]+u[j+1][i]+u[j][i-1]+u[j][i+1]-4*u[j][i]))*keep;
        // Far ahead of the wave the numbers get too small for a fast sum.
        v[j][i]=fabsf(a)<1e-12f ? 0 : a;
    }
    for (int j=1; j<=N; j++) for (int i=from_cell[j], end=N+1-i; i<=end; i++) {
        float a=u[j][i]+v[j][i];
        if (fabsf(a)<1e-12f) a=0;
        a=a>LIMIT ? LIMIT : a<-LIMIT ? -LIMIT : a;
        u[j][i]=a;
        sum+=a*a;
    }
    if (!isfinite(sum)) sum=0;
    float quiet=.4f*powf(.04f,p[SKIN_HEAR]*.01f);
    for (int i=0; i<p[SKIN_MARKS]; i++) {
        int x=cell(g->skin.mark[i][0]), y=cell(g->skin.mark[i][1]);
        float now=v[y][x], before=g->skin.rising[i];
        if (before>0 && now<=0 && u[y][x]>quiet) pass(e,t,i,u[y][x]);
        g->skin.rising[i]=now;
    }
    g->scene.skin.energy=fminf(1,sqrtf(sum)*.35f);
    if (sum>1e-6f) return;
    memset(u,0,sizeof g->skin.u);
    memset(v,0,sizeof g->skin.v);
    g->scene.skin.energy=0;
    g->skin.moving=false;
}

static const Engine *listen(const Engine *e) { return e->parent ? e->parent : e; }

// Another track, or EMPTY for the clock. A track cannot strike itself.
static int striker(const Engine *e, int t) {
    int from=e->song.source[t].param[SKIN_FROM]-1;
    return from==t || from<0 ? EMPTY : from;
}

void skin_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    int from=striker(e,t);
    skin_marks(&e->song,t,g->skin.mark);
    if (from!=EMPTY) g->skin.seen=listen(e)->struck[from].count;
    grid_seek(e,t,e->song.source[t].param[SKIN_EVERY]*STEP_UNITS);
}

void skin_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed) { generator_reset(e,t); return; }
    if (p[SKIN_GRID]!=q[SKIN_GRID]) { clock_reset(e,t); g->skin.due=e->tempo_clock; }
    if (p[SKIN_MARKS]!=q[SKIN_MARKS] || p[SKIN_LAYOUT]!=q[SKIN_LAYOUT]) {
        skin_marks(&e->song,t,g->skin.mark);
        memset(g->skin.rising,0,sizeof g->skin.rising);
    }
    if (p[SKIN_FROM]!=q[SKIN_FROM]) {
        int from=striker(e,t);
        if (from!=EMPTY) g->skin.seen=listen(e)->struck[from].count;
    }
    if (grid_moved(e,t,p[SKIN_EVERY]*STEP_UNITS)) { grid_seek(e,t,p[SKIN_EVERY]*STEP_UNITS); g->skin.due=e->tempo_clock; }
    e->next_orbit=0;
}

void skin_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    // The clock strikes first, so a marker under the stick is on the beat.
    for (int i=0; i<4 && e->tempo_clock>=g->grid.due; i++) {
        if (striker(e,t)==EMPTY) place_blow(e,t,p[SKIN_FORCE]*.01f);
        grid_next(e,t);
    }
    if (g->pending && e->tempo_clock>=g->skin.due) {
        for (int i=0; i<g->pending; i++) if (g->hit[i].wall<p[SKIN_MARKS]) strike(e,t,g->hit[i].wall,g->hit[i].level);
        g->pending=0;
    }
    if (g->pending && g->skin.due<e->next_orbit) e->next_orbit=g->skin.due;
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void skin_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int from=striker(e,t);
    if (from!=EMPTY && g->skin.seen!=listen(e)->struck[from].count) {
        g->skin.seen=listen(e)->struck[from].count;
        place_blow(e,t,p[SKIN_FORCE]*.0001f*listen(e)->struck[from].level);
    }
    // A push strikes where the stick is once it has settled for 24 ms.
    float x, y;
    bool held=stick_target(e,t,&x,&y) && x*x+y*y>.04f;
    if (!held) g->skin.settle=0;
    else if (g->skin.settle<18 && ++g->skin.settle==18) blow(e,t,x,-y,p[SKIN_FORCE]*.01f);
    s->skin.held=held;
    if (++g->steps&1 && g->skin.moving) step(e,t);
    for (int i=0; i<MARKS; i++) dim_light(s->glow+i,5);
    dim_light(&s->skin.light,4);
    if (!(g->steps%8)) for (int j=0; j<N; j++) for (int i=0; i<N; i++) {
        float a=160*g->skin.u[j+1][i+1];
        s->skin.height[j*N+i]=a>127 ? 127 : a<-127 ? -127 : a;
    }
    float *out=e->input+game_base(t);
    out[SKIN_ENERGY]=s->skin.energy;
    out[SKIN_CENTRE]=fminf(1,2*fabsf(g->skin.u[MIDDLE][MIDDLE]));
    if (out[SKIN_CENTRE]<1e-9f) out[SKIN_CENTRE]=0;
}
