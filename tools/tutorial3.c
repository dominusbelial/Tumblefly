// SPDX-License-Identifier: GPL-3.0-or-later
// Rime Meridian. Run build/compose-tutorial3 > app/songs/tutorial3.tfly
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

static Song s;
static SceneState base;

static void sequence(void) {
    // Chain suffix by track. J spans two rows.
    const char *grid[]={
        "..0.00..","001011..","11212200","2232331.","33433311","001011..",
        "......22",".4....33","..0400..","45554444","56612205","33723366","......57"
    };
    const char *links[][8]={
        {"0123401234", "55556669", "7777777777777777", "8888888988888889", "6666666677777777", "88888889"},
        {"0123401234", "555555DF", "7778777877787778", "7779777977797779", "ABCABC", "5556555677787778", "777877DE"},
        {"5555555", "0123401234", "66667778", "A9999999A9999999", "BBBCBBBCBBBCBBBC", "77777777A9999999", "BBBCBBBE", "DBBBCBBBDBBBCBBC"},
        {"0123401234", "99989998", "5678567856785678", "5958595859585958", "5555555", "9998999899989998"},
        {"0123456", "ABCDEABCDE", "BBBEBBBE", "789A789A789A789A", "BBBEBBBEBBBEBBBE"},
        {"0123456", "BCDEFBCDEF", "BBBEBBBE", "789A789A789A789A", "BBBEBBBEBBBEBBBE"},
        {"45674567", "0123012301230123", "89A89A89A", "89A89A", "4567456745674567", "BCDBCD", "0123E123E1230123"},
        {"EEEEABCD", "0123012301230123", "456456456", "456456", "EEEEEEEEABCDABCD", "ABCDABCD", "0123012301230123", "789789"},
    };
    for (int r=0; r<13; r++) for (int t=0; t<TRACKS; t++) {
        if (grid[r][t]=='.') continue;
        int id=grid[r][t]-'0', c=s.order[r][t]=16*t+id;
        const char *p=links[t][id];
        for (int j=0; p[j]; j++) {
            int k=p[j]>'9' ? p[j]-'A'+10 : p[j]-'0';
            int prefix=c==0x41 ? 0 : c==0x51 ? 3 : t;
            s.chain[c][j]=c==0x71 ? (int[]){0x4c,0x4d,0x5c,0x5d}[k] : 16*prefix+k;
        }
    }
}

// Write against the musical clock, even when bars straddle links.
static int *note(int first, int at, int lane, int patch, int pitch, int level, int gate) {
    Step *p=&s.phrase[first+at/16][at%16][lane];
    assert(p->field[NOTE]==EMPTY);
    *p=(Step){{pitch,patch,level,gate ? GATE : NONE,gate}};
    return p->field;
}

static void drums(int p, int i, int lane, int patch, int level) {
    note(p,i,lane,patch,60,level,0);
}

static void snare(int p, int i, int level, int hits) {
    drums(p,i,0,8,level);
    if (hits==2) s.rule[p][i][0]=(StepRule){.hits=2,.ramp=RAMP_UP};
    if (hits==3) {
        int *f=s.phrase[p][i][0].field;
        f[FX]=RETRIG; f[VALUE]=3;
    }
}

