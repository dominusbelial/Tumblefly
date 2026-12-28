// SPDX-License-Identifier: GPL-3.0-or-later
// Sounds that the weather and water tools make themselves: rain, wind, surf,
// running water, knocks, thunder and a foghorn. Everything is calculated from
// noise and sines. Choices come from the song seed, so a render repeats.
// Three sums are kept apart: what is low stays in the centre, the middle can
// travel, and the side vanishes in mono.
#include "tools.h"
#include <math.h>
#include <string.h>

#define PI 3.14159265f
#define FRAME (CONTROL/(float)RATE) // Seconds between two choices
enum { NOISE_SIZE=CONTROL };
typedef struct { float low[CONTROL], mid[CONTROL], side[CONTROL], white[CONTROL], other[CONTROL]; } Sum;

static float chance(Foley *f) { return (random_word(&f->luck)>>8&0xffff)/65536.f; }
static float between(Foley *f, float a, float b) { return a+(b-a)*chance(f); }
static float fit(float x, float a, float b) { return x<a ? a : x>b ? b : x; }
// Coefficients of a one-pole low pass and of a turning pair.
static float pole(float hz) { return 1-expf(-2*PI*hz/RATE); }
static float turn(float hz) { return 2*sinf(PI*fit(hz,10,14000)/RATE); }
// Factor for each sample or frame that falls by 60 dB in this time.
static float keep(float seconds, float rate) { return expf(-6.9078f/(seconds*rate)); }

static void loudness(Engine *e, int t, float gain[2]) {
    Foley *f=e->foley+t;
    const int *p=e->song.source[t].param;
    int type=p[SOURCE_TYPE];
    if (type>=BAMBOO && type<=THUNDERSTORM)
        f->loud=.01f*p[type==BAMBOO ? TUBE_LEVEL : type==SEASHORE ? SEA_LEVEL : STORM_LEVEL];
    const float *m=e->mod[t];
    float pan=fit(e->song.instrument[p[PATCH_ID]].param[PAN]*.01f+m[MOD_PAN],-1,1);
    float x=.0065f*e->song.volume[t]*f->loud*f->fade*fit(1+m[MOD_GAIN],0,1.5f);
    gain[0]=x*(pan>0 ? 1-pan : 1);
    gain[1]=x*(pan<0 ? 1+pan : 1);
}

// The song seed starts both streams of luck once. They go on through rests,
// so that no two knocks are the same.
static Foley *wake(Engine *e, int t) {
    Foley *f=e->foley+t;
    if (e->foleys&(1<<t)) return f;
    e->foleys|=1<<t;
    if (!f->luck) {
        f->luck=((uint32_t)e->song.seed*0x9e3779b9u)^((t+1)*0x85ebca6bu)^0x165667b1u;
        if (!f->luck) f->luck=1;
        for (int i=0; i<3; i++) f->noise=random_word(&f->luck);
        random_word(&f->luck);
    }
    f->age=0;
    f->fade=1;
    f->fade_step=0;
    loudness(e,t,f->gain);
    return f;
}

void foley_leave(Engine *e, int t, float seconds) {
    if (e->foleys&(1<<t)) e->foley[t].fade_step=-FRAME/seconds;
}

void foley_stay(Engine *e, int t) {
    if (e->foleys&(1<<t)) e->foley[t].fade_step=FRAME/.05f;
}

void foley_beds(Engine *e, int t, int light, const float target[BEDS]) {
    bool any=e->foleys&(1<<t);
    for (int i=0; i<BEDS; i++) any|=target[i]>0;
    if (!any) return;
    Foley *f=wake(e,t);
    if (f->fade<1) f->fade_step=FRAME/.05f;
    f->light=light;
    memcpy(f->target,target,sizeof f->target);
}

void foley_surf(Engine *e, int t, float bright, float sway) {
    if (!(e->foleys&(1<<t))) return;
    e->foley[t].bright=bright;
    e->foley[t].sway=sway;
}

// A tube empties: a rush of water that ends in single drops.
void foley_pour(Engine *e, int t, float force) {
    Foley *f=wake(e,t);
    f->pour=fminf(1.5f,f->pour+.5f+.6f*force);
    f->pour_keep=keep(1.1f+.7f*force,1/FRAME);
}

