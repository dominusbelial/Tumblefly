// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>
#include <string.h>

#define TAU 6.283185307179586
enum { FLOCK_HZ=50 };
static const double dt=(double)CONTROL/RATE;

static float unit(float x) { return x<0 ? 0 : x>1 ? 1 : x; }

static double uniform(Generator *g) {
    return (random_word(&g->rng)+0.5)/4294967296.;
}

static void strike(Engine *e, int t, int degree, int level, int stream) {
    int patch=e->song.source[t].param[PATCH_ID];
    generate_note(e,t,make_step(scale_note(&e->song,degree),patch,level,GATE,TICKS,0),stream);
}

// Frequencies differ by exactly one revolution per cycle. Count quarter
// turns so that odd deadlines are extrema and even ones cross the bottom.
static void wave_init(Engine *e, int t) {
    const int *p=e->song.source[t].param;
    uint64_t now=e->tempo_clock;
    if (e->pending&(1<<t)) now-=e->clock;
    int bars=8<<p[CYCLE];
    for (int i=0; i<p[N_BOBS]; i++) {
        Planet *a=&e->generator[t].planet[i];
        a->period=bars*bar_units(&e->song);
        a->divisor=4*(bars+i);
        uint64_t local=now*track_rate(&e->song,t)/4;
        if (track_swing(&e->song,t)) local=local>2*STEP_UNITS ? local-2*STEP_UNITS : 0;
        a->pulse=(local*a->divisor/a->period & ~UINT64_C(1))+p[EXTREMES];
        while ((a->next=track_deadline(&e->song,t,(a->period*a->pulse+a->divisor-1)/a->divisor))<now) a->pulse+=2;
    }
    e->next_orbit=0;
}

static double amplitude(const int *p, double cycle, const TrackPad *pad) {
    double amp=p[AMPLITUDE]*0.01*(1-0.009*p[WAVE_DAMP]*cycle);
    if (pad->x || pad->y) amp=unit(amp+0.4*pad->x+0.6*pad->y);
    return amp;
}

void wave_hits(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    for (int i=0; i<p[N_BOBS]; i++) {
        Planet *a=&g->planet[i];
        if (e->tempo_clock>=a->next) {
            double cycle=(a->pulse%a->divisor)/(double)a->divisor;
            const TrackPad *pad=e->pad+t;
            int spread=p[INTERVAL]+lroundf(3*pad->rx);
            int degree=i*(spread<0 ? 0 : spread);
            if (i<p[N_BOBS]-lroundf(fabsf(pad->ry)*(p[N_BOBS]-1))) {
                strike(e,t,degree,20+80*amplitude(p,cycle,pad),EMPTY);
                g->scene.glow[i]=1;
            }
            a->pulse+=2;
            a->next=track_deadline(&e->song,t,(a->period*a->pulse+a->divisor-1)/a->divisor);
        }
        if (a->next<e->next_orbit) e->next_orbit=a->next;
    }
}

static void pendulums(Engine *e, int t, float *out) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    int n=p[N_BOBS], bars=8<<p[CYCLE];
    uint64_t period=bars*bar_units(&e->song), clock=e->tempo_clock*track_rate(&e->song,t)/4%period;
    double amp=amplitude(p,(double)clock/period,&e->pad[t]), x=0,y=0;
    for (int i=0; i<n; i++) {
        double angle=TAU*((clock*(bars+i))%period)/period;
        double s=sin(angle);
        x+=cos(angle); y+=s;
        g->scene.swing[i]=amp*s;
    }
    out[IN_PHASE]=g->scene.order=unit(sqrt(x*x+y*y)/n);
    out[MEAN_ANGLE]=amp*y/n;
}

