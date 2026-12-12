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
    ui_draw(u,r,120<<12);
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
    Queue q={0};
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
    for (int i=CHAIN; i<=PATCH; i++) {
        chord(&u,NAV,RIGHT);
        assert(u.screen==i);
        const char *files[]={NULL,"build/chain.bmp","build/phrase.bmp","build/patch.bmp"};
        capture(&u,s,r,files[i]);
    }
    tap(&u,HELP);
    capture(&u,s,r,"build/help.bmp");
    tap(&u,HELP);
    chord(&u,EDIT,RIGHT);
    assert(u.song.instrument[0].param[TYPE]==NOISE);
    tap(&u,AUDITION);
    chord(&u,EDIT,START);
    assert(u.looping);
    tap(&u,START);
    assert(!u.playing);
    song_init(&song);
    ui_init(&u,&q,&bank,&song);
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
    assert(song.phrase[0][0].field[NOTE]==OFF);
    tap(&u,CLEAR);
    chord(&u,NAV,CLEAR);
    assert(u.screen==SONG && selected_step(&u)->field[NOTE]==OFF);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
    SDL_Quit();
    puts("UI smoke passed");
}
