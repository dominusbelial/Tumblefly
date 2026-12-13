// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <string.h>

// Names follow the actual patch, even after a trip through Advanced or a save.
// The cutoff is independently adjustable with Tone.
enum { REED, SUB, RUBBER, LEAD, FLUTE, PAD, HAZE, BELL, GLASS, PLUCK, KEYS, MARIMBA,
       KICK, SNARE, HAT, PRESETS };
static const struct { const char *name; Instrument sound; } preset[PRESETS]={
    {"Reed bass", {{SAW,46,0,9,150,32,235,940,36,50,2,25,0}}},
    {"Deep bass", {{SINE,88,0,4,210,70,120,1250,8,50,2,25,0}}},
    {"Rubber bass",{{FM,65,0,4,120,38,150,740,19,50,1,12,0}}},
    {"Arc lead",  {{PULSE,42,0,6,160,50,155,2600,25,39,2,25,0}}},
    {"Air lead",  {{TRIANGLE,72,0,18,210,70,190,4300,8,50,2,25,0}}},
    {"Dusk pad",  {{PULSE,34,-14,42,320,43,310,820,28,32,2,25,0}}},
    {"Haze pad",  {{SAW,38,8,96,360,42,680,1300,14,50,2,25,0}}},
    {"Sun bell",  {{FM,58,0,3,200,33,815,6300,16,50,3,15,0}}},
    {"Ice bell",  {{FM,45,7,2,315,16,660,8200,9,50,5,21,0}}},
    {"Oak pluck", {{TRIANGLE,80,0,2,180,9,170,3300,28,50,2,25,0}}},
    {"Soft keys", {{FM,54,0,9,350,28,290,3600,12,50,2,7,0}}},
    {"Marimba",   {{SINE,79,-5,3,200,8,140,7600,8,50,2,25,0}}},
    {"Kick",      {{SAMPLE,100,0,0,0,100,0,9500,0,50,2,25,0}}},
    {"Snare",     {{SAMPLE,94,0,0,0,100,0,14000,12,50,2,25,1}}},
    {"Hat",       {{NOISE,30,24,1,38,0,30,15500,10,50,2,25,0}}}
};

static int preset_id(const Instrument *inst) {
    for (int i=0; i<PRESETS; i++) {
        Instrument a=preset[i].sound;
        a.param[CUTOFF]=inst->param[CUTOFF];
        if (!memcmp(inst,&a,sizeof a)) return i;
    }
    return EMPTY;
}

const char *preset_name(const Instrument *inst) {
    static const char *const custom[]={"Sine","Pulse","Saw","Triangle","Noise","FM","Sample"};
    int id=preset_id(inst);
    if (inst->param[TYPE]==SAMPLE && inst->param[SLOT]>=2) {
        static char name[16];
        SDL_snprintf(name,sizeof name,"Rec %d",inst->param[SLOT]-1);
        return name;
    }
    return id==EMPTY ? custom[inst->param[TYPE]] : preset[id].name;
}

static bool trigger(const Step *step) {
    return (unsigned)step->field[NOTE]<OFF;
}

// For multi-instrument tracks prefer the assigned generator patch when used,
// otherwise the first sounding instrument. Leave the rest of the kit alone.
static int main_sound(const Song *s, int t) {
    int id=s->source[t].param[PATCH_ID], first=EMPTY;
    if (s->source[t].param[SOURCE_TYPE]) return id;
    bool seen[CHAINS]={0};
    for (int i=0; i<ROWS; i++) {
        int c=s->order[i][t];
        if (c==EMPTY || seen[c]) continue;
        seen[c]=true;
        for (int j=0; j<STEPS; j++) {
            int p=s->chain[c][j];
            if (p==EMPTY) continue;
            for (int n=0; n<STEPS; n++) for (int k=0; k<VOICES; k++) {
                const Step *a=&s->phrase[p][n][k];
                if (!trigger(a)) continue;
                if (a->field[INSTRUMENT]==id) return id;
                if (first==EMPTY) first=a->field[INSTRUMENT];
            }
        }
    }
    return first;
}

int simple_patch(const Song *s, int t) {
    int id=main_sound(s,t);
    return id==EMPTY ? s->source[t].param[PATCH_ID] : id;
}