// Absolute angles from downward vertical. First length and mass are one.
// Solve the coupled 2x2 mass matrix before each RK stage.
enum { GRAVITY_ACCEL=18 };
static DoubleBob derivative(DoubleBob z, double l, double m, double drag) {
    double s=sin(z.a-z.b), c=cos(z.a-z.b);
    double f=-(1+m)*GRAVITY_ACCEL*sin(z.a)-m*l*z.v*z.v*s;
    double h=z.u*z.u*s-GRAVITY_ACCEL*sin(z.b);
    double a=(f-m*c*h)/(1+m*s*s);
    return (DoubleBob){z.u,z.v,a-drag*z.u,(h-c*a)/l-drag*z.v};
}

static DoubleBob advance(DoubleBob z, DoubleBob d, double step) {
    return (DoubleBob){z.a+step*d.a,z.b+step*d.b,z.u+step*d.u,z.v+step*d.v};
}

double bob_energy(DoubleBob z, const int *p) {
    double l=p[ARM_RATIO]*0.01, m=p[MASS_RATIO]*0.01;
    return ((1+m)*z.u*z.u+m*l*l*z.v*z.v)/2+m*l*z.u*z.v*cos(z.a-z.b)
        +GRAVITY_ACCEL*((1+m)*(1-cos(z.a))+m*l*(1-cos(z.b)));
}

static void pair_init(Generator *g, const int *p) {
    Scene *s=&g->scene;
    double a=p[START_ANGLE]*TAU/360;
    s->pair[0]=(DoubleBob){a,0.75*a,0,0};
    s->pair[1]=s->pair[0];
    s->pair[1].b+=1e-5;
    s->twin=p[SECOND_PAIR];
}

static void double_pendulum(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    double l=p[ARM_RATIO]*0.01,m=p[MASS_RATIO]*0.01,d=p[FRICTION]*0.004;
    if (e->pad[t].rx) d=fmax(0,d+.8*e->pad[t].rx);
    for (int i=0; i<=g->scene.twin; i++) {
        DoubleBob z=g->scene.pair[i];
        if ((e->pad[t].x || e->pad[t].y) && bob_energy(z,p)<250) {
            z.u+=dt*12*e->pad[t].x;
            z.v+=dt*16*e->pad[t].y;
        }
        int before=floor(z.b*12/TAU);
        DoubleBob a=derivative(z,l,m,d);
        DoubleBob b=derivative(advance(z,a,dt/2),l,m,d);
        DoubleBob c=derivative(advance(z,b,dt/2),l,m,d);
        DoubleBob f=derivative(advance(z,c,dt),l,m,d);
        z=advance(advance(advance(advance(z,a,dt/6),b,dt/3),c,dt/3),f,dt/6);
        int after=floor(z.b*12/TAU);
        if (before!=after && e->frame>=g->ready[i]) {
            int degree=((before>after ? before : after)+6)%12;
            strike(e,t,degree,steer_level(20+80*unit(fabs(z.v)/13),e->pad[t].ry),i);
            g->scene.glow[i]=1;
            g->ready[i]=e->frame+(RATE+p[NOTE_RATE]-1)/p[NOTE_RATE];
        }
        if (fabs(z.a)>TAU/2) z.a-=copysign(TAU,z.a);
        if (fabs(z.b)>TAU/2) z.b-=copysign(TAU,z.b);
        g->scene.pair[i]=z;
    }
}

static void pair_signals(Generator *g, const int *p, float *out) {
    double l=p[ARM_RATIO]*0.01, m=p[MASS_RATIO]*0.01;
    DoubleBob z=g->scene.pair[0];
    out[INNER_SIN]=sin(z.a); out[OUTER_SIN]=sin(z.b);
    out[INNER_SPEED]=tanh(z.u/9); out[OUTER_SPEED]=tanh(z.v/12);
    out[ENERGY]=unit(bob_energy(z,p)/(2*GRAVITY_ACCEL*(1+m+m*l)));
}

// The pond is two units wide by one high. A bit per stone prevents
// repeated strikes while the same wave continues across the pond.
static void splash(Generator *g, const TrackPad *pad) {
    Scene *s=&g->scene;
    while (g->pending>0 && s->count<DROPS) {
        g->reached[s->count]=0;
        double x=2*uniform(g);
        double y=uniform(g);
        if (pad->x || pad->y) {
            x=2*unit(0.5*x+0.45*pad->x);
            y=unit(y-0.45*pad->y);
        }
        s->wave[s->count++]=(Ripple){x,y,0};
        g->pending--;
        g->arrivals++;
        g->rate+=1.f/6;
    }
    g->pending=0;
}

