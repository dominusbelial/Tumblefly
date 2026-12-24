// SPDX-License-Identifier: GPL-3.0-or-later
// BATTLE: the event list, exact timing from everywhere in a song, gaps,
// place, accent, and the numbers of a finished song.
//   battle-test app/songs/battle.tfly          checks and measures
//   battle-test --measure any.tfly             measures only
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX=66*RATE, HOP=RATE/10, NOTES=20000, KEPT=4096 };
static float audio[2*MAX];
#include "tutorial_meter.h"

typedef struct { uint64_t frame, clock; Step step; int track, stream; } Heard;
static Song song, loaded, plain;
static Engine e, other;
static Heard heard[NOTES], first[NOTES];
static int notes;
static const Engine *watched=&e;

void __real_generate_note(Engine *, int, Step, int);
void __wrap_generate_note(Engine *a, int t, Step note, int stream) {
    if (a==watched && a->generator[t].scene.type==BATTLE) {
        assert(notes<NOTES);
        heard[notes++]=(Heard){a->frame,a->tempo_clock,note,t,stream};
    }
    __real_generate_note(a,t,note,stream);
}

static void run(Engine *a, int frames, int block, float *out) {
    float buf[2*1024];
    while (frames) {
        int n=frames<block ? frames : block;
        engine_render(a,out ? out : buf,n);
        if (out) out+=2*n;
        else for (int i=0; i<2*n; i++) assert(isfinite(buf[i]));
        frames-=n;
    }
}

static void begin(const Song *s, int row, int slot) {
    notes=0;
    engine_init(&e,s,NULL);
    engine_play_slot(&e,row,0,EMPTY,slot);
}

// Notes that a later start must repeat, seen from its own first sample.
static void same_from(const Heard *a, int n, double offset, const char *what) {
    int i=0, checked=0;
    while (i<n && a[i].frame+1<offset) i++;
    for (int j=0; j<notes && i<n; j++,i++) {
        double apart=heard[j].frame+offset-a[i].frame;
        if (fabs(apart)>1.01 || heard[j].step.note!=a[i].step.note || heard[j].step.level!=a[i].step.level ||
            heard[j].track!=a[i].track || heard[j].stream!=a[i].stream)
            printf("%s: note %d of %d is %.1f frames off, track %d/%d, note %d/%d\n",what,j,notes,apart,
                   heard[j].track,a[i].track,heard[j].step.note,a[i].step.note), abort();
        checked++;
    }
    assert(checked && checked>=notes-1);
}

static int *solo(int kinds) {
    song_init(&plain);
    plain.battle=song.battle;
    plain.enabled=1;
    plain.seed=739;
    int *p=plain.source[0].param;
    p[SOURCE_TYPE]=BATTLE;
    for (int k=0; k<BATTLE_KINDS; k++) p[HEAR_KIND+k]=(kinds>>k)&1;
    p[FIGHT_END]=FIGHT_STOP;
    return p;
}

