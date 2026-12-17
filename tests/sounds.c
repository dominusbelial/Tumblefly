// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define TAU 6.283185307179586
static Engine e, ref;
static Song s, loaded;
static Bank bank;
static float audio[2*RATE*4];
static int16_t pcm[2*RATE*4], cycle[4800];

static int *setup(int type) {
    engine_stop(&e);
    e.song=s;
    int *p=e.song.instrument[0].param;
    p[TYPE]=type;
    p[ATTACK]=p[DECAY]=0;
    p[SUSTAIN]=100;
    p[CUTOFF]=19000;
    return p;
}

static float peak(const float *a, int n) {
    float result=0;
    for (int i=0; i<2*n; i++) {
        assert(isfinite(a[i]) && fabsf(a[i])<=1 && fpclassify(a[i])!=FP_SUBNORMAL);
        if (fabsf(a[i])>result) result=fabsf(a[i]);
    }
    return result;
}

// Project two Hann-windowed segments onto the expected fundamental.
// Compare adjacent frequency bins too, to catch a wrapped phase error.
static double power(int start, int n, double freq, double *phase) {
    double x=0,y=0;
    for (int i=0; i<n; i++) {
        double w=1-cos(TAU*i/n);
        double a=audio[2*(i+start)]*w;
        x+=a*cos(TAU*i*freq/RATE); y-=a*sin(TAU*i*freq/RATE);
    }
    *phase=atan2(y,x);
    return (x*x+y*y)/(n*n);
}

static void pitch_test(void) {
    for (int i=0; i<4800; i++) cycle[i]=26000*sin(TAU*440*i/RATE);
    bank.slot[7]=(Sample){RATE,1,4800,cycle};
    for (int type=SAMPLE; type<=MALLET; type++) {
        if (type==DRUM) continue;
        double worst=0;
        for (int key=0; key<128; key++) {
            int *p=setup(type);
            p[DETUNE]=0;
            p[DAMPING]=0;
            p[STRETCH]=100;
            p[ROOT_NOTE]=69; p[SLOT]=7; p[LOOP_ON]=1;
            double hz=440*exp2((key-69)/12.);
            int n=(int)fmax(2800,5*RATE/hz);
            int start=n/2;
            note_on(&e,0,key,0,100);
            engine_render(&e,audio,start+2*n);
            double a,b;
            double energy=power(start,n,hz,&a);
            assert(power(start+n,n,hz,&b)>1e-10 && energy>1e-8);
            double offset=remainder((b-a)/TAU-hz*n/RATE,1.);
            double cents=1200*log2(1+offset*RATE/(hz*n));
            if (fabs(cents)>worst) worst=fabs(cents);
            if (fabs(cents)>3) printf("%s key %d %.4f cents\n",type_name[type],key,cents);
            assert(fabs(cents)<3);
            // Also check for stronger peaks one spectral bin to either side.
            assert(energy>power(start,n,hz+RATE/(double)n,&a));
            assert(energy>power(start,n,hz-RATE/(double)n,&a));
        }
        printf("%s max pitch error %.4f cents\n",type_name[type],worst);
    }
    bank.slot[7]=(Sample){0};
}

static void zones(void) {
    static int16_t data[4][2000];
    int *p=setup(SAMPLE);
    p[ZONES]=4; p[TRACKING]=50;
    for (int z=0; z<4; z++) {
        int k=zone_slot(z);
        p[k]=z+2; p[k+1]=48+12*z;
        bank.slot[z+2]=(Sample){RATE,2,1000,data[z]};
        for (int j=0; j<1000; j++) {
            data[z][2*j]=j<500 ? 2000+z*5000 : -13000;
            data[z][2*j+1]=-data[z][2*j];
        }
    }
    for (int note=0; note<128; note++) {
        engine_stop(&e);
        int z=(note>=48)+(note>=60)+(note>=72);
        note_on(&e,0,note,0,100);
        Voice *v=&e.voice[0][0];
        assert(v->sample.slot==2+z && fabs(v->increment-exp2((note-48-12*z)/24.))<1e-12);
        engine_render(&e,audio,1);
        assert(fabsf(audio[0]-v->coeff[A3]*(2000+z*5000)/32768.f*.252f)<1e-6);
    }
    p[TRACKING]=0; p[LOOP_ON]=1; p[LOOP_START]=200; p[LOOP_END]=800;
    engine_stop(&e);
    note_on(&e,0,90,0,100);
    engine_render(&e,audio,4000);
    assert(e.voice[0][0].position==400 && e.voice[0][0].stage);
    float jump=0;
    for (int i=800; i<4000; i+=600) for (int j=i-180; j<i+10; j++) for (int c=0; c<2; c++)
        jump=fmaxf(jump,fabsf(audio[2*j+c]-audio[2*j+c-2]));
    assert(jump<.003f);
    printf("All 128 zone assignments, roots, tracking and stereo seam %.6f passed\n",jump);
    p[TRACKING]=100; p[ROOT4]=0; p[LOOP_START]=799;
    engine_stop(&e);
    note_on(&e,0,127,0,100);
    engine_render(&e,audio,4000);
    assert(e.voice[0][0].position>=799 && e.voice[0][0].position<800);
    for (int z=0; z<4; z++) bank.slot[z+2]=(Sample){0};
}

