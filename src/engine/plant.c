// SPDX-License-Identifier: GPL-3.0-or-later
// An L-system grows a phrase. Each round replaces every bud X by the whole
// rule, so a branch is a copy of the plant one size smaller. Read from left
// to right, every stem is one step in time: F sounds, G is a rest, + and -
// turn the interval, [ and ] open and close a branch.
#include "tools.h"
#include <math.h>
#include <string.h>

static const char *const rule[PLANT_RULES]={
    "F[+X]F[-X]F", "F[+X][-X]X", "F-F[+X]F+X", "FG[+X]F-X", "F[-X]GF[++X]"
};
enum { TEXT_LIMIT=512, KEPT=35 }; // Per cent of the plant left after a cut

static uint32_t draw(const Song *s, int t, int crop, int at) {
    uint32_t x=((uint32_t)s->seed*0x9e3779b9u) ^ ((t+1)*0x85ebca6bu) ^
               ((s->source[t].param[PLANT_SEED]+101*crop+1)*0xc2b2ae35u) ^ (at*0x27d4eb2fu);
    if (!x) x=1;
    random_word(&x);
    random_word(&x);
    return random_word(&x)>>8;
}

void plant_build(const Song *s, int t, int crop, Plant *out) {
    const int *p=s->source[t].param;
    char text[2][TEXT_LIMIT]={"X"};
    int now=0;
    for (int k=0; k<p[PLANT_ORDER]; k++,now^=1) {
        char *to=text[!now], *end=to+TEXT_LIMIT-1;
        for (const char *c=text[now]; *c; c++) {
            const char *part=*c=='X' ? rule[p[PLANT_RULE]] : (char[]){*c,0};
            while (*part && to<end) *to++=*part++;
        }
        *to=0;
    }
    // The motif is what every branch repeats.
    int motif[8]={0}, change=p[PLANT_CHANGE];
    for (int i=1; i<8; i++) motif[i]=(int[]){0,1,2,1,4,2,-1,3}[draw(s,t,crop,i)&7];
    struct { int parent, turn, place, path; } at={EMPTY,0,0,0}, stack[8];
    int depth=0, path[PLANT_STEMS];
    *out=(Plant){0};
    for (const char *c=text[now]; *c && out->count<PLANT_STEMS; c++) switch (*c) {
    case '+': at.turn++; break;
    case '-': at.turn--; break;
    case '[':
        if (depth<8) stack[depth]=at;
        depth++;
        at.place=0;
        break;
    case ']':
        if (--depth<8) at=stack[depth];
        break;
    case 'F': case 'G': {
        int i=out->count++, m=motif[at.place++%8];
        uint32_t luck=draw(s,t,crop,64+i);
        if ((int)(luck%100)<change) m+=luck&1024 ? 1 : -1;
        path[i]=at.path++;
        out->stem[i]=(Stem){at.parent,at.turn,depth,m,0,*c=='G'};
        if (depth>out->deepest) out->deepest=depth;
        at.parent=i;
    }
    }
    // Stems near the ground come first. The rank is the order of growth.
    for (int i=0; i<out->count; i++)
        for (int j=0; j<out->count; j++)
            out->stem[i].rank+=path[j]<path[i] || (path[j]==path[i] && j<i);
}

// Whole bars, or an even part of one for a small plant. What is left after
// the last stem is the breath before the phrase returns.
int plant_lines(const Song *s, int t, int stems) {
    int unit=grid_units[s->source[t].param[PLANT_RATE]], bar=(bar_units(s)+unit-1)/unit, lines=bar;
    while (lines<stems) lines+=bar;
    while (!(lines&1) && lines/2>=stems) lines/=2;
    return lines;
}

static int64_t growth_lines(const Song *s, int t, int bars) {
    return (bars*bar_units(s)+grid_units[s->source[t].param[PLANT_RATE]]-1)/grid_units[s->source[t].param[PLANT_RATE]];
}

int plant_degree(const Song *s, int t, const Stem *a, int bend) {
    const int *p=s->source[t].param;
    int n=scale_size(s), degree=n+a->depth*p[PLANT_LIFT]+a->turn*(p[PLANT_TURN]+bend)+a->motif;
    while (degree<0) degree+=n;
    while (degree>=4*n) degree-=n;
    return degree;
}

