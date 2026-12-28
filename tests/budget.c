// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include <pthread.h>
#include <unistd.h>
#include <assert.h>
#include <stdlib.h>
#include <math.h>
#include <stdio.h>
#include <time.h>
#include <string.h>

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}

static Engine e;
static Jam jam;
static Capture input;

static void *writer(void *arg) {
    (void)arg;
    while (atomic_load(&jam.enabled)) {
        assert(jam_drain(&jam));
        nanosleep(&(struct timespec){.tv_nsec=4000000},NULL);
    }
    assert(jam_end(&jam));
    return NULL;
}

// Same eight-track mixer and 32 sustained notes for each source. Subtract
// the no-voice run to exclude bus and transport overhead. Retrigger drum
// transients and other voices at the same 64 ms interval.
static double measure(const Bank *bank, int type, int filter) {
    Song s;
    song_init(&s);
    int *p=s.instrument[0].param;
    p[TYPE]=type;
    p[FILTER_TYPE]=filter;
    p[SUSTAIN]=100;
    p[LOOP_ON]=1;
    p[GRAIN_MS]=10; p[GRAIN_DENSITY]=100;
    p[SLOT]=1;
    for (int t=0; t<TRACKS; t++) s.order[0][t]=0;
    s.chain[0][0]=0;
    engine_init(&e,&s,bank);
    engine_play(&e,0,0,EMPTY);
    float out[512];
    const int blocks=RATE*4/256;
    double start=now();
    for (int i=0; i<blocks; i++) {
        if (type!=EMPTY && i%12==0)
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICE_BUDGET/TRACKS; k++)
                note_on(&e,t,45+t+5*k,0,80);
        engine_render(&e,out,256);
    }
    return now()-start;
}

// Measure the live callback's render_block, including command polling,
// monitor, jam copies and snapshot publication. Drain queues and compare
// float PCM outside the timer. Alternate order to reduce warm-up bias.
static void view_budget(const Song *song, const Bank *bank) {
    static Queue q;
    enum { N=RATE*10/256 };
    static float reference[N][512];
    float src[512], out[512], window[4096];
    for (int i=0; i<512; i++) src[i]=.15f*sinf(.025f*i);
    atomic_store(&q.jam.enabled,JAM_RUNNING);
    atomic_store(&q.input.gain,80);
    for (int trial=0; trial<4; trial++) {
        int on=trial==1 || trial==2;
        atomic_store(&q.view.enabled,on);
        engine_init(&e,song,bank);
        engine_play(&e,0,0,EMPTY);
        double total=0, max=0;
        int late=0;
        for (int i=0; i<N; i++) {
            capture_feed(&q.input,src,256);
            double start=now();
            render_block(&q,&e,out,256);
            double dt=now()-start;
            total+=dt;
            if (dt>max) max=dt;
            late+=dt*RATE>256;
            if (!trial) memcpy(reference[i],out,sizeof out);
            else assert(!memcmp(reference[i],out,sizeof out));
            if (on && i%6==5) {
                assert(view_pull(&q.view,window,2048)==1536);
                assert(!memcmp(window+3584,out,sizeof out));
            }
            atomic_store(&q.jam.tail,atomic_load(&q.jam.head));
            atomic_store(&q.read,atomic_load(&q.write));
        }
        view_pull(&q.view,NULL,0);
        assert(!atomic_load(&q.jam.drops));
        printf("8-track REC + monitor VIEW %s: %.3f us/callback, max %.3f ms, %d late, 0 drops\n",
               on ? "on" : "off",1e6*total/N,1e3*max,late);
    }
}

static void owner(const Bank *bank) {
    Song s;
    char error[96];
    assert(song_load(&s,"tests/fixtures/owner-4tools.tfly",error,sizeof error));
    engine_init(&e,&s,bank);
    engine_play(&e,0,0,EMPTY);
    float out[512];
    const int seconds=20;
    for (int stopped=0; stopped<=1; stopped++) {
        if (stopped) {
            engine_stop(&e);
            engine_render(&e,out,256);
            for (int j=0; j<512; j++) assert(out[j]==0);
        }
        double start=now();
        for (int i=0; i<seconds*RATE/256; i++) engine_render(&e,out,256);
        double elapsed=now()-start;
        printf("%s %ds in %.6fs = %.2fx realtime, %llu notes\n",
               stopped ? "stopped" : "owner 4 tools",seconds,elapsed,seconds/elapsed,
               stopped ? 0ULL : (unsigned long long)e.serial);
        assert(e.serial);
        for (int j=0; j<512; j++) assert(isfinite(out[j]) && (!stopped || !out[j]));
    }
    static Engine candidate;
    engine_init(&candidate,&s,bank);
    for (int preview=0; preview<=1; preview++) {
        engine_play(&e,0,0,EMPTY);
        assert(!chdir("build/record-fixture"));
        assert(jam_begin(&jam));
        pthread_t thread;
        assert(!pthread_create(&thread,NULL,writer,NULL));
        double start=now();
        for (int i=0; i<seconds*RATE/256; i++) {
            // The app produces at 1x; pace at 2x so the writer is checked with
            // margin, not against a shared CI disk at unbounded render speed.
            while ((double)i*256/RATE>2*(now()-start))
                nanosleep(&(struct timespec){.tv_nsec=1000000},NULL);
            if (preview && !(i%64)) engine_browse(&e,&candidate,1,(i/64)%SOURCES);
            engine_render(&e,out,256);
            jam_push(&jam,out,256);
        }
        double elapsed=now()-start;
        atomic_store(&jam.enabled,0);
        assert(!pthread_join(thread,NULL));
        assert(!atomic_load(&jam.drops) && jam.frames==RATE*seconds);
        remove(jam.path);
        assert(!chdir("../.."));
        printf("Owner + REC paced at 2x, preview %s (0 drops) %ds in %.6fs\n",
               preview ? "T2" : "off",seconds,elapsed);
    }
}

