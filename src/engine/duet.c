// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <math.h>
#include <string.h>

// Lotka-Volterra in units of equilibrium prey density. The predator
// equilibrium is a/b. Normalise the linearised period to the requested bars.
typedef struct { double x,y; } Pop;

static Pop slope(Pop z, double a, double b) {
    return (Pop){z.x*(a-b*z.y),z.y*(z.x-1)};
}
static Pop advance(Pop z, Pop f, double h) {
    return (Pop){z.x+h*f.x,z.y+h*f.y};
}
static double bounded(double x) { return x<.025 ? .025 : x>6 ? 6 : x; }
static double random_unit(Generator *g) { return (random_word(&g->rng)&65535)/65536.; }

static void chase(Engine *e, int t, float *out) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    double a=.55+.009*p[BIRTH_RATE], b=.55+.009*p[PREDATION];
    double dt=(e->tempo_clock-g->last_clock)*track_rate(&e->song,t)/
              (4.*bar_units(&e->song)*p[CHASE_BARS]);
    g->last_clock=e->tempo_clock;
    double h=6.283185307179586*dt/sqrt(a);
    Pop z={s->chase.x,s->chase.y};
    Pop k1=slope(z,a,b);
    Pop k2=slope(advance(z,k1,h/2),a,b);
    Pop k3=slope(advance(z,k2,h/2),a,b);
    Pop k4=slope(advance(z,k3,h),a,b);
    z.x+=h*(k1.x+2*k2.x+2*k3.x+k4.x)/6;
    z.y+=h*(k1.y+2*k2.y+2*k3.y+k4.y)/6;
    float x=e->pad[t].x, y=e->pad[t].y;
    float push=fabsf(x)>fabsf(y) ? x : y;
    if (fabsf(push)>.2f && !g->pushed) {
        if (push>0) z.x+=.85;
        else z.y+=.85;
    }
    g->pushed=fabsf(push)>.2f;
    s->chase.x=bounded(z.x);
    s->chase.y=bounded(z.y);
    out[PREY]=s->chase.x/(1+s->chase.x);
    out[PREDATORS]=s->chase.y/(1+s->chase.y);
    g->wait+=dt*80;
    if (!s->chase.count || g->wait>=1) {
        int i=s->chase.head;
        s->chase.plot[0][i]=out[PREY];
        s->chase.plot[1][i]=out[PREDATORS];
        s->chase.head=(i+1)%PLOT_POINTS;
        if (s->chase.count<PLOT_POINTS) s->chase.count++;
        if (g->wait>=1) g->wait-=1;
    }
}

static void chase_notes(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    int n=scale_size(&e->song);
    for (int i=0; i<2; i++) {
        double pop=i ? s->chase.y : s->chase.x;
        double density=pop/(1+pop);
        // Fractional accumulators keep quiet stretches alive. At most
        // one note per voice per local sixteenth, even after a nudge.
        g->phase[i]+=.04+.92*density*density;
        if (g->phase[i]<1) continue;
        g->phase[i]-=1;
        int degree=(i ? 0 : n)+(int)(density*n);
        int note=ascending_note(&e->song,degree,2*n);
        int gain=i ? 100-p[BALANCE] : p[BALANCE];
        if (!gain) continue;
        int level=(48+48*density)*sqrt(gain*.01);
        generate_note(e,t,(Step){{note,p[PATCH_ID],level,GATE,TICKS}},EMPTY);
        s->glow[i]=1;
    }
    if (p[CHASE_NOISE]) {
        double amount=.00015*p[CHASE_NOISE];
        s->chase.x=bounded(s->chase.x+amount*(2*random_unit(g)-1));
        s->chase.y=bounded(s->chase.y+amount*(2*random_unit(g)-1));
    }
}

// Editor only. Discard the oldest observations on shrink or insertion.
// The renderer reads an immutable ordered window from the song snapshot.
void trim_memory(Source *src) {
    Memory *m=&src->memory;
    int n=src->param[LEARN_WINDOW];
    if (m->count<=n) return;
    memmove(m->note,m->note+m->count-n,n*sizeof(uint16_t));
    memset(m->note+n,0,(m->count-n)*sizeof(uint16_t));
    m->count=n;
}

void learn_note(Source *src, int offset, int steps, int velocity) {
    Memory *m=&src->memory;
    if (m->count==MEMORY_NOTES) {
        memmove(m->note,m->note+1,(MEMORY_NOTES-1)*sizeof(uint16_t));
        m->count--;
    }
    if (steps<1) steps=1;
    if (steps>16) steps=16;
    m->note[m->count++]=(offset+127)|((steps-1)<<8)|((velocity>>3)<<12);
    trim_memory(src);
}

// Each column has its own conditional frequency table. Querying the
// bounded sequence directly avoids sparse second-order matrices. Fall
// back to order one then the marginal if this suffix has no successor.
static int symbol(uint16_t word, int shift) {
    return (word>>shift)&(shift ? 15 : 255);
}

