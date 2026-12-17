// SPDX-License-Identifier: GPL-3.0-or-later
// Direct readings of the BGA scans identified in CREDITS.
// One string per voice, three groups of four sixteenths. Dot rests,
// dash extends (also across bars), # sharp, ~ flat, = natural.
// Parentheses fit two thirty-seconds into one position.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

typedef const char *Bar[5];
static const Bar english[]={
#include "bwv807.inc"
};
static const Bar wtc[]={
#include "bwv875.inc"
};
enum { SUITE=164, CODA=4, WTC=61, BAR=12*TICKS };
_Static_assert(sizeof english/sizeof *english+52==SUITE,"English Suite");
_Static_assert(sizeof wtc/sizeof *wtc==WTC,"WTC II");

// Last measure, registration, caption and listening cue.
typedef struct { int end, stop; const char *first,*second; } SectionPlan;
static const SectionPlan suite_plan[]={
    {18,HARPSICHORD_DOUBLE,"BWV 807   A minor   Two 8' choirs","SOUND > Baroque > Harpsichord 8'+8'"},
    {35,HARPSICHORD_DOUBLE,"Two quills 3 ms and 4 cents apart","SOUND > All Settings > Register"},
    {51,HARPSICHORD,"One 8' clears room for the bass","SOUND > Baroque > Harpsichord 8'"},
    {67,HARPSICHORD,"Chords answer the running figures","SEQUENCE row 03 > T1 > CHAIN"},
    {83,HARPSICHORD_DOUBLE,"Double 8' adds weight to the pedal","ARRANGE > E   SOUND > Register"},
    {95,HARPSICHORD,"Single 8' for the inner lines","PHRASE > switch lanes to follow them"},
    {109,HARPSICHORD,"The pattern sinks into the bass","Listen for the turn into A minor"},
    {127,HARPSICHORD_OCTAVE,"An octave above lights up the return","SOUND > Baroque > Harpsichord 8'+4'"},
    {144,HARPSICHORD_OCTAVE,"A quieter 4' follows the 8'","SOUND > All Settings > Register"},
    {160,HARPSICHORD_DOUBLE,"Back to two 8' for the low answer","ARRANGE > J   SEQUENCE row 09"},
    {164,HARPSICHORD_DOUBLE,"The last four bars ease back","ARRANGE > K > BPM Ramp"},
    {168,CLAVICHORD_BEBUNG,"CODA   Compare bars 1 to 4 on brass","SOUND > Baroque > Clavichord Bebung"}
};
static const SectionPlan wtc_plan[]={
    {5,HARPSICHORD_DOUBLE,"BWV 875   Prelude in D minor","Two 8' choirs give the opening weight"},
    {17,HARPSICHORD_DOUBLE,"The running line switches hands","SEQUENCE > T1 upper and T2 lower"},
    {26,HARPSICHORD,"One 8' separates the broken chords","SOUND > Baroque > Harpsichord 8'"},
    {33,HARPSICHORD_DOUBLE,"Double 8' for the new bass pattern","SOUND > Baroque > Harpsichord 8'+8'"},
    {41,HARPSICHORD,"One 8' as the voices draw together","PHRASE > T1 and T2 trade the lead"},
    {52,HARPSICHORD_OCTAVE,"4' adds an octave to the sequences","SOUND > Baroque > Harpsichord 8'+4'"},
    {57,HARPSICHORD_DOUBLE,"Two 8' bring out the bass again","SOUND > All Settings > Register"},
    {61,HARPSICHORD_DOUBLE,"D holds firm under the final turns","ARRANGE > H > BPM Ramp"}
};
typedef struct { int bar, voice, tick, pitch, length; } Event;
static Event notes[4500];
static int total;
static int pitch(char name, char sign, bool book) {
    static const char keys[]="01234567CDEFGABcdefgabijklmnopqr";
    const char *p=strchr(keys,name);
    assert(p && name);
    int i=p-keys+6; // 0 = B1, 1 = C2, C = C3, c = C4, i = C5, p = C6
    int accidental=sign=='#' ? 1 : sign=='~' || (!sign && book && i%7==6) ? -1 : 0;
    return 24+12*(i/7)+(int[]){0,2,4,5,7,9,11}[i%7]+accidental;
}

static void read_score(bool book) {
    total=0;
    Event *prev[5]={0};
    int bars=book ? WTC : SUITE+CODA;
    // The written-out reprise shares mm. 2–53. The approach, last
    // two measures and the separately captioned comparison are explicit.
    for (int bar=1; bar<=bars; bar++) {
        int index=bar<=110 ? bar : bar<=162 ? bar-109 : bar<=164 ? bar-52 : bar-164;
        const Bar *row=book ? &wtc[bar-1] : &english[index-1];
        for (int v=0; v<5; v++) {
            const char *p=(*row)[v];
            int tick=0, duration=TICKS;
            if (!p || !*p) { prev[v]=NULL; continue; }
            while (*p) {
                if (*p==' ') { p++; continue; }
                if (*p=='(' || *p==')') { duration=*p++=='(' ? 3 : 6; continue; }
                char sign=strchr("#~=",*p) ? *p++ : 0;
                char name=*p++;
                if (name=='-') { assert(prev[v]); prev[v]->length+=duration; }
                else if (name=='.') prev[v]=NULL;
                else {
                    assert(total<(int)(sizeof notes/sizeof *notes));
                    prev[v]=&notes[total++];
                    *prev[v]=(Event){bar,v,tick,pitch(name,sign,book),duration};
                }
                tick+=duration;
            }
            assert(tick==BAR);
        }
    }
}

