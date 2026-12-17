// SPDX-License-Identifier: GPL-3.0-or-later
// BWV 1047 I, BGA XIX p.33. Each key is a sounding sixteenth,
// -1 extends it, 0 rests. The first column is the pickup eighth.
// The tutti cut leaves out the lead into the solo after beat 3 of m.8.
#ifndef BRIGHT_CALLS_H
#define BRIGHT_CALLS_H
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

typedef struct { int pickup, bar[8][16]; } CallsPart;
static const CallsPart tromba={65,{ // written C4 sounds F4
    {69,-1,72,-1,69,-1,65,-1,69,-1,72,-1,77,-1,72,-1},
    {69,-1,72,-1,69,-1,65,-1,69,-1,72,-1,77,79,81,82},
    {84,-1,84,-1,84,-1,84,-1,84,-1,-1,-1,-1,-1,-1,-1},
    {-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,-1,0,0,77,-1},
    {77,-1,72,-1,72,-1,69,-1,69,-1,65,-1,65,-1,77,-1},
    {77,-1,72,-1,72,-1,69,-1,69,-1,65,-1,65,-1,72,72},
    {72,-1,-1,-1,0,0,72,72,72,-1,-1,-1,0,0,72,72},
    {72,-1,77,72,69,65,72,-1,69,-1,-1,-1}
}};
// Flauto, oboe, solo violin and first ripieno violin in unison.
static const CallsPart upper={77,{
    {72,-1,69,70,72,-1,69,70,72,-1,77,-1,72,-1,77,-1},
    {72,-1,69,70,72,-1,69,70,72,-1,77,-1,72,-1,77,-1},
    {79,77,79,81,82,81,82,81,79,77,76,74,72,77,76,77},
    {79,77,79,81,82,81,82,81,79,77,76,74,72,70,69,67},
    {65,-1,69,67,65,-1,72,70,69,-1,77,-1,72,70,69,67},
    {65,-1,69,67,65,-1,72,70,69,-1,77,-1,72,74,76,77},
    {79,81,82,79,81,77,72,77,79,81,82,79,81,77,84,-1},
    {82,81,79,77,72,-1,76,-1,77,-1,-1,-1}
}};
static const CallsPart second={72,{
    {69,-1,65,67,69,-1,65,67,69,-1,72,-1,65,-1,72,-1},
    {69,-1,65,67,69,-1,65,67,69,-1,72,-1,65,-1,72,-1},
    {72,74,76,77,79,-1,77,-1,72,-1,-1,-1,0,0,72,-1},
    {72,74,76,77,79,-1,77,-1,72,-1,-1,-1,0,0,65,64},
    {65,-1,65,64,65,-1,65,64,65,-1,65,64,65,-1,65,64},
    {65,-1,65,64,65,-1,65,64,65,-1,65,64,65,-1,72,-1},
    {76,-1,79,-1,-1,-1,77,-1,76,-1,79,-1,77,-1,79,-1},
    {72,-1,70,-1,69,-1,67,-1,69,-1,-1,-1}
}};
static const CallsPart alto={69,{
    {65,-1,60,-1,65,-1,60,-1,65,-1,69,-1,72,-1,60,-1},
    {65,-1,60,-1,65,-1,60,-1,65,-1,69,-1,72,-1,69,-1},
    {67,-1,70,-1,64,-1,72,-1,67,-1,-1,-1,0,0,69,-1},
    {67,-1,70,-1,64,-1,72,-1,67,-1,-1,-1,0,0,60,58},
    {60,-1,60,58,57,-1,57,55,53,-1,57,55,53,-1,60,58},
    {60,-1,60,58,57,-1,57,55,53,-1,57,55,53,-1,69,-1},
    {67,-1,60,-1,-1,-1,69,-1,67,-1,60,-1,-1,-1,58,-1},
    {65,-1,62,-1,60,-1,60,-1,60,-1,-1,-1}
}};
static const CallsPart continuo={41,{
    {53,55,57,55,53,55,57,55,53,52,53,55,57,58,57,55},
    {53,55,57,55,53,55,57,55,53,52,53,55,57,-1,53,-1},
    {52,-1,55,-1,48,-1,53,-1,52,-1,55,-1,48,-1,57,-1},
    {52,-1,55,-1,48,-1,53,-1,52,-1,55,-1,48,-1,46,-1},
    {45,-1,41,-1,45,-1,48,-1,53,-1,48,-1,45,-1,48,-1},
    {45,-1,41,-1,45,-1,48,-1,53,-1,48,-1,45,-1,41,-1},
    {48,-1,40,-1,41,-1,45,-1,48,-1,40,-1,41,-1,52,-1},
    {53,-1,46,-1,48,-1,36,-1,41,-1,-1,-1}
}};

