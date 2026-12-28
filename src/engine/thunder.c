// SPDX-License-Identifier: GPL-3.0-or-later
// A thunderstorm with a distance. Charge builds up in the clouds, so a longer
// wait gives a bigger strike. Far away the flash comes first and a low rumble
// later. Near by a bolt runs down and both come together. Rain fills the space
// between, and holds its breath before a big strike.
#include "tools.h"
#include <math.h>
#include <string.h>

enum { STARTS=1, ROLLS };

static double chance(uint32_t *seed) { return (random_word(seed)>>8&0xffff)/65536.; }

static uint32_t stream(const Song *s, int t, int number) {
    uint32_t x=((uint32_t)s->seed*0x9e3779b9u)^((t+1)*0x85ebca6bu)^((s->source[t].param[STORM_SKY]+101u*number+1)*0x27d4eb2fu);
    if (!x) x=1;
    random_word(&x);
    random_word(&x);
    return x;
}

int storm_note(const Song *s, int t, int degree) {
    int octave=s->source[t].param[STORM_OCTAVE], size=scale_size(s);
    while (degree<0) { degree+=size; octave--; }
    return snap_note(s,wrap_note(s,scale_note(s,degree)+octave*s->tuning.n));
}

double storm_km(const Song *s, int t, double bars) {
    const int *p=s->source[t].param;
    if (!p[STORM_OVER]) return p[STORM_FAR];
    double x=bars/p[STORM_OVER];
    return p[STORM_FAR]+(p[STORM_TO]-p[STORM_FAR])*(x>1 ? 1 : x);
}

// A bolt that is close has all its steps. Beyond four kilometres it only
// lights up the clouds.
int storm_steps(const int *p, double km) {
    int steps=lround(p[STORM_STEPS]*(1-km/6));
    return km>4 || steps<4 ? 0 : steps;
}

void storm_bolt(const Song *s, int t, int number, int steps, Bolt *out) {
    bolt_shape((BoltForm){steps,3,45,45,s->source[t].param[STORM_RANGE]},stream(s,t,number),number,out);
}

static double here(const Engine *e, int t) { return storm_km(&e->song,t,(e->tempo_clock-e->generator[t].storm.start)/(double)bar_units(&e->song)); }
static double full_cloud(const Engine *e, int t) {
    const int *p=e->song.source[t].param;
    return p[STORM_BUILD]*meters[e->song.rhythm.meter].unit*(double)STEP_UNITS*(1+.006*p[STORM_UNEVEN]);
}

static int64_t next_goal(const Engine *e, int t, int number) {
    const int *p=e->song.source[t].param;
    uint32_t seed=stream(&e->song,t,number)^0x5bd1e995u;
    if (!seed) seed=1;
    random_word(&seed);
    double beats=p[STORM_BUILD]*(1+.006*p[STORM_UNEVEN]*(2*chance(&seed)-1));
    return llround(beats*meters[e->song.rhythm.meter].unit*STEP_UNITS);
}

void thunder_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    grid_seek(e,t,STEP_UNITS/2);
    g->storm.start=e->tempo_clock;
    g->storm.goal=next_goal(e,t,0);
    g->storm.age=g->storm.goal/2;
    g->storm.at=g->scene.storm.at=EMPTY;
}

void thunder_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed || p[STORM_SKY]!=q[STORM_SKY]) { generator_reset(e,t); return; }
    if (p[STORM_FAR]!=q[STORM_FAR] || p[STORM_TO]!=q[STORM_TO] || p[STORM_OVER]!=q[STORM_OVER]) g->storm.start=e->tempo_clock;
    if (grid_moved(e,t,STEP_UNITS/2)) {
        // Thunder on its way keeps its distance in lines.
        int64_t line=g->grid.line;
        grid_seek(e,t,STEP_UNITS/2);
        for (int i=0; i<STORM_ROLLS; i++) {
            g->storm.roll[i].from+=g->grid.line-line;
            g->storm.roll[i].line+=g->grid.line-line;
        }
    }
    if (p[STORM_BUILD]!=q[STORM_BUILD] || p[STORM_UNEVEN]!=q[STORM_UNEVEN]) g->storm.goal=next_goal(e,t,g->storm.number);
}

typedef struct { int count, note[STORM_AT_ONCE]; } Line;

static void sound(Engine *e, int t, Line *l, int degree, double level, int hold, float pan) {
    const int *p=e->song.source[t].param;
    int note=storm_note(&e->song,t,degree), v=lround(level);
    if (!p[STORM_NOTES] || l->count==STORM_AT_ONCE) return;
    for (int i=0; i<l->count; i++) if (l->note[i]==note) return;
    l->note[l->count++]=note;
    generate_note(e,t,make_step(note,p[PATCH_ID],v<1 ? 1 : v>100 ? 100 : v,GATE,hold*TICKS,0),place(lroundf(100*pan),0));
}

