// SPDX-License-Identifier: GPL-3.0-or-later
// BWV 988, Variatio 1 a 1 Clav. Schmid p. 2 (see CREDITS).
// One sixteenth per position, right then left. F sharp by key signature.
// As in bach.c, 1=C2, C=C3, c=C4, i=C5, p=C6. Repeat accidentals
// explicitly. A dot rests, a dash continues through a tie or barline.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

static const char *const score[][2]={
    {"gfg- -def gab#i", "5-BA B-G- 5-G-"}, // 1
    {"j#ij- -ab#i jklj",  "4-FE F-D- 4-D-"},
    {"mlm- -lkj #ikag",   "3-ED E-G- 6-#c-"},
    {"fed#c dfAG FAD-",   "D-FE F-D- 2-.C"},
    {"..ji j-g- B-j-",    "767- -DEF GABG"}, // 5
    {"..kj k-a- c-k-",    "C7C- -EFG ABcA"},
    {"..lk l-j- n-i-",    "D#CD- -ABc defd"},
    {"--b- .gbj mjmn",    "gfgd BdGB DG7D"},
    {"omjb gbjm omlk",    "5-G- B-G- 5-G-"}, // 9
    {"nk#ia fa#ik nlkj",  "4-F- A-F- 4-F-"},
    {"mjbg egbj mlkj",    "3-E- G-E- 3-G-"},
    {"#ige#c A#ceg #ikj#i","6-E- G-E- 6-G-"},
    {"j-F- F-a- j-l-",    "FAdf afdA FADF"}, // 13
    {"b-G- G-b- k-m-",    "GBdg bgdB GBEG"},
    {"#ikag fajl mkj#i", "A-#c- dAFD A-6-"},
    {"lj#ib agfe d---",   "2DEF GAB#c d---"},
    {"lmn- -onm lkji",    "2-FE F-D- 2-F-"}, // 17
    {"bij- -kji bagf",    "5-BA B-G- 5-B-"},
    {"e#gab aeab ia#jk",  "C-cB c-F- A-c-"},
    {"lk#j#i b--- ----",  "A-F- #D7#DF B#dfa"},
    {"-#jk- -#de- -#DE-", "g--f g--F G--7"}, // 21
    {".#mn- -#ga- -#GA-", "C--b i--B c--E"},
    {"-Bcf B#deg fe#da",  "#D-A- G-#6- 7-F-"},
    {"gfe#d egBA GBE-",   "E-GF G-E- 3-.D"},
    {"..k- i-k- n-a-",    "CEAc ecAE CEDC"}, // 25
    {"..j- b-j- m-g-",    "7DGB dBGD 7DC7"},
    {"iaec Acea iaik",    "6-C- E-G- F-E-"},
    {"liaf dfai liln",    "D-F- A-c- B-A-"},
    {"omjb gbjm o=loq",   "G-B- d-=f- e-d-"}, // 29
    {"kqpk jpoj iklm",    "c-e- f-#g- a-=g-"},
    {"niba bjbg iagf",   "f-d- g-G- d-D-"},
    {"bgfe dcBA G---",    "G567 CDEF G---"}
};
_Static_assert(sizeof score/sizeof *score==32,"two halves of sixteen bars");
enum { BAR=12*TICKS, SPAN=16*BAR };
static Song song;
static FILE *ledger;
static int attacks[2];

static int pitch(char c, char sign) {
    static const char names[]="01234567CDEFGABcdefgabijklmnopqr";
    const char *p=strchr(names,c);
    assert(c && p);
    int n=p-names+6;
    return 24+12*(n/7)+(int[]){0,2,4,5,7,9,11}[n%7]+
           (sign=='#' || (!sign && n%7==3));
}

static void put(int scene, int hand, int tick, int key, int gate) {
    int chain=song.order[scene][hand], step=tick/TICKS;
    int phrase=song.chain[chain][step/STEPS], lane=tick%TICKS!=0;
    assert(phrase>=0 && gate>0 && tick+gate<=SPAN);
    Step *cell=&song.phrase[phrase][step%STEPS][lane];
    assert(cell->note==EMPTY);
    *cell=make_step(key,hand,90,GATE,gate,tick%TICKS);
    fprintf(ledger,"%d %d %d %d %d %d\n",scene,tick,hand,lane,key,gate);
    attacks[hand]++;
}

