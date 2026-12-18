// SPDX-License-Identifier: GPL-3.0-or-later
#include "presets.h"
#include <string.h>

const char *const category_name[]={"Bass","Lead","Pad","Keys","Pluck","Mallet","Drums","FX",
    "Strings","Choir","Brass","Texture","Baroque","Winds","Kit 808","Kit Room","Kit Lo-fi","Kit Glitch","Kit Rock","Kit Live","Recordings","INSTRUMENTS","MY SOUNDS"};

// The common patch controls are followed by the engine's own controls,
// in PATCH order. Unused controls keep the defaults when switching types.
#define SOUND(name,cat,type,gain,trim,pan,a,d,s,r,hz,q,...) \
    {name,CAT_##cat,{type,gain,pan,a,d,s,r,hz,q,50,2,25,0},{__VA_ARGS__},LP,trim}
#define PATCH(name,cat,type,gain,trim,a,d,s,r,hz,q,filter,...) \
    {name,CAT_##cat,{type,gain,0,a,d,s,r,hz,q,50,2,25,0},{__VA_ARGS__},filter,trim}
const Preset preset[ALL_PRESETS]={
    {"Reed bass",CAT_BASS,{SAW,91,0,9,150,32,235,940,36,50,2,25,0},{0},LP,4},
    {"Deep bass",CAT_BASS,{SINE,88,0,4,210,70,120,1250,8,50,2,25,0},{0},LP,0},
    {"Rubber bass",CAT_BASS,{FM,95,0,4,120,38,150,740,19,50,1,12,0},{0},LP,4},
    {"Arc lead",CAT_LEAD,{PULSE,45,0,6,160,50,155,2600,25,39,2,25,0},{0},LP,0},
    {"Air lead",CAT_LEAD,{TRIANGLE,60,0,18,210,70,190,4300,8,50,2,25,0},{0},LP,0},
    {"Dusk pad",CAT_PAD,{PULSE,64,-14,42,320,43,310,820,28,32,2,25,0},{0},LP,0},
    {"Haze pad",CAT_PAD,{SAW,91,8,96,360,42,680,1300,14,50,2,25,0},{0},LP,1},
    {"Sun bell",CAT_MALLET,{FM,66,0,3,200,33,815,6300,16,50,3,15,0},{0},LP,0},
    {"Ice bell",CAT_MALLET,{FM,55,7,2,315,16,660,8200,9,50,5,21,0},{0},LP,0},
    {"Oak pluck",CAT_PLUCK,{TRIANGLE,90,0,2,180,9,170,3300,28,50,2,25,0},{0},LP,2},
    {"Soft keys",CAT_KEYS,{FM,48,0,9,350,28,290,3600,12,50,2,7,0},{0},LP,0},
    {"Marimba",CAT_MALLET,{SINE,91,-5,3,200,8,140,7600,8,50,2,25,0},{0},LP,0},
    {"Kick",CAT_DRUMS,{SAMPLE,91,0,0,0,100,0,9500,0,50,2,25,0},{0},LP,7},
    {"Snare",CAT_DRUMS,{SAMPLE,95,0,0,0,100,0,14000,12,50,2,25,1},{0},LP,8},
    {"Hat",CAT_DRUMS,{NOISE,94,24,1,38,0,30,15500,10,50,2,25,0},{0},LP,3},
    SOUND("Palm bass", BASS,PLUCK,100,7,0,1,320,62,185,2350,18, 47,32,61,8),
    SOUND("Tide bass", BASS,WAVETABLE,90,0,0,3,310,61,160,1330,32, 38),
    SOUND("Wire bass", BASS,SUPERSAW,91,7,0,4,220,55,120,1780,38, 3,23,44,26),
    SOUND("Ember", LEAD,WAVETABLE,75,0,0,7,215,68,225,4200,23, 87),
    SOUND("Brass wing", LEAD,SUPERSAW,92,2,0,14,175,74,200,5100,17, 5,30,51,40),
    SOUND("Sea reed", LEAD,ORGAN,66,0,0,6,145,77,210,6600,10, 88,14,65,12,28,7,22),
    SOUND("Sunbeam", LEAD,SUPERSAW,99,2,0,9,255,75,275,7100,14, 7,61,67,59),
    SOUND("Rain silk", PAD,WAVETABLE,74,0,-8,230,515,65,960,3100,10, 96),
    SOUND("Warm mist", PAD,SUPERSAW,94,1,0,295,570,81,1250,1900,18, 7,44,82,93),
    SOUND("Slow air", PAD,ORGAN,67,0,0,360,650,67,1460,2950,8, 82,69,14,40,12,0,58),
    SOUND("North star", PAD,WAVETABLE,50,0,9,485,610,71,1740,5100,25, 57),
    SOUND("Porch keys", KEYS,ORGAN,66,0,0,1,280,73,130,7300,12, 94,74,49,15,5,72,61),
    SOUND("Chapel", KEYS,ORGAN,64,0,0,32,420,83,480,5200,9, 85,47,9,69,47,0,14),
    SOUND("Tin pipes", KEYS,ORGAN,79,0,0,2,150,58,190,10100,15, 74,17,83,26,76,86,90),
    SOUND("Rose keys", KEYS,WAVETABLE,64,0,0,4,480,24,350,5400,12, 28),
    SOUND("Fir guitar", PLUCK,PLUCK,91,1,0,1,395,71,340,6800,15, 26,55,36,12),
    SOUND("Moon harp", PLUCK,PLUCK,93,0,0,3,670,74,940,5700,9, 7,43,83,0),
    SOUND("Koto", PLUCK,PLUCK,93,0,0,1,410,62,570,12300,15, 18,94,13,62),
    SOUND("Mute wire", PLUCK,PLUCK,99,6,0,0,220,31,180,8300,13, 73,82,23,31),
    SOUND("Wood rain", MALLET,MALLET,100,2,0,1,380,58,360,9200,10, WOOD,65,42),
    SOUND("Still pool", MALLET,MALLET,82,0,0,2,720,72,980,8200,8, VIBES,45,82),
    SOUND("Glass drop", MALLET,MALLET,85,0,0,1,425,61,720,14600,12, CRYSTAL,89,45),
    SOUND("Hill bell", MALLET,MALLET,66,0,0,2,840,70,1400,11200,11, BELL,80,91),
    SOUND("Warm bars", MALLET,MALLET,92,2,0,3,360,55,460,5300,6, WOOD,28,69),
    SOUND("Clay kick", DRUMS,DRUM,89,0,0,0,0,100,320,7300,6, KICK,89,38,63,93,61),
    SOUND("Ash snare", DRUMS,DRUM,97,2,0,0,0,100,190,12400,12, SNARE,45,31,32,39,49),
    SOUND("Shut hat", DRUMS,DRUM,97,5,16,0,0,100,70,18600,9, CLOSED_HAT,0,23,14,60,47),
    SOUND("Open hat", DRUMS,DRUM,85,0,19,0,0,100,350,16500,10, OPEN_HAT,0,18,17,81,46),
    SOUND("Ember tom", DRUMS,DRUM,88,0,-9,0,0,100,320,7350,13, TOM,70,33,23,59,54),
    SOUND("Hand clap", DRUMS,DRUM,95,6,5,0,0,100,185,8100,20, CLAP,0,73,32,80,63),
    SOUND("Stick rim", DRUMS,DRUM,94,3,8,0,0,100,110,11450,15, RIM,0,94,18,76,48),
    SOUND("Yard bell", DRUMS,DRUM,59,0,-6,0,0,100,250,9800,13, COWBELL,0,36,76,86,47),
    SOUND("Bent tine", FX,PLUCK,69,0,-4,1,450,60,840,14000,24, 3,99,4,100),
    SOUND("Beacon", FX,WAVETABLE,70,0,0,26,280,26,1040,6600,29, 100),
    SOUND("Jet stream", FX,SUPERSAW,92,1,0,115,690,73,1200,8800,23, 7,100,95,100),
    {"Frost dust",CAT_FX,{GRANULAR,93,0,12,570,71,480,10300,16,50,2,25,1},{39,94,16,18,7},LP,9},
    {"Undertow",CAT_FX,{GRANULAR,100,0,64,740,79,770,2300,22,50,2,25,0},{125,85,19,29,-12},LP,7},

    // Bowed sections and brass share the section engine. Bite opens
    // the filter during the attack and settles after the swell.
    PATCH("Violas", STRINGS,ENSEMBLE,68,0,108,490,76,640,3100,14,LP, 19,26,12),
    PATCH("Cello dark", STRINGS,ENSEMBLE,96,0,69,380,79,390,1220,22,LADDER, 14,12,8),
    PATCH("High silk", STRINGS,ENSEMBLE,98,1,240,580,67,1150,330,9,HP, 39,65,0),
    PATCH("Rosin", STRINGS,ENSEMBLE,82,0,28,265,66,225,1950,25,NOTCH, 20,16,35),
    PATCH("Wide swell", STRINGS,ENSEMBLE,79,0,760,810,81,1690,2500,20,LP, 71,92,0),
    PATCH("Pizzicato", STRINGS,PLUCK,86,9,2,210,8,140,3100,16,LADDER, 60,38,33,2),
    PATCH("String box", STRINGS,SUPERSAW,92,6,180,650,71,930,475,13,NOTCH, 7,24,76,84),

    PATCH("Open ah", CHOIR,VOICE,93,3,85,380,70,510,4100,8,LP, 0,9,18),
    PATCH("Evening", CHOIR,VOICE,91,3,275,730,73,1190,3100,16,LADDER, 25,19,73),
    PATCH("Silver ee", CHOIR,VOICE,100,0,180,460,65,910,170,8,HP, 50,23,48),
    PATCH("Round oh", CHOIR,VOICE,97,0,125,580,74,740,2400,13,LP, 75,8,35),
    PATCH("Low oo", CHOIR,VOICE,92,4,260,690,68,1250,1650,24,LADDER, 100,4,80),
    PATCH("Whisper", CHOIR,VOICE,93,8,71,450,51,835,580,18,HP, 39,98,11),
    PATCH("Vespers", CHOIR,VOICE,91,5,540,700,77,1630,1350,28,NOTCH, 87,12,97),

    PATCH("Fanfare", BRASS,ENSEMBLE,72,0,16,280,70,220,1750,25,LP, 31,22,83),
    PATCH("Velvet horn", BRASS,ENSEMBLE,93,1,113,530,74,520,730,18,LADDER, 21,40,48),
    PATCH("Short stab", BRASS,ENSEMBLE,94,7,5,235,9,155,950,42,LADDER, 38,28,100),
    PATCH("Cup mute", BRASS,ENSEMBLE,97,8,22,340,56,191,1210,54,BP, 10,8,34),
    PATCH("Tuba", BRASS,ENSEMBLE,96,0,37,210,60,240,580,18,LP, 15,4,51),
    PATCH("Parade", BRASS,SUPERSAW,93,6,20,175,66,310,2120,35,LADDER, 5,29,55,45),

    PATCH("808 bloom", BASS,ANALOG,90,6,2,980,10,460,480,12,LADDER, 65,0,67,65),
    PATCH("Port bass", BASS,ANALOG,99,7,5,240,62,180,1100,35,LADDER, 52,146,47,0),
    PATCH("Dub step", BASS,ANALOG,98,4,4,430,34,235,760,24,LP, 55,55,39,17),
    PATCH("Hot wire", BASS,ANALOG,93,6,2,135,52,105,1830,60,LADDER, 24,25,97,10),
    PATCH("Byte bass", BASS,CHIP,91,2,1,180,61,81,2600,6,LP, CHIP_TRI,2,0),
    PATCH("Coin slot", BASS,CHIP,94,8,1,210,37,64,1600,22,LADDER, CHIP_PULSE,1,2),
    PATCH("Reef", BASS,WAVETABLE,97,5,7,300,52,130,840,44,LADDER, 68),

    PATCH("Jet flute", LEAD,PIPE,54,0,37,230,75,310,6200,9,LP, 23,5),
    PATCH("Bamboo", LEAD,PIPE,70,0,12,265,66,180,1460,19,NOTCH, 54,26),
    PATCH("Piccolo", LEAD,PIPE,69,0,8,180,71,210,190,14,HP, 11,88),
    PATCH("Clay pipe", LEAD,PIPE,78,0,55,470,63,420,2180,15,LADDER, 68,12),
    PATCH("Gliss", LEAD,ANALOG,75,0,7,280,73,160,3800,30,LADDER, 5,204,63,0),
    PATCH("Orbit lead", LEAD,ANALOG,61,0,13,370,58,299,1250,41,NOTCH, 19,87,35,4),
    PATCH("Star jump", LEAD,CHIP,90,3,1,115,51,63,11000,7,LP, CHIP_PULSE,0,0),
    PATCH("Bit sprint", LEAD,CHIP,70,0,1,240,67,89,3700,19,LP, CHIP_PULSE,2,3),
    PATCH("Save point", LEAD,CHIP,96,9,3,154,42,186,1600,47,BP, CHIP_PULSE,3,7),

    PATCH("Cloud bank", TEXTURE,VOICE,91,6,365,830,77,1840,940,45,BP, 12,89,95),
    PATCH("Steam", TEXTURE,PIPE,87,0,360,570,65,1270,460,24,HP, 100,48),
    PATCH("Ice shelf", TEXTURE,ENSEMBLE,97,4,530,650,74,1720,1800,60,BP, 86,100,15),
    PATCH("Dark stars", TEXTURE,WAVETABLE,57,0,170,730,60,1330,225,21,HP, 98),
    PATCH("Old radio", TEXTURE,NOISE,98,0,420,770,43,1160,1150,76,BP, 0),
    PATCH("Tin ocean", TEXTURE,CHIP,61,0,295,640,57,1260,780,66,LADDER, CHIP_NOISE,2,13),
    PATCH("Dust halo", TEXTURE,GRANULAR,100,8,160,660,69,1040,340,27,NOTCH, 190,93,10,21,-7),
    PATCH("Soft prism", TEXTURE,ORGAN,71,0,450,730,81,1390,610,34,NOTCH, 70,81,15,7,43,0,78),

    PATCH("Palm drum", MALLET,MEMBRANE,98,4,0,570,42,430,5800,10,LP, 32,36,74),
    PATCH("Tabla", MALLET,MEMBRANE,93,3,0,340,52,310,2950,25,NOTCH, 84,29,98),
    PATCH("Frame drum", MALLET,MEMBRANE,96,5,1,460,50,480,1970,25,LADDER, 17,16,41),
    PATCH("Log tap", MALLET,MEMBRANE,96,14,0,183,12,100,1120,36,BP, 61,28,79),

    // Each kit uses the same five slots: kick, snare, hat, tom and accent.
    PATCH("808 kick", 808,DRUM,85,0,0,0,100,590,4700,6,LP, KICK,75,40,30,98,96),
    PATCH("808 snare", 808,DRUM,100,1,0,0,100,240,11700,13,LP, SNARE,36,40,39,62,65),
    PATCH("808 hat", 808,DRUM,94,4,0,0,100,87,6100,18,HP, CLOSED_HAT,0,24,16,80,51),
    PATCH("808 tom", 808,DRUM,66,0,0,0,100,410,6600,7,LP, TOM,47,17,29,85,79),
    PATCH("808 clap", 808,DRUM,99,0,0,0,100,250,830,17,HP, CLAP,0,58,21,67,80),
    PATCH("Room kick", ROOM,MEMBRANE,97,8,0,220,8,270,920,10,LP, 0,29,33),
    PATCH("Room snare", ROOM,DRUM,89,0,0,0,100,290,540,16,NOTCH, SNARE,25,65,9,44,72),
    PATCH("Room hat", ROOM,NOISE,65,0,1,87,0,89,5100,17,HP, 0),
    PATCH("Room tom", ROOM,MEMBRANE,95,3,0,380,21,310,7300,5,LP, 27,32,86),
    PATCH("Room rim", ROOM,DRUM,95,8,0,0,100,130,750,11,HP, RIM,0,67,5,79,51),
    PATCH("Dust kick", LOFI,DRUM,99,4,0,0,100,370,870,34,LADDER, KICK,40,80,86,65,61),
    PATCH("Dust snare", LOFI,DRUM,92,12,0,0,100,210,1600,54,BP, SNARE,17,96,81,48,45),
    PATCH("Dust hat", LOFI,CHIP,99,0,0,112,0,75,3400,43,BP, CHIP_NOISE,2,6),
    PATCH("Dust tom", LOFI,MEMBRANE,99,8,0,250,16,220,980,43,LADDER, 44,49,84),
    PATCH("Dust bell", LOFI,DRUM,75,0,0,0,100,210,2100,54,LADDER, COWBELL,0,47,77,87,63),
    PATCH("Zap kick", GLITCH,DRUM,92,2,0,0,100,240,520,55,NOTCH, KICK,100,89,89,73,38),
    PATCH("Zap snare", GLITCH,CHIP,96,2,1,217,0,80,1200,54,NOTCH, CHIP_NOISE,1,15),
    PATCH("Zap hat", GLITCH,DRUM,92,0,0,0,100,165,7100,61,BP, OPEN_HAT,0,95,69,82,26),
    PATCH("Zap tom", GLITCH,MEMBRANE,98,6,0,186,3,125,380,61,BP, 93,56,94),
    PATCH("Zap rim", GLITCH,CHIP,92,6,0,133,0,53,690,25,HP, CHIP_PULSE,0,12),
    PATCH("Arpeg bells", MALLET,MALLET,88,0,2,330,50,420,8600,9,LP, CRYSTAL,66,78),
    PATCH("Chip arpeg", LEAD,CHIP,97,1,1,145,43,70,6200,12,LP, CHIP_PULSE,1,3),
    PATCH("Pluck cascade", PLUCK,PLUCK,90,1,1,510,60,255,7300,18,LP, 22,64,42,12),
    SOUND("Cold Tremolo", PLUCK,PLUCK,88,0,0,1,520,88,80,12600,10, 17,98,6,4),
    SOUND("Tight Rhythm", PLUCK,PLUCK,100,7,0,1,240,80,40,9600,8, 24,80,13,4),
    SOUND("Low A Chug", PLUCK,PLUCK,100,8,0,1,220,76,35,8800,8, 22,82,10,3),
    SOUND("Glass Clean", PLUCK,PLUCK,91,1,0,1,440,73,370,7600,11, 26,69,26,10),
    SOUND("Twin kick", DRUMS,DRUM,91,4,0,0,0,100,145,13500,6, KICK,54,63,58,93,12),
    SOUND("Alloy 14", DRUMS,DRUM,95,1,0,0,0,100,210,12800,10, SNARE,47,30,33,48,54),
    SOUND("Dry 13", DRUMS,DRUM,98,4,0,0,0,100,140,11400,10, SNARE,32,29,30,46,31),
    SOUND("Octoban", DRUMS,DRUM,99,0,0,0,0,100,185,9200,10, TOM,32,31,29,39,22),
    SOUND("Rack 8", DRUMS,DRUM,99,0,0,0,0,100,190,8800,11, TOM,38,30,27,42,25),
    SOUND("Rack 10", DRUMS,DRUM,99,0,0,0,0,100,200,8500,11, TOM,40,29,26,45,28),
    SOUND("Rack 12", DRUMS,DRUM,99,0,0,0,0,100,210,8100,11, TOM,42,28,25,46,31),
    SOUND("Rack 14", DRUMS,DRUM,99,0,0,0,0,100,220,7800,11, TOM,44,27,24,47,34),
    SOUND("Floor 16", DRUMS,DRUM,99,0,0,0,0,100,230,7400,11, TOM,46,26,23,49,37),
    SOUND("Floor 18", DRUMS,DRUM,99,0,0,0,0,100,240,7100,11, TOM,48,25,22,51,40),
    SOUND("X-hat", DRUMS,DRUM,88,5,0,0,0,100,65,16600,9, CLOSED_HAT,0,25,21,69,48),
    SOUND("Ice crash", DRUMS,DRUM,94,0,0,0,0,100,820,13700,10, OPEN_HAT,16,66,48,53,33),
    SOUND("Thin crash", DRUMS,DRUM,90,0,0,0,0,100,900,12400,9, OPEN_HAT,21,57,41,64,39),
    SOUND("Mist crash", DRUMS,DRUM,80,0,0,0,0,100,980,11300,8, OPEN_HAT,25,49,42,73,47),
    SOUND("Rain crash", DRUMS,DRUM,80,0,0,0,0,100,1040,11800,8, OPEN_HAT,29,53,40,76,54),
    SOUND("Dusk crash", DRUMS,DRUM,80,0,0,0,0,100,1120,10200,8, OPEN_HAT,34,44,36,80,61),
    SOUND("Deep crash", DRUMS,DRUM,80,0,0,0,0,100,1200,9600,7, OPEN_HAT,40,39,36,85,71),
    SOUND("Dark bow", DRUMS,DRUM,99,1,0,0,0,100,940,9100,9, OPEN_HAT,6,49,24,73,56),
    SOUND("Dark bell", DRUMS,DRUM,92,0,0,0,0,100,880,9900,10, OPEN_HAT,6,60,21,48,50),
    SOUND("Ping bow", DRUMS,DRUM,99,1,0,0,0,100,820,12300,9, OPEN_HAT,3,65,27,52,43),
    SOUND("Ping bell", DRUMS,DRUM,80,0,0,0,0,100,770,13200,10, OPEN_HAT,3,77,25,36,39),
    SOUND("Dark china", DRUMS,DRUM,92,0,0,0,0,100,720,11400,12, OPEN_HAT,97,42,62,74,54),
    SOUND("Pin splash", DRUMS,DRUM,100,5,0,0,0,100,290,14900,12, OPEN_HAT,41,58,43,52,32),
    SOUND("Rain splash", DRUMS,DRUM,100,4,0,0,0,100,350,12600,11, OPEN_HAT,36,53,39,62,48),
    SOUND("Low splash", DRUMS,DRUM,100,4,0,0,0,100,430,11100,10, OPEN_HAT,33,49,37,70,62),
    SOUND("Short stack", DRUMS,DRUM,100,4,0,0,0,100,110,14500,9, OPEN_HAT,68,24,58,81,66),

    SOUND("Crunch", PLUCK,PLUCK,94,1,0,1,390,76,145,8800,10, 25,78,19,6),
    SOUND("Classic Lead", PLUCK,PLUCK,81,0,0,1,820,97,320,9800,9, 8,86,14,5),
    SOUND("Clean Chime", PLUCK,PLUCK,89,0,0,1,560,78,440,13400,9, 21,96,8,8),
    SOUND("Power Chord", PLUCK,PLUCK,100,4,0,1,285,82,70,8100,9, 27,77,16,4),
    SOUND("Bass Grit", BASS,PLUCK,100,5,0,1,430,78,155,4800,11, 36,68,20,5),

    // Keep the first five positions aligned with the other kits.
    SOUND("Natural Kick", ROCK,DRUM,86,1,0,0,0,100,340,7600,6, KICK,67,12,43,96,49),
    SOUND("Rock Snare", ROCK,DRUM,95,0,0,0,0,100,340,11800,9, SNARE,30,26,28,63,78),
    SOUND("Rock Pedal", ROCK,DRUM,93,5,0,0,0,100,85,17900,8, CLOSED_HAT,0,21,16,62,59),
    SOUND("Rock 12", ROCK,DRUM,95,0,0,0,0,100,300,6800,9, TOM,37,20,22,58,43),
    SOUND("Bright Crash 1", ROCK,DRUM,54,0,0,0,0,100,1450,15800,8, OPEN_HAT,14,58,35,70,78),
    SOUND("Rock Open", ROCK,DRUM,68,0,0,0,0,100,460,18100,9, OPEN_HAT,0,22,15,79,60),
    SOUND("Rock 8", ROCK,DRUM,95,0,0,0,0,100,270,7400,9, TOM,33,22,24,54,37),
    SOUND("Rock 10", ROCK,DRUM,95,0,0,0,0,100,285,7100,9, TOM,35,21,23,56,40),
    SOUND("Rock 14", ROCK,DRUM,95,0,0,0,0,100,315,6500,9, TOM,39,19,21,60,46),
    SOUND("Rock 16", ROCK,DRUM,95,0,0,0,0,100,330,6200,9, TOM,41,18,20,62,49),
    SOUND("Rock 18", ROCK,DRUM,95,0,0,0,0,100,345,5900,9, TOM,43,17,19,64,52),
    SOUND("Bright Crash 2", ROCK,DRUM,52,0,0,0,0,100,1600,14900,8, OPEN_HAT,19,54,32,77,90),
    SOUND("Bright Ride", ROCK,DRUM,78,0,0,0,0,100,1380,15200,9, OPEN_HAT,4,64,24,65,82),
    SOUND("Harpsichord 8'", BAROQUE,PLUCK,96,0,0,1,290,79,48,12900,8, 15,84,15,0),
    SOUND("Harpsichord 8'+8'", BAROQUE,PLUCK,96,0,0,1,290,79,48,12900,8, 15,84,15,0),
    SOUND("Harpsichord 8'+4'", BAROQUE,PLUCK,96,0,0,1,290,79,48,12900,8, 15,84,15,0),
    SOUND("Harpsichord Lute", BAROQUE,PLUCK,95,6,0,1,140,67,32,5200,6, 18,48,27,0),
    SOUND("Clavichord", BAROQUE,PLUCK,95,3,0,1,165,48,15,9800,9, 22,70,8,0),
    SOUND("Clavichord Bebung", BAROQUE,PLUCK,95,3,0,1,165,48,15,9800,9, 22,70,8,0),
    SOUND("Spinet", BAROQUE,PLUCK,96,1,0,1,200,71,42,14600,12, 32,96,6,0),
    SOUND("Virginal", BAROQUE,PLUCK,76,0,0,1,360,80,48,7700,5, 14,58,85,0),
    PATCH("Solo Violin", STRINGS,ENSEMBLE,71,0,6,115,83,27,6100,12,LP, 0,0,22),
    PATCH("Violin Spiccato", STRINGS,ENSEMBLE,79,0,3,85,74,18,6600,12,LP, 0,0,28),
    PATCH("Violin Sautille", STRINGS,ENSEMBLE,74,0,2,78,72,16,6700,12,LP, 0,0,30),
    PATCH("Violin Legato", STRINGS,ENSEMBLE,71,0,6,115,83,27,6100,12,LP, 0,0,22),
    PATCH("Violin Bridge", STRINGS,ENSEMBLE,70,0,5,110,82,40,8100,12,LP, 0,0,36),
    PATCH("Violin Section", STRINGS,ENSEMBLE,59,0,7,130,82,52,5550,12,LP, 50,12,18),
    PATCH("Viola", STRINGS,ENSEMBLE,65,0,7,130,84,63,4900,12,LP, 0,0,19),
    PATCH("Cello", STRINGS,ENSEMBLE,59,0,8,155,86,74,4350,12,LP, 0,0,18),
    PATCH("Violone 16'", STRINGS,ENSEMBLE,62,0,8,180,86,88,3450,12,LP, 0,0,18),
    PATCH("Viola d'amore", STRINGS,ENSEMBLE,65,0,7,130,84,650,5100,12,LP, 0,0,17),
    PATCH("Sopranino Recorder", WINDS,PIPE,57,0,5,94,88,31,9900,8,LP, 16,48),
    PATCH("Alto Recorder", WINDS,PIPE,50,0,7,112,90,39,7400,8,LP, 11,25),
    PATCH("Traverso", WINDS,PIPE,48,0,12,140,89,64,5200,9,LP, 48,17),
    PATCH("Flute", WINDS,PIPE,51,0,9,140,92,55,8600,7,LP, 26,34),
    PATCH("Concert Piccolo", WINDS,PIPE,60,0,6,110,86,33,12500,6,LP, 25,55),
    PATCH("Oboe", WINDS,SAW,51,0,8,112,85,42,7600,12,LP, 0),
    PATCH("Bassoon", WINDS,SAW,42,0,10,124,85,58,4600,10,LP, 0),
    PATCH("Clarinet", WINDS,PULSE,50,0,9,135,87,55,6450,8,LP, 0),
    PATCH("Contrabassoon", WINDS,SAW,32,0,13,140,85,65,3750,11,LP, 0),
    PATCH("Natural Trumpet", BRASS,ENSEMBLE,48,0,6,93,85,48,9400,13,LP, 0,0,47),
    PATCH("Natural Horn", BRASS,ENSEMBLE,40,0,19,172,90,80,3950,10,LP, 0,0,15),
    PATCH("Trumpet", BRASS,ENSEMBLE,48,0,7,108,86,45,10200,13,LP, 0,0,51),
    PATCH("Horn", BRASS,ENSEMBLE,44,0,15,151,88,85,4800,11,LP, 0,0,21),
    PATCH("Trombone", BRASS,ENSEMBLE,46,0,11,134,86,67,6350,12,LP, 0,0,34),
    PATCH("Timpani", MALLET,MEMBRANE,81,0,4,320,90,680,2500,8,LP, 50,14,59),
    PATCH("Timpani Soft", MALLET,MEMBRANE,81,0,7,320,90,740,1900,7,LP, 50,10,31),
    PATCH("Timpani Hard", MALLET,MEMBRANE,81,0,2,320,90,520,4300,8,LP, 50,19,91),
    PATCH("Fortepiano", KEYS,PLUCK,88,0,1,310,70,68,9500,8,LP, 36,85,15,14),
    PATCH("Grand", KEYS,PLUCK,70,0,3,560,82,124,7800,7,LP, 12,59,22,9),
    PATCH("Mandolin", PLUCK,PLUCK,100,0,1,280,76,185,10800,10,LP, 25,94,12,4),
    PATCH("Theorbo", PLUCK,PLUCK,66,0,2,610,85,495,5200,8,LP, 10,58,39,3),
    PATCH("Archlute", PLUCK,PLUCK,91,0,2,340,78,238,6900,8,LP, 24,68,28,4),
    PATCH("Harp", PLUCK,PLUCK,93,0,3,670,74,780,5700,9,LP, 13,43,83,0),
    PATCH("Gedackt 8'", KEYS,ORGAN,40,0,14,420,83,80,5200,9,LP, 96,0,14,0,0,0,0),
    PATCH("Principal 4'", KEYS,ORGAN,40,0,14,420,83,80,5200,9,LP, 0,95,0,0,27,0,0),
    PATCH("Fifteenth 2'", KEYS,ORGAN,37,0,14,420,83,80,5200,9,LP, 0,0,0,96,0,0,0),
    PATCH("Chamber Plenum", KEYS,ORGAN,57,0,14,420,83,80,5200,9,LP, 96,58,14,32,0,0,0),
    PATCH("Celesta", MALLET,MALLET,94,0,3,425,69,125,7400,8,LP, VIBES,31,62),
    PATCH("Glockenspiel", MALLET,MALLET,75,0,1,520,69,640,15200,10,LP, CRYSTAL,97,56),
    PATCH("11-String Guitar", PLUCK,PLUCK,57,0,4,540,82,405,4200,15,LP, 15,39,55,2),
    PATCH("Classical Guitar", PLUCK,PLUCK,61,0,4,465,79,280,4200,15,LP, 19,39,55,2),
    PATCH("Arpa Llanera", PLUCK,PLUCK,93,0,1,670,74,360,8500,9,LP, 24,82,27,0),
    PATCH("Cuatro", PLUCK,PLUCK,61,2,1,465,79,80,6900,15,LP, 19,39,55,2),
    PATCH("Tiple", PLUCK,PLUCK,85,2,1,365,76,145,11500,12,LP, 22,95,14,3),
    PATCH("Bandola Llanera", PLUCK,PLUCK,100,-2,1,280,76,185,10800,10,LP, 25,94,12,4),
    PATCH("Maracas", DRUMS,NOISE,88,3,3,60,0,28,5700,38,BP, 0),
    PATCH("Bajo Llanero", BASS,PLUCK,100,7,1,320,62,100,3400,18,LP, 47,64,35,8),
    PATCH("Requinto", PLUCK,PLUCK,90,2,1,295,71,105,13200,10,LP, 24,98,10,3),
    PATCH("Bandola Andina", PLUCK,PLUCK,95,-1,1,380,76,165,12500,12,LP, 22,96,16,3),
    PATCH("Furruco", DRUMS,NOISE,90,-3,12,85,0,58,1100,10,LP, 0),
    PATCH("Carraca", DRUMS,NOISE,90,12,1,155,0,31,8200,12,LP, 0),
    PATCH("Tambora", DRUMS,NOISE,90,2,1,320,0,115,4800,9,LP, 0),
#define PACK(name,cat,first,gain,trim,filter,hz,a,r,loop,k1,k2,k3,k4) \
    {name,CAT_##cat,{SAMPLE,gain,0,a,0,100,r,hz,0,50,2,25,SAMPLES+first},{loop,k1,k2,k3,k4},filter,trim},
#include "soundpack.inc"
#undef PACK
};

const int amp_sound[AMP_PRESETS]={
    COLD_TREMOLO,TIGHT_RHYTHM,LOW_A_CHUG,GLASS_CLEAN,
    CRUNCH,CLASSIC_LEAD,CLEAN_CHIME,POWER_CHORD,BASS_GRIT
};

int matching_amp(int sound) {
    for (int i=0; i<AMP_PRESETS; i++) if (amp_sound[i]==sound) return i;
    return EMPTY;
}

int pack_preset(int slot) {
    for (int i=PRESETS; i<ALL_PRESETS; i++) if (preset[i].core[SLOT]==slot) return i;
    return EMPTY;
}

int preset_group(const Bank *bank, int category, int list[ALL_PRESETS]) {
    int n=0, count=bank && bank->pack ? ALL_PRESETS : PRESETS;
    for (int i=0; i<count; i++) if (preset[i].category==category) list[n++]=i;
    return n;
}

Instrument preset_sound(int id) {
    static const int start[]={ [PLUCK]=DAMPING,[DRUM]=DRUM_MODEL,[WAVETABLE]=POSITION,
        [SUPERSAW]=UNISON,[ORGAN]=BAR1,[MALLET]=MATERIAL,[GRANULAR]=GRAIN_MS,
        [ENSEMBLE]=SECTION_SPREAD,[VOICE]=VOWEL,[PIPE]=BREATH,[MEMBRANE]=TENSION,
        [ANALOG]=SUB_LEVEL,[CHIP]=CHIP_WAVE,[TYPES]=SOUND_END };
    Instrument a=default_instrument;
    const Preset *r=preset+id;
    memcpy(a.param,r->core,sizeof r->core);
    if (id>=PRESETS) {
        int *p=a.param;
        p[ZONES]=r->extra[2] ? 4 : 1;
        p[TRACKING]=p[ZONES]==1 ? 0 : 100;
        p[LOOP_ON]=r->extra[0];
        if (p[LOOP_ON]) p[LOOP_START]=300;
        for (int z=0; z<p[ZONES]; z++) {
            int j=zone_slot(z);
            p[j]=p[SLOT]+z;
            p[j+1]=r->extra[z+1];
            if (z) p[j-1]=(r->extra[z]+r->extra[z+1]+1)/2;
        }
    }
    int t=a.param[TYPE];
    int end=t==GRANULAR ? FILTER_TYPE : start[t+1];
    if (t>=PLUCK) memcpy(a.param+start[t],r->extra,(end-start[t])*sizeof(int));
    a.param[FILTER_TYPE]=r->filter;
    a.param[TRIM]=r->trim;
    static const Piece pieces[]={
        {0,0,5,0},{0,0,68,0},{0,0,82,0},{0},
        {0,0,72,0},{0,0,76,47},{0,0,18,0},
        {0,0,100,0},{0,0,79,0},{0,0,59,0},{0,0,43,0},{0,0,30,0},{0,0,17,0},{0,0,6,0},{0},
        {CRASH,0,68,9},{CRASH,0,53,25},{CRASH,0,39,41},{CRASH,0,49,58},{CRASH,0,32,76},{CRASH,0,24,93},
        {RIDE_BOW,0,26,76},{RIDE_BELL,0,32,76},{RIDE_BOW,0,50,36},{RIDE_BELL,0,55,36},
        {CHINA,0,36,64},{SPLASH,0,57,17},{SPLASH,0,41,46},{SPLASH,0,32,68},{STACK,0,62,52},
        {0,0,14,0},{0},{0},{0,0,42,0},{0,0,12,0},
        {0},{0,0,83,0},{0,1,0,0},{0,0,43,0},{CRASH,0,85,32},{0,1,0,0},
        {0,0,79,0},{0,0,59,0},{0,0,30,0},{0,0,17,0},{0,0,6,0},
        {CRASH,0,74,63},{RIDE_BOW,0,71,53},
        {QUILL,0,0,0},{DOUBLE_QUILL,0,0,0},{OCTAVE_QUILL,0,0,0},{QUILL,0,57,0},
        {TANGENT,0,0,100},{BEBUNG,0,0,100},{QUILL,0,0,0},{QUILL,0,0,0}
    };
    _Static_assert(sizeof pieces/sizeof *pieces==SOLO_VIOLIN-COLD_TREMOLO,"piece table");
    if (id>=COLD_TREMOLO && id<SOLO_VIOLIN) a.piece=pieces[id-COLD_TREMOLO];
    static const uint8_t bows[][BOW_FIELDS]={
        {DETACHE,58,55,VIOLIN_BODY,1,100,0},
        {SPICCATO,62,64,VIOLIN_BODY,1,100,0},
        {SAUTILLE,62,67,VIOLIN_BODY,1,100,0},
        {LEGATO,58,55,VIOLIN_BODY,1,100,0},
        {BRIDGE,84,70,VIOLIN_BODY,1,100,0},
        {DETACHE,50,43,VIOLIN_BODY,2,35,0},
        {DETACHE,51,54,VIOLA_BODY,1,75,0},
        {DETACHE,54,61,CELLO_BODY,1,70,0},
        {DETACHE,60,67,BASS_BODY,1,40,0},
        {DETACHE,44,45,VIOLA_BODY,1,80,85}
    };
    _Static_assert(sizeof bows/sizeof *bows==SOPRANINO-SOLO_VIOLIN,"bow table");
    static const Orchestra models[]={
        // Breath, overblow, tongue, register, unused, vibrato
        {ORCH_JET,{0,16,48,74,77,0, 6}},
        {ORCH_JET,{0,11,25,58,50,0, 4}},
        {ORCH_JET,{0,48,17,42,29,0,31}},
        {ORCH_JET,{0,26,34,37,47,0,43}},
        {ORCH_JET,{0,25,55,53,90,0,24}},
        // Bore, reed, tongue, break, air, vibrato
        {ORCH_REED,{0,85,92,64, 0,28,38}},
        {ORCH_REED,{0,26,78,74, 0,37,16}},
        {ORCH_REED,{0,49,65,48,53,15, 0}},
        {ORCH_REED,{0, 6,78,74, 0,37,16}},
        // Bell, bloom, tongue, settle, slide, vibrato
        {ORCH_LIP,{0,86,20,83,23,0,13}},
        {ORCH_LIP,{0,27,89,42,72,0,32}},
        {ORCH_LIP,{0,98,29,70,32,0,21}},
        {ORCH_LIP,{0,39,71,50,56,0,38}},
        {ORCH_LIP,{0,52,48,67,49,0,12}},
        {ORCH_KETTLE,{0}}, {ORCH_KETTLE,{0}}, {ORCH_KETTLE,{0}},
        // Hammer, unison, board, damping
        {ORCH_HAMMER,{0,87,54,28,64}}, {ORCH_HAMMER,{0,52,31,74,18}},
        // Course, split, pick, palm, ring
        {ORCH_COURSES,{0,78,0,12,8,43}},
        {ORCH_COURSES,{0,39,52,39,11,92}},
        {ORCH_COURSES,{0,58,43,28,21,61}}
    };
    _Static_assert(sizeof models/sizeof *models==HARP-SOPRANINO,"orchestra table");
    if (id>=SOPRANINO && id<HARP) a.orch=models[id-SOPRANINO];
    // Single nylon courses. Split marks the lowest fingered string.
    if (id==ALTO_GUITAR) a.orch=(Orchestra){ORCH_COURSES,{0,0,43,53,10,89}};
    if (id==CLASSICAL_GUITAR) a.orch=(Orchestra){ORCH_COURSES,{0,0,40,53,10,78}};
    if (id==CUATRO || id==TIPLE) a.fret=id==CUATRO ? FRET_CUATRO : FRET_TIPLE;
    if (id==CUATRO) a.orch=(Orchestra){ORCH_COURSES,{0,0,40,29,14,48}};
    if (id==TIPLE) a.orch=(Orchestra){ORCH_COURSES,{0,54,0,14,5,67}};
    if (id==BANDOLA) a.orch=(Orchestra){ORCH_COURSES,{0,0,0,12,8,57}};
    if (id==REQUINTO || id==ANDINA) {
        a.fret=id==REQUINTO ? FRET_REQUINTO : FRET_ANDINA;
        a.orch=id==REQUINTO ? (Orchestra){ORCH_COURSES,{0,41,0,9,7,52}} :
                              (Orchestra){ORCH_COURSES,{0,36,0,16,4,72}};
    }
    if (id>=FURRUCO && id<=TAMBORA) a.orch.model=ORCH_FURRUCO+id-FURRUCO;
    if (id==MARACAS) a.orch=(Orchestra){ORCH_SHAKER,{60,48,55,20}};
    if (id>=SOLO_VIOLIN && id<SOPRANINO) {
        a.orch.model=ORCH_BOW;
        memcpy(a.orch.value,bows[id-SOLO_VIOLIN],BOW_FIELDS);
    }
    return a;
}

// These three presets configure the selected track independently of
// the instrument. A subsequent patch edit leaves its pattern intact.
void load_preset(Song *s, int t, Instrument *inst, int id) {
    static const Arpeggiator patterns[]={
        {ARPEG_UP_DOWN,ARPEG_HARMONY,ARPEG_8,2,75,0,1,1},
        {ARPEG_UP,ARPEG_HARMONY,ARPEG_16,3,50,0,0,1},
        {ARPEG_DOWN,ARPEG_HARMONY,ARPEG_8T,2,85,0,1,0}
    };
    *inst=preset_sound(id);
    if (id>=ARPEG_BELLS && id<=PLUCK_CASCADE) {
        s->arpeg[t]=patterns[id-ARPEG_BELLS];
        s->source[t].param[PATCH_ID]=inst-s->instrument;
    }
}

// Level, tone and filter are independent of preset selection.
int preset_id(const Instrument *inst) {
    if (inst->param[TYPE]==SAMPLE && inst->param[SLOT]>=SAMPLES) return pack_preset(inst->param[SLOT]);
    for (int i=0; i<PRESETS; i++) if (preset[i].core[TYPE]==inst->param[TYPE]) {
        Instrument a=preset_sound(i);
        a.snap=inst->snap;
        a.param[GAIN]=inst->param[GAIN];
        a.param[TRIM]=inst->param[TRIM];
        a.param[CUTOFF]=inst->param[CUTOFF];
        a.param[FILTER_TYPE]=inst->param[FILTER_TYPE];
        if (!memcmp(inst,&a,sizeof a)) return i;
    }
    return EMPTY;
}

int preset_category(const Instrument *inst) {
    if (*inst->folder) return CAT_MAPS;
    int id=preset_id(inst), t=inst->param[TYPE];
    if (id!=EMPTY) return preset[id].category;
    if (uses_sample(t) && inst->param[SLOT]>=2) return RECORDINGS;
    if (t==DRUM || t==SAMPLE || t==NOISE) return CAT_DRUMS;
    if (inst->orch.model==ORCH_HAMMER) return CAT_KEYS;
    if (t==PLUCK) return inst->piece.variant ? CAT_BAROQUE : CAT_PLUCK;
    if (t==MALLET || t==MEMBRANE) return CAT_MALLET;
    if (inst->orch.model==ORCH_LIP) return CAT_BRASS;
    if (inst->orch.model>=ORCH_JET) return CAT_WINDS;
    if (t==VOICE) return CAT_CHOIR;
    if (t==ENSEMBLE) return CAT_STRINGS;
    if (t==ANALOG) return CAT_BASS;
    if (t==CHIP || t==PIPE) return CAT_LEAD;
    if (t==GRANULAR) return CAT_FX;
    return CAT_KEYS;
}
