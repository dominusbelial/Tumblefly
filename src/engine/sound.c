// SPDX-License-Identifier: GPL-3.0-or-later
#include "sound.h"
#include <math.h>

#define TAU 6.283185307179586
#define TURN 4294967296.0

static float noise(Voice *v) {
    v->noise^=v->noise<<13;
    v->noise^=v->noise>>17;
    v->noise^=v->noise<<5;
    return (v->noise&65535)/32767.5f-1;
}

static float unit(float x) { return x<0 ? 0 : x>1 ? 1 : x; }
static float clean(float x) { return fabsf(x)<1e-18f ? 0 : x; }

// Successive snapshots of a Fourier sum, from one to 64 partials.
// Keep the same fundamental phase across both spectral dimensions.
void sound_tables(Engine *e) {
    for (int i=0; i<TABLE; i++) {
        double sum[WAVES]={0};
        for (int h=1, m=0; m<MIPS; m++) {
            for (; h<=(1<<m); h++) {
                double x=sin(TAU*i*h/TABLE);
                if (h==1) sum[0]=x;
                sum[1]+=x*(h==1 ? .75 : h==2 ? .34 : h==3 ? .16 : 0);
                if (h&1) sum[2]+=.88*x/h;
                sum[3]+=.54*x/h;
                sum[4]+=x*(h==1 ? .58 : h==5 ? .27 : h==8 ? .18 : h==13 ? .12 : 0);
            }
            for (int w=0; w<WAVES; w++) e->table[m][w][i]=sum[w];
        }
    }
    for (int m=0; m<MIPS; m++) for (int w=0; w<WAVES; w++)
        e->table[m][w][TABLE]=e->table[m][w][0];
}

static inline float lookup(const float *wave, uint32_t phase) {
    _Static_assert(TABLE==512,"Use the high nine phase bits");
    unsigned i=phase>>23;
    float frac=(phase&0x7fffff)*(1.f/8388608);
    return wave[i]+frac*(wave[i+1]-wave[i]);
}

static int mip(double pitch) {
    int m=0;
    while (m<MIPS-1 && pitch*(2<<m)<0.46) m++;
    return m;
}

// Extended Karplus-Strong. Solve the phase of both allpasses at the
// fundamental, so changing the dispersion does not detune the string.
static void string_control(Voice *v, const float *mod, double pitch, bool init) {
    StringVoice *s=&v->string;
    const int *p=v->patch.param;
    if (init) s->divider=pitch<1./1900 ? 4 : 1;
    pitch=fmin(.29,fmax(1./(STRING_SIZE-2),pitch*s->divider));
    float bright=unit(p[BRIGHTNESS]*.01f+mod[MOD_BRIGHT]);
    float damp=unit(p[DAMPING]*.01f+mod[MOD_DAMP]);
    // Reduce the symmetric lowpass loss for short strings.
    s->blur=(.009f+.21f*(1-bright))/(1+120000*pitch*pitch);
    s->gain=expf(-(.65f+12*damp*damp)*s->divider/(RATE*pitch));
    if (pitch==s->pitch) return;
    s->pitch=pitch;
    double w=TAU*pitch, t=tan(w*.5);
    // The first section progressively stretches the upper modes.
    double spread=1+(.05*p[STRETCH])/(1+1000*pitch*pitch);
    s->dispersion=(1-spread)/(1+spread);
    double delay=1/pitch-2*atan(spread*t)/w;
    // Keep the fractional section away from its marginal zero-delay pole.
    s->delay=(int)(delay-.5);
    double f=tan(.5*w*(delay-s->delay))/t;
    s->fraction=(1-f)/(1+f);
    if (!init) return;
    // Displacement at the pick point plus a comb-filtered burst of noise.
    int n=s->delay+2;
    float pick=.045f+.00455f*p[PICK], burst[STRING_SIZE];
    int offset=1+(int)(pick*(n-1));
    for (int i=0; i<n; i++) burst[i]=noise(v);
    float mean=0;
    for (int i=0; i<n; i++) {
        float u=(float)i/n, x=u<pick ? u/pick : (1-u)/(1-pick);
        s->line[i]=1.38f*x+bright*.22f*(burst[i]-burst[(i+offset)%n]);
        mean+=s->line[i];
    }
    for (int i=0; i<n; i++) s->line[i]-=mean/n;
    s->write=n;
}

