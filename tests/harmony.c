// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Song s, ref;
static Engine e;

static void reset(void) {
    song_init(&s);
    s.root=60;
    s.enabled=1;
    s.scale=MAJOR;
    s.order[0][0]=s.chain[0][0]=0;
    s.progression=progressions[0];
}

static void play(void) {
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
}

static void advance(int frames) {
    float out[2*317];
    for (; frames>0; frames-=317) engine_render(&e,out,frames>317 ? 317 : frames);
}

static int sounding(int t, int pitch) {
    int n=0;
    for (int k=0; k<VOICES; k++) {
        Voice *v=&e.voice[t][k];
        if (v->stage && v->stage!=TAIL && (pitch==EMPTY || pitch==v->note)) n++;
    }
    return n;
}

static bool member(int root, int q, int pitch) {
    const int intervals[][4]={{0,4,7,-1},{0,3,7,-1},{0,3,6,-1},{0,4,7,10},
                              {0,4,7,11},{0,3,7,10},{0,2,7,-1},{0,5,7,-1}};
    for (int i=0; i<4; i++) if ((pitch-root+144)%12==intervals[q][i]) return true;
    return false;
}

static int nearest(int root, int q, int pitch) {
    for (int d=0; d<12; d++) {
        if (pitch>=d && member(root,q,pitch-d)) return pitch-d;
        if (pitch+d<128 && member(root,q,pitch+d)) return pitch+d;
    }
    abort();
}

static void pitches(void) {
    reset();
    s.harmony[0].follow=FOLLOW_CHORD;
    play();
    const int bars[]={4,4,4,4,12,3,4,1};
    const int keys[][12]={{0,7,9,5},{9,5,0,7},{2,7,0,0},{0,8,3,10},
                          {0,0,0,0,5,5,0,0,7,5,0,7},{0,5,7},{0,10,8,7},{0}};
    const int minor[]={4,1,1,1,0,7,1,0};
    for (int p=0; p<PROGRESSIONS; p++) {
        e.song.progression=progressions[p];
        for (int root=0; root<12; root++) for (int i=0; i<2*bars[p]; i++) {
            e.song.root=root+48;
            e.tempo_clock=(uint64_t)i*RATE*240;
            update_chord(&e);
            int bar=i%bars[p], quality=p==4 ? DOM7 : (minor[p]>>bar)&1;
            const Chord *c=current_chord(&e);
            assert(c && c->degree==keys[p][bar] && c->quality==quality);
            for (int n=0; n<128; n++) assert(follow_note(&e,0,n)==nearest(root+keys[p][bar],quality,n));
        }
    }
    for (int scale=0; scale<SCALES; scale++) for (int q=0; q<QUALITIES; q++) {
        e.song.scale=scale;
        e.song.root=127;
        e.song.progression.chord[0]=(Chord){10,q,1};
        e.song.harmony[0].harmony=TRIAD;
        for (int n=0; n<128; n++) {
            int pitch=follow_note(&e,0,n), extra[2];
            assert(pitch==nearest(137,q,n));
            assert(harmony_notes(&e,0,pitch,extra)==2);
            for (int j=0; j<2; j++) assert((unsigned)extra[j]<128 && member(137,q,extra[j]));
        }
    }
    puts("Eight presets over two loops in every key, all chord qualities and all scales passed");
}

