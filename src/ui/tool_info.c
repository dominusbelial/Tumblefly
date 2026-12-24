// SPDX-License-Identifier: GPL-3.0-or-later
// What the screens need to know about each tool, in saved number order.
// Drawing, stick names and row values stay with the code that uses them.
#include "ui.h"

const ToolInfo tool_info[SOURCES]={
    [PHRASE_SOURCE]={"PHR","TRACKER",NULL,WRITE_GROUP,0,0,
        "Notes you write or record",NULL,NULL},
    [TUMBLER]={"TMB","TUMBLER",NULL,PHYSICS_GROUP,N_SIDES,CHAOS,
        "Bouncy, playful hits",NULL,NULL},
    [BUTTERFLY]={"BFL","BUTTERFLY",NULL,CHAOS_GROUP,CHAOS,N_PLANETS,
        "Wandering melodies that never repeat",NULL,NULL},
    [ORRERY]={"ORR","ORRERY",NULL,RHYTHM_GROUP,N_PLANETS,N_FLIES,
        "Interlocking polyrhythms",NULL,NULL},
    [FIREFLIES]={"FLY","FIREFLIES",NULL,RHYTHM_GROUP,N_FLIES,RULE,
        "A groove that forms by itself","SCATTER","SCATTER PHASES"},
    [LIFE]={"LIF","LIFE",NULL,TEXTURE_GROUP,RULE,SCATTER,
        "Evolving cellular patterns","DRAW","DRAW / SELECT+A TO RESEED"},
    [PENDULUMS]={"PEN","PENDULUMS",NULL,PHYSICS_GROUP,N_BOBS,ARM_RATIO,
        "Slow phasing patterns",NULL,NULL},
    [DOUBLE_PENDULUM]={"DBL","DOUBLE","DOUBLE PENDULUM",CHAOS_GROUP,ARM_RATIO,DROP_RATE,
        "Wild, jerky phrases","KICK","KICK THE MOVING PENDULUM"},
    [RAIN]={"RAN","RAIN",NULL,TEXTURE_GROUP,DROP_RATE,N_BOIDS,
        "Gentle ambient ripples","DRAW","DRAW / A TO PLACE A STONE"},
    [SWARM]={"SWM","SWARM",NULL,TEXTURE_GROUP,N_BOIDS,N_RINGS,
        "Flowing, organic movement",NULL,NULL},
    [RINGS]={"RNG","RINGS",NULL,RHYTHM_GROUP,N_RINGS,L_LENGTH,
        "Precise world and techno beats","PATTERN","CONFIRM NEXT RING PATTERN"},
    [LOOP]={"LOP","LOOP",NULL,WRITE_GROUP,L_LENGTH,BALL_COUNT,
        "Plays a recording in time with the beat","SAMPLE",NULL},
    [BOUNCING_BALL]={"BNC","BOUNCE","BOUNCING BALL",PHYSICS_GROUP,BALL_COUNT,MAP_R,
        "Falling notes accelerate into a roll",NULL,NULL},
    [LOGISTIC]={"LOG","LOGISTIC","LOGISTIC MAP",CHAOS_GROUP,MAP_R,CELL_RULE,
        "One knob from steady loops to chaos",NULL,NULL},
    [AUTOMATON]={"AUT","AUTOMATON","1D AUTOMATON",RHYTHM_GROUP,CELL_RULE,ROW_LOW,
        "Rows of cells grow into chords or drums","RULE","NEXT RULE OR SAVE SEED ROW"},
    [SPRING_CHAIN]={"SPR","SPRING","SPRING CHAIN",PHYSICS_GROUP,MASSES,MAGNETS,
        "Pluck a wave of rising and falling notes",NULL,NULL},
    [MAGNET_PENDULUM]={"MAG","MAGNET","MAGNET PENDULUM",PHYSICS_GROUP,MAGNETS,GRID_SIZE,
        "A wandering bob finds its final note",NULL,NULL},
    [SANDPILE]={"SND","SANDPILE",NULL,RHYTHM_GROUP,GRID_SIZE,BIRTH_RATE,
        "Grains spill into bursts of notes",NULL,NULL},
    [PREDATOR_PREY]={"LV","PRED-PREY","PREDATOR-PREY",PHYSICS_GROUP,BIRTH_RATE,LEARN_MODE,
        "Two populations chase across octaves",NULL,NULL},
    [MARKOV]={"MRK","MARKOV","MARKOV LEARNER",WRITE_GROUP,LEARN_MODE,HEAR_KIND,
        "Learns your notes and plays an answer","FORGET","CONFIRM CLEARING LEARNED NOTES"},
    [BATTLE]={"BTL","BATTLE",NULL,WRITE_GROUP,HEAR_KIND,GEAR_WHEELS,
        "A recorded space battle plays the notes","HEAR","NEXT GROUP OF EVENTS TO HEAR"},
    [GEARS]={"GRS","GEARS",NULL,RHYTHM_GROUP,GEAR_WHEELS,PIN_BUMPERS,
        "Meshing wheels drift apart and meet","TEETH","NEXT SET OF TEETH"},
    [PINBALL]={"PIN","PINBALL",NULL,PHYSICS_GROUP,PIN_BUMPERS,PLANT_RULE,
        "Bumpers sing and the drain ends the line","TABLE","NEXT TABLE"},
    [PLANT]={"PLT","PLANT","GROWING PLANT",TEXTURE_GROUP,PLANT_RULE,SETTINGS,
        "One small phrase branches into many","SEED","NEW SEEDLING"}
};

const int pick_order[SOURCES]={
    PHRASE_SOURCE,BUTTERFLY,DOUBLE_PENDULUM,TUMBLER,
    PENDULUMS,LOGISTIC,BOUNCING_BALL,LOOP,
    RAIN,SWARM,LIFE,AUTOMATON,
    ORRERY,RINGS,FIREFLIES,SANDPILE,
    SPRING_CHAIN,MAGNET_PENDULUM,PREDATOR_PREY,PINBALL,
    MARKOV,BATTLE,GEARS,PLANT
};
