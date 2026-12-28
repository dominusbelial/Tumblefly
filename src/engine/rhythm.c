// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"

// Unit is the number of sixteenths in one denominator beat.
const Meter meters[METERS]={
    {"4/4",{"1+1+1+1"},4,4,1,{15}},
    {"3/4",{"1+1+1"},3,4,1,{7}},
    {"6/8",{"3+3"},6,2,1,{9}},
    {"5/4",{"3+2","2+3"},5,4,2,{9,5}},
    {"7/8",{"2+2+3","2+3+2","3+2+2"},7,2,3,{21,37,41}},
    {"12/8",{"3+3+3+3"},12,2,1,{585}}
};
const int speed_quarters[RATES]={4,1,2,6,8,16};
const int grid_units[FIGHT_GRIDS]={
    4*STEP_UNITS, 2*STEP_UNITS, 4*STEP_UNITS/3, STEP_UNITS, 2*STEP_UNITS/3, STEP_UNITS/2
};

bool group_start(const Song *s, int step) {
    const Meter *m=&meters[s->rhythm.meter];
    return (unsigned)step<24 && !(step%m->unit) && (m->starts[s->rhythm.group]&(1u<<(step/m->unit)));
}

int accent_at(const Song *s, int step) {
    const Rhythm *r=&s->rhythm;
    if (!step) return r->down;
    if (r->meter==FOUR_FOUR && step==8) return 0;
    if (group_start(s,step)) return r->back;
    if (meters[r->meter].unit==4 && !(step%4)) return 0;
    return step%2 ? 0 : r->off;
}

// Map a local, straight position to absolute master tempo units. Stretch
// the first half of each pair and compress the second, including all
// intervening ticks. Leave an unmatched eighth at the end of 7/8 alone.
uint64_t track_deadline(const Song *s, int t, uint64_t local) {
    int amount=track_swing(s,t);
    if (amount) {
        unsigned half=STEP_UNITS<<s->rhythm.eighth;
        unsigned bar=bar_units(s), x=local%bar, offset=x%(2*half);
        if (x-offset+2*half<=bar) {
            unsigned distance=offset<half ? offset : 2*half-offset;
            local+=(distance*amount+50)/100;
        }
    }
    int rate=track_rate(s,t);
    return (local*4+rate-1)/rate;
}

int phrase_index(const Song *s, int t, int row, int pos) {
    int c=s->order[row][t];
    return c==EMPTY ? EMPTY : s->chain[c][pos];
}

// Order slots remain 16 steps. A musical bar may span several slots.
void advance_order(const Song *s, int *row, int *pos) {
    if (++*pos<row_bars(s,*row)) return;
    *pos=0;
    for (int i=*row+1; i<ROWS; i++)
        for (int t=0; t<TRACKS; t++)
            if (track_enabled(s,t) && s->order[i][t]!=EMPTY) { (*row)++; return; }
    *row=0;
}

// Free collisions and their gate clock must be independent of swing.
static bool clocked(const Engine *e, int t) {
    const int *p=e->song.source[t].param;
    switch (e->generator[t].scene.type) {
    case TUMBLER: return p[TIMING]!=FREE;
    case FIREFLIES: return p[FLASH_GRID]!=FREE;
    case SWARM: return p[FLOCK_GRID]!=FREE;
    case RAIN: return p[RAIN_GRID]!=FREE;
    case DOUBLE_PENDULUM: return false;
    case BATTLE: return p[FIGHT_SNAP]!=0;
    case PINBALL: return p[PIN_GRID]!=FREE;
    case BILLIARDS: return p[CUE_GRID]!=FREE;
    case DRUM_SKIN: return p[SKIN_GRID]!=FREE;
    case BAMBOO: return p[TUBE_GRID]!=FREE;
    case ORRERY: return p[RATIO_SET]!=GOLDEN;
    default: return true;
    }
}

// Accent the unswung master position. A late eighth can sound in
// the next sixteenth without losing its offbeat emphasis.
int accent_step(const Engine *e, int t) {
    const Song *s=&e->song;
    int amount=track_swing(s,t);
    if (!amount || !clocked(e,t)) return e->bar_step;
    int rate=track_rate(s,t);
    uint64_t local=e->tempo_clock*rate/4;
    unsigned half=STEP_UNITS<<s->rhythm.eighth;
    unsigned bar=bar_units(s), x=local%bar, offset=x%(2*half);
    if (x-offset+2*half<=bar) {
        unsigned split=half*(100+amount)/100;
        unsigned straight=offset<split ? offset*100/(100+amount) :
                          half+(offset-split)*100/(100-amount);
        local=local-offset+straight;
    }
    return (local*4/rate)/STEP_UNITS%bar_steps(s);
}

// Tools with their own grid keep the next line and its moment. Lines count
// from the start of the scene, so a track that joins late falls into place.
static uint64_t grid_now(const Engine *e, int t) {
    return e->tempo_clock-(e->pending&(1<<t) ? e->clock : 0);
}

void grid_seek(Engine *e, int t, int unit) {
    GridClock *c=&e->generator[t].grid;
    const Song *s=&e->song;
    uint64_t now=grid_now(e,t);
    int64_t local=now*track_rate(s,t)/4-4*STEP_UNITS;
    c->unit=unit;
    c->rhythm=s->rhythm;
    c->feel=s->feel[t];
    c->line=local>0 ? local/unit : 0;
    while ((c->due=track_deadline(s,t,c->line*unit))<now) c->line++;
    c->last=now;
    e->next_orbit=0;
}

