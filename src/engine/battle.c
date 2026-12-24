// SPDX-License-Identifier: GPL-3.0-or-later
// A recorded match plays the track. The event list belongs to the song and
// never changes while it sounds. Every note is a pure function of the list,
// the settings, the seed and the song position, so a start in the middle
// finds the same notes as a full play and nothing has to be simulated.
#include "tools.h"
#include <math.h>
#include <stdlib.h>

enum { PER_MS=RATE/1000, SCAN=512, WARM_MS=20000 };
#define NUDGE .25 // Keeps whole milliseconds off the exact middle of two lines
static const int grid_units[FIGHT_GRIDS]={
    4*STEP_UNITS, 2*STEP_UNITS, 4*STEP_UNITS/3, STEP_UNITS, 2*STEP_UNITS/3, STEP_UNITS/2
};
// How much a kind matters when several fall into one gap, how long it rings
// (sixteenths) and how much it adds to the heat of the fight.
static const struct { uint8_t rank, length, heat; } trait[BATTLE_KINDS]={
    [SHOT_BURST]={0,1,4}, [MISSILE_LAUNCH]={12,2,8}, [MISSILE_HIT]={16,2,12},
    [BLAST_SMALL]={16,3,14}, [BLAST_MIDDLE]={40,6,24}, [BLAST_LARGE]={70,12,40},
    [STATION_HIT]={36,6,20}, [STATION_LOST]={100,16,50}, [GATE_JUMP]={10,4,4}
};

static float unit(float x) { return x<0 ? 0 : x>1 ? 1 : x; }

int battle_find(const Battle *b, double ms) {
    int lo=0, hi=b->count;
    while (lo<hi) {
        int mid=(lo+hi)/2;
        if (b->event[mid].time+NUDGE<ms) lo=mid+1;
        else hi=mid;
    }
    return lo;
}

// Battle milliseconds and local tempo units meet at this moment. Within a
// steady tempo the line through it is the same from everywhere.
typedef struct { double ms, at, per; } Hands;
static Hands hands(const Engine *e, int t) {
    const Battle *b=&e->song.battle;
    int rate=track_rate(&e->song,t);
    double at=e->tempo_clock*.25*rate;
    if (e->song.source[t].param[FIGHT_CLOCK]==FIGHT_TEMPO) {
        double per=(double)PER_MS*b->bpm;
        return (Hands){((int64_t)e->tempo_clock+e->fight_units)*.25*rate/per,at,per};
    }
    return (Hands){(e->frame+e->fight_frames)/PER_MS,at,PER_MS*e->bpm*.25*rate};
}

// The grid restarts at every bar. Up to `gap` neighbouring lines form one
// group and each group sounds at most once.
typedef struct { double begin, start; int first, count; } Group;
static Group group(const Engine *e, int t, int64_t id) {
    const int *p=e->song.source[t].param;
    int grid=grid_units[p[FIGHT_GRID]], bar=bar_units(&e->song);
    int lines=(bar+grid-1)/grid, groups=(lines+p[FIGHT_GAP]-1)/p[FIGHT_GAP];
    Group g={.first=id%groups*p[FIGHT_GAP]};
    g.count=lines-g.first<p[FIGHT_GAP] ? lines-g.first : p[FIGHT_GAP];
    g.start=(double)(id/groups)*bar+(double)g.first*grid;
    g.begin=g.start-grid*.5;
    return g;
}

typedef struct { int64_t id; int event, line, score; double at, straight; } Pick;