void foley_horn(Engine *e, int t, int note, float seconds) {
    Foley *f=wake(e,t);
    float hz=440*exp2f((note-69)/12.f);
    while (hz>150) hz*=.5f;
    while (hz<75) hz*=2;
    if (f->horn_level<1e-4f) f->horn_phase=0;
    f->horn_step=hz/RATE;
    f->horn=fit(seconds,.4f,4)/FRAME;
    f->horn_age=0;
}

static float key_hz(const Song *s, int note) {
    const Tuning *a=&s->tuning;
    double key=note;
    if (degree_mode(a)) key=s->root+degree_cents(a,note-s->root)/100;
    float hz=a->hz*exp2((key-69)/12);
    if (!isfinite(hz) || hz<1) hz=220;
    // A hollow tube speaks in the middle. Fold very low and high notes.
    while (hz>=900) hz*=.5f;
    while (hz<200) hz*=2;
    return hz;
}

static void mode(Foley *f, Knock *k, int i, float hz, float gain, float seconds) {
    k->s[i]=0;
    k->c[i]=1;
    k->turn[i]=turn(hz*between(f,.985f,1.015f));
    k->gain[i]=gain*between(f,.8f,1.2f);
    k->keep[i]=keep(seconds*between(f,.85f,1.15f),RATE);
}

static void fade_voice(const Engine *e, Foley *f, Knock *k, Thunder *a);

// Compare ringing energy only when full. A zero crossing isn't silence,
// and a fresh voice may still be waiting for its very first sample.
static float energy(const Knock *k) {
    float sum=k->tick*k->tick;
    for (int j=0; j<KNOCK_MODES; j++)
        sum+=k->gain[j]*k->gain[j]*(k->s[j]*k->s[j]+k->c[j]*k->c[j]);
    if (k->kind==KNOCK_TUBE) {
        float pipe=0;
        for (int i=0; i<=k->length; i++) pipe+=k->line[i]*k->line[i];
        sum+=pipe/(k->length+1);
    }
    return sum;
}

static Knock *knock_voice(Foley *f) {
    for (int i=0; i<f->knocks; i++) if (!f->knock[i].left) return f->knock+i;
    if (f->knocks<KNOCK_VOICES) return f->knock+f->knocks++;
    Knock *best=NULL;
    float least=0;
    for (int i=0; i<KNOCK_VOICES; i++) {
        Knock *k=f->knock+i;
        if (!k->started) continue;
        float cost=energy(k);
        if (!best || cost<least) { best=k; least=cost; }
    }
    if (best) {
        fade_voice(NULL,f,best,NULL);
        return best;
    }
    // All unheard. Prefer a soft bounce to a first impact.
    best=f->knock;
    for (int i=1; i<KNOCK_VOICES; i++) if (f->knock[i].wait>best->wait) best=f->knock+i;
    return best;
}

// Three ways to hear bamboo on stone.
// Bamboo: the air in the tube, a thump under it and three modes of its wall.
// Tube: a short pipe with one closed end, struck with a burst of noise.
// Stone: a hard clack with a low thud under it, and the tube bounces once.
static void strike(Foley *f, float hz, float force, float pan, int kind, int wait) {
    Knock *k=knock_voice(f);
    *k=(Knock){.kind=kind,.wait=wait,.pan=pan,.glide=1};
    float hard=.35f+.65f*force, loud=.25f+.75f*force;
    if (kind==KNOCK_BAMBOO) {
        mode(f,k,0,hz,.62f*loud,.2f);
        mode(f,k,1,hz*2.71f,.34f*loud*hard,.085f);
        mode(f,k,2,hz*5.15f,.2f*loud*hard,.045f);
        mode(f,k,3,hz*8.3f,.1f*loud*hard*hard,.022f);
        mode(f,k,4,hz*.5f,.22f*loud,.1f);
        k->tick=.5f*loud*hard;
        k->tick_keep=keep(.008f,RATE);
        k->soft=pole(1800+3500*hard);
        k->left=.24f*RATE;
    } else if (kind==KNOCK_TUBE) {
        float length=RATE/(2*hz)-.8f;
        k->length=length;
        k->part=length-k->length;
        k->tick=1.5f*loud;
        k->tick_keep=keep(.012f,RATE);
        k->soft=pole(900+3600*hard);
        k->dull=.955f;
        mode(f,k,0,hz*6.3f,.12f*loud*hard,.03f);
        k->left=.36f*RATE;
    } else {
        mode(f,k,0,hz*.62f,.55f*loud,.12f);
        k->glide=1-.35f/(.05f*RATE);
        mode(f,k,1,hz,.38f*loud,.14f);
        mode(f,k,2,1950,.26f*loud*hard,.05f);
        mode(f,k,3,3180,.22f*loud*hard,.034f);
        mode(f,k,4,4870,.13f*loud*hard,.02f);
        k->tick=.8f*loud*hard;
        k->tick_keep=keep(.004f,RATE);
        k->soft=pole(6500);
        k->left=.2f*RATE;
    }
}

