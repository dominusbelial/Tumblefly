// SPDX-License-Identifier: GPL-3.0-or-later
// Low Water. Run build/compose-tutorial2 > app/songs/tutorial2.tfly
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

static Song s;
static SceneState base;

static void note(int phrase, int step, int lane, int pitch, int velocity, int gate) {
    int patch=8*(phrase/16)+(phrase/16==1 ? lane : phrase==0x72);
    s.phrase[phrase][step][lane]=make_step(pitch,patch,velocity,gate ? GATE : NONE,gate,0);
}

static void drums(void) {
    for (int i=0; i<4; i++) {
        int kick=(int[]){100,93,97,92}[i], open=(int[]){65,58,72,56}[i];
        note(0,4*i,0,58,kick,0);
        if (i<3) note(1,4*i,0,58,kick,0);
        for (int p=0x10; p<=0x16; p++) {
            if (p<0x16 || i!=3) note(p,4*i+2,1,60,open,0);
            if (p<=0x12) note(p,4*i+1,0,60,(int[]){44,57,37,54}[i],0);
            if (p==0x11 || p==0x12) note(p,4*i+3,p==0x12 && i>=2,60,(int[]){32,48,38,50}[i],0);
        }
        for (int p=0x19; p<=0x1a; p++) note(p,4*i+1,0,60,39+4*(i%2),0);
    }
    for (int i=0; i<16; i++) {
        for (int p=0x17; p<=0x18; p++) {
            bool open=p==0x17 ? i%4==2 : i%8==6;
            bool accent=p==0x17 ? i==3 || i==9 : i==5 || i==11;
            note(p,i,open,60,open ? 66 : accent ? 69 : 39,0);
        }
    }
    note(0x17,7,2,60,53,0);
    const int roll[][8]={{6,14},{2,6,10,14},{0,2,4,6,8,10,12,14},{0,3,6,9,10,11}};
    for (int j=0; j<4; j++) {
        int n=(int[]){2,4,8,6}[j];
        for (int i=0; i<n; i++) {
            int p=0x13+j, at=roll[j][i];
            note(p,at,3,60,(int[]){47,57,63,72}[j]-3*(n-i-1),0);
            if ((j==2 && (at==10 || at==14)) || (j==3 && at>=10))
                s.rule[p][at][3]=(StepRule){.hits=j,.ramp=RAMP_UP};
        }
    }
    for (int i=0; i<2; i++) {
        int at=11+3*i;
        note(0x1a,at,2,60,48+i*8,0);
        note(0x1a,at,3,60,64+i*8,0);
        s.rule[0x1a][at][2].condition=NO_FILL;
        s.rule[0x1a][at][3]=(StepRule){2+i,i ? RAMP_DOWN : RAMP_UP,ON_FILL,0,0};
    }
}

static void phrases(void) {
    drums();
    // Two bass shapes, short and held inversions and a single pad per chord.
    const int root[]={43,48,50,46,45,41}, pad[]={62,64,65,62,60,60};
    const int chord[][4]={{55,58,62,65},{55,58,60,64},{53,57,60,62},
                          {53,57,58,62},{52,55,57,60},{52,53,57,60}};
    for (int j=0; j<6; j++) {
        for (int alt=0; alt<2; alt++) {
            int p=0x20+j+6*alt;
            note(p,2,0,root[j],66,alt ? 5 : 10);
            note(p,alt ? 3 : 5,0,root[j]+7,65,6);
            note(p,7,0,root[j],77,10);
            note(p,10,0,root[j],96,11);
            note(p,alt ? 14 : 13,0,root[j]+(alt ? 12 : 7),alt ? 53 : 67,7);
        }
        for (int k=0; k<4; k++) {
            note(0x30+j,1,k,chord[j][k],(int[]){76,63,59,65}[k],12);
            note(0x30+j,11,k,chord[j][k],(int[]){55,45,43,48}[k],7);
            note(0x38+j,0,k,chord[j][k],(int[]){60,52,49,54}[k],74);
        }
        note(0x60+j,0,0,pad[j],71,90);
    }
    note(0x2c,2,0,43,87,8); note(0x2c,9,0,43,77,8);
    note(0x40,3,0,74,68,8); note(0x40,10,0,77,53,10);
    note(0x41,6,0,76,68,8); note(0x41,13,0,74,53,10);
    note(0x42,5,0,69,68,32);
    note(0x50,3,0,67,52,6); note(0x51,11,0,74,52,6);
    note(0x70,5,0,60,83,0); note(0x70,13,0,60,47,0);
    note(0x71,5,0,60,70,0); note(0x71,11,0,60,56,0);
    note(0x72,0,0,60,78,354); // 73 intentionally empty for the next three links
}