static void kit(void) {
    for (int i=0; i<16; i++) {
        for (int p=5; p<=9; p++) {
            if ((p==5 && i%4) || (p==6 && i%4>1) || (p==7 && i%2) || (p==9 && i>=12)) continue;
            int foot=p>=6 && p!=7 ? i%2 : p==7 ? i/2%2 : i/4%2;
            drums(p,i,foot,foot,foot ? 55 : 66);
        }
        if (i%8==4) for (int p=0x15; p<=0x16; p++) snare(p,i,62,1);
        if (i==14) snare(0x16,i,60,3);
        if (i%2) {
            snare(0x17,i,i%4==1 ? 62 : 51,1);
            if (i<14) snare(0x18,i,56,1);
            if (i<12) snare(0x19,i,57,1);
        }
        if (i>=14) snare(0x18,i,64,2);
        if (i>=12) drums(0x19,i,1+(i-12)%3,9+2*(i-12)-(i==15),63);
        snare(0x1d,i,46+i,1);
        if (i<15) snare(0x1f,i,50+i,i==14 ? 3 : 1);
        if (i<12) snare(0x1e,i,53+i,2);
        if (!(i%2)) {
            for (int p=0x25; p<=0x2a; p++) if (p!=0x28) {
                int open=p>=0x27 && i%8==6;
                drums(p,i,open,16+open,p==0x25 ? 39 : open ? 60 : i%4 ? 41 : 54);
            }
            for (int p=0x2b; p<=0x2d; p++) {
                int bell=i%8==0;
                drums(p,i,bell ? 0 : 1+i/2%2,bell ? 20 : 19,bell ? 72 : 53);
            }
        }
        if (i<15 && (i>=8 || !(i%2))) {
            int j=i<8 ? i/2 : i-4;
            note(0x28,i,3+j%2,58+j%2,60,22+42*j/10,(15-i)*6);
        }
        if (i<12) note(0x2e,i,3+i%2,58+i%2,60,22+42*i/11,(12-i)*6);
    }
    drums(0x2a,0,3,61,71);
    drums(0x2c,12,4,23,68);
    drums(0x2d,0,3,62,72);
    for (int i=0; i<48; i++) if (!(i%6) || i>=42)
        note(0x1a,i,i/6%2,25,i%12 ? 47 : 40,i>=42 ? 47+4*(i-42) : 73,0);
}

typedef struct { int pitch, steps; } Tone;
static const Tone frost[][4]={
    {{64,4},{71,4},{65,6}},{{64,4},{71,4},{65,2},{64,4}}
};
static const Tone undertow[][5]={
    {{71,6},{69,2},{67,4},{65,4},{64,4}},{{72,8},{71,4},{69,4},{64,4}},
    {{74,4},{72,4},{71,4},{65,8}},{{66,4},{69,4},{67,4},{66,4},{63,4}}
};
static const Tone crown[][5]={
    {{64,4},{67,2},{69,2},{71,4},{69,4}},{{72,6},{71,2},{67,4},{64,4}},
    {{62,4},{67,4},{71,4},{74,4}},{{72,2},{71,2},{69,4},{66,4},{63,4}}
};

static void exposed(void) {
    const int shell[][3]={{52,55,59},{53,57,60},{52,55,62},{53,57,64},{47,50,53},{47,57,63}};
    for (int side=0; side<2; side++) for (int verse=0; verse<2; verse++) {
        int p=verse ? (side ? 0x3b : 0x0a) : 0x40+16*side;
        int patch=32+8*side, size=verse ? 20 : 14;
        for (int b=0; b<(verse ? 4 : 8); b++) {
            const Tone *line=verse ? undertow[b] : frost[b%2];
            for (int i=0,k=0; i<size; i+=line[k++].steps)
                note(p,size*b+i,0,patch,line[k].pitch,88-4*side-3*(k%2),6*line[k].steps)[OFFSET]=side && i%4==2;
            for (int k=0; k<3; k++) {
                int i=verse ? 0 : 2*k;
                note(p,size*b+i,k+1,patch,shell[verse ? b+2 : b%2][k],46-4*k+side*3,6*(size-i))[OFFSET]=side && k==1;
            }
        }
    }
    for (int b=0; b<4; b++) for (int i=0; i<20; i++) {
        int at=20*b+i;
        if (i==0 || i==7 || i==12 || i==18) drums(0,at,i==7 || i==18,i==7 || i==18,i ? 56 : 66);
        if (i==4 || i==12 || i==9 || i==17) drums(0x10,at,0,8,i%2 ? 30 : 61);
        if (b==3 && i>=12 && i%4!=3) {
            int j=i-12-(i>=16);
            drums(0x10,at,1+j%5,9+j,52+j*2);
        }
        if (!(i%2)) {
            bool bell=i==0 || i==8 || i==12;
            drums(0x20,at,bell ? 0 : 1+i/2%2,bell ? 20 : 19,bell ? 69 : 48);
            note(0x30,at,0,24,(int[]){28,29,35,35}[b],i%4 ? 65 : 77,10);
        }
        if (i==5 || i==15) drums(0x20,at,2,19,32);
        if (b==3 && i==18) drums(0x20,at,3,4,63);
    }
}

