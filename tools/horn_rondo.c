// SPDX-License-Identifier: GPL-3.0-or-later
// Engrave K.495 III from the written parts, including both stems on shared staves.
#include "../src/engine/presets.h"
#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

enum { SOLO, OBOE_I, OBOE_II, HORN_I, HORN_II, FIRST, SECOND, ALTO, BASSO,
       PARTS, MEASURES=206, BAR=72, BPM=168 };
static const char parts[]="SOPHJ12VB";
static const int track[]={0,1,1,2,2,3,4,5,6};
static char score[PARTS][MEASURES][64];
static Song song;

static void read_score(void) {
    FILE *f=fopen("tools/k495.txt","r");
    assert(f);
    char line[512];
    while (fgets(line,sizeof line,f)) {
        if (*line=='#' || *line=='\n') continue;
        int page,b,n;
        char part;
        assert(sscanf(line,"%d%d %c%n",&page,&b,&part,&n)==3);
        const char *at=strchr(parts,part);
        assert(at && page>=13 && page<=20);
        char (*bars)[64]=score[at-parts];
        const int edge[]={0,18,50,77,103,128,154,180,MEASURES};
        assert(b>=edge[page-13]);
        for (char *p=strtok(line+n," \n"); p; p=strtok(NULL," \n")) {
            int from=-1,count=1;
            if (*p=='@') assert(sscanf(p,"@%d/%d",&from,&count)==2 && from>=0);
            if (*p=='=') from=b-1;
            if (*p=='R') {
                if (p[1]) count=atoi(p+1);
                p=".6";
            }
            assert(count>0 && b+count<=edge[page-12]);
            for (; count; count--,b++) {
                if (from>=b || *bars[b]) fprintf(stderr,"%s %d %d %s\n",line,b,from,p);
                assert(from<b && !*bars[b]);
                const char *s=from<0 ? p : bars[from++];
                assert(*s && strlen(s)<sizeof bars[b]);
                strcpy(bars[b],s);
            }
        }
    }
    assert(!ferror(f));
    fclose(f);
}

typedef struct { int part,bar,tick,key,duration,lane; } Note;
static Note notes[6000];
static int count;

static int pitch(int part, const char **p) {
    bool horn=part==SOLO || part==HORN_I || part==HORN_II;
    int sign=strchr("!^_",**p) ? *(*p)++ : 0;
    int c=*(*p)++;
    assert(toupper(c)>='A' && toupper(c)<='G');
    int k=(part>=ALTO ? 48 : 60)+(islower(c) ? 12 : 0)
         +(int[]){9,11,0,2,4,5,7}[toupper(c)-'A'];
    if (**p==',' || **p=='\'') k+=*(*p)++==',' ? -12 : 12;
    if (sign=='^') k++;
    if (sign=='_' || (!sign && !horn && strchr("ABEabe",c))) k--;
    return k-(horn ? 9 : 0);
}

static void measure(int part, int bar) {
    const char *p=score[part][bar];
    int tick=0;
    while (*p) {
        int n=0,keys[3];
        bool tie=*p=='~';
        if (tie || *p=='.') p++;
        else if (*p=='[') {
            p++;
            do {
                assert(n<3);
                keys[n++]=pitch(part,&p);
            } while (*p!=']');
            p++;
        } else keys[n++]=pitch(part,&p);
        int d=12;
        if (isdigit(*p)) d*=*p++-'0';
        else if (*p==':' || *p=='/' || *p=='+') {
            d=*p==':' ? 6 : *p=='/' ? 3 : 18;
            p++;
        }
        if (tie) {
            assert(count);
            Note *prev=&notes[count-1];
            assert(prev->part==part && prev->tick+prev->duration==(bar-prev->bar)*BAR+tick);
            prev->duration+=d;
        }
        for (int k=0; k<n; k++) {
            assert(count<6000);
            notes[count++]=(Note){part,bar,tick,keys[k],d,k};
        }
        tick+=d;
    }
    if (tick!=BAR) fprintf(stderr,"%c %d %s = %d ticks\n",parts[part],bar,score[part][bar],tick);
    assert(tick==BAR);
}

