// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>
#include <string.h>

const int amp_min[]={1,30,0,0,0,0,0,0,0}, amp_max[]={100,160,100,100,100,100,100,1,24};
const Amp amp_preset[]={
    {{82,145,25,42,74,32,72,0,15}}, {{72,92,51,58,62,63,57,0,13}},
    {{68,80,44,61,58,70,60,0,13}}, {{14,42,50,54,59,55,43,1,4}},
    {{27,66,47,57,53,68,49,1,9}}, {{61,82,45,60,55,73,62,0,15}},
    {{9,48,50,50,62,53,57,1,1}}, {{46,98,49,51,55,50,53,0,11}},
    {{19,30,57,57,51,61,43,0,4}}
};

enum { BELL_EQ, HIGH_PASS, LOW_PASS, SHELF };
static SectionEQ design(int kind, float hz, float q, float db) {
    float w=6.28318531f*hz/RATE, c=cosf(w), alpha=sinf(w)/ (2*q);
    float a=exp2f(db/12.0412f), d=1+alpha/a;
    if (kind==BELL_EQ)
        return (SectionEQ){(1+alpha*a)/d,-2*c/d,(1-alpha*a)/d,-2*c/d,(1-alpha/a)/d};
    if (kind==SHELF) {
        float x=a+1,y=a-1,z=2*sqrtf(a)*alpha;
        d=x-y*c+z;
        return (SectionEQ){a*(x+y*c+z)/d,-2*a*(y+x*c)/d,a*(x+y*c-z)/d,
                           2*(y-x*c)/d,(x-y*c-z)/d};
    }
    d=1+alpha;
    float sign=kind==LOW_PASS ? 1 : -1, b=(1-sign*c)*.5f/d;
    return (SectionEQ){b,sign*2*b,b,-2*c/d,(1-alpha)/d};
}

// Crossfade complete old and new transfer functions, including their state.
// No time-varying poles. Coalesce fast edits until the previous ramp ends.
static void configure(AmpPath *a, Amp settings) {
    *a=(AmpPath){.settings=settings};
    const uint8_t *p=settings.value;
    if (!p[AMP_DRIVE]) return;
    float v=p[AMP_VOICING]*.01f, drive=p[AMP_DRIVE]*.01f;
    bool open=p[AMP_CAB];
    a->pre=1.4f*exp2f(5*drive);
    a->post=.78f*exp2f(3.6f*drive);
    a->level=.59f*exp2f(-p[AMP_OUTPUT]/6.0206f);
    SectionEQ *f=a->eq;
    f[0]=design(HIGH_PASS,p[AMP_TIGHT],.707f,0);
    f[1]=design(BELL_EQ,110,.81f,.18f*(p[AMP_BASS]-50));
    f[2]=design(BELL_EQ,500+450*v,.72f,.18f*(p[AMP_MID]-50)+(v-.5f)*(v<.5f ? 12 : 10));
    f[3]=design(BELL_EQ,3000,.8f,.18f*(p[AMP_TREBLE]-50));
    f[4]=design(SHELF,4000,.707f,.12f*(p[AMP_PRESENCE]-50));
    f[5]=design(BELL_EQ,100,1.3f,open ? 1 : 4);
    f[6]=design(BELL_EQ,385,1,open ? .8f : -3);
    f[7]=design(BELL_EQ,2850,1.2f,open ? 1 : 3.8f);
    f[8]=design(LOW_PASS,open ? 6800 : 5500,open ? .5412f : .5176f,0);
    f[9]=design(LOW_PASS,open ? 6800 : 5500,open ? 1.3066f : .7071f,0);
    f[10]=open ? (SectionEQ){.b0=1} : design(LOW_PASS,5500,1.9319f,0);
}

static inline float eq(SectionEQ f, float *z, float x) {
    float y=x*f.b0+z[0];
    z[0]=x*f.b1-y*f.a1+z[1];
    z[1]=x*f.b2-y*f.a2;
    return y;
}

static inline float soft(float x) {
    if (x>=3) return 1;
    if (x<=-3) return -1;
    float u=x*x;
    return x*(27+u)/(27+9*u);
}

static inline float valve(const AmpPath *a, AmpChannel *c, float x) {
    float y=soft(a->pre*x+.16f)-soft(.16f);
    y-=c->dc[0];
    c->dc[0]+=.0028f*y;
    return soft(a->post*y-.24f)-soft(-.24f);
}

// Symmetric polyphase half-band FIR. Even phase is a pure delay.
// Total latency of the two FIRs is five 48 kHz samples.
static inline float half(float *z, float x) {
    for (int i=5; i>0; i--) z[i]=z[i-1];
    z[0]=x;
    return .012f*(x+z[5])-.087f*(z[1]+z[4])+.575f*(z[2]+z[3]);
}

