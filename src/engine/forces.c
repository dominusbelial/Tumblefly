// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>

static double bounded(double x, double limit) {
    if (fabs(x)<1e-15) return 0;
    return x<-limit ? -limit : x>limit ? limit : x;
}

static void sound(Engine *e, int t, int note, int patch, int level) {
    generate_note(e,t,(Step){{note,patch,level,GATE,TICKS}},EMPTY);
}

static void pluck(Generator *g, int mass, int direction) {
    // A seeded variation in the height of each pull. The other masses
    // keep moving, so new waves can reinforce or cancel returning ones.
    g->scene.mass[mass]=direction*(.65+.35*(random_word(&g->rng)&65535)/65535.);
    g->velocity[mass]=0;
}

static void chain(Engine *e, int t, double dt, float *out) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    const TrackPad *pad=e->pad+t;
    int n=p[MASSES];
    if (fabsf(pad->y)>.22f && !g->pushed) {
        pluck(g,1+(int)((pad->x+1)*.5*(n-.001)),pad->y>0 ? 1 : -1);
        g->pushed=true;
    } else if (fabsf(pad->y)<.08f) g->pushed=false;

    // Velocity Verlet in wave-time units. Even at 4x, h <= .288
    // (stability limit 1). Fixed boundary samples never move.
    double *y=s->mass, *v=g->velocity;
    double h=dt*(9+.45*p[SPRING_TENSION]), loss=1-dt*(.15+.022*p[SPRING_DAMP]);
    for (int i=1; i<=n; i++) v[i]+=.5*h*(y[i-1]+y[i+1]-2*y[i]);
    int hit=0;
    double speed=.16;
    for (int i=1; i<=n; i++) {
        double old=y[i];
        y[i]=bounded(old+h*v[i],3);
        if (((old<0 && y[i]>=0) || (old>0 && y[i]<=0)) && fabs(v[i])>speed) {
            hit=i;
            speed=fabs(v[i]);
        }
    }
    double energy=y[1]*y[1];
    for (int i=1; i<=n; i++) {
        double d=y[i+1]-y[i];
        v[i]=bounded(loss*(v[i]+.5*h*(y[i-1]+y[i+1]-2*y[i])),4);
        energy+=d*d+v[i]*v[i];
    }
    if (hit && e->frame>=g->ready[0]) {
        sound(e,t,ascending_note(&e->song,hit-1,n),p[PATCH_ID],26+(int)(68*fmin(1,speed)));
        s->glow[hit-1]=1;
        g->ready[0]=e->frame+RATE/24;
    }
    out[CHAIN_ENERGY]=energy/(2+energy);
    out[DISPLACEMENT]=bounded(y[1+((n-1)*p[PROBE_POS]+50)/100],1);
}

static void release(Generator *g) {
    Scene *s=&g->scene;
    double a=random_word(&g->rng)*(6.283185307179586/4294967296.);
    double r=.79+.2*(random_word(&g->rng)&65535)/65535.;
    s->magnet.bob=(MagnetBob){r*cos(a),r*sin(a),0,0};
    s->magnet.count=s->magnet.head=s->magnet.settled=0;
    g->steps=g->simulation=g->flashes=0;
}

static MagnetBob derivative(const Scene *s, MagnetBob z, double pull, double drag) {
    MagnetBob d={z.vx,z.vy,-4*z.x-drag*z.vx,-4*z.y-drag*z.vy};
    for (int i=0; i<s->count; i++) {
        double x=s->magnet.x[i]-z.x, y=s->magnet.y[i]-z.y;
        // The vertical clearance keeps the field finite over a pole.
        double r2=x*x+y*y+.024;
        double k=pull/(r2*sqrt(r2));
        d.vx+=k*x;
        d.vy+=k*y;
    }
    return d;
}

static MagnetBob add(MagnetBob z, MagnetBob d, double h) {
    return (MagnetBob){z.x+h*d.x,z.y+h*d.y,z.vx+h*d.vx,z.vy+h*d.vy};
}

