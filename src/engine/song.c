// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "presets.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include <unistd.h>

const char *const type_name[TYPES]={"Sine","Pulse","Saw","Triangle","Noise","FM","Sample",
                                    "Pluck","Drum","Wavetable","Supersaw","Organ","Mallet","Granular",
                                    "Ensemble","Voice","Pipe","Membrane","Analog","Chip"};
const char *const filter_name[FILTERS]={"LP","HP","BP","Notch","Ladder"};
const int param_min[PARAMS] = {0,0,-100,0,0,0,0,30,0,1,1,0,0,
    [LOOP_END]=1,[ZONES]=1,[SPLIT2]=1,[SPLIT3]=2,[SPLIT4]=3,[UNISON]=1,[GRAIN_MS]=10,[TRANSPOSE]=-24,[TRIM]=-12};
const int param_max[PARAMS] = {TYPES-1,100,100,5000,5000,100,5000,20000,100,99,16,100,SAMPLES-1,
    127,100,1,999,1000,4, 125,63,127,126,63,127,127,63,127,
    100,100,100,100, DRUMS-1,100,100,100,100,100, 100, 7,100,100,100,
    100,100,100,100,100,100,100, MATERIALS-1,100,100, 250,100,100,100,24,
    FILTERS-1, 100,100,100, 100,100,100, 100,100, 100,100,100, 100,500,100,100, 2,3,15,[TRIM]=24};
const int field_min[FIELDS] = {EMPTY,0,0,0,0,0};
const int field_max[FIELDS] = {OFF,INSTRUMENTS-1,100,EFFECTS-1,65535,TICKS-1};
const Instrument default_instrument = {.param={SINE,70,0,5,140,60,180,12000,10,50,2,25,0,
    60,100,0,0,1000,1, 48,1,48,60,2,60,72,3,72,
    25,65,30,10, KICK,65,25,30,55,52, 35, 7,34,65,70,
    90,54,32,22,12,20,40, WOOD,60,50, 80,80,40,20,0,
    LP, 38,55,12, 0,12,55, 32,15, 50,40,65, 50,0,20,0, CHIP_PULSE,2,0}};

int sample_zone(const int *p, int note) {
    int z=0;
    while (z+1<p[ZONES] && note>=p[SPLIT2+3*z]) z++;
    return z;
}

bool instrument_reserved(const Instrument *bank, int slot) {
    for (int i=0; i<INSTRUMENTS; i++) {
        if (*bank[i].folder) continue;
        const int *p=bank[i].param;
        if (p[TYPE]==GRANULAR && p[SLOT]==slot) return true;
        if (p[TYPE]==SAMPLE) for (int z=0; z<p[ZONES]; z++)
            if (p[zone_slot(z)]==slot) return true;
    }
    return false;
}
bool sample_reserved(const Song *s, int slot) {
    for (int i=0; i<s->arrangement.count; i++)
        if (instrument_reserved(s->arrangement.scene[i].state.instrument,slot)) return true;
    return instrument_reserved(s->instrument,slot);
}

bool song_needs_pack(const Song *s) {
    for (int i=-1; i<s->arrangement.count; i++) {
        const Instrument *bank=i<0 ? s->instrument : s->arrangement.scene[i].state.instrument;
        for (int j=0; j<INSTRUMENTS; j++) if (bank[j].param[SLOT]>=SAMPLES) return true;
    }
    return false;
}

const Step empty_step = {.note=EMPTY,.level=100};

const int source_min[SETTINGS]={0,0,0, 3,-40,0,0,0,0,1,0, 10,1,0,1,0,0,0,
    1,0,1,1,0,0, 4,0,0,0, 0,1,0,1,0,0,
    [N_BOBS]=4,0,1,10,0,0, 50,50,30,0,1,0, 1,40,3,0,0,0, 8,0,10,4,1,0, 1,1,0,
    1,0,0,0,1,0,0, 1,0,0,0,1,0,0, 1,0,0,0,1,0,0, 1,0,0,0,1,0,0,
    [L_START]=-SLICES,1,0,1,0,1,0,1,0,
    [BALL_COUNT]=1,50,1,0,0,-100,2,-4, 0,0,0,0,
    [MAP_R]=2800,0,1,0,1,0, [CELL_RULE]=0,8,0,1,0,0,0, 0,0,
    [MASSES]=6,1,1,0,0,0, [MAGNETS]=3,1,1,1, [GRID_SIZE]=6,0,0,1,0,
    [BIRTH_RATE]=1,1,4,0,0, [LEARN_MODE]=LISTEN,1,0,16,0,1,
    [HEAR_KIND]=0,0,0,0,0,0,0,0,0, FIGHT_SECONDS,FIGHT_STOP,0,GRID_4,1,1, PITCH_FIGURE,1,-3,FAR_OFF,0,0,1,0,
    [GEAR_WHEELS]=2,3,3,3,3,0,0,0,0,GRID_4,-3,1,0,0, [PIN_BUMPERS]=3,0,10,0,0,FREE,NEXT_BEAT,1,3,-3,CALL_OFF,
    [PLANT_RULE]=0,2,1,GROWN_HOLD,0,0,0,0,GRID_4,-3,1,0,
    [RUN_ROWS]=2,0,1,GRID_4,1,0,RUN_ACROSS,1,-3,1,0, [CUE_BALLS]=3,RACK_TRIANGLE,0,0,-45,0,0,0,FREE,NEXT_ONE_BAR,3,-3,1,
    [SKIN_FROM]=SKIN_CLOCK,1,10,0,0,2,0,2,MARKS_LINE,0,FREE,1,-3,1,
    [BOLT_SKY]=0,1,0,NEXT_BEAT,GRID_8,4,0,0,0,RETURN_OFF,0,5,-3,1,1, [TIDE_MOON1]=1,1,0,0,0,3,40,TIDE_BOTH,GRID_4,1,0,-3,1,
    [SLIME_PLACES]=0,3,1,GRID_4,0,1,0,0,1,0,-3,1,
    [TUBE_COUNT]=1,1,0,0,0,0,0,1,0,-3,1, 0,0,0,DETAIL_LIGHT,KNOCK_BAMBOO,
    [SEA_WEATHER]=SEA_CALM,0,1,1,10,1,-100,GRID_4,5,0,-3,1, 0,0,0,DETAIL_LIGHT,
    [STORM_SKY]=0,0,0,0,1,0,NEXT_BEAT,4,0,0,5,-3,1,1, 0,0,0,DETAIL_LIGHT,THUNDER_ROLLING, 0,
    [DNA_GENE]=0,1,0,GRID_4,2,0,0,0,0,0};
const int source_max[SETTINGS]={SOURCES-1,INSTRUMENTS-1,1, SIDES,40,2500,BALLS,1500,100,4,2,
                                45,30,2,4,100,1,1,
    PLANETS,GOLDEN,7,4,80,50, FLIES,100,100,2, SEEDS,100,3,VOICES,MIRROR,1, 65535,65535,1,
    BOBS,2,4,100,100,1, 200,200,175,100,20,1, 60,180,STONES,2,100,2, BOIDS,100,100,8,12,2, LOOPS,LOOPS,65535,
    32,32,31,24,100,100,100, 32,32,31,24,100,100,100, 32,32,31,24,100,100,100, 32,32,31,24,100,100,100,
    LENGTH_DETECT,FIT_REPITCH,999,1000,RESTART_FREE,64,100,4,KEY_CHORD,10,1,
    [BALL_COUNT]=4,95,16,1,DROP_BAR,100,4,4, 24,24,24,24,
    [MAP_R]=4000,2,4,MAP_BOTH,99,1, [CELL_RULE]=255,32,2,VOICES,1,CELL_PREVIOUS,1, 65535,65535,
    [MASSES]=MAX_MASSES,100,100,100,5,100, [MAGNETS]=MAX_MAGNETS,100,100,8,
    [GRID_SIZE]=MAX_GRID,2,GRAIN_STICK,VOICES,GRAIN_DRUMS,
    [BIRTH_RATE]=100,100,32,100,100, [LEARN_MODE]=RESPOND,2,100,MEMORY_NOTES,100,8,
    [HEAR_KIND]=1,1,1,1,1,1,1,1,1, FIGHT_TEMPO,FIGHT_REPEAT,100,GRID_32,16,32, PITCH_ROOT,24,3,FAR_BOTH,100,100,127,100,
    [GEAR_WHEELS]=WHEELS,16,16,16,16,24,24,24,24,GRID_32,3,16,100,1, [PIN_BUMPERS]=BUMPERS,99,100,100,100,THIRTY_SECOND,NEXT_TWO_BARS,16,24,3,CALL_BOTH,
    [PLANT_RULE]=PLANT_RULES-1,4,32,GROWN_AGAIN,16,4,7,100,GRID_32,3,16,99,
    [RUN_ROWS]=RUN_ROWS_MAX,99,4,GRID_32,8,3,RUN_DRUMS,4,3,16,100, [CUE_BALLS]=CUE_MAX,RACK_SCATTERED,99,1,45,100,100,100,THIRTY_SECOND,NEXT_4_BARS,24,3,16,
    [SKIN_FROM]=TRACKS,32,100,100,100,32,100,MARKS,MARKS_SCATTERED,100,THIRTY_SECOND,4,3,16,
    [BOLT_SKY]=99,32,100,NEXT_TWO_BARS,GRID_32,BOLT_STEPS_MAX,BOLT_FORKS_MAX,100,100,RETURN_CHORD,3,28,3,8,32,
    [TIDE_MOON1]=32,32,100,15,100,TIDE_MARKS_MAX,100,TIDE_FALLING,GRID_32,4,100,3,32,
    [SLIME_PLACES]=99,SLIME_SPOTS_MAX,SLIME_MAX,GRID_32,100,32,32,1,4,100,3,16,
    [TUBE_COUNT]=TUBES_MAX,32,100,100,100,GRID_32+1,100,4,100,3,16, 1,1,100,DETAIL_FULL,KNOCKS-1,
    [SEA_WEATHER]=WEATHERS-1,WEATHERS,64,16,100,9,100,GRID_32,24,4,3,16, 1,1,100,DETAIL_FULL,
    [STORM_SKY]=99,STORM_FARTHEST,STORM_FARTHEST,64,32,100,NEXT_TWO_BARS,BOLT_STEPS_MAX,100,100,28,3,16,32, 1,1,100,DETAIL_FULL,THUNDERS-1, 65535,
    [DNA_GENE]=DNA_FILE+DNA_SLOTS-1,DNA_LETTERS/3,DNA_LETTERS/3,GRID_32,8,2,100,100,1,1};