static inline float process(AmpPath *a, int ch, float x) {
    if (!a->settings.value[AMP_DRIVE]) return x;
    if (!a->active[ch]) {
        if (!x) return 0;
        a->active[ch]=true;
    }
    AmpChannel *c=a->side+ch;
    x=eq(a->eq[0],c->z[0],x);
    float odd=valve(a,c,half(c->up,x));
    float even=valve(a,c,c->up[2]);
    x=.5f*(half(c->down,odd)+c->even[2]);
    c->even[2]=c->even[1]; c->even[1]=c->even[0]; c->even[0]=even;
    x-=c->dc[1];
    c->dc[1]+=.0026f*x;
    for (int i=1; i<AMP_FILTERS; i++) x=eq(a->eq[i],c->z[i],x);
    return x*a->level;
}

// Compute a centred track once until the first stereo frame, then fork
// the complete filter history. A hard-panned take leaves the other side idle.
static inline void stereo(AmpPath *a, const float *x, float *y) {
    if (!a->stereo && x[0]!=x[1]) {
        a->side[1]=a->side[0];
        a->active[1]=a->active[0];
        a->stereo=true;
    }
    y[0]=process(a,0,x[0]);
    y[1]=a->stereo ? process(a,1,x[1]) : y[0];
}

void amp_block(AmpState *s, Amp settings, float audio[][2], int n) {
    for (int i=0; i<n; i++) {
        float *x=audio[i];
        if (!s->tail) {
            if (!settings.value[AMP_DRIVE]) {
                s->dry=x[0] || x[1];
                continue;
            }
            if (!(x[0] || x[1])) { s->dry=false; continue; }
            configure(s->path,settings);
            s->current=s->fade=0;
            if (s->dry) {
                configure(s->path+1,(Amp){0});
                s->fade=256;
                s->dry=false;
            }
        } else if (!s->fade && memcmp(&s->path[s->current].settings,&settings,sizeof settings)) {
            s->current^=1;
            configure(s->path+s->current,settings);
            s->fade=256;
        }
        if (x[0] || x[1]) s->tail=RATE/5;
        else s->tail--;
        float y[2], old[2];
        stereo(s->path+s->current,x,y);
        if (s->fade) {
            stereo(s->path+(s->current^1),x,old);
            for (int j=0; j<2; j++) y[j]+=(old[j]-y[j])*(s->fade/256.f);
        }
        x[0]=y[0]; x[1]=y[1];
        if (s->fade && !--s->fade && !s->path[s->current].settings.value[AMP_DRIVE]) {
            s->tail=0;
            s->dry=true;
        }
    }
}

// Independent channels occupy the four lanes, so recursive operations
// stay in sample order. Keep the scalar path for short or changing spans.
#if defined(__SSE2__) || defined(__ARM_NEON)
#ifdef __ARM_NEON
#include <arm_neon.h>
typedef float32x4_t Four;
#else
#include <xmmintrin.h>
typedef __m128 Four;
#endif
typedef struct {
    AmpPath *path;
    AmpChannel *side;
    float (*audio)[2];
    int ch;
} Lane;

#define PACK(field) (Four){lane[0].field,lane[1].field,lane[2].field,lane[3].field}
#define STORE(field,v) do { for (int k=0; k<4; k++) lane[k].field=(v)[k]; } while (0)

static inline Four saturate(Four x) {
    // The rational curve evaluates to exactly +/-1 at +/-3.
    Four hi={3,3,3,3}, lo=-hi;
#ifdef __ARM_NEON
    x=vmaxq_f32(lo,vminq_f32(x,hi));
#else
    x=_mm_max_ps(lo,_mm_min_ps(x,hi));
#endif
    Four u=x*x;
    return x*(27.f+u)/(27.f+9.f*u);
}

static inline Four drive(Four pre, Four post, Four *dc, Four x) {
    Four y=saturate(pre*x+.16f)-soft(.16f)-*dc;
    *dc+=.0028f*y;
    return saturate(post*y-.24f)-soft(-.24f);
}

static inline Four phase(Four *z, Four x) {
    Four y=.012f*(x+z[4])-.087f*(z[0]+z[3])+.575f*(z[1]+z[2]);
    for (int j=4; j>0; j--) z[j]=z[j-1];
    z[0]=x;
    return y;
}

typedef struct { Four b0,b1,b2,a1,a2,z0,z1; } BankEQ;

static inline BankEQ load_eq(const Lane lane[4], int j) {
    return (BankEQ){PACK(path->eq[j].b0),PACK(path->eq[j].b1),PACK(path->eq[j].b2),
                    PACK(path->eq[j].a1),PACK(path->eq[j].a2),PACK(side->z[j][0]),PACK(side->z[j][1])};
}

static inline void save_eq(const Lane lane[4], int j, BankEQ f) {
    STORE(side->z[j][0],f.z0);
    STORE(side->z[j][1],f.z1);
}

static inline Four filter(BankEQ *f, Four x) {
    Four y=x*f->b0+f->z0;
    f->z0=x*f->b1-y*f->a1+f->z1;
    f->z1=x*f->b2-y*f->a2;
    return y;
}

