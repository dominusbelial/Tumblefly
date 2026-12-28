// SPDX-License-Identifier: GPL-3.0-or-later
// Waves on a beach. Each one climbs, breaks and runs back over the pebbles:
// a rising line, a burst and a few quiet notes. They come in sets that build up
// and fade. One setting, the weather, decides how large, how dense, how even.
#include "tools.h"
#include <math.h>
#include <string.h>

enum { WAITS, CLIMBS, RUNS_BACK };
// Size of a wave and how much it varies, time between waves, how uneven, share
// of that time spent climbing, darkness. Drops and small waves a line. Then the
// sounds: rain, wind, brightness, how much the sea murmurs between the waves.
typedef struct { float size, vary, gap, uneven, climb, dark, drops, ripple, rain, wind, bright, murmur; } Weather;
static const Weather weather[WEATHERS]={
    [SEA_CALM]={.34f,.1f,1.5f,.05f,.42f,.12f,0,0,0,.08f,.5f,.1f},
    [SEA_BREEZE]={.55f,.18f,1,.1f,.45f,0,0,.1f,0,.3f,.7f,.16f},
    [SEA_SWELL]={.92f,.12f,2.1f,.08f,.55f,.08f,0,0,0,.18f,.6f,.14f},
    [SEA_RAIN]={.36f,.12f,1.4f,.08f,.42f,.08f,.34f,0,.6f,.1f,.55f,.12f},
    [SEA_STORM]={.88f,.35f,.62f,.45f,.5f,0,.14f,.2f,.4f,.85f,.95f,.4f},
    [SEA_FOG]={.4f,.12f,2.2f,.1f,.6f,.55f,0,0,0,.06f,.22f,.1f}
};

static double chance(uint32_t *seed) { return (random_word(seed)>>8&0xffff)/65536.; }

int sea_note(const Song *s, int t, int degree) {
    return snap_note(s,wrap_note(s,scale_note(s,degree<0 ? 0 : degree)+s->source[t].param[SEA_OCTAVE]*s->tuning.n));
}

// From one weather to the next, a straight way over the chosen bars.
static float blend(const Engine *e, int t) {
    const int *p=e->song.source[t].param;
    if (!p[SEA_TO]) return 0;
    double x=(e->tempo_clock-e->generator[t].sea.start)/(double)bar_units(&e->song)/p[SEA_OVER];
    return x>1 ? 1 : x;
}

static Weather now(const Engine *e, int t) {
    const int *p=e->song.source[t].param;
    Weather a=weather[p[SEA_WEATHER]];
    float mix=blend(e,t);
    if (!mix) return a;
    const float *to=(const float *)&weather[p[SEA_TO]-1];
    float *v=(float *)&a;
    for (unsigned i=0; i<sizeof a/sizeof *v; i++) v[i]+=mix*(to[i]-v[i]);
    return a;
}

static int64_t beat(const Engine *e) { return meters[e->song.rhythm.meter].unit*(int64_t)STEP_UNITS; }

// The next wave breaks on a beat. It starts early enough to climb there. The
// line passed is the first one it may use.
static void plan(Engine *e, int t, int64_t line) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    int slot=0;
    while (slot<SEA_WAVES && g->sea.wave[slot].stage) slot++;
    if (slot==SEA_WAVES) return;
    Weather w=now(e,t);
    int64_t unit=beat(e);
    double gap=p[SEA_EVERY]*w.gap*unit;
    int set=p[SEA_SET], place=g->sea.number%set;
    // A set swells and fades. The middle wave is the largest.
    double hump=set>1 ? .42+.58*sin(3.14159265*(place+.5)/set) : 1;
    double size=.01*p[SEA_SIZE]*w.size*hump*(1+w.vary*(2*chance(&g->rng)-1));
    if (g->sea.called) { size=1; g->sea.called--; }
    size=size<.05 ? .05 : size>1 ? 1 : size;
    // Large waves take longer to climb.
    int64_t climb=llround(gap*w.climb*(.7+.5*size)), crest=g->sea.next;
    if (crest<line+climb/2) crest=line+climb/2;
    crest=(crest+unit-1)/unit*unit;
    if (climb<unit) climb=unit;
    g->sea.wave[slot].from=crest-climb;
    g->sea.wave[slot].crest=crest;
    g->sea.wave[slot].end=crest+llround(fmax(unit,gap*.55*(.6+.6*size)));
    g->sea.wave[slot].size=size;
    g->sea.wave[slot].number=g->sea.number++;
    g->sea.wave[slot].note=EMPTY;
    g->sea.wave[slot].wash=1+(int)(3*size);
    g->sea.wave[slot].stage=WAITS+1;
    // Between two sets the sea rests for a while.
    double rest=g->sea.number%set ? 1 : 1+.7*(set>1)*w.gap/1.5;
    g->sea.next=crest+llround(gap*rest*(1+w.uneven*(2*chance(&g->rng)-1)));
    if (g->sea.next<crest+unit) g->sea.next=crest+unit;
}