const Source default_source={.param={0,0,0, 6,6,900,1,70,100,2,FREE, 28,5,2,2,100,1,0,
    3,THREE_FOUR_FIVE,2,1,0,0, 12,34,70,1, CONWAY,28,1,3,RANDOM_GRID,1,
    [N_BOBS]=8,1,2,80,25,0, 100,100,145,0,6,0, 16,80,5,0,60,0, 24,50,55,6,3,1, 3,1,0,
    8,3,0,0,83,100,15, 16,5,2,4,67,85,20, 12,5,1,7,55,75,25, 16,7,3,10,50,70,20,
    0,FIT_TRIM,0,1000,RESTART_LOOP,4,100,1,KEY_OFF,4,0,
    [BALL_COUNT]=2,76,3,1,DROP_BEAT,0,3,0, 0,2,4,7,
    [MAP_R]=3820,2,2,MAP_MELODY,60,0, [CELL_RULE]=30,16,1,3,1,CELL_RANDOM,0, 256,0,
    [MASSES]=10,42,45,30,2,50, [MAGNETS]=3,60,10,2, [GRID_SIZE]=8,2,GRAIN_CENTRE,3,GRAIN_ROWS,
    [BIRTH_RATE]=50,50,8,50,0, [LEARN_MODE]=LISTEN,2,50,64,100,2,
    [HEAR_KIND]=1,1,1,1,1,1,1,1,1, FIGHT_SECONDS,FIGHT_REPEAT,100,GRID_16,2,4, PITCH_FIGURE,10,0,FAR_FILTER,70,70,1,0,
    [GEAR_WHEELS]=4,3,5,7,8,7,4,2,0,GRID_16,0,2,60,0, [PIN_BUMPERS]=7,0,50,70,85,SIXTEENTH,NEXT_BEAT,4,10,0,CALL_BOTH,
    [PLANT_RULE]=0,3,4,GROWN_PRUNE,4,2,2,25,GRID_16,0,2,0,
    [RUN_ROWS]=4,0,1,GRID_16,2,1,RUN_MIDDLE,2,0,2,50, [CUE_BALLS]=8,RACK_TRIANGLE,0,0,0,85,70,70,SIXTEENTH,NEXT_ONE_BAR,10,0,2,
    [SKIN_FROM]=SKIN_CLOCK,8,80,60,30,8,50,5,MARKS_SPIRAL,50,SIXTEENTH,2,0,2,
    [BOLT_SKY]=0,8,0,NEXT_BAR,GRID_32,10,3,45,40,RETURN_CHORD,1,15,0,1,8, [TIDE_MOON1]=4,5,60,0,20,7,90,TIDE_BOTH,GRID_16,2,50,-1,12,
    [SLIME_PLACES]=0,6,4,GRID_16,60,4,8,0,2,70,0,2,
    [TUBE_COUNT]=3,4,60,20,0,GRID_16+1,35,2,70,0,2, 1,1,70,DETAIL_FULL,KNOCK_BAMBOO,
    [SEA_WEATHER]=SEA_BREEZE,0,16,8,80,5,40,GRID_16,14,3,0,2, 1,1,70,DETAIL_FULL,
    [STORM_SKY]=0,6,1,16,8,50,NEXT_BAR,10,50,80,15,0,1,8, 1,1,80,DETAIL_FULL,THUNDER_MIXED, 0,
    [DNA_GENE]=PHIX_D,1,0,GRID_8,5,0,58,0,0,0},
    .stone={34,92,82,44,71,23,105,54}};

void pond_layout(Source *src) {
    static const uint8_t rows[2][STONES]={{17,52,87,122,29,74,101,40},{55,41,89,85,37,60,19,108}};
    int layout=src->param[LAYOUT];
    memcpy(src->stone,layout ? rows[layout-1] : default_source.stone,STONES);
}
const int route_min[ROUTE_FIELDS]={0,0,0,-100};
const int route_max[ROUTE_FIELDS]={INPUTS-1,TRACKS-1,DESTS-1,100};
const int lfo_min[LFO_FIELDS]={0,1,0}, lfo_max[LFO_FIELDS]={SHAPES-1,2000,64};
const int default_lfo[LFO_FIELDS]={LFO_SINE,100,0};

const int bus_min[]={0,0,0,0,0,0,-100}, bus_max[]={2,95,100,100,100,100,100};
const int default_bus[]={1,42,65,40,60,32,0};
const int fx_min[FX_FIELDS]={ [FREE_MS]=1,[DUCK_RELEASE]=10,[EQ_LOW]=-12,-12,-12,
                              [COMP_ATTACK]=1,[COMP_RELEASE]=10,[PUMP_MS]=10 };
const int fx_max[FX_FIELDS]={D_MS,1500,1,HALL,100,200,100,
                             PULSE_KEY,100,100,2000,TRACK_MASK,100,1,100,12,12,12,
                             1,36,2,100,2000,18,1,
                             1,TRACKS,PUMP_AUDIO,TRACK_MASK,100,PUMP_2,3000,PUMP_SLOW};
const int default_fx[FX_FIELDS]={ [FREE_MS]=375,[HALL_SIZE]=65,[PRE_DELAY]=16,[HALL_DAMP]=45,
                                  [DUCK_ATTACK]=5,[DUCK_RELEASE]=250,
                                  [COMP_AMOUNT]=12,[COMP_ATTACK]=10,[COMP_RELEASE]=150,
                                  [PUMP_DEPTH]=50,[PUMP_TIME]=PUMP_8,[PUMP_MS]=250 };
const int output_min[]={0,1,1,0,0,0,40,40}, output_max[]={SCORE,20000,2160000,1,1,1,300,300};
const int default_output[]={WHOLE_SONG,8,15740,0,0,0,100,125};

bool track_has_notes(const Song *s, int t) {
    for (int row=0; row<ROWS; row++) {
        int c=s->order[row][t];
        if (c==EMPTY) continue;
        for (int i=0; i<STEPS; i++) {
            int p=s->chain[c][i];
            if (p==EMPTY) continue;
            for (int k=0; k<STEPS*VOICES; k++)
                if ((unsigned)s->phrase[p][k/VOICES][k%VOICES].note<OFF) return true;
        }
    }
    return false;
}

int row_bars(const Song *s, int row) {
    for (int j=STEPS-1; j>0; j--) for (int t=0; t<TRACKS; t++) {
        if (!track_enabled(s,t)) continue;
        int chain=s->order[row][t];
        if (chain!=EMPTY && s->chain[chain][j]!=EMPTY) return j+1;
    }
    return 1;
}

int song_bars(const Song *s) {
    int last=0, bars=0;
    for (int i=0; i<ROWS; i++) for (int t=0; t<TRACKS; t++)
        if (track_enabled(s,t) && s->order[i][t]!=EMPTY) last=i;
    for (int i=0; i<=last; i++) bars+=row_bars(s,i);
    return bars;
}

void song_init(Song *s) {
    memset(s,0,sizeof *s);
    s->bpm=120;
    for (int t=0; t<TRACKS; t++) s->arpeg[t]=default_arpeg;
    for (int t=0; t<TRACKS; t++) s->midi[t].channel=t+1;
    s->enabled=TRACK_MASK;
    memcpy(s->fx,default_fx,sizeof s->fx);
    memcpy(s->bus,default_bus,sizeof s->bus);
    memcpy(s->output,default_output,sizeof s->output);
    s->root=50;
    s->tuning=tuning_builtin(TET,440);
    s->seed=1;
    for (int t=0; t<TRACKS; t++) s->feel[t].swing=EMPTY;
    for (int t=0; t<TRACKS; t++) s->harmony[t].octave=2;
    for (int t=0; t<TRACKS; t++) s->source[t]=default_source;
    for (int i=0; i<LFOS; i++) memcpy(s->lfo[i],default_lfo,sizeof default_lfo);
    for (int t=0; t<TRACKS; t++) s->volume[t] = 80;
    for (int i=0; i<ROWS; i++)
        for (int t=0; t<TRACKS; t++) s->order[i][t] = EMPTY;
    for (int i=0; i<CHAINS; i++)
        for (int j=0; j<STEPS; j++) s->chain[i][j] = EMPTY;
    for (int i=0; i<PHRASES; i++)
        for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) s->phrase[i][j][k]=empty_step;
    for (int i=0; i<INSTRUMENTS; i++) s->instrument[i] = default_instrument;
}

static bool valid(const int *v, const int *lo, const int *hi, int count) {
    for (int i=0; i<count; i++) if (v[i]<lo[i] || v[i]>hi[i]) return false;
    return true;
}

