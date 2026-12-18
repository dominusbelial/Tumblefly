// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static Engine e, other;
static Song s, loaded;
static float x[2*RATE], y[2*RATE];

static bool replace_first(const char *record) {
    FILE *src=fopen("build/struck.tfly","r"), *dst=tmpfile();
    assert(src && dst);
    char line[1024], error[128];
    bool found=false;
    while (fgets(line,sizeof line,src)) {
        if (!found && !strncmp(line,"#tf-orch-struck ",16)) {
            fprintf(dst,"%s\n",record);
            found=true;
        } else fputs(line,dst);
    }
    assert(found && !fclose(src));
    rewind(dst);
    return song_read(&loaded,dst,error,sizeof error);
}

static void format(void) {
    song_init(&s);
    assert(TIMPANI==203 && GLOCKENSPIEL==217);
    for (int id=TIMPANI; id<=GLOCKENSPIEL; id++) {
        Instrument a=preset_sound(id);
        s.instrument[id-TIMPANI]=a;
        assert(preset_id(&a)==id);
        if (id>=HARP) { assert(!a.orch.model); continue; }
        int v[1+BOW_FIELDS]={a.orch.model};
        for (int i=0; i<BOW_FIELDS; i++) v[i+1]=a.orch.value[i];
        a.orch=(Orchestra){0};
        int last=id<FORTEPIANO ? 0 : id<MANDOLIN ? HAMMER_DAMP : COURSE_RING;
        for (int i=0; i<BOW_FIELDS; i++) {
            int old=v[i+1];
            v[i+1]=i && i<=last ? 101 : 1;
            assert(!orch_read(&a,v));
            v[i+1]=-1;
            assert(!orch_read(&a,v));
            v[i+1]=old;
        }
        Instrument bad=a;
        bad.param[TYPE]=SINE;
        assert(!orch_read(&bad,v));
        bad=a;
        bad.piece.amount=10;
        assert(!orch_read(&bad,v));
        assert(orch_read(&a,v) && !orch_read(&a,v) && !piece_read(&a,QUILL,0,0,0));
        assert(preset_id(&a)==id);
    }
    assert(scene_add(&s,0)==0);
    s.arrangement.scene[0].sounds=1;
    char error[128];
    assert(song_save(&s,"build/struck.tfly") && song_load(&loaded,"build/struck.tfly",error,sizeof error));
    assert(!memcmp(&s,&loaded,sizeof s));
    assert(replace_first("#tf-orch -1 0 5 0 0 0 0 0 0 0"));
    assert(replace_first("#tf-orch-struck -1 0 0 0 0 0 0 0 0 0") && !loaded.instrument[0].orch.model);
    assert(!replace_first("#tf-orch-struck 0 0 5 0 0 0 0 0 0 0"));
    assert(!replace_first("#tf-orch-struck -1 0 6 0 1 2 3 4 0 0"));
    assert(!replace_first("#tf-orch-struck -1 0 5 0 0 0 0 0 0 0\n#tf-orch -1 0 5 0 0 0 0 0 0 0"));
    assert(!replace_first("#tf-orch-wind -1 0 5 0 0 0 0 0 0 0"));
    for (int i=0; i<=ARCHLUTE-TIMPANI; i++) {
        song_variation(&s,&loaded,(Variation){.scope=VS_SOUND,.id=i,.seed=3,.groups=1<<V_SOUNDS},NULL);
        assert(loaded.instrument[i].orch.model==s.instrument[i].orch.model);
        assert(loaded.instrument[i].param[TENSION]==s.instrument[i].param[TENSION]);
    }
}

// Sample the dry stem before master effects. Use whole cycles at the
// expected sounding rank, with a short window for the struck instruments.
static double stem(Instrument a, int key, int level, int n, float *dst) {
    clear_lanes(e.voice[0]);
    e.upstroke[0]=false;
    e.song.instrument[0]=a;
    note_on(&e,0,key,0,level);
    double power=0;
    for (int i=0; i<n; i++) {
        float out[2];
        engine_render(&e,out,1);
        float sample=dst[i]=e.stem[0][0];
        assert(isfinite(sample) && fabs(sample)<1);
        power+=sample*sample;
    }
    return power;
}

static double energy(double hz, int start, int n) {
    double re=0, im=0;
    for (int i=0; i<n; i++) {
        double angle=6.283185307179586*hz*i/RATE;
        re+=x[start+i]*cos(angle);
        im+=x[start+i]*sin(angle);
    }
    return 2*(re*re+im*im)/n;
}

