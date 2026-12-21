// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "app.h"
#include "codec_drc.h"
#include "input.h"
#include "setup.h"
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#ifdef __linux__
#include <sched.h>
#endif

// Single producer, single consumer. More than two windows of 256-frame
// callbacks fit, so even a slow draw need not interrupt measurements.
enum { TIMINGS=4096 };
typedef struct { Uint64 ticks; bool late; } Timing;
typedef struct {
    Queue queue;
    Engine engine;
    Uint64 frames, frequency, worst;
    unsigned overruns;
    atomic_uint written, read, skipped;
    Timing timing[TIMINGS];
    float peak;
    atomic_int realtime; // 0 not tried yet, 1 granted, -1 refused
} Audio;

// Ask for real-time scheduling for the audio thread so the system does not preempt it in the
// middle of a block. Needs root or CAP_SYS_NICE (the handheld launcher runs as root); elsewhere
// it is refused and the callback simply keeps normal priority.
static void request_realtime(Audio *a) {
#ifdef __linux__
    struct sched_param p={.sched_priority=60};
    atomic_store(&a->realtime,sched_setscheduler(0,SCHED_FIFO,&p)==0 ? 1 : -1);
#else
    atomic_store(&a->realtime,-1);
#endif
}

static void callback(void *userdata, Uint8 *stream, int len) {
    Audio *a=userdata;
    if (!atomic_load_explicit(&a->realtime,memory_order_relaxed)) request_realtime(a);
    Uint64 start=SDL_GetPerformanceCounter();
    int count=len/(2*(int)sizeof(float));
    Engine *e=&a->engine;
    float *samples=(float *)stream;
    // Reuse the callback timing sample. No clock reads in the sequencer.
    e->midi=&a->queue.output;
    e->midi->start_ns=midi_ns(start,a->frequency);
    e->midi->offset=0;
    render_block(&a->queue,e,samples,count);
    for (int i=0; i<2*count; i++) if (samples[i]>a->peak) a->peak=samples[i];
    a->frames+=count;
    Uint64 elapsed=SDL_GetPerformanceCounter()-start;
    callback_load(&a->queue,(double)elapsed/a->frequency,count);
    if (elapsed>a->worst) a->worst=elapsed;
    bool late=elapsed*RATE>a->frequency*count;
    if (late) a->overruns++;
    unsigned i=atomic_load_explicit(&a->written,memory_order_relaxed);
    if (i-atomic_load_explicit(&a->read,memory_order_acquire)<TIMINGS) {
        a->timing[i%TIMINGS]=(Timing){elapsed,late};
        atomic_store_explicit(&a->written,i+1,memory_order_release);
    } else atomic_fetch_add(&a->skipped,1);
}

// Nearest rank by binary search over tick values. Only the UI scans
// the completed samples, converts to milliseconds and writes the log.
static Uint64 percentile(const Audio *a, unsigned at, unsigned n, unsigned pct, Uint64 high) {
    Uint64 low=0;
    while (low<high) {
        Uint64 mid=low+(high-low)/2;
        unsigned count=0;
        for (unsigned i=0; i<n; i++) count+=a->timing[(at+i)%TIMINGS].ticks<=mid;
        if (count*100>=pct*n) high=mid;
        else low=mid+1;
    }
    return low;
}

static void log_timing(Audio *a, UI *u, Uint32 ms) {
    unsigned i=atomic_load_explicit(&a->read,memory_order_relaxed);
    unsigned n=atomic_load_explicit(&a->written,memory_order_acquire)-i;
    if (!n) return;
    Uint64 max=0;
    unsigned late=0;
    for (unsigned j=0; j<n; j++) {
        Timing t=a->timing[(i+j)%TIMINGS];
        if (t.ticks>max) max=t.ticks;
        late+=t.late;
    }
    double unit=1000.0/a->frequency;
    double p50=unit*percentile(a,i,n,50,max), p95=unit*percentile(a,i,n,95,max);
    atomic_store_explicit(&a->read,i+n,memory_order_release);
    u->p95=p95;
    printf("callback window=%ums n=%u p50=%.3fms p95=%.3fms max=%.3fms overruns=%u skipped=%u\n",
           ms,n,p50,p95,unit*max,late,atomic_exchange(&a->skipped,0));
    fflush(stdout);
}

static volatile sig_atomic_t stop_requested;

static void request_stop(int sig) {
    (void)sig;
    stop_requested=1;
}

