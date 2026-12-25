// SPDX-License-Identifier: GPL-3.0-or-later
// Music for AllegianceCore: menu, hangar, patrol and battle. One melody for all four, and each of the
// nine note tools of TF75 to TF77 plays in one of them. Patrol (65) and battle (130) have the
// same length, chords and tune, so a game can fade from one to the other at any time.
// Each song also gives a list of notes for a second instrument, mixed in by tools/gamemusic_mix.c.
// Build: gcc -O3 -std=c11 -Wall -Wextra -ffp-contract=off -o build/gamemusic tools/gamemusic.c src/engine/*.c -lm
// Run:   build/gamemusic PACK_DIR OUT_DIR [menu|hangar|patrol|battle]. With - as PACK_DIR it only writes the songs.
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdlib.h>
#include <string.h>

enum { DRUMS_T, BASS_T, PAD_T, HIT_T, TUNE_T, ONE_T, TWO_T, THREE_T, PARTS=5, SECTION=8, MAX_BARS=64 };
static Song s;
static int bars, instruments;
static int64_t busy[TRACKS][VOICES];
static FILE *second;

typedef struct { int root, third; } Harm; // semitones above D
static Harm harm[MAX_BARS];
static const Harm theme[8]={{0,3},{8,4},{3,4},{10,4},{0,3},{8,4},{5,3},{7,4}};

static int tone(int bar, int i, int low) {
    Harm h=harm[bar%bars];
    int pc[3]={(62+h.root)%12,(62+h.root+h.third)%12,(62+h.root+7)%12};
    for (int n=low; ; n++) for (int k=0; k<3; k++) if (n%12==pc[k] && !i--) return n;
}
static int root(int bar, int low) {
    while (low%12!=(62+harm[bar%bars].root)%12) low++;
    return low;
}

// Pan and level belong to the sound, so each place gets its own copy.
static int sound(const char *name, int pan, int db) {
    for (int i=0; i<ALL_PRESETS; i++) if (!strcmp(name,preset[i].name)) {
        assert(instruments<INSTRUMENTS);
        Instrument *a=s.instrument+instruments;
        *a=preset_sound(i);
        a->param[PAN]=pan;
        a->param[TRIM]+=db;
        if (a->param[TRIM]>24) a->param[TRIM]=24;
        if (a->param[TRIM]<-12) a->param[TRIM]=-12;
        return instruments++;
    }
    fprintf(stderr,"No sound %s\n",name);
    exit(1);
}
static int *edit(int id) { return s.instrument[id].param; }
static void tone_shape(int id, int type, int hz, int res, int a, int d, int sustain, int release) {
    int *p=edit(id);
    p[FILTER_TYPE]=type; p[CUTOFF]=hz; p[RESONANCE]=res;
    p[ATTACK]=a; p[DECAY]=d; p[SUSTAIN]=sustain; p[RELEASE]=release;
}

static void put(int t, int step, int id, int note, int level, int length) {
    if (step<0 || step>=16*bars || level<1) return;
    assert(t<PARTS);
    Step (*p)[VOICES]=s.phrase[t*MAX_BARS+step/16];
    int pick=-1;
    for (int k=0; k<VOICES; k++)
        if (p[step%16][k].note==EMPTY && (pick<0 || busy[t][k]<busy[t][pick])) pick=k;
    if (pick<0) return;
    p[step%16][pick]=make_step(note,id,level>100 ? 100 : level,GATE,length*6,0);
    busy[t][pick]=step+length;
}

// A note for the second instrument: a voice 1 to 128, or a named shot.
static void also(int step, const char *voice, int note, int length, int level, int pan, int room) {
    fprintf(second,"%.5f %.5f %s %d %d %d %d\n",step*15.0/s.bpm,length*15.0/s.bpm,voice,note,level,pan,room);
}
static void voice(int step, int number, int note, int length, int level, int pan, int room) {
    char name[8];
    snprintf(name,sizeof name,"%03d",number);
    also(step,name,note,length,level,pan,room);
}