static void sweep(void) {
    song_init(&s);
    s.volume[0]=80;
    engine_init(&e,&s,NULL);
    static const int range[][2]={{32,57},{32,57},{32,57},{29,96},{21,108},{55,96},
        {24,79},{33,84},{24,96},{24,108},{24,108},{24,108},{24,108},{60,108},{72,108},
        {34,91},{40,84}};
    for (int id=TIMPANI; id<=CLASSICAL_GUITAR; id++) {
        Instrument a=preset_sound(id);
        const int *keys=range[id-TIMPANI];
        double min=1, jump=0;
        for (int level=40; level<=100; level+=30) {
            double last=0;
            for (int key=keys[0]; key<=keys[1]; key++) {
                int rank=id==PRINCIPAL ? 2 : id==FIFTEENTH ? 4 : 1;
                double hz=rank*440*exp2((key-69)/12.);
                int n=lround(RATE*round(.12*hz)/hz);
                double power=stem(a,key,level,n,x);
                double rms=sqrt(power/n), f=energy(hz,0,n)/power;
                assert(rms>.0001 && isfinite(f));
                min=fmin(min,f);
                if (last) jump=fmax(jump,fabs(20*log10(rms/last)));
                last=rms;
            }
        }
        printf("%-16s %d..%d min rank %.4f max step %.2f dB\n",preset[id].name,keys[0],keys[1],min,jump);
        fflush(stdout);
        assert(min>.5 && jump<3);
    }
    // Near Nyquist the isolated 2' rank fades away and then stays silent.
    assert(stem(preset_sound(FIFTEENTH),113,100,5000,x)>0);
    assert(!stem(preset_sound(FIFTEENTH),114,100,5000,x));
}

static double edge(int id, int level) {
    double power=stem(preset_sound(id),60,level,4800,x), high=0;
    for (int i=1; i<4800; i++) high+=(x[i]-x[i-1])*(x[i]-x[i-1]);
    return high/power;
}

static void strings(void) {
    for (int id=TIMPANI; id<=ARCHLUTE; id++) {
        Instrument base=preset_sound(id);
        stem(base,64,90,4800,x);
        int last=id<FORTEPIANO ? 2 : id<MANDOLIN ? HAMMER_DAMP : COURSE_RING;
        for (int j=1; j<=last; j++) {
            Instrument a=base;
            if (id<FORTEPIANO) a.param[j==1 ? SKIN_DAMP : STRIKE]=0;
            else a.orch.value[j]=id>=MANDOLIN && j==COURSE_SPLIT ? 90 : 0;
            stem(a,64,90,4800,y);
            assert(memcmp(x,y,4800*sizeof *x));
        }
        base.orch=(Orchestra){0};
        assert(stem(base,64,90,4800,y)>0 && memcmp(x,y,4800*sizeof *x));
    }
    for (int id=FORTEPIANO; id<=GRAND; id++) {
        double quiet=edge(id,40), medium=edge(id,70), loud=edge(id,100);
        printf("%s normalized edge %.5f %.5f %.5f\n",preset[id].name,quiet,medium,loud);
        assert(quiet<medium && medium<loud);
    }
    stem(preset_sound(FORTEPIANO),60,80,RATE,x);
    stem(preset_sound(GRAND),60,80,RATE,y);
    double a=0,b=0;
    for (int i=RATE*3/4; i<RATE; i++) { a+=x[i]*x[i]; b+=y[i]*y[i]; }
    assert(b>2*a);
    note_off(&e,0);
    engine_render(&e,y,RATE/4);
    assert(!e.voice[0][0].stage);
    for (int id=ALTO_GUITAR; id<=CLASSICAL_GUITAR; id++) {
        Instrument g=preset_sound(id);
        assert(preset_id(&g)==id && g.orch.model==ORCH_COURSES && !g.orch.value[COURSE]);
        int split=g.orch.value[COURSE_SPLIT];
        assert(split==(id==ALTO_GUITAR ? 43 : 40));
        stem(g,split,80,4800,x);
        assert(!e.voice[0][0].keyboard.second);
        g.orch.value[COURSE]=45;
        stem(g,split,80,4800,y);
        assert(e.voice[0][0].keyboard.second && memcmp(x,y,4800*sizeof *x));
        stem(g,split-1,80,4800,y);
        assert(!e.voice[0][0].keyboard.second);
    }
    stem(preset_sound(ALTO_GUITAR),38,80,RATE,x);
    stem(preset_sound(CLASSICAL_GUITAR),38,80,RATE,y);
    a=b=0;
    for (int i=RATE*3/4; i<RATE; i++) { a+=x[i]*x[i]; b+=y[i]*y[i]; }
    assert(a>1.2*b);
    stem(preset_sound(THEORBO),51,80,500,x);
    assert(!e.voice[0][0].keyboard.second);
    stem(preset_sound(THEORBO),52,80,500,x);
    assert(e.voice[0][0].keyboard.second);
}