static void seek(Engine *e, int t) {
    Generator *g=e->generator+t;
    grid_seek(e,t,grid_units[e->song.source[t].param[SEA_GRID]]);
    memset(g->sea.wave,0,sizeof g->sea.wave);
    g->sea.next=g->grid.line*g->grid.unit+2*beat(e);
}

void seashore_reset(Engine *e, int t) {
    e->generator[t].sea.number=0;
    e->generator[t].sea.start=e->tempo_clock;
    seek(e,t);
}

void seashore_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed) { generator_reset(e,t); return; }
    // A new goal starts from here, not from the start of the song.
    if (p[SEA_WEATHER]!=q[SEA_WEATHER] || p[SEA_TO]!=q[SEA_TO] || p[SEA_OVER]!=q[SEA_OVER]) g->sea.start=e->tempo_clock;
    if (grid_moved(e,t,grid_units[p[SEA_GRID]])) {
        // Waves keep their place if only the lines change.
        const Rhythm *a=&g->grid.rhythm, *b=&e->song.rhythm;
        bool meter=a->meter!=b->meter || g->grid.feel.speed!=e->song.feel[t].speed;
        if (meter) seek(e,t);
        else grid_seek(e,t,grid_units[p[SEA_GRID]]);
    }
}

typedef struct { int count, note[SEA_AT_ONCE]; } Line;

static void sound(Engine *e, int t, Line *l, int note, double level, int hold, float pan, float dark) {
    const int *p=e->song.source[t].param;
    if (!p[SEA_NOTES] || l->count==SEA_AT_ONCE) return;
    for (int i=0; i<l->count; i++) if (l->note[i]==note) return;
    l->note[l->count++]=note;
    int v=lround(level), side=lroundf(100*pan), shade=lroundf(100*dark);
    generate_note(e,t,make_step(note,p[PATCH_ID],v<1 ? 1 : v>100 ? 100 : v,GATE,hold*TICKS,0),place(side<-100 ? -100 : side>100 ? 100 : side,shade));
}

// The wind carries a wave from one side to the other.
static float travel(const int *p, const Scene *s, int wave) {
    float at=.5f+.5f*s->sea.wave[wave].at;
    return .009f*p[SEA_WIND]*(2*at-1);
}

static float progress(const Generator *g, int i, double units) {
    double a=units-g->sea.wave[i].crest;
    a/=a<0 ? g->sea.wave[i].crest-g->sea.wave[i].from : g->sea.wave[i].end-g->sea.wave[i].crest;
    return a<-1 ? -1 : a>1 ? 1 : a;
}

static void wave_line(Engine *e, int t, int i, int64_t units, Weather w, Line *l) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    double size=g->sea.wave[i].size;
    int top=2+lround((p[SEA_RANGE]-2)*size);
    s->sea.wave[i].at=progress(g,i,units);
    float pan=travel(p,s,i);
    if (units<g->sea.wave[i].from) return;
    if (units<g->sea.wave[i].crest) {
        // The higher, the faster and the louder.
        double u=1+s->sea.wave[i].at;
        int degree=(int)(top*(.35*u+.65*u*u));
        if (degree==g->sea.wave[i].note) return;
        g->sea.wave[i].note=degree;
        sound(e,t,l,sea_note(&e->song,t,degree),(22+50*u)*(.45+.55*size),p[SEA_HOLD],pan,w.dark);
        return;
    }
    if (g->sea.wave[i].stage==CLIMBS) {
        g->sea.wave[i].stage=RUNS_BACK;
        g->sea.wave[i].note=0;
        s->sea.foam=fmaxf(s->sea.foam,.3f+.7f*size);
        if (size>=.999f) s->sea.called=false;
        for (int k=0; k<p[SEA_BURST]; k++)
            sound(e,t,l,sea_note(&e->song,t,top-2*k),(100-9*k)*(.5+.5*size),p[SEA_HOLD]*2>16 ? 16 : p[SEA_HOLD]*2,pan*(1-.4f*k),w.dark);
        return;
    }
    if (units>=g->sea.wave[i].end) { g->sea.wave[i].stage=WAITS; s->sea.wave[i].size=0; return; }
    // A few notes of the water between the stones, lower and lower.
    int parts=g->sea.wave[i].wash+1, part=(int)(s->sea.wave[i].at*parts);
    if (part<=g->sea.wave[i].note || part>=parts) return;
    g->sea.wave[i].note=part;
    int degree=lround(top*(.62-.5*part/parts)+2*chance(&g->rng)-1);
    sound(e,t,l,sea_note(&e->song,t,degree),(34-13.*part/parts)*(.55+.45*size),p[SEA_HOLD],pan,fminf(1,w.dark+.1f));
}