static const int tune[][3]={
    {0,62,6},{6,64,2},{8,69,8},      {16,67,6},{22,65,2},{24,62,8},
    {32,65,6},{38,67,2},{40,72,8},   {48,67,6},{54,65,2},{56,64,8},
    {64,62,6},{70,64,2},{72,69,8},   {80,70,6},{86,69,2},{88,65,8},
    {96,67,6},{102,69,2},{104,70,8}, {112,69,14}
};
// Bars from to to of the tune, times slower.
static void sing(int bar, int from, int to, int id, int octave, int level, int times) {
    for (size_t i=0; i<sizeof tune/sizeof *tune; i++) if (tune[i][0]>=16*from && tune[i][0]<16*to)
        put(TUNE_T,16*bar+times*(tune[i][0]-16*from),id,tune[i][1]+12*octave,level-(tune[i][0]%16==6 ? 10 : 0),times*tune[i][2]);
}

static int *tool(int t, int type, const char *name, int db, int follow) {
    int *p=s.source[t].param;
    p[SOURCE_TYPE]=type;
    p[PATCH_ID]=sound(name,0,db);
    s.harmony[t].follow=follow;
    return p;
}

static void begin(const char *title, int bpm, int n, int per_chord, int seed) {
    song_init(&s);
    snprintf(s.title,sizeof s.title,"%s",title);
    memset(busy,0,sizeof busy);
    instruments=0;
    s.bpm=bpm; s.root=62; s.scale=MINOR; s.seed=seed;
    s.enabled=TRACK_MASK;
    bars=n;
    for (int b=0; b<n; b++) harm[b]=theme[b/per_chord%8];
    s.output[BIT_DEPTH]=1;
    s.output[STEMS]=!!getenv("STEMS");
    s.fx[LIMITER]=1;
    for (int t=0; t<PARTS; t++) for (int b=0; b<n; b++) {
        s.order[b/SECTION][t]=t*SECTION+b/SECTION;
        s.chain[t*SECTION+b/SECTION][b%SECTION]=t*MAX_BARS+b;
    }
}

// Eight bars with the tools as they are set now.
static void section(int quiet) {
    int id=scene_add(&s,0), b=id*SECTION;
    assert(id>=0 && b+SECTION<=bars);
    SongScene *c=s.arrangement.scene+id;
    c->bars=SECTION; c->sounds=1; c->row=id; c->mute=quiet;
    Progression *p=&c->state.progression;
    *p=(Progression){0};
    for (int i=0; i<SECTION; i++) p->chord[p->count++]=(Chord){harm[b+i].root,harm[b+i].third==3 ? MIN : MAJ,1};
    s.arrangement.loop=0;
}

static void mix(const int volume[TRACKS], const int echo[TRACKS], const int room[TRACKS]) {
    memcpy(s.volume,volume,sizeof s.volume);
    for (int t=0; t<TRACKS; t++) { s.send[t][0]=echo[t]; s.send[t][1]=room[t]; }
}
static void hall(int size, int delay) {
    int *f=s.fx;
    f[PING_PONG]=1; f[REVERB]=HALL; f[HALL_SIZE]=size; f[PRE_DELAY]=delay; f[HALL_DAMP]=55;
    f[COMP_ON]=1; f[COMP_AMOUNT]=6; f[COMP_ATTACK]=10; f[COMP_RELEASE]=180; f[COMP_MAKEUP]=1;
    f[GLUE]=10; f[WARMTH]=80;
    // The tools wander slowly through the picture. Two share a path and pass each other.
    if (!s.mod[0][AMOUNT]) { s.lfo[0][SHAPE]=LFO_SINE; s.lfo[0][SYNC_STEPS]=64; }
    s.lfo[1][SHAPE]=LFO_SINE; s.lfo[1][SYNC_STEPS]=48;
    static const int path[3][2]={{1,55},{0,-60},{1,-50}};
    for (int i=0; i<3; i++) memcpy(s.mod[1+i],(int[]){path[i][0],ONE_T+i,MOD_PAN,path[i][1]},sizeof s.mod[0]);
}

// ---- Menu: far away, then the whole fleet, then far away again ---------------------------------