// Reserve copies of shared patterns and chains before changing any links.
// Repeated uses on this track still point to the same copy.
static bool isolate(Song *s, int t, int id, int copy, const unsigned *chains, const unsigned *owners) {
    unsigned mine=1u<<t;
    int phrase[PHRASES], chain[CHAINS], free_p[PHRASES], free_c[CHAINS], np=0, nc=0;
    bool uses[PHRASES]={0};
    for (int p=0; p<PHRASES; p++) {
        bool busy=owners[p]!=0;
        phrase[p]=p;
        for (int i=0; i<STEPS; i++) for (int k=0; k<VOICES; k++) {
            Step *a=&s->phrase[p][i][k];
            if (trigger(a) && a->field[INSTRUMENT]==id) uses[p]=true;
            if (memcmp(a,&empty_step,sizeof *a)) busy=true;
        }
        if (!busy) free_p[np++]=p;
    }
    for (int c=0; c<CHAINS; c++) {
        bool busy=chains[c]!=0;
        chain[c]=c;
        for (int i=0; i<STEPS; i++) if (s->chain[c][i]!=EMPTY) busy=true;
        if (!busy) free_c[nc++]=c;
    }
    for (int c=0; c<CHAINS; c++) if (chains[c]&mine) {
        for (int i=0; i<STEPS; i++) {
            int p=s->chain[c][i];
            if (p==EMPTY || !uses[p] || owners[p]==mine) continue;
            if (phrase[p]==p) {
                if (!np) return false;
                phrase[p]=free_p[--np];
            }
            if (chains[c]!=mine && chain[c]==c) {
                if (!nc) return false;
                chain[c]=free_c[--nc];
            }
        }
    }
    for (int p=0; p<PHRASES; p++) if (uses[p] && (owners[p]&mine)) {
        if (p!=phrase[p]) memcpy(s->phrase[phrase[p]],s->phrase[p],sizeof s->phrase[p]);
        for (int i=0; i<STEPS; i++) for (int k=0; k<VOICES; k++) {
            Step *a=&s->phrase[phrase[p]][i][k];
            if (trigger(a) && a->field[INSTRUMENT]==id) a->field[INSTRUMENT]=copy;
        }
    }
    for (int c=0; c<CHAINS; c++) if (chains[c]&mine)
        for (int i=0; i<STEPS; i++) {
            int p=s->chain[c][i];
            if (p!=EMPTY) s->chain[chain[c]][i]=phrase[p];
        }
    for (int i=0; i<ROWS; i++) {
        int *c=&s->order[i][t];
        if (*c!=EMPTY) *c=chain[*c];
    }
    return true;
}

// Do not overwrite unlinked custom sounds or edits on another track.
Instrument *simple_editable(UI *u, int t, bool fresh) {
    Song *s=&u->song;
    int id=simple_patch(s,t);
    bool used[INSTRUMENTS]={0}, shared=false;
    unsigned chains[CHAINS]={0}, owners[PHRASES]={0};
    for (int a=0; a<TRACKS; a++) {
        int patch=s->source[a].param[PATCH_ID];
        used[patch]=true;
        for (int i=0; i<s->pad_count[a]; i++) {
            used[s->pads[a][i]]=true;
            if (a!=t && s->pads[a][i]==id) shared=true;
        }
        if (patch==id && a!=t) shared=true;
        for (int i=0; i<ROWS; i++) {
            int c=s->order[i][a];
            if (c!=EMPTY) chains[c]|=1u<<a;
        }
    }
    for (int c=0; c<CHAINS; c++) for (int i=0; i<STEPS; i++) {
        int p=s->chain[c][i];
        if (p!=EMPTY) owners[p]|=chains[c] ? chains[c] : 1u<<TRACKS;
    }
    for (int p=0; p<PHRASES; p++) for (int i=0; i<STEPS; i++) for (int k=0; k<VOICES; k++) {
        Step *a=&s->phrase[p][i][k];
        if (!trigger(a)) continue;
        used[a->field[INSTRUMENT]]=true;
        if (a->field[INSTRUMENT]==id && owners[p]!=(1u<<t)) shared=true;
    }
    if (!fresh && !shared) return &s->instrument[id];
    int copy=0;
    while (copy<INSTRUMENTS && (used[copy] ||
           memcmp(&s->instrument[copy],&default_instrument,sizeof(Instrument)))) copy++;
    if (copy==INSTRUMENTS) { ui_message(u,"No free instrument"); return NULL; }
    if (!s->source[t].param[SOURCE_TYPE] && !isolate(s,t,id,copy,chains,owners)) {
        ui_message(u,"No room to copy shared notes");
        return NULL;
    }
    s->instrument[copy]=s->instrument[id];
    for (int i=0; i<s->pad_count[t]; i++) if (s->pads[t][i]==id) s->pads[t][i]=copy;
    if (s->source[t].param[PATCH_ID]==id) s->source[t].param[PATCH_ID]=copy;
    return &s->instrument[copy];
}