// The flash. Its thunder follows half a beat later for every kilometre.
static void flash(Engine *e, int t, Line *l) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    float force=g->storm.force, km=g->storm.km;
    s->storm.flash=.35f+.65f*force;
    int64_t half=meters[e->song.rhythm.meter].unit*(int64_t)STEP_UNITS/2, lines=llround(km-.4)*half/g->grid.unit;
    // Keep thunder still on its way. If necessary give up the quietest
    // remaining notes of a roll whose clap has already arrived.
    int i=EMPTY;
    for (int j=0; j<STORM_ROLLS; j++) {
        if (!g->storm.roll[j].stage) { i=j; break; }
        if (g->storm.roll[j].stage==ROLLS && (i==EMPTY || g->storm.roll[j].left<g->storm.roll[i].left)) i=j;
    }
    if (i!=EMPTY) {
        g->storm.roll[i].stage=STARTS;
        g->storm.roll[i].from=g->grid.line;
        g->storm.roll[i].line=g->grid.line+(lines>0 ? lines : 0);
        g->storm.roll[i].force=force;
        g->storm.roll[i].km=km;
        g->storm.roll[i].number=g->storm.number;
        g->storm.roll[i].left=lroundf(2+4*force);
    }
    // Only the light arrives: one thin note, high up.
    if (lines>0) sound(e,t,l,p[STORM_RANGE],24+30*force,p[STORM_HOLD],.4f*(2*chance(&g->rng)-1));
}

static void strike(Engine *e, int t) {
    Generator *g=e->generator+t;
    double part=g->storm.age/full_cloud(e,t);
    g->storm.force=part<.12 ? .12 : part>1 ? 1 : part;
    g->storm.km=here(e,t);
    g->storm.steps=storm_steps(e->song.source[t].param,g->storm.km);
    g->storm.at=0;
    if (g->storm.steps) storm_bolt(&e->song,t,g->storm.number,g->storm.steps,&g->storm.bolt);
    g->scene.storm.called=g->storm.calls;
    g->scene.storm.number=g->storm.number;
    g->scene.storm.steps=g->storm.steps;
    g->storm.calls=0;
    memset(g->scene.storm.light,0,sizeof g->scene.storm.light);
}

static void run_down(Engine *e, int t, Line *l) {
    Generator *g=e->generator+t;
    const Bolt *b=&g->storm.bolt;
    for (int i=0; i<b->count; i++) if (b->node[i].line==g->storm.at) {
        g->scene.storm.light[i]=1;
        if (b->node[i].level>0) sound(e,t,l,b->node[i].degree,b->node[i].level*(.4+.6*g->storm.force)*(1-.1*g->storm.km),
                                      e->song.source[t].param[STORM_HOLD],.6f*b->node[i].x);
    }
}

// Thunder is a low chord that falls apart into single low notes.
static void rumble(Engine *e, int t, int i, Line *l) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    float force=g->storm.roll[i].force, km=g->storm.roll[i].km, near=1-km/STORM_FARTHEST;
    int size=scale_size(&e->song);
    if (g->storm.roll[i].stage==STARTS) {
        g->storm.roll[i].stage=ROLLS;
        g->scene.storm.roll=fmaxf(g->scene.storm.roll,.4f+.6f*force);
        double level=(45+55*force)*(.45+.55*near);
        int n=1+lroundf(2.4f*near*force);
        for (int k=0; k<n; k++) sound(e,t,l,2*k-size,level*(1-.12*k),p[STORM_RING],0);
        if (p[STORM_SOUNDS]) {
            // The clap needs the shape of the whole bolt, even behind clouds.
            Bolt b;
            storm_bolt(&e->song,t,g->storm.roll[i].number,BOLT_STEPS_MAX,&b);
            foley_thunder(e,t,force,km,p[STORM_THUNDER],&b);
        }
    } else {
        g->storm.roll[i].left--;
        double level=(18+7*g->storm.roll[i].left)*(.5+.5*force)*(.55+.45*near);
        int degree=(int)(size*.8*chance(&g->rng))-size;   // Drawn before the pan: a call has no order of its own
        sound(e,t,l,degree,level,p[STORM_RING]>4 ? p[STORM_RING]/2 : p[STORM_RING],.3f*(2*chance(&g->rng)-1));
    }
    if (!g->storm.roll[i].left) { g->storm.roll[i].stage=0; return; }
    // One to three sixteenths to the next one, slower far away.
    g->storm.roll[i].line+=2*(1+(int)((1.6+1.4*(1-near))*chance(&g->rng)));
}