static void menu(void) {
    begin("ALDERAN MENU",65,32,1,1001);
    int boom=sound("808 kick",0,0), timp=sound("Timpani Soft",0,2), wash_l=sound("Rain crash",-55,2), wash_r=sound("Dusk crash",55,2);
    for (int b=0; b<32; b++) {
        int full=b>=16 && b<24;
        if (full || !(b%2)) put(DRUMS_T,16*b,boom,60,full ? 88 : b<8 ? 34 : b<16 ? 44+3*(b-8) : 40,8);
        if (full) { put(DRUMS_T,16*b,timp,root(b,33),76,12); if (b%4==3) for (int i=0; i<8; i++) put(DRUMS_T,16*b+8+i,timp,root(b,33),30+6*i,1); }
    }
    for (int i=0; i<8; i++) put(DRUMS_T,16*15+8+i,timp,root(15,33),26+7*i,1);
    for (int b=16; b<=24; b+=4) { put(DRUMS_T,16*b,wash_l,60,b==24 ? 60 : 78,16); put(DRUMS_T,16*b,wash_r,60,b==24 ? 60 : 78,16); }

    int low=sound("Deep bass",0,0), cello=sound("Cello dark",0,-1);
    edit(low)[ATTACK]=80; edit(low)[RELEASE]=300;
    for (int b=0; b<32; b++) {
        int full=b>=16 && b<24, r=root(b,33);
        put(BASS_T,16*b,low,r-(r>=38 ? 12 : 0),full ? 88 : b<8 ? 46 : 60,16);
        if (b>=8 && b<28) put(BASS_T,16*b,cello,r,full ? 78 : 44,16);
    }
    int low_l=sound("Violas",-45,3), low_r=sound("Violas",45,3), left=sound("Orch strings",-20,-3), right=sound("Orch strings",20,-3);
    int choir_l=sound("Evening",-30,0), choir_r=sound("Evening",30,0), mist_l=sound("Warm mist",-60,0), mist_r=sound("Warm mist",60,0);
    for (int b=0; b<32; b++) {
        int at=16*b, full=b>=16 && b<24;
        if (b<8 || b>=24) { put(PAD_T,at,mist_l,tone(b,0,50),44,16); put(PAD_T,at,mist_r,tone(b,1,50),44,16); }
        else {
            int level=full ? 72 : 36+3*(b-8);
            put(PAD_T,at,low_l,tone(b,0,50),level,16); put(PAD_T,at,low_r,tone(b,1,50),level,16);
        }
        if (b>=12 && b<24) { put(PAD_T,at,left,tone(b,1,74),full ? 70 : 38,16); put(PAD_T,at,right,tone(b,2,74),full ? 70 : 38,16); }
        if (full) { put(PAD_T,at,choir_l,tone(b,0,69),84,16); put(PAD_T,at,choir_r,tone(b,1,69),84,16); }
    }
    for (int i=0; i<4; i++) put(PAD_T,32*i,i%2 ? right : left,(int[]){81,86,84,81}[i],22,32);
    int bone_l=sound("Trombone",-28,1), bone_r=sound("Trombone",28,1);
    for (int b=16; b<24; b+=2) { put(HIT_T,16*b,bone_l,root(b,38),84,12); put(HIT_T,16*b,bone_r,tone(b,1,45),84,12); }

    int solo=sound("Cello",0,3), horn=sound("French horn",0,2), lead=sound("Horn",0,3), brass=sound("Brass section",0,1), trumpet=sound("Trumpet",0,0);
    sing(4,4,6,solo,0,66,1);
    sing(8,0,8,lead,0,70,1); sing(12,4,8,horn,-1,58,1);
    sing(16,0,8,horn,-1,86,1); sing(16,0,8,brass,0,74,1); sing(16,0,8,lead,0,94,1); sing(20,4,8,trumpet,1,58,1);
    sing(24,0,4,solo,0,72,1); sing(30,6,8,solo,0,60,1);

    int *p=tool(ONE_T,TIDES,"Concert harp",2,FOLLOW_BOTH);
    p[TIDE_MOON1]=2; p[TIDE_MOON2]=3; p[TIDE_PULL]=70; p[TIDE_MARKS]=8; p[TIDE_SPREAD]=1; p[TIDE_OCTAVE]=0; p[TIDE_HOLD]=6; p[TIDE_ACCENT]=60; p[TIDE_WIND]=15;
    int *paths=tool(TWO_T,SLIME,"Celesta",0,FOLLOW_BOTH);
    paths[SLIME_SPOTS]=6; paths[SLIME_COUNT]=2; paths[SLIME_SPREAD]=2; paths[SLIME_MOVE]=4; paths[SLIME_FADE]=3; paths[SLIME_FOLLOW]=75; paths[SLIME_ACCENT]=80; paths[SLIME_OCTAVE]=0;
    int *plant=tool(THREE_T,PLANT,"Moon harp",0,FOLLOW_BOTH);
    plant[PLANT_ORDER]=2; plant[PLANT_GROW]=8; plant[PLANT_THEN]=GROWN_HOLD; plant[PLANT_TURN]=2; plant[PLANT_LIFT]=2; plant[PLANT_CHANGE]=15; plant[PLANT_SEED]=5; plant[PLANT_HOLD]=3; plant[PLANT_RATE]=GRID_8;

    // A low pulse that wakes up under the horns, a new voice every two bars.
    static const int pulse[]={49,57,81,33,105,113};
    for (int b=12; b<24; b++) for (int i=0; i<16; i+=2)
        voice(16*b+i,pulse[(b-12)/2],root(b,36)+(i%8==6 ? 12 : 0),1,(b<16 ? 20+6*(b-12) : 52)+(i%4 ? 0 : 10),i%4 ? 30 : -30,24);
    for (int b=0; b<32; b+=4) if (b<8 || b>=24) voice(16*b+8,41,tone(b,2,72),6,40,b%8 ? 50 : -50,70);

    mix((int[]){52,40,32,28,38,46,36,38},(int[]){0,0,0,0,10,26,34,28},(int[]){14,0,20,14,18,36,40,40});
    memcpy(s.bus,(int[]){2,40,48,28,62,38,0},sizeof s.bus);
    hall(100,36);
    s.fx[EQ_LOW]=0; s.fx[EQ_MID]=2; s.fx[EQ_HIGH]=9;
    section(1<<TWO_T|1<<THREE_T);
    paths[SLIME_COUNT]=3;
    section(1<<THREE_T);
    section(1<<THREE_T);
    section(1<<TWO_T);
}

