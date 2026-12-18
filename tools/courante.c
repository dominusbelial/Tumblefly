// SPDX-License-Identifier: GPL-3.0-or-later
// BWV 1008/III. D-B Mus.ms. Bach P 269, PDF 12–13. See CREDITS.
// Sounding cello register: 1..7 = C2..Bb2, C..B = C3..Bb3, c..g = C4..G4.
// Accidentals apply to one note. One sixteenth per position, - continues.
// At a stop the first token is the tied voice, the others last a quarter.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

static const char *const line[]={
    NULL,
    "dAFA DFGA BABG", "#C---- DEF GFGE", "FDE=C 767A GFED", "#CE6=7 #CDEF GBAE",
    "FADE FGAB cBdc", "c---- BAG F~ED~E", "D767 D7=E7 F7G7", "35CD EFGA BABG",
    "AFEF AFBF cFdF", "#CEA=B #cdef gfge", "DAfe dcdc =BA=BA", "#GA=BE FEFD ECD=7",
    "CA=Bc =BA#GA DAEA", "FA=Bc =BA#GA FAEA", "#DA=Bc =BA#GA EAE#G", "AE#CE 6#CE#G A--",
    "e#cA#c EFGA BG#cG", "d---- Ade fdAc", "=BFDF 5DFG =BFdF", "EGCD EFGA BdcG",
    "AcBA GF~ED ~EcF~E", "D---- =EFG ABcd", "E765 6F54 15FE", "FABA GFEF GEFD",
    "#CG=7G 6G=7G #CG6G", "FDFA dAde fAFD", "5DGA BgAf GeFd", "#cde#c A#cB#c A#cG#c",
    "Fdef ed#cd GdAd", "Bdef ed#cd BdAd", "#Gdef ed#cd AdA#c", "dAFA DF6D 2--"
};
static const char *const stops[33]={[2]="GA",[6]="6F",[18]="F",[22]="7"};
static const char *const pickup[]={"d","e"};

// Editorial layer only. Open diapasons, MIDI at sounding pitch.
// Bar, sixteenth (zero-based), key, gate in ticks.
static const int bass[][4]={
    {1,0,38,55},{5,0,41,43},{9,0,38,42},{13,0,36,22},{16,4,40,22},
    {18,0,38,44},{20,0,36,22},{24,0,41,26},{26,0,38,50},
    {29,0,38,28},{30,0,34,19},{32,8,38,18}
};

static const Caption cues[][3]={
    {{1,{"One running line in D minor","Bach on 11-String Guitar"}},
     {5,{"A low F rings under the climb","T2 adds open bass strings"}},
     {9,{"The F keeps coming back","Hear the rising voice above it"}}},
    {{1,{"First repeat","T1 plays the cello line up an octave"}},
     {7,{"Listen below the moving notes","The low Bb keeps returning"}},
     {13,{"Three turns around A","Follow the changing lower voice"}}},
    {{1,{"An E picks up the second half","The bass answers on D and C"}},
     {7,{"The line falls to its lowest C","Then springs back up"}},
     {9,{"Two voices from a single string part","G above the moving bass"}}},
    {{1,{"Second repeat","Mute T2 for the cello part alone"}},
     {10,{"The broken chord climbs higher","Open strings ring across the beat"}},
     {15,{"The high turns come to rest","Two low Ds an octave apart"}}}
};

enum { STEPS_PER_PASS=16*12, PASSES=4 };
static Song song;
static FILE *ledger;
static int events;

static int pitch(const char **p) {
    const char *names="1234567CDEFGABcdefg";
    char sign=strchr("#~=",**p) ? *(*p)++ : 0;
    const char *key=strchr(names,*(*p)++);
    assert(key && *key);
    int n=key-names;
    return 48+12*(n/7)+(int[]){0,2,4,5,7,9,11}[n%7]+
           (sign=='#' ? 1 : sign=='~' || (!sign && n%7==6) ? -1 : 0);
}

static void put(int pass, int step, int track, int lane, int key, int level, int gate) {
    assert(step>=0 && step<STEPS_PER_PASS && gate>0 && step*TICKS+gate<=STEPS_PER_PASS*TICKS);
    int chain=song.order[pass][track], phrase=song.chain[chain][step/STEPS];
    Step *cell=&song.phrase[phrase][step%STEPS][lane];
    assert(cell->note==EMPTY && key>=34 && key<=91 && level<=100);
    *cell=make_step(key,track,level,GATE,gate,0);
    if (ledger) {
        fprintf(ledger,"%d %d %d %d %d %d %d\n",pass,step,track,lane,key,level,gate);
        events++;
    }
}