static void caption(SongScene *c, int i, int bar, const char *a, const char *b) {
    assert(strlen(a)<=CAPTION_WIDTH && strlen(b)<=CAPTION_WIDTH && bar<=c->bars);
    c->caption[i].bar=bar;
    strcpy(c->caption[i].line[0],a);
    strcpy(c->caption[i].line[1],b);
}

static void compose(Song *s, bool book) {
    read_score(book);
    song_init(s);
    s->root=book ? 62 : 57;
    s->scale=MINOR;
    s->tuning=tuning_builtin(WERCKMEISTER,415);
    s->rhythm.meter=THREE_FOUR;
    s->enabled=book ? 3 : 1;
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    int begin=1, phrase=0, chain=0, n=0;
    const SectionPlan *plan=book ? wtc_plan : suite_plan;
    for (int row=0; begin<=(book ? WTC : SUITE+CODA); row++) {
        SectionPlan part=plan[row];
        bool coda=begin>SUITE, cadence=part.end==(book ? WTC : SUITE);
        s->bpm=book ? (cadence ? 98 : 112) : coda ? 124 : cadence ? 108 : 132;
        int bars=part.end-begin+1;
        for (int t=0; t<=book; t++) {
            s->volume[t]=coda ? 85 : book ? 65 : 56;
            s->send[t][1]=19;
            s->source[t].param[PATCH_ID]=t;
            s->instrument[t]=preset_sound(part.stop);
            if (book) s->instrument[t].param[PAN]=t ? -9 : 9;
            s->feel[t].timing=cadence || part.end==109 || part.end==26 ? 8 : 0;
            assert(chain<CHAINS && bars*12<=STEPS*STEPS);
            s->order[row][t]=chain;
            for (int step=0; step<bars*12; step+=STEPS) {
                assert(phrase<PHRASES);
                s->chain[chain][step/STEPS]=phrase++;
            }
            chain++;
        }
        SongScene *c=&s->arrangement.scene[scene_add(s,0)];
        c->row=row; c->sounds=1; c->bars=bars;
        if (cadence) c->ramp=4;
        caption(c,0,1,part.first,part.second);
        if (row==0) caption(c,1,book ? 3 : 6,"Werckmeister III   A4 at 415 Hz","SONG > Scale > A > X > Werck > L");
        if (row==1) caption(c,1,5,book ? "D minor moves between F and A" : "A minor shares notes with C and G",
            book ? "D to A is narrow. F to C is pure" : "Their sweeter thirds colour the turns");
        if (book && row==1) caption(c,2,9,"Near keys have gentler major thirds","SONG > Scale > A then X > Ref C");
        if (coda) caption(c,1,3,"Touch changes tone and level","KEYS > left stick up for Bebung");
        while (n<total && notes[n].bar<=part.end) {
            Event a=notes[n++];
            int tick=(a.bar-begin)*BAR+a.tick, t=book && a.voice%2;
            int step=tick/TICKS, offset=tick%TICKS;
            int id=s->chain[s->order[row][t]][step/STEPS];
            int lane=book ? a.voice/2 : a.voice;
            if (offset) lane=5;
            int vel=coda ? 60+((a.bar*5+step*9)%30)+(step%4==0 ? 9 : 0) : 90;
            Step *cell=&s->phrase[id][step%STEPS][lane];
            if (tick+a.length>bars*BAR) fprintf(stderr,"tie across scene at bar %d\n",a.bar);
            assert(cell->field[NOTE]==EMPTY && tick+a.length<=bars*BAR);
            *cell=(Step){{a.pitch,t,vel,GATE,a.length,offset}};
        }
        begin=part.end+1;
    }
    assert(n==total);
    s->arrangement.loop=0;
    scene_restore(s,&s->arrangement.scene[0].state,true,0);
}

#ifndef BACH_TEST
int main(void) {
    static Song s;
    for (int i=0; i<2; i++) {
        compose(&s,i);
        const char *temp="build/bach-body.tfly";
        if (!song_save(&s,temp)) return 1;
        FILE *body=fopen(temp,"rb"), *out=fopen(i ? "build/bach-wtc.tfly" : "build/bach.tfly","wb");
        if (!body || !out) return 1;
        fputs("# SPDX-License-Identifier: GPL-3.0-or-later\n",out);
        for (int c; (c=fgetc(body))!=EOF;) fputc(c,out);
        if (ferror(body) || fclose(body) || fclose(out)) return 1;
        remove(temp);
        printf("BWV %d, %d attacks including any coda\n",i ? 875 : 807,total);
    }
}
#endif
