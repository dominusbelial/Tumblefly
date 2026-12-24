// SPDX-License-Identifier: GPL-3.0-or-later
// Original joropo. The sixteen-bar golpe follows the written cycle in CREDITS.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { DM, A7, D7, GM, E7, A, D, G };
static const int cycle[]={DM,DM,A7,DM, DM,D7,D7,GM, GM,GM,E7,A, GM,DM,A7,DM};
static const int root[]={38,33,38,43,40,33,38,43};
// Physical order A3 D4 F#4 B3. Keep the returning string and doubled Ds.
static const int frets[][4]={
    {0,3,3,3},{0,2,1,2},{0,0,0,1},{1,0,1,3},
    {2,0,2,5},{0,2,3,2},{0,0,0,3},{2,0,1,0}
};

enum { LLAMADO, ENTRA, SUBIDA, CARRASPEO, RESPIRO, REMATE, STARTER };
static const int scene[]={LLAMADO,ENTRA,ENTRA,SUBIDA,SUBIDA,CARRASPEO,RESPIRO,REMATE,REMATE};
static const Caption cues[][CAPTIONS]={
    {{1,{"Por corrido. Count six eighths","T2 stops and T3 hits on 3 and 6"}},
     {5,{"T2 Cuatro. Follow the strum","Four strings in 6 ms. Down then up"}},
     {11,{"T3 Maracas. Listen for the left hand","It marks both stops as E7 turns to A"}}},
    {{1,{"T1 Arpa Llanera calls in D minor","T4 Bajo enters on 1 and 5"}},
     {9,{"Tap 1 3 5 against the two stops","The bass leaves the middle tap free"}},
     {17,{"Hear the call again","This time the answer climbs higher"}}},
    {{1,{"Subida. Climb one string at a time","T1 lets three lanes ring"}},
     {8,{"T3 sweeps with the right hand","The left still marks 3 and 6"}},
     {17,{"A second climb. Harder cuatro stops","The pulse stays at 210"}}},
    {{1,{"Carraspeo. Listen low on T5","A hard pull brings out Snap"}},
     {7,{"T4 leaves gaps for the low harp","Try less Level to soften the buzz"}}},
    {{1,{"Respiro. Harp over quiet cuatro","T6 Bandola answers after two bars"}},
     {7,{"Listen for a short high reply","Then the harp takes the call back"}}},
    {{1,{"Remate. The whole rhythm returns","T5 pulls hardest with Snap at 100"}},
     {17,{"T1 slips extra notes into the run","T2 keeps the six strokes steady"}},
     {29,{"G minor to D minor. Wait for A7","One breath and the last D together"}}}
};

// Six eighths or twelve sixteenths. Capitals start at D4, lower case
// at D5, B is flat. The applied dominants change the spelling below.
static const char *const call[]={
    "d.AFed","A..GFA","e.CAGE","F.D..A",
    "d.AFed","c.AFD.","F.AcAF","G.Bd.G",
    "B.d.g.","fdBG.D","EGBedB","C.EA..",
    "BGDd.B","AFDd.A","GECAEC","D....."
};
static const char *const answer[]={
    "f.deAd","F.Adf.","g.eCAG","F.A.d.",
    "f.deAd","c.dAFD","c.afdc","B.d.g.",
    "gfdbag","gdBG.D","e.dBGE","A.CEA.",
    "d.BGdB","AFAdf.","eCAGeC","d..A.."
};
static const char *const climb[]={
    "D.EF G.A. F.D.", "F.GA B.d. A.F.", "E.GA CedC A.G.", "F.Ad f.ed A...",
    "D.FA d.ef d.A.", "F.Ad c.AF D.F.", "A.cd f.dc A.F.", "GBdG Bdgd B...",
    "G.Bd g.ab g.d.", "B.df gbag fdB.", "E.GB deBG B.de", "a.eC A.CE A...",
    "g.fd BdGB d.B.", "f.ed AFDA d.F.", "E.GA Cege C.A.", "d... A.F. D..."
};
static const char *const rush[]={
    "DFAF DAFd Adfa","feda fdAF E.D.","ECAG EGAC egeC","d.AF Adfe d...",
    "FAdA dfed Adfa","fdcA FAcA cdfd","cAFD FAcA fadc","BGBd gdBG D...",
    "GBdB dgbg fdBd","gbag fdgf dBGD","EGBd eBGE GBde","aeCA CEAC ea..",
    "gbag fdBG BdGB","afed AFDF Adfa","geCA GECA e.C.","d... .... ...."
};
static const char *const low[]={
    "D.A.D.F.A.D.", "....A.F.D...", "A.E.G.E.A.C.", "D.....F.A...",
    "DA.FAD..A.F.", "D.F.A.c.A.F.", "DF.Acd..c.A.", "G..D..G.B...",
    "GB.dBG.D.G.B", "G...D.B.G...", "E.G.B.d.B.G.", "A..E..A.C...",
    "G.B.d.B.G.D.", "DFA.D.F.A.D.", "A.E.G.E.C.A.", "D..........."
};

