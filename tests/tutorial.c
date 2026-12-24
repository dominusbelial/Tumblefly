// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <stdlib.h>
#include <time.h>
#include <math.h>
#include <string.h>

static Engine e, old;
static Bank bank;
static Song song;
enum { LETTERS=12, MAX=180*RATE };
#ifndef TUTORIAL_PATH
#define TUTORIAL_PATH "app/songs/tutorial.tfly"
#endif
static float audio[2*MAX];
static int begin[LETTERS+2], kinds[TYPES], sources[SOURCES], filters[FILTERS];
static int notes[LETTERS][TRACKS], fx[EFFECTS], rules[CONDITIONS], rolls[3];
static int latch, gestures, lanes, routes, rows, transitions, roles, arp, chords, loop_frames;
static double energy[LETTERS][TRACKS], reduction;
static bool observe, varied, scoped;

// Called after condition, jitter and ratchet scheduling, on an actual attack.
void tutorial_attack(const Engine *a, int t, int effect, StepRule r, int hit) {
    if (!observe || a!=&e || (a->bus.active.mute&(1<<t)) ||
        (a->bus.active.solo && !(a->bus.active.solo&(1<<t)))) return;
    if (effect!=TEMPO || !a->arranged) fx[effect]++;
    rules[r.condition]++;
    if (hit) rolls[r.ramp]++;
}

static void start(int phrase) {
    engine_init(&e,&song,&bank);
    engine_init(&old,&song,&bank);
    e.outgoing=&old;
    engine_play(&e,0,1,phrase);
}

static void count(int n, uint64_t before) {
    int i=e.letter;
    const Song *s=&e.song;
    if (i && !begin[i]) {
        begin[i]=n;
        assert(e.row==s->arrangement.scene[i].row && !e.chain_row);
        int exit=s->arrangement.scene[i-1].transition;
        assert((exit==SCENE_FADE)==!!e.fade_units);
        transitions|=1<<exit;
    }
    assert(e.row<14);
    rows|=1<<e.row;
    if (e.chord>=0) chords|=1<<e.chord;
    Performance p=e.bus.active;
    if (i==7) gestures|=p.flags | (!!p.sweep<<3) | (!!p.solo<<4) | (!!p.mute<<5) | (!!e.bus.length<<6);
    if (i==4 && e.song_step==190) assert(p.flags&TAPE_STOP);
    reduction=fmax(reduction,e.bus.master.comp.reduction);
    assert(!e.bus.master.reduction);
    for (int t=0; t<TRACKS; t++) {
        if (!track_enabled(s,t) || (p.mute&(1<<t)) || (p.solo && !(p.solo&(1<<t)))) continue;
        int source=s->source[t].param[SOURCE_TYPE];
        if (e.pad[t].playback) lanes|=1<<t;
        if (e.tempo_clock>STEP_UNITS) {
            float x=e.stem[t][0], y=e.stem[t][1];
            energy[i][t]+=x*x+y*y;
            if (source==LOOP && (x || y)) loop_frames++;
        }
        if (before==e.serial) continue;
        for (int k=0; k<VOICES; k++) {
            Voice *v=&e.voice[t][k];
            if (!v->stage || v->serial<=before || !v->level) continue;
            kinds[v->patch.param[TYPE]]++;
            filters[v->patch.param[FILTER_TYPE]]++;
            sources[source]++;
            notes[i][t]++;
            if (i==6 && t==4 && e.song_step>0 && e.song_step<16) latch++;
            roles|=1<<s->harmony[t].role;
            if (e.arpeggios&(1<<t)) arp|=1<<s->arpeg[t].mode;
        }
    }
    if (!(n%CONTROL)) for (int j=0; j<MODS; j++) {
        const int *m=s->mod[j];
        if (track_enabled(s,m[TARGET]) && fabsf(e.input[m[FROM]])>.001 &&
            fabsf(e.mod[m[TARGET]][m[DEST]])>.0001) routes|=1<<j;
    }
}

// BS.1770 stereo K weighting at 48 kHz, 400 ms blocks with 75% overlap.
typedef struct { double a,b,c,d; } State;
static double stage(State *s, double x, double a, double b, double c, double d, double f) {
    double y=x*a+s->a*b+s->b*c-s->c*d-s->d*f;
    *s=(State){x,s->a,y,s->c};
    return y;
}

