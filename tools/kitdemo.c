// SPDX-License-Identifier: GPL-3.0-or-later
// KIT DEMO. A-L use repeating pairs of bars. M and N play straight through.
#include "../src/engine/presets.h"
#include <assert.h>
#include <string.h>

enum { FEET, HANDS, SHELLS, HATS, RIDES, CRASHES, ACCENTS, COLD, TIGHT, LOW, GLASS, BAND, ROCK, SOLOS };
static const char *const cue[]={
    "Twin kick / alternating feet","Alloy 14 rimshot / Dry 13","Octoban / six toms high to low",
    "Open and shut / independent X-hat","Dark and Ping rides / bow and bell",
    "Six crashes / small to large","China / three splashes / short stack",
    "Cold Tremolo / closed 4x12","Tight Rhythm / drop D","Low A Chug / seven string",
    "Glass Clean / open back","Full kit / wide guitars / voices",
    "Rock / Crunch and Classic Lead"
};

static int find_sound(const char *name) {
    for (int i=0; i<PRESETS; i++) if (!strcmp(name,preset[i].name)) return i;
    assert(0);
    return 0;
}

static void kit(Song *s) {
    const int pads[][8]={
        {METAL_KICK,METAL_KICK,DRY_SNARE,OCTOBAN,SPLASH1,SPLASH2,SPLASH3,SHORT_STACK},
        {METAL_SNARE,TOM8,TOM10,TOM12,TOM14,TOM16,TOM18,DRY_SNARE},
        {find_sound("Shut hat"),find_sound("Open hat"),X_HAT,DARK_BOW,DARK_BELL,PING_BOW,PING_BELL,DARK_CHINA},
        {find_sound("Palm bass")},{COLD_TREMOLO},{COLD_TREMOLO},
        {find_sound("Violas"),find_sound("Open ah")},
        {CRASH1,CRASH2,CRASH3,CRASH4,CRASH5,CRASH6,DARK_CHINA,SHORT_STACK}
    };
    for (int t=0; t<TRACKS; t++) {
        s->source[t].param[PATCH_ID]=8*t;
        s->pad_count[t]=(int[]){8,8,8,0,0,0,0,8}[t];
        for (int j=0; j<8 && pads[t][j]; j++) {
            int id=8*t+j;
            s->instrument[id]=preset_sound(pads[t][j]);
            if (s->pad_count[t]) s->pads[t][j]=id;
        }
    }
    s->instrument[16].piece.choke=s->instrument[17].piece.choke=1;
    s->instrument[9].param[PAN]=-22;
    s->instrument[14].param[PAN]=22;
    for (int t=4; t<=5; t++) {
        s->amp[t]=amp_preset[0];
        s->instrument[8*t].param[PAN]=t==4 ? -100 : 100;
    }
    s->instrument[40].param[PICK]+=3;
}

// Each pair gets a track in N, so a held note never changes cabinets.
static const int solo[]={CRUNCH,CLASSIC_LEAD,CLEAN_CHIME,POWER_CHORD,BASS_GRIT};
static int solo_track(int turn) { return turn==4 ? 3 : 4+turn; }

static void hit(Song *s, int row, int t, int i, int lane, int pad, int note, int level, int gate) {
    int chain=row*8+t;
    s->order[row][t]=chain;
    int first;
    if (row==ROCK) {
        first=80+4*t;
        for (int j=0; j<4; j++) s->chain[chain][j]=first+j;
    } else if (row==SOLOS) {
        int turn=t==3 ? 4 : t-4;
        first=112+2*turn;
        for (int j=0; j<10; j++) s->chain[chain][j]=j/2==turn ? first+j%2 : 122;
    } else {
        first=row==BAND ? 64+2*t : 4*row+2*((row==SHELLS && t==1) || (row==ACCENTS && t==2));
        int bars=row==BAND ? 8 : 4;
        for (int j=0; j<bars; j++) s->chain[chain][j]=first+j%2;
    }
    Step *step=&s->phrase[first+i/16][i%16][lane];
    assert(step->field[NOTE]==EMPTY);
    *step=(Step){{note,t*8+pad,level,gate ? GATE : NONE,gate}};
}

