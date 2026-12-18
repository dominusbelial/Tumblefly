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
    if (v->patch.piece.amount) {
        // Symmetric loss has no group delay. Keep the first excitation intact.
        float palm=.01f*v->patch.piece.amount;
        s->blur+=palm*(.244f-s->blur);
        s->gain*=expf(-20*palm*palm*s->divider/(RATE*pitch));
    }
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
        s->line[i]=1.38f*x+bright*.22f*(burst[i]-burst[i+offset<n ? i+offset : i+offset-n]);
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
        x*=s->gain;
        s->next=clean(x>1.5f ? 1.5f : x< -1.5f ? -1.5f : x);
        s->line[s->write&mask]=s->next;
        s->write=(s->write+1)&mask;
        s->sub=s->divider;
    }
    return s->next+(s->prev-s->next)*(--s->sub*.25f); // divider is 1 (sub=0) or 4
}

// A stopped string in two spectral bands. The difference between
// displaced saws cancels modes with a node at the pick. Its high partials
// die faster than the fundamental. Both choirs fit in one Pluck voice.
static void keyboard_control(Voice *v, const float *mod, double pitch, bool init) {
    const int *p=v->patch.param;
    Piece stop=v->patch.piece;
    struct Keyboard *k=&v->keyboard;
    bool tangent=stop.variant>=TANGENT;
    float palm=.01f*stop.amount, touch=.01f*v->level;
    k->mip[0]=mip(pitch*1.01);
    k->mip[1]=mip(pitch*(stop.variant==OCTAVE_QUILL ? 2 : 1.01));
    float damp=unit(.01f*p[DAMPING]+mod[MOD_DAMP]);
    k->decay=expf(-(.55f+3*damp+19*palm*palm+36*pitch)/RATE);
    k->loss=expf(-((tangent ? 12 : 4)+35*palm+110*pitch)/RATE);
    k->bright=unit(.01f*p[BRIGHTNESS]+(tangent ? 0 : mod[MOD_BRIGHT]))*(1-.7f*palm);
    if (tangent) k->bright*=touch*touch;
    if (!init) return;
    k->ring=k->edge=1;
    k->delay=144;
    float pick=.045f+.00455f*p[PICK];
    k->pick[0]=(uint32_t)(TURN*pick);
    k->pick[1]=(uint32_t)(TURN*pick*(stop.variant==DOUBLE_QUILL ? 1.45 : .68));
}

static float choir(const Engine *e, struct Keyboard *k, int i, double pitch, bool tangent) {
    uint32_t p=k->phase[i];
    const float *saw=e->table[k->mip[i]][3];
    k->phase[i]+=(uint32_t)(TURN*fmin(.46,pitch));
    float wire=lookup(saw,p)-lookup(saw,p+k->pick[i]);
    // Brass contact fixes the speaking endpoint throughout sustain.
    // The narrow impact pulse leaves a weak fifth partial in the tail.
    float tone=lookup(e->table[0][0],p);
    if (tangent && k->mip[i]>=3) tone+=.14f*lookup(e->table[0][0],5*p);
    float edge=(tangent ? .07f : .23f)+k->edge;
    return .46f*tone+wire*edge*k->bright*(i ? .39f : .33f);
}

static float keyboard(const Engine *e, Voice *v) {
    struct Keyboard *k=&v->keyboard;
    int stop=v->patch.piece.variant;
    bool tangent=stop>=TANGENT;
    double pitch=v->increment;
    if (tangent) {
        // Press into the string. Start at rest, rise with pressure and
        // oscillate about the raised pitch, never more than 14 cents up.
        k->tap+=.001f*(k->pressure-k->tap);
        k->vibrato+=492132;
        pitch*=1+k->tap*(.00231+.00576*lookup(e->table[0][0],k->vibrato));
    }
    float x=choir(e,k,0,pitch,tangent);
    if (stop==DOUBLE_QUILL || stop==OCTAVE_QUILL) {
        bool octave=stop==OCTAVE_QUILL;
        if (k->delay) k->delay--;
        else x+=(octave ? .46f : .74f)*choir(e,k,1,pitch*(octave ? 2 : 1.00231316),false);
        x*=octave ? .9f : .81f;
    }
    x*=k->ring;
    k->ring=clean(k->ring*k->decay);
    k->edge=clean(k->edge*k->loss);
    if (v->stage==TAIL) {
        k->ring*=tangent ? .992f : .998f;
        if (!tangent) {
            float click=unit(1-v->age/135.f), thunk=unit(1-v->age/1400.f);
            x+=.072f*click*click*noise(v)+.045f*thunk*thunk*lookup(e->table[0][0],v->age*13869165u);
        }
    }
    k->board=clean(k->board+.035f*(x-k->board));
    return x+.22f*k->board;
}

// Free strings use the two keyboard phases without jack or tangent contact.
// Split is the first paired MIDI key. A low single course rings longer.
static inline bool triple_course(const Voice *v) {
    // Two low pairs below E4 on the 16-wire Andina. As with Tiple,
    // a single fretted note carries no explicit string assignment.
    int fret=v->patch.fret;
    return fret==FRET_TIPLE || fret==FRET_REQUINTO || (fret==FRET_ANDINA && v->note>=64);
}

