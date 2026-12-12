/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * BrickSynth: hello synth for the TrimUI Brick Pro.
 *
 * One monophonic voice with five waveforms and an ADSR envelope, played from the
 * face buttons. The d-pad changes the octave (up/down) and waveform (left/right).
 * The screen shows the waveform scope, current settings, and the raw index of
 * the last button pressed, so the button layout can be mapped on the device.
 *
 * Exit: hold SELECT + START (or MENU) for one second.
 */
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SAMPLE_RATE 48000
#define SCOPE_LEN 1024
#define SCREEN_W 1024
#define SCREEN_H 768

typedef enum { WAVE_SINE, WAVE_SQUARE, WAVE_SAW, WAVE_TRIANGLE, WAVE_NOISE, WAVE_COUNT } Wave;
static const char *WAVE_NAMES[WAVE_COUNT] = {"SINE", "SQUARE", "SAW", "TRIANGLE", "NOISE"};

typedef enum { ENV_IDLE, ENV_ATTACK, ENV_DECAY, ENV_SUSTAIN, ENV_RELEASE } EnvStage;

/* Shared between the audio callback and the main thread; guarded by SDL_LockAudioDevice. */
typedef struct {
    Wave wave;
    double freq;
    double phase;
    EnvStage stage;
    double env;
    double attack, decay, sustain, release; /* seconds, seconds, level, seconds */
    unsigned int noise;
    float scope[SCOPE_LEN];
    int scope_pos;
} Voice;

static Voice voice = {
    .wave = WAVE_SAW, .freq = 261.63, .stage = ENV_IDLE,
    .attack = 0.005, .decay = 0.15, .sustain = 0.6, .release = 0.25,
    .noise = 0x12345678u,
};

static double osc(Voice *v) {
    double p = v->phase;
    switch (v->wave) {
    case WAVE_SINE: return sin(2.0 * M_PI * p);
    case WAVE_SQUARE: return p < 0.5 ? 1.0 : -1.0;
    case WAVE_SAW: return 2.0 * p - 1.0;
    case WAVE_TRIANGLE: return p < 0.5 ? 4.0 * p - 1.0 : 3.0 - 4.0 * p;
    case WAVE_NOISE:
        v->noise ^= v->noise << 13; v->noise ^= v->noise >> 17; v->noise ^= v->noise << 5;
        return (double)(v->noise & 0xffff) / 32767.5 - 1.0;
    default: return 0.0;
    }
}

static void step_env(Voice *v) {
    const double dt = 1.0 / SAMPLE_RATE;
    switch (v->stage) {
    case ENV_ATTACK:
        v->env += dt / v->attack;
        if (v->env >= 1.0) { v->env = 1.0; v->stage = ENV_DECAY; }
        break;
    case ENV_DECAY:
        v->env -= dt * (1.0 - v->sustain) / v->decay;
        if (v->env <= v->sustain) { v->env = v->sustain; v->stage = ENV_SUSTAIN; }
        break;
    case ENV_RELEASE:
        v->env -= dt / v->release;
        if (v->env <= 0.0) { v->env = 0.0; v->stage = ENV_IDLE; }
        break;
    default: break;
    }
}

static void audio_cb(void *ud, Uint8 *stream, int len) {
    (void)ud;
    Sint16 *out = (Sint16 *)stream;
    int frames = len / (int)(2 * sizeof(Sint16));
    for (int i = 0; i < frames; i++) {
        step_env(&voice);
        double s = osc(&voice) * voice.env * 0.3;
        voice.phase += voice.freq / SAMPLE_RATE;
        if (voice.phase >= 1.0) voice.phase -= 1.0;
        Sint16 v16 = (Sint16)(s * 32767.0);
        out[2 * i] = v16;
        out[2 * i + 1] = v16;
        voice.scope[voice.scope_pos] = (float)s;
        voice.scope_pos = (voice.scope_pos + 1) % SCOPE_LEN;
    }
}

/* Button indices on "TRIMUI Player1". These are guesses for a first run; the screen
 * shows the raw index of every press so they can be corrected on the device. */
