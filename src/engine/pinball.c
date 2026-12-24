// SPDX-License-Identifier: GPL-3.0-or-later
// A small pinball table. The ball obeys real time, the notes can wait for the
// grid. The table is one unit wide, 1.5 long, and y points to the drain. At
// 750 steps a second and the speed limit the ball moves a quarter of its own
// radius a step, so it cannot jump through a wall.
#include "tools.h"
#include <math.h>
#include <string.h>

#define STEP (CONTROL/(double)RATE)
#define PIVOT_X .28
#define PIVOT_Y 1.25
#define FLIPPER .165
enum { TOP_SPEED=6, STALLED=RATE/(2*CONTROL) };

const double pin_wall[PIN_WALLS][4]={
    {0,0,0,1.08}, {1,0,1,1.08}, {0,0,1,0}, {0,.2,.2,0}, {.8,0,1,.2},
    {0,1.08,PIVOT_X,PIVOT_Y}, {1,1.08,1-PIVOT_X,PIVOT_Y},
    {.15,.86,.27,1.05}, {.85,.86,.73,1.05}
};

static double unit(double x) { return x<0 ? 0 : x>1 ? 1 : x; }
static double chance(Generator *g) { return (random_word(&g->rng)&0xffff)/65536.; }

// Eight places in three rows. The seed picks some of them and moves each a
// little. Every gap stays wide enough for the ball.
void pin_table(const Song *s, int t, PinTable *out) {
    static const float place[BUMPERS][2]={{.25,.24},{.5,.24},{.75,.24},{.35,.45},{.65,.45},{.25,.66},{.5,.66},{.75,.66}};
    const int *p=s->source[t].param;
    uint32_t seed=((uint32_t)s->seed*0x9e3779b9u)^((p[PIN_TABLE]+1)*0x85ebca6bu);
    if (!seed) seed=1;
    random_word(&seed);
    int order[BUMPERS];
    for (int i=0; i<BUMPERS; i++) order[i]=i;
    for (int i=BUMPERS-1; i>0; i--) {
        int j=(random_word(&seed)>>8)%(i+1), k=order[i];
        order[i]=order[j]; order[j]=k;
    }
    out->count=p[PIN_BUMPERS];
    for (int i=0; i<out->count; i++) {
        float x=place[order[i]][0]+((random_word(&seed)>>8&255)-127.5f)/5100;
        float y=place[order[i]][1]+((random_word(&seed)>>8&255)-127.5f)/5100;
        int j=i;
        // Further up the table is higher in the scale.
        for (; j && out->y[j-1]<y; j--) { out->x[j]=out->x[j-1]; out->y[j]=out->y[j-1]; }
        out->x[j]=x; out->y[j]=y;
    }
}

// Ends of a flipper: pivot, then tip. A lift of 0 is at rest, 1 is up.
void pin_flipper(int side, double lift, double ends[4]) {
    double a=.49-1.05*lift, way=side ? -1 : 1;
    ends[0]=side ? 1-PIVOT_X : PIVOT_X;
    ends[1]=PIVOT_Y;
    ends[2]=ends[0]+way*FLIPPER*cos(a);
    ends[3]=PIVOT_Y+FLIPPER*sin(a);
}

static void strike(Engine *e, int t, int degree, int octave, int level) {
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    int note=wrap_note(s,scale_note(s,degree)+(p[PIN_OCTAVE]+octave)*s->tuning.n);
    generate_note(e,t,make_step(snap_note(s,note),p[PATCH_ID],level,GATE,TICKS,0),EMPTY);
}

// Slingshots have the numbers after the bumpers.
static void sound(Engine *e, int t, int part, int level) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    if (part>=BUMPERS) {
        g->scene.pin.sling[part-BUMPERS]=1;
        strike(e,t,0,part-BUMPERS,level);
    } else {
        g->scene.pin.flash[part]=1;
        strike(e,t,part*(p[PIN_RANGE]-1)/(g->pin.table.count-1),0,level);
    }
}

static int line_units(const int *p) { return p[PIN_GRID]==THIRTY_SECOND ? STEP_UNITS/2 : STEP_UNITS; }