// ---- Hangar: a workshop that never stops -------------------------------------------------------

static void hangar(void) {
    begin("READY ROOM",98,40,2,1002);
    int kick=sound("Dust kick",0,1), hat=sound("Dust hat",30,-2), rim=sound("Stick rim",-28,-3), tap=sound("Log tap",42,-3);
    for (int b=0; b<40; b++) {
        if (b<8) { if (b>=4) put(DRUMS_T,16*b,kick,60,60,2); continue; }
        if (b>=32) { put(DRUMS_T,16*b,kick,60,66,2); put(DRUMS_T,16*b+10,rim,60,40,1); continue; }
        static const int hit[][2]={{0,86},{7,56},{10,74}};
        for (int i=0; i<3; i++) put(DRUMS_T,16*b+hit[i][0],kick,60,hit[i][1],2);
        put(DRUMS_T,16*b+4,rim,60,70,1); put(DRUMS_T,16*b+12,rim,60,74,1);
        for (int i=2; i<16; i+=4) put(DRUMS_T,16*b+i,hat,60,46,1);
        if (b%2) { put(DRUMS_T,16*b+11,tap,60,54,1); put(DRUMS_T,16*b+14,tap,64,46,1); }
    }
    int bass=sound("Port bass",0,0);
    edit(bass)[CUTOFF]=520;
    for (int b=4; b<40; b++) {
        int r=root(b,33);
        put(BASS_T,16*b,bass,r,82,5);
        if (b>=8 && b<32) { put(BASS_T,16*b+7,bass,r,56,2); put(BASS_T,16*b+10,bass,r+(b%2 ? 12 : 7),66,3); }
    }
    int mist_l=sound("Warm mist",-62,0), mist_r=sound("Warm mist",62,0), key_l=sound("Rose keys",-38,0), key_r=sound("Rose keys",38,0);
    for (int b=0; b<40; b++) {
        if (!(b%2)) { put(PAD_T,16*b,mist_l,tone(b,0,50),52,32); put(PAD_T,16*b,mist_r,tone(b,1,50),52,32); }
        if (b>=8) for (int i=0; i<2; i++) {
            int at=16*b+(i ? 11 : 3);
            put(PAD_T,at,key_l,tone(b,0,62),50,2); put(PAD_T,at,key_r,tone(b,1,62),50,2);
            if (b>=16) put(PAD_T,at,i ? key_l : key_r,tone(b,2,62),44,2);
        }
    }
    int soft=sound("Porch keys",0,2), wide=sound("Sunbeam",0,-3);
    tone_shape(soft,LP,1900,8,4,320,40,220);
    sing(16,0,8,soft,0,76,2);
    sing(24,4,8,wide,0,44,2);

    int *wheel=tool(ONE_T,GEARS,"Wood marimba",2,FOLLOW_BOTH);
    memcpy(wheel+GEAR_TEETH,(int[]){3,5,8,16},4*sizeof *wheel); memcpy(wheel+GEAR_NOTE,(int[]){9,7,5,2},4*sizeof *wheel);
    wheel[GEAR_HOLD]=2; wheel[GEAR_ACCENT]=80;
    int *run=tool(TWO_T,MARBLES,"Warm bars",0,FOLLOW_BOTH);
    run[RUN_ROWS]=4; run[RUN_EVERY]=2; run[RUN_CHUTE]=1; run[RUN_SPREAD]=2; run[RUN_NOTES]=RUN_MIDDLE; run[RUN_OCTAVE]=0; run[RUN_ACCENT]=60;
    int *plant=tool(THREE_T,PLANT,"Oak pluck",0,FOLLOW_BOTH);
    plant[PLANT_ORDER]=3; plant[PLANT_GROW]=8; plant[PLANT_THEN]=GROWN_HOLD; plant[PLANT_TURN]=2; plant[PLANT_LIFT]=2; plant[PLANT_CHANGE]=20; plant[PLANT_SEED]=9; plant[PLANT_HOLD]=2;

    // The workshop: a tool loads up here and there, and a bright voice answers the keys.
    for (int b=6; b<40; b+=8) also(16*b+8,"load",60,14,26,b%16<8 ? -70 : 70,40);
    for (int b=2; b<40; b+=4) also(16*b+12,"gate",60,4,22,b%8<4 ? 64 : -64,46);
    for (int b=8; b<32; b++) if (b%4==3) for (int i=0; i<4; i++) voice(16*b+8+2*i,97,tone(b,i,69),1,44-4*i,i%2 ? 46 : -46,40);
    for (int b=16; b<32; b++) { voice(16*b,81,root(b,24)+12,2,36,0,0); voice(16*b+10,81,root(b,24)+12,1,28,0,0); }

    mix((int[]){60,48,56,0,60,48,38,38},(int[]){0,0,14,0,24,14,24,26},(int[]){10,0,26,0,24,20,28,28});
    memcpy(s.bus,(int[]){1,36,54,26,30,26,0},sizeof s.bus);
    hall(52,14);
    s.fx[EQ_LOW]=0; s.fx[EQ_MID]=2; s.fx[EQ_HIGH]=9;
    section(1<<TWO_T|1<<THREE_T);
    section(1<<THREE_T);
    run[RUN_ROWS]=5; run[RUN_START]=11;
    section(1<<ONE_T);
    wheel[GEAR_TEETH+1]=7;
    section(1<<TWO_T);
    section(1<<TWO_T|1<<THREE_T);
}

