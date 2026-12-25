// SPDX-License-Identifier: GPL-3.0-or-later
// Storm Tide: two moons move a pad and a bass, foragers find a melody and
// lightning runs down into the bar, over a small kit and a drone.
// make nature-song writes app/songs/nature.tfly.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { WATER, KIT, PATHS, BOLT, DEEP, DRONE, USED };
static Song s;

static int *sound(int id, const char *name) {
    for (int i=0; i<PRESETS; i++) if (!strcmp(name,preset[i].name)) {
        s.instrument[id]=preset_sound(i);
        return s.instrument[id].param;
    }
    assert(0);
    return NULL;
}

static int *tool(int t, int type, const char *name) {
    sound(t,name);
    int *p=s.source[t].param;
    p[SOURCE_TYPE]=type;
    p[PATCH_ID]=t;
    return p;
}

static void note(int p, int step, int lane, int patch, int pitch, int level, int gate) {
    s.phrase[p][step][lane]=make_step(pitch,patch,level,GATE,gate,0);
}

static void parts(void) {
    // Rounds of four and five bars: a spring tide every twenty bars.
    int *p=tool(WATER,TIDES,"Moon harp");
    p[TIDE_MOON1]=2; p[TIDE_MOON2]=3; p[TIDE_PULL]=70; p[TIDE_MARKS]=8; p[TIDE_SPREAD]=1; p[TIDE_OCTAVE]=1; p[TIDE_HOLD]=6;
    p[TIDE_ACCENT]=60; p[TIDE_WIND]=20;
    p=tool(DEEP,TIDES,"Port bass");
    s.instrument[DEEP].param[CUTOFF]=460;
    p[TIDE_MOON1]=4; p[TIDE_MOON2]=5; p[TIDE_PULL]=60; p[TIDE_MARKS]=5; p[TIDE_SPREAD]=1; p[TIDE_OCTAVE]=-1; p[TIDE_HOLD]=8;
    p[TIDE_GRID]=GRID_8; p[TIDE_WIND]=0; p[TIDE_REACH]=75;
    p=tool(PATHS,SLIME,"Marimba");
    p[SLIME_SPOTS]=6; p[SLIME_COUNT]=3; p[SLIME_SPREAD]=2; p[SLIME_MOVE]=4; p[SLIME_FADE]=3; p[SLIME_FOLLOW]=70; p[SLIME_ACCENT]=80; p[SLIME_OCTAVE]=1;
    p=tool(BOLT,LIGHTNING,"Glass drop");
    p[BOLT_BUILD]=16; p[BOLT_STEPS]=12; p[BOLT_FORKS]=4; p[BOLT_ECHO]=40; p[BOLT_RANGE]=16; p[BOLT_AGAIN]=2; p[BOLT_ON]=NEXT_TWO_BARS;
    p[BOLT_RETURN]=RETURN_CHORD; p[BOLT_RING]=14; p[BOLT_OCTAVE]=1;
    sound(KIT,"Clay kick");
    sound(8,"Stick rim")[PAN]=-22;
    sound(9,"Shut hat")[PAN]=26;
    s.instrument[8].param[GAIN]=s.instrument[8].param[GAIN]*55/100;
    s.instrument[9].param[GAIN]=s.instrument[9].param[GAIN]*40/100;
    const int kit[][3]={{0,KIT,90},{4,9,50},{6,KIT,58},{8,8,74},{11,9,44},{12,9,60},{14,KIT,52}};
    for (int i=0; i<7; i++) note(1,kit[i][0],0,kit[i][1],60,kit[i][2],TICKS);
    sound(DRONE,"Warm mist")[CUTOFF]=1300;
    for (int k=0; k<3; k++) note(0,0,k,DRONE,(int[]){50,57,65}[k],60,STEPS*TICKS);
    s.order[0][DRONE]=0; s.chain[0][0]=0;
    s.order[0][KIT]=1; s.chain[1][0]=1;
    s.harmony[DRONE].follow=s.harmony[DEEP].follow=s.harmony[BOLT].follow=FOLLOW_CHORD;
    s.harmony[WATER].follow=s.harmony[PATHS].follow=FOLLOW_BOTH;
}

static void act(int bars, int quiet, const char *line, const char *more) {
    int id=scene_add(&s,quiet);
    SongScene *c=&s.arrangement.scene[id];
    c->bars=bars;
    c->sounds=1; // Tools change between scenes
    c->transition=SCENE_CUT;
    c->caption[0].bar=1;
    strcpy(c->caption[0].line[0],line);
    strcpy(c->caption[0].line[1],more);
}

int main(void) {
    song_init(&s);
    s.bpm=92;
    s.root=50;
    s.scale=DORIAN;
    s.seed=77;
    s.progression=(Progression){4,{{0,MIN7,2},{10,MAJ7,2},{5,DOM7,2},{0,MIN7,2}}};
    s.enabled=(1<<USED)-1;
    parts();
    const int volume[]={66,64,62,60,66,48}, room[]={34,8,20,40,0,38}, echo[]={18,0,12,28,0,0};
    for (int t=0; t<USED; t++) {
        s.volume[t]=volume[t];
        s.send[t][0]=echo[t];
        s.send[t][1]=room[t];
    }
    s.bus[FEEDBACK]=40; s.bus[DELAY_MIX]=28; s.bus[ROOM_MIX]=30;
    s.fx[PING_PONG]=s.fx[LIMITER]=1;
    s.fx[COMP_ON]=s.fx[COMP_RATIO]=1;
    s.fx[COMP_AMOUNT]=14; s.fx[COMP_MAKEUP]=2;
    s.fx[WARMTH]=50; s.fx[GLUE]=20; s.fx[EQ_LOW]=1; s.fx[EQ_HIGH]=2;
    int mod[][ROUTE_FIELDS]={{nature_base(DEEP)+TIDE_HEIGHT,DRONE,MOD_CUTOFF,40},
                             {nature_base(PATHS)+SLIME_PLACE,PATHS,MOD_PAN,45},
                             {nature_base(BOLT)+BOLT_CHARGE,DRONE,MOD_ROOM_SEND,25}};
    memcpy(s.mod,mod,sizeof mod);
    int *water=s.source[WATER].param, *paths=s.source[PATHS].param, *bolt=s.source[BOLT].param;
    act(8,1<<KIT|1<<PATHS|1<<BOLT,"T1 / TWO MOONS MOVE THE WATER","T5 IS A SLOWER TIDE IN THE BASS");
    act(8,1<<BOLT,"T3 / THREE FORAGERS FIND THEIR PATHS","EVERY 4 BARS ONE SPOT OF FOOD MOVES");
    paths[SLIME_COUNT]=2; bolt[BOLT_BUILD]=8; bolt[BOLT_ON]=NEXT_BAR;
    act(8,1<<PATHS|1<<WATER,"T4 / THE BOLT RUNS INTO THE BAR","ITS ANSWER FROM THE GROUND IS THE CHORD");
    paths[SLIME_COUNT]=4; bolt[BOLT_BUILD]=16; bolt[BOLT_ON]=NEXT_TWO_BARS; water[TIDE_PHASE]=4;
    act(12,0,"ALL TOGETHER","STEER ONE / MOON, FOOD OR BOLT");
    water[TIDE_MOON1]=4; water[TIDE_MOON2]=5; water[TIDE_PHASE]=0;
    act(4,1<<KIT|1<<PATHS|1<<BOLT,"THE STORM HAS PASSED","");
    return !song_save(&s,"build/nature.tfly");
}
