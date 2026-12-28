// SPDX-License-Identifier: GPL-3.0-or-later
// Harbour Garden: bamboo tubes in a garden by the sea. The wind gets up, a
// storm comes over the water, passes overhead and leaves fog behind.
// make weather-song writes app/songs/weather.tfly.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { SHORE, TUBES, STORM, KIT, DEEP, DRONE, USED };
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
    int *p=tool(SHORE,SEASHORE,"Moon harp");
    p[SEA_WEATHER]=SEA_CALM; p[SEA_EVERY]=8; p[SEA_SET]=3; p[SEA_WIND]=50; p[SEA_LEVEL]=80;
    p=tool(TUBES,BAMBOO,"Marimba");
    p[TUBE_COUNT]=3; p[TUBE_FILL]=3; p[TUBE_SIZES]=70; p[TUBE_SPREAD]=2; p[TUBE_OCTAVE]=1; p[TUBE_KNOCK]=KNOCK_BAMBOO; p[TUBE_LEVEL]=75;
    p=tool(STORM,THUNDERSTORM,"Glass drop");
    p[STORM_FAR]=9; p[STORM_TO]=0; p[STORM_OVER]=12; p[STORM_BUILD]=12; p[STORM_RANGE]=14; p[STORM_OCTAVE]=0; p[STORM_THUNDER]=THUNDER_MIXED;
    sound(DEEP,"Port bass")[CUTOFF]=520;
    const int walk[][3]={{0,38,6},{6,38,2},{8,45,4},{12,41,4}};
    for (int i=0; i<4; i++) note(1,walk[i][0],0,DEEP,walk[i][1],72,walk[i][2]*TICKS);
    sound(DRONE,"Warm mist")[CUTOFF]=1200;
    for (int k=0; k<3; k++) note(0,0,k,DRONE,(int[]){50,57,64}[k],54,STEPS*TICKS);
    sound(KIT,"Clay kick");
    sound(8,"Stick rim")[PAN]=-22;
    sound(9,"Shut hat")[PAN]=26;
    s.instrument[8].param[GAIN]=s.instrument[8].param[GAIN]*50/100;
    s.instrument[9].param[GAIN]=s.instrument[9].param[GAIN]*36/100;
    const int kit[][3]={{0,KIT,84},{4,9,46},{7,KIT,50},{8,8,66},{12,9,56},{14,KIT,46}};
    for (int i=0; i<6; i++) note(2,kit[i][0],0,kit[i][1],60,kit[i][2],TICKS);
    s.order[0][DRONE]=0; s.chain[0][0]=0;
    s.order[0][DEEP]=1; s.chain[1][0]=1;
    s.order[0][KIT]=2; s.chain[2][0]=2;
    s.harmony[DRONE].follow=s.harmony[DEEP].follow=s.harmony[STORM].follow=FOLLOW_CHORD;
    s.harmony[SHORE].follow=s.harmony[TUBES].follow=FOLLOW_BOTH;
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
    s.bpm=84;
    s.root=50;
    s.scale=DORIAN;
    s.seed=79;
    s.progression=(Progression){4,{{0,MIN7,2},{5,DOM7,2},{10,MAJ7,2},{0,MIN7,2}}};
    s.enabled=(1<<USED)-1;
    parts();
    const int volume[]={70,72,78,56,62,40}, room[]={30,26,24,8,0,38}, echo[]={10,16,0,0,0,0};
    for (int t=0; t<USED; t++) {
        s.volume[t]=volume[t];
        s.send[t][0]=echo[t];
        s.send[t][1]=room[t];
    }
    s.bus[FEEDBACK]=36; s.bus[DELAY_MIX]=24; s.bus[ROOM_MIX]=30;
    s.fx[PING_PONG]=s.fx[LIMITER]=1;
    s.fx[COMP_ON]=s.fx[COMP_RATIO]=1;
    s.fx[COMP_AMOUNT]=12; s.fx[COMP_MAKEUP]=2;
    s.fx[WARMTH]=45; s.fx[GLUE]=15; s.fx[EQ_LOW]=1; s.fx[EQ_HIGH]=1;
    int mod[][ROUTE_FIELDS]={{weather_base(SHORE)+SEA_HEIGHT,DRONE,MOD_CUTOFF,45},
                             {weather_base(TUBES)+TUBE_WATER,TUBES,MOD_ROOM_SEND,20},
                             {weather_base(STORM)+STORM_CHARGE,DRONE,MOD_ROOM_SEND,30}};
    memcpy(s.mod,mod,sizeof mod);
    int *sea=s.source[SHORE].param, *tubes=s.source[TUBES].param, *storm=s.source[STORM].param;
    act(8,1<<STORM|1<<KIT|1<<DEEP|1<<SHORE,"T2 / THREE BAMBOO TUBES FILL AND KNOCK","EACH ONE HAS ITS OWN PACE");
    act(8,1<<STORM|1<<KIT,"T1 / WAVES COME IN SETS OF THREE","NOTES CLIMB / BREAK / RUN BACK");
    sea[SEA_WEATHER]=SEA_BREEZE; sea[SEA_TO]=SEA_STORM+1; sea[SEA_OVER]=12; tubes[TUBE_NEXT]=60;
    act(12,1<<KIT,"T3 / A STORM COMES CLOSER","FLASH FIRST / THUNDER LATER");
    sea[SEA_WEATHER]=SEA_STORM; sea[SEA_TO]=0; sea[SEA_EVERY]=10; storm[STORM_FAR]=0; storm[STORM_TO]=1; storm[STORM_OVER]=8; storm[STORM_BUILD]=8; storm[STORM_ON]=NEXT_BAR;
    act(8,0,"RIGHT OVERHEAD","FLICK THE STICK ON T3 FOR A STRIKE");
    sea[SEA_WEATHER]=SEA_FOG; sea[SEA_EVERY]=8; tubes[TUBE_NEXT]=0; storm[STORM_FAR]=5; storm[STORM_TO]=12; storm[STORM_RAIN]=20; storm[STORM_BUILD]=14;
    act(8,1<<KIT,"FOG AFTER THE RAIN","");
    return !song_save(&s,"build/weather.tfly");
}