static void hit(Engine *e, int t, int part, double force) {
    Generator *g=e->generator+t;
    if (e->frame<g->pin.rest[part]) return;
    g->pin.rest[part]=e->frame+RATE/16;
    int level=part<BUMPERS ? 48+(int)(44*unit(force)) : 100;
    g->scene.pin.hits++;
    if (e->song.source[t].param[PIN_GRID]==FREE) { sound(e,t,part,level); return; }
    for (int i=0; i<g->pending; i++) if (g->hit[i].wall==part) return;
    if (g->pending==VOICES) return;
    if (!g->pending) {
        g->pin.due=grid_after(e,t,e->tempo_clock,line_units(e->song.source[t].param));
        if (g->pin.due<e->next_orbit) e->next_orbit=g->pin.due;
    }
    g->hit[g->pending++]=(WallHit){part,0,0,level};
}

// The next beat or bar that leaves at least half a beat of silence.
static void wait_ball(Engine *e, int t, uint64_t from) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    int next=s->source[t].param[PIN_NEXT], beat=meters[s->rhythm.meter].unit*STEP_UNITS;
    if (next!=NEXT_BEAT) beat=bar_units(s)*(next==NEXT_BAR ? 1 : 2);
    g->pin.launch=grid_after(e,t,from,beat);
    g->pin.ready=true;
    if (g->pin.launch<e->next_orbit) e->next_orbit=g->pin.launch;
}

static void launch(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    double side=chance(g)-.5;
    g->pin.x=.5+.5*side;
    g->pin.y=.08;
    g->pin.vx=(chance(g)<.5 ? -1 : 1)*(.35+.6*chance(g));
    g->pin.vy=.2;
    g->pin.ready=false;
    g->pin.start=e->tempo_clock;
    g->pin.still=0;
    s->pin.live=true;
    s->pin.tilt=false;
    s->pin.ball++;
    s->pin.count=s->pin.head=0;
    if (p[PIN_CALL]&CALL_LAUNCH) strike(e,t,0,1,64);
}

static void drain(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    s->pin.live=false;
    // Whoever left the sticks alone for a whole ball hands the table back.
    g->pin.player=g->pin.touched;
    g->pin.touched=false;
    if (e->song.source[t].param[PIN_CALL]&CALL_DRAIN) {
        // The last note, on the grid line of a last blow if there is one.
        if (!g->pending) g->pin.due=e->song.source[t].param[PIN_GRID]==FREE ? e->tempo_clock :
                                    grid_after(e,t,e->tempo_clock,line_units(e->song.source[t].param));
        g->hit[g->pending<VOICES ? g->pending++ : VOICES-1]=(WallHit){EMPTY,0,0,84};
        if (g->pin.due<e->next_orbit) e->next_orbit=g->pin.due;
    }
    int half=meters[e->song.rhythm.meter].unit*STEP_UNITS/2;
    wait_ball(e,t,e->tempo_clock+4*half/track_rate(&e->song,t));
}

// Push the ball out of a rounded line and reflect what moves into it.
// Returns the speed of the blow. A flipper adds the speed of its own surface.
static double bounce(Generator *g, const double w[4], double bounciness, double spin, double *across) {
    double dx=w[2]-w[0], dy=w[3]-w[1], px=g->pin.x-w[0], py=g->pin.y-w[1];
    double at=unit((px*dx+py*dy)/(dx*dx+dy*dy));
    double nx=px-at*dx, ny=py-at*dy, d=nx*nx+ny*ny;
    if (d>=PIN_BALL*PIN_BALL || d<1e-14) return 0;
    d=sqrt(d);
    nx/=d; ny/=d;
    g->pin.x+=(PIN_BALL-d)*nx;
    g->pin.y+=(PIN_BALL-d)*ny;
    if (across) *across=nx;
    double wx=-spin*at*dy, wy=spin*at*dx;
    double in=(g->pin.vx-wx)*nx+(g->pin.vy-wy)*ny;
    if (in>=0) return 0;
    g->pin.vx-=(1+bounciness)*in*nx;
    g->pin.vy-=(1+bounciness)*in*ny;
    return -in;
}