void foley_knock(Engine *e, int t, int note, float force, float pan, int kind) {
    Foley *f=wake(e,t);
    float hz=key_hz(&e->song,note)*between(f,.99f,1.01f);
    strike(f,hz,force,pan,kind,0);
    if (kind==KNOCK_STONE) {
        float again=force*between(f,.12f,.3f), wait=between(f,.055f,.085f);
        strike(f,hz*1.04f,again,pan,kind,wait*RATE);
    }
}

// A bolt is heard from its nearest point to its farthest, and the air takes
// the high part away. Three ways to make it:
// Rolling: noise that swells and sinks at random.
// Bolt: every step of the bolt sends its own clap, delayed by its distance.
// Deep: three low resonances and a falling tone.
// Mixed: near by mostly the bolt, further off it rolls, far away it is deep. One in four is another one.
static int thunder_kind(Foley *f, float km) {
    int usual=km<3 ? THUNDER_BOLT : km<7.5f ? THUNDER_ROLLING : THUNDER_DEEP;
    float x=chance(f);
    return x<.75f ? usual : (usual+(x<.875f ? 1 : 2))%THUNDER_MIXED;
}

void foley_thunder(Engine *e, int t, float force, float km, int kind, const Bolt *b) {
    Foley *f=wake(e,t);
    if (kind==THUNDER_MIXED) kind=thunder_kind(f,km);
    Thunder *a=NULL;
    float least=0;
    for (int i=0; i<THUNDER_VOICES; i++) {
        Thunder *v=f->thunder+i;
        if (!v->left) { a=v; break; }
        if (!v->age) continue;
        float cost=v->crack+(v->attack>0 ? v->gain : v->level);
        if (!a || cost<least) { a=v; least=cost; }
    }
    if (!a) a=f->thunder;
    if (a->age) fade_voice(e,f,NULL,a);
    float near=1-km/STORM_FARTHEST, seconds=1.8f+2.6f*force+.22f*km+between(f,0,.8f);
    *a=(Thunder){.kind=kind,.roll=1,.aim=1};
    a->left=seconds/FRAME;
    a->attack=FRAME/(.002f+.035f*km);
    a->fall=keep(seconds*2.4f,1/FRAME);
    a->fade=FRAME/(.35f*seconds);
    a->gain=(.3f+.7f*force)*(.3f+.7f*near*near)*(kind==THUNDER_BOLT ? .45f+.55f*near : 1);
    a->open=9000*exp2f(-.55f*km)*(.6f+.4f*force);
    if (a->open<240) a->open=240;
    a->shut=190+90*near;
    a->hold=between(f,.05f,.12f)/FRAME;
    a->long_clap=.0016f*(1+.13f*km);
    if (km<4.5f) {
        float close=1-km/4.5f;
        a->cracks=2+(int)(5*close*between(f,.6f,1));
        a->crack_size=.9f*close*(.4f+.6f*force);
        a->crack_keep=keep(.02f+.05f*close,RATE);
    }
    a->sub_step=(kind==THUNDER_ROLLING ? 62 : 74)*between(f,.9f,1.1f)/RATE;
    a->sub_gain=(kind==THUNDER_DEEP ? .55f : .25f)*(.3f+.7f*force)*(.25f+.75f*near);
    a->sub_keep=keep(kind==THUNDER_DEEP ? 1.5f : .7f,1/FRAME);
    if (kind==THUNDER_BOLT && b) {
        // The nearest point is heard first. One kilometre up is three seconds.
        float first=1e9f;
        for (int i=0; i<b->count && i<ARRIVALS; i++) {
            const BoltNode *n=b->node+i;
            float x=km+.4f+.35f*n->x, y=1.05f*(1-n->y);
            a->when[i]=2.9f*sqrtf(x*x+y*y);
            a->much[i]=(.35f+.0065f*n->level)*between(f,.6f,1.1f);
            first=fminf(first,a->when[i]);
            a->arrivals++;
        }
        for (int i=0; i<a->arrivals; i++) a->when[i]-=first;
        for (int i=1; i<a->arrivals; i++) for (int j=i; j && a->when[j]<a->when[j-1]; j--) {
            float x=a->when[j], y=a->much[j];
            a->when[j]=a->when[j-1]; a->much[j]=a->much[j-1];
            a->when[j-1]=x; a->much[j-1]=y;
        }
    }
}

