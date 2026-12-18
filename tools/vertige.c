// SPDX-License-Identifier: GPL-3.0-or-later
// Offline transcription of Royer's 1746 print. See CREDITS.
#include "../src/engine/presets.h"
#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

static const char *const bars[][2]={
#include "vertige.inc"
};
enum { BAR=12*TICKS, LAST=106 };
_Static_assert(sizeof bars/sizeof *bars==LAST,"Rondeau and couplet");
typedef struct { int bar, tick, hand, key, length; } Note;
static Note score[4096];
static int count;
static Song song;

// t = F1, 1 = C2, C = C3, c = middle C, i = C5, p = C6.
static int pitch(const char **p) {
    static const char names[]="tuvw1234567CDEFGABcdefgabijklmnopq";
    char sign=strchr("#~=",**p) ? *(*p)++ : 0;
    const char *q=strchr(names,*(*p)++);
    assert(q && *q);
    int n=q-names+3;
    return 24+n/7*12+(int[]){0,2,4,5,7,9,11}[n%7]
        +(sign=='#' ? 1 : sign=='~' || (!sign && n%7==6) ? -1 : 0);
}
static int number(const char **p) {
    int n=0;
    while (isdigit(**p)) n=n*10+*(*p)++-'0';
    assert(n>0 && n<=BAR);
    return n;
}
static void read_score(void) {
    for (int b=1; b<=LAST; b++) for (int h=0; h<2; h++) {
        const char *p=bars[b-1][h];
        int d=TICKS, tick=0;
        while (*p) {
            if (*p==' ') { p++; continue; }
            if (*p=='/') { p++; d=number(&p); continue; }
            if (*p=='&') { assert(tick==BAR); tick=0; p++; continue; }
            int keys[VOICES], n=0;
            if (*p=='.') p++;
            else if (*p=='-') {
                // Both notes in the pickup are tied across the barline.
                assert(b==49 && !h && !tick);
                int tied=0;
                for (int k=count-1; k>=0 && score[k].bar==48; k--) {
                    Note *a=&score[k];
                    if (!a->hand && a->tick+a->length==BAR) {
                        a->length+=d;
                        tied++;
                    }
                }
                assert(tied==2);
                p++;
            } else if (*p=='[') {
                p++;
                while (*p!=']') { assert(n<VOICES); keys[n++]=pitch(&p); }
                assert(n>=2);
                p++;
            } else keys[n++]=pitch(&p);
            int reps=1;
            if (*p=='*') { p++; reps=number(&p); }
            for (int j=0; j<reps; j++,tick+=d) for (int k=0; k<n; k++) {
                assert(count<4096);
                score[count++]=(Note){b,tick,h,keys[k],d};
            }
        }
        if (tick!=BAR) fprintf(stderr,"bar %d hand %d: %d ticks\n",b,h,tick);
        assert(tick==BAR);
    }
}

typedef struct { int first,last,bpm,stop,volume; const char *what,*where; } Span;
static const Span plan[]={
    {1,4,92,HARPSICHORD_DOUBLE,61,"Vertigo starts with a rising scale","T1 climbs over two 8' choirs on T2"},
    {5,23,96,HARPSICHORD_DOUBLE,52,"The run slips into the bass","T2 > PHRASE > offset notes"},
    {24,25,62,HARPSICHORD,76,"A slow sigh before the blows","ARRANGE > C > single 8'"},
    {26,33,132,HARPSICHORD_DOUBLE,42,"Hammered chords over a marching bass","T1 > four keys at once on 8'+8'"},
    {26,33,136,HARPSICHORD_DOUBLE,42,"The hammering starts again","ARRANGE > E > Vif repeat"},
    {34,47,104,HARPSICHORD,56,"Dizzy sequences turn above the bass","T2 rocks back and forth on one 8'"},
    {48,53,84,LUTE,63,"The sound draws close and dry","SOUND > Baroque > Harpsichord Lute"},
    {54,66,108,HARPSICHORD,73,"The circles widen into octave leaps","T1 > listen above the T2 pedal"},
    {67,78,98,HARPSICHORD_DOUBLE,56,"Left hand trembles under rising runs","T2 > 8'+8' > alternating chords"},
    {79,90,124,HARPSICHORD_DOUBLE,47,"Calls in the gaps between blows","T1 calls alone > T2 rejoins"},
    {91,94,104,HARPSICHORD,58,"The scales reach the top octave","T1 > single 8' above the D chord"},
    {95,97,64,LUTE,84,"Three slow steps down","T1 > Lute > short muted strings"},
    {98,106,136,HARPSICHORD_DOUBLE,48,"Chords leap an octave at a time","T2 holds the pulse on low D"},
    {1,4,78,HARPSICHORD,52,"The opening returns softly","ARRANGE > N > one 8' at 78 BPM"},
    {5,23,96,HARPSICHORD_DOUBLE,52,"The bass brings back the whirl","T2 > two 8' choirs again"},
    {26,33,136,HARPSICHORD_OCTAVE,46,"The last blows flash an octave up","SOUND > Register > 8'+4'"}
};
static const char order[]="ABCDEFGHIJKLMNOCDP";
static FILE *ledger;
static int events, phrases, busy[2][VOICES];