static void sequence(void) {
    // Each track owns one hex decade. Grid digits select chains, link digits phrases.
    const char *grid[]={
        "00......","010..0..","0110.0..","010..000",
        "122..1..","233..1.1","...1.01.","144201..",
        "155311..","06642.20","...5.02.",".7..01..",
        ".8..11.1","15760.3.","14871.4.","009....."
    };
    const char *links[][10]={
        {"00000000","0000","0001"},
        {"00000000","11121112","1112","3456","7272","8787","17821782","9999","99AA"},
        {"06060606","06172817","0606","060C","6017","8271","394A5B06","934A","B560","CCCCCCCC"},
        {"00112211","8899AA99","0011","2211","33445500","BBCCDD88","3344","5500"},
        {"0101","1021","01021021"},{"01010101","0101"},
        {"00000000","00112211","33445500","3344","5500"},{"01010101","2333"}
    };
    for (int r=0; r<16; r++) for (int t=0; t<TRACKS; t++) {
        if (grid[r][t]=='.') continue;
        int id=grid[r][t]-'0', c=s.order[r][t]=16*t+id;
        const char *p=links[t][id];
        for (int j=0; p[j]; j++) s.chain[c][j]=16*t+(p[j]>'9' ? p[j]-'A'+10 : p[j]-'0');
    }
}

static int *sound(int id, const char *name) {
    for (int i=0; i<PRESETS; i++) if (!strcmp(name,preset[i].name)) {
        s.instrument[id]=preset_sound(i);
        return s.instrument[id].param;
    }
    assert(0);
    return NULL;
}

static void tone(int *p, int type, int hz, int res, int a, int d, int sustain, int release) {
    p[FILTER_TYPE]=type; p[CUTOFF]=hz; p[RESONANCE]=res;
    p[ATTACK]=a; p[DECAY]=d; p[SUSTAIN]=sustain; p[RELEASE]=release;
}

static void patches(void) {
    int *p=sound(0,"808 kick");
    p[TRIM]=4; p[CUTOFF]=5100; p[SWEEP]=64; p[CLICK]=26; p[DRIVE]=100; p[BODY]=96; p[LENGTH]=62;
    p=sound(8,"808 hat"); p[PAN]=-9; p[ATTACK]=3; p[LENGTH]=80;
    p=sound(9,"Open hat"); p[PAN]=13; p[ATTACK]=2; p[LENGTH]=48;
    p[FILTER_TYPE]=HP; p[CUTOFF]=4900; p[RESONANCE]=10;
    sound(10,"Stick rim")[PAN]=6;
    p=sound(11,"Ash snare"); p[FILTER_TYPE]=HP; p[CUTOFF]=190; p[RESONANCE]=10; p[LENGTH]=39; p[TRIM]=-6;
    s.pad_count[1]=4;
    for (int k=0; k<4; k++) s.pads[1][k]=8+k;
    p=sound(16,"Dub step"); tone(p,LP,920,19,19,260,95,60);
    p[TRIM]=5; p[SUB_LEVEL]=28; p[GLIDE]=21; p[SATURATION]=77; p[DROP]=0;
    p=sound(24,"Chapel"); tone(p,LP,2400,14,27,280,72,105);
    p[KEY_CLICK]=8; p[ROTARY]=12;
    p=sound(32,"Fir guitar"); p[DAMPING]=44; p[BRIGHTNESS]=48; p[PAN]=10; p[RELEASE]=160;
    p=sound(40,"Warm bars"); p[PAN]=-12; p[RING]=38; p[RELEASE]=180;
    p=sound(48,"Violas"); tone(p,LP,3100,14,150,400,75,310); p[SECTION_SPREAD]=20;
    sound(56,"Snare")[TRIM]=6;
    tone(sound(57,"Old radio"),BP,1800,36,4700,600,85,95);
}