static void timing(void) {
    // Free notes in real seconds sit on their events, through any tempo.
    int *p=solo(1<<MISSILE_LAUNCH|1<<BLAST_LARGE|1<<GATE_JUMP);
    p[FIGHT_SNAP]=0; p[FIGHT_GAP]=1; p[FIGHT_GRID]=GRID_32;
    for (int i=0; i<3; i++) {
        SongScene *c=&plain.arrangement.scene[scene_add(&plain,0)];
        c->bars=8+i;
        c->state.bpm=(int[]){133,90,211}[i];
        c->ramp=i==2 ? 4 : 0;
    }
    begin(&plain,0,0);
    run(&e,45*RATE,509,NULL);
    int found=0, wanted=0;
    for (int i=0; i<song.battle.count; i++) {
        const BattleEvent *v=song.battle.event+i;
        if (v->time>=44000 || !p[HEAR_KIND+v->kind]) continue;
        wanted++;
        for (int j=0; j<notes; j++)
            if (fabs(heard[j].frame-(v->time+.25)*48)<=8) { found++; break; }
    }
    printf("Real seconds through 133, 90 and a ramp to 211 BPM: %d of %d free events on time\n",found,wanted);
    assert(found>=wanted-2 && wanted>15);

    // Snapped notes sit on grid lines, whatever the tempo does.
    for (int grid=0; grid<FIGHT_GRIDS; grid++) for (int mode=0; mode<2; mode++) {
        p=solo((1<<BATTLE_KINDS)-1);
        p[FIGHT_GRID]=grid; p[FIGHT_GAP]=1; p[FIGHT_CLOCK]=mode;
        plain.bpm=97;
        const int units[]={4*STEP_UNITS,2*STEP_UNITS,4*STEP_UNITS/3,STEP_UNITS,2*STEP_UNITS/3,STEP_UNITS/2};
        begin(&plain,0,0);
        run(&e,30*RATE,256,NULL);
        assert(notes>10);
        for (int j=0; j<notes; j++) {
            assert(heard[j].clock%units[grid]<97);
            if (j) assert(heard[j].frame-heard[j-1].frame>=(unsigned)units[grid]/97-1);
        }
    }

    // Battle time that follows the tempo: another tempo, the same beats.
    p=solo(1<<SHOT_BURST|1<<BLAST_LARGE);
    p[FIGHT_CLOCK]=FIGHT_TEMPO;
    plain.bpm=80;
    begin(&plain,0,0);
    run(&e,60*RATE,256,NULL);
    int n=notes;
    memcpy(first,heard,n*sizeof *heard);
    plain.bpm=160;
    begin(&plain,0,0);
    run(&e,30*RATE,256,NULL);
    assert(n>30 && abs(n-notes)<=1);
    for (int i=0; i<notes && i<n; i++)
        assert(heard[i].clock/TICK_UNITS==first[i].clock/TICK_UNITS && heard[i].step.note==first[i].step.note);
    puts("Six grids in both clocks, smallest gap and double tempo passed");
}

static void middle(void) {
    // Every scene of the example, started directly, then every order row.
    begin(&song,0,0);
    run(&e,60*RATE,256,NULL);
    int n=notes;
    memcpy(first,heard,n*sizeof *heard);
    uint64_t start=0;
    for (int slot=0; slot<song.arrangement.length; slot++) {
        begin(&song,0,slot);
        run(&e,6*RATE,(int[]){1,64,509}[slot%3],NULL);
        if (notes>8) same_from(first,n,start,"scene");
        start+=song.arrangement.scene[song.arrangement.order[slot]].bars*4*RATE*60/song.bpm;
    }
    int *p=solo((1<<BATTLE_KINDS)-1);
    p[FIGHT_SNAP]=50;
    plain.feel[0].swing=30;
    plain.bpm=127;
    for (int i=0; i<8; i++) plain.order[i][0]=0;
    for (int i=0; i<2; i++) plain.chain[0][i]=0;
    double row=32.*STEP_UNITS/plain.bpm;
    begin(&plain,0,0);
    run(&e,50*RATE,256,NULL);
    n=notes;
    memcpy(first,heard,n*sizeof *heard);
    for (int i=1; i<6; i++) {
        begin(&plain,i,0);
        run(&e,4*RATE,300,NULL);
        same_from(first,n,i*row,"row");
    }
    // The order comes round after eight rows and the battle with it.
    begin(&plain,0,0);
    run(&e,(int)(8*row)+1,256,NULL);
    int one=notes;
    run(&e,(int)(6*row),256,NULL);
    int more=notes-one;
    memmove(heard,heard+one,more*sizeof *heard);
    notes=more;
    same_from(first,n,-8*row,"loop");
    // A generator song without an order runs on and repeats the list.
    p=solo(1<<BLAST_LARGE|1<<STATION_LOST);
    p[FIGHT_END]=FIGHT_REPEAT;
    begin(&plain,0,0);
    run(&e,125*RATE,1000,NULL);
    int twice=notes;
    p[FIGHT_END]=FIGHT_STOP;
    begin(&plain,0,0);
    run(&e,125*RATE,1000,NULL);
    assert(notes && twice==2*notes && e.generator[0].scene.fight.over);
    puts("Starts in the middle, the order loop, repeat and stop passed");
}

