// SPDX-License-Identifier: GPL-3.0-or-later
// Charge builds up in a cloud, then a bolt runs down a jagged path. Every step
// of the run is a note, branches follow a line later and die in the air. The
// ground answers with the return stroke, which lands on the beat.
#include "tools.h"
#include <math.h>
#include <string.h>

static double chance(uint32_t *seed) { return (random_word(seed)>>8&0xffff)/65536.; }

static uint32_t stream(const Song *s, int t, int number) {
    uint32_t x=((uint32_t)s->seed*0x9e3779b9u)^((t+1)*0x85ebca6bu)^((s->source[t].param[BOLT_SKY]+101u*number+1)*0xc2b2ae35u);
    if (!x) x=1;
    random_word(&x);
    random_word(&x);
    return x;
}

int bolt_note(const Song *s, int t, int degree) {
    return snap_note(s,wrap_note(s,scale_note(s,degree)+s->source[t].param[BOLT_OCTAVE]*s->tuning.n));
}

// High in the sky is a high note. A kink to the right lifts it, one to the
// left lowers it.
static int degree_at(BoltForm a, double y, double kink) {
    int d=lround(a.range*(1-y)+.05*a.jag*kink);
    return d<1 ? 1 : d>a.range ? a.range : d;
}

// The path of a bolt with at least four steps. The storm uses it too.
void bolt_shape(BoltForm a, uint32_t seed, int number, Bolt *out) {
    int steps=a.steps;
    double wide=.05+.0013*a.jag, x=.6*(chance(&seed)-.5);
    *out=(Bolt){.count=steps,.steps=steps};
    for (int i=0; i<steps; i++) {
        double kink=2*chance(&seed)-1, y=i/(double)steps;
        if (i) x+=wide*kink;
        x=x<-.8 ? -.8 : x>.8 ? .8 : x;
        out->node[i]=(BoltNode){i-1,i,degree_at(a,y,i ? kink : 0),58+30*i/(steps-1),x,y};
    }
    out->ground=x+wide*(chance(&seed)-.5);
    // Branches start a line after the run has passed and end above the ground,
    // so nothing covers the return stroke.
    for (int k=0; k<a.forks; k++) {
        int from=1+(int)((k+chance(&seed))*(steps-3)/a.forks), length=2+(int)(3*chance(&seed)), parent=from;
        double side=(k+number)&1 ? 1 : -1, y=out->node[from].y;
        x=out->node[from].x;
        for (int j=0; j<length && from+2+j<steps; j++) {
            double kink=side*(.4+.6*chance(&seed));
            x+=(wide+.06)*kink;
            x=x<-1 ? -1 : x>1 ? 1 : x;
            y+=.75/steps;
            int level=a.echo*(out->node[from].level-8*j)/100;
            out->node[out->count]=(BoltNode){parent,from+2+j,degree_at(a,y,kink),level,x,y};
            parent=out->count++;
        }
    }
}

// The same song, sky and number always give the same bolt.
void bolt_build(const Song *s, int t, int number, Bolt *out) {
    const int *p=s->source[t].param;
    bolt_shape((BoltForm){p[BOLT_STEPS],p[BOLT_FORKS],p[BOLT_ECHO],p[BOLT_JAG],p[BOLT_RANGE]},stream(s,t,number),number,out);
}

// Time from one return stroke to the next. Uneven weather makes it wander.
static int64_t next_goal(const Song *s, int t, int number) {
    const int *p=s->source[t].param;
    uint32_t seed=stream(s,t,number)^0x5bd1e995u;
    if (!seed) seed=1;
    random_word(&seed);
    int64_t beat=meters[s->rhythm.meter].unit*(int64_t)STEP_UNITS;
    return llround(p[BOLT_BUILD]*beat*(1+.0075*p[BOLT_UNEVEN]*(2*chance(&seed)-1)));
}

void lightning_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    grid_seek(e,t,grid_units[e->song.source[t].param[BOLT_RATE]]);
    g->bolt.goal=next_goal(&e->song,t,0);
    g->bolt.age=g->bolt.goal; // The first cloud is already full
    g->bolt.at=g->scene.bolt.at=EMPTY;
}

void lightning_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed || p[BOLT_SKY]!=q[BOLT_SKY]) { generator_reset(e,t); return; }
    int unit=grid_units[p[BOLT_RATE]];
    if (grid_moved(e,t,unit)) grid_seek(e,t,unit);
    if (p[BOLT_BUILD]!=q[BOLT_BUILD] || p[BOLT_UNEVEN]!=q[BOLT_UNEVEN]) g->bolt.goal=next_goal(&e->song,t,g->bolt.number);
    // A bolt on its way keeps its shape.
}

