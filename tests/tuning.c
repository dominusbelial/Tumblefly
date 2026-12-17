// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

static Song s, loaded;
static Engine e, old;
static Queue q;
static Bank bank;
static int16_t pcm[2*RATE];

static void tables(void) {
    static const double expected[][13]={
        [JUST_MAJOR]={0,111.731285,203.910002,315.641287,386.313714,498.044999,590.223716,
                      701.955001,813.686286,884.358713,1017.596288,1088.268715},
        [JUST_MINOR]={0,111.731285,203.910002,315.641287,386.313714,498.044999,609.776284,
                      701.955001,813.686286,884.358713,996.089998,1088.268715},
        [PYTHAGOREAN]={0,113.685006,203.910002,294.134997,407.820003,498.044999,611.730005,
                       701.955001,792.179997,905.865003,996.089998,1109.775004},
        [MEANTONE]={0,76.049,193.156857,310.264715,386.313714,503.421572,579.470571,
                    696.578428,813.686286,889.735285,1006.843143,1082.892142},
        [RAST]={0,200,350,500,700,900,1050}, [BAYATI]={0,150,300,500,700,800,1000},
        [HIJAZ]={0,100,400,500,700,850,1000}, [SLENDRO]={0,231.174094,470.780907,701.955001,933.129094},
        [TUNE_PELOG]={0,111.731285,315.641287,498.044999,590.223716,813.686286,1017.596288}
    };
    static const int count[]={12,12,12,12,12,7,7,7,5,7,19,24,13};
    song_init(&s);
    assert(s.tuning.id==TET && s.tuning.hz==440);
    s.root=69;
    for (int id=0; id<SCALA; id++) {
        int n=count[id];
        double period=id==BOHLEN_PIERCE ? 1901.955000865 : 1200;
        s.tuning=tuning_builtin(id,432);
        assert(s.tuning.n==n && scale_size(&s)==n);
        engine_init(&e,&s,NULL);
        for (int i=-n; i<=2*n; i++) {
            int k=(i+n)%n;
            double cents=(i-k)/n*period+(id==TET || id>=EDO19 ? k*period/n : expected[id][k]);
            assert(fabs(degree_cents(&s.tuning,i)-cents)<1e-6);
            assert(nearest_degree(&s.tuning,cents)==i);
            if (i>=0) assert(scale_note(&s,i)==69+i);
            assert(pad_note(&s,k,(i-k)/n)==69+i);
            note_on(&e,0,69+i,0,80);
            Voice *v=&e.voice[0][(i+n)%VOICES];
            assert(fabs(1200*log2(RATE*v->base/432)-cents)<1e-6);
        }
    }
    for (int hz=415; hz<=466; hz++) {
        e.song.tuning=tuning_builtin(TET,hz);
        note_on(&e,1,69,0,70);
        assert(fabs(e.voice[1][(hz-415)%VOICES].base*RATE-hz)<1e-9);
    }
    puts("All tuning degrees within 0.000001 cent, negative periods, pads and 52 A4 values passed");
}

static void scala(void) {
    const char valid[]="! example\r\nExample\r\n  4  \n! steps\n 100.125 cents\n5/4\n  3/2 fifth\n 2\n";
    Tuning t;
    assert(scala_parse(&t,valid,sizeof valid-1,442));
    assert(t.n==4 && t.hz==442 && t.cents[1]==100.125 && t.cents[2]==386.314 &&
           t.cents[3]==701.955 && t.cents[4]==1200);
    assert(scala_parse(&t,"\n1\n3/1",6,440) && t.cents[1]==1901.955);
    const char *bad[]={"","! no","x\n0","x\n25","x\n2\n2","x\n1\n1/0","x\n1\n0/1",
        "x\n1\n2.0","x\n1\n2/1/1","x\n1\nNaN","x\n1\ninf.","x\n1\n.3e999",
        "x\n2\n300.\n300.","x\n2\n500.\n400.","x\n1\n4","x\n1\n2\n3","x\n1\n-2",
        "x\n1\n2//","x\n1\n99999999999999999999999999","x\n1\n2147483648/2000000000"};
    Tuning before=t;
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++)
        assert(!scala_parse(&t,bad[i],strlen(bad[i]),440) && !memcmp(&t,&before,sizeof t));
    assert(!scala_parse(&t,valid,sizeof valid,440));
    char buf[SCL_BYTES+1];
    memset(buf,'9',sizeof buf);
    assert(!scala_parse(&t,buf,sizeof buf,440));
    // Mutate a valid file as well as arbitrary bytes so the numeric parser
    // runs often even under a short sanitizer run.
    uint32_t seed=73;
    for (int i=0; i<20000; i++) {
        int n=i%2 ? (int)sizeof valid-1 : i%257;
        memcpy(buf,valid,sizeof valid);
        for (int j=0; j<(i%2 ? 3 : n); j++) {
            seed=seed*1664525+1013904223;
            buf[i%2 ? seed%n : (unsigned)j]=seed>>24;
        }
        if (scala_parse(&t,buf,n,440)) {
            assert(t.n>0 && t.n<=DEGREES);
            for (int j=1; j<=t.n; j++) assert(t.cents[j]>t.cents[j-1]);
        }
    }
    puts("Scala cents, ratios, tritave, invalid inputs and 20000 mutations passed");
}

