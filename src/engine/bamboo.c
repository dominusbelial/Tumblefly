// SPDX-License-Identifier: GPL-3.0-or-later
// Bamboo tubes on a garden pipe. Water runs into a tube until it is heavier in
// front than behind. It tips, empties, swings back and knocks on its stone.
// Each tube has its own size, so they drift apart and meet again.
#include "tools.h"
#include <math.h>
#include <string.h>

enum { FILLS, TIPS, POURS };

static double chance(uint32_t *seed) { return (random_word(seed)>>8&0xffff)/65536.; }

// How much longer this tube takes than the first one.
double tube_ratio(const Song *s, int t, int tube) {
    if (!tube) return 1;
    uint32_t seed=((uint32_t)s->seed*0x9e3779b9u)^((t+1)*0x85ebca6bu)^(tube*0xc2b2ae35u);
    if (!seed) seed=1;
    random_word(&seed);
    return 1+.01*s->source[t].param[TUBE_SIZES]*(.29*tube+.16*(chance(&seed)-.5));
}

// The largest tube has the lowest note.
int tube_note(const Song *s, int t, int tube) {
    const int *p=s->source[t].param;
    int degree=(p[TUBE_COUNT]-1-tube)*p[TUBE_SPREAD];
    return snap_note(s,wrap_note(s,scale_note(s,degree)+p[TUBE_OCTAVE]*s->tuning.n));
}

static double period(const Engine *e, int t, int tube) {
    return e->song.source[t].param[TUBE_FILL]*meters[e->song.rhythm.meter].unit*(double)STEP_UNITS*tube_ratio(&e->song,t,tube);
}

// Every filling needs a little more or less water.
static void refill(Engine *e, int t, int tube) {
    Generator *g=e->generator+t;
    g->tube.water[tube]=0;
    g->tube.limit[tube]=1+.004*e->song.source[t].param[TUBE_UNEVEN]*(chance(&g->rng)-.5);
    g->tube.phase[tube]=FILLS;
}

void bamboo_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    // Three quarters full, so that nobody waits long for the first knock.
    for (int i=0; i<TUBES_MAX; i++) { refill(e,t,i); g->tube.water[i]=.75; }
    g->tube.last=e->tempo_clock;
}

// A push of water from X, for all tubes.
static void splash(Engine *e, int t) {
    Generator *g=e->generator+t;
    for (int i=0; i<TUBES_MAX; i++) if (g->tube.phase[i]!=POURS) g->tube.water[i]=fmin(2,g->tube.water[i]+.6);
    g->scene.tube.extra=1;
}

void bamboo_edit(Engine *e, int t, const Source *old, bool reseed) {
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed) { generator_reset(e,t); return; }
    if (p[TUBE_GRID]!=q[TUBE_GRID]) clock_reset(e,t);
    if (p[WEATHER_CALL]!=q[WEATHER_CALL]) splash(e,t);
}

// The next line of the grid, or this moment.
static uint64_t line_at(const Engine *e, int t, uint64_t at) {
    int grid=e->song.source[t].param[TUBE_GRID];
    if (!grid) return at;
    // A line inside the present sample is now, not a whole line later.
    uint64_t from=at>(unsigned)e->bpm ? at-e->bpm+1 : 0, due=grid_after(e,t,from,grid_units[grid-1]);
    return due<e->tempo_clock ? e->tempo_clock : due;
}

static void play(Engine *e, int t, int note, float level) {
    const int *p=e->song.source[t].param;
    int v=lroundf(level);
    if (p[TUBE_NOTES] && v>0) generate_note(e,t,make_step(note,p[PATCH_ID],v>100 ? 100 : v,GATE,p[TUBE_HOLD]*TICKS,0),EMPTY);
}

static float side(const int *p, int tube) {
    return p[TUBE_COUNT]<2 ? 0 : .7f*(2*tube/(p[TUBE_COUNT]-1.f)-1);
}

