// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static Song s,b;
static Engine e,f,o;
static float x[2*RATE], y[2*RATE];

static void reject(const char *tag) {
    FILE *fp=tmpfile();
    assert(fp);
    fprintf(fp,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",tag);
    rewind(fp);
    char error[128];
    assert(!song_read(NULL,fp,error,sizeof error));
}

static void format(void) {
    char error[128];
    assert(sizeof(Piece)==3 && sizeof(Amp)==9 && sizeof(Chord)==3 && sizeof s<1088544);
    assert(song_load(&s,"app/songs/kit-demo.tfly",error,sizeof error));
    assert(!song_needs_pack(&s) && s.arrangement.length==12);
    assert(song_save(&s,"build/kit-roundtrip.tfly"));
    assert(song_load(&b,"build/kit-roundtrip.tfly",error,sizeof error));
    assert(!memcmp(&s,&b,sizeof s));
    assert(s.amp[4].value[AMP_DRIVE]==82 && s.instrument[56].piece.variant==CRASH);
    assert(s.arrangement.scene[10].state.amp[4].value[AMP_CAB]==1);
    b.amp[4]=(Amp){0};
    assert(song_hash(&s)!=song_hash(&b));
    scene_restore(&b,&s.arrangement.scene[10].state,false,0);
    assert(b.amp[4].value[AMP_DRIVE]==14);
    reject("#tf-piece -1 0 1 0 1");
    reject("#tf-amp 0 0 30 50 50 50 50 50 50 0 10");
    reject("#tf-amp -1 0 30 50 50 50 50 50 50 0 10\n#tf-amp -1 0 30 50 50 50 50 50 50 0 10");
    reject("#tf-amp -1 0 30 50 50 50 50 50 50 0 25");
    reject("#tf-amp -1 0 0 50 50 50 50 50 50 0 10");
    reject("#tf-amp -1 8 30 50 50 50 50 50 50 0 10");
    reject("#tf-amp -1 0 30 50 50 50 50 50 50 0");
    Instrument a=preset_sound(GLASS_CLEAN);
    assert(!piece_read(&a,CRASH,0,0,0) && !piece_read(&a,0,1,1,0));
    assert(piece_read(&a,0,64,0,0) && !piece_read(&a,0,64,0,0));
    for (int id=COLD_TREMOLO; id<PRESETS; id++) {
        load_preset(&b,0,b.instrument,id);
        assert(!b.arpeg[0].mode && !memcmp(&s.amp[0],&b.amp[0],sizeof(Amp)));
    }
}

static void demo(void) {
    s.arrangement.scene[7].transition=SCENE_FADE;
    static Engine p;
    engine_init(&o,&s,NULL); engine_init(&p,&s,NULL);
    engine_init(&e,&s,NULL); engine_init(&f,&s,NULL);
    e.outgoing=&o; f.outgoing=&p;
    engine_play(&e,0,0,EMPTY); engine_play(&f,0,0,EMPTY);
    int seen=0, active=0;
    for (int i=0; i<80*RATE && !e.finished; i+=256) {
        engine_render(&e,x,256);
        engine_render(&f,y,19); engine_render(&f,y+38,237);
        assert(!memcmp(x,y,512*sizeof(float)) && !memcmp(e.stem,f.stem,sizeof e.stem));
        assert(!e.steals);
        for (int j=0; j<512; j++) {
            assert(isfinite(x[j]) && fabsf(x[j])<1);
            if (fabsf(x[j])>.01f) seen|=1<<e.letter;
        }
        if (e.letter==11) for (int t=0; t<TRACKS; t++)
            if (fabsf(e.stem[t][0])+fabsf(e.stem[t][1])>.001f) active|=1<<t;
    }
    assert(e.finished && seen==4095 && active==TRACK_MASK);
    assert(o.song.amp[4].value[AMP_DRIVE]==82);
    engine_stop(&e);
    assert(!e.amp[4].tail);
}

static void chokes(void) {
    song_init(&s);
    for (int i=0; i<3; i++) {
        s.instrument[i]=preset_sound(CRASH1+i);
        s.instrument[i].piece.choke=i==2 ? 2 : 1;
    }
    engine_init(&e,&s,NULL);
    live_event(&e,(MidiEvent){MIDI_ON,0,60,100},0,0,60);
    assert(e.live_count);
    note_on(&e,1,60,0,100);
    note_on(&e,0,60,2,100);
    note_on(&e,0,60,0,100);
    note_on(&e,0,60,1,100);
    assert(e.live[0].voice.choke && e.voice[0][1].choke);
    engine_render(&e,x,145);
    assert(!e.live[0].voice.stage && !e.voice[0][1].stage);
    assert(e.voice[1][0].stage && e.voice[0][0].stage && e.voice[0][2].stage);
    live_event(&e,(MidiEvent){MIDI_OFF,0,60,0},0,0,60);
    engine_stop(&e);
    for (int i=0; i<33; i++) note_on(&e,i%8,60,2,100);
    assert(e.steals==1);
}

static void instruments(void) {
    song_init(&s);
    for (int id=METAL_KICK; id<=METAL_SNARE; id++) {
        s.instrument[0]=preset_sound(id);
        engine_init(&e,&s,NULL); engine_init(&f,&s,NULL);
        note_on(&e,0,60,0,30); note_on(&f,0,60,0,100);
        engine_render(&e,x,20); engine_render(&f,y,20);
        assert(e.voice[0][0].drum.fixed && e.voice[0][0].drum.fixed==f.voice[0][0].drum.fixed);
    }
    for (int k=0; k<4; k++) for (int n=0; n<5; n++) {
        s.instrument[0]=preset_sound(COLD_TREMOLO+k);
        s.instrument[0].param[PAN]=-100;
        s.amp[0]=amp_preset[k];
        engine_init(&e,&s,NULL);
        int key=(int[]){33,38,40,60,88}[n];
        note_on(&e,0,key,0,100);
        engine_render(&e,x,RATE/2);
        assert(fabs(e.voice[0][0].string.pitch*RATE-440*exp2((key-69)/12.))<.001);
        double power=0;
        for (int j=0; j<RATE; j+=2) {
            assert(!x[j+1] && isfinite(x[j]));
            power+=x[j]*x[j];
        }
        assert(power>1);
        e.song.amp[0].value[AMP_CAB]^=1;
        engine_render(&e,y,128); assert(e.amp[0].fade==128);
        e.song.amp[0]=(Amp){0};
        engine_render(&e,y,512); assert(!e.amp[0].tail);
    }
}

// Measure the actual string, including dispersion and the added palm loss.
static double phase_at(int start, double hz) {
    double a=0, b=0, tau=6.283185307179586;
    for (int i=0; i<4800; i++) {
        double sample=x[2*(i+start)]*(1-cos(tau*i/4800));
        a+=sample*cos(tau*hz*i/RATE);
        b-=sample*sin(tau*hz*i/RATE);
    }
    assert(a*a+b*b>1e-6);
    return atan2(b,a)/tau;
}

static void palm(void) {
    song_init(&s);
    double worst=0;
    for (int k=0; k<4; k++) for (int n=0; n<5; n++) {
        int key=(int[]){33,35,38,40,88}[n];
        s.instrument[0]=preset_sound(COLD_TREMOLO+k);
        engine_init(&e,&s,NULL);
        live_event(&e,(MidiEvent){MIDI_ON,0,key,100},0,0,key);
        engine_render(&e,x,12000);
        double hz=440*exp2((key-69)/12.);
        double offset=remainder(phase_at(7200,hz)-phase_at(2400,hz)-hz*.1,1.);
        worst=fmax(worst,fabs(1200*log2(1+offset*10/hz)));
        live_event(&e,(MidiEvent){MIDI_BEND,0,0,4096},0,0,key);
        engine_render(&e,x,512);
        assert(fabs(e.live[0].voice.string.pitch*RATE-hz*exp2(1./12))<.001);
    }
    printf("Palm max pitch error %.4f cents\n",worst);
    assert(worst<3);
    s.instrument[0]=preset_sound(LOW_A_CHUG);
    engine_init(&e,&s,NULL);
    s.instrument[0].piece.amount=0;
    engine_init(&f,&s,NULL);
    note_on(&e,0,33,0,100); note_on(&f,0,33,0,100);
    engine_render(&e,x,12000); engine_render(&f,y,12000);
    double muted=0, open=0;
    for (int i=12000; i<24000; i++) {
        muted+=x[i]*x[i];
        open+=y[i]*y[i];
    }
    printf("A1 palm 82 vs 0 at 125-250 ms %.2f dB\n",10*log10(muted/open));
    assert(muted>0 && muted<.1*open);
}

static double reference_eq(SectionEQ f, double z[2], double in) {
    double value=in*f.b0+z[0];
    z[0]=in*f.b1-value*f.a1+z[1];
    z[1]=in*f.b2-value*f.a2;
    return value;
}

static double sinc(double t) {
    double w=t*3.141592653589793;
    return w ? sin(w)/w : 1;
}

static double clip(double v) {
    return fabs(v)>=3 ? copysign(1,v) : v*(27+v*v)/(27+9*v*v);
}

// Evaluate the nonlinear section at 8x with offline windowed sinc filters.
// The residual includes passband and phase error, not just folded harmonics.
static void reference(int test) {
    enum { N=12000, R=8, W=32 };
    static double high[N*R], kernel[2*W*R+1], pre[N];
    static float audio[N][2];
    AmpState amp={0};
    double phase=0, tau=6.283185307179586;
    for (int i=0; i<N; i++) {
        phase+=tau*(test==0 ? 55 : test==1 ? 1318.51 : 55+2600.*i/N)/RATE;
        audio[i][0]=.16*sin(phase)+(test ? 0 : .12*sin(1.5*phase));
        audio[i][1]=0;
    }
    amp_block(&amp,amp_preset[0],audio,N);
    AmpPath *path=amp.path;
    double z[AMP_FILTERS][2]={{0}}, dc=0;
    phase=0;
    for (int i=0; i<N; i++) {
        phase+=tau*(test==0 ? 55 : test==1 ? 1318.51 : 55+2600.*i/N)/RATE;
        pre[i]=reference_eq(path->eq[0],z[0],.16*sin(phase)+(test ? 0 : .12*sin(1.5*phase)));
    }
    for (int k=-W*R; k<=W*R; k++) kernel[k+W*R]=sinc((double)k/R)*sinc((double)k/(W*R));
    for (int i=0; i<N*R; i++) {
        double v=0;
        for (int j=i/R-W+1; j<=i/R+W; j++) if (j>=0 && j<N) v+=pre[j]*kernel[W*R+i-j*R];
        double a=clip(path->pre*v+.16)-clip(.16)-dc;
        dc+=(1-pow(1-.0028,2./R))*a;
        high[i]=clip(path->post*a-.24)-clip(-.24);
    }
    dc=0;
    double err=0, power=0, sum=0;
    for (int i=0; i<N-W; i++) {
        double v=0;
        for (int k=-W*R; k<=W*R; k++) if (i*R+k>=0) v+=high[i*R+k]*kernel[k+W*R]/R;
        v-=dc;
        dc+=.0026*v;
        for (int j=1; j<AMP_FILTERS; j++) v=reference_eq(path->eq[j],z[j],v);
        v*=path->level;
        if (i<2400) continue;
        double sample=audio[i+5][0];
        assert(!audio[i+5][1]);
        err+=(sample-v)*(sample-v);
        power+=v*v;
        sum+=sample;
    }
    printf("8x reference %d residual %.2f dB, mean %.6f\n",test,10*log10(err/power),sum/(N-W-2400));
    assert(err<power*.1 && fabs(sum/(N-W-2400))<.005);
}

static void paired_peaks(void) {
    for (int k=0; k<4; k++) {
        song_init(&s);
        s.instrument[0]=preset_sound(COLD_TREMOLO+k);
        s.amp[0]=amp_preset[k];
        engine_init(&e,&s,NULL);
        float peak=0;
        for (int i=0; i<4; i++) {
            note_on(&e,0,scale_note(&s,(int[]){0,3,7,12}[i]),0,100);
            engine_render(&e,x,RATE/2);
            note_off(&e,0);
            for (int j=0; j<RATE; j++) peak=fmaxf(peak,fabsf(x[j]));
        }
        printf("%s wet peak %.4f\n",preset[COLD_TREMOLO+k].name,peak);
        assert(peak>.01f && peak<.75f);
    }
}

int main(void) {
    format(); demo(); chokes(); instruments(); palm(); paired_peaks();
    for (int i=0; i<3; i++) reference(i);
    printf("Kit, amp, articulation, chokes, split render and fade passed. Song %zu Engine %zu\n",sizeof s,sizeof e);
}
