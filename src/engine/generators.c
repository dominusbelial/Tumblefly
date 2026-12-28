// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>
#include <string.h>

#define TAU 6.283185307179586
// Song files store these indices. Append new scales after the existing ones.
const Scale scales[SCALES]={
    {12,{0,1,2,3,4,5,6,7,8,9,10,11}}, {7,{0,2,4,5,7,9,11}}, {7,{0,2,3,5,7,8,10}},
    {7,{0,2,3,5,7,9,10}}, {7,{0,1,3,5,7,8,10}}, {7,{0,2,4,6,7,9,11}},
    {5,{0,2,4,7,9}}, {5,{0,3,5,7,10}}, {5,{0,2,3,7,8}}, {6,{0,2,4,6,8,10}},
    [MIXOLYDIAN]={7,{0,2,4,5,7,9,10}}, [LOCRIAN]={7,{0,1,3,5,6,8,10}},
    [HARMONIC_MINOR]={7,{0,2,3,5,7,8,11}}, [MELODIC_MINOR]={7,{0,2,3,5,7,9,11}},
    [BLUES]={6,{0,3,5,6,7,10}}, [IN_SEN]={5,{0,1,5,7,10}},
    [IWATO]={5,{0,1,5,6,10}}, [PELOG]={5,{0,1,3,7,8}},
    [PHRYGIAN_DOMINANT]={7,{0,1,4,5,7,8,10}}, [HUNGARIAN_MINOR]={7,{0,2,3,6,7,8,11}},
    [DIM_HALF_WHOLE]={8,{0,1,3,4,6,7,9,10}}, [DIM_WHOLE_HALF]={8,{0,2,3,5,6,8,9,11}}
};

static double limit(double x, double lo, double hi) {
    return x<lo ? lo : x>hi ? hi : x;
}

static int scale_pitch(const Song *s, int degree) {
    if (degree_mode(&s->tuning)) return s->root+degree;
    int n=scales[s->scale].n;
    return s->root+12*(degree/n)+scales[s->scale].semitone[degree%n];
}

int ascending_note(const Song *s, int degree, int count) {
    // Transpose the whole range together so order survives high roots.
    int top=scale_pitch(s,count-1), note=scale_pitch(s,degree);
    while (top>127) { top-=s->tuning.n; note-=s->tuning.n; }
    return note;
}

int life_note(const Song *s, int row) {
    return ascending_note(s,row,LIFE_ROWS);
}

int scale_note(const Song *s, int degree) {
    return wrap_note(s,scale_pitch(s,degree));
}

int snap_note(const Song *s, int note) {
    if (degree_mode(&s->tuning)) return limit(note,0,127);
    return snap_pitch(&scales[s->scale],s->root,note);
}

int snap_pitch(const Scale *scale, int tonic, int note) {
    int best=tonic, distance=128;
    note=limit(note,0,127);
    for (int i=0; i<scale->n; i++) {
        int root=tonic+scale->semitone[i];
        int below=note-(note-root+144)%12;
        for (int key=below; key<=below+12; key+=12) {
            int d=key>note ? key-note : note-key;
            if (key>=0 && key<=127 && (d<distance || (d==distance && key<best))) {
                best=key;
                distance=d;
            }
        }
    }
    return best;
}

static double random01(uint32_t *seed) {
    return (random_word(seed)&0xffffff)/16777216.0;
}

// The DSP union is initialized on attack. An idle lane still needs its
// tracker effect, ownership and gate cleared.
void clear_lanes(Voice lane[VOICES]) {
    for (int i=0; i<VOICES; i++) memset(lane+i,0,offsetof(Voice,string));
}

void generator_reset(Engine *e, int t) {
    Generator *g=&e->generator[t];
    *g=(Generator){.rng=(0x9e3779b9u*(t+1))^e->song.seed};
    g->scene.type=e->loop_phrase==EMPTY ? e->song.source[t].param[SOURCE_TYPE] : PHRASE_SOURCE;
    g->scene.orbit[0]=(Lorenz){1,1,20};
    clock_reset(e,t);
    tools_reset(e,t);
    clear_lanes(e->voice[t]);
    arpeg_reset(e,t);
    // Thunder rolls on into the next scene. Another tool lets it die away.
    if (g->scene.type>=BAMBOO && g->scene.type<=THUNDERSTORM) foley_stay(e,t);
    else if (e->foleys&(1<<t)) foley_leave(e,t,.15f);
}

static Lorenz derivative(Lorenz l, double rho) {
    return (Lorenz){10*(l.y-l.x),l.x*(rho-l.z)-l.y,l.x*l.y-(8.0/3)*l.z};
}