static void clap(Foley *f, Thunder *a, float size) {
    int i=0, most=f->light ? CLAPS/2 : CLAPS;
    while (i<most && a->step[i]) i++;
    if (i==most) return;
    a->clap[i]=1;
    a->step[i]=2/(a->long_clap*between(f,.7f,2.6f)*RATE);
    a->size[i]=chance(f)<.5f ? -size : size;
}

static void thunder_frame(Foley *f, Thunder *a) {
    float time=a->age++*FRAME;
    a->left--;
    if (a->cracks && --a->wait<=0) {
        // The leader's branches: a few sharp cracks before the main one.
        a->cracks--;
        a->crack=fmaxf(a->crack,a->crack_size*(a->cracks ? between(f,.3f,.75f) : 1));
        a->wait=between(f,.006f,.03f)/FRAME;
    }
    if (a->attack>0) { a->env+=a->attack; if (a->env>=1) { a->env=1; a->attack=0; } }
    else a->env*=a->fall;
    if (--a->hold<=0) {
        float x=chance(f);
        a->aim=x*x*1.15f;
        a->hold=between(f,.04f,.19f)/FRAME;
    }
    a->roll+=.055f*(a->aim-a->roll);
    float want=a->gain*a->env*(.22f+.78f*a->roll);
    if (a->kind==THUNDER_BOLT) {
        while (a->next<a->arrivals && a->when[a->next]<=time) clap(f,a,1.6f*a->much[a->next++]);
        // Echoes from hills and clouds, thinner and thinner.
        if (chance(f)<.11f*(.3f+a->env)) clap(f,a,between(f,.2f,.9f));
        want=a->gain*(a->attack>0 ? a->env : .3f*a->env+.7f*a->env*a->env)*(.4f+.6f*a->roll);
    }
    // The last third of the time goes to zero.
    float end=fminf(1,a->left*a->fade);
    want*=end*end;
    a->slope=(want-a->level)/CONTROL;
    a->open+=.0042f*(a->shut-a->open);
    a->sub_gain*=a->sub_keep;
    a->sub_step*=.9994f;
    if (a->crack<1e-5f) a->crack=0;
    if (!a->left) *a=(Thunder){0};
}

// Choices are made one by one. Inside a call the compiler would pick their order,
// and the handheld would play another song than the computer.
static void blip(Foley *f, float hz, float glide, float seconds, float gain, float wide) {
    for (int i=0; i<(f->light ? 3 : BLIPS); i++) if (!f->blip[i].left) {
        int n=seconds*RATE;
        float pan=f->light ? 0 : between(f,-wide,wide);
        int wait=chance(f)*CONTROL;
        f->blip[i]=(Blip){.c=1,.turn=turn(hz),.glide=exp2f(glide/n),.keep=keep(seconds,RATE),.gain=gain,.pan=pan,.wait=wait,.left=n};
        return;
    }
}