typedef struct { int first; const char *cue,*where; } RondoSection;
static const RondoSection plan[]={
    {0,"The hunting call skips into six","T1 solo Natural Horn in the centre"},
    {16,"The horn climbs out of the chorus","T1 over short bows on T4 to T6"},
    {38,"A falling call meets a rising one","T1 climbs after T2 and T3 answer"},
    {55,"The bass holds on as the bows rise","T7 holds Bb under T4 and T5"},
    {68,"The hunting call comes back","T1 leads, then T4 takes the tune"},
    {83,"A turn towards the minor","T1 against divided violas on T6"},
    {102,"The strings call across the rests","T4 high violins, T1 long replies"},
    {113,"Six pulses start the refrain again","T1 with the bass steps on T7"},
    {128,"The call darkens in Eb minor","T1 above the flattened notes on T6"},
    {145,"The horn dives to its low register","T1 repeats low Eb over T7"},
    {161,"Three short calls lead to a pause","T1 and strings, then T2 and T3"},
    {170,"One last hunting call","T1 hands the refrain to the oboes"},
    {183,"The orchestra rocks back and forth","T4 and T5 repeat under held horns"},
    {189,"The coda echoes the opening","T1 over soft strings on T4 to T7"}
};
enum { SECTIONS=sizeof plan/sizeof *plan, COVERED=7, DOUBLE=8, LINK=9 };
static int phrases;
static void caption(SongScene *c, int i, int b, const char *a, const char *z) {
    assert(i<CAPTIONS && b<=c->bars && strlen(a)<=CAPTION_WIDTH && strlen(z)<=CAPTION_WIDTH);
    c->caption[i].bar=b;
    strcpy(c->caption[i].line[0],a);
    strcpy(c->caption[i].line[1],z);
}

static void layout(void) {
    Song *s=&song;
    song_init(s);
    s->enabled=127;
    s->seed=495;
    s->bpm=BPM;
    s->root=63;
    s->scale=MAJOR;
    s->rhythm.meter=SIX_EIGHT;
    s->tuning=tuning_builtin(YOUNG,430);
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    const int ids[]={NATURAL_HORN,OBOE,NATURAL_HORN,VIOLIN_SECTION,VIOLIN_SECTION,
                     VIOLA,CELLO,NATURAL_HORN,VIOLONE,NATURAL_HORN};
    for (int i=0; i<=LINK; i++) {
        Instrument *a=&s->instrument[i];
        *a=preset_sound(ids[i]);
        a->param[PAN]=(int[]){0,-14,18,-36,30,-9,12,0,12,0}[i];
        if (a->orch.model==ORCH_BOW) a->orch.value[ROSIN]-=10;
    }
    s->instrument[COVERED].orch.value[WIND_COLOR]=6;
    s->instrument[COVERED].orch.value[WIND_EDGE]=100;
    s->instrument[LINK].orch.value[WIND_LINK]=SLURRED;
    for (int t=0; t<7; t++) {
        s->send[t][1]=15;
        s->source[t].param[PATCH_ID]=t;
        s->volume[t]=(int[]){100,31,33,58,53,44,41}[t];
    }
    int row=0;
    for (int i=0; i<SECTIONS; i++) {
        assert(scene_add(s,0)==i);
        SongScene *c=&s->arrangement.scene[i];
        c->row=row;
        c->bars=(i+1<SECTIONS ? plan[i+1].first : MEASURES)-plan[i].first;
        c->sounds=1;
        c->transition=SCENE_CUT;
        caption(c,0,1,plan[i].cue,plan[i].where);
        if (!i) caption(c,1,10,"The full orchestra answers","T2 oboes and T3 horns in pairs");
        if (i==1) caption(c,1,21,"Pairs of winds cut in","T2 tongued oboes over T3 horns");
        if (i==8) caption(c,1,16,"Two bright bars break the spell","T2 doubles the run on T7");
        if (i==13) caption(c,1,10,"The horn tumbles down in octaves","T1 over T3 sustained horns");
        for (int links=(c->bars*BAR+95)/96; links>0; links-=16,row++)
            for (int t=0; t<7; t++) {
                int chain=row*7+t;
                assert(chain<CHAINS);
                s->order[row][t]=chain;
                for (int j=0; j<links && j<16; j++) {
                    assert(phrases<PHRASES);
                    s->chain[chain][j]=phrases++;
                }
            }
    }
    s->arrangement.loop=0;
}

