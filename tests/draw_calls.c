// SPDX-License-Identifier: GPL-3.0-or-later
// Count SDL drawing submissions, excluding state changes and presentation.
// Compile this translation unit in place of draw.c for both revisions.
#include "ui.h"
#include <assert.h>
#include <stdio.h>
#include <time.h>
static unsigned calls;
#define SDL_RenderClear(...) (calls++, SDL_RenderClear(__VA_ARGS__))
#define SDL_RenderCopy(...) (calls++, SDL_RenderCopy(__VA_ARGS__))
#define SDL_RenderDrawLine(...) (calls++, SDL_RenderDrawLine(__VA_ARGS__))
#define SDL_RenderDrawLines(...) (calls++, SDL_RenderDrawLines(__VA_ARGS__))
#define SDL_RenderFillRect(...) (calls++, SDL_RenderFillRect(__VA_ARGS__))
#define SDL_RenderFillRects(...) (calls++, SDL_RenderFillRects(__VA_ARGS__))
#include "draw.c"

static void tap(UI *u, int action) {
    ui_action(u,action,true);
    ui_action(u,action,false);
}

static void measure_picker(UI *u, Engine *e, SDL_Renderer *r) {
    tap(u,AUDITION);
    assert(u->picker);
    calls=0;
    clock_t start=clock();
    ui_draw(u,r,u->live.position);
    printf("Picker first draw: %u calls, %.1f us\n",calls,1e6*(clock()-start)/CLOCKS_PER_SEC);
    for (int mode=0; mode<2; mode++) {
        if (mode) tap(u,START);
        clock_t total=0, worst=0;
        unsigned peak=0;
        unsigned seen=0;
        for (int tile=0; tile<12; tile++) {
            seen|=1u<<u->pick;
            clock_t cpu=0;
            for (int i=0; i<257; i++) {
                float audio[512];
                render_block(u->queue,e,audio,256);
                ui_receive(u);
                calls=0;
                start=clock();
                ui_draw(u,r,u->live.position);
                cpu+=clock()-start;
                if (calls>peak) peak=calls;
            }
            total+=cpu;
            if (cpu>worst) worst=cpu;
            tap(u,tile%4==3 ? DOWN : RIGHT);
        }
        printf("Picker %s peak %u calls, mean %.1f us/frame, slowest tile %.1f us/frame\n",
               u->playing ? "playing" : "stopped",peak,1e6*total/CLOCKS_PER_SEC/(12*257),
               1e6*worst/CLOCKS_PER_SEC/257);
        assert(seen==4095 && peak<=158);
    }
    tap(u,CLEAR);
}

static void measure_samples(UI *u, Engine *e, SDL_Renderer *r) {
    for (int i=2; i<7; i++) assert(sample_load(&u->bank->slot[i],"app/samples/01.wav"));
    library_init(u);
    tap(u,L);
    assert(u->input_page);
    if (!u->playing) tap(u,START);
    assert(u->playing);
    Sampler *a=&u->sampler;
    a->slices=SLICES;
    const char *names[]={"Record","Library","Edit","Use","Keyboard","Delete","Resample"};
    for (int page=0; page<7; page++) {
        library_open(u,page==6 ? REC_PANEL : page>=PANELS ? LIB_PANEL : page);
        if (page==0) {
            a->device=1; a->devices=1; a->builtin=true;
            a->meter[0]=a->meter[1]=.85f;
        }
        if (page==6) a->resample=true;
        if (page==4) a->dialog=RENAME;
        if (page==5) a->dialog=DELETE_SAMPLE;
        a->mode=GRAINS_MODE;
        for (int i=0; a->work.thread && i<2000; i++) { SDL_Delay(1); ui_receive(u); }
        assert(!a->work.thread);
        unsigned peak=0;
        clock_t cpu=0;
        for (int i=0; i<257; i++) {
            float audio[512];
            render_block(u->queue,e,audio,256);
            if (page==0) a->device=0;
            ui_receive(u);
            if (page==0) a->device=1;
            calls=0;
            clock_t start=clock();
            ui_draw(u,r,u->live.position);
            cpu+=clock()-start;
            if (calls>peak) peak=calls;
        }
        if (page==0) a->device=0;
        printf("Sample %s peak %u calls, mean %.1f us/frame\n",names[page],peak,1e6*cpu/CLOCKS_PER_SEC/257);
        assert(peak<=247);
    }
    for (int i=2; i<7; i++) {
        free(u->bank->slot[i].pcm);
        u->bank->slot[i]=(Sample){0};
    }
}

int main(void) {
    static UI u;
    static Queue q;
    static Engine e;
    Song song;
    Bank bank={0};
    char error[96];
    assert(!SDL_Init(SDL_INIT_VIDEO));
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);
    assert(r);
    clock_t setup=clock();
    ui_prepare_picker(r);
    printf("Picker startup cache: %u calls, %.1f us\n",calls,1e6*(clock()-setup)/CLOCKS_PER_SEC);
    calls=0;
    assert(song_load(&song,"app/songs/demo.tfly",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    assert(sample_load(&bank.slot[1],"app/samples/01.wav"));
    ui_init(&u,&q,&bank,&song);
    engine_init(&e,&song,&bank);
    u.simple=true;
    ui_draw(&u,r,0);
    printf("Stopped PLAY draw calls: %u\n",calls);
    ui_action(&u,START,true);
    ui_action(&u,START,false);
    for (int i=0; i<TRAIL; i++) {
        float audio[512];
        render_block(&q,&e,audio,256);
        ui_receive(&u);
    }
    assert(u.count[0]==TRAIL && u.count[1]==TRAIL);
    calls=0;
    ui_draw(&u,r,u.live.position);
    printf("Playing PLAY draw calls: %u\n",calls);
    const char *file[]={"app/songs/tools.tfly","app/songs/motion.tfly",
                        "tests/fixtures/owner-4tools.tfly","tests/fixtures/owner-4tools.tfly"};
    const char *label[]={"Tools","Motion","Owner","Owner four tiles"};
    for (int j=0; j<4; j++) {
        assert(song_load(&song,file[j],error,sizeof error));
        if (j==3) song.enabled=15;
        ui_init(&u,&q,&bank,&song);
        engine_init(&e,&song,&bank);
        u.simple=true;
        calls=0;
        ui_draw(&u,r,0);
        printf("%s stopped PLAY draw calls: %u\n",label[j],calls);
        ui_action(&u,START,true);
        ui_action(&u,START,false);
        unsigned peak=0;
        clock_t cpu=0;
        for (int i=0; i<TRAIL+256; i++) {
            float audio[512];
            render_block(&q,&e,audio,256);
            ui_receive(&u);
            if (i+1<TRAIL) continue;
            assert(u.count[j ? 1 : 3]==TRAIL);
            calls=0;
            clock_t start=clock();
            ui_draw(&u,r,u.live.position);
            cpu+=clock()-start;
            if (i+1==TRAIL) printf("%s playing PLAY draw calls: %u\n",label[j],calls);
            if (calls>peak) peak=calls;
        }
        printf("%s playing peak over 257 frames: %u\n",label[j],peak);
        printf("%s playing CPU %.1f us/frame\n",label[j],1e6*cpu/CLOCKS_PER_SEC/257);
        assert(peak<=842);
        if (j==2) { measure_picker(&u,&e,r); measure_samples(&u,&e,r); }
    }
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
    bank_free(&bank);
    SDL_Quit();
}
