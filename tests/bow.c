// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include "../src/engine/midi_out.h"
#include <assert.h>
#include <math.h>
#include <string.h>

static Song s, loaded;
static Engine e, other;
static float x[2*RATE], y[2*RATE];
static MidiOut port;

static void setup(void) {
    song_init(&s);
    s.enabled=1;
    s.order[0][0]=s.chain[0][0]=0;
    s.instrument[0]=preset_sound(SOLO_VIOLIN);
    s.instrument[1]=preset_sound(VIOLIN_LEGATO);
    s.phrase[0][0][0]=make_step(69,0,90,GATE,7,0);
    s.phrase[0][1][0]=make_step(71,1,76,GATE,4,0);
}

static void play(void) {
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
}

// Replace the first optional comment in a known good save.
static bool replace(const char *text) {
    FILE *src=fopen("build/bow.tfly","r"), *dst=tmpfile();
    char line[256], err[128];
    assert(src && dst);
    bool found=false;
    while (fgets(line,sizeof line,src)) {
        if (!found && !strncmp(line,"#tf-orch ",9)) {
            fprintf(dst,"%s\n",text);
            found=true;
        } else fputs(line,dst);
    }
    assert(found);
    fclose(src);
    rewind(dst);
    return song_read(&loaded,dst,err,sizeof err);
}

static void format(void) {
    setup();
    assert(SOLO_VIOLIN==179 && SOPRANINO==189);
    assert(!scene_add(&s,0));
    s.arrangement.scene[0].sounds=1;
    char err[128];
    assert(song_save(&s,"build/bow.tfly") && song_load(&loaded,"build/bow.tfly",err,sizeof err));
    assert(!memcmp(&s,&loaded,sizeof s));
    assert(replace("#tf-orch -1 0 0 0 0 0 0 0 0 0") && !loaded.instrument[0].orch.model);
    assert(!replace("#tf-orch -1 0 0 0 0 0 0 0 0 0\n#tf-orch -1 0 0 0 0 0 0 0 0 0"));
    assert(!replace("#tf-orch -1 0 1 0 70 45 0 1 20 0\n#tf-piece -1 0 0 30 0"));
    assert(!replace("#tf-orch 0 0 1 0 70 45 0 1 20 0"));
    assert(!replace("#tf-orch -1 1 1 0 70 45 0 1 20 0"));
    assert(!replace("#tf-orch -1 0 1 0 70 45 0 1 20"));
    assert(!replace("#tf-orch -1 0 1 0 70 45 0 1 20 0 0"));
    int data[]={1,DETACHE,65,20,0,1,35,0};
    for (int i=0; i<=BOW_FIELDS; i++) {
        int old=data[i];
        Instrument a=s.instrument[0];
        a.orch=(Orchestra){0};
        data[i]=i ? bow_max[i-1]+1 : 2;
        assert(!orch_read(&a,data));
        data[i]=i ? bow_min[i-1]-1 : 0;
        assert(!orch_read(&a,data));
        data[i]=old;
    }
    Instrument a=default_instrument;
    assert(!orch_read(&a,data));
    a.param[TYPE]=ENSEMBLE;
    a.piece.amount=1;
    assert(!orch_read(&a,data));
    song_variation(&s,&loaded,(Variation){.scope=VS_SOUND,.seed=3,.groups=1<<V_SOUNDS},NULL);
    assert(loaded.instrument[0].orch.value[ROSIN]!=s.instrument[0].orch.value[ROSIN]);
    assert(!memcmp(&loaded.instrument[1],&s.instrument[1],sizeof a));
    // A reader that drops the extension should still hear Ensemble.
    setup();
    play();
    engine_render(&e,x,8192);
    s.instrument[0].orch=s.instrument[1].orch=(Orchestra){0};
    play();
    engine_render(&e,y,8192);
    assert(e.peak[0]>.01 && memcmp(x,y,8192*2*sizeof(float)));
}