static inline float allpass(float x, float a, float *z) {
    float y=a*x+*z;
    *z=clean(x-a*y);
    return y;
}

static float pluck(StringVoice *s) {
    if (!s->sub) {
        int mask=STRING_SIZE-1, i=s->write-s->delay;
        float x=s->line[i&mask];
        x+=s->blur*(s->line[(i-1)&mask]+s->line[(i+1)&mask]-2*x);
        x=allpass(x,s->dispersion,s->z);
        x=allpass(x,s->fraction,s->z+1);
        s->prev=s->next;
        s->next=clean(fmaxf(-1.5f,fminf(1.5f,x*s->gain)));
        s->line[s->write&mask]=s->next;
        s->write=(s->write+1)&mask;
        s->sub=s->divider;
    }
    return s->next+(s->prev-s->next)*((float)--s->sub/s->divider);
}

// A struck impulse sets the initial velocity of four damped complex
// resonators. Changing pitch rotates the existing state without resetting it.
static void modes_control(Voice *v, double pitch, bool init) {
    Modes *b=&v->modes;
    const int *p=v->patch.param;
    static const float ratio[][4]={{1,4,9.92f,15.8f},{1,3,6.08f,10.2f},
                                     {1,2.71f,5.14f,8.56f},{1,2.01f,2.41f,4.18f}};
    static const float loss[]={2.4f,1.4f,1,.8f};
    if (pitch==b->pitch) return;
    b->pitch=pitch;
    for (int i=0; i<4; i++) {
        double freq=pitch*ratio[p[MATERIAL]][i];
        if (init) {
            float rate=loss[p[MATERIAL]]*(1+i*.92f)/(.055f+.009f*p[RING]);
            b->decay[i]=expf(-rate/RATE);
            b->x[i]=i==0 ? .66f : .42f/i;
        }
        b->c[i]=cos(TAU*freq)*b->decay[i];
        b->s[i]=sin(TAU*freq)*b->decay[i];
        b->weight[i]=unit((.49-freq)*20);
    }
}

static float mallet(Voice *v) {
    Modes *b=&v->modes;
    float sum=0;
    for (int i=0; i<4; i++) {
        float x=b->x[i], y=b->y[i];
        b->x[i]=clean(x*b->c[i]-y*b->s[i]);
        b->y[i]=clean(x*b->s[i]+y*b->c[i]);
        sum+=b->y[i]*b->weight[i]*(i ? v->color : 1);
    }
    return sum;
}

static void drum_start(Voice *v) {
    DrumVoice *d=&v->drum;
    const int *p=v->patch.param;
    static const float seconds[]={.55f,.24f,.055f,.46f,.44f,.23f,.09f,.35f};
    d->level=d->transient=1;
    d->bend=p[SWEEP]*.01f;
    d->loss=expf(-6/(RATE*seconds[p[DRUM_MODEL]]*(.18f+.02f*p[LENGTH])));
}