// The strongest event of a group. A blow outranks fire and the first line
// of the group outranks the others, which keeps a steady stream steady.
static Pick strongest(const Engine *e, int t, int64_t id, Hands h) {
    Pick best={.event=EMPTY};
    if (id<0) return best;
    const Battle *b=&e->song.battle;
    const int *p=e->song.source[t].param;
    int grid=grid_units[p[FIGHT_GRID]];
    Group g=group(e,t,id);
    double lo=h.ms+(g.begin-h.at)/h.per, hi=h.ms+(group(e,t,id+1).begin-h.at)/h.per;
    if (hi<=0) return best;
    bool again=p[FIGHT_END]==FIGHT_REPEAT;
    int64_t lap=again && lo>0 ? (int64_t)(lo/b->length) : 0;
    for (int left=SCAN; left>0; lap++) {
        double zero=(double)lap*b->length;
        if (zero>=hi) break;
        for (int i=battle_find(b,lo-zero); i<b->count && left>0; i++,left--) {
            const BattleEvent *v=b->event+i;
            double ms=zero+v->time+NUDGE;
            if (ms>=hi) break;
            if (!p[HEAR_KIND+v->kind] || v->strength<p[FIGHT_FLOOR]) continue;
            double at=h.at+(ms-h.ms)*h.per;
            int line=(int)floor((at-g.begin)/grid);
            line=line<0 ? 0 : line>=g.count ? g.count-1 : line;
            int score=v->strength+trait[v->kind].rank+(line ? 0 : 24);
            if (score<=best.score) continue;
            double straight=g.start+(double)line*grid;
            best=(Pick){lap*b->count+i,i,g.first+line,score,at,straight};
        }
        if (!again) break;
    }
    return best;
}

// Two groups can put their notes closer than the gap. The stronger one stays.
static bool crowded(const int *p, Pick a, Pick other, bool earlier) {
    if (other.event==EMPTY) return false;
    double x=a.at+(a.straight-a.at)*p[FIGHT_SNAP]*.01, y=other.at+(other.straight-other.at)*p[FIGHT_SNAP]*.01;
    return fabs(x-y)<(double)p[FIGHT_GAP]*grid_units[p[FIGHT_GRID]]-1 &&
           (other.score>a.score || (earlier && other.score==a.score));
}

// Find the note of the current group, or the moment to look at the next one.
static void aim(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    int rate=track_rate(s,t);
    Hands h=hands(e,t);
    int64_t id=g->fight.group;
    Pick a=strongest(e,t,id,h);
    g->fight.bpm=e->bpm;
    g->fight.origin=e->fight_origin;
    g->fight.event=EMPTY;
    if (a.event!=EMPTY && a.id>g->fight.played && !crowded(p,a,strongest(e,t,id-1,h),true) &&
        !crowded(p,a,strongest(e,t,id+1,h),false)) {
        double line=p[FIGHT_SNAP] ? track_deadline(s,t,(uint64_t)a.straight) : 0, at=a.at*4/rate;
        double due=at+(line-at)*p[FIGHT_SNAP]*.01;
        // Loosely snapped notes just before a start belong to the music before it.
        if (due>-1) {
            g->fight.event=a.event;
            g->fight.line=a.line;
            g->fight.played=a.id-1;
            g->fight.due=due>0 ? (uint64_t)ceil(due) : 0;
            return;
        }
    }
    double end=group(e,t,id+1).begin*4/rate;
    g->fight.due=end>0 ? (uint64_t)ceil(end) : 0;
}

static void seek(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    uint64_t now=e->tempo_clock;
    if (e->pending&(1<<t)) now-=e->clock;
    g->fight.grid=p[FIGHT_GRID];
    g->fight.gap=p[FIGHT_GAP];
    g->fight.rate=track_rate(s,t);
    g->fight.meter=s->rhythm.meter;
    g->fight.played=-1;
    int bar=bar_units(s), grid=grid_units[p[FIGHT_GRID]];
    int lines=(bar+grid-1)/grid, groups=(lines+p[FIGHT_GAP]-1)/p[FIGHT_GAP];
    int64_t local=now*g->fight.rate/4;
    g->fight.group=local/bar*groups+local%bar/((int64_t)grid*p[FIGHT_GAP])-1;
    if (g->fight.group<0) g->fight.group=0;
    for (int i=0; i<8; i++) {
        aim(e,t);
        if (g->fight.due>=now) break;
        g->fight.group++;
    }
    e->next_orbit=0;
}

static int fifth(const Song *s) {
    if (degree_mode(&s->tuning)) return nearest_degree(&s->tuning,700);
    const Scale *a=&scales[s->scale];
    int best=0;
    for (int i=0; i<a->n; i++) if (abs(a->semitone[i]-7)<abs(a->semitone[best]-7)) best=i;
    return best;
}