// Sustained stereo clip per track, with time compression and expansion.
// Include mixing, transport and all matching searches in the per-frame cost.
static void stretch_budget(void) {
    static int16_t pcm[2*RATE*3];
    Bank bank={0};
    Song s;
    song_init(&s);
    s.bpm=137;
    s.instrument[0].param[TYPE]=SAMPLE;
    for (int i=0; i<3*RATE; i++) {
        pcm[2*i]=11000*sin(.039*i)+9000*sin(.091*i);
        pcm[2*i+1]=14000*sin(.056*i);
    }
    bank.slot[0]=(Sample){RATE,2,3*RATE,pcm};
    for (int t=0; t<TRACKS; t++) {
        int *p=s.source[t].param;
        p[SOURCE_TYPE]=LOOP;
        p[L_LENGTH]=2+t%2;
        p[L_FIT]=FIT_STRETCH;
        s.send[t][0]=s.send[t][1]=40;
    }
    engine_init(&e,&s,&bank);
    engine_play(&e,0,0,EMPTY);
    float out[512];
    double start=now();
    int frames=20*RATE;
    for (int i=0; i<frames; i+=256) {
        engine_render(&e,out,256);
        for (int j=0; j<512; j++) assert(isfinite(out[j]) && fabsf(out[j])<=1);
    }
    double elapsed=now()-start;
    for (int t=0; t<TRACKS; t++) assert(e.peak[t]>0 && e.player[t].pass>=5);
    assert(!e.serial);
    printf("8 stereo LOOP STRETCH + sends 20s in %.6fs = %.2fx realtime, %.2f ns/sample (%.2f ns/track/sample)\n",
           elapsed,20/elapsed,1e9*elapsed/frames,1e9*elapsed/(frames*TRACKS));
}

static void full_fx(Song *s) {
    int *f=s->fx;
    f[DELAY_MODE]=D8T; f[PING_PONG]=1;
    f[REVERB]=HALL; f[HALL_SIZE]=100;
    f[DUCK_KEY]=1; f[DUCK_AMOUNT]=70; f[DUCK_MASK]=TRACK_MASK;
    f[GLUE]=75; f[WARMTH]=35; f[LIMITER]=1;
    f[EQ_LOW]=3; f[EQ_MID]=-2; f[EQ_HIGH]=4;
}

// Fixed stereo stems, one effect at a time. Subtract the same dry mixer.
static void effects_budget(void) {
    static const char *const label[]={"Dry bus","Sync","Ping-pong","Room","Hall","Duck","Glue","Limiter","Warmth","EQ","Full"};
    Song s;
    float stem[TRACKS][CONTROL][2], out[CONTROL*2];
    double dry=0;
    for (int i=0; i<=10; i++) {
        song_init(&s);
        for (int t=0; t<TRACKS; t++) {
            s.send[t][0]=i==1 || i==2 || i==10 ? 60 : 0;
            s.send[t][1]=i==3 || i==4 || i==10 ? 60 : 0;
            for (int j=0; j<CONTROL; j++) {
                stem[t][j][0]=0.09f*sinf(0.098175f*j);
                stem[t][j][1]=0.08f*cosf(0.19635f*j);
            }
        }
        if (i==1 || i==2) s.fx[DELAY_MODE]=D8T;
        if (i==2) s.fx[PING_PONG]=1;
        if (i==4) s.fx[REVERB]=HALL;
        if (i==5) {
            s.fx[DUCK_KEY]=1; s.fx[DUCK_AMOUNT]=70; s.fx[DUCK_MASK]=TRACK_MASK;
        }
        if (i==6) s.fx[GLUE]=75;
        if (i==7) s.fx[LIMITER]=1;
        if (i==8) s.fx[WARMTH]=35;
        if (i==9) s.fx[EQ_LOW]=3;
        if (i==10) full_fx(&s);
        engine_init(&e,&s,NULL);
        double start=now();
        for (int j=0; j<20*RATE/CONTROL; j++) {
            // Ducking changes its inputs. Refill on every pass for a fair comparison.
            float input[TRACKS][CONTROL][2];
            memcpy(input,stem,sizeof input);
            bus_block(&e,input,out,CONTROL);
        }
        double cost=(now()-start)*1e9/(20*RATE);
        if (!i) dry=cost;
        printf("FX %-10s %.2f ns/sample (increment %+.2f)\n",label[i],cost,cost-dry);
    }
}