static void tip(Engine *e, int t, int i) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    double water=g->tube.water[i], bar=period(e,t,i), pour=fmin(.22*bar,2.*STEP_UNITS);
    float force=(water-.7)/.9;
    g->tube.force[i]=force<.1f ? .1f : force>1 ? 1 : force;
    g->tube.phase[i]=POURS;
    g->scene.tube.pour[i]=1;
    uint64_t due=e->tempo_clock+(uint64_t)(pour*4/track_rate(&e->song,t));
    g->tube.land[i]=line_at(e,t,due);
    if (p[TUBE_NEXT] && i+1<p[TUBE_COUNT] && g->tube.phase[i+1]!=POURS) g->tube.water[i+1]=fmin(2,g->tube.water[i+1]+.009*p[TUBE_NEXT]*water);
    if (e->frame<g->tube.rest[i]) return;
    // The pour is a soft note one octave above the knock.
    if (p[TUBE_POUR]) play(e,t,snap_note(&e->song,wrap_note(&e->song,tube_note(&e->song,t,i)+e->song.tuning.n)),p[TUBE_POUR]*(.45f+.55f*g->tube.force[i]));
    if (p[TUBE_SOUNDS]) foley_pour(e,t,g->tube.force[i]);
}

static void land(Engine *e, int t, int i) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    float force=g->tube.force[i];
    refill(e,t,i);
    g->scene.glow[i]=1;
    if (e->frame<g->tube.rest[i]) return;
    g->tube.rest[i]=e->frame+RATE/8;
    play(e,t,tube_note(&e->song,t,i),100-.8f*p[TUBE_ACCENT]*(1-force));
    if (p[TUBE_SOUNDS]) foley_knock(e,t,tube_note(&e->song,t,i),1-.01f*p[TUBE_ACCENT]*(1-force),side(p,i),p[TUBE_KNOCK]==KNOCK_MIXED ? i%KNOCK_MIXED : p[TUBE_KNOCK]);   // Mixed: every tube its own
}

void bamboo_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    int n=e->song.source[t].param[TUBE_COUNT];
    // The knocks come first, so that a run on one line keeps its order.
    for (int i=0; i<n; i++) if (g->tube.phase[i]==POURS && e->tempo_clock>=g->tube.land[i]) land(e,t,i);
    for (int i=0; i<n; i++) if (g->tube.phase[i]==TIPS && e->tempo_clock>=g->tube.tip[i]) tip(e,t,i);
    for (int i=0; i<n; i++) {
        if (g->tube.phase[i]==FILLS) continue;
        uint64_t due=g->tube.phase[i]==POURS ? g->tube.land[i] : g->tube.tip[i];
        if (due<e->next_orbit) e->next_orbit=due;
    }
}

void bamboo_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int n=p[TUBE_COUNT];
    double units=(e->tempo_clock-g->tube.last)*track_rate(&e->song,t)/4.;
    g->tube.last=e->tempo_clock;
    // Up pours in more water, down holds it back. Sideways picks one tube.
    float x=e->pad[t].x, y=e->pad[t].y, flow=y>.08f ? 1+7*y : y<-.08f ? 1+y : 1;
    int picked=fabsf(x)<.25f ? EMPTY : (int)lroundf((.5f+.5f*x)*(n-1));
    s->tube.picked=picked;
    dim_light(&s->tube.extra,3);
    if (fabsf(y)>.08f) s->tube.extra=y;
    float sum=0, flash=0;
    for (int i=0; i<n; i++) {
        float more=picked==EMPTY || picked==i ? flow : 1;
        if (g->tube.phase[i]!=POURS) g->tube.water[i]=fmin(2,g->tube.water[i]+more*units/period(e,t,i));
        if (g->tube.phase[i]==FILLS && g->tube.water[i]>=g->tube.limit[i]) {
            g->tube.phase[i]=TIPS;
            g->tube.tip[i]=line_at(e,t,e->tempo_clock);
            if (g->tube.tip[i]<e->next_orbit) e->next_orbit=g->tube.tip[i];
        }
        bool down=g->tube.phase[i]==POURS;
        s->tube.tilt[i]+=.05f*((down ? 1 : 0)-s->tube.tilt[i]);
        if (s->tube.tilt[i]<1e-4f) s->tube.tilt[i]=0;
        s->tube.water[i]=down ? s->tube.water[i]*.97f : g->tube.water[i];
        if (s->tube.water[i]<1e-4f) s->tube.water[i]=0;
        dim_light(s->tube.pour+i,3);
        dim_light(s->glow+i,4);
        sum+=fminf(1,s->tube.water[i]);
        flash=fmaxf(flash,s->glow[i]);
    }
    if (!p[TUBE_SOUNDS]) foley_leave(e,t,.2f);
    else {
        float beds[BEDS]={0};
        beds[BED_STREAM]=fminf(1,.3f+.035f*n+.09f*(flow-1));
        foley_beds(e,t,p[TUBE_DETAIL]==DETAIL_LIGHT,beds);
    }
    float *out=e->input+weather_base(t);
    out[TUBE_WATER]=sum/n;
    out[TUBE_FLASH]=flash;
}