// ---- Patrol: nobody there yet ------------------------------------------------------------------

static void patrol(void) {
    begin("LONG WATCH",65,32,1,1003);
    int boom=sound("808 kick",0,0), far=sound("808 tom",-40,0);
    for (int b=0; b<32; b++) {
        if (!(b%2)) put(DRUMS_T,16*b,boom,60,b<8 ? 40 : 56,6);
        if (b>=8 && b%2) { put(DRUMS_T,16*b+6,far,50,30,4); put(DRUMS_T,16*b+14,far,47,24,4); }
    }
    int low=sound("Deep bass",0,0), under=sound("Undertow",0,-3);
    edit(low)[ATTACK]=60; edit(low)[RELEASE]=300;
    for (int b=0; b<32; b++) {
        int r=root(b,33);
        put(BASS_T,16*b,low,r-(r>=38 ? 12 : 0),62,15);
        if (b>=16 && b<24) put(BASS_T,16*b,under,r,40,16);
    }
    int pad_l=sound("Dusk pad",-58,0), pad_r=sound("Dusk pad",58,0), air_l=sound("Haze pad",-70,-2), air_r=sound("Haze pad",70,-2);
    for (int b=0; b<32; b++) {
        put(PAD_T,16*b,pad_l,tone(b,0,50),54,16); put(PAD_T,16*b,pad_r,tone(b,1,50),54,16);
        if (b>=8) { put(PAD_T,16*b,air_l,tone(b,1,62),40,16); put(PAD_T,16*b,air_r,tone(b,2,62),40,16); }
    }
    int horn=sound("Horn",-12,1), flute=sound("Air flute",14,0), solo=sound("Cello",0,1);
    sing(10,2,4,horn,0,46,1); sing(16,0,4,flute,0,50,1); sing(20,4,8,solo,0,54,1); sing(28,4,6,horn,0,40,1);

    int *skin=tool(ONE_T,DRUM_SKIN,"Moon harp",0,FOLLOW_BOTH);
    skin[SKIN_FROM]=SKIN_CLOCK; skin[SKIN_EVERY]=8; skin[SKIN_FORCE]=85; skin[SKIN_SPOT]=70; skin[SKIN_WANDER]=30; skin[SKIN_CROSS]=8; skin[SKIN_RING]=40;
    skin[SKIN_MARKS]=5; skin[SKIN_LAYOUT]=MARKS_SPIRAL; skin[SKIN_HEAR]=42; skin[SKIN_HOLD]=4;
    int *water=tool(TWO_T,TIDES,"North star",-1,FOLLOW_BOTH);
    water[TIDE_MOON1]=3; water[TIDE_MOON2]=4; water[TIDE_PULL]=60; water[TIDE_MARKS]=5; water[TIDE_SPREAD]=2; water[TIDE_OCTAVE]=0; water[TIDE_HOLD]=8; water[TIDE_ACCENT]=50; water[TIDE_WIND]=20;
    int *cue=tool(THREE_T,BILLIARDS,"Ice bell",-2,FOLLOW_CHORD);
    cue[CUE_BALLS]=6; cue[CUE_LAYOUT]=RACK_RING; cue[CUE_SHOT]=4; cue[CUE_CHANGE]=1; cue[CUE_POWER]=55; cue[CUE_ROLL]=60; cue[CUE_RAILS]=60; cue[CUE_RANGE]=10; cue[CUE_HOLD]=3;

    // Something far away, once in a while.
    for (int b=4; b<32; b+=4) { voice(16*b+4,41,tone(b,1,72),6,30,b%8 ? 66 : -66,80); voice(16*b+7,41,tone(b,2,72),6,22,b%8 ? -66 : 66,80); }
    for (int b=16; b<32; b++) for (int i=0; i<16; i+=4) voice(16*b+i,57,root(b,36),2,b<20 ? 14+4*(b-16) : 28,0,20);

    mix((int[]){50,40,40,0,46,36,36,32},(int[]){10,0,0,0,24,24,30,40},(int[]){24,0,26,0,36,34,40,48});
    memcpy(s.bus,(int[]){2,44,44,30,64,40,0},sizeof s.bus);
    hall(100,40);
    s.fx[EQ_LOW]=0; s.fx[EQ_HIGH]=9;
    section(1<<ONE_T|1<<THREE_T);
    section(1<<THREE_T);
    skin[SKIN_EVERY]=4;
    section(0);
    section(1<<TWO_T);
}