static void drums(void) {
    for (int m=0; m<DRUMS; m++) {
        int *p=setup(DRUM);
        p[DRUM_MODEL]=m;
        note_on(&e,0,60,0,100);
        engine_render(&e,audio,RATE*2);
        float attack=peak(audio,2000);
        assert(attack>.04f && peak(audio+RATE*3,RATE/2)<.001f);
    }
    puts("Eight drum attacks and decays passed");
}

static void morph(void) {
    int *p=setup(WAVETABLE);
    p[POSITION]=50;
    e.song.lfo[0][SHAPE]=LFO_SQUARE;
    e.song.lfo[0][HZ100]=2000;
    e.song.mod[0][TARGET]=0;
    e.song.mod[0][DEST]=MOD_POSITION;
    e.song.mod[0][AMOUNT]=100;
    e.song.order[0][0]=e.song.chain[0][0]=0;
    engine_play(&e,0,0,EMPTY);
    note_on(&e,0,24,0,100);
    float lo=5,hi=0,jump=0;
    for (int i=0; i< RATE; i+=CONTROL) {
        engine_render(&e,audio+2*i,CONTROL);
        float c=e.voice[0][0].color;
        lo=fminf(lo,c); hi=fmaxf(hi,c);
    }
    for (int i=2; i<2*RATE; i++) jump=fmaxf(jump,fabsf(audio[i]-audio[i-2]));
    printf("20 Hz square LFO wavetable sweep %.3f..%.3f, peak step %.5f\n",lo,hi,jump);
    assert(lo<.001f && hi>3.999f && jump<.06f);
}

// Check the track destination path (including a Butterfly on a different
// track) and require the routes to affect rendered sound, not just the UI.
static void modulation(void) {
    const int type[]={PLUCK,PLUCK,DRUM,DRUM,WAVETABLE,SUPERSAW,SUPERSAW,ORGAN,MALLET,GRANULAR,GRANULAR};
    _Static_assert(sizeof type/sizeof *type==DESTS-MOD_BRIGHT,"Check every new route");
    for (int dest=MOD_BRIGHT; dest<DESTS; dest++) {
        int *p=setup(type[dest-MOD_BRIGHT]);
        p[SLOT]=1;
        p[GRAIN_MS]=15;
        p[SPRAY]=0;
        e.song.enabled=129;
        e.song.order[0][7]=e.song.chain[0][0]=0;
        e.song.source[0].param[SOURCE_TYPE]=BUTTERFLY;
        e.song.source[0].param[BASS]=e.song.source[0].param[DENSITY]=0;
        e.song.lfo[0][SHAPE]=LFO_SQUARE;
        e.song.mod[0][FROM]=dest==MOD_POSITION ? LFOS : 0;
        e.song.mod[0][TARGET]=7;
        e.song.mod[0][DEST]=dest;
        e.song.mod[0][AMOUNT]=100;
        engine_play(&e,0,0,EMPTY);
        note_on(&e,7,60,0,90);
        ref=e;
        ref.song.mod[0][AMOUNT]=0;
        engine_render(&e,audio,12000);
        engine_render(&ref,audio+24000,12000);
        assert(e.mod[7][dest] && !e.mod[0][dest] && !ref.mod[7][dest]);
        assert(memcmp(audio,audio+24000,24000*sizeof(float)));
        e.song.enabled=1;
        engine_tracks(&e);
        assert(!e.mod[7][dest]);
    }
    for (int count=1; count<=7; count++) {
        int *p=setup(SUPERSAW);
        p[UNISON]=count;
        note_on(&e,0,55,0,100);
        engine_render(&e,audio,2048);
        bool stereo=false;
        for (int i=0; i<2048; i++) stereo|=audio[2*i]!=audio[2*i+1];
        assert(stereo==(count>1));
    }
    puts("All new mod routes, T8 Butterfly target and 1-7 saw stereo passed");
}