// Alternate keys while both transports run for the entire incoming bar.
// Include the transition copy in the largest observed render block.
static void arrangement_budget(const Bank *bank) {
    static Engine outgoing;
    Song s;
    char error[96];
    assert(song_load(&s,"tests/fixtures/owner-4tools.tfly",error,sizeof error));
    for (int i=0; i<2; i++) {
        assert(scene_add(&s,0)==i);
        SongScene *c=&s.arrangement.scene[i];
        c->bars=1;
        c->transpose=i*2;
    }
    s.arrangement.loop=1;
    for (int test=0; test<6; test++) {
        int mode=test%2 ? SCENE_FADE : SCENE_CUT;
        if (test==4) full_fx(&s);
        if (test==2) {
            for (int j=0; j<2; j++) {
                SongScene *c=&s.arrangement.scene[j];
                c->state.bpm=s.bpm+20*j;
                c->ramp=1;
                for (int t=0; t<TRACKS; t++) c->state.send[t][0]=c->state.send[t][1]=70;
            }
        }
        for (int i=0; i<2; i++) s.arrangement.scene[i].transition=mode;
        engine_init(&e,&s,bank);
        engine_init(&outgoing,&s,bank);
        e.outgoing=&outgoing;
        engine_play(&e,0,0,EMPTY);
        float out[512];
        enum { BLOCKS=20*RATE/256 };
        double ms[BLOCKS], start=now(), peak=0;
        unsigned revision[BLOCKS];
        for (int i=0; i<20*RATE/256; i++) {
            double at=now();
            engine_render(&e,out,256);
            double elapsed=now()-at;
            if (elapsed>peak) peak=elapsed;
            ms[i]=elapsed*1000;
            revision[i]=e.revision;
            for (int j=0; j<512; j++) assert(isfinite(out[j]) && fabsf(out[j])<=1);
        }
        assert(e.revision>5 && e.playing);
        printf("Owner arrangement %s%s 20s = %.2fx realtime, max %.3f ms/block\n",
               mode==SCENE_CUT ? "CUT" : "FADE",test>=4 ? " + FX + ramp" : test>=2 ? " + sends + ramp" : "",20/(now()-start),peak*1000);
        if (test==5) {
            // Print after measurement so console IO cannot stall a switch.
            printf("FADE block   -2     -1      0     +1     +2    rest max (block offset), ms\n");
            for (int i=2; i+2<BLOCKS; i++) if (revision[i]!=revision[i-1]) {
                int at=i+2;
                for (int j=i+3; j<BLOCKS && revision[j]==revision[i]; j++)
                    if (j==i+3 || ms[j]>ms[at]) at=j;
                printf("FADE %5d",i);
                for (int j=i-2; j<=i+2; j++) printf(" %6.3f",ms[j]);
                printf(" %6.3f (+%d)\n",ms[at],at-i);
            }
        }
    }
}

