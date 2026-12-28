// SPDX-License-Identifier: GPL-3.0-or-later
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "../src/platform/setup.h"
#include "../src/platform/codec_drc.h"
#include "../src/engine/presets.h"
#include <assert.h>
#include <arpa/inet.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <stdlib.h>

// Observe the actual strings after formatting and fitting. A few screens
// mix two logical canvases, so compare in common 1/5120-width coordinates.
typedef struct { SDL_Rect box; char label[96]; } Label;
static Label labels[384];
static int label_count, collisions, frames;
static SDL_Renderer *checking;
static SDL_Surface *square;
static SDL_Renderer *square_renderer, *small_renderer;

static int toast_top,toast_bottom;
// The cases run serially. Keep one queue instead of several GiB of static snapshots.
static Queue q;

void ui_layer(SDL_Renderer *r, bool small) {
    toast_top=small ? 422*8 : 682*5;
    toast_bottom=small ? 436*8 : 703*5;
    label_count=0;
    checking=r;
    frames++;
}

// Check row backgrounds and highlights too, even with no message pending.
void ui_check_rect(SDL_Renderer *r, int y, int height) {
    if (r!=checking || height<=0) return;
    int w,h;
    SDL_RenderGetLogicalSize(r,&w,&h);
    if (!w) assert(!SDL_GetRendererOutputSize(r,&w,&h));
    int k=5120/w;
    if (k*y<toast_bottom && k*(y+height)>toast_top) {
        fprintf(stderr,"Collision %d rectangle y=%d h=%d with toast line\n",w,y,height);
        collisions++;
    }
}

void ui_bounds(SDL_Renderer *r, int x, int y, int width, int height, const char *label) {
    if (r!=checking) return; // Exclude the off-screen texture cache and platform wizard.
    int w,h;
    SDL_RenderGetLogicalSize(r,&w,&h);
    if (!w) { assert(!SDL_GetRendererOutputSize(r,&w,&h)); }
    assert(w==640 || w==1024);
    const char *name=label ? label : "RESERVED TOAST LINE";
    int k=5120/w;
    SDL_Rect box={k*x,k*y,k*width,k*height};
    if (x<0 || y<0 || x+width>w || y+height>h) {
        fprintf(stderr,"Bounds %d %d,%d %dx%d [%s]\n",w,x,y,width,height,name);
        collisions++;
    }
    for (int i=0; i<label_count; i++) if (SDL_HasIntersection(&box,&labels[i].box)) {
        fprintf(stderr,"Collision %d %d,%d [%s] with [%s]\n",w,x,y,name,labels[i].label);
        collisions++;
    }
    if (!label) return; // Check the empty band before drawing the actual toast.
    assert(label_count<(int)SDL_arraysize(labels));
    labels[label_count].box=box;
    snprintf(labels[label_count++].label,96,"%s",label);
}

static bool shown(const char *label) {
    for (int i=0; i<label_count; i++) if (!strcmp(label,labels[i].label)) return true;
    return false;
}

static void tap(UI *u, int action) {
    ui_action(u,action,true);
    ui_action(u,action,false);
}
static void chord(UI *u, int mod, int action) {
    ui_action(u,mod,true);
    tap(u,action);
    ui_action(u,mod,false);
}
static void small_capture(UI *u, const char *file);
static bool legacy_groups, pre_winds, legacy_plucks, pre_llanos;

// Recreate the original M56c picker fixture for its pixel comparison.
// The guitar capture and the full picker walk use the current catalogue.
int __real_preset_group(const Bank *, int, int *);
int __wrap_preset_group(const Bank *bank, int category, int *list) {
    int count=__real_preset_group(bank,category,list);
    if (pre_llanos) {
        int n=0;
        for (int i=0; i<count; i++) if (list[i]<ARPA || list[i]>=PRESETS) list[n++]=list[i];
        count=n;
    }
    if (legacy_plucks && category==CAT_PLUCK) {
        assert(count>=2 && list[count-2]==ALTO_GUITAR && list[count-1]==CLASSICAL_GUITAR);
        return count-2;
    }
    return count;
}
static void capture(UI *u, SDL_Surface *s, SDL_Renderer *r, const char *file) {
    bool joropo=strstr(file,"/zumba-") || strstr(file,"/seis-") || strstr(file,"/gaban-");
    pre_llanos=!joropo && !strstr(file,"/llanos-");
    legacy_plucks=strstr(file,"/struck-courses-list.")!=NULL;
    bool concert=joropo || strstr(file,"/winter-") || strstr(file,"/kellner-") || strstr(file,"/vertige-") ||
                 strstr(file,"/rameau-") || strstr(file,"/fugue-") || strstr(file,"/rondo-") ||
                 strstr(file,"/goldberg-") || strstr(file,"/courante-");
    pre_winds=!concert && !strstr(file,"/wind-") && !strstr(file,"/struck-");
    legacy_groups=pre_winds && u->category!=CAT_BAROQUE && !strstr(file,"/bow-");
    ui_draw(u,r,u->live.position);
    assert(SDL_SaveBMP(s,file)==0);
    char path[128];
    const char *name=strrchr(file,'/');
    assert(name);
    snprintf(path,sizeof path,"%.*s/small-%s",(int)(name-file),file,name+1);
    small_capture(u,path);
    int old=u->prefs.ui_scale;
    bool compact=u->compact_output, bars=u->letterbox;
    u->prefs.ui_scale=UI_AUTO;
    u->compact_output=u->letterbox=true;
    ui_draw(u,square_renderer,u->live.position);
    if (concert || !strncmp(name+1,"usb-",4) || !strncmp(name+1,"llanos-",7) || !strncmp(name+1,"struck-",7) || !strncmp(name+1,"capacity-",9) || !strncmp(name+1,"wind-",5) || !strncmp(name+1,"bow-",4) || !strncmp(name+1,"baroque-",8) || !strncmp(name+1,"metal-",6) || !strncmp(name+1,"rock-",5) || !strncmp(name+1,"tab-",4) || !strncmp(name+1,"view-",5) || !strncmp(name+1,"caption-",8) || !strncmp(name+1,"vary-",5)) {
        snprintf(path,sizeof path,"%.*s/square-%s",(int)(name-file),file,name+1);
        assert(!SDL_SaveBMP(square,path));
    }
    u->prefs.ui_scale=old;
    u->compact_output=compact;
    u->letterbox=bars;
    pre_llanos=legacy_plucks=legacy_groups=pre_winds=false;
}
// Drive the real blocking wizard with an SDL virtual pad. Only advance
// virtual time during setup so the full timeout paths run deterministically.
enum { FIRST, OLD_B, OLD_MENU, TIMEOUT, HOLD_A, HOLD_OTHER, REDO, SAVE };
static struct {
    SDL_Joystick *joy;
    SDL_Surface *surface;
    Uint32 now;
    int test, tick;
} wizard;
static const char guided[]="build/guided.cfg", backup[]="build/guided.cfg.bak";
static char original[2048];

static void contents(const char *file, char out[2048]) {
    FILE *f=fopen(file,"rb");
    assert(f);
    size_t n=fread(out,1,2047,f);
    assert(feof(f) && !ferror(f) && !fclose(f));
    out[n]=0;
}

Uint32 __real_SDL_GetTicks(void);
void __real_SDL_Delay(Uint32 ms);
static bool freeze_ticks;
static Uint32 transfer_ticks;
Uint32 __wrap_SDL_GetTicks(void) {
    if (transfer_ticks) return transfer_ticks;
    if (freeze_ticks) return 500;
    return wizard.joy ? wizard.now : __real_SDL_GetTicks();
}

void __wrap_SDL_Delay(Uint32 ms) {
    SDL_Joystick *joy=wizard.joy;
    if (!joy) { __real_SDL_Delay(ms); return; }
    wizard.now+=ms;
    if (ms==1500 || ms==200) return;
    assert(ms==10 && wizard.now<17000);
    int t=wizard.tick++, test=wizard.test;
    if (test==FIRST) assert(access(guided,F_OK));
    else {
        char data[2048];
        contents(guided,data);
        assert(!strcmp(data,original) && access(backup,F_OK));
    }
    if (test==OLD_B || test==OLD_MENU) {
        if (!t) assert(!SDL_JoystickSetVirtualButton(joy,test==OLD_B ? 1 : 8,1));
        if (test==OLD_B && t==200) assert(!SDL_JoystickSetVirtualButton(joy,1,0));
        return;
    }
    // Duplicate UP once on DOWN. A is an axis and B is a hat.
    if (t<28) {
        if (test==SAVE && !t) assert(!SDL_SaveBMP(wizard.surface,"build/button-prompt.bmp"));
        if (test==SAVE && t==4) assert(!SDL_SaveBMP(wizard.surface,"build/button-duplicate.bmp"));
        int b=t<2 ? 0 : t/2-1, down=!(t%2);
        if (b==4) assert(!SDL_JoystickSetVirtualAxis(joy,0,down ? -30000 : 0));
        else if (b==5) assert(!SDL_JoystickSetVirtualHat(joy,0,down ? SDL_HAT_RIGHT : 0));
        else assert(!SDL_JoystickSetVirtualButton(joy,b,down));
    } else if (test==REDO) {
        if (t<=29) assert(!SDL_JoystickSetVirtualHat(joy,0,t==28 ? SDL_HAT_RIGHT : 0));
        if (t==30) assert(!SDL_JoystickSetVirtualButton(joy,8,1));
    } else if (test==HOLD_OTHER) {
        if (t==28) assert(!SDL_JoystickSetVirtualButton(joy,15,1));
    } else if (test==SAVE || test==HOLD_A) {
        if (t==28) {
            if (test==SAVE) assert(!SDL_SaveBMP(wizard.surface,"build/button-review.bmp"));
            assert(!SDL_JoystickSetVirtualAxis(joy,0,-30000));
        }
        if ((test==SAVE && t==29) || (test==HOLD_A && t==328))
            assert(!SDL_JoystickSetVirtualAxis(joy,0,0));
    }
}

static void setup_test(SDL_Surface *s, SDL_Renderer *r) {
    assert(!SDL_InitSubSystem(SDL_INIT_JOYSTICK|SDL_INIT_TIMER));
    int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN,5,16,1);
    assert(id>=0);
    SDL_Joystick *joy=SDL_JoystickOpen(id);
    assert(joy);
    Binding map[ACTIONS], old[ACTIONS];
    assert(input_load(old,"app/buttons.cfg"));
    old[EDIT].key=SDLK_w;
    remove(guided);
    remove(backup);
    for (int test=FIRST; test<=SAVE; test++) {
        if (test==OLD_B) {
            remove(guided);
            assert(input_save(old,guided));
            FILE *f=fopen(guided,"a");
            assert(f && fprintf(f,"# keep this comment in backup\n#sticks 2 -3 4 -5 13 14\n")>0 && !fclose(f));
            contents(guided,original);
        }
        memcpy(map,old,sizeof map);
        wizard.joy=joy;
        wizard.surface=s;
        wizard.test=test;
        wizard.now=wizard.tick=0;
        int result=run_setup(r,joy,NULL,map,guided,NULL);
        wizard.joy=NULL;
        if (test==FIRST || test==SAVE) {
            assert(result==SETUP_APPLY && wizard.tick==(test==FIRST ? 28 : 30));
            assert(input_load(map,guided) && map[UP].button==0 && map[DOWN].button==1);
            assert(map[EDIT].axis==0 && map[EDIT].dir==-1 && map[CLEAR].hat==SDL_HAT_RIGHT);
            assert(map[L].button==10 && map[R].button==11 && map[MENU].button==12);
            assert(map[EDIT].key==SDLK_w && !input_provisional(guided));
        } else {
            assert(result==SETUP_CANCEL && !memcmp(map,old,sizeof map));
            int expected=test==TIMEOUT ? 1528 : test==REDO ? 231 :
                         test==HOLD_A || test==HOLD_OTHER ? 329 : 201;
            assert(wizard.tick==expected);
            for (int i=0; i<16; i++) assert(!SDL_JoystickSetVirtualButton(joy,i,0));
            assert(!SDL_JoystickSetVirtualAxis(joy,0,0));
            SDL_Event ev;
            while (SDL_PollEvent(&ev)) {}
        }
    }
    char data[2048];
    contents(backup,data);
    assert(!strcmp(original,data));
    contents(guided,data);
    assert(strstr(data,"#sticks 2 -3 4 -5 13 14\n"));
    remove(guided);
    assert(input_load(map,guided) && map[EDIT].button==0 && map[EDIT].key==SDLK_w);
    FILE *f=fopen(guided,"w");
    assert(f && fprintf(f,"%sbad",original)>0 && !fclose(f));
    assert(input_load(map,guided) && map[EDIT].button==0 && !input_provisional(guided));
    static UI u;
    input_sticks(&u,map,joy,NULL,guided);
    assert(u.sticks.available && u.sticks.map[2]==4);
    assert(input_save(map,guided));
    contents(backup,data);
    assert(!strcmp(original,data));
    contents(guided,data);
    assert(strstr(data,"#sticks 2 -3 4 -5 13 14\n"));
    assert(!mkdir("build/guided.cfg.bak.tmp",0700));
    map[EDIT].button=15;
    assert(!input_save(map,guided));
    assert(!rmdir("build/guided.cfg.bak.tmp"));
    assert(input_load(map,guided) && map[EDIT].button==0);
    SDL_JoystickClose(joy);
    assert(!SDL_JoystickDetachVirtual(id));
    puts("Guided first run, duplicate, old B/Menu, review timeout, holds, redo, save and backup recovery passed");
}

static Binding pad[ACTIONS];
static void button(UI *u, int key, bool down) {
    SDL_Event e;
    if (key<=RIGHT)
        e=(SDL_Event){.jhat={.type=SDL_JOYHATMOTION,.value=down ? pad[key].hat : SDL_HAT_CENTERED}};
    else {
        assert(pad[key].button>=0);
        e=(SDL_Event){.jbutton={.type=down ? SDL_JOYBUTTONDOWN : SDL_JOYBUTTONUP,.button=pad[key].button}};
    }
    input_event(u,pad,&e);
}
static void press(UI *u, int key) {
    button(u,key,true);
    button(u,key,false);
}
static void choose(UI *u, int item) {
    press(u,MENU);
    assert(u->menu==PAGES && !u->quit);
    for (int i=0; i<MENU_ITEMS && u->item!=item; i++) press(u,DOWN);
    assert(u->item==item);
    press(u,EDIT);
}
// Verify the three former quick controls for every tool against the full list.
static int tool_parameter(int type, int row) {
    const int fields[][3]={{0},{N_BALLS,SPIN,GRAVITY},{CHAOS,SPEED,DENSITY},
                          {N_PLANETS,RATIO_SET,NOTE_SPREAD},{N_FLIES,COUPLING,FREQ_SPREAD},{RULE,FILL,GENERATION},
                          {N_BOBS,CYCLE,INTERVAL},{START_ANGLE,ARM_RATIO,NOTE_RATE},
                          {DROP_RATE,RIPPLE_SPEED,N_STONES},{N_BOIDS,COHESION,FLOCK_SPEED},
                          {SELECT_RING,R_HITS,PROBABILITY},
                          [BOUNCING_BALL]={BALL_COUNT,RESTITUTION,DROP_HEIGHT},
                          {MAP_R,MAP_RATE,MAP_RANGE},{CELL_RULE,CELL_RATE,CELL_CAP},
                          {MASSES,SPRING_TENSION,PLUCK_RATE},{MAGNETS,MAGNET_PULL,MAGNET_DRAG},
                          {GRID_SIZE,GRAIN_RATE,GRAIN_CAP},{BIRTH_RATE,CHASE_BARS,BALANCE},
                          {LEARN_MODE,TEMPERATURE,PLAY_DENSITY},{FIGHT_PITCH,FIGHT_GRID,FIGHT_GAP},
                          {GEAR_WHEELS,GEAR_RATE,GEAR_ACCENT},{PIN_BUMPERS,PIN_KICK,PIN_SKILL},{PLANT_RULE,PLANT_GROW,PLANT_TURN},
                          {RUN_ROWS,RUN_CHUTE,RUN_SPREAD},{CUE_BALLS,CUE_POWER,CUE_ROLL},{SKIN_CROSS,SKIN_SPOT,SKIN_RING},
                          {BOLT_BUILD,BOLT_STEPS,BOLT_FORKS},{TIDE_MOON1,TIDE_MOON2,TIDE_MARKS},{SLIME_SPOTS,SLIME_COUNT,SLIME_FOLLOW},
                          {TUBE_COUNT,TUBE_FILL,TUBE_SIZES},{SEA_WEATHER,SEA_EVERY,SEA_SIZE},{STORM_FAR,STORM_BUILD,STORM_RAIN},{DNA_GENE,DNA_SPEED,DNA_MUTATION}};
    return fields[type][row];
}

static void tool_field(UI *u, int field) {
    int type=u->song.source[u->track].param[SOURCE_TYPE], row=0;
    while (row<source_rows(type) && ring_field(source_field(u,row))!=field) row++;
    assert(row<source_rows(type));
    u->cursor[SOURCE]=row;
}

static float play_blocks(UI *u, Engine *e, int blocks) {
    float audio[512], peak=0;
    for (int i=0; i<blocks; i++) {
        process_commands(u->queue,e);
        engine_render(e,audio,256);
        for (int j=0; j<512; j++) if (fabsf(audio[j])>peak) peak=fabsf(audio[j]);
        publish(u->queue,e);
        ui_receive(u);
    }
    return peak;
}

// Compare what Save Song sees, independently of history's own shadow.
static void saved_mix(Song *s, const UI *u) {
    *s=u->song;
    if (u->in_scene) scene_restore(s,&u->base,true,0);
}

static void same_edit(const UI *u, const Song *expected) {
    static Song actual;
    static Engine a,b;
    saved_mix(&actual,u);
    assert(!memcmp(expected,&actual,sizeof actual));
    assert(song_save(expected,"before.tfly") && song_save(&actual,"after.tfly"));
    FILE *f=fopen("before.tfly","rb"), *g=fopen("after.tfly","rb");
    assert(f && g);
    int byte;
    do { byte=fgetc(f); assert(byte==fgetc(g)); } while (byte!=EOF);
    assert(feof(f) && feof(g) && !fclose(f) && !fclose(g));
    engine_init(&a,expected,u->bank);
    engine_init(&b,&actual,u->bank);
    engine_play(&a,0,0,EMPTY);
    engine_play(&b,0,0,EMPTY);
    for (int i=0; i<24; i++) {
        float x[512],y[512];
        engine_render(&a,x,256);
        engine_render(&b,y,256);
        assert(!memcmp(x,y,sizeof x) && !memcmp(a.stem,b.stem,sizeof a.stem));
    }
}

static void check_history(UI *u, Engine *e, const Song *before, int cursor, int line) {
    static Song after;
    saved_mix(&after,u);
    if (!memcmp(before,&after,sizeof after) || u->history.cursor!=cursor+1)
        fprintf(stderr,"Expected one song edit on line %d, got %d\n",line,u->history.cursor-cursor);
    assert(memcmp(before,&after,sizeof after) && u->history.cursor==cursor+1);
    bool running=u->playing;
    play_blocks(u,e,1);
    chord(u,MENU,LEFT);
    assert(u->history.cursor==cursor && !strncmp(u->message,"UNDO ",5));
    play_blocks(u,e,1);
    assert(e->playing==running && u->playing==running);
    same_edit(u,before);
    chord(u,MENU,RIGHT);
    assert(u->history.cursor==cursor+1 && !strncmp(u->message,"REDO ",5));
    play_blocks(u,e,1);
    assert(e->playing==running && u->playing==running);
    same_edit(u,&after);
    assert(!memcmp(&u->song,&e->song,sizeof(Song)));
}

static void history_test(SDL_Surface *surface, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song,before;
    Bank bank={0};
    char dir[]="build/history-XXXXXX";
    assert(sample_load(&bank.slot[2],"app/samples/00.wav"));
    assert(mkdtemp(dir) && !chdir(dir) && !mkdir("songs",0700));
    song_init(&song);
    song.enabled=1;
    song.bpm=120;
    song.instrument[0]=preset_sound(SUN_BELL);
    for (int t=0; t<TRACKS; t++) song.source[t].param[PATCH_ID]=t;
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    History *h=&u.history;
#define CHECK_EDIT(...) do { int cursor=h->cursor; saved_mix(&before,&u); \
    __VA_ARGS__; check_history(&u,&e,&before,cursor,__LINE__); } while (0)
    u.screen=SEQUENCE;
    CHECK_EDIT(chord(&u,EDIT,RIGHT)); // Tracker row
    u.screen=CHAIN;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.screen=PHRASE;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    CHECK_EDIT(chord(&u,EDIT,CLEAR));
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.screen=SOUND; u.sound_row=ENGINE_ROW+PAN+1;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.screen=MATRIX;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.screen=BUS; u.cursor[BUS]=FEEDBACK;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.cursor[BUS]=FX_BASE+COMP_AMOUNT;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.cursor[BUS]=FX_BASE+PUMP_MASK;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.cursor[BUS]=SEND_DELAY;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.screen=EXPORT; u.cursor[EXPORT]=CENTISECONDS;
    CHECK_EDIT(tap(&u,RIGHT));
    u.screen=SOURCE; u.cursor[SOURCE]=TRACK_ROW; u.track=1;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    CHECK_EDIT(chord(&u,EDIT,LEFT));
    u.track=0; u.cursor[SOURCE]=0;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.cursor[SOURCE]=8;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
     u.screen=HOME; u.add_tile=true;
    CHECK_EDIT(tap(&u,EDIT));
    u.track=1;
    CHECK_EDIT(choose(&u,REMOVE_TRACK); tap(&u,EDIT));
    u.track=0; u.screen=SOUND; u.sound_row=PRESET;
    CHECK_EDIT(tap(&u,RIGHT));
    assert(!strcmp(u.message,"REDO PRESET T1"));
    capture(&u,surface,r,"../redo-edit.bmp");
    tap(&u,MENU);
    u.item=HISTORY_UNDO;
    capture(&u,surface,r,"../undo-menu.bmp");
    tap(&u,EDIT);
    assert(!strcmp(u.message,"UNDO PRESET T1"));
    capture(&u,surface,r,"../undo-edit.bmp");
    tap(&u,MENU);
    u.item=HISTORY_REDO;
    capture(&u,surface,r,"../redo-menu.bmp");
    tap(&u,EDIT);
    assert(!strcmp(u.message,"REDO PRESET T1"));
    u.screen=SOURCE; u.cursor[SOURCE]=source_rows(TUMBLER)+HARMONY_ROW;
    CHECK_EDIT(chord(&u,EDIT,RIGHT));
    u.picker=ARPEG_EDITOR; u.pick=A_MODE;
    CHECK_EDIT(tap(&u,RIGHT));
    u.screen=SONG; u.song_row=SCALE_ROW;
    CHECK_EDIT(tap(&u,EDIT); tap(&u,RIGHT); tap(&u,EDIT));
    CHECK_EDIT(tap(&u,EDIT); tap(&u,AUDITION); tap(&u,DOWN); tap(&u,EDIT));
    u.song_row=PUMP_ROW;
    CHECK_EDIT(tap(&u,EDIT));
    CHECK_EDIT(tap(&u,RIGHT));
    u.song_row=COMP_ROW;
    CHECK_EDIT(tap(&u,EDIT); tap(&u,DOWN); tap(&u,EDIT));
    u.song_row=CHORDS_ROW;
    CHECK_EDIT(tap(&u,EDIT); chord(&u,NAV,EDIT));
    u.song_row=RHYTHM_ROW;
    CHECK_EDIT(tap(&u,EDIT); tap(&u,RIGHT));
    u.picker=RHYTHM_EDITOR; u.pick=RATE_ROW;
    CHECK_EDIT(tap(&u,RIGHT));
    u.song_row=MIDI_OUT_ROW;
    CHECK_EDIT(tap(&u,EDIT); tap(&u,RIGHT));
    CHECK_EDIT(chord(&u,MENU,UP));
    u.screen=SAMPLE_PAGE; u.sampler.panel=USE_PANEL; u.sampler.slot=2;
    CHECK_EDIT(tap(&u,EDIT));
    assert(history_reserves(h,2));
    u.screen=SONG;
    q.take=(NoteTake){.track=0,.count=1,.note={{0,TICK_UNITS,67,0,90}}};
    CHECK_EDIT(atomic_store(&q.notes_ready,1); ui_receive(&u));
    q.pass.count=1;
    q.pass.move[0].fx.repeat=1;
    CHECK_EDIT(atomic_store(&q.pass_ready,1); ui_receive(&u));
    CHECK_EDIT(choose(&u,RANDOMISE));
    u.screen=ARRANGE;
    CHECK_EDIT(tap(&u,AUDITION));
    CHECK_EDIT(chord(&u,NAV,EDIT));
    CHECK_EDIT(chord(&u,NAV,CLEAR));
    CHECK_EDIT(tap(&u,DOWN); tap(&u,DOWN); tap(&u,RIGHT));

    u.screen=HOME;
    CHECK_EDIT(tap(&u,EDIT)); // Saved scene mute
    u.screen=SONG; u.song_row=TEMPO_ROW;
    tap(&u,START); play_blocks(&u,&e,2);
    assert(e.arranged && u.in_scene);
    uint64_t frame=e.frame;
    CHECK_EDIT(tap(&u,RIGHT));
    assert(e.frame==frame+3*256);
    u.screen=HOME;
    CHECK_EDIT(tap(&u,EDIT));
    assert(e.scene_mute==u.song.arrangement.scene[0].mute);
    u.screen=ARRANGE; u.arrange_row=CLEAR_ROW;
    CHECK_EDIT(tap(&u,EDIT); tap(&u,EDIT));
    u.screen=SONG;

    assert(!e.arranged && !u.in_scene);
    // Stale playback notifications cannot resurrect the cleared order.
    chord(&u,MENU,LEFT);
    process_commands(&q,&e); publish(&q,&e);
    chord(&u,MENU,RIGHT);
    play_blocks(&u,&e,2);
    assert(!e.arranged && !u.in_scene && e.playing);
    u.song_row=TEMPO_ROW;
    frame=e.frame;
    CHECK_EDIT(tap(&u,RIGHT));
    assert(e.frame==frame+3*256);
    tap(&u,START); play_blocks(&u,&e,1);
    // Hold repeats, separate key presses, encoder reversal and re-centring.
    CHECK_EDIT(ui_action(&u,RIGHT,true);
        for (int i=0; i<5; i++) { u.repeat=0; ui_update(&u); }
        ui_action(&u,RIGHT,false));
    assert(u.song.bpm==before.bpm+6);
    CHECK_EDIT(tap(&u,RIGHT));
    CHECK_EDIT(stick_edit(&u,RIGHT,4); stick_edit(&u,LEFT,2); stick_edit(&u,RIGHT,3));
    assert(u.song.bpm==before.bpm+5);
    int count=h->cursor;
    stick_edit(&u,RIGHT,2); stick_tick(&u); stick_edit(&u,RIGHT,2);
    assert(h->cursor==count+2);
    ui_action(&u,MENU,true);
    capture(&u,surface,r,"../undo-shortcuts.bmp");
    tap(&u,LEFT); ui_action(&u,MENU,false);
    assert(!u.menu && h->cursor==count+1);
    tap(&u,DOWN); tap(&u,UP);
    assert(history_next(h,true));
    tap(&u,LEFT);
    assert(!history_next(h,true));
    while (enqueue(&q,(Command){.type=PAD_LEAVE},NULL)) {}
    count=h->cursor;
    chord(&u,MENU,LEFT);
    assert(h->cursor==count && strstr(u.message,"busy"));
    play_blocks(&u,&e,1);
    // File saves and failed loads retain both branches.
     u.screen=SEQUENCE; u.file=1;
    choose(&u,SAVE_SONG); tap(&u,EDIT); tap(&u,EDIT);
    chord(&u,MENU,LEFT);
    u.choice=2; choose(&u,LOAD_SONG); tap(&u,EDIT); tap(&u,EDIT);
    assert(history_next(h,true) && history_next(h,false));
    u.choice=1; choose(&u,LOAD_SONG); tap(&u,EDIT); tap(&u,EDIT);
    u.screen=SEQUENCE;
    assert(!h->count && !h->cursor);
    play_blocks(&u,&e,1);
    u.cursor[SEQUENCE]=1;
    int bpm=u.song.bpm;
    for (int i=0; i<HISTORY_STEPS+7; i++) { chord(&u,EDIT,RIGHT); process_commands(&q,&e); }
    assert(h->cursor==HISTORY_STEPS && h->count==HISTORY_STEPS);
    printf("History: song %zu, %d tempo steps %zu, limit %zu bytes\n",sizeof(Song),h->count,
           history_bytes(h),history_limit());
    assert(history_bytes(h)<sizeof(Song)+20000);
    for (int i=0; i<HISTORY_STEPS; i++) { chord(&u,MENU,LEFT); process_commands(&q,&e); }
    assert(!h->cursor && u.song.bpm==bpm+7);
    for (int i=0; i<HISTORY_STEPS; i++) { chord(&u,MENU,RIGHT); process_commands(&q,&e); }
    assert(h->cursor==HISTORY_STEPS && u.song.bpm==bpm+7+HISTORY_STEPS);
    choose(&u,NEW_SONG); tap(&u,EDIT);
    assert(!h->count && !history_reserves(h,2));
    ui_finish(&u);
    // Adversarial storage-only images. Change every chunk including the
    // partial last one. Never feed synthetic bytes to the engine.
    memset(&u.song,0,sizeof u.song);
    history_reset(&u);
    for (int i=0; i<HISTORY_STEPS+1; i++) {
        memset(&u.song,1-i%2,sizeof u.song);
        u.song.arrangement.count=0;
        u.song.bpm=i+1;
        history_record(&u,"DENSE");
        assert(history_bytes(h)<=history_limit());
    }
    assert(history_limit()==sizeof(Song)+64u*1024*1024);
    assert(h->count<HISTORY_STEPS && history_bytes(h)+sizeof(Song)>history_limit());
    assert(history_bytes(h)==sizeof *h+(h->count+1)*sizeof(Song));
    while (history_next(h,false)) history_apply(&u,false);
    assert(u.song.bpm==HISTORY_STEPS+1-h->count);
    while (history_next(h,true)) history_apply(&u,true);
    assert(u.song.bpm==HISTORY_STEPS+1);
    history_free(h);
    bank_free(&bank);
    remove("songs/01.tfly"); remove("before.tfly"); remove("after.tfly");
    assert(!rmdir("songs") && !chdir("../..") && !rmdir(dir));
    puts("Song edits, text, short renders, live undo/redo, gestures, queue, load and bounds passed");
#undef CHECK_EDIT
}

static void shared_test(void) {
    static UI u;
    static Song before;

    u.screen=SOUND;
    Song *s=&u.song;
    song_init(s);
    s->order[0][0]=s->order[1][0]=s->order[0][1]=0;
    s->chain[0][0]=s->chain[0][1]=0;
    s->phrase[0][0][0]=make_step(60,0,80,NONE,0,0);
    s->instrument[1].param[GAIN]=42; // Unlinked custom sound
    before=*s;
    assert(simple_change(&u,1));
    int c=s->order[0][0], p=s->chain[c][0];
    assert(c!=0 && s->order[1][0]==c && p!=0 && s->chain[c][1]==p);
    assert(simple_patch(s,0)==2 && s->phrase[p][0][0].instrument==2);
    assert(s->order[0][1]==0 && simple_patch(s,1)==0 && s->instrument[1].param[GAIN]==42);
    assert(!memcmp(s->chain[0],before.chain[0],sizeof s->chain[0]));
    assert(!memcmp(s->phrase[0],before.phrase[0],sizeof s->phrase[0]));
    assert(!memcmp(s->instrument,before.instrument,2*sizeof(Instrument)));
    *s=before;
    for (int i=0; i<CHAINS; i++) s->chain[i][0]=0;
    before=*s;
    assert(!simple_change(&u,1) && !memcmp(s,&before,sizeof before));
    puts("Shared sounds, repeated links and capacity rollback passed");
}

static void portable_test(UI *u, Engine *e, SDL_Surface *surface, SDL_Renderer *renderer) {
    static Song before;
    before=u->song;
    UsbRequest suggestion;
    usb_suggest(&suggestion,&before,3,NULL);
    assert(!strcmp(suggestion.title,"Idea 03"));
    strcpy(before.title,"Early Sun v2");
    usb_suggest(&suggestion,&before,3,NULL);
    assert(!strcmp(suggestion.title,"Early Sun v2"));
    before=u->song;
    choose(u,EXPORT_WAV);
    assert(!u->job.usb && !strcmp(u->job.request.title,"DEMO"));
    press(u,UP);
    assert(u->cursor[EXPORT]==EXPORT_FIELDS);
    capture(u,surface,renderer,"../usb-standard.bmp");
    press(u,EDIT);
    assert(u->picker==EXPORT_PICKER);
    press(u,DOWN);
    capture(u,surface,renderer,"../usb-preset.bmp");
    press(u,EDIT);
    assert(u->job.usb && !u->job.error && u->job.set.files==1 && !u->job.request.key);
    assert(u->job.set.plan.frames==94500 && !u->job.set.plan.stems);
    // Arrange a tempo ramp then restore the fixture before running the worker.
    scene_add(&u->song,0);
    SongScene *c=u->song.arrangement.scene;
    c->ramp=1;
    c->state.bpm=130;
    c->transpose=2;
    assert(export_preview(u) && !u->job.set.plan.effective && u->job.set.check_key);
    assert(!strcmp(u->job.set.leaf,"DEMO.wav"));
    capture(u,surface,renderer,"../usb-variable.bmp");
    c->bars=10000;
    assert(!export_preview(u));
    capture(u,surface,renderer,"../usb-limit.bmp");
    press(u,START);
    assert(!u->job.pending);
    u->message_until=0;
    u->song=before;
    assert(export_preview(u));
    press(u,DOWN); press(u,EDIT);
    assert(u->picker==EXPORT_NAME);
    press(u,AUDITION); press(u,EDIT); press(u,CLEAR);
    assert(!strcmp(u->job.request.title,"DEMO"));
    press(u,EDIT);
    for (int i=0; i<4; i++) press(u,AUDITION);
    press(u,START);
    assert(u->picker==EXPORT_NAME);
    u->message_until=0;
    for (const char *c="PULSO"; *c; c++) {
        u->job.key=*c-'A';
        press(u,EDIT);
    }
    capture(u,surface,renderer,"../usb-title.bmp");
    press(u,START);
    press(u,DOWN); press(u,EDIT);
    press(u,AUDITION);
    capture(u,surface,renderer,"../usb-bpm.bmp");
    press(u,RIGHT);
    press(u,EDIT);
    assert(u->job.request.bpm==122);
    press(u,DOWN); press(u,EDIT);
    for (int i=0; i<3; i++) press(u,UP);
    capture(u,surface,renderer,"../usb-key.bmp");
    press(u,EDIT);
    assert(u->job.request.key==22 && !strcmp(u->job.set.leaf,"PULSO 122 Am.wav"));
    press(u,DOWN); press(u,EDIT); press(u,RIGHT);
    capture(u,surface,renderer,"../usb-stems.bmp");
    press(u,EDIT);
    assert(u->job.set.files==4 && u->job.set.bytes==1512176);
    capture(u,surface,renderer,"../usb-plan.bmp");
    press(u,L);
    assert(u->job.preview==3);
    capture(u,surface,renderer,"../usb-track.bmp");
    press(u,HELP);
    assert(u->help);
    capture(u,surface,renderer,"../usb-help.bmp");
    press(u,CLEAR);
    for (int i=0; i<2; i++) {
        press(u,START);
        assert(u->job.pending && !u->playing);
        if (!i) {
            capture(u,surface,renderer,"../usb-progress.bmp");
            press(u,CLEAR);
        }
        play_blocks(u,e,1);
        Uint32 until=SDL_GetTicks()+10000;
        while (u->job.pending && !SDL_TICKS_PASSED(SDL_GetTicks(),until)) { ui_update(u); SDL_Delay(1); }
        assert(!u->job.pending && atomic_load(&u->job.progress)==(i ? 100 : -1));
        if (!i) assert(access(u->job.path,F_OK));
    }
    assert(!strcmp(u->job.set.leaf,"PULSO 122 Am 2.wav"));
    for (int i=0; i<=3; i++) {
        char path[80]="exports/";
        usb_leaf(path+8,"PULSO 122 Am.wav",i);
        Sample sample={0};
        assert(sample_load(&sample,path) && sample.frames==94500 && sample.rate==44100);
        free(sample.pcm);
        assert(!remove(path));
    }
    assert(!memcmp(&before,&u->song,sizeof before));
    press(u,CLEAR);
    choose(u,EXPORT_WAV);
    assert(!u->job.usb);
    u->cursor[EXPORT]=0;
    press(u,CLEAR);
    u->message_until=0;
    puts("USB preview, labels, stems, cancel and worker passed");
}

static void simple_test(SDL_Surface *surface, SDL_Renderer *renderer, const Song *demo) {
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    static Song saved;
    Bank bank={0};
    assert(input_load(pad,"app/buttons.cfg"));
    assert(pad[L].button==4 && pad[R].button==5);
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    assert(chdir("build/ui-fixture")==0);
    remove("settings.cfg");
    engine_init(&e,demo,&bank);
    ui_init(&u,&q,&bank,demo);
    assert(u.screen==HOME && !u.menu);
    press(&u,MENU);
    assert(u.menu==PAGES && !u.quit);
    press(&u,DOWN);
    assert(u.item==SOUND);
    capture(&u,surface,renderer,"../menu.bmp");
    press(&u,CLEAR);
    assert(!u.menu && u.screen==HOME && !u.quit);
    press(&u,R); assert(u.screen==SOUND);
    press(&u,L); assert(u.screen==HOME);
    press(&u,L); assert(u.screen==VIEW);
    press(&u,R); assert(u.screen==HOME);
    choose(&u,SAMPLE_PAGE); press(&u,R); assert(u.screen==SONG);
    press(&u,L); assert(u.screen==SAMPLE_PAGE);
    press(&u,CLEAR); assert(u.screen==HOME);

    press(&u,START);
    assert(play_blocks(&u,&e,1180)>0.05f);
    assert(u.live.scene[1].count==4 && u.count[0]==TRAIL && u.meter[2]>0);
    capture(&u,surface,renderer,"../play.bmp");
    button(&u,L,true);
    SDL_Delay(HOLD_MS+5); ui_update(&u);
    play_blocks(&u,&e,60);
    assert(e.bus.active.repeat==3 && e.bus.length);
    const int pick[]={LEFT,UP,RIGHT,DOWN};
    for (int i=0; i<4; i++) {
        press(&u,pick[i]);
        play_blocks(&u,&e,28);
        assert(e.bus.active.repeat==i+1 && !u.track);
    }
    capture(&u,surface,renderer,"../repeat.bmp");
    button(&u,L,false);
    play_blocks(&u,&e,28);
    assert(!e.bus.active.repeat && !e.bus.mix[0] && u.screen==HOME);
    button(&u,R,true);
    SDL_Delay(HOLD_MS+5); ui_update(&u);
    press(&u,LEFT); press(&u,LEFT);
    play_blocks(&u,&e,28);
    assert(e.bus.active.sweep==-30 && !u.track);
    capture(&u,surface,renderer,"../sweep.bmp");
    SDL_Event stick={.jaxis={.type=SDL_JOYAXISMOTION,.axis=0,.value=24000}};
    input_event(&u,pad,&stick);
    play_blocks(&u,&e,28);
    assert(e.bus.active.sweep>50);
    button(&u,R,false);
    play_blocks(&u,&e,28);
    assert(!e.bus.active.sweep && u.screen==HOME);
    button(&u,L,true); press(&u,UP);
    button(&u,MENU,true);
    SDL_Event lost={.window={.type=SDL_WINDOWEVENT,.event=SDL_WINDOWEVENT_FOCUS_LOST}};
    input_event(&u,pad,&lost);
    assert(!u.menu && !u.held[MENU] && !u.held[L] && !atomic_load(&q.controls));
    button(&u,NAV,true); button(&u,CLEAR,true);
    play_blocks(&u,&e,28);
    assert(e.bus.active.flags==(TAPE_STOP|THROW));
    button(&u,NAV,false); button(&u,CLEAR,false);
    press(&u,RIGHT); press(&u,EDIT);
    play_blocks(&u,&e,28);
    assert(u.track==1 && u.mute==2 && e.bus.active.mute==2 && !e.bus.active.flags);
    press(&u,EDIT);
    press(&u,AUDITION);
    assert(u.picker && u.pick==3 && u.prefs.preview);
    press(&u,LEFT); press(&u,LEFT); press(&u,EDIT);
    play_blocks(&u,&e,28);
    assert(!e.bus.active.mute && u.song.source[1].param[SOURCE_TYPE]==BUTTERFLY);
    press(&u,AUDITION); press(&u,RIGHT); press(&u,RIGHT); press(&u,EDIT);
    assert(!u.picker && u.song.source[1].param[SOURCE_TYPE]==TUMBLER);
    play_blocks(&u,&e,1);
    choose(&u,SOUND); u.sound_row=PRESET;
    assert(u.screen==SOUND);
    capture(&u,surface,renderer,"../sound.bmp");
    press(&u,RIGHT);
    assert(memcmp(&u.song.instrument[1],&demo->instrument[1],sizeof(Instrument)));
    for (int i=LEVEL_ROW; i<=ECHO; i++) { press(&u,DOWN); press(&u,RIGHT); }
    choose(&u,SOURCE);
    tool_field(&u,N_BALLS); chord(&u,EDIT,RIGHT);
    tool_field(&u,SPIN); chord(&u,EDIT,RIGHT);
    tool_field(&u,GRAVITY); chord(&u,EDIT,UP);
    assert(u.song.volume[1]==63 && u.song.send[1][0]==41 && u.song.send[1][1]==47);
    assert(u.song.source[1].param[N_BALLS]==5 && u.song.source[1].param[GRAVITY]==1100);
    assert(u.song.instrument[1].param[CUTOFF]>8200);
    play_blocks(&u,&e,1);
    choose(&u,SONG);
    assert(u.screen==SONG);
    press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT);
    assert(u.song.bpm==113 && u.song.root==51 && u.song.scale==PHRYGIAN);
    choose(&u,NEW_SONG);
    assert(u.menu==CONFIRM_NEW);
    press(&u,EDIT);
    for (int i=0; i<16; i++) if (i/4!=2)
        for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
            int note=u.song.phrase[i][j][k].note;
            if (note>=0) assert(snap_note(&u.song,note)==note);
        }
    assert(u.screen==HOME && !u.playing && u.song.bpm==113 && u.song.root==51 && u.song.scale==PHRYGIAN);
    assert(u.song.source[0].param[SOURCE_TYPE]==BUTTERFLY && u.song.source[1].param[SOURCE_TYPE]==TUMBLER);
    press(&u,START);
    float peak=play_blocks(&u,&e,375);
    assert(e.playing && peak>0.05f);
    printf("New song, first 2s peak %.4f\n",peak);
    choose(&u,SOUND); u.sound_row=PRESET;
    press(&u,UP);
    assert(u.sound_row==CATEGORY);
    choose(&u,SOURCE); tool_field(&u,DENSITY);
    for (int i=0; i<5; i++) chord(&u,EDIT,RIGHT);

    assert(u.song.source[0].param[DENSITY]==57);
    press(&u,CLEAR);
    assert(u.screen==HOME && !e.bus.active.flags);
    saved=u.song;
    choose(&u,RANDOMISE);
    assert(u.song.seed!=saved.seed && u.song.root==saved.root && u.song.scale==saved.scale);
    assert(memcmp(&saved.instrument[0],&u.song.instrument[0],sizeof(Instrument)));
    assert(memcmp(&saved.instrument[1],&u.song.instrument[1],sizeof(Instrument)));
    assert(!memcmp(&saved.instrument[2],&u.song.instrument[2],sizeof(Instrument)));
    assert(saved.send[2][1]!=u.song.send[2][1]);
    play_blocks(&u,&e,1);
    assert(e.song.seed==u.song.seed);
    for (int t=4; t<TRACKS; t++) {
        assert(!u.song.source[t].param[SOURCE_TYPE] && u.song.order[0][t]==EMPTY);
        int id=simple_patch(&u.song,t);
        assert(id==simple_patch(&saved,t) && !memcmp(&saved.instrument[id],&u.song.instrument[id],sizeof(Instrument)));
    }
    assert(u.song.enabled==15);
    press(&u,DOWN);
    for (int t=4; t<TRACKS; t++) {
        assert(u.add_tile);
        press(&u,EDIT);
        assert(!u.add_tile && u.track==t && track_enabled(&u.song,t));
        assert(!strcmp(preset_name(&u.song.instrument[simple_patch(&u.song,t)]),"Soft keys"));
        assert(u.picker && !u.pick);
        if (t==4) capture(&u,surface,renderer,"../picker-add.bmp");
        press(&u,CLEAR);
        press(&u,RIGHT);
    }
    assert(u.song.enabled==TRACK_MASK && u.track==7 && !u.add_tile);
    press(&u,UP);
    for (int i=0; i<3; i++) press(&u,LEFT);
    play_blocks(&u,&e,1);
    for (int t=0; t<4; t++) {
        assert(u.track==t);
        press(&u,DOWN); assert(u.track==t+4);
        press(&u,UP); assert(u.track==t);
        press(&u,RIGHT);
    }
    press(&u,DOWN); assert(u.track==7);
    press(&u,RIGHT); assert(u.track==7);
    press(&u,EDIT);
    press(&u,LEFT); press(&u,LEFT); press(&u,LEFT);
    assert(u.track==4);
    press(&u,AUDITION); press(&u,RIGHT); press(&u,EDIT);
    press(&u,RIGHT); press(&u,AUDITION); press(&u,DOWN); press(&u,LEFT); press(&u,EDIT);
    choose(&u,SOUND); u.sound_row=PRESET; press(&u,RIGHT); press(&u,CLEAR);
    play_blocks(&u,&e,1);
    saved=u.song;
    choose(&u,RANDOMISE);
    for (int t=4; t<=5; t++) {
        int id=simple_patch(&u.song,t);
        assert(memcmp(&saved.instrument[id],&u.song.instrument[id],sizeof(Instrument)));
    }
    play_blocks(&u,&e,725);
    assert(u.live.scene[4].type==BUTTERFLY && u.count[4] && u.live.scene[5].count==1);
    assert(u.live.fx.mute==128);
    // Simulated callback timings exercise the same smoother as SDL.
    callback_load(&q,0.50*256/RATE,256);
    assert(q.cpu==1.5625f);
    for (int i=0; i<170; i++) callback_load(&q,0.48*256/RATE,256);
    play_blocks(&u,&e,1);
    assert(u.live.cpu>47 && u.live.cpu<48);
    u.p95=3.2f;
    u.message_until=0;
    capture(&u,surface,renderer,"../eight.bmp");
    press(&u,RIGHT); press(&u,RIGHT);
    saved=u.song;
    choose(&u,SEQUENCE);
    assert(u.screen==SEQUENCE && u.track==7);
    for (int i=0; i<170; i++) callback_load(&q,0.84*256/RATE,256);
    play_blocks(&u,&e,1);
    assert(u.live.cpu>83 && u.live.cpu<84);
    capture(&u,surface,renderer,"../eight-song.bmp");
    choose(&u,BUS);
    chord(&u,AUDITION,NAV);
    play_blocks(&u,&e,28);
    assert(u.live.fx.solo==128 && u.live.fx.mute==128);
    chord(&u,AUDITION,START);
    play_blocks(&u,&e,28);
    assert(u.live.fx.solo==128 && !u.live.fx.mute);
    capture(&u,surface,renderer,"../eight-fx.bmp");
    chord(&u,AUDITION,NAV);
    // Exercise upper limits through the regular grid edit controls.
    for (int i=0; i<SEND_DELAY; i++) press(&u,DOWN);
    chord(&u,EDIT,RIGHT);
    assert(u.song.send[7][0]==1);
    chord(&u,EDIT,CLEAR);
    choose(&u,SOURCE);
    chord(&u,EDIT,UP);
    play_blocks(&u,&e,1);
    assert(e.generator[7].scene.type==BUTTERFLY);
    chord(&u,EDIT,CLEAR);
    choose(&u,MATRIX);
    for (int i=0; i<8; i++) chord(&u,EDIT,UP);
    chord(&u,EDIT,RIGHT);
    press(&u,RIGHT);
    play_blocks(&u,&e,1);
    for (int i=0; i<4; i++) chord(&u,EDIT,UP);
    play_blocks(&u,&e,1);
    assert(e.song.mod[0][FROM]==49 && e.song.mod[0][TARGET]==7);
    chord(&u,EDIT,CLEAR); press(&u,LEFT); chord(&u,EDIT,CLEAR);
    choose(&u,SEQUENCE);
    for (int t=7; t>0; t--) press(&u,LEFT);
    puts("Eight tiles, T5/T6 tools, T8 mute/solo, randomise and callback load passed");
    assert(u.playing && !memcmp(&saved,&u.song,sizeof saved));
    press(&u,MENU);
    capture(&u,surface,renderer,"../advanced-menu.bmp");
    press(&u,CLEAR);
    press(&u,R); assert(u.screen==CHAIN);
    press(&u,L); assert(u.screen==SEQUENCE);
    press(&u,START); play_blocks(&u,&e,1);
    ui_finish(&u);
    ui_init(&u,&q,&bank,&saved);
    settings_save(&u);
    assert(u.screen==HOME && !access("settings.cfg",F_OK) && access("settings.cfg.tmp",F_OK));
    choose(&u,HOME);
    assert(!memcmp(&saved,&u.song,sizeof saved));
    history_free(&u.history);
    ui_init(&u,&q,&bank,&saved);
    assert(u.screen==HOME);
    choose(&u,SAVE_SONG);
    press(&u,RIGHT); press(&u,EDIT); press(&u,EDIT);
    assert(!access("songs/02.tfly",F_OK));
    press(&u,AUDITION); press(&u,RIGHT); press(&u,EDIT);
    choose(&u,LOAD_SONG);
    press(&u,RIGHT); press(&u,RIGHT); press(&u,EDIT); press(&u,EDIT);
    assert(!memcmp(&saved,&u.song,sizeof saved));
    choose(&u,SONG);
    u.message_until=0;
    capture(&u,surface,renderer,"../simple-song.bmp");
    choose(&u,EXPORT_WAV);
    assert(u.screen==EXPORT);
    u.song.output[CENTISECONDS]=300;
    chord(&u,EDIT,UP); press(&u,DOWN); press(&u,DOWN); chord(&u,EDIT,RIGHT);

    assert(u.song.output[CENTISECONDS]==301);
    press(&u,START);
    assert(u.job.pending && u.job.plan.score && u.job.plan.frames==144480);
    play_blocks(&u,&e,1);
    Uint32 until=SDL_GetTicks()+10000;
    while (u.job.pending && !SDL_TICKS_PASSED(SDL_GetTicks(),until)) { ui_update(&u); SDL_Delay(1); }
    assert(!u.job.pending && atomic_load(&u.job.progress)==100);
    remove(u.job.path);
    choose(&u,SETUP);
    assert(u.picker==SETUP_PICKER && !u.setup && !u.menu);
    capture(&u,surface,renderer,"../setup-choice.bmp");
    press(&u,EDIT);
    assert(u.picker==BUTTON_CONFIRM && !u.setup);
    capture(&u,surface,renderer,"../button-confirm.bmp");
    press(&u,CLEAR);
    assert(u.picker==SETUP_PICKER && !u.setup);
    press(&u,UP); press(&u,EDIT);
    assert(u.menu==PAGES && !u.picker && !u.setup);
    capture(&u,surface,renderer,"../setup-menu.bmp");
    press(&u,HELP);
    assert(u.help && u.controls_help);
    capture(&u,surface,renderer,"../simple-help.bmp");
    press(&u,LEFT);
    assert(u.help && !u.controls_help);
    capture(&u,surface,renderer,"../setup-help.bmp");

    press(&u,CLEAR);
    assert(u.menu==PAGES);
    press(&u,EDIT); press(&u,CLEAR);
    assert(u.menu==PAGES && !u.setup);
    press(&u,EDIT); press(&u,EDIT);
    button(&u,EDIT,true);
    assert(u.setup && !u.picker);
    button(&u,EDIT,false);
    u.setup=false;
    button(&u,MENU,true);
    ui_update(&u);
    assert(!u.quit);
    SDL_Delay(1500);
    ui_update(&u);
    assert(!u.quit && u.deck.prompt==ASK_QUIT);
    capture(&u,surface,renderer,"../quit.bmp");
    button(&u,MENU,false); press(&u,CLEAR);
    assert(!u.quit && !u.deck.prompt);
    button(&u,NAV,true); button(&u,START,true);
    u.exit_since=SDL_GetTicks()-1500;
    ui_update(&u);
    assert(!u.quit && u.deck.prompt==ASK_QUIT);
    assert(!(atomic_load(&q.controls)&(THROW<<3)));
    button(&u,NAV,false); button(&u,START,false); press(&u,EDIT);
    assert(u.quit && !u.menu);
    ui_finish(&u);
    remove("settings.cfg");
    remove("songs/02.tfly");
    assert(chdir("../..")==0);
    bank_free(&bank);
    puts("PLAY, SOUND and SONG, shoulders, live FX, menu, randomise, restart, save/load, score and quit passed");
}

static void track_test(SDL_Surface *surface, SDL_Renderer *renderer) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song demo;
    Bank bank={0};
    char error[96];
    assert(song_load(&demo,"app/songs/demo.tfly",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    engine_init(&e,&demo,&bank);
    ui_init(&u,&q,&bank,&demo);
    int tiles[TRACKS];
    assert(simple_tiles(&demo,tiles)==4 && tiles[3]==EMPTY && demo.enabled==7);
    portable_test(&u,&e,surface,renderer);
    press(&u,START);
    assert(play_blocks(&u,&e,TRAIL)>0.01f);
    capture(&u,surface,renderer,"../three.bmp");
    press(&u,DOWN);
    assert(!u.track && !u.add_tile);
    press(&u,RIGHT);
    choose(&u,REMOVE_TRACK);
    assert(u.menu==CONFIRM_REMOVE);
    capture(&u,surface,renderer,"../remove.bmp");
    press(&u,CLEAR);
    assert(!u.menu && !u.held[CLEAR] && !memcmp(&demo,&u.song,sizeof demo));
    press(&u,EDIT);
    play_blocks(&u,&e,32);
    assert(u.live.fx.mute==2 && !u.count[1] && !u.meter[1]);
    capture(&u,surface,renderer,"../muted.bmp");
    choose(&u,REMOVE_TRACK);
    press(&u,EDIT);
    play_blocks(&u,&e,2);
    assert(u.playing && e.song.enabled==5 && !u.mute && u.track==2 && !e.generator[1].rng);
    press(&u,LEFT);
    assert(!u.track);
    press(&u,RIGHT);
    assert(u.track==2);
    press(&u,RIGHT);
    press(&u,RIGHT);
    assert(u.add_tile);
    press(&u,AUDITION);
    press(&u,HELP); assert(u.help); press(&u,CLEAR);
    assert(u.screen==HOME && u.add_tile);
    choose(&u,REMOVE_TRACK);
    assert(!u.menu && u.song.enabled==5);
    press(&u,EDIT);
    assert(!u.add_tile && u.track==1 && !memcmp(&demo,&u.song,sizeof demo));
    assert(u.picker && u.pick==1);
    press(&u,CLEAR);
    play_blocks(&u,&e,32);
    assert(e.generator[1].scene.type==BUTTERFLY && u.count[1]);

    press(&u,START);
    choose(&u,SEQUENCE);
    assert(u.screen==SEQUENCE);
    press(&u,RIGHT); press(&u,RIGHT);
    assert(u.track==3);
    play_blocks(&u,&e,1);
    capture(&u,surface,renderer,"../off-song.bmp");
    choose(&u,KEYS_MODE);
    assert(!u.keys);
    assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,64,127}));
    play_blocks(&u,&e,1);
    assert(!e.live_count);
    choose(&u,BUS);
    chord(&u,AUDITION,NAV);
    chord(&u,AUDITION,START);
    assert(!u.solo && !u.mute);
    choose(&u,SOURCE);
    press(&u,DOWN);
    assert(u.cursor[SOURCE]==TRACK_ROW);
    chord(&u,EDIT,RIGHT);
    play_blocks(&u,&e,1);
    assert(e.song.enabled==15);
    chord(&u,EDIT,LEFT);
    play_blocks(&u,&e,1);
    assert(e.song.enabled==7);
    u.message_until=0;
    capture(&u,surface,renderer,"../off-source.bmp");
    choose(&u,SEQUENCE);
    chord(&u,EDIT,RIGHT);
    chord(&u,NAV,RIGHT);
    chord(&u,EDIT,RIGHT);
    chord(&u,NAV,RIGHT);
    assert(u.screen==PHRASE && u.song.enabled==7);
    press(&u,DOWN);
    assert(selected_step(&u)->note==EMPTY);
    chord(&u,EDIT,RIGHT);
    assert(u.song.enabled==15 && selected_step(&u)->note==60);
    choose(&u,HOME);
    choose(&u,REMOVE_TRACK); press(&u,EDIT);
    assert(u.track==0 && u.song.enabled==7);
    choose(&u,RANDOMISE);
    assert(!memcmp(&u.song.source[3],&demo.source[3],sizeof(Source)));
    assert(!memcmp(&u.song.instrument[0],&demo.instrument[0],sizeof(Instrument)));
    for (int i=0; i<3; i++) press(&u,RIGHT);
    assert(u.add_tile);
    press(&u,EDIT);
    assert(u.track==3 && u.song.enabled==15 && selected_step(&u)->note==60);
    assert(u.picker && !u.pick);
    press(&u,EDIT);
    play_blocks(&u,&e,1);
    for (int n=0; n<3; n++) {
        choose(&u,REMOVE_TRACK);
        assert(u.menu==CONFIRM_REMOVE);
        press(&u,EDIT);
    }
    assert(u.song.enabled==4 && u.track==2);
    choose(&u,REMOVE_TRACK);
    assert(!u.menu && u.song.enabled==4);

    choose(&u,SOURCE);
    press(&u,DOWN);
    chord(&u,EDIT,LEFT);
    assert(u.song.enabled==4);
    press(&u,LEFT);
    choose(&u,HOME);
    assert(u.track==2 && !u.add_tile);
    play_blocks(&u,&e,1);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    bank_free(&bank);
    puts("Demo tiles, removal, cancellation, last track, sparse navigation, restore, OFF and note enable passed");
}

static void picker_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e, ref;
    static UI u;
    Song song;
    Bank bank={0};
    char error[96];
    assert(song_load(&song,"tests/fixtures/owner-4tools.tfly",error,sizeof error));
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    int *p=song.source[0].param;
    p[COHESION]=73;
    p[N_BALLS]=6;
    p[DENSITY]=84;
    p[R_HITS]=7;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    button(&u,L,true); press(&u,UP);
    button(&u,CLEAR,true); button(&u,NAV,true);
    assert(atomic_load(&q.controls));
    press(&u,AUDITION);
    assert(u.picker && u.pick==9 && !atomic_load(&q.controls));
    button(&u,L,false); button(&u,CLEAR,false); button(&u,NAV,false);
    press(&u,L); press(&u,R);
    assert(u.picker && !u.screen && !atomic_load(&q.controls));
    press(&u,L); assert(u.pick==1);
    press(&u,R); assert(u.pick==9);
    press(&u,LEFT); press(&u,LEFT); assert(u.pick==7);
    press(&u,RIGHT); assert(u.pick==8);
    assert(!play_blocks(&u,&e,10) && !e.playing && !e.audition);
    press(&u,AUDITION);
    capture(&u,s,r,"../picker-off.bmp");
    // The stopped, preview-off animation stays inside the selected tile.
    SDL_Surface *still=SDL_ConvertSurface(s,s->format,0);
    assert(still);
    SDL_Delay(100);
    ui_draw(&u,r,u.live.position);
    int changed=0;
    for (int y=82; y<609; y++) for (int x=0; x<1024; x++) {
        Uint32 a=((Uint32 *)s->pixels)[y*(s->pitch/4)+x];
        Uint32 b=((Uint32 *)still->pixels)[y*(still->pitch/4)+x];
        if (a!=b) {
            assert(x>=22 && x<258 && y>=100 && y<334);
            changed++;
        }
    }
    assert(changed);
    SDL_FreeSurface(still);
    press(&u,MENU);
    assert(!u.picker && !u.menu && !u.quit && !memcmp(&u.song,&song,sizeof song));
    history_free(&u.history);
    ui_init(&u,&q,&bank,&song);
    assert(!u.prefs.preview && access("settings.cfg.tmp",F_OK));
    press(&u,START);
    engine_init(&ref,&song,&bank);
    engine_play(&ref,0,0,EMPTY);
    press(&u,AUDITION);
    float a[512], b[512];
    for (int i=0; i<160; i++) {
        if (!(i%20)) press(&u,i%40 ? LEFT : UP);
        render_block(&q,&e,a,256);
        ui_receive(&u);
        engine_render(&ref,b,256);
        assert(!e.audition && !memcmp(a,b,sizeof a));
    }
    press(&u,CLEAR);
    press(&u,AUDITION); press(&u,AUDITION);
    assert(u.prefs.preview);
    press(&u,DOWN); press(&u,LEFT); // Swarm -> Orrery
    assert(pick_order[u.pick]==ORRERY);
    ui_jam(&u);
    assert(u.writer);
    static int16_t recorded[210*512];
    for (int i=0; i<210; i++) {
        render_block(&q,&e,a,256);
        for (int j=0; j<512; j++) recorded[i*512+j]=(int16_t)(a[j]*32767);
        ui_receive(&u);
    }
    assert(e.audition && e.audition->serial && u.live.scene[0].type==ORRERY);
    capture(&u,s,r,"../picker.bmp");
    press(&u,CLEAR);
    play_blocks(&u,&e,2);
    assert(!u.picker && !e.audition && !memcmp(&u.song,&song,sizeof song) && !memcmp(&e.song,&song,sizeof song));
    ui_jam(&u);
    assert(!atomic_load(&q.jam.drops) && q.jam.frames==210*256);
    Sample jam={0};
    assert(sample_load(&jam,q.jam.path) && jam.frames==210*256 && jam.channels==2);
    assert(!memcmp(jam.pcm,recorded,sizeof recorded));
    free(jam.pcm);
    remove(q.jam.path);
    press(&u,AUDITION); press(&u,L); // Butterfly
    play_blocks(&u,&e,52);
    assert(e.audition && e.audition->generator[0].scene.type==BUTTERFLY);
    press(&u,AUDITION); play_blocks(&u,&e,2);
    assert(!e.audition && !u.prefs.preview);
    press(&u,AUDITION); play_blocks(&u,&e,2);
    assert(e.audition && u.prefs.preview);
    press(&u,MENU); play_blocks(&u,&e,1);
    assert(!u.picker && !u.menu && !e.audition && !memcmp(&song,&e.song,sizeof song));
    press(&u,AUDITION); press(&u,RIGHT); press(&u,RIGHT);
    assert(u.pick==11); press(&u,R); assert(pick_order[u.pick]==PINBALL);
    press(&u,DOWN); assert(pick_order[u.pick]==PLANT);
    press(&u,R); assert(pick_order[u.pick]==SEASHORE);
    press(&u,R); assert(u.pick==SOURCES-1); // The last page has two tiles
    press(&u,RIGHT); assert(u.pick==0);
    press(&u,L); assert(pick_order[u.pick]==THUNDERSTORM);
    press(&u,R); assert(u.pick==0);
    press(&u,CLEAR);
    choose(&u,REMOVE_TRACK);
    assert(!u.picker && u.menu==CONFIRM_REMOVE);
    press(&u,CLEAR);
    assert(!u.menu && !memcmp(&u.song,&song,sizeof song));
    choose(&u,REMOVE_TRACK); press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(!u.picker && !u.menu && u.track==1 && u.song.enabled==254 && !e.audition);
    press(&u,START); play_blocks(&u,&e,1);

    song.enabled=1;
    engine_init(&e,&song,&bank);
    history_free(&u.history);
    ui_init(&u,&q,&bank,&song);
    assert(u.prefs.preview);
    press(&u,AUDITION);
    press(&u,RIGHT); press(&u,RIGHT); assert(u.pick==11);
    press(&u,DOWN); assert(u.pick==15);
    press(&u,DOWN); assert(pick_order[u.pick]==PINBALL);
    press(&u,DOWN); assert(pick_order[u.pick]==PLANT);
    press(&u,DOWN); assert(pick_order[u.pick]==LIGHTNING);
    press(&u,DOWN); assert(pick_order[u.pick]==SEASHORE);
    press(&u,DOWN); assert(u.pick==3);
    press(&u,UP); assert(pick_order[u.pick]==SEASHORE);
    press(&u,DOWN); assert(u.pick==3);
    press(&u,EDIT); play_blocks(&u,&e,1);
    assert(!u.picker && !e.playing && e.song.source[0].param[SOURCE_TYPE]==TUMBLER);
    choose(&u,SOURCE); tool_field(&u,GRAVITY);
    chord(&u,EDIT,UP);
    press(&u,CLEAR);
    assert(u.song.source[0].param[GRAVITY]==p[GRAVITY]+50);
    u.cursor[SOURCE]=0;

    choose(&u,SOURCE);
    chord(&u,EDIT,RIGHT);
    assert(!u.picker && u.song.source[0].param[SOURCE_TYPE]==BUTTERFLY);
    press(&u,EDIT);
    assert(u.picker && u.pick==1);
    press(&u,R); assert(u.pick==9);
    capture(&u,s,r,"../picker-advanced.bmp");
    press(&u,EDIT);
    assert(!u.picker && u.screen==SOURCE);
    p[GRAVITY]+=50;
    assert(!memcmp(&u.song,&song,sizeof song));
    press(&u,EDIT); press(&u,UP); press(&u,CLEAR);
    assert(!u.picker && !memcmp(&u.song,&song,sizeof song));
    play_blocks(&u,&e,1);
    // Drain the 16-command queue on the way.
    for (int i=SWARM; i<SOURCES; i++) { chord(&u,EDIT,RIGHT); play_blocks(&u,&e,1); }
    assert(!u.picker && u.song.source[0].param[SOURCE_TYPE]==PHRASE_SOURCE);
    for (int i=SOURCES; i>LOOP; i--) { chord(&u,EDIT,LEFT); play_blocks(&u,&e,1); }
    assert(u.song.source[0].param[SOURCE_TYPE]==LOOP); chord(&u,EDIT,LEFT);
    assert(u.song.source[0].param[SOURCE_TYPE]==RINGS);
    play_blocks(&u,&e,1);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Picker controls, wrapping, preview off PCM, REC, remove, TOOL and persistence passed");
}

static void tuning_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    song_init(&song);
    song.root=60;
    song.order[0][0]=song.chain[0][0]=0;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);

    u.screen=SONG;
    u.song_row=SCALE_ROW;
    tap(&u,EDIT); tap(&u,AUDITION);
    assert(u.picker==TUNING_PICKER && u.pick==TET);
    tap(&u,L); assert(u.tunings.hz==432);
    tap(&u,L); tap(&u,LEFT); assert(u.tunings.hz==415);
    tap(&u,R); tap(&u,RIGHT); assert(u.tunings.hz==433);
    tap(&u,CLEAR);
    assert(u.picker==SCALE_PICKER && u.song.tuning.hz==440);
    tap(&u,AUDITION); tap(&u,L);
    for (int i=0; i<tuning_row(WERCKMEISTER); i++) tap(&u,DOWN);
    tap(&u,AUDITION);
    assert(u.tunings.reference==1);
    tap(&u,R); tap(&u,L);
    assert(u.tunings.hz==415);
    capture(&u,s,r,"../baroque-tuning.bmp");
    tap(&u,R);
    for (int i=0; i<4; i++) tap(&u,DOWN);
    capture(&u,s,r,"../tuning.bmp");
    tap(&u,START); tap(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(!u.picker && e.playing && e.song.tuning.id==RAST && e.song.tuning.hz==432);
    tap(&u,START); play_blocks(&u,&e,1);
    tap(&u,EDIT);
    capture(&u,s,r,"../tuning-scale.bmp");
    tap(&u,CLEAR);

    u.screen=PHRASE;
    chord(&u,EDIT,RIGHT); assert(selected_step(&u)->note==60);
    chord(&u,EDIT,RIGHT); assert(selected_step(&u)->note==61);
    chord(&u,EDIT,UP); assert(selected_step(&u)->note==68);
    capture(&u,s,r,"../tuning-phrase.bmp");
    play_blocks(&u,&e,1);
    u.screen=SOURCE;
    u.cursor[SOURCE]=SOURCE_SCALE_ROW;
    FILE *f=fopen("songs/good.scl","w");
    assert(f); fputs("Example\n3\n300.0\n3/2\n2/1\n",f); fclose(f);
    f=fopen("songs/bad.scl","w"); assert(f); fclose(f);
    tap(&u,EDIT); tap(&u,AUDITION); chord(&u,NAV,CLEAR);
    assert(u.tunings.hz==440 && u.pick==TET);
    tap(&u,UP); tap(&u,UP); tap(&u,EDIT);
    assert(u.picker==TUNING_PICKER && u.song.tuning.id==RAST);
    tap(&u,DOWN);
    capture(&u,s,r,"../tuning-scala.bmp");
    tap(&u,EDIT);
    assert(u.song.tuning.id==SCALA && u.song.tuning.n==3);
    remove("songs/good.scl"); remove("songs/bad.scl");
    assert(scene_add(&u.song,0)==0);
    u.screen=ARRANGE; u.picker=KEY_SCALE_PICKER;
    u.arrange_row=MODE_ROW;
    tap(&u,AUDITION); tap(&u,UP); tap(&u,R); tap(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(u.screen==ARRANGE && !u.picker && e.song.tuning.id==SCALA);
    assert(e.song.arrangement.scene[0].state.tuning.id==BOHLEN_PIERCE);
    assert(e.song.arrangement.scene[0].state.tuning.hz==442);
    assert(!chdir("../.."));
    puts("Tuning picker, A4, Scala import, degree entry and scene edit passed");
}

static void scale_picker_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e, ref;
    static UI u;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=1;
    song.root=60; song.scale=MAJOR; song.bpm=120;
    song.source[0].param[LOCK]=1;
    song.order[0][0]=song.chain[0][0]=0;
    for (int i=0; i<STEPS; i++) song.phrase[0][i][0]=make_step(63,0,85,NONE,0,0);
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    choose(&u,SONG);
    press(&u,DOWN); press(&u,DOWN);
    assert(u.song_row==SCALE_ROW);
    for (int i=1; i<=SCALES; i++) {
        press(&u,RIGHT);
        play_blocks(&u,&e,1);
        assert(e.song.scale==(MAJOR+i)%SCALES && u.song.scale==e.song.scale);
    }
    u.effect[0]=u.effect[1]=true;
    atomic_store(&q.controls,TAPE_STOP<<3);
    press(&u,EDIT);
    assert(u.picker==SCALE_PICKER && u.pick==MAJOR && !u.effect[0] && !u.effect[1] && !atomic_load(&q.controls));
    press(&u,UP); assert(u.pick==DIM_HALF_WHOLE);
    press(&u,DOWN); assert(u.pick==MAJOR);
    press(&u,LEFT); press(&u,LEFT); assert(u.pick==MINOR);
    press(&u,RIGHT); assert(u.pick==CHROMATIC);
    press(&u,DOWN); press(&u,DOWN); assert(u.pick==HARMONIC_MINOR);
    assert(!play_blocks(&u,&e,2) && !e.playing && !e.serial && e.song.scale==MAJOR);
    chord(&u,NAV,EDIT); // Off, including after starting transport inside the picker.
    press(&u,START);
    engine_init(&ref,&song,&bank);
    engine_play(&ref,0,0,EMPTY);
    float a[512], b[512];
    for (int i=0; i<20; i++) {
        if (i==1 || i==2) press(&u,i==1 ? RIGHT : LEFT);
        if (i==7) chord(&u,NAV,EDIT);
        render_block(&q,&e,a,256);
        engine_render(&ref,b,256);
        ui_receive(&u);
        assert(e.song.scale==(i<7 ? MAJOR : HARMONIC_MINOR) && u.song.scale==MAJOR);
        assert(e.voice[0][0].note==62 && !memcmp(a,b,sizeof a));
    }
    assert(enqueue(&q,(Command){.type=SYNC},&u.song));
    play_blocks(&u,&e,5);
    assert(e.frame==6400 && e.song.scale==HARMONIC_MINOR && e.voice[0][0].note==63);
    capture(&u,s,r,"../scale-simple.bmp");
    press(&u,CLEAR); play_blocks(&u,&e,24);
    assert(!u.picker && !q.preview_scale && e.frame==12544 && e.voice[0][0].note==62);
    assert(!memcmp(&song,&u.song,sizeof song) && !memcmp(&song,&e.song,sizeof song));
    press(&u,EDIT); press(&u,RIGHT); press(&u,START);
    assert(!play_blocks(&u,&e,1) && !e.playing && e.song.scale==MAJOR && !q.preview_scale);
    press(&u,START); play_blocks(&u,&e,1);
    assert(e.song.scale==MINOR);
    chord(&u,NAV,EDIT); play_blocks(&u,&e,1);
    assert(e.song.scale==MAJOR && !u.prefs.preview);
    press(&u,MENU); play_blocks(&u,&e,1);
    assert(!u.picker && !u.menu && !u.quit && !memcmp(&song,&e.song,sizeof song));
    press(&u,START); play_blocks(&u,&e,1);
    history_free(&u.history);
    ui_init(&u,&q,&bank,&song);
    press(&u,AUDITION);
    assert(u.picker==SOURCE_PICKER && !u.prefs.preview);
    press(&u,AUDITION); press(&u,CLEAR);
    choose(&u,SONG);
    press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
    press(&u,DOWN); press(&u,RIGHT);
    assert(u.pick==MIXOLYDIAN && u.prefs.preview);
    press(&u,EDIT); play_blocks(&u,&e,1);
    assert(!u.picker && u.song.scale==MIXOLYDIAN && e.song.scale==MIXOLYDIAN && !e.playing);
    capture(&u,s,r,"../scale-song.bmp");
    press(&u,UP);
    for (int i=0; i<7; i++) press(&u,RIGHT);
    press(&u,DOWN); press(&u,EDIT); press(&u,DOWN); press(&u,LEFT);
    assert(u.song.root==67 && u.pick==MELODIC_MINOR);
    capture(&u,s,r,"../scale-root.bmp");
    press(&u,CLEAR); play_blocks(&u,&e,1);
    choose(&u,SOURCE);
    for (int i=0; i<SOURCE_SCALE_ROW; i++) press(&u,DOWN);
    for (int i=1; i<=SCALES; i++) {
        press(&u,LEFT); play_blocks(&u,&e,1);
        assert(u.song.scale==(MIXOLYDIAN+SCALES-i)%SCALES && u.track==0 && u.song.scale==e.song.scale);
    }
    chord(&u,EDIT,RIGHT); assert(!u.picker && u.song.scale==LOCRIAN);
    press(&u,START); press(&u,EDIT); press(&u,DOWN);
    play_blocks(&u,&e,4);
    assert(u.picker==SCALE_PICKER && e.song.scale==PHRYGIAN_DOMINANT);
    capture(&u,s,r,"../scale-advanced.bmp");
    press(&u,MENU); play_blocks(&u,&e,1);
    assert(!u.picker && !u.menu && !u.quit && u.song.scale==LOCRIAN && e.song.scale==LOCRIAN);
    press(&u,EDIT); press(&u,DOWN); press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(!u.picker && u.song.scale==PHRYGIAN_DOMINANT && e.song.scale==u.song.scale && !q.preview_scale);
    press(&u,EDIT); chord(&u,NAV,EDIT); press(&u,RIGHT);
    play_blocks(&u,&e,1);
    assert(!u.prefs.preview && e.song.scale==PHRYGIAN_DOMINANT);
    press(&u,EDIT); play_blocks(&u,&e,1);
    assert(!u.picker && u.song.scale==HARMONIC_MINOR && e.song.scale==u.song.scale);
    press(&u,START); play_blocks(&u,&e,1);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Scale cycling, wrap, FX release, shared preview, silent stop, continuous PCM, next note, cancel and commit passed");
}

// Cross a real bar boundary. Check the editor and the audio-owned copy
// independently, including every inactive source and instrument slot.
static void scene_restart(UI *u, Engine *e) {
    SceneState expected={0}, got={0};
    scene_capture(&expected,&u->song);
    unsigned revision=e->revision;
    for (int i=0; i<600 && revision==e->revision; i++) play_blocks(u,e,1);
    assert(e->playing && e->revision==revision+1 && e->letter==0);
    scene_capture(&got,&e->song);
    assert(!memcmp(&got,&expected,sizeof got));
    scene_capture(&got,&u->song);
    assert(!memcmp(&got,&expected,sizeof got));
}

static void scene_edit_test(SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song, loaded;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    assert(sample_load(&bank.slot[0],"../../app/samples/00.wav"));
    song_init(&song);
    simple_new(&song);
    song.seed=42;
    song.bpm=240;
    song.pads[0][0]=1;
    song.pad_count[0]=1;
    assert(!scene_add(&song,0));
    song.arrangement.scene[0].bars=1;
    song.arrangement.scene[0].transpose=3;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    Arrangement *a=&u.song.arrangement;
    SongScene *c=a->scene;
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(u.song.root==song.root+3 && e.original.root==song.root);
    choose(&u,SOUND); u.sound_row=PRESET;
    u.sound_row=LEVEL_ROW;
    press(&u,RIGHT);
    assert(c->state.volume[0]==85 && !c->sounds && u.notified==1);
    capture(&u,s,r,"../scene-saved.bmp");
    u.saved_until=0;
    u.sound_row=SPACE; press(&u,RIGHT);
    u.sound_row=ECHO; press(&u,RIGHT);
    assert(!u.saved_until && !c->sounds && u.song.send[0][0]==5 && u.song.send[0][1]==17);
    scene_restart(&u,&e);

    u.sound_row=PRESET;
    press(&u,EDIT); press(&u,RIGHT); press(&u,DOWN);
    capture(&u,s,r,"../scene-preset.bmp");
    press(&u,EDIT);
    assert(!u.picker && c->sounds && !u.song.pad_count[0] && !u.song.pads[0][0]);
    int id=simple_patch(&u.song,0);
    assert(memcmp(&u.song.instrument[id],&song.instrument[0],sizeof(Instrument)));
    scene_restart(&u,&e);
    u.sound_row=TONE_ROW;
    int *p=u.song.instrument[id].param, filter=p[FILTER_TYPE], hz=p[CUTOFF];
    press(&u,LEFT); press(&u,EDIT); press(&u,RIGHT); press(&u,CLEAR);
    assert(p[FILTER_TYPE]!=filter && p[CUTOFF]!=hz);
    choose(&u,SOURCE); u.cursor[SOURCE]=source_rows(BUTTERFLY)+HARMONY_ROW;
    chord(&u,EDIT,RIGHT);

    assert(u.song.harmony[0].harmony==THIRD);
    u.cursor[SOURCE]=source_rows(BUTTERFLY)+HARMONY_ROWS;
    press(&u,EDIT); press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT);
    assert(u.song.arpeg[0].mode==ARPEG_UP && u.song.arpeg[0].input==ARPEG_HARMONY);
    press(&u,CLEAR);
    scene_restart(&u,&e);

    choose(&u,SONG);
    press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT);
    assert(u.song.bpm==241 && c->state.root==song.root+1 && c->transpose==3);
    press(&u,DOWN); press(&u,EDIT); press(&u,RIGHT); press(&u,EDIT);
    assert(u.song.scale==MAJOR);
    press(&u,EDIT); press(&u,AUDITION); press(&u,L); press(&u,EDIT);
    assert(u.song.tuning.hz==432);
    press(&u,DOWN); press(&u,EDIT); press(&u,AUDITION); press(&u,EDIT); press(&u,CLEAR);
    assert(u.song.progression.count);
    scene_restart(&u,&e);
    u.song_row=RHYTHM_ROW;
    press(&u,EDIT); press(&u,RIGHT);
    u.pick=SWING_ROW; press(&u,RIGHT);
    u.pick=RATE_ROW; press(&u,RIGHT); press(&u,CLEAR);
    assert(u.song.rhythm.meter && u.song.rhythm.swing && u.song.feel[0].speed);
    scene_restart(&u,&e);
    choose(&u,HOME);
    press(&u,AUDITION); press(&u,RIGHT); press(&u,EDIT);
    assert(u.song.source[0].param[SOURCE_TYPE]==DOUBLE_PENDULUM);
    u.track=1;
    u.sampler.panel=USE_PANEL;
    u.sampler.slot=0;
    u.sampler.mode=SLICE_KEYS;
    library_action(&u,EDIT);
    assert(u.song.instrument[simple_patch(&u.song,1)].slices.count>=2);

    u.screen=SOURCE;
    u.cursor[SOURCE]=6;
    chord(&u,EDIT,RIGHT);
    assert(u.song.seed==43);
    u.track=3;
    u.cursor[SOURCE]=TRACK_ROW;
    chord(&u,EDIT,LEFT);
    assert(u.song.enabled==7);
    u.screen=BUS;
    u.cursor[BUS]=FEEDBACK; chord(&u,EDIT,RIGHT);
    u.cursor[BUS]=FX_BASE+WARMTH; chord(&u,EDIT,RIGHT);
    assert(u.song.bus[FEEDBACK]!=song.bus[FEEDBACK] && u.song.fx[WARMTH]);
    scene_restart(&u,&e);
    assert(e.song.fx[WARMTH] && e.song.bus[FEEDBACK]==u.song.bus[FEEDBACK]);
    capture(&u,s,r,"../scene-fx.bmp");

    // A note undo after a mix edit must leave the scene and FX intact.
    q.take=(NoteTake){.track=2,.count=1,.note={{0,TICK_UNITS,60,2,90}}};
    atomic_store(&q.notes_ready,1);
    ui_receive(&u);
    assert(u.undo.after);
    u.track=0; u.cursor[BUS]=SEND_DELAY; chord(&u,EDIT,RIGHT);
    int send=u.song.send[0][0];
    ui_undo(&u);
    assert(!u.undo.after && c->state.send[0][0]==send && send==6);
    scene_restart(&u,&e);
    u.screen=SEQUENCE;
    u.file=15;
    u.save_slot=15; choose(&u,SAVE_SONG); press(&u,EDIT); press(&u,EDIT);
    char error[96];
    assert(song_load(&loaded,"songs/15.tfly",error,sizeof error));
    assert(loaded.root==song.root && loaded.seed==42 && loaded.pad_count[0]==1);
    assert(loaded.arrangement.scene[0].state.seed==43 && loaded.arrangement.loop);
    remove("songs/15.tfly");

    choose(&u,SONG);

    u.message_until=0;
    capture(&u,s,r,"../scene-loop.bmp");

    // A repeat already published to the UI must not undo a late edit.
    float audio[512];
    unsigned rev=e.revision;
    for (int i=0; i<400 && rev==e.revision; i++) engine_render(&e,audio,256);
    assert(rev+1==e.revision);
    publish(&q,&e);
    u.song_row=TEMPO_ROW; press(&u,RIGHT);
    ui_receive(&u);
    play_blocks(&u,&e,1);
    assert(e.song.bpm==242 && u.song.bpm==242);
    choose(&u,ARRANGE); press(&u,UP);

    assert(u.arrange_row==CLEAR_ROW);
    capture(&u,s,r,"../scene-clear-row.bmp");
    press(&u,EDIT); assert(u.menu==CONFIRM_CLEAR);
    capture(&u,s,r,"../scene-clear-editor.bmp");
    press(&u,CLEAR); assert(!u.menu && a->length && u.screen==ARRANGE && !u.picker);
    press(&u,UP); press(&u,UP); press(&u,EDIT);
    assert(!a->loop);
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    capture(&u,s,r,"../scene-ends.bmp");
    play_blocks(&u,&e,400);
    assert(u.song_end && !u.playing && e.finished);
    capture(&u,s,r,"../scene-end.bmp");
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(!u.song_end && e.playing && e.arranged && e.song.bpm==242);
    choose(&u,ARRANGE); press(&u,UP); press(&u,EDIT); assert(u.menu==CONFIRM_CLEAR);
    capture(&u,s,r,"../scene-clear-song.bmp");
    press(&u,CLEAR); assert(!u.menu && a->length && !u.picker);
    press(&u,EDIT); press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(!a->length && !e.arranged && e.playing && !u.in_scene && !e.song.arrangement.length);
    assert(e.song.seed==43 && e.song.root==song.root+4 && e.song.send[0][0]==6);
    assert(!memcmp(&e.song,&u.song,sizeof(Song)));
    press(&u,START); play_blocks(&u,&e,1);
    press(&u,AUDITION);
    assert(a->loop);
    press(&u,UP); press(&u,EDIT); press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(!a->length && !u.playing && !e.playing && e.song.seed==43);
    // Capture during playback, then reproduce the owner's four-bar stop.
    u.song.bpm=102;
    u.song.rhythm=(Rhythm){0};
    ui_sync(&u);
    choose(&u,ARRANGE);
    press(&u,START); play_blocks(&u,&e,1);
    press(&u,AUDITION);
    assert(a->loop && c->bars==4);
    press(&u,UP); press(&u,UP); press(&u,UP); press(&u,RIGHT);
    press(&u,CLEAR); press(&u,CLEAR);
    u.message_until=0;
    play_blocks(&u,&e,1);
    assert(!a->loop && !e.arranged && e.queued==0);
    for (int i=0; i<1800 && (!e.arranged || u.live.bar<2); i++) play_blocks(&u,&e,1);
    assert(e.arranged && u.live.bar==2 && u.playing);
    capture(&u,s,r,"../scene-last-two.bmp");
    for (int i=0; i<600 && u.live.bar<3; i++) play_blocks(&u,&e,1);
    assert(u.live.bar==3 && u.playing);
    capture(&u,s,r,"../scene-last-bar.bmp");
    play_blocks(&u,&e,500);
    assert(!u.playing && u.song_end);
    capture(&u,s,r,"../scene-play-end.bmp");
    ui_finish(&u);
    bank_free(&bank);
    assert(!chdir("../.."));
    puts("Scene edits, repeat race, note undo, file save, end warning, replay and clear passed");
}

static void scene_cursor_test(SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.bpm=240;
    song.enabled=3;
    song.source[0].param[PATCH_ID]=4;
    song.instrument[4].param[TYPE]=SAW;
    assert(!scene_add(&song,0));
    song.arrangement.scene[0].bars=song.arrangement.scene[0].sounds=1;
    song.source[0].param[PATCH_ID]=2;
    song.volume[0]=55;
    assert(scene_add(&song,0)==1);
    song.arrangement.scene[1].bars=1;
    song.volume[0]=10;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    SongScene *a=u.song.arrangement.scene, *b=a+1;
    assert(u.song.volume[0]==80 && u.song.source[0].param[PATCH_ID]==4);
    choose(&u,ARRANGE); press(&u,RIGHT); press(&u,CLEAR);

    assert(u.letter==1 && u.song.volume[0]==55 && u.song.source[0].param[PATCH_ID]==4);
    choose(&u,SOUND);
    u.sound_row=LEVEL_ROW;
    press(&u,RIGHT);
    assert(u.notified==2 && b->state.volume[0]==60 && !b->sounds && a->state.volume[0]==80);
    u.sound_row=TONE_ROW;
    press(&u,LEFT);
    assert(b->sounds && b->state.source[0].param[PATCH_ID]==4);
    int cutoff=b->state.instrument[4].param[CUTOFF];
    assert(cutoff!=a->state.instrument[4].param[CUTOFF]);
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(u.letter==0 && u.block==1 && e.original.volume[0]==10);

    // Audio has reached B but the player still sees A. Publish the edit
    // against A and check that B's distinct mix remains live.
    float audio[512];
    for (int i=0; i<400 && !e.slot; i++) engine_render(&e,audio,256);
    assert(e.slot==1);
    publish(&q,&e);
    u.sound_row=LEVEL_ROW;
    press(&u,LEFT);
    assert(u.notified==3 && a->state.volume[0]==75);
    play_blocks(&u,&e,1);
    assert(u.letter==1 && e.song.volume[0]==60 && u.song.volume[0]==60);
    assert(e.song.instrument[4].param[CUTOFF]==cutoff);
    play_blocks(&u,&e,188);
    assert(u.letter==0 && e.song.volume[0]==75 && u.song.volume[0]==75);
    press(&u,START); play_blocks(&u,&e,1);
    assert(u.letter==1 && u.song.volume[0]==60 && e.song.volume[0]==60);
    choose(&u,ARRANGE);
    u.saved_until=0;
    capture(&u,s,r,"../scene-stopped.bmp");

    // A full return ring may skip the final visual frame. A following
    // SYNC can also finish the tail before the UI gets another frame.
    press(&u,UP); press(&u,UP); press(&u,UP); press(&u,RIGHT); press(&u,CLEAR);
    assert(!u.song.arrangement.loop);
    press(&u,START); play_blocks(&u,&e,189);
    assert(e.letter==1);
    for (int i=0; i<200; i++) render_block(&q,&e,audio,256);
    assert(e.finished && q.pending_end);
    choose(&u,SONG); u.song_row=TEMPO_ROW;
    press(&u,RIGHT); process_commands(&q,&e);
    assert(!e.finished);
    ui_receive(&u); play_blocks(&u,&e,1);
    assert(u.song_end && !u.playing && u.letter==1 && b->state.bpm==241);
    ui_finish(&u);
    assert(u.song.volume[0]==10 && u.song.source[0].param[PATCH_ID]==2);
    assert(!chdir("../.."));
    puts("Stopped cursor, inherited sounds, late edit across letters and delayed end passed");
}

static void arrangement_test(SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    simple_new(&song);
    assert(sample_load(&bank.slot[0],"../../app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"../../app/samples/01.wav"));
    song.bpm=240;
    song.rhythm=(Rhythm){SEVEN_EIGHT,1,32,1,5,6,7,0};
    song.feel[0]=(Feel){TRIPLET_RATE,12,5,6};
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    press(&u,EDIT);
    choose(&u,SONG);
    capture(&u,s,r,"../arrange-song.bmp");
    choose(&u,ARRANGE);

    assert(u.screen==ARRANGE && !u.picker);
    capture(&u,s,r,"../arrange-empty.bmp");
    press(&u,AUDITION);
    Arrangement *a=&u.song.arrangement;
    assert(a->loop && a->count==1 && a->scene[0].mute==1 && !a->scene[0].sounds);
    chord(&u,NAV,EDIT);
    assert(a->length==2 && u.block==1);
    press(&u,DOWN); press(&u,DOWN);
    for (int j=0; j<4; j++) press(&u,LEFT);
    assert(!a->scene[0].bars);
    press(&u,DOWN); press(&u,EDIT); press(&u,DOWN);
    assert(u.picker==TRANSITION_PICKER);
    capture(&u,s,r,"../arrange-exit.bmp");
    press(&u,EDIT);
    assert(a->scene[0].transition==SCENE_FADE);
    play_blocks(&u,&e,1);
    press(&u,CLEAR); press(&u,CLEAR);
    press(&u,START);
    play_blocks(&u,&e,2);
    assert(u.in_scene && u.playing && e.bus.active.mute==1);
    press(&u,EDIT);
    play_blocks(&u,&e,15);
    assert(!e.bus.active.mute && !a->scene[0].mute);
    press(&u,UP);
    assert(u.picker==LIVE_SCENE);
    press(&u,AUDITION);
    assert(a->count==2 && a->length==3 && !a->scene[1].mute);
    press(&u,CLEAR);
    choose(&u,ARRANGE);
    press(&u,DOWN); press(&u,EDIT);
    assert(u.picker==SCENE_PICKER);
    capture(&u,s,r,"../arrange-pick.bmp");
    press(&u,LEFT); press(&u,CLEAR);
    assert(a->order[2]==1);
    for (int i=1; i<LIFT_ROW; i++) press(&u,DOWN);
    press(&u,RIGHT); press(&u,RIGHT);
    press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
    assert(u.picker==KEY_SCALE_PICKER);
    press(&u,RIGHT);
    capture(&u,s,r,"../arrange-scale.bmp");
    press(&u,EDIT);
    press(&u,DOWN); press(&u,RIGHT);
    assert(a->scene[1].transpose==2 && a->scene[1].sounds && a->scene[1].state.scale==MAJOR);
    capture(&u,s,r,"../arrange.bmp");
    press(&u,CLEAR); press(&u,CLEAR);
    press(&u,UP); press(&u,RIGHT);
    assert(u.block==2);
    capture(&u,s,r,"../arrange-live.bmp");
    press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(e.queued==2 && !e.slot);
    capture(&u,s,r,"../arrange-play.bmp");
    play_blocks(&u,&e,165);
    assert(!u.mute && !e.bus.active.mute);
    assert(e.slot==2 && e.fade_units && u.song.scale==MAJOR && u.song.root==song.root+2);
    assert(u.song.feel[0].speed==TRIPLET_RATE && u.live.slot==2);
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(u.in_scene && u.letter==1 && u.song.root==song.root+2 && u.song.scale==MAJOR);
    choose(&u,ARRANGE);
    press(&u,EDIT);
    assert(u.song.scale==MAJOR && u.song.root==song.root+2);
    chord(&u,NAV,CLEAR);
    assert(a->length==2 && a->count==1);
    chord(&u,NAV,CLEAR);
    assert(a->length==1);
    press(&u,CLEAR);
    choose(&u,EXPORT_WAV); u.song.output[LENGTH_MODE]=WHOLE_SONG;
    u.cursor[EXPORT]=EXPORT_FIELDS;
    press(&u,RIGHT);
    assert(u.job.usb && !u.job.error && u.job.set.plan.music==42000);
    press(&u,LEFT);
    assert(!u.job.usb);
    press(&u,START);
    assert(u.job.pending && u.job.plan.arranged && u.job.plan.music==42000);
    play_blocks(&u,&e,1);
    ui_finish(&u);
    assert(atomic_load(&u.job.progress)==100);
    remove(u.job.path);
    assert(!chdir("../.."));
    bank_free(&bank);
    puts("Arrange and live scene pickers, capture, timeline, queue, edit, restore and whole export passed");
}

static void midi_ui_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.source[1].param[SOURCE_TYPE]=LOOP;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    choose(&u,SONG);
    press(&u,UP); press(&u,UP);
    assert(u.song_row==MIDI_OUT_ROW);
    capture(&u,s,r,"../simple-midi-row.bmp");
    press(&u,EDIT);
    assert(u.picker==MIDI_EDITOR && atomic_load(&u.midi.rescan));
    capture(&u,s,r,"../simple-midi.bmp");
    press(&u,HELP);
    assert(u.picker==MIDI_HELP);
    press(&u,CLEAR); press(&u,DOWN); press(&u,EDIT);
    assert(u.picker==PORT_PICKER);
    press(&u,CLEAR); press(&u,UP); press(&u,CLEAR);
    assert(!u.picker && u.screen==SONG && !u.song.midi[0].mode);
    choose(&u,SEQUENCE);
    u.ports=(MidiList){1,{{"Piano.0","midiC1D0",true,false}}};
    chord(&u,NAV,AUDITION);
    assert(u.picker==MIDI_EDITOR && !u.song.midi[0].mode);
    tap(&u,LEFT);
    tap(&u,DOWN);
    tap(&u,EDIT);
    assert(u.picker==PORT_PICKER);
    tap(&u,DOWN);
    capture(&u,s,r,"../midi-devices.bmp");
    tap(&u,EDIT);
    tap(&u,DOWN);
    tap(&u,EDIT);
    tap(&u,UP);
    assert(u.picker==CHANNEL_PICKER && u.pick==15);
    capture(&u,s,r,"../midi-channel.bmp");
    tap(&u,CLEAR);
    assert(u.song.midi[0].channel==1);
    tap(&u,RIGHT);
    tap(&u,DOWN);
    tap(&u,EDIT);
    assert(u.picker==PROGRAM_PICKER);
    for (int i=0; i<5; i++) tap(&u,DOWN);
    capture(&u,s,r,"../midi-program.bmp");
    tap(&u,EDIT);
    tap(&u,DOWN);
    tap(&u,LEFT);
    tap(&u,DOWN);
    tap(&u,EDIT);
    tap(&u,DOWN);
    assert(!atomic_load(&q.output.thru));
    tap(&u,EDIT);
    assert(atomic_load(&q.output.thru));
    tap(&u,LEFT);
    tap(&u,START);
    play_blocks(&u,&e,1);
    assert(e.playing && e.song.midi_clock && !atomic_load(&q.output.thru));
    const MidiRoute *a=e.song.midi;
    assert(a->channel==2 && a->program==5 && a->mode==OUT_BOTH && !strcmp(a->device,"Piano.0"));
    assert(midi_delay(&u)==-1);
    capture(&u,s,r,"../midi-out.bmp");
    tap(&u,HELP);
    capture(&u,s,r,"../midi-help.bmp");
    tap(&u,HELP);
    tap(&u,R);
    tap(&u,DOWN);
    tap(&u,RIGHT);
    assert(u.track==1 && !u.song.midi[1].mode && !midi_delay(&u));
    capture(&u,s,r,"../midi-loop.bmp");
    tap(&u,L);
    tap(&u,START);
    tap(&u,MENU);
    play_blocks(&u,&e,1);
    assert(!u.picker && !e.playing && !u.menu);
    memset(u.midi.delay,0,sizeof u.midi.delay);
    settings_load(&u);
    assert(midi_delay(&u)==-1);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("MIDI device, channel, GM picker, LOOP, delay preference, song clock and session Thru passed");
}

static void master_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=7;
    song.send[1][0]=50; song.send[1][1]=60;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);

    choose(&u,BUS);
    press(&u,EDIT);
    assert(u.picker==FX_PICKER && u.pick==1);
    press(&u,DOWN); press(&u,START); play_blocks(&u,&e,1);
    press(&u,MENU);
    assert(!u.picker && u.song.bus[DELAY_TIME]==1);
    chord(&u,EDIT,RIGHT);
    assert(!u.picker && u.song.bus[DELAY_TIME]==2);
    press(&u,EDIT);
    for (int i=0; i<3; i++) press(&u,DOWN);
    capture(&u,s,r,"../fx-delay.bmp");
    press(&u,EDIT);
    assert(u.song.fx[DELAY_MODE]==D8T);
    press(&u,RIGHT);
    capture(&u,s,r,"../fx-mix.bmp");
    press(&u,HELP);
    capture(&u,s,r,"../fx-help.bmp");
    press(&u,CLEAR);
    for (int i=1; i<AMP_ROW; i++) {
        press(&u,DOWN);
        assert(u.cursor[BUS]==i);
        if (i<SPACE_ROW) continue;
        int k=i-FX_BASE;
        if (fx_list(i)) {
            press(&u,EDIT);
            assert(u.picker==FX_PICKER);
            press(&u,k==DUCK_KEY ? UP : DOWN);
            capture(&u,s,r,k==REVERB ? "../fx-reverb.bmp" : k==PUMP_KEY ? "../pump-key.bmp" : "../fx-key.bmp");
            press(&u,EDIT);
        } else chord(&u,EDIT,k>=EQ_LOW || k==DUCK_MASK ? RIGHT : UP);
        play_blocks(&u,&e,1);
        assert(e.song.fx[k]==u.song.fx[k] && e.song.fx[k]!=default_fx[k]);
        if (k==HALL_DAMP) capture(&u,s,r,"../fx-space.bmp");
        if (k==COMP_AUTO) {
            for (int j=0; j<4; j++) note_on(&e,0,60,0,100);
            play_blocks(&u,&e,10);
            assert(u.live.reduction>0);
            capture(&u,s,r,"../compressor.bmp");
        }
        if (k==DUCK_MASK || k==PUMP_MASK) assert(e.song.fx[k]==2);
        if (k==PUMP_MASK) {
            press(&u,RIGHT); chord(&u,EDIT,RIGHT);
            assert(u.song.fx[k]==6);
            press(&u,LEFT);
        }
        if (k==PUMP_CURVE) capture(&u,s,r,"../sidechain.bmp");
    }
    assert(e.song.fx[REVERB]==HALL && e.song.fx[DUCK_KEY]==PULSE_KEY);
    for (int i=FX_FIELDS-1; i>DUCK_MASK; i--) press(&u,UP);
    capture(&u,s,r,"../fx-dynamics.bmp");
    chord(&u,NAV,CLEAR);
    assert(!u.song.fx[DUCK_MASK]);
    press(&u,START);
    play_blocks(&u,&e,1);

    choose(&u,SONG);
    u.song_row=PUMP_ROW;
    press(&u,EDIT);
    assert(!u.song.fx[PUMP_ON]);
    press(&u,EDIT); press(&u,RIGHT);
    assert(u.song.fx[PUMP_ON] && u.song.fx[PUMP_DEPTH]==56 && u.song.fx[PUMP_MASK]==6);
    press(&u,AUDITION); press(&u,RIGHT); press(&u,CLEAR);
    assert(!u.picker && u.song.fx[PUMP_KEY]==1);
    press(&u,DOWN); press(&u,EDIT);
    assert(u.picker==FX_PICKER && !u.pick);
    press(&u,DOWN); press(&u,DOWN);
    capture(&u,s,r,"../comp-presets.bmp");
    press(&u,EDIT);
    assert(compressor_preset(&u.song)==2);
    press(&u,RIGHT); assert(compressor_preset(&u.song)==3);
    press(&u,RIGHT); assert(!u.song.fx[COMP_ON]);
    press(&u,RIGHT); assert(compressor_preset(&u.song)==1);
    press(&u,UP);
    play_blocks(&u,&e,1);
    assert(!memcmp(e.song.fx,u.song.fx,sizeof e.song.fx));
    capture(&u,s,r,"../simple-pump.bmp");
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("FX lists, cancel, held edits, per-track opt-in, reset and live sync passed");
}

static void metronome_test(SDL_Surface *s, SDL_Renderer *r) {
    static UI u, loaded;
    static Engine e;
    memset(&q,0,sizeof q);
    static Song song;
    Bank bank={0};
    float out[2*BLOCK];
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=1;
    song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0]=make_step(60,0,80,GATE,6,0);
    engine_init(&e,&song,NULL);
    ui_init(&u,&q,&bank,&song);
    assert(u.prefs.click.level==50 && !u.prefs.click.sound && !u.prefs.click.bars &&
           !u.prefs.click.practice && !u.prefs.click.record);
    for (int page=0; page<SCREENS; page++) {
            u.screen=page;
            button(&u,MENU,true); button(&u,UP,true);
            assert(!u.song.rhythm.click && !u.picker);
            u.click_since-=HOLD_MS;
            u.menu_since-=1500;
            ui_update(&u);
            assert(u.picker==CLICK_EDITOR && u.pick==CLICK_ON && !u.song.rhythm.click && !u.deck.prompt);
            button(&u,MENU,false); button(&u,UP,false);
            assert(!u.song.rhythm.click && !u.menu);
            press(&u,CLEAR);
            assert(!u.picker && u.screen==page);
            for (int i=1; i>=0; i--) {
                button(&u,MENU,true); press(&u,UP); button(&u,MENU,false);
                render_block(&q,&e,out,BLOCK);
                ui_receive(&u);
                assert(u.song.rhythm.click==i && e.song.rhythm.click==i);
                assert(!u.menu && !u.picker && u.screen==page);
            }
        }

    u.screen=SEQUENCE;
    u.cursor[SEQUENCE]=1;
    press(&u,AUDITION);
    assert(u.taps==1 && u.preview_track==EMPTY);

    u.taps=0;
    choose(&u,SONG);
    press(&u,AUDITION);
    assert(u.taps==1);
    u.taps=0;
    Uint32 now=SDL_GetTicks();
    for (int i=0; i<9; i++) ui_tap_tempo(&u,now-4000+500*i);
    assert(u.song.bpm==120 && u.taps==8);
    ui_tap_tempo(&u,now+600);
    assert(u.song.bpm==117 && u.taps==8);
    ui_tap_tempo(&u,now+3600);
    assert(u.taps==1 && u.song.bpm==117);
    ui_tap_tempo(&u,now+5600);
    assert(u.song.bpm==40);
    render_block(&q,&e,out,BLOCK);
    ui_receive(&u);
    ui_tap_tempo(&u,now+8600);
    ui_tap_tempo(&u,now+8700);
    assert(u.song.bpm==300);
    u.taps=0;
    ui_tap_tempo(&u,SDL_GetTicks()-500);
    chord(&u,MENU,DOWN);
    assert(u.song.bpm==120 && u.song_row==TEMPO_ROW);
    capture(&u,s,r,"../tap-bpm.bmp");
    u.tap_until=0;
    press(&u,UP); press(&u,UP); press(&u,UP); press(&u,EDIT);
    for (int i=0; i<CLICK_ROW; i++) press(&u,DOWN);
    assert(u.pick==CLICK_ROW && u.picker==RHYTHM_EDITOR);
    chord(&u,MENU,UP);
    assert(u.picker==RHYTHM_EDITOR && u.pick==CLICK_ROW && u.song.rhythm.click);
    press(&u,EDIT);
    assert(u.picker==CLICK_EDITOR);
    press(&u,DOWN); press(&u,RIGHT); chord(&u,NAV,CLEAR);
    assert(u.prefs.click.level==50);
    press(&u,RIGHT); chord(&u,EDIT,CLEAR);
    assert(u.prefs.click.level==50 && u.picker==CLICK_EDITOR);
    press(&u,EDIT);
    for (int i=CLICK_SOUND; i<=CLICK_RECORD; i++) {
        press(&u,DOWN); press(&u,RIGHT);
        render_block(&q,&e,out,BLOCK);
        ui_receive(&u);
    }
    capture(&u,s,r,"../click-settings.bmp");
    settings_load(&loaded);
    ClickSettings *c=&loaded.prefs.click;
    assert(c->level==60 && c->sound==CLICK_WOOD && c->practice && c->bars==1 && c->record);
    assert(!memcmp(&e.click,c,sizeof *c) && !loaded.song.rhythm.click && !loaded.prefs.beats);
    chord(&u,NAV,CLEAR);
    press(&u,CLEAR); press(&u,MENU); press(&u,CLEAR);
    assert(!u.menu && !u.picker && u.screen==HOME);
    capture(&u,s,r,"../click-icon.bmp");
    button(&u,MENU,true);
    capture(&u,s,r,"../click-shortcuts.bmp");
    button(&u,MENU,false);
    press(&u,CLEAR);
    press(&u,START);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    assert(u.lead==LEAD_PLAY && u.remaining==4 && out[2] && !e.frame);
    capture(&u,s,r,"../count-in.bmp");
    press(&u,CLEAR);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    assert(!u.lead && !e.playing && !u.playing);
    chord(&u,MENU,START);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    assert(u.writer && u.lead==LEAD_LIVE && !atomic_load(&q.jam.elapsed));
    press(&u,START);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    assert(!u.writer && !u.lead && access(q.jam.temp,F_OK) && access(q.jam.path,F_OK));
    choose(&u,KEYS_MODE);
    press(&u,NAV);
    assert(u.notes && u.lead==LEAD_NOTES);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    press(&u,CLEAR);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    assert(!u.notes && !u.playing && !u.lead && !e.take && !atomic_load(&q.notes_ready));
    press(&u,NAV);
    for (int i=0; i<375; i++) {
        render_block(&q,&e,out,BLOCK);
        ui_receive(&u);
        if (i==187) {
            assert(u.remaining==2 && !e.take);
            capture(&u,s,r,"../count-notes.bmp");
        }
    }
    assert(!u.lead && !e.frame && e.take==&q.take);
    button(&u,EDIT,true);
    render_block(&q,&e,out,BLOCK);
    assert(q.take.count==1 && !q.take.note[0].start);
    button(&u,EDIT,false); press(&u,NAV);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    assert(!u.notes);
    chord(&u,MENU,START);
    assert(u.lead==LEAD_JAM && u.writer);
    for (int i=0; i<376; i++) {
        render_block(&q,&e,out,BLOCK);
        ui_receive(&u);
    }
    assert(!u.lead && e.frame==BLOCK && atomic_load(&q.jam.elapsed)==BLOCK);
    chord(&u,MENU,START);
    assert(!u.writer && q.jam.frames==BLOCK);
    Sample jam={0};
    assert(sample_load(&jam,q.jam.path) && !remove(q.jam.path));
    static Engine clean;
    engine_init(&clean,&u.song,NULL);
    engine_play(&clean,0,0,EMPTY);
    float reference[2*BLOCK];
    engine_render(&clean,reference,BLOCK);
    assert(memcmp(out,reference,sizeof out));
    for (int i=0; i<2*BLOCK; i++) assert(jam.pcm[i]==(int16_t)(reference[i]*32767));
    free(jam.pcm);
    // Offline master and isolated stem must also ignore the saved click bit.
    u.song.output[LENGTH_MODE]=BY_BARS;
    u.song.output[BARS]=1;
    u.song.output[STEMS]=1;
    Plan plan;
    assert(export_plan(&u.song,0,&plan));
    for (int on=0; on<=1; on++) {
        u.song.rhythm.click=on;
        engine_init(&clean,&u.song,NULL);
        assert(export_wav(&clean,on ? "../metro-on.wav" : "../metro-off.wav",&plan,NULL,NULL));
    }
    for (int stem=0; stem<2; stem++) {
        Sample on={0}, off={0};
        assert(sample_load(&on,stem ? "../metro-on-T1.wav" : "../metro-on.wav"));
        assert(sample_load(&off,stem ? "../metro-off-T1.wav" : "../metro-off.wav"));
        assert(on.frames==off.frames && !memcmp(on.pcm,off.pcm,4*on.frames));
        free(on.pcm);
        free(off.pcm);
    }
    press(&u,START);
    render_block(&q,&e,out,BLOCK); ui_receive(&u);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Metronome shortcuts on all tabs, tap tempo, preferences, count-in, cancel, note take and Jam passed");
}

static void rhythm_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=3;
    song.source[1].param[SOURCE_TYPE]=LOOP;
    song.order[0][0]=song.chain[0][0]=0;
    for (int i=0; i<STEPS; i++) song.phrase[0][i][0]=make_step(60+i,0,60,GATE,4,0);
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    choose(&u,SONG);
    press(&u,UP);
    press(&u,UP);
    press(&u,UP);
    assert(u.song_row==RHYTHM_ROW);
    capture(&u,s,r,"../rhythm-song.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.picker==METER_PICKER);
    press(&u,UP); press(&u,CLEAR);
    assert(!u.song.rhythm.meter);
    press(&u,EDIT);
    for (int i=0; i<SEVEN_EIGHT; i++) press(&u,DOWN);
    capture(&u,s,r,"../meter.bmp");
    press(&u,EDIT);
    assert(u.picker==RHYTHM_EDITOR && u.song.rhythm.meter==SEVEN_EIGHT);
    press(&u,START);
    for (int i=1; i<RHYTHM_ROWS; i++) {
        press(&u,DOWN);
        int amount=i==SWING_ROW || i==DOWNBEAT_ROW ? 35 : i==TIMING_ROW || i==VELOCITY_ROW ? 12 : 1;
        for (int j=0; j<amount; j++) {
            press(&u,RIGHT);
            play_blocks(&u,&e,1);
        }
    }
    Feel *f=e.song.feel;
    assert(e.song.rhythm.group==1 && e.song.rhythm.eighth && e.song.rhythm.swing==35 &&
           f->speed==TRIPLET_RATE && !f->swing && f->timing==12 && f->velocity==12);
    press(&u,UP); press(&u,UP); chord(&u,NAV,CLEAR);
    assert(u.song.feel[0].swing==EMPTY);
    play_blocks(&u,&e,32);
    capture(&u,s,r,"../rhythm.bmp");
    press(&u,R); press(&u,RIGHT);
    assert(u.rhythm_track==1 && u.song.feel[1].speed==TRIPLET_RATE);
    capture(&u,s,r,"../rhythm-loop.bmp");
    press(&u,MENU); press(&u,CLEAR); choose(&u,SOURCE);
    press(&u,UP);

    capture(&u,s,r,"../rhythm-sound.bmp");
    press(&u,EDIT);
    assert(u.picker==RHYTHM_EDITOR && u.pick==RATE_ROW);
    press(&u,CLEAR);
    choose(&u,SOURCE);
    u.cursor[SOURCE]=0; press(&u,UP);
    capture(&u,s,r,"../rhythm-source.bmp");
    press(&u,EDIT); assert(u.picker==RHYTHM_EDITOR); press(&u,CLEAR);
    choose(&u,PHRASE);
    play_blocks(&u,&e,40);
    capture(&u,s,r,"../rhythm-phrase.bmp");
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Rhythm, meter picker, grouping, live sync, LOOP controls and tracker display passed");
}

static void capacity_test(SDL_Surface *surface, SDL_Renderer *r) {
    static UI u;
    static Song song;
    static Engine e;
    Bank bank={0};
    memset(&q,0,sizeof q);
    song_init(&song);
    song.order[0][0]=CHAINS-2;
    song.chain[CHAINS-1][0]=PHRASES-2;
    song.phrase[PHRASES-1][0][0]=make_step(60,63,100,GATE,65535,5);
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&bank);
    u.screen=SEQUENCE;
    chord(&u,EDIT,RIGHT);
    assert(selected_chain(&u)==CHAINS-1);
    chord(&u,NAV,RIGHT);
    chord(&u,EDIT,UP);
    assert(selected_phrase(&u)==PHRASES-1);
    capture(&u,surface,r,"build/capacity-chain.bmp");
    chord(&u,NAV,RIGHT);
    assert(selected_step(&u)->value==65535);
    capture(&u,surface,r,"build/capacity-phrase.bmp");
    chord(&u,NAV,EDIT);
    assert(u.picker==STEP_EDITOR && u.step_phrase==PHRASES-1);
    capture(&u,surface,r,"build/capacity-step.bmp");
    tap(&u,CLEAR);
    process_commands(&q,&e);
    chord(&u,EDIT,CLEAR);
    assert(selected_step(&u)->note==EMPTY);
    chord(&u,MENU,LEFT);
    process_commands(&q,&e);
    assert(selected_step(&u)->note==60 && !memcmp(&u.song,&e.song,sizeof song));
    chord(&u,NAV,HELP);
    assert(u.vary.edit.scope==VS_PHRASE && u.vary.edit.id==PHRASES-1);
    capture(&u,surface,r,"build/capacity-vary.bmp");
    press(&u,CLEAR);
    free(u.vary.candidate); free(u.vary.origin);
    history_free(&u.history);
}

static void step_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song, before;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=1;
    song.order[0][0]=song.chain[0][0]=0;
    song.chain[0][1]=3;
    for (int i=0; i<STEPS; i++) {
        song.phrase[0][i][0]=make_step(60,0,90,GATE,3,0);
        song.rule[0][i][0]=(StepRule){.condition=ON_FILL};
    }
    song.rule[0][6][0]=(StepRule){.hits=2};
    song.rule[0][12][0]=(StepRule){.hits=4,.ramp=RAMP_DOWN};
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&bank);
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(!e.serial && !e.fill);
    button(&u,MENU,true); button(&u,EDIT,true);
    u.menu_since=SDL_GetTicks()-1100;
    ui_update(&u);
    play_blocks(&u,&e,24);
    assert(e.serial==1 && e.fill && !u.menu && !u.mute && !u.quit);
    capture(&u,s,r,"../fill.bmp");
    button(&u,EDIT,false); button(&u,MENU,false);
    play_blocks(&u,&e,24);
    assert(!e.fill && e.serial==1 && !u.menu);
    button(&u,MENU,true); button(&u,EDIT,true); button(&u,MENU,false);
    play_blocks(&u,&e,23); assert(!e.fill && e.serial==1);
    button(&u,EDIT,false);
    choose(&u,SOUND); u.sound_row=PRESET;
    assert(u.screen==SOUND);
    capture(&u,s,r,"../step-sound.bmp");
    press(&u,AUDITION); assert(u.picker==STEP_EDITOR);
    tap(&u,UP); tap(&u,RIGHT); assert(u.step_phrase==3);
    tap(&u,LEFT); tap(&u,UP); tap(&u,RIGHT); assert(u.step_phrase==0 && u.lane==1);
    tap(&u,LEFT); tap(&u,DOWN); tap(&u,DOWN);
    assert(u.pick==STEP_HITS && !u.lane);
    tap(&u,RIGHT);
    before=u.song;
    int cursor=u.history.cursor;
    tap(&u,RIGHT);
    check_history(&u,&e,&before,cursor,__LINE__);
    StepRule *a=&u.song.rule[0][0][0];
    assert(a->hits==3 && !u.picker);
    tap(&u,AUDITION); tap(&u,DOWN); tap(&u,RIGHT);
    assert(a->ramp==RAMP_UP);
    tap(&u,DOWN); tap(&u,EDIT);
    assert(u.picker==CONDITION_PICKER && u.pick==ON_FILL);
    tap(&u,DOWN); tap(&u,CLEAR); assert(a->condition==ON_FILL);
    tap(&u,EDIT); tap(&u,UP); tap(&u,UP); tap(&u,UP);
    capture(&u,s,r,"../step-condition.bmp");
    before=u.song;
    cursor=u.history.cursor;
    tap(&u,EDIT);
    assert(a->condition==EVERY && a->a==1 && a->b==4);
    capture(&u,s,r,"../step-simple.bmp");
    check_history(&u,&e,&before,cursor,__LINE__);
    tap(&u,AUDITION); tap(&u,HELP);
    capture(&u,s,r,"../step-help.bmp");
    tap(&u,CLEAR); tap(&u,DOWN); tap(&u,DOWN); tap(&u,DOWN);
    tap(&u,RIGHT); tap(&u,DOWN); tap(&u,RIGHT);
    assert(a->a==2 && a->b==5);
    tap(&u,CLEAR); tap(&u,START); play_blocks(&u,&e,1);
    choose(&u,PHRASE);
    assert(selected_phrase(&u)==0);
    chord(&u,NAV,EDIT); assert(u.picker==STEP_EDITOR);
    tap(&u,R); tap(&u,RIGHT); tap(&u,DOWN); tap(&u,RIGHT); tap(&u,RIGHT);
    tap(&u,DOWN); tap(&u,EDIT);
    for (int i=0; i<4; i++) tap(&u,UP);
    tap(&u,EDIT); tap(&u,DOWN); tap(&u,RIGHT);
    assert(u.song.rule[0][1][0].hits==2 && u.song.rule[0][1][0].condition==CHANCE && u.song.rule[0][1][0].a==51);
    capture(&u,s,r,"../step-advanced.bmp");
    tap(&u,CLEAR);
    u.message_until=0;
    capture(&u,s,r,"../step-phrase.bmp");
    tap(&u,START); button(&u,MENU,true); button(&u,EDIT,true);
    play_blocks(&u,&e,1);
    assert(e.fill && !memcmp(u.song.rule,e.song.rule,sizeof u.song.rule));
    capture(&u,s,r,"../fill-advanced.bmp");
    ui_cancel_input(&u);
    play_blocks(&u,&e,1); assert(!e.fill);
    tap(&u,START);
    play_blocks(&u,&e,1);
    u.song.instrument[0]=preset_sound(CUATRO);
    u.cursor[PHRASE]=2;
    u.song.phrase[0][2][0]=empty_step;
    u.song.rule[0][2][0]=(StepRule){0};
    ui_sync(&u); play_blocks(&u,&e,1);
    chord(&u,NAV,EDIT); tap(&u,UP); assert(u.pick==STEP_STRUM);
    tap(&u,EDIT); assert(u.picker==STRUM_EDITOR && u.gesture==9);
    tap(&u,DOWN); tap(&u,RIGHT); tap(&u,DOWN); tap(&u,DOWN); tap(&u,RIGHT);
    capture(&u,s,r,"../llanos-strum.bmp");
    tap(&u,HELP); capture(&u,s,r,"../llanos-strum-help.bmp"); tap(&u,CLEAR);
    button(&u,AUDITION,true); play_blocks(&u,&e,3); button(&u,AUDITION,false);
    assert(e.live[0].voice.gesture==105 && e.live[3].voice.note==62);
    before=u.song; cursor=u.history.cursor;
    tap(&u,EDIT); assert(u.song.strum[0][2]==105 && u.song.phrase[0][2][3].value==2);
    capture(&u,s,r,"../llanos-step.bmp");
    check_history(&u,&e,&before,cursor,__LINE__);
    chord(&u,NAV,EDIT); tap(&u,UP);
    tap(&u,EDIT); assert(u.strum_shape==STRUM_SHAPES);
    capture(&u,s,r,"../llanos-custom.bmp");
    tap(&u,RIGHT); tap(&u,RIGHT); tap(&u,EDIT);
    assert(u.picker==STRUM_EDITOR && u.strum_confirm && u.song.phrase[0][2][0].note==57);
    capture(&u,s,r,"../llanos-replace.bmp");
    tap(&u,CLEAR); assert(u.picker==STEP_EDITOR && u.song.phrase[0][2][0].note==57);
    u.song.phrase[0][2][1].offset=1;
    capture(&u,s,r,"../llanos-bypass.bmp");
    tap(&u,EDIT); assert(u.picker==STEP_EDITOR && strstr(u.message,"one slot"));
    u.song.phrase[0][2][1].offset=0;
    chord(&u,NAV,CLEAR);
    assert(!u.song.strum[0][2] && u.song.phrase[0][2][3].note==62);
    tap(&u,CLEAR);
    choose(&u,SOUND);
    u.sound_row=sound_rows(&u)-2;
    chord(&u,EDIT,RIGHT); assert(u.song.instrument[selected_instrument(&u)].snap==1);
    capture(&u,s,r,"../llanos-snap.bmp");
    tap(&u,DOWN); chord(&u,EDIT,RIGHT); assert(u.strum_keys[0]);
    capture(&u,s,r,"../llanos-track.bmp");
    choose(&u,KEYS_MODE); tap(&u,R); tap(&u,DOWN);
    assert(u.live_shape==5);
    button(&u,CLEAR,true); play_blocks(&u,&e,3);
    capture(&u,s,r,"../llanos-keys.bmp");
    tap(&u,LEFT);
    assert(e.live[0].voice.note==59 && e.live[0].voice.gesture==41);
    button(&u,CLEAR,false); play_blocks(&u,&e,1); assert(!e.live[0].stroke);
    chord(&u,MENU,HELP); capture(&u,s,r,"../llanos-keys-help.bmp"); tap(&u,CLEAR);
    button(&u,EDIT,true); play_blocks(&u,&e,1); assert(e.stroke_due);
    press(&u,MENU); button(&u,EDIT,false);
    assert(u.menu==PAGES && u.item==KEYS_MODE);
    press(&u,EDIT); play_blocks(&u,&e,2);
    assert(!u.keys && !e.stroke_due && !e.live[0].stroke);
    choose(&u,SOUND);
    u.song.instrument[selected_instrument(&u)]=preset_sound(MARACAS);
    ui_sync(&u); play_blocks(&u,&e,1);
    u.sound_row=sound_rows(&u)-1;
    capture(&u,s,r,"../llanos-shaker.bmp");
    tap(&u,HELP); capture(&u,s,r,"../llanos-shaker-help.bmp"); tap(&u,CLEAR);
    choose(&u,KEYS_MODE);
    capture(&u,s,r,"../llanos-hands.bmp");
    for (int pad=0; pad<PADS; pad++) {
        button(&u,pad,true); play_blocks(&u,&e,1);
        bool heard=false;
        for (int k=0; k<VOICES; k++) heard|=e.live[k].held && e.live[k].voice.note==60+pad;
        assert(heard);
        button(&u,pad,false); play_blocks(&u,&e,1);
    }
    choose(&u,KEYS_MODE); choose(&u,PHRASE);
    u.cursor[PHRASE]=3;
    int hands=simple_patch(&u.song,u.track);
    assert(u.song.instrument[hands].orch.model==ORCH_SHAKER);
    u.song.phrase[0][3][u.lane]=make_step(67,hands,90,GATE,12,0);
    chord(&u,NAV,EDIT); assert(u.picker==STEP_EDITOR);
    assert(selected_instrument(&u)==hands);
    capture(&u,s,r,"../llanos-hand-step.bmp");
    tap(&u,CLEAR);
    for (int id=FURRUCO; id<=TAMBORA; id++) {
        choose(&u,SOUND);
        u.song.instrument[hands]=preset_sound(id);
        u.sound_row=sound_rows(&u)-1;
        ui_sync(&u); play_blocks(&u,&e,1);
        const char *name=preset[id].name;
        char path[64];
        snprintf(path,sizeof path,"../llanos-%s-help.bmp",name);
        tap(&u,HELP); capture(&u,s,r,path); tap(&u,CLEAR);
        choose(&u,KEYS_MODE);
        snprintf(path,sizeof path,"../llanos-%s.bmp",name);
        capture(&u,s,r,path);
        for (int pad=0; pad<PADS; pad++) {
            button(&u,pad,true); play_blocks(&u,&e,1);
            bool heard=false;
            for (int k=0; k<VOICES; k++)
                heard|=e.live[k].held && e.live[k].voice.note==60+pad && e.live[k].voice.instrument==hands;
            assert(heard);
            button(&u,pad,false); play_blocks(&u,&e,1);
        }
        choose(&u,KEYS_MODE);
    }
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Fill holds, reset on input loss, SOUND and PHRASE step edits, markers, picker, live undo passed");
}

static void arpeg_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=1;
    song.instrument[0]=preset_sound(SUN_BELL);
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&bank);
    choose(&u,SOUND); u.sound_row=PRESET; press(&u,EDIT);
    assert(u.picker==PRESET_PICKER && u.category==CAT_MALLET);
    int bells[ALL_PRESETS];
    assert(preset_group(&bank,CAT_MALLET,bells)>0);
    while (bells[u.pick]!=ARPEG_BELLS) press(&u,UP);
    press(&u,EDIT);
    Arpeggiator *a=u.song.arpeg;
    assert(a->mode==ARPEG_UP_DOWN && a->input==ARPEG_HARMONY);
    choose(&u,SOURCE); for (int i=0; i<3; i++) press(&u,UP);
    assert(arpeg_row(0,u.cursor[SOURCE]));
    capture(&u,s,r,"../arpeg-sound.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.picker==ARPEG_MODE_PICKER && u.pick==ARPEG_UP_DOWN);
    capture(&u,s,r,"../arpeg-mode.bmp");
    press(&u,DOWN); press(&u,CLEAR);
    assert(u.picker==ARPEG_EDITOR && a->mode==ARPEG_UP_DOWN);
    press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT);
    assert(a->mode==ARPEG_DOWN_UP && a->input==ARPEG_GENERATOR);
    press(&u,LEFT); press(&u,DOWN); press(&u,EDIT);
    assert(u.picker==ARPEG_RATE_PICKER && u.pick==ARPEG_8);
    press(&u,DOWN);
    capture(&u,s,r,"../arpeg-rate.bmp");
    press(&u,EDIT); press(&u,DOWN); press(&u,RIGHT);
    press(&u,DOWN); press(&u,LEFT);
    capture(&u,s,r,"../arpeg-editor.bmp");
    press(&u,DOWN); press(&u,RIGHT);
    press(&u,DOWN); press(&u,RIGHT);
    press(&u,DOWN); press(&u,LEFT);
    assert(a->rate==ARPEG_8T && a->octaves==3 && a->gate==74 && a->latch && !a->retrigger && !a->accent);
    press(&u,HELP); assert(u.picker==ARPEG_HELP);
    capture(&u,s,r,"../arpeg-help.bmp");
    press(&u,HELP); press(&u,START);
    assert(play_blocks(&u,&e,8)>0 && !memcmp(e.song.arpeg,a,sizeof *a));
    press(&u,CLEAR); press(&u,CLEAR);
    assert(u.screen==HOME && u.playing);
    button(&u,MENU,true); button(&u,R,true); button(&u,MENU,false);
    button(&u,RIGHT,true);
    for (int i=0; i<35; i++) stick_tick(&u);
    button(&u,RIGHT,false); button(&u,UP,true);
    for (int i=0; i<35; i++) stick_tick(&u);
    play_blocks(&u,&e,8);
    assert(arpeg_rate(a,e.pad[0].target)==ARPEG_32T && arpeg_gate(a,e.pad[0].target)==100);
    capture(&u,s,r,"../arpeg-play.bmp");
    button(&u,UP,false); button(&u,R,false);
    press(&u,START); play_blocks(&u,&e,1);
    choose(&u,SOURCE);
    u.cursor[SOURCE]=0; for (int i=0; i<3; i++) press(&u,UP);
    assert(arpeg_row(0,u.cursor[SOURCE]));
    capture(&u,s,r,"../arpeg-source.bmp");
    press(&u,EDIT); assert(u.picker==ARPEG_EDITOR);
    press(&u,CLEAR);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Arpeggiator preset, editor, lists, button XY, help and TOOL passed");
}

static void chords_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e, ref;
    static UI u;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=1;
    song.root=60;
    song.scale=MAJOR;
    song.order[0][0]=song.chain[0][0]=0;
    for (int i=0; i<STEPS; i++) song.phrase[0][i][0]=make_step(65,0,85,NONE,0,0);
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    choose(&u,SOURCE); u.cursor[SOURCE]=source_rows(PHRASE_SOURCE);

    chord(&u,EDIT,RIGHT);
    press(&u,DOWN); chord(&u,EDIT,RIGHT);
    press(&u,DOWN); chord(&u,EDIT,LEFT);
    press(&u,DOWN); chord(&u,EDIT,LEFT);
    Harmony *h=&u.song.harmony[0];
    assert(h->follow==FOLLOW_CHORD && h->harmony==THIRD && h->role==ROLE_DRONE && h->octave==1);
    capture(&u,s,r,"../harmony-sound.bmp");
    press(&u,UP); chord(&u,EDIT,RIGHT);
    press(&u,UP); chord(&u,EDIT,LEFT);
    choose(&u,SONG);
    for (int i=0; i<CHORDS_ROW; i++) press(&u,DOWN);
    press(&u,EDIT);
    assert(u.picker==CHORD_EDITOR && !u.song.progression.count);
    capture(&u,s,r,"../chords-off.bmp");
    press(&u,EDIT); press(&u,LEFT); press(&u,UP);
    assert(u.picker==CHORD_PICKER && u.pick==12*QUALITIES-1);
    assert(!play_blocks(&u,&e,1) && !e.preview.count);
    press(&u,CLEAR);
    assert(!u.song.progression.count);
    press(&u,UP); press(&u,EDIT);
    assert(u.picker==PROGRESSION_PICKER);
    press(&u,DOWN); press(&u,UP);
    capture(&u,s,r,"../chord-presets.bmp");
    press(&u,EDIT);
    assert(u.picker==CHORD_EDITOR && !memcmp(&u.song.progression,progressions,sizeof(Progression)));
    press(&u,RIGHT); chord(&u,NAV,EDIT);
    assert(u.chord==2 && u.song.progression.count==5 && u.song.progression.chord[2].degree==7);
    press(&u,L);
    assert(u.song.progression.chord[2].bars==4);
    press(&u,R); press(&u,R);
    assert(u.song.progression.chord[2].bars==2);
    chord(&u,NAV,CLEAR);
    assert(!memcmp(&u.song.progression,progressions,sizeof(Progression)));
    press(&u,EDIT);
    assert(u.pick==12*MIN+9);
    press(&u,AUDITION); press(&u,START);
    engine_init(&ref,&u.song,&bank);
    engine_play(&ref,0,0,EMPTY);
    for (int i=0; i<20; i++) {
        if (!i) press(&u,RIGHT);
        if (i==4) press(&u,LEFT);
        if (i==6) press(&u,AUDITION);
        float a[512], b[512];
        render_block(&q,&e,a,256);
        engine_render(&ref,b,256);
        ui_receive(&u);
        assert(e.voice[0][0].note==64 && !memcmp(a,b,sizeof a));
        assert(e.preview.count==(i>=6));
    }
    // Audition Am with a note that falls on E in both chords, then
    // audition Bb minor, whose nearest tone to F is F itself.
    capture(&u,s,r,"../chord-pick.bmp");
    press(&u,RIGHT);
    assert(enqueue(&q,(Command){.type=SYNC},&u.song));
    play_blocks(&u,&e,5);
    assert(e.frame==6400 && e.voice[0][0].note==65 && e.preview.count==1);
    assert(!memcmp(&e.song,&u.song,sizeof song));
    press(&u,MENU); play_blocks(&u,&e,24);
    assert(u.picker==CHORD_EDITOR && !e.preview.count && e.voice[0][0].note==64);
    capture(&u,s,r,"../chords.bmp");
    press(&u,EDIT); press(&u,RIGHT); press(&u,START);
    play_blocks(&u,&e,1);
    assert(!e.playing && !e.preview.count);
    press(&u,START); play_blocks(&u,&e,1);
    assert(e.voice[0][0].note==65 && e.preview.count);
    press(&u,EDIT); play_blocks(&u,&e,1);
    assert(!e.preview.count && e.song.progression.chord[2].degree==10);
    press(&u,AUDITION); press(&u,RIGHT); play_blocks(&u,&e,1);
    assert(e.preview.count==4 && current_chord(&e)->degree==9);
    press(&u,CLEAR);
    for (int i=4; i<=CHORDS; i++) { chord(&u,NAV,EDIT); play_blocks(&u,&e,1); }
    assert(u.song.progression.count==CHORDS);
    for (int i=0; i<CHORDS; i++) { chord(&u,NAV,CLEAR); play_blocks(&u,&e,1); }
    assert(!e.song.progression.count && !u.chord);
    press(&u,AUDITION); press(&u,EDIT); press(&u,CLEAR);
    u.message_until=0;
    capture(&u,s,r,"../chords-song.bmp");
    press(&u,CLEAR); play_blocks(&u,&e,376);
    assert(u.screen==HOME && u.live.chord==1);
    capture(&u,s,r,"../chords-play.bmp");
    press(&u,START); play_blocks(&u,&e,1);
    choose(&u,SOURCE);
    u.cursor[SOURCE]=0; press(&u,UP); press(&u,UP); press(&u,EDIT);
    assert(u.picker==CHORD_EDITOR);
    press(&u,CLEAR);
    for (int i=0; i<HARMONY_ROWS+1; i++) press(&u,UP);
    chord(&u,EDIT,RIGHT);
    assert(h->follow==FOLLOW_BOTH);
    capture(&u,s,r,"../harmony-source.bmp");
    chord(&u,EDIT,CLEAR);
    assert(h->follow==FOLLOW_SCALE);
    play_blocks(&u,&e,1);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Chord editor, presets, track controls, preview PCM and transport, full and empty loops passed");
}

static void settle(UI *u) {
    ui_receive(u);
    for (int i=0; i<3000 && u->sampler.work.thread; i++) {
        SDL_Delay(1);
        ui_receive(u);
    }
    assert(!u->sampler.work.thread);
}

static void live_loop_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static UI u;
    static Engine e;
    static Song song, before;
    Bank bank={0};
    char dir[]="build/live-ui-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    song_init(&song);
    song.enabled=1;
    song.bpm=120;
    engine_init(&e,&song,&q.bank);
    ui_init(&u,&q,&bank,&song);
    assert(!atomic_load(&q.loop_map) && !u.deck.audio.pool);
    choose(&u,SAMPLE_PAGE);
    assert(u.sampler.device);
    SDL_PauseAudioDevice(u.sampler.device,1);
    atomic_store(&q.input.tail,atomic_load(&q.input.head));
    chord(&u,NAV,EDIT);
    assert(u.deck.open && u.deck.bars==4);
    tap(&u,HELP);
    capture(&u,s,r,"../looper-help.bmp");
    tap(&u,HELP);
    tap(&u,UP); tap(&u,UP); tap(&u,UP);
    assert(u.deck.row==DECK_CYCLE);
    tap(&u,EDIT);
    for (int i=0; i<4; i++) tap(&u,LEFT);
    assert(u.deck.pick==193);
    capture(&u,s,r,"../looper-map.bmp");
    tap(&u,EDIT);
    tap(&u,UP); tap(&u,RIGHT);
    assert(u.prefs.latency==1);
    tap(&u,LEFT);
    for (int i=0; i<4; i++) tap(&u,DOWN);
    tap(&u,LEFT); tap(&u,LEFT);
    assert(u.deck.bars==1);
    u.prefs.click.bars=1;
    assert(midi_enqueue(&q,(MidiEvent){MIDI_PEDAL,0,64,1}));
    float audio[2*BLOCK];
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    assert(u.lead==LEAD_LOOP && u.playing);
    capture(&u,s,r,"../looper-count.bmp");
    for (int i=0; i<3*96000; i+=BLOCK) {
        float src[2*BLOCK]={0};
        for (int j=0; j<BLOCK; j++) if ((i+j)%24000==0) src[2*j]=src[2*j+1]=.5f;
        if (i==192000) {
            assert(u.live.loop.layers==1 && u.live.loop.state==LP_PLAY);
            tap(&u,AUDITION);
        }
        capture_feed(&q.input,src,BLOCK);
        render_block(&q,&e,audio,BLOCK);
        ui_receive(&u);
        if (i==120*1024) capture(&u,s,r,"../looper-record.bmp");
        if (i==220*1024) capture(&u,s,r,"../looper-dub.bmp");
    }
    assert(u.live.loop.layers==2 && u.live.loop.state==LP_PLAY);
    capture(&u,s,r,"../looper-play.bmp");
    u.prefs.click.bars=0;
    chord(&u,MENU,START);
    assert(u.writer);
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    chord(&u,MENU,START);
    Sample jam={0};
    assert(!u.writer && sample_load(&jam,q.jam.path) && jam.frames==BLOCK);
    assert(jam.pcm[0]>24000 && jam.pcm[0]==(int16_t)(audio[0]*32767));
    free(jam.pcm);
    u.deck.row=DECK_UNDO;
    tap(&u,EDIT);
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    assert(u.live.loop.layers==1);
    tap(&u,DOWN); tap(&u,EDIT);
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    assert(u.live.loop.layers==2);
    tap(&u,UP); tap(&u,UP); tap(&u,EDIT);
    assert(u.deck.prompt==ASK_DELETE);
    capture(&u,s,r,"../looper-delete.bmp");
    tap(&u,CLEAR);
    u.message_until=0;
    tap(&u,CLEAR); assert(!u.deck.open);
    render_block(&q,&e,audio,BLOCK); ui_receive(&u);
    assert(u.live.loop.state==LP_PLAY);
    choose(&u,LOOPER_PAGE); assert(u.deck.open);
    u.deck.row=DECK_HALT; tap(&u,EDIT);
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    tap(&u,EDIT);

    assert(u.deck.prompt==ASK_CLEAR);
    capture(&u,s,r,"../looper-clear.bmp");
    tap(&u,CLEAR);
    tap(&u,UP); tap(&u,UP);
    assert(u.deck.row==DECK_SAVE);
    capture(&u,s,r,"../looper-mix.bmp");
    tap(&u,EDIT);
    settle(&u);
    assert(!u.deck.open && u.sampler.panel==LIB_PANEL);
    assert(bank.slot[2].frames==96000 && bank.slot[2].pcm[0]==32766 && bank.tempo[2].bpm==120);
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    u.message_until=0;
    capture(&u,s,r,"../tempo-library.bmp");
    before=u.song;
    chord(&u,NAV,EDIT);
    assert(u.deck.prompt==ASK_TEMPO);
    tap(&u,LEFT);
    capture(&u,s,r,"../tempo-confirm.bmp");
    tap(&u,CLEAR);
    assert(!memcmp(&before,&u.song,sizeof before));
    chord(&u,NAV,EDIT); tap(&u,LEFT); tap(&u,EDIT);
    before.bpm=60;
    assert(!memcmp(&before,&u.song,sizeof before));
    tap(&u,CLEAR);
    u.song.source[0].param[SOURCE_TYPE]=LOOP;
    u.song.instrument[0].param[TYPE]=SAMPLE;
    u.song.instrument[0].param[SLOT]=2;
    u.screen=SOURCE; u.cursor[SOURCE]=LOOP_LENGTH_ROW;

    tap(&u,EDIT); tap(&u,UP); tap(&u,EDIT);
    assert(u.song.source[0].param[L_LENGTH]==LENGTH_DETECT);
    u.message_until=0;
    u.screen=SOUND; capture(&u,s,r,"../tempo-sound.bmp");
    chord(&u,NAV,EDIT);
    assert(u.deck.prompt==ASK_TEMPO);
    tap(&u,CLEAR);

    u.screen=SOURCE;
    capture(&u,s,r,"../tempo-source.bmp");
    chord(&u,NAV,EDIT);
    assert(u.deck.prompt==ASK_TEMPO);
    tap(&u,CLEAR);
    ui_request_quit(&u);
    assert(!u.quit && u.deck.prompt==ASK_QUIT);
    capture(&u,s,r,"../looper-quit.bmp");
    tap(&u,CLEAR);
    choose(&u,NEW_SONG); tap(&u,EDIT);
    assert(u.deck.prompt==ASK_LOAD);
    capture(&u,s,r,"../looper-load.bmp");
    tap(&u,EDIT);
    render_block(&q,&e,audio,BLOCK);
    ui_receive(&u);
    assert(!deck_exists(&u) && bank.slot[2].pcm);
    ui_finish(&u);
    bank_free(&bank);
    assert(!chdir("../.."));
    puts("Looper pedal count, overdub, Jam WAV, undo, redo, bounce, tempo, song replacement and exit prompts passed");
}

static void loop_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    song_init(&song);
    song.enabled=3;
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[42],"app/samples/01.wav"));
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    for (int cancel=1; cancel>=0; cancel--) {
        press(&u,AUDITION); press(&u,R); press(&u,LEFT);
        assert(pick_order[u.pick]==LOOP);
        capture(&u,s,r,"../loop-picker.bmp");
        press(&u,EDIT);
        assert(u.picker==SAMPLE_PICKER);
        settle(&u);
        assert(u.sampler.slot==42);
        capture(&u,s,r,"../loop-library.bmp");
        press(&u,DOWN); assert(!u.sampler.slot);
        press(&u,UP); press(&u,AUDITION);
        play_blocks(&u,&e,1);
        assert(atomic_load(&q.listening)==43);
        press(&u,cancel ? CLEAR : EDIT);
        play_blocks(&u,&e,1);
        assert(!u.picker && !atomic_load(&q.listening));
        if (cancel) assert(!memcmp(&song,&u.song,sizeof song));
    }
    int *p=u.song.source[0].param;
    int id=p[PATCH_ID];
    assert(p[SOURCE_TYPE]==LOOP && id && u.song.instrument[id].param[SLOT]==42);
    assert(!memcmp(&song.instrument[0],&u.song.instrument[0],sizeof(Instrument)));
    simple_randomise(&u);
    assert(u.song.instrument[id].param[SLOT]==42);
    choose(&u,SOUND);
    assert(u.screen==SOUND && !u.sound_row);
    choose(&u,SOURCE); for (int j=0; j<LOOP_LENGTH_ROW; j++) press(&u,DOWN);
    press(&u,EDIT); assert(u.picker==LENGTH_PICKER);
    capture(&u,s,r,"../loop-length.bmp");
    press(&u,DOWN); press(&u,EDIT); assert(p[L_LENGTH]==1);
    press(&u,DOWN); chord(&u,EDIT,RIGHT); assert(p[L_FIT]==FIT_STRETCH);
    capture(&u,s,r,"../loop-sound.bmp");
    play_blocks(&u,&e,1);
    for (int j=L_START; j<=L_JOIN; j++) {
        press(&u,DOWN);
        int old=p[j];
        chord(&u,EDIT,old==source_max[j] ? LEFT : RIGHT);
        assert(p[j]!=old);
        play_blocks(&u,&e,1);
    }
    // Randomise changes the seed. The edit above selected 95% chance,
    // so restore guaranteed playback before testing PCM and the playhead.
    u.cursor[SOURCE]=LOOP_LENGTH_ROW+L_CHANCE-L_LENGTH;
    chord(&u,EDIT,RIGHT);
    assert(p[L_CHANCE]==100);
    u.cursor[SOURCE]=LOOP_LENGTH_ROW+L_JOIN-L_LENGTH;
    capture(&u,s,r,"../loop-timing.bmp");
    press(&u,CLEAR); press(&u,START);
    assert(play_blocks(&u,&e,80)>0 && u.live.scene[0].loop.head>0.35f);
    capture(&u,s,r,"../loop-play.bmp");
    u.prefs.steer=true;
    u.sticks.axis[1]=30000;
    for (int i=0; i<15; i++) stick_tick(&u);
    play_blocks(&u,&e,3);
    char repeat[32];
    stick_readout(&u,repeat);
    assert(!strcmp(repeat,"REPEAT 1/32"));
    capture(&u,s,r,"../stick-loop.bmp");
    u.sticks.axis[1]=0;
    stick_reset(&u);
    u.prefs.steer=false;
    play_blocks(&u,&e,2);
    ui_jam(&u); assert(u.writer);
    float mix[512];
    render_block(&q,&e,mix,256);
    ui_jam(&u);
    Sample jam={0};
    assert(sample_load(&jam,q.jam.path) && jam.frames==256);
    int peak=0;
    for (int i=0; i<512; i++) {
        assert(jam.pcm[i]==(int16_t)(mix[i]*32767));
        if (abs(jam.pcm[i])>peak) peak=abs(jam.pcm[i]);
    }
    assert(peak);
    free(jam.pcm); remove(q.jam.path);
    press(&u,AUDITION); press(&u,EDIT);
    assert(!u.picker && p[SOURCE_TYPE]==LOOP);
    choose(&u,SOURCE);
    u.cursor[SOURCE]=0; for (int j=0; j<LOOP_LENGTH_ROW; j++) press(&u,DOWN);
    press(&u,EDIT); assert(u.picker==LENGTH_PICKER); press(&u,CLEAR);
    press(&u,DOWN); chord(&u,EDIT,RIGHT);
    assert(p[L_FIT]==FIT_REPITCH);
    play_blocks(&u,&e,5);
    capture(&u,s,r,"../loop-source.bmp");
    press(&u,HELP); capture(&u,s,r,"../loop-help.bmp"); press(&u,CLEAR);
    press(&u,DOWN);
    u.song.instrument[id].slices=(SliceMap){3,{0,1200,3000,6000}};
    press(&u,EDIT); assert(u.picker==SLICE_PICKER);
    press(&u,DOWN); press(&u,DOWN); capture(&u,s,r,"../loop-slices.bmp");
    press(&u,EDIT); assert(p[L_START]==-2);
    play_blocks(&u,&e,1); assert(e.player[0].first==1200);
    chord(&u,EDIT,CLEAR); assert(!p[L_START]);
    press(&u,AUDITION); assert(u.picker==SAMPLE_PICKER);
    press(&u,DOWN); press(&u,EDIT);
    assert(!u.song.instrument[id].param[SLOT] && !u.song.instrument[id].slices.count);
    play_blocks(&u,&e,5);
    ui_finish(&u);
    bank_free(&bank);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("LOOP picker, sample audition, cancel, assignment, controls, slice start and playhead passed");
}

// Use a frozen song, clock-independent loop position and a real jam writer.
// Only the UI snapshot is modified. No frames are submitted during the test.
static void status_test(SDL_Thread *writer, SDL_Surface *surface, SDL_Renderer *r) {
    static UI u;
    static Queue q; // recording_test still has a live writer.
    static Bank bank;
    song_init(&u.song);
    u.song.enabled=1;
    u.song.order[0][0]=u.song.chain[0][0]=0;
    u.song.phrase[0][0][0].note=64;
    u.cursor[SEQUENCE]=3;
    u.sampler.slot=EMPTY;
    u.queue=&q;
    u.bank=&bank;
    u.playing=true;
    u.live.loop=(LoopView){.total=2,.layers=2,.state=LP_PLAY,.frames=800,.bars=8,.pos=200};
    capture(&u,surface,r,"../play-loop.bmp");
    for (int i=0; i<TABS; i++) {
        u.screen=i;
        ui_draw(&u,r,0);
        assert(shown("LOOP \1 3/8"));
    }
    u.screen=HOME;
    u.live.loop.state=LP_DUB;
    ui_draw(&u,r,0);
    assert(shown("LOOP DUB"));
    u.live.loop.state=LP_REC;
    ui_draw(&u,r,0);
    assert(shown("LOOP REC"));
    u.live.loop.state=LP_STOP;
    ui_draw(&u,r,0);
    assert(shown("LOOP STOP"));
    atomic_store(&q.fill,1);
    ui_draw(&u,r,0);
    assert(shown("FILL") && !shown("LOOP STOP"));
    u.armed_track=7;
    u.notes=true;
    ui_draw(&u,r,0);
    assert(shown("NOTES REC T8") && !shown("FILL"));
    u.song.rhythm.click=1;
    u.song.root=60;
    u.song.progression.count=1;
    u.song.progression.chord[0]=(Chord){1,4,4};
    u.live.position=300u<<16;
    u.live.cpu=100;
    u.p95=12.3;
    atomic_store(&u.transfer.running,true);
    u.writer=writer;
    atomic_store(&q.jam.elapsed,3723*RATE);
    capture(&u,surface,r,"../header-worst.bmp");
    assert(shown("PLAY") && shown("300 BPM") && shown("CLICK") && shown("WIFI") && shown("CHORD C#MAJ7"));
    assert(shown("REC 62:03") && !shown("NOTES REC T8") && !shown("FILL"));
    u.writer=NULL;
    u.notes=false;
    atomic_store(&q.fill,0);
    u.live.loop=(LoopView){0};
    u.lead=LEAD_PLAY;
    u.remaining=12;
    ui_draw(&u,r,0);
    assert(shown("IN12") && shown("PLAY IN 12"));
    u.lead=0;
    u.prefs.steer=1;
    u.song.source[0].param[SOURCE_TYPE]=BUTTERFLY;
    ui_draw(&u,r,0);
    assert(shown("STEER") && shown("T1 STICK STEER") && shown("BUTTERFLY"));
    u.prefs.steer=0;
    ui_draw(&u,r,0);
    assert(!shown("STEER") && shown("T1 STICK FX"));

    u.screen=SOUND;
    u.saved_letter=2;
    u.saved_until=SDL_GetTicks()+3000;
    ui_draw(&u,r,0);
    assert(shown("SAVED TO SCENE C"));
    u.saved_until=0;
    ui_message(&u,"UNDO PRESET T1");
    ui_draw(&u,r,0);
    assert(shown(u.message));
    u.message_until=SDL_GetTicks()-1;
    ui_draw(&u,r,0);
    assert(!shown(u.message));
    u.screen=SAMPLE_PAGE;
    u.sampler.device=1;
    u.sampler.devices=1;
    memset(u.sampler.name,'Z',sizeof u.sampler.name-1);
    ui_draw(&u,r,0);
    bool dots=false;
    for (int i=0; i<label_count; i++) if (strstr(labels[i].label,"ZZZ...")) dots=true;
    assert(dots);
    u.sampler.dialog=AUTO_SETUP;
    u.automatic.job.plan=(AutoPlan){.low=21,.high=108,.step=3,.layers=1,.hold=30,.tail=15};
    u.compact_output=u.letterbox=true;
    ui_draw(&u,square_renderer,0);
    u.compact_output=u.letterbox=false;
    u.sampler.dialog=DIALOG_NONE;
    u.sampler.device=0;
    u.screen=HOME;
    u.song.arrangement=(Arrangement){.length=2,.count=2,.order={0,1}};
    u.live.slot=0;
    u.live.queued=1;
    u.live.transport=q.requested;
    ui_draw(&u,r,0);
    assert(shown("PLAY") && shown("A HOLD  NEXT B") && !shown("CHORD C#MAJ7"));
}

// Keep the original 19-category and confirmation fixtures, alongside
// captures with the full catalog. Navigation tests always use the full set.
static bool old_catalog;
int __real_next_category(const UI *, int, int, bool);
int __wrap_next_category(const UI *u, int cat, int d, bool recordings) {
    int next=__real_next_category(u,cat,d,recordings);
    if (legacy_groups && next==CAT_BAROQUE) next=__real_next_category(u,next,d,recordings);
    if (pre_winds && next==CAT_WINDS) next=__real_next_category(u,next,d,recordings);
    if (old_catalog && next==CAT_ROCK) next=__real_next_category(u,next,d,recordings);
    return next;
}

static void confirm_test(const UI *base, SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    static Bank bank;
    u=*base;
    u.bank=&bank;
    u.choice=2;
    const char *menus[]={"new","load","save","remove","arrangement"};
    const char *asks[]={"loop","layer","quit","change","tempo","markov","moves","replace","scene","rings","seed"};
    _Static_assert(SDL_arraysize(menus)==CONFIRM_CLEAR-CONFIRM_NEW+1,"capture all file and edit confirms");
    _Static_assert(SDL_arraysize(asks)==ASK_SEED,"capture all deck prompts");
    for (int i=CONFIRM_NEW; i<=CONFIRM_CLEAR; i++) {
        char path[80];
        u.menu=i;
        snprintf(path,sizeof path,"../confirm-%s.bmp",menus[i-CONFIRM_NEW]);
        capture(&u,s,r,path);
        assert(shown("A YES / B NO"));
    }
    u.menu=CLOSED;
    bank.tempo[2]=(Tempo){.bpm=110,.cached=true};
    bank.slot[2]=(Sample){.rate=RATE,.channels=2,.frames=RATE*2};
    strcpy(u.sampler.entry[2].name,"FIELD TAKE");
    u.deck.slot=2;
    for (int i=ASK_CLEAR; i<=ASK_SEED; i++) {
        char path[80];
        u.deck.prompt=i;
        u.deck.open=i==ASK_CLEAR || i==ASK_DELETE;
        u.live.loop.total=u.live.loop.layers=u.deck.open || i==ASK_LOAD;
        snprintf(path,sizeof path,"../confirm-%s.bmp",asks[i-1]);
        capture(&u,s,r,path);
        assert(shown("A YES / B NO"));
    }
    u.deck.prompt=ASK_QUIT;
    u.help=true;
    ui_draw(&u,r,0);
    assert(shown("QUIT?"));
    u.help=false;
    u.transfer.open=true;
    ui_draw(&u,r,0);
    assert(shown("QUIT?"));
    u.transfer.open=false;
    u.deck.prompt=0;
    u.picker=BUTTON_CONFIRM;
    capture(&u,s,r,"../confirm-buttons.bmp");
    assert(shown("A YES / B NO"));
    u.picker=DELETE_SOUND;
    u.category=MY_SOUNDS;
    u.sounds.count=1;
    strcpy(u.sounds.item[0].name,"DEEP BELL");
    strcpy(u.sampler.draft,"DEEP BELL");
    old_catalog=true;
    capture(&u,s,r,"../confirm-sound.bmp");
    old_catalog=false;
    capture(&u,s,r,"../confirm-sound-rock.bmp");
    assert(shown("A YES / B NO"));
    u.picker=NO_PICKER;
    u.screen=SAMPLE_PAGE;
    u.sampler.panel=LIB_PANEL;
    u.sampler.slot=u.sampler.order[0]=2;
    u.sampler.total=1;
    u.sampler.dialog=DELETE_SAMPLE;
    capture(&u,s,r,"../confirm-sample.bmp");
    assert(shown("A YES / B NO"));
}

static void recording_test(SDL_Surface *surface, SDL_Renderer *renderer) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song, before;
    Bank bank={0};
    assert(chdir("build/ui-fixture")==0);
    for (int i=2; i<8; i++) {
        char file[32];
        snprintf(file,sizeof file,"samples/%02X.wav",i);
        remove(file);
    }
    song_init(&song);
    song.root=60; song.scale=MINOR;
    engine_init(&e,&song,&q.bank);
    ui_init(&u,&q,&bank,&song);
    choose(&u,SAMPLE_PAGE);
    assert(u.screen==SAMPLE_PAGE && !u.sampler.device);
    capture(&u,surface,renderer,"../no-input.bmp");
    press(&u,CLEAR);
    assert(!SDL_InitSubSystem(SDL_INIT_AUDIO));
    choose(&u,SAMPLE_PAGE);
    assert(u.sampler.device);
    SDL_PauseAudioDevice(u.sampler.device,1); // Inject exact callback buffers instead of dummy silence.
    press(&u,DOWN); press(&u,DOWN); press(&u,RIGHT);
    assert(u.sampler.monitor && atomic_load(&q.input.gain)==75);
    static float src[512], audio[512];
    for (int i=0; i<512; i++) src[i]=0.51f*sinf(0.05f*(i/2));
    capture_callback(&q.input,(Uint8 *)src,sizeof src);
    render_block(&q,&e,audio,256);
    ui_receive(&u);
    assert(u.sampler.meter[0]>0.5f && u.sampler.meter[1]>0.5f && audio[50]>0.35f);
    capture(&u,surface,renderer,"../input.bmp");
    press(&u,AUDITION);
    assert(atomic_load(&q.input.state)==CAP_ARMED);
    for (int i=0; i<100; i++) {
        for (int j=0; j<512; j++)
            src[j]=0.92f*sinf(0.05f*(j/2))*expf(-(i%25)*0.115f);
        capture_callback(&q.input,(Uint8 *)src,sizeof src);
        render_block(&q,&e,audio,256);
        ui_receive(&u);
    }
    press(&u,AUDITION);
    capture_callback(&q.input,(Uint8 *)src,sizeof src);
    ui_receive(&u);
    settle(&u);
    Sampler *a=&u.sampler;
    assert(a->panel==LIB_PANEL && a->slot==2 && bank.slot[2].frames==25600);
    assert(!memcmp(&song,&u.song,sizeof song));
    uint8_t wave[THUMB];
    sample_wave(&bank.slot[2],0,25600,wave,THUMB);
    assert(a->indexed && !memcmp(wave,a->entry[2].thumb,THUMB));
    chord(&u,NAV,DOWN); settle(&u);
    assert(a->panel==EDIT_PANEL);
    press(&u,RIGHT);
    chord(&u,L,RIGHT);
    assert(a->start==481 && u.screen==SAMPLE_PAGE);
    chord(&u,R,LEFT);
    press(&u,DOWN); press(&u,LEFT);
    press(&u,DOWN); press(&u,RIGHT); settle(&u);
    assert(a->view.last-a->view.first==12800);
    press(&u,LEFT);
    press(&u,DOWN); press(&u,RIGHT);
    settle(&u);
    assert(a->view.count==4 && a->normalise && a->start==480 && a->end==25120);
    u.message_until=0;
    capture(&u,surface,renderer,"../slices.bmp");
    capture(&u,surface,renderer,"../sample-edit.bmp");
    press(&u,EDIT); settle(&u);
    assert(a->slot==3 && bank.slot[3].frames==25600-960);
    Sample check={0};
    assert(sample_load(&check,"samples/03.wav") && check.frames==bank.slot[3].frames);
    assert(!memcmp(check.pcm,bank.slot[3].pcm,4*check.frames));
    a->edit_row=EDIT_UNDO; press(&u,EDIT); settle(&u);
    assert(a->slot==2 && a->undo==EMPTY && a->end==25600);
    press(&u,CLEAR);
    chord(&u,NAV,UP);
    press(&u,DOWN); press(&u,DOWN); press(&u,LEFT);
    assert(!a->monitor);
    chord(&u,NAV,UP); settle(&u);
    assert(a->panel==USE_PANEL);
    press(&u,LEFT); press(&u,EDIT);
    assert(u.song.instrument[simple_patch(&u.song,0)].slices.count==4);
    play_blocks(&u,&e,1);
    choose(&u,KEYS_MODE);
    assert(u.keys);
    button(&u,DOWN,true);
    assert(play_blocks(&u,&e,4)>0.01f && e.live[0].voice.patch.param[SLOT]==2);
    assert(e.live[0].voice.note==49 && e.live[0].voice.position==6400+1024);
    button(&u,DOWN,false);
    play_blocks(&u,&e,10);
    choose(&u,KEYS_MODE);
    choose(&u,SOUND); u.sound_row=PRESET;
    assert(u.screen==SOUND);
    press(&u,RIGHT);
    {   // Recording presets are one-shots at recorded pitch; synth presets have no slices.
        const Instrument *in=&u.song.instrument[simple_patch(&u.song,0)];
        bool rec=in->param[TYPE]==SAMPLE && in->param[SLOT]>=2;
        assert(rec ? in->slices.count==1 && !in->param[TRACKING] : !in->slices.count);
    }
    press(&u,LEFT);
    assert(u.song.instrument[simple_patch(&u.song,0)].param[SLOT]==2);
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    // Restore the blank synth track for live note and FIFO tests.
    u.song=song;
    press(&u,DOWN);
    for (int i=0; i<3; i++) press(&u,RIGHT);
    assert(u.track==7);
    assert(enqueue(&q,(Command){.type=SYNC},&song));
    ui_receive(&u);
    choose(&u,KEYS_MODE);
    press(&u,R);
    assert(u.octave==1 && u.keys && !u.screen);
    press(&u,L);
    chord(&u,MENU,HELP);
    assert(u.keys && u.help && !u.controls_help && !u.menu);
    capture(&u,surface,renderer,"../help-keys.bmp");
    assert(shown("HELP / KEYS"));
    tap(&u,HELP); assert(!u.help && u.keys);
    press(&u,START);
    press(&u,NAV);
    assert(u.notes);
    button(&u,EDIT,true);
    assert(play_blocks(&u,&e,30)>0.01f && e.live[0].track==7 && e.live[0].voice.note==67);
    u.message_until=0;
    capture(&u,surface,renderer,"../keys.bmp");
    button(&u,EDIT,false);
    press(&u,NAV);
    play_blocks(&u,&e,1);
    assert(!u.notes && u.song.order[0][7]==0 && u.song.phrase[0][0][0].note==67);
    choose(&u,UNDO_TAKE);
    assert(!memcmp(&u.song,&song,sizeof song));
    play_blocks(&u,&e,1);
    press(&u,START);
    choose(&u,KEYS_MODE);
    assert(!u.keys && !u.playing);
    play_blocks(&u,&e,1);

    const char *fifo="midiC7D2";
    assert(getenv("TUMBLEFLY_MIDI_GLOB") && !strcmp(getenv("TUMBLEFLY_MIDI_GLOB"),"midiC*D*"));
    remove(fifo);
    assert(!mkfifo(fifo,0600));
    assert(midi_start(&u.midi,&q,2));
    int fd=-1;
    for (int i=0; i<500 && fd<0; i++) { SDL_Delay(2); fd=open(fifo,O_WRONLY|O_NONBLOCK); }
    assert(fd>=0);
    press(&u,START);
    choose(&u,NOTE_RECORD);
    play_blocks(&u,&e,1);
    uint8_t chord[]={0x90,70,100,0x91,64,0xf8,95,67,120};
    assert(write(fd,chord,sizeof chord)==sizeof chord);
    for (int i=0; i<500 && atomic_load(&q.midi_head)<2; i++) SDL_Delay(2);
    assert(play_blocks(&u,&e,30)>0.01f && e.serial==2 && atomic_load(&q.last_note)==68);
    assert(e.live[0].track==7 && e.live[1].track==7 && u.armed_track==7);
    assert(!strcmp(u.midi_name,fifo));
    u.message_until=0;
    capture(&u,surface,renderer,"../midi.bmp");
    close(fd);
    unlink(fifo);
    for (int i=0; i<500 && u.midi_name[0]; i++) { SDL_Delay(2); ui_receive(&u); }
    play_blocks(&u,&e,1);
    assert(!u.midi_name[0] && e.live[0].voice.stage==TAIL);
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(!u.notes && u.song.order[0][7]==0 && u.song.order[0][0]==EMPTY && u.song.phrase[0][0][0].note==64 && u.song.phrase[0][0][1].note==67);
    assert(!mkfifo(fifo,0600));
    for (int i=0; i<400 && !u.midi_name[0]; i++) { SDL_Delay(10); ui_receive(&u); }
    assert(!strcmp(u.midi_name,fifo));
    midi_stop(&u.midi);
    unlink(fifo);
    u.midi_name[0]=0;
    before=u.song;
    press(&u,START);
    choose(&u,REC_JAM);
    assert(u.writer);
    u.message_until=0;
    int16_t expected[2*BLOCK];
    for (int i=0; i<375; i++) {
        if (i==100) button(&u,CLEAR,true);
        if (i==200) button(&u,CLEAR,false);
        capture_callback(&q.input,(Uint8 *)src,sizeof src);
        atomic_store(&q.input.gain,25);
        render_block(&q,&e,audio,BLOCK);
        if (i==150) for (int j=0; j<2*BLOCK; j++) expected[j]=(int16_t)(audio[j]*32767);
        ui_receive(&u);
    }
    assert(atomic_load(&q.jam.elapsed)==2*RATE);
    capture(&u,surface,renderer,"../rec.bmp");
    status_test(u.writer,surface,renderer);
    button(&u,MENU,true); press(&u,START); button(&u,MENU,false);
    assert(!u.writer && !u.menu && u.playing && !atomic_load(&q.jam.drops));
    assert(sample_load(&check,q.jam.path) && check.frames==2*RATE && !memcmp(check.pcm+300*BLOCK,expected,sizeof expected));
    remove(q.jam.path);
    choose(&u,SEQUENCE);
    assert(!memcmp(&u.song,&before,sizeof before));
    choose(&u,KEYS_MODE);
    assert(u.keys);
    choose(&u,SAMPLE_PAGE);
    assert(u.screen==SAMPLE_PAGE && !u.keys);
    SDL_Event lost={.adevice={.type=SDL_AUDIODEVICEREMOVED,.which=u.sampler.device,.iscapture=1}};
    input_event(&u,pad,&lost);
    assert(!u.sampler.device && !u.sampler.monitor);
    press(&u,CLEAR);
    choose(&u,SAMPLE_PAGE);
    assert(u.sampler.device);
    press(&u,CLEAR);
    choose(&u,REC_JAM);
    assert(u.writer);
    render_block(&q,&e,audio,BLOCK);
    ui_finish(&u);
    assert(sample_load(&check,q.jam.path) && check.frames==BLOCK);
    remove(q.jam.path);
    free(check.pcm);
    u.prefs.grid=2; u.prefs.channel=13; u.prefs.beats=4; u.prefs.gain=125;
    settings_save(&u);
    ui_init(&u,&q,&bank,&song);
    assert(u.prefs.grid==2 && u.prefs.channel==13 && u.prefs.beats==4 &&
           u.prefs.gain==125 && u.prefs.device[0] && access("settings.cfg.tmp",F_OK));
    remove("settings.cfg");
    bank_free(&bank);
    assert(chdir("../..")==0);
    puts("INPUT absent/present, monitor, injected capture, edit, slice, pads, keys take, undo, FIFO filter/chord/unplug, REC PCM/time/quit and preferences passed");
}

static void mic_test(SDL_Surface *surface, SDL_Renderer *renderer) {
    memset(&q,0,sizeof q);
    static UI u;
    static Song song;
    Bank bank={0};
    assert(capture_builtin("sUnXi") && capture_builtin("Internal CODEC") && capture_builtin("plughw:0,0"));
    assert(capture_builtin("card 0") && capture_builtin("hw:CARD=0,DEV=0"));
    assert(!capture_builtin("USB Audio CODEC") && !capture_builtin("FP-60X") && !capture_builtin("hw:01,0"));
    assert(!chdir("build/ui-fixture"));
    remove("samples/02.wav");
    remove("samples/03.wav");
    remove("settings.cfg");
    song_init(&song);
    ui_init(&u,&q,&bank,&song);
    choose(&u,SAMPLE_PAGE);
    Sampler *a=&u.sampler;
    Capture *c=&q.input;
    assert(a->device && !a->monitor && !monitor_warning(a) && !atomic_load(&c->duck));
    SDL_PauseAudioDevice(a->device,1);
    char label[288], device[256];
    strcpy(device,a->name);
    strcpy(a->name,"PIANO (USB)");
    strcpy(u.prefs.device,a->name);
    assert(!input_label(&u,label) && !strcmp(label,"REMEMBERED  PIANO (USB)"));
    capture(&u,surface,renderer,"../input-remembered.bmp");
    strcpy(a->name,"SUNXI-CODEC");
    a->builtin=true;
    SDL_AudioDeviceID running=a->device;
    ui_scan(&u,0);
    assert(a->device==running && SDL_GetAudioDeviceStatus(running)==SDL_AUDIO_PAUSED);
    assert(input_label(&u,label) && !strcmp(label,"PIANO (USB) - NOT CONNECTED, USING BUILT-IN MIC"));
    capture(&u,surface,renderer,"../input-fallback.bmp");
    strcpy(u.prefs.device,device);
    strcpy(a->name,device);
    a->builtin=false;
    // Count-in defaults to one bar, with the meter denominator as unit.
    for (int m=0; m<METERS; m++) {
        u.song.rhythm.meter=m;
        a->row=START_MODE;
        press(&u,LEFT);
        assert(u.prefs.beats==meters[m].beats);
        press(&u,AUDITION);
        assert(c->wait==(int)(bar_units(&u.song)/u.song.bpm));
        press(&u,AUDITION);
        float silence[2]={0};
        capture_feed(c,silence,1);
        ui_receive(&u);
        assert(atomic_load(&c->state)==CAP_IDLE);
        press(&u,RIGHT);
        assert(!u.prefs.beats);
    }
    a->row=RECORD_KEY;
    u.song.rhythm.meter=FOUR_FOUR;
    // Retain the dummy SDL handle and inject the Brick's name and channel levels.
    strcpy(a->name,"SUNXI-CODEC (hw:0,0)");
    press(&u,DOWN);
    press(&u,DOWN); press(&u,DOWN); press(&u,RIGHT); press(&u,LEFT);
    assert(a->builtin && !a->monitor && !monitor_warning(a) && atomic_load(&c->duck));
    assert(u.prefs.mode==INPUT_AUTO && !u.prefs.db && u.prefs.duck);
    press(&u,DOWN); press(&u,RIGHT);
    assert(a->row==CHANNEL_MODE && capture_mode(c)==INPUT_LEFT);
    press(&u,LEFT); press(&u,DOWN); press(&u,LEFT);
    assert(a->row==INPUT_GAIN && u.prefs.db==-1);
    press(&u,DOWN); press(&u,EDIT);
    assert(a->leveling && !atomic_load(&c->duck));
    static float src[2*LEVEL_SECONDS*RATE];
    for (int i=0; i<LEVEL_SECONDS*RATE; i++) {
        src[2*i]=0.25f*sinf(0.045f*i);
        src[2*i+1]=50/32767.f;
    }
    capture_feed(c,src,RATE);
    ui_receive(&u);
    assert(a->leveling && capture_mode(c)==INPUT_LEFT);
    capture(&u,surface,renderer,"../mic-listen.bmp");
    capture_feed(c,src,2*RATE-1);
    ui_receive(&u);
    assert(a->leveling && u.prefs.db==-1);
    capture_feed(c,src,1);
    settle(&u);
    assert(!a->leveling && u.prefs.db==6 && strstr(u.message,"+6 dB") && !bank.slot[2].pcm);
    static UI loaded;
    settings_load(&loaded);
    assert(loaded.prefs.db==6 && loaded.prefs.duck && loaded.prefs.mode==INPUT_AUTO);
    capture_feed(c,src,BLOCK);
    ui_receive(&u);
    assert(a->meter[0]>0.49f && a->meter[0]<0.51f && !a->clip_until);
    capture(&u,surface,renderer,"../mic-level.bmp");
    for (int i=0; i<4; i++) press(&u,UP);
    press(&u,EDIT);
    assert(a->monitor && !strcmp(monitor_warning(a),"SPEAKER FEEDS THE MIC: USE HEADPHONES"));
    assert(!strcmp(u.message,monitor_warning(a)));
    capture(&u,surface,renderer,"../mic-warning.bmp");
    float hot[]={-0.75f,0};
    capture_feed(c,hot,1);
    ui_receive(&u);
    assert(!SDL_TICKS_PASSED(SDL_GetTicks(),a->clip_until));
    capture(&u,surface,renderer,"../mic-clip.bmp");
    press(&u,EDIT);
    assert(!a->monitor && !monitor_warning(a));
    press(&u,UP); press(&u,UP);
    capture(&u,surface,renderer,"../sample-record.bmp");
    press(&u,EDIT);
    assert(atomic_load(&c->duck) && atomic_load(&c->state)==CAP_ARMED);
    for (int i=512; i<RATE; i++) src[2*i]*=.18f+.82f*expf(-.00055f*(i%8000));
    capture_feed(c,src,RATE);
    press(&u,AUDITION);
    capture_feed(c,src,BLOCK);
    ui_receive(&u);
    settle(&u);
    assert(a->panel==LIB_PANEL && bank.slot[2].channels==1 && bank.slot[2].frames==RATE);
    chord(&u,NAV,DOWN); settle(&u);
    assert(a->view.wave[1]>110);
    assert(bank.slot[2].pcm[35]>16000 && bank.slot[2].pcm[35]<16400);
    press(&u,RIGHT); settle(&u); press(&u,EDIT); settle(&u);
    Sample saved={0};
    assert(sample_load(&saved,"samples/03.wav") && saved.channels==1 && saved.frames==RATE-480);
    free(saved.pcm);
    chord(&u,NAV,UP); chord(&u,NAV,UP);
    press(&u,DOWN); press(&u,DOWN);
    press(&u,DOWN); press(&u,DOWN); press(&u,LEFT);
    assert(u.prefs.mode==INPUT_STEREO);
    press(&u,DOWN); press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
    assert(a->row==MIC_DUCK && !atomic_load(&c->duck));
    settings_load(&loaded);
    assert(loaded.prefs.db==6 && !loaded.prefs.duck && loaded.prefs.mode==INPUT_STEREO);
    press(&u,UP); press(&u,EDIT);
    capture_feed(c,src,BLOCK);
    sampler_disconnect(&u);
    ui_receive(&u);
    assert(!a->leveling && !a->device && !a->monitor && !atomic_load(&c->state) && u.prefs.db==6);
    ui_finish(&u);
    bank_free(&bank);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Built-in mic detection, monitor safety, three-second level, clip, mono edit, duck, settings and unplug passed");
}

static void cc0_pack(SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    Song song;
    Bank bank={0};
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    song_init(&song);
    song.enabled=1;
    song.source[0].param[SOURCE_TYPE]=TUMBLER;
    song.instrument[0]=preset_sound(PRESETS+1);
    assert(!pack_load(&bank,"absent"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    assert(strstr(u.message,"PACK MISSING"));
    capture(&u,s,r,"../pack-missing.bmp");
    choose(&u,SOUND); u.sound_row=PRESET;
    press(&u,EDIT);
    assert(u.category==CAT_STRINGS && !u.pick);
    press(&u,CLEAR);
    // Use real data when present. Otherwise exercise picker visibility with
    // the borrowed stand-ins, leaving the library and user slots empty.
    bool installed=!access("../soundpack/00.wav",F_OK);
    if (installed) assert(pack_load(&bank,".."));
    else bank.pack=true;
    q.bank=bank;
    press(&u,EDIT);
    assert(u.category==CAT_STRINGS && u.pick>0);
    capture(&u,s,r,"../pack-picker.bmp");
    press(&u,DOWN);
    press(&u,EDIT);
    Instrument *a=&u.song.instrument[simple_patch(&u.song,0)];
    assert(preset_id(a)==PRESETS+2 && !strcmp(preset_name(a),"Solo cello"));
    press(&u,LEFT);
    assert(preset_id(a)==PRESETS+1);
    play_blocks(&u,&e,1);
    press(&u,EDIT);
    for (int i=0; i<RECORDINGS && u.category!=CAT_LIVE; i++) press(&u,RIGHT);
    assert(u.category==CAT_LIVE);
    press(&u,DOWN);
    capture(&u,s,r,"../pack-kit.bmp");
    press(&u,EDIT);
    assert(preset_category(a)==CAT_LIVE && a->param[TRACKING]==0);
    press(&u,CLEAR);

    choose(&u,SOUND); u.sound_row=ENGINE_ROW;
    assert(u.screen==SOUND);
    while (patch_field(SAMPLE,u.sound_row-ENGINE_ROW)!=SLOT) press(&u,DOWN);
    int slot=a->param[SLOT];
    chord(&u,EDIT,RIGHT);
    assert(a->param[SLOT]==slot && strstr(u.message,"fixed"));
    u.message_until=0;
    capture(&u,s,r,"../pack-patch.bmp");
    u.sound_row=ENGINE_ROW;
    chord(&u,EDIT,RIGHT);
    assert(a->param[TYPE]==PLUCK && a->param[SLOT]<SAMPLES);
    ui_finish(&u);
    bank.pack=installed;
    bank_free(&bank);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Pack picker, missing warning, live kit and read-only slots passed");
}

static void auto_sampler(SDL_Surface *surface, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song;
    Bank bank={0};
    char dir[]="build/auto-ui-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    song_init(&song);
    song.enabled=1;
    song.source[0].param[SOURCE_TYPE]=BUTTERFLY;
    song.instrument[0]=preset_sound(REED);
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    Sampler *s=&u.sampler;
    AutoSampler *a=&u.automatic;
    assert(!SDL_InitSubSystem(SDL_INIT_AUDIO));
    choose(&u,SAMPLE_PAGE);
    assert(u.screen==SAMPLE_PAGE && s->device);
    SDL_PauseAudioDevice(s->device,1);
    u.ports=(MidiList){2,{{"Piano.0","midiC1D0",true,false},{"Keys.0","midiC2D0",true,false}}};
    chord(&u,NAV,AUDITION);
    AutoPlan *p=&a->job.plan;
    assert(s->dialog==AUTO_SETUP && auto_roots(p)==30 && !strcmp(a->port,"Piano.0"));
    strcpy(s->name,"Roland Digital Piano, USB Audio");
    s->meter[0]=.42f;
    s->meter[1]=.38f;
    capture(&u,surface,r,"../auto-setup.bmp");
    press(&u,HELP);
    capture(&u,surface,r,"../auto-help.bmp");
    press(&u,CLEAR);
    press(&u,EDIT);
    capture(&u,surface,r,"../auto-ports.bmp");
    press(&u,DOWN); press(&u,EDIT);
    assert(!strcmp(a->port,"Keys.0"));
    press(&u,DOWN); press(&u,EDIT);
    assert(s->dialog==AUTO_LIST && a->count);
    capture(&u,surface,r,"../auto-input.bmp");
    press(&u,EDIT);
    SDL_PauseAudioDevice(s->device,1);
    press(&u,DOWN); press(&u,EDIT);
    capture(&u,surface,r,"../auto-channel.bmp");
    press(&u,DOWN); press(&u,EDIT);
    assert(a->channel==2);
    press(&u,DOWN); press(&u,EDIT);
    capture(&u,surface,r,"../auto-keys.bmp");
    press(&u,RIGHT); press(&u,EDIT);
    assert(p->low==33);
    press(&u,DOWN); press(&u,LEFT);
    assert(p->high==107);
    press(&u,DOWN); press(&u,RIGHT); press(&u,RIGHT);
    assert(p->step==6);
    press(&u,DOWN); press(&u,LEFT);
    assert(p->layers==3);
    capture(&u,surface,r,"../auto-timing.bmp");
    press(&u,DOWN); press(&u,LEFT);
    press(&u,DOWN); press(&u,RIGHT);
    press(&u,DOWN); press(&u,EDIT);
    assert(p->hold==29 && p->tail==16 && p->loop);
    press(&u,DOWN); press(&u,EDIT);
    press(&u,AUDITION); press(&u,EDIT);
    capture(&u,surface,r,"../auto-name.bmp");
    press(&u,START);
    assert(!strcmp(p->name,"KEYS A"));
    press(&u,CLEAR); press(&u,UP);
    assert(s->row==AUTO_SAMPLE_ROW);
    strcpy(u.prefs.device,s->name);
    capture(&u,surface,r,"../auto-row.bmp");
    press(&u,EDIT);
    // Exercise the real worker, raw writer, capture callback and queue.
    // The dummy device is paused. The test supplies each block by hand.
    const char *file="midiC2D0";
    FILE *f=fopen(file,"wb");
    assert(f && !fclose(f) && midi_start(&u.midi,&q,0));
    for (int i=0; i<500 && u.ports.count!=1; i++) { ui_receive(&u); SDL_Delay(2); }
    assert(u.ports.count==1);
    strcpy(a->port,u.ports.port[0].id);
    p->low=p->high=60;
    p->layers=1; p->hold=5; p->tail=1;
    for (int run=0; run<3; run++) {
        press(&u,START);
        assert(s->dialog==AUTO_RUN && q.input.stream);
        bool hit=false;
        for (int i=0; i<1500 && a->thread; i++) {
            float src[2*BLOCK]={0};
            int phase=atomic_load(&a->job.phase);
            if (phase==AUTO_HOLD) {
                if (!hit && run==0 && atomic_load(&a->job.progress)>RATE/5) {
                    capture(&u,surface,r,"../auto-progress.bmp");
                    press(&u,CLEAR);
                } else if (!hit && run==2) sampler_disconnect(&u);
                if (run || atomic_load(&a->job.cancel)) hit=true;
                for (int k=0; k<2*BLOCK; k++) src[k]=.12f*sinf(.04f*(k/2));
            }
            if (s->device) capture_callback(&q.input,(Uint8 *)src,sizeof src);
            SDL_Delay(2);
            ui_receive(&u);
        }
        assert(hit && !a->thread && !q.input.stream && bank.maps==(run>0));
        const unsigned char expected[]={0xb1,64,0,0x91,60,90,0x81,60,0,0xb1,64,0,0xb1,123,0};
        unsigned char data[sizeof expected];
        f=fopen(file,"rb");
        assert(f && fread(data,1,sizeof data,f)==sizeof data && !memcmp(data,expected,sizeof data) && !fclose(f));
    }
    midi_stop(&u.midi);
    process_commands(&q,&e);
    assert(q.bank.maps==1 && q.bank.map[0]==bank.map[0] && !bank.slot[2].pcm);
    press(&u,CLEAR); press(&u,CLEAR);
    choose(&u,SOUND); u.sound_row=PRESET; press(&u,EDIT);
    assert(u.picker==PRESET_PICKER && u.category==CAT_BASS);
    press(&u,LEFT);
    assert(u.category==CAT_MAPS);
    capture(&u,surface,r,"../auto-picker.bmp");
    press(&u,EDIT);
    int slot=simple_patch(&u.song,0);
    assert(!strcmp(u.song.instrument[slot].folder,"KEYS A"));
    chord(&u,NAV,EDIT); press(&u,START);
    assert(u.sounds.count==1 && !strcmp(u.sounds.item[0].patch.folder,"KEYS A"));
    u.message_until=0;
    u.sound_row=PRESET;
    press(&u,EDIT);
    capture(&u,surface,r,"../auto-sound.bmp");
    press(&u,CLEAR);
    press(&u,CLEAR);
    process_commands(&q,&e);
    song=u.song;
    bank_free(&bank);
    history_free(&u.history);
    ui_init(&u,&q,&bank,&song);
    assert(strstr(u.message,"Missing KEYS A"));
    capture(&u,surface,r,"../auto-missing.bmp");
    assert(!chdir("../.."));
    puts("Auto-sample setup, device lists, cancel, save, disconnect, CC123, picker and My Sounds passed");
}

static void my_sounds(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static UI u;
    static Engine e;
    static Song song;
    Bank bank={0};
    song_init(&song);
    song.enabled=1;
    song.instrument[0]=preset_sound(SUN_BELL);
    song.instrument[0].param[CUTOFF]=4100;
    song.arpeg[0].mode=ARPEG_DOWN;
    for (int t=0; t<TRACKS; t++) song.source[t].param[PATCH_ID]=t;
    song.source[0].param[SOURCE_TYPE]=BUTTERFLY;
    char dir[]="build/my-fixture-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    assert(!pack_load(&bank,"."));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,SOUND); u.sound_row=PRESET; press(&u,EDIT);
    assert(!u.sounds.count && u.category==CAT_MALLET);
    for (int i=0; i<CAT_LIVE; i++) {
        press(&u,RIGHT);
        assert(u.category!=MY_SOUNDS);
    }
    press(&u,CLEAR);
    for (int i=PRESET; i<SAVE_SOUND_ROW; i++) press(&u,DOWN);
    assert(u.sound_row==SAVE_SOUND_ROW);
    capture(&u,s,r,"../my-save-row.bmp");
    press(&u,EDIT);
    assert(u.picker==SAVE_SOUND && !strcmp(u.sampler.draft,"SUN BELL 1"));
    capture(&u,s,r,"../my-save.bmp");
    press(&u,CLEAR);
    assert(!u.picker && !u.sounds.count && access("sounds",F_OK));
    press(&u,EDIT);
    u.song.instrument[0].param[CUTOFF]=3333; // Scene changed during typing.
    press(&u,START);
    assert(!u.playing && u.sounds.count==1 && u.sounds.item[0].patch.param[CUTOFF]==4100);
    press(&u,EDIT);
    assert(!strcmp(u.sampler.draft,"SUN BELL 2"));
    press(&u,AUDITION); press(&u,LEFT); press(&u,EDIT); // OK trims a trailing space
    assert(!u.picker && u.sounds.count==2 && !strcmp(u.sounds.item[0].name,"SUN BELL"));
    u.sound_row=PRESET;
    u.message_until=0;
    capture(&u,s,r,"../my-sound.bmp");
    press(&u,RIGHT);
    assert(u.song.instrument[0].param[CUTOFF]==4100 && u.song.arpeg[0].mode==ARPEG_DOWN);
    press(&u,RIGHT);
    assert(u.song.instrument[0].param[CUTOFF]==3333);
    press(&u,UP); press(&u,RIGHT);
    assert(preset_category(&u.song.instrument[0])==CAT_BASS);
    press(&u,LEFT);
    assert(my_sound_index(&u,&u.song.instrument[0])==0);
    press(&u,EDIT);
    assert(u.category==MY_SOUNDS && !u.pick);
    press(&u,AUDITION);
    assert(u.picker==RENAME_SOUND);
    capture(&u,s,r,"../my-rename.bmp");
    press(&u,AUDITION); press(&u,CLEAR);
    assert(!strcmp(u.sounds.item[0].name,"SUN BELL"));
    press(&u,AUDITION);
    for (int i=0; i<8; i++) press(&u,AUDITION);
    press(&u,START);
    assert(u.picker==RENAME_SOUND && strstr(u.message,"Enter"));
    press(&u,EDIT); press(&u,START);
    assert(u.picker==PRESET_PICKER && !strcmp(u.sounds.item[0].name,"A"));
    press(&u,DOWN); press(&u,AUDITION);
    strcpy(u.sampler.draft,"A");
    press(&u,START);
    assert(u.picker==RENAME_SOUND && strstr(u.message,"already"));
    strcpy(u.sampler.draft,"DEEP BELL");
    press(&u,START);
    chord(&u,NAV,AUDITION);
    assert(u.picker==DELETE_SOUND);
    capture(&u,s,r,"../my-delete.bmp");
    press(&u,CLEAR);
    assert(u.sounds.count==2 && u.pick==1);
    press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(!memcmp(e.song.instrument,song.instrument,sizeof song.instrument));
    choose(&u,SOUND); u.sound_row=ENGINE_ROW;
    assert(!selected_instrument(&u));
    apply_sound(&u,&u.song.instrument[0],CAT_MALLET,SUN_BELL);
    press(&u,DOWN);
    chord(&u,EDIT,RIGHT);
    chord(&u,NAV,EDIT);
    assert(u.picker==SAVE_SOUND && !strcmp(u.sampler.draft,"SUN BELL 1"));
    press(&u,CLEAR); press(&u,UP);
    apply_sound(&u,&u.song.instrument[0],CAT_STRINGS,PRESETS);
    capture(&u,s,r,"../my-patch.bmp");
    chord(&u,NAV,EDIT);
    assert(u.picker==SAVE_SOUND);
    strcpy(u.sampler.draft,"BRASS");
    press(&u,START);
    assert(!u.picker && u.sounds.count==3);
    Instrument rec=preset_sound(OLD_KICK);
    rec.param[SLOT]=2;
    bank.slot[2]=bank.slot[SAMPLES];
    assert(!sound_save(&u.sounds,"FIELD TAKE",&rec,&bank));
    bank.slot[2]=(Sample){0};
    sounds_scan(&u.sounds);
    assert(u.sounds.count==4 && sound_find(&u.sounds,"DEEP BELL")==2);
    apply_sound(&u,&u.song.instrument[0],CAT_BASS,REED);
    press(&u,EDIT); press(&u,AUDITION); press(&u,LEFT);
    assert(u.category==MY_SOUNDS && !u.pick);
    press(&u,DOWN);
    bank.pack=true;
    capture(&u,s,r,"../my-pack-ready.bmp");
    static KeyMap map={.name="PIANO",.roots=4,.layers=2};
    bank.map[0]=&map;
    bank.maps=1;
    assert(categories(&bank)+2==22);
    old_catalog=true;
    capture(&u,s,r,"../categories-19.bmp");
    old_catalog=false;
    capture(&u,s,r,"../categories-20.bmp");
    assert(shown("MY SOUNDS") && shown("INSTRUMENTS") && shown("Kit Live") && shown("Kit Rock") && !shown("Bass"));
    press(&u,LEFT);
    assert(u.category==CAT_MAPS);
    ui_draw(&u,r,0);
    assert(shown("PIANO"));
    press(&u,RIGHT);
    press(&u,DOWN);
    assert(u.category==MY_SOUNDS && u.pick==1);
    bank.maps=0;
    bank.map[0]=NULL;
    bank.pack=false;
    capture(&u,s,r,"../my-picker.bmp");
    press(&u,EDIT);
    assert(strstr(u.message,"PACK MISSING") && u.song.instrument[0].param[SLOT]==SAMPLES);
    capture(&u,s,r,"../my-pack-warning.bmp");
    press(&u,EDIT); press(&u,AUDITION); press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
    assert(strstr(u.message,"SAMPLE MISSING") && u.song.instrument[0].param[TYPE]==TRIANGLE);
    capture(&u,s,r,"../my-sample-warning.bmp");
    press(&u,EDIT); press(&u,AUDITION);
    assert(u.category==MY_SOUNDS && u.pick==3);
    press(&u,CLEAR);
    u.song.source[0].param[SOURCE_TYPE]=LOOP;
    u.song.instrument[0]=preset_sound(OLD_KICK);
    apply_sound(&u,&u.song.instrument[0],MY_SOUNDS,3);
    assert(strstr(u.message,"kept LOOP") && u.song.instrument[0].param[TYPE]==SAMPLE);
    u.song.source[0].param[SOURCE_TYPE]=BUTTERFLY;
    apply_sound(&u,&u.song.instrument[0],MY_SOUNDS,3);
    press(&u,EDIT); press(&u,AUDITION);
    while (u.sounds.count) { chord(&u,NAV,AUDITION); press(&u,EDIT); }
    assert(!u.picker && u.song.instrument[0].param[TYPE]==TRIANGLE);
    press(&u,EDIT); press(&u,AUDITION);
    for (int i=0; i<CAT_LIVE; i++) {
        press(&u,RIGHT);
        assert(u.category!=MY_SOUNDS);
    }
    press(&u,CLEAR);
    for (int i=0; i<SOUND_LIMIT; i++) {
        char name[24];
        snprintf(name,sizeof name,"SOUND %03d",i);
        assert(!sound_save(&u.sounds,name,&default_instrument,&bank));
    }
    chord(&u,NAV,EDIT);
    assert(!u.picker && strstr(u.message,"128"));
    capture(&u,s,r,"../my-limit.bmp");
    press(&u,EDIT); press(&u,AUDITION);
    while (u.category!=MY_SOUNDS) press(&u,LEFT);
    press(&u,UP);
    assert(u.pick==127);
    capture(&u,s,r,"../my-full.bmp");
    press(&u,CLEAR);
    while (u.sounds.count) assert(!sound_delete(&u.sounds,0));
    assert(!rmdir("sounds"));
    remove("settings.cfg");
    assert(!chdir("../..") && !rmdir(dir));
    puts("My Sounds: quick and engine save, name, picker, cycle, rename, delete, missing media and full bank passed");
}

static void sound_pack(SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    Song song;
    Bank bank={0};
    song_init(&song);
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    assert(!chdir("build/ui-fixture"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    press(&u,LEFT);
    assert(u.choice==SOUNDS_FILE);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==SOUNDS_FILE && song_bars(&u.song)==8);
    play_blocks(&u,&e,1);
    choose(&u,SOUND); u.sound_row=PRESET; press(&u,UP);
    assert(u.sound_row==CATEGORY && u.screen==SOUND);
    bool seen[PRESETS]={0};
    for (int c=0; c<CAT_LIVE; c++) {
        press(&u,RIGHT);
        press(&u,DOWN);
        Instrument *a=&u.song.instrument[simple_patch(&u.song,0)];
        int first=preset_id(a);
        assert(first!=EMPTY && preset_category(a)==(CAT_PLUCK+c+1)%CAT_LIVE);
        do {
            int id=preset_id(a);
            assert(id!=EMPTY && !seen[id] && !strcmp(preset_name(a),preset[id].name));
            seen[id]=true;
            press(&u,RIGHT);
            play_blocks(&u,&e,1);
        } while (preset_id(a)!=first);
        press(&u,UP);
    }
    for (int i=0; i<PRESETS; i++) assert(seen[i]);
    song=u.song;
    press(&u,EDIT);
    assert(u.picker==PRESET_PICKER);
    for (int i=0; i<CAT_LIVE; i++) {
        int list[ALL_PRESETS], n=preset_group(&bank,u.category,list);
        assert(n && (u.category<CAT_808 || n==(u.category==CAT_ROCK ? 13 : 5)));
        int first=u.pick;
        for (int j=0; j<n; j++) {
            assert(u.pick==(first+j)%n);
            press(&u,DOWN);
        }
        press(&u,RIGHT);
    }
    press(&u,CLEAR);
    assert(!u.picker && !memcmp(&song,&u.song,sizeof song));
    press(&u,DOWN);
    press(&u,EDIT);
    while (u.category!=CAT_BAROQUE) press(&u,RIGHT);
    capture(&u,s,r,"../baroque-presets.bmp");
    static UI keys_ui;
    keys_ui=u;
    for (int i=0; i<6; i++) {
        int id=(int[]){TIMPANI,GRAND,MANDOLIN,HARP,PLENUM,CELESTA}[i];
        const char *name=(const char *[]){"kettle","hammer","courses","harp","organ","bars"}[i];
        char path[64];
        keys_ui=u;
        keys_ui.category=preset[id].category;
        if (i<3) {
            int list[ALL_PRESETS], count=preset_group(&bank,keys_ui.category,list);
            for (int j=0; j<count; j++) if (list[j]==id) keys_ui.pick=j;
            snprintf(path,sizeof path,"../struck-%s-list.bmp",name);
            capture(&keys_ui,s,r,path);
        }
        keys_ui.picker=NO_PICKER;
        keys_ui.song.instrument[selected_instrument(&keys_ui)]=preset_sound(id);
        keys_ui.sound_row=sound_rows(&keys_ui)-1-2*plucked(keys_ui.song.instrument+selected_instrument(&keys_ui));
        snprintf(path,sizeof path,"../struck-%s.bmp",name);
        capture(&keys_ui,s,r,path);
        {
            if (i==3) keys_ui.sound_row--;
            keys_ui.help=true;
            snprintf(path,sizeof path,"../struck-%s-help.bmp",name);
            capture(&keys_ui,s,r,path);
        }
    }
    keys_ui=u;
    keys_ui.category=CAT_PLUCK;
    int guitars[ALL_PRESETS], plucks=preset_group(&bank,CAT_PLUCK,guitars);
    keys_ui.pick=plucks-8;
    assert(guitars[keys_ui.pick]==ALTO_GUITAR && guitars[keys_ui.pick+1]==CLASSICAL_GUITAR);
    capture(&keys_ui,s,r,"../courante-guitars.bmp");
    keys_ui.pick=plucks-4;
    capture(&keys_ui,s,r,"../llanos-presets.bmp");
    keys_ui.pick=plucks-2;
    capture(&keys_ui,s,r,"../llanos-requinto.bmp");
    keys_ui.category=CAT_DRUMS;
    keys_ui.pick=preset_group(&bank,CAT_DRUMS,guitars)-2;
    capture(&keys_ui,s,r,"../llanos-drums.bmp");
    keys_ui=u;
    keys_ui.category=CAT_WINDS;
    capture(&keys_ui,s,r,"../wind-presets.bmp");
    keys_ui.category=CAT_BRASS;
    keys_ui.pick=10;
    capture(&keys_ui,s,r,"../wind-brass.bmp");
    keys_ui.picker=NO_PICKER;
    for (int i=0; i<3; i++) {
        Instrument *wind=keys_ui.song.instrument+selected_instrument(&keys_ui);
        *wind=preset_sound((int[]){ALTO_RECORDER,CLARINET,TROMBONE}[i]);
        keys_ui.sound_row=sound_rows(&keys_ui)-1;
        capture(&keys_ui,s,r,(const char *[]){"../wind-jet.bmp","../wind-reed.bmp","../wind-lip.bmp"}[i]);
    }
    keys_ui.help=true;
    capture(&keys_ui,s,r,"../wind-help.bmp");
    keys_ui=u;
    keys_ui.category=CAT_STRINGS;
    keys_ui.pick=9;
    capture(&keys_ui,s,r,"../bow-presets.bmp");
    keys_ui.picker=NO_PICKER;
    keys_ui.song.instrument[selected_instrument(&keys_ui)]=preset_sound(VIOLIN_SECTION);
    keys_ui.sound_row=sound_rows(&keys_ui)-1;
    capture(&keys_ui,s,r,"../bow-settings.bmp");
    keys_ui.help=true;
    capture(&keys_ui,s,r,"../bow-help.bmp");
    keys_ui=u;
    keys_ui.picker=NO_PICKER;
    keys_ui.song.instrument[selected_instrument(&keys_ui)]=preset_sound(HARPSICHORD_DOUBLE);
    keys_ui.sound_row=sound_rows(&keys_ui)-1;
    capture(&keys_ui,s,r,"../baroque-register.bmp");
    keys_ui.help=true;
    capture(&keys_ui,s,r,"../baroque-help.bmp");
    while (u.category!=CAT_808) press(&u,RIGHT);
    press(&u,DOWN); press(&u,DOWN); press(&u,RIGHT);
    assert(u.pick==2 && u.category==CAT_ROOM);
    capture(&u,s,r,"../kit-picker.bmp");
    while (u.category!=CAT_ROCK) press(&u,RIGHT);
    assert(u.pick==2);
    capture(&u,s,r,"../rock-kit.bmp");
    for (int i=0; i<10; i++) press(&u,DOWN);
    capture(&u,s,r,"../rock-plates.bmp");
    press(&u,LEFT);
    assert(u.category==CAT_GLITCH && u.pick==0);
    while (u.category!=CAT_CHOIR) press(&u,LEFT);
    press(&u,DOWN);
    capture(&u,s,r,"../preset-picker.bmp");
    press(&u,EDIT);
    Instrument *inst=&u.song.instrument[simple_patch(&u.song,0)];
    assert(!u.picker && inst->param[TYPE]==VOICE && inst->param[FILTER_TYPE]==LADDER);
    press(&u,DOWN); press(&u,DOWN);
    assert(u.sound_row==TONE_ROW);
    capture(&u,s,r,"../sound-tone.bmp");
    press(&u,EDIT);
    assert(u.picker==TONE_EDITOR && !u.pick);
    for (int i=0; i<FILTERS; i++) {
        press(&u,RIGHT);
        assert(inst->param[FILTER_TYPE]==i);
    }
    press(&u,DOWN); press(&u,DOWN); press(&u,RIGHT);
    assert(inst->param[VOWEL]==30);
    capture(&u,s,r,"../tone-editor.bmp");
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    assert(!u.picker && e.song.instrument[simple_patch(&e.song,0)].param[VOWEL]==30);
    press(&u,CLEAR);

    choose(&u,SOUND); u.sound_row=ENGINE_ROW;
    assert(u.screen==SOUND);
    press(&u,EDIT);
    assert(u.picker==ENGINE_PICKER);
    capture(&u,s,r,"../engine-picker.bmp");
    press(&u,AUDITION);
    assert(u.picker==PRESET_PICKER);
    press(&u,CLEAR);
    press(&u,EDIT);
    while (u.pick!=CHIP) press(&u,RIGHT);
    press(&u,EDIT);
    assert(!u.picker && u.song.instrument[selected_instrument(&u)].param[TYPE]==CHIP);
    play_blocks(&u,&e,1);
    press(&u,DOWN);
    assert(patch_field(CHIP,u.sound_row-ENGINE_ROW)==GAIN);
    press(&u,DOWN);
    assert(patch_field(CHIP,u.sound_row-ENGINE_ROW)==TRIM);
    int *trim=&u.song.instrument[selected_instrument(&u)].param[TRIM];
    chord(&u,NAV,CLEAR);
    assert(!*trim);
    press(&u,RIGHT);
    chord(&u,EDIT,UP);
    assert(*trim==11);
    u.message_until=0;
    capture(&u,s,r,"../sound-trim.bmp");
    press(&u,HELP);
    capture(&u,s,r,"../sound-trim-help.bmp");
    press(&u,CLEAR);
    chord(&u,EDIT,UP); chord(&u,EDIT,UP);
    assert(*trim==24);
    for (int j=0; j<4; j++) chord(&u,EDIT,DOWN);
    assert(*trim==-12);
    play_blocks(&u,&e,1);
    assert(e.song.instrument[selected_instrument(&u)].param[TRIM]==-12);
    chord(&u,NAV,CLEAR);
    assert(!*trim);
    press(&u,UP); press(&u,UP);
    assert(u.sound_row==ENGINE_ROW);
    play_blocks(&u,&e,1);
    bool covered[PARAMS]={0};
    for (int type=0; type<TYPES; type++) {
        bool seen[PARAMS]={0};
        for (int i=0; i<patch_rows(type); i++) {
            int f=patch_field(type,i);
            assert((unsigned)f<PARAMS && !seen[f]);
            seen[f]=covered[f]=true;
        }
        assert(seen[FILTER_TYPE] && seen[TRIM]);
        for (int f=TYPE; f<WIDTH; f++) assert(seen[f]);
        if (type==PULSE) assert(seen[WIDTH]);
        if (type==FM) assert(seen[RATIO] && seen[INDEX]);
        if (type==GRANULAR) assert(seen[GRAIN_MS] && seen[GRAIN_DENSITY] && seen[GRAIN_POS] && seen[SPRAY]);
        if (type==PLUCK) assert(seen[DAMPING] && seen[BRIGHTNESS] && seen[PICK] && seen[STRETCH]);
    }
    for (int f=0; f<PARAMS; f++) assert(covered[f]);
    const char *file[]={"sample","pluck","drum","wavetable","supersaw","organ","mallet","granular",
                        "ensemble","voice","pipe","membrane","analog","chip"};
    int *p=u.song.instrument[selected_instrument(&u)].param;
    for (int t=SAMPLE; t<TYPES; t++) {
        while (p[TYPE]!=t) chord(&u,EDIT,p[TYPE]<t ? RIGHT : LEFT);
        play_blocks(&u,&e,1);
        assert(u.sound_row==ENGINE_ROW);
        int n=patch_rows(t);
        for (int i=1; i<n; i++) {
            press(&u,DOWN);
            assert(u.sound_row==ENGINE_ROW+i);
            int f=patch_field(t,i), old=p[f], d=old==param_max[f] ? -1 : 1;
            chord(&u,EDIT,d==1 ? RIGHT : LEFT);
            assert(p[f]==old+d);
            play_blocks(&u,&e,1);
            if (t!=SAMPLE || (f!=LOOP_ON && f!=ZONES)) chord(&u,EDIT,d==1 ? LEFT : RIGHT);
        }
        if (t==SAMPLE) {
            p[ZONES]=4;
            p[SLOT4]=1;
        }
        char path[64];
        snprintf(path,sizeof path,"../patch-%s.bmp",file[t-SAMPLE]);
        u.message_until=0;
        capture(&u,s,r,path);
        for (int j=n-1; j<sound_rows(&u); j++) press(&u,DOWN);
        play_blocks(&u,&e,1);
    }
    u.sound_row=PRESET;
    press(&u,EDIT);
    while (u.category!=CAT_STRINGS) press(&u,RIGHT);
    while (u.pick!=7) press(&u,DOWN);
    press(&u,EDIT);
    play_blocks(&u,&e,1);
    Instrument *bow=u.song.instrument+selected_instrument(&u);
    assert(preset_id(bow)==SOLO_VIOLIN && tone_rows(&u,ENSEMBLE)==3);
    for (int j=0; j<BOW_FIELDS; j++) {
        u.sound_row=sound_rows(&u)-BOW_FIELDS+j;
        assert(piece_field(bow,u.sound_row-ENGINE_ROW)==BOW_FIELD+j);
        int before=bow->orch.value[j], d=before==bow_max[j] ? -1 : 1;
        chord(&u,EDIT,d>0 ? RIGHT : LEFT);
        assert(bow->orch.value[j]==before+d);
        chord(&u,MENU,LEFT);
        assert(bow->orch.value[j]==before);
        chord(&u,MENU,RIGHT);
        assert(bow->orch.value[j]==before+d);
        chord(&u,NAV,CLEAR);
        assert(bow->orch.value[j]==before);
        play_blocks(&u,&e,1);
    }
    u.sound_row=ENGINE_ROW;
    chord(&u,EDIT,RIGHT);
    assert(!bow->orch.model && bow->param[TYPE]==VOICE);
    for (int id=SOPRANINO; id<HARP; id++) {
        *bow=preset_sound(id);
        history_reset(&u);
        for (int row=ENGINE_ROW+WIDTH+2; row<sound_rows(&u); row++) {
            u.sound_row=row;
            int j=piece_field(bow,row-ENGINE_ROW)-BOW_FIELD;
            if (bow->orch.model==ORCH_KETTLE) {
                int f=j+BOW_FIELD;
                assert(f==SKIN_DAMP || f==STRIKE);
                int before=bow->param[f];
                chord(&u,EDIT,RIGHT);
                assert(bow->param[f]==before+1);
                chord(&u,MENU,LEFT);
                assert(bow->param[f]==before);
                chord(&u,MENU,RIGHT);
                assert(bow->param[f]==before+1);
                chord(&u,NAV,CLEAR);
                assert(bow->param[f]==before);
                play_blocks(&u,&e,1);
                continue;
            }
            if (j+BOW_FIELD==SNAP_FIELD || j+BOW_FIELD==KEYS_FIELD) {
                chord(&u,EDIT,RIGHT);
                assert(j+BOW_FIELD==SNAP_FIELD ? bow->snap==1 : u.strum_keys[u.track]);
                chord(&u,NAV,CLEAR);
                assert(!bow->snap && !u.strum_keys[u.track]);
                play_blocks(&u,&e,1);
                continue;
            }
            assert(j>=0 && j<BOW_FIELDS && (bow->orch.model!=ORCH_JET || j!=WIND_EXTRA));
            int before=bow->orch.value[j];
            chord(&u,EDIT,RIGHT);
            assert(bow->orch.value[j]==before+1);
            chord(&u,MENU,LEFT);
            assert(bow->orch.value[j]==before);
            chord(&u,MENU,RIGHT);
            assert(bow->orch.value[j]==before+1);
            chord(&u,NAV,CLEAR);
            assert(bow->orch.value[j]==before);
            play_blocks(&u,&e,1);
        }
    }
    choose(&u,MATRIX);
    u.mod_column=DEST;
    u.song.mod[0][DEST]=MOD_BODY;
    chord(&u,EDIT,RIGHT);
    assert(u.song.mod[0][DEST]==MOD_POSITION);
    ui_finish(&u);
    remove("settings.cfg");
    bank_free(&bank);
    assert(!chdir("../.."));
    puts("Sounds menu, all preset rows, engine controls, zones and new MODS passed");
}

static void lit_swarm(UI *u, Engine *e) {
    for (int i=0; i<600; i++) {
        for (int j=0; j<FLIES; j++) if (u->live.scene[1].glow[j]>0.8f) return;
        play_blocks(u,e,1);
    }
    assert(0);
}

static void tools_song(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    press(&u,LEFT); press(&u,LEFT);
    assert(u.choice==TOOLS_FILE);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==TOOLS_FILE && song_bars(&u.song)==12 && u.song.enabled==15);
    press(&u,START);
    assert(play_blocks(&u,&e,1060)>0.01f);
    u.message_until=0;
    lit_swarm(&u,&e);
    capture(&u,s,r,"../tools-play.bmp");
    const char *sound[]={"../sound-orrery.bmp","../sound-fireflies.bmp","../sound-life.bmp"};
    for (int i=0; i<3; i++) {
        if (i) press(&u,RIGHT);
        int type=ORRERY+i, *p=u.song.source[i].param;
        assert(u.track==i && p[SOURCE_TYPE]==type && u.live.scene[i].type==type);
        choose(&u,SOURCE); tool_field(&u,tool_parameter(type,0));

        capture(&u,s,r,sound[i]);
        for (int j=0; j<3; j++) {
            int f=tool_parameter(type,j), value=p[f];
            tool_field(&u,f);
            chord(&u,EDIT,RIGHT);
            assert(p[f]>value);
            chord(&u,EDIT,LEFT);
            assert(p[f]==value);
            press(&u,DOWN);
        }
        if (type==FIREFLIES) {
            double phase=e.generator[i].phase[0];
            press(&u,AUDITION);
            play_blocks(&u,&e,1);
            assert(p[SCATTER]==1 && fabs(phase-e.generator[i].phase[0])>0.01);
        }
        press(&u,CLEAR);
        play_blocks(&u,&e,1);
        u.message_until=0;
    }

    choose(&u,SOURCE);
    press(&u,LEFT); press(&u,LEFT);
    const char *full[]={"../orrery.bmp","../fireflies.bmp","../life.bmp"};
    for (int i=0; i<3; i++) {
        if (i) press(&u,RIGHT);
        int type=ORRERY+i, *p=u.song.source[i].param;
        assert(u.track==i && p[SOURCE_TYPE]==type);
        play_blocks(&u,&e,30);
        if (type==FIREFLIES) lit_swarm(&u,&e);
        if (type==LIFE) for (int k=0; k<500 && (!u.live.scene[i].sounding || u.live.scene[i].glow[0]<0.5f); k++)
            play_blocks(&u,&e,1);
        capture(&u,s,r,full[i]);
        for (int j=1; j<source_rows(type); j++) {
            press(&u,DOWN);
            if (j<8) continue;
            int f=source_field(&u,j), value=p[f];
            int d=value==source_max[f] ? LEFT : RIGHT;
            chord(&u,EDIT,d);
            assert(p[f]!=value);
            chord(&u,EDIT,d==LEFT ? RIGHT : LEFT);
            assert(p[f]==value);
            play_blocks(&u,&e,1);
        }
    }
    press(&u,AUDITION);
    assert(u.drawing);
    chord(&u,EDIT,CLEAR);
    play_blocks(&u,&e,1);
    assert(!u.live.scene[2].population);
    chord(&u,NAV,EDIT);
    play_blocks(&u,&e,1);
    assert(u.live.scene[2].population && !u.help);
    for (int i=0; i<6; i++) press(&u,RIGHT);
    for (int i=0; i<4; i++) press(&u,UP);
    uint8_t expected[STEPS];
    memcpy(expected,u.live.scene[2].cells,STEPS);
    expected[6]^=16;
    expected[7]^=16;
    press(&u,EDIT);
    press(&u,RIGHT);
    press(&u,EDIT);
    play_blocks(&u,&e,1);
    assert(u.cell_y==4 && u.cell_x==7 && u.song.source[2].param[DRAWN]);
    assert(!memcmp(expected,u.live.scene[2].cells,STEPS));
    assert(!memcmp(u.song.source[2].cells,u.live.scene[2].cells,STEPS));
    capture(&u,s,r,"../life-draw.bmp");
    press(&u,AUDITION);
    assert(!u.drawing);
    choose(&u,MATRIX);
    capture(&u,s,r,"../tools-mods.bmp");
    assert(u.screen==MATRIX);
    chord(&u,EDIT,UP);
    assert(u.song.mod[0][FROM]==signal_base(1));
    press(&u,START);
    play_blocks(&u,&e,1);
    choose(&u,SOURCE);
    press(&u,AUDITION);
    assert(u.drawing && !u.playing);
    chord(&u,EDIT,CLEAR);
    press(&u,EDIT); press(&u,LEFT); press(&u,EDIT);
    assert(u.song.source[2].cells[6]==16 && u.song.source[2].cells[7]==16);
    play_blocks(&u,&e,1);
    choose(&u,HOME);
    song=u.song;
    choose(&u,RANDOMISE);
    for (int i=0; i<3; i++)
        assert(memcmp(&song.source[i],&u.song.source[i],sizeof(Source)));
    assert(!memcmp(song.source[2].cells,u.song.source[2].cells,STEPS));
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Tools menu, cycle, TOOL, full controls, scatter, Life drawing, Mods and Randomise passed");
}

static void tutorial_song(SDL_Surface *surface, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    transfer_ticks=10000;
    assert(sample_load(&bank.slot[1],"../../app/samples/01.wav"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    assert(u.prefs.captions);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(TUTORIAL_FILE); i++) press(&u,LEFT);
    assert(u.choice==TUTORIAL_FILE);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==TUTORIAL_FILE && song_bars(&u.song)==92);
    press(&u,START);
    assert(play_blocks(&u,&e,24)>.01f);
    ui_update(&u);
    capture(&u,surface,r,"../caption-play.bmp");
    assert(shown("Welcome to Slip Angle! Count the kicks"));
    ui_message(&u,"Test error");
    ui_update(&u);
    ui_draw(&u,r,0);
    assert(shown("Test error") && !shown("Welcome to Slip Angle! Count the kicks"));
    transfer_ticks+=3601;
    ui_update(&u);
    ui_draw(&u,r,0);
    assert(shown("On PLAY tap L for VIEW to see each hit"));
    u.screen=VIEW;
    ui_update(&u);
    capture(&u,surface,r,"../caption-view.bmp");
    assert(shown("Welcome to Slip Angle! Count the kicks"));
    u.view.fullscreen=true;
    ui_draw(&u,r,0);
    assert(!shown("Welcome to Slip Angle! Count the kicks"));
    u.view.fullscreen=false;
    choose(&u,CAPTION_SETTING);
    assert(!u.prefs.captions);
    capture(&u,surface,r,"../caption-menu.bmp");
    press(&u,HELP);
    press(&u,RIGHT);
    capture(&u,surface,r,"../caption-menu-help.bmp");
    assert(shown("A TO SHOW OR HIDE SONG TIPS"));
    press(&u,HELP);
    press(&u,MENU);
    ui_draw(&u,r,0);
    assert(!shown("Welcome to Slip Angle! Count the kicks"));
    u.screen=HOME;
    ui_draw(&u,r,0);
    assert(!shown("On PLAY tap L for VIEW to see each hit"));
    press(&u,START);
    u.screen=ARRANGE;
    ui_update(&u);
    ui_draw(&u,r,0);
    assert(!shown("Welcome to Slip Angle! Count the kicks"));
    u.prefs.captions=1;
    settings_load(&u);
    assert(!u.prefs.captions);
    choose(&u,CAPTION_SETTING);
    press(&u,MENU);
    ui_update(&u);
    capture(&u,surface,r,"../caption-arrange.bmp");
    assert(shown("Welcome to Slip Angle! Count the kicks"));
    transfer_ticks+=7201;
    ui_draw(&u,r,0);
    assert(shown("T2 hats tick between the kicks"));
    press(&u,RIGHT);
    ui_update(&u);
    assert(u.block==1);
    press(&u,UP); press(&u,UP);
    assert(u.arrange_row==START_ROW);
    press(&u,RIGHT);
    assert(u.song.arrangement.scene[1].row==2);
    capture(&u,surface,r,"../caption-row.bmp");
    press(&u,HELP);
    capture(&u,surface,r,"../caption-row-help.bmp");
    assert(shown("FIRST SEQUENCE ROW / LEFT-RIGHT"));
    press(&u,HELP);
    ui_history(&u,false);
    assert(u.song.arrangement.scene[1].row==1);
    ui_history(&u,true);
    assert(u.song.arrangement.scene[1].row==2);
    chord(&u,NAV,AUDITION);
    press(&u,EDIT);
    assert(u.song.arrangement.scene[1].row==2 && u.song.arrangement.scene[1].caption[0].bar==1);
    chord(&u,NAV,EDIT);
    assert(u.song.arrangement.order[2]==1);
    u.arrange_row=TIMELINE;
    Caption *list=u.song.arrangement.scene[1].caption;
    for (int j=0; j<CAPTIONS; j++)
        list[j]=(Caption){j+1,{"0123456789012345678901234567890123456789","0123456789012345678901234567890123456789"}};
    capture(&u,surface,r,"../caption-width.bmp");
    ui_finish(&u);
    bank_free(&bank);
    transfer_ticks=0;
    remove("settings.cfg");
    assert(!chdir("../.."));
}

static void lesson(SDL_Surface *surface, SDL_Renderer *r, bool rime) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    transfer_ticks=10000;
    assert(sample_load(&bank.slot[1],"../../app/samples/01.wav"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    press(&u,LEFT); assert(u.choice==SOUNDS_FILE);
    press(&u,RIGHT); assert(!u.choice);
    int file=rime ? TUTORIAL3_FILE : TUTORIAL2_FILE, slots=rime ? 135 : 96;
    for (int i=0; i<NEW_FILE-file; i++) press(&u,LEFT);
    assert(u.choice==file);
    press(&u,EDIT);
    assert(u.menu==CONFIRM_LOAD);
    press(&u,CLEAR);
    assert(!u.menu && !u.song.arrangement.length);
    choose(&u,LOAD_SONG);
    if (rime) press(&u,LEFT);
    press(&u,LEFT); press(&u,LEFT); assert(u.choice==16);
    press(&u,RIGHT); assert(u.choice==TUTORIAL_FILE);
    press(&u,RIGHT); assert(u.choice==TUTORIAL2_FILE);
    if (rime) { press(&u,RIGHT); assert(u.choice==file); }
    capture(&u,surface,r,rime ? "../caption-rime-load.bmp" : "../caption-low-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==file && song_bars(&u.song)==slots);
    u.screen=SEQUENCE;
    u.cursor[SEQUENCE]=0;
    capture(&u,surface,r,rime ? "../caption-rime-file.bmp" : "../caption-low-file.bmp");
    assert(shown(rime ? "TUTORIAL 3" : "TUTORIAL 2"));
    u.screen=VIEW;
    u.prefs.view_mode=VIEW_WATERFALL;
    capture(&u,surface,r,rime ? "../caption-rime-waterfall.bmp" : "../caption-low-waterfall.bmp");
    assert(shown(rime ? "WATERFALL/TUTORIAL 3" : "WATERFALL/TUTORIAL 2"));
    u.screen=HOME;
    press(&u,START);
    float audio[512];
    for (int i=0; i<12; i++) for (int j=0; j<CAPTIONS; j++) {
        const Caption *c=&u.song.arrangement.scene[i].caption[j];
        if (!c->bar) break;
        // Reach the cue on the real transport, freeze the UI clock between visits.
        u.screen=!rime && (i==5 || i==6) ? VIEW : HOME;
        ui_update(&u);
        do {
            render_block(&q,&e,audio,256);
            ui_receive(&u);
            assert(!e.finished);
        } while (u.live.letter!=i || u.live.bar!=c->bar-1);
        ui_update(&u);
        assert(u.cue.index==j+1);
        if (u.screen==VIEW) {
            u.prefs.view_mode=i==5+j ? VIEW_EQ : VIEW_SCOPE;
            for (int k=0; k<10; k++) {
                for (int n=0; n<6; n++) render_block(&q,&e,audio,256);
                transfer_ticks+=32;
                ui_update(&u);
                view_frame(&u,transfer_ticks);
            }
            const char *images[]={"../caption-low-f-eq.bmp","../caption-low-f-scope.bmp",
                                  "../caption-low-g-scope.bmp","../caption-low-g-eq.bmp"};
            capture(&u,surface,r,images[2*(i-5)+j]);
            assert(shown(c->line[0]) && shown(c->line[1]));
            u.view.fullscreen=true;
            ui_draw(&u,r,0);
            assert(!shown(c->line[0]));
            u.view.fullscreen=false;
            u.screen=HOME;
        }
        if (!i && !j) {
            capture(&u,surface,r,rime ? "../caption-rime-play.bmp" : "../caption-low-play.bmp");
            if (rime) {
                press(&u,HELP);
                ui_draw(&u,r,0);
                assert(!shown(c->line[0]));
                press(&u,HELP);
            }
            u.recording=true;
            ui_draw(&u,r,0);
            assert(shown("REC TOOL") && shown(c->line[0]));
            u.recording=false;
            ui_message(&u,"Load error");
            transfer_ticks+=500;
            ui_update(&u); ui_draw(&u,r,0);
            assert(shown("Load error") && !shown(c->line[0]) && !u.cue.elapsed);
            u.message_until=0;
        }
        for (int line=0; line<2; line++) {
            ui_update(&u);
            ui_draw(&u,r,0);
            assert(shown(c->line[line]));
            int scale=u.prefs.ui_scale;
            u.prefs.ui_scale=UI_SMALL;
            ui_draw(&u,small_renderer,0);
            ui_draw(&u,square_renderer,0);
            u.prefs.ui_scale=scale;
            if (!line) {
                u.screen=VIEW;
                ui_draw(&u,r,0);
                assert(shown(c->line[0]) && shown(c->line[1]));
                if (rime && i==9 && j==2) {
                    for (int k=0; k<12; k++) {
                        for (int n=0; n<6; n++) render_block(&q,&e,audio,256);
                        transfer_ticks+=32;
                        ui_update(&u);
                        view_frame(&u,transfer_ticks);
                    }
                    capture(&u,surface,r,"../caption-rime-pass.bmp");
                    u.view.fullscreen=true;
                    ui_draw(&u,r,0);
                    assert(!shown(c->line[0]) && !shown(c->line[1]));
                    u.view.fullscreen=false;
                }
                u.prefs.ui_scale=UI_SMALL;
                ui_draw(&u,small_renderer,0);
                ui_draw(&u,square_renderer,0);
                u.prefs.ui_scale=scale;
                u.screen=HOME;
            }
            if (line && !i && !j) capture(&u,surface,r,rime ? "../caption-rime-tip.bmp" : "../caption-low-tip.bmp");
            if (!rime && line && i==9 && j) capture(&u,surface,r,"../caption-low-fill.bmp");
            transfer_ticks+=3600;
        }
        ui_update(&u);
        assert(!u.cue.index);
        if (!rime && i==9 && j) for (int first=0; first<2; first++) {
            button(&u,MENU,true); button(&u,EDIT,true);
            play_blocks(&u,&e,1);
            assert(e.fill && atomic_load(&q.fill));
            button(&u,first ? MENU : EDIT,false);
            play_blocks(&u,&e,1);
            assert(!e.fill && !atomic_load(&q.fill));
            button(&u,first ? EDIT : MENU,false);
        }
    }
    press(&u,START); play_blocks(&u,&e,1);
    press(&u,START); play_blocks(&u,&e,2);
    ui_update(&u);
    assert(u.cue.index==1 && !u.live.letter);
    press(&u,START); play_blocks(&u,&e,1);
    u.screen=ARRANGE; u.arrange_row=TIMELINE;
    for (int i=0; i<12; i++) {
        u.block=i;
        ui_update(&u);
        for (int j=0; j<CAPTIONS; j++) {
            const Caption *c=&u.song.arrangement.scene[i].caption[j];
            if (!c->bar) break;
            ui_draw(&u,r,0);
            assert(shown(c->line[0]) && shown(c->line[1]));
            int scale=u.prefs.ui_scale;
            u.prefs.ui_scale=UI_SMALL;
            ui_draw(&u,small_renderer,0);
            ui_draw(&u,square_renderer,0);
            u.prefs.ui_scale=scale;
            transfer_ticks+=7200;
        }
    }
    u.block=9;
    ui_update(&u); transfer_ticks+=7200;
    capture(&u,surface,r,rime ? "../caption-rime-preview.bmp" : "../caption-low-preview.bmp");
    assert(shown(u.song.arrangement.scene[9].caption[1].line[0]));
    u.prefs.captions=false;
    ui_draw(&u,r,0);
    assert(!shown(u.song.arrangement.scene[9].caption[1].line[0]));
    if (rime) {
        // From D, follow the first link on the left guitar and isolate it.
        u.block=3;
        ui_update(&u);
        choose(&u,SEQUENCE);
        u.cursor[SEQUENCE]=3+3;
        u.track=4;
        chord(&u,NAV,RIGHT);
        assert(u.screen==CHAIN && selected_chain(&u)==0x43);
        u.cursor[CHAIN]=0;
        chord(&u,NAV,RIGHT);
        assert(u.screen==PHRASE && selected_phrase(&u)==0x47);
        chord(&u,NAV,HELP);
        assert(u.vary.prompt && u.vary.edit.copy==V_HERE);
        press(&u,EDIT); press(&u,EDIT);
        play_blocks(&u,&e,2);
        assert(!strcmp(e.song.title,"Rime Meridian v1") && e.song.order[3][4]==0x45);
        assert(e.song.chain[0x45][0]==0x4f && e.song.order[4][4]==0x43 && e.song.order[11][4]==0x43);
        press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
        assert(selected_phrase(&u)==0x4f);
        ui_history(&u,false);
        play_blocks(&u,&e,1);
        assert(selected_phrase(&u)==0x47 && !*u.song.title);
    }
    choose(&u,SAVE_SONG);
    for (int i=1; i<=16; i++) {
        assert(u.save_slot==i);
        press(&u,RIGHT);
    }
    assert(u.save_slot==1);
    press(&u,LEFT); assert(u.save_slot==16);
    press(&u,EDIT); press(&u,EDIT);
    char error[128];
    assert(u.file==16 && song_load(&song,"songs/16.tfly",error,sizeof error));
    assert(song_bars(&song)==slots && song.arrangement.scene[9].caption[1].bar==(rime ? 9 : 5));
    remove("songs/16.tfly");
    ui_finish(&u);
    bank_free(&bank);
    transfer_ticks=0;
    remove("settings.cfg");
    assert(!chdir("../.."));
}

static void dialogue_song(SDL_Surface *surface, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<6; i++) press(&u,LEFT);
    assert(u.choice==DIALOGUE_FILE);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==DIALOGUE_FILE && u.song.enabled==3 && song_bars(&u.song)==12);
    press(&u,START);
    assert(play_blocks(&u,&e,2515)>.01f);
    u.message_until=0;
    capture(&u,surface,r,"../dialogue-play.bmp");
    press(&u,AUDITION);
    assert(pick_order[u.pick]==PREDATOR_PREY);
    press(&u,RIGHT); press(&u,RIGHT); // Past PINBALL
    assert(pick_order[u.pick]==MARKOV);
    play_blocks(&u,&e,1);
    assert(e.audition && u.live.scene[0].type==MARKOV);
    capture(&u,surface,r,"../dialogue-picker.bmp");
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    for (int t=0; t<2; t++) {
        if (t) press(&u,RIGHT);
        int type=PREDATOR_PREY+t, *p=u.song.source[t].param;
        assert(u.track==t && p[SOURCE_TYPE]==type);
        choose(&u,SOURCE); tool_field(&u,tool_parameter(type,0));

        u.message_until=0;
        capture(&u,surface,r,t ? "../sound-markov.bmp" : "../sound-predator.bmp");
        for (int i=0; i<3; i++) {
            int f=tool_parameter(type,i), old=p[f];
            tool_field(&u,f);
            chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
            assert(p[f]!=old);
            chord(&u,MENU,LEFT);
            assert(p[f]==old);
            play_blocks(&u,&e,1);
            press(&u,DOWN);
        }
        press(&u,CLEAR);
    }

    choose(&u,SOURCE); press(&u,LEFT);
    for (int t=0; t<2; t++) {
        if (t) press(&u,RIGHT);
        u.cursor[SOURCE]=8;
        int type=PREDATOR_PREY+t, *p=u.song.source[t].param;
        assert(u.track==t && p[SOURCE_TYPE]==type);
        play_blocks(&u,&e,100);
        for (int i=0; i<400 && u.live.scene[t].glow[0]<.7f; i++) play_blocks(&u,&e,1);
        u.message_until=0;
        capture(&u,surface,r,t ? "../markov.bmp" : "../predator.bmp");
        for (int i=8; i<source_rows(type); i++) {
            int f=source_field(&u,i), old=p[f];
            assert(f==(t ? LEARN_MODE : BIRTH_RATE)+i-8);
            chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
            assert(p[f]!=old);
            play_blocks(&u,&e,1);
            chord(&u,MENU,LEFT);
            assert(p[f]==old);
            play_blocks(&u,&e,1);
            press(&u,DOWN);
        }
    }
    press(&u,HELP);
    capture(&u,surface,r,"../dialogue-help.bmp");
    press(&u,CLEAR);
    choose(&u,MATRIX);
    u.message_until=0;
    capture(&u,surface,r,"../dialogue-mods.bmp");
    chord(&u,EDIT,UP);
    assert(u.song.mod[0][FROM]==duet_base(1)+PREY);
    chord(&u,MENU,LEFT);
    choose(&u,SOURCE);
    u.cursor[SOURCE]=8;
    Source *src=u.song.source+1;
    // Play ignores external notes. Clear and undo restore the exact window.
    Memory saved=src->memory;
    assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,63,112}));
    play_blocks(&u,&e,2);
    assert(!memcmp(&saved,&src->memory,sizeof saved));
    press(&u,AUDITION); assert(u.deck.prompt==ASK_FORGET);
    press(&u,CLEAR); assert(!memcmp(&saved,&src->memory,sizeof saved));
    press(&u,AUDITION); press(&u,EDIT);
    assert(!src->memory.count);
    chord(&u,MENU,LEFT);
    assert(!memcmp(&saved,&src->memory,sizeof saved));
    press(&u,AUDITION); press(&u,EDIT);
    chord(&u,EDIT,LEFT);
    assert(src->param[LEARN_MODE]==LISTEN);
    press(&u,START);
    play_blocks(&u,&e,1);
    assert(!e.playing);
    choose(&u,KEYS_MODE);
    assert(u.keys);
    press(&u,EDIT);
    float audio[512];
    for (int i=0; i<50; i++) { render_block(&q,&e,audio,256); ui_receive(&u); }
    assert(src->memory.count==1 && (src->memory.note[0]>>12)==14);
    assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,67,48}));
    assert(midi_enqueue(&q,(MidiEvent){MIDI_OFF,0,67,0}));
    render_block(&q,&e,audio,256);
    ui_receive(&u);
    assert(src->memory.count==2 && !u.song.source[0].memory.count);
    assert(src->memory.note[1]==(127+67-u.song.root+256+(6<<12)));
    choose(&u,KEYS_MODE);
    assert(!u.keys);
    choose(&u,SOURCE);
    u.cursor[SOURCE]=8;
    chord(&u,EDIT,RIGHT); chord(&u,EDIT,RIGHT);
    assert(src->param[LEARN_MODE]==RESPOND);
    src->param[PLAY_DENSITY]=100;
    ui_sync(&u);
    press(&u,START);
    play_blocks(&u,&e,2);
    assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,60,96}));
    play_blocks(&u,&e,198);
    assert(src->memory.count==3 && !e.generator[1].learner.hits);
    // The call began just after step zero. Reply on the first
    // sixteenth at or beyond two complete beats, i.e. step nine.
    play_blocks(&u,&e,28);
    assert(e.generator[1].learner.hits && e.generator[1].learner.reply);
    assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,62,96}));
    play_blocks(&u,&e,10);
    assert(e.generator[1].learner.waiting && src->memory.count==4);
    play_blocks(&u,&e,1000);
    assert(!e.generator[1].learner.reply && !e.generator[1].learner.waiting && src->memory.count==4);
    press(&u,START);
    play_blocks(&u,&e,1);
    choose(&u,HOME);
    song=u.song;
    choose(&u,RANDOMISE);
    for (int t=0; t<2; t++) assert(memcmp(song.source[t].param,u.song.source[t].param,sizeof src->param));
    assert(!memcmp(&song.source[1].memory,&src->memory,sizeof saved));
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Dialogue controls, undo, stopped Keys, MIDI, call/response and Randomise passed");
}

static void models_song(SDL_Surface *surface, SDL_Renderer *r, bool forces) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    static Song song;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    int file=forces ? FORCES_FILE : MODELS_FILE, base=forces ? SPRING_CHAIN : BOUNCING_BALL;
    for (int i=0; i<(forces ? 5 : 4); i++) press(&u,LEFT);
    assert(u.choice==file);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==file && u.song.enabled==7 && song_bars(&u.song)==12);
    press(&u,START);
    assert(play_blocks(&u,&e,forces ? 47 : 1160)>.01f);
    u.message_until=0;
    capture(&u,surface,r,forces ? "../forces-play.bmp" : "../models-play.bmp");
    if (forces) play_blocks(&u,&e,1160-47);
    // The right pad must steer and latch without adding a send.
    u.prefs.steer=true;
    u.sticks.axis[3]=-30000;
    for (int i=0; i<8; i++) stick_tick(&u);
    play_blocks(&u,&e,8);
    assert(e.generator[0].pushed && e.pad[0].y<-.5f && !e.mod[0][MOD_ROOM_SEND]);
    char readout[32];
    stick_readout(&u,readout);
    assert(!strcmp(readout,"CENTRE TO REARM"));
    capture(&u,surface,r,forces ? "../stick-pluck.bmp" : "../stick-throw.bmp");
    stick_click(&u,1);
    stick_leave(&u);
    assert((u.sticks.word[0]&(PAD_STEER|PAD_RIGHT))==(PAD_STEER|PAD_RIGHT));
    u.sticks.axis[3]=0;
    stick_reset(&u);
    u.prefs.steer=false;
    press(&u,AUDITION);
    assert(pick_order[u.pick]==base && PICK_PAGES==5);
    if (forces) {
        capture(&u,surface,r,"../forces-picker-3.bmp");
        press(&u,RIGHT);
        play_blocks(&u,&e,140);
        assert(e.audition && u.live.scene[0].type==MAGNET_PENDULUM);
        press(&u,LEFT); press(&u,LEFT);
    } else {
        capture(&u,surface,r,"../models-picker-1.bmp");
        press(&u,R); press(&u,UP); press(&u,RIGHT);
    }
    assert(pick_order[u.pick]==base+2);
    play_blocks(&u,&e,1120);
    assert(e.audition && u.live.scene[0].type==base+2);
    capture(&u,surface,r,forces ? "../forces-picker-2.bmp" : "../models-picker-2.bmp");
    press(&u,AUDITION); play_blocks(&u,&e,1);
    assert(!u.prefs.preview && !e.audition);
    if (forces) { press(&u,RIGHT); press(&u,RIGHT); }
    else { press(&u,L); press(&u,DOWN); press(&u,LEFT); press(&u,LEFT); }
    assert(pick_order[u.pick]==base+1);
    press(&u,AUDITION); play_blocks(&u,&e,64);
    assert(u.prefs.preview && u.live.scene[0].type==base+1);
    press(&u,CLEAR); play_blocks(&u,&e,1);
    assert(!e.audition && u.live.scene[0].type==base);
    const char *name[]={"bounce","logistic","automaton","spring","magnet","sandpile"};
    char path[64];
    for (int t=0; t<3; t++) {
        if (t) press(&u,RIGHT);
        int type=base+t, *p=u.song.source[t].param;
        assert(u.track==t && p[SOURCE_TYPE]==type);
        choose(&u,SOURCE); tool_field(&u,tool_parameter(type,0));

        snprintf(path,sizeof path,"../sound-%s.bmp",name[type-BOUNCING_BALL]);
        capture(&u,surface,r,path);
        for (int j=0; j<3; j++) {
            int f=tool_parameter(type,j), old=p[f];
            tool_field(&u,f);
            int direction=old==source_max[f] ? LEFT : RIGHT;
            chord(&u,EDIT,direction); assert(p[f]!=old);
            chord(&u,EDIT,direction==LEFT ? RIGHT : LEFT); assert(p[f]==old);
            press(&u,DOWN);
        }
        if (type==AUTOMATON) {
            for (int k=3; k<=8; k++) {
                press(&u,AUDITION);
                assert(p[CELL_RULE]==cell_presets[k%6]);
            }
        }
        press(&u,CLEAR);
        play_blocks(&u,&e,1);
    }

    choose(&u,SEQUENCE);
    u.message_until=0;
    capture(&u,surface,r,forces ? "../forces-song.bmp" : "../models-song.bmp");
    choose(&u,SOURCE);
    press(&u,LEFT); press(&u,LEFT);
    for (int t=0; t<3; t++) {
        if (t) press(&u,RIGHT);
        int type=base+t, *p=u.song.source[t].param;
        int first=forces ? (int[]){MASSES,MAGNETS,GRID_SIZE}[t] : (int[]){BALL_COUNT,MAP_R,CELL_RULE}[t];
        assert(u.track==t && u.screen==SOURCE && p[SOURCE_TYPE]==type);
        u.cursor[SOURCE]=8;
        play_blocks(&u,&e,1060);
        if (forces) {
            // Capture a moving trail or an active avalanche.
            int j=0;
            while (j++<1500) {
                Scene *s=u.live.scene+t;
                if (type==SPRING_CHAIN && s->mass[3]>.25) break;
                if (type==MAGNET_PENDULUM && s->magnet.count>24 &&
                    e.input[force_base(1)+BOB_SPEED]>.4) break;
                if (type==SANDPILE && s->pile.topples>3 && s->pile.flash[s->pile.drop]>9) break;
                play_blocks(&u,&e,1);
            }
            assert(j<=1500);
        }
        u.message_until=0;
        snprintf(path,sizeof path,"../%s.bmp",name[type-BOUNCING_BALL]);
        capture(&u,surface,r,path);
        if (!t) {
            press(&u,HELP); assert(u.help);
            capture(&u,surface,r,forces ? "../forces-help.bmp" : "../models-help.bmp");
            press(&u,CLEAR); assert(!u.help);
        }
        for (int j=8; j<source_rows(type); j++) {
            int field=source_field(&u,j), old=p[field];
            assert(field==first+j-8 && u.cursor[SOURCE]==j);
            chord(&u,EDIT,old==source_max[field] ? LEFT : RIGHT);
            assert(old!=p[field]);
            play_blocks(&u,&e,1);
            chord(&u,MENU,LEFT);
            assert(p[field]==old);
            play_blocks(&u,&e,1);
            press(&u,DOWN);
        }
    }
    if (!forces) {
        u.cursor[SOURCE]=8+CELL_SEED-CELL_RULE;
        play_blocks(&u,&e,120);
        uint32_t row=u.live.scene[2].ca.row[0];
        press(&u,AUDITION); assert(u.deck.prompt==ASK_SEED); press(&u,EDIT);
        int *p=u.song.source[2].param;
        assert(p[CELL_SEED]==CELL_PREVIOUS && p[ROW_LOW]==(int)(row&65535) && p[ROW_HIGH]==(int)(row>>16));
        play_blocks(&u,&e,1);
    }
    choose(&u,MATRIX);
    u.message_until=0;
    capture(&u,surface,r,forces ? "../forces-mods.bmp" : "../models-mods.bmp");
    chord(&u,EDIT,UP);
    assert(u.song.mod[0][FROM]==(forces ? force_base(1)+DISPLACEMENT : model_base(1)+BALL_HEIGHT));
    choose(&u,NOTE_RECORD);
    assert(u.notes);
    play_blocks(&u,&e,256);
    choose(&u,NOTE_RECORD);
    play_blocks(&u,&e,2); ui_record_jobs(&u);
    assert(!u.notes && q.take.count && u.undo.before);
    press(&u,START); play_blocks(&u,&e,1);

    song=u.song;
    choose(&u,RANDOMISE);
    for (int i=0; i<3; i++) assert(memcmp(&song.source[i],&u.song.source[i],sizeof(Source)));
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    printf("%s load, previews across pages, all editor rows, undo, takes, Mods and Randomise passed\n",
           forces ? "Forces" : "Models");
}

static void motion_song(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static Engine e;
    static UI u;
    Song song;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<3; i++) press(&u,LEFT);
    assert(u.choice==MOTION_FILE);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==MOTION_FILE && u.song.enabled==31 && song_bars(&u.song)==16);
    press(&u,START);
    assert(play_blocks(&u,&e,1360)>0.01f);
    u.message_until=0;
    capture(&u,s,r,"../motion-play.bmp");
    const char *name[]={"pendulums","double","rain","swarm","rings"};
    char path[64];
    for (int i=0; i<5; i++) {
        if (i==4) { for (int j=0; j<3; j++) press(&u,LEFT); press(&u,DOWN); }
        else if (i) press(&u,RIGHT);
        int type=PENDULUMS+i, *p=u.song.source[i].param;
        assert(u.track==i && p[SOURCE_TYPE]==type && u.live.scene[i].type==type);
        choose(&u,SOURCE); tool_field(&u,tool_parameter(type,0));

        snprintf(path,sizeof path,"../sound-%s.bmp",name[i]);
        capture(&u,s,r,path);
        for (int j=0; j<3; j++) {
            int f=tool_parameter(type,j);
            tool_field(&u,f);
            if (f>=R_STEPS) f+=ring_offset(p);
            int value=p[f], dir=value==source_max[f] ? LEFT : RIGHT;
            chord(&u,EDIT,dir);
            assert(p[f]!=value);
            chord(&u,EDIT,dir==LEFT ? RIGHT : LEFT);
            assert(p[f]==value);
            press(&u,DOWN);
        }
        press(&u,CLEAR);
        play_blocks(&u,&e,1);
    }

    choose(&u,SOURCE);
    for (int i=0; i<4; i++) press(&u,LEFT);
    for (int i=0; i<5; i++) {
        if (i) press(&u,RIGHT);
        int type=PENDULUMS+i, *p=u.song.source[i].param;
        assert(u.track==i && p[SOURCE_TYPE]==type);
        play_blocks(&u,&e,64);
        snprintf(path,sizeof path,"../%s.bmp",name[i]);
        capture(&u,s,r,path);
        if (type==DOUBLE_PENDULUM) {
            double v=u.live.scene[i].pair[0].v;
            press(&u,AUDITION);
            process_commands(&q,&e);
            assert(p[IMPULSE]==1 && fabs(e.generator[i].scene.pair[0].v-v)>2.99);
        }
        if (type==RAIN) {
            press(&u,AUDITION);
            assert(u.drawing);
            for (int j=0; j<6; j++) press(&u,RIGHT);
            for (int j=0; j<3; j++) press(&u,UP);
            press(&u,EDIT);
            assert(p[N_STONES]==6 && u.song.source[i].stone[5]==54);
            capture(&u,s,r,"../rain-edit.bmp");
            press(&u,EDIT);
            assert(p[N_STONES]==5);
            press(&u,RIGHT); press(&u,EDIT);
            press(&u,AUDITION);
            assert(!u.drawing && p[N_STONES]==6 && u.song.source[i].stone[5]==55);
            play_blocks(&u,&e,1);
            assert(!memcmp(u.song.source[i].stone,e.song.source[i].stone,STONES));
        }
        for (int j=1; j<source_rows(type); j++) {
            press(&u,DOWN);
            if (j<8) continue;
            int f=source_field(&u,j), value=p[f];
            int dir=value==source_max[f] ? LEFT : RIGHT;
            chord(&u,EDIT,dir);
            assert(p[f]!=value);
            if (f==SELECT_RING) continue;
            if (ring_field(f)==R_HITS) capture(&u,s,r,"../rings-edit.bmp");
            chord(&u,EDIT,dir==LEFT ? RIGHT : LEFT);
            assert(p[f]==value);
            play_blocks(&u,&e,1);
        }
        if (type==RINGS) {
            assert(p[SELECT_RING]==2);
            for (int j=0; j<8; j++) {
                press(&u,AUDITION); assert(u.deck.prompt==ASK_PATTERN); press(&u,EDIT);
                assert(!p[ROTATION+RING_FIELDS] && p[R_HITS]==2);
            }
            play_blocks(&u,&e,1);
        }
    }
    choose(&u,MATRIX);
    capture(&u,s,r,"../motion-mods.bmp");
    chord(&u,EDIT,UP);
    assert(u.song.mod[0][FROM]==motion_base(1)+MEAN_ANGLE);
    press(&u,START); play_blocks(&u,&e,1);
    choose(&u,HOME);
    song=u.song;
    choose(&u,RANDOMISE);
    for (int i=0; i<5; i++) assert(memcmp(&song.source[i],&u.song.source[i],sizeof(Source)));
    assert(!memcmp(song.source[2].stone,u.song.source[2].stone,STONES));
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Motion menu, TOOL, full fields, kick, stones, ring presets, Mods and Randomise passed");
}

static void sample_section(SDL_Surface *surface, SDL_Renderer *renderer) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song, loaded;
    Bank b={0};
    char error[80];
    assert(sample_load(&b.slot[0],"app/samples/00.wav"));
    assert(sample_load(&b.slot[1],"app/samples/01.wav"));
    assert(!chdir("build/ui-fixture"));
    remove("samples/names.cfg");
    remove("samples/04.wav");
    remove("samples/05.wav");
    song_init(&song);
    song.source[0].param[SOURCE_TYPE]=TUMBLER;
    song.source[0].param[N_BALLS]=5;
    song.enabled=1;
    assert(bank_load(&b,"samples",&song));
    assert(b.slot[2].pcm && b.slot[3].pcm);
    ui_init(&u,&q,&b,&song);
    engine_init(&e,&song,&q.bank);
    Sampler *a=&u.sampler;
    choose(&u,SAMPLE_PAGE);
    assert(u.screen==SAMPLE_PAGE && a->panel==REC_PANEL);
    press(&u,DOWN); press(&u,RIGHT);
    assert(a->resample && !a->monitor);
    press(&u,DOWN); press(&u,RIGHT);
    assert(u.bars==2);
    press(&u,UP); press(&u,UP);
    press(&u,START); press(&u,EDIT);
    assert(u.capture);
    float audio[BLOCK*2];
    for (int i=0; i<751; i++) {
        render_block(&q,&e,audio,BLOCK);
        ui_receive(&u);
    }
    settle(&u);
    assert(!u.capture && b.slot[4].frames==192000 && b.slot[4].channels==2);
    assert(!memcmp(&u.song,&song,sizeof song));
    assert(a->panel==LIB_PANEL && a->total==5 && a->slot==4);
    assert(a->order[0]==4 && a->order[1]==3 && a->order[2]==2 && !a->order[3] && a->order[4]==1);
    press(&u,START);
    render_block(&q,&e,audio,BLOCK);
    press(&u,DOWN); press(&u,DOWN);
    assert(a->slot==2);
    press(&u,EDIT);
    render_block(&q,&e,audio,BLOCK);
    assert(atomic_load(&q.listening)==3 && fabsf(audio[40])>.02f);
    press(&u,CLEAR);
    render_block(&q,&e,audio,BLOCK);
    assert(!atomic_load(&q.listening) && audio[40]==0 && u.screen==SAMPLE_PAGE);
    press(&u,RIGHT); press(&u,EDIT);
    assert(a->dialog==RENAME);
    press(&u,AUDITION);
    const char *name="VOICE-1";
    for (int i=0; name[i]; i++) {
        while (a->key>=38 || keyboard[a->key]!=name[i]) press(&u,RIGHT);
        press(&u,EDIT);
    }
    u.message_until=0;
    capture(&u,surface,renderer,"../sample-rename.bmp");
    press(&u,START);
    assert(!a->dialog && !strcmp(a->entry[2].name,name));
    press(&u,RIGHT); press(&u,EDIT); settle(&u);
    assert(a->slot==5 && a->total==6 && b.slot[5].pcm!=b.slot[2].pcm);
    assert(!memcmp(b.slot[5].pcm,b.slot[2].pcm,2*RATE));
    press(&u,LEFT); press(&u,EDIT);
    assert(a->dialog==DELETE_SAMPLE);
    u.message_until=0;
    capture(&u,surface,renderer,"../sample-delete.bmp");
    press(&u,CLEAR);
    assert(!a->dialog && b.slot[5].pcm);
    press(&u,EDIT); press(&u,EDIT);
    assert(a->total==5 && !b.slot[5].pcm && access("samples/05.wav",F_OK));
    render_block(&q,&e,audio,BLOCK); settle(&u);
    assert(!a->retired && !q.bank.slot[5].pcm);
    press(&u,UP); press(&u,LEFT); press(&u,EDIT);
    assert(a->slot==1 && !a->dialog && b.slot[1].pcm);
    press(&u,UP); press(&u,UP);
    assert(a->slot==2);
    chord(&u,NAV,DOWN); settle(&u);
    press(&u,RIGHT); press(&u,DOWN); press(&u,LEFT);
    for (int i=TRIM_END; i<SLICE_COUNT; i++) press(&u,DOWN);
    press(&u,RIGHT); press(&u,RIGHT); settle(&u);
    assert(a->view.count==16 && a->view.cuts[1]==3420);
    press(&u,UP); press(&u,RIGHT); settle(&u);
    assert(a->transient && a->view.count==6);
    press(&u,DOWN); press(&u,DOWN); press(&u,RIGHT); settle(&u);
    assert(a->sensitivity==55 && a->view.count==6);
    press(&u,UP); press(&u,UP); press(&u,LEFT); settle(&u);
    assert(a->view.count==16);
    chord(&u,NAV,DOWN); settle(&u);
    for (int mode=0; mode<USE_MODES; mode++) {
        if (mode) press(&u,RIGHT);
        assert(a->mode==mode);
        if (mode==GRAINS_MODE) {
            press(&u,DOWN); press(&u,DOWN); press(&u,RIGHT);
            press(&u,DOWN); press(&u,LEFT); press(&u,DOWN); press(&u,LEFT);
            u.message_until=0;
            capture(&u,surface,renderer,"../sample-use.bmp");
            press(&u,DOWN);
        }
        press(&u,EDIT);
        int id=simple_patch(&u.song,0);
        const Instrument *inst=&u.song.instrument[id];
        const int *p=inst->param;
        assert(p[SLOT]==2 && p[TYPE]==(mode==GRAINS_MODE ? GRANULAR : SAMPLE));
        assert(u.song.source[0].param[SOURCE_TYPE]==TUMBLER && u.song.source[0].param[PATCH_ID]==id);
        assert(song_save(&u.song,"sample.tfly") && song_load(&loaded,"sample.tfly",error,sizeof error));
        assert(!memcmp(&u.song,&loaded,sizeof loaded));
        process_commands(&q,&e);
        engine_stop(&e);
        note_on(&e,0,72,id,100);
        Voice *v=&e.voice[0][0];
        if (mode==ONE_SHOT) {
            note_off(&e,0);
            assert(v->increment==1 && v->stage!=TAIL);
            assert(play_blocks(&u,&e,188)>0.01f && !v->stage);
        }
        if (mode==PITCHED) {
            // Pitched samples sit one octave above the song key root.
            int root=u.song.root+12>108 ? 108 : u.song.root+12;
            assert(p[ROOT_NOTE]==root && p[TRACKING]==100 && fabs(v->increment-exp2((72-root)/12.0))<1e-6);
        }
        if (mode==LOOPED) {
            assert(v->sample.start==480 && v->sample.end==47520 && v->sample.fade==192);
            engine_stop(&e);
            note_on(&e,0,p[ROOT_NOTE],id,100); // at the root the loop plays at its recorded speed
            v->position=47519;
            float first[2], second[2];
            assert(sample_frame(&q.bank,v,first)==1 && v->position==480);
            assert(sample_frame(&q.bank,v,second)==1 && fabsf(first[0]-second[0])<.04f);
        }
        if (mode==GRAINS_MODE) {
            assert(p[GRAIN_MS]==75 && p[GRAIN_DENSITY]==75 && p[GRAIN_POS]==45);
            assert(play_blocks(&u,&e,50)>.01f);
        }
        if (mode==SLICE_KEYS) {
            assert(inst->slices.count==16);
            for (int i=0; i<16; i++) {
                engine_stop(&e);
                assert(midi_enqueue(&q,(MidiEvent){MIDI_ON,0,48+i,115}));
                process_commands(&q,&e);
                Voice *live=&e.live[0].voice;
                assert(live->position==480+2940*i && live->sample.stop==480+2940*(i+1));
                assert(play_blocks(&u,&e,12)>.01f && !live->stage);
            }
            engine_stop(&e);
            engine_play(&e,0,0,EMPTY);
            assert(play_blocks(&u,&e,800)>.01f && e.serial);
            engine_stop(&e);
            e.song.source[0].param[SOURCE_TYPE]=PHRASE_SOURCE;
            e.song.source[0].param[LOCK]=1;
            e.song.scale=MAJOR; e.song.root=60;
            e.song.order[0][0]=e.song.chain[0][0]=0;
            e.song.phrase[0][0][0]=make_step(49,id,100,NONE,0,0);
            engine_play(&e,0,0,EMPTY);
            engine_render(&e,audio,1);
            assert(e.voice[0][0].position==3421);
            engine_stop(&e);
        }
    }
    press(&u,CLEAR);
    assert(a->panel==LIB_PANEL && a->entry[2].tracks==1 && !a->work.thread);
    assert(a->entry[2].cached && a->entry[4].cached && a->entry[1].cached);
    u.message_until=0;
    capture(&u,surface,renderer,"../sample-library.bmp");
    press(&u,LEFT); press(&u,EDIT);
    assert(!a->dialog && strstr(u.message,"In use") && !access("samples/02.wav",F_OK));
    choose(&u,KEYS_MODE);
    press(&u,R);
    button(&u,HELP,true);
    process_commands(&q,&e);
    assert(e.live[0].voice.note==63 && e.live[0].voice.position==44580);
    button(&u,HELP,false);
    process_commands(&q,&e);
    ui_finish(&u);
    ui_init(&u,&q,&b,&loaded);
    assert(!strcmp(a->entry[2].name,name));

    choose(&u,SAMPLE_PAGE); chord(&u,NAV,DOWN);
    settle(&u);
    assert(u.screen==SAMPLE_PAGE && a->panel==LIB_PANEL);
    ui_finish(&u);
    bank_free(&b);
    remove("samples/names.cfg"); remove("samples/04.wav"); remove("settings.cfg");
    assert(!chdir("../.."));
    puts("SAMPLE two bars, library order, preview, rename, copy, delete, all USE modes, song reload, Tumbler and 16 slice notes passed");
}

static SDL_Surface *small_surface;

static void small_capture(UI *u, const char *file) {
    int old=u->prefs.ui_scale;
    u->prefs.ui_scale=UI_SMALL;
    ui_draw(u,small_renderer,u->live.position);
    u->prefs.ui_scale=old;
    assert(!SDL_SaveBMP(small_surface,file));
}

// Walk the controls with actual button edges. The focused tests exercise
// edits, playback and persistence. Here every row must draw and wrap.
static void audit_rows(UI *u, SDL_Renderer *r, int *row, int n) {
    int start=*row;
    for (int i=0; i<n; i++) {
        assert(*row==(start+i)%n);
        ui_draw(u,r,0);
        press(u,DOWN);
    }
    assert(*row==start);
}

static bool fake_codec;
static uint32_t dac;
bool codec_configured(void) { return fake_codec; }
volatile uint32_t *codec_map(void) { assert(fake_codec); return &dac; }

static void compressor_test(UI *u, SDL_Renderer *r, SDL_Surface *s) {
    static UI check;
    remove("settings.cfg");
    settings_load(&check);
    assert(!check.prefs.hw_compressor_off);  // missing: DEVICE
    FILE *f=fopen("settings.cfg","w");
    assert(f && fputs("hw_compressor unknown\n",f)>=0 && !fclose(f));
    settings_load(&check);
    assert(!check.prefs.hw_compressor_off);  // unknown: DEVICE
    f=fopen("settings.cfg","w");
    assert(f && fputs("hw_compressor off\n",f)>=0 && !fclose(f));
    settings_load(&check);
    assert(check.prefs.hw_compressor_off);

    u->item=DISPLAY_SIZE;
    ui_draw(u,r,0);
    assert(!shown("HW COMPRESSOR"));
    press(u,DOWN);
    assert(u->item==CAPTION_SETTING);
    press(u,RIGHT);
    assert(u->item==PHRASE);
    press(u,LEFT);
    assert(u->item==CAPTION_SETTING);
    press(u,UP);
    assert(u->item==DISPLAY_SIZE);

    codec_drc_close();
    fake_codec=true;
    dac=0xa0000000;
    u->prefs.hw_compressor_off=true;
    codec_drc_open(false,SDL_GetTicks());
    press(u,DOWN);
    assert(u->item==HW_COMPRESSOR && dac==0x80000000);
    ui_draw(u,r,0);
    assert(shown("HW COMPRESSOR") && shown("OFF"));
    if (s) capture(u,s,r,"../compressor-off.bmp");
    press(u,EDIT);
    assert(u->menu==PAGES && dac==0xa0000000);
    settings_load(&check);
    assert(!check.prefs.hw_compressor_off);
    ui_draw(u,r,0);
    assert(shown("DEVICE"));
    if (s) capture(u,s,r,"../compressor-device.bmp");
    press(u,HELP);
    press(u,RIGHT);
    ui_draw(u,r,0);
    assert(shown("A TO SWITCH OFF / DEVICE"));
    if (s) capture(u,s,r,"../compressor-help.bmp");
    press(u,CLEAR);
    press(u,EDIT);
    settings_load(&check);
    assert(check.prefs.hw_compressor_off && dac==0x80000000);
    u->prefs.hw_compressor_off=false;  // back to the default for the tests that follow
    remove("settings.cfg");
}

static void simple_audit(SDL_Surface *s, SDL_Renderer *normal) {
    memset(&q,0,sizeof q);
    static UI u;
    Song song;
    Bank bank={0};
    song_init(&song);
    song.enabled=1;
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    for (int small=0; small<=1; small++) {
        SDL_Renderer *r=small ? small_renderer : normal;
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        assert(u.screen==HOME && !u.menu && !u.picker);
        ui_draw(&u,r,0);
        press(&u,MENU);
        compressor_test(&u,r,small ? NULL : s);
        u.item=HOME;
        audit_rows(&u,r,&u.item,MENU_ITEMS);
        codec_drc_close();
        fake_codec=false;
        press(&u,HELP);
        assert(u.help && u.controls_help);
        press(&u,CLEAR); press(&u,CLEAR);
        for (int type=0; type<SOURCES; type++) {
            u.song.source[0].param[SOURCE_TYPE]=type;
            const ToolInfo *tool=tool_info+type;
            assert(tool->code && tool->name && tool->about);
            assert(!type || (tool->first>=N_SIDES && tool->end>tool->first && tool->end<=SETTINGS));
            assert(!tool->tip || tool->action);
            StickMap sticks=stick_map(&u,0,true,false);
            for (int i=0; i<4; i++) assert(sticks.axis[i].name);
            press(&u,AUDITION);
            assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==type);
            int start=u.pick;
            uint64_t seen=0;
            for (int j=0; j<SOURCES; j++) {
                seen|=(uint64_t)1<<pick_order[u.pick];
                ui_draw(&u,r,0);
                press(&u,RIGHT);
            }
            assert(seen==((uint64_t)1<<SOURCES)-1 && u.pick==start);
            press(&u,CLEAR);
            choose(&u,SOUND); u.sound_row=PRESET;
            assert(u.screen==SOUND);
            audit_rows(&u,r,&u.sound_row,sound_rows(&u));
            press(&u,CLEAR);
            assert(u.screen==HOME);
        }
        u.song.source[0].param[SOURCE_TYPE]=PHRASE_SOURCE;
        choose(&u,SONG);
        u.song_row=TEMPO_ROW;
        audit_rows(&u,r,&u.song_row,SONG_ROWS);
        press(&u,UP);
        press(&u,UP); press(&u,EDIT);
        assert(u.picker==MIDI_EDITOR);
        audit_rows(&u,r,&u.midi_row,MIDI_ROWS);
        for (int i=PORT_PICKER; i<=PROGRAM_PICKER; i++) {
            press(&u,DOWN); press(&u,EDIT);
            assert(u.picker==i);
            ui_draw(&u,r,0);
            press(&u,CLEAR);
            assert(u.picker==MIDI_EDITOR);
        }
        for (int i=0; i<3; i++) press(&u,UP);
        press(&u,R);
        assert(u.track==1);
        press(&u,CLEAR);
        assert(!u.picker && u.track==0 && u.song_row==MIDI_OUT_ROW);
        press(&u,DOWN); press(&u,CLEAR);
        choose(&u,SAMPLE_PAGE);
        settle(&u);
        Sampler *a=&u.sampler;
        assert(a->panel==REC_PANEL);
        audit_rows(&u,r,&a->row,INPUT_ROWS);
        chord(&u,NAV,DOWN); settle(&u); chord(&u,NAV,DOWN); settle(&u);
        assert(a->panel==EDIT_PANEL);
        audit_rows(&u,r,&a->edit_row,EDIT_ROWS);
        press(&u,CLEAR);
        assert(a->panel==LIB_PANEL);
        settle(&u);
        ui_draw(&u,r,0);
        chord(&u,NAV,DOWN); settle(&u);
        chord(&u,NAV,DOWN); settle(&u);
        assert(a->panel==USE_PANEL);
        audit_rows(&u,r,&a->use_row,2);
        press(&u,CLEAR); press(&u,CLEAR);
        assert(u.screen!=SAMPLE_PAGE && u.screen==HOME);
        chord(&u,MENU,HELP);
        assert(u.picker==STICK_EDITOR);
        audit_rows(&u,r,&u.pick,ST_ROWS);
        press(&u,CLEAR);
    }

    choose(&u,SETUP);
    press(&u,EDIT);
    assert(u.picker==BUTTON_CONFIRM && !u.setup);
    press(&u,MENU); press(&u,CLEAR); press(&u,CLEAR);
    assert(!u.menu && !u.picker && !u.setup);
    ui_finish(&u);
    bank_free(&bank);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("NORMAL and SMALL row walks, nested MIDI and SAMPLE back paths and setup passed");
}

// UI_BOUNDS sees both halves of each rendered pair, after any fitting.
// Check row, reading order, native glyph size and the last label's edge.
static void check_hints(bool small) {
    const char *keys[]={"D-PAD","A","B","X","Y","START","L/R","SELECT","MENU"};
    int k=small ? 8 : 5, last=-1, count=0;
    for (int i=0; i<label_count; i++) {
        Label *key=&labels[i];
        if (key->box.y<k*(small ? 442 : 712)) continue;
        int j=0;
        if (strcmp(key->label,"LEFT/RIGHT"))
            while (j<9 && strncmp(key->label,keys[j],strlen(keys[j]))) j++;
        assert(j<9 && j>last && i+1<label_count);
        Label *value=&labels[++i];
        assert(key->box.y==k*((small ? 442 : 712)+(j>=5 ? (small ? 21 : 34) : 0)));
        assert(key->box.y==value->box.y && key->box.h==14*k && value->box.h==14*k);
        assert(value->box.x+value->box.w<=5120);
        last=j;
        count++;
    }
    assert(count>=6 && count<=8);
}

static void check_help(bool small) {
    int k=small ? 8 : 5, z=small ? 2 : 3, x=small ? 24 : 54, rows=0;
    for (int i=0; i<label_count; i++) {
        Label *key=&labels[i];
        if (key->box.y<k*30*z || key->box.y>=k*(small ? 419 : 678)) continue;
        assert(key->box.x==k*x && i+1<label_count);
        Label *value=&labels[++i];
        assert(value->box.x==k*(x+114*z) && key->box.y==value->box.y);
        rows++;
    }
    assert(rows>0 && rows<=10);
}

static void reach_test(const UI *base, SDL_Surface *s, SDL_Renderer *normal) {
    static UI u;
    u=*base;
    for (int small=0; small<=1; small++) {
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        SDL_Renderer *r=small ? small_renderer : normal;
        u.screen=SOUND;
        u.sound_row=0;
        chord(&u,R,DOWN);
        assert(u.screen==SOUND && u.sound_row==ENGINE_ROW);
        ui_action(&u,L,true);
        u.shoulder[0]-=HOLD_MS;
        ui_update(&u);
        tap(&u,DOWN); assert(u.sound_row>ENGINE_ROW && u.sound_row<sound_rows(&u));
        tap(&u,UP); assert(u.sound_row==ENGINE_ROW);
        tap(&u,UP); ui_action(&u,L,false);
        assert(u.screen==SOUND && !u.sound_row);
        u.screen=SONG;
        chord(&u,L,DOWN); assert(u.song_row==4 && u.screen==SONG);
        chord(&u,R,DOWN); assert(u.song_row==VARY_ROW);
        chord(&u,R,UP); assert(u.song_row==4);
        u.song_row=0;
        u.screen=BUS;
        for (int i=1; i<=FX_GROUPS; i++) {
            chord(&u,R,DOWN);
            assert(u.screen==BUS && u.cursor[BUS]==fx_first[i%FX_GROUPS]);
        }
        chord(&u,L,UP); assert(u.cursor[BUS]==fx_first[FX_GROUPS-1]);
        for (int i=0; i<BUS_ROWS; i++) {
            u.cursor[BUS]=i;
            ui_draw(&u,r,0); check_hints(small);
        }
        u.cursor[BUS]=0;
        u.screen=SOURCE;
        for (int t=0; t<SOURCES; t++) {
            u.song.source[0].param[SOURCE_TYPE]=t;
            int rows=source_rows(t)+source_extra(t)+2;
            u.cursor[SOURCE]=0;
            chord(&u,L,DOWN);
            int jump=small ? 13 : 17;
            assert(u.screen==SOURCE && u.cursor[SOURCE]==(rows<=jump ? rows-1 : jump));
            chord(&u,R,UP); assert(!u.cursor[SOURCE]);
            for (int j=0; j<rows; j++) {
                u.cursor[SOURCE]=j;
                ui_draw(&u,r,0); check_hints(small);
            }
            tap(&u,HELP); ui_draw(&u,r,0); check_help(small); tap(&u,CLEAR);
        }
        u.song.source[0].param[SOURCE_TYPE]=PHRASE_SOURCE;
        u.screen=HOME;
        tap(&u,AUDITION);
        assert(u.picker==SOURCE_PICKER);
        const char *groups[]={"WRITE / CHAOS / PHYSICS","TEXTURE / RHYTHM","PHYSICS / WRITE / RHYTHM / TEXTURE","PHYSICS / RHYTHM / TEXTURE / WEATHER","WEATHER / WRITE"};
        const char *tags[]={"WRITE","CHAOS","CHAOS","PHYSICS","PHYSICS","CHAOS","PHYSICS","WRITE",
            "TEXTURE","TEXTURE","TEXTURE","RHYTHM","RHYTHM","RHYTHM","RHYTHM","RHYTHM",
            "PHYSICS","PHYSICS","PHYSICS","PHYSICS","WRITE","WRITE","RHYTHM","TEXTURE",
            "PHYSICS","PHYSICS","RHYTHM","PHYSICS","TEXTURE","TEXTURE","WEATHER","WEATHER",
            "WEATHER","WRITE"};
        for (int i=0; i<SOURCES; i++) {
            u.pick=i;
            if (!small && !(i%PICK_PAGE)) {
                char path[48];
                snprintf(path,sizeof path,"../tools-%d.bmp",i/PICK_PAGE+1);
                freeze_ticks=true;
                capture(&u,s,r,path);
                freeze_ticks=false;
            }
            ui_draw(&u,r,0);
            bool header=false;
            for (int j=0; j<label_count; j++)
                if (strstr(labels[j].label,groups[i/PICK_PAGE])) header=true;
            assert(header && shown(tags[i]) && !shown("REMOVE TRACK"));
            SDL_Surface *surface=small ? small_surface : s;
            int x=small ? 12+i%4*156 : 22+i%4*248, y=small ? 79+i%8/4*153 : 100+i%8/4*250;
            assert((((Uint32 *)surface->pixels)[y*(surface->pitch/4)+x]&0xffffff)==0x62ebc1);
        }
        // Release before the next update must still count as a hold.
        ui_action(&u,MENU,true); ui_action(&u,UP,true);
        u.click_since-=HOLD_MS;
        ui_action(&u,UP,false); ui_action(&u,MENU,false);
        assert(u.picker==CLICK_EDITOR && !u.song.rhythm.click);
        tap(&u,CLEAR);
        assert(u.picker==SOURCE_PICKER && u.pick==SOURCES-1);
        tap(&u,CLEAR);
    }
    assert(!memcmp(&base->song,&u.song,sizeof u.song));
    puts("Page jumps, quick metronome return, hint widths, tool tags and mint selection passed");
}

// Freeze both the signal history and UI clock, including the reflection,
// gravity, phosphor decay and track levels. No capture device is opened.
static void view_test(SDL_Surface *s, SDL_Renderer *r) {
    memset(&q,0,sizeof q);
    static UI u;
    static Engine engine;
    static Song song;
    Bank bank={0};
    char dir[]="build/view-XXXXXX", path[64];
    assert(mkdtemp(dir) && !chdir(dir));
    song_init(&song);
    song.enabled=15;
    song.root=62;
    song.scale=DORIAN;
    song.bpm=112;
    song.progression=(Progression){1,{{0,1,4}}};
    assert(scene_add(&song,0)==0);
    engine_init(&engine,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    freeze_ticks=true;
    tap(&u,L);
    assert(u.screen==VIEW && !u.prefs.view_mode && !atomic_load(&q.view.enabled));
    ui_update(&u);
    view_frame(&u,500);
    capture(&u,s,r,"../view-idle.bmp");
    assert(shown("PRESS START"));
    tap(&u,EDIT); tap(&u,DOWN); tap(&u,UP);
    tap(&u,LEFT);
    assert(u.prefs.view_mode==VIEW_ORBIT);
    settings_load(&u);
    assert(u.prefs.view_mode==VIEW_ORBIT);
    tap(&u,RIGHT);
    assert(!memcmp(&u.song,&song,sizeof song) && u.screen==VIEW && u.cursor[VIEW]==0);
    tap(&u,START);
    ui_update(&u);
    assert(u.playing && atomic_load(&q.view.enabled));
    u.live.position=song.bpm<<16;
    u.live.transport=q.requested;
    u.live.slot=0;
    u.live.queued=EMPTY;
    u.live.bar=2;
    u.live.tempo_clock=2*bar_units(&song)+4*STEP_UNITS;
    view_frame(&u,500);
    assert(u.view.bar==3 && u.view.beat==2 && u.view.pulse==.48f);
    u.live.tempo_clock=2*bar_units(&song);
    u.meter[0]=.82f; u.meter[1]=.29f; u.meter[2]=.15f; u.meter[3]=.51f;
    for (int frame=0; frame<HISTORY_ROWS; frame++) {
        float pcm[FFT_N*2];
        float pitch=110*exp2f((int[]){0,7,10,12,14,10,7,3}[(frame/9)%8]/12.f);
        for (int i=0; i<FFT_N; i++) {
            double t=6.28318530718*i/RATE;
            float bass=.32f*sin(55*t+frame*.3)*expf(-(frame%18)*.08f);
            float l=bass+.18f*sin(pitch*t), h=bass+.15f*sin(pitch*t+1.3);
            for (int j=2; j<44; j++) {
                float gain=.17f/j*expf(-(frame%9)*.19f);
                l+=gain*sin(t*pitch*j+j*.6);
                h+=gain*sin(t*pitch*j+j);
            }
            pcm[2*i]=l;
            pcm[2*i+1]=h;
        }
        view_push(&q.view,pcm,FFT_N);
        view_frame(&u,533+frame*33);
    }
    assert(u.view.beat==1 && u.view.pulse==1);
    u.live.queued=0;
    ui_draw(&u,r,0);
    assert(shown("3.1 D@") && shown("A 3/4  NEXT A"));
    u.live.queued=EMPTY;
    const char *names[]={"eq","waterfall","scope","orbit"};
    for (int i=0; i<VIEW_MODES; i++) {
        assert(u.prefs.view_mode==i);
        for (int full=0; full<=1; full++) {
            snprintf(path,sizeof path,"../view-%s%s.bmp",names[i],full ? "-full" : "");
            capture(&u,s,r,path);
            assert(shown("3.1") && shown("D DORIAN") && shown("CPU   0%")==!full);
            tap(&u,AUDITION);
        }
        tap(&u,RIGHT);
    }
    tap(&u,AUDITION);
    tap(&u,RIGHT);
    view_frame(&u,600);
    ui_draw(&u,r,0);
    assert(u.view.fullscreen && !shown("VIEW"));
    tap(&u,EDIT);
    ui_draw(&u,r,0);
    assert(shown("VIEW"));
    view_frame(&u,3000);
    ui_draw(&u,r,0);
    assert(!shown("VIEW"));
    tap(&u,HELP);
    ui_update(&u);
    assert(u.help && !atomic_load(&q.view.enabled));
    tap(&u,CLEAR);
    tap(&u,AUDITION);
    chord(&u,MENU,AUDITION);
    assert(u.prefs.steer && !u.view.fullscreen);
    u.sticks.axis[0]=24000;
    stick_tick(&u);
    assert(atomic_load(&q.pad[u.track])&PAD_STEER);
    chord(&u,MENU,AUDITION);
    assert(!u.prefs.steer && !(atomic_load(&q.pad[u.track])&PAD_STEER));
    ui_action(&u,MENU,true);
    ui_action(&u,EDIT,true);
    assert(atomic_load(&q.fill));
    ui_action(&u,EDIT,false);
    ui_action(&u,MENU,false);
    assert(!atomic_load(&q.fill));
    tap(&u,MENU);
    ui_update(&u);
    assert(u.item==VIEW && !atomic_load(&q.view.enabled));
    capture(&u,s,r,"../view-menu.bmp");
    tap(&u,CLEAR);
    tap(&u,START);
    ui_update(&u);
    assert(!u.playing && u.view.active); // Live track peaks can outlast Stop.
    memset(u.meter,0,sizeof u.meter);
    ui_update(&u);
    assert(!u.view.active);
    u.sampler.monitor=true;
    atomic_store(&q.input.gain,75);
    ui_update(&u);
    assert(u.view.active);
    float pcm[512], out[512];
    for (int i=0; i<512; i++) pcm[i]=.4f*sinf(.08f*i);
    for (int i=0; i<8; i++) {
        capture_feed(&q.input,pcm,256);
        render_block(&q,&engine,out,256);
    }
    view_frame(&u,3500);
    assert(!memcmp(out,&u.view.analysis.pcm[2*FFT_N-512],sizeof out));
    assert(u.view.analysis.level[15]>.1f);
    tap(&u,L);
    ui_update(&u);
    assert(u.screen==BUS && !atomic_load(&q.view.enabled));
    tap(&u,R); tap(&u,CLEAR);
    assert(u.screen==HOME);
    freeze_ticks=false;
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    rmdir(dir);
    puts("VIEW modes, clock, fullscreen, monitoring, stick, Fill, overlays and visibility passed");
}

static void tabs_test(SDL_Surface *s, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine engine;
    static Song song, disk;
    Bank bank={0};
    char data[2048], err[80], dir[]="build/tabs-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir) && !mkdir("songs",0700));
    FILE *f=fopen("settings.cfg","w");
    assert(f && fprintf(f,"mode advanced\ngain 93\nmode=Advanced\nui_scale NORMAL\n")>0 && !fclose(f));
    song_init(&song);
    song.enabled=1;
    song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0].note=68;
    disk=song;
    disk.bpm=293;
    engine_init(&engine,&song,&q.bank);
    assert(song_save(&disk,"songs/01.tfly"));
    ui_init(&u,&q,&bank,&song);
    assert(u.screen==HOME && u.prefs.gain==93 && u.prefs.ui_scale==UI_NORMAL);
    settings_save(&u);
    contents("settings.cfg",data);
    assert(!strstr(data,"mode=") && !strstr(data,"\nmode ") && strstr(data,"gain 93"));
    confirm_test(&u,s,r);
    reach_test(&u,s,r);
    const char *names[TABS]={"play","sound","tool","sample","song","arrange","sequence","chain","phrase","mods","fx","view"};
    for (int i=0; i<TABS; i++) {
        u.song.order[0][0]=u.song.chain[0][0]=0;
        choose(&u,i);
        assert(u.screen==i && !u.menu && !u.picker);
        snprintf(data,sizeof data,"../tab-%s.bmp",names[i]);
        capture(&u,s,r,data);
        check_hints(true); // Square AUTO is drawn last.
        ui_draw(&u,r,0); check_hints(false);
        tap(&u,HELP);
        assert(u.help && !u.controls_help);
        snprintf(data,sizeof data,"../help-%s.bmp",names[i]);
        capture(&u,s,r,data);
        check_help(true);
        ui_draw(&u,r,0); check_help(false);
        if (i==SOUND || i==ARRANGE) capture(&u,s,r,i==SOUND ? "../sound-help.bmp" : "../scene-help.bmp");
        tap(&u,RIGHT);
        assert(u.controls_help);
        ui_draw(&u,r,0); check_help(false);
        assert(shown("MORE CONTROLS"));
        tap(&u,CLEAR);
        assert(!u.help && u.screen==i);
        chord(&u,NAV,HELP);
        if (!vary_tab(i)) assert(u.help);
        else if (i==ARRANGE && !u.song.arrangement.length) assert(u.help);
        else assert(u.picker==VARY_PICKER && u.vary.edit.scope==vary_tab(i));
        if (u.help || u.picker) tap(&u,CLEAR);
        chord(&u,NAV,CLEAR);
        assert(u.song.bpm!=293 && !u.menu);
        if (u.screen!=i) choose(&u,i);
        tap(&u,CLEAR);
        assert(u.screen==HOME && !u.menu);
        process_commands(&q,&engine);
    }
    for (int d=-1; d<=1; d+=2) {
        ui_action(&u,NAV,true);
        for (int i=1; i<=TABS; i++) {
            if (u.screen==BUS) {
                const int group[]={0,SPACE_ROW,DYNAMICS_ROW,FX_BASE+COMP_ON,FX_BASE+PUMP_ON,AMP_ROW};
                u.cursor[BUS]=SEND_DELAY;
                for (int j=1; j<=FX_GROUPS; j++) {
                    tap(&u,d>0 ? RIGHT : LEFT);
                    assert(u.screen==BUS && u.cursor[BUS]==group[(FX_GROUPS+d*j)%FX_GROUPS]);
                }
                ui_action(&u,NAV,false);
                tap(&u,d>0 ? R : L);
                ui_action(&u,NAV,true);
            } else tap(&u,d>0 ? RIGHT : LEFT);
            assert(u.screen==(TABS+d*i)%TABS);
        }
        ui_action(&u,NAV,false);
    }
    for (int i=0; i<2; i++) {
        int mod=i ? NAV : EDIT;
        u.song.order[0][0]=u.song.chain[0][0]=0;
        u.song.phrase[0][0][0].note=68;
        choose(&u,PHRASE);
        chord(&u,mod,CLEAR);
        assert(u.screen==PHRASE && selected_step(&u)->note==EMPTY);
        choose(&u,CHAIN);
        chord(&u,mod,CLEAR);
        assert(u.screen==CHAIN && selected_phrase(&u)==EMPTY);
    }
    choose(&u,ARRANGE);
    tap(&u,R); assert(u.screen==SEQUENCE);
    tap(&u,L); assert(u.screen==ARRANGE);
    tap(&u,L); assert(u.screen==SONG);
    tap(&u,R); assert(u.screen==ARRANGE);
    tap(&u,AUDITION);
    assert(u.song.arrangement.length==1);
    chord(&u,NAV,AUDITION);
    assert(u.deck.prompt==ASK_UPDATE);
    tap(&u,CLEAR);
    assert(!u.deck.prompt);
    chord(&u,EDIT,CLEAR);
    assert(u.menu==CONFIRM_CLEAR && u.song.arrangement.length==1);
    tap(&u,EDIT);
    process_commands(&q,&engine);
    u.song.chain[0][0]=0;
    u.song.phrase[0][0][0].note=68;
    u.song.phrase[0][0][1].note=69;
    u.song.phrase[0][0][1].instrument=5;
    choose(&u,PHRASE);
    chord(&u,NAV,UP);
    chord(&u,NAV,AUDITION);
    assert(u.screen==SOUND && selected_instrument(&u)==5);
    tap(&u,RIGHT);
    assert(u.song.instrument[5].param[TYPE]==PULSE && !u.song.instrument[0].param[TYPE]);
    choose(&u,EXPORT_WAV);
    assert(u.screen==EXPORT);
    capture(&u,s,r,"../menu-export.bmp");
    tap(&u,CLEAR);
    assert(u.screen==HOME);
    u.choice=1;
    choose(&u,LOAD_SONG);
    assert(u.menu==LOAD_SLOT);
    tap(&u,EDIT);
    assert(u.menu==CONFIRM_LOAD && u.song.bpm!=293);
    tap(&u,CLEAR);
    assert(!u.menu && u.song.bpm!=293);
    choose(&u,SAVE_SONG);
    tap(&u,EDIT);
    assert(u.menu==CONFIRM_SAVE);
    tap(&u,CLEAR);
    assert(!u.menu && song_load(&disk,"songs/01.tfly",err,sizeof err) && disk.bpm==293);
    choose(&u,LOOPER_PAGE);
    assert(u.deck.open);
    tap(&u,CLEAR);
    assert(!u.deck.open);
    choose(&u,MOVES_PAGE);
    assert(u.picker==STICK_EDITOR);
    tap(&u,CLEAR);
    assert(!u.picker);
    tap(&u,MENU);
    tap(&u,CLEAR);
    assert(!u.menu);
    ui_finish(&u);
    remove("songs/01.tfly");
    remove("settings.cfg");
    rmdir("songs");
    assert(!chdir("../.."));
    rmdir(dir);
    puts("All tabs, help, back, reset, confirmed file operations and legacy preferences passed");
}

// Sample the rendered header after logical scaling and letterboxing.
static void tab_pixels(UI *u, SDL_Renderer *r, SDL_Surface *s, int lw) {
    int z=small_ui(u) ? 2 : 3, n=small_ui(u) ? 5 : 7, width=(lw-24*z)/n;
    double scale=fmin((double)s->w/lw,(double)s->h/(lw*3/4));
    int x0=(s->w-lw*scale)/2, y0=(s->h-lw*3/4*scale)/2;
    for (int tab=0; tab<TABS; tab++) {
        u->screen=tab;
        ui_draw(u,r,0);
        int first=tab<n/2 ? 0 : tab>=TABS-n/2 ? TABS-n : tab-n/2;
        bool left=false,right=false;
        for (int y=y0+z*scale; y<y0+11*z*scale; y++) {
            Uint32 *row=(Uint32 *)s->pixels+y*(s->pitch/4);
            for (int x=0; x<12*z*scale; x++) {
                left|=(row[x0+x]&0xffffff)==0x91bcff;
                right|=(row[s->w-1-x0-x]&0xffffff)==0x91bcff;
            }
        }
        assert(left==(first>0) && right==(first+n<TABS));
        for (int i=0; i<n; i++) {
            int x=x0+(12*z+i*width+width/2)*scale, y=y0+1.75*z*scale;
            Uint32 c=((Uint32 *)s->pixels)[y*(s->pitch/4)+x]&0xffffff;
            assert((c==0x62ebc1)==(i==tab-first));
        }
    }
    u->screen=HOME;
}

static void crowded_tabs(const UI *base, SDL_Renderer *r) {
    static UI u;
    static Queue q; // Nested inside layout_test.
    u=*base;
    u.queue=&q;
    u.song.rhythm.click=1;
    u.live.position=300u<<16;
    u.p95=99.9f;
    u.live.cpu=999;
    u.notes=true;
    u.armed_track=7;
    u.song.progression.count=1;
    u.song.progression.chord[0]=(Chord){1,4,4};
    u.song.arrangement=(Arrangement){.length=2,.count=2,.order={0,1}};
    u.live.slot=0;
    u.live.transport=q.requested;
    u.live.queued=1;
    u.letter=0;
    atomic_store(&q.fill,1);
    atomic_store(&u.transfer.running,true);
    ui_message(&u,"RESERVED TOAST");
    for (int tab=0; tab<TABS; tab++) {
        u.screen=tab;
        ui_draw(&u,r,0);
        assert(shown("PLAY") && shown("300 BPM") && shown("NOTES REC T8") && shown("WIFI"));
        assert(shown("CLICK") && shown("CPU 999%") && shown("A HOLD  NEXT B") && shown("RESERVED TOAST"));
    }
    u.notes=false;
    atomic_store(&q.fill,0);
    u.live.loop=(LoopView){.state=LP_PLAY,.pos=1500,.frames=1600,.bars=16};
    u.screen=HOME;
    ui_draw(&u,r,0);
    assert(shown("LOOP \1 16/16"));
}

static void layout_test(void) {
    memset(&q,0,sizeof q);
    static UI u;
    static Engine e;
    Song song;
    Bank bank={0};
    char err[80];
    assert(song_load(&song,"tests/fixtures/owner-4tools.tfly",err,sizeof err));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&bank);
    tap(&u,START);
    assert(play_blocks(&u,&e,1180)>0);
    const int sizes[][3]={{640,480,1},{720,720,1},{1280,720,0},{1024,768,0},{1920,1080,0}};
    for (unsigned i=0; i<SDL_arraysize(sizes); i++) {
        int w=sizes[i][0], h=sizes[i][1];
        SDL_Window *window=SDL_CreateWindow("Layout",0,0,w,h,SDL_WINDOW_HIDDEN);
        assert(window);
        SDL_Surface *s=SDL_GetWindowSurface(window);
        assert(s && s->w==w && s->h==h && s->format->BytesPerPixel==4);
        SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);
        assert(r);
        u.prefs.ui_scale=UI_AUTO;
        ui_layout(&u,r);
        for (int k=0; k<UI_SCALES; k++) {
            u.prefs.ui_scale=k;
            assert(small_ui(&u)==(k ? k==UI_SMALL : sizes[i][2]));
            ui_draw(&u,r,0);
            int lw,lh;
            SDL_RenderGetLogicalSize(r,&lw,&lh);
            assert(lw==(small_ui(&u) ? 640 : 1024) && lh*4==lw*3);
            // Check both bars, including pixels immediately outside the canvas.
            int x=(w-h*4/3)/2, y=(h-w*3/4)/2;
            for (int py=0; py<h; py++) for (int px=0; px<w; px++)
                if (px<x || px>=w-x || py<y || py>=h-y)
                    assert((((Uint32 *)s->pixels)[py*(s->pitch/4)+px]&0xffffff)==0x101622);
            char name[80];
            snprintf(name,sizeof name,"../layout-%dx%d-%s.bmp",w,h,scale_label[k]);
            SDL_Surface *copy=SDL_ConvertSurfaceFormat(s,SDL_PIXELFORMAT_ARGB8888,0);
            assert(copy && !SDL_SaveBMP(copy,name));
            SDL_FreeSurface(copy);
            tab_pixels(&u,r,s,lw);
            crowded_tabs(&u,r);
        }
        SDL_DestroyRenderer(r);
        SDL_DestroyWindow(window);
    }
    ui_layout(&u,small_renderer);
    u.prefs.ui_scale=UI_AUTO;
    small_capture(&u,"../small-play-1.bmp");
    assert(shown("1/2"));
    tap(&u,DOWN); tap(&u,DOWN);
    assert(u.screen==HOME && u.track==4 && u.playing);
    small_capture(&u,"../small-play-2.bmp");
    assert(shown("2/2"));
    tap(&u,DOWN); tap(&u,RIGHT); tap(&u,EDIT);
    assert(u.track==7 && u.mute==128);
    tap(&u,UP); tap(&u,UP);
    assert(u.track==3 && u.screen==HOME && u.playing);
    chord(&u,L,LEFT);
    chord(&u,R,RIGHT);
    assert(u.track==3 && !u.effect[0] && !u.effect[1]);
    play_blocks(&u,&e,60);
    assert(u.live.fx.mute==128 && !memcmp(&song,&u.song,sizeof song));
    tap(&u,MENU);
    u.item=DISPLAY_SIZE;
    tap(&u,AUDITION);
    assert(!small_ui(&u) && u.menu==PAGES);
    tap(&u,AUDITION);
    assert(small_ui(&u) && u.prefs.ui_scale==UI_SMALL);
    small_capture(&u,"../small-ui-scale.bmp");
    static UI check;
    settings_load(&check);
    assert(check.prefs.ui_scale==UI_SMALL);
    tap(&u,AUDITION);
    settings_load(&check);
    assert(check.prefs.ui_scale==UI_AUTO);
    tap(&u,CLEAR);
    ui_message(&u,"Eight tracks playing");
    small_capture(&u,"../small-message.bmp");
    u.menu=CONFIRM_SAVE;
    small_capture(&u,"../small-confirm.bmp");
    u.menu=CLOSED;
    tap(&u,START);
    u.song.enabled=0x55;
    u.track=6;
    tap(&u,DOWN);
    assert(u.add_tile);
    tap(&u,LEFT);
    assert(!u.add_tile && u.track==2);
    u.song.enabled=63;
    u.track=0;
    tap(&u,L); assert(u.screen==VIEW);
    tap(&u,R); assert(u.screen==HOME && u.track==0);
    tap(&u,R); assert(u.screen==SOUND);
    tap(&u,L); assert(u.screen==HOME && u.track==0);
    tap(&u,RIGHT); tap(&u,RIGHT); assert(u.track==4);
    tap(&u,LEFT); assert(u.track==1);
    tap(&u,DOWN); tap(&u,DOWN); assert(u.track==5);
    tap(&u,UP); assert(u.track==3);
    tap(&u,DOWN); tap(&u,LEFT); tap(&u,DOWN); assert(u.add_tile);
    tap(&u,UP); tap(&u,UP); assert(u.track==2);
    tap(&u,UP); tap(&u,UP); assert(u.picker==LIVE_SCENE);
    tap(&u,CLEAR);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    bank_free(&bank);
    puts("AUTO, both overrides, centred bars, paging, held effects and hidden mute passed");
}

static void axis_event(UI *u, Binding *map, int axis, int value) {
    SDL_Event ev={.jaxis={.type=SDL_JOYAXISMOTION,.axis=axis,.value=value}};
    input_event(u,map,&ev);
}

static void stick_button(UI *u, Binding *map, int button) {
    SDL_Event ev={.jbutton={.type=SDL_JOYBUTTONDOWN,.button=button}};
    input_event(u,map,&ev);
    ev.type=SDL_JOYBUTTONUP;
    input_event(u,map,&ev);
}

static void pad_time(UI *u, int ticks) {
    while (ticks--) stick_tick(u);
}

static void stick_test(SDL_Surface *surface, SDL_Renderer *r, const Song *song) {
    Encoder k={0};
    assert(!encoder_turn(&k,-1,-0.12f));
    assert(encoder_turn(&k,-1,0.12f)==2);
    assert(encoder_turn(&k,-1,-0.12f)==-2);
    assert(!encoder_turn(&k,0,0));
    int slow=0;
    for (int i=0; i<=5; i++) slow+=encoder_turn(&k,cosf(i*0.1f),-sinf(i*0.1f));
    assert(!encoder_turn(&k,0.2f,0.1f) && !encoder_turn(&k,1,0));
    assert(slow==2 && encoder_turn(&k,cosf(0.5f),-sinf(0.5f))>slow);
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    Binding map[ACTIONS];
    assert(input_load(map,"app/buttons.cfg"));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    remove("buttons.cfg");
    ui_init(&u,&q,&bank,song);
    engine_init(&e,song,&bank);
    char readout[32];
    int type=u.song.source[0].param[SOURCE_TYPE];
    FILE *list=fopen("../stick-map.txt","w");
    assert(list);
    for (int j=0; j<SOURCES; j++) {
        u.song.source[0].param[SOURCE_TYPE]=j;
        StickMap m=stick_map(&u,0,true,false);
        fprintf(list,"| %s / %s | %s / %s |\n",m.axis[0].name,m.axis[1].name,m.axis[2].name,m.axis[3].name);
        assert(!strcmp(m.mode,"STEER"));
        assert(m.axis[1].flick==(j==BOUNCING_BALL || j==SPRING_CHAIN ||
               j==MAGNET_PENDULUM || j==PREDATOR_PREY || j==MARKOV || j==BATTLE || j==GEARS || j==PLANT || j==MARBLES || j==LIGHTNING ||
               j==SEASHORE || j==THUNDERSTORM || j==DNA));
        for (int k=0; k<4; k++) {
            assert(m.axis[k].name && m.axis[k].min<=m.axis[k].max);
            u.sticks.word[0]=pad_set(PAD_STEER,k,-52);
            u.playing=true;
            stick_readout(&u,readout);
            assert(*readout && strlen(readout)<=18);
        }
    }
    assert(!fclose(list));
    u.sticks.word[0]=0;
    u.track=2;
    u.live.pad[2]=pad_set(PAD_STEER,0,27);
    stick_readout(&u,readout);
    assert(!strcmp(readout,"STEPS +3"));
    capture(&u,surface,r,"../stick-tracker.bmp");
    u.live.pad[2]=0;
    u.track=0;
    u.song.source[0].param[SOURCE_TYPE]=LOGISTIC;
    u.live.pad[0]=pad_set(PAD_STEER,2,-63);
    stick_readout(&u,readout);
    assert(!strcmp(readout,"R 2.800"));
    u.live.pad[0]=0;
    u.playing=false;
    u.song.source[0].param[SOURCE_TYPE]=type;
    stick_reset(&u);
    assert(!stick_steer(&u,0));
    chord(&u,MENU,AUDITION);
    u.sticks.axis[2]=32767;
    for (int i=0; i<24; i++) stick_tick(&u);
    assert(stick_steer(&u,0) && (u.sticks.word[0]&PAD_STEER));
    stick_readout(&u,readout);
    assert(!strcmp(readout,"PLAY TO STEER"));
    capture(&u,surface,r,"../stick-stopped.bmp");
    u.sticks.axis[2]=0;
    stick_reset(&u);
    chord(&u,MENU,AUDITION);
    u.sticks.axis[0]=32767;
    for (int i=0; i<24; i++) stick_tick(&u);
    stick_readout(&u,readout);
    assert(!strcmp(readout,"CUTOFF +100%"));
    capture(&u,surface,r,"../stick-filter.bmp");
    u.sticks.axis[0]=0;
    for (int i=0; i<70; i++) stick_tick(&u);
    stick_readout(&u,readout);
    assert(!*readout);
    tap(&u,MENU);
    u.item=SETUP;
    tap(&u,AUDITION);
    assert(u.menu==PAGES && !u.setup && !u.picker);
    tap(&u,EDIT); tap(&u,DOWN); tap(&u,EDIT);
    assert(u.picker==STICK_SETUP && !u.setup);
    Binding cancel=map[CLEAR];
    map[CLEAR]=(Binding){.button=-1,.axis=2,.dir=1};
    axis_event(&u,map,2,30000);
    axis_event(&u,map,2,0);
    map[CLEAR]=cancel;
    assert(u.picker==SETUP_PICKER && u.pick==SETUP_STICKS);
    tap(&u,EDIT);
    assert(u.picker==STICK_SETUP);
    capture(&u,surface,r,"../stick-setup.bmp");
    int order[]={2,3,1,0}, sign[]={-1,1,1,-1};
    for (int i=0; i<4; i++) {
        axis_event(&u,map,order[i],28000*sign[i]);
        assert(u.sticks.waiting && u.sticks.step==i);
        axis_event(&u,map,order[i],0);
    }
    capture(&u,surface,r,"../stick-click.bmp");
    stick_button(&u,map,9);
    stick_button(&u,map,10);
    assert(!u.picker && u.sticks.available);
    assert(input_load(map,"buttons.cfg") && input_save(map,"buttons.cfg"));
    int index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN,4,12,0);
    assert(index>=0);
    SDL_Joystick *joy=SDL_JoystickOpen(index);
    assert(joy && !SDL_JoystickSetVirtualAxis(joy,2,-5100));
    input_sticks(&u,map,joy,NULL,"buttons.cfg");
    assert(u.sticks.available && u.sticks.map[0]==-3 && u.sticks.centre[0]==5100);
    axis_event(&u,map,2,-7000);
    pad_time(&u,90);
    assert(!u.sticks.word[0] && u.sticks.centre[0]>6800);
    axis_event(&u,map,2,-5100);
    u.message_until=0;
    tap(&u,START);
    play_blocks(&u,&e,80);
    // Physical and button pads must converge to identical words, including
    // the latch bit and destination. Exercise both signs and both axes.
    for (int mode=0; mode<3; mode++) {
        int side=mode==1, shoulder=L+side;
        if (mode==2) {
            chord(&u,MENU,AUDITION);
            assert(u.prefs.steer);
            settings_load(&u);
            assert(u.prefs.steer);
        }
        for (int dir=UP; dir<=RIGHT; dir++) {
            int i=2*side+(dir<=DOWN);
            axis_event(&u,map,order[i],32767*sign[i]*(dir==UP || dir==RIGHT ? 1 : -1));
            pad_time(&u,30);
            unsigned expected=u.sticks.word[0];
            assert(pad_axis(expected,i)==(dir==UP || dir==RIGHT ? PAD_RANGE : -PAD_RANGE));
            assert(!!(expected&PAD_STEER)==(mode==2));
            stick_button(&u,map,9+side);
            axis_event(&u,map,order[i],i ? 0 : -5100);
            pad_time(&u,20);
            unsigned held=expected|(side ? PAD_RIGHT : PAD_LEFT);
            assert(atomic_load(&q.pad[0])==held);
            stick_button(&u,map,9+side);
            stick_tick(&u);
            int first=abs(pad_axis(u.sticks.word[0],i));
            assert(first>0 && first<PAD_RANGE);
            pad_time(&u,20);
            assert(!atomic_load(&q.pad[0]));
            ui_action(&u,MENU,true);
            ui_action(&u,shoulder,true);
            ui_action(&u,MENU,false);
            ui_action(&u,dir,true);
            pad_time(&u,42);
            ui_action(&u,dir,false);
            assert(atomic_load(&q.pad[0])==expected);
            if (mode==1 && dir==RIGHT) {
                play_blocks(&u,&e,3);
                capture(&u,surface,r,"../stick-buttons.bmp");
            }
            tap(&u,EDIT);
            assert(atomic_load(&q.pad[0])==held);
            ui_action(&u,shoulder,false);
            pad_time(&u,20);
            assert(atomic_load(&q.pad[0])==held && u.screen==HOME && !u.menu && !u.mute);
            stick_button(&u,map,9+side);
            pad_time(&u,20);
        }
    }
    axis_event(&u,map,2,16400); axis_event(&u,map,3,22400);
    axis_event(&u,map,1,26000); axis_event(&u,map,0,-19100);
    pad_time(&u,20);
    play_blocks(&u,&e,20);
    assert(e.pad[0].x<0 && e.pad[0].y>0 && !e.pad[1].x);
    capture(&u,surface,r,"../stick-steer.bmp");
    chord(&u,MENU,AUDITION);
    stick_tick(&u);
    stick_button(&u,map,10);
    play_blocks(&u,&e,30);
    assert(e.mod[0][MOD_CUTOFF]<0 && e.mod[0][MOD_RES]>0);
    capture(&u,surface,r,"../stick-xy.bmp");
    tap(&u,RIGHT);
    assert(u.track==1 && u.sticks.word[0]&PAD_RIGHT && !pad_axis(u.sticks.word[0],0));
    tap(&u,LEFT);
    ui_cancel_input(&u);
    assert(!atomic_load(&q.pad[0]));
    pad_time(&u,1);
    chord(&u,MENU,HELP);
    assert(u.picker==STICK_EDITOR);
    tap(&u,HELP);
    capture(&u,surface,r,"../stick-help.bmp");
    tap(&u,CLEAR);
    tap(&u,AUDITION);
    assert(u.writing && !u.picker);
    axis_event(&u,map,3,26000);
    pad_time(&u,10);
    stick_click(&u,0);
    play_blocks(&u,&e,14);
    stick_click(&u,0);
    axis_event(&u,map,3,0);
    pad_time(&u,20);
    play_blocks(&u,&e,14);
    tap(&u,START);
    play_blocks(&u,&e,2);
    PadLane *lane=&u.song.automation.lane[0];
    assert(!u.writing && lane->count==2 && lane->point[0].word&PAD_LEFT);
    chord(&u,MENU,HELP);
    tap(&u,DOWN); tap(&u,RIGHT);
    assert(u.song.pad_cc==1);
    tap(&u,DOWN); tap(&u,RIGHT);
    assert(u.sticks.point==1);
    tap(&u,LEFT); tap(&u,DOWN);
    tap(&u,LEFT);
    assert(pad_axis(lane->point[0].word,0)==-1);
    capture(&u,surface,r,"../stick-editor.bmp");
    tap(&u,AUDITION);
    assert(u.deck.prompt==ASK_REPLACE && !u.writing);
    tap(&u,CLEAR);
    assert(!u.deck.prompt && lane->count==2);
    chord(&u,NAV,AUDITION); assert(u.deck.prompt==ASK_MOVES); tap(&u,EDIT);
    assert(!lane->count);
    tap(&u,CLEAR);
    u.message_until=0;
    // One slow clockwise detent matches one fine edit in every editor.
    for (int page=0; page<7; page++) {
        u.screen=page==0 || page==6 ? SOUND : page==3 ? BUS : page==4 ? SOURCE : SONG;

        u.picker=page==2 ? RHYTHM_EDITOR : page==5 ? MIDI_EDITOR : NO_PICKER;
        u.midi_row=MIDI_CHANNEL_ROW;
        u.pick=SWING_ROW;
        u.sound_row=LEVEL_ROW;
        u.song_row=TEMPO_ROW;
        if (page==6) u.sound_row=ENGINE_ROW+ATTACK+1;
        u.cursor[BUS]=FEEDBACK;
        u.cursor[SOURCE]=2;
        if (page==4) assert(source_field(&u,2)==PATCH_ID);
        play_blocks(&u,&e,1);
        static Song initial, manual;
        initial=u.song;
        if (page<3 || u.picker) tap(&u,RIGHT);
        else chord(&u,EDIT,RIGHT);
        manual=u.song;
        assert(memcmp(&initial,&manual,sizeof initial));
        u.song=initial;
        for (int i=0; i<=3; i++) {
            axis_event(&u,map,1,30000);
            axis_event(&u,map,0,i*4000);
            stick_tick(&u);
        }
        assert(!memcmp(&manual,&u.song,sizeof manual));
        if (page==1) capture(&u,surface,r,"../stick-knob.bmp");
        axis_event(&u,map,1,0); axis_event(&u,map,0,0);
        stick_tick(&u);
    }
    u.picker=NO_PICKER;
    u.screen=SOUND;
    u.sound_row=ENGINE_ROW+1;
    // A fast turn still uses one song snapshot.
    play_blocks(&u,&e,1);
    unsigned before=atomic_load(&q.head);
    axis_event(&u,map,1,30000);
    stick_tick(&u);
    axis_event(&u,map,0,24000);
    stick_tick(&u);
    assert(atomic_load(&q.head)==(before+1)%CAPACITY);
    axis_event(&u,map,1,0);
    axis_event(&u,map,0,0);
    axis_event(&u,map,3,-26000);
    stick_tick(&u);
    assert(u.sound_row==ENGINE_ROW+2);
    SDL_JoystickClose(joy);
    assert(!SDL_JoystickDetachVirtual(index));
    bank_free(&bank);
    remove("buttons.cfg");
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Raw stick setup, calibration, glide, latches, virtual XY, steer, moves and encoder parity passed");
}

static void controller_test(void) {
    assert(!SDL_InitSubSystem(SDL_INIT_GAMECONTROLLER));
    int index=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_UNKNOWN,2,16,0);
    assert(index>=0);
    char guid[64], config[512];
    SDL_JoystickGetGUIDString(SDL_JoystickGetDeviceGUID(index),guid,sizeof guid);
    snprintf(config,sizeof config,"%s,Test pad,a:b3,b:b2,x:b1,y:b0,guide:b4,back:b5,start:b6,"
             "leftshoulder:b7,rightshoulder:b8,dpup:b9,dpdown:b10,dpleft:b11,dpright:b12,leftx:a0,",guid);
    // Read the database next to the executable even with a separate CWD.
    FILE *db=fopen("build/gamecontrollerdb.txt","wx");
    assert(db);
    fprintf(db,"%splatform:Linux,\n",config);
    assert(!fclose(db));
    assert(!chdir("build/ui-fixture"));
    SDL_GameController *pad=input_controller();
    assert(!chdir("../.."));
    assert(!remove("build/gamecontrollerdb.txt"));
    assert(pad);
    static UI u;
    memset(&q,0,sizeof q);
    u.queue=&q;

    u.song.enabled=1;
    Binding map[ACTIONS]={0};
    SDL_Joystick *joy=SDL_GameControllerGetJoystick(pad);
    input_sticks(&u,map,NULL,pad,NULL);
    assert(u.sticks.available);
    assert(!SDL_JoystickSetVirtualAxis(joy,0,28000));
    SDL_Event motion;
    while (SDL_PollEvent(&motion)) controller_event(&u,map,pad,&motion);
    pad_time(&u,10);
    assert(pad_axis(u.sticks.word[0],0)>40);
    for (int i=0; i<2; i++) {
        assert(!SDL_JoystickSetVirtualButton(joy,3,!i));
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) controller_event(&u,map,pad,&ev);
        assert(u.held[EDIT]==!i && !u.held[HELP] && u.mute==1);
    }
    SDL_GameControllerClose(pad);
    assert(!SDL_JoystickDetachVirtual(index));
    puts("Mapped virtual controller, SDL action and duplicate joystick filtering passed");
}

// Exercise the same listener and UI publication path using only loopback.
static int begin_request(Transfer *t, const char *method, const char *path, const char *extra, int bytes) {
    int port;
    char host[INET_ADDRSTRLEN];
    assert(sscanf(t->url,"http://%15[0-9.]:%d/",host,&port)==2);
    struct sockaddr_in addr={.sin_family=AF_INET,.sin_addr.s_addr=htonl(INADDR_LOOPBACK),.sin_port=htons(port)};
    int fd=socket(AF_INET,SOCK_STREAM,0);
    assert(fd>=0 && !connect(fd,(struct sockaddr *)&addr,sizeof addr));
    char buf[512];
    int n=snprintf(buf,sizeof buf,"%s /%s HTTP/1.1\r\nHost: %s:%d\r\n%sContent-Length: %d\r\n\r\n",
                   method,path,host,port,extra,bytes);
    assert(write(fd,buf,n)==n);
    return fd;
}

static void request(Transfer *t, const char *method, const char *path, const char *extra,
                    const void *body, int bytes, char reply[2048]) {
    int fd=begin_request(t,method,path,extra,bytes), n;
    assert(write(fd,body,bytes)==bytes);
    int count=0;
    while ((n=read(fd,reply+count,2047-count))>0) count+=n;
    assert(!n && count>0);
    reply[count]=0;
    close(fd);
}

static void wifi_settle(UI *u) {
    for (int i=0; i<2000; i++) {
        ui_jobs(u);
        if (!u->transfer.probe && !u->transfer.rebinding && !u->transfer.stopping) return;
        SDL_Delay(1);
    }
    assert(!"Transfer jobs did not finish");
}

static void renew_test(UI *u, SDL_Surface *surface, SDL_Renderer *r, struct ifaddrs *wlan) {
    Transfer *t=&u->transfer;
    press(u,EDIT);
    wifi_settle(u);
    assert(!t->thread && !t->waiting && t->open);
    static const char args[]="udhcpc\0-i\0wlan0";
    DhcpFake f={.root=true,.sockets=true,.carrier=10,.status="ssid=One\n",
        .proc={{77,"/bin/busybox",args,sizeof args,123,false}}};
    t->dhcp.fake=&f;
    button(u,AUDITION,true);
    transfer_ticks+=600;
    button(u,AUDITION,false);
    capture(u,surface,r,"../transfer-start-first.bmp");
    assert(shown("START TRANSFER TO RENEW"));
    transfer_ticks+=40000;
    wifi_settle(u);
    assert(!f.reads && !f.queries && !f.signals && !strcmp(u->message,"START TRANSFER TO RENEW"));

    press(u,EDIT);
    wifi_settle(u);
    assert(t->thread && f.queries==1);
    press(u,CLEAR);
    f.carrier+=2;
    f.status="ssid=Two\n";
    transfer_ticks+=2000;
    wifi_settle(u);
    transfer_ticks+=6000;
    wifi_settle(u);
    assert(!t->open && f.signals==2 && f.target[0]==77 && f.target[1]==77);
    assert(!strcmp(u->message,"NEW NETWORK - ASKING FOR ADDRESS"));
    capture(u,surface,r,"../transfer-switch.bmp");
    assert(shown("NEW NETWORK - ASKING FOR ADDRESS"));
    char pin[7];
    strcpy(pin,t->pin);
    struct sockaddr_in *a=(struct sockaddr_in *)wlan->ifa_addr;
    a->sin_addr.s_addr=inet_addr("10.47.2.100");
    transfer_ticks+=2000;
    wifi_settle(u);
    assert(t->thread && strcmp(pin,t->pin) && !strcmp(u->message,"NEW ADDRESS 10.47.2.100"));
    choose(u,TRANSFER);
    // Keep a live link but remove IPv4. Renew is still available in WAIT.
    a->sin_addr.s_addr=0;
    transfer_ticks+=30000;
    wifi_settle(u);
    assert(t->waiting && !t->thread);
    button(u,AUDITION,true);
    transfer_ticks+=599;
    ui_update(u);
    assert(t->x_pending && f.signals==2);
    transfer_ticks++;
    ui_update(u);
    wifi_settle(u);
    assert(!t->x_pending && f.signals==4 && !strcmp(u->message,"RENEWING ADDRESS"));
    capture(u,surface,r,"../transfer-renew.bmp");
    assert(shown("HOLD X") && shown("RENEW ADDRESS") && shown("RENEWING ADDRESS"));
    transfer_ticks+=1000;
    ui_update(u);
    button(u,AUDITION,false);
    assert(!t->probe && f.signals==4 && !strcmp(u->message,"RENEWING ADDRESS"));
    transfer_ticks+=15000;
    wifi_settle(u);
    capture(u,surface,r,"../transfer-no-address.bmp");
    assert(shown("NO ADDRESS - TURN WI-FI OFF AND ON"));
    button(u,AUDITION,true);
    transfer_ticks+=600;
    button(u,AUDITION,false); // no update between button edges
    wifi_settle(u);
    capture(u,surface,r,"../transfer-cooldown.bmp");
    assert(shown("RENEW ADDRESS - WAIT 30 SECONDS") && f.signals==4);

    f.packaged=true;
    button(u,AUDITION,true);
    transfer_ticks+=600;
    button(u,AUDITION,false);
    capture(u,surface,r,"../transfer-unavailable.bmp");
    assert(shown(DHCP_UNAVAILABLE) && f.signals==4);
    press(u,EDIT);
    wifi_settle(u);
    f.packaged=false;
    int reads=f.reads;
    transfer_ticks+=60000;
    wifi_settle(u);
    assert(!t->waiting && !t->thread && reads==f.reads && f.signals==4);
    t->dhcp.fake=NULL;
    a->sin_addr.s_addr=inet_addr("192.168.0.119");
    press(u,EDIT); // finish with a running worker
}

static void transfer_test(SDL_Surface *surface, SDL_Renderer *r, const Song *song) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine engine;
    Bank bank={0};
    char tmp[]="build/wifi-ui-XXXXXX";
    assert(mkdtemp(tmp) && !chdir(tmp));
    assert(!mkdir("samples",0700));
    engine_init(&engine,song,&bank);
    ui_init(&u,&q,&bank,song);
    assert(!u.transfer.thread && !atomic_load(&u.transfer.running));
    choose(&u,TRANSFER);
    assert(u.transfer.open);
    capture(&u,surface,r,"../transfer-off.bmp");
    press(&u,HELP);
    assert(u.transfer.help);
    capture(&u,surface,r,"../transfer-help.bmp");
    assert(shown("A STARTS OR STOPS. X / REFRESH ADDRESS"));
    press(&u,CLEAR);
    Transfer *t=&u.transfer;
    struct sockaddr_in wifi={.sin_family=AF_INET,.sin_addr.s_addr=inet_addr("192.168.0.117")};
    struct ifaddrs wlan={.ifa_name="wlan0",.ifa_flags=IFF_UP|IFF_RUNNING,.ifa_addr=(struct sockaddr *)&wifi};
    t->interfaces=&wlan;
    transfer_ticks=10000;
    press(&u,AUDITION);
    assert(!t->thread && !t->waiting && !strcmp(u.message,"ADDRESS 192.168.0.117"));
    press(&u,EDIT);
    assert(atomic_load(&t->running) && strstr(t->url,"192.168.0.117:"));
    char reply[2048], cookie[128], pin[7];
    strcpy(pin,t->pin);
    request(t,"POST","login","",pin,6,reply);
    char *value=strstr(reply,"Set-Cookie: tf=");
    assert(value);
    snprintf(cookie,sizeof cookie,"Cookie: %.35s\r\n",value+12);
    unsigned char wav[46]="RIFF\x26\0\0\0WAVEfmt \x10\0\0\0\1\0\1\0\x80\xbb\0\0\0\x77\1\0\2\0\x10\0data\2\0\0\0\x23\1";
    press(&u,START);
    play_blocks(&u,&engine,2);
    assert(u.playing && atomic_load(&t->playing));
    request(t,"PUT","file/samples/Chime.wav",cookie,wav,sizeof wav,reply);
    assert(strstr(reply,"201 OK"));
    play_blocks(&u,&engine,3);
    int slot=u.sampler.slot;
    assert(slot>=2 && u.sampler.total==1 && u.sampler.entry[slot].cached);
    assert(!strcmp(bank.file[slot],"Chime.wav") && q.bank.slot[slot].pcm[0]==0x123);
    assert(atomic_load(&t->clients)==1);
    capture(&u,surface,r,"../transfer.bmp");
    press(&u,CLEAR);
    assert(!t->open && t->thread && u.playing);
    capture(&u,surface,r,"../transfer-background.bmp");
    strcat(cookie,"X-Replace: yes\r\n");
    wav[44]=0x67;
    request(t,"PUT","file/samples/Chime.wav",cookie,wav,sizeof wav,reply);
    assert(strstr(reply,"201 OK"));
    play_blocks(&u,&engine,3);
    assert(!u.sampler.retired && q.bank.slot[slot].pcm[0]==0x167);
    assert(!sound_save(&u.sounds,"TEST",&default_instrument,&bank));
    char patch[2048];
    contents("sounds/0001.tfs",patch);
    assert(!sound_delete(&u.sounds,0));
    request(t,"PUT","file/sounds/from-PC.tfs",cookie,patch,strlen(patch),reply);
    assert(strstr(reply,"201 OK"));
    play_blocks(&u,&engine,2);
    assert(sound_find(&u.sounds,"TEST")==0);
    assert(!sound_delete(&u.sounds,0) && !rmdir("sounds"));
    request(t,"GET","file/samples/Chime.wav",cookie,"",0,reply);
    play_blocks(&u,&engine,1);
    assert(!strcmp(t->last,"SENT Chime.wav"));
    char url[40];
    strcpy(url,t->url);
    // A poll and X on the same LAN must preserve the session and the
    // count of bad guesses, even while playing in the background.
    for (int i=0; i<4; i++) {
        request(t,"POST","login","","xxxxxx",6,reply);
        assert(strstr(reply,"401 Error"));
    }
    transfer_ticks+=2000;
    ui_jobs(&u);
    assert(t->checked==transfer_ticks && !strcmp(t->url,url) && !strcmp(t->pin,pin));
    choose(&u,TRANSFER);
    press(&u,AUDITION);
    assert(!strcmp(t->url,url) && !strcmp(t->pin,pin));
    request(t,"GET","ping",cookie,"",0,reply);
    assert(strstr(reply,"200 OK"));
    request(t,"POST","login","","xxxxxx",6,reply);
    assert(strstr(reply,"429 Error"));
    press(&u,AUDITION);
    request(t,"POST","login","",pin,6,reply);
    assert(strstr(reply,"429 Error"));
    press(&u,CLEAR);

    // Hold an authenticated upload open across the change. 100 Continue
    // confirms that the worker accepted it and created the temporary file.
    strcat(cookie,"Expect: 100-continue\r\n");
    int pending=begin_request(t,"PUT","file/samples/partial.wav",cookie,500);
    assert(recv(pending,reply,25,MSG_WAITALL)==25 && !memcmp(reply,"HTTP/1.1 100 Continue",21));
    wifi.sin_addr.s_addr=inet_addr("192.168.0.118");
    transfer_ticks+=1999;
    ui_jobs(&u);
    assert(!strcmp(t->url,url));
    transfer_ticks++;
    ui_jobs(&u);
    assert(t->rebinding && !atomic_load(&t->running));
    wifi_settle(&u);
    assert(!t->open && t->thread && !t->waiting && !atomic_load(&t->clients));
    assert(read(pending,reply,1)==0 && !close(pending) && access("samples/partial.wav",F_OK));
    assert(strstr(t->url,"192.168.0.118:") && strcmp(t->pin,pin));
    assert(!strcmp(u.message,"NEW ADDRESS 192.168.0.118"));
    char link[52];
    uint8_t qr[QR_SIDE][QR_SIDE];
    snprintf(link,sizeof link,"%s#%s",t->url,t->pin);
    transfer_qr(qr,link);
    assert(!memcmp(qr,t->qr,sizeof qr));
    capture(&u,surface,r,"../transfer-new-address.bmp");
    assert(shown("NEW ADDRESS 192.168.0.118") && shown("WIFI"));
    choose(&u,TRANSFER);
    capture(&u,surface,r,"../transfer-rebound.bmp");
    assert(shown("NEW ADDRESS 192.168.0.118") && shown("REFRESH ADDRESS") && shown("HELP"));
    request(t,"GET","ping",cookie,"",0,reply);
    assert(strstr(reply,"401 Error"));
    request(t,"POST","login","",pin,6,reply);
    assert(strstr(reply,"401 Error"));
    request(t,"POST","login","",t->pin,6,reply);
    assert(strstr(reply,"200 OK")); // the previous lockout ended
    strcpy(pin,t->pin);
    t->interfaces=NULL;
    press(&u,AUDITION); // loss before the next poll
    wifi_settle(&u);
    assert(t->waiting && !t->thread && !*t->url && !atomic_load(&t->clients));
    memset(qr,0,sizeof qr);
    assert(!memcmp(qr,t->qr,sizeof qr));
    capture(&u,surface,r,"../transfer-waiting.bmp");
    assert(shown("NO NETWORK - WAITING") && shown("WAIT") && shown("REFRESH ADDRESS"));
    assert(!shown("WIFI") && !shown("SIX-DIGIT PIN") && !shown(pin) && !shown("NEW ADDRESS 192.168.0.118"));
    t->interfaces=&wlan;
    transfer_ticks+=2000;
    ui_jobs(&u);
    assert(t->thread && !t->waiting && strcmp(t->pin,pin) && strstr(t->url,"192.168.0.118:"));
    strcpy(pin,t->pin);
    press(&u,CLEAR);
    press(&u,START);
    choose(&u,SEQUENCE);
    assert(u.screen==SEQUENCE);
    choose(&u,TRANSFER);
    press(&u,EDIT);
    wifi_settle(&u);
    assert(!t->thread && !atomic_load(&t->running));
    press(&u,EDIT);
    assert(t->thread && strcmp(pin,t->pin));
    // Same address, even across a manual restart, keeps the failure count.
    for (int i=0; i<4; i++) {
        request(t,"POST","login","","xxxxxx",6,reply);
        assert(strstr(reply,"401 Error"));
    }
    press(&u,EDIT);
    press(&u,EDIT);
    wifi_settle(&u);
    request(t,"POST","login","","xxxxxx",6,reply);
    assert(strstr(reply,"429 Error"));
    press(&u,EDIT);
    t->interfaces=NULL;
    press(&u,EDIT);
    wifi_settle(&u);
    assert(t->waiting && !t->thread && !*t->url);
    press(&u,EDIT);
    wifi_settle(&u);
    assert(!t->waiting && !t->thread);
    press(&u,EDIT);
    transfer_ticks+=2000;
    atomic_fetch_add(&t->advance,901);
    wifi_settle(&u);
    assert(!t->waiting && !t->thread && strstr(t->last,"IDLE"));
    press(&u,EDIT);
    t->interfaces=&wlan;
    press(&u,AUDITION);
    assert(t->thread && !t->waiting);
    strcpy(pin,t->pin);
    wifi.sin_addr.s_addr=inet_addr("192.168.0.119");
    press(&u,AUDITION);
    wifi_settle(&u);
    assert(strstr(t->url,"192.168.0.119:") && strcmp(pin,t->pin));
    assert(!strcmp(u.message,"NEW ADDRESS 192.168.0.119"));
    renew_test(&u,surface,r,&wlan);
    transfer_ticks=0;
    ui_finish(&u);
    assert(!t->thread && !atomic_load(&t->running));
    bank_free(&bank);
    assert(bank_load(&bank,"samples",song) && bank.slot[slot].pcm[0]==0x167);
    ui_init(&u,&q,&bank,song);
    assert(!u.transfer.thread && !atomic_load(&u.transfer.running));
    ui_finish(&u);
    bank_free(&bank);
    assert(!remove("samples/Chime.wav") && !remove("samples/slots.cfg") && !rmdir("samples"));
    remove("settings.cfg");
    assert(!chdir("../..") && !rmdir(tmp));
    puts("Transfer playback, uploads, library, restart, address changes, waiting, sessions and lockout passed");
}

static void scope_test(SDL_Surface *surface, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song s, original;
    Bank bank={0};
    song_init(&s);
    s.order[0][1]=s.order[1][2]=s.chain[0x10][0]=s.chain[0x10][1]=0x10;
    s.phrase[0x10][0][0]=make_step(60,8,90,GATE,3,0);
    s.instrument[8].param[TYPE]=DRUM;
    s.source[1].param[PATCH_ID]=8;
    ui_init(&u,&q,&bank,&s);
    engine_init(&e,&s,&q.bank);
    u.track=1;
    u.screen=PHRASE;
    chord(&u,NAV,HELP);
    assert(u.vary.prompt && u.vary.edit.copy==V_HERE);
    capture(&u,surface,r,"build/vary-share.bmp");
    press(&u,RIGHT);
    assert(u.vary.edit.copy==V_EVERYWHERE);
    press(&u,EDIT); press(&u,EDIT);
    assert(play_blocks(&u,&e,1)>0 && e.loop_phrase==LOOP_LINK && e.track==1);
    assert(e.song.order[0][1]==0x10 && e.song.phrase[0x10][0][0].level!=90);
    press(&u,CLEAR); play_blocks(&u,&e,1);
    assert(!memcmp(&s,&e.song,sizeof s));
    u.screen=CHAIN;
    chord(&u,NAV,HELP);
    assert(u.vary.prompt && u.vary.edit.scope==VS_CHAIN);
    press(&u,EDIT);
    capture(&u,surface,r,"build/vary-chain.bmp");
    press(&u,EDIT);
    assert(play_blocks(&u,&e,376)>0 && e.loop_phrase==LOOP_CHAIN && e.serial>=2);
    assert(e.song.order[0][1]==0x11 && e.song.chain[0x11][1]==0x11);
    press(&u,CLEAR); play_blocks(&u,&e,1);
    assert(!memcmp(&s,&e.song,sizeof s) && !memcmp(&s,&u.song,sizeof s));
    chord(&u,NAV,HELP); press(&u,R);
    assert(u.vary.prompt && u.vary.edit.scope==VS_PHRASE);
    press(&u,EDIT); press(&u,HELP);
    capture(&u,surface,r,"build/vary-part-help.bmp");
    press(&u,HELP); press(&u,EDIT);
    assert(play_blocks(&u,&e,1)>0 && e.song.chain[0x11][1]==0x10);
    capture(&u,surface,r,"build/vary-phrase.bmp");
    press(&u,NAV); play_blocks(&u,&e,374);
    assert(e.song.order[0][1]==0x11);
    play_blocks(&u,&e,1);
    assert(!memcmp(&s,&e.song,sizeof s));
    press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
    assert(u.history.count==1 && selected_phrase(&u)==0x11);
    ui_history(&u,false); play_blocks(&u,&e,1);
    assert(!memcmp(&s,&u.song,sizeof s) && !memcmp(&s,&e.song,sizeof s));
    if (u.playing) { press(&u,START); play_blocks(&u,&e,1); }
    for (int p=0x11; p<PHRASES; p++) u.song.phrase[p][0][0]=s.phrase[0x10][0][0];
    history_reset(&u);
    chord(&u,NAV,HELP);
    press(&u,LEFT);
    assert(u.vary.full && u.vary.edit.copy==V_EVERYWHERE);
    capture(&u,surface,r,"build/vary-full.bmp");
    press(&u,CLEAR);
    free(u.vary.candidate); free(u.vary.origin);
    history_free(&u.history);

    s.order[1][2]=EMPTY;
    s.source[1].param[SOURCE_TYPE]=TUMBLER;
    for (int i=0; i<2; i++) s.arrangement.scene[scene_add(&s,0)].sounds=1;
    ui_init(&u,&q,&bank,&s);
    engine_init(&e,&s,&q.bank);
    u.track=1;
    u.block=1;
    ui_select_scene(&u);
    play_blocks(&u,&e,1);
    int screens[]={HOME,SOUND,SOURCE,ARRANGE}, scopes[]={VS_TRACK,VS_SOUND,VS_TOOL,VS_SCENE};
    const char *images[]={"build/vary-track.bmp","build/vary-sound.bmp","build/vary-tool.bmp","build/vary-scene.bmp"};
    for (int i=0; i<4; i++) {
        u.screen=screens[i];
        chord(&u,NAV,HELP);
        assert(u.picker==VARY_PICKER && u.vary.edit.scope==scopes[i] && !u.vary.prompt);
        assert(u.vary.edit.id==(i==1 ? 8 : 1));
        capture(&u,surface,r,images[i]);
        assert(!shown("KEY") && !shown("TEMPO") && !shown("CHORDS"));
        press(&u,EDIT);
        float peak=play_blocks(&u,&e,4);
        if (i==1) {
            assert(!e.playing && peak>0 && u.preview_track==1);
            u.vary.note_time-=350;
            ui_update(&u);
            assert(u.preview_track==EMPTY);
        } else assert(e.playing && e.letter==(i ? 1 : 0));
        press(&u,CLEAR);
        play_blocks(&u,&e,1);
        saved_mix(&original,&u);
        assert(!memcmp(&s,&original,sizeof s) && !e.playing);
    }
    for (int i=0; i<2; i++) {
        u.screen=i ? SOURCE : SOUND;
        chord(&u,NAV,HELP);
        press(&u,EDIT); play_blocks(&u,&e,2);
        press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
        if (u.playing) press(&u,START);
        play_blocks(&u,&e,1);
    }
    assert(u.history.count==2 && u.song.prior_count==1 && u.song.prior[0].scope==VS_SOUND);
    saved_mix(&original,&u);
    choose(&u,SONG); press(&u,UP); press(&u,EDIT);
    for (int i=0; i<VAR_REBUILD; i++) press(&u,DOWN);
    press(&u,EDIT);
    assert(u.vary.rebuild && !memcmp(&original,u.vary.candidate,sizeof original));
    press(&u,CLEAR); play_blocks(&u,&e,1);
    free(u.vary.candidate); free(u.vary.origin);
    history_free(&u.history);
    puts("Scoped Vary: targets, sharing, auditions, compare, discard and single undo passed");
}

static void vary_test(SDL_Surface *surface, SDL_Renderer *r) {
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    static Song song, saved, kept;
    Bank bank={0};
    song_init(&song);
    song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0]=make_step(60,0,90,GATE,3,0);
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,SONG);
    press(&u,UP);
    assert(u.song_row==VARY_ROW);
    capture(&u,surface,r,"build/vary-row.bmp");
    press(&u,EDIT);
    assert(u.picker==VARY_PICKER && u.vary.edit.groups==V_DEFAULT);
    capture(&u,surface,r,"build/vary-panel.bmp");
    press(&u,HELP);
    capture(&u,surface,r,"build/vary-help.bmp");
    press(&u,CLEAR);
    for (int i=0; i<17; i++) press(&u,RIGHT);
    press(&u,UP);
    assert(u.pick==VAR_EXPAND);
    press(&u,EDIT);
    for (int i=0; i<=V_SOUNDS; i++) press(&u,DOWN);
    for (int i=0; i<25; i++) press(&u,RIGHT);
    assert(u.vary.edit.group[V_SOUNDS]==42);
    capture(&u,surface,r,"build/vary-seeds.bmp");
    for (int i=0; i<VAR_ROWS; i++) {
        ui_draw(&u,r,0); u.prefs.ui_scale=UI_SMALL; ui_draw(&u,small_renderer,0); u.prefs.ui_scale=UI_AUTO;
        press(&u,DOWN);
    }
    while (u.pick!=VAR_TRACK+1) press(&u,UP);
    press(&u,RIGHT);
    assert(u.vary.edit.locks==2);
    capture(&u,surface,r,"build/vary-tracks.bmp");
    press(&u,EDIT);
    assert(u.playing && u.vary.candidate->vary.seed==17);
    assert(play_blocks(&u,&e,1)>0 && e.song.vary.group[V_SOUNDS]==42);
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    assert(!e.playing && !memcmp(&song,&e.song,sizeof song) && !memcmp(&song,&u.song,sizeof song));
    assert(!u.history.count);
    press(&u,START);
    play_blocks(&u,&e,1);
    press(&u,EDIT); press(&u,EDIT); press(&u,AUDITION);
    play_blocks(&u,&e,374);
    assert(e.playing && e.frame==96000 && e.variation && !*e.song.title);
    capture(&u,surface,r,"build/vary-queued.bmp");
    play_blocks(&u,&e,1);
    assert(e.song.vary.seed==2 && !e.variation && e.frame==96256);
    press(&u,NAV);
    play_blocks(&u,&e,374);
    assert(e.song.vary.seed==2);
    play_blocks(&u,&e,1);
    assert(!memcmp(&song,&e.song,sizeof song));
    press(&u,NAV);
    play_blocks(&u,&e,375);
    assert(e.song.vary.seed==2);
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    assert(e.playing && !memcmp(&song,&e.song,sizeof song));
    assert(!memcmp(&song,&u.song,sizeof song) && !u.history.count);
    press(&u,START);
    play_blocks(&u,&e,1);
    free(u.vary.candidate);
    history_free(&u.history);

    char error[128];
    assert(!chdir("build/ui-fixture"));
    assert(song_load(&song,"songs/tutorial.tfly",error,sizeof error));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    u.active_file=u.file=TUTORIAL_FILE;
    choose(&u,SONG);
    press(&u,START);
    play_blocks(&u,&e,1);
    press(&u,UP); press(&u,EDIT); press(&u,EDIT);
    play_blocks(&u,&e,2811);
    assert(e.letter==0 && e.variation && !*e.song.title);
    play_blocks(&u,&e,1);
    assert(e.letter==1 && e.playing && !strcmp(e.song.title,"Slip Angle v1"));
    press(&u,NAV);
    play_blocks(&u,&e,352);
    assert(e.letter==1 && !*e.song.title);
    press(&u,NAV);
    play_blocks(&u,&e,352);
    assert(e.letter==1 && *e.song.title);
    press(&u,DOWN); press(&u,DOWN); press(&u,EDIT);
    assert(!u.picker && u.history.count==1 && u.history.cursor==1);
    saved_mix(&kept,&u);
    assert(!strcmp(kept.title,"Slip Angle v1"));
    ui_history(&u,false);
    play_blocks(&u,&e,1);
    saved_mix(&saved,&u);
    assert(!memcmp(&song,&saved,sizeof song));
    ui_history(&u,true);
    play_blocks(&u,&e,1);
    free(u.vary.origin); u.vary.origin=NULL;
    press(&u,EDIT);
    for (int i=0; i<VAR_REBUILD; i++) press(&u,DOWN);
    press(&u,EDIT);
    assert(u.vary.rebuild && !memcmp(&kept,u.vary.candidate,sizeof kept));
    press(&u,CLEAR);
    play_blocks(&u,&e,1);
    assert(!e.variation && e.playing);
    press(&u,START);
    play_blocks(&u,&e,1);
    free(u.vary.candidate); free(u.vary.origin);
    history_free(&u.history);
    assert(!chdir("../.."));
    puts("Vary panel, overrides, cancel, bar and scene boundaries, Keep, undo and rebuild passed");
}

static void bach_test(SDL_Surface *surface, SDL_Renderer *r) {
    static Song song;
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    u.prefs.captions=true;
    for (int i=0; i<NEW_FILE; i++) assert(file_at(file_index(i))==i);
    static const struct {
        int file, scenes, blocks;
        const char *name, *label, *caption;
    } songs[]={
        {WINTER_FILE,15,450,"winter","WINTER","Shivers rise from the bass"},
        {KELLNER_FILE,5,200,"kellner","KELLNER FANTASIA","A D chord opens one string at a time"},
        {VERTIGE_FILE,18,200,"vertige","LE VERTIGO","Vertigo starts with a rising scale"},
        {RAMEAU_FILE,4,100,"rameau","RAMEAU PRELUDE","Free opening in A minor"},
        {FUGUE_FILE,8,450,"fugue","BACH FUGUE","Middle sets the subject in E minor"},
        {RONDO_FILE,14,450,"rondo","HORN RONDO","The hunting call skips into six"},
        {GOLDBERG_FILE,4,450,"goldberg","GOLDBERG VAR. 1","T1 right hand starts the run"},
        {COURANTE_FILE,4,450,"courante","COURANTE","One running line in D minor"},
        {ZUMBA_FILE,6,200,"zumba","ZUMBA QUE ZUMBA","Por corrido. Count six eighths"},
        {SEIS_FILE,0,200,"seis","SEIS DERECHO",NULL},
        {GABAN_FILE,0,200,"gaban","GABAN",NULL},
        {ZUMBA_START_FILE,0,200,"zumba-start","ZUMBA START",NULL}
    };
    char path[64];
    choose(&u,LOAD_SONG);
    for (int i=0; i<7; i++) press(&u,LEFT);
    for (int i=SDL_arraysize(songs)-1; i>=0; i--) {
        assert(u.choice==songs[i].file && file_index(u.choice)==16+19+i); // +11: TUTORIAL 4, BATTLE, MACHINES, GAMES, NATURE, the four game songs, WEATHER and DNA are listed after TUTORIAL 3
        snprintf(path,sizeof path,"../%s-load.bmp",songs[i].name);
        capture(&u,surface,r,path);
        assert(shown(songs[i].label));
        press(&u,LEFT);
    }
    assert(u.choice==CALLS_FILE);
    capture(&u,surface,r,"../struck-load.bmp");
    press(&u,LEFT);
    assert(u.choice==WTC_FILE);
    capture(&u,surface,r,"../baroque-wtc.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==WTC_FILE && u.song.arrangement.length==8);
    play_blocks(&u,&e,1);
    press(&u,START); play_blocks(&u,&e,20);
    ui_update(&u);
    assert(u.cue.index==1);
    u.message_until=0;
    capture(&u,surface,r,"../baroque-wtc-play.bmp");
    press(&u,START); play_blocks(&u,&e,1);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE && u.choice!=BACH_FILE; i++) press(&u,LEFT);
    assert(u.choice==BACH_FILE);
    capture(&u,surface,r,"../baroque-bach.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==BACH_FILE && u.song.arrangement.length==12);
    play_blocks(&u,&e,1);
    press(&u,START); play_blocks(&u,&e,20);
    ui_update(&u);
    assert(u.cue.index==1);
    u.message_until=0;
    capture(&u,surface,r,"../baroque-bach-play.bmp");
    press(&u,START); play_blocks(&u,&e,1);
    u.screen=SOUND;
    u.sound_row=sound_rows(&u)-2;
    press(&u,RIGHT);
    assert(u.song.instrument[selected_instrument(&u)].piece.variant==OCTAVE_QUILL);
    press(&u,RIGHT);
    assert(u.song.instrument[selected_instrument(&u)].piece.variant==TANGENT);
    press(&u,DOWN); press(&u,LEFT);
    assert(u.song.instrument[selected_instrument(&u)].piece.detail==99);
    u.screen=HOME;
    choose(&u,KEYS_MODE);
    u.sticks.axis[1]=32767;
    stick_tick(&u);
    play_blocks(&u,&e,1);
    assert(e.pressure==PAD_RANGE);
    capture(&u,surface,r,"../baroque-keys.bmp");
    u.song.instrument[simple_patch(&u.song,u.track)]=preset_sound(SOLO_VIOLIN);
    capture(&u,surface,r,"../bow-keys.bmp");
    u.song.instrument[simple_patch(&u.song,u.track)]=preset_sound(OBOE);
    u.message_until=0;
    capture(&u,surface,r,"../wind-keys.bmp");
    stick_leave(&u);
    assert(!atomic_load(&q.pressure));
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE && u.choice!=CALLS_FILE; i++) press(&u,RIGHT);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==CALLS_FILE && u.song.arrangement.length==2);
    play_blocks(&u,&e,1);
    press(&u,START); play_blocks(&u,&e,450);
    ui_update(&u);
    assert(u.cue.index==1);
    u.message_until=0;
    capture(&u,surface,r,"../struck-play.bmp");
    press(&u,START); play_blocks(&u,&e,1);
    for (int i=0; i<(int)SDL_arraysize(songs); i++) {
        choose(&u,LOAD_SONG);
        press(&u,RIGHT);
        assert(u.choice==songs[i].file);
        press(&u,EDIT); press(&u,EDIT);
        assert(u.file==songs[i].file && u.song.arrangement.length==songs[i].scenes);
        if (u.file==FUGUE_FILE) assert(u.song.enabled==7);
        if (u.file==COURANTE_FILE) assert(preset_id(&u.song.instrument[0])==ALTO_GUITAR);
        play_blocks(&u,&e,1);
        press(&u,START);
        float peak=play_blocks(&u,&e,songs[i].blocks);
        assert(peak>.01f);
        ui_update(&u);
        if (!songs[i].caption) {
            Instrument lead=preset_sound(ARPA);
            lead.param[PAN]=-12;
            assert(!u.cue.index && u.song.enabled==15 && !memcmp(&u.song.instrument[0],&lead,sizeof lead));
            press(&u,START); play_blocks(&u,&e,1);
            continue;
        }
        assert(u.cue.index==1);
        u.message_until=0;
        snprintf(path,sizeof path,"../%s-play.bmp",songs[i].name);
        capture(&u,surface,r,path);
        u.screen=VIEW;
        ui_update(&u);
        snprintf(path,sizeof path,"../%s-view.bmp",songs[i].name);
        capture(&u,surface,r,path);
        assert(shown(songs[i].caption));
        if (u.file==KELLNER_FILE) assert(shown("EQ / KELLNER"));
        u.screen=HOME;
        press(&u,START); play_blocks(&u,&e,1);
    }
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
}

// TUTORIAL 4 sits four steps right of slot 16 and loads Slip Angle Wide.
static void tutorial4_test(SDL_Surface *surface, SDL_Renderer *r) {
    static Song song;
    static UI u;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-16; i++) press(&u,LEFT);
    assert(u.choice==16);
    press(&u,RIGHT); press(&u,RIGHT); press(&u,RIGHT); assert(u.choice==TUTORIAL3_FILE);
    press(&u,RIGHT); assert(u.choice==TUTORIAL4_FILE && file_index(u.choice)==TUTORIAL3_FILE+1);
    ui_draw(&u,r,0);
    assert(shown("TUTORIAL 4"));
    capture(&u,surface,r,"../tutorial4-load.bmp");
    press(&u,RIGHT); assert(u.choice==BATTLE_FILE);
    press(&u,RIGHT); assert(u.choice==MACHINES_FILE);
    press(&u,RIGHT); assert(u.choice==GAMES_FILE);
    press(&u,RIGHT); assert(u.choice==NATURE_FILE);
    static const char *const game[]={"ALDERAN MENU","READY ROOM","LONG WATCH","CONTACT"};
    for (int i=0; i<4; i++) {
        press(&u,RIGHT); assert(u.choice==GAME_MENU_FILE+i);
        ui_draw(&u,r,0);
        assert(shown(game[i]));
    }
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==GAME_BATTLE_FILE && u.song.bpm==130 && !*u.song.title);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE && u.choice!=GAME_BATTLE_FILE; i++) press(&u,RIGHT);
    press(&u,RIGHT); assert(u.choice==WEATHER_FILE);
    press(&u,RIGHT); assert(u.choice==DNA_FILE_ID);
    press(&u,RIGHT); assert(u.choice==KIT_FILE);
    for (int i=0; i<11; i++) press(&u,LEFT);
    assert(u.choice==TUTORIAL4_FILE);
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==TUTORIAL4_FILE && song_bars(&u.song)==92);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
}

// The example song, every picture of its tool in both layouts, the X groups,
// its settings and the line that explains a missing battle.
static void battle_test(SDL_Surface *surface, SDL_Renderer *normal) {
    static Song song;
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(BATTLE_FILE); i++) press(&u,LEFT);
    assert(u.choice==BATTLE_FILE);
    ui_draw(&u,normal,0);
    assert(shown("BATTLE"));
    capture(&u,surface,normal,"../battle-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==BATTLE_FILE && u.song.arrangement.length==6 && u.song.battle.count);
    play_blocks(&u,&e,1);
    assert(e.song.battle.id==u.song.battle.id && !memcmp(&e.song.battle,&u.song.battle,sizeof(Battle)));
    for (int small=0; small<2; small++) {
        press(&u,START);
        // Into the first skirmish, about ten seconds.
        assert(play_blocks(&u,&e,1900)>.01f);
        ui_update(&u);
        SDL_Surface *s=small ? small_surface : surface;
        SDL_Renderer *r=small ? small_renderer : normal;
        const char *name[][2]={{"../battle-play.bmp","../small-battle-play.bmp"},{"../battle-source.bmp","../small-battle-source.bmp"},
            {"../battle-source-low.bmp","../small-battle-source-low.bmp"},{"../battle-picker.bmp","../small-battle-picker.bmp"},
            {"../battle-silent.bmp","../small-battle-silent.bmp"},{"../battle-silent-play.bmp","../small-battle-silent-play.bmp"},
            {"../battle-help.bmp","../small-battle-help.bmp"}};
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        ui_layout(&u,r);
        u.message_until=0;
        while (u.track!=1) press(&u,u.track<1 ? RIGHT : LEFT);
        // Wait for a shot, so the picture shows a lit note.
        for (int i=0; i<400 && u.live.scene[1].fight.flash[SHOT_BURST]<.7f; i++) play_blocks(&u,&e,1);
        assert(u.live.scene[1].fight.flash[SHOT_BURST]>=.7f && u.live.scene[1].fight.heat>0);
        capture(&u,s,r,name[0][small]);
        choose(&u,SOURCE);
        assert(u.screen==SOURCE);
        tool_field(&u,HEAR_KIND);
        for (int i=0; i<400 && u.live.scene[1].fight.flash[SHOT_BURST]<.7f; i++) play_blocks(&u,&e,1);
        u.message_until=0;
        capture(&u,s,r,name[1][small]);
        assert(shown("SHOT BURSTS") && shown("HEAR"));
        int *p=u.song.source[1].param;
        Source before=u.song.source[1];
        for (int f=HEAR_KIND; f<GEAR_WHEELS; f++) {
            tool_field(&u,f);
            int old=p[f];
            chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
            assert(p[f]!=old);
            play_blocks(&u,&e,1);
            assert(e.song.source[1].param[f]==p[f]);
            chord(&u,MENU,LEFT);
            assert(p[f]==old);
            play_blocks(&u,&e,1);
        }
        u.message_until=0;
        capture(&u,s,r,name[2][small]);
        // X walks through six groups and comes back to shots only. Undo too.
        int sets[6];
        for (int i=0; i<6; i++) {
            press(&u,AUDITION);
            sets[i]=0;
            for (int k=0; k<BATTLE_KINDS; k++) sets[i]|=p[HEAR_KIND+k]<<k;
            for (int j=0; j<i; j++) assert(sets[j]!=sets[i]);
            play_blocks(&u,&e,1);
        }
        assert(sets[5]==1<<SHOT_BURST && !memcmp(&before,&u.song.source[1],sizeof before));
        chord(&u,MENU,LEFT);
        assert(memcmp(&before,&u.song.source[1],sizeof before));
        chord(&u,MENU,RIGHT);
        assert(!memcmp(&before,&u.song.source[1],sizeof before));
        play_blocks(&u,&e,1);
        press(&u,HELP);
        capture(&u,s,r,name[6][small]);
        assert(shown("NEXT GROUP OF EVENTS TO HEAR"));
        press(&u,CLEAR);
        u.screen=HOME;
        press(&u,AUDITION);
        assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==BATTLE);
        play_blocks(&u,&e,20);
        freeze_ticks=true;
        capture(&u,s,r,name[3][small]);
        freeze_ticks=false;
        press(&u,CLEAR);
        play_blocks(&u,&e,1);
        // Without a list the track is silent and says so on both pages.
        static Battle saved;
        saved=u.song.battle;
        u.song.battle=(Battle){0};
        capture(&u,s,r,name[5][small]);
        assert(shown("NO BATTLE") && shown("SILENT"));
        u.screen=SOURCE;
        capture(&u,s,r,name[4][small]);
        assert(shown("NO BATTLE IN THIS SONG"));
        u.song.battle=saved;
        u.screen=HOME;
        press(&u,START); play_blocks(&u,&e,1);
    }
    ui_layout(&u,normal);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Battle song, both layouts, every setting, X groups, undo and the missing list passed");
}

// The example song with the three tools of TF75: pictures while they play in
// both layouts, every setting by hand and back, X, undo and Randomise.
static void machines_test(SDL_Surface *surface, SDL_Renderer *normal) {
    static Song song;
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(MACHINES_FILE); i++) press(&u,LEFT);
    assert(u.choice==MACHINES_FILE);
    ui_draw(&u,normal,0);
    assert(shown("MACHINES"));
    capture(&u,surface,normal,"../machines-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==MACHINES_FILE && u.song.arrangement.length==5);
    play_blocks(&u,&e,1);
    song=u.song;
    const struct { int track, first, end; const char *name, *shown, *help; } tool[]={
        {0,GEAR_WHEELS,PIN_BUMPERS,"gears","MEET EVERY 15 BARS","NEXT SET OF TEETH"},
        {2,PIN_BUMPERS,PLANT_RULE,"pinball","STICKS UP ARE FLIPPERS","NEXT TABLE"},
        {3,PLANT_RULE,RUN_ROWS,"plant","STEMS IN","NEW SEEDLING"}
    };
    for (int small=0; small<2; small++) {
        SDL_Surface *s=small ? small_surface : surface;
        SDL_Renderer *r=small ? small_renderer : normal;
        const char *size=small ? "small-" : "";
        char path[64];
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        ui_layout(&u,r);
        press(&u,START);
        // Into the scene where all of them play, a minute from the start.
        assert(play_blocks(&u,&e,11300)>.01f);
        const Scene *live=u.live.scene;
        u.track=0;
        // Wait for a note of every tool, so the picture shows lit parts.
        for (int i=0; i<2000 && !(live[0].glow[0]>.5f && live[2].pin.live && live[2].pin.count==24); i++) play_blocks(&u,&e,1);
        assert(live[0].glow[0]>.5f && live[2].pin.live);
        u.message_until=0;
        snprintf(path,sizeof path,"../%smachines-play.bmp",size);
        capture(&u,s,r,path);
        for (int i=0; i<3; i++) {
            u.screen=HOME;
            u.track=tool[i].track;
            choose(&u,SOURCE);
            assert(u.screen==SOURCE);
            tool_field(&u,tool[i].first);
            const Scene *a=live+tool[i].track;
            for (int j=0; j<3000; j++) {
                float lit=0;
                for (int k=0; k<BUMPERS; k++) lit=fmaxf(lit,i==0 ? a->glow[k%WHEELS] : i==1 ? a->pin.flash[k] : a->plant.flash[k]);
                if (lit>.7f) break;
                assert(j<2999);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            bool found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].shown)!=NULL;
            assert(found);
            int t=tool[i].track, *p=u.song.source[t].param;
            for (int f=tool[i].first; f<tool[i].end; f++) {
                tool_field(&u,f);
                int old=p[f];
                chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
                assert(p[f]!=old);
                play_blocks(&u,&e,1);
                assert(e.song.source[t].param[f]==p[f]);
                chord(&u,MENU,LEFT);
                assert(p[f]==old);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source-low.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            Source before=u.song.source[t];
            press(&u,AUDITION);
            assert(memcmp(&before,u.song.source+t,sizeof before));
            play_blocks(&u,&e,1);
            assert(!memcmp(p,e.song.source[t].param,SETTINGS*sizeof *p));
            chord(&u,MENU,LEFT);
            assert(!memcmp(&before,u.song.source+t,sizeof before));
            play_blocks(&u,&e,1);
            press(&u,HELP);
            snprintf(path,sizeof path,"../%s%s-help.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].help)!=NULL;
            assert(found);
            press(&u,CLEAR);
            u.screen=HOME;
            press(&u,AUDITION);
            assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==GEARS+i);
            play_blocks(&u,&e,20);
            if (!i) {
                freeze_ticks=true;
                snprintf(path,sizeof path,"../%smachines-picker.bmp",size);
                capture(&u,s,r,path);
                freeze_ticks=false;
            }
            press(&u,CLEAR);
            play_blocks(&u,&e,1);
        }
        u.screen=HOME;
        press(&u,START); play_blocks(&u,&e,1);
    }
    // Fifty rolls of the whole song stay in range and never touch a clock.
    static const int rate[]={GEAR_RATE,PIN_GRID,PLANT_RATE};
    for (int j=0; j<50; j++) {
        simple_randomise(&u);
        for (int i=0; i<3; i++) {
            const int *p=u.song.source[tool[i].track].param, *q=song.source[tool[i].track].param;
            for (int f=GEAR_WHEELS; f<SETTINGS; f++) assert(p[f]>=source_min[f] && p[f]<=source_max[f]);
            assert(p[rate[i]]==q[rate[i]] && p[SOURCE_TYPE]==GEARS+i);
        }
        play_blocks(&u,&e,1);
    }
    ui_layout(&u,normal);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Machines song, both layouts, every setting, X, undo and Randomise passed");
}

// A lit exit, balls that roll and a skin that has just been struck.
static bool games_lit(const Scene *live) {
    float exits=0;
    for (int i=0; i<7; i++) exits=fmaxf(exits,live[0].glow[i]);
    return exits>.4f && live[2].cue.rolling && live[2].cue.moving>2 && live[3].skin.energy>.2f;
}

static void games_test(SDL_Surface *surface, SDL_Renderer *normal) {
    static Song song;
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(GAMES_FILE); i++) press(&u,LEFT);
    assert(u.choice==GAMES_FILE);
    ui_draw(&u,normal,0);
    assert(shown("GAMES"));
    capture(&u,surface,normal,"../games-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==GAMES_FILE && u.song.arrangement.length==5);
    play_blocks(&u,&e,1);
    song=u.song;
    const struct { int track, first, end; const char *name, *shown, *help; } tool[]={
        {0,RUN_ROWS,CUE_BALLS,"marbles","BACK IN","NEXT SETTING OF THE SWITCHES"},
        {2,CUE_BALLS,SKIN_FROM,"billiards","STICK AIMS NEXT BREAK","NEXT BREAK"},
        {3,SKIN_FROM,BOLT_SKY,"skin","RIM TO RIM IN","NEXT PLACES OF THE MARKERS"}
    };
    for (int small=0; small<2; small++) {
        SDL_Surface *s=small ? small_surface : surface;
        SDL_Renderer *r=small ? small_renderer : normal;
        const char *size=small ? "small-" : "";
        char path[64];
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        ui_layout(&u,r);
        press(&u,START);
        // Into the scene where all of them play, a minute from the start.
        assert(play_blocks(&u,&e,11300)>.01f);
        const Scene *live=u.live.scene;
        u.track=0;
        // Wait for a note of every tool, so the picture shows lit parts.
        for (int i=0; i<2000 && !games_lit(live); i++) play_blocks(&u,&e,1);
        assert(games_lit(live));
        u.message_until=0;
        snprintf(path,sizeof path,"../%sgames-play.bmp",size);
        capture(&u,s,r,path);
        for (int i=0; i<3; i++) {
            u.screen=HOME;
            u.track=tool[i].track;
            choose(&u,SOURCE);
            assert(u.screen==SOURCE);
            tool_field(&u,tool[i].first);
            const Scene *a=live+tool[i].track;
            for (int j=0; j<3000; j++) {
                float lit=0;
                for (int k=0; k<CUE_MAX; k++) lit=fmaxf(lit,a->glow[k]);
                if (lit>.7f) break;
                assert(j<2999);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            bool found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].shown)!=NULL;
            assert(found);
            int t=tool[i].track, *p=u.song.source[t].param;
            for (int f=tool[i].first; f<tool[i].end; f++) {
                tool_field(&u,f);
                int old=p[f];
                chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
                assert(p[f]!=old);
                play_blocks(&u,&e,1);
                assert(e.song.source[t].param[f]==p[f]);
                chord(&u,MENU,LEFT);
                assert(p[f]==old);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source-low.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            Source before=u.song.source[t];
            press(&u,AUDITION);
            assert(memcmp(&before,u.song.source+t,sizeof before));
            play_blocks(&u,&e,1);
            assert(!memcmp(p,e.song.source[t].param,SETTINGS*sizeof *p));
            chord(&u,MENU,LEFT);
            assert(!memcmp(&before,u.song.source+t,sizeof before));
            play_blocks(&u,&e,1);
            press(&u,HELP);
            snprintf(path,sizeof path,"../%s%s-help.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].help)!=NULL;
            assert(found);
            press(&u,CLEAR);
            u.screen=HOME;
            press(&u,AUDITION);
            assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==MARBLES+i);
            play_blocks(&u,&e,20);
            if (!i) {
                freeze_ticks=true;
                snprintf(path,sizeof path,"../%sgames-picker.bmp",size);
                capture(&u,s,r,path);
                freeze_ticks=false;
            }
            press(&u,CLEAR);
            play_blocks(&u,&e,1);
        }
        u.screen=HOME;
        press(&u,START); play_blocks(&u,&e,1);
    }
    // Fifty rolls of the whole song stay in range and never touch a clock.
    static const int rate[]={RUN_RATE,CUE_GRID,SKIN_EVERY};
    for (int j=0; j<50; j++) {
        simple_randomise(&u);
        for (int i=0; i<3; i++) {
            const int *p=u.song.source[tool[i].track].param, *q=song.source[tool[i].track].param;
            for (int f=RUN_ROWS; f<BOLT_SKY; f++) assert(p[f]>=source_min[f] && p[f]<=source_max[f]);
            assert(p[rate[i]]==q[rate[i]] && p[SOURCE_TYPE]==MARBLES+i);
        }
        play_blocks(&u,&e,1);
    }
    ui_layout(&u,normal);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Games song, both layouts, every setting, X, undo and Randomise passed");
}

// A bolt on its way, a mark that was just passed and food that was found.
static bool nature_lit(const Scene *live) {
    float mark=0, food=0;
    for (int i=0; i<TIDE_MARKS_MAX; i++) mark=fmaxf(mark,live[0].glow[i]);
    for (int i=0; i<SLIME_SPOTS_MAX; i++) food=fmaxf(food,live[2].glow[i]);
    return live[3].bolt.at>6 && live[3].bolt.at<=12 && mark>.2f && food>.4f;
}

static void nature_test(SDL_Surface *surface, SDL_Renderer *normal) {
    static Song song;
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(NATURE_FILE); i++) press(&u,LEFT);
    assert(u.choice==NATURE_FILE);
    ui_draw(&u,normal,0);
    assert(shown("NATURE"));
    capture(&u,surface,normal,"../nature-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==NATURE_FILE && u.song.arrangement.length==5);
    play_blocks(&u,&e,1);
    song=u.song;
    const struct { int track, first, end; const char *name, *shown, *help; } tool[]={
        {3,BOLT_SKY,TIDE_MOON1,"lightning","12 STEPS","NEXT SKY WITH OTHER BOLTS"},
        {0,TIDE_MOON1,SLIME_PLACES,"tides","SPRING EVERY","MOVE MOON 2 AHEAD"},
        {2,SLIME_PLACES,TUBE_COUNT,"slime","SETTLED","NEXT PLACES OF THE FOOD"}
    };
    for (int small=0; small<2; small++) {
        SDL_Surface *s=small ? small_surface : surface;
        SDL_Renderer *r=small ? small_renderer : normal;
        const char *size=small ? "small-" : "";
        char path[64];
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        ui_layout(&u,r);
        press(&u,START);
        // Into the scene where all of them play, a minute from the start.
        assert(play_blocks(&u,&e,12000)>.01f);
        const Scene *live=u.live.scene;
        u.track=0;
        // Wait for a note of every tool, so the picture shows lit parts.
        for (int i=0; i<2000 && !nature_lit(live); i++) play_blocks(&u,&e,1);
        assert(nature_lit(live));
        u.message_until=0;
        snprintf(path,sizeof path,"../%snature-play.bmp",size);
        capture(&u,s,r,path);
        for (int i=0; i<3; i++) {
            u.screen=HOME;
            u.track=tool[i].track;
            choose(&u,SOURCE);
            assert(u.screen==SOURCE);
            tool_field(&u,tool[i].first);
            const Scene *a=live+tool[i].track;
            for (int j=0; j<3000; j++) {
                float lit=0;
                for (int k=0; k<TIDE_MARKS_MAX; k++) lit=fmaxf(lit,a->glow[k]);
                // Half way down, with the charge going out
                if (!i) lit=a->bolt.at>=u.song.source[3].param[BOLT_STEPS]*2/3 && a->bolt.at<u.song.source[3].param[BOLT_STEPS];
                if (lit>.7f) break;
                assert(j<2999);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            bool found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].shown)!=NULL;
            assert(found);
            for (int j=0; j<label_count; j++) assert(!strstr(labels[j].label,"..."));
            int t=tool[i].track, *p=u.song.source[t].param;
            for (int f=tool[i].first; f<tool[i].end; f++) {
                tool_field(&u,f);
                int old=p[f];
                chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
                assert(p[f]!=old);
                play_blocks(&u,&e,1);
                assert(e.song.source[t].param[f]==p[f]);
                chord(&u,MENU,LEFT);
                assert(p[f]==old);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source-low.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            Source before=u.song.source[t];
            press(&u,AUDITION);
            assert(memcmp(&before,u.song.source+t,sizeof before));
            play_blocks(&u,&e,1);
            assert(!memcmp(p,e.song.source[t].param,SETTINGS*sizeof *p));
            chord(&u,MENU,LEFT);
            assert(!memcmp(&before,u.song.source+t,sizeof before));
            play_blocks(&u,&e,1);
            press(&u,HELP);
            snprintf(path,sizeof path,"../%s%s-help.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].help)!=NULL;
            assert(found);
            press(&u,CLEAR);
            u.screen=HOME;
            press(&u,AUDITION);
            assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==LIGHTNING+i);
            play_blocks(&u,&e,20);
            if (!i) {
                freeze_ticks=true;
                snprintf(path,sizeof path,"../%snature-picker.bmp",size);
                capture(&u,s,r,path);
                freeze_ticks=false;
            }
            press(&u,CLEAR);
            play_blocks(&u,&e,1);
        }
        u.screen=HOME;
        press(&u,START); play_blocks(&u,&e,1);
    }
    // Fifty rolls of the whole song stay in range and never touch a clock.
    static const int rate[]={BOLT_BUILD,TIDE_MOON1,SLIME_RATE};
    for (int j=0; j<50; j++) {
        simple_randomise(&u);
        for (int i=0; i<3; i++) {
            const int *p=u.song.source[tool[i].track].param, *q=song.source[tool[i].track].param;
            for (int f=BOLT_SKY; f<TUBE_COUNT; f++) assert(p[f]>=source_min[f] && p[f]<=source_max[f]);
            assert(p[rate[i]]==q[rate[i]] && p[SOURCE_TYPE]==LIGHTNING+i);
        }
        play_blocks(&u,&e,1);
    }
    ui_layout(&u,normal);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Nature song, both layouts, every setting, X, undo and Randomise passed");
}

// A flash, while the tubes and the sea go on.
static bool weather_lit(const Scene *live) {
    return live[2].storm.flash>.5f && live[0].sea.height>0 && live[1].tube.water[0]>0;
}

static void dna_test(SDL_Surface *surface, SDL_Renderer *normal) {
    static Song song;
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=file_index(DNA_FILE_ID); i<NEW_FILE; i++) press(&u,LEFT);
    assert(u.choice==DNA_FILE_ID);
    capture(&u,surface,normal,"../dna-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==DNA_FILE_ID && song_bars(&u.song)==20);
    play_blocks(&u,&e,1);
    int *p=u.song.source->param;
    assert(p[SOURCE_TYPE]==DNA && p[DNA_SECOND]);
    press(&u,START);
    assert(play_blocks(&u,&e,2800)>.01f);
    press(&u,AUDITION);
    assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==DNA);
    freeze_ticks=true;
    capture(&u,surface,normal,"../dna-picker.bmp");
    freeze_ticks=false;
    press(&u,CLEAR);
    play_blocks(&u,&e,2);
    choose(&u,SOUND);
    u.sound_row=SAVE_SOUND_ROW;
    assert(engine_row(&u)==ENGINE_ROW+3);
    capture(&u,surface,normal,"../dna-sound.bmp");
    for (int i=0; i<3; i++) {
        int field=dna_sound_field(u.sound_row), old=p[field];
        press(&u,RIGHT); assert(p[field]!=old);
        chord(&u,MENU,LEFT); assert(p[field]==old);
        play_blocks(&u,&e,2);
        press(&u,DOWN);
    }
    choose(&u,SOURCE);
    const char *name[]={"phix-d","phix-g","phix-j","silk","collagen","glow","hbb","insulin","end"};
    char path[80];
    for (int i=0; i<DNA_FILE; i++) {
        tool_field(&u,DNA_GENE);
        if (i) chord(&u,EDIT,RIGHT);
        assert(p[DNA_GENE]==i);
        play_blocks(&u,&e,i==PHIX_D ? 2836 : i==HBB ? 285 : 250);
        if (i==HBB) {
            for (int k=0; k<60 && u.live.scene->dna.at!=6; k++) play_blocks(&u,&e,1);
            assert(u.live.scene->dna.at==6 && u.live.scene->dna.amino[0]=='E');
        }
        if (i==PHIX_D) assert(u.live.scene->dna.offset && u.live.scene->dna.note[1]);
        assert(u.live.scene[0].dna.gene==i);
        u.message_until=0;
        snprintf(path,sizeof path,"../dna-%s.bmp",name[i]);
        capture(&u,surface,normal,path);
        u.screen=HOME;
        snprintf(path,sizeof path,"../dna-%s-play.bmp",name[i]);
        capture(&u,surface,normal,path);
        u.screen=SOURCE;
        if (i==HBB) {
            for (int f=DNA_START; f<=DNA_HBB; f++) {
                tool_field(&u,f);
                int old=p[f];
                chord(&u,EDIT,RIGHT); assert(p[f]!=old); play_blocks(&u,&e,1);
                if (f==DNA_HBB) {
                    for (int k=0; k<360 && u.live.scene->dna.at!=6; k++) play_blocks(&u,&e,1);
                    assert(u.live.scene->dna.at==6 && u.live.scene->dna.amino[0]=='V');
                    u.message_until=0;
                    capture(&u,surface,normal,"../dna-hbb-gtg.bmp");
                }
                chord(&u,MENU,LEFT); assert(p[f]==old); play_blocks(&u,&e,1);
            }
        }
    }
    int cursor=u.history.cursor, pitch=u.live.scene->dna.note[0];
    for (int i=0; i<30; i++) {
        press(&u,AUDITION); play_blocks(&u,&e,1);
        if (u.live.scene->dna.mark[12]==2 || u.live.scene->dna.mark[13]==2 || u.live.scene->dna.mark[14]==2) break;
        if (i==29) assert(0);
    }
    // Let any previously queued attack clear the per-voice rate limit.
    play_blocks(&u,&e,8);
    assert(pitch==u.live.scene->dna.note[0]);
    u.message_until=0;
    capture(&u,surface,normal,"../dna-silent.bmp");
    chord(&u,NAV,AUDITION); play_blocks(&u,&e,1);
    assert(u.history.cursor==cursor);
    for (int i=0; i<DNA_WINDOW; i++) assert(!u.live.scene->dna.mark[i]);
    mkdir("dna",0700);
    FILE *f=fopen("dna/a.txt","w");
    assert(f); fputs("broken",f); fclose(f);
    f=fopen("dna/b.fna","w");
    assert(f); fputs(">ignored\rATGnnGGGuaa",f); fclose(f);
    chord(&u,EDIT,RIGHT); assert(p[DNA_GENE]==TELOMERE && u.dna[0].skipped);
    chord(&u,EDIT,RIGHT); play_blocks(&u,&e,100);
    assert(p[DNA_GENE]==DNA_FILE && u.live.scene->dna.count==3);
    u.message_until=0;
    capture(&u,surface,normal,"../dna-file.bmp");
    remove("dna/a.txt"); remove("dna/b.fna");
    chord(&u,MENU,LEFT); assert(p[DNA_GENE]==TELOMERE);
    chord(&u,MENU,RIGHT); assert(p[DNA_GENE]==DNA_FILE);
    simple_randomise(&u);
    assert(p[DNA_GENE]==DNA_FILE && p[DNA_RANGE]>=3 && p[DNA_RANGE]<=6);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
}

static void weather_test(SDL_Surface *surface, SDL_Renderer *normal) {
    static Song song;
    static UI u;
    static Engine e;
    memset(&q,0,sizeof q);
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(WEATHER_FILE); i++) press(&u,LEFT);
    assert(u.choice==WEATHER_FILE);
    ui_draw(&u,normal,0);
    assert(shown("WEATHER"));
    capture(&u,surface,normal,"../weather-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==WEATHER_FILE && u.song.arrangement.length==5);
    play_blocks(&u,&e,1);
    song=u.song;
    const struct { int track, first, end; const char *name, *shown, *help; } tool[]={
        {1,TUBE_COUNT,SEA_WEATHER,"bamboo","FULL","POUR IN EXTRA WATER"},
        {0,SEA_WEATHER,STORM_SKY,"seashore","IN A SET","PUSH UP A BIG WAVE"},
        {2,STORM_SKY,WEATHER_CALL,"thunder","CHARGE ","CALL A STRIKE"}
    };
    for (int small=0; small<2; small++) {
        SDL_Surface *s=small ? small_surface : surface;
        SDL_Renderer *r=small ? small_renderer : normal;
        const char *size=small ? "small-" : "";
        char path[64];
        u.prefs.ui_scale=small ? UI_SMALL : UI_NORMAL;
        ui_layout(&u,r);
        press(&u,START);
        // Into the scene where all of them play, in the third one.
        assert(play_blocks(&u,&e,10000)>.01f);
        const Scene *live=u.live.scene;
        u.track=0;
        // Wait for a note of every tool, so the picture shows lit parts.
        for (int i=0; i<5000 && !weather_lit(live); i++) play_blocks(&u,&e,1);
        assert(weather_lit(live));
        u.message_until=0;
        snprintf(path,sizeof path,"../%sweather-play.bmp",size);
        capture(&u,s,r,path);
        for (int i=0; i<3; i++) {
            u.screen=HOME;
            u.track=tool[i].track;
            choose(&u,SOURCE);
            assert(u.screen==SOURCE);
            tool_field(&u,tool[i].first);
            const Scene *a=live+tool[i].track;
            for (int j=0; j<3000; j++) {
                float lit=i==1 ? a->sea.foam : i==2 ? a->storm.flash : 0;
                if (!i) for (int k=0; k<TUBES_MAX; k++) lit=fmaxf(lit,a->glow[k]);
                if (lit>.4f) break;
                assert(j<2999);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            bool found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].shown)!=NULL;
            assert(found);
            for (int j=0; j<label_count; j++) assert(!strstr(labels[j].label,"..."));
            int t=tool[i].track, *p=u.song.source[t].param;
            for (int f=tool[i].first; f<tool[i].end; f++) {
                tool_field(&u,f);
                int old=p[f];
                chord(&u,EDIT,old==source_max[f] ? LEFT : RIGHT);
                assert(p[f]!=old);
                play_blocks(&u,&e,1);
                assert(e.song.source[t].param[f]==p[f]);
                chord(&u,MENU,LEFT);
                assert(p[f]==old);
                play_blocks(&u,&e,1);
            }
            u.message_until=0;
            snprintf(path,sizeof path,"../%s%s-source-low.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            // X between undo and redo must leave the scene and the redo branch alone.
            static Song saved;
            saved_mix(&saved,&u);
            int cursor=u.history.cursor, field=tool[i].end-1, old=p[field];
            press(&u,AUDITION);
            assert(u.history.cursor==cursor);
            same_edit(&u,&saved);
            process_commands(&q,&e);
            Generator *g=e.generator+t;
            assert(!i ? g->scene.tube.extra==1 : i==1 ? g->sea.called : g->storm.calls);
            play_blocks(&u,&e,1);
            Generator before=*g;
            chord(&u,MENU,RIGHT);
            assert(p[field]!=old);
            process_commands(&q,&e);
            assert(!memcmp(&before,g,sizeof before));
            chord(&u,MENU,LEFT);
            assert(p[field]==old);
            process_commands(&q,&e);
            assert(!memcmp(&before,g,sizeof before));
            play_blocks(&u,&e,1);
            press(&u,HELP);
            snprintf(path,sizeof path,"../%s%s-help.bmp",size,tool[i].name);
            capture(&u,s,r,path);
            found=false;
            for (int j=0; j<label_count; j++) found|=strstr(labels[j].label,tool[i].help)!=NULL;
            assert(found);
            press(&u,CLEAR);
            u.screen=HOME;
            press(&u,AUDITION);
            assert(u.picker==SOURCE_PICKER && pick_order[u.pick]==BAMBOO+i);
            play_blocks(&u,&e,20);
            if (!i) {
                freeze_ticks=true;
                snprintf(path,sizeof path,"../%sweather-picker.bmp",size);
                capture(&u,s,r,path);
                freeze_ticks=false;
            }
            press(&u,CLEAR);
            play_blocks(&u,&e,1);
        }
        u.screen=HOME;
        press(&u,START); play_blocks(&u,&e,1);
    }
    // Fifty rolls of the whole song stay in range and never touch a clock.
    static const int rate[]={TUBE_FILL,SEA_EVERY,STORM_BUILD};
    for (int j=0; j<50; j++) {
        simple_randomise(&u);
        for (int i=0; i<3; i++) {
            const int *p=u.song.source[tool[i].track].param, *q=song.source[tool[i].track].param;
            for (int f=TUBE_COUNT; f<SETTINGS; f++) assert(p[f]>=source_min[f] && p[f]<=source_max[f]);
            assert(p[rate[i]]==q[rate[i]] && p[SOURCE_TYPE]==BAMBOO+i);
        }
        play_blocks(&u,&e,1);
    }
    ui_layout(&u,normal);
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
    puts("Weather song, both layouts, every setting, X, undo and Randomise passed");
}

static void metal_test(SDL_Surface *surface, SDL_Renderer *r) {
    static Song song;
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    Bank bank={0};
    song_init(&song);
    assert(!chdir("build/ui-fixture"));
    remove("settings.cfg");
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&q.bank);
    choose(&u,LOAD_SONG);
    for (int i=0; i<NEW_FILE-file_index(KIT_FILE); i++) press(&u,LEFT);
    assert(u.choice==KIT_FILE);
    capture(&u,surface,r,"../metal-load.bmp");
    press(&u,EDIT); press(&u,EDIT);
    assert(u.file==KIT_FILE && u.song.arrangement.length==14);
    play_blocks(&u,&e,1);
    press(&u,START); play_blocks(&u,&e,20);
    u.message_until=0;
    capture(&u,surface,r,"../metal-play.bmp");
    press(&u,START); play_blocks(&u,&e,1);
    choose(&u,BUS);
    u.cursor[BUS]=0;
    chord(&u,NAV,LEFT);
    assert(u.cursor[BUS]==AMP_ROW);
    u.track=4;
    chord(&u,EDIT,RIGHT);
    assert(amp_choice(u.song.amp+4)==2);
    play_blocks(&u,&e,1);
    assert(amp_choice(e.song.amp+4)==2);
    capture(&u,surface,r,"../metal-amp.bmp");
    press(&u,HELP);
    capture(&u,surface,r,"../metal-amp-help.bmp");
    press(&u,CLEAR);
    static Song original;
    original=u.song;
    u.song.enabled=TRACK_MASK;
    memset(u.song.amp,0,sizeof u.song.amp);
    for (int t=0; t<AMP_BUDGET; t++) u.song.amp[t]=amp_preset[t];
    ui_update(&u);
    assert(!u.amp_warned);
    u.song.amp[AMP_BUDGET]=amp_preset[AMP_BUDGET];
    uint32_t hash=song_hash(&u.song);
    ui_update(&u);
    assert(u.amp_warned && strstr(u.message,"Many amps") && u.message_until && hash==song_hash(&u.song));
    capture(&u,surface,r,"../metal-amp-warning.bmp");
    u.message_until=0;
    ui_update(&u);
    assert(!u.message_until);
    press(&u,HELP);
    capture(&u,surface,r,"../metal-amp-warning-help.bmp");
    press(&u,CLEAR);
    u.song.enabled&=~1;
    ui_update(&u);
    assert(!u.amp_warned);
    u.song.enabled|=1;
    ui_update(&u);
    assert(u.message_until);
    u.song=original;
    ui_update(&u);
    assert(!u.amp_warned && !u.message_until);
    for (int i=0; i<AMP_FIELDS; i++) {
        press(&u,DOWN);
        int old=u.song.amp[4].value[i];
        chord(&u,EDIT,RIGHT);
        assert(u.song.amp[4].value[i]!=old);
        play_blocks(&u,&e,1);
    }
    u.cursor[BUS]=AMP_ROW+1;
    chord(&u,NAV,CLEAR);
    assert(!amp_choice(u.song.amp+4));
    choose(&u,SOUND);
    u.track=4;
    u.sound_row=sound_rows(&u)-3;
    press(&u,RIGHT);
    assert(u.song.instrument[selected_instrument(&u)].piece.amount==6);
    capture(&u,surface,r,"../metal-palm.bmp");
    u.track=1;
    u.sound_row=sound_rows(&u)-1;
    capture(&u,surface,r,"../metal-snare.bmp");
    press(&u,HELP);
    capture(&u,surface,r,"../metal-help.bmp");
    press(&u,CLEAR);
    while (piece_field(&u.song.instrument[selected_instrument(&u)],u.sound_row-ENGINE_ROW)!=DRUM_MODEL)
        press(&u,UP);
    press(&u,EDIT);
    assert(u.picker==MODEL_PICKER);
    for (int i=0; i<8; i++) press(&u,RIGHT);
    capture(&u,surface,r,"../metal-model.bmp");
    press(&u,EDIT);
    Instrument *a=u.song.instrument+selected_instrument(&u);
    assert(a->piece.variant==RIDE_BOW);
    u.sound_row=sound_rows(&u)-3;
    press(&u,RIGHT);
    assert(a->piece.choke==1);
    capture(&u,surface,r,"../metal-plate.bmp");
    u.sound_row=ENGINE_ROW;
    press(&u,RIGHT);
    assert(!a->piece.choke && !a->piece.variant);
    choose(&u,BUS);
    u.track=4;
    u.cursor[BUS]=AMP_ROW;
    press(&u,EDIT);
    assert(u.picker==FX_PICKER && !u.pick);
    press(&u,UP);
    assert(u.pick==AMP_PRESETS);
    u.message_until=u.saved_until=0;
    capture(&u,surface,r,"../rock-amps.bmp");
    press(&u,CLEAR);
    assert(!amp_choice(u.song.amp+4));
    for (int k=0; k<AMP_PRESETS; k++) {
        press(&u,EDIT); press(&u,DOWN); press(&u,EDIT);
        play_blocks(&u,&e,1);
        assert(!u.picker && amp_choice(e.song.amp+4)==k+1);
    }
    chord(&u,EDIT,RIGHT);
    assert(!amp_choice(u.song.amp+4));
    u.cursor[BUS]=AMP_ROW+1;
    for (int id=CRUNCH; id<=BASS_GRIT; id++) {
        u.song.instrument[simple_patch(&u.song,u.track)]=preset_sound(id);
        chord(&u,EDIT,RIGHT);
        assert(amp_choice(u.song.amp+4)==matching_amp(id)+1);
        chord(&u,EDIT,RIGHT);
        assert(amp_choice(u.song.amp+4)==AMP_PRESETS+1);
        chord(&u,NAV,CLEAR);
        play_blocks(&u,&e,1);
    }
    ui_finish(&u);
    remove("settings.cfg");
    assert(!chdir("../.."));
}

int main(void) {
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);
    assert(r);
    static Song song;
    Bank bank={0};
    char error[80];
    assert(song_load(&song,"tests/fixtures/prism-drift.tfly",error,sizeof error));
    ui_prepare_picker(r);
    small_surface=SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_ARGB8888);
    assert(small_surface);
    small_renderer=SDL_CreateSoftwareRenderer(small_surface);
    assert(small_renderer);
    square=SDL_CreateRGBSurfaceWithFormat(0,720,720,32,SDL_PIXELFORMAT_ARGB8888);
    assert(square);
    square_renderer=SDL_CreateSoftwareRenderer(square);
    assert(square_renderer);
    layout_test();
    shared_test();
    setup_test(s,r);
    controller_test();
    stick_test(s,r,&song);
    simple_test(s,r,&song);
    vary_test(s,r);
    scope_test(s,r);
    bach_test(s,r);
    metal_test(s,r);
    tutorial4_test(s,r);
    battle_test(s,r);
    machines_test(s,r);
    games_test(s,r);
    nature_test(s,r);
    dna_test(s,r);
    weather_test(s,r);
    view_test(s,r);
    tabs_test(s,r);
    transfer_test(s,r,&song);
    history_test(s,r);
    track_test(s,r);
    picker_test(s,r);
    loop_test(s,r);
    scale_picker_test(s,r);
    tuning_test(s,r);
    capacity_test(s,r);
    step_test(s,r);
    arpeg_test(s,r);
    chords_test(s,r);
    rhythm_test(s,r);
    metronome_test(s,r);
    master_test(s,r);
    midi_ui_test(s,r);
    arrangement_test(s,r);
    scene_edit_test(s,r);
    scene_cursor_test(s,r);
    recording_test(s,r);
    mic_test(s,r);
    live_loop_test(s,r);
    sample_section(s,r);
    simple_audit(s,r);
    auto_sampler(s,r);
    my_sounds(s,r);
    sound_pack(s,r);
    cc0_pack(s,r);
    tools_song(s,r);
    motion_song(s,r);
    models_song(s,r,false);
    models_song(s,r,true);
    dialogue_song(s,r);
    tutorial_song(s,r);
    lesson(s,r,false);
    lesson(s,r,true);
    Binding map[ACTIONS];
    assert(input_load(map,"app/buttons.cfg"));
    static UI u;
    memset(&q,0,sizeof q);
    static Engine e;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    u.screen=SEQUENCE;
    SDL_Event ev={.jbutton={.type=SDL_JOYBUTTONDOWN,.button=255}};
    input_event(&u,map,&ev);
    assert(u.unmapped && u.button==255);
    ev=(SDL_Event){.key={.type=SDL_KEYDOWN,.keysym.sym=SDLK_h}};
    input_event(&u,map,&ev);
    assert(u.help);
    ev.type=SDL_KEYUP;
    input_event(&u,map,&ev);
    tap(&u,HELP);
    ev=(SDL_Event){.jhat={.type=SDL_JOYHATMOTION,.value=SDL_HAT_DOWN}};
    input_event(&u,map,&ev);
    assert(u.cursor[SEQUENCE]==4);
    ev.jhat.value=SDL_HAT_CENTERED;
    input_event(&u,map,&ev);
    tap(&u,UP);
    capture(&u,s,r,"build/song.bmp");
    choose(&u,SOURCE);
    assert(u.screen==SOURCE);
    tap(&u,START);
    process_commands(&q,&e);
    float audio[1024];
    for (int i=0; i<1750; i++) {
        engine_render(&e,audio,512);
        publish(&q,&e);
        ui_receive(&u);
    }
    assert(u.count[0]==TRAIL && u.live.scene[0].twin && u.live.scene[1].count==4);
    capture(&u,s,r,"build/butterfly.bmp");
    tap(&u,RIGHT);
    capture(&u,s,r,"build/tumbler.bmp");
    for (int i=0; i<HARMONY_ROWS+4; i++) tap(&u,UP);
    chord(&u,EDIT,LEFT);
    assert(u.song.source[1].param[TIMING]==SIXTEENTH);
    choose(&u,MATRIX);
    assert(u.screen==MATRIX);
    capture(&u,s,r,"build/mods.bmp");
    tap(&u,RIGHT);
    chord(&u,EDIT,LEFT);
    assert(u.song.mod[0][TARGET]==2);
    tap(&u,UP);
    chord(&u,EDIT,RIGHT);
    assert(u.song.lfo[1][HZ100]==14);
    choose(&u,SOURCE);
    tap(&u,LEFT);
    chord(&u,NAV,DOWN);
    assert(u.recording);
    process_commands(&q,&e);
    for (int i=0; i<210; i++) {
        engine_render(&e,audio,512);
        publish(&q,&e);
        ui_receive(&u);
    }
    assert(!u.recording && selected_phrase(&u)!=EMPTY);
    tap(&u,START);
    process_commands(&q,&e);
    assert(!e.playing && e.song.order[0][0]==selected_chain(&u));
    choose(&u,SEQUENCE);
    tap(&u,RIGHT);
    tap(&u,RIGHT);
    tap(&u,RIGHT);
    u.message_until=0;
    for (int i=CHAIN; i<=PHRASE; i++) {
        chord(&u,NAV,RIGHT);
        assert(u.screen==i);
        if (i==PHRASE) {
            chord(&u,NAV,UP);
            assert(u.lane==1 && selected_step(&u)->note==53);
        }
        capture(&u,s,r,i==CHAIN ? "build/chain.bmp" : "build/phrase.bmp");

    }
    choose(&u,SOUND); u.sound_row=ENGINE_ROW; capture(&u,s,r,"build/patch.bmp");
    tap(&u,HELP);
    capture(&u,s,r,"build/help.bmp");
    tap(&u,HELP);
    chord(&u,EDIT,RIGHT);
    assert(u.song.instrument[selected_instrument(&u)].param[TYPE]==SAW);
    tap(&u,AUDITION);
    choose(&u,PHRASE); chord(&u,EDIT,START);
    assert(u.looping);
    tap(&u,START);
    assert(!u.playing);
    process_commands(&q,&e);
    song_init(&song);
    history_free(&u.history);
    ui_init(&u,&q,&bank,&song);
    u.screen=SEQUENCE;
    for (int i=0; i<4; i++) tap(&u,UP);
    assert(u.cursor[SEQUENCE]==ROWS+2);
    for (int i=0; i<4; i++) tap(&u,DOWN);
    map[DOWN].button=-1;
    map[DOWN].axis=5;
    map[DOWN].dir=1;
    assert(input_save(map,"build/axis.cfg") && input_load(map,"build/axis.cfg"));
    assert(!input_provisional("build/axis.cfg") && input_provisional("app/buttons.cfg"));
    ev=(SDL_Event){.jaxis={.type=SDL_JOYAXISMOTION,.axis=5,.value=21000}};
    input_event(&u,map,&ev);
    assert(u.cursor[SEQUENCE]==4 && u.held[DOWN]);
    ev.jaxis.value=0;
    input_event(&u,map,&ev);
    assert(!u.held[DOWN]);
    tap(&u,UP);
    u.screen=HOME;
    assert(!chdir("build/ui-fixture"));
    for (int i=0; i<TABS; i++) {
        if (u.screen==ARRANGE) chord(&u,NAV,RIGHT); else tap(&u,R);
        assert(u.screen==(i+1)%TABS);
        if (u.screen==CHAIN || u.screen==PHRASE) {
            ui_draw(&u,r,0);
            chord(&u,EDIT,CLEAR);
            chord(&u,EDIT,RIGHT);
            assert(!memcmp(&u.song,&song,sizeof song));
        }
    }
    choose(&u,SEQUENCE);
    assert(u.screen==SEQUENCE);
    for (int i=SEQUENCE; i<=PHRASE; i++) {
        assert(u.screen==i);
        chord(&u,EDIT,RIGHT);
        chord(&u,NAV,RIGHT);
    }
    assert(selected_step(&u)->note==60);
    chord(&u,NAV,LEFT);
    chord(&u,EDIT,CLEAR);
    assert(selected_step(&u)->note==EMPTY);
    chord(&u,EDIT,CLEAR);
    assert(selected_step(&u)->note==OFF);
    choose(&u,SAVE_SONG); tap(&u,EDIT); tap(&u,EDIT);
    assert(song_load(&song,"songs/01.tfly",error,sizeof error));
    assert(song.phrase[0][0][0].note==OFF);
    chord(&u,EDIT,CLEAR);
    u.choice=1; choose(&u,LOAD_SONG); tap(&u,EDIT); tap(&u,EDIT);
    assert(u.screen==HOME && selected_step(&u)->note==OFF);
    sampler_disconnect(&u);
    remove("settings.cfg");
    process_commands(&q,&e);
    assert(chdir("../..")==0);
    assert(song_load(&song,"tests/fixtures/prism-drift.tfly",error,sizeof error));
    history_free(&u.history);
    ui_init(&u,&q,&bank,&song);
    u.screen=SEQUENCE;
    engine_init(&e,&song,&q.bank);
    chord(&u,NAV,DOWN);
    assert(u.screen==BUS);
    tap(&u,DOWN);
    chord(&u,EDIT,UP);
    assert(u.song.bus[FEEDBACK]==50);
    chord(&u,NAV,DOWN);
    assert(u.writing);
    ui_action(&u,AUDITION,true);
    ui_action(&u,RIGHT,true);
    ui_action(&u,HELP,true);
    tap(&u,START);
    tap(&u,NAV);
    ev=(SDL_Event){.jaxis={.type=SDL_JOYAXISMOTION,.axis=0,.value=-27000}};
    input_event(&u,map,&ev);
    process_commands(&q,&e);
    engine_render(&e,audio,512);
    publish(&q,&e);
    ui_receive(&u);
    assert(u.live.fx.mute==1 && u.live.fx.solo==1 && u.live.fx.flags==THROW);
    assert(u.live.fx.repeat==3 && u.live.fx.sweep<0 && !u.help);
    tap(&u,NAV);
    tap(&u,START);
    ui_action(&u,HELP,false);
    ui_action(&u,RIGHT,false);
    ui_action(&u,AUDITION,false);
    process_commands(&q,&e);
    for (int i=0; i<13; i++) engine_render(&e,audio,512);
    assert(!e.bus.active.flags && !e.bus.active.repeat && !e.bus.active.sweep);
    tap(&u,START);
    process_commands(&q,&e);
    publish(&q,&e);
    ui_receive(&u);
    assert(!u.writing && u.song.automation.count==2);
    tap(&u,HELP);
    tap(&u,RIGHT);
    capture(&u,s,r,"build/help-more.bmp");
    assert(shown("MORE CONTROLS"));
    tap(&u,HELP);
    assert(chdir("build/ui-fixture")==0);
    remove("samples/02.wav");
    tap(&u,START);
    chord(&u,NAV,UP);
    process_commands(&q,&e);
    for (int i=0; i<205; i++) engine_render(&e,audio,512);
    publish(&q,&e);
    ui_receive(&u);
    settle(&u);
    assert(!u.capture && u.last_patch>=0 && u.last_slot==2);
    assert(bank.slot[2].frames==(RATE*240+111)/112);
    chord(&u,NAV,AUDITION);
    process_commands(&q,&e);
    assert(e.bank->slot[2].pcm==bank.slot[2].pcm && e.song.instrument[u.last_patch].param[TYPE]==SAMPLE);
    assert(chdir("../..")==0);
    ui_action(&u,AUDITION,true);
    ui_action(&u,DOWN,true);
    ui_action(&u,HELP,true);
    process_commands(&q,&e);
    for (int i=0; i<14; i++) engine_render(&e,audio,512);
    publish(&q,&e);
    ui_receive(&u);
    u.message_until=0;
    capture(&u,s,r,"build/fx.bmp");
    ui_action(&u,AUDITION,false);
    ui_action(&u,DOWN,false);
    ui_action(&u,HELP,false);
    choose(&u,EXPORT_WAV);
    assert(u.screen==EXPORT);
    chord(&u,EDIT,UP);
    assert(u.song.output[LENGTH_MODE]==SCORE);
    tap(&u,DOWN);
    tap(&u,DOWN);
    capture(&u,s,r,"build/export.bmp");
    assert(chdir("build/ui-fixture")==0);
    u.song.output[CENTISECONDS]=600;
    tap(&u,START);
    assert(u.job.pending && !u.playing);
    process_commands(&q,&e);
    assert(!e.playing);
    ui_receive(&u);
    assert(u.job.thread);
    Uint32 until=SDL_GetTicks()+10000;
    while (atomic_load(&u.job.progress)<20 && !SDL_TICKS_PASSED(SDL_GetTicks(),until)) SDL_Delay(1);
    capture(&u,s,r,"../progress.bmp");
    while (u.job.pending && !SDL_TICKS_PASSED(SDL_GetTicks(),until)) { ui_receive(&u); SDL_Delay(1); }
    assert(!u.job.pending && atomic_load(&u.job.progress)==100);
    assert(sample_load(&bank.slot[1],u.job.path) && bank.slot[1].frames==6*RATE);
    remove(u.job.path);
    ui_finish(&u);
    bank_free(&bank);
    puts("FX layer, move pass, tape installation, export thread and progress passed");
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
    SDL_DestroyRenderer(small_renderer);
    SDL_FreeSurface(small_surface);
    SDL_DestroyRenderer(square_renderer);
    SDL_FreeSurface(square);
    printf("Checked %d label layers, %d collisions or overflows\n",frames,collisions);
    assert(!collisions);
    SDL_Quit();
    puts("UI smoke passed");
}