static void format(void) {
    song_init(&s);
    int table[DEGREES];
    for (int i=0; i<DEGREES; i++) table[i]=(i+1)*90000;
    assert(tuning_custom(&s.tuning,466,table,DEGREES));
    for (int i=0; i<=SCALA; i++) {
        assert(scene_add(&s,0)==i);
        if (i!=SCALA) s.arrangement.scene[i].state.tuning=tuning_builtin(i,415+i);
    }
    char error[128];
    assert(song_save(&s,"build/tuning.tfly"));
    assert(song_load(&loaded,"build/tuning.tfly",error,sizeof error));
    assert(!memcmp(&s,&loaded,sizeof s));
    const char *bad[]={"-2 0 440","0 0 440","-1 -1 440","-1 14 440","-1 2 414","-1 1 467",
        "-1 13 440","-1 13 440 500000 400000","-1 0 440 1","-1 3 440\n#tf-tuning -1 0 440"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("build/bad-tuning.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 1 1\n#tf-tuning %s\nend\n",bad[i]);
        fclose(f);
        assert(!song_load(&loaded,"build/bad-tuning.tfly",error,sizeof error));
        assert(!memcmp(&s,&loaded,sizeof s));
    }
    puts("Built-ins and maximum Scala table round trip with scenes, invalid tags fail atomically");
}

static void harmony(void) {
    song_init(&s);
    s.root=60;
    s.scale=MINOR;
    s.tuning=tuning_builtin(EDO19,440);
    s.progression=progressions[0];
    s.harmony[0]=(Harmony){FOLLOW_CHORD,TRIAD,ROLE_OFF,2};
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int x[2];
    assert(follow_note(&e,0,65)==66);
    assert(harmony_notes(&e,0,66,x)==2 && x[0]==71 && x[1]==79);
    e.song.harmony[0].harmony=POWER;
    assert(harmony_notes(&e,0,60,x)==2 && x[0]==71 && x[1]==79);
    e.song.harmony[0]=(Harmony){FOLLOW_SCALE,TRIAD,ROLE_OFF,2};
    e.song.tuning=tuning_builtin(RAST,440);
    assert(harmony_notes(&e,0,60,x)==2 && x[0]==62 && x[1]==64);
    assert(role_note(&e.song,62,2)==48);
    for (int id=RAST; id<SCALA; id++) {
        e.song.tuning=tuning_builtin(id,440);
        e.song.root=127;
        assert(life_note(&e.song,7)<=127 && life_note(&e.song,0)<life_note(&e.song,7));
        e.song.harmony[0].follow=FOLLOW_CHORD;
        for (int d=0; d<12; d++) for (int j=0; j<QUALITIES; j++) {
            e.song.progression.chord[0]=(Chord){d,j,1};
            for (int k=0; k<128; k+=7) {
                int note=follow_note(&e,0,k);
                assert((unsigned)note<128 && follow_note(&e,0,note)==note);
                int n=harmony_notes(&e,0,note,x);
                for (int i=0; i<n; i++) assert((unsigned)x[i]<128 && follow_note(&e,0,x[i])==x[i]);
            }
        }
    }
    puts("Chord projection, inversions, power, register, Life and upper limit passed");
}

static void midi(void) {
    song_init(&s);
    s.root=69;
    s.tuning=tuning_builtin(EDO24,432);
    engine_init(&e,&s,&bank);
    assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,70,127}));
    process_commands(&q,&e);
    Voice *v=&e.live[0].voice;
    assert(v->note==70 && fabs(v->base*RATE-432*exp2(1./24))<1e-8);
    assert(midi_enqueue(&q,(MidiEvent){MIDI_BEND,0,0,4096}));
    process_commands(&q,&e);
    assert(fabs(v->base*RATE-432*exp2(3./24))<1e-8);
    for (int type=0; type<TYPES; type++) {
        e.song.instrument[0].param[TYPE]=type;
        e.song.instrument[0].param[ROOT_NOTE]=69;
        note_on(&e,0,71,0,80);
        v=&e.voice[0][type%VOICES];
        assert(fabs(v->base*(uses_sample(type) ? 440 : RATE)-432*exp2(2./24))<1e-8);
    }
    e.song.instrument[0].param[TYPE]=SAMPLE;
    e.song.instrument[0].param[TRACKING]=0;
    note_on(&e,1,71,0,80);
    assert(e.voice[1][0].base==1);
    puts("MIDI queue, 50-cent step, continuous bend, all voice types and native sample speed passed");
}