// Button setup has its own event loop while playback stays open.
static bool stopping(void) {
    codec_drc_tick(SDL_GetTicks());
    return stop_requested!=0;
}

int run_app(const Song *song, Bank *bank, int demo_seconds, bool joystick, bool setup, bool autosave) {
    SDL_Window *win=NULL;
    SDL_Renderer *ren=NULL;
    SDL_Joystick *joy=NULL;
    SDL_GameController *pad=NULL;
    SDL_AudioDeviceID device=0;
    int status=1;
    Audio *a=calloc(1,sizeof *a);
    if (!a) return 1;
    atomic_init(&a->written,0);
    atomic_init(&a->read,0);
    atomic_init(&a->skipped,0);
    atomic_init(&a->queue.head,0);
    atomic_init(&a->queue.tail,0);
    atomic_init(&a->queue.read,0);
    atomic_init(&a->queue.write,0);
    atomic_init(&a->queue.ready,0);
    engine_init(&a->engine,song,bank);
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | (joystick ? SDL_INIT_GAMECONTROLLER : 0))) goto fail;
    Binding map[ACTIONS];
    bool custom=input_load(map,"buttons.cfg") && !input_provisional("buttons.cfg");
    if (!custom) {
        SDL_Keycode keys[]={SDLK_UP,SDLK_DOWN,SDLK_LEFT,SDLK_RIGHT,SDLK_z,SDLK_x,SDLK_c,
                            SDLK_h,SDLK_SPACE,SDLK_RETURN,SDLK_ESCAPE,SDLK_q,SDLK_e};
        for (int i=0; i<ACTIONS; i++) map[i]=(Binding){.button=-1,.axis=-1,.key=keys[i]};
    }
#ifdef BRICK
    Uint32 flags=SDL_WINDOW_FULLSCREEN_DESKTOP;
#else
    Uint32 flags=SDL_WINDOW_RESIZABLE;