// Slow choices, about 750 times a second. Returns false once nothing sounds.
static bool frame(Engine *e, int t) {
    Foley *f=e->foley+t;
    // Nothing may fade into numbers too small for a fast sum.
    if (!f->horn && f->horn_level<1e-4f) f->horn_level=0;
    if (fabsf(f->drift)<1e-6f) f->drift=0;
    while (f->knocks && !f->knock[f->knocks-1].left) f->knocks--;
    for (int i=0; i<f->knocks; i++) {
        Knock *k=f->knock+i;
        if (!k->left) continue;
        if (k->tick<1e-6f) k->tick=0;
        for (int j=0; j<KNOCK_MODES; j++) if (fabsf(k->s[j])+fabsf(k->c[j])<1e-7f) k->s[j]=k->c[j]=0;
    }
    bool any=f->knocks || f->tail_left || f->horn || f->horn_level || f->pour;
    for (int i=0; i<BEDS; i++) {
        if (!f->target[i] && f->level[i]<1e-5f) f->level[i]=f->slope[i]=0;
        else f->slope[i]=(f->target[i]-f->level[i])*(.03f/CONTROL);
        any|=f->level[i] || f->slope[i];
    }
    for (int i=0; i<BLIPS; i++) any|=f->blip[i].left>0;
    for (int i=0; i<THUNDER_VOICES; i++) if (f->thunder[i].left) { any=true; thunder_frame(f,f->thunder+i); }
    if (f->fade_step) {
        f->fade+=f->fade_step;
        if (f->fade>=1) { f->fade=1; f->fade_step=0; }
    }
    if (f->fade<=0 || (!any && fabsf(f->dc)<1e-5f)) {
        // Asleep. The luck stays awake for the next sound.
        uint32_t luck=f->luck, noise=f->noise;
        *f=(Foley){.luck=luck,.noise=noise};
        e->foleys&=~(1<<t);
        return false;
    }
    float gain[2];
    loudness(e,t,gain);
    for (int c=0; c<2; c++) f->gain_slope[c]=(gain[c]-f->gain[c])*(.12f/CONTROL);
    if (f->level[BED_WIND] || f->target[BED_WIND]) {
        // A gust makes the wind louder and higher.
        if (--f->gust_hold<=0) { f->gust_aim=chance(f); f->gust_hold=between(f,.5f,2.4f)/FRAME; }
        f->gust+=.0022f*(f->gust_aim-f->gust);
        f->wind_turn=turn(250*exp2f(1.7f*f->gust+.6f*f->level[BED_WIND]));
    }
    f->open+=.04f*(pole(140*exp2f(5.2f*f->bright))-f->open);
    f->drift+=.02f*(f->sway-f->drift);
    f->pour*=f->pour_keep;
    if (f->pour<1e-3f) f->pour=0;
    // Loud water runs high, a trickle low.
    float water=f->level[BED_STREAM], rain=f->level[BED_RAIN], stones=f->level[BED_PEBBLES], rush=f->pour;
    f->stream_turn=turn(620+500*water+700*rush);
    if (rain>.004f && chance(f)<.12f*rain+.02f) {
        float hz=between(f,1700,6200), length=between(f,.004f,.013f), loud=between(f,.05f,.3f);
        blip(f,hz,0,length,loud*(.25f+.4f*rain),.8f);
    }
    if (water>.004f && chance(f)<.13f*water) {
        float low=chance(f);
        float glide=between(f,.1f,.9f), length=between(f,.02f,.075f), loud=between(f,.05f,.26f);
        blip(f,420+1900*low*low,glide,length,loud*sqrtf(water),.5f);
    }
    if (rush>.02f && chance(f)<.2f*rush) {
        float hz=between(f,260,1100), glide=between(f,.2f,1), length=between(f,.03f,.1f), loud=between(f,.1f,.34f);
        blip(f,hz,glide,length,loud*fminf(1,.3f+rush),.35f);
    }
    if (stones>.004f && chance(f)<.3f*stones) {
        float hz=between(f,1500,4300), length=between(f,.003f,.009f), loud=between(f,.06f,.3f);
        blip(f,hz,0,length,loud*stones,.7f);
    }
    return true;
}

static void rain_bed(Foley *f, Sum *o, int n) {
    float a=.17f, level=f->level[BED_RAIN], *z=f->rain;
    for (int i=0; i<n; i++) {
        z[0]+=a*(o->white[i]-z[0]);
        z[1]+=.5f*(o->white[i]-z[0]-z[1]);
        z[3]+=.42f*(z[1]-z[3]);
        o->mid[i]+=.62f*level*z[3];
        level+=f->slope[BED_RAIN];
    }
    if (f->light) return;
    level=f->level[BED_RAIN];
    for (int i=0; i<n; i++) {
        z[2]+=a*(o->other[i]-z[2]);
        o->side[i]+=.12f*level*(o->other[i]-z[2]);
        level+=f->slope[BED_RAIN];
    }
}

static inline float resonant(float z[2], float x, float g, float q) {
    z[0]+=g*z[1];
    z[1]+=g*(x-z[0]-q*z[1]);
    return z[1];
}