static Lorenz plus(Lorenz l, Lorenz d, double h) {
    return (Lorenz){l.x+h*d.x,l.y+h*d.y,l.z+h*d.z};
}

void lorenz_step(Lorenz *l, double rho, double h) {
    Lorenz a=derivative(*l,rho);
    Lorenz b=derivative(plus(*l,a,h/2),rho);
    Lorenz c=derivative(plus(*l,b,h/2),rho);
    Lorenz d=derivative(plus(*l,c,h),rho);
    l->x+=h/6*(a.x+2*b.x+2*c.x+d.x);
    l->y+=h/6*(a.y+2*b.y+2*c.y+d.y);
    l->z+=h/6*(a.z+2*b.z+2*c.z+d.z);
}

static void butterfly(Engine *e, int t) {
    Scene *s=&e->generator[t].scene;
    const int *p=e->song.source[t].param;
    double rho=limit(p[CHAOS]+35*e->mod[t][MOD_CHAOS],10,45);
    double speed=limit(p[SPEED]+30*e->mod[t][MOD_SPEED],1,30)/10;
    if (e->pad[t].x || e->pad[t].y) {
        rho=limit(rho+17*e->pad[t].x,10,45);
        speed=limit(speed+1.5*e->pad[t].y,0.1,3);
    }
    if (p[TWIN] && !s->twin) {
        s->orbit[1]=s->orbit[0];
        s->orbit[1].x+=1e-5;
    }
    s->twin=p[TWIN];
    for (int b=0; b<=s->twin; b++) {
        Lorenz *l=&s->orbit[b];
        bool positive=l->x>=0;
        lorenz_step(l,rho,speed*CONTROL/RATE);
        if (p[BASS] && positive!=(l->x>=0)) {
            const Tuning *a=&e->song.tuning;
            int fifth=degree_mode(a) ? nearest_degree(a,700) : 7;
            int pitch=wrap_note(&e->song,e->song.root-a->n+(l->x<0 ? fifth : 0));
            generate_note(e,t,make_step(snap_note(&e->song,pitch),p[PATCH_ID],90,GATE,24,0),b);
        }
    }
}

static void orbit_signals(Engine *e, int t) {
    Scene *s=&e->generator[t].scene;
    for (int b=0; b<=s->twin; b++) {
        Lorenz *l=&s->orbit[b];
        float *out=e->input+LFOS+6*t+3*b;
        out[0]=limit(l->x/20,-1,1);
        out[1]=limit(l->y/27,-1,1);
        out[2]=limit(l->z/25-1,-1,1);
    }
}

static void melody(Engine *e, int t) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    int period=4>>p[DIVISION];
    if (local_step(e,t)%period || 100*random01(&g->rng)>=p[DENSITY]) return;
    int n=scale_size(&e->song), range=n*p[OCTAVES];
    for (int b=0; b<=g->scene.twin; b++) {
        Lorenz l=g->scene.orbit[b];
        double z=limit(l.z/50,0,1);
        if (z<0.3 && ((local_step(e,t)/period)&1)) continue;
        int degree=limit((l.x+20)/40*range,0,range-1);
        int note=scale_note(&e->song,degree+n);
        generate_note(e,t,make_step(note,p[PATCH_ID],(int)(25+60*z),GATE,period*TICKS,0),b);
    }
}

// Resolve quantised collisions on the beat, using the scale then in effect.
static void play_hit(Engine *e, int t, WallHit hit) {
    int degree=hit.wall+scale_size(&e->song)*hit.octave;
    generate_note(e,t,make_step(scale_note(&e->song,degree),hit.patch,hit.level,GATE,TICKS,0),EMPTY);
}

static void hit(Engine *e, int t, int wall, int ball, double speed) {
    Generator *g=&e->generator[t];
    const int *p=e->song.source[t].param;
    int level=100-p[SENSITIVITY]*(1-limit(speed/1100,0.12,1));
    WallHit note={wall,ball%p[SPREAD],p[PATCH_ID],level};
    if (p[TIMING]==FREE) play_hit(e,t,note);
    else {
        // More than six simultaneous hits would immediately steal the oldest.
        if (g->pending==VOICES) {
            memmove(g->hit,g->hit+1,(VOICES-1)*sizeof note);
            g->pending--;
        }
        g->hit[g->pending++]=note;
    }
}