static void riffs(void) {
    const int touch[][4]={{78,64,70,62},{73,66,68,60}};
    for (int i=0; i<16; i+=2) for (int k=0; k<5; k++)
        note(0x35+k,i,0,24,(int[]){28,36,31,35,33}[k],i%4 ? 66 : 78,10);
    for (int side=0; side<2; side++) for (int b=0; b<2; b++) {
        int p=0x4b+side*16+b*3, root=33+2*b, patch=34+8*side;
        for (int i=0; i<16-4*b; i++) if (i%4!=3) {
            note(p,i,0,patch,root,touch[side][i%4],3)[OFFSET]=side && i%4==1;
            if (!(i%4)) note(p,i,1,patch,root+7,61+side,3);
        }
    }
    for (int b=0; b<4; b++) {
        const Tone *line=crown[b];
        for (int i=0,k=0; i<16; i+=line[k++].steps) {
            int pitch=line[k].pitch, len=line[k].steps;
            for (int j=i; j<i+len; j++) for (int side=0; side<2; side++)
                note(0x47+b+16*side,j,0,33+8*side,pitch,touch[side][j%4],5)[OFFSET]=side && j%4==3;
            note((int[]){0x4c,0x4d,0x5c,0x5d}[b],i,0,56,pitch,76,6*len);
            note(0x70+b,i,0,56,pitch+12,79,6*len);
        }
        note(0x70+b,4,1,57,(int[]){52,48,43,47}[b],54,20);
    }
}

static void strings(void) {
    const int counter[][2]={{59,55},{55,52},{62,59},{57,54}};
    const int bed[][2]={{55,59},{60,64},{55,59},{51,57}};
    const int rise[][4]={{64,67,69,64},{65,69,71,65},{67,71,72,67},{66,69,66,63}};
    const int chord[][3]={{57,60,64},{59,62,65},{60,64,67},{59,63,69}};
    for (int b=0; b<4; b++) {
        for (int j=0; j<2; j++) {
            note(0x60+b,8*j,0,48,counter[b][j],82,48);
            for (int k=0; k<2; k++) {
                int pitch=bed[b][k];
                if (pitch==counter[b][j]) continue;
                if (j && pitch!=counter[b][0]) continue;
                note(0x60+b,8*j,k+1,48,pitch,45,!j && pitch!=counter[b][1] ? 96 : 48);
            }
        }
        for (int j=0; j<4; j++) {
            note(0x64+b,4*j,0,48,rise[b][j],88,24);
            note(0x7a+b,4*j,0,56,rise[b][j]+12,79,24);
        }
        for (int k=0; k<3; k++) note(0x64+b,0,k+1,48,chord[b][k],43,94);
    }
    for (int i=0; i<4; i++) note(0x6e,4*i,0,48,(int[]){52,59,53,52}[i],86,24);
    for (int k=0; k<2; k++) note(0x6e,0,k+1,48,bed[0][k],43,96);
}