static int compare_time(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

static void tutorial_budget(const Bank *bank, int take) {
    static Queue q;
    static Song s;
    enum { BLOCKS=210*RATE/256+1 };
    static double ms[BLOCKS], sorted[BLOCKS];
    float src[512], out[512];
    char error[96];
    const char *title[]={"Tutorial","LowWater","Held","Rime","RimeFade"};
    assert(song_load(&s,take>=3 ? "app/songs/tutorial3.tfly" : take ? "app/songs/tutorial2.tfly" : "app/songs/tutorial.tfly",error,sizeof error));
    // Stress an edited copy from H into I, away from the full band.
    if (take==4) s.arrangement.scene[7].transition=SCENE_FADE;
    for (int j=0; j<512; j++) src[j]=.15f*sinf(.025f*j);
    atomic_store(&q.jam.enabled,JAM_RUNNING);
    atomic_store(&q.input.gain,80);
    for (int on=0; on<2; on++) {
        atomic_store(&q.view.enabled,on);
        engine_init(&e,&s,bank);
        engine_init(&q.outgoing,&s,bank);
        e.outgoing=&q.outgoing;
        engine_play(&e,0,0,EMPTY);
        int n=0, late=0, first[SCENES+1]={0}, peak[SCENES]={0};
        while (!e.finished && n<BLOCKS) {
            int prev=e.letter;
            atomic_store(&q.fill,take==2 && prev==9 && e.tempo_clock>=4*bar_units(&e.song));
            capture_feed(&q.input,src,256);
            double at=now();
            render_block(&q,&e,out,256);
            ms[n]=(now()-at)*1000;
            if (prev!=e.letter) first[e.letter]=n;
            late+=ms[n]*RATE>256000;
            int voices=0;
            for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                voices+=!!e.voice[t][k].stage+(e.fade_units && q.outgoing.voice[t][k].stage);
            if (voices>peak[e.letter]) peak[e.letter]=voices;
            if (on) view_pull(&q.view,NULL,0);
            atomic_store(&q.jam.tail,atomic_load(&q.jam.head));
            atomic_store(&q.read,atomic_load(&q.write));
            n++;
        }
        assert(e.finished && !atomic_load(&q.jam.drops));
        if (take>=3) assert(n==(9675643+255)/256);
        int last=s.arrangement.length;
        first[last]=n;
        for (int i=0; i<=last; i++) {
            int a=i==last ? 0 : first[i], b=i==last ? n : first[i+1];
            assert(b>a);
            double total=0;
            for (int j=a; j<b; j++) total+=ms[j];
            memcpy(sorted,ms+a,(b-a)*sizeof *ms);
            qsort(sorted,b-a,sizeof *ms,compare_time);
            printf("%s VIEW %d %c mean %.3f p95 %.3f max %.3f us",
                title[take],on,i==last ? '*' : 'A'+i,
                1000*total/(b-a),1000*sorted[(b-a)*95/100],1000*sorted[b-a-1]);
            if (i==last) printf(", %d blocks, %d late, 0 drops\n",n,late);
            else printf(", %d blocks, voices %d, before/entry %.3f/%.3f us\n",b-a,peak[i],a ? 1000*ms[a-1] : 0,1000*ms[a]);
        }
    }
}

int main(void) {
    static Song s;
    Bank bank={0};
    char error[96];
    assert(song_load(&s,"tests/fixtures/prism-drift.tfly",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    if (!access("build/soundpack/00.wav",F_OK)) assert(pack_load(&bank,"build"));
    owner(&bank);
    double idle=measure(&bank,EMPTY,LP), worst=0, most=0;
    int modern=ENSEMBLE;
    int heavy=PLUCK;
    for (int i=0; i<TYPES; i++) {
        double sec=measure(&bank,i,LP);
        printf("%-10s %.2f ns/voice/sample\n",type_name[i],(sec-idle)*1e9/(RATE*4*VOICE_BUDGET));
        if (i>=PLUCK && i<=GRANULAR && sec>worst) { worst=sec; heavy=i; }
    }
    // Saw never uses the wave cache. Report filter cost against its old LP.
    double lp=0;
    for (int f=0; f<FILTERS; f++) {
        double cost=(measure(&bank,SAW,f)-idle)*1e9/(RATE*4*VOICE_BUDGET);
        if (!f) lp=cost;
        printf("Saw + %-7s %.2f ns/voice/sample (increment %+.2f)\n",filter_name[f],cost,cost-lp);
    }
    for (int i=ENSEMBLE; i<TYPES; i++) {
        double sec=measure(&bank,i,LADDER);
        printf("%-10s + Ladder %.2f ns/voice/sample\n",type_name[i],(sec-idle)*1e9/(RATE*4*VOICE_BUDGET));
        if (sec>most) { most=sec; modern=i; }
    }
    for (int trial=0; trial<28; trial++) {
        bool looping=trial==4;
        int pass=trial-(trial>=4);
        if (pass==10 && !bank.pack) continue;
        if (pass>=8) full_fx(&s);
        int tracks=pass==4 ? 3 : pass>=3 ? TRACKS : 4;
        // Pass 4 leaves five expensive generators in the song but switches them off.
        s.enabled=(1<<tracks)-1;
        if (pass) {
            s.bpm=240;
            s.automation.count=0;
            s.bus[ROOM_DECAY]=100;
            s.bus[FEEDBACK]=95;
            for (int i=0; i<tracks; i++) s.send[i][0]=s.send[i][1]=100;
            for (int t=0; t<tracks; t++) {
                int *p=s.source[t].param;
                p[SOURCE_TYPE]=t<tracks/2 ? TUMBLER : BUTTERFLY;
                p[N_SIDES]=8; p[N_BALLS]=12; p[THRESHOLD]=0; p[TIMING]=FREE;
                p[GRAVITY]=2500; p[SPIN]=36;
                p[TWIN]=p[BASS]=1; p[SPEED]=30; p[CHAOS]=40;
                p[DIVISION]=2; p[DENSITY]=100; p[PATCH_ID]=1;
                if (pass>=7) {
                    static const int motion[]={SWARM,SWARM,SWARM,PENDULUMS,PENDULUMS,RAIN,DOUBLE_PENDULUM,RINGS};
                    p[SOURCE_TYPE]=motion[t];
                    p[N_BOBS]=BOBS; p[CYCLE]=0;
                    p[N_BOIDS]=BOIDS; p[COHESION]=p[FLOCK_SPEED]=100;
                    p[BANDS]=8; p[ZONE_RATE]=12; p[FLOCK_GRID]=FREE;
                    p[DROP_RATE]=60; p[RIPPLE_SPEED]=40; p[N_STONES]=STONES;
                    p[SECOND_PAIR]=1; p[NOTE_RATE]=20; p[START_ANGLE]=175;
                    p[N_RINGS]=LOOPS;
                    for (int j=0; j<LOOPS; j++) {
                        int *r=p+j*RING_FIELDS;
                        r[R_STEPS]=r[R_HITS]=32; r[PROBABILITY]=100;
                    }
                }
                if (pass==6) {
                    p[SOURCE_TYPE]=ORRERY+t%3;
                    p[N_PLANETS]=PLANETS; p[PICKUPS]=4; p[RATIO_SET]=FOUR_TO_SEVEN;
                    p[N_FLIES]=FLIES; p[COUPLING]=100; p[FREQ_SPREAD]=100; p[FLASH_GRID]=FREE;
                    p[NOTE_CAP]=VOICES; p[GENERATION]=0; p[FILL]=100;
                    p[DRAWN]=1;
                    for (int i=0; i<STEPS; i++) s.source[t].cells[i]=255;
                }
            }
            if (pass==11) {
                s.progression=(Progression){2,{{0,MAJ7,1},{7,DOM7,1}}};
                for (int t=0; t<TRACKS; t++)
                    s.arpeg[t]=(Arpeggiator){ARPEG_CHORD,ARPEG_HARMONY,ARPEG_32T,1,100,0,1,1};
            }
            if (pass==9 || pass==11) {
                heavy=modern;
                s.instrument[1]=default_instrument;
                s.instrument[1].param[TYPE]=heavy;
                s.instrument[1].param[FILTER_TYPE]=LADDER;
                s.instrument[1].param[SUSTAIN]=100;
            }
            if (pass==5) {
                s.instrument[1]=default_instrument;
                s.instrument[1].param[TYPE]=heavy;
                s.instrument[1].param[SLOT]=1;
                s.instrument[1].param[GRAIN_MS]=10;
                s.instrument[1].param[GRAIN_DENSITY]=100;
                s.instrument[1].param[SUSTAIN]=100;
            }
            if (pass==12) {
                // Same full motion stress as the pack, with 90 stereo regions.
                KeyMap *map=calloc(1,sizeof *map);
                assert(map);
                strcpy(map->name,"PIANO");
                bank.map[bank.maps++]=map;
                map->roots=30;
                map->layers=3;
                for (int z=0; z<30; z++) for (int l=0; l<3; l++) {
                    map->key[z]=21+3*z;
                    map->velocity[l]=40*(1+l);
                    Region *r=&map->region[z][l];
                    r->sample=(Sample){RATE,2,RATE,malloc(4*RATE)};
                    assert(r->sample.pcm);
                    for (int k=0; k<2*RATE; k++)
                        r->sample.pcm[k]=4000*(l+1)*sin(.02*(k/2)*(1+z*.1));
                    r->start=RATE/3;
                    r->end=RATE*4/5;
                }
                heavy=SAMPLE;
                for (int t=0; t<TRACKS; t++) {
                    s.arpeg[t]=default_arpeg;
                    s.source[t].param[PATCH_ID]=t;
                    s.instrument[t]=map_patch(map);
                    s.instrument[t].param[RELEASE]=3000;
                }
            }
            if (pass==10) {
                heavy=SAMPLE;
                for (int t=0; t<TRACKS; t++) {
                    s.source[t].param[PATCH_ID]=t;
                    s.instrument[t]=preset_sound(PRESETS+t);
                    s.instrument[t].param[RELEASE]=3000;
                }
            }
            s.instrument[1].param[RELEASE]=3000;
            for (int i=0; i<MODS; i++) {
                int *m=s.mod[i];
                m[FROM]=i<2 ? i : LFOS+3*tracks+i;
                if (pass==6) m[FROM]=signal_base(i)+(i%3==0 ? ALIGNMENT : i%3==1 ? ORDER_PARAM : POPULATION);
                if (pass>=7) {
                    static const int signals[]={HEADING,COMPACTNESS,DISPERSION,MEAN_ANGLE,IN_PHASE,
                                                RIPPLE_ENERGY,OUTER_SIN,HIT_DENSITY};
                    m[FROM]=motion_base(i)+signals[i];
                }
                m[TARGET]=i%tracks; m[DEST]=i; m[AMOUNT]=40;
            }
        }
        if (pass>=17) {
            song_init(&s);
            full_fx(&s);
            s.enabled=TRACK_MASK;
            s.bpm=240;
            heavy=GRANULAR;
            int *a=s.instrument[0].param;
            a[TYPE]=heavy; a[SLOT]=1; a[SUSTAIN]=a[GRAIN_DENSITY]=100;
            a[GRAIN_MS]=10; a[RELEASE]=3000;
            for (int t=0; t<TRACKS; t++) {
                int *p=s.source[t].param;
                p[SOURCE_TYPE]=BOUNCING_BALL+t%3;
                p[BALL_COUNT]=4; p[RESTITUTION]=95; p[DROP_HEIGHT]=1;
                p[FLOOR_TILT]=95; p[REDROP]=DROP_NOW;
                p[MAP_R]=3983; p[MAP_PERIOD]=1;
                p[CELL_WIDTH]=32; p[CELL_CAP]=VOICES; p[CELL_RATE]=2;
                s.send[t][0]=s.send[t][1]=100;
                s.mod[t][FROM]=model_base(t)+2*(t%3)+t%2;
                if (pass==19) {
                    p[SOURCE_TYPE]=PREDATOR_PREY+t%2;
                    p[BIRTH_RATE]=p[PREDATION]=p[CHASE_NOISE]=100; p[CHASE_BARS]=4;
                    p[LEARN_MODE]=IMPROVISE; p[LEARN_WINDOW]=MEMORY_NOTES;
                    if (t%2) for (int i=0; i<MEMORY_NOTES; i++)
                        learn_note(s.source+t,(i*i+7*i)%25,1,64+i%64);
                    s.mod[t][FROM]=duet_base(t)+2*(t%2)+t/2%2;
                }
                if (pass==20) {
                    p[SOURCE_TYPE]=BATTLE;
                    for (int k=0; k<BATTLE_KINDS; k++) p[HEAR_KIND+k]=1;
                    p[FIGHT_GRID]=GRID_32; p[FIGHT_GAP]=1; p[FIGHT_HOLD]=16; p[FIGHT_ACCENT]=100;
                    p[FIGHT_SNAP]=t%2 ? 100 : 40; p[FIGHT_CLOCK]=t/2%2; p[FIGHT_FAR]=FAR_BOTH;
                    s.mod[t][FROM]=battle_base(t)+t%2;
                }
                if (pass==21) {
                    p[SOURCE_TYPE]=GEARS+t%3;
                    p[GEAR_RATE]=p[PLANT_RATE]=GRID_32; p[GEAR_TEETH+t%4]=16;
                    p[PIN_BUMPERS]=BUMPERS; p[PIN_KICK]=p[PIN_SLOPE]=100; p[PIN_GRID]=t%2 ? FREE : THIRTY_SECOND;
                    p[PLANT_RULE]=t%PLANT_RULES; p[PLANT_ORDER]=4; p[PLANT_GROW]=1; p[PLANT_THEN]=GROWN_AGAIN; p[PLANT_STAY]=0;
                    s.mod[t][FROM]=machine_base(t)+2*(t%3)+t/3%2;
                }
                if (pass==22) {
                    p[SOURCE_TYPE]=MARBLES+t%3;
                    p[RUN_ROWS]=RUN_ROWS_MAX; p[RUN_RATE]=GRID_32; p[RUN_EVERY]=1; p[RUN_CHUTE]=t%4;
                    p[CUE_BALLS]=CUE_MAX; p[CUE_POWER]=100; p[CUE_ROLL]=60; p[CUE_LAYOUT]=t%3; p[CUE_CHANGE]=1; p[CUE_GRID]=t%2 ? FREE : THIRTY_SECOND;
                    p[SKIN_EVERY]=1; p[SKIN_MARKS]=MARKS; p[SKIN_RING]=p[SKIN_HEAR]=100; p[SKIN_CROSS]=3; p[SKIN_GRID]=t%2 ? FREE : THIRTY_SECOND;
                    if (t==5) p[SKIN_FROM]=1;
                    s.mod[t][FROM]=game_base(t)+2*(t%3)+t/3%2;
                }
                if (pass==23) {
                    p[SOURCE_TYPE]=LIGHTNING+t%3;
                    p[BOLT_BUILD]=1; p[BOLT_ON]=NEXT_BEAT; p[BOLT_RATE]=GRID_32; p[BOLT_STEPS]=8; p[BOLT_FORKS]=BOLT_FORKS_MAX; p[BOLT_AGAIN]=3; p[BOLT_ECHO]=100;
                    p[TIDE_MOON1]=1; p[TIDE_MOON2]=2; p[TIDE_PULL]=p[TIDE_WIND]=100; p[TIDE_MARKS]=TIDE_MARKS_MAX; p[TIDE_GRID]=GRID_32;
                    p[SLIME_SPOTS]=SLIME_SPOTS_MAX; p[SLIME_COUNT]=SLIME_MAX; p[SLIME_RATE]=GRID_32; p[SLIME_MOVE]=1;
                    s.mod[t][FROM]=nature_base(t)+2*(t%3)+t/3%2;
                }
                if (pass==26) {
                    p[SOURCE_TYPE]=DNA; p[DNA_SPEED]=GRID_32; p[DNA_SECOND]=1;
                    p[DNA_GENE]=t%2 ? SILK : PHIX_D; p[DNA_MUTATION]=80;
                    s.mod[t][FROM]=dna_base(t)+t%2;
                }
                if (pass==24 || pass==25) {
                    // Everything the weather can do at once. The last pass has
                    // the same notes without the sounds.
                    p[SOURCE_TYPE]=BAMBOO+t%3;
                    p[TUBE_COUNT]=TUBES_MAX; p[TUBE_FILL]=1; p[TUBE_NEXT]=100; p[TUBE_GRID]=GRID_32+1;
                    p[SEA_WEATHER]=SEA_STORM; p[SEA_EVERY]=4; p[SEA_GRID]=GRID_32; p[SEA_SIZE]=100;
                    p[STORM_FAR]=0; p[STORM_OVER]=0; p[STORM_BUILD]=4; p[STORM_ON]=NEXT_BEAT; p[STORM_RAIN]=100; p[STORM_THUNDER]=THUNDER_BOLT;
                    p[TUBE_SOUNDS]=p[SEA_SOUNDS]=p[STORM_SOUNDS]=pass==24;
                    s.mod[t][FROM]=weather_base(t)+2*(t%3)+t/3%2;
                }
                if (pass==18) {
                    p[SOURCE_TYPE]=SPRING_CHAIN+t%3;
                    p[MASSES]=MAX_MASSES; p[SPRING_TENSION]=100; p[PLUCK_RATE]=5;
                    p[MAGNETS]=MAX_MAGNETS; p[MAGNET_PULL]=100; p[MAGNET_DRAG]=5;
                    p[GRID_SIZE]=MAX_GRID; p[GRAIN_CAP]=VOICES;
                    s.mod[t][FROM]=force_base(t)+2*(t%3)+t%2;
                }
                s.mod[t][TARGET]=t; s.mod[t][DEST]=MOD_PAN; s.mod[t][AMOUNT]=40;
            }
            if (pass==20) {
                // The fullest list at the converter's own limit, 72 events a second.
                s.battle=(Battle){.count=BATTLE_EVENTS,.length=57000,.bpm=120,.id=1};
                for (int i=0; i<BATTLE_EVENTS; i++)
                    s.battle.event[i]=(BattleEvent){i*57000ll/BATTLE_EVENTS,i%BATTLE_KINDS,1+37*i%127,53*i%128,29*i%128};
            }
        } else if (pass>=13) {
            // Identical 32-lane Tracker workload, with and without rolls.
            song_init(&s);
            full_fx(&s);
            s.bpm=240;
            s.rhythm.swing=50;
            if (pass>=15) {
                s.fx[COMP_ON]=s.fx[COMP_AUTO]=1;
                s.fx[COMP_AMOUNT]=18;
                s.fx[COMP_RATIO]=1;
                s.fx[PUMP_ON]=s.fx[PUMP_KEY]=1;
                s.fx[PUMP_MODE]=pass==15 ? PUMP_NOTE : PUMP_AUDIO;
                s.fx[PUMP_MASK]=TRACK_MASK;
            }
            heavy=SAW;
            s.instrument[0].param[TYPE]=heavy;
            s.instrument[0].param[FILTER_TYPE]=LADDER;
            s.instrument[0].param[SUSTAIN]=100;
            s.chain[0][0]=0;
            for (int t=0; t<TRACKS; t++) {
                s.order[0][t]=0;
                s.send[t][0]=s.send[t][1]=100;
            }
            for (int i=0; i<STEPS; i++) for (int k=0; k<4; k++) {
                s.phrase[0][i][k]=make_step(45+5*k,0,80,NONE,0,0);
                if (pass==14) s.rule[0][i][k]=(StepRule){.hits=4,.ramp=RAMP_UP};
            }
        }
        if (pass==3 && !looping) view_budget(&s,&bank);
        engine_init(&e,&s,&bank);
        engine_play(&e,0,0,EMPTY);
        float out[512];
        Looper loop;
        if (looping) {
            assert(looper_init(&loop));
            e.looper=&loop;
            loop.view=(LoopView){.frames=4*RATE,.state=LP_PLAY,.layers=8,.total=8,.volume=80,.send=30};
            loop.bpm=s.bpm;
            loop.bar=bar_units(&s);
            loop.end=4*loop.bar;
            for (int i=0; i<8; i++) loop.view.layer[i]=(LoopLayer){i,75,0,4*RATE,false};
            for (int i=0; i<8*8*RATE; i++) loop.pool[i]=i%4001-2000;
        }
        int full=0;
        const int seconds=20;
        pthread_t thread;
        float src[512];
        for (int i=0; i<512; i++) src[i]=0.15f*sinf(0.025f*i);
        if (pass>=2) {
            if (pass==2) assert(!chdir("build/record-fixture"));
            assert(jam_begin(&jam));
            atomic_store(&input.gain,80);
            assert(!pthread_create(&thread,NULL,writer,NULL));
        }
        double start=now(), waited=0;
        for (int i=0; i<seconds*RATE/256; i++) {
            if (pass) {
                // Re-arm the brake every other beat so its interpolator stays busy.
                e.bus.live=(Performance){4,CRUSH|THROW|((i%94)<80 ? TAPE_STOP : 0),i%200-100,0,0};
            }
            engine_render(&e,out,256);
            if (pass>=2) {
                capture_feed(&input,src,256);
                monitor_mix(&input,out,256);
                // This loop measures render throughput, far faster than real
                // time. Let the WAV writer drain instead of counting a slow
                // shared disk as drops, and keep the wait out of the timing.
                // Real-time drops are checked by the paced REC run above.
                double w=now();
                while (atomic_load(&jam.head)-atomic_load(&jam.tail)>=BLOCKS/2)
                    nanosleep(&(struct timespec){.tv_nsec=1000000},NULL);
                waited+=now()-w;
                jam_push(&jam,out,256);
            }
            int count=0;
            for (int t=0; t<tracks; t++) for (int k=0; k<VOICES; k++)
                if (e.voice[t][k].stage) count++;
            assert(count<=VOICE_BUDGET);
            if (count==(tracks==TRACKS ? VOICE_BUDGET : tracks*VOICES)) full++;
            for (int j=0; j<512; j++) assert(isfinite(out[j]) && fabsf(out[j])<=1);
        }
        double elapsed=now()-start-waited;
        if (pass>=2) {
            atomic_store(&jam.enabled,0);
            assert(!pthread_join(thread,NULL));
            assert(!atomic_load(&jam.drops) && jam.frames==RATE*seconds);
            remove(jam.path);
        }
        if (looping) {
            printf("8 live layers + ");
            free(loop.pool);
            e.looper=NULL;
        }
        if (pass==12) printf("Auto piano + ");
        if (pass==10) printf("CC0 pack + ");
        if (pass==11) printf("8 arpeggiators + ");
        if (pass==9 || pass==11) printf("Ladder + ");
        if (pass>=8) printf("Full FX + ");
        if (pass==26) printf("DNA, both voices + ");
        else if (pass>=24) printf(pass==24 ? "Weather with sounds + " : "Weather, notes only + ");
        else if (pass==23) printf("Nature + ");
        else if (pass==22) printf("Games + ");
        else if (pass==21) printf("Machines + ");
        else if (pass==20) printf("Battle + ");
        else if (pass==19) printf("Dialogue + ");
        else if (pass==18) printf("Forces + ");
        else if (pass==17) printf("Models + ");
        else if (pass>=13) {
            assert(e.serial==32u*seconds*16*(pass==14 ? 4 : 1));
            if (pass>=15) printf("Compressor + Pump %s + ",pass==15 ? "Note" : "Audio");
            printf("Tracker Ladder %s + ",pass==14 ? "x4" : "Off");
        } else if (pass>=7) printf("Motion + ");
        if (pass==6) printf("New sources + ");
        if (pass>=5) printf("%s 32 voices + ",type_name[heavy]);
        printf("%s %ds in %.4fs = %.2fx realtime, %d full blocks, %llu notes\n",
               pass==4 ? "3-track worst + REC + monitor (0 drops)" :
               pass>=3 ? "8-track worst + REC + monitor (0 drops)" :
               pass==2 ? "worst + REC + monitor (0 drops)" : pass ? "worst" : "demo",seconds,elapsed,seconds/elapsed,full,(unsigned long long)e.serial);
        assert(e.serial && (!pass || full>3000));
    }
    stretch_budget();
    assert(!chdir("../.."));
    arrangement_budget(&bank);
    effects_budget();
    for (int take=0; take<5; take++) tutorial_budget(&bank,take);
    bank_free(&bank);
}