static void collide(Ball *a, Ball *b) {
    double dx=b->x-a->x, dy=b->y-a->y, d2=dx*dx+dy*dy;
    if (d2>=28*28 || d2<1e-12) return;
    double d=sqrt(d2), nx=dx/d, ny=dy/d, push=(28-d)/2;
    a->x-=nx*push; a->y-=ny*push;
    b->x+=nx*push; b->y+=ny*push;
    double rel=(b->vx-a->vx)*nx+(b->vy-a->vy)*ny;
    if (rel<0) {
        a->vx+=0.9*rel*nx; a->vy+=0.9*rel*ny;
        b->vx-=0.9*rel*nx; b->vy-=0.9*rel*ny;
    }
}

static void physics(Engine *e, int t) {
    Generator *g=&e->generator[t];
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    const double dt=1.0/480;
    double spin=limit(p[SPIN]+40*e->mod[t][MOD_SPIN],-40,40)/10;
    double gravity=limit(p[GRAVITY]+2500*e->mod[t][MOD_GRAVITY],0,2500);
    if (e->pad[t].rx) spin=limit(spin+4*e->pad[t].rx,-4,4);
    if (e->pad[t].ry) gravity=limit(gravity+1600*e->pad[t].ry,0,2500);
    s->angle+=spin*dt;
    s->sides=p[N_SIDES];
    while (s->count<p[N_BALLS]) {
        Ball *b=&g->ball[s->count++];
        *b=(Ball){.y=-120};
        b->x=(random01(&g->rng)-0.5)*80;
        b->vx=(random01(&g->rng)-0.5)*300;
        b->vy=-100*random01(&g->rng);
    }
    s->count=p[N_BALLS];
    // Inward unit normals and distance to each wall from the origin.
    double nx[SIDES], ny[SIDES], apothem=300*cos(TAU/(2*s->sides));
    for (int i=0; i<s->sides; i++) {
        double a=s->angle+TAU*(i+0.5)/s->sides;
        nx[i]=-sin(a); ny[i]=cos(a);
        if (s->flash[i]>0) s->flash[i]=limit(s->flash[i]-3*dt,0,1);
    }
    for (int k=0; k<s->count; k++) {
        Ball *b=&g->ball[k];
        if (e->pad[t].x || e->pad[t].y) {
            b->vx+=2200*e->pad[t].x*dt;
            b->vy-=3000*e->pad[t].y*dt;
        }
        b->vy+=gravity*dt;
        b->x+=b->vx*dt; b->y+=b->vy*dt;
        for (int i=0; i<s->sides; i++) {
            if (b->cooldown[i]) b->cooldown[i]--;
            double x=nx[i], y=ny[i], d=apothem+b->x*x+b->y*y;
            if (d>=14) continue;
            double wx=-spin*(b->y-d*y), wy=spin*(b->x-d*x);
            double vx=b->vx-wx, vy=b->vy-wy, vn=vx*x+vy*y;
            if (vn<0) {
                b->vx=wx+0.97*(vx-vn*x)-0.82*vn*x;
                b->vy=wy+0.97*(vy-vn*y)-0.82*vn*y;
                if (-vn>p[THRESHOLD] && !b->cooldown[i]) {
                    hit(e,t,i,k,-vn);
                    b->cooldown[i]=29;
                    s->flash[i]=1;
                }
            }
            b->x+=(14-d)*x; b->y+=(14-d)*y;
        }
    }
    for (int i=0; i<s->count; i++) {
        for (int j=i+1; j<s->count; j++) collide(&g->ball[i],&g->ball[j]);
        s->x[i]=g->ball[i].x; s->y[i]=g->ball[i].y;
    }
}

static void lfo(Engine *e, int i) {
    LfoState *l=&e->lfo[i];
    const int *p=e->song.lfo[i];
    // Integrating tempo at sample rate preserves sync even if a tempo
    // command lands between two control ticks.
    double x=l->phase;
    if (p[SYNC_STEPS]) {
        unsigned cycle=RATE*15*p[SYNC_STEPS];
        x=(e->tempo_clock%cycle)/(double)cycle;
    } else if (e->frame) {
        x+=p[HZ100]*CONTROL/(100.0*RATE);
        if (x>=1) x-=1;
    }
    if (!e->frame || x<l->phase) l->held=2*random01(&l->rng)-1;
    l->phase=x;
    switch (p[SHAPE]) {
    case LFO_SINE: e->input[i]=sin(TAU*x); break;
    case LFO_TRIANGLE: e->input[i]=1-4*fabs(x-0.5); break;
    case LFO_SAW: e->input[i]=2*x-1; break;
    case LFO_SQUARE: e->input[i]=x<0.5 ? 1 : -1; break;
    case LFO_HOLD: e->input[i]=l->held; break;
    }
}