static void repeats(int id, int bpm, int hits) {
    song_init(&s);
    s.bpm=bpm;
    s.enabled=1;
    s.volume[0]=55;
    s.instrument[0]=preset_sound(id);
    s.order[0][0]=s.chain[0][0]=0;
    for (int i=0; i<STEPS; i++) {
        int lane=id==MANDOLIN ? 0 : i%2;
        s.phrase[0][i][lane]=make_step(id==MANDOLIN ? 67 : 41,0,60+2*i,GATE,3,0);
        s.rule[0][i][lane]=(StepRule){.hits=hits,.ramp=RAMP_UP};
    }
    engine_init(&e,&s,NULL); engine_init(&other,&s,NULL);
    engine_play(&e,0,0,EMPTY); engine_play(&other,0,0,EMPTY);
    int starts=0;
    for (int i=0; i+128<=240*RATE/bpm; i+=128) {
        engine_render(&e,x,128);
        engine_render(&other,y,19); engine_render(&other,y+38,109);
        assert(!memcmp(x,y,256*sizeof *x) && !memcmp(e.stem,other.stem,sizeof e.stem));
        assert(!e.steals && !e.bus.master.reduction);
        Voice *v=e.voice[0];
        if (id==TIMPANI) {
            for (int j=0; j<2; j++) if (v[j].stage) {
                Modes *m=&v[j].modes;
                for (int k=0; k<4; k++) assert(hypot(m->x[k],m->y[k])<2);
            }
        } else assert(v->keyboard.upstroke==!(e.serial%2));
        if (e.serial!=(unsigned)starts) assert(e.serial==(unsigned)++starts);
    }
    assert(starts==STEPS*hits);
}

// A sequence of reset impulses can lock to a multiple of the hit rate.
// Require the sounding pitch to dominate, even with the short damper.
static void pitched_roll(int bpm, int key, int release) {
    s.bpm=bpm;
    s.instrument[0].param[RELEASE]=release;
    for (int i=0; i<STEPS; i++) {
        s.phrase[0][i][i%2]=make_step(key,0,75,GATE,2,0);
        s.rule[0][i][i%2]=(StepRule){.hits=3,.ramp=RAMP_UP};
    }
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_render(&e,y,12000);
    for (int i=0; i<RATE; i++) {
        engine_render(&e,y,1);
        x[i]=e.stem[0][0];
    }
    double hz=440*exp2((key-69)/12.), power=energy(hz,0,RATE);
    assert(power>1 && power>energy(hz*1.5,0,RATE));
    for (int d=-6; d<=6; d++) if (d) assert(power>energy(hz+d,0,RATE));
}

int main(void) {
    format();
    sweep();
    strings();
    stem(preset_sound(TIMPANI),41,90,12000,x);
    double hz=440*exp2(-28/12.);
    for (int i=0; i<4; i++) {
        double f=hz*(1+.5*i);
        assert(energy(f,0,12000)>energy(f+16,0,12000));
        if (i) assert(e.voice[0][0].modes.decay[i]<e.voice[0][0].modes.decay[i-1]);
    }
    // At a same-lane X2 the old displacement survives the impulse.
    s.bpm=120;
    s.order[0][0]=s.chain[0][0]=0;
    s.instrument[0]=preset_sound(TIMPANI);
    s.phrase[0][0][0]=make_step(41,0,84,GATE,3,0);
    s.rule[0][0][0].hits=2;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_render(&e,x,3000);
    Voice *v=&e.voice[0][0];
    Modes old=v->modes;
    float env=v->env;
    assert(e.serial==1);
    engine_render(&e,x,1);
    assert(e.serial==2);
    double prior=v->modes.y[1]*old.c[1]-v->modes.x[1]*old.s[1];
    assert(fabs(prior-.54*env*old.y[1]*old.decay[1]*old.decay[1])<1e-5 && fabs(prior)>.01);
    double dx=old.x[0]*old.c[0]-old.y[0]*old.s[0], dy=old.y[0]*old.c[0]+old.x[0]*old.s[0];
    assert(fabs(dx*v->modes.y[0]-dy*v->modes.x[0])<1e-5);
    assert(dx*v->modes.x[0]+dy*v->modes.y[0]>0);
    for (int i=0; i<2; i++) {
        int bpm=i ? 156 : 76;
        pitched_roll(bpm,41,680);
        pitched_roll(bpm,48,680);
        pitched_roll(bpm,41,18);
    }
    repeats(TIMPANI,76,2);
    repeats(TIMPANI,156,3);
    repeats(MANDOLIN,60,2);
    repeats(MANDOLIN,60,3);
    repeats(MANDOLIN,120,2);
}
