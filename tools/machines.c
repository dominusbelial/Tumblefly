// SPDX-License-Identifier: GPL-3.0-or-later
// Greenhouse Clock: a train of wheels, a kit played by a second train, a
// pinball table and a growing plant over a pad and a bass.
// make machines-song writes app/songs/machines.tfly.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { CLOCKWORK, KIT, ARCADE, FERN, PAD_TRACK, BASS_TRACK, USED };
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

static void wheels(int *p, const int teeth[WHEELS], const int note[WHEELS]) {
    memcpy(p+GEAR_TEETH,teeth,WHEELS*sizeof *teeth);
    memcpy(p+GEAR_NOTE,note,WHEELS*sizeof *note);
}

static void note(int p, int step, int lane, int patch, int pitch, int level, int gate) {
    s.phrase[p][step][lane]=make_step(pitch,patch,level,GATE,gate,0);
}

static void parts(void) {
    int *p=tool(CLOCKWORK,GEARS,"Marimba");
    wheels(p,(int[]){3,5,8,16},(int[]){11,9,7,4});
    p[GEAR_HOLD]=2; p[GEAR_ACCENT]=80;
    // Four drums on one train. The kick has a tooth for every beat.
    p=tool(KIT,GEARS,"Clay kick");
    wheels(p,(int[]){4,3,5,7},(int[]){0,0,0,0});
    p[GEAR_DRUMS]=1; p[GEAR_ACCENT]=45; p[GEAR_HOLD]=1;
    const char *kit[]={"Clay kick","Shut hat","Stick rim","Log tap"};
    s.pad_count[KIT]=WHEELS;
    for (int i=0; i<WHEELS; i++) {
        int *a=sound(8+i,kit[i]);
        a[PAN]=(int[]){0,24,-30,38}[i];
        if (i) a[GAIN]=a[GAIN]*(i==3 ? 60 : 45)/100;
        s.pads[KIT][i]=8+i;
    }
    p=tool(ARCADE,PINBALL,"Glass drop");
    p[PIN_TABLE]=12; p[PIN_BUMPERS]=8; p[PIN_SLOPE]=52; p[PIN_KICK]=80; p[PIN_RANGE]=11; p[PIN_NEXT]=NEXT_BAR; p[PIN_LONGEST]=3;
    p=tool(FERN,PLANT,"Moon harp");
    p[PLANT_RULE]=0; p[PLANT_ORDER]=3; p[PLANT_GROW]=8; p[PLANT_THEN]=GROWN_HOLD;
    p[PLANT_TURN]=2; p[PLANT_LIFT]=2; p[PLANT_CHANGE]=20; p[PLANT_SEED]=5; p[PLANT_HOLD]=3;
    int *a=sound(6,"Warm mist");
    a[CUTOFF]=1500;
    a=sound(7,"Port bass");
    a[CUTOFF]=460;
    for (int k=0; k<3; k++) note(0,0,k,6,(int[]){48,55,64}[k],62,STEPS*TICKS);
    const int bass[][3]={{0,36,86},{6,36,60},{10,43,70},{14,36,58}};
    for (int i=0; i<4; i++) note(1,bass[i][0],0,7,bass[i][1],bass[i][2],i==3 ? 2*TICKS : 4*TICKS);
    for (int t=PAD_TRACK; t<=BASS_TRACK; t++) {
        s.order[0][t]=t;
        s.chain[t][0]=t-PAD_TRACK;
        s.harmony[t].follow=FOLLOW_CHORD;
    }
    s.harmony[CLOCKWORK].follow=s.harmony[FERN].follow=FOLLOW_BOTH;
    s.harmony[ARCADE].follow=FOLLOW_CHORD;
}

static void act(int bars, int quiet, const char *line, const char *more) {
    int id=scene_add(&s,quiet);
    SongScene *c=&s.arrangement.scene[id];
    c->bars=bars;
    c->sounds=1; // Each scene has its own plant
    c->transition=SCENE_CUT;
    c->caption[0].bar=1;
    strcpy(c->caption[0].line[0],line);
    strcpy(c->caption[0].line[1],more);
}

int main(void) {
    song_init(&s);
    s.bpm=108;
    s.root=48;
    s.scale=DORIAN;
    s.seed=75;
    s.progression=(Progression){4,{{0,MIN7,2},{5,DOM7,2},{10,MAJ7,2},{7,MIN7,2}}};
    s.enabled=(1<<USED)-1;
    parts();
    const int volume[]={60,64,60,60,46,56}, room[]={18,6,34,28,36,0}, echo[]={10,0,28,18,0,0};
    for (int t=0; t<USED; t++) {
        s.volume[t]=volume[t];
        s.send[t][0]=echo[t];
        s.send[t][1]=room[t];
    }
    s.bus[FEEDBACK]=36; s.bus[DELAY_MIX]=28; s.bus[ROOM_MIX]=26;
    s.fx[PING_PONG]=s.fx[LIMITER]=1;
    s.fx[COMP_ON]=s.fx[COMP_RATIO]=1;
    s.fx[COMP_AMOUNT]=14; s.fx[COMP_MAKEUP]=2;
    s.fx[WARMTH]=50; s.fx[GLUE]=20; s.fx[EQ_LOW]=1; s.fx[EQ_HIGH]=2;
    int mod[][ROUTE_FIELDS]={{machine_base(FERN)+PLANT_GROWN,PAD_TRACK,MOD_CUTOFF,30},
                             {machine_base(ARCADE)+PIN_HEIGHT,ARCADE,MOD_PAN,50},
                             {machine_base(CLOCKWORK)+GEAR_MEET,CLOCKWORK,MOD_ROOM_SEND,40}};
    memcpy(s.mod,mod,sizeof mod);
    int *plant=s.source[FERN].param;
    act(6,1<<KIT|1<<ARCADE|1<<FERN|1<<BASS_TRACK,"T1 / FOUR WHEELS START TOGETHER","LISTEN FOR THE LONG AND THE SHORT ONE");
    act(10,1<<KIT|1<<ARCADE,"T4 / A SEED BECOMES A PHRASE","EVERY BRANCH REPEATS IT HIGHER UP");
    plant[PLANT_GROW]=1;
    act(8,1<<CLOCKWORK,"T3 / A BALL FROM BAR TO BAR","T2 / THE DRUMS ARE GEARS TOO");
    plant[PLANT_GROW]=2; plant[PLANT_THEN]=GROWN_PRUNE; plant[PLANT_STAY]=4;
    act(12,0,"ALL TOGETHER","STEER ONE / HOLD, FLIP OR PRUNE");
    plant[PLANT_GROW]=1; plant[PLANT_ORDER]=2; plant[PLANT_THEN]=GROWN_HOLD;
    act(4,1<<KIT|1<<ARCADE|1<<BASS_TRACK,"THE CLOCK AND THE FERN REMAIN","");
    return !song_save(&s,"build/machines.tfly");
}
