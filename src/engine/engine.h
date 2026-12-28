// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_ENGINE_H
#define TUMBLEFLY_ENGINE_H

#include <stdbool.h>
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "midi.h"
#include "tuning.h"

enum { RATE=48000, TRACKS=8, TRACK_MASK=(1<<TRACKS)-1, ROWS=256, CHAINS=256, PHRASES=2048, LEGACY_IDS=128, STEPS=16,
       INSTRUMENTS=64, SAMPLES=64, PADS=8, SLICES=16, SLICE_C3=48, WAV_LIMIT=8388608, TICKS=6, EMPTY=-1, OFF=128, VOICES=6, VOICE_BUDGET=32, SINE_SIZE=256,
       BALLS=12, SIDES=8, CONTROL=64, PHYSICS=RATE/480, MODS=8, LFOS=2, TAKE=STEPS*STEPS };
enum { SINE, PULSE, SAW, TRIANGLE, NOISE, FM, SAMPLE, PLUCK, DRUM, WAVETABLE, SUPERSAW, ORGAN, MALLET, GRANULAR,
       ENSEMBLE, VOICE, PIPE, MEMBRANE, ANALOG, CHIP, TYPES };
enum { KICK, SNARE, CLOSED_HAT, OPEN_HAT, TOM, CLAP, RIM, COWBELL, DRUMS };
enum { WOOD, VIBES, CRYSTAL, BELL, MATERIALS };
enum { NONE, ARP, PITCH, VOLUME, RETRIG, CUT, TEMPO, GATE, EFFECTS };
enum { TYPE, GAIN, PAN, ATTACK, DECAY, SUSTAIN, RELEASE, CUTOFF, RESONANCE,
       WIDTH, RATIO, INDEX, SLOT,
       ROOT_NOTE, TRACKING, LOOP_ON, LOOP_START, LOOP_END, ZONES,
       SPLIT2, SLOT2, ROOT2, SPLIT3, SLOT3, ROOT3, SPLIT4, SLOT4, ROOT4,
       DAMPING, BRIGHTNESS, PICK, STRETCH,
       DRUM_MODEL, SWEEP, CLICK, DRIVE, BODY, LENGTH,
       POSITION, UNISON, DETUNE, SAW_MIX, STEREO,
       BAR1, BAR2, BAR3, BAR4, BAR6, KEY_CLICK, ROTARY,
       MATERIAL, HARDNESS, RING, GRAIN_MS, GRAIN_DENSITY, GRAIN_POS, SPRAY, TRANSPOSE,
       FILTER_TYPE, SECTION_SPREAD, CHORUS, BITE, VOWEL, AIR, CHOIR_SIZE, BREATH, OVERBLOW,
       TENSION, SKIN_DAMP, STRIKE, SUB_LEVEL, GLIDE, SATURATION, DROP,
       CHIP_WAVE, CHIP_DUTY, CHIP_CRUSH, TRIM, PARAMS };
enum { LP, HP, BP, NOTCH, LADDER, FILTERS };
enum { CHIP_PULSE, CHIP_TRI, CHIP_NOISE };
extern const char *const filter_name[FILTERS];
enum { V4_PARAMS=SLOT+1, SOUND_END=CHIP_CRUSH+1 };
static inline int zone_slot(int z) { return z ? SLOT2+3*(z-1) : SLOT; }
static inline bool uses_sample(int type) { return type==SAMPLE || type==GRANULAR; }
int sample_zone(const int *p, int note);

enum { NOTE, INSTRUMENT, LEVEL, FX, VALUE, OFFSET, FIELDS };
enum { CHROMATIC, MAJOR, MINOR, DORIAN, PHRYGIAN, LYDIAN, MAJOR_PENT, MINOR_PENT,
       HIRAJOSHI, WHOLE, MIXOLYDIAN, LOCRIAN, HARMONIC_MINOR, MELODIC_MINOR, BLUES,
       IN_SEN, IWATO, PELOG, PHRYGIAN_DOMINANT, HUNGARIAN_MINOR, DIM_HALF_WHOLE, DIM_WHOLE_HALF, SCALES };
typedef struct { int n, semitone[12]; } Scale;
extern const Scale scales[SCALES];
enum { CHORDS=16, PROGRESSIONS=8 };
enum { MAJ, MIN, DIMINISHED, DOM7, MAJ7, MIN7, SUS2, SUS4, QUALITIES };
enum { FOLLOW_SCALE, FOLLOW_CHORD, FOLLOW_BOTH, FOLLOWS };
enum { HARM_OFF, THIRD, FIFTH, TRIAD, OCTAVE, POWER, HARMONIES };
enum { ROLE_OFF, ROLE_ROOT, ROLE_BASS, ROLE_DRONE, ROLES };
typedef struct { uint8_t degree, quality, bars; } Chord; // Chromatic offset from tonic
typedef struct { int count; Chord chord[CHORDS]; } Progression;
typedef struct { int follow, harmony, role, octave; } Harmony;
enum { ARPEG_OFF, ARPEG_UP, ARPEG_DOWN, ARPEG_UP_DOWN, ARPEG_DOWN_UP, ARPEG_RANDOM,
       ARPEG_PLAYED, ARPEG_CHORD, ARPEG_MODES };
enum { ARPEG_KEYS, ARPEG_HARMONY, ARPEG_GENERATOR, ARPEG_INPUTS };
enum { ARPEG_4, ARPEG_4T, ARPEG_8, ARPEG_8T, ARPEG_16, ARPEG_16T, ARPEG_32, ARPEG_32T, ARPEG_RATES };
typedef struct { int mode, input, rate, octaves, gate, latch, retrigger, accent; } Arpeggiator;
extern const Arpeggiator default_arpeg;
extern const Progression progressions[PROGRESSIONS];
extern const Scale chord_tones[QUALITIES];
int chord_index(const Progression *p, uint64_t bar);
int snap_pitch(const Scale *scale, int root, int note);
enum { PHRASE_SOURCE, TUMBLER, BUTTERFLY, ORRERY, FIREFLIES, LIFE, PENDULUMS, DOUBLE_PENDULUM, RAIN, SWARM, RINGS, LOOP, BOUNCING_BALL, LOGISTIC, AUTOMATON,
       SPRING_CHAIN, MAGNET_PENDULUM, SANDPILE, PREDATOR_PREY, MARKOV, BATTLE,
       GEARS, PINBALL, PLANT, MARBLES, BILLIARDS, DRUM_SKIN,
       LIGHTNING, TIDES, SLIME, BAMBOO, SEASHORE, THUNDERSTORM, DNA, SOURCES };