static void timing(void) {
    reset();
    s.progression=progressions[4];
    s.bpm=137;
    s.phrase[0][8][1]=make_step(EMPTY,0,100,TEMPO,173,0);
    s.phrase[0][0][1]=make_step(EMPTY,0,100,TEMPO,137,0);
    s.phrase[0][0][0]=make_step(61,0,90,NONE,0,3);
    s.harmony[0].follow=FOLLOW_CHORD;
    play();
    // Each order loop is one bar. Carry fractional frame debt across
    // tempo commands and check both samples surrounding each change.
    int debt=0;
    for (int bar=0; bar<14; bar++) {
        int prev=e.chord, pitch=e.voice[0][0].note;
        uint64_t serial=e.serial;
        int at=chord_index(&s.progression,bar);
        advance(1);
        assert(e.chord==at && e.serial==serial && e.voice[0][0].note==pitch);
        if (bar==4 || bar==6 || bar==12) assert(prev!=at);
        int offset=(3*TICK_UNITS-debt+136)/137;
        advance(offset);
        assert(e.serial==serial+1 && e.voice[0][0].note==nearest(60+current_chord(&e)->degree,DOM7,61));
        for (int i=0; i<2; i++) {
            int bpm=i ? 173 : 137;
            int n=(RATE*120-debt+bpm-1)/bpm;
            debt+=n*bpm-RATE*120;
            advance(n-(i ? 0 : offset+1));
            assert(e.bpm==bpm && e.chord==at);
        }
    }
    s.chain[0][3]=0;
    s.order[1][0]=0;
    play();
    engine_play(&e,1,0,EMPTY);
    advance(1);
    assert(e.chord==1);
    puts("One-bar order under 12-bar progression, offset notes, held voices, seek and fractional tempo timing passed");
}

static void tracker(void) {
    reset();
    s.enabled=7;
    for (int t=0; t<3; t++) {
        s.order[0][t]=0;
        s.harmony[t].follow=t;
    }
    for (int i=0; i<STEPS; i++) s.phrase[0][i][0]=make_step(66,0,80,NONE,0,0);
    play();
    for (int i=0; i<STEPS; i++) {
        advance(i ? 6000 : 1);
        assert(e.voice[0][0].note==66 && e.voice[1][0].note==67);
        assert(e.voice[2][0].note==(i%4 ? 65 : 67));
    }
    assert(e.song.phrase[0][0][0].note==66);
    s.progression=(Progression){0};
    play();
    advance(1);
    for (int t=0; t<3; t++) assert(e.voice[t][0].note==66);
    puts("Literal Tracker, CHORD, beat accents, scale passing tones and progression OFF passed");
}

static void layers(void) {
    const int parts[][3]={{62},{62,65},{62,69},{62,65,69},{62,74},{62,69,74}};
    const int count[]={1,2,2,3,2,3};
    reset();
    s.phrase[0][0][0]=make_step(62,0,80,GATE,2,0);
    for (int mode=0; mode<HARMONIES; mode++) {
        s.harmony[0].harmony=mode;
        play();
        advance(1);
        assert(sounding(0,EMPTY)==count[mode]);
        for (int i=0; i<count[mode]; i++) assert(sounding(0,parts[mode][i]));
        advance(2000);
        assert(!sounding(0,EMPTY));
    }
    s.harmony[0].harmony=TRIAD;
    s.phrase[0][0][0]=make_step(62,0,80,NONE,0,0);
    s.phrase[0][1][0]=make_step(OFF,0,80,NONE,0,0);
    s.phrase[0][0][5]=make_step(70,0,80,CUT,1,0);
    play();
    advance(1);
    assert(sounding(0,70) && sounding(0,62));
    advance(1000);
    assert(!sounding(0,70) && sounding(0,62));
    advance(5000);
    assert(!sounding(0,EMPTY));

    reset();
    s.harmony[0].harmony=TRIAD;
    s.enabled=TRACK_MASK;
    play();
    Step d=make_step(62,0,90,GATE,24,0);
    generate_note(&e,0,d,EMPTY);
    for (int i=0; i<29; i++) note_on(&e,1+i/6,50+i,0,90);
    for (int j=0; j<3; j++) {
        assert(sounding(0,EMPTY)==3-j && sounding(0,62));
        int total=0;
        for (int t=0; t<TRACKS; t++) total+=sounding(t,EMPTY);
        assert(total==VOICE_BUDGET);
        if (j<2) note_on(&e,7,40+j,0,90);
    }
    e.song.harmony[7].harmony=POWER;
    uint64_t serial=e.serial;
    generate_note(&e,7,d,EMPTY);
    assert(e.serial==serial+1 && sounding(7,62));
    play();
    for (int i=0; i<6; i++) {
        d.note=60+i;
        generate_note(&e,0,d,EMPTY);
    }
    for (int i=0; i<6; i++) assert(sounding(0,60+i)==1);
    puts("All voicings, gate, CUT, OFF, lane reclamation and harmony-first local/global stealing passed");
}