// Keep open A3, D4 and G4 on their own lanes. Let the bass and treble
// answer each other in the broken chords, shorten the passing notes.
static void play(int pass, int bar, int start, bool bow) {
    static const int shape[]={
        0, 83,77,74,79, 83,76,72,80, 83,86,81,75, 76,79,82,77,
        84,78,75,81, 77,74,71,77, 80,83,87,83, 78,82,86,81
    };
    const char *p=line[bar];
    int beat=0;
    while (*p) {
        if (*p==' ') { p++; continue; }
        int key=pitch(&p), len=1;
        while (*p=='-') { p++; len++; }
        int lane=key==57 ? 3 : key==62 ? 4 : key==67 ? 5 : (start+beat)%3;
        int level=shape[bar]+(beat==0 ? 7 : beat%4==0 ? 4 : beat%2 ? -4 : 0);
        if ((pass&1) && bar%16<=8 && bar%16) level-=5;
        if (bar==9 || bar==25) level+=beat%2 ? -6 : 3;
        if (bar>=13 && bar<=15 && beat>0 && beat<8) level-=4;
        int gate=len*TICKS;
        if (len==1 && !bow) gate=lane>=3 ? 13 : beat%4==0 ? 7 : 5;
        if (stops[bar] && !beat) {
            // Keep both extra stops clear of the tied voice.
            lane=0;
            int extra=1;
            for (const char *q=stops[bar]; *q;)
                put(pass,start,0,extra++,pitch(&q)-(bow ? 12 : 0),level-16,23);
            level-=10;
        }
        put(pass,start+beat,0,lane,key-(bow ? 12 : 0),level,gate);
        beat+=len;
    }
    assert(beat==(bar%16 ? 12 : 11));
}

static void compose(bool bow) {
    Song *s=&song;
    song_init(s);
    s->enabled=bow ? 1 : 3;
    s->bpm=108;
    s->scale=MINOR;
    s->seed=1008;
    s->rhythm.meter=THREE_FOUR;
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    s->volume[0]=bow ? 94 : 86;
    s->volume[1]=44;
    for (int t=0; t<2; t++) {
        s->source[t].param[PATCH_ID]=t;
        s->instrument[t]=preset_sound(bow ? CELLO : ALTO_GUITAR);
        s->send[t][1]=17;
    }
    int phrases=0;
    for (int i=0; i<(bow ? 1 : PASSES); i++) {
        for (int t=0; t<(bow ? 1 : 2); t++) {
            int chain=s->order[i][t]=2*i+t;
            for (int j=0; j<STEPS_PER_PASS/STEPS; j++) s->chain[chain][j]=phrases++;
        }
        SongScene *c=&s->arrangement.scene[scene_add(s,0)];
        c->row=i;
        c->sounds=1;
        c->bars=16;
        if (!bow) memcpy(c->caption,cues[i],sizeof cues[i]);
        int from=i/2*16+1;
        const char *p=pickup[i/2];
        put(i,0,0,0,pitch(&p)-(bow ? 12 : 0),76,5);
        for (int b=from; b<from+16; b++) play(i,b,1+12*(b-from),bow);
        if (!bow) for (unsigned j=0; j<sizeof bass/sizeof *bass; j++) {
            const int *a=bass[j];
            if (a[0]>=from && a[0]<from+16)
                put(i,1+12*(a[0]-from)+a[1],1,j%2,a[2],a[0]==32 ? 80 : 68,a[3]);
        }
    }
    s->arrangement.loop=0;
}

int main(void) {
    ledger=fopen("build/courante.events","w");
    assert(ledger);
    compose(false);
    assert(!fclose(ledger));
    ledger=NULL;
    printf("BWV 1008/III: %d attacks\n",events);
    assert(song_save(&song,"build/courante.tfly"));
    song.arrangement.length=song.arrangement.count=1;
    song.enabled=song.arrangement.scene[0].state.enabled=1;
    assert(song_save(&song,"build/courante-guitar.tfly"));
    compose(true);
    assert(song_save(&song,"build/courante-cello.tfly"));
}