static double lufs(int first, int last) {
    State shelf[2]={0}, roll[2]={0};
    enum { HOP=RATE/10 };
    double hop[MAX/HOP+1]={0};
    int length=last-first;
    for (int i=0; i<length; i++) for (int c=0; c<2; c++) {
        double x=stage(shelf+c,audio[2*(first+i)+c],1.53512485958697,-2.69169618940638,
                       1.19839281085285,-1.69065929318241,.73248077421585);
        double y=stage(roll+c,x,1,-2,1,-1.99004745483398,.99007225036621);
        hop[i/HOP]+=y*y;
    }
    double gate=pow(10,(-70+.691)/10), mean=0;
    for (int pass=0; pass<2; pass++) {
        double sum=0;
        int n=0;
        for (int j=3; j<length/HOP; j++) {
            double power=(hop[j]+hop[j-1]+hop[j-2]+hop[j-3])/(4*HOP);
            if (power>=gate) { sum+=power; n++; }
        }
        if (!n) return -INFINITY;
        mean=sum/n;
        gate=fmax(gate,mean/10);
    }
    return -.691+10*log10(mean);
}

// Three fractional phases plus the original sample, Blackman-windowed
// sinc. Carry the interpolation window across scene boundaries.
static void measure(const char *name, int first, int last) {
    enum { HALF=16 };
    double h[3][2*HALF], peak=0, tp=0;
    const double pi=acos(-1);
    for (int phase=0; phase<3; phase++) for (int k=0; k<2*HALF; k++) {
        double x=k-HALF+1-.25*(phase+1), w=pi*x/HALF;
        h[phase][k]=sin(pi*x)/(pi*x)*(.42+.5*cos(w)+.08*cos(2*w));
    }
    for (int i=2*first; i<2*last; i++) {
        assert(isfinite(audio[i]));
        peak=fmax(peak,fabs(audio[i]));
        for (int j=0; j<3; j++) {
            double x=0;
            for (int k=0; k<2*HALF; k++) {
                int at=i+2*(k-HALF+1);
                if ((unsigned)at<2u*begin[LETTERS+1]) x+=h[j][k]*audio[at];
            }
            tp=fmax(tp,fabs(x));
        }
    }
    tp=fmax(tp,peak);
    printf("%s %.3fs %.2f LUFS %.2f dBFS %.2f dBTP\n",name,first/(double)RATE,lufs(first,last),
           20*log10(peak),20*log10(tp));
    if (varied) assert(fabs(lufs(first,last)+9.01)<=(scoped ? 1.5 : 2));
    assert(tp<=pow(10,-1./20));
}

static void check_grid(void) {
    int uses[PHRASES]={0}, links=0, unique=0, shared=0;
    printf("Rows %04x, chains per track",rows);
    assert(rows==0x3fff && song_bars(&song)==92);
    for (int t=0; t<8; t++) {
        int n=0;
        bool used[CHAINS]={0};
        for (int r=0; r<14; r++) {
            int c=song.order[r][t];
            if (c==EMPTY || used[c]) continue;
            assert(c/16==t);
            used[c]=true;
            n++;
            for (int j=0; j<16; j++) {
                int p=song.chain[c][j];
                if (p==EMPTY) continue;
                assert(p/16==t);
                uses[p]++;
                links++;
            }
        }
        assert(n>=2);
        printf(" %d",n);
    }
    for (int p=0; p<PHRASES; p++) {
        unique+=!!uses[p];
        shared+=uses[p]>1;
    }
    assert(shared>=8);
    printf(", %d links, %d phrases, %d repeated, %d reused links\n",links,unique,shared,links-unique);
    song.arrangement.length=0;
    start(EMPTY);
    int seen=0;
    for (int n=0; n<MAX && !(seen && !e.row); n+=256) {
        float block[512];
        engine_render(&e,block,256);
        if (e.row) seen|=1<<e.row;
    }
    assert(seen==0x3ffe);
}