static void wind_bed(Foley *f, Sum *o, int n) {
    float g=f->wind_turn, level=f->level[BED_WIND], loud=.1f+.9f*f->gust;
    for (int i=0; i<n; i++) {
        o->mid[i]+=.3f*level*loud*(.45f*resonant(f->wind[0],o->white[i],g,.22f)+.8f*f->wind[0][0]);
        level+=f->slope[BED_WIND];
    }
    if (f->light) return;
    level=f->level[BED_WIND];
    for (int i=0; i<n; i++) {
        o->side[i]+=.1f*level*loud*resonant(f->wind[1],o->other[i],1.6f*g,.3f);
        level+=f->slope[BED_WIND];
    }
}

static void surf_bed(Foley *f, Sum *o, int n) {
    float a=f->open, level=f->level[BED_SURF], loud=.2f/sqrtf(a+.01f), *z=f->surf;
    for (int i=0; i<n; i++) {
        z[0]+=a*(o->white[i]-z[0]);
        z[1]+=a*(z[0]-z[1]);
        z[2]+=.022f*(z[1]-z[2]); // 170 Hz
        o->low[i]+=loud*level*1.5f*z[2];
        o->mid[i]+=loud*level*(z[1]-z[2]);
        level+=f->slope[BED_SURF];
    }
    if (f->light) return;
    level=f->level[BED_SURF];
    for (int i=0; i<n; i++) {
        z[3]+=a*(o->other[i]-z[3]);
        z[4]+=.045f*(z[3]-z[4]);
        o->side[i]+=.35f*loud*level*(z[3]-z[4]);
        level+=f->slope[BED_SURF];
    }
}

static void wash_bed(Foley *f, Sum *o, int n) {
    float a=.14f, level=f->level[BED_WASH], bright=.2f+.4f*f->bright, *z=f->wash;
    for (int i=0; i<n; i++) {
        z[0]+=a*(o->white[i]-z[0]);
        z[1]+=bright*(o->white[i]-z[0]-z[1]);
        z[3]+=.7f*bright*(z[1]-z[3]);
        o->mid[i]+=.75f*level*z[3];
        level+=f->slope[BED_WASH];
    }
    if (f->light) return;
    level=f->level[BED_WASH];
    for (int i=0; i<n; i++) {
        z[2]+=a*(o->other[i]-z[2]);
        o->side[i]+=.11f*level*(o->other[i]-z[2]);
        level+=f->slope[BED_WASH];
    }
}

static void stream_bed(Foley *f, Sum *o, int n) {
    float g=f->stream_turn, level=f->level[BED_STREAM], rush=.3f*f->pour;
    for (int i=0; i<n; i++) {
        o->mid[i]+=(.05f*level+.2f*rush)*resonant(f->stream[0],o->white[i],g,.8f);
        level+=f->slope[BED_STREAM];
    }
    if (f->light) return;
    level=f->level[BED_STREAM];
    for (int i=0; i<n; i++) {
        o->side[i]+=(.022f*level+.07f*rush)*resonant(f->stream[1],o->other[i],1.3f*g,.9f);
        level+=f->slope[BED_STREAM];
    }
}

static void blip_block(Blip *b, Sum *o, int n) {
    int i=b->wait<n ? b->wait : n;
    b->wait-=i;
    float s=b->s, c=b->c, g=b->turn;
    for (; i<n && b->left; i++,b->left--) {
        s=(s+g*c)*b->keep;
        c=(c-g*s)*b->keep;
        g*=b->glide;
        float x=s*b->gain;
        o->mid[i]+=x;
        o->side[i]+=x*b->pan;
    }
    b->s=s; b->c=c; b->turn=g;
}