static void joins(void) {
    setup();
    s.midi[0]=(MidiRoute){OUT_BOTH,1,0,"Bow.0"};
    play();
    e.midi=&port;
    engine_render(&e,x,6000);
    Voice *v=e.voice[0];
    Bow before=v->bow;
    assert(port.track[0].key[0]==70 && v->gate==2);
    engine_render(&e,x,1);
    assert(port.track[0].key[0]==72 && v->serial==2 && v->note==71);
    assert(v->bow.cross==143 && v->bow.age==before.age && v->bow.vibrato==before.vibrato+492132);
    assert(v->bow.phase[0]!=0 && v->env>.7 && v->bow.hair==before.hair);
    engine_render(&e,x,143);
    assert(!v->bow.cross);
    // Trill in each direction on two simultaneous strings, plus an
    // unrelated long voice. No duplicate sound after either handoff.
    setup();
    for (int k=0; k<=2; k+=2) {
        s.phrase[0][0][k]=make_step(67+k,0,88,GATE,4,0);
        s.phrase[0][0][k+1]=make_step(69+k,1,85,GATE,4,3);
        s.phrase[0][1][k]=make_step(67+k,1,85,GATE,5,0);
    }
    s.phrase[0][0][4]=make_step(48,0,80,GATE,24,0);
    play();
    engine_render(&e,x,3001);
    for (int k=0; k<=2; k+=2) assert(!v[k].stage && v[k+1].bow.cross==143);
    engine_render(&e,x,3000);
    for (int k=0; k<=2; k+=2) assert(v[k].bow.cross==143 && !v[k+1].stage);
    assert(e.serial==7 && v[4].serial==3 && v[4].gate==18 && !e.steals);
    // Simultaneous arrivals cannot consume the same bow twice.
    setup();
    s.phrase[0][1][1]=s.phrase[0][1][0];
    play();
    engine_render(&e,x,6001);
    assert(v[0].bow.cross && !v[1].bow.cross && v[1].bow.age==1);
    for (int i=0; i<5; i++) {
        setup();
        if (i==0) s.phrase[0][0][0].value=6;
        if (i==1) s.instrument[0]=preset_sound(CELLO);
        if (i==2) s.instrument[0]=preset_sound(VIOLIN_SECTION);
        if (i==3) s.instrument[0]=preset_sound(HARPSICHORD);
        play();
        engine_render(&e,x,6000);
        if (i==4) v->stage=IDLE;
        engine_render(&e,x,1);
        assert(!v->bow.cross && v->bow.age==1 && v->stage==RISE);
    }
}

// The note before a scene switch has the exact overlap for a link.
// The incoming line must start fresh, even while an outgoing copy plays.
static void scenes(void) {
    for (int fade=0; fade<=1; fade++) {
        setup();
        s.phrase[0][0][0]=make_step(65,1,90,GATE,7,0);
        s.phrase[0][15][0]=make_step(64,0,80,GATE,7,0);
        assert(scene_add(&s,0)==0 && scene_add(&s,0)==1);
        s.arrangement.scene[0].bars=1;
        s.arrangement.scene[0].transition=fade ? SCENE_FADE : SCENE_CUT;
        engine_init(&other,&s,NULL);
        play();
        e.outgoing=&other;
        engine_render(&e,x,RATE);
        engine_render(&e,x,RATE);
        assert(!e.slot && e.voice[0][0].gate==2);
        engine_render(&e,x,1);
        assert(e.slot==1 && e.voice[0][0].bow.age==1 && !e.voice[0][0].bow.cross);
        if (fade) assert(e.fade_units && other.voice[0][0].bow.cross==143);
    }
}

