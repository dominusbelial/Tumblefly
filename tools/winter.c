// SPDX-License-Identifier: GPL-3.0-or-later
// Offline engraver for the five Le Cène parts in rv297.txt.
#include "../src/engine/presets.h"
#include <assert.h>
#include <ctype.h>
#include <stdlib.h>
#include <string.h>

enum { SOLO, FIRST, SECOND, ALTO, BASSO, DOUBLE, INNER, UPPER, PARTS };
typedef struct { int movement, staff, bar, tick, key, length; } Note;
static Note notes[12000];
static int count, seen[4][PARTS][154];
static Song song;

static int measure(int m) { return m==3 ? 72 : 96; }

static int number(char **p) {
    int n=0;
    while (isdigit(**p)) n=n*10+*(*p)++-'0';
    assert(n>0 && n<=96);
    return n;
}

static void read_score(void) {
    FILE *f=fopen("tools/rv297.txt","r");
    assert(f);
    const char *parts="S12VBDUW";
    char line[1024];
    while (fgets(line,sizeof line,f)) {
        if (*line=='#' || *line=='\n') continue;
        int page,bar,pos;
        char name[4],part;
        assert(sscanf(line,"%3s %c %d %d %n",name,&part,&page,&bar,&pos)==4);
        assert(strchr(parts,part));
        int m=strlen(name), t=strchr(parts,part)-parts;
        char *p=line+pos;
        for (;;) {
            assert(bar>=1 && bar<=153 && !seen[m][t][bar]);
            seen[m][t][bar]=page;
            int d=m==3 ? 12 : 6, tick=0;
            while (*p && *p!='|') {
                if (isspace(*p)) { p++; continue; }
                if (*p=='/') { p++; d=number(&p); continue; }
                if (*p=='R') { tick+=measure(m); p++; continue; }
                char sign=strchr("=_^",*p) ? *p++ : 0, c=*p++;
                int key=0;
                if (isalpha(c)) {
                    assert(toupper(c)>='A' && toupper(c)<='G');
                    key=(t==ALTO || t==BASSO ? 48 : 60)+(islower(c) ? 12 : 0)
                        +(int[]){9,11,0,2,4,5,7}[toupper(c)-'A'];
                    key+=sign=='^' ? 1 : sign=='_' || (!sign && strchr("ABEabe",c)) ? -1 : 0;
                    if (*p==',' || *p=='\'') key+=*p++==',' ? -12 : 12;
                }
                int n=1;
                if (*p=='*') { p++; n=number(&p); }
                for (int i=0; i<n; i++,tick+=d) {
                    if (c=='.') continue;
                    if (c=='~') {
                        assert(count);
                        Note *a=&notes[count-1];
                        assert(a->movement==m && a->staff==t &&
                               (bar-a->bar)*measure(m)+tick==a->tick+a->length);
                        a->length+=d;
                    } else {
                        assert(key>0 && key<128 && count<12000);
                        notes[count++]=(Note){m,t,bar,tick,key,d};
                    }
                }
            }
            assert(tick==measure(m));
            if (!*p) break;
            p++; bar++;
        }
    }
    assert(!ferror(f));
    fclose(f);
    for (int m=1; m<=3; m++) for (int t=0; t<DOUBLE; t++)
        for (int b=1; b<=153; b++) assert(!!seen[m][t][b]==(b<=(int[]){0,63,18,153}[m]));
}

