// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/setup.h"
#include <assert.h>
#include <stdio.h>
#include <math.h>
#include <string.h>
#include <unistd.h>

static void tap(UI *u, int action) {
    ui_action(u,action,true);
    ui_action(u,action,false);
}
static void chord(UI *u, int mod, int action) {
    ui_action(u,mod,true);
    tap(u,action);
    ui_action(u,mod,false);
}
static void capture(UI *u, SDL_Surface *s, SDL_Renderer *r, const char *file) {
    ui_draw(u,r,u->live.position);
    assert(SDL_SaveBMP(s,file)==0);
}
// Drive the same blocking wizard as startup and the page menu. Inject
// independent button edges while the virtual pad rests between prompts.
static Uint32 setup_button(Uint32 interval, void *data) {
    (void)interval;
    int *next=data;
    SDL_Event ev={.jbutton={.type=SDL_JOYBUTTONDOWN,.button=*next}};
    if (*next==ACTIONS) ev.type=SDL_QUIT; // Fail a stalled test instead of hanging.
    SDL_PushEvent(&ev);
    return ++*next>ACTIONS ? 0 : *next==ACTIONS ? 4000 : 110;
}

static void setup_test(SDL_Renderer *r) {
    assert(!SDL_InitSubSystem(SDL_INIT_JOYSTICK|SDL_INIT_TIMER));
    int id=SDL_JoystickAttachVirtual(SDL_JOYSTICK_TYPE_GAMECONTROLLER,0,ACTIONS,0);
    assert(id>=0);
    SDL_Joystick *joy=SDL_JoystickOpen(id);
    assert(joy);
    Binding map[ACTIONS];
    assert(input_load(map,"app/buttons.cfg"));
    int next=0;
    SDL_TimerID timer=SDL_AddTimer(450,setup_button,&next);
    assert(timer);
    assert(run_setup(r,joy,map,"build/guided.cfg"));
    SDL_RemoveTimer(timer);
    assert(input_load(map,"build/guided.cfg"));
    assert(map[L].button==10 && map[R].button==11 && map[MENU].button==12);
    assert(map[EDIT].key==SDLK_z && !input_provisional("build/guided.cfg"));
    SDL_JoystickClose(joy);
    assert(!SDL_JoystickDetachVirtual(id));
    puts("Guided setup, virtual pad and map reload passed");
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
    for (int i=0; i<16 && u->item!=item; i++) press(u,DOWN);
    assert(u->item==item);
    press(u,EDIT);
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

static void shared_test(void) {
    static UI u;
    static Song before;
    u.simple=true;
    u.page=SOUND;
    Song *s=&u.song;
    song_init(s);
    s->order[0][0]=s->order[1][0]=s->order[0][1]=0;
    s->chain[0][0]=s->chain[0][1]=0;
    s->phrase[0][0][0]=(Step){{60,0,80,NONE,0}};
    s->instrument[1].param[GAIN]=42; // Unlinked custom sound
    before=*s;
    assert(simple_change(&u,1));
    int c=s->order[0][0], p=s->chain[c][0];
    assert(c!=0 && s->order[1][0]==c && p!=0 && s->chain[c][1]==p);
    assert(simple_patch(s,0)==2 && s->phrase[p][0][0].field[INSTRUMENT]==2);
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

static void simple_test(SDL_Surface *surface, SDL_Renderer *renderer, const Song *demo) {
    static UI u;
    static Engine e;
    static Queue q;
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
    assert(u.simple && u.page==HOME && !u.menu);
    press(&u,MENU);
    assert(u.menu==PAGES && !u.quit);
    press(&u,DOWN);
    assert(u.item==SOUND);
    capture(&u,surface,renderer,"../menu.bmp");
    press(&u,CLEAR);
    assert(!u.menu && u.page==HOME && !u.quit);
    press(&u,R); assert(u.page==SOUND);
    press(&u,L); assert(u.page==HOME);
    press(&u,L); assert(u.page==SIMPLE_SONG);
    press(&u,R); assert(u.page==HOME);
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
    assert(!e.bus.active.repeat && !e.bus.mix[0] && u.page==HOME);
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
    assert(!e.bus.active.sweep && u.page==HOME);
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
    play_blocks(&u,&e,28);
    assert(!e.bus.active.mute && u.song.source[1].param[SOURCE_TYPE]==BUTTERFLY);
    press(&u,AUDITION); press(&u,AUDITION);
    press(&u,HELP);
    assert(u.page==SOUND);
    capture(&u,surface,renderer,"../sound.bmp");
    press(&u,RIGHT);
    assert(memcmp(&u.song.instrument[1],&demo->instrument[1],sizeof(Instrument)));
    for (int i=1; i<8; i++) { press(&u,DOWN); press(&u,RIGHT); }
    assert(u.song.volume[1]==63 && u.song.send[1][0]==41 && u.song.send[1][1]==47);
    assert(u.song.source[1].param[N_BALLS]==5 && u.song.source[1].param[GRAVITY]==1100);
    assert(u.song.instrument[1].param[CUTOFF]>8200);
    play_blocks(&u,&e,1);
    press(&u,R);
    assert(u.page==SIMPLE_SONG);
    press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT); press(&u,DOWN); press(&u,RIGHT);
    assert(u.song.bpm==113 && u.song.root==51 && u.song.scale==PHRYGIAN);
    choose(&u,menu_pages(&u)+NEW_SONG);
    assert(u.menu==CONFIRM_NEW);
    press(&u,EDIT);
    for (int i=0; i<16; i++) if (i/4!=2)
        for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
            int note=u.song.phrase[i][j][k].field[NOTE];
            if (note>=0) assert(snap_note(&u.song,note)==note);
        }
    assert(u.page==HOME && !u.playing && u.song.bpm==113 && u.song.root==51 && u.song.scale==PHRYGIAN);
    assert(u.song.source[0].param[SOURCE_TYPE]==BUTTERFLY && u.song.source[1].param[SOURCE_TYPE]==TUMBLER);
    press(&u,START);
    float peak=play_blocks(&u,&e,375);
    assert(e.playing && peak>0.05f);
    printf("Simple new song, first 2s peak %.4f\n",peak);
    press(&u,HELP);
    press(&u,UP);
    press(&u,RIGHT);
    assert(u.song.source[0].param[DENSITY]==57);
    press(&u,CLEAR);
    assert(u.page==HOME && !e.bus.active.flags);
    saved=u.song;
    choose(&u,SIMPLE_PAGES);
    assert(u.song.seed!=saved.seed && u.song.root==saved.root && u.song.scale==saved.scale);
    assert(memcmp(&saved.instrument[0],&u.song.instrument[0],sizeof(Instrument)));
    assert(memcmp(&saved.instrument[1],&u.song.instrument[1],sizeof(Instrument)));
    play_blocks(&u,&e,1);
    assert(e.song.seed==u.song.seed);
    saved=u.song;
    choose(&u,menu_pages(&u)+MODE);
    assert(!u.simple && u.playing && !memcmp(&saved,&u.song,sizeof saved));
    press(&u,MENU);
    capture(&u,surface,renderer,"../advanced-menu.bmp");
    press(&u,CLEAR);
    press(&u,R); assert(u.screen==CHAIN);
    press(&u,L); assert(u.screen==SONG);
    press(&u,START); play_blocks(&u,&e,1);
    ui_finish(&u);
    ui_init(&u,&q,&bank,&saved);
    assert(!u.simple && !access("settings.cfg",F_OK) && access("settings.cfg.tmp",F_OK));
    choose(&u,menu_pages(&u)+MODE);
    assert(u.simple && !memcmp(&saved,&u.song,sizeof saved));
    ui_init(&u,&q,&bank,&saved);
    assert(u.simple);
    choose(&u,menu_pages(&u)+SAVE_SONG);
    press(&u,RIGHT); press(&u,EDIT); press(&u,EDIT);
    assert(!access("songs/02.bsong",F_OK));
    press(&u,AUDITION);
    choose(&u,menu_pages(&u)+LOAD_SONG);
    press(&u,RIGHT); press(&u,RIGHT); press(&u,EDIT); press(&u,EDIT);
    assert(!memcmp(&saved,&u.song,sizeof saved));
    choose(&u,menu_pages(&u)+EXPORT_WAV);
    assert(u.page==SIMPLE_SONG && u.song_row==TARGET_TIME);
    u.message_until=0;
    capture(&u,surface,renderer,"../simple-song.bmp");
    u.song.output[CENTISECONDS]=300;
    press(&u,EDIT); press(&u,RIGHT);
    assert(u.song.output[CENTISECONDS]==301);
    press(&u,START);
    assert(u.job.pending && u.job.plan.score && u.job.plan.frames==144480);
    play_blocks(&u,&e,1);
    Uint32 until=SDL_GetTicks()+10000;
    while (u.job.pending && !SDL_TICKS_PASSED(SDL_GetTicks(),until)) { ui_update(&u); SDL_Delay(1); }
    assert(!u.job.pending && atomic_load(&u.job.progress)==100);
    remove(u.job.path);
    choose(&u,menu_pages(&u)+SETUP);
    assert(u.setup);
    u.setup=false;
    button(&u,MENU,true);
    ui_update(&u);
    assert(!u.quit);
    SDL_Delay(1005);
    ui_update(&u);
    assert(u.quit && !u.menu);
    ui_finish(&u);
    remove("settings.cfg");
    remove("songs/02.bsong");
    assert(chdir("../..")==0);
    bank_free(&bank);
    puts("Simple pages, shoulders, live FX, menu, randomise, mode restart, save/load, score and quit passed");
}