// The simple player: when the ball comes down onto a flipper, wait until it
// has rolled to a point drawn for this visit, then hit it. Skill is how often
// that works at all.
static bool robot(Generator *g, const int *p, int side) {
    double x=side ? 1-g->pin.x : g->pin.x, along=(x-PIVOT_X)/FLIPPER;
    double above=PIVOT_Y+along*FLIPPER*.53-g->pin.y;
    if (g->pin.y<PIVOT_Y-.25) { g->pin.seen[side]=false; return false; }
    if (along<0 || along>1.1 || above<-.02 || above>.075 || g->pin.vy<-.1) return false;
    if (!g->pin.seen[side]) {
        g->pin.seen[side]=true;
        g->pin.reach[side]=chance(g)*100<p[PIN_SKILL] ? .3+.55*chance(g) : 9;
    }
    return along>=g->pin.reach[side];
}

static void flippers(Engine *e, int t, const bool pressed[2], double power) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    for (int i=0; i<2; i++) {
        if (g->pin.hold[i]) g->pin.hold[i]--;
        else if (!g->pin.player && robot(g,p,i)) g->pin.hold[i]=RATE/(8*CONTROL);
        bool up=(g->pin.player ? pressed[i] : g->pin.hold[i]>0) && !s->pin.tilt;
        double before=g->pin.flip[i];
        g->pin.flip[i]=unit(before+(up ? 15*power : -9)*STEP);
        double ends[4], spin=1.05*(g->pin.flip[i]-before)/STEP;
        pin_flipper(i,g->pin.flip[i],ends);
        if (s->pin.live) bounce(g,ends,spin ? .25 : .1,i ? spin : -spin,NULL);
    }
}

static void step(Engine *e, int t, const bool pressed[2]) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    double pull=.7+.04*p[PIN_SLOPE], power=sqrt(pull/1.3);
    flippers(e,t,pressed,power);
    if (!s->pin.live) return;
    g->pin.vy+=pull*STEP;
    double v=sqrt(g->pin.vx*g->pin.vx+g->pin.vy*g->pin.vy);
    if (v>TOP_SPEED) { g->pin.vx*=TOP_SPEED/v; g->pin.vy*=TOP_SPEED/v; }
    g->pin.x+=g->pin.vx*STEP;
    g->pin.y+=g->pin.vy*STEP;
    double kick=(.5+.014*p[PIN_KICK])*power;
    for (int i=0; i<PIN_WALLS; i++) {
        double across=0, blow=bounce(g,pin_wall[i],i>=PIN_SLINGS ? .6 : .45,0,&across);
        // Only the face towards the middle of the table is a slingshot.
        if (i<PIN_SLINGS || blow<.12 || (i==PIN_SLINGS ? across<=0 : across>=0)) continue;
        g->pin.vx+=(i==PIN_SLINGS ? .8 : -.8)*kick;
        g->pin.vy-=.55*kick;
        hit(e,t,BUMPERS+i-PIN_SLINGS,1);
    }
    for (int i=0; i<g->pin.table.count; i++) {
        double dx=g->pin.x-g->pin.table.x[i], dy=g->pin.y-g->pin.table.y[i], d=dx*dx+dy*dy;
        double reach=PIN_BALL+PIN_BUMPER;
        if (d>=reach*reach || d<1e-14) continue;
        d=sqrt(d);
        dx/=d; dy/=d;
        g->pin.x+=(reach-d)*dx;
        g->pin.y+=(reach-d)*dy;
        double in=g->pin.vx*dx+g->pin.vy*dy;
        if (in>=0) continue;
        double out=fmax(-.7*in,kick);
        g->pin.vx+=(out-in)*dx;
        g->pin.vy+=(out-in)*dy;
        hit(e,t,i,-in/(1.6*power));
    }
    // A ball that lies still gets a knock on the table.
    g->pin.still=g->pin.vx*g->pin.vx+g->pin.vy*g->pin.vy<.0009 ? g->pin.still+1 : 0;
    if (g->pin.still>STALLED) {
        g->pin.vx=chance(g)-.5;
        g->pin.vy=-.6*chance(g);
        g->pin.still=0;
    }
    if (g->pin.x<0 || g->pin.x>1 || g->pin.y<0) {
        // Cannot happen with these walls, but the state has to stay bounded.
        g->pin.x=unit(g->pin.x);
        g->pin.y=fmax(0,g->pin.y);
    }
    if (g->pin.y>PIN_LENGTH-PIN_BALL) drain(e,t);
}

