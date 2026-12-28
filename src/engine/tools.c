// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>
#include <string.h>

#define TAU 6.283185307179586

static void play(Engine *e, int t, int note, int velocity) {
    int patch=e->song.source[t].param[PATCH_ID];
    generate_note(e,t,make_step(note,patch,velocity,GATE,TICKS,0),EMPTY);
}

// Compute every crossing from the origin, rounding up only once. Swing
// delays odd crossings without moving the next even one.
static uint64_t crossing(const Planet *a, int swing) {
    uint64_t n=100*a->pulse+((a->pulse&1) ? swing : 0);
    return (n*a->period+100*a->divisor-1)/(100*a->divisor);
}

static uint64_t pickup_time(const Song *s, int t, const Planet *a) {
    const int *p=s->source[t].param;
    uint64_t due=crossing(a,p[SWING]);
    if (p[RATIO_SET]==GOLDEN) return (due*4+track_rate(s,t)-1)/track_rate(s,t);
    return track_deadline(s,t,due);
}

static void orbit_init(Engine *e, int t) {
    const int *p=e->song.source[t].param;
    int set=p[RATIO_SET];
    bool free_rate=set==GOLDEN;
    uint64_t now=free_rate ? e->frame : e->tempo_clock;
    // Reactivation happens inside tick(). Include a pickup on that tick
    // even if its ideal instant fell between two samples.
    if (!free_rate && (e->pending&(1<<t))) now-=e->clock;
    for (int i=0; i<p[N_PLANETS]; i++) {
        Planet *a=&e->generator[t].planet[i];
        static const int numerator[]={1,3,2,5,1,3,1,1}, denominator[]={1,4,3,8,2,8,3,4};
        static const int base[]={3,2,4};
        if (free_rate) {
            a->period=llround(2*RATE/(1+0.61803398875*i));
            a->divisor=1;
        } else if (set==FRACTIONS) {
            a->period=bar_units(&e->song)*numerator[i];
            a->divisor=denominator[i];
        } else {
            a->period=bar_units(&e->song);
            a->divisor=base[set]+i;
        }
        a->interval=0;
        a->divisor*=p[PICKUPS];
        // Seek to the current pair on live edits instead of replaying old hits.
        uint64_t local=now*track_rate(&e->song,t)/4;
        if (!free_rate && track_swing(&e->song,t))
            local=local>2*STEP_UNITS ? local-2*STEP_UNITS : 0;
        a->pulse=(local*a->divisor/a->period) & ~UINT64_C(1);
        while ((a->next=pickup_time(&e->song,t,a))<now) a->pulse++;
    }
    e->next_orbit=0;
}

// The hot path only compares two deadlines, even for eight Orreries.
void orrery_hits(Engine *e) {
    e->next_orbit=e->next_free=UINT64_MAX;
    for (int t=0; t<TRACKS; t++) {
        Generator *g=&e->generator[t];
        if (g->scene.type==PENDULUMS) wave_hits(e,t);
        if (g->scene.type==BATTLE) battle_hits(e,t);
        else if (g->scene.type==GEARS) gears_hits(e,t);
        else if (g->scene.type==PINBALL) pinball_hits(e,t);
        else if (g->scene.type==PLANT) plant_hits(e,t);
        else if (g->scene.type==MARBLES) marbles_hits(e,t);
        else if (g->scene.type==BILLIARDS) billiards_hits(e,t);
        else if (g->scene.type==DRUM_SKIN) skin_hits(e,t);
        else if (g->scene.type==LIGHTNING) lightning_hits(e,t);
        else if (g->scene.type==TIDES) tides_hits(e,t);
        else if (g->scene.type==SLIME) slime_hits(e,t);
        else if (g->scene.type==BAMBOO) bamboo_hits(e,t);
        else if (g->scene.type==SEASHORE) seashore_hits(e,t);
        else if (g->scene.type==DNA) dna_hits(e,t);
        else if (g->scene.type==THUNDERSTORM) thunder_hits(e,t);
        if (g->scene.type!=ORRERY) continue;
        const int *p=e->song.source[t].param;
        bool free_rate=p[RATIO_SET]==GOLDEN;
        uint64_t now=free_rate ? e->frame : e->tempo_clock;
        uint64_t *deadline=free_rate ? &e->next_free : &e->next_orbit;
        for (int i=0; i<p[N_PLANETS]; i++) {
            Planet *a=&g->planet[i];
            if (now>=a->next) {
                int pickup=a->pulse%p[PICKUPS];
                play(e,t,scale_note(&e->song,i*p[NOTE_SPREAD]),92-i*5-(pickup ? 10 : 0));
                g->scene.flash[pickup]=1;
                // Scale the next inter-pickup interval, retaining phase
                // on release. Never rescan old crossings after a slowdown.
                TrackPad *pad=&e->pad[t];
                if (a->interval || pad->x || pad->y) {
                    uint64_t prev=pickup_time(&e->song,t,a);
                    a->pulse++;
                    double scale=1-0.4*pad->x-0.2*pad->y;
                    a->interval=llround((pickup_time(&e->song,t,a)-prev)*scale);
                    a->next+=a->interval;
                } else {
                    a->pulse++;
                    a->next=pickup_time(&e->song,t,a);
                }
            }
            if (a->next<*deadline) *deadline=a->next;
        }
    }
}

