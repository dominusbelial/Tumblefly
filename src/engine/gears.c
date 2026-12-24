// SPDX-License-Identifier: GPL-3.0-or-later
// Meshing wheels. Teeth in contact pass at the same speed, so everything is
// one count of teeth and each wheel sounds when that count is a multiple of
// its own. Whole numbers only, so the ratios never drift.
#include "tools.h"
#include <math.h>

static int gcd(int a, int b) {
    while (b) { int c=a%b; a=b; b=c; }
    return a;
}

// Teeth until all wheels are back where they started.
int gear_cycle(const int *p) {
    int all=1;
    for (int i=0; i<p[GEAR_WHEELS]; i++) all*=p[GEAR_TEETH+i]/gcd(all,p[GEAR_TEETH+i]);
    return all;
}

// Teeth until every mark is at the top together, or 0 if a held wheel has
// moved them so far apart that it cannot happen any more.
int gear_meeting(const int *p, const int tooth[WHEELS]) {
    int at=0, step=1;
    for (int i=0; i<p[GEAR_WHEELS]; i++) {
        int n=p[GEAR_TEETH+i], left=(n-tooth[i]%n)%n, tries=n;
        while (at%n!=left && tries--) at+=step;
        if (at%n!=left) return 0;
        step*=n/gcd(step,n);
    }
    return at ? at : step;
}

double gear_bars(const Song *s, int t, int teeth) {
    return (double)teeth*grid_units[s->source[t].param[GEAR_RATE]]*4/(track_rate(s,t)*(double)bar_units(s));
}

static int wrap(int64_t x, int n) {
    int y=x%n;
    return y<0 ? y+n : y;
}

// The clock has two lines for each tooth, so a push can double the speed.
static void seek(Engine *e, int t) {
    Generator *g=e->generator+t;
    grid_seek(e,t,grid_units[e->song.source[t].param[GEAR_RATE]]/2);
    g->gears.tooth=(g->grid.line+1)/2-1;
    for (int i=0; i<WHEELS; i++) g->gears.slip[i]=0;
    g->gears.held=EMPTY;
    g->gears.push=g->gears.wound=0;
}

void gears_reset(Engine *e, int t) {
    seek(e,t);
    e->generator[t].scene.gears.held=EMPTY;
}

void gears_edit(Engine *e, int t, const Source *old) {
    const int *p=e->song.source[t].param;
    bool same=!grid_moved(e,t,grid_units[p[GEAR_RATE]]/2);
    for (int i=0; i<=WHEELS; i++) same=same && p[GEAR_WHEELS+i]==old->param[GEAR_WHEELS+i];
    if (!same) seek(e,t);
}

static void advance(Engine *e, int t, int way) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    int n=p[GEAR_WHEELS], hit=0, count=0;
    g->gears.tooth+=way;
    if (g->gears.held!=EMPTY) g->gears.slip[g->gears.held]+=way;
    for (int i=0; i<n; i++) if (i!=g->gears.held && !wrap(g->gears.tooth-g->gears.slip[i],p[GEAR_TEETH+i])) {
        hit|=1<<i;
        count++;
    }
    // Wheels that meet are louder than one alone.
    int level=100-(int)lroundf(.4f*p[GEAR_ACCENT]*(n-count)/(n-1));
    for (int i=0; i<n; i++) if (hit&(1<<i)) {
        if (e->frame<g->ready[i]) continue;
        g->ready[i]=e->frame+RATE/32;
        int note=wrap_note(s,scale_note(s,p[GEAR_NOTE+i])+p[GEAR_OCTAVE]*s->tuning.n), patch=p[PATCH_ID];
        if (p[GEAR_DRUMS] && i<s->pad_count[t]) patch=s->pads[t][i];
        generate_note(e,t,make_step(snap_note(s,note),patch,level,GATE,p[GEAR_HOLD]*TICKS,0),EMPTY);
        g->scene.glow[i]=1;
    }
}

void gears_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    for (int i=0; i<4 && e->tempo_clock>=g->grid.due; i++) {
        bool whole=!(g->grid.line&1);
        if (whole) {
            g->gears.held=g->scene.gears.held;
            if (g->gears.wound && !g->gears.push) {
                int bar=bar_units(&e->song);
                g->gears.way=g->gears.wound;
                g->gears.push=2*((bar+2*g->grid.unit-1)/(2*g->grid.unit));
            }
            g->gears.wound=0;
        }
        // Forward runs at twice the speed, backward returns the way it came.
        if (g->gears.push) {
            if (whole || g->gears.way>0) advance(e,t,g->gears.way);
            g->gears.push--;
        } else if (whole) advance(e,t,1);
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void gears_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int n=p[GEAR_WHEELS];
    float x=e->pad[t].x, y=e->pad[t].y;
    bool up=fabsf(y)>.3f && fabsf(y)>=fabsf(x);
    if (pad_flick(e,t,up,!up)) g->gears.wound=y>0 ? 1 : -1;
    int held=(int)((.5f+.5f*x)*n);
    s->gears.held=!up && fabsf(x)>.2f ? held>=n ? n-1 : held : EMPTY;
    s->gears.push=g->gears.push ? g->gears.way : 0;
    // The way to the next tooth, for the picture and the signals.
    double part=(e->tempo_clock-g->grid.last)/(double)(g->grid.due-g->grid.last+1);
    if (!g->gears.push || g->gears.way<0) part=(part+!(g->grid.line&1))/2;
    if (g->gears.push && g->gears.way<0) part=-part;
    if (g->gears.tooth<0) part=1;
    double sum[2]={0};
    for (int i=0; i<n; i++) {
        int teeth=p[GEAR_TEETH+i];
        dim_light(s->glow+i,5);
        s->gears.tooth[i]=wrap(g->gears.tooth-g->gears.slip[i],teeth);
        double turn=(s->gears.tooth[i]+(i==g->gears.held ? 0 : part))/teeth;
        s->gears.turn[i]=turn;
        sum[0]+=cos(6.283185307179586*turn);
        sum[1]+=sin(6.283185307179586*turn);
    }
    int cycle=gear_cycle(p);
    float *out=e->input+machine_base(t);
    out[GEAR_CYCLE]=wrap(g->gears.tooth,cycle)/(float)cycle;
    out[GEAR_MEET]=fmin(1,sqrt(sum[0]*sum[0]+sum[1]*sum[1])/n);
}