void pinball_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    pin_table(&e->song,t,&g->pin.table);
    wait_ball(e,t,e->tempo_clock-(e->pending&(1<<t) ? e->clock : 0));
    grid_seek(e,t,STEP_UNITS);
}

void pinball_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed || p[PIN_TABLE]!=q[PIN_TABLE] || p[PIN_BUMPERS]!=q[PIN_BUMPERS]) { generator_reset(e,t); return; }
    if (p[PIN_GRID]!=q[PIN_GRID]) clock_reset(e,t);
    bool moved=grid_moved(e,t,STEP_UNITS);
    if (moved) grid_seek(e,t,STEP_UNITS);
    if (moved || p[PIN_GRID]!=q[PIN_GRID]) g->pin.due=e->tempo_clock;
    if (g->pin.ready && (moved || p[PIN_NEXT]!=q[PIN_NEXT])) wait_ball(e,t,e->tempo_clock);
    e->next_orbit=0;
}

void pinball_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    uint64_t now=e->tempo_clock;
    if (g->pending && now>=g->pin.due) {
        for (int i=0; i<g->pending; i++) {
            if (g->hit[i].wall==EMPTY) strike(e,t,0,-1,g->hit[i].level);
            else sound(e,t,g->hit[i].wall,g->hit[i].level);
        }
        g->pending=0;
    }
    if (g->pin.ready && now>=g->pin.launch) launch(e,t);
    if (g->pending && g->pin.due<e->next_orbit) e->next_orbit=g->pin.due;
    if (g->pin.ready && g->pin.launch<e->next_orbit) e->next_orbit=g->pin.launch;
}

// Up on a stick is the flipper of its side. Left and right work both from
// one stick, for devices with a single one and while the arpeggiator has the
// right one.
static bool buttons(Engine *e, int t, bool pressed[2]) {
    const TrackPad *pad=e->pad+t;
    unsigned v=pad->target&PAD_STEER ? pad->target : 0;
    if (arpeg_enabled(&e->song,t)) v&=0x3fff;
    enum { PRESS=PAD_RANGE*3/10 };
    pressed[0]=pressed[1]=false;
    for (int i=0; i<2; i++) {
        int x=pad_axis(v,2*i), y=pad_axis(v,2*i+1);
        if (y>PRESS && y>=(x<0 ? -x : x)) pressed[i]=true;
        else if (x<-PRESS) pressed[0]=true;
        else if (x>PRESS) pressed[1]=true;
    }
    return pressed[0] || pressed[1];
}

void pinball_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    bool pressed[2];
    if (buttons(e,t,pressed)) g->pin.player=g->pin.touched=true;
    uint64_t age=e->tempo_clock-g->pin.start, limit=p[PIN_LONGEST]*bar_units(&e->song);
    age=age*track_rate(&e->song,t)/4;
    if (s->pin.live && age>=limit) s->pin.tilt=true;
    if (s->pin.live && age>=limit+2*bar_units(&e->song)) drain(e,t);
    g->simulation+=track_rate(&e->song,t);
    while (g->simulation>=4) { step(e,t,pressed); g->simulation-=4; }
    for (int i=0; i<BUMPERS; i++) dim_light(s->pin.flash+i,5);
    for (int i=0; i<2; i++) {
        dim_light(s->pin.sling+i,5);
        s->pin.flip[i]=g->pin.flip[i];
    }
    s->pin.played=g->pin.player;
    s->pin.x=g->pin.x;
    s->pin.y=g->pin.y;
    if (s->pin.live && !(g->arrivals++%8)) {
        s->pin.trail[s->pin.head][0]=s->pin.x;
        s->pin.trail[s->pin.head][1]=s->pin.y;
        s->pin.head=(s->pin.head+1)%24;
        if (s->pin.count<24) s->pin.count++;
    }
    float *out=e->input+machine_base(t);
    if (!s->pin.live) return;
    out[PIN_HEIGHT]=unit(1-s->pin.y/PIN_LENGTH);
    out[PIN_RUSH]=unit(sqrt(g->pin.vx*g->pin.vx+g->pin.vy*g->pin.vy)/4);
}