static bool parse_record(Song *s, const char *key, const int *v, int n, int version, unsigned tracks) {
    unsigned chains=version<7 ? LEGACY_IDS : CHAINS, phrases=version<7 ? LEGACY_IDS : PHRASES;
    if (!strcmp(key,"mix") && n==(int)tracks+1 && v[0]>=40 && v[0]<=300) {
        s->bpm = v[0];
        for (unsigned i=0; i<tracks; i++) {
            if (v[i+1]<0 || v[i+1]>100) return false;
            s->volume[i] = v[i+1];
        }
    } else if (!strcmp(key,"#tf-rhythm") && n==8 && (unsigned)v[0]<METERS &&
               v[1]>=0 && v[1]<meters[v[0]].groups && (unsigned)v[2]<=75 && (unsigned)v[3]<=1 &&
               (unsigned)v[4]<=100 && (unsigned)v[5]<=100 && (unsigned)v[6]<=100 && (unsigned)v[7]<=1) {
        s->rhythm=(Rhythm){v[0],v[1],v[2],v[3],v[4],v[5],v[6],v[7]};
    } else if (!strcmp(key,"#tf-feel") && n==5 && (unsigned)v[0]<tracks && (unsigned)v[1]<RATES &&
               v[2]>=-1 && v[2]<=75 && (unsigned)v[3]<=20 && (unsigned)v[4]<=30) {
        s->feel[v[0]]=(Feel){v[1],v[2],v[3],v[4]};
    } else if (!strcmp(key,"#tf-loop") && n==2+BALL_COUNT-L_LENGTH && (unsigned)v[0]<tracks &&
               (unsigned)v[1]<=1 && valid(v+2,source_min+L_LENGTH,source_max+L_LENGTH,n-2) &&
               v[2+L_START-L_LENGTH]<v[2+L_END-L_LENGTH]) {
        int *p=s->source[v[0]].param;
        if (v[1]) p[SOURCE_TYPE]=LOOP;
        memcpy(p+L_LENGTH,v+2,(n-2)*sizeof(int));
    } else if (!strcmp(key,"#tf-chord") && n==3 && s->progression.count<CHORDS &&
               (unsigned)v[0]<12 && (unsigned)v[1]<QUALITIES && (v[2]==1 || v[2]==2 || v[2]==4)) {
        s->progression.chord[s->progression.count++]=(Chord){v[0],v[1],v[2]};
    } else if (!strcmp(key,"#tf-harmony") && n==5 && (unsigned)v[0]<tracks &&
               (unsigned)v[1]<FOLLOWS && (unsigned)v[2]<HARMONIES && (unsigned)v[3]<ROLES &&
               (unsigned)v[4]<=5) {
        s->harmony[v[0]]=(Harmony){v[1],v[2],v[3],v[4]};
    } else if (!strcmp(key,"order") && n==3 &&
               (unsigned)v[0]<(version==1 ? 16u : ROWS) && (unsigned)v[1]<tracks && (unsigned)v[2]<chains) {
        s->order[v[0]][v[1]] = v[2];
    } else if (!strcmp(key,"chain") && n==3 &&
               (unsigned)v[0]<chains && (unsigned)v[1]<STEPS && (unsigned)v[2]<phrases) {
        s->chain[v[0]][v[1]] = v[2];
    } else if (!strcmp(key,"step") || (version>=2 && !strcmp(key,"lane"))) {
        int extra=!strcmp(key,"lane");
        int width=version>=4 ? FIELDS : FIELDS-1;
        if (n!=width+2+extra || (unsigned)v[0]>=phrases || (unsigned)v[1]>=STEPS) return false;
        int lane=extra ? v[2] : 0;
        const int *f=v+2+extra;
        if (lane<extra || lane>=VOICES || !valid(f,field_min,field_max,width)) return false;
        if (version==1 && f[FX]>=GATE) return false;
        if (version>=4 && f[FX]==TEMPO && f[OFFSET]) return false;
        if (f[FX]==TEMPO ? (f[VALUE]<40 || f[VALUE]>300) :
            f[VALUE]>255 && (version<4 || f[FX]!=GATE)) return false;
        s->phrase[v[0]][v[1]][lane]=make_step(f[NOTE],f[INSTRUMENT],f[LEVEL],f[FX],f[VALUE],version>=4 ? f[OFFSET] : 0);
    } else if (version>=4 && !strcmp(key,"pads") && n>=2 && n<=PADS+1 && (unsigned)v[0]<tracks) {
        for (int i=1; i<n; i++) if ((unsigned)v[i]>=INSTRUMENTS) return false;
        memset(s->pads[v[0]],0,sizeof s->pads[v[0]]);
        s->pad_count[v[0]]=n-1;
        memcpy(s->pads[v[0]],v+1,(n-1)*sizeof(int));
    } else if (version>=2 && !strcmp(key,"key") && n==3 &&
               (unsigned)v[0]<128 && v[1]>=0 && v[2]>0 && v[2]<=20000) {
        s->root=v[0]; s->scale=v[1]<SCALES ? v[1] : CHROMATIC; s->seed=v[2];
    } else if (version>=2 && !strcmp(key,"source") && n==1+(version>=6 ? V6_SETTINGS : TWIN+1) &&
               (unsigned)v[0]<tracks && v[1]<=(version>=7 ? RINGS : version==6 ? LIFE : BUTTERFLY) &&
               valid(v+1,source_min,source_max,n-1)) {
        memcpy(s->source[v[0]].param,v+1,(n-1)*sizeof(int));
    } else if (version>=7 && !strcmp(key,"motion") && n==1+R_STEPS-V6_SETTINGS+STONES &&
               (unsigned)v[0]<tracks && valid(v+1,source_min+V6_SETTINGS,source_max+V6_SETTINGS,R_STEPS-V6_SETTINGS)) {
        Source *src=&s->source[v[0]];
        memcpy(src->param+V6_SETTINGS,v+1,(R_STEPS-V6_SETTINGS)*sizeof(int));
        if (src->param[SELECT_RING]>src->param[N_RINGS]) return false;
        for (int i=0; i<STONES; i++) {
            int cell=v[1+R_STEPS-V6_SETTINGS+i];
            if ((unsigned)cell>=STEPS*LIFE_ROWS || memchr(src->stone,cell,i)) return false;
            src->stone[i]=cell;
        }
    } else if (version>=7 && !strcmp(key,"rings") && n==1+LOOPS*RING_FIELDS && (unsigned)v[0]<tracks &&
               valid(v+1,source_min+R_STEPS,source_max+R_STEPS,n-1)) {
        for (int i=1; i<n; i+=RING_FIELDS)
            if (v[i+1]>v[i] || v[i+2]>=v[i]) return false;
        memcpy(s->source[v[0]].param+R_STEPS,v+1,(n-1)*sizeof(int));
    } else if (version>=6 && !strcmp(key,"cells") && n==1+STEPS && (unsigned)v[0]<tracks) {
        for (int i=0; i<STEPS; i++) {
            if ((unsigned)v[i+1]>255) return false;
            s->source[v[0]].cells[i]=v[i+1];
        }
    } else if (version>=2 && !strcmp(key,"lfo") && n==LFO_FIELDS+1 && (unsigned)v[0]<LFOS &&
               valid(v+1,lfo_min,lfo_max,LFO_FIELDS)) {
        memcpy(s->lfo[v[0]],v+1,LFO_FIELDS*sizeof(int));
    } else if (version>=2 && !strcmp(key,"mod") && n==ROUTE_FIELDS+1 && (unsigned)v[0]<MODS &&
               valid(v+1,route_min,route_max,ROUTE_FIELDS) && (unsigned)v[1+FROM]<MODEL_BASE && (version>=7 || (unsigned)v[1+FROM]<(version==6 ? V6_INPUTS : LFOS+6*tracks)) &&
               (unsigned)v[1+TARGET]<tracks && (version>=3 || v[1+DEST]<=MOD_SPEED) &&
               (version>=5 || v[1+DEST]<=MOD_FILTER)) {
        memcpy(s->mod[v[0]],v+1,ROUTE_FIELDS*sizeof(int));
    } else if (version>=3 && !strcmp(key,"bus") && n==BUS_FIELDS && valid(v,bus_min,bus_max,n)) {
        memcpy(s->bus,v,sizeof s->bus);
    } else if (version>=3 && !strcmp(key,"send") && n==3 && (unsigned)v[0]<tracks &&
               (unsigned)v[1]<=100 && (unsigned)v[2]<=100) {
        memcpy(s->send[v[0]],v+1,sizeof s->send[0]);
    } else if (version>=3 && !strcmp(key,"export") && n==EXPORT_FIELDS &&
               valid(v,output_min,output_max,n) && v[BPM_MIN]<=v[BPM_MAX]) {
        memcpy(s->output,v,sizeof s->output);
    } else if (version>=3 && !strcmp(key,"move") && n==6 && (unsigned)v[0]<MAX_STEPS &&
               (unsigned)v[1]<=4 && (unsigned)v[2]<=7 && abs(v[3])<=100 &&
               (unsigned)v[4]<(1u<<tracks) && (unsigned)v[5]<(1u<<tracks)) {
        Automation *a=&s->automation;
        if (a->count==MOVES || (a->count && a->move[a->count-1].step>=v[0])) return false;
        a->move[a->count++]=(Move){v[0],{v[1],v[2],v[3],v[4],v[5]}};
    } else if (version>=8 && !strcmp(key,"slices") && n>=3 && n<=SLICES+2 && (unsigned)v[0]<INSTRUMENTS) {
        Instrument *a=&s->instrument[v[0]];
        if (*a->folder || a->param[SLOT]>=SAMPLES || a->slices.count || a->param[TYPE]!=SAMPLE || a->param[LOOP_ON] || a->param[ZONES]!=1) return false;
        for (int i=1; i<n; i++)
            if (v[i]<0 || v[i]>(WAV_LIMIT-44)/2 || (i>1 && v[i]<=v[i-1])) return false;
        a->slices.count=n-2;
        memcpy(a->slices.frame,v+1,(n-1)*sizeof(int));
    } else if (!strcmp(key,"inst") && n==1+(version>=5 ? FILTER_TYPE : V4_PARAMS) &&
               (unsigned)v[0]<INSTRUMENTS && valid(v+1,param_min,param_max,n-1)) {
        const int *p=v+1;
        if (p[TYPE]>GRANULAR) return false;
        if (version<5 ? p[TYPE]>SAMPLE :
            p[LOOP_START]>=p[LOOP_END] || p[SPLIT2]>=p[SPLIT3] || p[SPLIT3]>=p[SPLIT4]) return false;
        memcpy(s->instrument[v[0]].param,p,(n-1)*sizeof(int));
    } else return false;
    return true;
}

// Tools added since v7, one row for each pair of records. A row ends where the
// next one starts, so a record keeps its width when a row is added before the
// last one, which only marks the ends.
typedef struct {
    int setting, kind, signal;
    const char *tag, *route;
} Family;
static const Family family[]={
    {BALL_COUNT,BOUNCING_BALL,MODEL_BASE,"#tf-model","#tf-model-mod"},
    {MASSES,SPRING_CHAIN,FORCE_BASE,"#tf-force","#tf-force-mod"},
    {BIRTH_RATE,PREDATOR_PREY,DUET_BASE,"#tf-duet","#tf-duet-mod"},
    {HEAR_KIND,BATTLE,BATTLE_BASE,"#tf-battle","#tf-battle-mod"},
    {GEAR_WHEELS,GEARS,MACHINE_BASE,"#tf-machine","#tf-machine-mod"},
    {RUN_ROWS,MARBLES,GAME_BASE,"#tf-game","#tf-game-mod"},
    {BOLT_SKY,LIGHTNING,NATURE_BASE,"#tf-nature","#tf-nature-mod"},
    {TUBE_COUNT,BAMBOO,WEATHER_BASE,"#tf-weather","#tf-weather-mod"},
    {DNA_GENE,DNA,DNA_BASE,"#tf-dna","#tf-dna-mod"},
    {SETTINGS,SOURCES,INPUTS,NULL,NULL}
};
enum { FAMILIES=sizeof family/sizeof *family-1, MEMORY_FAMILY=2 };

static int family_tag(const char *key) {
    for (int i=0; i<FAMILIES; i++) if (!strcmp(key,family[i].tag)) return i;
    return EMPTY;
}
static int family_route(const char *key) {
    for (int i=0; i<FAMILIES; i++) if (!strcmp(key,family[i].route)) return i;
    return EMPTY;
}

bool song_load(Song *s, const char *path, char *error, size_t size) {
    FILE *f = fopen(path,"rb");
    if (!f) { snprintf(error,size,"%s",strerror(errno)); return false; }
    return song_read(s,f,error,size);
}

// The first space after the bar delimits the text. Keep all subsequent
// spaces, including trailing ones, and sort cues while loading.
static bool read_caption(Arrangement *a, char *text) {
    int value[2];
    for (int i=0; i<2; i++) {
        text+=strspn(text," \t");
        if (*text<'0' || *text>'9') return false;
        long n=strtol(text,&text,10);
        if (n>SCENE_BARS || (*text!=' ' && *text!='\t')) return false;
        value[i]=n;
        text++;
    }
    if (value[0]>=a->count || !value[1]) return false;
    Caption *list=a->scene[value[0]].caption, cue={.bar=value[1]};
    int i=0;
    while (i<CAPTIONS && list[i].bar && list[i].bar<cue.bar) i++;
    if (list[CAPTIONS-1].bar || list[i].bar==cue.bar) return false;
    size_t len=strlen(text);
    if (len && text[len-1]=='\r') text[--len]=0;
    for (int j=0; text; j++) {
        if (j==2) return false;
        char *end=strchr(text,'|');
        if (end) *end++=0;
        if (strlen(text)>CAPTION_WIDTH || !text[strspn(text," ")]) return false;
        for (char *p=text; *p; p++) if (*p<32 || *p>126) return false;
        strcpy(cue.line[j],text);
        text=end;
    }
    memmove(list+i+1,list+i,(CAPTIONS-i-1)*sizeof cue);
    list[i]=cue;
    return true;
}