void simple_new(Song *s) {
    int root=s->root, scale=s->scale, bpm=s->bpm;
    song_init(s);
    s->enabled=15;
    s->root=root; s->scale=scale; s->bpm=bpm;
    s->seed=1+SDL_GetPerformanceCounter()%20000;
    const int voices[]={RUBBER,BELL,KICK,PAD,SNARE,HAT};
    for (int i=0; i<6; i++) s->instrument[i]=preset[voices[i]].sound;
    for (int t=0; t<4; t++) {
        int *p=s->source[t].param;
        p[PATCH_ID]=t; p[LOCK]=t!=2;
        s->send[t][0]=t==1 ? 32 : t==3 ? 14 : 0;
        s->send[t][1]=t==2 ? 8 : t==0 ? 12 : 36;
        // Backing notes on all four tracks keep source changes playable.
        s->order[0][t]=t;
        for (int bar=0; bar<4; bar++) s->chain[t][bar]=4*t+bar;
    }
    // Keep empty keyboards independent of the six starter instruments.
    for (int t=4; t<TRACKS; t++) s->source[t].param[PATCH_ID]=6+t-4;
    int *bass=s->source[0].param, *bells=s->source[1].param;
    bass[SOURCE_TYPE]=BUTTERFLY; bass[SPEED]=12; bass[OCTAVES]=1;
    bass[DIVISION]=1; bass[DENSITY]=52;
    bells[SOURCE_TYPE]=TUMBLER; bells[N_BALLS]=4; bells[TIMING]=SIXTEENTH;
    bells[N_SIDES]=7; bells[GRAVITY]=1150;
    s->volume[1]=60; s->volume[2]=95;
    for (int bar=0; bar<4; bar++) {
        const int progression[]={0,3,5,4};
        int degree=progression[bar];
        int low=scale_note(s,degree);
        if (low>=12) low-=12;
        for (int n=0; n<16; n+=4) {
            s->phrase[bar][n][0]=(Step){{low,0,88,GATE,19}};
            s->phrase[4+bar][n+2][0]=(Step){{scale_note(s,degree+n/2),1,68,GATE,9}};
            s->phrase[8+bar][n][0]=(Step){{60,n%8 ? 4 : 2,95,NONE,0}};
            s->phrase[8+bar][n+2][1]=(Step){{60,5,68,NONE,0}};
        }
        s->phrase[8+bar][bar%2 ? 14 : 6][0]=(Step){{60,2,78,NONE,0}};
        for (int k=0; k<3; k++) {
            const int triad[]={0,4,7};
            int interval=scale==CHROMATIC ? triad[k] : 2*k;
            s->phrase[12+bar][0][k]=(Step){{scale_note(s,degree+interval),3,74,GATE,79}};
        }
    }
}

// Keep real track numbers everywhere except the compact PLAY grid.
int simple_tiles(const Song *s, int tiles[TRACKS]) {
    int n=0;
    for (int t=0; t<TRACKS; t++) if (track_enabled(s,t)) tiles[n++]=t;
    if (n<TRACKS) tiles[n++]=EMPTY;
    return n;
}

void simple_add(UI *u) {
    Song *s=&u->song;
    int t=0;
    while (t<TRACKS && track_enabled(s,t)) t++;
    if (t==TRACKS) return;
    // A virgin slot can point at another track's patch 00 in legacy songs.
    // Keep linked notes, mapped pads, custom sounds and generator settings.
    const Source *src=&s->source[t];
    int id=src->param[PATCH_ID];
    bool shared=false;
    for (int i=0; i<TRACKS; i++)
        if (i!=t && s->source[i].param[PATCH_ID]==id) shared=true;
    if (!src->param[SOURCE_TYPE] && !s->pad_count[t] && !track_has_notes(s,t) &&
        ((shared && !memcmp(src,&default_source,sizeof *src)) ||
         !memcmp(&s->instrument[id],&default_instrument,sizeof default_instrument))) {
        Instrument *a=simple_editable(u,t,false);
        if (a) *a=preset[KEYS].sound;
    }
    s->enabled|=1<<t;
    u->track=t;
    u->add_tile=false;
    u->sound_row=u->cursor[SOURCE]=0;
    ui_message(u,"X SOURCE  Y SOUND");
}