static void stems(void) {
    song_init(&s);
    s.root=69;
    s.enabled=7;
    s.tuning=tuning_builtin(RAST,432);
    s.progression=(Progression){1,{{4,MAJ,1}}};
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(71,0,90,NONE,0,0);
    for (int i=0; i<3; i++) {
        s.instrument[i].param[ROOT_NOTE]=69;
        s.instrument[i].param[TYPE]=i ? SAMPLE : SINE;
        s.source[i].param[PATCH_ID]=i;
    }
    s.source[1].param[SOURCE_TYPE]=RINGS;
    s.source[1].param[N_RINGS]=1;
    s.source[1].param[R_HITS]=1;
    s.source[1].param[DEGREE]=2;
    int *p=s.source[2].param;
    p[SOURCE_TYPE]=LOOP;
    p[L_FOLLOW]=KEY_CHORD;
    engine_init(&e,&s,&bank);
    Plan plan={.stems=true,.frames=RATE,.rate=RATE,.bits=16};
    assert(export_wav(&e,"build/tuned.wav",&plan,NULL,NULL));
    double hz=432*exp2(350./1200);
    for (int t=1; t<=3; t++) {
        char path[64];
        snprintf(path,sizeof path,"build/tuned-T%d.wav",t);
        Sample stem={0};
        assert(sample_load(&stem,path));
        int crossings=0;
        for (int i=1; i<4800; i++) if (stem.pcm[2*i]>0 && stem.pcm[2*i-2]<=0) crossings++;
        assert(fabs(crossings*10-hz)<11);
        free(stem.pcm);
    }
    for (int fit=FIT_TRIM; fit<=FIT_REPITCH; fit++) {
        p[L_FIT]=fit;
        engine_init(&e,&s,&bank);
        engine_play(&e,0,0,EMPTY);
        float out[512];
        engine_render(&e,out,256);
        assert(fabs(e.player[2].speed-hz/440)<1e-10);
        e.song.source[2].param[L_FOLLOW]=KEY_SONG;
        engine_render(&e,out,256);
        assert(fabs(e.player[2].speed-432./440)<1e-10);
        e.song.source[2].param[L_RESTART]=RESTART_FREE;
        engine_render(&e,out,256);
        assert(e.player[2].speed==1);
    }
    printf("Tracker sine, Rings sample and LOOP chord stems at %.3f Hz, all fits and Free passed\n",hz);
}

static void fade(void) {
    song_init(&s);
    s.enabled=1;
    s.root=60;
    s.tuning=tuning_builtin(BAYATI,440);
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][15][0]=make_step(61,0,85,NONE,0,0);
    assert(scene_add(&s,0)==0);
    SongScene *a=&s.arrangement.scene[0];
    a->bars=1; a->transition=SCENE_FADE;
    s.tuning=tuning_builtin(EDO24,415);
    assert(scene_add(&s,0)==1);
    s.arrangement.scene[1].transpose=2;
    engine_init(&e,&s,&bank);
    engine_init(&old,&s,&bank);
    e.outgoing=&old;
    engine_play(&e,0,0,EMPTY);
    float out[512];
    for (int i=0; i<96000; i+=256) engine_render(&e,out,256);
    int slot=e.voice[0][0].cache;
    assert(slot);
    engine_render(&e,out,256);
    assert(old.song.tuning.id==BAYATI && e.song.tuning.id==EDO24 && e.song.root==62);
    assert(old.voice[0][0].cache==-slot && old.voice[0][0].cursor==6256);
    // Force eviction from the new side while a copied reader is sounding.
    for (int i=0; i<=WAVE_SLOTS; i++) note_on(&e,0,62+i,0,75);
    assert(!old.voice[0][0].cache);
    engine_render(&e,out,256);
    for (int i=0; i<512; i++) assert(isfinite(out[i]));
    engine_stop(&e);
    assert(!memcmp(&s,&e.song,sizeof s));
    puts("Scene tuning, transposition, fade cache handoff, eviction and Stop passed");
}

int main(void) {
    for (int i=0; i<2*RATE; i++) pcm[i]=12000*sin(6.283185307179586*440*i/RATE);
    bank.slot[0]=(Sample){RATE,1,2*RATE,pcm};
    tables();
    scala();
    format();
    harmony();
    midi();
    stems();
    fade();
}