// Fixed field count and bounded text keep this a skippable v7 comment.
static bool read_vary(Song *s, char *line, bool prior, bool scope) {
    Variation *v=&s->vary;
    if (prior) {
        if (*s->title || s->prior_count>=V_HISTORY-1) return false;
        v=&s->prior[s->prior_count++];
    }
    uint32_t x[7+V_GROUPS+9];
    unsigned start=scope ? 7+V_GROUPS : 0, count=7+V_GROUPS+(prior || scope ? 9 : 0);
    for (unsigned i=start; i<count; i++) {
        char *word=strtok_r(i!=start ? NULL : line," \t\r",&line), *end;
        if (!word || *word<'0' || *word>'9') return false;
        errno=0;
        unsigned long n=strtoul(word,&end,10);
        if (errno || *end || n>UINT32_MAX) return false;
        x[i]=n;
    }
    if (scope || prior) {
        uint32_t *p=x+7+V_GROUPS;
        if (strtok_r(NULL," \t\r",&line) || (scope && !*s->title)) return false;
        v->scope=p[0]; v->id=p[1]; v->track=p[2]; v->row=p[3]; v->link=p[4];
        v->copy=p[5]; v->scene=p[6]; v->inherit=p[7]; v->result=p[8];
        if (!vary_valid(*v)) return false;
        if (scope) return true;
    }
    if (*s->title || x[1]>V_ALL || x[2]>V_WILD || x[3]>TRACK_MASK ||
        x[4]>TRACK_MASK || x[5]>V_ALL) return false;
    v->seed=x[0]; v->groups=x[1]; v->amount=x[2]; v->locks=x[3];
    v->drums=x[4]; v->overrides=x[5]; v->hash=x[6];
    memcpy(v->group,x+7,sizeof v->group);
    if (prior) return true;
    line[strcspn(line,"\r")]=0;
    if (!*line || strlen(line)>=sizeof s->title) return false;
    for (char *p=line; *p; p++) if (*p<32 || *p>126) return false;
    strcpy(s->title,line);
    return true;
}

// The event list is one block: a header and lines of packed events. Older
// builds skip both as comments. Each word is 5 hex digits of milliseconds,
// 1 of kind and 2 each of strength, side and depth.
static bool hex(const char *text, int n, unsigned *out) {
    for (*out=0; n--; text++) {
        int c=*text, x=c>='0' && c<='9' ? c-'0' : c>='a' && c<='f' ? c-'a'+10 : -1;
        if (x<0) return false;
        *out=*out<<4 | x;
    }
    return true;
}

// One bounded run of packed bases. The final run may have unused high bits.
static bool read_bases(Song *s, char *line, int *filled) {
    char *end;
    int field[3];
    for (int j=0; j<3; j++) {
        long x=strtol(line,&end,10);
        if (line==end || x<0 || x>DNA_LETTERS || *end!=' ') return false;
        field[j]=x;
        line=end+1;
    }
    int slot=field[0], n=field[1], at=field[2];
    if (slot>=DNA_SLOTS || !n || n%3 || filled[slot]!=at) return false;
    DnaFile *d=s->dna+slot;
    if (at && d->letters!=n) return false;
    int bytes=(n+3)/4, len=strcspn(line,"\r");
    if (!len || len%2 || at+len/2>bytes || (line[len] && line[len+1])) return false;
    d->letters=n;
    for (int j=0; j<len; j+=2) {
        unsigned x;
        if (!hex(line+j,2,&x)) return false;
        d->packed[at++]=x;
    }
    filled[slot]=at;
    return at!=bytes || !(n%4) || !(d->packed[bytes-1]>>(2*(n%4)));
}

static bool read_battle(Battle *b, int *filled, char *line, bool header) {
    char *word=strtok_r(line," \t\r",&line);
    int v[3]={0};
    for (int i=0; i<(header ? 3 : 1); i++) {
        if (!word || strlen(word)>7 || word[strspn(word,"0123456789")]) return false;
        v[i]=atoi(word);
        word=strtok_r(NULL," \t\r",&line);
    }
    if (header) {
        if (word || b->count || v[0]<1 || v[0]>BATTLE_EVENTS || v[1]<1000 || v[1]>BATTLE_LONGEST ||
            v[2]<40 || v[2]>300) return false;
        b->count=v[0]; b->length=v[1]; b->bpm=v[2];
        return true;
    }
    if (!word || v[0]!=*filled) return false;
    for (int n=0; word; word=strtok_r(NULL," \t\r",&line)) {
        unsigned time, kind, strength, side, depth;
        if (++n>BATTLE_LINE || *filled>=b->count || strlen(word)!=12 || !hex(word,5,&time) || !hex(word+5,1,&kind) ||
            !hex(word+6,2,&strength) || !hex(word+8,2,&side) || !hex(word+10,2,&depth)) return false;
        if (time>=(unsigned)b->length || kind>=BATTLE_KINDS || !strength || strength>127 || side>127 || depth>127 ||
            (*filled && time<b->event[*filled-1].time)) return false;
        b->event[(*filled)++]=(BattleEvent){time,kind,strength,side,depth};
    }
    return true;
}

static uint32_t battle_hash(const Battle *b) {
    uint32_t h=2166136261u, head[3]={b->count,b->length,b->bpm};
    for (int i=0; i<3; i++) h=(h^head[i])*16777619u;
    for (int i=0; i<b->count; i++) {
        const BattleEvent *v=b->event+i;
        h=(h^v->time)*16777619u;
        h=(h^((uint32_t)v->kind<<24 | v->strength<<16 | v->side<<8 | v->depth))*16777619u;
    }
    return h ? h : 1;
}

static void write_battle(FILE *f, const Battle *b) {
    if (!b->count) return;
    fprintf(f,"#tf-fight %d %d %d",b->count,b->length,b->bpm);
    for (int i=0; i<b->count; i++) {
        const BattleEvent *v=b->event+i;
        if (!(i%BATTLE_LINE)) fprintf(f,"\n#tf-fight-hits %d",i);
        fprintf(f," %05x%x%02x%02x%02x",(unsigned)v->time,(unsigned)v->kind,(unsigned)v->strength,(unsigned)v->side,(unsigned)v->depth);
    }
    fputc('\n',f);
}

