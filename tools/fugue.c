// SPDX-License-Identifier: GPL-3.0-or-later
// BWV 914 IV, BGA XXXVI. See CREDITS. One cell per sixteenth,
// . rests, - continues, (xy) pairs divide a cell in two.
// F sharp by default, # and = apply only to the following note.
// Three lines in voice order, then extra chord notes (see tracks).
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

static const char *const score[][9]={
#include "bwv914.inc"
};
static const int tracks[]={0,1,2,0,1,2,2,2,0};
static const int lanes[]={0,0,0,1,1,1,2,3,2};
enum { MEASURES=72, BAR=16*TICKS };
_Static_assert(sizeof score/sizeof *score==MEASURES,"Fugue length");

typedef struct { int tick, track, lane, key, gate; } Note;
static Note ledger[2500];
static int count;

static void read_score(void) {
    static const char names[]="1234567CDEFGABcdefgabijklmnop"; // C2 to C6
    Note *last[9]={0};
    for (int b=0; b<MEASURES; b++) for (int v=0; v<9; v++) {
        const char *p=score[b][v];
        if (!p) { last[v]=NULL; continue; }
        int tick=0, pair=0;
        while (*p) {
            if (*p==' ') { p++; continue; }
            if (*p=='(') { assert(!pair); pair=2; p++; }
            int d=pair ? TICKS/2 : TICKS;
            char sign=strchr("#=",*p) ? *p++ : 0;
            char c=*p++;
            if (c=='-') { assert(last[v]); last[v]->gate+=d; }
            else if (c=='.') last[v]=NULL;
            else {
                const char *pos=strchr(names,c);
                assert(pos && c && count<(int)(sizeof ledger/sizeof *ledger));
                int i=pos-names;
                int key=36+12*(i/7)+(int[]){0,2,4,5,7,9,11}[i%7]
                       +(sign=='#' || (!sign && i%7==3));
                int lane=tick%TICKS ? 5 : lanes[v];
                last[v]=ledger+count++;
                *last[v]=(Note){b*BAR+tick,tracks[v],lane,key,d};
            }
            if (pair && !--pair) { assert(*p==')'); p++; }
            tick+=d;
        }
        assert(!pair && tick==BAR);
    }
}

#ifndef FUGUE_TEST
static const struct { int last, stop; } sections[]={
    {14,HARPSICHORD}, {25,HARPSICHORD_DOUBLE}, {30,HARPSICHORD},
    {40,HARPSICHORD_DOUBLE}, {48,HARPSICHORD_DOUBLE}, {54,HARPSICHORD},
    {62,HARPSICHORD_OCTAVE}, {72,HARPSICHORD_OCTAVE}
};
#define TOP "T1 upper > PLAY A to mute T2 and T3"
#define MID "T2 middle > PLAY A to mute T1 and T3"
#define LOW "T3 bass > PLAY A to mute T1 and T2"
static const struct { int bar; const char *what,*where; } cues[]={
    {1,"Middle sets the subject in E minor",MID},
    {5,"Upper answers in B minor",TOP},
    {8,"Episode - the middle borrows the head","T2 > PLAY A on T1 to hear the echo"},
    {10,"Bass enters in E minor",LOW},
    {15,"Bass hints at B minor on beat four",LOW},
    {16,"Middle echoes the B minor opening",MID},
    {17,"Bass reshapes the B minor subject",LOW},
    {21,"Episode - pairs of notes step down","T1 and T3 > PLAY A to mute either"},
    {26,"Middle in E minor after two beats",MID},
    {30,"Episode - the two lines draw closer","T1 and T2 > PLAY A to mute either"},
    {31,"Bass answers in B minor",LOW},
    {35,"Episode - the bass walks down","T3 > PLAY A on T1 and T2 to isolate"},
    {38,"Short patterns climb by a step","T1 and T3 > PLAY A to mute either"},
    {41,"Upper in B minor after two beats",TOP},
    {45,"Episode - two overlapping echoes","T2 then T1 > PLAY A to mute either"},
    {47,"Held notes climb under the runs","T2 middle > PLAY A to mute T1 and T3"},
    {49,"Episode - bass borrows the opening",LOW},
    {51,"Wide leaps give way to a descent","T1 and T3 > PLAY A to mute either"},
    {55,"Middle returns in E minor",MID},
    {59,"Episode - the two lines climb","T1 and T2 > PLAY A to mute either"},
    {63,"Final entry - bass in E minor",LOW},
    {67,"The same notes circle over the bass","T1 and T2 > PLAY A to mute either"},
    {70,"One last run into E major","T1 crosses down > PLAY A to mute T3"}
};

int main(void) {
    static Song s;
    read_score();
    song_init(&s);
    s.enabled=7;
    s.bpm=120;
    s.root=64;
    s.scale=MINOR;
    s.tuning=tuning_builtin(WERCKMEISTER,415);
    s.fx[LIMITER]=1;
    s.output[BIT_DEPTH]=1;
    int start=0, n=0;
    unsigned cue=0;
    for (unsigned r=0; r<sizeof sections/sizeof *sections; r++) {
        int end=sections[r].last;
        assert(end>start && end-start<=STEPS && 3*end<=PHRASES);
        for (int t=0; t<3; t++) {
            s.volume[t]=60;
            s.send[t][1]=17;
            s.source[t].param[PATCH_ID]=t;
            s.instrument[t]=preset_sound(sections[r].stop);
            s.instrument[t].param[PAN]=(1-t)*14;
            int chain=r*3+t;
            s.order[r][t]=chain;
            for (int b=start; b<end; b++) s.chain[chain][b-start]=3*b+t;
        }
        int id=scene_add(&s,0);
        assert(id==(int)r);
        SongScene *c=&s.arrangement.scene[r];
        c->row=r; c->sounds=1; c->bars=end-start;
        for (int j=0; cue<sizeof cues/sizeof *cues && cues[cue].bar<=end; j++,cue++) {
            assert(j<CAPTIONS && cues[cue].bar>start);
            assert(strlen(cues[cue].what)<=CAPTION_WIDTH && strlen(cues[cue].where)<=CAPTION_WIDTH);
            c->caption[j].bar=cues[cue].bar-start;
            strcpy(c->caption[j].line[0],cues[cue].what);
            strcpy(c->caption[j].line[1],cues[cue].where);
        }
        while (n<count && ledger[n].tick<end*BAR) {
            Note a=ledger[n++];
            int t=a.track, p=3*(a.tick/BAR)+t;
            Step *step=&s.phrase[p][a.tick%BAR/TICKS][a.lane];
            assert(step->note==EMPTY && a.tick+a.gate<=end*BAR);
            *step=make_step(a.key,t,90,GATE,a.gate,a.tick%TICKS);
        }
        start=end;
    }
    assert(start==MEASURES && n==count && cue==sizeof cues/sizeof *cues);
    s.arrangement.loop=0;
    scene_restore(&s,&s.arrangement.scene[0].state,true,0);
    printf("BWV 914 IV: %d attacks, %u captions\n",count,cue);
    return !song_save(&s,"build/bach-fugue.tfly");
}
#endif