static void struck_control(Voice *v, const float *mod, double pitch, bool init) {
    struct Keyboard *k=&v->keyboard;
    const uint8_t *p=v->patch.orch.value;
    bool piano=v->patch.orch.model==ORCH_HAMMER;
    bool pair=piano ? p[HAMMER_UNISON] && v->note>=36 : p[COURSE] && v->note>=p[COURSE_SPLIT];
    float touch=.01f*v->level, high=unit((v->note-28)/75.f);
    float palm=piano ? 0 : .01f*p[PALM], hard=piano ? .01f*p[HAMMER] : .86f;
    float damp=unit((piano ? .01f*p[HAMMER_DAMP] : 1-.01f*p[COURSE_RING])+mod[MOD_DAMP]);
    float rate=piano ? .42f+2.7f*damp+2.4f*high*high :
        (.52f+3.7f*damp+1.6f*high)*(pair ? 1 : .64f)+15*palm*palm;
    k->decay=expf(-rate/RATE);
    k->second_decay=expf(-1.18f*rate/RATE);
    k->loss=expf(-(3+7*damp+12*high+30*palm)/RATE);
    k->bright=unit(hard*(piano ? .12f+.88f*touch*touch : .55f+.45f*touch)+mod[MOD_BRIGHT])*(1-.8f*palm);
    k->mip[0]=k->mip[1]=mip(1.006*fmax(v->increment,pitch));
    if (v->patch.fret==FRET_TIPLE && v->string_index<3)
        k->mip[1]=mip(2.09*fmax(v->increment,pitch));
    if (!init) return;
    k->edge=1;
    k->ring=piano || pair ? 1 : 1.24f+.55f*unit((52-v->note)/16.f);
    k->second=pair ? (piano ? .42f : .63f) : 0;
    k->detune=1+.000056f*p[piano ? HAMMER_UNISON : COURSE];
    k->onset=piano ? 1 : 0;
    k->delay=piano ? 0 : k->upstroke ? 78 : 138;
    float pick=piano ? .105f : (.045f+.00445f*p[COURSE_PICK])*(k->upstroke ? 1.15f : 1);
    k->pick[0]=(uint32_t)(TURN*pick);
    k->pick[1]=(uint32_t)(TURN*pick*.84);
    if (triple_course(v)) {
        k->delay/=3;
        k->pick[2]=(uint32_t)(TURN*pick*1.09);
    }
    k->impact=(piano ? .13f : k->upstroke ? .22f : .17f)*touch*hard;
    k->board_rate=piano ? .55f-.0048f*p[BOARD] : .42f;
    // Stretch the third partial, preserving the exact fundamental.
    k->stiffness=3+.006f+.048f*high*high;
}

static float struck(const Engine *e, Voice *v) {
    struct Keyboard *k=&v->keyboard;
    bool piano=v->patch.orch.model==ORCH_HAMMER;
    double pitch=v->increment>.46 ? .46 : v->increment;
    const float *sine=e->table[0][0], *saw=e->table[k->mip[0]][3];
    float x=0, edge=k->bright*(.12f+k->edge);
    bool triple=triple_course(v);
    pitch*=1+.036*v->pull*v->pull;
    for (int i=0; i<(triple ? 3 : 2); i++) {
        if (i && !k->second) break;
        uint32_t p=k->phase[i];
        double factor=i ? k->detune : 1;
        if (triple && i) {
            saw=e->table[k->mip[1]][3];
            if (i==2) factor=2-k->detune;
            if (v->patch.fret==FRET_TIPLE && v->string_index<3 && pitch<.225) factor*=2;
        }
        k->phase[i]+=(uint32_t)(TURN*pitch*factor);
        if (i==1 && k->onset<1) {
            if (k->delay) { k->delay--; break; }
            k->onset+=1.f/64;
        }
        float wire=lookup(saw,p)-lookup(saw,p+k->pick[i]);
        x+=(.54f*lookup(sine,p)+.4f*edge*wire)*(i ? k->onset*k->second : k->ring);
    }
    if (piano && k->mip[0]>=2) {
        x+=.22f*edge*k->ring*lookup(sine,k->partial);
        k->partial+=(uint32_t)(TURN*pitch*k->stiffness);
    }
    if (k->second) {
        x*=piano ? .87f : triple ? .69f : .78f;
        k->second=clean(k->second*k->second_decay);
    }
    if (k->impact>1e-6f) {
        x+=noise(v)*k->impact;
        k->impact*=piano ? .994f : .987f;
    }
    k->ring=clean(k->ring*k->decay);
    k->edge=clean(k->edge*k->loss);
    k->board=clean(k->board+k->board_rate*(x-k->board));
    return .27f*x+.86f*k->board;
}

// A struck impulse sets the initial velocity of four damped complex
// resonators. Changing pitch rotates the existing state without resetting it.
static void modes_control(Voice *v, double pitch, bool init) {
    Modes *b=&v->modes;
    const int *p=v->patch.param;
    static const float ratio[][4]={{1,4,9.92f,15.8f},{1,3,6.08f,10.2f},
                                     {1,2.71f,5.14f,8.56f},{1,2.01f,2.41f,4.18f}};
    static const float loss[]={2.4f,1.4f,1,.8f};
    // Circular membrane modes (relative zeros of the Bessel functions).
    static const float skin[]={1,1.5933f,2.1355f,2.2954f};
    bool drum=p[TYPE]==MEMBRANE;
    bool kettle=v->patch.orch.model==ORCH_KETTLE;
    if (kettle) pitch=fmin(.43,pitch);
    else if (drum) pitch=fmin(.43,pitch*(.38+.0124*p[TENSION]));
    if (pitch==b->pitch) return;
    b->pitch=pitch;
    for (int i=0; i<4; i++) {
        double freq=pitch*(kettle ? 1+.5*i : drum ? skin[i] : ratio[p[MATERIAL]][i]);
        if (init) {
            float rate=loss[p[MATERIAL]]*(1+i*.92f)/(.055f+.009f*p[RING]);
            if (drum) rate=(2.5f+.005f*p[SKIN_DAMP]*p[SKIN_DAMP])*(1+.65f*i);
            if (kettle) rate=(1.28f+.004f*p[SKIN_DAMP]*p[SKIN_DAMP])*(1+i*(.75f+.3f*i));
            b->decay[i]=expf(-rate/RATE);
            b->x[i]=i==0 ? .66f : .42f/i;
            if (kettle) {
                // More low-register weight, with the fifth carrying on small speakers.
                float low=unit((.0054-pitch)*260);
                b->x[i]=(i ? .57f/i : .66f)*(1+.67f*low);
            }
        }
        b->c[i]=cos(TAU*freq)*b->decay[i];
        b->s[i]=sin(TAU*freq)*b->decay[i];
        b->weight[i]=unit((.49-freq)*20);
    }
}