static float drum(const float *sine, Voice *v) {
    DrumVoice *d=&v->drum;
    if (!d->level) return 0;
    const int *p=v->patch.param;
    int model=p[DRUM_MODEL];
    float n=noise(v), body=d->body;
    float pitch=v->increment;
    float hp=n-d->prev;
    d->prev+=unit(pitch*60+.05f)*hp;
    float ratio=1, second=1.53f;
    switch (model) {
    case KICK: ratio=.21f+1.2f*d->bend; break;
    case SNARE: ratio=.68f+.42f*d->bend; break;
    case TOM: ratio=.46f+.38f*d->bend; break;
    case RIM: ratio=2.85f; second=1.82f; break;
    case COWBELL: ratio=2.1f; second=1.476f; break;
    default: ratio=4.3f; second=1.38f; break;
    }
    uint32_t step=(uint32_t)(TURN*fminf(.29f,pitch*ratio));
    d->phase+=step;
    d->second+=(uint32_t)(step*(double)second);
    float a=lookup(sine,d->phase), b=lookup(sine,d->second);
    float x;
    switch (model) {
    case KICK: x=a*(.74f+.26f*body); break;
    case TOM: x=.74f*a+.32f*body*b; break;
    case SNARE: x=body*(.66f*a+.3f*b)+(1.12f-body)*hp; break;
    case CLAP:
        if (d->age==520 || d->age==1050 || d->age==1710) d->transient=1;
        x=(.44f+.56f*d->transient)*(.68f*hp+.65f*body*d->prev);
        break;
    case CLOSED_HAT: case OPEN_HAT: x=.52f*hp+.47f*body*a*b; break;
    default: x=.58f*a+.48f*b*body; break;
    }
    x+=d->transient*p[CLICK]*.006f*n;
    d->transient=clean(d->transient*.992f);
    d->bend=clean(d->bend*(model==TOM ? .9994f : .9978f));
    d->age++;
    float drive=4*v->color;
    x*=d->level*(1+drive);
    d->level*=d->loss;
    if (d->level<1e-7f) d->level=0;
    return x/(1+drive*.22f*fabsf(x));
}

void sound_control(Voice *v, const float *mod, double pitch, bool init) {
    const int *p=v->patch.param;
    float color=0;
    switch (p[TYPE]) {
    case PLUCK: string_control(v,mod,pitch,init); return;
    case DRUM:
        if (init) drum_start(v);
        color=unit(.01f*p[DRIVE]+mod[MOD_DRIVE]);
        v->drum.body=unit(.01f*p[BODY]+mod[MOD_BODY]);
        break;
    case WAVETABLE:
        color=unit(.01f*p[POSITION]+mod[MOD_POSITION])*(WAVES-1);
        v->saw.mip=mip(pitch);
        break;
    case SUPERSAW:
        v->saw.mip=mip(pitch*1.025);
        v->saw.detune=.022f*unit(.01f*p[DETUNE]+mod[MOD_DETUNE]);
        v->saw.width=.01f*p[STEREO];
        color=unit(.01f*p[SAW_MIX]+mod[MOD_SAW_MIX]);
        if (init) for (int i=1; i<p[UNISON]; i++) v->saw.phase[i]=i*0x9e3779b9u;
        break;
    case ORGAN: {
        const int h[]={1,2,3,4,6};
        float sum=0;
        for (int i=0; i<5; i++) {
            v->organ.bar[i]=p[BAR1+i]*unit((.49-pitch*h[i])*20);
            sum+=v->organ.bar[i];
        }
        for (int i=0; i<5; i++) v->organ.bar[i]*=1.25f/fmaxf(115,sum);
        if (init) v->organ.click=p[KEY_CLICK]*.003f;
        color=unit(.01f*p[ROTARY]+mod[MOD_ROTARY]);
        break;
    }
    case GRANULAR:
        color=unit(.01f*p[GRAIN_POS]+mod[MOD_GRAIN_POS]);
        v->cloud.density=1+(GRAINS-1)*unit(.01f*p[GRAIN_DENSITY]+mod[MOD_DENSITY]);
        v->cloud.speed=1.f/(p[GRAIN_MS]*(RATE/1000));
        if (init) v->cloud.clock=1;
        break;
    case MALLET:
        modes_control(v,pitch,init);
        color=unit(.01f*p[HARDNESS]+mod[MOD_HARDNESS]);
        break;
    }
    if (init) v->color=color;
    else v->color_step=(color-v->color)/CONTROL;
}