enum { PLANETS=8, FLIES=32, LIFE_ROWS=8, BOBS=16, STONES=8, DROPS=48, BOIDS=48, LOOPS=4 };
enum { THREE_FOUR_FIVE, TWO_THREE, FOUR_TO_SEVEN, FRACTIONS, GOLDEN };
enum { CONWAY, HIGHLIFE, SEEDS };
enum { RANDOM_GRID, GLIDER, R_PENT, MIRROR };
enum { SOURCE_TYPE, PATCH_ID, LOCK, N_SIDES, SPIN, GRAVITY, N_BALLS, THRESHOLD,
       SENSITIVITY, SPREAD, TIMING, CHAOS, SPEED, DIVISION, OCTAVES, DENSITY, BASS, TWIN,
       N_PLANETS, RATIO_SET, NOTE_SPREAD, PICKUPS, ECCENTRICITY, SWING,
       N_FLIES, COUPLING, FREQ_SPREAD, FLASH_GRID,
       RULE, FILL, GENERATION, NOTE_CAP, PATTERN, AUTO_SEED,
       SCATTER, ROLL, DRAWN, V6_SETTINGS,
       N_BOBS=V6_SETTINGS, CYCLE, INTERVAL, AMPLITUDE, WAVE_DAMP, EXTREMES,
       ARM_RATIO, MASS_RATIO, START_ANGLE, FRICTION, NOTE_RATE, SECOND_PAIR,
       DROP_RATE, RIPPLE_SPEED, N_STONES, LAYOUT, WATER_DAMP, RAIN_GRID,
       N_BOIDS, COHESION, FLOCK_SPEED, BANDS, ZONE_RATE, FLOCK_GRID,
       N_RINGS, SELECT_RING, IMPULSE,
       R_STEPS, R_HITS, ROTATION, DEGREE, VELOCITY, PROBABILITY, ACCENT,
       RING_FIELDS=ACCENT-R_STEPS+1, L_LENGTH=R_STEPS+LOOPS*RING_FIELDS,
       L_FIT, L_START, L_END, L_RESTART, L_BARS, L_CHANCE, L_SKIP, L_FOLLOW, L_FADE, L_JOIN,
       BALL_COUNT, RESTITUTION, DROP_HEIGHT, HEIGHT_SYNC, REDROP, FLOOR_TILT, FLOOR_ZONES, PITCH_DRIFT,
       BALL_1, BALL_2, BALL_3, BALL_4,
       MAP_R, MAP_RATE, MAP_RANGE, MAP_MODE, MAP_THRESHOLD, MAP_PERIOD,
       CELL_RULE, CELL_WIDTH, CELL_RATE, CELL_CAP, CELL_WRAP, CELL_SEED, CELL_DRUMS,
       ROW_LOW, ROW_HIGH,
       MASSES, SPRING_TENSION, SPRING_DAMP, PLUCK_POS, PLUCK_RATE, PROBE_POS,
       MAGNETS, MAGNET_PULL, MAGNET_DRAG, RELEASE_BARS,
       GRID_SIZE, GRAIN_RATE, DROP_POS, GRAIN_CAP, GRAIN_MAP,
       BIRTH_RATE, PREDATION, CHASE_BARS, BALANCE, CHASE_NOISE,
       LEARN_MODE, CHAIN_ORDER, TEMPERATURE, LEARN_WINDOW, PLAY_DENSITY, PAUSE_BEATS,
       HEAR_KIND, FIGHT_CLOCK=HEAR_KIND+9, FIGHT_END, FIGHT_SNAP, FIGHT_GRID, FIGHT_GAP, FIGHT_HOLD,
       FIGHT_PITCH, FIGHT_RANGE, FIGHT_OCTAVE, FIGHT_FAR, FIGHT_WIDTH, FIGHT_FEEL, FIGHT_FLOOR, FIGHT_ACCENT,
       GEAR_WHEELS, GEAR_TEETH, GEAR_NOTE=GEAR_TEETH+4, GEAR_RATE=GEAR_NOTE+4, GEAR_OCTAVE, GEAR_HOLD, GEAR_ACCENT, GEAR_DRUMS,
       PIN_BUMPERS, PIN_TABLE, PIN_SLOPE, PIN_KICK, PIN_SKILL, PIN_GRID, PIN_NEXT, PIN_LONGEST, PIN_RANGE, PIN_OCTAVE, PIN_CALL,
       PLANT_RULE, PLANT_ORDER, PLANT_GROW, PLANT_THEN, PLANT_STAY, PLANT_TURN, PLANT_LIFT, PLANT_CHANGE,
       PLANT_RATE, PLANT_OCTAVE, PLANT_HOLD, PLANT_SEED,
       RUN_ROWS, RUN_START, RUN_AFTER, RUN_RATE, RUN_EVERY, RUN_CHUTE, RUN_NOTES, RUN_SPREAD, RUN_OCTAVE, RUN_HOLD, RUN_ACCENT,
       CUE_BALLS, CUE_LAYOUT, CUE_SHOT, CUE_CHANGE, CUE_AIM, CUE_POWER, CUE_ROLL, CUE_RAILS, CUE_GRID, CUE_NEXT, CUE_RANGE, CUE_OCTAVE, CUE_HOLD,
       SKIN_FROM, SKIN_EVERY, SKIN_FORCE, SKIN_SPOT, SKIN_WANDER, SKIN_CROSS, SKIN_RING, SKIN_MARKS, SKIN_LAYOUT, SKIN_HEAR,
       SKIN_GRID, SKIN_SPREAD, SKIN_OCTAVE, SKIN_HOLD,
       BOLT_SKY, BOLT_BUILD, BOLT_UNEVEN, BOLT_ON, BOLT_RATE, BOLT_STEPS, BOLT_FORKS, BOLT_ECHO, BOLT_JAG, BOLT_RETURN, BOLT_AGAIN,
       BOLT_RANGE, BOLT_OCTAVE, BOLT_HOLD, BOLT_RING,
       TIDE_MOON1, TIDE_MOON2, TIDE_PULL, TIDE_PHASE, TIDE_WIND, TIDE_MARKS, TIDE_REACH, TIDE_WAY, TIDE_GRID, TIDE_SPREAD, TIDE_ACCENT,
       TIDE_OCTAVE, TIDE_HOLD,
       SLIME_PLACES, SLIME_SPOTS, SLIME_COUNT, SLIME_RATE, SLIME_FOLLOW, SLIME_FADE, SLIME_MOVE, SLIME_NOTES, SLIME_SPREAD,
       SLIME_ACCENT, SLIME_OCTAVE, SLIME_HOLD,
       TUBE_COUNT, TUBE_FILL, TUBE_SIZES, TUBE_UNEVEN, TUBE_NEXT, TUBE_GRID, TUBE_POUR, TUBE_SPREAD, TUBE_ACCENT, TUBE_OCTAVE, TUBE_HOLD,
       TUBE_NOTES, TUBE_SOUNDS, TUBE_LEVEL, TUBE_DETAIL, TUBE_KNOCK,
       SEA_WEATHER, SEA_TO, SEA_OVER, SEA_EVERY, SEA_SIZE, SEA_SET, SEA_WIND, SEA_GRID, SEA_RANGE, SEA_BURST, SEA_OCTAVE, SEA_HOLD,
       SEA_NOTES, SEA_SOUNDS, SEA_LEVEL, SEA_DETAIL,
       STORM_SKY, STORM_FAR, STORM_TO, STORM_OVER, STORM_BUILD, STORM_UNEVEN, STORM_ON, STORM_STEPS, STORM_RAIN, STORM_HUSH,
       STORM_RANGE, STORM_OCTAVE, STORM_HOLD, STORM_RING, STORM_NOTES, STORM_SOUNDS, STORM_LEVEL, STORM_DETAIL, STORM_THUNDER,
       WEATHER_CALL,
       DNA_GENE, DNA_START, DNA_LENGTH, DNA_SPEED, DNA_RANGE, DNA_SECOND, DNA_LEVEL,
       DNA_MUTATION, DNA_NEXT, DNA_HBB, SETTINGS }; // WEATHER_CALL only round-trips the unused TF79 counter.
enum { WHEELS=4, BUMPERS=8, PLANT_STEMS=64, PLANT_RULES=5 };
enum { NEXT_BEAT, NEXT_BAR, NEXT_TWO_BARS };
enum { CALL_OFF, CALL_LAUNCH, CALL_DRAIN, CALL_BOTH };
enum { GROWN_HOLD, GROWN_PRUNE, GROWN_AGAIN };
enum { RUN_ROWS_MAX=6, SWITCHES=RUN_ROWS_MAX*(RUN_ROWS_MAX+1)/2, MARBLES_MAX=48 };
enum { RUN_ACROSS, RUN_MIDDLE, RUN_DRUMS };
enum { CUE_MAX=10 };
enum { RACK_TRIANGLE, RACK_RING, RACK_SCATTERED };
enum { NEXT_ONE_BAR, NEXT_2_BARS, NEXT_4_BARS };
enum { MARKS=6, SKIN_SIZE=17, SKIN_CLOCK=0 }; // Other strikers are track numbers from 1
enum { MARKS_LINE, MARKS_RING, MARKS_SPIRAL, MARKS_SCATTERED };
enum { BOLT_STEPS_MAX=16, BOLT_FORKS_MAX=6, BOLT_BRANCH=4, BOLT_NODES=BOLT_STEPS_MAX+BOLT_FORKS_MAX*BOLT_BRANCH, BOLT_AT_ONCE=3 };
enum { RETURN_OFF, RETURN_ROOT, RETURN_OCTAVE, RETURN_CHORD };
enum { TIDE_MARKS_MAX=12, TIDE_AT_ONCE=4 };
enum { TIDE_BOTH, TIDE_RISING, TIDE_FALLING };
enum { SLIME_W=16, SLIME_H=10, SLIME_CELLS=SLIME_W*SLIME_H, SLIME_SPOTS_MAX=8, SLIME_MAX=16, SLIME_AT_ONCE=4 };
enum { TUBES_MAX=6 };
enum { KNOCK_BAMBOO, KNOCK_TUBE, KNOCK_STONE, KNOCK_MIXED, KNOCKS };
enum { SEA_CALM, SEA_BREEZE, SEA_SWELL, SEA_RAIN, SEA_STORM, SEA_FOG, WEATHERS }; // SEA_TO: 0 stays, else weather + 1
enum { SEA_WAVES=4, SEA_AT_ONCE=4 };
enum { STORM_FARTHEST=12, STORM_ROLLS=6, STORM_AT_ONCE=4 }; // Kilometres, thunders on their way
enum { THUNDER_ROLLING, THUNDER_BOLT, THUNDER_DEEP, THUNDER_MIXED, THUNDERS };
enum { DETAIL_LIGHT, DETAIL_FULL };
// What can happen in a recorded match. Song files hold these numbers.
enum { SHOT_BURST, MISSILE_LAUNCH, MISSILE_HIT, BLAST_SMALL, BLAST_MIDDLE, BLAST_LARGE,
       STATION_HIT, STATION_LOST, GATE_JUMP, BATTLE_KINDS };
_Static_assert(FIGHT_CLOCK-HEAR_KIND==BATTLE_KINDS,"one switch for each kind");
enum { FIGHT_SECONDS, FIGHT_TEMPO };
enum { FIGHT_STOP, FIGHT_REPEAT };
enum { GRID_4, GRID_8, GRID_8T, GRID_16, GRID_16T, GRID_32, FIGHT_GRIDS };
enum { PITCH_FIGURE, PITCH_SIDE, PITCH_POWER, PITCH_ROOT, FIGHT_PITCHES };
enum { FAR_OFF, FAR_OCTAVE, FAR_FILTER, FAR_BOTH };
enum { BATTLE_EVENTS=4096, BATTLE_LONGEST=0xfffff, BATTLE_LINE=18 };
// Times are milliseconds. Side runs from 0 (left) over 64 to 127 (right),
// depth from 0 (near) to 127 (far). The list is sorted and never edited.
typedef struct { uint32_t time; uint8_t kind, strength, side, depth; } BattleEvent;
typedef struct {
    int count, length, bpm;
    uint32_t id; // Hash of the list, zero without one. Not stored.
    BattleEvent event[BATTLE_EVENTS];
} Battle;
int battle_find(const Battle *b, double ms);
static inline bool big_blow(int kind) { return kind>=BLAST_MIDDLE && kind<=STATION_LOST; }
enum { LISTEN, IMPROVISE, RESPOND };
enum { MEMORY_NOTES=256, PLOT_POINTS=96, ROLL_NOTES=16 };
enum { MAX_MASSES=24, MAX_MAGNETS=5, BOB_TRAIL=64, MAX_GRID=12, GRID_CELLS=MAX_GRID*MAX_GRID };
enum { GRAIN_CENTRE, GRAIN_RANDOM, GRAIN_STICK };
enum { GRAIN_ROWS, GRAIN_COLUMNS, GRAIN_DRUMS };
enum { DROP_NOW, DROP_BEAT, DROP_BAR };
enum { MAP_MELODY, MAP_RHYTHM, MAP_BOTH };
enum { CELL_SINGLE, CELL_RANDOM, CELL_PREVIOUS, ROW_HISTORY=24, MAP_HISTORY=25 };
enum { FIT_TRIM, FIT_STRETCH, FIT_REPITCH };
enum { LENGTH_DETECT=7 };
enum { RESTART_LOOP, RESTART_BARS, RESTART_ONCE, RESTART_FREE };
enum { KEY_OFF, KEY_SONG, KEY_CHORD };
enum { FOUR_FOUR, THREE_FOUR, SIX_EIGHT, FIVE_FOUR, SEVEN_EIGHT, TWELVE_EIGHT, METERS };
enum { NORMAL_RATE, QUARTER_RATE, HALF_RATE, TRIPLET_RATE, DOUBLE_RATE, QUAD_RATE, RATES };
enum { STEP_UNITS=RATE*15 };
typedef struct {
    const char *name, *group[3];
    int beats, unit, groups;
    unsigned starts[3]; // bit per denominator beat
} Meter;
extern const Meter meters[METERS];
extern const int speed_quarters[RATES];
extern const int grid_units[FIGHT_GRIDS]; // One line of each grid
typedef struct { int meter, group, swing, eighth, down, back, off, click; } Rhythm;
typedef struct { int speed, swing, timing, velocity; } Feel; // -1 inherits song swing

