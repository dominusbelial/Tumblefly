// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/input.h"
#include <assert.h>
#include <stdio.h>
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
    Binding map[ACTIONS];
    assert(input_load(map,"app/buttons.cfg"));
    UI u;
    static Queue q;
    static Engine e;
    engine_init(&e,&song,&bank);
    ui_init(&u,&q,&bank,&song);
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