static int transition(const Source *src, Prediction *v, int shift, Generator *g) {
    const Memory *m=&src->memory;
    int n=v->count, order=src->param[CHAIN_ORDER];
    int last=symbol(v->roll[n-1],shift);
    int prev=n>1 ? symbol(v->roll[n-2],shift) : -1;
    int best=-1, total=0, kinds=0;
    uint16_t count[256]={0};
    uint8_t list[256], known[256]={0};
    for (int i=0; i<m->count; i++) {
        int key=symbol(m->note[i],shift);
        if (!known[key]) { known[key]=1; list[kinds++]=key; }
        int match=i && symbol(m->note[i-1],shift)==last;
        if (match && order==2 && i>1 && symbol(m->note[i-2],shift)==prev) match++;
        if (match<best) continue;
        if (match>best) {
            best=match;
            total=0;
            memset(count,0,sizeof count);
        }
        count[key]++;
        total++;
    }
    int top=0;
    if (!g) v->choices=0;
    for (int i=0; i<kinds; i++) {
        int k=list[i];
        if (count[k]>count[top]) top=k;
        if (g || !count[k]) continue;
        int j=0;
        while (j<v->choices && count[v->next[j]]>=count[k]) j++;
        if (j==3) continue;
        if (v->choices<3) v->choices++;
        for (int l=v->choices-1; l>j; l--) v->next[l]=v->next[l-1];
        v->next[j]=k;
    }
    if (!g) return top;
    // Crossfade from the modal successor through empirical sampling to
    // exploration of all observed symbols, including rare ones.
    int temp=v->surprise ? 100 : src->param[TEMPERATURE];
    int pick=top;
    if (random_word(&g->rng)%50u<(unsigned)temp) {
        if (temp>50 && random_word(&g->rng)%50u<(unsigned)(temp-50))
            pick=list[random_word(&g->rng)%kinds];
        else {
            int r=random_word(&g->rng)%total;
            for (int i=0; i<kinds; i++) if ((r-=count[list[i]])<0) { pick=list[i]; break; }
        }
    }
    if (!shift) v->novelty=1-count[pick]/(float)total;
    return pick;
}

void markov_view(const Source *src, Prediction *v) {
    int n=src->memory.count;
    v->count=n<ROLL_NOTES ? n : ROLL_NOTES;
    memcpy(v->roll,src->memory.note+n-v->count,v->count*sizeof(uint16_t));
    v->choices=0;
    if (n) transition(src,v,0,NULL);
}

static void improvise(Engine *e, int t) {
    Generator *g=e->generator+t;
    Prediction *v=&g->scene.prediction;
    const Source *src=e->song.source+t;
    const int *p=src->param;
    g->learner.hits<<=1;
    v->density=__builtin_popcount(g->learner.hits)/16.f;
    if (!v->count || p[LEARN_MODE]==LISTEN) return;
    if (p[LEARN_MODE]==RESPOND) {
        if (g->learner.waiting) {
            uint64_t pause=(uint64_t)p[PAUSE_BEATS]*meters[e->song.rhythm.meter].unit*STEP_UNITS;
            if (e->tempo_clock-g->learner.last_call<pause) return;
            g->learner.waiting=false;
            g->learner.reply=bar_steps(&e->song);
            g->learner.rest=0;
            g->steps=0;
        }
        if (!g->learner.reply) return;
        g->learner.reply--;
    }
    if (!g->learner.rest) {
        int pitch=transition(src,v,0,g), velocity=transition(src,v,12,g);
        int gap=g->steps ? (int)g->steps-1 : transition(src,v,8,g);
        if (v->count==ROLL_NOTES) memmove(v->roll,v->roll+1,(--v->count)*sizeof(uint16_t));
        v->roll[v->count++]=pitch|(gap<<8)|(velocity<<12);
        transition(src,v,0,NULL);
        g->steps=1+transition(src,v,8,g);
        g->learner.rest=g->steps;
        if ((int)(random_word(&g->rng)%100)<p[PLAY_DENSITY]) {
            int note=snap_note(&e->song,wrap_note(&e->song,e->song.root+pitch-127));
            int level=4+velocity*96/15;
            generate_note(e,t,(Step){{note,p[PATCH_ID],level,GATE,TICKS}},EMPTY);
            g->scene.glow[0]=1;
            g->learner.hits|=1;
            v->density+=1/16.f;
        }
    }
    g->learner.rest--;
    if (v->surprise) v->surprise--;
}

void duet_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Source *src=e->song.source+t;
    if (g->scene.type==PREDATOR_PREY) {
        g->scene.chase.x=1.35+.85*random_unit(g);
        g->scene.chase.y=.32+.5*random_unit(g);
        g->phase[0]=g->phase[1]=1;
        g->last_clock=e->tempo_clock;
    } else {
        memset(&g->learner,0,sizeof g->learner);
        g->steps=0;
        g->scene.prediction=(Prediction){0};
        markov_view(src,&g->scene.prediction);
    }
}

void duet_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    float *out=e->input+duet_base(t);
    for (int i=0; i<2; i++) s->glow[i]=fmaxf(0,s->glow[i]-7.f*CONTROL/RATE);
    if (s->type==PREDATOR_PREY) chase(e,t,out);
    else {
        bool push=fabsf(e->pad[t].x)>.2f || fabsf(e->pad[t].y)>.2f;
        if (push && !g->pushed) s->prediction.surprise=bar_steps(&e->song);
        g->pushed=push;
        out[NOVELTY]=s->prediction.novelty;
        out[NOTE_DENSITY]=s->prediction.density;
    }
}

void duet_step(Engine *e, int t) {
    if (e->generator[t].scene.type==PREDATOR_PREY) chase_notes(e,t);
    else improvise(e,t);
}