static void ripples(Engine *e, int t) {
    Generator *g=&e->generator[t];
    Scene *s=&g->scene;
    const Source *src=&e->song.source[t];
    const int *p=src->param;
    double dr=(e->frame-g->last_clock)*(0.01/RATE)*p[RIPPLE_SPEED]*(track_rate(&e->song,t)*0.25);
    if (e->pad[t].rx) dr*=1+.8*e->pad[t].rx;
    g->last_clock=e->frame;
    float energy=0;
    for (int i=0; i<s->count;) {
        Ripple *w=&s->wave[i];
        double prev=w->r;
        w->r+=dr;
        double r2=w->r*w->r;
        for (int j=0; j<p[N_STONES]; j++) {
            if (g->reached[i]&(1<<j)) continue;
            int cell=src->stone[j];
            float x=(cell%STEPS+0.5f)/8-w->x, y=(cell/STEPS+0.5f)/8-w->y;
            float d2=x*x+y*y;
            if (d2>r2) continue;
            g->reached[i]|=1<<j;
            if (prev*prev>d2) continue;
            strike(e,t,5+j,96/(1+(0.25+0.03*p[WATER_DAMP])*sqrtf(d2)),EMPTY);
            s->glow[j]=1;
        }
        float x=1+fabsf(w->x-1),y=0.5f+fabsf(w->y-0.5f);
        if (r2>x*x+y*y) {
            *w=s->wave[--s->count];
            g->reached[i]=g->reached[s->count];
        } else {
            energy+=1/(1+w->r*(1+0.05f*p[WATER_DAMP]));
            i++;
        }
    }
    g->energy=energy/(1+energy);
}

static void rain(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    // Integrate intensity against independent unit exponential intervals.
    double amount=(e->frame-g->last_clock)*(0.1/RATE)*p[DROP_RATE]*(track_rate(&e->song,t)*0.25);
    if (e->pad[t].ry) amount*=1+e->pad[t].ry*(e->pad[t].ry>0 ? 2 : 1);
    g->wait-=amount;
    while (g->wait<=0 && g->pending<DROPS) {
        g->wait-=log(uniform(g));
        g->pending++;
    }
    ripples(e,t);
}

static void zone_notes(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    for (int i=0; i<p[BANDS]; i++) if ((g->flashes&(1u<<i)) && e->frame>=g->ready[i]) {
        strike(e,t,i,78-3*i,EMPTY);
        g->scene.glow[i]=1;
        g->ready[i]=e->frame+(RATE+p[ZONE_RATE]-1)/p[ZONE_RATE];
    }
    g->flashes=0;
}

static void reflect(float *x, float *v) {
    *x+=*v/FLOCK_HZ;
    if (*x<0 || *x>=1) {
        *v=-*v;
        *x=*x<0 ? -*x : 2-*x;
        if (*x>=1) *x=0.999999f;
    }
}

