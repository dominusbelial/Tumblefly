// SPDX-License-Identifier: GPL-3.0-or-later
// Offline reading of Kellner II. The bar table keeps course identity even
// where open and stopped strings give the same pitch.
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

static const char *const bars[]={
#include "kellner.inc"
};
_Static_assert(sizeof bars/sizeof *bars==50,"Kellner II");
static const int open_key[]={65,62,57,53,50,45,43,42,40,38};
typedef struct { int first,last,bpm; const char *what,*where; } Span;
static const Span plan[]={
    {1,11,96,"A D chord opens one string at a time","T1 lanes 1-6 > tablature courses"},
    {12,17,82,"Three pulses under the high replies","T2 > open basses in lanes 1-3"},
    {18,24,52,"Adagio > repeated three-note chords","T1 and T2 > listen for the bass move"},
    {25,39,116,"Arioso > dotted notes and quick turns","T1 > two tracker bars per measure"},
    {40,50,112,"Vivace > the open strings ring on","T1 > follow the notes across lanes"}
};
enum { N=sizeof plan/sizeof *plan };
static Song song;
static int rows[N],phrases;
static void caption(SongScene *c, int i, int bar, const char *a, const char *b) {
    assert(i<CAPTIONS && bar<=c->bars && strlen(a)<=CAPTION_WIDTH && strlen(b)<=CAPTION_WIDTH);
    c->caption[i].bar=bar;
    strcpy(c->caption[i].line[0],a);
    strcpy(c->caption[i].line[1],b);
}

static void layout(void) {
    Song *s=&song;
    song_init(s);
    s->enabled=3;
    s->bpm=plan[0].bpm;
    s->root=62; s->scale=MAJOR;
    s->tuning=tuning_builtin(TET,415);
    s->seed=1747;
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    for (int t=0; t<2; t++) {
        s->source[t].param[PATCH_ID]=t;
        s->volume[t]=t ? 76 : 97;
        s->send[t][1]=24;
    }
    int row=0;
    for (int i=0; i<N; i++) {
        Span a=plan[i];
        assert(scene_add(s,0)==i);
        SongScene *c=s->arrangement.scene+i;
        c->row=rows[i]=row;
        c->transition=SCENE_CUT;
        c->bars=(a.last-a.first+1)*(i==3 ? 2 : 1);
        c->state.bpm=a.bpm;
        if (i==1) c->state.rhythm.meter=THREE_FOUR;
        caption(c,0,1,a.what,a.where);
        if (!i) caption(c,1,6,"Hear the bass climb by half steps","T2 > stopped and open diapasons");
        if (i==1) caption(c,1,4,"The bass changes under the pattern","3/2 > one tracker beat per half note");
        if (i==2) caption(c,1,6,"The chords give way to a single line","T1 > descending pairs on top");
        if (i==3) caption(c,1,23,"A flourish returns with a new ending","T1 > watch the gaps between runs");
        if (i==4) {
            caption(c,1,7,"A bell-like ripple over a rising bass","T2 > follow D E F# G");
            caption(c,2,10,"D rings twice at the same pitch","T1 > open lane 2 and stopped lane 3");
        }
        int links=(c->bars*(i==1 ? 72 : 96)+95)/96;
        for (; links>0; links-=16,row++) for (int t=0; t<2; t++) {
            int chain=2*row+t;
            s->order[row][t]=chain;
            for (int j=0; j<links && j<16; j++) s->chain[chain][j]=phrases++;
        }
    }
    s->arrangement.loop=0;
}

typedef struct { int tick,course,key,level,gate; } Note;
static Note note[512];
static int count,events;
static FILE *ledger;

static void pluck(int tick, int course, int key, int level, int gate) {
    assert(count<512 && level>0 && level<=100);
    note[count++]=(Note){tick,course,key,level,gate};
}