static inline void ring_block(Knock *k, Sum *o, int n, bool pipe) {
    int i=k->wait<n ? k->wait : n;
    k->wait-=i;
    if (i==n) return;
    k->started=true;
    int modes=pipe ? 1 : KNOCK_MODES;
    for (; i<n && k->left; i++,k->left--) {
        k->tick*=k->tick_keep;
        k->back+=k->soft*(k->tick*o->white[i]-k->back);
        if (fabsf(k->back)<1e-12f) k->back=0;
        float x=0, tick=k->back;
        for (int j=0; j<modes; j++) {
            k->s[j]=(k->s[j]+k->turn[j]*k->c[j])*k->keep[j];
            k->c[j]=(k->c[j]-k->turn[j]*k->s[j])*k->keep[j];
            x+=k->gain[j]*k->s[j];
        }
        k->turn[0]*=k->glide;
        if (pipe) {
            // The wave comes back upside down from the open end.
            int next=k->at==k->length ? 0 : k->at+1;
            float y=k->line[next]+k->part*(k->line[k->at]-k->line[next]);
            k->gain[1]+=.62f*(y-k->gain[1]);
            k->line[k->at]=tick-k->dull*k->gain[1];
            k->at=next;
            x+=1.35f*y;
        } else x+=tick;
        if (k->left<240) x*=k->left/240.f;
        o->mid[i]+=x;
        o->side[i]+=x*k->pan;
    }
}

static void knock_block(Knock *k, Sum *o, int n) {
    if (k->kind==KNOCK_TUBE) ring_block(k,o,n,true);
    else ring_block(k,o,n,false);
}

static inline float sine(const Engine *e, float turns) {
    float x=turns*SINE_SIZE;
    int i=x;
    x-=i;
    return (1-x)*(float)e->sine[i&(SINE_SIZE-1)]+x*(float)e->sine[(i+1)&(SINE_SIZE-1)];
}

static void thunder_block(const Engine *e, const Foley *f, Thunder *a, Sum *o, int n) {
    static const float ring[3]={.0062f,.0115f,.0205f}; // 47, 88 and 157 Hz
    float g=pole(a->open), loud=.62f/sqrtf(g+.004f), level=a->level, drive=1, wide=f->light ? 0 : .35f;
    // Claps are low already, so a closed filter takes little from them.
    if (a->kind==THUNDER_BOLT) { drive=.14f*loud; loud=1.1f; }
    for (int i=0; i<n; i++) {
        float x=drive*o->white[i];
        if (a->kind==THUNDER_BOLT) for (int j=0; j<CLAPS; j++) if (a->step[j]) {
            x+=a->clap[j]*a->size[j];
            a->clap[j]-=a->step[j];
            if (a->clap[j]< -1) a->step[j]=0;
        }
        a->low[0]+=g*(x-a->low[0]);
        a->low[1]+=g*(a->low[0]-a->low[1]);
        a->low[2]+=.016f*(a->low[1]-a->low[2]); // 120 Hz
        float y=loud*(.55f*a->low[1]+2*a->low[2]);
        if (a->kind==THUNDER_DEEP) {
            y*=.4f;
            for (int j=0; j<3; j++) y+=.55f*resonant(a->band[j],o->white[i],ring[j],.35f);
        }
        a->sub+=a->sub_step;
        if (a->sub>=1) a->sub-=1;
        y+=a->sub_gain*sine(e,a->sub);
        a->crack*=a->crack_keep;
        a->edge+=.16f*(o->white[i]-a->edge);
        o->low[i]+=y*level;
        o->mid[i]+=a->crack*(o->white[i]-a->edge);
        o->side[i]+=wide*a->crack*o->other[i];
        level+=a->slope;
    }
    if (!f->light) {
        level=a->level;
        for (int i=0; i<n; i++) {
            a->side[0]+=g*(o->other[i]-a->side[0]);
            a->side[1]+=.04f*(a->side[0]-a->side[1]); // Nothing below 300 Hz
            o->side[i]+=.4f*loud*level*(a->side[0]-a->side[1]);
            level+=a->slope;
        }
    }
    a->level=level;
}

static void horn_block(const Engine *e, Foley *f, Sum *o, int n) {
    for (int i=0; i<n; i++) {
        // Half a second in, and a grunt at the end when the air runs out.
        float want=f->horn ? 1 : 0;
        f->horn_level+=(f->horn ? .00008f : .00016f)*(want-f->horn_level);
        f->horn_phase+=f->horn_step*(f->horn ? 1 : .86f+.14f*f->horn_level);
        if (f->horn_phase>=1) f->horn_phase-=1;
        float x=0;
        static const float reed[]={.42f,.34f,.28f,.16f,.09f};
        for (int j=0; j<5; j++) x+=reed[j]*sine(e,(j+1)*f->horn_phase);
        o->low[i]+=.42f*f->horn_level*x;
    }
}