static void attacks(void) {
    setup();
    s.instrument[0]=preset_sound(VIOLIN_SAUTILLE);
    s.phrase[0][1][0]=s.phrase[0][0][0];
    play();
    Voice *v=e.voice[0];
    engine_render(&e,x,1);
    int release=v->patch.param[RELEASE];
    float weight=v->bow.accent;
    engine_render(&e,x,6000);
    assert(v->serial==2 && v->patch.param[RELEASE]<release && v->bow.accent<weight);
    // A held note on the other lane isn't an invitation to slur.
    setup();
    s.phrase[0][0][0].value=18;
    s.phrase[0][0][1]=make_step(70,1,80,GATE,3,3);
    play();
    engine_render(&e,x,3001);
    assert(v[0].stage && v[0].serial==1 && v[1].bow.age==1 && !v[1].bow.cross);
    setup();
    s.instrument[0].orch.value[ROSIN]=0;
    play();
    engine_render(&e,x,1200);
    assert(!v->bow.hair);
    s.instrument[0].orch.value[ROSIN]=100;
    play();
    engine_render(&e,y,1200);
    assert(v->bow.hair>0 && memcmp(x,y,2400*sizeof(float)));
    ++s.seed;
    play();
    engine_render(&e,x,1200);
    assert(memcmp(x,y,2400*sizeof(float)));
}

static void pressure(void) {
    setup();
    engine_init(&e,&s,NULL);
    live_event(&e,(MidiEvent){MIDI_ON,PAD_CHANNEL,69,127},0,0,69);
    Voice *v=&e.live[0].voice;
    engine_render(&e,x,1000);
    assert(!v->bow.depth && v->bow.phase[0]==1000u*(uint32_t)(4294967296.*v->increment));
    e.pressure=PAD_RANGE;
    engine_render(&e,x,RATE/2);
    double lo=0, hi=0, sum=0;
    for (int i=0; i<2*RATE; i++) {
        uint32_t prev=v->bow.phase[0];
        engine_render(&e,x,1);
        double cents=1200*log2((uint32_t)(v->bow.phase[0]-prev)/4294967296./v->increment);
        lo=fmin(lo,cents); hi=fmax(hi,cents); sum+=cents;
    }
    printf("Bow pressure %.4f to %.4f cents, mean %.6f\n",lo,hi,sum/(2*RATE));
    assert(lo>=-20.01 && lo<-19.95 && hi>19.95 && hi<20.01 && fabs(sum/(2*RATE))<.002);
    s.enabled=3;
    s.order[0][1]=0;
    s.lfo[0][SHAPE]=LFO_SQUARE;
    s.mod[0][DEST]=MOD_BRIGHT;
    s.mod[0][AMOUNT]=100;
    play();
    engine_render(&e,x,6100);
    assert(e.voice[0][0].bow.depth>.9 && !e.voice[1][0].bow.depth);
}

static double stem(Instrument a, int key, int level, bool tail, double *edge) {
    s.instrument[0]=a;
    engine_init(&e,&s,NULL);
    note_on(&e,0,key,0,level);
    if (tail) {
        engine_render(&e,x,RATE/2);
        note_off(&e,0);
        engine_render(&e,x,2400);
    }
    double energy=0, diff=0, last=0;
    for (int i=0; i<2400; i++) {
        engine_render(&e,x,1);
        double z=e.stem[0][0];
        assert(isfinite(z));
        energy+=z*z;
        diff+=(z-last)*(z-last);
        last=z;
    }
    assert(energy>0);
    if (edge) *edge=diff/energy;
    return energy;
}