enum { FREE, SIXTEENTH, THIRTY_SECOND };
enum { LFO_SINE, LFO_TRIANGLE, LFO_SAW, LFO_SQUARE, LFO_HOLD, SHAPES };
enum { MOD_CUTOFF, MOD_RES, MOD_GAIN, MOD_PAN, MOD_PITCH, MOD_INDEX, MOD_WIDTH,
       MOD_SPIN, MOD_GRAVITY, MOD_CHAOS, MOD_SPEED, MOD_DELAY_SEND, MOD_ROOM_SEND,
       MOD_TIME, MOD_FEEDBACK, MOD_TONE, MOD_DELAY, MOD_DECAY, MOD_ROOM, MOD_FILTER,
       MOD_BRIGHT, MOD_DAMP, MOD_DRIVE, MOD_BODY, MOD_POSITION, MOD_DETUNE,
       MOD_SAW_MIX, MOD_ROTARY, MOD_HARDNESS, MOD_GRAIN_POS, MOD_DENSITY, DESTS };
static inline bool bus_dest(int dest) { return dest>=MOD_TIME && dest<=MOD_FILTER; }
enum { FROM, TARGET, DEST, AMOUNT, ROUTE_FIELDS, V5_INPUTS=LFOS+TRACKS*6,
       ALIGNMENT=2*PLANETS, ORDER_PARAM, MEAN_PHASE, POPULATION, BIRTHS, COLUMN_DENSITY,
       SIGNALS, V6_INPUTS=V5_INPUTS+TRACKS*SIGNALS };
enum { IN_PHASE, MEAN_ANGLE, INNER_SIN, OUTER_SIN, INNER_SPEED, OUTER_SPEED, ENERGY,
       DROPLETS, RIPPLE_ENERGY, COMPACTNESS, DISPERSION, HEADING, RING_PHASE,
       HIT_DENSITY=RING_PHASE+LOOPS, MOTION_SIGNALS, MODEL_BASE=V6_INPUTS+TRACKS*MOTION_SIGNALS };
enum { IMPACT_SPEED, BALL_HEIGHT, MAP_X, MAP_PARAMETER, CELL_DENSITY, CELL_CHANGE,
       MODEL_SIGNALS, FORCE_BASE=MODEL_BASE+TRACKS*MODEL_SIGNALS };
enum { CHAIN_ENERGY, DISPLACEMENT, MAGNET_DISTANCE, BOB_SPEED, AVALANCHE, GRID_FILL,
       FORCE_SIGNALS, DUET_BASE=FORCE_BASE+TRACKS*FORCE_SIGNALS };
enum { PREY, PREDATORS, NOVELTY, NOTE_DENSITY, DUET_SIGNALS, BATTLE_BASE=DUET_BASE+TRACKS*DUET_SIGNALS };
enum { FIGHT_HEAT, FIGHT_BLOW, BATTLE_SIGNALS, MACHINE_BASE=BATTLE_BASE+TRACKS*BATTLE_SIGNALS };
enum { GEAR_CYCLE, GEAR_MEET, PIN_HEIGHT, PIN_RUSH, PLANT_GROWN, PLANT_REACH,
       MACHINE_SIGNALS, GAME_BASE=MACHINE_BASE+TRACKS*MACHINE_SIGNALS };
enum { RUN_CYCLE, RUN_EXIT, CUE_ENERGY, CUE_ROLLING, SKIN_ENERGY, SKIN_CENTRE,
       GAME_SIGNALS, NATURE_BASE=GAME_BASE+TRACKS*GAME_SIGNALS };
enum { BOLT_CHARGE, BOLT_FLASH, TIDE_HEIGHT, TIDE_FLOW, SLIME_SETTLED, SLIME_PLACE,
       NATURE_SIGNALS, WEATHER_BASE=NATURE_BASE+TRACKS*NATURE_SIGNALS };
enum { TUBE_WATER, TUBE_FLASH, SEA_HEIGHT, SEA_FOAM, STORM_CHARGE, STORM_FLASH,
       WEATHER_SIGNALS, DNA_BASE=WEATHER_BASE+TRACKS*WEATHER_SIGNALS };
enum { DNA_POSITION, DNA_WATER, DNA_SIGNALS, INPUTS=DNA_BASE+TRACKS*DNA_SIGNALS };
static inline int dna_base(int t) { return DNA_BASE+t*DNA_SIGNALS; }
// Each track's signals of one block lie side by side. New blocks go last:
// saved routes hold these numbers.
typedef struct { int base, count; } SignalBlock;
enum { SIGNAL_BLOCKS=12 };
extern const SignalBlock signal_block[SIGNAL_BLOCKS];
static inline int signal_find(int from) {
    int i=SIGNAL_BLOCKS-1;
    while (i && from<signal_block[i].base) i--;
    return i;
}
static inline int weather_base(int t) { return WEATHER_BASE+t*WEATHER_SIGNALS; }
static inline int nature_base(int t) { return NATURE_BASE+t*NATURE_SIGNALS; }
static inline int game_base(int t) { return GAME_BASE+t*GAME_SIGNALS; }
static inline int machine_base(int t) { return MACHINE_BASE+t*MACHINE_SIGNALS; }
static inline int battle_base(int t) { return BATTLE_BASE+t*BATTLE_SIGNALS; }
static inline int duet_base(int t) { return DUET_BASE+t*DUET_SIGNALS; }
static inline int force_base(int t) { return FORCE_BASE+t*FORCE_SIGNALS; }
static inline int model_base(int t) { return MODEL_BASE+t*MODEL_SIGNALS; }
static inline int motion_base(int t) { return V6_INPUTS+t*MOTION_SIGNALS; }
static inline int signal_base(int t) { return V5_INPUTS+t*SIGNALS; }
enum { SHAPE, HZ100, SYNC_STEPS, LFO_FIELDS };
enum { DELAY_TIME, FEEDBACK, TONE, DELAY_MIX, ROOM_DECAY, ROOM_MIX, FILTER, BUS_FIELDS };
// Extra song-wide settings. The three original divisions stay in bus[DELAY_TIME].
enum { DELAY_MODE, FREE_MS, PING_PONG, REVERB, HALL_SIZE, PRE_DELAY, HALL_DAMP,
       DUCK_KEY, DUCK_AMOUNT, DUCK_ATTACK, DUCK_RELEASE, DUCK_MASK,
       GLUE, LIMITER, WARMTH, EQ_LOW, EQ_MID, EQ_HIGH,
       COMP_ON, COMP_AMOUNT, COMP_RATIO, COMP_ATTACK, COMP_RELEASE, COMP_MAKEUP, COMP_AUTO,
       PUMP_ON, PUMP_KEY, PUMP_MODE, PUMP_MASK, PUMP_DEPTH, PUMP_TIME, PUMP_MS, PUMP_CURVE, FX_FIELDS };