static Song s;
static FILE *ledger;
static int row, links, part, lane;

static int phrase(int t, int j) {
    assert(j>=0 && j<links*STEPS);
    return s.chain[s.order[row][t]][j/STEPS];
}

static void attack(int t, int j, int k, int key, int level, int gate, int offset) {
    Step *p=&s.phrase[phrase(t,j)][j%STEPS][k];
    int left=(links*STEPS-j)*TICKS-offset;
    if (gate>=left) gate=left-1;
    assert(p->note==EMPTY && level>0 && level<=100 && gate>0);
    *p=make_step(key,t,level,GATE,gate,offset);
    if (ledger) fprintf(ledger,"%d %d %d %d %d %d %d %d\n",row,j,t,k,key,level,gate,offset);
}

static void put(int t, int j, int k, int key, int level, int gate) {
    attack(t,j,k,key,level,gate,0);
}

static void stroke(int j, int chord, bool up, bool stop, int level) {
    for (int k=0; k<4; k++)
        put(1,j,k,(int[]){57,62,66,59}[k]+frets[chord][k],level,stop ? 2 : 8);
    s.strum[phrase(1,j)][j%STEPS]=6|(up ? STRUM_UP : 0)|(stop ? STRUM_STOP : 0);
}

static int pitch(char c, int chord) {
    const char *keys="DEFGABCdefgabc";
    const char *p=strchr(keys,c);
    assert(p);
    int i=p-keys, n=i%7;
    int raised=(n==2 && chord==D7) || ((n==3 || n==5) && chord==E7) ||
               (n==6 && (chord==A || chord==A7));
    return 62+12*(i/7)+(int[]){0,2,3,5,7,8,10}[n]+raised;
}

static void line(int b, int t, const char *music, int unit, int level) {
    int j=0;
    for (; *music; music++) {
        if (*music==' ') continue;
        if (*music!='.') {
            int key=pitch(*music,cycle[b]);
            int k=t==0 ? lane++%3 : (j/unit)%2;
            int v=level+(j%4==0 ? 7 : j%2 ? -8 : -2);
            if (t==4) key-=24;
            if (t==5) { key-=12; if (k) v+=12; }
            put(t,b*12+j,k,key,v,t==5 && k ? 4 : unit==2 ? 17 : 10);
            // Three short flurries in the final climb. Pick between grid notes.
            if (row==8 && !t && (b==0 || b==8 || b==13) && j>=8 && j<11) {
                static const char flurry[3][3]={{'e','f','g'},{'e','g','A'},{'B','g','e'}};
                char between=flurry[b==0 ? 0 : b==8 ? 1 : 2][j-8];
                attack(0,b*12+j,lane++%3,pitch(between,cycle[b]),65,5,3);
            }
        }
        j+=unit;
    }
    assert(j==12);
}