static float ring_modes(Modes *b, float color) {
    float sum=0;
    for (int i=0; i<4; i++) {
        float x=b->x[i], y=b->y[i];
        b->x[i]=clean(x*b->c[i]-y*b->s[i]);
        b->y[i]=clean(x*b->s[i]+y*b->c[i]);
        sum+=b->y[i]*b->weight[i]*(i ? color : 1);
    }
    return sum;
}

static void drum_start(Voice *v) {
    DrumVoice *d=&v->drum;
    const int *p=v->patch.param;
    static const float seconds[]={.55f,.24f,.055f,.46f,.44f,.23f,.09f,.35f};
    Piece piece=v->patch.piece;
    d->level=d->transient=1;
    if (piece.variant) {
        // Inharmonic plate modes. Strike-dependent initial velocities and
        // tiny detunes avoid phase-locked wash without touching song RNG.
        static const float hz[]={0,720,610,960,480,1150,850};
        static const float length[]={0,1.5f,1.15f,1,.8f,.35f,.105f};
        static const float ratios[]={1,1.417f,1.91f,2.367f,3.05f,4.23f,5.58f,7.31f};
        int k=piece.variant;
        v->noise^=(uint32_t)v->serial*0x9e3779b9u;
        float base=hz[k]*(1.45f-.009f*piece.detail);
        for (int i=0; i<8; i++) {
            d->omega[i]=base*ratios[i]*(1+.007f*noise(v))/261.626f;
            d->velocity[i]=(.8f+.2f*noise(v))*(i&1 ? -1 : 1);
        }
        d->loss=expf(-6/(RATE*length[k]*(.25f+.015f*p[LENGTH])));
        d->high=d->slow=1;
        d->bend=.001f*p[SWEEP];
        return;
    }
    d->bend=p[SWEEP]*.01f;
    d->loss=expf(-6/(RATE*seconds[p[DRUM_MODEL]]*(.18f+.02f*p[LENGTH])));
}

static float plate(Voice *v, float n) {
    DrumVoice *d=&v->drum;
    Piece p=v->patch.piece;
    const int *a=v->patch.param;
    bool ride=p.variant==RIDE_BOW || p.variant==RIDE_BELL;
    float brightness=.01f*p.amount, pitch=v->increment*(1+d->bend);
    float low=0, high=0;
    // Coupled-form resonators. Bound the rotation below Nyquist, then
    // use independent envelopes for the upper cluster and the bloom.
    for (int i=0; i<8; i++) {
        float w=pitch*d->omega[i];
        w=w>.38f ? .38f : w;
        float z=w*w;
        float g=w*(6.2831853f+z*(-10.33543f+z*5.10033f));
        d->plate[i]+=g*d->velocity[i];
        d->velocity[i]-=g*d->plate[i];
        if (i<4) low+=d->plate[i]; else high+=d->plate[i];
    }
    float stick=d->transient*.01f*a[CLICK];
    float bloom=1-(p.variant==CRASH ? .82f : .32f)*d->slow;
    d->prev+=.32f*(n-d->prev);
    float wash=d->prev+(n-d->prev)*(.24f+brightness)*d->high;
    float metal=low*.13f+high*(.06f+.14f*brightness)*d->high;
    float bed=(.35f+.7f*d->body)*bloom;
    float x=bed*(metal+(ride ? .39f : p.variant==STACK ? 1.65f : 1.1f)*wash);
    if (ride) x+=d->plate[2]*(p.variant==RIDE_BELL ? .69f : .24f)*(.38f+.62f*d->high);
    if (p.variant==CHINA || p.variant==STACK) x+=.32f*low*wash;
    x+=stick*(.74f*n+.26f*high);
    d->transient=clean(d->transient*.993f);
    d->bend=clean(d->bend*.998f);
    d->slow=clean(d->slow*.9993f);
    d->high*=d->loss*d->loss;
    d->level*=d->loss;
    if (d->level<.00015f) v->stage=IDLE;
    return d->level*x*(1+v->color)/(1+v->color*fabsf(x));
}