static FILE *ledger;
static int events;
static void put(int scene, int tick, int t, int lane, int key, int slot, int level, int gate, int part) {
    SongScene *c=&song.arrangement.scene[scene];
    int step=tick/TICKS, row=c->row+step/256;
    if (tick+gate>c->bars*BAR) fprintf(stderr,"%c %d %d %d\n",parts[part],scene,tick,gate);
    assert(tick>=0 && gate>0 && tick+gate<=c->bars*BAR && lane<VOICES);
    int chain=song.order[row][t];
    assert(chain>=0);
    int p=song.chain[chain][step/16%16];
    assert(p>=0);
    Step *cell=&song.phrase[p][step%16][lane];
    assert(cell->note==EMPTY && key>=0 && key<128 && level<=100);
    *cell=make_step(key,slot,level,GATE,gate,tick%TICKS);
    fprintf(ledger,"%d %d %d %d %d %d %d %d %d\n",scene,tick,t,lane,key,slot,level,gate,part);
    events++;
}

// Written C2 fundamental. Treat the high, markedly displaced 11th and
// 13th partials as covered too. The stored note is always concert pitch.
static bool covered(int key) {
    switch (key+9) {
        case 43: case 48: case 55: case 60: case 64: case 67: case 70:
        case 72: case 74: case 76: case 79: case 82: case 83: case 84: return false;
        default: return true;
    }
}

static bool join(int i) {
    if (!i || i>=count) return false;
    Note a=notes[i],b=notes[i-1];
    if (a.part!=SOLO || a.bar!=b.bar || a.tick!=b.tick+b.duration || a.key==b.key ||
        covered(a.key) || covered(b.key)) return false;
    return a.tick%36 && b.duration>=12;
}

static bool tutti(int b) {
    return (b>=9 && b<=16) || (b>=36 && b<38) || (b>=46 && b<=48) ||
           (b>=52 && b<=54) || (b>=76 && b<=83) || (b>=121 && b<=128) ||
           b==143 || b==144 || (b>=153 && b<=155) || (b>=161 && b<=163) ||
           b==170 || (b>=178 && b<=189) || b>=203;
}

static void play(int i) {
    Note a=notes[i];
    int scene=0,b=a.bar,t=track[a.part],d=a.duration;
    while (scene+1<SECTIONS && plan[scene+1].first<=b) scene++;
    int tick=BAR*(b-plan[scene].first)+a.tick;
    int lane=a.lane+(a.part==OBOE_II || a.part==HORN_II || a.tick%6!=0);
    int slot=t ? t : covered(a.key) ? COVERED : join(i) ? LINK : SOLO;
    int level=(!t ? 82 : tutti(b) ? 76 : 62)+(a.tick%36 ? -4 : 5);
    if (a.lane) level-=12;
    if (b>=183 && b<=188 && (a.part==FIRST || a.part==SECOND)) {
        // Two slashes on the stem, six strokes per dotted quarter.
        for (int j=0; j<d; j+=6)
            put(scene,tick+j,t,lane,a.key,slot,level-7,5,a.part);
        return;
    }
    int gate=d-(d>=24 ? 3 : d>=12 ? (t>=3 ? (a.tick%36 ? 5 : 3) : 2) : 1);
    if (join(i+1)) gate=d+1;
    put(scene,tick,t,lane,a.key,slot,level,gate,a.part);
    if (a.part==BASSO) put(scene,tick,t,1,a.key-12,DOUBLE,level-13,gate,PARTS);
}

int main(void) {
    read_score();
    for (int p=0; p<PARTS; p++) for (int b=0; b<MEASURES; b++) measure(p,b);
    layout();
    ledger=fopen("build/horn-rondo.events","w");
    assert(ledger);
    for (int i=0; i<count; i++) play(i);
    assert(!fclose(ledger));
    assert(song_save(&song,"build/horn-rondo.tfly"));
    int bars;
    uint64_t frames=arrangement_frames(&song,&bars,true);
    printf("Horn Rondo: %d bars, %d phrases, %d notes, %d dispatches, %llu frames\n",
           bars,phrases,count,events,(unsigned long long)frames);
}