// ---- Battle: the same music at twice the speed -------------------------------------------------

static void battle(void) {
    begin("CONTACT",130,64,2,1004);
    int kick=sound("Clay kick",0,1), hat=sound("Shut hat",-40,0), open=sound("Open hat",40,0), clap=sound("Hand clap",12,-1);
    int *p=edit(kick);
    p[CUTOFF]=6500; p[SWEEP]=74; p[CLICK]=29; p[DRIVE]=62; p[BODY]=94; p[LENGTH]=58;
    for (int b=0; b<64; b++) {
        int calm=b>=32 && b<40, last=b%8==7;
        for (int i=0; i<16; i++) {
            if (i%4==0 && !calm && !(last && i>=12)) put(DRUMS_T,16*b+i,kick,60,96,2);
            if (i%2) put(DRUMS_T,16*b+i,hat,60,calm ? 24 : 38,1);
            if (i%4==2 && b>=8 && !calm) put(DRUMS_T,16*b+i,open,60,60,2);
            if (i%8==4 && b>=16 && !calm) put(DRUMS_T,16*b+i,clap,60,66,2);
        }
    }
    int splash=sound("Bright Crash 1",-45,1), wash=sound("Dusk crash",45,1);
    for (int b=0; b<64; b+=8) if (b!=32) { put(DRUMS_T,16*b,splash,60,b%16 ? 60 : 80,16); put(DRUMS_T,16*b,wash,60,b%16 ? 60 : 80,16); }

    int acid=sound("Hot wire",0,1), sub=sound("Deep bass",0,0);
    tone_shape(acid,LADDER,660,72,2,126,46,34);
    p=edit(acid);
    p[SUB_LEVEL]=26; p[GLIDE]=34; p[SATURATION]=73; p[DROP]=0;
    static const int time[6]={2,3,6,9,10,14}, up[6]={0,3,0,7,0,12}, vel[6]={92,61,86,62,96,74};
    for (int b=0; b<64; b++) {
        int r=root(b,33), calm=b>=32 && b<40;
        if (!calm) for (int i=0; i<6; i++) put(BASS_T,16*b+time[i],acid,r+(up[i]==3 ? harm[b].third : up[i]),vel[i],i==2 ? 2 : 1);
        if (calm) put(BASS_T,16*b,sub,r,78,14);
        else for (int i=2; i<16; i+=4) put(BASS_T,16*b+i,sub,r,68,2);
    }
    int key_l=sound("Porch keys",-60,2), key_r=sound("Porch keys",60,2), air_l=sound("Warm mist",-70,0), air_r=sound("Warm mist",70,0);
    tone_shape(key_l,LP,2450,26,2,109,10,82); tone_shape(key_r,LP,2450,26,2,109,10,82);
    for (int b=0; b<64; b++) {
        if (b>=8) for (int i=0; i<3; i++) {
            int at=16*b+(int[]){3,6,11}[i], level=b>=32 && b<40 ? 46 : 72;
            put(PAD_T,at,key_l,tone(b,0,62),level,1); put(PAD_T,at,key_r,tone(b,1,62),level,1); put(PAD_T,at,i%2 ? key_l : key_r,tone(b,2,62),level-6,1);
        }
        if (!(b%2)) { put(PAD_T,16*b,air_l,tone(b,0,57),52,32); put(PAD_T,16*b,air_r,tone(b,1,57),52,32); }
    }
    int stab_l=sound("Parade",-50,1), stab_r=sound("Parade",50,1);
    for (int b=16; b<64; b+=4) if (b!=32 && b!=36) { put(HIT_T,16*b,stab_l,tone(b,0,50),86,3); put(HIT_T,16*b,stab_r,tone(b,2,50),86,3); }

    int lead=sound("Arc lead",0,2), wide=sound("Brass wing",0,0), soft=sound("Horn",0,2);
    sing(16,0,8,lead,0,90,2); sing(16,0,8,wide,0,70,2);
    sing(32,0,4,soft,0,70,2);
    sing(48,0,8,lead,0,94,2); sing(48,0,8,wide,0,74,2); sing(56,4,8,wide,1,60,2);

    int *bolt=tool(ONE_T,LIGHTNING,"Pluck cascade",0,FOLLOW_CHORD);
    bolt[BOLT_BUILD]=16; bolt[BOLT_STEPS]=12; bolt[BOLT_FORKS]=4; bolt[BOLT_ECHO]=40; bolt[BOLT_RANGE]=16; bolt[BOLT_AGAIN]=2; bolt[BOLT_ON]=NEXT_TWO_BARS;
    bolt[BOLT_RETURN]=RETURN_CHORD; bolt[BOLT_RING]=14; bolt[BOLT_RATE]=GRID_16;
    int *pin=tool(TWO_T,PINBALL,"Glass drop",0,FOLLOW_CHORD);
    pin[PIN_TABLE]=12; pin[PIN_BUMPERS]=8; pin[PIN_SLOPE]=52; pin[PIN_KICK]=80; pin[PIN_RANGE]=11; pin[PIN_NEXT]=NEXT_BAR; pin[PIN_LONGEST]=3;
    int *cue=tool(THREE_T,BILLIARDS,"Byte bass",-2,FOLLOW_CHORD);
    cue[CUE_BALLS]=9; cue[CUE_LAYOUT]=RACK_TRIANGLE; cue[CUE_SHOT]=4; cue[CUE_CHANGE]=1; cue[CUE_POWER]=90; cue[CUE_ROLL]=70; cue[CUE_RAILS]=80; cue[CUE_RANGE]=12; cue[CUE_HOLD]=1;

    // Rolling low sixteenths, the donut on the eighths, an electric voice for every chord, and a burst of fire
    // into each new part.
    static const int bite[]={104,113,109,120,116,121};
    for (int b=0; b<64; b++) {
        int calm=b>=32 && b<40;
        for (int i=0; i<16; i++) if (i%4 && b>=8 && !calm) voice(16*b+i,81,root(b,36),1,i%4==2 ? 60 : 44,0,0);
        for (int i=0; i<16; i+=2) if (b>=(calm ? 32 : 24) && (b<48 || b>=56)) {
            char name[8];
            snprintf(name,sizeof name,"ring%d",1+(b*8+i/2)%6);
            also(16*b+i,name,60,2,calm ? 34 : i%4 ? 44 : 30,i%4 ? 44 : -44,14);
        }
        if (!(b%2) && b>=16 && !calm) { voice(16*b,bite[b/8%6],tone(b,0,48),3,54,-34,20); voice(16*b+6,bite[b/8%6],tone(b,1,48),2,44,34,20); }
        if (b%8==7) for (int i=0; i<8; i++) {
            char name[8];
            snprintf(name,sizeof name,"fire%d",1+i%6);
            also(16*b+8+i,name,60,1,26+5*i,i%2 ? 56 : -56,18);
        }
    }

    mix((int[]){72,52,84,42,50,46,44,38},(int[]){0,0,16,0,20,22,24,14},(int[]){0,0,16,20,16,18,18,10});
    memcpy(s.bus,(int[]){1,34,58,30,29,27,0},sizeof s.bus);
    memcpy(s.mod[0],(int[]){0,BASS_T,MOD_CUTOFF,24},sizeof s.mod[0]);
    s.lfo[0][SHAPE]=LFO_TRIANGLE; s.lfo[0][SYNC_STEPS]=64;
    hall(57,18);
    int *f=s.fx;
    f[DUCK_KEY]=1; f[DUCK_AMOUNT]=30; f[DUCK_ATTACK]=4; f[DUCK_RELEASE]=145; f[DUCK_MASK]=1<<BASS_T|1<<PAD_T;
    f[EQ_LOW]=2; f[EQ_MID]=5; f[EQ_HIGH]=7; f[GLUE]=12; f[WARMTH]=100;
    f[COMP_AMOUNT]=9; f[COMP_ATTACK]=2; f[COMP_RELEASE]=130; f[COMP_MAKEUP]=2;
    section(1<<TWO_T|1<<THREE_T);
    section(1<<THREE_T);
    section(1<<TWO_T|1<<THREE_T);
    bolt[BOLT_BUILD]=8;
    section(1<<THREE_T);
    section(1<<ONE_T|1<<THREE_T);
    section(1<<ONE_T);
    bolt[BOLT_BUILD]=16; pin[PIN_TABLE]=31;
    section(1<<TWO_T);
    section(0);
}