static void flock(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    Boid *a=g->scene.flock;
    int n=p[N_BOIDS];
    float x=0,y=0,u=0,v=0,xx=0;
    float sx[BOIDS]={0},sy[BOIDS]={0};
    // All boids share the same heading and centroid targets. Accumulate
    // short-range repulsion once per unordered pair before moving anyone.
    for (int i=0; i<n; i++) {
        x+=a[i].x; y+=a[i].y; u+=a[i].vx; v+=a[i].vy;
        xx+=a[i].x*a[i].x+a[i].y*a[i].y;
        for (int j=0; j<i; j++) {
            float dx=a[i].x-a[j].x, dy=a[i].y-a[j].y;
            float d=dx*dx+dy*dy;
            if (d>=0.01f) continue;
            float k=45*(1-100*d);
            sx[i]+=k*dx; sx[j]-=k*dx;
            sy[i]+=k*dy; sy[j]-=k*dy;
        }
    }
    x/=n; y/=n; u/=n; v/=n;
    g->spread=unit(2*sqrtf(fmaxf(0,xx/n-x*x-y*y)));
    g->heading=atan2f(v,u)/(TAU/2);
    double time=e->frame/(double)RATE*(track_rate(&e->song,t)*0.25);
    float tx=0.5+0.43*sin(1.13*time+t),ty=0.5+0.44*sin(1.51*time+1.7*t);
    if (e->pad[t].x || e->pad[t].y) {
        tx=0.5f+0.5f*e->pad[t].x;
        ty=0.5f-0.5f*e->pad[t].y;
    }
    float cohesion=p[COHESION]*0.05f, speed=p[FLOCK_SPEED]*0.006f;
    if (e->pad[t].rx) cohesion=fmaxf(0,cohesion+5*e->pad[t].rx);
    if (e->pad[t].ry) speed*=1+.9f*e->pad[t].ry;
    for (int i=0; i<n; i++) {
        Boid *b=a+i;
        int old=b->y*p[BANDS];
        b->vx+=(sx[i]+cohesion*(x-b->x)+2*(u-b->vx)+1.6f*(tx-b->x))/FLOCK_HZ;
        b->vy+=(sy[i]+cohesion*(y-b->y)+2*(v-b->vy)+1.6f*(ty-b->y))/FLOCK_HZ;
        float k=speed/sqrtf(b->vx*b->vx+b->vy*b->vy+1e-10f);
        b->vx*=k; b->vy*=k;
        reflect(&b->x,&b->vx); reflect(&b->y,&b->vy);
        int zone=b->y*p[BANDS];
        if (old!=zone) g->flashes|=1u<<zone;
    }
    if (!p[FLOCK_GRID]) zone_notes(e,t);
}

// The accumulator starts on a hit. Positive rotation delays the pattern.
bool euclidean_hit(int step, int n, int k, int rotation) {
    return ((step+n-rotation)*k)%n<k;
}

static void rings(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    uint64_t step=local_step(e,t);
    for (int i=0; i<p[N_RINGS]; i++) {
        const int *r=p+i*RING_FIELDS;
        int j=step%r[R_STEPS];
        int rotation=r[ROTATION];
        if (e->pad[t].x || e->pad[t].y) {
            int n=r[R_STEPS], shift=lroundf(n*(0.5f*e->pad[t].x+0.25f*e->pad[t].y));
            rotation=(rotation+n+shift)%n;
        }
        int hits=r[R_HITS]+lroundf(e->pad[t].rx*r[R_STEPS]);
        if (hits<0) hits=0;
        if (hits>r[R_STEPS]) hits=r[R_STEPS];
        float chance=r[PROBABILITY]+100*e->pad[t].ry;
        if (euclidean_hit(j,r[R_STEPS],hits,rotation) && uniform(g)*100<chance) {
            int level=r[VELOCITY]+(j==rotation ? r[ACCENT] : 0);
            strike(e,t,r[DEGREE],level>100 ? 100 : level,EMPTY);
            g->scene.glow[i]=1;
        }
    }
}

void motion_step(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    if (g->scene.type==RINGS) rings(e,t);
    else if (g->scene.type==RAIN && p[RAIN_GRID] && (p[RAIN_GRID]!=2 || !(local_step(e,t)&1))) {
        // A grid edge can fall between control updates. Advance the old
        // waves exactly to that frame before starting the new ones.
        if (e->frame!=g->last_clock) rain(e,t);
        splash(g,&e->pad[t]);
    } else if (g->scene.type==SWARM && g->flashes && (p[FLOCK_GRID]!=2 || !(local_step(e,t)&1))) zone_notes(e,t);
}

