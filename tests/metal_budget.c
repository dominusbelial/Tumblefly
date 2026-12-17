// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

static Queue q;
static Engine e;
static Song s;
static double us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return t.tv_sec*1e6+t.tv_nsec*.001;
}
static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}
enum { BLOCK_COUNT=20000 };
static void run(const char *name, int amps, int blocks, bool move, bool keys) {
    static double dt[SCENES][BLOCK_COUNT];
    double sum[SCENES]={0}, entry[SCENES]={0};
    int count[SCENES]={0}, max[SCENES]={0}, late[SCENES]={0};
    float out[512], input[512], view[4096];
    for (int j=0; j<512; j++) input[j]=.1f*sinf(.025f*j);
    engine_init(&e,&s,NULL);
    engine_init(&q.outgoing,&s,NULL);
    e.outgoing=&q.outgoing;
    engine_play(&e,0,0,EMPTY);
    atomic_store(&q.view.enabled,1);
    atomic_store(&q.jam.enabled,JAM_RUNNING);
    atomic_store(&q.input.gain,80);
    for (int i=0; i<blocks && !e.finished; i++) {
        capture_feed(&q.input,input,256);
        if (move && !(i%12)) for (int t=0; t<amps; t++) {
            e.song.amp[t].value[AMP_VOICING]=(i/3)%101;
            e.song.amp[t].value[AMP_CAB]^=1;
        }
        double start=us();
        if (keys && !(i%32)) live_event(&e,(MidiEvent){MIDI_ON,0,45+i/32%6,80},0,0,45+i/32%6);
        render_block(&q,&e,out,256);
        double d=us()-start;
        int k=e.arranged ? e.letter : 0;
        if (!count[k]) entry[k]=d;
        dt[k][count[k]++]=d;
        sum[k]+=d;
        late[k]+=d>256e6/RATE;
        int voices=0;
        for (int t=0; t<TRACKS; t++) for (int j=0; j<VOICES; j++)
            voices+=!!e.voice[t][j].stage+(e.fade_units && q.outgoing.voice[t][j].stage);
        if (voices>max[k]) max[k]=voices;
        for (int j=0; j<512; j++) assert(isfinite(out[j]));
        if (i%6==5) view_pull(&q.view,view,2048);
        atomic_store(&q.jam.tail,atomic_load(&q.jam.head));
        atomic_store(&q.read,atomic_load(&q.write));
    }
    view_pull(&q.view,NULL,0);
    for (int i=0; i<SCENES; i++) if (count[i]) {
        int n=count[i];
        qsort(dt[i],n,sizeof(double),compare);
        int inserts=amps;
        if (amps<0) {
            const SceneState *scene=&s.arrangement.scene[i].state;
            inserts=0;
            for (int t=0; t<TRACKS; t++) if ((scene->enabled&(1<<t)) && scene->amp[t].value[AMP_DRIVE]) inserts++;
        }
        printf("%s %d %d %c %.2f %.2f %.2f %.2f %d %u %d %d\n",name,inserts,amps<0 ? s.arrangement.scene[i].state.bpm : s.bpm,'A'+i,
            sum[i]/n,dt[i][n*95/100],dt[i][n-1],entry[i],max[i],e.steals,late[i],atomic_load(&q.jam.drops));
    }
}

// Direct paired cost on identical input, including the same scratch copy.
// Run after the end-to-end cases to keep their table machine-readable.
static double insert_cost(bool stereo, bool scalar) {
    float x[TRACKS][CONTROL][2], y[TRACKS][CONTROL][2];
    memset(e.amp,0,sizeof e.amp);
    for (int t=0; t<TRACKS; t++) {
        e.song.amp[t]=amp_preset[1];
        for (int i=0; i<CONTROL; i++) {
            x[t][i][0]=.2f*sinf(.3f*i+t);
            x[t][i][1]=x[t][i][0]*(stereo ? .8f : 1);
        }
    }
    enum { N=4000 };
    double start=us();
    for (int j=0; j<N; j++) {
        memcpy(y,x,sizeof x);
        if (scalar) for (int t=0; t<TRACKS; t++)
            amp_block(e.amp+t,e.song.amp[t],y[t],CONTROL);
        else amp_tracks(&e,y,CONTROL,TRACK_MASK);
    }
    return (us()-start)*256/(N*TRACKS*CONTROL);
}

int main(void) {
    char error[128];
    puts("case amps bpm scene mean p95 max entry voices steals late drops");
    assert(song_load(&s,"app/songs/kit-demo.tfly",error,sizeof error));
    run("kit",-1,BLOCK_COUNT,false,false);
    for (int speed=220; speed<=240; speed+=20) {
        song_init(&s);
        s.bpm=speed;
        s.instrument[0]=preset_sound(TIGHT_RHYTHM);
        s.chain[0][0]=0;
        for (int t=0; t<TRACKS; t++) s.order[0][t]=0;
        for (int i=0; i<16; i++) for (int j=0; j<4; j++) {
            s.phrase[0][i][j]=make_step(33+7*j,0,65,NONE,0,0);
            s.rule[0][i][j].hits=2;
        }
        for (int n=0; n<=8; n++) {
            if (n) s.amp[n-1]=amp_preset[1];
            run("x2",n,1200,false,false);
        }
        s.instrument[0].param[PAN]=20;
        for (int n=0; n<=8; n++) {
            for (int t=0; t<TRACKS; t++) s.amp[t]=t<n ? amp_preset[1] : (Amp){0};
            run("stereo",n,1200,false,false);
        }
        run("switch",8,1200,true,true);
        for (int i=0; i<16; i++) for (int j=0; j<4; j++) s.rule[0][i][j].hits=4;
        run("x4",8,1200,false,true);
        for (int i=0; i<2; i++) {
            SongScene *c=&s.arrangement.scene[scene_add(&s,0)];
            c->transition=SCENE_FADE; c->bars=c->fade=1; c->sounds=1;
        }
        run("fade",8,1200,false,true);
        s.arrangement=(Arrangement){0};
        memset(s.rule,0,sizeof s.rule);
        for (int i=1; i<16; i++) for (int j=0; j<4; j++) s.phrase[0][i][j]=empty_step;
        s.instrument[0]=preset_sound(COLD_TREMOLO);
        run("sustain",8,1200,false,false);
        for (int j=0; j<4; j++) s.phrase[0][0][j]=make_step(40+7*j,0,65,GATE,3,0);
        run("sparse",8,1200,false,false);
    }
    for (int stereo=0; stereo<=1; stereo++) {
        double old=insert_cost(stereo,true);
        double current=insert_cost(stereo,false);
        printf("# %s us/amp/256 at eight tracks: scalar %.3f batch %.3f speedup %.2fx\n",
               stereo ? "stereo" : "centre",old,current,old/current);
    }
}