static void place_and_accent(void) {
    // Notes follow the picture, blows stay in the centre.
    int *p=solo((1<<BATTLE_KINDS)-1);
    p[FIGHT_GAP]=1; p[FIGHT_WIDTH]=100;
    begin(&plain,0,0);
    int left=0, right=0, big=0;
    for (int i=0; i<60*RATE/64; i++) {
        int before=notes;
        run(&e,64,64,NULL);
        if (notes==before) continue;
        const BattleEvent *v=song.battle.event+e.generator[0].scene.fight.last;
        int pan=(heard[notes-1].stream-PLACED)/128-100;
        if (big_blow(v->kind)) { assert(!pan); big++; }
        else {
            assert(abs(pan-(v->side-64)*100/63)<=1);
            if (pan<-30) left++;
            if (pan>30) right++;
        }
    }
    assert(left>10 && right>10 && big>5);
    // The accent moves the other tracks only, and nothing while it is zero.
    p=solo(1<<BLAST_LARGE);
    plain.enabled=3;
    plain.source[1]=default_source;
    plain.source[1].param[SOURCE_TYPE]=PENDULUMS;
    float deepest=1;
    double level[2]={0};
    begin(&plain,0,0);
    engine_init(&other,&plain,NULL);
    other.song.source[0].param[FIGHT_ACCENT]=100;
    engine_play(&other,0,0,EMPTY);
    for (int i=0; i<40*RATE/64; i++) {
        run(&e,64,64,NULL);
        run(&other,64,64,NULL);
        assert(e.stem[0][0]==other.stem[0][0] && e.stem[0][1]==other.stem[0][1]);
        assert(!e.bus.accent);
        if (!other.bus.accent) assert(!memcmp(e.stem[1],other.stem[1],sizeof e.stem[1]));
        if (1-other.bus.accent<deepest) deepest=1-other.bus.accent;
        level[0]+=fabsf(e.stem[1][0]); level[1]+=fabsf(other.stem[1][0]);
    }
    assert(deepest<.35f && deepest>0 && level[1]<level[0]);
    printf("Side to pan, centred blows (%d), accent down to %.2f on the other track passed\n",big,deepest);
}

static bool refused(const char *text) {
    FILE *f=fopen("build/bad-battle.tfly","w");
    assert(f);
    fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n%s\nend\n",text);
    assert(!fclose(f));
    char error[96];
    bool ok=song_load(&loaded,"build/bad-battle.tfly",error,sizeof error);
    remove("build/bad-battle.tfly");
    return !ok;
}