static void stability(void) {
    for (int t=SAMPLE; t<TYPES; t++) for (int high=0; high<2; high++) {
        int *p=setup(t);
        for (int i=ROOT_NOTE; i<SOUND_END; i++) p[i]=high ? param_max[i] : param_min[i];
        p[SLOT]=p[SLOT2]=p[SLOT3]=p[SLOT4]=1;
        p[LOOP_ON]=1;
        p[GAIN]=p[RESONANCE]=100;
        p[CUTOFF]=high ? 20000 : 30;
        e.song.order[0][0]=e.song.chain[0][0]=0;
        engine_play(&e,0,0,EMPTY);
        note_on(&e,0,high ? 127 : 0,0,100);
        engine_init(&ref,&e.song,&bank);
        engine_play(&ref,0,0,EMPTY);
        note_on(&ref,0,high ? 127 : 0,0,100);
        float buf[512], max=0;
        for (int i=0; i<2250; i++) {
            engine_render(&e,audio,256);
            engine_render(&ref,buf,127);
            engine_render(&ref,buf+254,129);
            assert(!memcmp(buf,audio,sizeof buf));
            max=fmaxf(max,peak(buf,256));
            for (int j=0; j<2; j++) assert(isfinite(e.stem[0][j]) && fabsf(e.stem[0][j])<6 &&
                                              fpclassify(e.stem[0][j])!=FP_SUBNORMAL);
        }
        assert(e.voice[0][0].stage && max<1);
        printf("%-10s %s 12 s peak %.5f\n",type_name[t],high ? "max" : "min",max);
    }
}

// Sweep the full MIDI range with both endpoints of every new control.
// Sample stems before the master can hide runaway resonance. Keep all
// other tracks silent, including the unrelated FX sends.
static void palette(void) {
    for (int type=ENSEMBLE; type<TYPES; type++) {
        int *p=setup(type);
        float high=0, low=1;
        for (int f=LP; f<FILTERS; f++) for (int extreme=0; extreme<2; extreme++) {
            for (int j=SECTION_SPREAD; j<SOUND_END; j++) p[j]=extreme ? param_max[j] : param_min[j];
            p[FILTER_TYPE]=f;
            p[CUTOFF]=extreme ? 20000 : 30;
            p[RESONANCE]=100;
            for (int key=0; key<128; key++) {
                clear_lanes(e.voice[0]);
                note_on(&e,0,key,0,100);
                float max=0;
                for (int block=0; block<16; block++) {
                    engine_render(&e,audio,256);
                    max=fmaxf(max,peak(audio,256));
                    for (int c=0; c<2; c++) {
                        float x=e.stem[0][c];
                        assert(isfinite(x) && fabsf(x)<4 && fpclassify(x)!=FP_SUBNORMAL);
                        assert(!e.stem[1][c]);
                    }
                }
                assert(max>1e-10f && max<1);
                high=fmaxf(max,high);
                low=fminf(max,low);
            }
        }
        printf("%-10s 128 keys x 5 filters x 2 extremes, peak %.7f..%.4f\n",type_name[type],low,high);
    }

    // Existing sources (including stereo and sample players) use the same
    // five responses. Check both axes of the pad and the LFO independently.
    for (int f=LP; f<FILTERS; f++) {
        for (int type=SINE; type<TYPES; type++) {
            int *p=setup(type);
            p[FILTER_TYPE]=f;
            p[CUTOFF]=800;
            p[SLOT]=1;
            note_on(&e,0,61,0,100);
            engine_render(&e,audio,4096);
            assert(peak(audio,4096)>.0001f);
        }
        for (int pad=0; pad<2; pad++) {
            int *p=setup(SAW);
            p[CUTOFF]=900;
            p[FILTER_TYPE]=f;
            e.song.order[0][0]=e.song.chain[0][0]=0;
            engine_play(&e,0,0,EMPTY);
            note_on(&e,0,55,0,100);
            ref=e;
            if (pad) {
                e.pad[0].live=pad_set(pad_set(PAD_LEFT,0,55),1,45);
                e.pads_active=true;
            } else {
                e.song.lfo[0][SHAPE]=LFO_SQUARE;
                e.song.mod[0][AMOUNT]=100;
            }
            float change=0;
            for (int i=0; i<64; i++) {
                engine_render(&e,audio,64);
                engine_render(&ref,audio+128,64);
                change=fmaxf(change,fabsf(e.stem[0][0]-ref.stem[0][0]));
            }
            assert(e.mod[0][MOD_CUTOFF] && (!pad || e.mod[0][MOD_RES]));
            assert(change>.001f);
        }
    }
    puts("All engine/filter pairs, LFO and XY stem changes passed");
}

