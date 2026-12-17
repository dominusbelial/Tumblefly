// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Engine e, other;
static Song s, loaded;
static Bank bank;
static float out[1024];

static void setup(void) {
    song_init(&s);
    s.enabled=1;
    s.order[0][0]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(60,0,90,GATE,3,0);
}

static void play(void) {
    engine_init(&e,&s,&bank);
    engine_play(&e,0,0,EMPTY);
}

static void until(uint64_t frame) {
    assert(e.frame<=frame);
    while (e.frame<frame) engine_render(&e,out,frame-e.frame>511 ? 511 : frame-e.frame);
}

static void clocks(void) {
    for (int n=2; n<=4; n++) for (int m=0; m<METERS; m++) for (int grid=0; grid<3; grid++) {
        setup();
        s.bpm=(int[]){53,120,137,299,231,173}[m];
        s.rhythm.meter=m;
        s.rhythm.swing=grid ? 53 : 0;
        s.rhythm.eighth=grid==2;
        s.feel[0].speed=(int[]){NORMAL_RATE,TRIPLET_RATE,QUAD_RATE}[grid];
        s.instrument[0].param[TYPE]=(int[]){DRUM,SINE,SAMPLE}[grid];
        for (int i=0; i<STEPS; i++) {
            s.phrase[0][i][0]=make_step(60,0,90,NONE,0,i==15 ? 5 : 0);
            s.rule[0][i][0]=(StepRule){.hits=n,.ramp=i%3};
        }
        play();
        for (int i=0; i<STEPS; i++) for (int h=0; h<n; h++) {
            int offset=i==15 ? 5 : 0;
            uint64_t local=(i*TICKS+offset)*TICK_UNITS+(TICKS-offset)*TICK_UNITS*h/n;
            uint64_t at=(track_deadline(&s,0,local)+s.bpm-1)/s.bpm;
            until(at);
            assert(e.serial==(unsigned)(i*n+h));
            until(at+1);
            assert(e.serial==(unsigned)(i*n+h+1));
            int index=i%3==1 ? h : n-1-h;
            int level=i%3==0 ? 90 : 45+(45*index+(n-1)/2)/(n-1);
            assert(e.voice[0][0].level==level);
        }
    }
    setup();
    s.feel[0].timing=20;
    s.rule[0][0][0]=(StepRule){.hits=4};
    play(); until(1);
    unsigned delay=e.rhythm[0].delay;
    assert(delay && delay<=960);
    for (int i=0; i<4; i++) {
        until(delay+i*1500); assert(e.serial==(unsigned)i);
        until(e.frame+1); assert(e.serial==i+1u);
    }
    puts("Roll sample deadlines, swing grids, meters, late offsets, velocity ramps and shared jitter passed");
}

static unsigned passes(StepRule rule, int seed) {
    setup();
    s.seed=seed;
    s.bpm=300;
    s.feel[0].speed=QUAD_RATE;
    s.rule[0][0][0]=rule;
    play();
    unsigned mask=0;
    for (int i=0; i<16; i++) {
        e.fill=(0xa30cu>>i)&1;
        uint64_t before=e.serial;
        until((i+1)*9600);
        if (e.serial!=before) {
            assert(e.serial==before+(rule.hits ? rule.hits : 1));
            mask|=1u<<i;
        }
    }
    return mask;
}

static void conditions(void) {
    assert(passes((StepRule){0},1)==0xffff);
    assert(passes((StepRule){3,0,CHANCE,50,0},1)==0xf0a8);
    assert(passes((StepRule){3,0,CHANCE,50,0},2)==0x3d01);
    assert(passes((StepRule){.condition=FIRST_PASS},1)==1);
    assert(passes((StepRule){.condition=LATER_PASS},1)==0xfffe);
    assert(passes((StepRule){.condition=ON_FILL},1)==0xa30c);
    assert(passes((StepRule){.condition=NO_FILL},1)==0x5cf3);
    for (int b=2; b<=8; b++) for (int a=1; a<=b; a++) {
        unsigned expected=0;
        for (int j=a; j<=16; j+=b) expected|=1u<<(j-1);
        assert(passes((StepRule){2,0,EVERY,a,b},1)==expected);
    }
    setup();
    s.chain[0][1]=1;
    s.phrase[1][0][0]=s.phrase[0][0][0];
    s.rule[1][0][0]=s.rule[0][0][0]=(StepRule){.condition=FIRST_PASS};
    s.enabled=3;
    s.order[0][1]=0;
    s.feel[1].speed=DOUBLE_RATE;
    play(); until(3*96000);
    assert(e.serial==4 && e.passes[0][0]==2 && e.passes[1][0]==3);
    engine_play(&e,0,0,EMPTY); until(1); assert(e.serial==2);
    engine_play(&e,0,0,0); until(96001); assert(e.serial==1);
    setup();
    s.rule[0][0][0]=(StepRule){.condition=FIRST_PASS};
    assert(scene_add(&s,0)==0 && scene_add(&s,0)==1);
    s.arrangement.scene[0].bars=2;
    s.arrangement.scene[0].transition=SCENE_FADE;
    s.arrangement.scene[1].bars=1;
    play(); e.outgoing=&other;
    until(192000); assert(e.serial==1);
    until(192001); assert(e.serial==2 && e.slot==1 && other.passes[0][0]==3);
    until(288001); assert(e.serial==3 && e.slot==0);
    scene_queue(&e,0); until(384001); assert(e.serial==4 && e.slot==0);
    puts("Exact 16-pass masks, independent tracks and phrases, restart, phrase loop, scene, fade, cue passed");
}