static uint32_t draw(const Song *s, int t, unsigned at) {
    uint32_t x=((uint32_t)s->seed*0x9e3779b9u) ^ ((t+1)*0x85ebca6bu) ^ (at*0xc2b2ae35u);
    if (!x) x=1;
    random_word(&x);
    return random_word(&x)>>8;
}

// A figure repeats with the bar: the same beat asks for the same degree, so
// scattered fire becomes a sequence with holes instead of a random walk.
static int degree(const Song *s, int t, const BattleEvent *v, int line) {
    const int *p=s->source[t].param;
    int n=scale_size(s), range=p[FIGHT_RANGE];
    uint32_t r=draw(s,t,line%16);
    switch (p[FIGHT_PITCH]) {
    case PITCH_SIDE: return v->side*(range-1)/127;
    case PITCH_POWER: return (127-v->strength)*(range-1)/126;
    case PITCH_ROOT: return !big_blow(v->kind) && r%3==0 ? fifth(s) : 0;
    }
    if (line%4==0) {
        int tone[]={0,fifth(s),n,0};
        int pick=tone[r&3];
        return pick<range ? pick : 0;
    }
    return r%range;
}

static void strike(Engine *e, int t, const BattleEvent *v, int line) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    int octave=p[FIGHT_OCTAVE], dark=0, pan=0;
    if ((p[FIGHT_FAR]&FAR_OCTAVE) && v->depth>=64) octave++;
    if (p[FIGHT_FAR]&FAR_FILTER) dark=v->depth;
    if (!big_blow(v->kind)) {
        pan=(v->side-64)*p[FIGHT_WIDTH]/63;
        if (e->pad[t].x) pan+=lroundf(70*e->pad[t].x);
        pan=pan<-100 ? -100 : pan>100 ? 100 : pan;
    }
    int note=wrap_note(s,scale_note(s,degree(s,t,v,line))+octave*s->tuning.n);
    int level=100-(int)lroundf(p[FIGHT_FEEL]*.85f*(1-v->strength/127.f));
    int hold=1+(trait[v->kind].length*(32+v->strength)-1)/159;
    if (hold>p[FIGHT_HOLD]) hold=p[FIGHT_HOLD];
    generate_note(e,t,make_step(snap_note(s,note),p[PATCH_ID],level,GATE,hold*TICKS,0),place(pan,dark));
    g->scene.fight.flash[v->kind]=1;
    g->scene.fight.sent++;
    Bus *b=&e->bus;
    bool heard=!(b->active.mute&(1u<<t)) && (!b->active.solo || b->active.solo&(1u<<t));
    if (big_blow(v->kind) && p[FIGHT_ACCENT] && !e->parent && heard) {
        float depth=p[FIGHT_ACCENT]*.01f*(v->kind==BLAST_LARGE || v->kind==STATION_LOST ? 1 : .6f)*(.4f+.6f*v->strength/127);
        if (!b->accent && !b->accent_hold) b->accent_mask=0;
        b->accent_mask|=1u<<t;
        if (depth>=b->accent) {
            b->accent_depth=depth;
            b->accent_hold=RATE*3/50;
        }
    }
}

// Notes fall on their own deadlines, next to the planets of ORRERY.
void battle_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Battle *b=&e->song.battle;
    if (!b->count) return;
    uint64_t now=e->tempo_clock;
    if (g->fight.origin!=e->fight_origin) { g->fight.played=-1; aim(e,t); }
    else if (g->fight.bpm!=e->bpm) aim(e,t);
    for (int i=0; i<4 && now>=g->fight.due; i++) {
        if (g->fight.event!=EMPTY) {
            strike(e,t,b->event+g->fight.event,g->fight.line);
            g->scene.fight.last=g->fight.event;
            g->fight.played++;
        }
        g->fight.group++;
        aim(e,t);
    }
    if (g->fight.throwing && now>=g->fight.thrown) {
        g->fight.throwing=false;
        strike(e,t,&(BattleEvent){0,BLAST_LARGE,120,64,0},0);
    }
    if (g->fight.due<e->next_orbit) e->next_orbit=g->fight.due;
    if (g->fight.throwing && g->fight.thrown<e->next_orbit) e->next_orbit=g->fight.thrown;
}