bool grid_moved(const Engine *e, int t, int unit) {
    const GridClock *c=&e->generator[t].grid;
    const Rhythm *a=&c->rhythm, *b=&e->song.rhythm;
    return c->unit!=unit || c->feel.speed!=e->song.feel[t].speed || c->feel.swing!=e->song.feel[t].swing ||
           a->meter!=b->meter || a->swing!=b->swing || a->eighth!=b->eighth;
}

void grid_next(Engine *e, int t) {
    GridClock *c=&e->generator[t].grid;
    c->last=c->due;
    c->due=track_deadline(&e->song,t,++c->line*c->unit);
}

// The first line of a grid at or after a moment, in master tempo units.
uint64_t grid_after(const Engine *e, int t, uint64_t at, int unit) {
    int64_t local=at*track_rate(&e->song,t)/4-4*STEP_UNITS, line=local>0 ? local/unit : 0;
    uint64_t due;
    while ((due=track_deadline(&e->song,t,line*unit))<at) line++;
    return due;
}

// Keep a hit for the next line of 1/16 or 1/32. A part that is hit twice
// before the line sounds once, as loud as the harder hit. Returns true if
// the tool plays free of the grid and the hit has to sound now.
bool grid_hit(Engine *e, int t, int part, int level, int grid, uint64_t *due) {
    Generator *g=e->generator+t;
    if (grid==FREE) return true;
    int at=0;
    while (at<g->pending && g->hit[at].wall!=part) at++;
    if (at==VOICES) {
        // Full: the quietest one gives way.
        at=0;
        for (int i=1; i<VOICES; i++) if (g->hit[i].level<g->hit[at].level) at=i;
        if (g->hit[at].level>=level) return false;
    } else if (at<g->pending) {
        if (g->hit[at].level>=level) return false;
    } else if (!g->pending++) {
        // A line inside the present sample is now, not a whole line later.
        uint64_t now=e->tempo_clock, from=now>=(unsigned)e->bpm ? now-e->bpm+1 : 0;
        *due=grid_after(e,t,from,grid==THIRTY_SECOND ? STEP_UNITS/2 : STEP_UNITS);
        if (*due<now) *due=now;
        if (*due<e->next_orbit) e->next_orbit=*due;
    }
    g->hit[at]=(WallHit){part,0,0,level};
    return false;
}

static uint64_t edge_time(const Engine *e, int t, uint64_t local) {
    if (clocked(e,t)) return track_deadline(&e->song,t,local);
    int rate=track_rate(&e->song,t);
    return (local*4+rate-1)/rate;
}

static uint64_t interval(const Engine *e, int t) {
    // A 16-step ring always makes one turn per local bar. Other lengths
    // retain their ratios across downbeats.
    return e->generator[t].scene.type==RINGS ? bar_units(&e->song)/(STEPS*TICKS) : TICK_UNITS;
}

void clock_reset(Engine *e, int t) {
    const Song *s=&e->song;
    TrackClock *c=&e->rhythm[t];
    *c=(TrackClock){.random=(0x85ebca6bu*(t+1))^s->seed};
    e->delayed[t].count=0;
    e->independent&=~(1<<t);
    int type=e->generator[t].scene.type;
    if (type==LOOP || (!s->feel[t].speed && (!track_swing(s,t) || !clocked(e,t)) &&
                      !(type==RINGS && bar_steps(s)!=STEPS))) return;
    e->independent|=1<<t;
    uint64_t now=e->tempo_clock, unit=interval(e,t);
    if (e->pending&(1<<t)) now-=e->clock;
    uint64_t local=now*track_rate(s,t)/4;
    // Seek from this bar so a delayed pickup is included.
    c->index=(local-local%bar_units(s))/unit;
    while ((c->due=edge_time(e,t,c->index*unit))<now) c->index++;
    c->step=c->index ? (c->index-1)/TICKS : 0;
    if (type==PHRASE_SOURCE) {
        // Keep harmony, automation and the swing clock scene-relative.
        // Only the tracker address includes the selected row offset.
        int row=e->scene_row;
        uint64_t slot=e->first_step/STEPS+c->step/STEPS;
        if (row && !slot) {
            c->row=row;
            e->next_track=0;
            return;
        }
        for (int i=0; i<row; i++) slot+=row_bars(s,i);
        slot%=song_bars(s);
        for (;;) {
            int length=row_bars(s,c->row);
            if (slot<(unsigned)length) break;
            slot-=length;
            c->row++;
        }
        c->pos=slot;
    }
    e->next_track=0;
}

void track_edges(Engine *e, bool boundary) {
    int ready=e->enabled & ~e->pending;
    e->edges=boundary ? ready & ~e->independent : 0;
    if (e->tempo_clock<e->next_track) return;
    e->next_track=UINT64_MAX;
    for (int t=0; t<TRACKS; t++) if ((ready&e->independent)&(1<<t)) {
        TrackClock *c=&e->rhythm[t];
        if (e->tempo_clock>=c->due) {
            c->tick=c->index%TICKS;
            c->step=c->index/TICKS;
            if (!c->tick && c->step && !(c->step%STEPS) && e->generator[t].scene.type==PHRASE_SOURCE)
                advance_order(&e->song,&c->row,&c->pos);
            e->edges|=1<<t;
            c->due=edge_time(e,t,++c->index*interval(e,t));
        }
        if (c->due<e->next_track) e->next_track=c->due;
    }
}
