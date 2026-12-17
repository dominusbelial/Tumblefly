// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/engine.h"
#include <assert.h>
#include <string.h>
#include <time.h>

enum { LAST=PHRASES-1, END_CHAIN=CHAINS-1 };
static Song song, loaded, copy;
static Engine engine;

static double now(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec+t.tv_nsec*1e-9;
}

static void dense(void) {
    song_init(&song);
    song.bpm=300;
    song.enabled=1;
    for (int i=0; i<ROWS; i++) for (int t=0; t<TRACKS; t++)
        song.order[i][t]=(i+t)%CHAINS;
    for (int c=0; c<CHAINS; c++) for (int i=0; i<STEPS; i++)
        song.chain[c][i]=(c*STEPS+i)%PHRASES;
    for (int p=0; p<PHRASES; p++) for (int i=0; i<STEPS; i++) for (int k=0; k<VOICES; k++) {
        song.phrase[p][i][k]=make_step(48+p%24+k,63,100,GATE,65535,k);
        song.rule[p][i][k]=(StepRule){.condition=FIRST_PASS};
    }
    song.phrase[0][0][0]=make_step(EMPTY,0,0,TEMPO,300,0);
    song.phrase[0][0][1]=make_step(OFF,63,100,PITCH,255,5);
    song.phrase[LAST][15][5].note=127;
    double start=now();
    assert(song_save(&song,"build/capacity.tfly"));
    double saved=now();
    char error[128];
    assert(song_load(&loaded,"build/capacity.tfly",error,sizeof error));
    printf("Capacity %d cells, Song %zu Engine %zu, save %.3f s load %.3f s\n",
           PHRASES*STEPS*VOICES,sizeof song,sizeof engine,saved-start,now()-saved);
    assert(!memcmp(&song,&loaded,sizeof song));
    assert(song_save(&loaded,"build/capacity-copy.tfly"));
    Plan plan;
    assert(export_plan(&loaded,0,&plan) && plan.bars==ROWS*STEPS);
    engine_init(&engine,&loaded,NULL);
    engine_play(&engine,ROWS-1,0,EMPTY);
    float audio[512];
    for (int i=0; i<STEPS*150; i++) engine_render(&engine,audio,256);
    assert(engine.passes[0][LAST]==1 && engine.serial==STEPS*STEPS*VOICES);
    assert(engine.voice[0][5].note==127 && engine.peak[0]>0);
    engine_play(&engine,0,0,LAST);
    engine_render(&engine,audio,256);
    assert(engine.passes[0][LAST]==1 && engine.serial==1);
    // Whole-song WAV would take nearly an hour. Render the final phrase
    // through the normal order, master and stem paths as a one-bar excerpt.
    loaded.order[0][0]=END_CHAIN;
    loaded.chain[END_CHAIN][0]=LAST;
    loaded.output[LENGTH_MODE]=BY_BARS;
    loaded.output[BARS]=loaded.output[STEMS]=1;
    assert(export_plan(&loaded,0,&plan) && plan.frames==38400);
    engine_init(&engine,&loaded,NULL);
    assert(export_wav(&engine,"build/capacity.wav",&plan,NULL,NULL));
    assert(engine.serial==STEPS*VOICES && engine.voice[0][5].note==127);
}

static void reserve(void) {
    song_init(&song);
    for (int i=0; i<END_CHAIN; i++) song.chain[i][0]=LAST-1;
    for (int p=0; p<LAST; p++) song.rule[p][1][0].hits=2;
    song.order[0][0]=song.order[1][1]=END_CHAIN-1;
    song.phrase[LAST-1][0][0]=make_step(48,0,70,GATE,65535,5);
    for (int scope=VS_TRACK; scope<=VS_CHAIN; scope++) {
        if (scope==VS_SOUND) continue;
        Variation v={.scope=scope,.id=scope==VS_TRACK ? 0 : scope==VS_PHRASE ? LAST-1 : END_CHAIN-1,
                     .copy=V_HERE,.groups=1u<<V_GROOVE,.drums=1,.seed=42};
        assert(vary_sharing(&song,v)==V_SHARED);
        song_variation(&song,&copy,v,NULL);
        assert(copy.order[0][0]==END_CHAIN && copy.chain[END_CHAIN][0]==LAST);
        assert(copy.rule[LAST][1][0].hits==2 && copy.phrase[LAST][0][0].level!=70);
        assert(copy.order[1][1]==END_CHAIN-1 && copy.phrase[LAST-1][0][0].level==70);
        char error[128];
        assert(song_save(&copy,"build/capacity-vary.tfly"));
        assert(song_load(&loaded,"build/capacity-vary.tfly",error,sizeof error));
        assert(!memcmp(&loaded,&copy,sizeof copy));
        assert(vary_replay(&song,&loaded,&copy,loaded.vary,NULL));
        assert(!memcmp(&loaded,&copy,sizeof copy));
    }
    Recording take={.length=1,.count=1};
    for (int k=0; k<VOICES; k++) take.step[0][k]=empty_step;
    take.step[0][5]=song.phrase[LAST-1][0][0];
    assert(song_insert(&song,&take,ROWS-1)==ROWS-1 && song.order[ROWS-1][0]==END_CHAIN);
    assert(song.chain[END_CHAIN][0]==LAST && song.phrase[LAST][0][5].value==65535);
    copy=song;
    assert(song_insert(&song,&take,1)==EMPTY && !memcmp(&copy,&song,sizeof song));
}

int main(void) {
    dense();
    reserve();
    const char *bad[]={"order 0 0 256","chain 256 0 0","chain 0 0 2048","step 2048 0 0 0 0 0 0 0",
        "lane 2048 0 1 0 0 0 0 0 0","#tf-step 2048 0 0 2 0 0 0 0","step 2047 0 129 0 0 0 0 0",
        "step 2047 0 60 0 100 7 65536 5","step 2047 0 60 0 100 7 65535 6",
        "step 2047 0 60 0 100 7 -1 0","step 2047 0 60 0 100 6 300 1"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=tmpfile();
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",bad[i]);
        rewind(f);
        char error[128];
        assert(!song_read(&song,f,error,sizeof error) && strstr(error,"line 4"));
        assert(!memcmp(&song,&copy,sizeof song));
    }
    puts("Maximum grid, final row, phrase loop, export, scoped copies, recording and rejection passed");
}