static void feel(const Battle *b, Scene *s, int i) {
    const BattleEvent *v=b->event+i;
    s->fight.heat+=(1-s->fight.heat)*trait[v->kind].heat*(.002f+.008f*v->strength/127);
    if (big_blow(v->kind) || v->kind==BLAST_SMALL || v->kind==MISSILE_HIT) {
        float blow=v->strength/127.f*(big_blow(v->kind) ? 1 : .5f);
        if (blow>s->fight.blow) s->fight.blow=blow;
    }
}

static double position(const Engine *e, int t, bool *over) {
    const Battle *b=&e->song.battle;
    double ms=hands(e,t).ms;
    *over=ms>=b->length && e->song.source[t].param[FIGHT_END]==FIGHT_STOP;
    if (ms<0) return 0;
    return *over ? b->length : fmod(ms,b->length);
}

// The heat of a start in the middle has to be that of a full play, up to
// what the last twenty seconds leave behind.
static void warm(Engine *e, int t) {
    const Battle *b=&e->song.battle;
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    double now=position(e,t,&s->fight.over), last=now-WARM_MS;
    s->fight.heat=s->fight.blow=0;
    int end=battle_find(b,now), i=battle_find(b,last);
    if (end-i>2*SCAN) i=end-2*SCAN;
    for (; i<end; i++) {
        double at=b->event[i].time;
        if (at>last) {
            s->fight.heat*=expf((last-at)/6000);
            s->fight.blow*=expf((last-at)/350);
            last=at;
        }
        feel(b,s,i);
    }
    s->fight.heat*=expf((last-now)/6000);
    s->fight.blow*=expf((last-now)/350);
    g->fight.cursor=end;
    g->fight.ms=s->fight.ms=now;
}

void battle_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    g->scene.fight.last=EMPTY;
    if (!e->song.battle.count) return;
    seek(e,t);
    warm(e,t);
}

void battle_edit(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    if (!s->battle.count) return;
    if (g->fight.grid!=p[FIGHT_GRID] || g->fight.gap!=p[FIGHT_GAP] || g->fight.rate!=track_rate(s,t) ||
        g->fight.meter!=s->rhythm.meter) seek(e,t);
    else {
        aim(e,t);
        e->next_orbit=0;
    }
}

void battle_control(Engine *e, int t) {
    const Battle *b=&e->song.battle;
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    float y=e->pad[t].y;
    bool flick=pad_flick(e,t,fabsf(y)>.3f,fabsf(y)<=.3f);
    if (!b->count) return;
    if (g->fight.origin!=e->fight_origin || g->fight.bpm!=e->bpm) e->next_orbit=0;
    if (flick && !g->fight.throwing) {
        uint64_t local=e->tempo_clock*track_rate(&e->song,t)/4;
        int grid=grid_units[p[FIGHT_GRID]];
        g->fight.throwing=true;
        g->fight.thrown=p[FIGHT_SNAP] ? track_deadline(&e->song,t,(local/grid+1)*grid) : e->tempo_clock;
        e->next_orbit=0;
    }
    double ms=position(e,t,&s->fight.over);
    if (ms<g->fight.ms-100 || ms>g->fight.ms+WARM_MS/4) warm(e,t);
    else {
        s->fight.heat*=1-CONTROL/(6.f*RATE);
        s->fight.blow*=1-CONTROL/(.35f*RATE);
        for (int left=SCAN; left-- && g->fight.cursor<b->count && b->event[g->fight.cursor].time+NUDGE<ms;)
            feel(b,s,g->fight.cursor++);
        g->fight.ms=s->fight.ms=ms;
    }
    if (s->fight.heat<1e-5f) s->fight.heat=0;
    if (s->fight.blow<1e-4f) s->fight.blow=0;
    for (int i=0; i<BATTLE_KINDS; i++) if (s->fight.flash[i]>0) {
        s->fight.flash[i]-=4.f*CONTROL/RATE;
        if (s->fight.flash[i]<0) s->fight.flash[i]=0;
    }
    float *out=e->input+battle_base(t);
    out[FIGHT_HEAT]=unit(s->fight.heat);
    out[FIGHT_BLOW]=unit(s->fight.blow);
}