static void orrery(Engine *e, int t, float *out) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    uint64_t now=p[RATIO_SET]==GOLDEN ? e->frame : e->tempo_clock;
    double x=0,y=0;
    for (int i=0; i<p[N_PLANETS]; i++) {
        Planet *a=&g->planet[i];
        double span=(double)a->period/a->divisor*(1+(a->pulse&1 ? 1 : -1)*p[SWING]*0.01);
        if (a->interval) span=a->interval;
        else if (e->song.feel[t].speed || (p[RATIO_SET]!=GOLDEN && track_swing(&e->song,t))) {
            if (a->pulse) {
                Planet prev=*a;
                prev.pulse--;
                span=a->next-pickup_time(&e->song,t,&prev);
            }
        }
        double phase=(a->pulse%p[PICKUPS]-(a->next-now)/span)/p[PICKUPS];
        g->scene.phase[i]=phase;
        y+=out[2*i]=sin(TAU*phase);
        x+=out[2*i+1]=cos(TAU*phase);
    }
    out[ALIGNMENT]=fmin(1,sqrt(x*x+y*y)/p[N_PLANETS]);
    for (int i=0; i<4; i++) g->scene.flash[i]=fmax(0,g->scene.flash[i]-6.0*CONTROL/RATE);
}

static uint32_t stream(const Song *song, int t, unsigned roll) {
    uint32_t seed=(0x9e3779b9u*(t+1))^song->seed^(roll*0x85ebca6bu);
    if (!seed) seed=1;
    random_word(&seed);
    return seed;
}

static void scatter(Engine *e, int t) {
    Generator *g=&e->generator[t];
    uint32_t seed=stream(&e->song,t,e->song.source[t].param[SCATTER]);
    uint32_t frequency=stream(&e->song,t,65536);
    for (int i=0; i<FLIES; i++) {
        g->phase[i]=random_word(&seed)/4294967296.0;
        g->detune[i]=random_word(&frequency)/4294967296.0-0.5;
        g->scene.glow[i]=0;
    }
    g->flashes=0;
    g->last_clock=e->tempo_clock;
}

static void flash(Engine *e, int t) {
    Generator *g=&e->generator[t];
    int n=e->song.source[t].param[N_FLIES];
    for (int i=0; i<n; i++) if (g->flashes&(1u<<i)) {
        g->scene.glow[i]=1;
        play(e,t,scale_note(&e->song,5+(i*7)%12),48+5*(i%6));
    }
    g->flashes=0;
}

// Mean-field Kuramoto in cycles per bar. All flies see the same previous
// complex mean. A small positive floor prevents reverse crossings.
static void fireflies(Engine *e, int t, float *out) {
    const int *p=e->song.source[t].param;
    Generator *g=&e->generator[t];
    int n=p[N_FLIES];
    double dt=(e->tempo_clock-g->last_clock)/(double)bar_units(&e->song)*(track_rate(&e->song,t)*0.25);
    g->last_clock=e->tempo_clock;
    double x=0,y=0,c[FLIES],s[FLIES];
    for (int i=0; i<n; i++) {
        double a=g->phase[i]*SINE_SIZE;
        int j=(int)a;
        double f=a-j;
        const double *table=e->sine;
        y+=s[i]=table[j]*(1-f)+table[(j+1)%SINE_SIZE]*f;
        j=(j+SINE_SIZE/4)%SINE_SIZE;
        x+=c[i]=table[j]*(1-f)+table[(j+1)%SINE_SIZE]*f;
    }
    x/=n; y/=n;
    out[ORDER_PARAM]=g->scene.order=sqrt(x*x+y*y);
    double mean=atan2(y,x)/TAU;
    out[MEAN_PHASE]=mean<0 ? mean+1 : mean;
    for (int i=0; i<n; i++) {
        double speed=1+0.01*p[FREQ_SPREAD]*g->detune[i]+0.02*p[COUPLING]*(y*c[i]-x*s[i]);
        if (e->pad[t].x || e->pad[t].y)
            speed+=1.5*e->pad[t].x*(y*c[i]-x*s[i])+0.45*e->pad[t].y;
        g->phase[i]+=dt*(speed<0.05 ? 0.05 : speed);
        g->scene.glow[i]*=0.988f;
        if (g->scene.glow[i]<0.005f) g->scene.glow[i]=0;
        if (g->phase[i]>=1) {
            g->phase[i]-=1;
            g->flashes|=1u<<i;
        }
    }
    if (!p[FLASH_GRID] && g->flashes) flash(e,t);
}