static void roles(void) {
    reset();
    s.enabled=7;
    for (int t=0; t<3; t++) {
        s.source[t].param[SOURCE_TYPE]=BUTTERFLY;
        s.source[t].param[DENSITY]=0;
        s.source[t].param[BASS]=0;
        s.harmony[t].role=t+1;
        s.harmony[t].octave=t+1;
    }
    play();
    advance(1);
    assert(e.serial==4 && sounding(0,24) && sounding(1,36) && sounding(2,48) && sounding(2,55));
    Step f=make_step(77,0,75,GATE,6,0);
    advance(6000);
    for (int t=0; t<3; t++) generate_note(&e,t,f,EMPTY);
    assert(e.serial==5 && sounding(1,41));
    advance(90000);
    assert(e.serial==7 && sounding(0,31) && sounding(1,43));
    assert(sounding(2,48) && sounding(2,55) && e.voice[2][0].serial==3);
    e.song.enabled=4;
    advance(1);
    assert(!sounding(0,EMPTY) && !sounding(1,EMPTY));
    e.song.enabled=7;
    advance(6000);
    assert(sounding(0,31) && sounding(1,43));
    e.song.harmony[2].role=ROLE_OFF;
    advance(1000);
    assert(!sounding(2,EMPTY));
    reset();
    s.harmony[0].role=ROLE_ROOT;
    s.phrase[0][0][0]=make_step(60,0,90,TEMPO,240,0);
    play();
    advance(48001);
    assert(e.bpm==240 && e.serial==2 && sounding(0,43));
    puts("Root and bass attacks, bass octave, continuous drone, enable/disable, Tracker tempo passed");
}