int main(void) {
    assert(SDL_Init(SDL_INIT_VIDEO)==0);
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);
    assert(r);
    Song song;
    Bank bank={0};
    char error[80];
    assert(song_load(&song,"app/songs/demo.bsong",error,sizeof error));
    shared_test();
    setup_test(r);
    simple_test(s,r,&song);
    Binding map[ACTIONS];
    assert(input_load(map,"app/buttons.cfg"));
    UI u;
    static Queue q;
    static Engine e;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
    u.simple=false;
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
    assert(u.cursor[SONG]==4);
    ev.jhat.value=SDL_HAT_CENTERED;
    input_event(&u,map,&ev);
    tap(&u,UP);
    capture(&u,s,r,"build/song.bmp");
    chord(&u,NAV,LEFT);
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
    tap(&u,UP);
    chord(&u,EDIT,LEFT);
    assert(u.song.source[1].param[TIMING]==SIXTEENTH);
    chord(&u,NAV,LEFT);
    assert(u.screen==MATRIX);
    capture(&u,s,r,"build/mods.bmp");
    tap(&u,RIGHT);
    chord(&u,EDIT,LEFT);
    assert(u.song.mod[0][TARGET]==2);
    tap(&u,UP);
    chord(&u,EDIT,RIGHT);
    assert(u.song.lfo[1][HZ100]==14);
    chord(&u,NAV,RIGHT);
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
    chord(&u,NAV,RIGHT);
    tap(&u,RIGHT);
    tap(&u,RIGHT);
    tap(&u,RIGHT);
    u.message_until=0;
    for (int i=CHAIN; i<=PATCH; i++) {
        chord(&u,NAV,RIGHT);
        assert(u.screen==i);
        if (i==PHRASE) {
            chord(&u,NAV,UP);
            assert(u.lane==1 && selected_step(&u)->field[NOTE]==53);
        }
        const char *files[]={NULL,"build/chain.bmp","build/phrase.bmp","build/patch.bmp"};
        capture(&u,s,r,files[i]);
    }
    tap(&u,HELP);
    capture(&u,s,r,"build/help.bmp");
    tap(&u,HELP);
    chord(&u,EDIT,RIGHT);
    assert(u.song.instrument[5].param[TYPE]==SAW);
    tap(&u,AUDITION);
    chord(&u,EDIT,START);
    assert(u.looping);
    tap(&u,START);
    assert(!u.playing);
    process_commands(&q,&e);
    song_init(&song);
    ui_init(&u,&q,&bank,&song);
    u.simple=false;
    for (int i=0; i<4; i++) tap(&u,UP);
    assert(u.cursor[SONG]==ROWS+2);
    for (int i=0; i<4; i++) tap(&u,DOWN);
    map[DOWN].button=-1;
    map[DOWN].axis=5;
    map[DOWN].dir=1;
    assert(input_save(map,"build/axis.cfg") && input_load(map,"build/axis.cfg"));
    assert(!input_provisional("build/axis.cfg") && input_provisional("app/buttons.cfg"));
    ev=(SDL_Event){.jaxis={.type=SDL_JOYAXISMOTION,.axis=5,.value=21000}};
    input_event(&u,map,&ev);
    assert(u.cursor[SONG]==4 && u.held[DOWN]);
    ev.jaxis.value=0;
    input_event(&u,map,&ev);
    assert(!u.held[DOWN]);
    tap(&u,UP);
    for (int i=0; i<SCREENS; i++) {
        tap(&u,R);
        assert(u.screen==(i+1)%SCREENS);
        if (u.screen==CHAIN || u.screen==PHRASE) {
            ui_draw(&u,r,0);
            tap(&u,CLEAR);
            chord(&u,EDIT,RIGHT);
            assert(!memcmp(&u.song,&song,sizeof song));
        }
    }
    chord(&u,NAV,RIGHT);
    assert(u.screen==SONG);
    for (int i=SONG; i<=PHRASE; i++) {
        assert(u.screen==i);
        chord(&u,EDIT,RIGHT);
        chord(&u,NAV,RIGHT);
    }
    assert(selected_step(&u)->field[NOTE]==60);
    chord(&u,NAV,LEFT);
    tap(&u,CLEAR);
    assert(selected_step(&u)->field[NOTE]==EMPTY);
    tap(&u,CLEAR);
    assert(selected_step(&u)->field[NOTE]==OFF);
    assert(chdir("build/ui-fixture")==0);
    chord(&u,NAV,HELP);
    assert(song_load(&song,"songs/01.bsong",error,sizeof error));
    assert(song.phrase[0][0][0].field[NOTE]==OFF);
    tap(&u,CLEAR);
    chord(&u,NAV,CLEAR);
    assert(u.screen==SONG && selected_step(&u)->field[NOTE]==OFF);
    process_commands(&q,&e);
    assert(chdir("../..")==0);
    assert(song_load(&song,"app/songs/demo.bsong",error,sizeof error));
    ui_init(&u,&q,&bank,&song);
    u.simple=false;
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
    capture(&u,s,r,"build/help-fx.bmp");
    tap(&u,HELP);
    assert(chdir("build/ui-fixture")==0);
    remove("samples/02.wav");
    tap(&u,START);
    chord(&u,NAV,UP);
    process_commands(&q,&e);
    for (int i=0; i<205; i++) engine_render(&e,audio,512);
    publish(&q,&e);
    ui_receive(&u);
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
    chord(&u,NAV,RIGHT);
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
    SDL_Quit();
    puts("UI smoke passed");
}