static int count(uint8_t bits) {
    int n=0;
    while (bits) { bits&=bits-1; n++; }
    return n;
}

void life_seed(const Song *song, int t, unsigned round, uint8_t cells[STEPS]) {
    const Source *src=&song->source[t];
    const int *p=src->param;
    if (!round && p[DRAWN]) {
        if (cells!=src->cells) memcpy(cells,src->cells,STEPS);
        return;
    }
    memset(cells,0,STEPS);
    if (p[PATTERN]==GLIDER) {
        cells[6]=4; cells[7]=20; cells[8]=12;
    } else if (p[PATTERN]==R_PENT) {
        cells[6]=8; cells[7]=28; cells[8]=16;
    } else {
        uint32_t seed=stream(song,t,p[ROLL]+round);
        bool mirror=p[PATTERN]==MIRROR;
        for (int i=0; i<(mirror ? STEPS/2 : STEPS); i++) {
            for (int j=0; j<LIFE_ROWS; j++)
                if ((int)(random_word(&seed)%100)<p[FILL]) cells[i]|=1<<j;
            if (mirror) cells[STEPS-1-i]=cells[i];
        }
    }
}

int life_evolve(uint8_t cells[STEPS], int rule) {
    uint8_t next[STEPS]={0};
    int births=0;
    for (int i=0; i<STEPS; i++) {
        int left=(i+STEPS-1)%STEPS, right=(i+1)%STEPS;
        for (int j=0; j<LIFE_ROWS; j++) {
            int bit=1<<j, adjacent=(1<<((j+1)%LIFE_ROWS))|(1<<((j+LIFE_ROWS-1)%LIFE_ROWS));
            int n=count(cells[left]&(adjacent|bit))+count(cells[right]&(adjacent|bit))+count(cells[i]&adjacent);
            bool live=cells[i]&bit;
            bool born=rule==SEEDS ? n==2 : n==3 || (rule==HIGHLIFE && n==6);
            if (live ? rule!=SEEDS && (n==2 || n==3) : born) {
                next[i]|=bit;
                if (!live) births++;
            }
        }
    }
    memcpy(cells,next,STEPS);
    return births;
}

static void census(Scene *s) {
    s->population=0;
    for (int i=0; i<STEPS; i++) s->population+=count(s->cells[i]);
}

static void life_step(Engine *e, int t) {
    Generator *g=&e->generator[t];
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int period=p[GENERATION] ? bar_steps(&e->song)<<(p[GENERATION]-1) : 1;
    if (g->steps && !(g->steps%period)) {
        int before=s->population;
        s->births=life_evolve(s->cells,p[RULE]);
        census(s);
        // No births and no loss implies an exact fixed point. Preserve
        // an intentionally cleared canvas until the first cell is drawn.
        bool frozen=!s->births && before==s->population;
        if (p[AUTO_SEED] && (before || !p[DRAWN] || g->generation) && (!s->population || frozen)) {
            life_seed(&e->song,t,++g->generation,s->cells);
            census(s);
        }
    }
    if (e->pad[t].x || e->pad[t].y) {
        int x=lroundf((1+e->pad[t].x)*7.5f), y=lroundf((1+e->pad[t].y)*3.5f);
        s->cells[x]|=(1<<y)|(1<<((y+1)%LIFE_ROWS));
        s->cells[(x+1)%STEPS]|=1<<y;
        census(s);
    }
    g->steps++;
    s->column=local_step(e,t)%STEPS;
    s->sounding=0;
    // Paint or erase a contiguous band in the column being played.
    const TrackPad *pad=e->pad+t;
    int width=lroundf(LIFE_ROWS*pad->ry);
    if (width) {
        int row=lroundf((1+pad->rx)*3.5f);
        for (int i=0; i<(width<0 ? -width : width); i++) {
            unsigned bit=1u<<((row+i)%LIFE_ROWS);
            if (width>0) s->cells[s->column]|=bit;
            else s->cells[s->column]&=~bit;
        }
        census(s);
    }
    int remaining=p[NOTE_CAP];
    for (int j=0; j<LIFE_ROWS && remaining; j++) if (s->cells[s->column]&(1<<j)) {
        play(e,t,life_note(&e->song,j),88-j*4);
        s->sounding|=1<<j;
        remaining--;
    }
    s->glow[0]=1;
}