// The transfer worker validates a private, already opened file. Consume the
// stream and allow validation without a second copy of the decoded song.
bool song_read(Song *s, FILE *f, char *error, size_t size) {
    Song *tmp=malloc(sizeof *tmp), *part=NULL;
    if (!tmp) { fclose(f); snprintf(error,size,"Out of memory"); return false; }
    song_init(tmp);
    Arrangement *a=&tmp->arrangement;
    bool scoped=false;
    unsigned offsets=0, rows=0, tuned=0, models[FAMILIES][SCENES+1]={{0}}, model_mod=0;
    int bases[DNA_SLOTS]={0};
    int expected[SCENES+1][TRACKS]={{0}};
    unsigned routes=0, arpegs[SCENES+1]={0};
    bool clock=false, cc=false;
    bool fx=false, dynamics=false, scene_mix=false, scene_key=false, order=false;
    uint64_t orchestras[SCENES+1]={0}, patches=0, sounds[SCENES+1]={0}, trims[SCENES+1]={0};
    int line=0, version=0, hits=0;
    bool have_key=false, mix=false, end=false, enabled=false;
    bool instruments[INSTRUMENTS]={0};
    unsigned tracks=4;
    for (;;) {
        char buf[256];
        int c, len=0;
        line++;
        while ((c=fgetc(f))!=EOF && c!='\n') {
            if (!c || len==255) goto bad;
            buf[len++]=(char)c;
        }
        if (c==EOF && !len) break;
        buf[len]=0;
        char *cursor, *key=strtok_r(buf," \t\r",&cursor);
        bool prior=key && !strcmp(key,"#tf-vary-step");
        bool scope=key && !strcmp(key,"#tf-vary-scope");
        if (key && version>=7 && (scope || prior || !strcmp(key,"#tf-vary"))) {
            if (end || scoped || !read_vary(tmp,cursor,prior,scope)) goto bad;
            scoped=scope;
            continue;
        }
        if (key && version>=7 && !strcmp(key,"#tf-bases")) {
            if (end || !read_bases(tmp,cursor,bases)) goto bad;
            continue;
        }
        bool fight=key && !strcmp(key,"#tf-fight");
        if (key && version>=7 && (fight || !strcmp(key,"#tf-fight-hits"))) {
            if (end || !read_battle(&tmp->battle,&hits,cursor,fight)) goto bad;
            continue;
        }
        if (key && version>=7 && !strcmp(key,"#tf-caption")) {
            if (!order || end || !read_caption(a,cursor)) goto bad;
            continue;
        }
        // M56a treats unknown #tf-orch models as errors. A distinct comment
        // lets that reader retain the fallback, with the same payload here.
        bool wind=key && version>=7 && !strcmp(key,"#tf-orch-wind");
        bool struck=key && version>=7 && !strcmp(key,"#tf-orch-struck");
        if (wind || struck) key="#tf-orch";
        bool row=key && version>=7 && !strcmp(key,"#tf-row");
        bool detail=key && version>=7 && !strcmp(key,"#tf-s");
        bool header=key && version>=7 && (!strcmp(key,"#tf-scene") || !strcmp(key,"#tf-order"));
        bool offset=key && version>=7 && !strcmp(key,"#tf-offset");
        if (!offset && !row && !detail && !header && (!key || (*key=='#' && (version<7 || (strcmp(key,"#tf-orch") && strcmp(key,"#tf-keyboard") && strcmp(key,"#tf-piece") && strcmp(key,"#tf-amp") && strcmp(key,"#tf-chord") && strcmp(key,"#tf-harmony") && strcmp(key,"#tf-loop") &&
            strcmp(key,"#tf-rhythm") && strcmp(key,"#tf-feel") && strcmp(key,"#tf-fx") && strcmp(key,"#tf-dynamics") && strcmp(key,"#tf-well") && strcmp(key,"#tf-tuning") && strcmp(key,"#tf-midi") && strcmp(key,"#tf-clock") &&
            strcmp(key,"#tf-strum") && strcmp(key,"#tf-courses") && strcmp(key,"#tf-perc") && strcmp(key,"#tf-strings") && strcmp(key,"#tf-shaker") && strcmp(key,"#tf-step") && strcmp(key,"#tf-wave") && family_tag(key)==EMPTY && family_route(key)==EMPTY &&
            strcmp(key,"#tf-memory") && strcmp(key,"#tf-detect") && strcmp(key,"#tf-arpeg") && strcmp(key,"#tf-sound") && strcmp(key,"#tf-trim") && strcmp(key,"#tf-pack") && strcmp(key,"#tf-map") && strcmp(key,"#tf-pad") && strcmp(key,"#tf-pad2") && strcmp(key,"#tf-pad-cc")))))) continue;
        if (detail && !(key=strtok_r(NULL," \t\r",&cursor))) goto bad;
        char *device=NULL;
        if (!detail && !strcmp(key,"#tf-midi")) {
            device=strtok_r(NULL," \t\r",&cursor);
            if (!device || strlen(device)>=MIDI_ID ||
                device[strspn(device,"abcdefghijklmnopqrstuvwxyzABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789_-.")]) goto bad;
        }
        char *folder=NULL;
        if (!detail && !strcmp(key,"#tf-map")) {
            folder=strtok_r(NULL," \t\r",&cursor);
            if (!folder) goto bad;
            for (char *p=folder; *p; p++) if (*p=='_') *p=' ';
            if (!map_name(folder)) goto bad;
        }
        int v[PARAMS+1], n=0;
        for (char *p=strtok_r(NULL," \t\r",&cursor); p; p=strtok_r(NULL," \t\r",&cursor)) {
            char *tail;
            long x=strtol(p,&tail,10);
            if (*tail || x < -100 || x > (!strcmp(key,"slices") ? WAV_LIMIT/2 : 2160000) || n==PARAMS+1) goto bad;
            v[n++]=(int)x;
        }
        if (!version) {
            if ((strcmp(key,"TUMBLEFLY") && strcmp(key,"BRICKSYNTH")) || n!=1 || (v[0]<1 || v[0]>8)) goto bad;
            version=v[0];
            if (version>=5) tracks=TRACKS;
        } else if (end) goto bad;
        else if (!strcmp(key,"#tf-strum")) {
            if (detail || order || a->count || n!=5 || (unsigned)v[0]>=PHRASES || (unsigned)v[1]>=STEPS ||
                (unsigned)v[2]>1 || v[3]<1 || v[3]>24 || (unsigned)v[4]>1 || tmp->strum[v[0]][v[1]]) goto bad;
            bool found=false;
            for (int k=0; k<VOICES; k++) found|=(unsigned)tmp->phrase[v[0]][v[1]][k].note<OFF;
            if (!found) goto bad;
            tmp->strum[v[0]][v[1]]=v[3]|v[2]*STRUM_UP|v[4]*STRUM_STOP;
        } else if (!strcmp(key,"#tf-strings") || !strcmp(key,"#tf-shaker") ||
                   !strcmp(key,"#tf-courses") || !strcmp(key,"#tf-perc")) {
            bool perc=!strcmp(key,"#tf-perc");
            bool shaker=!strcmp(key,"#tf-shaker");
            if (detail || order || n!=(perc ? 3 : shaker ? 6 : 4) || v[0]!=a->count-1 || (unsigned)v[1]>=INSTRUMENTS ||
                !(sounds[a->count]&(UINT64_C(1)<<v[1]))) goto bad;
            Instrument *i=&(part ? part : tmp)->instrument[v[1]];
            if (perc) {
                if (!percussion_read(i,v[2])) goto bad;
            } else if (shaker) {
                if (!shaker_read(i,v+2)) goto bad;
            } else if ((!strcmp(key,"#tf-courses"))!=(v[3]>FRET_TIPLE) ||
                       !strings_read(i,v[2],v[3])) goto bad;
        } else if (!detail && !strcmp(key,"#tf-orch")) {
            if (order || n!=3+BOW_FIELDS || (wind && (v[2]==ORCH_BOW || v[2]>ORCH_LIP)) ||
                (struck && v[2] && v[2]<ORCH_KETTLE) || v[0]!=a->count-1 || (unsigned)v[1]>=INSTRUMENTS) goto bad;
            uint64_t bit=UINT64_C(1)<<v[1];
            if (!(sounds[a->count]&bit) || (orchestras[a->count]&bit) ||
                !orch_read(&(part ? part : tmp)->instrument[v[1]],v+2)) goto bad;
            orchestras[a->count]|=bit;
        } else if (!detail && (!strcmp(key,"#tf-keyboard") || !strcmp(key,"#tf-piece") || !strcmp(key,"#tf-amp"))) {
            if (order || n<2 || v[0]!=a->count-1 || !(part ? scene_mix : mix)) goto bad;
            Song *s=part ? part : tmp;
            int id=v[1];
            if (!strcmp(key,"#tf-amp")) {
                if ((unsigned)id>=tracks || n!=2+AMP_FIELDS || s->amp[id].value[AMP_DRIVE] ||
                    !valid(v+2,amp_min,amp_max,AMP_FIELDS)) goto bad;
                for (int j=0; j<AMP_FIELDS; j++) s->amp[id].value[j]=v[j+2];
            } else {
                if ((unsigned)id>=INSTRUMENTS || (n!=5 && n!=6) ||
                    !(part ? (patches>>id)&1 : instruments[id]) ||
                    ((v[2]>=QUILL)!=(!strcmp(key,"#tf-keyboard"))) ||
                    !piece_read(&s->instrument[id],v[2],v[3],v[4],n==6 ? v[5] : 0)) goto bad;
            }
        } else if (offset) {
            if (!order || n!=2+MODS+TRACKS || (unsigned)v[0]>=(unsigned)a->count ||
                (offsets&(1u<<v[0]))) goto bad;
            offsets|=1u<<v[0];
            SongScene *c=a->scene+v[0];
            for (int j=0; j<MODS; j++) {
                if (abs(v[1+j])>100) goto bad;
                c->depth[j]=v[1+j];
            }
            for (int j=0; j<=TRACKS; j++) {
                if (abs(v[1+MODS+j])>4) goto bad;
                c->shift[j]=v[1+MODS+j];
            }
        } else if (row) {
            if (!order || n!=2 || (unsigned)v[0]>=(unsigned)a->count || (unsigned)v[1]>=ROWS ||
                (rows&(1u<<v[0]))) goto bad;
            rows|=1u<<v[0];
            a->scene[v[0]].row=v[1];
        } else if (detail) {
            if (!part || order || !parse_record(part,key,v,n,8,TRACKS)) goto bad;
            if (!strcmp(key,"mix")) {
                if (scene_mix) goto bad;
                scene_mix=true;
            } else if (!strcmp(key,"key")) {
                if (scene_key || v[1]>=SCALES) goto bad;
                scene_key=true;
            } else if (!strcmp(key,"inst")) {
                uint64_t bit=UINT64_C(1)<<v[0];
                if (patches&bit) goto bad;
                patches|=bit;
            } else if (!strcmp(key,"order") || !strcmp(key,"step") || !strcmp(key,"chain") ||
                       !strcmp(key,"lane") || !strcmp(key,"move") || !strcmp(key,"export") ||
                       !strcmp(key,"mod") || !strcmp(key,"lfo") || !strcmp(key,"bus")) goto bad;
        } else if (header) {
            if (order) goto bad;
            if (part) {
                if (!scene_mix || !scene_key) goto bad;
                scene_capture(&a->scene[a->count-1].state,part);
            }
            if (!strcmp(key,"#tf-order")) {
                if (!part || n<2 || n>ORDER_SLOTS+1 || (unsigned)v[0]>1) goto bad;
                order=true;
                a->loop=v[0];
                a->length=n-1;
                for (int j=1; j<n; j++) {
                    if ((unsigned)v[j]>=(unsigned)a->count) goto bad;
                    a->order[j-1]=v[j];
                }
            } else {
                if (a->count==SCENES || n!=8 || (unsigned)v[0]>SCENE_BARS ||
                    (unsigned)v[1]>=TRANSITIONS || v[2]<1 || v[2]>TRANSITION_BARS ||
                    (unsigned)v[3]>TRANSITION_BARS || v[4]<-12 || v[4]>12 ||
                    (unsigned)v[5]>1 || (unsigned)v[6]>TRACK_MASK || (unsigned)v[7]>TRACK_MASK) goto bad;
                if (!part && !(part=malloc(sizeof *part))) goto bad;
                song_init(part);
                scene_mix=scene_key=false;
                patches=0;
                a->scene[a->count++]=(SongScene){v[0],v[1],v[2],v[3],v[4],v[5],v[6],.row=0};
                part->enabled=v[7];
            }
        } else if (folder || !strcmp(key,"#tf-trim") || !strcmp(key,"#tf-wave") || !strcmp(key,"#tf-sound") || !strcmp(key,"#tf-pack")) {
            if ((folder ? n!=2 : n<3) || v[0]<-1 || v[0]>=a->count || (unsigned)v[1]>=INSTRUMENTS) goto bad;
            int scene=v[0], id=v[1];
            uint64_t bit=UINT64_C(1)<<id;
            if (scene<0 ? !instruments[id] : order || scene!=a->count-1 || !(patches&bit)) goto bad;
            Instrument *inst=&(scene<0 ? tmp : part)->instrument[id];
            int *p=inst->param;
            if (!strcmp(key,"#tf-sound") && (inst->piece.variant || inst->piece.amount ||
                inst->piece.choke || inst->piece.detail)) goto bad;
            if (!strcmp(key,"#tf-trim")) {
                if (n!=3 || v[2]<param_min[TRIM] || v[2]>param_max[TRIM] || (trims[scene+1]&bit)) goto bad;
                trims[scene+1]|=bit;
                p[TRIM]=v[2];
                continue;
            }
            if (*inst->folder || p[SLOT]>=SAMPLES) goto bad;
            if (folder) {
                if (p[TYPE]!=TRIANGLE || inst->slices.count || p[ZONES]!=1 || p[SLOT] || p[LOOP_ON]) goto bad;
                strcpy(inst->folder,folder);
                p[TYPE]=SAMPLE;
                continue;
            }
            if (!strcmp(key,"#tf-wave")) {
                if (n!=3 || (unsigned)v[2]>=PACK_SAMPLES || p[TYPE]!=TRIANGLE || p[ZONES]!=1 || inst->slices.count) goto bad;
                p[TYPE]=SAMPLE;
                p[SLOT]=SAMPLES+v[2];
                continue;
            }
            if (!strcmp(key,"#tf-pack")) {
                int index=pack_preset(SAMPLES+v[2]);
                if (n!=3 || index==EMPTY || p[TYPE]!=TRIANGLE || inst->slices.count) goto bad;
                Instrument pack=preset_sound(index);
                if (p[ZONES]!=pack.param[ZONES]) goto bad;
                p[TYPE]=SAMPLE;
                for (int z=0; z<p[ZONES]; z++) p[zone_slot(z)]=pack.param[zone_slot(z)];
                continue;
            }
            if (n!=3+SOUND_END-FILTER_TYPE || (unsigned)v[2]>=TYPES ||
                !valid(v+3,param_min+FILTER_TYPE,param_max+FILTER_TYPE,n-3) || (sounds[scene+1]&bit)) goto bad;
            sounds[scene+1]|=bit;
            if (inst->slices.count && v[2]!=SAMPLE) goto bad;
            inst->param[TYPE]=v[2];
            memcpy(inst->param+FILTER_TYPE,v+3,(n-3)*sizeof(int));
        } else if (!strcmp(key,"#tf-memory")) {
            if (n<4 || n>35 || v[0]<-1 || v[0]>=a->count || (unsigned)v[1]>=TRACKS) goto bad;
            Source *src=v[0]<0 ? tmp->source : a->scene[v[0]].state.source;
            Memory *m=&src[v[1]].memory;
            if (v[2]!=m->count || m->count+n-3>expected[v[0]+1][v[1]]) goto bad;
            for (int i=3; i<n; i++) {
                if ((unsigned)v[i]>65535 || (v[i]&255)==255) goto bad;
                m->note[m->count++]=v[i];
            }
        } else if (family_tag(key)!=EMPTY) {
            int id=family_tag(key);
            int start=family[id].setting, end=family[id+1].setting;
            int low=family[id].kind, high=family[id+1].kind;
            if (n!=3+end-start+(id==MEMORY_FAMILY) || v[0]<-1 || v[0]>=a->count || (v[0]>=0 && !order) ||
                (unsigned)v[1]>=TRACKS || (v[2] && (v[2]<low || v[2]>=high)) ||
                !valid(v+3,source_min+start,source_max+start,end-start)) goto bad;
            unsigned bit=1u<<v[1];
            if (models[id][v[0]+1]&bit) goto bad;
            models[id][v[0]+1]|=bit;
            Source *src=v[0]<0 ? tmp->source : a->scene[v[0]].state.source;
            int *p=src[v[1]].param;
            if (v[2] && p[SOURCE_TYPE]>=BOUNCING_BALL) goto bad;
            if (v[2]) p[SOURCE_TYPE]=v[2];
            memcpy(p+start,v+3,(end-start)*sizeof(int));
            if (id==MEMORY_FAMILY) {
                if (v[n-1]<0 || v[n-1]>p[LEARN_WINDOW]) goto bad;
                expected[v[0]+1][v[1]]=v[n-1];
            }
        } else if (family_route(key)!=EMPTY) {
            int id=family_route(key);
            if (n!=1+ROUTE_FIELDS || (unsigned)v[0]>=MODS || v[1]<family[id].signal || v[1]>=family[id+1].signal ||
                !valid(v+1,route_min,route_max,ROUTE_FIELDS) || (model_mod&(1u<<v[0]))) goto bad;
            model_mod|=1u<<v[0];
            memcpy(tmp->mod[v[0]],v+1,sizeof tmp->mod[0]);
        } else if (!strcmp(key,"#tf-detect")) {
            if (n!=2 || v[0]<-1 || v[0]>=a->count || (v[0]>=0 && !order) || (unsigned)v[1]>=TRACKS) goto bad;
            Source *src=v[0]<0 ? tmp->source : a->scene[v[0]].state.source;
            src[v[1]].param[L_LENGTH]=LENGTH_DETECT;
        } else if (!strcmp(key,"#tf-step")) {
            if (n!=8 || (unsigned)v[0]>=PHRASES || (unsigned)v[1]>=STEPS || (unsigned)v[2]>=VOICES ||
                (unsigned)v[3]>4 || v[3]==1 || (unsigned)v[4]>RAMP_DOWN || (!v[3] && v[4]) ||
                (unsigned)v[5]>=CONDITIONS) goto bad;
            if (v[5]==CHANCE ? (v[6]<1 || v[6]>99 || v[7]) :
                v[5]==EVERY ? (v[7]<2 || v[7]>8 || v[6]<1 || v[6]>v[7]) : (v[6] || v[7])) goto bad;
            StepRule *r=&tmp->rule[v[0]][v[1]][v[2]];
            if (has_rule(*r) || (!v[3] && !v[5])) goto bad;
            *r=(StepRule){v[3],v[4],v[5],v[6],v[7]};
        } else if (!strcmp(key,"#tf-arpeg")) {
            if (n!=10 || v[0]<-1 || v[0]>=a->count || (v[0]>=0 && !order) ||
                (unsigned)v[1]>=TRACKS || (unsigned)v[2]>=ARPEG_MODES || (unsigned)v[3]>=ARPEG_INPUTS ||
                (unsigned)v[4]>=ARPEG_RATES || v[5]<1 || v[5]>4 || v[6]<1 || v[6]>100 ||
                (unsigned)v[7]>1 || (unsigned)v[8]>1 || (unsigned)v[9]>1) goto bad;
            unsigned bit=1u<<v[1];
            if (arpegs[v[0]+1]&bit) goto bad;
            arpegs[v[0]+1]|=bit;
            Arpeggiator *bank=v[0]<0 ? tmp->arpeg : a->scene[v[0]].state.arpeg;
            bank[v[1]]=(Arpeggiator){v[2],v[3],v[4],v[5],v[6],v[7],v[8],v[9]};
        } else if (!strcmp(key,"#tf-tuning") || !strcmp(key,"#tf-well")) {
            // Separate tags (never nested under #tf-s) let older scene
            // readers ignore tuning data without rejecting the whole song.
            if (n<3 || v[0]<-1 || v[0]>=a->count || (v[0]>=0 && !order) ||
                (unsigned)v[1]>=TUNINGS || v[2]<A4_MIN || v[2]>A4_MAX) goto bad;
            unsigned bit=1u<<(v[0]+1);
            if (tuned&bit) goto bad;
            tuned|=bit;
            Tuning *t=v[0]<0 ? &tmp->tuning : &a->scene[v[0]].state.tuning;
            if (!strcmp(key,"#tf-well")) {
                if (v[1]<WERCKMEISTER || n!=4 || (unsigned)v[3]>=12) goto bad;
                *t=tuning_builtin(v[1],v[2]);
                t->reference=v[3];
            } else if (v[1]>=WERCKMEISTER) goto bad;
            else if (v[1]==SCALA) {
                if (!tuning_custom(t,v[2],v+3,n-3)) goto bad;
            } else {
                if (n!=3) goto bad;
                *t=tuning_builtin(v[1],v[2]);
            }
        } else if (device) {
            if (n!=4 || (unsigned)v[0]>=TRACKS || (routes&(1u<<v[0])) || (unsigned)v[1]>OUT_BOTH ||
                v[2]<1 || v[2]>16 || (unsigned)v[3]>128) goto bad;
            routes|=1u<<v[0];
            MidiRoute *r=&tmp->midi[v[0]];
            r->mode=v[1]; r->channel=v[2]; r->program=v[3];
            if (strcmp(device,"-")) strcpy(r->device,device);
        } else if (!strcmp(key,"#tf-pad") || !strcmp(key,"#tf-pad2")) {
            if (n!=7 || (unsigned)v[0]>=TRACKS || (unsigned)v[1]>=MAX_STEPS*TICKS ||
                (unsigned)v[6]>7) goto bad;
            PadLane *lane=&tmp->automation.lane[v[0]];
            if (lane->count==MOVES || (lane->count && lane->point[lane->count-1].tick>=v[1])) goto bad;
            unsigned bit=1u<<v[0];
            bool legacy=!strcmp(key,"#tf-pad");
            if (lane->count && legacy!=!!(tmp->automation.legacy_pads&bit)) goto bad;
            if (legacy) tmp->automation.legacy_pads|=bit;
            unsigned word=(unsigned)v[6]<<28;
            for (int j=0; j<4; j++) {
                if (abs(v[j+2])>PAD_RANGE) goto bad;
                word=pad_set(word,j,v[j+2]);
            }
            lane->point[lane->count++]=(PadMove){v[1],word};
        } else if (!strcmp(key,"#tf-pad-cc")) {
            if (cc || n!=1 || (unsigned)v[0]>TRACK_MASK) goto bad;
            cc=true;
            tmp->pad_cc=v[0];
        } else if (!strcmp(key,"#tf-clock")) {
            if (clock || n!=1 || (unsigned)v[0]>1) goto bad;
            clock=true;
            tmp->midi_clock=v[0];
        } else if (!strcmp(key,"#tf-fx")) {
            if (fx || n!=COMP_ON || !valid(v,fx_min,fx_max,n)) goto bad;
            fx=true;
            memcpy(tmp->fx,v,n*sizeof(int));
        } else if (!strcmp(key,"#tf-dynamics")) {
            if (dynamics || n!=FX_FIELDS-COMP_ON || !valid(v,fx_min+COMP_ON,fx_max+COMP_ON,n)) goto bad;
            dynamics=true;
            memcpy(tmp->fx+COMP_ON,v,n*sizeof(int));
        } else if (!strcmp(key,"enabled")) {
            if (version<4 || enabled || n!=1 || (unsigned)v[0]>TRACK_MASK) goto bad;
            enabled=true;
            tmp->enabled=v[0];
        } else if (!strcmp(key,"end") && !n) end=true;
        else {
            // M6 also used v4 for offsets, long gates and pads. Its four
            // levels disambiguate those files from eight-track v4.
            if (!strcmp(key,"mix")) {
                if (mix) goto bad;
                if (version==4 && n==TRACKS+1) tracks=TRACKS;
                mix=true;
            }
            if (!parse_record(tmp,key,v,n,version,tracks)) {
                // A high track reference before mix requires eight levels later.
                if (mix || version<4 || tracks==TRACKS) goto bad;
                tracks=TRACKS;
                if (!parse_record(tmp,key,v,n,version,tracks)) goto bad;
            }
            if (version>=5 && !strcmp(key,"inst")) {
                if (instruments[v[0]]) goto bad;
                instruments[v[0]]=true;
            }
            if (!strcmp(key,"key")) have_key=true;
        }
    }
    if ((tmp->prior_count && !scoped) || hits!=tmp->battle.count) goto bad;
    if (hits) tmp->battle.id=battle_hash(&tmp->battle);
    if ((part && !order) || (version>=2 && !have_key) || !mix || !end || ferror(f)) goto bad;
    for (int i=-1; i<a->count; i++) {
        const Source *src=i<0 ? tmp->source : a->scene[i].state.source;
        for (int t=0; t<TRACKS; t++) if (src[t].memory.count!=expected[i+1][t]) goto bad;
    }
    unsigned used=dna_used(tmp);
    for (int i=0; i<DNA_SLOTS; i++)
        if (!!(used&(1u<<i))!=!!tmp->dna[i].letters || bases[i]!=(tmp->dna[i].letters+3)/4) goto bad;
    if (enabled && tmp->enabled>=(1<<tracks)) goto bad;
    fclose(f);
    if (!enabled) {
        tmp->enabled=0;
        for (int t=0; t<TRACKS; t++)
            if (tmp->source[t].param[SOURCE_TYPE] || track_has_notes(tmp,t)) tmp->enabled|=1<<t;
    }
    if (s) *s=*tmp;
    free(tmp); free(part);
    return true;
bad:
    free(tmp); free(part);
    snprintf(error,size,"Invalid song at line %d",line);
    fclose(f);
    return false;
}

