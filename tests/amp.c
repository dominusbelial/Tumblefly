// SPDX-License-Identifier: GPL-3.0-or-later
#define KIT_LIBRARY
#include "../tools/kitdemo.c"
#include "../tools/amp_phrases.h"
#include <math.h>

static Song song;
static Engine reference, candidate, outgoing;
static bool fill_lanes;
static float a[12*RATE], b[12*RATE];

// Preserve the scalar M52a insert as an oracle. In solo tests process
// four copies of the same input, returning only the original stem to
// the bus. A single centred guitar otherwise uses the scalar remainder.
void __real_amp_tracks(Engine *, float [][CONTROL][2], int, unsigned);
void __wrap_amp_tracks(Engine *e, float stem[][CONTROL][2], int n, unsigned mask) {
    if (e==&reference) {
        for (int t=0; t<TRACKS; t++) if (mask&(1u<<t))
            amp_block(e->amp+t,e->song.amp[t],stem[t],n);
        return;
    }
    if (fill_lanes) {
        int t=0;
        while (!(mask&(1u<<t))) t++;
        for (int k=1; k<4; k++) {
            int j=(t+k)%TRACKS;
            memcpy(stem[j],stem[t],n*sizeof *stem[t]);
            e->song.amp[j]=e->song.amp[t];
            mask|=1u<<j;
        }
    }
    __real_amp_tracks(e,stem,n,mask);
}

static void save(const float *x, int n, int k, char side) {
    static int16_t pcm[12*RATE];
    for (int i=0; i<2*n; i++) pcm[i]=x[i]*32767;
    char path[64];
    snprintf(path,sizeof path,"build/m55/amp-%d-%c.wav",k+1,side);
    remove(path);
    assert(sample_save(&(Sample){RATE,2,n,pcm},path));
}

static void phrase(int k, FILE *dump) {
    int row=k<4 ? 0 : SOLOS;
    if (k<4) string_phrase(&song,k,true);
    else {
        compose(&song);
        scene_restore(&song,&song.arrangement.scene[SOLOS].state,true,0);
        song.arrangement=(Arrangement){0};
        rock_phrase(&song,k-4,true);
    }
    int frames=((k<4 ? 4 : 2)*16*STEP_UNITS+song.bpm-1)/song.bpm, n=frames+RATE;
    assert(n<=6*RATE);
    fill_lanes=true;
    for (int pass=0; pass<3; pass++) {
        Engine *e=pass ? &candidate : &reference;
        float *out=pass ? b : a;
        engine_init(e,&song,NULL);
        engine_play(e,row,0,EMPTY);
        engine_render(e,out,frames);
        engine_tail(e);
        engine_render(e,out+2*frames,RATE);
        // A zero time-domain null implies zero difference at every DFT bin.
        if (pass) assert(!memcmp(a,b,2*n*sizeof(float)));
    }
    fill_lanes=false;
    double energy=0;
    for (int i=0; i<2*n; i++) energy+=a[i]*a[i];
    assert(energy>1 && isfinite(energy));
    printf("%s %d frames, exact null, identical spectrum\n",preset[amp_sound[k]].name,n);
    save(a,n,k,'A');
    save(b,n,k,'B');
    if (dump) assert(fwrite(b,sizeof(float),2*n,dump)==(size_t)2*n);
}