static void valves(const Lane lane[4], Four *buf, int n) {
    Four up[5], down[5], even[3];
    for (int k=0; k<5; k++) {
        up[k]=PACK(side->up[k]);
        down[k]=PACK(side->down[k]);
    }
    for (int k=0; k<3; k++) even[k]=PACK(side->even[k]);
    Four pre=PACK(path->pre), post=PACK(path->post);
    Four dc=PACK(side->dc[0]), out=PACK(side->dc[1]);
    for (int i=0; i<n; i++) {
        Four odd=drive(pre,post,&dc,phase(up,buf[i]));
        Four x=.5f*(phase(down,odd)+even[2])-out;
        even[2]=even[1]; even[1]=even[0];
        even[0]=drive(pre,post,&dc,up[2]);
        out+=.0026f*x;
        buf[i]=x;
    }
    for (int h=0; h<5; h++) {
        STORE(side->up[h],up[h]);
        STORE(side->down[h],down[h]);
    }
    for (int h=0; h<3; h++) STORE(side->even[h],even[h]);
    STORE(side->dc[0],dc);
    STORE(side->dc[1],out);
}

static void batch(const Lane lane[4], int n) {
    Four buf[CONTROL];
    float (*a)[2]=lane[0].audio, (*b)[2]=lane[1].audio;
    float (*c)[2]=lane[2].audio, (*d)[2]=lane[3].audio;
    int l=lane[0].ch, m=lane[1].ch, r=lane[2].ch, s=lane[3].ch;
    for (int i=0; i<n; i++) buf[i]=(Four){a[i][l],b[i][m],c[i][r],d[i][s]};

    BankEQ tight=load_eq(lane,0);
    for (int i=0; i<n; i++) buf[i]=filter(&tight,buf[i]);
    save_eq(lane,0,tight);
    valves(lane,buf,n);

    // Two sections per pass interleave independent feedback updates
    // without changing the rounding order of either section.
    _Static_assert(AMP_FILTERS%2==1,"Paired EQ after Tight");
    for (int j=1; j<AMP_FILTERS; j+=2) {
        BankEQ first=load_eq(lane,j), second=load_eq(lane,j+1);
        for (int i=0; i<n; i++) buf[i]=filter(&second,filter(&first,buf[i]));
        save_eq(lane,j,first);
        save_eq(lane,j+1,second);
    }
    Four level=PACK(path->level);
    for (int i=0; i<n; i++) {
        Four x=buf[i]*level;
        a[i][l]=x[0]; b[i][m]=x[1]; c[i][r]=x[2]; d[i][s]=x[3];
    }
}
#undef PACK
#undef STORE
#endif

void amp_tracks(Engine *e, float stem[][CONTROL][2], int n, unsigned mask) {
#if defined(__SSE2__) || defined(__ARM_NEON)
    Lane lane[4];
    int used=0, mono=0;
#endif
    for (int t=0; t<TRACKS; t++) {
        if (!(mask&(1u<<t))) continue;
        AmpState *s=e->amp+t;
        Amp settings=e->song.amp[t];
        float (*x)[2]=stem[t];
        if (!s->tail && !settings.value[AMP_DRIVE]) {
            s->dry=x[n-1][0] || x[n-1][1];
            continue;
        }
#if defined(__SSE2__) || defined(__ARM_NEON)
        AmpPath *p=s->path+s->current;
        if (n>=16 && s->tail>n && !s->fade && !memcmp(&p->settings,&settings,sizeof settings)) {
            int diff=0;
            if (!p->stereo) for (int i=0; i<n; i++) diff|=x[i][0]!=x[i][1];
            else if (!p->active[0] || !p->active[1]) {
                // Hard pan. Wake a newly audible side at its exact first sample.
                int idle=p->active[0] ? 1 : 0;
                for (int i=0; i<n; i++) diff|=x[i][idle]!=0;
            }
            if (!diff) {
                int end=n;
                while (end && !x[end-1][0] && !x[end-1][1]) end--;
                s->tail=(end ? RATE/5 : s->tail)-(n-end);
                if (!p->stereo) mono|=1<<t;
                for (int ch=0; ch<=p->stereo; ch++) {
                    if (!p->active[ch]) continue;
                    lane[used++]=(Lane){p,p->side+ch,x,ch};
                    if (used==4) {
                        batch(lane,n);
                        used=0;
                    }
                }
                continue;
            }
        }
#endif
        amp_block(s,settings,x,n);
    }
#if defined(__SSE2__) || defined(__ARM_NEON)
    if (used>=2) {
        // Spare lanes duplicate the last channel, including its writeback.
        for (int k=used; k<4; k++) lane[k]=lane[used-1];
        batch(lane,n);
    } else if (used) {
        Lane v=lane[0];
        for (int i=0; i<n; i++) v.audio[i][v.ch]=process(v.path,v.ch,v.audio[i][v.ch]);
    }
    for (int t=0; t<TRACKS; t++) if (mono&(1<<t))
        for (int i=0; i<n; i++) stem[t][i][1]=stem[t][i][0];
#endif
}