static void magnetic_note(Engine *e, int t, int i, int level) {
    const Song *s=&e->song;
    const Chord *c=current_chord(e);
    int note=scale_note(s,2*i);
    if (c && (s->harmony[t].follow || s->harmony[t].harmony)) {
        const Scale *tones=&chord_tones[c->quality];
        int semis=c->degree+tones->semitone[i%tones->n]+12*(i/tones->n);
        note=wrap_note(s,s->root+(degree_mode(&s->tuning) ? nearest_degree(&s->tuning,100*semis) : semis));
    }
    sound(e,t,note,s->source[t].param[PATCH_ID],level);
    e->generator[t].scene.glow[i]=1;
}

static void magnet(Engine *e, int t, double dt, float *out) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    const TrackPad *pad=e->pad+t;
    if (s->magnet.settled && --s->magnet.settled==0) release(g);
    MagnetBob z=s->magnet.bob;
    if (!g->pushed && (fabsf(pad->x)>.2f || fabsf(pad->y)>.2f)) {
        double k=2.5/sqrt(pad->x*pad->x+pad->y*pad->y);
        z.vx+=k*pad->x;
        z.vy+=k*pad->y;
        g->pushed=true;
        s->magnet.settled=g->simulation=0;
    } else if (fabsf(pad->x)<.07f && fabsf(pad->y)<.07f) g->pushed=false;

    double pull=.95+.035*p[MAGNET_PULL], drag=.15+.024*p[MAGNET_DRAG];
    MagnetBob a=derivative(s,z,pull,drag);
    MagnetBob b=derivative(s,add(z,a,dt/2),pull,drag);
    MagnetBob c=derivative(s,add(z,b,dt/2),pull,drag);
    MagnetBob d=derivative(s,add(z,c,dt),pull,drag);
    z=add(add(add(add(z,a,dt/6),b,dt/3),c,dt/3),d,dt/6);
    z.x=bounded(z.x,1.25); z.y=bounded(z.y,1.25);
    z.vx=bounded(z.vx,12); z.vy=bounded(z.vy,12);
    s->magnet.bob=z;
    if (!(g->arrivals++%8)) {
        int h=s->magnet.head;
        s->magnet.trail[h][0]=z.x;
        s->magnet.trail[h][1]=z.y;
        s->magnet.head=(h+1)%BOB_TRAIL;
        if (s->magnet.count<BOB_TRAIL) s->magnet.count++;
    }
    int nearest=0;
    double distance=10, speed=sqrt(z.vx*z.vx+z.vy*z.vy);
    for (int i=0; i<s->count; i++) {
        double x=z.x-s->magnet.x[i], y=z.y-s->magnet.y[i];
        double r2=x*x+y*y;
        if (r2<distance) { nearest=i; distance=r2; }
        if (r2>.24*.24) g->flashes&=~(1u<<i);
    }
    distance=sqrt(distance);
    s->magnet.nearest=nearest;
    out[MAGNET_DISTANCE]=fmin(1,distance);
    out[BOB_SPEED]=fmin(1,speed/7);
    if (s->magnet.settled) return;
    if (distance<.18 && !(g->flashes&(1u<<nearest))) {
        g->flashes|=1u<<nearest;
        if (e->frame>=g->ready[0]) {
            magnetic_note(e,t,nearest,27+(int)(62*out[BOB_SPEED]));
            g->ready[0]=e->frame+RATE/24;
        }
    }
    if (distance>.08 || speed>.24) g->simulation=0;
    else if (++g->simulation>=RATE/(10*CONTROL) && e->frame>=g->ready[0]) {
        magnetic_note(e,t,nearest,100);
        g->ready[0]=e->frame+RATE/24;
        s->magnet.settled=RATE/(5*CONTROL);
    }
}