static void effects(void) {
    s.lfo[0][SHAPE]=LFO_TRIANGLE; s.lfo[0][SYNC_STEPS]=64;
    s.lfo[1][SHAPE]=LFO_SINE; s.lfo[1][SYNC_STEPS]=32;
    int routes[][4]={{0,2,MOD_CUTOFF,12},{1,3,MOD_PAN,10},{force_base(5)+BOB_SPEED,5,MOD_ROOM_SEND,14}};
    memcpy(s.mod,routes,sizeof routes);
    int bus[]={2,45,49,39,43,32,0};
    memcpy(s.bus,bus,sizeof bus);
    int *f=s.fx;
    f[PING_PONG]=1; f[REVERB]=ROOM;
    f[DUCK_KEY]=8; f[DUCK_AMOUNT]=40; f[DUCK_ATTACK]=3; f[DUCK_RELEASE]=240; f[DUCK_MASK]=64;
    f[PUMP_ON]=1; f[PUMP_KEY]=1; f[PUMP_MASK]=4; f[PUMP_DEPTH]=42;
    f[EQ_MID]=1; f[WARMTH]=16;
    f[COMP_ON]=1; f[COMP_AMOUNT]=7; f[COMP_ATTACK]=12; f[COMP_RELEASE]=150;
    f[LIMITER]=1;
}

static void mix(int t, int volume, int delay, int room) {
    s.volume[t]=volume; s.send[t][0]=delay; s.send[t][1]=room;
}