void tools_step(Engine *e, int t) {
    const int *p=e->song.source[t].param;
    if (p[SOURCE_TYPE]==LIFE) life_step(e,t);
    else if (e->generator[t].flashes && (p[FLASH_GRID]!=2 || !(local_step(e,t)&1))) flash(e,t);
}

void tools_control(Engine *e, int t) {
    Scene *s=&e->generator[t].scene;
    float *out=e->input+signal_base(t);
    if (s->type==ORRERY) orrery(e,t,out);
    else if (s->type==FIREFLIES) fireflies(e,t,out);
    else {
        out[POPULATION]=s->population/(float)(STEPS*LIFE_ROWS);
        out[BIRTHS]=s->births/(float)(STEPS*LIFE_ROWS);
        out[COLUMN_DENSITY]=count(s->cells[s->column])/(float)LIFE_ROWS;
        if (s->glow[0]>0) s->glow[0]-=10.f*CONTROL/RATE;
    }
}

void tools_reset(Engine *e, int t) {
    Generator *g=&e->generator[t];
    Scene *s=&g->scene;
    if (s->type==LOOP) {
        // A pending track is reset just inside tick(), after residual carry.
        uint64_t at=e->tempo_clock;
        if (e->pending&(1<<t)) at-=e->clock;
        else if (e->clock>=TICK_UNITS) at-=e->clock-TICK_UNITS;
        e->player[t]=(LoopPlayer){.start=at};
    } else if (s->type>=BOUNCING_BALL) model_reset(e,t);
    else if (s->type>=PENDULUMS) motion_reset(e,t);
    else if (s->type==ORRERY) orbit_init(e,t);
    else if (s->type==FIREFLIES) scatter(e,t);
    else if (s->type==LIFE) {
        s->roll=e->song.source[t].param[ROLL];
        g->steps=g->generation=s->births=s->sounding=0;
        life_seed(&e->song,t,0,s->cells);
        census(s);
    }
}

void generator_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=&e->generator[t];
    const Source *src=&e->song.source[t];
    const int *p=src->param, *q=old->param;
    int type=p[SOURCE_TYPE];
    if (g->scene.type!=type) { generator_reset(e,t); return; }
    if (type==LOOP) return;
    if (p[TIMING]!=q[TIMING] || p[FLASH_GRID]!=q[FLASH_GRID] ||
             p[RAIN_GRID]!=q[RAIN_GRID] || p[FLOCK_GRID]!=q[FLOCK_GRID] ||
             p[RATIO_SET]!=q[RATIO_SET]) clock_reset(e,t);
    if (type>=BOUNCING_BALL) model_edit(e,t,old,reseed);
    else if (type>=PENDULUMS) motion_edit(e,t,old,reseed);
    else if (type==ORRERY) {
        if (p[N_PLANETS]!=q[N_PLANETS] || p[RATIO_SET]!=q[RATIO_SET] ||
            p[PICKUPS]!=q[PICKUPS] || p[SWING]!=q[SWING]) orbit_init(e,t);
    } else if (type==FIREFLIES) {
        if (reseed || p[SCATTER]!=q[SCATTER] || p[N_FLIES]!=q[N_FLIES]) scatter(e,t);
    } else if (type==LIFE) {
        if (reseed || p[ROLL]!=q[ROLL] || p[DRAWN]!=q[DRAWN] || p[PATTERN]!=q[PATTERN] ||
            p[FILL]!=q[FILL] || memcmp(src->cells,old->cells,STEPS)) tools_reset(e,t);
    } else if (reseed) {
        g->rng=(0x9e3779b9u*(t+1))^e->song.seed;
        g->scene.count=g->pending=0;
    }
}