static void write_settings(FILE *f, const Song *s, const char *prefix, int scene) {
    fputs(prefix,f);
    fprintf(f,"mix %d",s->bpm);
    for (int i=0; i<TRACKS; i++) fprintf(f," %d",s->volume[i]);
    for (int t=0; t<TRACKS; t++) if (s->amp[t].value[AMP_DRIVE]) {
        fprintf(f,"\n#tf-amp %d %d",scene,t);
        for (int i=0; i<AMP_FIELDS; i++) fprintf(f," %d",s->amp[t].value[i]);
    }
    fprintf(f,"\n%skey %d %d %d\n",prefix,s->root,s->scale,s->seed);
    const Rhythm *r=&s->rhythm;
    if (r->meter || r->group || r->swing || r->eighth || r->down || r->back || r->off || r->click)
        fprintf(f,"%s#tf-rhythm %d %d %d %d %d %d %d %d\n",prefix,r->meter,r->group,r->swing,r->eighth,
                r->down,r->back,r->off,r->click);
    for (int t=0; t<TRACKS; t++) {
        const Feel *a=&s->feel[t];
        if (a->speed || a->swing!=EMPTY || a->timing || a->velocity)
            fprintf(f,"%s#tf-feel %d %d %d %d %d\n",prefix,t,a->speed,a->swing,a->timing,a->velocity);
    }
    for (int i=0; i<s->progression.count; i++) {
        Chord c=s->progression.chord[i];
        fprintf(f,"%s#tf-chord %d %d %d\n",prefix,c.degree,c.quality,c.bars);
    }
    for (int t=0; t<TRACKS; t++) {
        Harmony h=s->harmony[t];
        if (h.follow || h.harmony || h.role || h.octave!=2)
            fprintf(f,"%s#tf-harmony %d %d %d %d %d\n",prefix,t,h.follow,h.harmony,h.role,h.octave);
    }
    if (!*prefix) {
        for (int t=0; t<TRACKS; t++) {
            const MidiRoute *m=s->midi+t;
            if (m->mode || m->device[0] || m->channel!=t+1 || m->program)
                fprintf(f,"#tf-midi %s %d %d %d %d\n",m->device[0] ? m->device : "-",t,m->mode,m->channel,m->program);
        }
        if (s->midi_clock) fprintf(f,"#tf-clock 1\n");
        fprintf(f,"enabled %d\nbus",s->enabled);
        for (int i=0; i<BUS_FIELDS; i++) fprintf(f," %d",s->bus[i]);
        if (memcmp(s->fx,default_fx,COMP_ON*sizeof(int))) {
            fprintf(f,"\n#tf-fx");
            for (int i=0; i<COMP_ON; i++) fprintf(f," %d",s->fx[i]);
        }
        if (memcmp(s->fx+COMP_ON,default_fx+COMP_ON,(FX_FIELDS-COMP_ON)*sizeof(int))) {
            fprintf(f,"\n#tf-dynamics");
            for (int i=COMP_ON; i<FX_FIELDS; i++) fprintf(f," %d",s->fx[i]);
        }
        fprintf(f,"\nexport");
        for (int i=0; i<EXPORT_FIELDS; i++) fprintf(f," %d",s->output[i]);
        fprintf(f,"\n");
        if (s->pad_cc) fprintf(f,"#tf-pad-cc %d\n",s->pad_cc);
        for (int t=0; t<TRACKS; t++) {
            const PadLane *lane=&s->automation.lane[t];
            for (int i=0; i<lane->count; i++) {
                PadMove m=lane->point[i];
                fprintf(f,"#tf-pad%s %d %d",s->automation.legacy_pads&(1u<<t) ? "" : "2",t,m.tick);
                for (int j=0; j<4; j++) fprintf(f," %d",pad_axis(m.word,j));
                fprintf(f," %u\n",m.word>>28);
            }
        }
        for (int i=0; i<s->automation.count; i++) {
            const Move *m=&s->automation.move[i];
            Performance p=m->fx;
            fprintf(f,"move %d %d %d %d %d %d\n",m->step,p.repeat,p.flags,p.sweep,p.mute,p.solo);
        }
    }
    for (int i=0; i<TRACKS; i++) {
        if (s->pad_count[i]) {
            fprintf(f,"%spads %d",prefix,i);
            for (int k=0; k<s->pad_count[i]; k++) fprintf(f," %d",s->pads[i][k]);
            fputc('\n',f);
        }
        fprintf(f,"%ssend %d %d %d\n",prefix,i,s->send[i][0],s->send[i][1]);
        fprintf(f,"%ssource %d",prefix,i);
        const int *p=s->source[i].param;
        bool loop=p[SOURCE_TYPE]==LOOP;
        for (int j=0; j<V6_SETTINGS; j++) fprintf(f," %d",p[SOURCE_TYPE]>=LOOP && j==SOURCE_TYPE ? PHRASE_SOURCE : p[j]);
        if (loop || memcmp(p+L_LENGTH,default_source.param+L_LENGTH,(BALL_COUNT-L_LENGTH)*sizeof(int))) {
            fprintf(f,"\n%s#tf-loop %d %d",prefix,i,loop);
            for (int j=L_LENGTH; j<BALL_COUNT; j++)
                fprintf(f," %d",j==L_LENGTH && p[j]==LENGTH_DETECT ? 0 : p[j]);
        }
        fprintf(f,"\n%scells %d",prefix,i);
        for (int j=0; j<STEPS; j++) fprintf(f," %u",s->source[i].cells[j]);
        fprintf(f,"\n%smotion %d",prefix,i);
        for (int j=V6_SETTINGS; j<R_STEPS; j++) fprintf(f," %d",s->source[i].param[j]);
        for (int j=0; j<STONES; j++) fprintf(f," %u",s->source[i].stone[j]);
        fprintf(f,"\n%srings %d",prefix,i);
        for (int j=R_STEPS; j<L_LENGTH; j++) fprintf(f," %d",s->source[i].param[j]);
        fprintf(f,"\n");
    }
    for (int i=0; i<INSTRUMENTS; i++) {
        const int *p=s->instrument[i].param;
        if (!memcmp(p,default_instrument.param,sizeof default_instrument.param)) continue;
        fprintf(f,"%sinst %d",prefix,i);
        // Keep the 58-field record readable by earlier v7/v8 builds.
        static const int fallback[]={SUPERSAW,ORGAN,TRIANGLE,MALLET,SAW,PULSE};
        const char *folder=s->instrument[i].folder;
        bool pack=p[SLOT]>=SAMPLES || *folder;
        int type=pack ? TRIANGLE : p[TYPE];
        if (type>=ENSEMBLE && type<TYPES) type=fallback[type-ENSEMBLE];
        fprintf(f," %d",type);
        for (int j=1; j<FILTER_TYPE; j++) {
            bool slot=j==SLOT || j==SLOT2 || j==SLOT3 || j==SLOT4;
            fprintf(f," %d",pack && slot && p[j]>=SAMPLES ? 0 : p[j]);
        }
        const SliceMap *m=&s->instrument[i].slices;
        if (m->count) {
            fprintf(f,"\n%sslices %d",prefix,i);
            for (int j=0; j<=m->count; j++) fprintf(f," %d",m->frame[j]);
        }
        if (s->instrument[i].snap || s->instrument[i].orch.model || (!pack && type!=p[TYPE]) || memcmp(p+FILTER_TYPE,default_instrument.param+FILTER_TYPE,
                                    (SOUND_END-FILTER_TYPE)*sizeof(int))) {
            fprintf(f,"\n#tf-sound %d %d %d",scene,i,pack ? TRIANGLE : p[TYPE]);
            for (int j=FILTER_TYPE; j<SOUND_END; j++) fprintf(f," %d",p[j]);
        }
        piece_write(f,s->instrument+i,scene,i);
        orch_write(f,s->instrument+i,scene,i);
        if (p[TRIM]) fprintf(f,"\n#tf-trim %d %d %d",scene,i,p[TRIM]);
        if (*folder) {
            fprintf(f,"\n#tf-map ");
            for (; *folder; folder++) fputc(*folder==' ' ? '_' : *folder,f);
            fprintf(f," %d %d",scene,i);
        } else if (pack) {
            int id=pack_preset(p[SLOT]);
            bool single=id==EMPTY || (p[ZONES]==1 && preset_sound(id).param[ZONES]>1);
            fprintf(f,"\n%s %d %d %d",single ? "#tf-wave" : "#tf-pack",scene,i,p[SLOT]-SAMPLES);
        }
        fprintf(f,"\n");
    }
}

