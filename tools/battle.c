// SPDX-License-Identifier: GPL-3.0-or-later
// Proving Ground: four BATTLE tracks play an invented match over a pad, a
// bass and a small kit. The scenes follow the acts of tools/fake_battle.py.
// make battle-song writes app/songs/battle.tfly.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { BOOM, FIRE, ROCKETS, HULL, PAD_TRACK, BASS_TRACK, KIT };
static Song s;

static int *sound(int id, const char *name) {
    for (int i=0; i<PRESETS; i++) if (!strcmp(name,preset[i].name)) {
        s.instrument[id]=preset_sound(i);
        return s.instrument[id].param;
    }
    assert(0);
    return NULL;
}

static int *hears(int t, const char *patch, unsigned kinds, int grid, int gap, int hold) {
    sound(t,patch);
    int *p=s.source[t].param;
    p[SOURCE_TYPE]=BATTLE;
    p[PATCH_ID]=t;
    for (int k=0; k<BATTLE_KINDS; k++) p[HEAR_KIND+k]=(kinds>>k)&1;
    p[FIGHT_GRID]=grid; p[FIGHT_GAP]=gap; p[FIGHT_HOLD]=hold;
    p[FIGHT_END]=FIGHT_STOP;
    return p;
}

static void note(int p, int step, int lane, int patch, int pitch, int level, int gate) {
    s.phrase[p][step][lane]=make_step(pitch,patch,level,gate ? GATE : NONE,gate,0);
}

static void battle_tracks(void) {
    int *p=hears(BOOM,"808 bloom",1u<<BLAST_MIDDLE|1u<<BLAST_LARGE|1u<<STATION_LOST,GRID_8,2,12);
    p[FIGHT_PITCH]=PITCH_ROOT; p[FIGHT_OCTAVE]=-1; p[FIGHT_ACCENT]=70; p[FIGHT_FEEL]=60; p[FIGHT_FAR]=FAR_OFF;
    p=hears(FIRE,"Pluck cascade",1u<<SHOT_BURST,GRID_16,1,2);
    p[FIGHT_RANGE]=11; p[FIGHT_WIDTH]=95; p[FIGHT_FEEL]=85; p[FIGHT_FAR]=FAR_BOTH;
    p=hears(ROCKETS,"Glass drop",1u<<MISSILE_LAUNCH|1u<<MISSILE_HIT|1u<<GATE_JUMP,GRID_8,1,6);
    p[FIGHT_PITCH]=PITCH_SIDE; p[FIGHT_RANGE]=10; p[FIGHT_OCTAVE]=1; p[FIGHT_WIDTH]=80;
    p=hears(HULL,"Log tap",1u<<BLAST_SMALL|1u<<STATION_HIT,GRID_16,2,2);
    p[FIGHT_PITCH]=PITCH_POWER; p[FIGHT_RANGE]=8; p[FIGHT_WIDTH]=60;
    s.harmony[BOOM].follow=FOLLOW_CHORD;
    s.harmony[FIRE].follow=FOLLOW_BOTH;
    s.harmony[ROCKETS].follow=FOLLOW_CHORD;
}

static void parts_below(void) {
    int *p=sound(8,"Warm mist");
    p[CUTOFF]=1700;
    p=sound(9,"Port bass");
    p[CUTOFF]=520;
    sound(10,"Clay kick");
    p=sound(11,"Shut hat");
    p[PAN]=18;
    sound(12,"Hand clap");
    for (int k=0; k<3; k++) note(0,0,k,8,(int[]){50,57,65}[k],66,STEPS*TICKS);
    for (int i=0; i<STEPS; i+=2) note(1,i,0,9,i%8==6 ? 45 : 38,i%4 ? 64 : 84,8);
    for (int i=0; i<STEPS; i++) {
        if (!(i%4)) note(2,i,0,10,60,i ? 84 : 92,0);
        if (i%4==2) note(2,i,1,11,60,58,0);
        else if (i%2) note(2,i,1,11,60,34,0);
        if (i%8==4) note(2,i,2,12,60,54,0);
    }
    for (int t=PAD_TRACK; t<=KIT; t++) {
        s.order[0][t]=t;
        for (int j=0; j<4; j++) s.chain[t][j]=t-PAD_TRACK;
    }
    s.harmony[PAD_TRACK].follow=s.harmony[BASS_TRACK].follow=FOLLOW_CHORD;
}

int main(void) {
    song_init(&s);
    s.bpm=120;
    s.root=50;
    s.scale=MINOR;
    s.seed=74;
    s.progression=progressions[3];
    s.enabled=(1<<(KIT+1))-1;
    battle_tracks();
    parts_below();
    const int volume[]={66,92,88,34,68,58,50}, room[]={12,20,34,18,38,0,6}, echo[]={0,26,18,8,0,0,0};
    for (int t=0; t<=KIT; t++) {
        s.volume[t]=volume[t];
        s.send[t][0]=echo[t];
        s.send[t][1]=room[t];
    }
    s.bus[FEEDBACK]=38; s.bus[DELAY_MIX]=30; s.bus[ROOM_MIX]=26;
    s.fx[PING_PONG]=1;
    s.fx[LIMITER]=1;
    s.fx[COMP_ON]=s.fx[COMP_RATIO]=1;
    s.fx[COMP_AMOUNT]=14; s.fx[COMP_MAKEUP]=4;
    s.fx[WARMTH]=60; s.fx[GLUE]=20; s.fx[EQ_LOW]=2; s.fx[EQ_HIGH]=3;
    int mod[][ROUTE_FIELDS]={{battle_base(BOOM)+FIGHT_HEAT,PAD_TRACK,MOD_CUTOFF,34},
                             {battle_base(BOOM)+FIGHT_HEAT,BASS_TRACK,MOD_CUTOFF,40},
                             {battle_base(BOOM)+FIGHT_BLOW,FIRE,MOD_DELAY_SEND,45}};
    memcpy(s.mod,mod,sizeof mod);
    const struct { int bars, quiet; const char *line; } act[]={
        {4,1<<BASS_TRACK|1<<KIT,"TWO SCOUTS MEET"},{6,1<<KIT,"FIRST SKIRMISH"},
        {3,1<<BASS_TRACK|1<<KIT,"BOTH SIDES REGROUP"},{5,0,"THE FLEETS ARRIVE"},
        {8,0,"THE STATION UNDER FIRE"},{4,1<<BASS_TRACK|1<<KIT,"HOME THROUGH THE GATE"}
    };
    for (unsigned i=0; i<sizeof act/sizeof *act; i++) {
        int id=scene_add(&s,act[i].quiet);
        SongScene *c=&s.arrangement.scene[id];
        c->bars=act[i].bars;
        c->transition=SCENE_CUT;
        c->caption[0].bar=1;
        strcpy(c->caption[0].line[0],act[i].line);
    }
    return !song_save(&s,"build/battle/song.tfly");
}
