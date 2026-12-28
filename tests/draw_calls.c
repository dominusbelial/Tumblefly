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

static void spelling(void) {
    char notes[36];
    scale_notes(notes,60,HARMONIC_MINOR);
    assert(!strcmp(notes,"C D Eb F G Ab B"));
    scale_notes(notes,67,MELODIC_MINOR);
    assert(!strcmp(notes,"G A Bb C D E F#"));
    for (int id=0; id<SCALES; id++) for (int root=0; root<128; root++) {
        scale_notes(notes,root,id);
        const char *p=notes;
        static const char natural[]="C D EF G A B";
        for (int j=0; j<scales[id].n; j++) {
            if (j) assert(*p++==' ');
            const char *letter=strchr(natural,*p++);
            assert(letter && *letter && *letter!=' ');
            int key=letter-natural;
            if (*p=='#') { key++; p++; }
            else if (*p=='b') { key--; p++; }
            assert((key+12)%12==(root+scales[id].semitone[j])%12);
        }
        assert(!*p);
    }
    puts("Picker note spelling matches every root and scale");
}

static void measure_picker(UI *u, Engine *e, SDL_Renderer *r, bool scale) {
    const char *label=scale ? "Scale" : "Tool";
    if (scale) {
        for (int i=0; i<SONG; i++) tap(u,R);
        tap(u,DOWN); tap(u,DOWN);
        tap(u,EDIT);
        assert(u->picker==SCALE_PICKER);
        tap(u,START);
    } else {
        tap(u,AUDITION);
        assert(u->picker==SOURCE_PICKER);
        // Start at the top left regardless of the saved source.
        while (u->pick%4) tap(u,LEFT);
        while (u->pick) tap(u,UP);
    }
    int tiles=scale ? SCALES : SOURCES;
    calls=0;
    clock_t start=clock();
    ui_draw(u,r,u->live.position);
    printf("%s picker first draw: %u calls, %.1f us\n",label,calls,1e6*(clock()-start)/CLOCKS_PER_SEC);
    for (int mode=0; mode<2; mode++) {
        if (mode) tap(u,START);
        clock_t total=0, worst=0;
        unsigned peak=0;
        uint64_t seen=0;
        for (int tile=0; tile<tiles; tile++) {
            seen|=(uint64_t)1<<u->pick;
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
            if (scale) {
                tap(u,RIGHT);
                if (seen&((uint64_t)1<<u->pick)) tap(u,DOWN);
            } else tap(u,RIGHT);
        }
        printf("%s picker %s peak %u calls, mean %.1f us/frame, slowest tile %.1f us/frame\n",
               label,u->playing ? "playing" : "stopped",peak,1e6*total/CLOCKS_PER_SEC/(tiles*257),
               1e6*worst/CLOCKS_PER_SEC/257);
        assert(seen==((uint64_t)1<<tiles)-1 && peak<=(scale ? 88u : 158u));
    }
    tap(u,CLEAR);
    if (scale) tap(u,CLEAR);
}