#endif
    win=SDL_CreateWindow("Tumblefly",SDL_WINDOWPOS_CENTERED,SDL_WINDOWPOS_CENTERED,1024,768,flags);
    if (!win) goto fail;
    ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren=SDL_CreateRenderer(win,-1,SDL_RENDERER_SOFTWARE);
    if (!ren || SDL_RenderSetLogicalSize(ren,1024,768)) goto fail;
    ui_prepare_picker(ren);
    if (joystick && !custom && !setup) pad=input_controller();
    if (pad) printf("controller=%s\n",SDL_GameControllerName(pad));
    if (joystick && !pad && SDL_NumJoysticks()>0) joy=SDL_JoystickOpen(0);
    /* First run on a device (the shipped map is marked provisional) or --setup. */
    if (joy && !demo_seconds && (setup || !custom)) {
        // A provisional file can still supply the old cancel controls.
        if (!custom) input_load(map,"buttons.cfg");
        int result=run_setup(ren,joy,NULL,map,"buttons.cfg",NULL);
        if (result==SETUP_QUIT || (result==SETUP_CANCEL && !custom)) { status=0; goto done; }
    }
    SDL_AudioSpec want={.freq=RATE,.format=AUDIO_F32SYS,.channels=2,.samples=256,
                        .callback=callback,.userdata=a}, have;
    a->frequency=SDL_GetPerformanceFrequency();
    UI ui;
    ui_init(&ui,&a->queue,bank,song);
    midi_exit_handlers();
    if (codec_drc_available()) {
        // Override SDL's quit prompt and the emergency MIDI HUP handler.
        // Normal teardown drains MIDI and restores the DAC before close.
        struct sigaction action={.sa_handler=request_stop};
        sigemptyset(&action.sa_mask);
        sigaction(SIGTERM,&action,NULL);
        sigaction(SIGINT,&action,NULL);
        sigaction(SIGHUP,&action,NULL);
    }
    device=open_default_audio(0,&want,&have);
    if (!device) { ui_finish(&ui); goto fail; }
    codec_drc_open(ui.prefs.hw_compressor_device,SDL_GetTicks());
    if (autosave) ui.active_file=EMPTY;
    input_sticks(&ui,map,joy,pad,"buttons.cfg");
    ui_layout(&ui,ren);
    a->engine.bank=&a->queue.bank;
    ui_devices(&ui);
    if (demo_seconds) {
        if (getenv("TUMBLEFLY_DEMO_REC")) ui_jam(&ui);
        ui_action(&ui,START,true);
        ui_action(&ui,START,false);
    }
    ui_draw(&ui,ren,0);
    printf("video=%s audio=%s hz=%d channels=%d buffer=%d demo=%ds\n",
           SDL_GetCurrentVideoDriver(),SDL_GetCurrentAudioDriver(),have.freq,have.channels,
           have.samples,demo_seconds);
    fflush(stdout);
    Uint32 start=SDL_GetTicks(), drawn=0, logged=start;
    bool dirty=true;
    SDL_PauseAudioDevice(device,0);
    while (!ui.quit && !stopping()) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type==SDL_WINDOWEVENT && ev.window.event==SDL_WINDOWEVENT_SIZE_CHANGED)
                ui_layout(&ui,ren);
            if (pad) controller_event(&ui,map,pad,&ev);
            else input_event(&ui,map,&ev);
            dirty=true;
        }
        if (ui.setup) {
            ui.setup=false;
            ui_cancel_input(&ui);
            for (int i=0; i<ACTIONS; i++) map[i].sources=0;
            ui_canvas(ren,false);
            if (pad) {
                SDL_JoystickID id=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad));
                for (int i=0; i<SDL_NumJoysticks(); i++)
                    if (SDL_JoystickGetDeviceInstanceID(i)==id) joy=SDL_JoystickOpen(i);
            }
            if (!SDL_WasInit(SDL_INIT_JOYSTICK)) SDL_InitSubSystem(SDL_INIT_JOYSTICK);
            if (!pad && !joy && SDL_NumJoysticks()>0) joy=SDL_JoystickOpen(0);
            if (!joy) ui_message(&ui,"No gamepad connected");
            else {
                int result=run_setup(ren,joy,pad,map,"buttons.cfg",stopping);
                if (result==SETUP_QUIT) ui_request_quit(&ui);
                else if (result==SETUP_APPLY) {
                    if (pad) SDL_GameControllerClose(pad);
                    pad=NULL;
                } else {
                    if (pad) { SDL_JoystickClose(joy); joy=NULL; }
                    ui_message(&ui,"Kept previous buttons");
                }
                input_sticks(&ui,map,joy,pad,"buttons.cfg");
            }
        }
        ui_update(&ui);
        // Keep the 30 fps cap while playing or interacting. Idle screens
        // only need occasional CPU, MIDI and notification updates.
        Uint32 now=SDL_GetTicks();
        static bool told;
        if (!told && atomic_load(&a->realtime)) {
            told=true;
            printf("audio priority=%s\n",atomic_load(&a->realtime)>0 ? "realtime" : "normal");
            fflush(stdout);
        }
        if (now-logged>=10000) {
            log_timing(a,&ui,now-logged);
            logged=now;
        }
        if (ui.view.active || ui.playing || ui.picker || ui.writer || ui.screen==SAMPLE_PAGE || ui.keys || ui.job.pending) dirty=true;
        for (int i=0; i<ACTIONS; i++) if (ui.held[i]) dirty=true;
        for (int t=0; t<TRACKS; t++) if (ui.meter[t]>0.001f) dirty=true;
        if (now-drawn>=(dirty ? 33u : 250u)) {
            dirty=false;
            drawn=now;
            if (ui.screen==VIEW) view_frame(&ui,now);
            ui_draw(&ui,ren,ui.live.position);
        }
        if (demo_seconds && SDL_GetTicks()-start>=(Uint32)demo_seconds*1000) break;
        SDL_Delay(8);
    }
    codec_drc_close();
    SDL_CloseAudioDevice(device);
    log_timing(a,&ui,SDL_GetTicks()-logged);
    engine_stop(&a->engine);
    if (a->engine.pass_ready || ui.notes) {
        publish(&a->queue,&a->engine);
    }
    ui_finish(&ui);
    printf("elapsed=%ums frames=%llu peak=%.4f callback_underruns=%u (render deadline misses) "
           "max_callback=%.3fms\n",SDL_GetTicks()-start,(unsigned long long)a->frames,
           a->peak,a->overruns,1000.0*a->worst/a->frequency);
    status=0;
    if (!demo_seconds && !song_save(&ui.song,"songs/autosave.tfly")) {
        fprintf(stderr,"Autosave failed\n");
        status=1;
    }
    goto done;
fail:
    fprintf(stderr,"SDL error: %s\n",SDL_GetError());
done:
    if (pad) SDL_GameControllerClose(pad);
    if (joy) SDL_JoystickClose(joy);
    if (ren) SDL_DestroyRenderer(ren);
    if (win) SDL_DestroyWindow(win);
    SDL_Quit();
    free(a);
    return status;
}