typedef struct { int tick, track, lane, key, slot, gate; } CallsEvent;
static CallsEvent calls[1200];
static int call_count;

static void calls_note(Song *s, int pos, int offset, int t, int lane, int key, int slot, int gate) {
    Step *cell=&s->phrase[s->chain[t][pos/16]][pos%16][lane];
    assert(cell->note==EMPTY && call_count<1200 && gate>0 && gate<256);
    calls[call_count++]=(CallsEvent){pos*TICKS+offset,t,lane,key,slot,gate};
    *cell=make_step(key,slot,pos%4 ? 77 : 87,GATE,gate,offset);
}

static void bright_calls(Song *s) {
    song_init(s);
    s->bpm=104;
    s->seed=5601;
    s->enabled=TRACK_MASK;
    s->tuning=tuning_builtin(VALLOTTI,415);
    s->root=65;
    s->scale=MAJOR;
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    call_count=0;
    const int ids[]={NATURAL_TRUMPET,ALTO_RECORDER,OBOE,SOLO_VIOLIN,VIOLIN_SECTION,
                     VIOLA,CELLO,HARPSICHORD,VIOLONE};
    const CallsPart *parts[]={&tromba,&upper,&upper,&upper,&upper,&alto,&continuo,&continuo,&second,&continuo};
    for (int t=0; t<TRACKS; t++) {
        s->volume[t]=(int[]){30,30,26,21,22,26,28,33}[t];
        s->send[t][1]=16;
        s->source[t].param[PATCH_ID]=t;
        s->order[0][t]=t;
        for (int bar=0; bar<=8; bar++) s->chain[t][bar]=9*t+bar;
    }
    for (int i=0; i<9; i++) {
        s->instrument[i]=preset_sound(ids[i]);
        s->instrument[i].param[PAN]=(int[]){0,-46,42,-21,25,-32,14,32,-12}[i];
        if (i<=4) {
            s->instrument[9+i]=s->instrument[i];
            s->instrument[9+i].orch.value[STROKE]=i>=3 ? LEGATO : SLURRED;
        }
    }
    for (int i=0; i<10; i++) {
        int t=i==9 ? 6 : i==8 ? 4 : i, lane=i>=8 ? 2 : 0;
        int slot=i==9 ? 8 : t, shift=i==9 ? -12 : 0;
        const CallsPart *a=parts[i];
        calls_note(s,14,0,t,lane,a->pickup+shift,slot,10);
        for (int j=0; j<128; j++) {
            int key=a->bar[j/16][j%16];
            if (!key) continue;
            assert(key>0);
            int start=j;
            while (j<127 && a->bar[(j+1)/16][(j+1)%16]==-1) j++;
            int length=j-start+1, pos=16+start;
            bool trill=(!i && pos==56) || (i>=1 && i<=4 && pos==134);
            if (trill) {
                // Upper neighbour first. One overlap tick for each handoff.
                for (int n=0; n<2*length; n++)
                    calls_note(s,pos+n/2,3*(n%2),t,n%2,key+(n%2 ? 0 : 2-(i!=0)),
                               n ? 9+t : slot,n==2*length-1 ? 3 : 4);
            } else {
                bool pair=i>=1 && i<=4 && pos>=128 && pos<132;
                int gate=pair && !(pos%2) ? 7 : length*TICKS-(length==1 ? 1 : 2);
                if (i>=1 && i<=4 && pos==126) gate=6;
                calls_note(s,pos,0,t,lane,key+shift,pair && pos%2 ? 9+t : slot,gate);
            }
        }
    }
    assert(scene_add(s,0)==0);
    SongScene *scene=s->arrangement.scene;
    scene->bars=9;
    scene->sounds=1;
    scene->transition=SCENE_CUT;
    scene->caption[0].bar=1;
    strcpy(scene->caption[0].line[0],"Three winds above the strings");
    strcpy(scene->caption[0].line[1],"T1 call   T2 and T3 answer");
    s->arrangement.loop=0;
}

// Same eight chains, with an editorial continuo substitution in the bank.
static inline void calls_pair(Song *s) {
    bright_calls(s);
    memcpy(s->order[1],s->order[0],sizeof s->order[0]);
    assert(scene_add(s,0)==1);
    SongScene *b=s->arrangement.scene+1;
    b->bars=9;
    b->row=1;
    b->sounds=1;
    b->transition=SCENE_CUT;
    b->state.instrument[7]=preset_sound(THEORBO);
    b->state.instrument[7].param[PAN]=32;
    b->caption[0]=(Caption){1,{"Same bass on plucked strings","Listen for the longer low notes"}};
    b->caption[1]=(Caption){3,{"T8 Theorbo replaces the keyboard","Editorial substitution"}};
}
#endif
