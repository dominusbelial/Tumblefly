// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <time.h>

enum { EVENTS=5364, CYCLE_STEPS=192, ROWS_PLAYED=9, MUSIC=5924572 };
static const int first[]={0,1,3,5,6,7,9};
static Song s;
static Engine e;
static Queue q;
static float out[2*BLOCK];

static void load(const char *name) {
    char path[80], error[128];
    snprintf(path,sizeof path,"app/songs/%s.tfly",name);
    assert(song_load(&s,path,error,sizeof error));
#ifndef ZUMBA_BENCH
    snprintf(path,sizeof path,"build/%s-roundtrip.tfly",name);
    assert(song_save(&s,path));
#endif
}

#ifndef ZUMBA_BENCH
static int phrase(int r, int t, int j) {
    int c=s.order[r][t];
    assert(c>=0 && s.chain[c][j/STEPS]>=0);
    return s.chain[c][j/STEPS];
}

// Cuatro courses in stroke order. The seventh and triad on A differ.
static const int chords[][4]={
    {57,65,69,62},{57,64,67,61},{57,62,66,60},{58,62,67,62},
    {59,62,68,64},{57,64,69,61},{57,62,66,62},{59,62,67,59}
};
static const char changes[]="0010022333453010";

static void starter(const char *name, int bpm, const int *roots, int bars, bool derecho) {
    load(name);
    assert(s.bpm==bpm && s.enabled==15 && !s.arrangement.length && s.rhythm.meter==THREE_FOUR);
    assert(s.scale==(derecho ? MAJOR : MINOR) && s.root==50);
    const char *pattern=derecho ? "6711" : bars==4 ? "0011" : changes;
    bool used[LEGACY_IDS]={0};
    for (int t=0; t<4; t++) {
        int c=s.order[0][t];
        assert(c>=0 && s.order[1][t]==EMPTY && s.chain[c][bars*12/STEPS]==EMPTY);
        for (int j=0; j<bars*12; j++) {
            int p=phrase(0,t,j), i=j%12/2, phase=(i+(derecho ? 2 : 0))%3;
            assert(p<LEGACY_IDS);
            if (!(j%STEPS)) { assert(!used[p]); used[p]=true; }
            bool stop=phase==2;
            int gesture=t==1 && !(j%2) ? 6+(i%2)*STRUM_UP+stop*STRUM_STOP : 0;
            assert(s.strum[p][j%STEPS]==gesture);
            for (int k=0; k<VOICES; k++) {
                Step a=s.phrase[p][j%STEPS][k];
                if (gesture && k<4) {
                    assert(a.note==chords[pattern[j/12]-'0'][k] && a.value==(stop ? 2 : 8));
                } else if (t==2 && !(j%2) && k==stop)
                    assert(a.note==(stop ? 65 : 60+phase));
                else if (t==3 && !k && !(j%2) && (i==(derecho ? 2 : 0) || i==4))
                    assert(a.note==roots[j/12]-(i==4 ? 5 : 0));
                else assert(a.note==EMPTY);
            }
        }
    }
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int heard=0;
    for (int left=bars*180*RATE/bpm; left>0; left-=BLOCK) {
        engine_render(&e,out,left<BLOCK ? left : BLOCK);
        for (int t=0; t<TRACKS; t++) if (e.stem[t][0] || e.stem[t][1]) heard|=1<<t;
        assert(!e.steals && !e.bus.master.reduction);
    }
    assert(heard==14 && e.serial==(unsigned)bars*32);
}

typedef struct { int frame,t,k,key,level,gate,gesture; } Hit;
static Hit hit[EVENTS];

static int by_frame(const void *x, const void *y) {
    return ((const Hit *)x)->frame-((const Hit *)y)->frame;
}

static void verify(void) {
    FILE *f=fopen("build/zumba.events","r");
    assert(f);
    int stops=0, ornaments=0;
    for (int n=0; n<EVENTS; n++) {
        int r,j,t,k,offset;
        Hit *h=hit+n;
        assert(fscanf(f,"%d%d%d%d%d%d%d%d",&r,&j,&t,&k,&h->key,&h->level,&h->gate,&offset)==8);
        assert((unsigned)r<ROWS_PLAYED && (unsigned)j<CYCLE_STEPS && (unsigned)t<6 && (unsigned)k<VOICES);
        h->t=t; h->k=k;
        h->frame=(((r*CYCLE_STEPS+j)*TICKS+offset)*TICK_UNITS+209)/210;
        if (offset) { assert(offset==3 && r==8 && !t); ornaments++; }
        if (t==1) {
            bool up=j%4==2, stop=j%6==4 || (r==8 && j==180);
            assert(!(j%2) && k<4 && h->gate==(stop ? 2 : 8));
            assert(h->key==chords[changes[j/12]-'0'][k]);
            h->gesture=6+up*STRUM_UP+stop*STRUM_STOP;
            assert(s.strum[phrase(r,t,j)][j%STEPS]==h->gesture);
            h->frame+=96*(up ? 3-k : k);
            stops+=stop && !k;
        } else if (t==2) {
            assert((h->key==65)==(j%6==4 || (r==8 && j==180)));
            assert(k==(h->key==65));
        } else if (t==3) assert(j%12==0 || j%12==8);
    }
    int extra;
    assert(fscanf(f,"%d",&extra)==EOF && !ferror(f));
    fclose(f);
    assert(stops==286 && ornaments==9);
    qsort(hit,EVENTS,sizeof *hit,by_frame);
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    int at=0;
    for (int n=0; n<EVENTS;) {
        int frame=hit[n].frame, before=n;
        while (at<frame) {
            int len=frame-at>BLOCK ? BLOCK : frame-at;
            engine_render(&e,out,len);
            at+=len;
        }
        assert(e.serial==(unsigned)n);
        engine_render(&e,out,1);
        at++;
        do {
            Hit h=hit[n++];
            Voice *v=&e.voice[h.t][h.k];
            assert(v->stage && v->serial>(unsigned)before && v->note==h.key);
            assert(v->instrument==h.t && v->gate==h.gate && v->level==h.level);
            if (h.t==1) {
                assert(v->gesture==h.gesture);
                if (h.gesture&STRUM_STOP)
                    assert(v->patch.orch.value[PALM]==96 && v->patch.param[RELEASE]==17);
            }
        } while (n<EVENTS && hit[n].frame==frame);
        assert(e.serial==(unsigned)n);
    }
    for (; at<MUSIC+4*RATE; at+=BLOCK) engine_render(&e,out,BLOCK);
    assert(e.finished && e.serial==EVENTS && !e.steals);
}
#endif