typedef struct {
    int m,first,last,bpm;
    const char *cue,*where;
} Span;
static const Span plan[]={
    {1,1,16,76,"Shivers rise from the bass","T5 cello + T6 Gedackt 8' organ"},
    {1,17,32,76,"Stamping feet answer the wind","T2 and T3 > short bouncing bows"},
    {1,33,47,76,"The wind whips back in pairs","T1 > Legato joins the fast notes"},
    {1,48,63,76,"Teeth chatter in two voices","T1 > follow lanes 1 and 3"},
    {2,1,10,40,"Rain falls outside the window","T2 and T3 > Strings > Pizzicato"},
    {2,11,18,40,"One long bow over the rain","T1 > MODS > Bright adds vibrato"},
    {3,1,20,156,"Walking on ice above a held F","3/8 as 3/4 at twice the quarter BPM"},
    {3,21,47,156,"Careful steps turn into slips","T5 and T6 hold C under the violins"},
    {3,48,60,156,"Everyone falls together","T1 to T6 > descending scales"},
    {3,61,72,156,"The violin starts running again","T1 > quick changes of string"},
    {3,73,88,156,"Triplets skate across the beat","T1 > three notes per tracker beat"},
    {3,89,100,156,"Cracks open in the ice","T5 > listen to the gaps"},
    {3,101,119,92,"A wind gets through the closed doors","Lento > T5 and T6 fall silent"},
    {3,120,136,156,"The north wind answers","T1 calls > T5 and T6 reply"},
    {3,137,153,156,"All the winds join the storm","T5 lane 2 > Violone 16' below cello"}
};
enum { SECTIONS=sizeof plan/sizeof *plan };
static int rows[SECTIONS], phrases;
static void caption(SongScene *c, int i, int bar, const char *a, const char *b) {
    assert(i<CAPTIONS && bar<=c->bars && strlen(a)<=CAPTION_WIDTH && strlen(b)<=CAPTION_WIDTH);
    c->caption[i].bar=bar;
    strcpy(c->caption[i].line[0],a);
    strcpy(c->caption[i].line[1],b);
}