void plant_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    grid_seek(e,t,grid_units[e->song.source[t].param[PLANT_RATE]]);
    plant_build(&e->song,t,0,&g->growth.plant);
    g->growth.age=g->growth.stay=0;
    g->scene.plant.now=EMPTY;
}

void plant_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    int unit=grid_units[p[PLANT_RATE]];
    if (reseed || p[PLANT_SEED]!=q[PLANT_SEED]) { generator_reset(e,t); return; }
    // The plant keeps its size when its clock changes.
    double size=g->scene.plant.grown;
    if (grid_moved(e,t,unit) || p[PLANT_GROW]!=q[PLANT_GROW]) {
        if (grid_moved(e,t,unit)) { grid_seek(e,t,unit); g->growth.stay=0; }
        g->growth.age=llround(size*growth_lines(&e->song,t,p[PLANT_GROW]));
    }
    if (p[PLANT_RULE]!=q[PLANT_RULE] || p[PLANT_ORDER]!=q[PLANT_ORDER] || p[PLANT_CHANGE]!=q[PLANT_CHANGE])
        plant_build(&e->song,t,g->scene.plant.crop,&g->growth.plant);
}

static void cut(Engine *e, int t) {
    Generator *g=e->generator+t;
    g->growth.age=g->growth.age*KEPT/100;
    g->growth.stay=0;
    g->scene.plant.cut=1;
}

static void sound(Engine *e, int t, int i) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    const Stem *a=g->growth.plant.stem+i;
    if (e->frame<g->ready[0]) return;
    g->ready[0]=e->frame+RATE/32;
    int note=scale_note(s,plant_degree(s,t,a,lroundf(3*g->scene.plant.bend)));
    note=wrap_note(s,note+(p[PLANT_OCTAVE]-1)*s->tuning.n);
    int level=88-9*a->depth+(i ? 0 : 12);
    generate_note(e,t,make_step(snap_note(s,note),p[PATCH_ID],level,GATE,p[PLANT_HOLD]*TICKS,0),EMPTY);
    g->scene.plant.flash[i]=1;
    g->scene.plant.now=i;
}

void plant_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    for (int k=0; k<4 && e->tempo_clock>=g->grid.due; k++) {
        int64_t full=growth_lines(&e->song,t,p[PLANT_GROW]);
        const Plant *a=&g->growth.plant;
        int slot=g->grid.line%plant_lines(&e->song,t,a->count);
        s->plant.grown=g->growth.age>=full ? 1 : g->growth.age/(float)full;
        // Pruning and sowing wait for the start of the phrase.
        if (!slot && g->growth.age>=full && p[PLANT_THEN]!=GROWN_HOLD &&
            g->growth.stay>=growth_lines(&e->song,t,p[PLANT_STAY])) {
            if (p[PLANT_THEN]==GROWN_PRUNE) cut(e,t);
            else {
                g->growth.age=g->growth.stay=0;
                plant_build(&e->song,t,++s->plant.crop,&g->growth.plant);
            }
        }
        if (slot<a->count && !a->stem[slot].silent && a->stem[slot].rank*full<=g->growth.age*(a->count-1)) sound(e,t,slot);
        if (g->growth.age<full) g->growth.age++;
        else if (g->growth.stay<INT32_MAX) g->growth.stay++;
        s->plant.stage=g->growth.age>=full;
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void plant_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    float x=e->pad[t].x, y=e->pad[t].y;
    bool push=fabsf(y)>.3f && fabsf(y)>=fabsf(x);
    if (pad_flick(e,t,push,!push)) cut(e,t);
    s->plant.bend=x;
    int64_t full=growth_lines(&e->song,t,e->song.source[t].param[PLANT_GROW]);
    s->plant.grown=g->growth.age>=full ? 1 : g->growth.age/(float)full;
    dim_light(&s->plant.cut,3);
    for (int i=0; i<g->growth.plant.count; i++) dim_light(s->plant.flash+i,5);
    float *out=e->input+machine_base(t);
    out[PLANT_GROWN]=s->plant.grown;
    if (s->plant.now!=EMPTY) {
        // How high the sounding stem stands, in degrees over four octaves.
        int i=s->plant.now<g->growth.plant.count ? s->plant.now : 0;
        out[PLANT_REACH]=plant_degree(&e->song,t,g->growth.plant.stem+i,lroundf(3*x))/(4.f*scale_size(&e->song));
    }
}