static void part(int i) {
    int letter='A'+i;
    s.enabled=(int[]){255,0x27,0x2f,0xe7,0xa7,0x68,0x3f,0xdf,0x68,0xb2,0x5f,7}[i];
    if (i && i<11) {
        s.rhythm.swing=12;
        s.feel[0].swing=0;
        s.feel[1]=letter=='J' ? (Feel){0} : (Feel){0,24,3,7};
        s.feel[2].swing=8;
        s.feel[3]=(Feel){0,-1,2,4};
        s.send[1][1]=6;
        s.progression=(Progression){1,{{0,MIN7,2}}};
    }
    if (strchr("CFG",letter))
        s.progression=(Progression){4,{{0,MIN7,2},{5,DOM7,2},{7,MIN7,2},{5,DOM7,2}}};
    if (strchr("HIK",letter)) {
        s.progression=(Progression){4,{{3,MAJ7,2},{2,MIN7,2},{10,MAJ7,2},{0,MIN7,2}}};
        int *p=sound(24,"Rose keys");
        p[POSITION]=34; tone(p,LP,3400,14,27,340,65,140);
        mix(3,65,33,30);
    }
    if (s.progression.count==4) for (int t=3; t<=5; t++)
        if (track_enabled(&s,t)) s.harmony[t].follow=FOLLOW_CHORD;
    if (letter=='E' || letter=='J') {
        s.source[7].param[PATCH_ID]=57;
        mix(7,47,10,18);
    }
    if (letter=='G' || letter=='K') s.volume[2]=80;
    int *p=s.source[5].param;
    switch (letter) {
    case 'B':
        p[SOURCE_TYPE]=BOUNCING_BALL; p[BALL_COUNT]=1; p[RESTITUTION]=60; p[REDROP]=DROP_BAR;
        sound(40,"Palm drum")[SKIN_DAMP]=52;
        mix(5,42,10,14);
        break;
    case 'C':
        p[SOURCE_TYPE]=RINGS; p[N_RINGS]=1; p[R_STEPS]=16; p[ROTATION]=3;
        p[DEGREE]=4; p[VELOCITY]=74; p[ACCENT]=10;
        break;
    case 'D':
        p[SOURCE_TYPE]=PENDULUMS; p[N_BOBS]=4; p[CYCLE]=0; p[WAVE_DAMP]=72;
        sound(40,"Marimba")[RELEASE]=125;
        mix(5,44,10,14);
        break;
    case 'E':
        s.bpm=122;
        p[SOURCE_TYPE]=ORRERY; p[N_PLANETS]=2; p[RATIO_SET]=TWO_THREE; p[NOTE_SPREAD]=3;
        sound(40,"Fir guitar")[RELEASE]=130;
        mix(5,39,16,17);
        break;
    case 'F':
        p[SOURCE_TYPE]=RAIN; p[N_STONES]=3; p[DROP_RATE]=20; p[RAIN_GRID]=2;
        sound(40,"Air lead")[RELEASE]=145;
        tone(s.instrument[24].param,LP,2400,14,70,360,62,190);
        p=sound(48,"Open ah"); p[AIR]=8; p[CHOIR_SIZE]=22;
        mix(3,78,25,35); mix(5,50,15,30); s.volume[6]=60;
        break;
    case 'G':
        p[SOURCE_TYPE]=MAGNET_PENDULUM; p[MAGNET_PULL]=58; p[MAGNET_DRAG]=61;
        sound(40,"Soft keys")[RELEASE]=160;
        mix(5,64,16,17);
        break;
    case 'H':
        p=s.source[4].param;
        p[SOURCE_TYPE]=LOGISTIC; p[MAP_R]=3500; p[MAP_RATE]=0; p[MAP_RANGE]=1;
        p=sound(32,"Jet flute"); p[BREATH]=16; p[CUTOFF]=3100; p[RESONANCE]=9; p[RELEASE]=130;
        mix(4,43,15,18);
        break;
    case 'I':
        p[SOURCE_TYPE]=FIREFLIES; p[N_FLIES]=4; p[COUPLING]=20; p[FLASH_GRID]=2;
        sound(40,"Marimba")[RELEASE]=125;
        tone(s.instrument[24].param,LP,3400,14,80,340,58,160);
        mix(3,58,0,48); mix(5,43,0,24); s.volume[6]=51;
        break;
    case 'J':
        p[SOURCE_TYPE]=AUTOMATON; p[CELL_WIDTH]=15; p[CELL_CAP]=1;
        p[CELL_RULE]=90; p[CELL_SEED]=CELL_SINGLE;
        s.volume[1]=75; s.volume[4]=90; s.volume[5]=90; s.volume[7]=95; s.instrument[40].param[TRIM]=4;
        break;
    case 'L':
        memcpy(s.instrument,s.arrangement.scene[10].state.instrument,sizeof s.instrument);
        memset(s.send,0,sizeof s.send); s.volume[0]=92;
        break;
    }
}

static void caption(int scene, int bar, const char *hear, const char *where) {
    Caption *c=s.arrangement.scene[scene].caption+(bar!=1);
    assert(strlen(hear)<=CAPTION_WIDTH && strlen(where)<=CAPTION_WIDTH);
    c->bar=bar;
    strcpy(c->line[0],hear);
    strcpy(c->line[1],where);
}

