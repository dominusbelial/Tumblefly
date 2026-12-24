// SPDX-License-Identifier: GPL-3.0-or-later
// Back Room: a marble run, a billiard table and a drum skin that the kit
// strikes, over a pad and a bass.
// make games-song writes app/songs/games.tfly.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { RUN, KIT, CUES, SKIN, PAD_TRACK, BASS_TRACK, USED };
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
    // Sixteen marbles are back after two bars. Chutes make the rhythm.
    int *p=tool(RUN,MARBLES,"Marimba");
    p[RUN_ROWS]=4; p[RUN_EVERY]=2; p[RUN_CHUTE]=1; p[RUN_SPREAD]=2; p[RUN_NOTES]=RUN_MIDDLE; p[RUN_OCTAVE]=1; p[RUN_ACCENT]=60;
    // Few hits, because every one of them is also a blow on the skin.
    sound(KIT,"Clay kick");
    sound(8,"Stick rim")[PAN]=-24;
    sound(9,"Shut hat")[PAN]=28;
    s.instrument[8].param[GAIN]=s.instrument[8].param[GAIN]*55/100;
    s.instrument[9].param[GAIN]=s.instrument[9].param[GAIN]*40/100;
    const int kit[][3]={{0,KIT,92},{4,8,70},{7,KIT,64},{10,KIT,82},{12,8,76},{14,9,56}};
    for (int i=0; i<6; i++) note(2,kit[i][0],0,kit[i][1],60,kit[i][2],TICKS);
    p=tool(CUES,BILLIARDS,"Glass drop");
    p[CUE_BALLS]=9; p[CUE_LAYOUT]=RACK_TRIANGLE; p[CUE_SHOT]=4; p[CUE_CHANGE]=1; p[CUE_POWER]=85; p[CUE_ROLL]=70;
    p[CUE_RAILS]=80; p[CUE_RANGE]=12; p[CUE_HOLD]=3;
    p=tool(SKIN,DRUM_SKIN,"Moon harp");
    p[SKIN_FROM]=KIT+1; p[SKIN_FORCE]=95; p[SKIN_SPOT]=70; p[SKIN_WANDER]=25; p[SKIN_CROSS]=8; p[SKIN_RING]=35;
    p[SKIN_MARKS]=5; p[SKIN_LAYOUT]=MARKS_SPIRAL; p[SKIN_HEAR]=42; p[SKIN_HOLD]=3;
    sound(6,"Warm mist")[CUTOFF]=1400;
    sound(7,"Port bass")[CUTOFF]=480;
    for (int k=0; k<3; k++) note(0,0,k,6,(int[]){45,52,60}[k],62,STEPS*TICKS);
    const int bass[][3]={{0,33,86},{7,33,58},{10,40,72}};
    for (int i=0; i<3; i++) note(1,bass[i][0],0,7,bass[i][1],bass[i][2],i ? 3*TICKS : 5*TICKS);
    for (int t=PAD_TRACK; t<=BASS_TRACK; t++) {
        s.order[0][t]=t;
        s.chain[t][0]=t-PAD_TRACK;
        s.harmony[t].follow=FOLLOW_CHORD;
    }
    s.order[0][KIT]=KIT;
    s.chain[KIT][0]=2;
    s.harmony[RUN].follow=s.harmony[SKIN].follow=FOLLOW_BOTH;
    s.harmony[CUES].follow=FOLLOW_CHORD;
}

static void act(int bars, int quiet, const char *line, const char *more) {
    int id=scene_add(&s,quiet);
    SongScene *c=&s.arrangement.scene[id];
    c->bars=bars;
    c->sounds=1; // The marble run and the skin change between scenes
    c->transition=SCENE_CUT;
    c->caption[0].bar=1;
    strcpy(c->caption[0].line[0],line);
    strcpy(c->caption[0].line[1],more);
}

int main(void) {
    song_init(&s);
    s.bpm=100;
    s.root=45;
    s.scale=MINOR_PENT;
    s.seed=76;
    s.progression=(Progression){4,{{0,MIN7,2},{8,MAJ7,2},{3,MAJ7,2},{10,DOM7,2}}};
    s.enabled=(1<<USED)-1;
    parts();
    const int volume[]={62,66,58,62,46,56}, room[]={18,8,38,30,36,0}, echo[]={14,0,26,20,0,0};
    for (int t=0; t<USED; t++) {
        s.volume[t]=volume[t];
        s.send[t][0]=echo[t];
        s.send[t][1]=room[t];
    }
    s.bus[FEEDBACK]=38; s.bus[DELAY_MIX]=28; s.bus[ROOM_MIX]=28;
    s.fx[PING_PONG]=s.fx[LIMITER]=1;
    s.fx[COMP_ON]=s.fx[COMP_RATIO]=1;
    s.fx[COMP_AMOUNT]=14; s.fx[COMP_MAKEUP]=2;
    s.fx[WARMTH]=50; s.fx[GLUE]=20; s.fx[EQ_LOW]=1; s.fx[EQ_HIGH]=2;
    int mod[][ROUTE_FIELDS]={{game_base(SKIN)+SKIN_ENERGY,PAD_TRACK,MOD_CUTOFF,35},
                             {game_base(CUES)+CUE_ENERGY,CUES,MOD_ROOM_SEND,-30},
                             {game_base(RUN)+RUN_EXIT,RUN,MOD_PAN,40}};
    memcpy(s.mod,mod,sizeof mod);
    int *run=s.source[RUN].param, *skin=s.source[SKIN].param;
    act(8,1<<KIT|1<<CUES|1<<SKIN|1<<BASS_TRACK,"T1 / SIXTEEN MARBLES, THEN IT IS BACK","THE RARE NOTES ARE THE OUTER EXITS");
    act(8,1<<CUES,"T4 / THE DRUMS STRIKE A SKIN","T2 PLAYS IT, THE WAVES PLAY THE NOTES");
    act(8,1<<RUN|1<<SKIN,"T3 / ONE BREAK, THEN ONLY COLLISIONS","THE HARDER THE HIT, THE LOUDER");
    run[RUN_ROWS]=5; run[RUN_START]=11; skin[SKIN_LAYOUT]=MARKS_SCATTERED;
    act(12,0,"ALL TOGETHER","STEER ONE / FLIP, AIM OR STRIKE");
    run[RUN_ROWS]=3; run[RUN_START]=0; run[RUN_EVERY]=4; skin[SKIN_FROM]=SKIN_CLOCK; skin[SKIN_EVERY]=16;
    act(4,1<<KIT|1<<CUES|1<<BASS_TRACK,"THE LAST MARBLES","");
    return !song_save(&s,"build/games.tfly");
}