// Fork the running mixer just before a gesture. Both branches share the
// immutable bank, and neither interval contains a fade or a scene change.
static void bypass(int step, int length, int kind) {
    enum { SIXTEENTH=RATE*15/128 };
    static Engine copy;
    float a[512], b[512];
    for (int left=step*SIXTEENTH-e.frame; left>0; left-=256)
        engine_render(&e,a,left>256 ? 256 : left);
    copy=e;
    Automation *pass=&copy.song.automation;
    if (kind==0) copy.song.fx[PUMP_ON]=0;
    else if (kind==1) copy.song.bus[DELAY_MIX]=0;
    else if (kind==2) pass->lane[2].count=0;
    else {
        int i=0;
        while (i<pass->count && pass->move[i].step!=step) i++;
        assert(i<pass->count);
        if (pass->move[i].fx.flags==THROW) pass->move[i].fx.flags=0; // keep the simultaneous sweep
        else pass->move[i].fx=(Performance){0};
    }
    double diff=0;
    for (int left=length*SIXTEENTH; left>0; left-=256) {
        int n=left>256 ? 256 : left;
        engine_render(&e,a,n);
        engine_render(&copy,b,n);
        for (int j=0; j<2*n; j++) diff+=fabs(a[j]-b[j]);
    }
    assert(diff>1);
}

static void comparisons(void) {
    song.arrangement.order[0]=7;
    start(EMPTY);
    bypass(0,16,0);
    bypass(16,16,1);
    bypass(64,16,2);
    const int moves[][2]={{144,12},{184,9},{196,8},{208,4},{220,4},{232,8},{252,4}};
    const int event[]={1,4,6,8,10,12,14};
    for (int j=0; j<7; j++) {
        int step=song.automation.move[event[j]].step, length=moves[j][1];
        if (!varied) assert(step==moves[j][0]);
        if (j<6 && step+length>song.automation.move[event[j+1]].step)
            length=song.automation.move[event[j+1]].step-step;
        bypass(step,length,3);
    }
    song.arrangement.order[0]=0;
    puts("Audio differences for Pump, delay return, T3 pad and all seven H gestures");
}

static void extras(void) {
    int fill=rules[ON_FILL], tempo=fx[TEMPO];
    assert(!fill && !tempo);
    float block[512];
    start(EMPTY);
    observe=e.fill=true;
    for (int i=0; i<360; i++) engine_render(&e,block,256);
    assert(rules[ON_FILL]==4);
    start(0x14);
    engine_render(&e,block,256);
    assert(e.bpm==128);
    for (int i=0; i<180; i++) engine_render(&e,block,256);
    assert(e.bpm==130 && fx[TEMPO]==2);
    observe=false;
    // Isolate the break and compare both tanks to the dry reference.
    song.arrangement.order[0]=5;
    static float pass[3][2*RATE*2];
    for (int j=0; j<3; j++) {
        song.fx[REVERB]=j==1 ? ROOM : HALL;
        if (j==2) song.bus[ROOM_MIX]=0;
        start(EMPTY);
        engine_render(&e,pass[j],2*RATE);
        for (int k=0; k<j; k++) assert(memcmp(pass[k],pass[j],sizeof pass[j]));
    }
    puts("Held Fill x4, phrase tempo 128/130, Hall vs Room vs dry passed");
}