enum { PUMP_NOTE, PUMP_AUDIO };
enum { PUMP_LINEAR, PUMP_FAST, PUMP_SLOW };
enum { PUMP_FREE, PUMP_16, PUMP_8, PUMP_4, PUMP_2 };
enum { BUS_TIME, D16, D16T, D8T, D4T, D_MS };
enum { ROOM, HALL };
enum { PULSE_KEY=TRACKS+1 };
#define LIMIT_CEILING 0.95f
enum { LENGTH_MODE, BARS, CENTISECONDS, BIT_DEPTH, SAMPLE_RATE, STEMS, BPM_MIN, BPM_MAX, EXPORT_FIELDS };
enum { WHOLE_SONG, BY_BARS, BY_TIME, SCORE };
enum { MOVES=1024, TAPE_BARS=7, MAX_BEAT=RATE*60/40, MAX_STEPS=ROWS*STEPS*STEPS };
enum { TAPE_STOP=1, CRUSH=2, THROW=4 };
typedef struct { int repeat, flags, sweep, mute, solo; } Performance;
typedef struct { int step; Performance fx; } Move;
// One atomic word per track. Four signed 7-bit axes (-63..63), two
// independent holds and the mode of the gesture.
enum { PAD_LEFT=1<<28, PAD_RIGHT=1<<29, PAD_STEER=1<<30, PAD_RANGE=63 };
static inline int pad_axis(unsigned word, int i) {
    int v=(word>>(7*i))&127;
    return v>63 ? v-128 : v;
}
static inline unsigned pad_set(unsigned word, int i, int value) {
    return (word&~(127u<<(7*i))) | ((value&127u)<<(7*i));
}
typedef struct { int tick; unsigned word; } PadMove;
typedef struct { int count; PadMove point[MOVES]; } PadLane;
typedef struct { int count; Move move[MOVES]; PadLane lane[TRACKS]; unsigned legacy_pads; } Automation;
typedef struct {
    unsigned live, playback, target, slew, clip;
    float previous[2]; // previous send gains for interpolation
    bool ramp, legacy, assist[2];
    float rx, ry;
    float x, y; // steering force, positive right and up
} TrackPad;
// EMPTY (-1) and OFF (128) need a signed short. GAT uses all 16 value bits.
// Keep the wire/editor order in the accessors and the aligned pair together.
typedef struct {
    int16_t note;
    uint16_t value;
    uint8_t instrument, level, fx, offset;
} Step;
_Static_assert(sizeof(Step)==8,"compact step without padding");
static inline Step make_step(int note, int instrument, int level, int fx, int value, int offset) {
    return (Step){note,value,instrument,level,fx,offset};
}
static inline void step_fields(const Step *s, int f[FIELDS]) {
    f[NOTE]=s->note; f[INSTRUMENT]=s->instrument; f[LEVEL]=s->level;
    f[FX]=s->fx; f[VALUE]=s->value; f[OFFSET]=s->offset;
}
static inline Step step_from_fields(const int f[FIELDS]) {
    return make_step(f[NOTE],f[INSTRUMENT],f[LEVEL],f[FX],f[VALUE],f[OFFSET]);
}
enum { ALWAYS, CHANCE, EVERY, FIRST_PASS, LATER_PASS, ON_FILL, NO_FILL, CONDITIONS };
enum { RAMP_FLAT, RAMP_UP, RAMP_DOWN };
typedef struct { uint8_t hits, ramp, condition, a, b; } StepRule;
static inline bool has_rule(StepRule r) { return r.hits || r.condition; }
typedef struct { int count, frame[SLICES+1]; } SliceMap;
enum { MAP_NAME=12, MAP_LIMIT=32, MAP_ROOTS=44, MAP_LAYERS=3, MAP_BYTES=128*1024*1024 };
// Disjoint Piece variants keep old Pluck and Drum records unambiguous.
enum { QUILL=7, DOUBLE_QUILL, OCTAVE_QUILL, TANGENT, BEBUNG };
enum { ORDINARY, CRASH, RIDE_BOW, RIDE_BELL, CHINA, SPLASH, STACK, PLATES };
typedef struct {
    uint8_t variant:4, choke:4;
    uint8_t amount, detail;
} Piece;
enum { ORCH_BOW=1, ORCH_JET, ORCH_REED, ORCH_LIP, ORCH_KETTLE, ORCH_HAMMER, ORCH_COURSES, ORCH_SHAKER,
       ORCH_FURRUCO, ORCH_CARRACA, ORCH_TAMBORA };
static inline bool fixed_pads(int model) { return model>=ORCH_SHAKER && model<=ORCH_TAMBORA; }
static inline bool second_pad(int note) { return (unsigned)(note-60)<8 && (note&1); }
enum { STRUM_MS=31, STRUM_UP=32, STRUM_STOP=64 };
enum { FRET_GUITAR, FRET_CUATRO, FRET_TIPLE, FRET_REQUINTO, FRET_ANDINA };
enum { SHAKER_SEEDS, SHELL, DRAG, CONTRAST };
extern const char *const shaker_name[8];
static inline bool left_hand(int note) {
    return note==62 || note==63 || note==65 || note==67;
}
static inline bool expressive(int model) { return model>=ORCH_BOW && model<=ORCH_LIP; }
enum { HAMMER=1, HAMMER_UNISON, BOARD, HAMMER_DAMP };
enum { COURSE=1, COURSE_SPLIT, COURSE_PICK, PALM, COURSE_RING };
enum { TONGUED, SLURRED };
enum { WIND_LINK, WIND_COLOR, WIND_EDGE, TONGUE, WIND_REGISTER, WIND_EXTRA, WIND_VIB };
enum { JET_SIZE=512 };
enum { DETACHE, SPICCATO, SAUTILLE, LEGATO, BRIDGE, STROKES };
enum { VIOLIN_BODY, VIOLA_BODY, CELLO_BODY, BASS_BODY, BODIES };
// Shared Spread remains in the Ensemble patch. Other fields are bytes
// in wire order so the editor and both readers use the same bounds.
enum { STROKE, BOW_POSITION, ROSIN, BOW_BODY, PLAYERS, VIBRATO, BOW_RING, BOW_FIELDS };
typedef struct { uint8_t model, value[BOW_FIELDS]; } Orchestra;
typedef struct {
    int param[PARAMS];
    SliceMap slices;
    char folder[MAP_NAME+1];
    Piece piece;
    Orchestra orch;
    uint8_t snap, fret, reserved[2];
} Instrument;
static inline bool plucked(const Instrument *a) {
    return a->param[TYPE]==PLUCK && !a->piece.variant && (!a->orch.model || a->orch.model==ORCH_COURSES);
}
bool strings_read(Instrument *a, int snap, int fret);
bool percussion_read(Instrument *a, int model);
bool shaker_read(Instrument *a, const int *v);
extern const uint8_t bow_min[BOW_FIELDS], bow_max[BOW_FIELDS];
bool orch_read(Instrument *a, const int *v);
void orch_write(FILE *f, const Instrument *a, int scene, int id);
bool piece_read(Instrument *a, int variant, int amount, int group, int detail);
void piece_write(FILE *f, const Instrument *a, int scene, int id);
enum { AMP_DRIVE, AMP_TIGHT, AMP_BASS, AMP_MID, AMP_TREBLE, AMP_VOICING,
       AMP_PRESENCE, AMP_CAB, AMP_OUTPUT, AMP_FIELDS };
typedef struct { uint8_t value[AMP_FIELDS]; } Amp;
extern const int amp_min[AMP_FIELDS], amp_max[AMP_FIELDS];
enum { AMP_PRESETS=9 };
extern const Amp amp_preset[AMP_PRESETS];
enum { AMP_FILTERS=11, AMP_RELEASE=RATE*12/1000 };
typedef struct { float b0,b1,b2,a1,a2; } SectionEQ;
typedef struct {
    float z[AMP_FILTERS][2], up[6], down[6], even[3], dc[2];
} AmpChannel;
typedef struct {
    Amp settings;
    SectionEQ eq[AMP_FILTERS];
    float pre, post, level;
    AmpChannel side[2];
    bool stereo, active[2];
} AmpPath;
typedef struct { AmpPath path[2]; int current, fade, tail; bool dry; } AmpState;
void amp_block(AmpState *state, Amp settings, float audio[][2], int n);
// Ordered observations are a lossless representation of both transition
// orders after quantization. Each word holds key offset, gap and dynamics.
typedef struct { uint16_t count, note[MEMORY_NOTES]; } Memory;
enum { PHIX_D, PHIX_G, PHIX_J, SILK, COLLAGEN, GFP, HBB, INSULIN, TELOMERE, DNA_FILE,
       DNA_SLOTS=16, DNA_LETTERS=30000, DNA_WINDOW=27 };