static bool write_song(const Song *s, FILE *f, bool metadata) {
    int version=7;
    for (int i=0; i<INSTRUMENTS; i++) if (s->instrument[i].slices.count) version=8;
    fprintf(f,"TUMBLEFLY %d\n",version);
    write_settings(f,s,"",-1);
    for (int i=0; i<LFOS; i++)
        fprintf(f,"lfo %d %d %d %d\n",i,s->lfo[i][0],s->lfo[i][1],s->lfo[i][2]);
    for (int i=0; i<MODS; i++) {
        const char *key="mod";
        for (int j=0; j<FAMILIES; j++) if (s->mod[i][FROM]>=family[j].signal) key=family[j].route;
        fprintf(f,"%s %d %d %d %d %d\n",key,i,s->mod[i][0],s->mod[i][1],s->mod[i][2],s->mod[i][3]);
    }
    for (int i=0; i<ROWS; i++)
        for (int j=0; j<TRACKS; j++)
            if (s->order[i][j]!=EMPTY) fprintf(f,"order %d %d %d\n",i,j,s->order[i][j]);
    for (int i=0; i<CHAINS; i++)
        for (int j=0; j<STEPS; j++)
            if (s->chain[i][j]!=EMPTY) fprintf(f,"chain %d %d %d\n",i,j,s->chain[i][j]);
    for (int i=0; i<PHRASES; i++)
        for (int j=0; j<STEPS; j++) for (int lane=0; lane<VOICES; lane++) {
            StepRule r=s->rule[i][j][lane];
            if (has_rule(r)) fprintf(f,"#tf-step %d %d %d %d %d %d %d %d\n",
                                     i,j,lane,r.hits,r.ramp,r.condition,r.a,r.b);
            const Step *cell=&s->phrase[i][j][lane];
            if (!memcmp(cell,&empty_step,sizeof *cell)) continue;
            if (lane) fprintf(f,"lane %d %d %d",i,j,lane);
            else fprintf(f,"step %d %d",i,j);
            int p[FIELDS];
            step_fields(cell,p);
            for (int k=0; k<FIELDS; k++) fprintf(f," %d",p[k]);
            fprintf(f,"\n");
        }
    for (int i=0; i<PHRASES; i++) for (int j=0; j<STEPS; j++) {
        int g=s->strum[i][j];
        if (!g) continue;
        for (int k=0; k<VOICES; k++) if ((unsigned)s->phrase[i][j][k].note<OFF) {
            fprintf(f,"#tf-strum %d %d %d %d %d\n",i,j,!!(g&STRUM_UP),g&STRUM_MS,!!(g&STRUM_STOP));
            break;
        }
    }
    const Arrangement *a=&s->arrangement;
    if (a->length) {
        Song *part=malloc(sizeof *part);
        if (!part) return false;
        for (int i=0; i<a->count; i++) {
            const SongScene *c=&a->scene[i];
            fprintf(f,"#tf-scene %d %d %d %d %d %d %d %d\n",c->bars,c->transition,c->fade,
                    c->ramp,c->transpose,c->sounds,c->mute,c->state.enabled);
            scene_restore(part,&c->state,true,0);
            write_settings(f,part,"#tf-s ",i);
        }
        free(part);
        fprintf(f,"#tf-order %d",a->loop);
        for (int i=0; i<a->length; i++) fprintf(f," %d",a->order[i]);
        fputc('\n',f);
        for (int i=0; i<a->count; i++) {
            const SongScene *c=a->scene+i;
            if (memcmp(c->depth,(int8_t[MODS]){0},MODS) ||
                memcmp(c->shift,(int8_t[TRACKS+1]){0},TRACKS+1)) {
                fprintf(f,"#tf-offset %d",i);
                for (int j=0; j<MODS; j++) fprintf(f," %d",c->depth[j]);
                for (int j=0; j<=TRACKS; j++) fprintf(f," %d",c->shift[j]);
                fputc('\n',f);
            }
            if (c->row) fprintf(f,"#tf-row %d %d\n",i,c->row);
            for (int j=0; j<CAPTIONS; j++) {
                const Caption *p=c->caption+j;
                if (p->bar) fprintf(f,"#tf-caption %d %d %s%s%s\n",i,p->bar,
                    p->line[0],*p->line[1] ? "|" : "",p->line[1]);
            }
        }
    }
    for (int i=-1; i<a->count; i++) {
        const Arpeggiator *bank=i<0 ? s->arpeg : a->scene[i].state.arpeg;
        for (int j=0; j<TRACKS; j++) {
            const Source *src=i<0 ? s->source : a->scene[i].state.source;
            const int *v=src[j].param;
            const Memory *m=&src[j].memory;
            for (int k=0; k<FAMILIES; k++) {
                int start=family[k].setting, end=family[k+1].setting, type=v[SOURCE_TYPE];
                if (type<family[k].kind || type>=family[k+1].kind) type=0;
                if (!type && !(k==MEMORY_FAMILY && m->count) &&
                    !memcmp(v+start,default_source.param+start,(end-start)*sizeof(int))) continue;
                fprintf(f,"%s %d %d %d",family[k].tag,i,j,type);
                for (int l=start; l<end; l++) fprintf(f," %d",v[l]);
                if (k==MEMORY_FAMILY) fprintf(f," %d",m->count);
                fputc('\n',f);
            }
            for (int k=0; k<m->count && k<MEMORY_NOTES; k+=32) {
                fprintf(f,"#tf-memory %d %d %d",i,j,k);
                for (int l=k; l<k+32 && l<m->count; l++) fprintf(f," %u",m->note[l]);
                fputc('\n',f);
            }
            if (src[j].param[L_LENGTH]==LENGTH_DETECT) fprintf(f,"#tf-detect %d %d\n",i,j);
            const Arpeggiator *p=bank+j;
            if (memcmp(p,&default_arpeg,sizeof *p))
                fprintf(f,"#tf-arpeg %d %d %d %d %d %d %d %d %d %d\n",i,j,p->mode,p->input,
                        p->rate,p->octaves,p->gate,p->latch,p->retrigger,p->accent);
        }
        const Tuning *t=i<0 ? &s->tuning : &a->scene[i].state.tuning;
        if (t->id==TET && t->hz==440) continue;
        if (t->id>=WERCKMEISTER) {
            fprintf(f,"#tf-well %d %d %d %d\n",i,t->id,t->hz,t->reference);
            continue;
        }
        fprintf(f,"#tf-tuning %d %d %d",i,t->id,t->hz);
        if (t->id==SCALA) for (int j=1; j<=t->n; j++) fprintf(f," %d",(int)(t->cents[j]*1000+.5));
        fputc('\n',f);
    }
    write_battle(f,&s->battle);
    if (metadata && *s->title) for (int j=0; j<=s->prior_count; j++) {
        bool last=j==s->prior_count;
        const Variation *v=last ? &s->vary : &s->prior[j];
        fprintf(f,"#tf-vary%s %u %u %d %u %u %u %u",last ? "" : "-step",v->seed,v->groups,v->amount,
                v->locks,v->drums,v->overrides,v->hash);
        for (int i=0; i<V_GROUPS; i++) fprintf(f," %u",v->group[i]);
        if (last) fprintf(f," %s\n#tf-vary-scope",s->title);
        fprintf(f," %d %d %d %d %d %d %d %d %u\n",v->scope,v->id,v->track,v->row,v->link,
                v->copy,v->scene,v->inherit,v->result);
    }
    unsigned used=dna_used(s);
    for (int i=0; i<DNA_SLOTS; i++) if (used&(1u<<i)) {
        const DnaFile *d=s->dna+i;
        if (!d->letters || d->letters>DNA_LETTERS) return false;
        for (int k=0; k<(d->letters+3)/4; k+=96) {
            fprintf(f,"#tf-bases %d %d %d ",i,d->letters,k);
            for (int l=k; l<k+96 && l<(d->letters+3)/4; l++) fprintf(f,"%02x",d->packed[l]);
            fputc('\n',f);
        }
    }
    fprintf(f,"end\n");
    return !ferror(f);
}