void simple_randomise(UI *u) {
    Song *s=&u->song;
    if (!s->enabled) { ui_message(u,"Add a track first"); return; }
    s->seed=1+(s->seed+SDL_GetPerformanceCounter()%19999)%20000;
    ui_message(u,"New sounds and rhythm");
    for (int t=0; t<TRACKS; t++) {
        if (!track_enabled(s,t)) continue;
        int type=s->source[t].param[SOURCE_TYPE];
        // Leave unplayed Tracker tiles and their assigned sounds untouched.
        int patch=main_sound(s,t);
        if (patch==EMPTY) continue;
        int wave=s->instrument[patch].param[TYPE];
        if (!type && (wave==SAMPLE || wave==NOISE)) {
            // Vary the room send slightly without replacing a kit or recording.
            int *room=&s->send[t][1], step=1+s->seed/(t+1)%5;
            bool increase=*room<step || (*room+step<=100 && (s->seed&(1<<t)));
            *room+=increase ? step : -step;
            continue;
        }
        Instrument *a=simple_editable(u,t,false);
        if (!a) continue;
        int lo=type==BUTTERFLY ? REED : type==TUMBLER ? BELL : LEAD;
        int n=type ? 5 : 4;
        int id=lo+(s->seed/(t+1))%n;
        if (preset_id(a)==id) id=lo+(id-lo+1)%n;
        *a=preset[id].sound;
    }
}

int sound_field(int type, int row) {
    const int fields[][3]={{0},{N_BALLS,SPIN,GRAVITY},{CHAOS,SPEED,DENSITY}};
    return fields[type][row-EXTRA];
}

static int clamp(int value, int lo, int hi) {
    return value<lo ? lo : value>hi ? hi : value;
}

bool simple_change(UI *u, int d) {
    Song *s=&u->song;
    int t=u->track, y=u->sound_row, *p=s->source[t].param;
    if (u->page==SIMPLE_SONG) {
        switch (u->song_row) {
        case TEMPO_ROW: s->bpm=clamp(s->bpm+d,40,300); break;
        case KEY_ROW: s->root=clamp(s->root+d,0,127); break;
        case SCALE_ROW: s->scale=(s->scale+SCALES+d)%SCALES; break;
        case CHOOSE: u->choice=(u->choice+d+18)%18; return false;
        case SAVE_ROW: u->save_slot=1+(u->save_slot-1+d+16)%16; return false;
        case TARGET_TIME: {
            const int unit[]={100,1,6000};
            int *v=&s->output[CENTISECONDS];
            *v=clamp(*v+d*unit[u->time_unit],1,output_max[CENTISECONDS]);
            break;
        }
        }
    } else if (y==PRESET || y==TONE_ROW) {
        Instrument *a=simple_editable(u,t,false);
        if (!a) return false;
        if (y==PRESET) {
            int i=preset_id(a);
            if (a->param[TYPE]==SAMPLE && a->param[SLOT]>=2) i=PRESETS+a->param[SLOT]-2;
            if (i==EMPTY && d<0) i=0;
            int n=PRESETS+SAMPLES-2;
            do { i=(i+d+n)%n; } while (i>=PRESETS && (!u->bank || !u->bank->slot[2+i-PRESETS].pcm));
            if (i<PRESETS) *a=preset[i].sound;
            else { *a=preset[KICK].sound; a->param[SLOT]=2+i-PRESETS; }
            s->pad_count[t]=0;
            memset(s->pads[t],0,sizeof s->pads[t]);
        } else {
            int hz=a->param[CUTOFF];
            a->param[CUTOFF]=clamp(hz+d*(hz/10+5),30,20000);
        }
    } else if (y<EXTRA) {
        int *v=y==LEVEL_ROW ? &s->volume[t] : &s->send[t][y==SPACE];
        *v=clamp(*v+d*5,0,100);
    } else {
        int field=sound_field(p[SOURCE_TYPE],y);
        int jump=field==GRAVITY ? 50 : field==DENSITY ? 5 : 1;
        p[field]=clamp(p[field]+d*jump,source_min[field],source_max[field]);
    }
    return true;
}