static void transitions(void) {
    int *p=setup(SINE);
    p[CUTOFF]=600;
    p[RESONANCE]=55;
    note_on(&e,0,42,0,95);
    engine_render(&e,audio,1200);
    assert(e.voice[0][0].cache);
    ref=e;
    float prev=e.stem[0][0], step=0;
    for (int i=0; i<25; i++) {
        int mode=(i%5+i/5)%5;
        ref.song.instrument[0].param[FILTER_TYPE]=p[FILTER_TYPE]=mode;
        engine_render(&ref,audio,257);
        for (int j=0; j<257; j++) {
            float a[2];
            engine_render(&e,a,1);
            assert(!memcmp(a,audio+2*j,sizeof a));
            step=fmaxf(step,fabsf(e.stem[0][0]-prev));
            prev=e.stem[0][0];
        }
        Voice *v=&e.voice[0][0];
        assert(v->filter.mode==mode && !v->filter.fade && (!i || !v->cache));
    }
    assert(step<.03f);
    printf("Held-note switches out of cache, peak stem step %.6f\n",step);

    // Hit resonance at every integer cutoff, then let a maximum-Q impulse
    // ring down at the slowest cutoff while the voice is still running.
    p=setup(MEMBRANE);
    p[FILTER_TYPE]=LADDER;
    p[RESONANCE]=100;
    for (int hz=30; hz<=20000; hz++) {
        p[CUTOFF]=hz;
        clear_lanes(e.voice[0]);
        note_on(&e,0,69,0,100);
        engine_render(&e,audio,128);
        assert(peak(audio,128)>0 && fabsf(e.stem[0][0])<2);
    }
    p[CUTOFF]=30;
    p[SKIN_DAMP]=100;
    clear_lanes(e.voice[0]);
    note_on(&e,0,43,0,100);
    for (int i=0; i<40; i++) {
        engine_render(&e,audio,RATE);
        assert(peak(audio,RATE)<1);
    }
    for (int i=0; i<4; i++) assert(!e.voice[0][0].filter.z[0][i]);
    puts("Ladder sweep and maximum resonance decay passed");
}

static void controls(void) {
    static const int first[]={SECTION_SPREAD,VOWEL,BREATH,TENSION,SUB_LEVEL,CHIP_WAVE,SOUND_END};
    for (int t=ENSEMBLE; t<TYPES; t++) {
        for (int f=first[t-ENSEMBLE]; f<first[t-ENSEMBLE+1]; f++) {
            int *p=setup(t);
            p[CUTOFF]=1200;
            p[f]=param_min[f];
            ref=e;
            ref.song.instrument[0].param[f]=param_max[f];
            for (int i=0; i<2; i++) {
                Engine *a=i ? &ref : &e;
                note_on(a,0,48,0,100);
                engine_render(a,audio+16384,2048);
                note_on(a,0,67,0,100);
                engine_render(a,audio+8192*i,4096);
            }
            assert(memcmp(audio,audio+8192,8192*sizeof(float)));
            assert(e.stem[0][0]!=ref.stem[0][0]);
        }
    }
    int *p=setup(ANALOG);
    p[GLIDE]=100;
    note_on(&e,0,48,0,100);
    note_on(&e,0,60,0,100);
    assert(e.voice[0][1].synth.glide==-.5f);
    engine_render(&e,audio,4800);
    assert(fabsf(e.voice[0][1].synth.glide)<.006f);
    puts("New engine controls and octave glide passed");
}