static void supersaw(const float *wave, Voice *v, uint32_t inc, float *out) {
    SawBank *b=&v->saw;
    int n=v->patch.param[UNISON];
    float a=lookup(wave,b->phase[0]);
    b->phase[0]+=inc;
    float l=0,r=0;
    static const float offset[]={0,-.23f,.23f,.56f,-.56f,-1,1};
    for (int i=1; i<n; i++) {
        float x=lookup(wave,b->phase[i]);
        b->phase[i]+=inc+(int)(inc*b->detune*offset[i]);
        if (i&1) l+=x; else r+=x;
    }
    float mix=n>1 ? v->color*.82f : 0;
    float center=a*(1-mix), side=mix*2.f/n, cross=1-b->width;
    out[0]=center+side*(l+cross*r);
    out[1]=center+side*(r+cross*l);
}

// Each grain starts near a chosen point in the source and reads forward
// independently. Bound the working set even at the highest overlap.
static int granular(const Bank *bank, Voice *v, float *out) {
    const int *p=v->patch.param;
    const Sample *s=bank ? &bank->slot[p[SLOT]] : NULL;
    if (!s || !s->frames) { v->stage=IDLE; return 0; }
    Cloud *g=&v->cloud;
    if (g->clock>=1) {
        int i=g->next;
        double last=fmax(0,s->frames-1-v->increment/g->speed);
        g->position[i]=unit(v->color+noise(v)*.01f*p[SPRAY])*last;
        g->window[i]=g->speed;
        g->next=(i+1)%GRAINS;
        g->clock-=1;
    }
    g->clock+=g->speed*g->density;
    for (int i=0; i<GRAINS; i++) if (g->window[i]>0) {
        float t=g->window[i], w=2.2f*t*(1-t);
        int j=g->position[i];
        float frac=g->position[i]-j;
        int a=j*s->channels, b=j+1<s->frames ? a+s->channels : 0;
        for (int c=0; c<s->channels; c++) {
            int x=s->pcm[a+c];
            out[c]+=w*(x+frac*(s->pcm[b+c]-x));
        }
        g->position[i]+=v->increment;
        if (g->position[i]>=s->frames) g->position[i]=fmod(g->position[i],s->frames);
        g->window[i]=t+g->speed>=1 ? 0 : t+g->speed;
    }
    out[0]/=32768; out[1]/=32768;
    return s->channels;
}

int sound_frame(const Engine *e, Voice *v, float *out) {
    const float *sine=e->table[0][0];
    int type=v->patch.param[TYPE];
    if (type==PLUCK) { out[0]=pluck(&v->string); return 1; }
    v->color+=v->color_step;
    if (type==GRANULAR) return granular(e->bank,v,out);
    if (type==MALLET) { out[0]=mallet(v); return 1; }
    if (type==DRUM) { out[0]=drum(sine,v); return 1; }
    uint32_t inc=(uint32_t)(TURN*(v->increment>.48 ? .48 : v->increment));
    if (type==SUPERSAW) {
        supersaw(e->table[v->saw.mip][3],v,inc,out);
        return 2;
    }
    if (type==ORGAN) {
        uint32_t x=v->organ.phase;
        v->organ.phase+=inc;
        const float *b=v->organ.bar;
        float a=b[0]*lookup(sine,x)+b[1]*lookup(sine,2*x)+b[2]*lookup(sine,3*x)
               +b[3]*lookup(sine,4*x)+b[4]*lookup(sine,6*x);
        if (v->organ.click>1e-7f) {
            a+=v->organ.click*noise(v);
            v->organ.click*=.988f;
        }
        v->organ.rotor+=(uint32_t)((.75f+5*v->color)*(TURN/RATE));
        float pan=.43f*v->color*lookup(sine,v->organ.rotor);
        out[0]=a*(1+pan); out[1]=a*(1-pan);
        return 2;
    }
    uint32_t x=v->saw.phase[0];
    v->saw.phase[0]+=inc;
    int i=v->color<=0 ? 0 : v->color>=WAVES-1 ? WAVES-2 : (int)v->color;
    const float (*waves)[TABLE+1]=e->table[v->saw.mip];
    float a=lookup(waves[i],x), b=lookup(waves[i+1],x);
    out[0]=a+(b-a)*unit(v->color-i);
    return 1;
}