static double us(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC,&t);
    return 1e6*t.tv_sec+t.tv_nsec*.001;
}
static int compare(const void *x, const void *y) {
    double a=*(const double *)x,b=*(const double *)y;
    return (a>b)-(a<b);
}

static void bench(bool rec) {
    static double dt[5200];
    float input[2*BLOCK]={0}, view[4096];
    atomic_store(&q.view.enabled,rec);
    atomic_store(&q.jam.enabled,rec ? JAM_RUNNING : 0);
    atomic_store(&q.jam.drops,0);
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
#ifndef ZUMBA_BENCH
    static Engine other;
    engine_init(&other,&s,NULL);
    engine_play(&other,0,0,EMPTY);
#endif
    int frame=0;
    for (int i=0; i<6; i++) {
        double sum=0;
        int peak=0, late=0, n=0, heard=0;
        while (frame*210LL<first[i+1]*CYCLE_STEPS*TICKS*TICK_UNITS) {
            if (rec) capture_feed(&q.input,input,BLOCK);
            double start=us();
            render_block(&q,&e,out,BLOCK);
            double elapsed=us()-start;
            assert(n<5200);
            dt[n++]=elapsed;
            sum+=elapsed;
            late+=elapsed>1e6*BLOCK/RATE;
            frame+=BLOCK;
            if (rec && n%6==0) view_pull(&q.view,view,2048);
            atomic_store(&q.jam.tail,atomic_load(&q.jam.head));
            atomic_store(&q.read,atomic_load(&q.write));
            int active=0;
            for (int t=0; t<TRACKS; t++) {
                if (n>2 && e.slot==i && (e.stem[t][0] || e.stem[t][1])) heard|=1<<t;
                for (int k=0; k<VOICES; k++) active+=!!e.voice[t][k].stage;
            }
            if (active>peak) peak=active;
            assert(!e.steals && !e.bus.master.reduction);
#ifndef ZUMBA_BENCH
            float split[2*BLOCK];
            engine_render(&other,split,19);
            engine_render(&other,split+38,BLOCK-19);
            assert(!memcmp(out,split,sizeof out) && !memcmp(e.stem,other.stem,sizeof e.stem));
            for (int j=0; j<2*BLOCK; j++) assert(isfinite(out[j]) && fabsf(out[j])<.8f);
#endif
        }
        double entry=dt[0];
        qsort(dt,n,sizeof *dt,compare);
        printf("%c %d %d %d %.2f %.2f %.2f %.2f %d %u %u\n",'A'+i,rec,n,peak,sum/n,
               dt[95*n/100],dt[n-1],entry,late,e.steals,atomic_load(&q.jam.drops));
        assert(peak<=13 && 450+60*peak<1760);
        assert(heard==((int[]){6,15,15,31,35,31})[i]);
    }
    assert(e.finished && e.serial==EVENTS && !atomic_load(&q.jam.drops));
}

int main(void) {
#ifndef ZUMBA_BENCH
    starter("seis-derecho",180,(int[]){38,43,33,33},4,true);
    starter("gaban",156,(int[]){38,38,33,33},4,false);
    starter("zumba-start",210,(int[]){38,38,33,38,38,38,38,43,43,43,40,33,43,38,33,38},16,false);
#endif
    load("zumba");
    int bars=0;
    assert(arrangement_frames(&s,&bars,true)==MUSIC && bars==144);
    assert(s.arrangement.length==6 && !s.arrangement.loop && s.fx[LIMITER]);
    for (int i=0; i<6; i++) {
        SongScene *c=s.arrangement.scene+i;
        assert(c->row==first[i] && c->bars==16*(first[i+1]-first[i]) && c->sounds);
        assert(!c->ramp && c->transition==SCENE_CUT && c->state.bpm==210);
        assert(c->state.rhythm.meter==THREE_FOUR && c->state.instrument[4].snap==(i==5 ? 100 : 86));
        assert(c->caption[0].bar==1 && c->caption[1].line[1][0]);
        engine_init(&e,&s,NULL);
        engine_play_slot(&e,0,0,EMPTY,i);
        double start=us();
        engine_render(&e,out,BLOCK);
        printf("Direct %c %.2f us\n",'A'+i,us()-start);
        assert(e.slot==i && e.row==first[i] && e.serial && e.song.instrument[4].snap==c->state.instrument[4].snap);
        scene_queue(&e,(i+1)%6);
        for (int n=0; n<165; n++) engine_render(&e,out,BLOCK);
        assert(e.slot==(i+1)%6);
    }
#ifndef ZUMBA_BENCH
    verify();
#endif
    puts("scene rec_view blocks voices mean_us p95_us max_us entry_us late steals drops");
    bench(false);
    bench(true);
}