// Equality of every master sample is a stricter gate than 0.2 dB
// differences in peak and loudness, independent of scene boundaries.
static void scenes(const char *name) {
    char error[128];
    Bank bank={0};
    assert(song_load(&song,name,error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    engine_init(&candidate,&song,&bank);
    engine_init(&reference,&song,&bank);
    engine_play(&candidate,0,0,EMPTY);
    engine_play(&reference,0,0,EMPTY);
    unsigned seen=0;
    for (int i=0; i<210*RATE && !candidate.finished; i+=256) {
        engine_render(&candidate,a,256);
        engine_render(&reference,b,256);
        assert(!memcmp(a,b,512*sizeof(float)));
        assert(!memcmp(candidate.stem,reference.stem,sizeof candidate.stem));
        seen|=1u<<candidate.letter;
    }
    assert(candidate.finished && seen==(1u<<song.arrangement.length)-1);
    printf("%s all %d scenes exact\n",name,song.arrangement.length);
    bank_free(&bank);
}

static void lanes(void) {
    float x[TRACKS][CONTROL][2], y[TRACKS][CONTROL][2];
    AmpState state[TRACKS]={0};
    memset(candidate.amp,0,sizeof candidate.amp);
    for (int block=0; block<520; block++) {
        int n=1+block*13%CONTROL;
        for (int t=0; t<TRACKS; t++) {
            Amp p=amp_preset[(t+block/83)%AMP_PRESETS];
            if (t==3 && block>60 && block<110) p=(Amp){0};
            candidate.song.amp[t]=p;
            for (int i=0; i<n; i++) {
                float v=block>=130 && block<450 ? 0 : ((i+3*t+block)%19-9)*.05f;
                x[t][i][0]=v;
                x[t][i][1]=!t ? 0 : t<4 && block>40 ? -v : v;
            }
            memcpy(y[t],x[t],n*sizeof *x[t]);
            amp_block(state+t,p,y[t],n);
        }
        __real_amp_tracks(&candidate,x,n,TRACK_MASK);
        for (int t=0; t<TRACKS; t++) {
            assert(!memcmp(x[t],y[t],n*sizeof *x[t]));
            assert(state[t].tail==candidate.amp[t].tail);
        }
    }
}

static void fade(void) {
    song_init(&song);
    song.enabled=3;
    song.bpm=240;
    song.amp[0]=amp_preset[3];
    song.instrument[0]=preset_sound(GLASS_CLEAN);
    song.order[0][0]=song.order[0][1]=song.chain[0][0]=0;
    song.phrase[0][15][0]=make_step(45,0,90,NONE,0,0);
    for (int i=0; i<2; i++) {
        SongScene *c=&song.arrangement.scene[scene_add(&song,0)];
        c->bars=c->fade=1;
        c->transition=SCENE_FADE;
        if (i) c->state.enabled=0;
    }
    engine_init(&candidate,&song,NULL);
    engine_init(&outgoing,&song,NULL);
    candidate.outgoing=&outgoing;
    engine_play(&candidate,0,0,EMPTY);
    engine_render(&candidate,a,RATE);
    // Simulate a switch partway through a control ramp.
    Voice *voice=&candidate.voice[0][0];
    assert(voice->stage);
    voice->steady=false;
    voice->color_step=.001f;
    voice->delta=1e-7;
    float last=candidate.stem[0][0], step=0, peak=0;
    for (int i=0; i<AMP_RELEASE+150; i++) {
        engine_render(&candidate,b,1);
        float v=candidate.stem[0][0];
        peak=fmaxf(peak,fabsf(v));
        if (i==AMP_RELEASE) assert(fabsf(v-last)<.001f);
        step=fmaxf(step,fabsf(v-last));
        last=v;
        assert(outgoing.amp_mask==1 && candidate.fade_units);
        assert(outgoing.voice[0][0].steady && !outgoing.voice[0][0].color_step);
        if (i<AMP_RELEASE-1) assert(outgoing.amp[0].tail);
        else assert(!outgoing.amp[0].tail);
        if (i>=AMP_RELEASE) assert(!v && !candidate.stem[0][1]);
    }
    printf("AMP tail %d frames, peak %.6f, max step %.6f\n",AMP_RELEASE,peak,step);
    assert(peak>.005f && step<.04f && fabsf(candidate.stem[1][0])>.0001f);
}

int main(int argc, char **argv) {
    FILE *dump=argc>1 ? fopen(argv[1],"wb") : NULL;
    assert(argc==1 || dump);
    for (int k=0; k<AMP_PRESETS; k++) phrase(k,dump);
    if (dump) assert(!fclose(dump));
    else {
        scenes("app/songs/kit-demo.tfly");
        scenes("app/songs/tutorial3.tfly");
    }
    lanes();
    fade();
    return 0;
}
