// SPDX-License-Identifier: GPL-3.0-or-later
// Offline transcription and performance of Rameau's 1706 Prélude.
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>
#include "rameau.inc"
#include "rameau_play.inc"

#define COUNT(x) (sizeof(x)/sizeof *(x))
enum { OPENING=13*96, BAR=144, JOIN=OPENING+BAR };
_Static_assert(COUNT(free_line)==COUNT(touch) && COUNT(bars)==27,"score coverage");
typedef struct { int at,track,key,length,group,head; } Note;
static Note notes[800];
static int count,heads;
static Song s;

static int pitch(const char **p) {
    static const char keys[]="Z01234567CDEFGABcdefgabijklmno";
    int sharp=**p=='#';
    *p+=sharp;
    const char *q=strchr(keys,**p);
    assert(q && *q);
    (*p)++;
    int i=q-keys+5;
    return 24+12*(i/7)+(int[]){0,2,4,5,7,9,11}[i%7]+sharp;
}

static void read_head(int at,int track,int key,int length,int group,int head,bool tie) {
    assert(length>0);
    heads++;
    for (int i=count-1; i>=0; i--) {
        Note *n=notes+i;
        if (n->track!=track || n->key!=key) continue;
        if (tie && n->at+n->length==at) {
            n->length+=length;
            return;
        }
        assert(n->at+n->length<=at || at+length<=n->at);
    }
    assert(!tie && count<(int)COUNT(notes));
    notes[count++]=(Note){at,track,key,length,group,head};
}

static void opening(void) {
    int at=0;
    for (unsigned i=0; i<COUNT(free_line); i++) {
        int col=0,n=0,track=0;
        if (i==COUNT(free_line)-1) assert(at==OPENING);
        for (const char *p=free_line[i]; *p;) {
            assert(col<16 && n<24);
            int gap=touch[i].gap[col];
            assert(gap);
            if (*p==' ') { at+=gap; col++; track=0; p++; continue; }
            if (*p=='/') { track=1; p++; continue; }
            if (strchr("[]():?^~",*p)) { p++; continue; }
            bool tie=*p=='=';
            p+=tie;
            int delay=n<6 ? touch[i].delay[n] : 0;
            int hold=touch[i].hold[n++];
            read_head(at+delay,track,pitch(&p),(hold ? hold : gap)-delay,i+1,n,tie);
        }
        assert(col<15 && !touch[i].gap[col+1]);
        at+=touch[i].gap[col];
    }
    assert(at==JOIN);
}

static void measured(void) {
    for (unsigned b=0; b<COUNT(bars); b++) for (int v=0; v<7 && bars[b][v]; v++) {
        const char *p=bars[b][v];
        int track=v==1 || *p=='/', beat=0;
        if (*p=='/') p++;
        while (*p) {
            if (*p==' ') { p++; continue; }
            if (*p=='.') { beat++; p++; continue; }
            bool tie=*p=='=';
            p+=tie;
            int key=pitch(&p), n=1;
            while (*p==' ' || *p=='-') n+=*p++=='-';
            read_head(JOIN+b*BAR+beat*12,track,key,n*12,-(int)b-1,beat+1,tie);
            beat+=n;
        }
        assert(beat==12);
    }
}

static const int begin[]={0,OPENING,JOIN+8*BAR,JOIN+18*BAR,JOIN+27*BAR};
static void caption(SongScene *c,int i,int bar,const char *a,const char *b) {
    assert(i<CAPTIONS && bar<=c->bars && strlen(a)<=CAPTION_WIDTH && strlen(b)<=CAPTION_WIDTH);
    c->caption[i].bar=bar;
    strcpy(c->caption[i].line[0],a);
    strcpy(c->caption[i].line[1],b);
}

