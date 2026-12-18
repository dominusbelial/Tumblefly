// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../tools/llanos.h"
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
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

static void run(const char *name, int id, int snap, int voices, bool rec, bool jump) {
    float out[512], input[512]={0}, view[4096];
    double dt[3000], mean=0;
    int peak=0, late=0, n=voices ? 750 : 3000;
    engine_init(&e,&s,NULL);
    e.outgoing=&q.outgoing;
    engine_play_slot(&e,0,0,EMPTY,jump);
    atomic_store(&q.view.enabled,rec);
    atomic_store(&q.jam.enabled,rec ? JAM_RUNNING : 0);
    atomic_store(&q.jam.drops,0);
    for (int i=0; i<n; i++) {
        if (rec) capture_feed(&q.input,input,256);
        if (jump && i%300==150) scene_queue(&e,1-e.slot);
        double start=us();
        render_block(&q,&e,out,256);
        dt[i]=us()-start;
        mean+=dt[i]/n;
        late+=dt[i]>256e6/RATE;
        int count=0;
        for (int t=0; t<TRACKS; t++) for (int j=0; j<VOICES; j++) count+=!!e.voice[t][j].stage;
        if (count>peak) peak=count;
        for (int j=0; j<512; j++) assert(isfinite(out[j]));
        if (rec && i%6==5) view_pull(&q.view,view,2048);
        atomic_store(&q.jam.tail,atomic_load(&q.jam.head));
        atomic_store(&q.read,atomic_load(&q.write));
    }
    double entry=dt[0];
    qsort(dt,n,sizeof *dt,compare);
    printf("%d %s %d %d %d %.3f %.3f %.3f %.3f %d %u %d %u\n",id,name,snap,voices,rec,
        mean,dt[n*95/100],dt[n-1],entry,peak,e.steals,late,atomic_load(&q.jam.drops));
    fflush(stdout);
}

int main(void) {
    puts("id case snap voices rec_view mean_us p95_us max_us cold_us peak steals late drops");
    for (int id=ARPA; id<=BAJO; id++) for (int n=1; n<=32; n=n==1 ? 8 : n+8)
        for (int snap=0; snap<=(id==MARACAS ? 0 : 90); snap+=90) for (int restart=0; restart<2; restart++) {
            llanos_grid(&s,TRACKS);
            s.instrument[0]=preset_sound(id);
            if (id==MARACAS) s.instrument[1]=s.instrument[0];
            s.instrument[0].snap=snap;
            for (int t=0; t<TRACKS; t++) for (int j=1; j<6; j++) s.chain[t][j]=EMPTY;
            for (int k=0; k<n; k++) for (int i=0; i<(restart ? 16 : 1); i++) {
                int t=k%TRACKS, lane=k/TRACKS;
                int note=id==MARACAS ? 66+lane%2 : id==BAJO || id==ARPA ? 28 : 57+lane;
                llanos_cell(&s,t,i,lane,note,id==MARACAS ? lane/2 : 0,100,restart ? 3 : 96);
                if (restart) s.rule[t*STEPS][i][lane].hits=id==BANDOLA ? 3 : 2;
            }
            run(!restart ? "held" : id==BANDOLA ? "X3" : "X2",id,snap,n,false,false);
        }
    for (int id=REQUINTO; id<=TAMBORA; id++) for (int n=1; n<=32; n=n==1 ? 8 : n+8)
        for (int alt=0; alt<=(id!=FURRUCO); alt++) for (int restart=0; restart<2; restart++) {
            int snap=id<=ANDINA && alt ? 90 : 0;
            llanos_grid(&s,TRACKS);
            s.instrument[0]=preset_sound(id);
            s.instrument[0].snap=snap;
            for (int t=0; t<TRACKS; t++) for (int j=1; j<6; j++) s.chain[t][j]=EMPTY;
            for (int k=0; k<n; k++) for (int i=0; i<(restart ? 16 : 1); i++) {
                int t=k%TRACKS, lane=k/TRACKS;
                int note=id<=ANDINA ? 67+lane : 60+alt;
                llanos_cell(&s,t,i,lane,note,0,100,restart ? 3 : 96);
                if (restart) s.rule[t*STEPS][i][lane].hits=2;
            }
            const char *label=id==CARRACA && alt ? (restart ? "scrapeX2" : "scrape") :
                id==TAMBORA && alt ? (restart ? "aroX2" : "aro") : restart ? "X2" : "held";
            run(label,id,snap,n,false,false);
        }
    for (int n=4; n<=6; n+=2) for (int stop=0; stop<2; stop++) {
        int id=n==4 ? TIPLE : CLASSICAL_GUITAR;
        llanos_grid(&s,1);
        s.instrument[0]=preset_sound(id);
        for (int j=0; j<96; j++) {
            strings(&s,0,j,0,j%7,9,j%2,stop,true);
            for (int k=4; k<n; k++) llanos_cell(&s,0,j,k,40+k,0,80,stop ? 2 : 8);
        }
        run(stop ? "stops" : "strum",id,0,n,false,false);
    }
    llanos_grid(&s,1);
    s.instrument[0]=preset_sound(MARACAS);
    for (int i=0; i<2; i++) llanos_cell(&s,0,0,i,66+i,0,95,576);
    run("hands",MARACAS,0,2,false,false);
    char error[128];
    assert(song_load(&s,"build/m67c/extras.tfly",error,sizeof error));
    for (int rec=0; rec<2; rec++) run("extras",EMPTY,0,0,rec,false);
    assert(song_load(&s,"build/m67a/corrido.tfly",error,sizeof error));
    for (int i=0; i<2; i++) {
        int j=scene_add(&s,0);
        assert(j==i);
        SongScene *c=s.arrangement.scene+j;
        c->bars=8; c->sounds=1; c->transition=i ? SCENE_FADE : SCENE_CUT;
        c->state.seed+=i;
    }
    for (int jump=0; jump<2; jump++) for (int rec=0; rec<2; rec++)
        run(jump ? "cues" : "study",EMPTY,0,0,rec,jump);
}