void seashore_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    for (int k=0; k<4 && e->tempo_clock>=g->grid.due; k++) {
        int64_t units=g->grid.line*g->grid.unit;
        // Very fast lines are put together. A wave never loses its crest.
        if (e->frame>=g->ready[0]) {
            Weather w=now(e,t);
            Line l={0};
            int before=g->sea.number;
            if (units+llround(p[SEA_EVERY]*w.gap*beat(e)*w.climb*1.2)>=g->sea.next) plan(e,t,units);
            for (int i=0; i<SEA_WAVES; i++) if (g->sea.wave[i].stage) wave_line(e,t,i,units,w,&l);
            // Rain and ripples on every sixteenth.
            if (!(units%STEP_UNITS)) {
                int range=p[SEA_RANGE];
                for (int i=0; i<2; i++) if (chance(&g->rng)<(i ? .4 : 1)*w.drops) {
                    int note=sea_note(&e->song,t,range/2+(int)((range/2+3)*chance(&g->rng)));
                    double loud=16+26*chance(&g->rng);
                    sound(e,t,&l,note,loud,1,2*chance(&g->rng)-1,w.dark);
                }
                if (chance(&g->rng)<w.ripple) {
                    int note=sea_note(&e->song,t,2+(int)(range*.45*chance(&g->rng)));
                    sound(e,t,&l,note,18+16*chance(&g->rng),1,.009f*p[SEA_WIND],w.dark);
                }
            }
            // The foghorn, about once in two waves.
            float fog=p[SEA_WEATHER]==SEA_FOG ? 1-blend(e,t)*(p[SEA_TO]!=SEA_FOG+1) : p[SEA_TO]==SEA_FOG+1 ? blend(e,t) : 0;
            if (fog>.5f && g->sea.number!=before && g->sea.number%2) {
                int root=snap_note(&e->song,wrap_note(&e->song,sea_note(&e->song,t,0)-(sea_note(&e->song,t,0)>=2*e->song.tuning.n ? e->song.tuning.n : 0)));
                sound(e,t,&l,root,46,16,0,w.dark);
                if (p[SEA_SOUNDS]) foley_horn(e,t,root,1.9f);
                s->sea.horn=true;
                g->ready[1]=e->frame+2*RATE;
            }
            if (l.count) g->ready[0]=e->frame+RATE/32;
        }
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void seashore_call(Engine *e, int t) {
    Generator *g=e->generator+t;
    g->sea.called=1;
    g->sea.next=0;
    g->scene.sea.called=true;
}

void seashore_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    // A push from any side raises one great wave. It comes next.
    bool push=fabsf(e->pad[t].x)>.3f || fabsf(e->pad[t].y)>.3f;
    if (pad_flick(e,t,push,!push)) seashore_call(e,t);
    Weather w=now(e,t);
    double units=e->tempo_clock*(double)track_rate(&e->song,t)/4;
    float beds[BEDS]={0}, height=0, sway=0, most=1e-6f, bright=0;
    for (int i=0; i<SEA_WAVES; i++) {
        if (!g->sea.wave[i].stage) { s->sea.wave[i].size=0; continue; }
        float at=progress(g,i,units), size=g->sea.wave[i].size;
        s->sea.wave[i].at=at;
        s->sea.wave[i].size=size;
        // It swells, breaks at once and runs out in foam and rolling pebbles.
        float body, foam=0, stones=0, up=1+at, left=1-at;
        if (at<0) body=.5f*up*up*up*up;
        else { body=left*left; foam=fminf(1,14*at)*left*sqrtf(left); stones=fminf(1,3*at)*left*2; }
        beds[BED_SURF]+=size*body;
        beds[BED_WASH]+=.75f*size*foam;
        beds[BED_PEBBLES]+=(.35f+.65f*size)*stones;
        height=fmaxf(height,size*(at<0 ? up*up : left));
        float weight=size*(body+foam);
        sway+=weight*travel(p,s,i);
        bright+=weight*(at<0 ? .3f+.5f*up*up : .45f+.55f*left);
        most+=weight;
    }
    dim_light(&s->sea.foam,1.6f);
    s->sea.height+=.08f*(height-s->sea.height);
    if (s->sea.height<1e-4f) s->sea.height=0;
    s->sea.from=p[SEA_WEATHER];
    s->sea.to=p[SEA_TO] ? p[SEA_TO]-1 : p[SEA_WEATHER];
    s->sea.mix=blend(e,t);
    s->sea.rain=w.drops;
    s->sea.set=g->sea.number ? (g->sea.number-1)%p[SEA_SET] : 0;
    s->sea.sets=p[SEA_SET];
    if (e->frame>=g->ready[1]) s->sea.horn=false;
    if (!p[SEA_SOUNDS]) foley_leave(e,t,.2f);
    else {
        beds[BED_SURF]=fminf(1.3f,beds[BED_SURF]+w.murmur);
        beds[BED_WASH]=fminf(1.1f,(beds[BED_WASH]+.25f*w.murmur)*(.35f+.75f*w.bright));
        beds[BED_PEBBLES]=fminf(1,beds[BED_PEBBLES]*(.4f+.6f*w.bright));
        beds[BED_RAIN]=w.rain;
        beds[BED_WIND]=w.wind;
        foley_beds(e,t,p[SEA_DETAIL]==DETAIL_LIGHT,beds);
        foley_surf(e,t,w.bright*(.35f+.65f*bright/most),sway/most);
    }
    float *out=e->input+weather_base(t);
    out[SEA_HEIGHT]=s->sea.height;
    out[SEA_FOAM]=s->sea.foam;
}