int main(int argc, char **argv) {
    char err[128];
    assert(song_load(&song,TUTORIAL_PATH,err,sizeof err));
    assert(!song_needs_pack(&song) && bank_load(&bank,"app/samples",&song));
    varied=argc>=2;
    scoped=argc==3;
    if (varied) {
        static Song original;
        original=song;
        Variation v={.seed=atoi(argv[1]),.groups=V_DEFAULT,.amount=V_MEDIUM};
        if (scoped) {
            if (!strcmp(argv[2],"track")) { v.scope=VS_TRACK; v.id=2; }
            else if (!strcmp(argv[2],"scene")) { v.scope=VS_SCENE; v.id=6; }
            else if (!strcmp(argv[2],"sound")) { v.scope=VS_SOUND; v.id=0x10; }
            else { assert(!strcmp(argv[2],"phrase")); v.scope=VS_PHRASE; v.id=0x10; }
        }
        song_variation(&original,&song,v,NULL);
        assert(song_hash(&song)!=song_hash(&original));
    }
    Plan plan;
    assert(export_plan(&song,0,&plan) && plan.frames<=MAX && plan.frames>=150*RATE);
    assert(song.arrangement.length==LETTERS && plan.bars==92 && plan.music==8264739);
    assert(song.arrangement.scene[7].state.source[4].memory.count==32);
    assert(song.fx[REVERB]==HALL && song.fx[PING_PONG] && song.fx[PUMP_ON] && song.fx[PUMP_MASK]==68);
    assert(song.fx[LIMITER] && song.fx[COMP_ON] && song.fx[GLUE] && song.fx[WARMTH]);
    assert(song.lfo[0][SYNC_STEPS] && song.lfo[1][SYNC_STEPS]);
    assert(song.arrangement.scene[6].state.arpeg[4].latch && song.arrangement.scene[8].state.tuning.id==JUST_MINOR);
    begin[LETTERS]=plan.music; begin[LETTERS+1]=plan.frames;
    static Engine twin, other;
    start(EMPTY);
    engine_init(&twin,&song,&bank);
    engine_init(&other,&song,&bank);
    twin.outgoing=&other;
    engine_play(&twin,0,0,EMPTY);
    observe=true;
    clock_t timer=clock();
    for (unsigned i=0; i<plan.frames; i++) {
        float check[2];
        if (i==plan.music) { engine_tail(&e); engine_tail(&twin); }
        uint64_t serial=e.serial;
        engine_render(&e,audio+2*i,1);
        if (!varied) {
            engine_render(&twin,check,1);
            assert(!memcmp(audio+2*i,check,sizeof check) && !memcmp(e.stem,twin.stem,sizeof e.stem));
        }
        if (i<plan.music) count(i,serial);
        for (int t=0; t<TRACKS; t++) for (int c=0; c<2; c++)
            assert(isfinite(e.stem[t][c]) && fabsf(e.stem[t][c])<1);
        if (plan.frames-i<=RATE/5) for (int c=0; c<2; c++)
            audio[2*i+c]*=(plan.frames-i-1)/(float)(RATE/5);
    }
    observe=false;
    if (varied) printf("Seed %s single-frame render with probes %.3f%% core\n",argv[1],
                       100.*(clock()-timer)/CLOCKS_PER_SEC*RATE/plan.frames);
    else for (int i=0; i<=LETTERS; i++) {
        char label[]={'A'+i,0};
        measure(i==LETTERS ? "Tail" : label,begin[i],begin[i+1]);
    }
    measure("Master",0,plan.frames);
#ifdef TUTORIAL_WIDE
    // TUTORIAL 4: same music, stereo mix. Wide but mono-safe for the Brick's speaker.
    double sl=0, sr=0, slr=0, mid=0, side=0;
    for (unsigned i=0; i<plan.frames; i++) {
        double l=audio[2*i], r=audio[2*i+1];
        sl+=l*l; sr+=r*r; slr+=l*r; mid+=(l+r)*(l+r); side+=(l-r)*(l-r);
    }
    double width=10*log10(side/mid), corr=slr/sqrt(sl*sr), fold=10*log10(mid/4/((sl+sr)/2));
    printf("Stereo side/mid %.1f dB, correlation %.3f, mono fold %.2f dB\n",width,corr,fold);
    assert(width>-24 && width<-12 && corr>.5 && fold>-1);
#endif
    printf("Peak gain reduction %.2f dB, LOOP %d frames\n",-20*log10(1-reduction),loop_frames);
    const int parts[]={3,0xa3,0x2f,0xb7,0xa7,0xf8,0x7f,0x3f,0x68,0x32,0x7f,3};
    sources[LOOP]=loop_frames;
    for (int i=0; i<LETTERS; i++) {
        printf("%c",'A'+i);
        for (int t=0; t<TRACKS; t++) {
            printf(" %d",notes[i][t]);
            if (parts[i]&(1<<t)) assert(energy[i][t]>.01 && (notes[i][t] || (i==3 && t==7)));
        }
        puts("");
    }
    const int *table[]={kinds,sources,filters,fx,rules,rolls};
    int lengths[]={TYPES,SOURCES,FILTERS,EFFECTS,CONDITIONS,3};
    const char *name[]={"kinds","sources","filters","effects","rules","rolls"};
    for (int j=0; j<6; j++) {
        printf("%s",name[j]);
        for (int k=0; k<lengths[j]; k++) {
            printf(" %d",table[j][k]);
            // BATTLE and later tools are newer than the lesson and have their own songs.
            assert(table[j][k] || (j==1 && k>=BATTLE) || (j==3 && k==TEMPO) || (j==4 && k==ON_FILL));
        }
        puts("");
    }
    printf("Gestures %x lanes %x routes %x exits %x roles %x arp %x chords %x\n",
           gestures,lanes,routes,transitions,roles,arp,chords);
    assert(latch==7 && reduction>0 && gestures==127 && lanes==0xb4 && routes==255 && transitions==7 &&
           roles==15 && arp==((1<<ARPEG_UP_DOWN)|(1<<ARPEG_DOWN)) && chords==15);
    comparisons();
    extras();
    check_grid();
    bank_free(&bank);
}