void thunder_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int bar=bar_units(&e->song);
    int64_t beat=p[STORM_ON]==NEXT_BEAT ? meters[e->song.rhythm.meter].unit*STEP_UNITS : p[STORM_ON]==NEXT_BAR ? bar : 2*bar;
    for (int k=0; k<4 && e->tempo_clock>=g->grid.due; k++) {
        int unit=g->grid.unit;
        Line l={0};
        bool quiet=e->frame<g->ready[0];
        if (quiet) l.count=STORM_AT_ONCE; // Lines this fast go by without notes
        if (g->storm.at==EMPTY) {
            // The run starts early, so that the flash is on the beat. A strike
            // that is called comes at once, with the charge there is.
            double km=here(e,t);
            int64_t lead=(int64_t)storm_steps(p,km)*unit, lands=g->grid.line*unit+lead;
            if (g->storm.calls || (g->storm.age+lead>=g->storm.goal && lands%beat<unit)) strike(e,t);
        }
        if (g->storm.at!=EMPTY) {
            if (g->storm.at<g->storm.steps) { run_down(e,t,&l); g->storm.at++; }
            else {
                flash(e,t,&l);
                g->storm.at=EMPTY;
                g->storm.age=0;
                g->storm.goal=next_goal(e,t,++g->storm.number);
            }
        }
        for (int i=0; i<STORM_ROLLS; i++)
            if (g->storm.roll[i].stage && g->grid.line>=g->storm.roll[i].line) rumble(e,t,i,&l);
        if (!(g->grid.line&1)) for (int i=0; i<2; i++) if (chance(&g->rng)<(i ? .45 : 1)*s->storm.rain) {
            int range=p[STORM_RANGE];
            int degree=range/2+(int)((range/2+3)*chance(&g->rng));
            double loud=14+(12+18*s->storm.rain)*chance(&g->rng);
            sound(e,t,&l,degree,loud,1,.9f*(2*chance(&g->rng)-1));
        }
        if (l.count && !quiet) g->ready[0]=e->frame+RATE/32;
        g->storm.age+=unit;
        s->storm.at=g->storm.at;
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void thunder_call(Engine *e, int t) {
    e->generator[t].storm.calls=1;
}

void thunder_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    bool push=fabsf(e->pad[t].x)>.3f || fabsf(e->pad[t].y)>.3f;
    if (pad_flick(e,t,push,!push)) thunder_call(e,t);
    double full=full_cloud(e,t), km=here(e,t), near=1-km/STORM_FARTHEST;
    double charge=g->storm.age/full;
    s->storm.charge=g->storm.at!=EMPTY && g->storm.steps ? g->storm.force*(1-g->storm.at/(g->storm.steps+1.f)) : charge>1 ? 1 : charge;
    s->storm.km=km;
    // The rain stops just before a big strike and pours down after it.
    double wait=g->storm.goal-g->storm.age, hold=fmin(meters[e->song.rhythm.meter].unit*4.*STEP_UNITS,.45*g->storm.goal);
    bool hush=(g->storm.at!=EMPTY ? g->storm.force>.55f : wait<hold && (g->storm.goal/full>.55 || charge>.55));
    s->storm.hush=hush && p[STORM_HUSH];
    float want=.01f*p[STORM_RAIN]*(.15f+.85f*near*near);
    want*=hush ? 1-.01f*p[STORM_HUSH] : 1+.4f*s->storm.flash;
    s->storm.rain+=(hush ? .01f : .006f)*(want-s->storm.rain);
    if (s->storm.rain<1e-4f) s->storm.rain=0;
    double at=e->tempo_clock*(double)track_rate(&e->song,t)/4/g->grid.unit;
    for (int i=0; i<STORM_ROLLS; i++) {
        double all=g->storm.roll[i].line-g->storm.roll[i].from, x=all>0 ? (at-g->storm.roll[i].from)/all : 0;
        s->storm.way[i]=g->storm.roll[i].stage!=STARTS || x<=0 ? 0 : x>1 ? 1 : x;
    }
    dim_light(&s->storm.flash,1.8f);
    dim_light(&s->storm.roll,.45f);
    for (int i=0; i<BOLT_NODES; i++) dim_light(s->storm.light+i,2.5f);
    if (!p[STORM_SOUNDS]) foley_leave(e,t,.2f);
    else {
        float beds[BEDS]={0};
        beds[BED_RAIN]=fminf(1,s->storm.rain);
        beds[BED_WIND]=.28f*near*(p[STORM_RAIN] ? 1 : .5f);
        foley_beds(e,t,p[STORM_DETAIL]==DETAIL_LIGHT,beds);
    }
    float *out=e->input+weather_base(t);
    out[STORM_CHARGE]=s->storm.charge<1e-6f ? 0 : s->storm.charge;
    out[STORM_FLASH]=s->storm.flash;
}