static void bar(int b, int chord, bool derecho) {
    int pos=b*12;
    bool end=row==8 && b==15, breath=row==8 && b==14;
    bool low_hand=part==CARRASPEO || part==REMATE;
    bool sweep=(part==SUBIDA || low_hand) && (b==7 || b==11 || (b==15 && !end));
    int push=(int[]){-6,0,5,7,-12,10,0}[part];
    if (part==LLAMADO) push+=b/4*3;
    if (row==4 || row==8) push+=3;
    for (int i=0; i<(end ? 1 : breath ? 4 : 6); i++) {
        int j=pos+2*i, phase=(i+(derecho ? 2 : 0))%3;
        bool stop=phase==2;
        stroke(j,chord,i%2,stop || end,end ? 96 : (stop ? 84 : i%2 ? 48 : 61)+push);
        if (part==RESPIRO) continue;
        if (stop || end) put(2,j,1,65,90+push/2,5);
        else if (!sweep) put(2,j,0,60+phase,62+push/2,5);
        else if (!i) put(2,j,0,66,72,65);
    }
    if (part==LLAMADO) return;
    if (part==RESPIRO) {
        bool reply=b%4>=2;
        line(b,reply ? 5 : 0,reply ? answer[b] : call[b],2,reply ? 80 : 73);
        return;
    }
    int r=root[chord];
    if (!low_hand || b%4!=2) put(3,pos+(derecho ? 4 : 0),0,r,82,end ? 5 : 18);
    if (!end && !breath && (!low_hand || b%4==3))
        put(3,pos+8,0,r-5+(part!=STARTER && b%4==1 ? 12 : 0),73,12);
    if (part==STARTER) return;
    if (end) {
        put(0,pos,0,74,88,5);
        put(4,pos,0,38,88,5);
        return;
    }
    if (low_hand) line(b,4,breath ? "A.E.G.E....." : low[b],1,part==REMATE && b!=10 ? 92 : 87);
    if (part==ENTRA) line(b,0,row==1 ? call[b] : answer[b],2,81);
    if (part==SUBIDA) line(b,0,row==3 && b%4==0 ? answer[b] : climb[b],
                           row==3 && b%4==0 ? 2 : 1,80);
    if (part==CARRASPEO && b%4!=2) line(b,0,b%2 ? call[b] : answer[b],2,72);
    if (part==REMATE) line(b,0,row==7 && b%4<2 ? call[b] : breath ? "geCAGEC....." : rush[b],
                           row==7 && b%4<2 ? 2 : 1,b==10 ? 67 : 79);
}

static void setup(int bpm, bool major) {
    song_init(&s);
    s.bpm=bpm;
    s.scale=major ? MAJOR : MINOR;
    s.seed=6702;
    s.rhythm.meter=THREE_FOUR;
    s.fx[LIMITER]=1;
    s.output[BIT_DEPTH]=1;
    s.enabled=part==STARTER ? 15 : 63;
    for (int t=0; t<6; t++) {
        s.source[t].param[PATCH_ID]=t;
        s.instrument[t]=preset_sound((int[]){ARPA,CUATRO,MARACAS,BAJO,ARPA,BANDOLA}[t]);
        s.volume[t]=(int[]){62,30,49,50,36,68}[t];
    }
    s.instrument[0].param[PAN]=-12;
    s.instrument[1].param[PAN]=16;
    s.instrument[4].param[TRIM]=4;
    s.instrument[4].snap=86;
    s.instrument[5].snap=72;
    s.send[0][1]=12;
    s.send[4][1]=8;
}

// A row is one cycle. Every four bars occupy three complete links,
// including the blank lead track, so recording never edits a shared rest.
static void write_cycle(const int *chords, int bars, bool derecho) {
    links=bars/4*3;
    lane=0;
    for (int t=0; t<(part==STARTER ? 4 : 6); t++) {
        int c=s.order[row][t]=row*6+t;
        for (int i=0; i<links; i++) s.chain[c][i]=c*links+i;
    }
    for (int b=0; b<bars; b++) bar(b,chords[b],derecho);
}

static void starter(const char *path, int bpm, const int *chords, int bars, bool derecho) {
    part=STARTER;
    row=0;
    setup(bpm,derecho);
    write_cycle(chords,bars,derecho);
    assert(song_save(&s,path));
}

int main(void) {
    ledger=fopen("build/zumba.events","w");
    assert(ledger);
    setup(210,false);
    for (row=0; row<9; row++) {
        part=scene[row];
        if (!row || scene[row-1]!=part) {
            int id=scene_add(&s,0);
            assert(id==part);
            SongScene *c=&s.arrangement.scene[id];
            c->row=row;
            c->bars=row<8 && scene[row+1]==part ? 32 : 16;
            c->sounds=1;
            c->state.instrument[4].snap=part==REMATE ? 100 : 86;
            memcpy(c->caption,cues[id],sizeof cues[id]);
        }
        write_cycle(cycle,16,false);
    }
    assert(!fclose(ledger));
    ledger=NULL;
    s.arrangement.loop=0;
    assert(song_save(&s,"build/zumba.tfly"));
    starter("build/seis-derecho.tfly",180,(int[]){D,G,A7,A7},4,true);
    starter("build/gaban.tfly",156,(int[]){DM,DM,A7,A7},4,false);
    starter("build/zumba-start.tfly",210,cycle,16,false);
}