// Straight up to a half, then round. It never reaches one.
static inline float soft(float x) {
    float a=fabsf(x);
    if (a<=.5f) return x;
    a=2*a-1;
    a=.5f+.5f*a/(1+a);
    return x<0 ? -a : a;
}

static uint32_t noise(Sum *o, uint32_t x, int n) {
    for (int i=0; i<n; i++) {
        x^=x<<13; x^=x>>17; x^=x<<5;
        o->white[i]=(int16_t)x*(1/32768.f);
        o->other[i]=(int16_t)(x>>16)*(1/32768.f);
    }
    return x;
}

// Render one more control interval without advancing either random stream.
// Several steals, even in one sample, share the same short fade buffer.
static void fade_voice(const Engine *e, Foley *f, Knock *k, Thunder *a) {
    Sum o={0};
    noise(&o,f->noise,CONTROL);
    if (k) knock_block(k,&o,CONTROL);
    else {
        a->slope=0;
        thunder_block(e,f,a,&o,CONTROL);
    }
    float (*old)[3]=f->tail+(CONTROL-f->tail_left);
    for (int i=0; i<CONTROL; i++) {
        float gain=1-i/(float)CONTROL;
        float *v=f->tail[i];
        v[0]=gain*o.low[i]+(i<f->tail_left ? old[i][0] : 0);
        v[1]=gain*o.mid[i]+(i<f->tail_left ? old[i][1] : 0);
        v[2]=gain*o.side[i]+(i<f->tail_left ? old[i][2] : 0);
    }
    f->tail_left=CONTROL;
}

static void span(Engine *e, int t, float out[][2], int n) {
    Foley *f=e->foley+t;
    Sum o;
    memset(&o,0,offsetof(Sum,white));
    f->noise=noise(&o,f->noise,n);
    for (int i=0; i<n && f->tail_left; i++,f->tail_left--) {
        float *v=f->tail[CONTROL-f->tail_left];
        o.low[i]=v[0]; o.mid[i]=v[1]; o.side[i]=v[2];
    }
    if (f->level[BED_RAIN] || f->slope[BED_RAIN]) rain_bed(f,&o,n);
    if (f->level[BED_WIND] || f->slope[BED_WIND]) wind_bed(f,&o,n);
    if (f->level[BED_SURF] || f->slope[BED_SURF]) surf_bed(f,&o,n);
    if (f->level[BED_WASH] || f->slope[BED_WASH]) wash_bed(f,&o,n);
    if (f->level[BED_STREAM] || f->slope[BED_STREAM] || f->pour) stream_bed(f,&o,n);
    for (int i=0; i<BEDS; i++) for (int j=0; j<n; j++) f->level[i]+=f->slope[i];
    for (int i=0; i<BLIPS; i++) if (f->blip[i].left) blip_block(f->blip+i,&o,n);
    for (int i=0; i<f->knocks; i++) if (f->knock[i].left) knock_block(f->knock+i,&o,n);
    for (int i=0; i<THUNDER_VOICES; i++) if (f->thunder[i].left) thunder_block(e,f,f->thunder+i,&o,n);
    if (f->horn || f->horn_level) horn_block(e,f,&o,n);
    for (int i=0; i<n; i++) {
        float mid=o.low[i]+o.mid[i];
        f->dc+=.0024f*(mid-f->dc); // 18 Hz
        mid-=f->dc;
        float side=o.side[i]+.6f*f->drift*o.mid[i];
        // Whatever is panned, its lows stay in the centre. Two poles at 190 Hz.
        f->under[0]+=.025f*(side-f->under[0]);
        side-=f->under[0];
        f->under[1]+=.025f*(side-f->under[1]);
        side-=f->under[1];
        out[i][0]+=soft(mid+side)*f->gain[0];
        out[i][1]+=soft(mid-side)*f->gain[1];
        for (int c=0; c<2; c++) f->gain[c]+=f->gain_slope[c];
    }
}

void foley_block(Engine *e, int t, float out[][2], int n) {
    Foley *f=e->foley+t;
    while (n) {
        if (!f->age) {
            if (!frame(e,t)) return;
            if (f->horn) f->horn--;
        }
        int count=CONTROL-f->age;
        if (count>n) count=n;
        span(e,t,out,count);
        f->age=(f->age+count)%CONTROL;
        out+=count;
        n-=count;
    }
}