// Hash the canonical musical records, independent of padding, unused
// storage, source comments, endianness and the previous variation title.
uint32_t song_hash(const Song *s) {
    char *data=NULL;
    size_t size=0;
    FILE *f=open_memstream(&data,&size);
    if (!f) return 0;
    bool ok=write_song(s,f,false);
    uint32_t h=2166136261u;
    if (fclose(f) || !ok) h=0;
    else for (size_t i=0; i<size; i++) h=(h^(unsigned char)data[i])*16777619u;
    free(data);
    return h;
}

bool song_save(const Song *s, const char *path) {
    char temp[1024];
    if (snprintf(temp,sizeof temp,"%s.tmp",path)>=(int)sizeof temp) return false;
    FILE *f=fopen(temp,"w");
    if (!f) return false;
    // Reach the card before the rename replaces the last good copy.
    bool ok=write_song(s,f,true) && !fflush(f) && !fsync(fileno(f));
    if (fclose(f)==0 && ok && rename(temp,path)==0) return true;
    remove(temp);
    return false;
}

// Reserve only unlinked, pristine storage. Commit after the entire take fits.
int song_insert(Song *s, const Recording *r, int row) {
    if (!r->length || r->length!=r->count || (unsigned)r->length>TAKE ||
        (unsigned)r->track>=TRACKS || (unsigned)row>=ROWS) return EMPTY;
    bool busy[CHAINS]={0}, used[PHRASES]={0};
    int dest=EMPTY, chain=EMPTY, ids[STEPS], n=0, need=(r->length+STEPS-1)/STEPS;
    for (int i=0; i<ROWS; i++) {
        int j=(row+i)%ROWS;
        if (dest==EMPTY && s->order[j][r->track]==EMPTY) dest=j;
        for (int t=0; t<TRACKS; t++) {
            int c=s->order[j][t];
            if (c!=EMPTY) busy[c]=true;
        }
    }
    for (int c=0; c<CHAINS; c++) {
        for (int j=0; j<STEPS; j++) {
            int p=s->chain[c][j];
            if (p!=EMPTY) busy[c]=used[p]=true;
        }
        if (!busy[c] && chain==EMPTY) chain=c;
    }
    for (int p=0; p<PHRASES && n<need; p++) {
        for (int i=0; i<STEPS && !used[p]; i++) for (int k=0; k<VOICES; k++)
            if (s->strum[p][i] || has_rule(s->rule[p][i][k]) || memcmp(&s->phrase[p][i][k],&empty_step,sizeof empty_step)) used[p]=true;
        if (!used[p]) ids[n++]=p;
    }
    if (dest==EMPTY || chain==EMPTY || n<need) return EMPTY;
    s->order[dest][r->track]=chain;
    for (int i=0; i<n; i++) s->chain[chain][i]=ids[i];
    for (int i=0; i<r->length; i++)
        memcpy(s->phrase[ids[i/STEPS]][i%STEPS],r->step[i],sizeof r->step[i]);
    return dest;
}

// Ordinary patches stay readable by v7. Detail is optional on disk.
bool piece_read(Instrument *a, int variant, int amount, int group, int detail) {
    Piece p=a->piece;
    if (a->snap || a->fret || a->orch.model || p.variant || p.choke || p.amount || p.detail) return false;
    int type=a->param[TYPE], model=a->param[DRUM_MODEL];
    if ((unsigned)variant>BEBUNG || (unsigned)amount>100 || (unsigned)group>4 ||
        (unsigned)detail>100 || !(variant || amount || group || detail)) return false;
    if (type==PLUCK) {
        if (group || (variant<QUILL && (variant || detail))) return false;
    } else if (type==DRUM) {
        if (variant>=PLATES || (variant && model!=OPEN_HAT)) return false;
        if (!variant && amount && model!=KICK && model!=SNARE && model!=TOM) return false;
        if (!variant && detail && model!=SNARE) return false;
    } else return false;
    a->piece=(Piece){variant,group,amount,detail};
    return true;
}

void piece_write(FILE *f, const Instrument *a, int scene, int id) {
    Piece p=a->piece;
    if (!(p.variant || p.amount || p.choke || p.detail)) return;
    if (id==EMPTY) fprintf(f,"\npiece");
    else fprintf(f,"\n%s %d %d",p.variant>=QUILL ? "#tf-keyboard" : "#tf-piece",scene,id);
    fprintf(f," %d %d %d",p.variant,p.amount,p.choke);
    if (p.detail) fprintf(f," %d",p.detail);
}

const uint8_t bow_min[BOW_FIELDS]={[PLAYERS]=1};
const uint8_t bow_max[BOW_FIELDS]={STROKES-1,100,100,BODIES-1,3,100,100};

bool orch_read(Instrument *a, const int *v) {
    Piece p=a->piece;
    int type=a->param[TYPE];
    if (a->snap || a->fret || a->orch.model || p.variant || p.choke || p.amount || p.detail) return false;
    switch (v[0]) {
    case 0:
        for (int i=1; i<=BOW_FIELDS; i++) if (v[i]) return false;
        return type==ENSEMBLE || type==PIPE || type==PULSE || type==SAW || type==MEMBRANE || type==PLUCK;
    case ORCH_KETTLE: if (type!=MEMBRANE) return false; break;
    case ORCH_HAMMER: case ORCH_COURSES: if (type!=PLUCK) return false; break;
    case ORCH_JET: if (type!=PIPE) return false; break;
    case ORCH_REED: if (type!=PULSE && type!=SAW) return false; break;
    case ORCH_BOW: case ORCH_LIP: if (type!=ENSEMBLE) return false; break;
    default: return false;
    }
    for (int i=0; i<BOW_FIELDS; i++) {
        if (v[0]==ORCH_BOW) {
            if (v[i+1]<bow_min[i] || v[i+1]>bow_max[i]) return false;
        } else if (v[0]>=ORCH_KETTLE) {
            int last=v[0]==ORCH_COURSES ? COURSE_RING : v[0]==ORCH_HAMMER ? HAMMER_DAMP : 0;
            if ((unsigned)v[i+1]>(i && i<=last ? 100u : 0u)) return false;
        } else if ((unsigned)v[i+1]>(i==WIND_LINK ? SLURRED : 100) ||
                   (v[0]==ORCH_JET && i==WIND_EXTRA && v[i+1])) return false;
    }
    a->orch.model=v[0];
    for (int i=0; i<BOW_FIELDS; i++) a->orch.value[i]=v[i+1];
    return true;
}

void orch_write(FILE *f, const Instrument *a, int scene, int id) {
    if (a->orch.model>=ORCH_FURRUCO) {
        if (id==EMPTY) fprintf(f,"\nperc");
        else fprintf(f,"\n#tf-perc %d %d",scene,id);
        fprintf(f," %d",a->orch.model);
        return;
    }
    if (a->orch.model==ORCH_SHAKER) {
        if (id==EMPTY) fprintf(f,"\nshaker");
        else fprintf(f,"\n#tf-shaker %d %d",scene,id);
        for (int i=0; i<4; i++) fprintf(f," %d",a->orch.value[i]);
        return;
    }
    if (a->orch.model) {
        if (id==EMPTY) fprintf(f,"\norch");
        else fprintf(f,"\n#tf-orch%s %d %d",a->orch.model==ORCH_BOW ? "" : a->orch.model>=ORCH_KETTLE ? "-struck" : "-wind",scene,id);
        fprintf(f," %d",a->orch.model);
        for (int i=0; i<BOW_FIELDS; i++) fprintf(f," %d",a->orch.value[i]);
    }
    if (a->snap || a->fret) {
        const char *tag=a->fret>FRET_TIPLE ? "courses" : "strings";
        if (id==EMPTY) fprintf(f,"\n%s",tag);
        else fprintf(f,"\n#tf-%s %d %d",tag,scene,id);
        fprintf(f," %d %d",a->snap,a->fret);
    }
}

bool strings_read(Instrument *a, int snap, int fret) {
    if (!plucked(a) || a->snap || a->fret || (!snap && !fret) || (unsigned)snap>100 ||
        (unsigned)fret>FRET_ANDINA || (fret && a->orch.model!=ORCH_COURSES)) return false;
    a->snap=snap;
    a->fret=fret;
    return true;
}

bool percussion_read(Instrument *a, int model) {
    if (a->param[TYPE]!=NOISE || a->orch.model || model<ORCH_FURRUCO || model>ORCH_TAMBORA) return false;
    a->orch.model=model;
    return true;
}

bool shaker_read(Instrument *a, const int *v) {
    if (a->param[TYPE]!=NOISE || a->orch.model) return false;
    for (int i=0; i<4; i++) if ((unsigned)v[i]>100) return false;
    a->orch.model=ORCH_SHAKER;
    for (int i=0; i<4; i++) a->orch.value[i]=v[i];
    return true;
}