static void stems(void) {
    reset();
    s.enabled=127;
    s.order[0][1]=0;
    s.output[STEMS]=1;
    s.output[LENGTH_MODE]=BY_BARS;
    s.output[BARS]=4;
    s.harmony[0].follow=FOLLOW_CHORD;
    for (int i=0; i<STEPS; i++) s.phrase[0][i][0]=make_step(57+i,0,80,GATE,5,0);
    ref=s;
    ref.harmony[0].follow=FOLLOW_SCALE;
    ref.order[0][0]=1;
    ref.progression=(Progression){0};
    s.order[0][2]=2;
    s.chain[2][0]=5;
    s.phrase[5][0][0]=make_step(62,0,80,GATE,8,0);
    s.harmony[2].harmony=TRIAD;
    s.harmony[3].role=ROLE_DRONE;
    s.harmony[4].role=ROLE_ROOT;
    s.harmony[5].role=ROLE_BASS;
    s.order[0][5]=3;
    s.chain[3][0]=6;
    s.phrase[6][5][0]=make_step(76,0,80,GATE,8,0);
    int *r=s.source[6].param;
    r[SOURCE_TYPE]=RINGS;
    r[N_RINGS]=1;
    r[R_STEPS]=16;
    r[R_HITS]=1;
    r[DEGREE]=3;
    s.harmony[6].follow=FOLLOW_CHORD;
    for (int t=2; t<7; t++) ref.order[0][t]=t;
    ref.phrase[5][0][0]=make_step(62,0,80,GATE,8,0);
    ref.phrase[5][0][5]=make_step(65,0,60,GATE,8,0);
    ref.phrase[5][0][4]=make_step(69,0,60,GATE,8,0);
    ref.phrase[6][0][0]=make_step(36,0,85,NONE,0,0);
    ref.phrase[6][0][1]=make_step(43,0,65,NONE,0,0);
    for (int b=0; b<4; b++) {
        Chord c=s.progression.chord[b];
        ref.chain[1][b]=b+1;
        ref.chain[0][b]=0;
        ref.chain[2][b]=5;
        ref.chain[3][b]=b ? 7 : 6;
        ref.chain[4][b]=8+b;
        ref.chain[5][b]=12+b;
        ref.chain[6][b]=16+b;
        ref.phrase[8+b][0][b%2]=make_step(36+c.degree,0,85,GATE,96,0);
        ref.phrase[12+b][0][0]=make_step(36+c.degree,0,85,GATE,24,0);
        ref.phrase[12+b][5][0]=make_step(40,0,80,GATE,8,0);
        ref.phrase[16+b][0][0]=make_step(nearest(60+c.degree,c.quality,65),0,98,GATE,6,0);
        for (int i=0; i<STEPS; i++)
            ref.phrase[b+1][i][0]=make_step(nearest(60+c.degree,c.quality,57+i),0,80,GATE,5,0);
    }
    Plan plan;
    assert(export_plan(&s,0,&plan));
    engine_init(&e,&s,NULL);
    assert(export_wav(&e,"build/follow.wav",&plan,NULL,NULL));
    engine_init(&e,&ref,NULL);
    assert(export_wav(&e,"build/literal.wav",&plan,NULL,NULL));
    for (int t=1; t<=7; t++) {
        Sample a={0}, b={0};
        char path[64];
        snprintf(path,sizeof path,"build/follow-T%d.wav",t);
        assert(sample_load(&a,path));
        snprintf(path,sizeof path,"build/literal-T%d.wav",t);
        assert(sample_load(&b,path));
        assert(a.frames==8*RATE && b.frames==a.frames);
        assert(!memcmp(a.pcm,b.pcm,4*a.frames));
        int peak=0;
        for (int j=0; j<2*a.frames; j++) if (abs(a.pcm[j])>peak) peak=abs(a.pcm[j]);
        assert(peak>100);
        free(a.pcm); free(b.pcm);
    }
    puts("Seven four-bar stems (CHORD, literal, triad, drone, root, bass, Rings) match independent literal scores byte for byte");
}

static void files(void) {
    reset();
    s.progression.count=CHORDS;
    for (int i=0; i<CHORDS; i++) s.progression.chord[i]=(Chord){i%12,i%QUALITIES,1<<(i%3)};
    for (int i=0; i<TRACKS; i++) s.harmony[i]=(Harmony){i%FOLLOWS,i%HARMONIES,i%ROLES,i%6};
    char error[128];
    assert(song_save(&s,"build/harmony.tfly"));
    assert(song_load(&ref,"build/harmony.tfly",error,sizeof error) && !memcmp(&s,&ref,sizeof s));
    const char *bad[]={"#tf-chord 12 0 1","#tf-chord 0 8 1","#tf-chord 0 1 3","#tf-chord 1 2",
                       "#tf-harmony 8 0 0 0 2","#tf-harmony 2 3 0 0 1","#tf-harmony 0 0 6 0 1",
                       "#tf-harmony 0 0 0 4 1","#tf-harmony 0 0 0 0 -1",NULL};
    for (int i=0; i<10; i++) {
        FILE *f=fopen("build/harmony-bad.tfly","w");
        assert(f);
        fputs("TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 1 1\n",f);
        if (bad[i]) fprintf(f,"%s\n",bad[i]);
        else for (int j=0; j<=CHORDS; j++) fputs("#tf-chord 0 0 1\n",f);
        fputs("end\n",f);
        assert(!fclose(f));
        assert(!song_load(&ref,"build/harmony-bad.tfly",error,sizeof error) && !memcmp(&s,&ref,sizeof s));
    }
    puts("16 chord slots and all track settings round trip, malformed records rejected atomically");
}

int main(void) {
    pitches();
    timing();
    tracker();
    layers();
    roles();
    stems();
    files();
}