static void tones(void) {
    setup();
    double soft,hard,board,bridge;
    Instrument a=s.instrument[0];
    double low=stem(a,64,30,false,&soft);
    assert(stem(a,64,100,false,&hard)>5*low && hard>soft);
    a.orch.value[BOW_POSITION]=0;
    stem(a,64,90,false,&board);
    a.orch.value[BOW_POSITION]=100;
    stem(a,64,90,false,&bridge);
    assert(bridge>board);
    a=preset_sound(VIOLA_AMORE);
    for (int key=62; key<=69; key+=7) {
        double match=stem(a,key,90,true,NULL);
        double away=stem(a,key+1,90,true,NULL);
        printf("Ring key %d vs +1 %.1f dB\n",key,10*log10(match/away));
        assert(match>away*10);
        engine_render(&e,x,RATE);
        assert(!e.voice[0][0].stage);
    }
    for (int id=SOLO_VIOLIN; id<SOPRANINO; id++) {
        a=preset_sound(id);
        for (int key=24; key<=120; key+=12) stem(a,key,90,false,NULL);
    }
    a=preset_sound(VIOLIN_SECTION);
    a.orch.value[PLAYERS]=3;
    a.param[SECTION_SPREAD]=100;
    stem(a,69,90,false,NULL);
    Bow b=e.voice[0][0].bow;
    assert(b.delay[1]>0 && b.delay[2]>b.delay[1] && b.delay[2]<=192 && b.phase[2]);
}

// Sample the actual dry stem at audio rate across onsets and finger
// changes. The second bowed attack should differ from the first even
// with identical notes and levels, but the link must consume no RNG.
static void seams(void) {
    setup();
    s.phrase[0][0][0]=make_step(69,0,80,GATE,4,0);
    s.phrase[0][1][0]=make_step(69,0,80,GATE,7,0);
    s.phrase[0][2][0]=make_step(70,1,80,GATE,7,0);
    s.phrase[0][3][0]=make_step(76,1,80,GATE,4,0);
    play();
    float last=0, max=0, span=0;
    uint32_t rng=0;
    for (int i=0; i<19000; i++) {
        float buf[2];
        engine_render(&e,buf,1);
        float z=e.stem[0][0];
        assert(isfinite(z) && z==e.stem[0][1]);
        max=fmaxf(max,fabsf(z-last));
        if (i==12000 || i==18000) span=fmaxf(span,fabsf(z-last));
        if (i==11999) rng=e.voice[0][0].noise;
        if (i>=12000) assert(rng==e.voice[0][0].noise);
        last=x[i]=z;
    }
    assert(memcmp(x,x+6000,1200*sizeof(float)));
    assert(max<.2f && span<.08f);
    printf("Dry stem max step %.6f, at joins %.6f\n",max,span);
}

static void timing(void) {
    for (int tempo=0; tempo<3; tempo++) for (int bounce=0; bounce<2; bounce++) {
        setup();
        s.bpm=(int[]){76,120,156}[tempo];
        s.instrument[0]=preset_sound(bounce ? VIOLIN_SAUTILLE : SOLO_VIOLIN);
        for (int i=0; i<16; i++) {
            s.phrase[0][i][0]=make_step(72,0,90,GATE,bounce ? 2 : 4,0);
            if (bounce) s.rule[0][i][0].hits=2;
        }
        play();
        engine_init(&other,&s,NULL);
        engine_play(&other,0,0,EMPTY);
        int silent=0;
        double last=0, max=0;
        for (int i=0; i<2*RATE; i+=256) {
            engine_render(&e,x,256);
            engine_render(&other,y,19);
            engine_render(&other,y+38,237);
            assert(!memcmp(x,y,512*sizeof(float)) && !memcmp(e.stem,other.stem,sizeof e.stem));
            for (int j=0; j<512; j+=2) {
                max=fmax(max,fabs(x[j]-last));
                last=x[j];
                silent+=x[j]==0;
            }
        }
        assert(max<.3 && !e.steals);
        assert(silent>0);
        printf("%d BPM %s max step %.4f, silent frames %d\n",s.bpm,bounce ? "X2" : "single",max,silent);
    }
}

int main(void) {
    format();
    joins();
    scenes();
    attacks();
    pressure();
    tones();
    seams();
    timing();
    puts("Bows, links, pressure, ring, tracker timing and format passed");
}