typedef struct { uint16_t letters; uint8_t packed[DNA_LETTERS/4]; } DnaFile;
typedef struct {
    int gene, at, count, offset, note[2];
    uint8_t base[DNA_WINDOW], mark[DNA_WINDOW];
    char amino[2];
    float part;
} DnaView;
typedef struct {
    int param[SETTINGS];
    uint8_t cells[STEPS], stone[STONES];
    Memory memory;
} Source;
extern const char *const dna_name[], *const dna_about[];
const char *dna_amino(char symbol);
const char *dna_read(DnaFile *out, const char *path);
void learn_note(Source *src, int offset, int steps, int velocity);
void trim_memory(Source *src);
typedef struct {
    uint16_t roll[ROLL_NOTES];
    uint8_t next[3];
    int count, choices, surprise;
    float novelty, density;
} Prediction;
void markov_view(const Source *src, Prediction *view);
void pond_layout(Source *src);
bool euclidean_hit(int step, int n, int k, int rotation);
enum { SCENES=16, ORDER_SLOTS=48, SCENE_BARS=64, TRANSITION_BARS=16, TAIL_SECONDS=4 };
enum { SCENE_CUT, SCENE_FADE, SCENE_FILL, TRANSITIONS };
typedef struct {
    int bpm, volume[TRACKS], root, scale, seed, enabled;
    Amp amp[TRACKS];
    int send[TRACKS][2];
    Tuning tuning;
    Rhythm rhythm;
    Feel feel[TRACKS];
    Progression progression;
    Harmony harmony[TRACKS];
    Arpeggiator arpeg[TRACKS];
    Source source[TRACKS];
    Instrument instrument[INSTRUMENTS];
    int pads[TRACKS][PADS], pad_count[TRACKS];
} SceneState;
enum { CAPTIONS=4, CAPTION_WIDTH=40 };
typedef struct { uint8_t bar; char line[2][CAPTION_WIDTH+1]; } Caption;
typedef struct {
    int bars, transition, fade, ramp, transpose, sounds, mute, row;
    Caption caption[CAPTIONS];
    SceneState state;
    // Deltas over shared routes and lanes. Lane zero is performance.
    int8_t depth[MODS], shift[TRACKS+1];
} SongScene;
static inline int scene_depth(const SongScene *c, const int *route, int i) {
    int a=route[AMOUNT], d=c->depth[i];
    if (!a || !d || bus_dest(route[DEST])) return a;
    int limit=route[DEST]==MOD_DENSITY ? (a<0 ? -a : a) : 100;
    int x=a+d;
    if (a*x<=0) return a;
    return x>limit ? limit : x< -limit ? -limit : x;
}
typedef struct {
    int count, length, loop, order[ORDER_SLOTS];
    SongScene scene[SCENES];
} Arrangement;
enum { OUT_INTERNAL, OUT_MIDI, OUT_BOTH, MIDI_ID=32 };
typedef struct {
    int mode, channel, program; // Channel and GM program are one-based. Program 0 leaves the device alone.
    char device[MIDI_ID];
} MidiRoute;
enum { V_KEY, V_TEMPO, V_GROOVE, V_NOTES, V_CHORDS, V_SOUNDS, V_TOOLS, V_MODS, V_FX, V_MOVES, V_GROUPS };
enum { V_SMALL, V_MEDIUM, V_WILD, V_ALL=(1<<V_GROUPS)-1, V_DEFAULT=V_ALL-3 };
enum { VS_SONG, VS_TRACK, VS_SOUND, VS_PHRASE, VS_CHAIN, VS_SCENE, VS_TOOL, VS_COUNT };
enum { V_HISTORY=16 };
enum { V_PRIVATE, V_SHARED, V_FULL };
enum { V_PROTECT, V_HERE, V_EVERYWHERE };
typedef struct {
    uint32_t seed, group[V_GROUPS], hash, result;
    int scope, id, track, row, link, copy;
    int scene, inherit; // 0 base, otherwise letter + 1
    unsigned groups, locks, drums, overrides;
    int amount;
} Variation;
extern const char *const vary_group[V_GROUPS], *const vary_amount[3];
typedef struct {
    Variation vary, prior[V_HISTORY-1];
    int prior_count;
    char title[48];
    int bpm, volume[TRACKS], root, scale, seed, enabled;
    Amp amp[TRACKS];
    MidiRoute midi[TRACKS];
    int midi_clock, pad_cc;
    int bus[BUS_FIELDS], fx[FX_FIELDS], send[TRACKS][2], output[EXPORT_FIELDS];
    Tuning tuning;
    Rhythm rhythm;
    Feel feel[TRACKS];
    Progression progression;
    Harmony harmony[TRACKS];
    Arpeggiator arpeg[TRACKS];
    Automation automation;
    Source source[TRACKS];
    int mod[MODS][ROUTE_FIELDS], lfo[LFOS][LFO_FIELDS];
    int pads[TRACKS][PADS], pad_count[TRACKS];
    int order[ROWS][TRACKS], chain[CHAINS][STEPS];
    DnaFile dna[DNA_SLOTS];
    Step phrase[PHRASES][STEPS][VOICES];
    StepRule rule[PHRASES][STEPS][VOICES];
    uint8_t strum[PHRASES][STEPS];
    Instrument instrument[INSTRUMENTS];
    Battle battle;
    Arrangement arrangement;
} Song;
unsigned dna_used(const Song *s);
int dna_codons(const Song *song, int gene);
void dna_preview(const Song *song, int t, DnaView *view, int at);
enum { STRUM_SHAPES=8 };
extern const char *const shape_name[STRUM_SHAPES];
int shape_notes(int fret, int shape, int *notes, int *frets);
const char *strum_conflict(const Song *s, int t, int p, int j, int *inst);
static inline bool arpeg_enabled(const Song *s, int t) {
    return s->arpeg[t].mode && s->source[t].param[SOURCE_TYPE]!=LOOP;
}
static inline int scale_size(const Song *s) {
    return degree_mode(&s->tuning) ? s->tuning.n : scales[s->scale].n;
}
static inline int wrap_note(const Song *s, int note) {
    while (note>127) note-=s->tuning.n;
    while (note<0) note+=s->tuning.n;
    return note;
}
void scene_capture(SceneState *state, const Song *s);
void scene_restore(Song *s, const SceneState *state, bool sounds, int transpose);
int scene_add(Song *s, int mute);
int export_tracks(const Song *s);
static inline int bar_steps(const Song *s) {
    const Meter *m=&meters[s->rhythm.meter];
    return m->beats*m->unit;
}
static inline uint64_t bar_units(const Song *s) { return bar_steps(s)*STEP_UNITS; }
static inline int track_rate(const Song *s, int t) { return speed_quarters[s->feel[t].speed]; }
static inline int track_swing(const Song *s, int t) {
    return s->feel[t].swing<0 ? s->rhythm.swing : s->feel[t].swing;
}
bool group_start(const Song *s, int step);
int accent_at(const Song *s, int step);
uint64_t track_deadline(const Song *s, int t, uint64_t local);
int phrase_index(const Song *s, int t, int row, int pos);
void advance_order(const Song *s, int *row, int *pos);

bool instrument_reserved(const Instrument *bank, int slot);
bool sample_reserved(const Song *s, int slot);

extern const char *const type_name[TYPES];
extern const int fx_min[FX_FIELDS], fx_max[FX_FIELDS], default_fx[FX_FIELDS];
extern const int bus_min[], bus_max[], default_bus[];
extern const int output_min[], output_max[], default_output[];
extern const int param_min[PARAMS], param_max[PARAMS];
extern const int field_min[FIELDS], field_max[FIELDS];
extern const int source_min[SETTINGS], source_max[SETTINGS];
extern const int route_min[ROUTE_FIELDS], route_max[ROUTE_FIELDS];
extern const int lfo_min[LFO_FIELDS], lfo_max[LFO_FIELDS], default_lfo[LFO_FIELDS];
extern const Source default_source;
extern const Instrument default_instrument;
extern const Step empty_step;
static inline bool track_enabled(const Song *s, int t) { return (s->enabled & (1<<t))!=0; }
bool track_has_notes(const Song *s, int t);
void song_init(Song *s);
uint32_t song_hash(const Song *s);
void song_vary(const Song *in, Song *out, uint32_t seed, unsigned groups, int amount);
unsigned vary_groups(int scope);
bool vary_valid(Variation v);
int vary_sharing(const Song *s, Variation v);
bool vary_replay(const Song *base, const Song *recipe, Song *out, Variation last, const char *name);
void song_variation(const Song *in, Song *out, Variation settings, const char *name);
// Both stream readers close f. A NULL output requests validation only.
bool song_read(Song *s, FILE *f, char *error, size_t size);
bool song_load(Song *s, const char *path, char *error, size_t size);
bool song_save(const Song *s, const char *path);

typedef struct { int rate, channels, frames; int16_t *pcm; } Sample;
// The library owns slots 00..3F. Only the startup loader writes the upper bank.
enum { PACK_SAMPLES=75, BANK_SLOTS=SAMPLES+PACK_SAMPLES };
typedef struct { Sample sample; int start, end; } Region;
typedef struct {
    char name[MAP_NAME+1];
    int roots, layers, bytes, key[MAP_ROOTS], velocity[MAP_LAYERS];
    Region region[MAP_ROOTS][MAP_LAYERS];
} KeyMap;
typedef struct { int bpm; bool cached, weak; } Tempo;
typedef struct {
    Tempo tempo[BANK_SLOTS];
    Sample slot[BANK_SLOTS];
    char file[SAMPLES][256];
    bool pack;
    int maps, bytes;
    KeyMap *map[MAP_LIMIT];
} Bank;
Tempo tempo_detect(const Sample *s);
Tempo bank_tempo(Bank *b, int slot);
int tempo_choice(Tempo t, int octave);
bool map_name(const char *name);
int map_find(const Bank *b, const char *name);
const char *map_missing(const Bank *b, const Song *s);
Instrument map_patch(const KeyMap *m);
void map_free(KeyMap *m);
void map_scan(Bank *b, const char *dir);

bool pack_load(Bank *bank, const char *base);
bool song_needs_pack(const Song *song);
int bank_number(const char *file);
bool bank_save_slots(const Bank *bank, const char *dir);
bool bank_scan(Bank *b, const char *dir, const Song *song, bool persist);
bool bank_load(Bank *bank, const char *dir, const Song *song);
bool sample_read(Sample *out, FILE *f);
bool sample_load(Sample *out, const char *path);
bool sample_save(const Sample *s, const char *path);
void bank_free(Bank *bank);