static void script(void) {
    caption(0,1,"Welcome to Low Water! Count the kicks","T1 on PLAY, then SOUND > VOLUME");
    caption(0,5,"Both hats share one track, T2","SOUND > VOLUME sets both together");
    caption(1,1,"T3 bass rolls between the kicks","SOUND > ALL SETTINGS > GAIN % per sound");
    caption(1,5,"T3 bass has a little extra weight","SOUND > TRIM adds dB after GAIN %");
    caption(2,1,"T4 chords send out a long echo","FX > MIX > To Delay sets the T4 send");
    caption(2,5,"Chords and wood taps share an echo","FX > MIX > Delay Out sets both echoes");
    caption(3,1,"T3 bass dips on each kick note","FX > PUMP > Mode is set to Note");
    caption(3,5,"T7 strings dip with the snare sound","FX > DYNAMICS > Duck Trigger is T8");
    caption(4,1,"The beat speeds up under the plucks","ARRANGE > E > BPM Ramp");
    caption(4,5,"New row! T2 starts a snare roll","SEQUENCE row 05 > T2 > CHAIN 13");
    caption(5,1,"The kick and bass fall away","On VIEW find EQ and watch the left bars");
    caption(5,5,"Soft chords hang in the break","On VIEW use Right to find SCOPE");
    caption(6,1,"The kick cuts through the chords","Compare the beat in VIEW > SCOPE");
    caption(6,5,"The bass rolls under the kick","VIEW > EQ shows more bass than the break");
    caption(7,1,"The chords take a different path","SONG > Chords > A then watch NOW");
    caption(7,5,"The hats swing against a steady kick","SONG > Rhythm > A > T2 Swing");
    caption(8,1,"The chords float an octave higher","ARRANGE > I > Lift");
    caption(8,5,"The chords leave a short Room tail","FX > SPACE > Reverb. Slip Angle has Hall");
    caption(9,1,"Hats slip in as the chord fades","ARRANGE > I > Exit shows Fade");
    caption(9,5,"T2 leaves space for your snare fill","Hold Menu + A now until the kick returns");
    caption(10,1,"The full mix keeps its sharp attacks","FX > COMP > Reduction barely moves");
    caption(10,5,"The kick lands with room to spare","FX > COMP > Makeup at 0 leaves headroom");
    caption(11,1,"The bass drops out under the drums","On PLAY tap A on T3 to hear it");
    caption(11,5,"The last hats tick between kicks","Try SONG > Vary for new versions");
}

int main(void) {
    song_init(&s);
    s.root=55; s.scale=DORIAN; s.seed=5007;
    s.output[BIT_DEPTH]=s.output[STEMS]=1;
    for (int t=0; t<TRACKS; t++) s.source[t].param[PATCH_ID]=8*t;
    mix(0,94,0,0); mix(1,82,0,0); mix(2,81,0,0); mix(3,79,42,24);
    mix(4,71,21,15); mix(5,65,29,18); mix(6,70,0,24); mix(7,52,8,12);
    phrases(); sequence(); patches(); effects();
    scene_capture(&base,&s);
    for (int i=0; i<12; i++) {
        scene_restore(&s,&base,true,0);
        part(i);
        int id=scene_add(&s,i==11 ? 4 : 0);
        SongScene *c=s.arrangement.scene+id;
        c->sounds=i!=11;
        c->row=(int[]){0,1,2,3,4,6,7,9,10,11,13,15}[i];
        c->bars=8;
    }
    s.arrangement.loop=0;
    SongScene *c=s.arrangement.scene;
    c[4].ramp=4; c[4].transition=SCENE_FILL; c[5].ramp=2;
    c[8].transpose=12; c[8].transition=SCENE_FADE;
    scene_restore(&s,&base,true,0);
    script();
    if (!song_save(&s,"build/low-water.tfly")) return 1;
    FILE *in=fopen("build/low-water.tfly","r");
    if (!in) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    puts("# Low Water / T1 Keel 00 / T2 Tick 08 Air 09 Edge 0A Brush 0B");
    puts("# T3 Roll 10 / T4 Jetty or Glass 18 / T5 Line or Reed 20");
    puts("# T6 Wood, Skin, Pin, Thread, Rain or Bell 28 / T7 Bow or Choir 30 / T8 Snap 38 Spray 39");
    for (int ch; (ch=fgetc(in))!=EOF;) putchar(ch);
    return ferror(in) || ferror(stdout);
}