// Compare dry stems before the nonlinear master, including cached waves,
// stereo engines, sample playback and the independent LOOP player.
static void trim_gain(void) {
    const int db[]={0,-12,12,24};
    for (int kind=0; kind<=TYPES; kind++) {
        Song a=s;
        a.enabled=1;
        int *p=a.instrument[0].param;
        assert(!p[TRIM]);
        p[TYPE]=kind==TYPES ? SAMPLE : kind;
        p[SLOT]=1;
        p[PAN]=-25;
        if (kind==TYPES) {
            a.source[0].param[SOURCE_TYPE]=LOOP;
            a.source[0].param[L_LENGTH]=1;
        }
        float baseline[128][2], high=0;
        for (int j=0; j<4; j++) {
            p[TRIM]=db[j];
            engine_init(&e,&a,&bank);
            if (kind==TYPES) engine_play(&e,0,0,EMPTY);
            else note_on(&e,0,60,0,100);
            double scale=pow(10,db[j]/20.);
            for (int i=0; i<128; i++) {
                engine_render(&e,audio,CONTROL);
                for (int c=0; c<2; c++) {
                    float x=e.stem[0][c];
                    if (!j) baseline[i][c]=x;
                    high=fmaxf(high,fabsf(baseline[i][c]));
                    assert(fabs(x-baseline[i][c]*scale)<2e-6);
                }
            }
        }
        assert(high>1e-5f);
        if (kind==TYPES) {
            e.song.instrument[0].param[TRIM]=0;
            engine_render(&e,audio,2*CONTROL);
            assert(fabsf(e.player[0].filter.coeff[LEFT_GAIN]-p[GAIN])<.001f);
        }
    }
    puts("TRIM dry stem ratios at 0, -12, +12 and +24 dB passed for 20 engines and LOOP");
}

static void trim_safety(void) {
    static int16_t full[RATE];
    for (int i=0; i<RATE; i++) full[i]=i%96<48 ? INT16_MIN : INT16_MAX;
    bank.slot[2]=(Sample){RATE,1,RATE,full};
    Song a=s;
    a.enabled=1;
    int *p=a.instrument[0].param;
    p[TYPE]=SAMPLE; p[SLOT]=2; p[TRIM]=24;
    p[GAIN]=p[SUSTAIN]=a.volume[0]=100;
    p[ATTACK]=p[DECAY]=0;
    a.send[0][0]=a.send[0][1]=100;
    a.bus[FEEDBACK]=95;
    a.bus[DELAY_MIX]=a.bus[ROOM_MIX]=a.bus[ROOM_DECAY]=100;
    a.fx[DELAY_MODE]=D_MS; a.fx[FREE_MS]=20;
    for (int hall=0; hall<=1; hall++) for (int limit=0; limit<=1; limit++) {
        a.fx[REVERB]=hall;
        a.fx[PING_PONG]=hall;
        a.fx[LIMITER]=limit;
        engine_init(&e,&a,&bank);
        note_on(&e,0,60,0,100);
        float max=0, dry=0, tail=0;
        for (int i=0; i<12*RATE/CONTROL; i++) {
            engine_render(&e,audio,CONTROL);
            float x=peak(audio,CONTROL);
            assert(x<=(limit ? LIMIT_CEILING : 1.f));
            max=fmaxf(max,x);
            dry=fmaxf(dry,fabsf(e.stem[0][0]));
            if (i==RATE/CONTROL) assert(e.bus.echo_left && e.bus.room_left);
            if (i>11*RATE/CONTROL) tail=fmaxf(tail,x);
        }
        assert(dry>6 && max>=.94f && tail<.001f);
        printf("Full scale +24 dB %s %s: stem %.4f master %.4f tail %.7f\n",
               hall ? "Hall" : "Room",limit ? "limiter" : "soft clip",dry,max,tail);
    }
    bank.slot[2]=(Sample){0};
}