static void strike(Engine *e, int t, float force) {
    Generator *g=e->generator+t;
    bolt_build(&e->song,t,g->bolt.number,&g->bolt.bolt);
    g->bolt.at=0;
    g->bolt.force=force;
    g->scene.bolt.called=g->bolt.called;
    g->bolt.called=false;
    g->scene.bolt.number=g->bolt.number;
    memset(g->scene.bolt.light,0,sizeof g->scene.bolt.light);
}

static void sound(Engine *e, int t, int degree, double level, int hold) {
    int v=lround(level*(.5+.5*e->generator[t].bolt.force));
    generate_note(e,t,make_step(bolt_note(&e->song,t,degree),e->song.source[t].param[PATCH_ID],v<1 ? 1 : v>100 ? 100 : v,
                                GATE,hold*TICKS,0),EMPTY);
}

// At most three notes a line: the run first, then the branches in order.
static void run_down(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Bolt *b=&g->bolt.bolt;
    int count=0, played[BOLT_AT_ONCE];
    bool quiet=e->frame<g->ready[0];
    for (int i=0; i<b->count; i++) {
        if (b->node[i].line!=g->bolt.at) continue;
        g->scene.bolt.light[i]=1;
        if (quiet || count==BOLT_AT_ONCE || b->node[i].level<=0) continue;
        int note=bolt_note(&e->song,t,b->node[i].degree);
        bool twice=false;
        for (int j=0; j<count; j++) twice|=played[j]==note;
        if (twice) continue;
        played[count++]=note;
        sound(e,t,b->node[i].degree,b->node[i].level,e->song.source[t].param[BOLT_HOLD]);
    }
    if (count) g->ready[0]=e->frame+RATE/32;
}

// The stroke from the ground, and its softer repeats every two lines.
static void answer(Engine *e, int t, int again) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    static const int chord[]={0,2,4};
    g->scene.bolt.flash=1-.2f*again;
    if (p[BOLT_RETURN]==RETURN_OFF || e->frame<g->ready[1]) return;
    g->ready[1]=e->frame+RATE/16;
    int n=p[BOLT_RETURN]==RETURN_CHORD ? 3 : p[BOLT_RETURN];
    for (int i=0; i<n; i++) {
        int degree=p[BOLT_RETURN]==RETURN_CHORD ? chord[i] : i*scale_size(&e->song);
        sound(e,t,degree,(i ? 86 : 100)*(1-.17*again),p[BOLT_RING]);
    }
}

void lightning_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    int bar=bar_units(&e->song);
    int64_t beat=p[BOLT_ON]==NEXT_BEAT ? meters[e->song.rhythm.meter].unit*STEP_UNITS : p[BOLT_ON]==NEXT_BAR ? bar : 2*bar;
    for (int k=0; k<4 && e->tempo_clock>=g->grid.due; k++) {
        int unit=g->grid.unit;
        if (g->bolt.at==EMPTY) {
            // Leave so early that the return stroke is on the beat. A bolt
            // called with the stick leaves at once, weak if the cloud is empty.
            int64_t lead=(int64_t)p[BOLT_STEPS]*unit, lands=g->grid.line*unit+lead;
            if (g->bolt.called) strike(e,t,g->bolt.age>=g->bolt.goal ? 1 : g->bolt.age/(float)g->bolt.goal);
            else if (g->bolt.age+lead>=g->bolt.goal && lands%beat<unit) strike(e,t,1);
        }
        if (g->bolt.at!=EMPTY) {
            int past=g->bolt.at-g->bolt.bolt.steps;
            if (past<0) run_down(e,t);
            else {
                if (!past) {
                    g->bolt.age=0;
                    g->bolt.goal=next_goal(&e->song,t,++g->bolt.number);
                }
                if (!(past&1) && past/2<=p[BOLT_AGAIN]) answer(e,t,past/2);
            }
            g->bolt.at=past>=2*p[BOLT_AGAIN] ? EMPTY : g->bolt.at+1;
        }
        g->bolt.age+=unit;
        if (g->bolt.age>g->bolt.goal) g->bolt.age=g->bolt.goal;
        g->scene.bolt.at=g->bolt.at;
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void lightning_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    bool push=fabsf(e->pad[t].x)>.3f || fabsf(e->pad[t].y)>.3f;
    if (pad_flick(e,t,push,!push)) g->bolt.called=true;
    // The run empties the cloud.
    if (g->bolt.at!=EMPTY) s->bolt.charge=fmaxf(0,1-(g->bolt.at+1)/(float)g->bolt.bolt.steps)*g->bolt.force;
    else s->bolt.charge=g->bolt.age>=g->bolt.goal ? 1 : g->bolt.age/(float)g->bolt.goal;
    dim_light(&s->bolt.flash,3);
    for (int i=0; i<BOLT_NODES; i++) dim_light(s->bolt.light+i,2.5f);
    float *out=e->input+nature_base(t);
    out[BOLT_CHARGE]=s->bolt.charge;
    out[BOLT_FLASH]=s->bolt.flash;
}