const SignalBlock signal_block[SIGNAL_BLOCKS]={
    {LFOS,6}, {V5_INPUTS,SIGNALS}, {V6_INPUTS,MOTION_SIGNALS},
    {MODEL_BASE,MODEL_SIGNALS}, {FORCE_BASE,FORCE_SIGNALS}, {DUET_BASE,DUET_SIGNALS},
    {BATTLE_BASE,BATTLE_SIGNALS}, {MACHINE_BASE,MACHINE_SIGNALS},
    {GAME_BASE,GAME_SIGNALS}, {NATURE_BASE,NATURE_SIGNALS},
    {WEATHER_BASE,WEATHER_SIGNALS}, {DNA_BASE,DNA_SIGNALS}
};

void signals_clear(Engine *e, int t) {
    for (int i=0; i<SIGNAL_BLOCKS; i++) {
        const SignalBlock *b=signal_block+i;
        memset(e->input+b->base+t*b->count,0,b->count*sizeof(float));
    }
}

static void control(Engine *e) {
    if (e->parent) {
        // Hear incoming routes and LFOs in sync without sending the
        // candidate's modulation back into the rest of the song.
        int t=e->track;
        memcpy(e->input,e->parent->input,sizeof e->input);
        signals_clear(e,t);
    } else {
        memset(e->input,0,sizeof e->input);
        for (int i=0; i<LFOS; i++) lfo(e,i);
    }
    // Feedback to an orbit uses the previous control interval on all tracks.
    for (int t=0; t<TRACKS; t++) if (track_enabled(&e->song,t)) {
        int type=e->generator[t].scene.type;
        if (type==LOOP) continue;
        if (type==BUTTERFLY) {
            Generator *g=&e->generator[t];
            g->simulation+=track_rate(&e->song,t);
            while (g->simulation>=4) { butterfly(e,t); g->simulation-=4; }
            orbit_signals(e,t);
        } else if (type>=BOUNCING_BALL) model_control(e,t);
        else if (type>=PENDULUMS) motion_control(e,t);
        else if (type>=ORRERY) tools_control(e,t);
    }
    float sum[TRACKS][DESTS]={0};
    if (e->pads_active) pad_control(e,sum);
    for (int i=0; i<MODS; i++) {
        const int *m=e->song.mod[i];
        if (!bus_dest(m[DEST]) && !track_enabled(&e->song,m[TARGET])) continue;
        int depth=e->arranged ? scene_depth(&e->song.arrangement.scene[e->letter],m,i) : m[AMOUNT];
        sum[bus_dest(m[DEST]) ? 0 : m[TARGET]][m[DEST]]+=e->input[m[FROM]]*depth*0.01f;
    }
    static const float zero[DESTS]={0};
    for (int t=0; t<TRACKS; t++) {
        if (!memcmp(sum[t],zero,sizeof zero) && !memcmp(e->mod[t],zero,sizeof zero)) continue;
        for (int i=0; i<DESTS; i++) {
            if (bus_dest(i) ? t!=0 : !track_enabled(&e->song,t)) continue;
            float *m=&e->mod[t][i];
            *m+=0.125f*((float)limit(sum[t][i],-1,1)-*m);
        }
    }
    update_voices(e);
}

void generator_frame(Engine *e, bool boundary) {
    if (e->tempo_clock>=e->next_orbit || e->frame>=e->next_free) orrery_hits(e);
    if (!(e->frame%CONTROL)) control(e);
    bool physics_due=(e->frame%PHYSICS)==PHYSICS-1;
    if (!boundary && !e->edges && !physics_due) return;
    for (int t=0; t<TRACKS; t++) {
        if (!track_enabled(&e->song,t)) continue;
        Generator *g=&e->generator[t];
        if (g->scene.type==LOOP) continue;
        bool edge=e->edges&(1<<t);
        int tick=local_tick(e,t);
        if (g->scene.type>=FIREFLIES && edge && !tick) {
            if (g->scene.type>=BOUNCING_BALL) model_step(e,t);
            else if (g->scene.type>=PENDULUMS) motion_step(e,t);
            else tools_step(e,t);
        }
        else if (g->scene.type==TUMBLER) {
            int timing=e->song.source[t].param[TIMING];
            if (edge && (!tick || (timing==THIRTY_SECOND && tick==TICKS/2))) {
                for (int i=0; i<g->pending; i++) play_hit(e,t,g->hit[i]);
                g->pending=0;
            }
            if (physics_due) {
                g->simulation+=track_rate(&e->song,t);
                while (g->simulation>=4) { physics(e,t); g->simulation-=4; }
            }
        } else if (g->scene.type==BUTTERFLY && edge && !tick) melody(e,t);
    }
    // Close each capture bin *after* all notes on its grid line have arrived.
    Recording *r=&e->recording;
    if (boundary && !e->tick && r->count<r->length) r->count++;
}
