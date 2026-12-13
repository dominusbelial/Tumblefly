// SPDX-License-Identifier: GPL-3.0-or-later
#include "presets.h"
#include <string.h>

const char *const category_name[]={"Bass","Lead","Pad","Keys","Pluck","Mallet","Drums","FX","Recordings"};

// The common patch controls are followed by the engine's own controls,
// in PATCH order. Unused controls keep the defaults when switching types.
#define SOUND(name,cat,type,gain,pan,a,d,s,r,hz,q,...) \
    {name,CAT_##cat,{type,gain,pan,a,d,s,r,hz,q,50,2,25,0},{__VA_ARGS__}}
const Preset preset[PRESETS]={
    {"Reed bass",CAT_BASS,{SAW,46,0,9,150,32,235,940,36,50,2,25,0},{0}},
    {"Deep bass",CAT_BASS,{SINE,88,0,4,210,70,120,1250,8,50,2,25,0},{0}},
    {"Rubber bass",CAT_BASS,{FM,65,0,4,120,38,150,740,19,50,1,12,0},{0}},
    {"Arc lead",CAT_LEAD,{PULSE,42,0,6,160,50,155,2600,25,39,2,25,0},{0}},
    {"Air lead",CAT_LEAD,{TRIANGLE,72,0,18,210,70,190,4300,8,50,2,25,0},{0}},
    {"Dusk pad",CAT_PAD,{PULSE,34,-14,42,320,43,310,820,28,32,2,25,0},{0}},
    {"Haze pad",CAT_PAD,{SAW,38,8,96,360,42,680,1300,14,50,2,25,0},{0}},
    {"Sun bell",CAT_MALLET,{FM,58,0,3,200,33,815,6300,16,50,3,15,0},{0}},
    {"Ice bell",CAT_MALLET,{FM,45,7,2,315,16,660,8200,9,50,5,21,0},{0}},
    {"Oak pluck",CAT_PLUCK,{TRIANGLE,80,0,2,180,9,170,3300,28,50,2,25,0},{0}},
    {"Soft keys",CAT_KEYS,{FM,54,0,9,350,28,290,3600,12,50,2,7,0},{0}},
    {"Marimba",CAT_MALLET,{SINE,79,-5,3,200,8,140,7600,8,50,2,25,0},{0}},
    {"Kick",CAT_DRUMS,{SAMPLE,100,0,0,0,100,0,9500,0,50,2,25,0},{0}},
    {"Snare",CAT_DRUMS,{SAMPLE,94,0,0,0,100,0,14000,12,50,2,25,1},{0}},
    {"Hat",CAT_DRUMS,{NOISE,30,24,1,38,0,30,15500,10,50,2,25,0},{0}},
    SOUND("Palm bass", BASS,PLUCK,97,0,1,320,62,185,2350,18, 47,32,61,8),
    SOUND("Tide bass", BASS,WAVETABLE,82,0,3,310,61,160,1330,32, 38),
    SOUND("Wire bass", BASS,SUPERSAW,84,0,4,220,55,120,1780,38, 3,23,44,26),
    SOUND("Ember", LEAD,WAVETABLE,65,0,7,215,68,225,4200,23, 87),
    SOUND("Brass wing", LEAD,SUPERSAW,85,0,14,175,74,200,5100,17, 5,30,51,40),
    SOUND("Sea reed", LEAD,ORGAN,82,0,6,145,77,210,6600,10, 88,14,65,12,28,7,22),
    SOUND("Sunbeam", LEAD,SUPERSAW,92,0,9,255,75,275,7100,14, 7,61,67,59),
    SOUND("Rain silk", PAD,WAVETABLE,59,-8,230,515,65,960,3100,10, 96),
    SOUND("Warm mist", PAD,SUPERSAW,84,0,295,570,81,1250,1900,18, 7,44,82,93),
    SOUND("Slow air", PAD,ORGAN,64,0,360,650,67,1460,2950,8, 82,69,14,40,12,0,58),
    SOUND("North star", PAD,WAVETABLE,50,9,485,610,71,1740,5100,25, 57),
    SOUND("Porch keys", KEYS,ORGAN,78,0,1,280,73,130,7300,12, 94,74,49,15,5,72,61),
    SOUND("Chapel", KEYS,ORGAN,70,0,32,420,83,480,5200,9, 85,47,9,69,47,0,14),
    SOUND("Tin pipes", KEYS,ORGAN,76,0,2,150,58,190,10100,15, 74,17,83,26,76,86,90),
    SOUND("Rose keys", KEYS,WAVETABLE,74,0,4,480,24,350,5400,12, 28),
    SOUND("Fir guitar", PLUCK,PLUCK,94,0,1,395,71,340,6800,15, 26,55,36,12),
    SOUND("Moon harp", PLUCK,PLUCK,95,0,3,670,74,940,5700,9, 7,43,83,0),
    SOUND("Koto", PLUCK,PLUCK,85,0,1,410,62,570,12300,15, 18,94,13,62),
    SOUND("Mute wire", PLUCK,PLUCK,99,0,0,220,31,180,8300,13, 73,82,23,31),
    SOUND("Wood rain", MALLET,MALLET,85,0,1,380,58,360,9200,10, WOOD,65,42),
    SOUND("Still pool", MALLET,MALLET,84,0,2,720,72,980,8200,8, VIBES,45,82),
    SOUND("Glass drop", MALLET,MALLET,70,0,1,425,61,720,14600,12, CRYSTAL,89,45),
    SOUND("Hill bell", MALLET,MALLET,68,0,2,840,70,1400,11200,11, BELL,80,91),
    SOUND("Warm bars", MALLET,MALLET,92,0,3,360,55,460,5300,6, WOOD,28,69),
    SOUND("Clay kick", DRUMS,DRUM,86,0,0,0,100,320,7300,6, KICK,89,38,63,93,61),
    SOUND("Ash snare", DRUMS,DRUM,76,0,0,0,100,190,12400,12, SNARE,45,31,32,39,49),
    SOUND("Shut hat", DRUMS,DRUM,59,16,0,0,100,70,18600,9, CLOSED_HAT,0,23,14,60,47),
    SOUND("Open hat", DRUMS,DRUM,50,19,0,0,100,350,16500,10, OPEN_HAT,0,18,17,81,46),
    SOUND("Ember tom", DRUMS,DRUM,80,-9,0,0,100,320,7350,13, TOM,70,33,23,59,54),
    SOUND("Hand clap", DRUMS,DRUM,81,5,0,0,100,185,8100,20, CLAP,0,73,32,80,63),
    SOUND("Stick rim", DRUMS,DRUM,72,8,0,0,100,110,11450,15, RIM,0,94,18,76,32),
    SOUND("Yard bell", DRUMS,DRUM,69,-6,0,0,100,250,9800,13, COWBELL,0,36,76,86,47),
    SOUND("Bent tine", FX,PLUCK,87,-4,1,450,60,840,14000,24, 3,99,4,100),
    SOUND("Beacon", FX,WAVETABLE,69,0,26,280,26,1040,6600,29, 100),
    SOUND("Jet stream", FX,SUPERSAW,94,0,115,690,73,1200,8800,23, 7,100,95,100),
    {"Frost dust",CAT_FX,{GRANULAR,94,0,12,570,71,480,10300,16,50,2,25,1},{39,94,16,18,7}},
    {"Undertow",CAT_FX,{GRANULAR,97,0,64,740,79,770,2300,22,50,2,25,0},{125,85,19,29,-12}}
};

Instrument preset_sound(int id) {
    static const int start[]={ [PLUCK]=DAMPING,[DRUM]=DRUM_MODEL,[WAVETABLE]=POSITION,
        [SUPERSAW]=UNISON,[ORGAN]=BAR1,[MALLET]=MATERIAL,[GRANULAR]=GRAIN_MS,[TYPES]=PARAMS };
    Instrument a=default_instrument;
    const Preset *r=preset+id;
    memcpy(a.param,r->core,sizeof r->core);
    int t=a.param[TYPE];
    if (t>=PLUCK) memcpy(a.param+start[t],r->extra,(start[t+1]-start[t])*sizeof(int));
    return a;
}

// Tone is independent of preset selection.
int preset_id(const Instrument *inst) {
    for (int i=0; i<PRESETS; i++) if (preset[i].core[TYPE]==inst->param[TYPE]) {
        Instrument a=preset_sound(i);
        a.param[CUTOFF]=inst->param[CUTOFF];
        if (!memcmp(inst,&a,sizeof a)) return i;
    }
    return EMPTY;
}

int preset_category(const Instrument *inst) {
    int id=preset_id(inst), t=inst->param[TYPE];
    if (id!=EMPTY) return preset[id].category;
    if (uses_sample(t) && inst->param[SLOT]>=2) return RECORDINGS;
    if (t==DRUM || t==SAMPLE || t==NOISE) return CAT_DRUMS;
    if (t==PLUCK) return CAT_PLUCK;
    if (t==MALLET) return CAT_MALLET;
    if (t==GRANULAR) return CAT_FX;
    return CAT_KEYS;
}