enum { BTN_A = 0, BTN_B = 1, BTN_X = 2, BTN_Y = 3, BTN_SELECT = 6, BTN_START = 7, BTN_MENU = 8 };

/* C major: four notes, one per face button. Semitones above the octave's C. */
static const int FACE_NOTES[4] = {0, 4, 7, 12};
static const char *NOTE_NAMES[12] = {"C", "C#", "D", "D#", "E", "F", "F#", "G", "G#", "A", "A#", "B"};

static double note_freq(int octave, int semis) {
    int midi = 12 * (octave + 1) + semis;
    return 440.0 * pow(2.0, (midi - 69) / 12.0);
}

static TTF_Font *open_font(int size) {
    /* Bundled DejaVu Sans Mono (free license, see fonts/DejaVu-LICENSE.txt); the system
     * path is a fallback for desktop builds. */
    const char *paths[] = {
        "fonts/DejaVuSansMono.ttf",
        "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf",
    };
    for (size_t i = 0; i < sizeof paths / sizeof paths[0]; i++) {
        TTF_Font *f = TTF_OpenFont(paths[i], size);
        if (f) return f;
    }
    return NULL;
}

static void draw_text(SDL_Renderer *r, TTF_Font *f, int x, int y, SDL_Color c, const char *s) {
    if (!f) return;
    SDL_Surface *surf = TTF_RenderUTF8_Blended(f, s, c);
    if (!surf) return;
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, surf);
    SDL_Rect dst = {x, y, surf->w, surf->h};
    SDL_RenderCopy(r, t, NULL, &dst);
    SDL_DestroyTexture(t);
    SDL_FreeSurface(surf);
}