static void layout(void) {
    song_init(&s);
    s.root=57; s.scale=MINOR; s.seed=1706;
    s.enabled=3; s.tuning=tuning_builtin(VALLOTTI,415);
    s.fx[LIMITER]=1; s.output[BIT_DEPTH]=1;
    int phrase=0;
    for (int row=0; row<4; row++) {
        s.bpm=row ? 144 : 100;
        s.rhythm.meter=row ? TWELVE_EIGHT : FOUR_FOUR;
        int ticks=begin[row+1]-begin[row];
        for (int t=0; t<2; t++) {
            s.volume[t]=row==3 ? 74 : row ? 78 : 58;
            s.send[t][1]=19;
            int slot=s.source[t].param[PATCH_ID]=t+(row ? 2 : 0);
            s.instrument[slot]=preset_sound(row ? HARPSICHORD : HARPSICHORD_DOUBLE);
            s.instrument[slot].param[PAN]=t ? -10 : 10;
            if (row==1) s.instrument[t].param[TRIM]=-3;
            if (row==3) {
                s.instrument[4+t]=s.instrument[slot];
                s.instrument[4+t].param[TRIM]=-5;
            }
            int chain=s.order[row][t]=2*row+t;
            assert(ticks<=16*96);
            for (int j=0; j*96<ticks; j++) s.chain[chain][j]=phrase++;
        }
        assert(scene_add(&s,0)==row);
        SongScene *c=&s.arrangement.scene[row];
        c->row=row; c->sounds=1; c->bars=ticks/(row ? BAR : 96);
        c->transition=SCENE_CUT;
        if (!row) {
            caption(c,0,1,"Free opening in A minor","SOUND > two 8' choirs");
            caption(c,1,3,"No bar lines in the score","PHRASE > offsets shape each run");
            caption(c,2,6,"Keys stay down as the chord grows","T1 and T2 > GATE across lanes");
            caption(c,3,10,"Listen for the rising tension","SONG > Vallotti at A415");
        } else if (row==1) {
            caption(c,0,1,"The last free chord rings on","T2 > low A in octaves");
            caption(c,1,2,"Strict 12/8 on a single 8'","SONG > Rhythm > four groups of 3");
            caption(c,2,4,"Two lines in the right hand","T1 > PHRASE lanes");
        } else if (row==2) {
            caption(c,0,1,"The bass takes up the running notes","SEQUENCE > row 02 > T2");
            caption(c,1,6,"A trill above the falling bass","T1 > short gates on F sharp");
        } else {
            caption(c,0,1,"The sequence steps down","SEQUENCE > row 03");
            caption(c,1,3,"Long notes over running eighths","T2 > three eighths per beat");
            caption(c,2,7,"A last trill before the low reply","T1 > B and C alternate");
        }
    }
    printf("%d phrases, ",phrase);
    s.arrangement.loop=0;
    scene_restore(&s,&s.arrangement.scene[0].state,true,0);
}

static int compare(const void *a,const void *b) {
    const Note *x=a,*y=b;
    return x->at!=y->at ? x->at-y->at : x->key-y->key;
}

static Note attacks[1024];
static int total;
static void play(Note a,int delay,int delta,int length) {
    assert(total<(int)COUNT(attacks) && length>0 && delay+length<=a.length);
    a.at+=delay; a.key+=delta; a.length=length;
    attacks[total++]=a;
}

static void realize(void) {
    int used=0;
    for (int j=0; j<count; j++) {
        Note a=notes[j];
        int time=0;
        for (unsigned i=0; i<COUNT(turns); i++) {
            if (turns[i].group!=a.group || turns[i].head!=a.head || (a.group<0 && a.track)) continue;
            used++;
            int step=turns[i].step,lean=turns[i].lean;
            if (lean<0) {
                time=-lean;
                play(a,0,step,time);
                continue;
            }
            if (lean && step<0) { play(a,0,step,lean); time=lean; }
            int n=step<0 ? 4 : 5;
            int speed=a.group<0 ? 4 : (a.length-lean)/(n+1)>=3 ? 3 : 2;
            for (int k=0; k<n; k++) {
                int d=!k && step>0 && lean ? lean : speed;
                play(a,time,(k%2==(step<0)) ? step : 0,d);
                time+=d;
            }
        }
        // A little air between ordinary eighths, full values at the close.
        int gap=a.group<0 && a.group!=-27 && !time ? 1 : 0;
        play(a,time,0,a.length-time-gap);
    }
    assert(used==COUNT(turns));
    qsort(attacks,total,sizeof *attacks,compare);
}

static void write_score(void) {
    FILE *f=fopen("build/rameau.events","w");
    assert(f);
    int end[2][VOICES]={{0}},release[128]={0},row=0;
    for (int i=0; i<total; i++) {
        Note a=attacks[i];
        assert(a.at>=release[a.key]);
        release[a.key]=a.at+a.length;
        if (a.at>=begin[row+1]) row++;
        int tick=a.at-begin[row], step=tick/TICKS,t=a.track;
        int id=s.chain[s.order[row][t]][step/STEPS];
        assert(id>=0 && a.at+a.length<=begin[row+1]);
        // Oldest free lane, leaving time for the jack to die away.
        int lane=EMPTY;
        Step *cell=s.phrase[id][step%STEPS];
        for (int k=0; k<VOICES; k++)
            if (cell[k].note==EMPTY && end[t][k]<=a.at && (lane==EMPTY || end[t][k]<end[t][lane])) lane=k;
        assert(lane!=EMPTY);
        end[t][lane]=a.at+a.length;
        int slot=t+(a.group==-27 ? 4 : a.group<0 ? 2 : 0);
        cell[lane]=make_step(a.key,slot,90,GATE,a.length,tick%TICKS);
        fprintf(f,"%d %d %d %d %d %d %d %d %d\n",row,tick,t,lane,a.key,slot,a.length,a.group,a.head);
    }
    assert(!fclose(f) && song_save(&s,"build/rameau.tfly"));
    printf("%d heads, %d notes, %d attacks\n",heads,count,total);
}

int main(void) {
    opening();
    measured();
    layout();
    realize();
    write_score();
}