// Four bars on the M52a pad map, then a separate row with one amp per
// player. Power Chord uses T8 after the crashes have finished.
static void rock_sounds(Song *s, int row) {
    s->bpm=120;
    const int tom[]={ROCK_TOM8,ROCK_TOM10,ROCK_TOM12,ROCK_TOM14,ROCK_TOM16,ROCK_TOM18};
    s->instrument[0]=s->instrument[1]=preset_sound(NATURAL_KICK);
    s->instrument[8]=preset_sound(ROCK_SNARE);
    for (int i=0; i<6; i++) s->instrument[9+i]=preset_sound(tom[i]);
    s->instrument[16]=preset_sound(ROCK_PEDAL);
    s->instrument[17]=preset_sound(ROCK_OPEN);
    s->instrument[19]=preset_sound(BRIGHT_RIDE);
    s->instrument[56]=preset_sound(BRIGHT_CRASH1);
    s->instrument[57]=preset_sound(BRIGHT_CRASH2);
    for (int i=0; i<5; i++) {
        int t=solo_track(i);
        if (row==ROCK && t>=6) continue;
        s->pad_count[t]=0;
        memset(s->pads[t],0,sizeof s->pads[t]);
        s->instrument[8*t]=preset_sound(solo[i]);
        s->amp[t]=amp_preset[matching_amp(solo[i])];
    }
    if (row==ROCK) {
        memcpy(s->volume,(int[]){78,77,71,69,70,78,80,75},sizeof s->volume);
        s->instrument[32].param[PAN]=-22;
        s->instrument[40].param[PAN]=22;
    }
}

static void rock(Song *s) {
    // Phrases 80–111 hold four bars per band track. 112–121 hold
    // two per solo, with a shared rest at 122 between turns.
    for (int bar=0; bar<4; bar++) {
        int at=16*bar, root=(int[]){40,43,45,40}[bar];
        for (int i=0; i<16; i++) {
            int j=at+i;
            if (i==0 || i==6 || i==8 || (i==11 && bar==1))
                hit(s,ROCK,0,j,0,0,60,i%8 ? 69 : 89,0);
            if (bar==3 && i>=10) {
                hit(s,ROCK,1,j,i-10,i-9,60,65+4*(i-10),0);
                continue;
            }
            if (i%8==4 || (i==9 && bar==1))
                hit(s,ROCK,1,j,0,0,60,i==9 ? 33 : 91,0);
            if (!(i%2)) {
                int pad=bar>=2 ? 3 : i==14 ? 1 : 0;
                hit(s,ROCK,2,j,pad==3 ? 2+i/2%2 : pad,pad,60,i%4 ? 54 : 78,0);
            }
            if (i==0 || i==3 || i==6 || i==8 || i==12 || i==14)
                hit(s,ROCK,3,j,0,0,root-12+(i==12 ? 7 : 0),i%8 ? 76 : 89,i%8 ? 10 : 16);
            if (i==0 || i==6 || i==10 || i==14)
                for (int k=0; k<3; k++)
                    hit(s,ROCK,4,j,k,0,root+(int[]){0,7,12}[k],(i ? 70 : 85)-6*k,i ? 9 : 25);
        }
        if (!(bar%2)) hit(s,ROCK,7,at,bar/2,bar/2,60,88,0);
    }
    const int lead[][3]={{6,64,10},{8,67,18},{12,69,16},{16,71,32},{23,69,5},{24,67,29},
                         {32,69,16},{36,72,10},{38,74,9},{40,76,32},{47,67,5},{48,64,45}};
    for (unsigned j=0; j<sizeof lead/sizeof *lead; j++)
        hit(s,ROCK,5,lead[j][0],0,0,lead[j][1],88,lead[j][2]);

    for (int i=0; i<32; i++) {
        int root=i%16<8 ? 40 : i<16 ? 43 : 45;
        if (i%8==0 || i%8==6) for (int k=0; k<3; k++)
            hit(s,SOLOS,4,i,k,0,root+(int[]){12,19,24}[k],(i<16 ? 54 : 94)-6*k,i%8 ? 8 : 29);
        if (!(i%2)) {
            int k=i/2%4;
            hit(s,SOLOS,6,i,k,0,root+(int[]){12,19,24,31}[k],81-5*k,42);
            hit(s,SOLOS,3,i,0,0,root-12+(int[]){0,0,7,10}[k],k ? 80 : 95,k ? 8 : 11);
        }
        if (i%8==0 || i%8==3 || i%8==6) for (int k=0; k<2; k++)
            hit(s,SOLOS,7,i,k,0,root+7*k,91-7*k,i%8 ? 8 : 16);
    }
    hit(s,SOLOS,5,0,0,0,64,86,10);
    hit(s,SOLOS,5,2,0,0,67,84,9);
    hit(s,SOLOS,5,4,0,0,69,93,0);
    int bend=s->chain[s->order[SOLOS][5]][2];
    s->phrase[bend][5][0]=(Step){{EMPTY,0,0,PITCH,40}}; // Five ticks to B4.
    hit(s,SOLOS,5,12,0,0,67,86,10);
    hit(s,SOLOS,5,14,0,0,64,82,9);
    hit(s,SOLOS,5,16,0,0,76,92,82);
}