typedef struct { double x,y,z; } Lorenz;
typedef struct { double a,b,u,v; } DoubleBob;
typedef struct { float x,y,vx,vy; } Boid;
typedef struct { double x,y,vx,vy; } MagnetBob;
// The table of a PINBALL track. Bumpers are sorted from low to high notes.
enum { PIN_WALLS=9, PIN_SLINGS=7 }; // The last two walls are slingshots
typedef struct { float x[BUMPERS], y[BUMPERS]; int count; } PinTable;
#define PIN_LENGTH 1.5
#define PIN_BALL .03
#define PIN_BUMPER .055
// One stem is one step of the phrase. Parents always come first.
typedef struct { int8_t parent, turn, depth, motif, rank; bool silent; } Stem;
typedef struct { Stem stem[PLANT_STEMS]; int count, deepest; } Plant;
// A marble between two rows: the row it left, its place in the next row and
// the way it took. Past the last row it rolls down the chute of exit `col`.
typedef struct { int8_t row, col, side; } Marble;
#define CUE_RADIUS .045
// A bolt from the cloud (y 0) to the ground (y 1). The main run comes first,
// then the branches. The line says when a node sounds, in steps of the run.
typedef struct { int8_t parent, line, degree, level; float x, y; } BoltNode;
typedef struct { BoltNode node[BOLT_NODES]; int count, steps; float ground; } Bolt;
typedef struct { int steps, forks, echo, jag, range; } BoltForm;
typedef struct { float x,y; double r; } Ripple;
typedef struct { double x,y,vx,vy; int cooldown[SIDES]; } Ball;
typedef struct {
    int type, sides, count, twin;
    double angle, flash[SIDES], x[BALLS], y[BALLS];
    Lorenz orbit[2];
    float glow[FLIES], phase[PLANETS], order;
    uint8_t cells[STEPS], sounding;
    int column, births, population, roll;
    union {
        struct { double x[MAP_HISTORY], r; int n, period; } map;
        struct { uint32_t row[ROW_HISTORY], hits; float density, change; } ca;
        double mass[MAX_MASSES+2]; // fixed ends at 0 and n+1
        struct {
            MagnetBob bob;
            float x[MAX_MAGNETS], y[MAX_MAGNETS], trail[BOB_TRAIL][2];
            int head, count, nearest, settled;
        } magnet;
        struct {
            uint8_t sand[GRID_CELLS], flash[GRID_CELLS];
            int drop, grains, topples;
        } pile;
        struct {
            double x, y;
            float plot[2][PLOT_POINTS];
            int head, count;
        } chase;
        Prediction prediction;
        struct { double ms; float heat, blow, flash[BATTLE_KINDS]; int last, sent; bool over; } fight;
        struct { int tooth[WHEELS], held; float turn[WHEELS]; int push; } gears;
        struct {
            float x, y, flip[2], flash[BUMPERS], sling[2], trail[24][2];
            int ball, hits, head, count;
            bool live, played, tilt;
        } pin;
        struct { float flash[PLANT_STEMS], grown, bend, cut; int now, crop, stage; } plant;
        struct {
            uint32_t set; // One bit for each switch, 1 is right
            int count, number, exit;
            float part, light[SWITCHES], drop;
            Marble marble[MARBLES_MAX];
        } run;
        struct {
            float x[CUE_MAX], y[CUE_MAX], vx[CUE_MAX], vy[CUE_MAX], aim, power;
            int count, number, moving;
            bool rolling, racked, armed;
        } cue;
        struct {
            int8_t height[SKIN_SIZE*SKIN_SIZE];
            float x, y, light, energy;
            int strikes;
            bool held;
        } skin;
        struct {
            float charge, flash, light[BOLT_NODES];
            int number, at; // Steps since the bolt left the cloud, or EMPTY
            bool called;
        } bolt;
        struct { double offset[2], bars; float height, flow; bool held; } tide;
        struct {
            uint8_t trail[SLIME_CELLS];
            struct { int8_t x, y, from_x, from_y; } forager[SLIME_MAX];
            int8_t x[SLIME_SPOTS_MAX], y[SLIME_SPOTS_MAX];
            int count, held, a, b; // The busiest path runs from a to b
            float part, settled, moved[SLIME_SPOTS_MAX];
        } slime;
        struct { float water[TUBES_MAX], tilt[TUBES_MAX], pour[TUBES_MAX], extra; int picked; } tube;
        struct {
            struct { float at, size; } wave[SEA_WAVES]; // -1 far out, 0 breaks, 1 has run back
            float height, foam, mix, rain;
            int from, to, set, sets;
            bool horn, called;
        } sea;
        struct {
            float charge, flash, km, rain, roll, light[BOLT_NODES], way[STORM_ROLLS]; // Thunder on its way, 0 to 1
            int number, at, steps; // Steps of the present bolt, zero for a distant one
            bool called, hush;
        } storm;
        DnaView dna;
        float swing[BOBS];
        struct { float head; int bars; bool audible; } loop;
        DoubleBob pair[2];
        Ripple wave[DROPS];
        Boid flock[BOIDS];
    };
} Scene;
typedef struct {
    uint64_t period, divisor, pulse, next, interval;
} Planet;
typedef struct { int wall, octave, patch, level; } WallHit;
// The next line of a tool with a grid of its own, see grid_seek.
typedef struct { int64_t line; uint64_t last, due; int unit; Rhythm rhythm; Feel feel; } GridClock;
typedef struct {
    Scene scene;
    Planet planet[BOBS];
    uint64_t ready[8];
    double wait;
    unsigned arrivals;
    float rate, energy, heading, spread;
    GridClock grid;
    uint8_t reached[DROPS];
    double phase[FLIES], detune[FLIES];
    uint64_t last_clock;
    unsigned simulation;
    uint32_t flashes;
    unsigned steps, generation;
    union {
        struct {
            uint64_t last_call;
            uint16_t hits;
            int rest, reply;
            bool waiting;
        } learner;
        struct {
            int64_t group, played;
            uint64_t due, thrown; // Master tempo units
            double ms;
            int event, line, bpm, grid, gap, rate, meter, cursor;
            unsigned origin;
            bool throwing;
        } fight;
        struct { int64_t tooth, slip[WHEELS]; int held, wound, push, way; } gears;
        struct {
            PinTable table;
            double x, y, vx, vy, flip[2], reach[2];
            uint64_t launch, due, start; // Master tempo units
            uint64_t rest[BUMPERS+2]; // Frames
            int still, hold[2];
            bool seen[2], ready, player, touched;
        } pin;
        struct { Plant plant; int64_t age, stay; } growth;
        struct {
            struct { int64_t start; int8_t col, side; } marble[MARBLES_MAX];
            uint32_t set;
            uint8_t passed[SWITCHES];
            int64_t dropped;
            int number;
            bool extra;
        } run;
        struct {
            double x[CUE_MAX], y[CUE_MAX], vx[CUE_MAX], vy[CUE_MAX];
            uint64_t launch, due; // Master tempo units
            uint64_t rest[CUE_MAX]; // Frames
            double line; // From the cue ball to its target
            float aim, power, reach;
            int number;
            bool ready, armed;
        } cue;
        struct {
            // Height and speed with a still border all round.
            float u[SKIN_SIZE+2][SKIN_SIZE+2], v[SKIN_SIZE+2][SKIN_SIZE+2];
            float mark[MARKS][2], rising[MARKS];
            uint64_t due, rest[MARKS];
            unsigned seen;
            int settle;
            bool moving;
        } skin;
        struct {
            Bolt bolt;
            int64_t age, goal; // Local units since the last return stroke
            int at, number;
            float force; // A bolt that is called early is a weak one
            bool called;
        } bolt;
        struct { double offset[2], last; } tide;
        struct {
            float trail[SLIME_CELLS], path[SLIME_SPOTS_MAX][SLIME_SPOTS_MAX];
            struct { int8_t x, y, from_x, from_y, spot, to, past[2]; } forager[SLIME_MAX];
            int8_t x[SLIME_SPOTS_MAX], y[SLIME_SPOTS_MAX];
            int held;
            float reach, settled, last;
        } slime;
        struct {
            double water[TUBES_MAX], limit[TUBES_MAX];
            uint64_t tip[TUBES_MAX], land[TUBES_MAX], rest[TUBES_MAX], last; // Master units, frames, master units
            float force[TUBES_MAX];
            uint8_t phase[TUBES_MAX];
        } tube;
        struct {
            struct { int64_t from, crest, end; float size; int number, note, wash; uint8_t stage; } wave[SEA_WAVES];
            int64_t next;
            uint64_t start; // The way to the other weather
            int number, called;
        } sea;
        struct {
            Bolt bolt;
            uint64_t start; // The way to the other distance
            int64_t age, goal;
            int number, at, steps, calls;
            float force, km;
            struct { int64_t from, line; float force, km; int number, left; uint8_t stage; } roll[STORM_ROLLS];
        } storm;
        struct {
            uint8_t change[DNA_LETTERS/4]; // XOR against immutable letters
            int begin, end, next, prepared, repeat[2], again;
            bool breath, closed, replay;
        } dna;
        double velocity[MAX_MASSES+2];
        Ball ball[BALLS];
        struct { double time, speed, drift; int hits; bool resting; } bounce[4];
    };
    bool pushed;
    uint32_t rng;
    int role, role_root, role_quality, role_patch;
    uint64_t bass_frame;
    int pending;
    WallHit hit[VOICES];
} Generator;
typedef struct { double phase; uint32_t rng; float held; } LfoState;
typedef struct {
    int track, length, count;
    unsigned id;
    Step step[TAKE][VOICES];
} Recording;
enum { MAX_NOTES=4096, TICK_UNITS=RATE*60/(4*TICKS) };
typedef struct {
    uint64_t start, end;
    int note, instrument, level;
} Played;
typedef struct {
    int track, grid, count, row;
    uint64_t origin, limit, start, end;
    bool done, full;
    Played note[MAX_NOTES];
    struct StrokeTake { uint8_t gesture, count, note[VOICES]; } stroke[MAX_NOTES];
} NoteTake;
typedef struct { Song *before, *after; } Undo;
bool notes_apply(Song *s, const NoteTake *take, Undo *undo, int *skipped);
bool notes_undo(Song *s, Undo *undo);
void undo_free(Undo *undo);
int pad_note(const Song *s, int pad, int octave);
enum { IDLE, RISE, FALL, HOLD, TAIL };
enum { A1, A2, A3, LEFT_GAIN, RIGHT_GAIN, DEPTH, DUTY, COEFFS };
enum { WAVES=5, MIPS=7, TABLE=512, STRING_SIZE=2048 };
typedef struct {
    uint32_t phase;
    int write, delay, divider, sub;
    float gain, blur, dispersion, fraction, z[2], prev, next;
    double pitch;
    float line[STRING_SIZE];
} StringVoice;
typedef struct {
    float x[4], y[4], c[4], s[4], decay[4], weight[4];
    double pitch;
} Modes;
typedef struct {
    uint32_t phase[7];
    int mip;
    float width, detune;
} SawBank;
typedef struct {
    float level, transient, bend, loss, prev, body;
    unsigned age;
    float plate[8], velocity[8], omega[8], high, slow, fixed, strike;
    uint32_t phase, second;
} DrumVoice;
typedef struct {
    int start, end, fade, slot, root, stop;
    const Sample *region;
} SampleVoice;
enum { GRAINS=3 };
typedef struct {
    double position[GRAINS], clock;
    float window[GRAINS], speed, density;
    int next;
} Cloud;
typedef struct {
    float z[2][4], g, feedback, k, dg, df, dk;
    int mode, previous, fade;
} PatchFilter;
typedef struct {
    uint32_t phase[3], lfo;
    int mip;
    float spread, chorus, bite;
} Section;
typedef struct {
    uint32_t phase[2];
    float low[3], band[3], g[3], gain[3], spread, air;
} Choir;
typedef struct {
    uint32_t phase, second;
    float glide, decay, drop, drive, sub, held;
    int countdown;
} Synth;
typedef struct {
    float a, b, gain, y, z;
} BodyMode;
// Sounds of a tool itself: water, weather, knocks and thunder, see foley.c.
// Beds go on for as long as the tool asks for them, the others die away.
enum { BED_RAIN, BED_WIND, BED_SURF, BED_WASH, BED_STREAM, BED_PEBBLES, BEDS };
enum { BLIPS=8, KNOCK_VOICES=2*TUBES_MAX, KNOCK_MODES=5, TUBE_LINE=128, CLAPS=6, THUNDER_VOICES=3, ARRIVALS=BOLT_NODES };
typedef struct {
    float s, c, turn, glide, keep, gain, pan;
    int wait, left; // Samples. A blip with nothing left is free
} Blip;
typedef struct {
    float s[KNOCK_MODES], c[KNOCK_MODES], turn[KNOCK_MODES], keep[KNOCK_MODES], gain[KNOCK_MODES], glide;
    float tick, tick_keep, dull, soft, back, part, pan, line[TUBE_LINE];
    int length, at, wait, left, kind;
    bool started;
} Knock;
typedef struct {
    float env, attack, fall, fade, gain, roll, aim, level, slope, open, shut, low[3], side[2], band[3][2];
    float clap[CLAPS], step[CLAPS], size[CLAPS], long_clap;
    float crack, crack_keep, edge, crack_size, sub, sub_step, sub_gain, sub_keep;
    float when[ARRIVALS], much[ARRIVALS];
    int age, hold, left, kind, cracks, wait, arrivals, next; // Control frames
} Thunder;
typedef struct {
    float target[BEDS], level[BEDS], slope[BEDS];
    float bright, open, sway, drift, gust, gust_aim, pour, pour_keep; // Surf, travel, wind and a pour
    float gain[2], gain_slope[2], loud, fade, fade_step, dc, under[2];
    float rain[4], surf[5], wash[4], wind[2][2], stream[2][2], wind_turn, stream_turn;
    float horn_phase, horn_step, horn_level;
    int horn, horn_age, age, gust_hold;
    Blip blip[BLIPS];
    Knock knock[KNOCK_VOICES];
    int knocks, tail_left;
    float tail[CONTROL][3]; // Low, middle and side of stolen voices
    Thunder thunder[THUNDER_VOICES];
    uint32_t noise, luck; // Every sample, every choice
    bool light;
} Foley;
typedef struct {
    uint32_t phase[3], old[3], vibrato;
    int mip, old_mip, cross, age, offset, delay[3];
    double previous;
    float depth, pressure, stick, spread, mix, hair, opening, low, scrape, accent, prior_level, weight;
    BodyMode body[2], sympathetic[2];
    uint64_t joined;
} Bow;
typedef struct {
    Instrument patch;
    PatchFilter filter;
    int stage, age, note, instrument, level, effect, value, pitch, arp, gate, stream, pan;
    double phase, position, increment, base, delta;
    float env, release_start, low[2], band[2], coeff[COEFFS], slope[COEFFS];
    uint32_t noise;
    uint64_t serial;
    float color, color_step, last[2], residual[2];
    int choke, restart;
    int cache, cursor; // Negative slots borrow a pre-fade waveform.
    bool steady, layered, arpeggiated;
    uint8_t string_index, gesture;
    float pull, buzz, previous;
    struct Attack {
        int remaining, note, inst, level, gate;
        uint8_t gesture, index;
    } pending;
    uint8_t owner; // One-based lead lane for harmony voices
    union {
        struct Percussion {
            Modes body;
            float pressure, strain, threshold, burst, loss;
            uint32_t phase;
            int next;
            bool alternate;
        } percussion;
        struct Shaker {
            float y[2], z[2], a[2], decay, energy, density, high;
            uint32_t phase;
            bool sweep;
        } shaker;
        StringVoice string;
        struct Keyboard {
            uint32_t phase[3], pick[3], vibrato;
            int delay, mip[2];
            float ring, decay, edge, loss, board, tap, pressure, bright;
            float second, second_decay, detune, impact, board_rate, stiffness, onset;
            uint32_t partial;
            bool upstroke;
        } keyboard;
        Modes modes;
        SawBank saw;
        DrumVoice drum;
        SampleVoice sample;
        Cloud cloud;
        Section section;
        struct {
            Bow bow; // Shared phase, link, pressure and body state
            struct Wind {
                float tongue, settle, bloom, decay, dynamics, slide, step, fraction, color, weight;
                int remaining, delay, write;
                float jet[JET_SIZE];
            } wind;
        };
        Choir choir;
        Synth synth;
        struct { uint32_t phase, rotor; float bar[5], click; } organ;
    };
} Voice;
enum { HALL_RING=4096, PRE_RING=RATE/5+1 };
typedef struct {
    float pre[PRE_RING][2], diffuser[2][2][512], line[8][HALL_RING];
    float damp[8], gain[8], pole, decay;
    int length[8], write, pre_pos, predelay, size;
} Hall;
typedef struct {
    double reduction;
    float threshold, attack, release, makeup, target, mix;
    int ramp;
} Compressor;
typedef struct {
    Compressor comp;
    double pump;
    unsigned attacks;
    Hall hall;
    int setting[FX_FIELDS];
    float wet[2], previous[2];
    int smooth;
    float attack, release, target, depth;
    int hold;
    bool eq, pulse, processing;
    float band[3], low[2], high[2], compression, reduction;
} Master;
typedef struct {
    Master master;
    float delay[MAX_BEAT+1][2], history[MAX_BEAT+2][2], loop[MAX_BEAT][2];
    float room[4][2309], damp[4], feedback[2], filter[2], high[2];
    float residual[2];
    int fade, echo_left, room_left;
    int source_fade[TRACKS];
    float accent, accent_depth; // A blow ducks every track outside its mask
    int accent_hold;
    unsigned accent_mask;
    float previous[TRACKS][2];
    float mute[TRACKS], mix[4], held[2], last[2], seam[2], lp, hp;
    int return_hold[2];
    float return_floor[2];
    float lp_target, hp_target, param[BUS_FIELDS], send[TRACKS][2];
    bool cross_repeat;
    unsigned frames;
    int history_pos, write, room_pos[4], length, pos, repeat, tap, old_tap, cross, crush;
    double age, lag;
    Performance active, automated, live;
} Bus;
typedef struct {
    int16_t *pcm;
    int bars, frames, capacity;
    uint64_t end;
    bool started, done;
} Tape;
typedef struct {
    Voice voice;
    int track, channel, key, held;
    Played *played;
    bool stroke;
} LiveVoice;
// Repeated, unmodulated notes can share their filtered mono waveform.
// Keep short checkpoints so a bend or a live edit can resume ordinary DSP.
enum { WAVE_SLOTS=24, WAVE_LENGTH=20480, CHECKPOINT=8 };
typedef struct {
    double phase;
    float low, band;
} FilterState;
typedef struct {
    double increment;
    float filter[3], color;
    int type, ratio, length;
    uint64_t used;
    float sample[WAVE_LENGTH];
    FilterState state[WAVE_LENGTH/CHECKPOINT];
} NoteWave;
// Dedicated clip transport. The voice supplies only the shared filter and gain ramps.
typedef struct {
    Voice filter;
    uint64_t start, end, restart, pass;
    int bpm, fit, length, mode, interval, slot, first, limit, shift;
    int meter, rate, hz;
    double offset;
    bool started, done, audible;
    double position, speed, grain, previous;
    int age, hop, fade, cross, write;
    int scrub, slice, repeat, blend;
    double cursor, anchor;
    uint64_t until;
    float seam[2];
    float history[1024][2];
} LoopPlayer;
typedef struct {
    uint64_t due;
    uint8_t lane, hit;
} Repeat;
typedef struct {
    uint64_t index, due, step, delay, last_due;
    Repeat repeat[3*VOICES];
    int repeats, phrase, position, beat, skip;
    uint64_t strum_end;
    bool rolling;
    unsigned steer;
    Step fill;
    int tick, row, pos;
    uint32_t random;
} TrackClock;
typedef struct {
    uint64_t frame;
    int stream, phrase, step, tick, beat;
    uint8_t skip, hit; // Lane mask, then repeat number (stream is the lane for repeats).
    Step note;
} Delayed;
enum { DELAYED=128 };
typedef struct {
    Delayed event[DELAYED];
    int count;
} NoteQueue;
enum { ARPEG_KEYS_MAX=16 };
typedef struct {
    int channel, key, note, instrument, level, ticks, recorded;
    bool down, sustained;
} ArpegKey;
typedef struct {
    ArpegKey key[ARPEG_KEYS_MAX];
    int count, input, source, seed, speed, swing, eighth, meter, chord;
    uint32_t random, human;
    uint64_t cursor, local, due, release;
} ArpegState;
enum { CLICK_BEEP, CLICK_WOOD, CLICK_HAT, CLICK_SOUNDS, CLICK_DEFAULT=50 };
typedef struct { int level, sound, practice, record, bars; } ClickSettings;
typedef struct {
    int beat, remaining, until;
} ClickClock;