static void storage(void) {
    const char *path="build/pack.tfly";
    char error[100];
    Song a=s;
    assert(song_load(&loaded,"app/songs/demo.tfly",error,sizeof error));
    for (int i=0; i<INSTRUMENTS; i++) assert(!loaded.instrument[i].param[TRIM]);
    a.instrument[0].param[TRIM]=-12;
    for (int t=SAMPLE; t<TYPES; t++) {
        int *p=a.instrument[t].param;
        for (int i=0; i<PARAMS; i++) p[i]=param_max[i];
        p[TYPE]=t;
        if (t-SAMPLE<MODS) a.mod[t-SAMPLE][DEST]=DESTS-1-(t-SAMPLE);
    }
    assert(scene_add(&a,0)==0);
    a.arrangement.scene[0].sounds=1;
    a.arrangement.scene[0].state.instrument[0].param[TRIM]=12;
    a.arrangement.scene[0].state.instrument[CHIP].param[FILTER_TYPE]=BP;
    a.arrangement.scene[0].state.instrument[VOICE].param[VOWEL]=17;
    assert(song_save(&a,path) && song_load(&loaded,path,error,sizeof error));
    assert(!memcmp(&loaded,&a,sizeof a));
    int bad[]={TYPE,LOOP_END,SPLIT3,ZONES,ROOT4,DRUM_MODEL,UNISON,MATERIAL,GRAIN_MS,POSITION,TRANSPOSE,FILTER_TYPE,GLIDE,VOWEL,CHIP_WAVE,TRIM};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        int *p=a.instrument[7].param, k=bad[i], old=p[k];
        p[k]=k==LOOP_END || k==SPLIT3 ? old-1 : param_max[k]+1;
        assert(song_save(&a,path) && !song_load(&loaded,path,error,sizeof error) && strstr(error,"line"));
        p[k]=old;
        assert(!memcmp(&loaded,&a,sizeof a));
    }
    assert(song_save(&a,path));
    puts("Patch and scene round trip, malformed and crossed ranges passed");
}

static void render_presets(void) {
    char path[96], error[80];
    Song a=s;
    int count[RECORDINGS]={0};
    float loudest=0;
    for (int i=0; i<PRESETS; i++) {
        Instrument patch=preset_sound(i);
        assert(preset[i].name && preset_id(&patch)==i && preset_category(&patch)==preset[i].category);
        for (int j=0; j<i; j++) assert(strcmp(preset[i].name,preset[j].name));
        count[preset[i].category]++;
        if (i && !(i%INSTRUMENTS)) {
            assert(song_save(&a,"build/presets-first.tfly") && song_load(&loaded,"build/presets-first.tfly",error,sizeof error));
            assert(!memcmp(&loaded,&a,sizeof a));
            a=s;
        }
        a.instrument[i%INSTRUMENTS]=patch;
        engine_init(&e,&s,&bank);
        e.song.instrument[0]=patch;
        int n=0;
        for (int j=0; j<4; j++) {
            const int degree[]={0,3,7,12};
            int key=scale_note(&s,degree[j]);
            if (preset[i].category>=CAT_808) key=60;
            if (patch.param[TYPE]==ANALOG && preset[i].category==CAT_BASS) key-=12;
            note_on(&e,0,key,0,100);
            engine_render(&e,audio+2*n,RATE/2);
            note_off(&e,0);
            n+=RATE/2;
        }
        engine_render(&e,audio+2*n,RATE*2);
        n+=RATE*2;
        float max=peak(audio,n);
        printf("%02d %-11s %-10s %-10s peak %.4f\n",i,preset[i].name,category_name[preset[i].category],
               type_name[patch.param[TYPE]],max);
        assert(max>.01f && max<.75f);
        loudest=fmaxf(loudest,max);
        snprintf(path,sizeof path,"build/presets/%02d-%s.wav",i,preset[i].name);
        for (char *c=path; *c; c++) if (*c==' ') *c='-';
        for (int j=0; j<2*n; j++) pcm[j]=audio[j]*32767;
        remove(path);
        assert(sample_save(&(Sample){RATE,2,n,pcm},path));
    }
    for (int i=0; i<CAT_LIVE; i++) assert(count[i]);
    assert(song_save(&a,"build/presets.tfly") && song_load(&loaded,"build/presets.tfly",error,sizeof error));
    assert(!memcmp(&loaded,&a,sizeof a));
    printf("%d presets passed, highest peak %.4f\n",PRESETS,loudest);
    assert(song_load(&a,"app/songs/sounds.tfly",error,sizeof error) && song_bars(&a)==8);
    engine_init(&e,&a,&bank);
    engine_play(&e,0,0,EMPTY);
    float max=0;
    for (int i=0; i<20; i++) {
        engine_render(&e,audio,RATE);
        max=fmaxf(max,peak(audio,RATE));
    }
    for (int t=0; t<TRACKS; t++) assert(e.peak[t]>.01f);
    printf("Sounds 20 s peak %.4f\n",max);
    assert(max<.75f);
}

int main(void) {
    song_init(&s);
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    engine_init(&e,&s,&bank);
    trim_gain();
    trim_safety();
    engine_init(&e,&s,&bank);
    storage();
    pitch_test();
    zones();
    drums();
    morph();
    modulation();
    stability();
    palette();
    controls();
    transitions();
    render_presets();
    bank_free(&bank);
}