static void layout(void) {
    Song *s=&song;
    song_init(s);
    s->enabled=63;
    s->seed=297;
    s->tuning=tuning_builtin(VALLOTTI,415);
    s->fx[LIMITER]=1;
    s->output[BIT_DEPTH]=1;
    s->lfo[0][SYNC_STEPS]=8;
    s->mod[0][DEST]=MOD_BRIGHT;
    s->mod[0][AMOUNT]=1;
    const int ids[]={SOLO_VIOLIN,VIOLIN_SECTION,VIOLIN_SECTION,VIOLA,CELLO,GEDACKT,
                     VIOLONE,VIOLIN_LEGATO,VIOLIN_BRIDGE,VIOLIN_SPICCATO,57,57};
    for (int i=0; i<12; i++) {
        s->instrument[i]=preset_sound(ids[i]);
        s->instrument[i].param[PAN]=(int[]){0,-30,28,-12,9,16,9,0,0,0,-30,28}[i];
    }
    for (int t=0; t<6; t++) {
        s->send[t][1]=16;
        s->source[t].param[PATCH_ID]=t;
        s->volume[t]=(int[]){72,46,46,48,48,39}[t];
        if (t>=FIRST && t<=ALTO) {
            s->instrument[12+t]=s->instrument[t];
            s->instrument[12+t].orch.value[STROKE]=SPICCATO;
            s->instrument[16+t]=s->instrument[t];
            s->instrument[16+t].orch.value[STROKE]=BRIDGE;
        }
    }
    s->bpm=76; s->root=65; s->scale=MINOR;
    int row=0;
    for (int i=0; i<SECTIONS; i++) {
        Span a=plan[i];
        assert(scene_add(s,0)==i);
        SongScene *c=&s->arrangement.scene[i];
        c->row=rows[i]=row;
        c->sounds=1; c->transition=SCENE_CUT;
        c->bars=a.last-a.first+1;
        c->state.bpm=a.bpm;
        if (a.m==3) c->state.rhythm.meter=THREE_FOUR;
        if (a.m==2) {
            c->state.root=63; c->state.scale=MAJOR;
            c->depth[0]=88;
            for (int t=0; t<6; t++) c->state.volume[t]=(int[]){68,26,26,28,33,21}[t];
            c->state.source[1].param[PATCH_ID]=10;
            c->state.source[2].param[PATCH_ID]=11;
        }
        caption(c,0,1,a.cue,a.where);
        if (!i) {
            caption(c,1,3,"The violins join the shivering","A415 > Vallotti > reference C");
            caption(c,2,12,"The first gust of wind","T1 > Solo Violin");
        }
        if (i==2) caption(c,1,15,"Teeth chattering in the cold","T1 > double stops in lanes 1 and 3");
        if (i==7) caption(c,1,19,"The steps speed up","T2 > listen for the fall");
        if (i==10) caption(c,1,8,"Triplets on the ice","T1 > eight ticks per note");
        int links=(c->bars*measure(a.m)+95)/96;
        for (; links>0; links-=16,row++) for (int t=0; t<6; t++) {
            int chain=row*6+t;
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
static void put(int scene, int tick, int track, int lane, int key, int slot, int level, int gate, int layer) {
    int step=tick/TICKS, row=rows[scene]+step/256;
    int chain=song.order[row][track], p=song.chain[chain][step/16%16];
    assert(p>=0 && gate>0 && tick+gate<=song.arrangement.scene[scene].bars*measure(plan[scene].m));
    Step *cell=&song.phrase[p][step%16][lane];
    if (cell->note!=EMPTY) fprintf(stderr,"collision %d %d %d %d %d %d\n",scene,tick,track,lane,key,layer);
    assert(cell->note==EMPTY && key>=0 && key<128 && level<=100);
    *cell=make_step(key,slot,level,GATE,gate,tick%TICKS);
    fprintf(ledger,"%d %d %d %d %d %d %d %d %d\n",scene,tick,track,lane,key,slot,level,gate,layer);
    events++;
}

// Trills start on the upper neighbour. Keep the pitch table literal.
static int trill(Note a) {
    if (a.staff!=SOLO) return 0;
    if (a.movement==1) {
        if (a.bar==13 && a.tick==48) return 2;
        if (a.bar==16) return 2;
        if (a.bar==18 && a.tick==48) return 1;
    }
    if (a.movement==2) {
        if ((a.bar==8 && !a.tick) || (a.bar==10 && a.tick==48) ||
            (a.bar==11 && a.tick==48) || (a.bar==16 && a.tick==42)) return 2;
    }
    return 0;
}

static bool join(int i) {
    Note a=notes[i];
    if (!i || a.staff!=SOLO || trill(a)) return false;
    Note b=notes[i-1];
    if (b.movement!=a.movement || b.staff!=SOLO || a.bar!=b.bar ||
        a.tick!=b.tick+b.length || a.key==b.key || trill(b)) return false;
    if (a.movement==2) return a.tick%48!=0;
    if (a.movement==1) return a.length==3 && b.length==3 && a.tick%12;
    return (a.bar<=24 && a.bar!=19) || (a.bar>=40 && a.bar<=49) ||
           (a.bar>=62 && a.bar<=88 && a.tick%24 && a.key>55 && b.key>55);
}

static void play_note(int i) {
    Note a=notes[i];
    int t=a.staff>=DOUBLE ? SOLO : a.staff, m=a.movement,b=a.bar,d=a.length;
    int scene=0;
    while (scene<SECTIONS && (m!=plan[scene].m || b>plan[scene].last)) scene++;
    assert(scene<SECTIONS && b>=plan[scene].first);
    int tick=(b-plan[scene].first)*measure(m)+a.tick;
    assert(tick+d<=measure(m)*song.arrangement.scene[scene].bars);
    bool frost=m==1 && b<=11, rain=m==2, storm=m==3 && b>=137;
    bool short_bow=(m==1 && ((b>=19 && b<=26) || b>=56)) || storm;
    int level=(frost ? 62+2*b : rain ? 72 : m==3 && b<39 ? 74 : storm && b>=140 ? 78 : 80)
              +(a.tick%24 ? -3 : 5);
    int lane=a.staff==DOUBLE ? 2 : a.staff==INNER ? 4 : a.staff==UPPER ? 5 : 0, slot=t;
    if (rain && (t==1 || t==2)) slot=9+t;
    if (t<=ALTO && frost) slot=t ? 16+t : 8;
    if (t<=ALTO && short_bow && d<=12) slot=t ? 12+t : 9;
    if (t==SOLO && join(i)) slot=7;
    int upper=trill(a);
    if (upper) {
        int n=d/3;
        assert(n>=4 && !(n%2) && !(d%3));
        for (int j=0; j<n; j++)
            put(scene,tick+3*j,t,lane+j%2,a.key+(j%2 ? 0 : upper),j ? 7 : 0,
                level,j==n-1 ? 3 : 4,6);
        return;
    }
    int gate=d-(d>6 ? 2 : 1);
    if (frost) gate=a.tick%24 ? 6 : 8;
    if (rain && (t==1 || t==2)) gate=4;
    if (i+1<count && join(i+1)) gate=d+1;
    put(scene,tick,t,lane+(a.tick%6==3 ? (t==BASSO ? 2 : 1) : 0),a.key,slot,level,gate,a.staff>=DOUBLE ? DOUBLE : a.staff);
    if (t!=BASSO) return;
    put(scene,tick,5,a.tick%6==3,a.key,5,level-8,gate,7);
    if (a.key>=40 && ((m==1 && ((b>=20 && b<=26) || b>=56)) || storm))
        put(scene,tick,4,a.tick%6==3 ? 3 : 1,a.key-12,6,level-12,gate,8);
}

// Right hand, sounding pitches. One entry per half-bar in common time,
// per bar in the finale. A dash leaves the organ on the bass alone.
typedef struct { int m,bar; const char *chords; } HarmonyLine;
static const HarmonyLine right[]={
    {1,4,"gB gB gB gB FA FA GB GB AC AC GB GB AC AC"},
    {1,20,"AC AC GB FB FB - AC DF GB CE FA BD =EG -"},
    {1,34,"AC - DF - EG - CE - - GB FA FA GC GB GC GC CE CA DF DF"},
    {1,60,"AC DF =EG AC DF =EG AC AC"},
    {2,1,"GB Df Df GB FB EG Df cF Df Df GB GB Df BE BE Df Df =Ac =Ac Df Df GB"},
    {2,12,"cF Df EG Df Df Df Df Df GB GB GB GB GB GB"},
    {3,51,"AC"},
    {3,124,"DF - - FA - DF - =EG - FB - GB - AC"},
    {3,140,"=EG DF AC FG =EG AC - - =EG DF AC FG =EG AC"}
};
static void continuo(void) {
    for (unsigned i=0; i<sizeof right/sizeof *right; i++) {
        HarmonyLine h=right[i];
        int bar=h.bar,beat=0,d=h.m==3 ? 72 : 48;
        for (const char *p=h.chords; *p;) {
            int scene=0;
            while (scene<SECTIONS && (h.m!=plan[scene].m || bar>plan[scene].last)) scene++;
            assert(scene<SECTIONS);
            int tick=(bar-plan[scene].first)*measure(h.m)+beat, lane=2;
            while (*p && *p!=' ') {
                if (*p=='-') { p++; break; }
                bool natural=*p=='=';
                if (natural) p++;
                char name=*p++;
                int key=60+(int[]){8,10,0,2,3,5,7}[toupper(name)-'A']+(islower(name) ? 12 : 0)+natural;
                assert(lane<5);
                int length=h.m==3 && bar==51 ? 48 : d;
                if (h.m==1 && ((bar>=23 && bar<=25 && beat) ||
                               (bar>=34 && bar<=37 && !beat))) length=24;
                put(scene,tick,5,lane++,key,5,h.m==2 ? 43 : 51,length-4,9);
            }
            if (*p) p++;
            beat+=d;
            if (beat==measure(h.m)) { bar++; beat=0; }
        }
    }
}

int main(void) {
    read_score();
    layout();
    ledger=fopen("build/winter.events","w");
    assert(ledger);
    for (int i=0; i<count; i++) play_note(i);
    continuo();
    assert(!fclose(ledger));
    assert(song_save(&song,"build/winter.tfly"));
    int bars;
    uint64_t frames=arrangement_frames(&song,&bars,true);
    printf("Winter: %d measures, %d phrases, %d notes, %d dispatches, %llu frames\n",
           bars,phrases,count,events,(unsigned long long)frames);
    song.tuning=tuning_builtin(WERCKMEISTER,415);
    for (int i=0; i<SECTIONS; i++) song.arrangement.scene[i].state.tuning=song.tuning;
    assert(song_save(&song,"build/werckmeister.tfly"));
}