typedef struct Engine {
    struct MidiOut *midi; // Live transport only. Never copied to previews, fades or export.
    struct Engine *audition;
    const struct Engine *parent;
    Song song;
    Progression preview;
    int chord;
    NoteWave cache[WAVE_SLOTS];
    uint64_t stamp;
    double sine[SINE_SIZE];
    float table[MIPS][WAVES][TABLE+1];
    Bus bus;
    struct Looper *looper;
    Tape tape;
    Automation pass;
    TrackPad pad[TRACKS];
    int write_track; // one-based for single-track overdub, zero for full FX pass
    bool pads_active;
    int song_step, move, enabled, pending;
    bool writing, pass_ready, tempo_lock;
    float stem[TRACKS][2], peak[TRACKS];
    Foley foley[TRACKS];
    int foleys; // Tracks whose own sounds are awake
    const Bank *bank;
    AmpState amp[TRACKS];
    unsigned steals;
    // The latest attack of each track, for tools that listen to another one.
    struct { uint64_t frame; unsigned count; int level; } struck[TRACKS];
    Voice voice[TRACKS][VOICES];
    bool upstroke[TRACKS];
    double last_pitch[TRACKS][INSTRUMENTS];
    Generator generator[TRACKS];
    LoopPlayer player[TRACKS];
    LfoState lfo[LFOS];
    float input[INPUTS], mod[TRACKS][DESTS];
    Recording recording;
    LiveVoice live[VOICES];
    int bend[16], pressure, live_count, first_step;
    bool pedal[16];
    NoteTake *take;
    int bpm, row, chain_row, step, tick, loop_phrase, track, scene_row;
    unsigned clock;
    uint64_t frame, serial, tempo_clock;
    // Song position of the running clocks, so a battle can start in the middle.
    int64_t fight_units;
    double fight_frames;
    unsigned fight_origin;
    uint64_t next_orbit, next_free, next_track, next_note;
    uint64_t next_repeat;
    int stroke_due;
    bool fill;
    uint32_t passes[TRACKS][PHRASES];
    TrackClock rhythm[TRACKS];
    ArpegState arpeggio[TRACKS];
    int arpeggios;
    uint64_t next_arpeg, idle_clock;
    NoteQueue delayed[TRACKS];
    int independent, edges, bar_step;
    ClickSettings click;
    ClickClock practice;
    int click_left, click_pitch, click_delay;
    bool defer_click;
    bool metronome;
    bool playing;
    // The callback and export worker each provide private crossfade storage.
    struct Engine *outgoing;
    NoteWave *borrowed;
    SceneState original;
    unsigned revision;
    int slot, letter, queued, scene_mute, transpose, from_bpm, ramp_ticks;
    uint64_t fade_units;
    unsigned amp_mask, amp_age; // outgoing tracks with short tails
    bool arranged, offline, finished, refresh_sends;
    const Song *variation; // Audio-owned queue staging, valid through the requested boundary
    bool vary_scene;
    int sound_letter;

} Engine;

