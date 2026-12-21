// SPDX-License-Identifier: GPL-3.0-or-later
// Slip Angle Wide (TUTORIAL 4): Slip Angle with a stereo mix. Notes, structure, sounds and master
// are the original's; only pans, pan modulation depth and delay sends differ.
// Run build/compose-tutorial4 > app/songs/tutorial4.tfly
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

static Song s;
static SceneState base;

static void hit(int p, int step, int lane, int patch, int pitch, int level, int fx, int value) {
    s.phrase[p][step][lane]=make_step(pitch,patch,level,fx,value,0);
}

static void drums(void) {
    for (int i=0; i<16; i++) {
        if (!(i%4)) hit(0,i,0,0,60,98,NONE,0);
        hit(0x10,i,0,8,60,(int[]){38,51,32,57}[i%4],NONE,0);
        if (i%4==2) hit(0x10,i,1,9,60,74,i==10 ? VOLUME : i==14 ? CUT : NONE,i==10 ? 250 : 4);
    }
    const int pos[]={0,5,7,13};
    StepRule rim[]={{0,0,FIRST_PASS,0,0},{0,0,LATER_PASS,0,0},{0,0,CHANCE,40,0},{0,0,EVERY,4,4}};
    for (int i=0; i<4; i++) {
        hit(0x10,pos[i],2,10,60,i ? 42 : 63,i==3 ? RETRIG : NONE,3);
        s.rule[0x10][pos[i]][2]=rim[i];
    }
    hit(0x10,15,3,11,60,78,NONE,0);
    s.rule[0x10][15][0].condition=NO_FILL;
    s.rule[0x10][15][3]=(StepRule){4,RAMP_UP,ON_FILL,0,0};
    for (int j=0; j<4; j++) {
        int p=0x11+j;
        for (int i=0; i<(j==3 ? 12 : 16); i++) {
            if (!(i%2)) hit(p,i,0,8,60,48,NONE,0);
            if ((i+4)%(8>>j)==0) hit(p,i,3,11,60,48+10*j+i,NONE,0);
            if (j==3 && i>=8) s.rule[p][i][3]=(StepRule){.hits=4,.ramp=RAMP_UP};
        }
    }
    s.rule[0x12][12][3].hits=2;
    s.rule[0x13][14][3]=(StepRule){.hits=3,.ramp=RAMP_DOWN};
    hit(0x14,0,0,8,60,53,TEMPO,128);
    hit(0x14,8,0,8,60,61,TEMPO,130);
    for (int p=0x15; p<=0x16; p++) {
        for (int i=0; i<16; i++) {
            if (i%4==2) hit(p,i,1,9,60,80,NONE,0);
            else if (p==0x16 || i%4) hit(p,i,0,8,60,i%3 ? 40 : 69,NONE,0);
            if (i==4 || i==12) hit(p,i,2,10,60,66,NONE,0);
        }
        s.rule[p][15][0]=(StepRule){.hits=2,.ramp=RAMP_DOWN};
    }
}

static void phrases(void) {
    drums();
    for (int j=0; j<4; j++) {
        const int time[]={2,3,6,9,10,14}, note[]={45,48,45,52,45,43};
        const int vel[]={92,61,86,62,96,74}, gate[]={4,4,7,4,7,40};
        for (int i=0; i<6; i++) {
            if (j==3 && i%2) continue;
            int up=(j==1 && i==2) || (j==2 && i==4);
            hit(0x20+j,time[i],0,16,note[i]+12*up,vel[i],i==5 ? PITCH : GATE,gate[i]);
        }
        hit(0x20+j,15,0,16,j==2 ? 52 : OFF,69,GATE,4);
    }
    for (int p=0x30; p<=0x33; p++) {
        if (p==0x32) { hit(p,0,0,24,57,80,GATE,77); continue; }
        hit(p,p==0x33 ? 5 : 3,0,24,57,79,p==0x31 ? ARP : GATE,p==0x31 ? 0x37 : 7);
        if (p==0x31) hit(p,5,0,24,OFF,0,NONE,0);
        hit(p,p==0x33 ? 11 : 10,0,24,64,74,GATE,10);
    }
    for (int i=0; i<3; i++) {
        int note=(int[]){69,72,76}[i];
        hit(0x40,0,i,32,note,74,GATE,6);
        hit(0x41,2+5*i,0,32,note,67,GATE,7);
    }
    hit(0x50,7,0,40,64,66,GATE,12);
    hit(0x50,13,1,40,69,56,GATE,9);
    hit(0x60,0,0,48,57,69,GATE,85);
    hit(0x70,4,0,56,60,70,GATE,54);
    hit(0x71,0,0,57,60,88,GATE,360);
}