static void copies(void) {
    setup();
    s.chain[0][1]=0;
    s.rule[0][0][0]=(StepRule){4,RAMP_DOWN,EVERY,3,5};
    // Unlinked edits reserve their phrase even without a note.
    s.rule[1][1][1]=(StepRule){.condition=ON_FILL};
    NoteTake take={.count=1,.note={{0,TICK_UNITS,64,0,75}}};
    Undo undo={0};
    int skipped;
    assert(notes_apply(&s,&take,&undo,&skipped) && !skipped);
    int p=s.chain[0][0];
    assert(p==2 && s.chain[0][1]==0 && !memcmp(s.rule[p],s.rule[0],sizeof s.rule[p]));
    assert(notes_undo(&s,&undo) && s.chain[0][0]==0 && !has_rule(s.rule[p][0][0]));
}

static void split_render(void) {
    setup();
    s.rhythm.swing=75;
    s.bpm=299;
    s.feel[0]=(Feel){.speed=QUAD_RATE,.swing=EMPTY,.timing=20,.velocity=25};
    for (int i=0; i<16; i++) for (int k=0; k<VOICES; k++) {
        s.phrase[0][i][k]=make_step(50+k,0,80,GATE,3,k);
        s.rule[0][i][k]=(StepRule){4,RAMP_DOWN,CHANCE,90,0};
    }
    play();
    engine_init(&other,&s,&bank);
    engine_play(&other,0,0,EMPTY);
    for (int i=0; i<200; i++) {
        float split[512];
        engine_render(&e,out,256);
        engine_render(&other,split,107);
        engine_render(&other,split+214,149);
        assert(!memcmp(out,split,sizeof split) && !memcmp(e.stem,other.stem,sizeof e.stem));
    }
    assert(e.serial>1500 && e.serial==other.serial);
}

static void exports(void) {
    setup();
    s.enabled=7;
    s.output[STEMS]=1;
    s.output[LENGTH_MODE]=BY_BARS;
    s.output[BARS]=3;
    for (int t=0; t<3; t++) {
        s.order[0][t]=s.chain[t][0]=t;
        s.instrument[t].param[TYPE]=(int[]){DRUM,SINE,SAMPLE}[t];
        for (int i=0; i<16; i++) {
            s.phrase[t][i][0]=make_step(60,t,80,NONE,0,0);
            s.rule[t][i][0]=(StepRule){3,RAMP_UP,CHANCE,50,0};
        }
    }
    s.rule[0][0][0].condition=ON_FILL;
    s.rule[0][0][0].a=0;
    assert(song_save(&s,"build/rolls.tfly"));
    char error[128];
    assert(song_load(&loaded,"build/rolls.tfly",error,sizeof error));
    assert(!memcmp(s.rule,loaded.rule,sizeof s.rule));
    Plan p;
    assert(export_plan(&s,0,&p));
    Sample first[4]={0};
    for (int run=0; run<3; run++) {
        if (run==2) s.seed++;
        play();
        e.fill=run==1;
        assert(export_wav(&e,"build/rolls.wav",&p,NULL,NULL));
        assert(!e.fill);
        for (int t=0; t<4; t++) {
            char path[48];
            snprintf(path,sizeof path,"build/rolls%s.wav",(const char *[]){"","-T1","-T2","-T3"}[t]);
            Sample a={0};
            assert(sample_load(&a,path) && a.frames==288000);
            if (!run) { first[t]=a; continue; }
            assert(!!memcmp(first[t].pcm,a.pcm,a.frames*4)==(run==2));
            free(a.pcm);
            if (run==2) free(first[t].pcm);
        }
    }
    const char *bad[]={"0 0 0 1 0 0 0 0","0 0 0 5 0 0 0 0","0 0 0 3 3 0 0 0","0 0 0 2 0 1 100 0",
        "0 0 0 0 0 1 0 0","0 0 0 0 0 2 3 2","0 0 0 0 0 2 1 9","0 0 6 0 0 3 0 0","0 0 0 0 0 7 0 0",
        "0 0 0 2 0 0 0","0 0 0 2 0 0 0 0\n#tf-step 0 0 0 3 0 0 0 0"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("build/bad-roll.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 1 1\n#tf-step %s\nend\n",bad[i]);
        assert(!fclose(f));
        assert(!song_load(&loaded,"build/bad-roll.tfly",error,sizeof error));
        assert(!memcmp(s.rule,loaded.rule,sizeof s.rule));
    }
    puts("Step format, invalid records, repeatable seeded master plus drum, synth and sample stems passed");
}

int main(void) {
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    clocks();
    conditions();
    copies();
    split_render();
    exports();
    free(bank.slot[0].pcm);
}