// Add one grain to a stable pile. Queue a cell only on the transition
// to four. Even a full grid needs at most one pending entry per cell.
// Open edges dissipate grains. Each topple reduces the sum of the grains'
// x*(w+1-x)+y*(w+1-y) weights (one-based coordinates) by at least four.
static void grain(Engine *e, int t, int target) {
    const int *p=e->song.source[t].param;
    Scene *s=&e->generator[t].scene;
    int n=p[GRID_SIZE], cells=n*n;
    uint8_t queue[GRID_CELLS], *sand=s->pile.sand;
    int head=0, tail=0;
    s->pile.drop=target;
    s->pile.grains++;
    if (++sand[target]==4) queue[tail++]=target;
    while (head<tail) {
        int i=queue[head++%GRID_CELLS], x=i%n, y=i/n;
        sand[i]-=4;
        s->pile.flash[i]=8;
        if (++s->pile.topples<=p[GRAIN_CAP]) {
            int degree=p[GRAIN_MAP]==GRAIN_ROWS ? n-1-y : x, patch=p[PATCH_ID];
            if (p[GRAIN_MAP]==GRAIN_DRUMS) {
                int lane=x*4/n;
                degree=2*lane;
                if (lane<e->song.pad_count[t]) patch=e->song.pads[t][lane];
            }
            sound(e,t,scale_note(&e->song,degree),patch,95-7*s->pile.topples);
            s->pile.flash[i]=16;
        }
        const int neighbour[]={i-n,i+n,x ? i-1 : -1,x+1<n ? i+1 : -1};
        for (int k=0; k<4; k++) {
            int j=neighbour[k];
            if (j<0 || j>=cells) s->pile.grains--;
            else if (++sand[j]==4) queue[tail++%GRID_CELLS]=j;
        }
    }
}

void force_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    if (s->type==MAGNET_PENDULUM) {
        s->count=p[MAGNETS];
        for (int i=0; i<s->count; i++) {
            double a=i*6.283185307179586/s->count;
            s->magnet.x[i]=.56*sin(a);
            s->magnet.y[i]=.56*cos(a);
        }
        release(g);
    } else if (s->type==SANDPILE) {
        int n=p[GRID_SIZE];
        s->pile.drop=n/2*n+n/2;
        for (int i=0; i<n*n; i++) {
            int count=i==s->pile.drop ? 3 : 1+random_word(&g->rng)%3;
            s->pile.grains+=count;
            s->pile.sand[i]=count;
        }
    }
}

void force_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    float *out=e->input+force_base(t);
    if (s->type==SANDPILE) {
        int n=e->song.source[t].param[GRID_SIZE];
        if (!(g->simulation++%8))
            for (int i=0; i<n*n; i++) if (s->pile.flash[i]) s->pile.flash[i]--;
        out[AVALANCHE]=fminf(1,s->pile.topples/(float)(n*n));
        out[GRID_FILL]=s->pile.grains/(float)(3*n*n);
        return;
    }
    int n=e->song.source[t].param[s->type==SPRING_CHAIN ? MASSES : MAGNETS];
    for (int i=0; i<n; i++) if (s->glow[i]>0) s->glow[i]=fmaxf(0,s->glow[i]-7.f*CONTROL/RATE);
    double dt=CONTROL*track_rate(&e->song,t)/(4.*RATE);
    if (s->type==SPRING_CHAIN) chain(e,t,dt,out);
    else magnet(e,t,dt*2.25,out);
}

void force_step(Engine *e, int t) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    uint64_t step=local_step(e,t);
    if (g->scene.type==SPRING_CHAIN) {
        int rate=p[PLUCK_RATE];
        if (rate && !(step%(rate==1 ? bar_steps(&e->song) : 32>>rate)))
            pluck(g,1+((p[MASSES]-1)*p[PLUCK_POS]+50)/100,1);
    } else if (g->scene.type==MAGNET_PENDULUM) {
        if (g->steps++>=(unsigned)(p[RELEASE_BARS]*bar_steps(&e->song))) {
            release(g);
            g->steps=1;
        }
    } else {
        const TrackPad *pad=e->pad+t;
        int n=p[GRID_SIZE], pos=p[DROP_POS], centre=n/2*n+n/2;
        bool steer=fabsf(pad->x)>.05f || fabsf(pad->y)>.05f;
        bool due=!(step%(4>>p[GRAIN_RATE]));
        if (!due && (!steer || pos==GRAIN_STICK)) return;
        g->scene.pile.topples=0;
        if (due && pos!=GRAIN_STICK)
            grain(e,t,pos==GRAIN_RANDOM ? (int)(random_word(&g->rng)%(n*n)) : centre);
        if (steer) {
            int x=(int)((1+pad->x)*.5*(n-.001)), y=(int)((1-pad->y)*.5*(n-.001));
            for (int i=0; i<4; i++) grain(e,t,y*n+x);
        }
    }
}