int main(int argc, char **argv) {
    (void)argc; (void)argv;
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    printf("video driver: %s, audio driver: %s, joysticks: %d\n",
           SDL_GetCurrentVideoDriver(), SDL_GetCurrentAudioDriver(), SDL_NumJoysticks());

    SDL_Window *win = SDL_CreateWindow("BrickSynth", 0, 0, SCREEN_W, SCREEN_H, SDL_WINDOW_FULLSCREEN);
    if (!win) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, SCREEN_W, SCREEN_H);

    SDL_Joystick *joy = SDL_NumJoysticks() > 0 ? SDL_JoystickOpen(0) : NULL;
    if (joy) printf("joystick 0: %s, buttons %d, hats %d, axes %d\n", SDL_JoystickName(joy),
                    SDL_JoystickNumButtons(joy), SDL_JoystickNumHats(joy), SDL_JoystickNumAxes(joy));

    TTF_Init();
    TTF_Font *font = open_font(28);
    TTF_Font *big = open_font(56);
    if (!font) fprintf(stderr, "no font found, running without text\n");

    SDL_AudioSpec want = {0}, have;
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = 2;
    want.samples = 256; /* ~5 ms buffer: low latency for live playing */
    want.callback = audio_cb;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!dev) { fprintf(stderr, "audio: %s\n", SDL_GetError()); return 1; }
    printf("audio: %d Hz, %d ch, %d samples\n", have.freq, have.channels, have.samples);
    SDL_PauseAudioDevice(dev, 0);

    int octave = 4, held_face = -1, last_button = -1, last_hat = -1;
    int select_down = 0, start_down = 0, menu_down = 0;
    Uint32 quit_combo_since = 0;
    int running = 1;
    char note_label[16] = "-";

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_JOYBUTTONDOWN || e.type == SDL_JOYBUTTONUP) {
                int down = e.type == SDL_JOYBUTTONDOWN, b = e.jbutton.button;
                if (down) last_button = b;
                if (b == BTN_SELECT) select_down = down;
                if (b == BTN_START) start_down = down;
                if (b == BTN_MENU) menu_down = down;
                int face = b == BTN_A ? 0 : b == BTN_B ? 1 : b == BTN_X ? 2 : b == BTN_Y ? 3 : -1;
                if (face >= 0) {
                    SDL_LockAudioDevice(dev);
                    if (down) {
                        held_face = face;
                        voice.freq = note_freq(octave, FACE_NOTES[face]);
                        voice.stage = ENV_ATTACK;
                        int n = FACE_NOTES[face] % 12, o = octave + FACE_NOTES[face] / 12;
                        snprintf(note_label, sizeof note_label, "%s%d", NOTE_NAMES[n], o);
                    } else if (face == held_face) {
                        voice.stage = ENV_RELEASE;
                        held_face = -1;
                    }
                    SDL_UnlockAudioDevice(dev);
                }
            } else if (e.type == SDL_JOYHATMOTION) {
                last_hat = e.jhat.value;
                SDL_LockAudioDevice(dev);
                if (e.jhat.value & SDL_HAT_UP && octave < 7) octave++;
                if (e.jhat.value & SDL_HAT_DOWN && octave > 1) octave--;
                if (e.jhat.value & SDL_HAT_RIGHT) voice.wave = (voice.wave + 1) % WAVE_COUNT;
                if (e.jhat.value & SDL_HAT_LEFT) voice.wave = (voice.wave + WAVE_COUNT - 1) % WAVE_COUNT;
                SDL_UnlockAudioDevice(dev);
            } else if (e.type == SDL_KEYDOWN && e.key.keysym.sym == SDLK_ESCAPE) {
                running = 0;
            }
        }

        /* Hold SELECT+START, or MENU, for one second to quit. */
        if ((select_down && start_down) || menu_down) {
            if (!quit_combo_since) quit_combo_since = SDL_GetTicks();
            else if (SDL_GetTicks() - quit_combo_since > 1000) running = 0;
        } else {
            quit_combo_since = 0;
        }

        float scope[SCOPE_LEN];
        SDL_LockAudioDevice(dev);
        for (int i = 0; i < SCOPE_LEN; i++) scope[i] = voice.scope[(voice.scope_pos + i) % SCOPE_LEN];
        Wave wave = voice.wave;
        double env = voice.env;
        SDL_UnlockAudioDevice(dev);

        SDL_SetRenderDrawColor(ren, 12, 14, 20, 255);
        SDL_RenderClear(ren);

        /* Scope: the last SCOPE_LEN samples across the full width. */
        const int mid = 300, amp = 200;
        SDL_SetRenderDrawColor(ren, 40, 44, 56, 255);
        SDL_RenderDrawLine(ren, 0, mid, SCREEN_W, mid);
        SDL_SetRenderDrawColor(ren, 90, 220, 160, 255);
        for (int x = 1; x < SCREEN_W; x++) {
            int y0 = mid - (int)(scope[x - 1] / 0.3f * amp), y1 = mid - (int)(scope[x] / 0.3f * amp);
            SDL_RenderDrawLine(ren, x - 1, y0, x, y1);
        }

        /* Envelope level bar. */
        SDL_Rect bar_bg = {40, 540, 944, 20}, bar = {40, 540, (int)(944 * env), 20};
        SDL_SetRenderDrawColor(ren, 40, 44, 56, 255);
        SDL_RenderFillRect(ren, &bar_bg);
        SDL_SetRenderDrawColor(ren, 240, 180, 70, 255);
        SDL_RenderFillRect(ren, &bar);

        SDL_Color white = {230, 232, 240, 255}, dim = {130, 136, 150, 255};
        char line[128];
        draw_text(ren, big, 40, 24, white, "BrickSynth");
        snprintf(line, sizeof line, "%s   octave %d   note %s", WAVE_NAMES[wave], octave, note_label);
        draw_text(ren, font, 40, 580, white, line);
        draw_text(ren, font, 40, 630, dim, "A B X Y: play C E G C    up/down: octave    left/right: wave");
        snprintf(line, sizeof line, "last button #%d   hat %d      hold SELECT+START to quit",
                 last_button, last_hat);
        draw_text(ren, font, 40, 680, dim, line);

        SDL_RenderPresent(ren);
        SDL_Delay(1);
    }

    SDL_CloseAudioDevice(dev);
    if (font) TTF_CloseFont(font);
    if (big) TTF_CloseFont(big);
    TTF_Quit();
    if (joy) SDL_JoystickClose(joy);
    SDL_DestroyRenderer(ren);
    SDL_DestroyWindow(win);
    SDL_Quit();
    return 0;
}