// In 3/2 count halves as beats. Double the Arioso grid so each 32nd
// has its own step on the same string, even in the middle of a run.
static int read_section(int i) {
    Span s=plan[i];
    int scale=i==3 ? 2 : 1, time=0;
    count=0;
    for (int b=s.first; b<=s.last; b++) {
        int d=0, pos=0;
        for (const char *p=bars[b-1]; *p;) {
            if (*p==' ') { p++; continue; }
            if (*p=='/') {
                char *end;
                d=strtol(p+1,&end,10);
                assert(d>0 && d<=48);
                p=end;
                continue;
            }
            assert(d);
            int chord=strcspn(p," ")/2;
            if (*p=='-') p++;
            for (int j=0; j<chord; j++) {
                int k=*p=='X' ? 9 : *p-'1', fret=p[1]-'a';
                assert(k>=0 && k<10 && fret>=0 && fret<=6);
                p+=2;
                int key=open_key[k]+fret;
                int level=(int[]){83,79,76,80,85}[i]+(pos%24 ? -4 : 5);
                // Light slurred notes, stronger thumb, and a gradual Adagio swell.
                if (d==3 || (b>=4 && b<=5 && pos%24==6)) level-=9;
                if (k>=5) level+=3;
                if (i==2) {
                    level+=b<=22 ? (b-20)*3 : -4;
                    level+=(int[]){0,-2,4,-5}[pos/12%4];
                }
                if (chord>1) level-=5*chord+3;
                if (b==49 || b==50) level-=pos/12;
                int tick=time+pos*scale;
                // Let the thumb lead on accented chords. Ease into the cadence.
                if (chord>=3 && !(pos%48)) tick+=(chord-j)/2;
                if (b==50) tick+=pos/12;
                // Commas at the Arioso cadences: upper grace on the beat.
                if ((b==37 || b==39) && !pos && k==2) {
                    pluck(tick,k,key+2,level-9,5);
                    tick+=6;
                }
                int ring=k>=6 ? 60 : !fret ? 36 : k>=4 ? 24 : 15;
                if (d>ring) ring=d;
                pluck(tick,k,key,level,ring*scale);
            }
            pos+=d;
        }
        assert(pos==(i==1 ? 72 : 96));
        time+=pos*scale;
    }
    return time;
}

static void engrave(int i) {
    int end=read_section(i);
    for (int j=0; j<count; j++) {
        Note a=note[j];
        int track=a.course/6,lane=a.course%6;
        int stop=a.tick+a.gate;
        if (stop>end) stop=end;
        for (int h=j+1; h<count; h++) {
            Note b=note[h];
            // Damp the old diapason at the change of bass. Stop close
            // neighbours rubbing, but let the rest of the chord vibrate.
            if (b.course==a.course || (track && b.course>=5) ||
                (b.tick>a.tick && abs(b.key-a.key)==1)) {
                if (b.tick<stop) stop=b.tick;
            }
        }
        int step=a.tick/TICKS,row=rows[i]+step/256;
        int chain=song.order[row][track],p=song.chain[chain][step/16%16];
        assert(p>=0 && stop>a.tick);
        Step *cell=&song.phrase[p][step%16][lane];
        assert(cell->note==EMPTY);
        *cell=make_step(a.key,track,a.level,GATE,stop-a.tick,a.tick%TICKS);
        fprintf(ledger,"%d %d %d %d %d %d %d\n",i,a.tick,track,lane,a.key,a.level,stop-a.tick);
        events++;
    }
}

static void save(int top, int bass, const char *path) {
    for (int t=0; t<2; t++) {
        song.instrument[t]=preset_sound(t ? bass : top);
        song.instrument[t].param[PAN]=t ? -9 : 6;
    }
    assert(song_save(&song,path));
}

int main(void) {
    layout();
    ledger=fopen("build/kellner.events","w");
    assert(ledger);
    for (int i=0; i<N; i++) engrave(i);
    assert(!fclose(ledger));
    save(ARCHLUTE,ARCHLUTE,"build/kellner-archlute.tfly");
    save(THEORBO,THEORBO,"build/kellner-theorbo.tfly");
    save(ARCHLUTE,THEORBO,"build/kellner.tfly");
    int n;
    uint64_t frames=arrangement_frames(&song,&n,true);
    printf("Kellner: %d tracker bars, %d phrases, %d attacks, %llu frames\n",
           n,phrases,events,(unsigned long long)frames);
}