static void play(int scene, int hand, int tick, int key, int length) {
    // Editorial upper-neighbour shake on the tied B4, m.20 beat 2,
    // second time only. Keep the tie into m.21 on the last B.
    if (scene==3 && !hand && tick==3*BAR+24) {
        assert(key==71 && length==54);
        for (int j=0; j<3; j++) put(scene,hand,tick+3*j,key+!(j%2),3);
        tick+=9;
        length-=9;
    }
    // Lift the eighths, let the running line and last beat ring.
    int lift=tick+length==SPAN ? 0 : length==12 ? 2 : length>12 ? 1 : 0;
    put(scene,hand,tick,key,length-lift);
}

static void part(int scene, int hand) {
    int tick=0, start=0, key=0;
    for (int bar=0; bar<16; bar++) {
        const char *p=score[scene/2*16+bar][hand];
        while (*p) {
            if (*p==' ') { p++; continue; }
            if (*p=='-') { assert(key); p++; }
            else {
                if (key) play(scene,hand,start,key,tick-start);
                start=tick;
                char sign=strchr("#=",*p) ? *p++ : 0;
                key=*p=='.' ? 0 : pitch(*p,sign);
                p++;
            }
            tick+=TICKS;
        }
        assert(tick==(bar+1)*BAR);
    }
    if (key) play(scene,hand,start,key,tick-start);
}

static void cue(SongScene *c, int index, int bar, const char *a, const char *b) {
    assert(index<CAPTIONS && bar<=c->bars && strlen(a)<=CAPTION_WIDTH && strlen(b)<=CAPTION_WIDTH);
    c->caption[index].bar=bar;
    strcpy(c->caption[index].line[0],a);
    strcpy(c->caption[index].line[1],b);
}

int main(void) {
    Song *s=&song;
    song_init(s);
    s->root=67;
    s->scale=MAJOR;
    s->rhythm.meter=THREE_FOUR;
    s->bpm=120;
    s->tuning=tuning_builtin(WERCKMEISTER,415);
    s->enabled=3;
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    for (int t=0; t<2; t++) {
        s->instrument[t]=preset_sound(HARPSICHORD);
        s->instrument[t].param[PAN]=t ? -9 : 9;
        s->source[t].param[PATCH_ID]=t;
        s->volume[t]=62;
        s->send[t][1]=16;
    }
    ledger=fopen("build/goldberg.events","w");
    assert(ledger);
    int phrase=0;
    for (int i=0; i<4; i++) {
        assert(scene_add(s,0)==i);
        SongScene *c=&s->arrangement.scene[i];
        c->bars=16;
        c->row=i;
        c->sounds=1;
        c->transition=SCENE_CUT;
        for (int t=0; t<2; t++) {
            int chain=i*2+t;
            s->order[i][t]=chain;
            for (int j=0; j<SPAN/(TICKS*STEPS); j++) s->chain[chain][j]=phrase++;
            part(i,t);
        }
    }
    s->arrangement.loop=0;
    SongScene *c=s->arrangement.scene;
    cue(c,0,1,"Goldberg 1   One manual, one 8' stop","T1 right hand starts the run");
    cue(c,1,5,"Now the left hand takes the run","T2 climbs while T1 leaps down");
    cue(c,2,9,"The right hand takes it back","Follow the arch in each bar");
    cue(c,3,13,"The hands cross again","T1 dives below T2 and back up");
    cue(c+1,0,1,"First half repeated   Bars 1 to 16","Hear the same notes a second time");
    cue(c+1,1,5,"Two low answers in the right hand","Listen for the leaps against T2");
    cue(c+1,2,13,"Heading for D major","Werckmeister III   A4 at 415 Hz");
    cue(c+2,0,1,"Second half   Bars 17 to 32","The right hand starts high");
    cue(c+2,1,5,"The voices trade places","Follow the falling octaves");
    cue(c+2,2,9,"Left hand runs up and down","Two bars later T1 takes over");
    cue(c+2,3,13,"Both hands climb","Listen for the turn back to G");
    cue(c+3,0,1,"Second half repeated","Listen for a new shake on the held B");
    cue(c+3,1,4,"A short added shake in the right hand","Compare scene C, bar 4");
    cue(c+3,2,9,"T2 passes the run to T1 again","The same quill sound in both hands");
    cue(c+3,3,15,"The hands meet on G","End of Variation 1");
    assert(!fclose(ledger));
    assert(song_save(s,"build/goldberg-1.tfly"));
    printf("Goldberg 1: %d phrases, RH %d LH %d\n",phrase,attacks[0],attacks[1]);
}