static void put(int row, Note a, int at, int key, int length) {
    int tick=(a.bar-plan[row].first)*BAR+a.tick+at, t=a.hand, step=tick/TICKS;
    int id=song.chain[song.order[row][t]][step/STEPS];
    assert(id>=0 && length>0 && length<=255 && tick+length<=BAR*song.arrangement.scene[row].bars);
    int lane=0;
    Step *cell=song.phrase[id][step%STEPS];
    while (lane<VOICES && (cell[lane].note!=EMPTY || busy[t][lane]>tick)) lane++;
    assert(lane<VOICES);
    busy[t][lane]=tick+length;
    cell[lane]=make_step(key,t,90,GATE,length,tick%TICKS);
    fprintf(ledger,"%d %d %d %d %d %d %d %d\n",row,a.bar,tick,t,lane,key,length,at);
    events++;
}

// Editorial agréments. Positive intervals start a cadence from above,
// negative ones dip below the principal (pincé or port de voix).
typedef struct { int bar,hand,tick,key,interval,turns; } Grace;
static const Grace grace[]={
    {5,0,0,70,2,2},{6,1,0,47,1,5},{7,0,0,65,2,2},
    {9,0,0,63,2,1},{10,1,24,42,1,4},{15,0,0,78,1,4},
    {16,0,0,72,2,2},{16,1,0,60,2,2},{39,0,0,63,2,2},
    {49,1,0,65,-2,1},{53,0,0,70,-1,0},{64,1,0,60,2,4},
    {65,1,0,51,2,2},{65,0,36,72,2,2},{70,0,0,65,2,2},
    {74,0,0,67,2,2},{75,0,24,65,2,2},{76,0,24,62,2,2},
    {78,0,48,64,1,1},{95,0,24,74,-2,1},{106,0,24,74,-1,0}
};
static void play(int row, Note a) {
    int at=0;
    for (unsigned i=0; i<sizeof grace/sizeof *grace; i++) {
        Grace g=grace[i];
        if (a.bar!=g.bar || a.hand!=g.hand || a.tick!=g.tick || a.key!=g.key) continue;
        int n=g.turns ? 2*g.turns-(g.interval>0) : 1;
        for (int j=0; j<n; j++) {
            int d=j==0 && n>3 ? 6 : 3;
            bool principal=g.turns && (j%2==(g.interval>0));
            put(row,a,at,a.key+(principal ? 0 : g.interval),d);
            at+=d;
        }
    }
    if (!a.hand && (a.bar==19 || a.bar==21 || a.bar==23 || a.bar==25) && !a.tick) at=4;
    int d=a.length-at;
    assert(d>0);
    put(row,a,at,a.key,d-(d>=12 ? 2 : d==6));
}
static void cue(SongScene *c,int i,int bar,const char *what,const char *where) {
    assert(i<CAPTIONS && bar<=c->bars && strlen(what)<=CAPTION_WIDTH && strlen(where)<=CAPTION_WIDTH);
    c->caption[i].bar=bar;
    strcpy(c->caption[i].line[0],what);
    strcpy(c->caption[i].line[1],where);
}

int main(void) {
    read_score();
    // Each ornament must still identify exactly one note after revisions.
    for (unsigned i=0; i<sizeof grace/sizeof *grace; i++) {
        Grace g=grace[i];
        int found=0;
        for (int j=0; j<count; j++) {
            Note a=score[j];
            found+=a.bar==g.bar && a.hand==g.hand && a.tick==g.tick && a.key==g.key;
        }
        assert(found==1);
    }
    ledger=fopen("build/vertige.events","w");
    assert(ledger);
    Song *s=&song;
    song_init(s);
    s->root=55; s->scale=MINOR;
    s->tuning=tuning_builtin(VALLOTTI,415);
    s->rhythm.meter=THREE_FOUR;
    s->enabled=3;
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    for (unsigned i=0; i<sizeof plan/sizeof *plan; i++) {
        Span a=plan[i];
        int n=a.last-a.first+1;
        assert(n*12<=STEPS*STEPS);
        s->bpm=a.bpm;
        for (int t=0; t<2; t++) {
            s->volume[t]=a.volume;
            s->send[t][1]=17;
            s->source[t].param[PATCH_ID]=t;
            s->instrument[t]=preset_sound(a.stop);
            s->instrument[t].param[PAN]=t ? -10 : 10;
            int chain=i*2+t;
            s->order[i][t]=chain;
            for (int j=0; j<n*12; j+=STEPS) {
                assert(phrases<PHRASES);
                s->chain[chain][j/STEPS]=phrases++;
            }
        }
        assert(scene_add(s,0)==(int)i);
        SongScene *c=&s->arrangement.scene[i];
        c->bars=n; c->row=i; c->sounds=1;
        cue(c,0,1,a.what,a.where);
        if (a.first==5) {
            cue(c,1,8,"High chords flicker against one note","T1 > PHRASE > alternating lanes");
            cue(c,2,15,"The upper voice hesitates","T1 > delayed attacks in PHRASE");
        }
        if (!i) cue(c,1,3,"G minor settles a little lower","SONG > Scale > Vallotti at 415 Hz");
        if (a.first==79) cue(c,1,7,"The blows run on without a break","T1 > four bars of sixteenths");
        memset(busy,0,sizeof busy);
        for (int j=0; j<count; j++)
            if (score[j].bar>=a.first && score[j].bar<=a.last) play(i,score[j]);
    }
    assert(!fclose(ledger));
    s->arrangement.loop=0;
    s->arrangement.length=strlen(order);
    for (int i=0; order[i]; i++) s->arrangement.order[i]=order[i]-'A';
    scene_restore(s,&s->arrangement.scene[0].state,true,0);
    assert(song_save(s,"build/vertige.tfly"));
    int measures;
    uint64_t frames=arrangement_frames(s,&measures,true);
    printf("%d printed notes, %d events in %d phrases, %d bars, %llu frames\n",
           count,events,phrases,measures,(unsigned long long)frames);
}