static void compose(Song *s) {
    song_init(s);
    s->seed=5203;
    s->bpm=220;
    kit(s);
    for (int i=0; i<32; i++) {
        hit(s,FEET,0,i,i%2,i%2,60,i%2 ? 75 : 86,0);
        if (i%2) hit(s,HANDS,1,i,i/16,i<16 ? 0 : 7,60,i%4==1 ? 86 : 58,0);
        if (i%16<14 && !(i%2)) {
            int j=i%16/2;
            hit(s,SHELLS,j!=0,i,j%6,j ? j : 3,60,82,0);
        }
        if (!(i%2)) {
            int h=i%8==0 ? 1 : i%8==2 && i>=16 ? 2 : 0;
            hit(s,HATS,2,i,h,h,60,70,0);
            int bell=i%8==0;
            hit(s,RIDES,2,i,bell ? 0 : 1+i/2%2,3+2*(i/16)+bell,60,85,0);
        }
        if (!(i%5) && i<30) hit(s,CRASHES,7,i,i/5,i/5,60,88,0);
        if (!(i%6) && i<30) hit(s,ACCENTS,i ? 0 : 2,i,i/6,i ? 3+i/6 : 7,60,91,0);
        for (int row=COLD; row<=GLASS; row++) {
            int key=row==LOW ? 33 : row==TIGHT ? 38 : row==COLD ? 52 : 47;
            if (row==GLASS ? i%8!=0 : row!=COLD && i%4==3) continue;
            key+=(int[]){0,3,1,0}[i/8];
            int gate=row==GLASS ? 45 : row==COLD ? 5 : 3;
            hit(s,row,4,i,0,0,key,83,gate);
            if (i>=16 || row==GLASS) hit(s,row,4,i,1,0,key+7,72,gate);
            if (row==GLASS) hit(s,row,4,i,2,0,key+13,63,gate);
        }
        hit(s,BAND,0,i,i%2,i%2,60,i%2 ? 61 : 71,0);
        if (i<26 && i%2) hit(s,BAND,1,i,0,0,60,i%4==1 ? 73 : 56,0);
        if (i>=26) hit(s,BAND,1,i,i-26,i-25,60,74,0);
        if (!(i%2)) hit(s,BAND,2,i,i%8 ? 1 : 0,i%8 ? 3 : 4,60,65,0);
        if (!(i%6)) hit(s,BAND,7,i,i/6,i/6,60,85,0);
        int root=(int[]){33,36,34,33}[i/8];
        if (!(i%2)) hit(s,BAND,3,i,0,0,root,85,10);
        for (int t=4; t<=5; t++)
            hit(s,BAND,t,i,0,0,root+12+(i%8>=4 ? 7 : 0),86-5*(t-4)-7*(i%2),5);
        if (!(i%8)) for (int j=0; j<2; j++) hit(s,BAND,6,i,j,j,root+24+7*j,67,47);
    }
    rock(s);
    static SceneState base;
    scene_capture(&base,s);
    for (int i=0; i<=SOLOS; i++) {
        scene_restore(s,&base,true,0);
        s->enabled=0;
        for (int t=0; t<TRACKS; t++) if (s->order[i][t]!=EMPTY) s->enabled|=1<<t;
        s->bpm=i==SHELLS || i==CRASHES || i==ACCENTS || i==GLASS ? 150 : 220;
        if (i>=COLD && i<=GLASS) {
            s->instrument[32]=preset_sound(COLD_TREMOLO+i-COLD);
            s->amp[4]=amp_preset[i-COLD];
        }
        if (i==BAND) memcpy(s->volume,(int[]){78,70,64,73,80,80,57,65},sizeof s->volume);
        if (i>=ROCK) rock_sounds(s,i);
        SongScene *c=s->arrangement.scene+scene_add(s,0);
        c->row=i; c->bars=i==BAND ? 8 : i==SOLOS ? 10 : 4; c->sounds=1;
        if (i==SOLOS) {
            c->caption[0]=(Caption){1,{"Crunch","Classic Lead"}};
            c->caption[1]=(Caption){5,{"Clean Chime","Power Chord"}};
            c->caption[2]=(Caption){9,{"Bass Grit"}};
        } else {
            c->caption[0].bar=1;
            strcpy(c->caption[0].line[0],cue[i]);
        }
    }
    s->arrangement.loop=0;
    scene_restore(s,&base,true,0);
}

#ifndef KIT_LIBRARY
int main(void) {
    static Song s;
    compose(&s);
    if (!song_save(&s,"build/kit-body.tfly")) return 1;
    FILE *in=fopen("build/kit-body.tfly","r");
    if (!in) return 1;
    puts("# SPDX-License-Identifier: GPL-3.0-or-later");
    puts("# KIT DEMO / A-G drums / H-K amplifiers / L full band at 220 / M-N Rock at 120");
    for (int ch; (ch=fgetc(in))!=EOF;) putchar(ch);
    return ferror(in) || ferror(stdout);
}
#endif