int main(int argc, char **argv) {
    static const struct { const char *name; void (*make)(void); } song[]={{"menu",menu},{"hangar",hangar},{"patrol",patrol},{"battle",battle}};
    if (argc<3) { fprintf(stderr,"Usage: gamemusic PACK_DIR|- OUT_DIR [song]\n"); return 2; }
    Bank bank={0};
    bool render=strcmp(argv[1],"-");
    song_init(&s);
    if (render && (!bank_scan(&bank,"app/samples",&s,false) || !pack_load(&bank,argv[1]))) { fprintf(stderr,"Need app/samples and the sound pack in %s/soundpack\n",argv[1]); return 1; }
    for (int i=0; i<4; i++) if (argc<4 || !strcmp(argv[3],song[i].name)) {
        char path[4096], error[128]="";
        snprintf(path,sizeof path,"%s/%s.notes",argv[2],song[i].name);
        if (!(second=fopen(path,"w"))) { perror(path); return 1; }
        song[i].make();
        fprintf(second,"end %.6f\n",bars*240.0/s.bpm);
        fclose(second);
        snprintf(path,sizeof path,"%s/%s.tfly",argv[2],song[i].name);
        if (!song_save(&s,path) || !song_load(&s,path,error,sizeof error)) { fprintf(stderr,"Cannot write %s: %s\n",path,error); return 1; }
        if (!render) continue;
        snprintf(path,sizeof path,"%s/%s.raw.wav",argv[2],song[i].name);
        Plan plan;
        Engine *e=malloc(sizeof *e);
        if (!e || !export_plan(&s,0,&plan)) return 1;
        engine_init(e,&s,&bank);
        bool ok=export_wav(e,path,&plan,NULL,NULL);
        printf("%s %s %.2f s, loop %.2f s, %d sounds, %u stolen voices\n",ok ? "ok" : "FAILED",path,plan.frames/(double)plan.rate,bars*240.0/s.bpm,instruments,e->steals);
        free(e);
        if (!ok) return 1;
    }
    bank_free(&bank);
    return 0;
}
