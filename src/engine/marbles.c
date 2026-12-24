// SPDX-License-Identifier: GPL-3.0-or-later
// A run of switches. A marble falls one row a line of the grid, goes the way
// the switch points and flips it for the next one. Every switch sends half of
// its marbles each way, so with R rows the run is back where it started after
// 2^R marbles (times the marbles a switch needs to flip).
#include "tools.h"
#include <math.h>
#include <string.h>

int marble_period(const int *p) { return p[RUN_AFTER]<<p[RUN_ROWS]; }

double marble_bars(const Song *s, int t) {
    const int *p=s->source[t].param;
    return (double)marble_period(p)*p[RUN_EVERY]*grid_units[p[RUN_RATE]]*4/(track_rate(s,t)*(double)bar_units(s));
}

static int at(int row, int col) { return row*(row+1)/2+col; }

// Which way the switches point before the first marble. Zero is all left.
uint32_t marble_ways(const Song *s, int t) {
    int start=s->source[t].param[RUN_START];
    if (!start) return 0;
    uint32_t x=((uint32_t)s->seed*0x9e3779b9u)^(start*0x85ebca6bu);
    if (!x) x=1;
    random_word(&x);
    random_word(&x);
    return random_word(&x)>>8&((1u<<SWITCHES)-1);
}

// Exits have scale steps from left to right, or from the middle outwards. The
// middle gets the most marbles, so it is the root and rare notes are far away.
int marble_note(const Song *s, int t, int exit) {
    const int *p=s->source[t].param;
    int step=exit;
    if (p[RUN_NOTES]==RUN_MIDDLE) {
        int away=2*exit-p[RUN_ROWS];
        step=away>0 ? away-!(p[RUN_ROWS]&1) : -away;
    }
    return snap_note(s,wrap_note(s,scale_note(s,step*p[RUN_SPREAD])+p[RUN_OCTAVE]*s->tuning.n));
}

// A row of Pascal's triangle says how many marbles reach each exit.
static int marbles_at(int rows, int exit) {
    int n=1;
    for (int i=1; i<=exit; i++) n=n*(rows-i+1)/i;
    return n;
}

static void sound(Engine *e, int t, int exit) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    if (e->frame<g->ready[exit]) return;
    g->ready[exit]=e->frame+RATE/32;
    int patch=p[PATCH_ID];
    if (p[RUN_NOTES]==RUN_DRUMS && s->pad_count[t]) patch=s->pads[t][exit%s->pad_count[t]];
    int rows=p[RUN_ROWS];
    int level=100-p[RUN_ACCENT]*marbles_at(rows,exit)/(2*marbles_at(rows,rows/2));
    generate_note(e,t,make_step(marble_note(s,t,exit),patch,level,GATE,p[RUN_HOLD]*TICKS,0),EMPTY);
    g->scene.glow[exit]=1;
    g->scene.run.exit=exit;
}

static void drop(Generator *g, int64_t line) {
    if (g->run.number==MARBLES_MAX) return;
    g->run.marble[g->run.number].start=line;
    g->run.marble[g->run.number].side=0;
    g->run.marble[g->run.number++].col=0;
    g->run.dropped++;
}

// One line of the grid: marbles in the run move on, new ones enter. The first
// marble starts early enough to reach the exits with the downbeat.
static void advance(Engine *e, int t, int64_t line, bool heard) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    int rows=p[RUN_ROWS], kept=0;
    if (!((line+rows)%p[RUN_EVERY])) drop(g,line);
    if (g->run.extra) {
        g->run.extra=false;
        drop(g,line);
        g->scene.run.drop=1;
    }
    for (int i=0; i<g->run.number; i++) {
        int row=line-g->run.marble[i].start, col=g->run.marble[i].col;
        if (row<rows) {
            int k=at(row,col);
            g->run.marble[i].side=g->run.set>>k&1;
            col+=g->run.marble[i].side;
            if (++g->run.passed[k]>=p[RUN_AFTER]) {
                g->run.set^=1u<<k;
                g->run.passed[k]=0;
                if (heard) g->scene.run.light[k]=1;
            }
            g->run.marble[i].col=col;
        } else if (row>=rows+p[RUN_CHUTE]*col) {
            if (heard) sound(e,t,col);
            continue;
        }
        g->run.marble[kept++]=g->run.marble[i];
    }
    g->run.number=kept;
}

// Put the run where it would be if it had played since the start of the scene.
static void seek(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    grid_seek(e,t,grid_units[p[RUN_RATE]]);
    memset(&g->run,0,sizeof g->run);
    g->run.set=marble_ways(&e->song,t);
    // Whole periods change nothing. Keep enough of a start to fill the chutes.
    int64_t line=g->grid.line, period=marble_period(p)*p[RUN_EVERY], skip=0;
    if (line>MARBLES_MAX+period) skip=(line-MARBLES_MAX)/period*period;
    for (int64_t i=-p[RUN_ROWS]; i<line-skip; i++) advance(e,t,i,false);
    for (int i=0; i<g->run.number; i++) g->run.marble[i].start+=skip;
}

void marbles_reset(Engine *e, int t) { seek(e,t); }

void marbles_edit(Engine *e, int t, const Source *old, bool reseed) {
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed || grid_moved(e,t,grid_units[p[RUN_RATE]]) || p[RUN_ROWS]!=q[RUN_ROWS] || p[RUN_START]!=q[RUN_START] ||
        p[RUN_AFTER]!=q[RUN_AFTER] || p[RUN_EVERY]!=q[RUN_EVERY] || p[RUN_CHUTE]!=q[RUN_CHUTE]) seek(e,t);
}

void marbles_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    for (int i=0; i<4 && e->tempo_clock>=g->grid.due; i++) {
        advance(e,t,g->grid.line,true);
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void marbles_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int rows=p[RUN_ROWS], period=marble_period(p);
    float x=e->pad[t].x, y=e->pad[t].y;
    bool up=fabsf(y)>=fabsf(x), push=fabsf(up ? y : x)>.3f;
    if (pad_flick(e,t,push,!push)) {
        // Up drops one more marble. The other ways flip a switch by hand: down
        // the first one, left and right the one on that side below it.
        if (up && y>0) g->run.extra=true;
        else {
            int k=up ? 0 : x<0 ? 1 : 2;
            g->run.set^=1u<<k;
            g->run.passed[k]=0;
            s->run.light[k]=1;
        }
    }
    for (int i=0; i<=rows; i++) dim_light(s->glow+i,5);
    for (int i=0; i<SWITCHES; i++) dim_light(s->run.light+i,6);
    dim_light(&s->run.drop,3);
    s->run.set=g->run.set;
    s->run.count=g->run.dropped%period;
    s->run.number=g->run.number;
    s->run.part=(e->tempo_clock-g->grid.last)/(float)(g->grid.due-g->grid.last+1);
    for (int i=0; i<g->run.number; i++) {
        // The last line has already chosen the way out of this row.
        int row=g->grid.line-1-g->run.marble[i].start;
        s->run.marble[i]=(Marble){row,g->run.marble[i].col,g->run.marble[i].side};
    }
    float *out=e->input+game_base(t);
    out[RUN_CYCLE]=s->run.count/(float)period;
    out[RUN_EXIT]=s->run.exit/(float)rows;
}