static void vault(void) {
    const int organ[][3]={{40,55,59},{48,55,64},{43,59,62},{47,57,63},{41,57,64}};
    const Tone slow[][2]={{{64,8},{67,4}},{{69,4},{71,8}},{{69,8},{67,4}},{{66,6},{63,6}}};
    const Tone home[][4]={{{64,4},{71,4},{65,4}},{{64,4},{71,4},{65,2},{64,2}},
                          {{66,6},{63,6}},{{64,12}}};
    for (int end=0; end<2; end++) for (int b=0; b<4; b++) {
        int p=0x68+3*end, chord=end ? (int[]){0,4,3,0}[b] : b;
        for (int k=0; k<3; k++) note(p,12*b,k,49,organ[chord][k],55-5*k,end && b==3 ? 62 : 71);
        const Tone *line=end ? home[b] : slow[b];
        for (int i=0,k=0; i<12; i+=line[k++].steps) {
            int at=12*b+i, gate=6*line[k].steps;
            note(0x74+end*3,at,0,56,line[k].pitch,82,end && b==3 ? 60 : gate);
            if (end ? b<2 && k<2 : k==1) note(p,at,3,50,line[k].pitch+12,55,gate-2);
        }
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

static void guitar(int id, int preset_id) {
    Instrument *a=s.instrument+id;
    *a=preset_sound(preset_id);
    a->param[PAN]=id<40 ? -100 : 100;
    if (id>=40) a->param[PICK]+=3;
}

static void patches(void) {
    // KIT DEMO pad order. T8 keeps its eight pads while 38/39 sing.
    const int drums[]={METAL_KICK,METAL_KICK,DRY_SNARE,OCTOBAN,SPLASH1,SPLASH2,SPLASH3,SHORT_STACK,
        METAL_SNARE,TOM8,TOM10,TOM12,TOM14,TOM16,TOM18,DRY_SNARE,
        0,0,X_HAT,DARK_BOW,DARK_BELL,PING_BOW,PING_BELL,DARK_CHINA};
    for (int t=0; t<8; t++) {
        s.source[t].param[PATCH_ID]=8*t;
        s.source[t].param[LOCK]=0;
        if (t>2 && t!=7) continue;
        s.pad_count[t]=8;
        for (int j=0; j<8; j++) {
            int id=s.pads[t][j]=t==7 ? (j==7 ? 7 : j==6 ? 23 : 58+j) : 8*t+j;
            if (t==7 && j<6) s.instrument[id]=preset_sound(CRASH1+j);
            if (t<3 && drums[id]) s.instrument[id]=preset_sound(drums[id]);
        }
    }
    sound(16,"Shut hat"); sound(17,"Open hat");
    s.instrument[16].piece.choke=s.instrument[17].piece.choke=1;
    for (int k=0; k<6; k++) {
        s.instrument[9+k].param[PAN]=-20+k*8;
        s.instrument[58+k].param[PAN]=k%2 ? 15 : -15;
    }
    s.instrument[19].param[PAN]=s.instrument[20].param[PAN]=15;
    s.instrument[16].param[PAN]=s.instrument[17].param[PAN]=-15;
    int *p=sound(24,"Palm bass");
    p[PICK]=25; p[BRIGHTNESS]=58;
    p=sound(25,"Palm drum");
    p[TENSION]=50; p[SKIN_DAMP]=10; p[STRIKE]=95; p[RELEASE]=680; p[TRIM]=0;
    for (int i=32; i<=40; i+=8) {
        guitar(i,GLASS_CLEAN); guitar(i+1,COLD_TREMOLO); guitar(i+2,LOW_A_CHUG);
    }
    sound(48,"Violas")[PAN]=-10;
    p=sound(49,"Chapel"); p[ROTARY]=0; p[PAN]=-10;
    p=sound(50,"Jet flute"); p[GAIN]=32; p[PAN]=-10;
    sound(56,"Open ah")[PAN]=12;
    sound(57,"Fanfare")[PAN]=12;
    memcpy(s.volume,(int[]){82,72,58,74,70,67,54,50},sizeof s.volume);
    s.feel[1].velocity=4;
    s.send[1][1]=8; s.send[2][1]=6; s.send[6][1]=22; s.send[7][1]=26;
}

static void master(void) {
    s.bus[FEEDBACK]=s.bus[DELAY_MIX]=0;
    s.bus[ROOM_DECAY]=46; s.bus[ROOM_MIX]=28;
    int *f=s.fx;
    f[REVERB]=HALL; f[HALL_SIZE]=55; f[PRE_DELAY]=20; f[HALL_DAMP]=64;
    f[EQ_MID]=2; f[EQ_HIGH]=-1; f[WARMTH]=55;
    f[COMP_ON]=1; f[COMP_AMOUNT]=9; f[COMP_ATTACK]=6; f[COMP_RELEASE]=65; f[LIMITER]=1;
    const Move moves[]={{0,{0}},{256,{.sweep=-38}},{280,{.sweep=-30}},{304,{.sweep=-22}},
                        {328,{.sweep=-14}},{352,{.sweep=-7}},{376,{0}}};
    memcpy(s.automation.move,moves,sizeof moves);
    s.automation.count=sizeof moves/sizeof *moves;
}

static void section(int i) {
    int letter='A'+i, row=i+(i>=10);
    s.bpm=(int[]){112,150,180,220,220,132,90,144,168,208,228,90}[i];
    s.rhythm.meter=(int[]){SEVEN_EIGHT,FIVE_FOUR,0,0,0,FIVE_FOUR,SIX_EIGHT,SIX_EIGHT,SEVEN_EIGHT,0,0,SIX_EIGHT}[i];
    s.enabled=i ? 0 : 255;
    for (int t=0; t<TRACKS; t++) if (s.order[row][t]!=EMPTY) s.enabled|=1<<t;
    s.progression=(Progression){4,{{0,MIN,1},{8,MAJ,1},{3,MAJ,1},{7,DOM7,1}}};
    if (letter=='E') s.progression=(Progression){4,{{0,MIN,1},{5,MIN7,1},{0,MIN7,1},{7,DOM7,1}}};
    if (strchr("AI",letter)) {
        s.progression=(Progression){2,{{0,MIN,1},{1,MAJ7,1}}};
        s.rhythm.back=12;
    }
    if (strchr("BF",letter)) {
        s.progression=(Progression){4,{{0,MIN7,1},{1,MAJ7,1},{7,DIMINISHED,1},{7,DOM7,1}}};
        s.feel[2]=(Feel){0,14,2,4}; s.rhythm.group=letter=='F'; s.rhythm.back=20;
        s.harmony[3].follow=FOLLOW_CHORD;
        if (letter=='F') s.instrument[40].param[BRIGHTNESS]=48;
    }
    if (strchr("CJ",letter)) {
        s.progression=(Progression){4,{{5,MIN,1},{7,DIMINISHED,1},{8,MAJ,1},{7,DOM7,1}}};
        s.instrument[48].param[ATTACK]=23;
    }
    if (strchr("GHL",letter)) {
        s.source[6].param[PATCH_ID]=49;
        s.volume[6]=70; s.volume[7]=68; s.send[6][1]=35; s.send[7][1]=40;
        if (letter=='L') s.progression=(Progression){4,{{0,MIN,1},{1,MAJ7,1},{7,DOM7,1},{0,MIN,1}}};
        if (letter=='H') {
            s.source[1].param[PATCH_ID]=25; s.send[1][1]=20;
            s.instrument[50].param[GAIN]=0;
            sound(56,"Rosin")[PAN]=12;
        }
    } else for (int t=4; t<=5; t++) {
        int id=8*t, amp=strchr("DEK",letter) ? 0 : letter=='I' ? 1 : strchr("CJ",letter) ? 2 : 3;
        if (amp==1) {
            guitar(id,TIGHT_RHYTHM);
            s.instrument[id].piece.amount=32;
        }
        s.source[t].param[PATCH_ID]=id+(amp==0 ? 1 : amp==2 ? 2 : 0);
        s.amp[t]=amp_preset[amp];
    }
    s.volume[0]=49; s.volume[1]=92; s.volume[2]=80; s.volume[3]=45;
    if (strchr("GHL",letter)) {
        if (letter=='H') {
            s.volume[6]=s.volume[7]=100;
            s.instrument[56].param[TRIM]+=6; s.instrument[25].param[TRIM]+=4;
        }
        if (letter=='L') { s.volume[6]=95; s.volume[7]=100; }
    } else {
        int lift=(int[]){2,4,6,9,9,4,0,0,3,8,9}[i];
        for (int t=4; t<=5; t++) s.amp[t].value[AMP_OUTPUT]-=lift;
        if (strchr("BF",letter)) { s.volume[4]=96; s.volume[5]=93; }
        if (strchr("CDEJK",letter)) {
            s.volume[1]=98; s.volume[2]=95;
            s.volume[6]=s.volume[7]=100;
            if (letter=='E') s.instrument[56].param[TRIM]+=2;
            if (letter=='J') s.instrument[48].param[TRIM]+=1;
            if (letter=='K') s.instrument[57].param[TRIM]+=2;
        }
    }
    int id=scene_add(&s,0);
    SongScene *c=&s.arrangement.scene[id];
    c->sounds=1; c->row=row;
    c->bars=(int[]){8,8,8,16,16,8,12,8,8,24,16,8}[i];
    c->ramp=strchr("CHJ",letter) ? 4 : 0;
}

static void caption(int i, int bar, const char *hear, const char *where) {
    Caption *c=s.arrangement.scene[i].caption;
    while (c->bar) c++;
    assert(strlen(hear)<=CAPTION_WIDTH && strlen(where)<=CAPTION_WIDTH);
    c->bar=bar;
    strcpy(c->line[0],hear); strcpy(c->line[1],where);
}

static void script(void) {
    caption(0,1,"Count seven under the guitar leap","SONG > Rhythm > A > Meter");
    caption(0,5,"The last three pulses hang together","SONG > Rhythm > A > Groups");
    caption(1,1,"Five beats now. The ride swings","SONG > Rhythm > A > T3 Swing");
    caption(1,5,"F falls to E over Em7","SONG > Chords > A then watch NOW");
    caption(2,1,"Low A stops short as the strings rise","T5 on SOUND > All Settings > Palm Mute");
    caption(3,1,"Kick and snare take turns in a blast","SEQUENCE row 03 > T1 and T2");
    caption(3,9,"The climbing guitar riff repeats","PHRASE 47 > Select + Y for Vary");
    caption(4,1,"The same riff cuts through the choir","T5 on FX > AMP > Voicing");
    caption(4,9,"A bright bell rings above the ride","PHRASE 2B > 00 > Select + X > Model");
    caption(5,1,"Five again. The first group shrinks","SONG > Rhythm > A > Groups");
    caption(5,5,"The bass follows the changing chords","T4 on TOOL > Follow > Chord");
    caption(6,1,"Six pulses now. The drums fall away","SONG > Rhythm > A > Meter");
    caption(6,5,"Choir stretches the guitar tune","SEQUENCE row 06 > T8 > CHAIN 72");
    caption(6,9,"Organ notes leave a long tail","FX > Space > Reverb");
    caption(7,1,"Low drums speed up under the strings","ARRANGE > H > BPM Ramp");
    caption(8,1,"The opening leap returns with grit","T6 on FX > AMP > Drive");
    caption(9,1,"Two snare hits share one step","PHRASE 16 > 0E > FX RTR > VALUE 03");
    caption(9,9,"The second hit of each roll is louder","PHRASE 18 > 0E > Select + A > Ratchet");
    caption(9,17,"The band goes dark then brightens","On FX find FX PASS for recorded moves");
    caption(10,1,"The whole guitar tune soars again","SEQUENCE row 0B > T5 > CHAIN 43");
    caption(10,9,"Brass answers under the high choir","SEQUENCE row 0B > T8 > CHAIN 76");
    caption(11,1,"The opening leap now fits in six","SEQUENCE row 0C > T8 > CHAIN 77");
    caption(11,5,"The choir comes home to E","PHRASE 79 on T8 holds the last E");
}

int main(void) {
    song_init(&s);
    s.seed=5203; s.root=52; s.scale=MINOR;
    s.output[BIT_DEPTH]=s.output[STEMS]=1;
    sequence(); kit(); exposed(); riffs(); strings(); vault();
    patches(); master();
    scene_capture(&base,&s);
    for (int i=0; i<12; i++) {
        scene_restore(&s,&base,true,0);
        section(i);
    }
    s.arrangement.loop=0;
    scene_restore(&s,&base,true,0);
    script();
    if (!song_save(&s,"build/rime.tfly")) return 1;
    FILE *in=fopen("build/rime.tfly","r");
    if (!in) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    puts("# Rime Meridian / T1 Twin kick 00-01 / T2 Alloy 14 08 toms 09-0E kettle 19");
    puts("# T3 hats 10-11 Dark bow/bell 13-14 china 17 splash 04 crashes 3A-3F / T4 Palm bass 18");
    puts("# T5/T6 Glass Clean or Tight Rhythm 20/28 Cold Tremolo 21/29 Low A Chug 22/2A");
    puts("# T7 Violas 30 Chapel 31 Jet flute 32 / T8 Open ah or Rosin 38 Fanfare 39");
    for (int ch; (ch=fgetc(in))!=EOF;) putchar(ch);
    return ferror(in) || ferror(stdout);
}