void amp_tracks(Engine *e, float stem[][CONTROL][2], int n, unsigned mask);
void arpeg_sync(Engine *e);
void arpeg_reset(Engine *e, int t);
void arpeg_frame(Engine *e);
void arpeg_live(Engine *e, MidiEvent event, int track, int inst, int note);
void arpeg_tick(Engine *e, int t, int phrase, int step, int tick);
void arpeg_generate(Engine *e, int t, Step note);
void arpeg_on(Engine *e, int t, int note, int inst, int level);
void arpeg_off(Engine *e, int t);
int arpeg_rate(const Arpeggiator *a, unsigned pad);
int arpeg_gate(const Arpeggiator *a, unsigned pad);
bool live_strum(Engine *e, int track, int inst, const int *note, int count, int gesture, int level, bool preview);
void strum_release(Engine *e);
void live_event(Engine *e, MidiEvent event, int track, int inst, int note);
void notes_arm(Engine *e, NoteTake *take, int track, int grid, int bars);
void notes_finish(Engine *e);
void update_chord(Engine *e);
const Chord *current_chord(const Engine *e);
int role_note(const Song *s, int note, int octave);
int follow_note(const Engine *e, int t, int note);
int harmony_notes(const Engine *e, int t, int note, int extra[2]);
int scale_note(const Song *s, int degree);
int ascending_note(const Song *s, int degree, int count);
int life_note(const Song *s, int row);
int snap_note(const Song *s, int note);
void lorenz_step(Lorenz *l, double rho, double h);
void life_seed(const Song *song, int t, unsigned round, uint8_t cells[STEPS]);
uint32_t cell_next(uint32_t row, int width, int rule, bool wrap);
int life_evolve(uint8_t cells[STEPS], int rule);
int loop_bars(const Song *song, const Sample *s, int frames, int bpm);
void clock_reset(Engine *e, int t);
void track_edges(Engine *e, bool boundary);
int accent_step(const Engine *e, int t);
// Performance and pad lanes restart on scene entry or a grid wrap.
static inline int scene_time(const Engine *e, int lane, int x, int left, int right) {
    if (!e->arranged || !x) return x;
    const SongScene *c=&e->song.arrangement.scene[e->letter];
    int d=c->shift[lane];
    if (!d) return x;
    int unit=lane ? TICKS : 1, bar=bar_steps(&e->song)*unit, y=x+d*unit;
    return y>left && y<right && y/bar==x/bar && (!c->bars || x/bar<c->bars) ? y : x;
}
static inline bool order_start(const Engine *e) {
    return !e->chain_row && !e->step && (!e->row || (e->arranged && e->tempo_clock<TICK_UNITS));
}
static inline int local_tick(const Engine *e, int t) {
    return (e->independent&(1<<t)) ? e->rhythm[t].tick : e->tick;
}
static inline uint64_t local_step(const Engine *e, int t) {
    return (e->independent&(1<<t)) ? e->rhythm[t].step : e->tempo_clock/STEP_UNITS;
}
void loop_region(const Instrument *a, const int *p, int frames, int *first, int *limit);
void loop_block(Engine *e, int t, float out[][2], int n);
void generator_edit(Engine *e, int t, const Source *old, bool reseed);
void generator_reset(Engine *e, int t);
void signals_clear(Engine *e, int t);
void clear_lanes(Voice lane[VOICES]);
void generator_frame(Engine *e, bool boundary);
void engine_record(Engine *e, int track, int length, unsigned id);
int song_insert(Song *s, const Recording *r, int row);
void engine_init(Engine *e, const Song *song, const Bank *bank);
void engine_tracks(Engine *e);
void engine_browse(Engine *e, Engine *scratch, int track, int type);
void engine_choose(Engine *e, int track);
// Panel auditions follow the selected order edge through clone and A/B.
enum { LOOP_CHAIN=PHRASES, LOOP_LINK };
void engine_play_slot(Engine *e, int row, int track, int loop_phrase, int slot);
void engine_play(Engine *e, int row, int track, int loop_phrase);
void engine_stop(Engine *e);
void scene_queue(Engine *e, int slot);
void arrangement_start(Engine *e, int slot);
void arrangement_tick(Engine *e);
void apply_variation(Engine *e);
uint64_t arrangement_frames(const Song *s, int *bars, bool whole);
int gear_cycle(const int *p);
int gear_meeting(const int *p, const int tooth[WHEELS]);
double gear_bars(const Song *s, int t, int teeth);
void pin_table(const Song *s, int t, PinTable *out);
void pin_flipper(int side, double lift, double ends[4]);
extern const double pin_wall[PIN_WALLS][4];
void plant_build(const Song *s, int t, int crop, Plant *out);
int plant_lines(const Song *s, int t, int stems);
int marble_period(const int *p);
uint32_t marble_ways(const Song *s, int t);
double marble_bars(const Song *s, int t);
int marble_note(const Song *s, int t, int exit);
int cue_note(const Song *s, int t, int ball, int balls);
double cue_rack(const Song *s, int t, int turn, double x[CUE_MAX], double y[CUE_MAX]);
void skin_marks(const Song *s, int t, float mark[MARKS][2]);
int skin_note(const Song *s, int t, int mark);
void bolt_build(const Song *s, int t, int number, Bolt *out);
int bolt_note(const Song *s, int t, int degree);
void bolt_shape(BoltForm form, uint32_t seed, int number, Bolt *out);
double tube_ratio(const Song *s, int t, int tube);
int tube_note(const Song *s, int t, int tube);
int sea_note(const Song *s, int t, int degree);
int storm_note(const Song *s, int t, int degree);
int storm_steps(const int *p, double km);
double storm_km(const Song *s, int t, double bars);
void storm_bolt(const Song *s, int t, int number, int steps, Bolt *out);
double tide_height(const Song *s, int t, double bars, const double offset[2]);
double tide_mark(const int *p, int mark);
int tide_note(const Song *s, int t, int mark);
void slime_spots(const Song *s, int t, int8_t x[SLIME_SPOTS_MAX], int8_t y[SLIME_SPOTS_MAX]);
int slime_note(const Song *s, int t, int spot);
void battle_seek(Engine *e, int slot);
void battle_wrap(Engine *e);
void restart_tracks(Engine *e);
uint64_t outgoing_block(Engine *e, float stem[][CONTROL][2], int n, unsigned trigger);
void note_on(Engine *e, int track, int note, int instrument, int level);
void note_off(Engine *e, int track);
void generate_note(Engine *e, int t, Step note, int stream);
void update_voices(Engine *e);
void click_mix(Engine *e, float *out, int frames);
int click_beats(Engine *e, ClickClock *clock, float *out, int frames, bool counting);
void engine_render(Engine *e, float *out, size_t frames);
int row_bars(const Song *s, int row);
int song_bars(const Song *s);
void performance_tick(Engine *e);
int loop_repeat(int y);
int loop_slice(int x, int count);
int loop_cuts(const SliceMap *map, int first, int limit, int *cuts);
void pad_tick(Engine *e);
unsigned tracker_pad(const Engine *e, int t, bool boundary);
int steer_pitch(const Song *song, int note, int steps, int octaves);
int tracker_pitch(const Song *song, int note, unsigned word);
int steer_level(int level, float y);
bool pad_flick(Engine *e, int t, bool push, bool release);
void pad_control(Engine *e, float sum[][DESTS]);
void pad_finish(Engine *e);
void bus_block(Engine *e, float stem[][CONTROL][2], float *out, int n);
void bus_frame(Engine *e, float *out);
void tape_arm(Engine *e, int16_t *pcm, int bars);
void engine_tail(Engine *e);
typedef struct {
    int bpm, bars, rate, bits, effective; // Zero for changing tempo
    unsigned frames, music; // Output frames and 48 kHz source frames before score release
    bool stems, score, arranged;
} Plan;
bool export_plan(const Song *s, double seconds, Plan *plan);
bool export_wav(Engine *e, const char *path, const Plan *plan, void (*progress)(void *,int), void *data);
bool render_wav(Engine *e, const char *path, unsigned seconds);
#endif
