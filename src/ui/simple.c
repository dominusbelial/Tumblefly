// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include "../engine/presets.h"
#include <string.h>

const char *preset_name(const Instrument *inst) {
    if (*inst->folder) return inst->folder;
    int id=preset_id(inst);
    if (id==EMPTY && inst->param[TYPE]==SAMPLE && inst->param[SLOT]>=2) {
        static char name[16];
        SDL_snprintf(name,sizeof name,"Rec %d",inst->param[SLOT]-1);
        return name;
    }
    return id==EMPTY ? type_name[inst->param[TYPE]] : preset[id].name;
}

static bool trigger(const Step *step) {
    return (unsigned)step->note<OFF;
}

// For multi-instrument tracks prefer the assigned generator patch when used,
// otherwise the first sounding instrument. Leave the rest of the kit alone.
static int main_sound(const Song *s, int t) {
    int id=s->source[t].param[PATCH_ID], first=EMPTY;
    if (arpeg_enabled(s,t) && s->arpeg[t].input==ARPEG_HARMONY) return id;
    if (s->source[t].param[SOURCE_TYPE] || s->harmony[t].role==ROLE_ROOT || s->harmony[t].role==ROLE_DRONE) return id;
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
                if (a->instrument==id) return id;
                if (first==EMPTY) first=a->instrument;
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
            if (trigger(a) && a->instrument==id) uses[p]=true;
            if (s->strum[p][i] || has_rule(s->rule[p][i][k]) || memcmp(a,&empty_step,sizeof *a)) busy=true;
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
        if (p!=phrase[p]) {
            memcpy(s->phrase[phrase[p]],s->phrase[p],sizeof s->phrase[p]);
            memcpy(s->rule[phrase[p]],s->rule[p],sizeof s->rule[p]);
            memcpy(s->strum[phrase[p]],s->strum[p],sizeof s->strum[p]);
        }
        for (int i=0; i<STEPS; i++) for (int k=0; k<VOICES; k++) {
            Step *a=&s->phrase[phrase[p]][i][k];
            if (trigger(a) && a->instrument==id) a->instrument=copy;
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
    // A kit voice opened from PHRASE gets the same shared-pattern protection.
    int id=u->screen==SOUND && u->step_sound && t==u->track ? selected_instrument(u) : simple_patch(s,t);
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
        used[a->instrument]=true;
        if (a->instrument==id && owners[p]!=(1u<<t)) shared=true;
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
    u->selection[copy]=u->selection[id];
    for (int i=0; i<s->pad_count[t]; i++) if (s->pads[t][i]==id) s->pads[t][i]=copy;
    if (s->source[t].param[PATCH_ID]==id) s->source[t].param[PATCH_ID]=copy;
    return &s->instrument[copy];
}

void simple_new(Song *s) {
    int root=s->root, scale=s->scale, bpm=s->bpm;
    Tuning tuning=s->tuning;
    song_init(s);
    s->tuning=tuning;
    s->enabled=15;
    s->root=root; s->scale=scale; s->bpm=bpm;
    s->seed=1+SDL_GetPerformanceCounter()%20000;
    const int voices[]={RUBBER,SUN_BELL,OLD_KICK,PAD,OLD_SNARE,HAT};
    for (int i=0; i<6; i++) s->instrument[i]=preset_sound(voices[i]);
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
        if (low>=tuning.n) low-=tuning.n;
        for (int n=0; n<16; n+=4) {
            s->phrase[bar][n][0]=make_step(low,0,88,GATE,19,0);
            s->phrase[4+bar][n+2][0]=make_step(scale_note(s,degree+n/2),1,68,GATE,9,0);
            s->phrase[8+bar][n][0]=make_step(60,n%8 ? 4 : 2,95,NONE,0,0);
            s->phrase[8+bar][n+2][1]=make_step(60,5,68,NONE,0,0);
        }
        s->phrase[8+bar][bar%2 ? 14 : 6][0]=make_step(60,2,78,NONE,0,0);
        for (int k=0; k<3; k++) {
            const int triad[]={0,4,7};
            int interval=degree_mode(&tuning) ? (tuning.n>8 ? nearest_degree(&tuning,100*triad[k]) : 2*k) :
                         scale==CHROMATIC ? triad[k] : 2*k;
            s->phrase[12+bar][0][k]=make_step(scale_note(s,degree+interval),3,74,GATE,79,0);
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
        if (a) *a=preset_sound(KEYS);
    }
    s->enabled|=1<<t;
    u->track=t;
    u->add_tile=false;
    u->sound_row=u->cursor[SOURCE]=0;
}

void ring_preset(int *p) {
    static const int pattern[][2]={{3,8},{5,8},{4,16},{5,16},{7,16},{5,12},{7,12},{2,5}};
    int *r=p+ring_offset(p);
    int n=sizeof pattern/sizeof *pattern, next=0;
    for (int i=0; i<n; i++) if (r[R_HITS]==pattern[i][0] && r[R_STEPS]==pattern[i][1])
        next=(i+1)%n;
    r[R_HITS]=pattern[next][0]; r[R_STEPS]=pattern[next][1]; r[ROTATION]=0;
}

void simple_randomise(UI *u) {
    Song *s=&u->song;
    if (!s->enabled) { ui_message(u,"Add a track first"); return; }
    s->seed=1+(s->seed+SDL_GetPerformanceCounter()%19999)%20000;
    ui_message(u,"New sounds and rhythm");
    for (int t=0; t<TRACKS; t++) {
        if (!track_enabled(s,t)) continue;
        int type=s->source[t].param[SOURCE_TYPE];
        int *p=s->source[t].param, roll=s->seed/(t+1);
        if (type==LOOP) continue;
        if (type==ORRERY) {
            p[N_PLANETS]=2+roll%4;
            p[RATIO_SET]=roll/4%5;
            p[NOTE_SPREAD]=1+roll/20%3;
            p[PICKUPS]=1+(p[RATIO_SET]>=FRACTIONS && roll%2);
            p[SWING]=roll/17%21;
        } else if (type==FIREFLIES) {
            p[N_FLIES]=5+roll%12;
            p[COUPLING]=roll/3%85;
            p[FREQ_SPREAD]=35+roll/11%66;
            p[FLASH_GRID]=roll%3;
        } else if (type==LIFE) {
            p[RULE]=(p[RULE]+1+roll%2)%3;
            p[FILL]=16+roll/3%20;
            p[GENERATION]=1+roll/7%3;
            p[NOTE_CAP]=1+roll/19%3;
            if (!p[DRAWN]) p[PATTERN]=roll/17%4;
        } else if (type==PENDULUMS) {
            p[N_BOBS]=4+roll%7; p[CYCLE]=(p[CYCLE]+1+roll/7%2)%3;
            p[INTERVAL]=1+roll/11%3; p[EXTREMES]=roll%2;
        } else if (type==DOUBLE_PENDULUM) {
            int angle=110+roll%60;
            p[START_ANGLE]=angle==p[START_ANGLE] ? angle+1 : angle;
            p[NOTE_RATE]=2+roll/7%6;
            p[ARM_RATIO]=70+roll/5%71;
        } else if (type==RAIN) {
            p[DROP_RATE]=6+roll%23; p[RIPPLE_SPEED]=65+roll/7%76; p[RAIN_GRID]=(p[RAIN_GRID]+1+roll%2)%3;
        } else if (type==SWARM) {
            p[N_BOIDS]=10+roll%23; p[COHESION]=30+roll/7%61;
            p[FLOCK_SPEED]=25+roll/3%47; p[ZONE_RATE]=1+(p[ZONE_RATE]+roll%3)%4;
        } else if (type==BOUNCING_BALL) {
            p[BALL_COUNT]=1+roll%3; p[RESTITUTION]=63+roll/3%28;
            p[DROP_HEIGHT]=2+roll/13%5; p[FLOOR_TILT]=roll/7%121-60;
            p[PITCH_DRIFT]=roll/29%3-1;
        } else if (type==LOGISTIC) {
            int r=3440+roll%561;
            p[MAP_R]=r==p[MAP_R] ? (r==4000 ? 3999 : r+1) : r;
            p[MAP_RANGE]=1+roll/7%3;
            p[MAP_RATE]=1+roll/13%2; p[MAP_MODE]=roll%3 ? MAP_MELODY : MAP_BOTH;
        } else if (type==AUTOMATON) {
            int i=roll%6;
            if (p[CELL_RULE]==cell_presets[i]) i=(i+1)%6;
            p[CELL_RULE]=cell_presets[i]; p[CELL_RATE]=1+roll/7%2;
            p[CELL_CAP]=1+roll/11%3; p[CELL_WIDTH]=12+4*(roll/17%4);
        } else if (type==SPRING_CHAIN) {
            p[MASSES]=6+(p[MASSES]-6+1+roll%9)%10; p[SPRING_TENSION]=15+roll/5%60;
            p[SPRING_DAMP]=35+roll/19%61; p[PLUCK_RATE]=1+roll/31%3;
            p[PLUCK_POS]=10+roll/7%81;
        } else if (type==MAGNET_PENDULUM) {
            p[MAGNETS]=3+(p[MAGNETS]-3+1+roll%2)%3; p[MAGNET_PULL]=28+roll/5%70;
            p[MAGNET_DRAG]=5+roll/11%66; p[RELEASE_BARS]=1+roll/17%4;
        } else if (type==PREDATOR_PREY) {
            p[CHASE_BARS]=4+(p[CHASE_BARS]-4+1+roll%12)%13;
            p[BIRTH_RATE]=25+roll/5%56; p[PREDATION]=25+roll/11%56;
            p[BALANCE]=30+roll/7%41; p[CHASE_NOISE]=roll/13%38;
        } else if (type==MARKOV) {
            p[CHAIN_ORDER]=3-p[CHAIN_ORDER];
            p[TEMPERATURE]=20+roll%56; p[PLAY_DENSITY]=65+roll/11%36;
        } else if (type==GEARS) {
            // Teeth and notes, never the clock. Wheels keep different sizes.
            int size=3+roll%3;
            for (int i=0; i<WHEELS; i++) {
                p[GEAR_TEETH+i]=size;
                size+=1+roll/(5+4*i)%3;
                p[GEAR_NOTE+i]=(WHEELS-1-i)*2+roll/(7+3*i)%3;
            }
            p[GEAR_WHEELS]=3+roll/13%2;
        } else if (type==PINBALL) {
            p[PIN_TABLE]=(p[PIN_TABLE]+1+roll%99)%100; p[PIN_BUMPERS]=4+roll/7%5;
            p[PIN_SLOPE]=35+roll/11%41; p[PIN_KICK]=45+roll/17%51; p[PIN_SKILL]=60+roll/19%36;
        } else if (type==PLANT) {
            p[PLANT_SEED]=(p[PLANT_SEED]+1+roll%99)%100; p[PLANT_RULE]=(p[PLANT_RULE]+1+roll/5%4)%PLANT_RULES;
            p[PLANT_TURN]=1+roll/7%3; p[PLANT_LIFT]=1+roll/11%4; p[PLANT_CHANGE]=10+roll/13%41;
        } else if (type==MARBLES) {
            p[RUN_START]=(p[RUN_START]+1+roll%99)%100; p[RUN_ROWS]=3+roll/7%3;
            p[RUN_CHUTE]=1+roll/11%3; p[RUN_SPREAD]=1+roll/13%3; p[RUN_ACCENT]=30+roll/17%61;
        } else if (type==BILLIARDS) {
            p[CUE_SHOT]=(p[CUE_SHOT]+1+roll%99)%100; p[CUE_LAYOUT]=roll/5%3; p[CUE_BALLS]=6+roll/7%5;
            p[CUE_POWER]=65+roll/11%36; p[CUE_ROLL]=50+roll/13%41;
        } else if (type==DRUM_SKIN) {
            // Who strikes and how often belongs to the song.
            p[SKIN_LAYOUT]=(p[SKIN_LAYOUT]+1+roll%3)%4; p[SKIN_MARKS]=4+roll/5%3; p[SKIN_SPOT]=20+roll/7%71;
            p[SKIN_WANDER]=roll/11%61; p[SKIN_RING]=30+roll/13%41; p[SKIN_SPREAD]=1+roll/17%3;
        } else if (type==LIGHTNING) {
            p[BOLT_SKY]=(p[BOLT_SKY]+1+roll%99)%100; p[BOLT_STEPS]=8+roll/5%7; p[BOLT_FORKS]=1+roll/7%5;
            p[BOLT_JAG]=15+roll/11%61; p[BOLT_RANGE]=10+roll/13%10; p[BOLT_AGAIN]=roll/17%3;
        } else if (type==TIDES) {
            // The moons keep their rounds, so the length of a tide stays.
            p[TIDE_PHASE]=(p[TIDE_PHASE]+1+roll%15)%16; p[TIDE_PULL]=35+roll/5%61; p[TIDE_MARKS]=5+roll/7%5;
            p[TIDE_SPREAD]=1+roll/11%3; p[TIDE_WIND]=roll/13%51;
        } else if (type==SLIME) {
            p[SLIME_PLACES]=(p[SLIME_PLACES]+1+roll%99)%100; p[SLIME_SPOTS]=5+roll/7%4; p[SLIME_COUNT]=2+roll/11%5;
            p[SLIME_FOLLOW]=40+roll/13%51; p[SLIME_SPREAD]=1+roll/17%3;
        } else if (type==BAMBOO) {
            // Pace, lines and which knock belong to the song.
            p[TUBE_COUNT]=2+(p[TUBE_COUNT]-1+roll%4)%5; p[TUBE_SIZES]=30+roll/5%71; p[TUBE_NEXT]=roll/7%3 ? 0 : 30+roll/11%61;
            p[TUBE_SPREAD]=1+roll/13%3; p[TUBE_UNEVEN]=roll/17%41;
        } else if (type==SEASHORE) {
            p[SEA_WEATHER]=(p[SEA_WEATHER]+1+roll%(WEATHERS-1))%WEATHERS; p[SEA_SIZE]=60+roll/5%41; p[SEA_SET]=3+roll/7%5;
            p[SEA_WIND]=roll/11%141-70; p[SEA_RANGE]=10+roll/13%8;
        } else if (type==DNA) {
            p[DNA_RANGE]=3+roll%4; p[DNA_SPEED]=GRID_8+roll/7%3;
            p[DNA_MUTATION]=roll/11%9; p[DNA_LEVEL]=40+roll/13%36;
        } else if (type==THUNDERSTORM) {
            // The way of the storm stays: distance, goal and bars.
            p[STORM_SKY]=(p[STORM_SKY]+1+roll%99)%100; p[STORM_UNEVEN]=25+roll/5%61; p[STORM_STEPS]=7+roll/7%7;
            p[STORM_RAIN]=25+roll/11%61; p[STORM_RANGE]=10+roll/13%9;
        } else if (type==BATTLE) {
            // The kinds decide the role of the track, so they stay. A track
            // that booms on the root keeps doing so.
            if (p[FIGHT_PITCH]!=PITCH_ROOT) {
                p[FIGHT_PITCH]=roll%3; p[FIGHT_RANGE]=5+roll/7%11;
                p[FIGHT_GRID]=GRID_8+roll/11%4;
            }
            p[FIGHT_GAP]=1+roll/13%3; p[FIGHT_HOLD]=1+(p[FIGHT_HOLD]+roll/17%5)%6;
        } else if (type==SANDPILE) {
            p[GRID_SIZE]=6+(p[GRID_SIZE]-6+1+roll%6)%7; p[GRAIN_RATE]=1+roll/7%2;
            p[DROP_POS]=roll/3%2; p[GRAIN_CAP]=1+roll/19%4;
        } else if (type==RINGS) {
            for (int i=0; i<p[N_RINGS]; i++) {
                int *r=p+i*RING_FIELDS;
                r[R_HITS]=1+(roll+3*i)%(1+r[R_STEPS]/2);
                r[ROTATION]=(roll/5+3*i)%r[R_STEPS];
                r[PROBABILITY]=70+(roll+13*i)%31;
            }
        }
        // Leave unplayed Tracker tiles and their assigned sounds untouched.
        int patch=main_sound(s,t);
        if (patch==EMPTY) continue;
        int wave=s->instrument[patch].param[TYPE];
        bool kit=(type==GEARS && p[GEAR_DRUMS]) || (type==MARBLES && p[RUN_NOTES]==RUN_DRUMS) || (type==SLIME && p[SLIME_NOTES]);
        if (kit || (!type && (uses_sample(wave) || wave==NOISE || wave==DRUM || wave==MEMBRANE ||
                      preset_category(&s->instrument[patch])>=CAT_808))) {
            // Vary the room send slightly without replacing a kit or recording.
            int *room=&s->send[t][1], step=1+s->seed/(t+1)%5;
            bool increase=*room<step || (*room+step<=100 && (s->seed&(1<<t)));
            *room+=increase ? step : -step;
            continue;
        }
        Instrument *a=simple_editable(u,t,false);
        if (!a) continue;
        int id=(s->seed/(t+1))%ARPEG_BELLS, old=preset_id(a);
        while (id==old || preset[id].category==CAT_DRUMS || preset[id].category==CAT_FX ||
               preset[id].category>=CAT_808 ||
               ((type==TUMBLER || type>=ORRERY) && preset[id].category<CAT_KEYS) ||
               (type==BUTTERFLY && preset[id].category>CAT_PAD)) id=(id+1)%ARPEG_BELLS;
        *a=preset_sound(id);
    }
}

static int clamp(int value, int lo, int hi) {
    return value<lo ? lo : value>hi ? hi : value;
}

void harmony_change(Harmony *h, int row, int d, bool reset) {
    if ((unsigned)row>=HARMONY_ROWS) return;
    int *v[]={&h->follow,&h->harmony,&h->role,&h->octave};
    const int count[]={FOLLOWS,HARMONIES,ROLES,6};
    *v[row]=reset ? (row==OCTAVE_ROW ? 2 : 0) : (*v[row]+count[row]+d)%count[row];
}

void loop_change(UI *u, int field, int delta, bool reset) {
    int *p=u->song.source[u->track].param;
    int lo=source_min[field], hi=source_max[field];
    const SliceMap *m=&u->song.instrument[p[PATCH_ID]].slices;
    if (field==L_LENGTH && !reset) {
        int position=(p[field]+1)%8;
        p[field]=(clamp(position+delta,0,7)+7)%8;
        return;
    }
    if (field==L_START) {
        lo=m->count>1 ? -m->count : 0;
        hi=p[L_END]-1;
        if (p[field]<0) delta=delta>0 ? 1 : -1;
    }
    if (field==L_END && p[L_START]>=0) lo=p[L_START]+1;
    if (field==L_END && p[L_START]<0 && -p[L_START]<=m->count) {
        int frames=u->bank->slot[u->song.instrument[p[PATCH_ID]].param[SLOT]].frames;
        int start=m->frame[-p[L_START]-1];
        if (start<frames) lo=1+(int64_t)start*1000/frames;
    }
    p[field]=clamp(reset ? default_source.param[field] : p[field]+delta,lo,hi);
    if (field==L_START && p[field]<0) loop_change(u,L_END,0,false);
}

// Selection is UI state. Exact copies of factory sounds and two named
// variations with identical parameters must still cycle independently.
int my_sound_index(const UI *u, const Instrument *a) {
    const SoundSelection *sel=&u->selection[a-u->song.instrument];
    if (sel->id) for (int i=0; i<u->sounds.count; i++) {
        const MySound *sound=&u->sounds.item[i];
        if (sound->id!=sel->id) continue;
        // Like preset_id, keep the selection across cutoff and filter changes.
        Instrument expected=sel->fallback ? default_instrument : sound->patch;
        if (sel->fallback) expected.param[TYPE]=TRIANGLE;
        expected.param[CUTOFF]=a->param[CUTOFF];
        expected.param[FILTER_TYPE]=a->param[FILTER_TYPE];
        return memcmp(&expected,a,sizeof expected) ? EMPTY : i;
    }
    return EMPTY;
}

int next_category(const UI *u, int cat, int d, bool recordings) {
    do cat=(cat+MY_SOUNDS+1+d)%(MY_SOUNDS+1);
    while ((cat==CAT_LIVE && categories(u->bank)==CAT_LIVE) || (cat==RECORDINGS && !recordings) ||
           (cat==CAT_MAPS && (!u->bank || !u->bank->maps)) || (cat==MY_SOUNDS && !u->sounds.count));
    return cat;
}

void apply_sound(UI *u, Instrument *a, int category, int index) {
    Song *s=&u->song;
    int t=u->track, slot=a-s->instrument;
    SoundSelection *sel=&u->selection[slot];
    u->message_until=0;
    if (category==CAT_MAPS || (category==MY_SOUNDS && *u->sounds.item[index].patch.folder)) {
        for (int i=0; i<TRACKS; i++) {
            const int *p=s->source[i].param;
            if (p[SOURCE_TYPE]==LOOP && p[PATCH_ID]==slot) {
                ui_message(u,"LOOP needs a single WAV");
                return;
            }
        }
    }
    if (category==CAT_MAPS) {
        *sel=(SoundSelection){0};
        *a=map_patch(u->bank->map[index]);
    } else if (category==MY_SOUNDS) {
        const MySound *sound=&u->sounds.item[index];
        Instrument patch;
        const char *warning=sound_load(sound,&patch,u->bank);
        if (warning && patch.param[TYPE]==TRIANGLE && s->source[t].param[SOURCE_TYPE]==LOOP &&
            s->source[t].param[PATCH_ID]==slot) {
            ui_message(u,"Sample missing or changed - kept LOOP sound");
            return;
        }
        *a=patch;
        *sel=(SoundSelection){.id=sound->id,.fallback=warning && patch.param[TYPE]==TRIANGLE};
        if (warning) ui_message(u,warning);
    } else if (category==RECORDINGS) {
        *sel=(SoundSelection){0};
        // Generator notes are short. Play recordings whole at native pitch.
        *a=preset_sound(OLD_KICK);
        a->param[SLOT]=index+2;
        a->param[TRACKING]=0;
        a->param[RELEASE]=15;
        a->param[ROOT_NOTE]=s->root+12>108 ? 108 : s->root+12;
        a->slices=(SliceMap){1,{0,u->bank->slot[index+2].frames}};
    } else {
        *sel=(SoundSelection){.factory=index+1};
        load_preset(s,t,a,index);
    }
    s->pad_count[t]=0;
    memset(s->pads[t],0,sizeof s->pads[t]);
}

// Off retains the last manual settings. Recognize presets by value so
// advanced edits, undo and reload never leave a stale preset label.
static const int compressor[COMP_PRESETS][PUMP_ON-COMP_ON]={
    {0}, {1,12,0,10,150,0,1}, {1,16,1,30,100,0,1}, {1,20,2,2,80,0,1}
};

int compressor_preset(const Song *s) {
    if (!s->fx[COMP_ON]) return 0;
    for (int i=1; i<COMP_PRESETS; i++)
        if (!memcmp(s->fx+COMP_ON,compressor[i],sizeof compressor[i])) return i;
    return COMP_PRESETS;
}

void set_compressor(Song *s, int preset) {
    if (!preset) s->fx[COMP_ON]=0;
    else memcpy(s->fx+COMP_ON,compressor[preset],sizeof compressor[preset]);
}

bool simple_change(UI *u, int d) {
    Song *s=&u->song;
    int t=u->track, y=u->sound_row, *p=s->source[t].param;
    if (u->screen==SONG) {
        switch (u->song_row) {
        case PUMP_ROW: s->fx[PUMP_DEPTH]=clamp(s->fx[PUMP_DEPTH]+5*d,0,100); break;
        case COMP_ROW: {
            int i=compressor_preset(s);
            set_compressor(s,((i==COMP_PRESETS ? 0 : i)+d+COMP_PRESETS)%COMP_PRESETS);
            break;
        }
        case TEMPO_ROW: s->bpm=clamp(s->bpm+d,40,300); break;
        case KEY_ROW: s->root=clamp(s->root+d,0,127); break;
        case SCALE_ROW: s->scale=(s->scale+SCALES+d)%SCALES; break;
        case VARY_ROW: case RHYTHM_ROW: case MIDI_OUT_ROW: case CHORDS_ROW: return false;
        }
    } else if (y>=SAVE_SOUND_ROW) return false;
    else if (p[SOURCE_TYPE]==LOOP && y<=PRESET) {
        if (y==CATEGORY) return false;
        Instrument *a=simple_editable(u,t,false);
        if (!a) return false;
        a->param[ROOT_NOTE]=clamp(a->param[ROOT_NOTE]+d,0,127);
    } else if (y<=PRESET || y==TONE_ROW) {
        Instrument *a=simple_editable(u,t,false);
        if (!a) return false;
        if (y<=PRESET) {
            int i=my_sound_index(u,a), cat=i==EMPTY ? preset_category(a) : MY_SOUNDS;
            bool recordings=false;
            if (u->bank) for (int j=2; j<SAMPLES; j++) if (u->bank->slot[j].pcm) recordings=true;
            if (y==CATEGORY || (cat==CAT_MAPS && !u->bank->maps) || (cat==RECORDINGS && !recordings) || (cat==CAT_LIVE && categories(u->bank)==CAT_LIVE)) {
                cat=next_category(u,cat,d,recordings);
                i=EMPTY;
                d=1;
            } else if (cat==RECORDINGS) i=a->param[SLOT]-2;
            else if (cat==CAT_MAPS) i=map_find(u->bank,a->folder);
            else if (cat!=MY_SOUNDS) i=preset_id(a);
            int count=cat==CAT_MAPS ? u->bank->maps : cat==MY_SOUNDS ? u->sounds.count : cat==RECORDINGS ? SAMPLES-2 :
                      u->bank && u->bank->pack ? ALL_PRESETS : PRESETS;
            if (i==EMPTY && d<0) i=0;
            do i=(i+d+count)%count;
            while (cat==RECORDINGS ? !u->bank->slot[i+2].pcm : cat<CAT_MAPS && preset[i].category!=cat);
            apply_sound(u,a,cat,i);
        } else {
            int hz=a->param[CUTOFF];
            a->param[CUTOFF]=clamp(hz+d*(hz/10+5),30,20000);
        }
    } else {
        int *v=y==LEVEL_ROW ? &s->volume[t] : &s->send[t][y==SPACE];
        *v=clamp(*v+d*5,0,100);
    }
    return true;
}