// Each column owns one hex decade of chain and phrase IDs. The plain
// tracker answers are replaced by the tool on generator tracks.
static void sequence(void) {
    const int grid[][TRACKS]={
        {0,0,-1,-1,-1,-1,-1,-1}, {1,1,-1,-1,-1,0,-1,0},
        {0,0,0,0,-1,1,-1,-1},    {1,1,1,-1,0,0,-1,0},
        {0,0,0,-1,-1,1,-1,1},    {1,2,1,-1,-1,0,-1,2},
        {-1,-1,-1,1,1,1,0,1},    {0,3,2,2,2,1,0,-1},
        {0,3,2,0,1,1,-1,-1},     {0,4,0,3,1,1,-1,-1},
        {-1,-1,-1,4,-1,0,1,-1},  {-1,5,-1,-1,0,0,-1,-1},
        {0,6,3,2,1,1,0,-1},      {0,0,4,-1,-1,-1,-1,-1}
    };
    // One digit per bar, relative to the track's first phrase.
    const char *links[][7]={
        {"00000000","0000"},
        {"00000000","0000","1234","50505050","12345555","6666","65656565"},
        {"00000000","0000","01010102","10101012","33333333"},
        {"00000000","22222222","33333333","01000000","2222"},
        {"1111","11111111","00000000"},{"0000","00000000"},
        {"00000000","0000"},{"0000","00000000","1222"}
    };
    for (int r=0; r<14; r++) for (int t=0; t<TRACKS; t++) {
        int n=grid[r][t];
        if (n<0) continue;
        int c=s.order[r][t]=16*t+n;
        const char *p=links[t][n];
        for (int j=0; p[j]; j++) s.chain[c][j]=16*t+p[j]-'0';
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
    int *p=sound(0,"Clay kick");
    tone(p,LP,6500,6,0,0,100,300);
    p[TRIM]=2; p[SWEEP]=74; p[CLICK]=29; p[DRIVE]=62; p[BODY]=94; p[LENGTH]=58;
    p=sound(8,"Shut hat"); p[PAN]=-10;
    tone(p,HP,5800,12,0,0,100,60);
    p=sound(9,"Open hat"); p[PAN]=12;
    tone(p,HP,4600,16,0,0,100,160);
    sound(10,"Stick rim");
    sound(11,"Ash snare");
    s.pad_count[1]=4;
    for (int i=0; i<4; i++) s.pads[1][i]=8+i;
    p=sound(16,"Hot wire");
    tone(p,LADDER,660,79,2,126,46,34);
    p[TRIM]=7; p[SUB_LEVEL]=26; p[GLIDE]=34; p[SATURATION]=73; p[DROP]=0;
    p=sound(24,"Porch keys");
    tone(p,LP,2450,26,2,109,10,82);
    p[KEY_CLICK]=47; p[ROTARY]=18;
    sound(32,"Arc lead");
    sound(40,"Moon harp");
    sound(48,"Rosin");
    sound(56,"Snare");
    p=s.instrument[57].param;
    p[TYPE]=NOISE;
    tone(p,BP,1350,53,4200,240,85,75);
}

static void effects(void) {
    s.lfo[0][SHAPE]=LFO_TRIANGLE; s.lfo[0][SYNC_STEPS]=64; s.lfo[1][SYNC_STEPS]=12;
    int mod[][4]={{0,2,MOD_CUTOFF,24},{1,3,MOD_PAN,30},
        {force_base(5)+DISPLACEMENT,5,MOD_PAN,45},{force_base(5)+BOB_SPEED,5,MOD_ROOM_SEND,22},
        {motion_base(5)+COMPACTNESS,5,MOD_CUTOFF,-20},{duet_base(4)+NOVELTY,4,MOD_DELAY_SEND,25},
        {1,7,MOD_GRAIN_POS,9},{duet_base(5)+PREY,5,MOD_POSITION,33}};
    memcpy(s.mod,mod,sizeof mod);
    int bus[]={1,34,58,30,29,27,0};
    memcpy(s.bus,bus,sizeof bus);
    int *f=s.fx;
    f[PING_PONG]=1; f[REVERB]=HALL; f[HALL_SIZE]=57; f[PRE_DELAY]=18; f[HALL_DAMP]=58;
    f[DUCK_KEY]=1; f[DUCK_AMOUNT]=20; f[DUCK_ATTACK]=4; f[DUCK_RELEASE]=145; f[DUCK_MASK]=32;
    f[PUMP_ON]=1; f[PUMP_KEY]=1; f[PUMP_MASK]=68; f[PUMP_DEPTH]=46;
    f[EQ_LOW]=7; f[EQ_MID]=8; f[EQ_HIGH]=5; f[GLUE]=14; f[WARMTH]=100;
    f[COMP_ON]=1; f[COMP_AMOUNT]=9; f[COMP_ATTACK]=2; f[COMP_RELEASE]=130; f[COMP_MAKEUP]=2;
    f[LIMITER]=1;
}

static void pad(int t, int tick, unsigned mode, int x, int y) {
    PadLane *a=s.automation.lane+t;
    int i=mode&PAD_RIGHT ? 2 : 0;
    a->point[a->count++]=(PadMove){tick,pad_set(pad_set(mode,i,x),i+1,y)};
}

static void gestures(void) {
    const Move moves[]={
        {0,{0}},{144,{.sweep=9}},{160,{.sweep=18}},{176,{.sweep=30}},
        {184,{.sweep=42,.flags=THROW}},{188,{0}},{196,{.mute=8}},{204,{0}},
        {208,{.solo=5}},{212,{0}},{220,{.flags=CRUSH}},{224,{0}},
        {232,{.repeat=3}},{240,{0}},{252,{.flags=TAPE_STOP}},{256,{0}}
    };
    memcpy(s.automation.move,moves,sizeof moves);
    s.automation.count=sizeof moves/sizeof *moves;
    pad(2,384,PAD_LEFT,-8,0); pad(2,480,PAD_LEFT,12,4); pad(2,576,0,0,0);
    pad(4,576,PAD_RIGHT,18,12); pad(4,624,0,0,0);
    pad(5,1488,PAD_LEFT|PAD_STEER,46,0); pad(5,1500,0,0,0);
    for (int i=0; i<60; i++) pad(7,768+6*i,PAD_LEFT,-18+50*i/59,5*i/59);
    pad(7,1128,0,0,0);
}

static int *tool(int t, int type, const char *name) {
    int *p=s.source[t].param;
    p[SOURCE_TYPE]=type;
    if (name) sound(t*8,name);
    return p;
}

// Stereo placement, re-applied after each scene because tool() and sound() reset pans.
// Kick and bass stay centred so the low end and the Brick's mono speaker stay solid.
static void stereo(void) {
    static const int track_pan[TRACKS]={0,0,0,-55,35,-40,60,-45};
    for (int t=0; t<TRACKS; t++) for (int k=0; k<8; k++)
        s.instrument[8*t+k].param[PAN]=track_pan[t];
    static const int kit[4]={-60,60,-25,25};
    for (int k=0; k<4; k++) s.instrument[8+k].param[PAN]=kit[k];
    s.instrument[57].param[PAN]=45;
}

static void part(int i) {
    int *p;
    s.enabled=(int[]){255,0xa3,0x2f,0xb7,0xa7,0xf8,0x7f,0x3f,0x68,0x32,0x7f,7}[i];
    if ((i>=2 && i<=4) || i==6 || i==7 || i==10) {
        s.rhythm.swing=10;
        s.feel[0].swing=0;
        s.feel[1]=i==10 ? (Feel){0,12,2,6} : (Feel){0,18,4,9};
        s.feel[2].swing=6;
        s.feel[3]=(Feel){0,-1,3,5};
        if (i==2 || i==6 || i==10) s.rhythm.off=8;
    }
    if (i==5 || i==6) s.progression=(Progression){4,{{0,MIN,2},{8,MAJ,2},{5,MIN,2},{7,MIN,2}}};
    if (i==5 || i==6 || i==10) s.harmony[6]=(Harmony){FOLLOW_CHORD,0,i==5 ? ROLE_ROOT : ROLE_DRONE,3};
    if (i==6 || i==10) {
        tone(s.instrument[48].param,NOTCH,930,32,270,480,64,690);
        s.send[6][1]=15;
    }
    switch ('A'+i) {
    case 'B':
        s.volume[5]=63;
        p=tool(1,RINGS,NULL); p[PATCH_ID]=9; p[N_RINGS]=1;
        p[R_STEPS]=16; p[R_HITS]=4; p[ROTATION]=2; p[VELOCITY]=72; p[ACCENT]=12;
        tool(5,TUMBLER,NULL)[TIMING]=SIXTEENTH;
        p=tool(7,BOUNCING_BALL,"Palm drum");
        p[BALL_COUNT]=1; p[HEIGHT_SYNC]=1; p[DROP_HEIGHT]=4; p[RESTITUTION]=66; p[REDROP]=DROP_BAR;
        break;
    case 'C':
        p=tool(5,ORRERY,"Glass drop"); p[N_PLANETS]=2; p[RATIO_SET]=TWO_THREE;
        break;
    case 'D':
        s.harmony[2].role=ROLE_BASS;
        p=tool(1,LIFE,"Hat"); p[DRAWN]=1; p[NOTE_CAP]=1;
        s.source[1].cells[2]=s.source[1].cells[10]=14;
        p=tool(4,LOGISTIC,"Reed bass"); p[MAP_R]=3200; p[MAP_RATE]=1; p[MAP_RANGE]=1;
        p=tool(5,PENDULUMS,NULL); p[N_BOBS]=4; p[CYCLE]=0; p[WAVE_DAMP]=65;
        s.instrument[40]=default_instrument;
        p=tool(7,LOOP,NULL); p[L_LENGTH]=1; p[L_END]=760;
        break;
    case 'E':
        s.bpm=130;
        p=tool(5,SPRING_CHAIN,NULL); p[MASSES]=6; p[SPRING_TENSION]=22; p[SPRING_DAMP]=86;
        p[PLUCK_RATE]=1; p[PLUCK_POS]=25; p[PROBE_POS]=75;
        break;
    case 'F':
        s.volume[3]=51; s.volume[5]=56; s.volume[7]=62;
        tone(s.instrument[24].param,LP,2700,12,50,360,55,260);
        p=tool(4,BUTTERFLY,"Bamboo"); p[SPEED]=6; p[OCTAVES]=1; p[DENSITY]=24; p[BASS]=p[TWIN]=0;
        s.harmony[4].follow=FOLLOW_CHORD;
        p=tool(5,RAIN,"Air lead"); p[N_STONES]=3; p[DROP_RATE]=3; p[RAIN_GRID]=2; p[RIPPLE_SPEED]=90;
        tone(sound(48,"Round oh"),LP,2520,13,170,440,71,590);
        p=sound(56,"Frost dust"); p[SLOT]=1; p[ROOT_NOTE]=60;
        p[GRAIN_MS]=47; p[GRAIN_DENSITY]=38; p[GRAIN_POS]=20; p[SPRAY]=11; p[TRANSPOSE]=-7;
        tone(p,HP,410,12,55,380,62,340);
        s.send[3][1]=24; s.send[4][1]=28; s.send[6][1]=38; s.send[7][1]=31;
        break;
    case 'G':
        s.arpeg[4]=(Arpeggiator){ARPEG_UP_DOWN,ARPEG_KEYS,ARPEG_8,1,58,1,1,1};
        p=tool(5,SWARM,"Sun bell"); p[N_BOIDS]=8; p[BANDS]=4; p[ZONE_RATE]=1; p[FLOCK_GRID]=2;
        break;
    case 'H':
        s.instrument[16].param[CUTOFF]=860;
        s.instrument[11]=s.instrument[10];
        s.harmony[3]=(Harmony){.octave=2};
        p=tool(4,MARKOV,"Star jump");
        p[LEARN_MODE]=IMPROVISE; p[TEMPERATURE]=38; p[LEARN_WINDOW]=32; p[PLAY_DENSITY]=82;
        for (int j=0; j<32; j++) {
            const int line[]={12,15,19,15,12,15,19,22,12,15,19,15,12,15,17,15};
            learn_note(s.source+4,line[j%16],(int[]){3,1,2,2}[j%4],(int[]){96,64,80,64}[j%4]);
        }
        p=tool(5,MAGNET_PENDULUM,"Hill bell"); p[MAGNET_PULL]=65; p[MAGNET_DRAG]=53;
        s.harmony[5].follow=FOLLOW_CHORD;
        break;
    case 'I':
        s.volume[6]=32;
        s.tuning=tuning_builtin(JUST_MINOR,440);
        s.instrument[24].param[ROTARY]=0;
        p=tool(5,FIREFLIES,"Ice bell"); p[N_FLIES]=4; p[COUPLING]=18; p[FLASH_GRID]=2;
        s.harmony[5].follow=FOLLOW_CHORD;
        s.harmony[6]=(Harmony){0,0,ROLE_DRONE,4};
        s.instrument[48]=default_instrument;
        tone(s.instrument[48].param,LP,2600,5,120,300,76,420);
        break;
    case 'J':
        s.volume[5]=31; s.volume[1]=34;
        p=tool(1,AUTOMATON,NULL); p[CELL_WIDTH]=15; p[CELL_CAP]=1; p[CELL_RATE]=2;
        p=tool(4,DOUBLE_PENDULUM,"Air lead"); p[ARM_RATIO]=83; p[NOTE_RATE]=3;
        p=tool(5,SANDPILE,"Tabla"); p[GRID_SIZE]=6; p[GRAIN_CAP]=1; p[GRAIN_MAP]=GRAIN_COLUMNS;
        break;
    case 'K':
        s.instrument[16].param[CUTOFF]=980;
        p=sound(24,"Brass wing"); p[UNISON]=3; p[DETUNE]=21;
        tone(p,LP,2650,23,4,121,12,85);
        sound(32,"Chip arpeg");
        s.arpeg[4]=(Arpeggiator){ARPEG_DOWN,ARPEG_HARMONY,ARPEG_16,2,42,0,1,1};
        s.harmony[4].octave=4;
        p=tool(5,PREDATOR_PREY,"Ember"); p[CHASE_BARS]=4; p[BALANCE]=55; p[CHASE_NOISE]=8;
        s.feel[5].speed=HALF_RATE; s.harmony[5].follow=FOLLOW_BOTH;
        break;
    case 'L':
        memcpy(s.instrument,s.arrangement.scene[10].state.instrument,sizeof s.instrument);
        memcpy(s.source,s.arrangement.scene[10].state.source,sizeof s.source);
        memset(s.send,0,sizeof s.send);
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
    caption(0,1,"Welcome to Slip Angle! Count the kicks","On PLAY tap L for VIEW to see each hit");
    caption(0,5,"T2 hats tick between the kicks","Hold Menu + A for a snare fill");
    caption(1,1,"Rings spaces out the T2 hats","Try T2 on TOOL > Hits with A + Right");
    caption(2,1,"T3 acid bass opens and closes","SOUND > Tone > A > Resonance");
    caption(2,5,"Hear the bass dip on every kick","Try SONG > Pump > A twice to compare");
    caption(3,1,"T8 loops a short snare sample","Try a live loop in Menu > Looper");
    caption(4,1,"T6 plucks bounce from side to side","MODS > T6 Probe moves Pan");
    caption(4,9,"New row! The snare roll speeds up","SEQUENCE row 05 > T2 > CHAIN 12");
    caption(5,1,"The kick rests. T7 sings each root","SONG > Chords > A shows the changes");
    caption(5,5,"T8 scatters a sample into grains","SAMPLE > Record > Auto-Sample for keys");
    caption(6,1,"T5 keeps climbing after key release","TOOL > Arpeggiator > A > Latch");
    caption(6,5,"The T5 arpeggio picks up speed","Try the right stick on PLAY with T5");
    caption(7,1,"T5 answers with a learned tune","For MIDI In select T5 on PLAY");
    caption(7,13,"A beat repeats then slows to a stop","Try tape stop on FX with X + A");
    caption(8,1,"A pure fifth rings out in Just Minor","SONG > Scale > A then X for Tuning");
    caption(9,1,"T2 rattles as the last chord fades","ARRANGE > I > Exit shows Fade");
    caption(10,1,"The kick locks in with a faster arp","Sync MIDI: SONG > MIDI OUT > Clock Out");
    caption(10,5,"T2 hats race over the kick","Try Menu > Keys on T2 to play the pads");
    caption(11,1,"Drums alone. Room for your own part","Menu + Start REC. Menu > Transfer Wi-Fi");
    caption(11,5,"Make it yours: copy this song,","change T3 and T5 first");
}

int main(void) {
    song_init(&s);
    s.bpm=128; s.root=57; s.scale=MINOR; s.seed=4801;
    s.output[BIT_DEPTH]=1;
    s.progression=(Progression){1,{{0,MIN,1}}};
    s.harmony[3]=(Harmony){FOLLOW_CHORD,TRIAD,0,3};
    for (int t=0; t<TRACKS; t++) {
        s.source[t].param[PATCH_ID]=8*t;
        s.volume[t]=(int[]){94,65,70,68,42,42,47,47}[t];
        s.send[t][0]=(int[]){0,0,0,23,18,12,0,14}[t];
        s.send[t][1]=(int[]){0,0,0,12,17,22,18,12}[t];
    }
    phrases(); sequence(); patches(); stereo(); effects(); gestures();
    scene_capture(&base,&s);
    for (int i=0; i<12; i++) {
        scene_restore(&s,&base,true,0);
        part(i);
        stereo();
        int id=scene_add(&s,i==11 ? 4 : 0);
        SongScene *c=s.arrangement.scene+id;
        c->sounds=i!=11;
        c->row=(int[]){0,1,2,3,4,6,7,8,10,11,12,13}[i];
        c->bars=(int[]){8,4,8,4,12,8,8,16,4,4,8,8}[i];
    }
    s.arrangement.loop=0;
    SongScene *c=s.arrangement.scene;
    c[4].ramp=4; c[4].transition=SCENE_FILL; c[5].ramp=2;
    c[8].transpose=12; c[8].transition=SCENE_FADE;
    scene_restore(&s,&base,true,0);
    script();
    if (!song_save(&s,"build/slip4.tfly")) return 1;
    FILE *in=fopen("build/slip4.tfly","r");
    if (!in) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    puts("# Slip Angle Wide / T1 Tut Kick 00 / T2 Tut Shut 08 Open 09 Rim 0A Roll 0B");
    puts("# T3 Tut Acid 10 / T4 Tut Stab or Wide 18 / T5 Tut Answer 20");
    puts("# T6 Tut Orbit 28 / T7 Tut Bow or Air 30 / T8 Tut Snap or Mist 38 Rise 39");
    for (int ch; (ch=fgetc(in))!=EOF;) putchar(ch);
    return ferror(in) || ferror(stdout);
}