static float drum(const float *sine, Voice *v) {
    DrumVoice *d=&v->drum;
    d->fixed=0;
    if (!d->level) return 0;
    Piece piece=v->patch.piece;
    if (piece.variant) return plate(v,noise(v));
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
    if (model==TOM && piece.amount) ratio*=.54f+.019f*piece.amount;
    if (model==SNARE && piece.amount) ratio+=.002f*(100-piece.amount);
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
    if (model==SNARE && piece.amount)
        x+=.0035f*piece.amount*(lookup(sine,d->phase*5)+.75f*lookup(sine,d->second*5));
    int trigger=model==KICK ? piece.amount : piece.detail;
    if (trigger && d->age<288) {
        // Fixed, velocity-independent beater. Smooth the last millisecond.
        uint32_t t=d->age;
        float edge=lookup(sine,t*311385129u)+.56f*lookup(sine,t*192378743u);
        d->fixed=trigger*.004f*edge*d->transient*(1-t/288.f);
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

// The returning air column reinforces a periodic jet. The fractional
// round trip tracks the key, with a slower clock for the longest pipes.
static void pipe_control(Voice *v, double pitch) {
    StringVoice *s=&v->string;
    s->divider=pitch<1./1900 ? 4 : 1;
    double period=fmax(2.1,fmin(STRING_SIZE-2,1/(pitch*s->divider)));
    s->delay=(int)period;
    s->fraction=period-s->delay;
    s->gain=.0014f*v->patch.param[BREATH];
    s->blur=.009f*v->patch.param[OVERBLOW]*unit((.49-pitch*2)*10);
}

static float pipe_frame(const float *sine, Voice *v, uint32_t inc) {
    StringVoice *s=&v->string;
    if (!s->sub) {
        int i=s->write-s->delay;
        float a=s->line[i&(STRING_SIZE-1)];
        float back=a+s->fraction*(s->line[(i-1)&(STRING_SIZE-1)]-a);
        uint32_t phase=s->phase;
        float jet=lookup(sine,phase)*(1-s->blur)+s->blur*lookup(sine,2*phase);
        float x=.84f*back+.21f*jet+s->gain*noise(v);
        s->prev=s->next;
        s->next=x/(1+.12f*x*x);
        s->line[s->write]=s->next;
        s->write=(s->write+1)&(STRING_SIZE-1);
        s->sub=s->divider;
    }
    s->phase+=inc;
    return s->next+(s->prev-s->next)*((float)--s->sub/s->divider);
}

// Parallel vocal tract resonances, interpolated between the five vowels.
// A little direct sound keeps the pitch audible above the formant region.
static void vocal_start(Voice *v) {
    static const int formant[][3]={{800,1150,2900},{500,1800,2550},{280,2240,3100},
                                   {510,820,2600},{325,690,2250}};
    Choir *c=&v->choir;
    const int *p=v->patch.param;
    int i=p[VOWEL]==100 ? 3 : p[VOWEL]/25;
    float f=p[VOWEL]*.04f-i;
    for (int j=0; j<3; j++) {
        float hz=formant[i][j]+f*(formant[i+1][j]-formant[i][j]);
        c->g[j]=2*sinf((TAU*.5f/RATE)*hz);
        c->gain[j]=j==0 ? .32f : j==1 ? .22f : .11f;
    }
    c->spread=.00009f*p[CHOIR_SIZE];
    c->air=.0025f*p[AIR];
    v->noise^=(uint32_t)v->serial*0x9e3779b9u;
}

static float vocal_frame(Voice *v, uint32_t inc) {
    Choir *c=&v->choir;
    int d=(int)(inc*c->spread);
    c->phase[0]+=inc-d;
    c->phase[1]+=inc+d;
    float x=c->phase[0]*(1.f/TURN)+c->phase[1]*(1.f/TURN)-1+c->air*noise(v);
    float y=.19f*x;
    for (int j=0; j<3; j++) {
        c->low[j]+=c->g[j]*c->band[j];
        c->band[j]+=c->g[j]*(x-c->low[j]-.17f*c->band[j]);
        y+=c->gain[j]*c->band[j];
    }
    return y/(1+.38f*fabsf(y));
}

// A coupled resonator with unity band gain at resonance. The damping
// coefficient is the bandwidth in radians per sample.
static BodyMode mode(float hz, float bandwidth) {
    float w=2*sinf((TAU*.5/RATE)*hz), d=(TAU/RATE)*bandwidth;
    return (BodyMode){w,d,d/w,0,0};
}

static inline float resonate(BodyMode *m, float x) {
    m->y+=m->a*m->z;
    m->z+=m->a*(x-m->y)-m->b*m->z;
    return m->gain*m->z;
}

// All three families share the bow's phase handoff, pressure and two modes.
// Only the jet reads the circular delay. Its loop gain is always below one.
static void wind_control(Voice *v, const float *mod, double pitch, bool init) {
    Bow *b=&v->bow;
    struct Wind *w=&v->wind;
    const uint8_t *p=v->patch.orch.value;
    int model=v->patch.orch.model;
    b->pressure=unit(mod[MOD_BRIGHT]);
    double top=!init && v->increment>pitch ? v->increment : pitch;
    if (w->remaining && b->previous>top) top=b->previous;
    b->mip=mip(1.016*top);
    float color=.01f*p[WIND_COLOR];
    if (model==ORCH_JET) {
        double period=fmax(2.1,fmin(JET_SIZE-2,1/pitch));
        w->delay=(int)period;
        w->fraction=period-w->delay;
        w->color=.01f*p[WIND_EDGE]*unit((.48-top*2)*10);
    } else if (model==ORCH_REED) {
        // Break zero selects double reed. A six-semitone transition
        // introduces even partials above the single reed's lower register.
        float high=unit((v->note-12-p[WIND_REGISTER])/6.f);
        w->color=p[WIND_REGISTER] ? high*high*(3-2*high) : 1;
    }
    // Compensate small bore and bell projection below the first mode.
    float weight=1;
    if (model==ORCH_REED && !p[WIND_REGISTER])
        weight+=unit((.55f-color)*4)*.94f*unit((190-pitch*RATE)/125);
    if (model==ORCH_LIP) weight+=.64f*unit((180-pitch*RATE)/115);
    w->weight=weight;
    if (!init) return;
    b->weight=weight;
    w->dynamics=.01f*v->level;
    w->tongue=.01f*p[TONGUE];
    if (model==ORCH_REED) {
        b->body[0]=mode(210+750*color,210-110*color);
        b->body[1]=mode(620+2150*color,570-300*color);
    } else if (model==ORCH_LIP) {
        b->body[0]=mode(180+510*color,210+120*color);
        b->body[1]=mode(480+2850*color,410+680*color);
        w->settle=.00032f*p[WIND_REGISTER];
        w->decay=expf(-1.f/(90+6*p[WIND_REGISTER]));
        w->bloom=1;
        b->opening=expf(-1.f/(130+35*p[WIND_EDGE]));
    }
}

static inline float wind_source(const Engine *e, int model, int band, uint32_t phase, float blend) {
    if (model==ORCH_JET) {
        const float *sine=e->table[0][0];
        float x=lookup(sine,phase);
        return x+blend*(lookup(sine,2*phase)-x);
    }
    const float (*wave)[TABLE+1]=e->table[band];
    float odd=lookup(wave[2],phase);
    return odd+blend*(1.5f*lookup(wave[3],phase)-odd);
}

static float wind_frame(const Engine *e, Voice *v) {
    Bow *b=&v->bow;
    struct Wind *w=&v->wind;
    const uint8_t *p=v->patch.orch.value;
    int model=v->patch.orch.model;
    float target=b->pressure>b->stick ? b->pressure : b->stick;
    b->depth=clean(b->depth+.001f*(target-b->depth));
    w->dynamics+=.003f*(.01f*v->level-w->dynamics);
    float drive=.70f*w->dynamics+.30f*b->depth;
    float blend;
    double pitch=v->increment;
    if (model==ORCH_JET)
        blend=w->color*(.10f+.44f*drive+.12f*b->depth+.002f*p[WIND_REGISTER]);
    else if (model==ORCH_REED)
        blend=w->color*(.18f+.008f*p[WIND_EDGE])*(.56f+.44f*drive);
    else {
        w->bloom=clean(w->bloom*b->opening);
        w->settle=clean(w->settle*w->decay);
        if (w->remaining) {
            pitch*=1+w->slide;
            w->slide+=w->step;
            w->remaining--;
        }
        pitch*=1-w->settle;
        drive*=1-.74f*w->bloom;
        blend=.52f+.46f*drive;
    }
    double turn=TURN;
    if (b->depth && p[WIND_VIB]) {
        float z=b->depth*(.00011552453f*p[WIND_VIB])*lookup(e->table[0][0],b->vibrato);
        turn*=1+z*(1+.5f*z);
    }
    b->vibrato+=492132;
    float x=wind_source(e,model,b->mip,b->phase[0],blend);
    b->phase[0]+=(uint32_t)(turn*(pitch>.45 ? .45 : pitch));
    if (b->cross) {
        if (!w->remaining) {
            float old=wind_source(e,model,b->old_mip,b->old[0],blend);
            b->old[0]+=(uint32_t)(turn*b->previous);
            x+=(old-x)*(b->cross/144.f);
        }
        b->cross--;
    }
    float breath=noise(v);
    b->scrape+=.38f*(breath-b->scrape);
    float pulse=w->tongue*(breath-b->scrape+.42f*x);
    w->tongue=clean(w->tongue*.996f);
    if (model==ORCH_JET) {
        int i=w->write-w->delay;
        float a=w->jet[i&(JET_SIZE-1)];
        float back=a+w->fraction*(w->jet[(i-1)&(JET_SIZE-1)]-a);
        float air=.0017f*p[WIND_COLOR]*(.6f+drive);
        float jet=.58f*back+.40f*x+air*breath+.26f*pulse;
        w->jet[w->write]=jet;
        w->write=(w->write+1)&(JET_SIZE-1);
        return (.47f*x+.49f*jet)*(.78f+.36f*drive);
    }
    bool lip=model==ORCH_LIP;
    float edge=lip ? .042f+(.12f+.0051f*p[WIND_COLOR])*drive*drive :
                     .14f+.007f*p[WIND_EDGE]*drive;
    b->low+=edge*(x-b->low);
    x=b->low+.25f*pulse+(lip ? .008f : .0011f*p[WIND_EXTRA])*b->scrape;
    float bell=lip ? drive*(.58f+.013f*p[WIND_COLOR]) : .54f+drive;
    b->weight+=.003f*(w->weight-b->weight);
    return b->weight*(.78f*x+.46f*resonate(b->body,x)+bell*resonate(b->body+1,x))*(.74f+.38f*drive);
}

void bow_start(const Engine *e, Voice *v) {
    static const int wood[BODIES][4]={
        {465,125,2750,910}, {360,105,2110,740},
        {185,90,1140,425}, {121,74,695,280}
    };
    Bow *b=&v->bow;
    const uint8_t *p=v->patch.orch.value;
    const int *w=wood[p[BOW_BODY]];
    for (int i=0; i<2; i++) b->body[i]=mode(w[2*i],w[2*i+1]);
    if (p[BOW_RING]) {
        float a=e->song.tuning.hz;
        b->sympathetic[0]=mode(a/1.498307f,1.9f);
        b->sympathetic[1]=mode(a,1.9f);
    }
    v->noise^=e->song.seed^(uint32_t)v->serial*0x9e3779b9u;
    if (!v->noise) v->noise=1;
    float speed=.01f*v->level;
    bool bounce=p[STROKE]==SAUTILLE, short_bow=bounce || p[STROKE]==SPICCATO;
    bool up=v->serial&1;
    b->accent=1+.035f*noise(v)+(bounce ? (up ? .09f : -.09f) : 0);
    // Compensate the falling response below the low bodies' first mode.
    b->weight=p[BOW_BODY]>=CELLO_BODY ? 1+.63f*unit((180-v->base*RATE)/115) : 1;
    b->spread=.00003466f*v->patch.param[SECTION_SPREAD];
    b->mix=.22f+.007f*p[BOW_POSITION];
    if (p[STROKE]==BRIDGE) b->mix=.85f+.15f*b->mix;
    b->opening=(.13f+.43f*speed)*(.95f+.05f*noise(v));
    b->hair=.006f*p[ROSIN]*(.16f+.84f*speed)*(short_bow ? 1.4f : 1);
    for (int i=1; i<p[PLAYERS]; i++) b->delay[i]=i*72+(int)(24*(1+noise(v)));
    if (short_bow) {
        int *a=v->patch.param;
        if (a[ATTACK]>4) a[ATTACK]=3;
        if (a[RELEASE]>22) a[RELEASE]=22;
        if (bounce && !up) { a[ATTACK]++; a[RELEASE]/=2; }
    }
}

static inline float bowed_wave(const Engine *e, Bow *b, uint32_t *phase, int band, uint32_t inc, int n) {
    const float (*waves)[TABLE+1]=e->table[band];
    int spread=n>1 ? (int)(inc*b->spread) : 0;
    float sum=0;
    for (int i=0; i<n; i++) {
        if (b->age<b->delay[i]) continue;
        uint32_t pos=phase[i];
        phase[i]+=inc+(n==1 || i==2 ? 0 : i ? spread : -spread);
        float odd=lookup(waves[2],pos);
        sum+=odd+b->mix*(lookup(waves[3],pos)-odd);
    }
    return sum;
}

static float bow_frame(const Engine *e, Voice *v) {
    Bow *b=&v->bow;
    const uint8_t *p=v->patch.orch.value;
    int n=p[PLAYERS];
    // 5.5 Hz, symmetric in cents. Second-order exp at +/- ln(2)/60.
    double turn=TURN;
    float target=b->pressure>b->stick ? b->pressure : b->stick;
    if (target || b->depth) {
        b->depth=clean(b->depth+.001f*(target-b->depth));
        float z=b->depth*(.00011552453f*p[VIBRATO])*lookup(e->table[0][0],b->vibrato);
        turn*=1+z*(1+.5f*z);
    }
    b->vibrato+=492132;
    uint32_t inc=(uint32_t)(turn*(v->increment>.45 ? .45 : v->increment));
    float x=bowed_wave(e,b,b->phase,b->mip,inc,n);
    if (b->cross) {
        float old=bowed_wave(e,b,b->old,b->old_mip,(uint32_t)(turn*b->previous),n);
        x+=(old-x)*(b->cross--/144.f);
    }
    if (b->age<4096) {
        float rub=noise(v);
        for (int i=1; i<n; i++) if (b->age>=b->delay[i]) rub+=noise(v);
        b->scrape+=.39f*(rub-b->scrape);
        x+=b->hair*(rub-b->scrape);
        b->hair*=.9965f;
        b->opening*=.998f;
        b->age++;
    }
    x*=b->weight*b->accent*(n==1 ? 1 : n==2 ? .71f : .58f);
    float edge=.08f+.51f*b->mix*b->mix+b->opening;
    b->low+=edge*(x-b->low);
    x=b->low;
    float y=.78f*x+.52f*resonate(b->body,x)+(.48f+.55f*b->mix)*resonate(b->body+1,x);
    if (p[BOW_RING]) {
        // Lift the bow promptly and leave the open D and A ringing
        // through the remaining release envelope.
        if (v->stage==TAIL) y*=unit(1-v->age/1680.f);
        y+=.009f*p[BOW_RING]*(resonate(b->sympathetic,y)+resonate(b->sympathetic+1,y));
    }
    return y;
}

static float section_frame(const Engine *e, Section *s, uint32_t inc) {
    const float *saw=e->table[s->mip][3];
    // Modulate the two outside players in opposite directions. Integrating
    // the modulation in phase gives a continuously moving chorus delay.
    s->lfo+=68935;
    float drift=s->chorus*lookup(e->table[0][0],s->lfo);
    int d=(int)(inc*(s->spread+drift));
    s->phase[0]+=inc;
    s->phase[1]+=inc-d;
    s->phase[2]+=inc+d;
    return .39f*lookup(e->table[s->mip][2],s->phase[0])+
           .35f*(lookup(saw,s->phase[1])+lookup(saw,s->phase[2]));
}

static float analog_frame(const float *sine, Voice *v) {
    Synth *s=&v->synth;
    double pitch=v->increment*(1+s->glide)*(1+s->drop);
    s->glide=clean(s->glide*s->decay);
    s->drop=clean(s->drop*.9984f);
    uint32_t inc=(uint32_t)(TURN*(pitch>.46 ? .46 : pitch));
    s->phase+=inc/2;
    s->second+=inc+inc/253;
    float a=lookup(sine,2*s->phase), b=2*(s->second*(1.f/TURN))-1;
    float x=(.68f*a+.32f*b)*(1-.72f*s->sub)+s->sub*.82f*lookup(sine,s->phase);
    return x*(1+s->drive)/(1+s->drive*fabsf(x));
}

static float chip_frame(Voice *v, uint32_t inc) {
    Synth *s=&v->synth;
    const int *p=v->patch.param;
    s->phase+=inc;
    if (!s->countdown) {
        static const float duty[]={.125f,.25f,.5f,.75f};
        float width=duty[p[CHIP_DUTY]], x=s->phase*(1.f/TURN);
        float y=p[CHIP_WAVE]==CHIP_NOISE ? noise(v) : p[CHIP_WAVE]==CHIP_TRI ?
            1-4*fabsf(x-.5f) : (x<width ? 1.f : 0.f)-width;
        // The console DAC has 32 steps. Crush holds it for 1..16 clocks.
        s->held=(int)(y*16)*.0625f;
        s->countdown=p[CHIP_CRUSH];
    } else s->countdown--;
    return s->held;
}

// Each row gives four body modes in Hz, time constants in ms and
// relative impulse weights. The two low tambora modes split the heads.
static void percussion_start(Voice *v) {
    static const struct Body { float hz[4], ms[4], weight[4]; } body[]={
        {{76,121,162,239},{32,20,15,9},{.52f,.31f,.24f,.18f}},
        {{540,1260,2390,3840},{6,4,3,2},{.29f,.34f,.26f,.19f}},
        {{99,137,218,314},{142,111,61,37},{.83f,.49f,.37f,.25f}},
        {{391,873,1540,2630},{45,28,17,9},{.54f,.68f,.38f,.28f}}
    };
    struct Percussion *p=&v->percussion;
    int model=v->patch.orch.model;
    p->alternate=model!=ORCH_FURRUCO && second_pad(v->note);
    p->pressure=.01f*v->level;
    const struct Body *b=body+(model-ORCH_FURRUCO)+(model==ORCH_TAMBORA && p->alternate);
    for (int i=0; i<4; i++) {
        float angle=TAU*b->hz[i]/RATE, r=expf(-1000.f/(RATE*b->ms[i]));
        p->body.c[i]=r*cosf(angle);
        p->body.s[i]=r*sinf(angle);
        p->body.weight[i]=b->weight[i];
    }
    p->threshold=.5f;
    p->burst=1;
    p->loss=model==ORCH_TAMBORA ? .979f : p->alternate ? .996f : .99972f;
    // The stored Noise fallback is a tap. Keep excitation for the
    // length of a rubbed stroke or a pass over the teeth.
    if (model==ORCH_FURRUCO || (model==ORCH_CARRACA && p->alternate))
        v->patch.param[SUSTAIN]=100;
}

static float percussion(const Engine *e, Voice *v) {
    struct Percussion *p=&v->percussion;
    Modes *m=&p->body;
    float n=noise(v), drive=0, edge=0;
    switch (v->patch.orch.model) {
    case ORCH_FURRUCO: {
        if (v->stage==TAIL) break;
        // While stuck, hand motion loads the rod against the moving
        // skin. At breakaway release the stored strain and grip again.
        float pulse=lookup(e->table[0][0],p->phase);
        p->phase+=415000u;
        p->strain+=(1+.19f*pulse+.08f*n-.14f*m->x[0])*.00162f;
        if (p->strain>=p->threshold) {
            drive=p->strain*(.61f+.39f*p->pressure);
            p->strain=.08f*p->threshold;
            p->threshold=(.83f+.32f*p->pressure)*(1+.12f*n);
        }
        edge=.055f*n*p->strain;
        break;
    }
    case ORCH_CARRACA:
        // One knock or a train of tooth contacts, each followed by
        // irregular, signed collisions as the loose teeth settle.
        if (p->next==0 && v->stage!=TAIL) {
            p->burst=p->alternate ? .37f : 1;
            drive=p->burst;
            p->next=p->alternate ? (int)(RATE*(1+.14f*n)/(10+32*p->pressure)) : -1;
        } else if (p->next>0) p->next--;
        if ((v->noise>>16)<3200) drive+=.38f*n*p->burst;
        edge=.24f*n*p->burst;
        break;
    default:
        if (!p->next) { drive=p->alternate ? 1.18f : 1; p->next=1; }
        edge=n*p->burst*(p->alternate ? .68f : .35f);
        break;
    }
    p->burst=clean(p->burst*p->loss);
    for (int i=0; i<4; i++) m->x[i]+=drive;
    float x=edge+ring_modes(m,1);
    if (v->patch.orch.model==ORCH_CARRACA) x/=1+1.6f*fabsf(x);
    return x;
}

// Two short resonances excited by sparse, signed seed impacts. One
// random word per frame supplies both the arrival and its strength.
static void shaker_start(Voice *v) {
    struct Shaker *s=&v->shaker;
    const uint8_t *p=v->patch.orch.value;
    int key=(unsigned)(v->note-60)<8 ? v->note-60 : 0;
    bool left=key<4 ? key>=2 : key&1, accent=key==4 || key==5;
    s->sweep=key>=6;
    float hand=(left ? -1 : 1)*.002f*p[CONTRAST];
    float scale=(.77f+.0048f*p[SHELL])*(1+hand);
    for (int i=0; i<2; i++) s->a[i]=1.76f*cosf(TAU*(i ? 6100 : 3100)*scale/RATE);
    s->density=(.12f+.0028f*p[SHAKER_SEEDS])*(accent ? 1.24f : 1);
    s->decay=expf(-1.f/(RATE*(.021f+.00034f*p[DRAG])));
    s->high=(accent ? 1.12f : .91f)+hand;
    s->energy=key<4 && (key&1) ? .945f : 1;
    // The saved ADSR is the short Noise fallback.
    v->patch.param[SUSTAIN]=100;
    if (s->sweep) v->patch.param[ATTACK]=26;
}

static float shake(const Engine *e, Voice *v) {
    struct Shaker *s=&v->shaker;
    float density=s->density, high=s->high, gain=s->energy;
    if (s->sweep) {
        float wave=lookup(e->table[0][0],s->phase);
        s->phase+=480000-2400*v->patch.orch.value[DRAG];
        density*=.86f+.4f*wave;
        high-=.32f*wave;
        gain*=.30f;
    } else s->energy=clean(gain*s->decay);
    float impulse=noise(v);
    if ((v->noise>>16)>density*65536) impulse=0;
    float out=0;
    for (int i=0; i<2; i++) {
        float y=impulse+s->a[i]*s->y[i]-.7744f*s->z[i];
        out+=(y-s->z[i])*(i ? high : .68f);
        s->z[i]=s->y[i];
        s->y[i]=y;
    }
    return .42f*gain*out;
}

// Positive deflection crosses a moving contact threshold. A brief
// differentiated scrape follows each crossing as tension settles.
static float slap(Voice *v, float x) {
    float force=v->pull;
    // A retreating read tap shortens the apparent period on attack.
    // Keep the delay loop tuned, including on stopped Keys previews.
    if (!v->patch.orch.model) {
        StringVoice *s=&v->string;
        float lag=(32*force+s->sub)/s->divider;
        int i=s->write-1-(int)lag;
        float a=s->line[i&(STRING_SIZE-1)], b=s->line[(i-1)&(STRING_SIZE-1)];
        x=a+(b-a)*(lag-(int)lag);
    }
    float hit=unit((x-.47f+.34f*force)*5);
    v->buzz=clean(v->buzz+.42f*(hit-v->buzz));
    float contact=v->buzz*(.32f+.23f*noise(v));
    float edge=contact-v->previous;
    v->previous=contact;
    v->pull=force>.001f ? force*.99948f : 0;
    // Pluck already has a bright noise excitation. Give the contact
    // more edge there so it survives the fractional tap's smoothing.
    if (!v->patch.orch.model) edge*=2.3f;
    return x+force*(edge-.28f*v->buzz);
}

void sound_control(Voice *v, const float *mod, double pitch, bool init) {
    if (v->patch.orch.model>=ORCH_FURRUCO) {
        if (init) percussion_start(v);
        return;
    }
    if (v->patch.orch.model==ORCH_SHAKER) {
        if (init) shaker_start(v);
        return;
    }
    if (init && v->patch.snap) v->pull=.01f*v->patch.snap*unit((v->level-45)/55.f);
    if (v->patch.orch.model>=ORCH_JET && v->patch.orch.model<=ORCH_LIP) {
        wind_control(v,mod,pitch,init);
        return;
    }
    const int *p=v->patch.param;
    float color=0;
    switch (p[TYPE]) {
    case ENSEMBLE:
        if (v->patch.orch.model) {
            v->bow.mip=mip(1.016*(!init && v->increment>pitch ? v->increment : pitch));
            v->bow.pressure=unit(mod[MOD_BRIGHT]);
            return;
        }
        v->section.mip=mip(pitch*1.025);
        if (init) {
            Section *s=&v->section;
            s->phase[1]=0x32000000;
            s->phase[2]=0xb5000000;
            s->lfo=(uint32_t)v->serial*0x9e3779b9u;
            s->spread=.00015f*p[SECTION_SPREAD];
            s->chorus=.000075f*p[CHORUS];
        }
        return;
    case VOICE:
        if (init) vocal_start(v);
        return;
    case PIPE: pipe_control(v,pitch); return;
    case ANALOG:
        if (init) {
            v->synth.sub=.01f*p[SUB_LEVEL];
            v->synth.drive=.05f*p[SATURATION];
            v->synth.drop=.035f*p[DROP];
            if (p[GLIDE]) v->synth.decay=expf(-4.6f/(p[GLIDE]*(RATE/1000)));
        }
        return;
    case CHIP: return;
    case MEMBRANE:
        modes_control(v,pitch,init);
        v->color=.01f*p[STRIKE];
        if (v->patch.orch.model==ORCH_KETTLE) v->color*=.45f+.0055f*v->level;
        return;
    case PLUCK:
        if (v->patch.orch.model) struck_control(v,mod,pitch,init);
        else if (v->patch.piece.variant) keyboard_control(v,mod,pitch,init);
        else string_control(v,mod,pitch,init);
        return;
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
    if (v->patch.orch.model>=ORCH_JET && v->patch.orch.model<=ORCH_LIP) { out[0]=wind_frame(e,v); return 1; }
    const float *sine=e->table[0][0];
    int type=v->patch.param[TYPE];
    if (v->patch.orch.model>=ORCH_FURRUCO) { out[0]=percussion(e,v); return 1; }
    if (v->patch.orch.model==ORCH_SHAKER) { out[0]=shake(e,v); return 1; }
    if (type==PLUCK) {
        float x=v->patch.orch.model ? struck(e,v) : v->patch.piece.variant ? keyboard(e,v) : pluck(&v->string);
        out[0]=v->pull ? slap(v,x) : x;
        return 1;
    }
    v->color+=v->color_step;
    if (type==GRANULAR) return granular(e->bank,v,out);
    if (type==MALLET || type==MEMBRANE) { out[0]=ring_modes(&v->modes,v->color); return 1; }
    if (type==DRUM) { out[0]=drum(sine,v); return 1; }
    uint32_t inc=(uint32_t)(TURN*(v->increment>.48 ? .48 : v->increment));
    switch (type) {
    case ENSEMBLE: out[0]=v->patch.orch.model ? bow_frame(e,v) : section_frame(e,&v->section,inc); return 1;
    case VOICE: out[0]=vocal_frame(v,inc); return 1;
    case PIPE: out[0]=pipe_frame(sine,v,inc); return 1;
    case ANALOG: out[0]=analog_frame(sine,v); return 1;
    case CHIP: out[0]=chip_frame(v,inc); return 1;
    }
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