static void measure_samples(UI *u, Engine *e, SDL_Renderer *r) {
    for (int i=2; i<7; i++) assert(sample_load(&u->bank->slot[i],"app/samples/01.wav"));
    library_init(u);
    for (int i=0; i<SAMPLE_PAGE; i++) tap(u,R);
    assert(u->screen==SAMPLE_PAGE);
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

static void measure_view(UI *u, Engine *e, SDL_Renderer *r) {
    const char *names[]={"EQ","WATERFALL","SCOPE","ORBIT"};
    int w,h;
    SDL_GetRendererOutputSize(r,&w,&h);
    tap(u,L);
    ui_update(u);
    assert(u->screen==VIEW && u->view.active);
    unsigned now=500;
    for (int mode=0; mode<VIEW_MODES; mode++) {
        u->prefs.view_mode=mode;
        unsigned peak=0;
        clock_t fft=0, cpu=0;
        for (int i=0; i<256; i++) {
            float audio[512];
            for (int j=0; j<6; j++) render_block(u->queue,e,audio,256);
            ui_receive(u);
            u->view.fullscreen=i>=128;
            calls=0;
            clock_t start=clock();
            view_frame(u,now+=33);
            fft+=clock()-start;
            ui_draw(u,r,u->live.position);
            cpu+=clock()-start;
            if (calls>peak) peak=calls;
        }
        printf("VIEW %dx%d %s peak %u calls, analysis %.1f us, total %.1f us/frame\n",
               w,h,names[mode],peak,1e6*fft/CLOCKS_PER_SEC/256,1e6*cpu/CLOCKS_PER_SEC/256);
        assert(peak<=842);
    }
    tap(u,CLEAR);
    ui_update(u);
    assert(!u->view.active);
}

static void measure_small(UI *u, Engine *e, const char *label) {
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,640,480,32,SDL_PIXELFORMAT_ARGB8888);
    assert(s);
    SDL_Renderer *r=SDL_CreateSoftwareRenderer(s);
    assert(r);
    ui_layout(u,r);
    assert(small_ui(u));
    int saved=u->track;
    for (int page=0; page<(u->song.enabled==7 || u->song.enabled==3 ? 1 : 2); page++) {
        u->track=page*4;
        unsigned peak=0;
        clock_t cpu=0;
        for (int i=0; i<257; i++) {
            float audio[512];
            render_block(u->queue,e,audio,256);
            ui_receive(u);
            calls=0;
            clock_t start=clock();
            ui_draw(u,r,u->live.position);
            cpu+=clock()-start;
            if (calls>peak) peak=calls;
        }
        printf("SMALL %s page %d peak %u calls, CPU %.1f us/frame\n",label,page+1,peak,1e6*cpu/CLOCKS_PER_SEC/257);
        assert(peak<=842);
    }
    u->track=saved;
    u->compact_output=false;
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
}

int main(void) {
    spelling();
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
                        "tests/fixtures/owner-4tools.tfly","tests/fixtures/owner-4tools.tfly","app/songs/models.tfly","app/songs/forces.tfly","app/songs/dialogue.tfly","app/songs/tutorial.tfly","app/songs/tutorial2.tfly","app/songs/tutorial3.tfly","app/songs/battle.tfly","app/songs/machines.tfly","app/songs/games.tfly","app/songs/nature.tfly","app/songs/game-battle.tfly","app/songs/weather.tfly","app/songs/dna.tfly"};
    const char *label[]={"Tools","Motion","Owner","Owner four tiles","Models","Forces","Dialogue","Tutorial","Low Water","Rime Meridian","Battle","Machines","Games","Nature","Contact","Weather","DNA"};
    for (size_t j=0; j<SDL_arraysize(file); j++) {
        assert(song_load(&song,file[j],error,sizeof error));
        if (j==3) song.enabled=15;
        history_free(&u.history);
        ui_init(&u,&q,&bank,&song);
        engine_init(&e,&song,&bank);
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
            ui_update(&u);
            if (i+1<TRAIL) continue;
            if (j<4) assert(u.count[j ? 1 : 3]==TRAIL);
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
        if (j==2 || j>=4) measure_small(&u,&e,label[j]);
        if (j==2 || j==8 || j==9) {
            measure_view(&u,&e,r);
            for (int k=0; k<2; k++) {
                SDL_Surface *view=SDL_CreateRGBSurfaceWithFormat(0,k ? 720 : 640,k ? 720 : 480,32,SDL_PIXELFORMAT_ARGB8888);
                assert(view);
                SDL_Renderer *renderer=SDL_CreateSoftwareRenderer(view);
                assert(renderer);
                ui_layout(&u,renderer);
                measure_view(&u,&e,renderer);
                SDL_DestroyRenderer(renderer);
                SDL_FreeSurface(view);
            }
            ui_layout(&u,r);
            if (j==8) continue;
            measure_picker(&u,&e,r,false);
            measure_picker(&u,&e,r,true);
            measure_samples(&u,&e,r);
        }
    }
    history_free(&u.history);
    SDL_DestroyRenderer(r);
    SDL_FreeSurface(s);
    bank_free(&bank);
    SDL_Quit();
}