static void format(void) {
    char error[96];
    assert(!refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 00000001407f"));
    assert(loaded.battle.count==1 && loaded.battle.event[0].kind==0 && loaded.battle.id);
    assert(refused("#tf-fight 1 1000 120"));                              // events missing
    assert(refused("#tf-fight-hits 0 000000014040"));                     // no header
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 1 000000014040")); // wrong index
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 000000014040 000000014040")); // too many
    assert(refused("#tf-fight 2 1000 120\n#tf-fight-hits 0 000200014040 000100014040")); // unsorted
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 003e80014040")); // after the end
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 000009014040")); // unknown kind
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 000000004040")); // no strength
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 000000018040")); // side out of range
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 00000001404")); // short
    assert(refused("#tf-fight 1 1000 120\n#tf-fight-hits 0 0000000140G0")); // not hex
    assert(refused("#tf-fight 4097 1000 120") && refused("#tf-fight 1 999 120") && refused("#tf-fight 1 1000 39"));
    assert(refused("#tf-fight 1 1000 120\n#tf-fight 1 1000 120\n#tf-fight-hits 0 000000014040"));

    // The fullest list still fits in 64 KB, and a round trip changes nothing.
    solo(1);
    Battle *b=&plain.battle;
    *b=(Battle){.count=BATTLE_EVENTS,.length=BATTLE_LONGEST,.bpm=300};
    for (int i=0; i<BATTLE_EVENTS; i++)
        b->event[i]=(BattleEvent){(uint32_t)i*255,i%BATTLE_KINDS,1+i%127,i%128,(i*7)%128};
    b->id=1;
    assert(song_save(&plain,"build/full-battle.tfly") && song_load(&loaded,"build/full-battle.tfly",error,sizeof error));
    FILE *f=fopen("build/full-battle.tfly","r");
    char line[512];
    int bytes=0, longest=0;
    while (fgets(line,sizeof line,f)) if (!strncmp(line,"#tf-fight",9)) {
        int n=strlen(line);
        bytes+=n;
        if (n>longest) longest=n;
    }
    fclose(f);
    remove("build/full-battle.tfly");
    loaded.battle.id=1;
    assert(!memcmp(&loaded,&plain,sizeof loaded) && bytes<=65536 && longest<=255);
    // Played at once from anywhere without trouble, all at one instant too.
    for (int i=0; i<BATTLE_EVENTS; i++) b->event[i].time=500;
    b->length=1000;
    int *p=plain.source[0].param;
    p[FIGHT_END]=FIGHT_REPEAT; p[FIGHT_GRID]=GRID_32; p[FIGHT_GAP]=1;
    begin(&plain,0,0);
    run(&e,5*RATE,256,NULL);
    assert(notes>=4 && notes<=6);
    printf("Event list: %d events in %d bytes, 14 damaged lists refused\n",BATTLE_EVENTS,bytes);
}

static void silent(void) {
    solo((1<<BATTLE_KINDS)-1);
    plain.battle=(Battle){0};
    begin(&plain,0,0);
    for (int i=0; i<5*RATE/64; i++) {
        float out[128];
        engine_render(&e,out,64);
        for (int j=0; j<128; j++) assert(!out[j]);
    }
    assert(!notes && !e.input[battle_base(0)] && !e.input[battle_base(0)+1]);
}

static int differ(int n) {
    int count=0;
    for (int i=0; i<n && i<notes; i++) count+=heard[i].step.note!=first[i].step.note;
    return count;
}

static void playing(void) {
    // One seed, one figure. Another seed, other notes at the same moments.
    solo(1<<SHOT_BURST);
    begin(&plain,0,0); run(&e,30*RATE,256,NULL);
    int n=notes;
    memcpy(first,heard,sizeof first);
    begin(&plain,0,0); run(&e,30*RATE,509,NULL);
    assert(n>30 && n==notes && !memcmp(first,heard,n*sizeof *first));
    plain.seed++;
    begin(&plain,0,0); run(&e,30*RATE,256,NULL);
    assert(n==notes && differ(n)>n/4);
    for (int i=0; i<n; i++) assert(heard[i].frame==first[i].frame && heard[i].step.level==first[i].step.level);
    plain.seed--;

    // A flick throws one centred blow on the next line, once for each flick.
    solo(0);
    begin(&plain,0,0);
    run(&e,RATE,256,NULL);
    assert(!notes);
    e.pads_active=true;
    for (int i=0; i<2; i++) {
        e.pad[0].live=pad_set(PAD_STEER,1,60);
        run(&e,RATE,256,NULL);
        assert(notes==i+1 && heard[i].step.level>90 && (heard[i].stream-PLACED)/128==100);
        assert(heard[i].clock%STEP_UNITS<(unsigned)plain.bpm && e.generator[0].scene.fight.flash[BLAST_LARGE]==0);
        e.pad[0].live=0;
        run(&e,RATE,256,NULL);
    }
    // Left and right move the fire, not the figure.
    solo(1<<SHOT_BURST);
    begin(&plain,0,0);
    e.pads_active=true;
    e.pad[0].live=pad_set(PAD_STEER,0,PAD_RANGE);
    run(&e,30*RATE,256,NULL);
    double shift=0;
    for (int i=0; i<n; i++) shift+=(heard[i].stream-first[i].stream)/128;
    assert(n==notes && !differ(n) && shift/n>30);

    // A muted, unsoloed or disabled track must not duck the others.
    int *p=solo((1<<BATTLE_KINDS)-1);
    p[FIGHT_ACCENT]=100;
    plain.enabled=3;
    for (int mode=0; mode<4; mode++) {
        begin(&plain,0,0);
        if (mode==1) e.bus.live.mute=1;
        if (mode==2) e.bus.live.solo=2;
        if (mode==3) { e.song.enabled=2; engine_tracks(&e); }
        float deepest=0;
        for (int i=0; i<40*RATE/64; i++) { run(&e,64,64,NULL); deepest=fmaxf(deepest,e.bus.accent); }
        assert(mode ? !deepest : deepest>.4f);
        assert(mode<3 || (!notes && !e.generator[0].scene.type));
    }
    printf("Seeds, both stick actions, mute, solo and a disabled track passed\n");
}

static void numbers(const char *path) {
    char error[96];
    if (!song_load(&song,path,error,sizeof error)) { fprintf(stderr,"%s\n",error); exit(1); }
    int length=60*RATE;
    begin(&song,0,0);
    double quiet[TRACKS]={0};
    int tracks=0;
    for (int t=0; t<TRACKS; t++) tracks|=(track_enabled(&song,t) && song.source[t].param[SOURCE_TYPE]==BATTLE)<<t;
    float peak[TRACKS]={0};
    int windows=0, still=0;
    float master=0;
    memset(audio,0,sizeof audio);
    for (int i=0; i<length; i+=64) {
        engine_render(&e,audio+2*i,64);
        for (int j=0; j<128; j++) master=fmaxf(master,fabsf(audio[2*i+j]));
        for (int t=0; t<TRACKS; t++) peak[t]=fmaxf(peak[t],e.peak[t]);
        if ((i/64+1)%38) continue;
        windows++; // About 50 ms
        still+=master<.001f;
        master=0;
        for (int t=0; t<TRACKS; t++) { quiet[t]+=peak[t]<.001f; peak[t]=0; }
        memset(e.peak,0,sizeof e.peak);
    }
    // Two-pole Butterworth above 300 Hz for the side and the mid signal.
    double k=tan(acos(-1)*300/RATE), q=1/(1+sqrt(2)*k+k*k), z[2][4]={{0}}, power[2]={0}, sum=0, fold=0;
    for (int i=0; i<length; i++) {
        double l=audio[2*i], r=audio[2*i+1], in[2]={(l+r)/2,(l-r)/2};
        sum+=(l*l+r*r)/2; fold+=in[0]*in[0];
        for (int c=0; c<2; c++) {
            double *s=z[c], y=q*(in[c]-2*s[0]+s[1])-2*(k*k-1)*q*s[2]-(1-sqrt(2)*k+k*k)*q*s[3];
            s[1]=s[0]; s[0]=in[c]; s[3]=s[2]; s[2]=y;
            power[c]+=y*y;
        }
    }
    printf("%s: %d events\n",path,song.battle.count);
    measure("  master",0,length);
    int busiest=0;
    for (int s=0; s<60; s++) {
        int n=0;
        for (int i=0; i<notes; i++) n+=heard[i].frame/RATE==(unsigned)s;
        if (n>busiest) busiest=n;
    }
    printf("  battle notes %d, %.1f a second, busiest second %d, all notes %.1f a second\n",notes,notes/60.,busiest,
           e.serial/60.);
    printf("  silent below -60 dBFS: master %.0f %%",100.*still/windows);
    for (int t=0; t<TRACKS; t++) if (tracks&(1<<t)) {
        int n=0;
        for (int i=0; i<notes; i++) n+=heard[i].track==t;
        printf(", T%d %.0f %% (%d notes)",t+1,100*quiet[t]/windows,n);
    }
    double width=10*log10(power[1]/power[0]), loss=10*log10(fold/sum);
    printf("\n  side/mid above 300 Hz %.1f dB, folded to mono %.2f dB\n",width,loss);
    assert(width<-3 && loss>-1.5 && busiest<=40);
}

int main(int argc, char **argv) {
    assert(argc>1);
    setvbuf(stdout,NULL,_IOLBF,0);
    if (argc>2 && !strcmp(argv[1],"--measure")) {
        for (int i=2; i<argc; i++) numbers(argv[i]);
        return 0;
    }
    char error[96];
    if (!song_load(&song,argv[1],error,sizeof error)) { fprintf(stderr,"%s\n",error); return 1; }
    assert(song.battle.count);
    calibration();
    silent();
    format();
    timing();
    middle();
    place_and_accent();
    playing();
    numbers(argv[1]);
    assert(!song_save(&song,"/") && song_hash(&song));
}