void motion_control(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    float *out=e->input+motion_base(t);
    for (int i=0; i<BOBS; i++) {
        float *f=g->scene.glow+i;
        if (*f>0) *f=*f>0.008f ? *f-0.008f : 0;
    }
    switch (g->scene.type) {
    case PENDULUMS: pendulums(e,t,out); break;
    case DOUBLE_PENDULUM:
        g->simulation+=track_rate(&e->song,t);
        while (g->simulation>=4) { double_pendulum(e,t); g->simulation-=4; }
        pair_signals(g,p,out);
        break;
    case RAIN:
        g->rate*=0.99866755f; // One-second exponential average at 750 Hz.
        if (g->rate<1e-8f) g->rate=0;
        rain(e,t);
        if (!p[RAIN_GRID] && g->pending) splash(g,&e->pad[t]);
        out[DROPLETS]=unit(g->rate); out[RIPPLE_ENERGY]=g->energy;
        break;
    case SWARM:
        g->simulation+=track_rate(&e->song,t);
        while (g->simulation>=4) {
            if (!(g->steps++%(RATE/CONTROL/FLOCK_HZ))) flock(e,t);
            g->simulation-=4;
        }
        out[COMPACTNESS]=1-g->spread; out[DISPERSION]=g->spread; out[HEADING]=g->heading;
        break;
    case RINGS: {
        float density=0;
        for (int i=0; i<p[N_RINGS]; i++) {
            const int *r=p+i*RING_FIELDS;
            int period=bar_units(&e->song)/STEPS*r[R_STEPS];
            g->scene.phase[i]=out[RING_PHASE+i]=(e->tempo_clock*track_rate(&e->song,t)/4%period)/(double)period;
            density+=r[R_HITS]*0.01f*r[PROBABILITY]/r[R_STEPS];
        }
        out[HIT_DENSITY]=unit(density/p[N_RINGS]);
        break;
    }
    }
}

void motion_reset(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    if (g->scene.type==PENDULUMS) wave_init(e,t);
    else if (g->scene.type==DOUBLE_PENDULUM) pair_init(g,p);
    else if (g->scene.type==RAIN) {
        g->last_clock=e->frame;
        g->wait=-log(uniform(g));
    } else if (g->scene.type==SWARM) {
        for (int i=0; i<BOIDS; i++) {
            double a=uniform(g)*TAU;
            double x=0.1+0.8*uniform(g);
            g->scene.flock[i]=(Boid){x,0.1+0.8*uniform(g),0.3*cos(a),0.3*sin(a)};
        }
    }
}

void motion_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=&e->generator[t];
    const Source *src=&e->song.source[t];
    const int *p=src->param,*q=old->param;
    if (reseed && p[SOURCE_TYPE]>=RAIN) generator_reset(e,t);
    else if (p[SOURCE_TYPE]==PENDULUMS) {
        if (p[CYCLE]!=q[CYCLE] || p[N_BOBS]!=q[N_BOBS] || p[EXTREMES]!=q[EXTREMES]) wave_init(e,t);
    } else if (p[SOURCE_TYPE]==DOUBLE_PENDULUM) {
        if (p[ARM_RATIO]!=q[ARM_RATIO] || p[MASS_RATIO]!=q[MASS_RATIO] ||
            p[START_ANGLE]!=q[START_ANGLE] || p[SECOND_PAIR]!=q[SECOND_PAIR]) pair_init(g,p);
        if (p[IMPULSE]!=q[IMPULSE]) for (int i=0; i<=g->scene.twin; i++) {
            DoubleBob *z=g->scene.pair+i;
            // Kick along the outer angular momentum so energy increases.
            double momentum=z->v*p[ARM_RATIO]*0.01+z->u*cos(z->a-z->b);
            if (bob_energy(*z,p)<275) z->v+=copysign(3, momentum);
        }
    } else if (p[SOURCE_TYPE]==RAIN && (p[N_STONES]!=q[N_STONES] || memcmp(src->stone,old->stone,STONES)))
        memset(g->reached,0,sizeof g->reached);
    else if (p[SOURCE_TYPE]==SWARM && p[BANDS]!=q[BANDS]) g->flashes=0;
}
