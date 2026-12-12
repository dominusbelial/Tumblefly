/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Butterfly: Lorenz-attractor instrument prototype for the TrimUI Brick Pro.
 *
 * A Lorenz system (the "butterfly effect" attractor) runs inside the audio engine:
 *   x picks the note of each tempo step (quantized to a scale),
 *   y sweeps a resonant low-pass filter while the note rings,
 *   z sets loudness and FM depth,
 *   every switch between the two wings plays a bass note.
 * A twin butterfly can be started 0.00001 away from the first, panned to the other
 * side: both play the same melody at first, then drift apart.
 *
 * Controls (joystick indices are provisional; the screen shows raw button numbers):
 *   d-pad up/down chaos (rho), left/right speed, L/R tempo,
 *   A next sound, B twin on/off, X next scale, Y flap (nudge x by 0.001),
 *   hold SELECT+START (or MENU) for one second to quit.
 * Keyboard (desktop): arrows, Q/W tempo, Z sound, X twin, A scale, S flap, Esc quits.
 */
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SAMPLE_RATE 48000
#define SCREEN_W 1024
#define SCREEN_H 768
#define CTRL_SAMPLES 64 /* Lorenz is stepped at 750 Hz */
#define MAX_VOICES 16
#define TRAIL 1500
#define LORENZ_SIGMA 10.0
#define LORENZ_BETA (8.0 / 3.0)
#define RHO_CRITICAL 24.74 /* below this the orbit settles onto a fixed point */

/* ---------- Lorenz ---------- */

typedef struct { double x, y, z; int wing; } Lorenz;

static void lorenz_deriv(const double s[3], double rho, double d[3]) {
    d[0] = LORENZ_SIGMA * (s[1] - s[0]);
    d[1] = s[0] * (rho - s[2]) - s[1];
    d[2] = s[0] * s[1] - LORENZ_BETA * s[2];
}

static void lorenz_step(Lorenz *l, double rho, double h) {
    double s[3] = {l->x, l->y, l->z}, k1[3], k2[3], k3[3], k4[3], t[3];
    lorenz_deriv(s, rho, k1);
    for (int i = 0; i < 3; i++) t[i] = s[i] + 0.5 * h * k1[i];
    lorenz_deriv(t, rho, k2);
    for (int i = 0; i < 3; i++) t[i] = s[i] + 0.5 * h * k2[i];
    lorenz_deriv(t, rho, k3);
    for (int i = 0; i < 3; i++) t[i] = s[i] + h * k3[i];
    lorenz_deriv(t, rho, k4);
    l->x += h / 6.0 * (k1[0] + 2 * k2[0] + 2 * k3[0] + k4[0]);
    l->y += h / 6.0 * (k1[1] + 2 * k2[1] + 2 * k3[1] + k4[1]);
    l->z += h / 6.0 * (k1[2] + 2 * k2[2] + 2 * k3[2] + k4[2]);
}

static double clamp01(double v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
static double norm_x(const Lorenz *l) { return clamp01((l->x + 20.0) / 40.0); }
static double norm_y(const Lorenz *l) { return clamp01((l->y + 27.0) / 54.0); }
static double norm_z(const Lorenz *l) { return clamp01(l->z / 50.0); }

/* ---------- music ---------- */

typedef struct { const char *name; int n; int steps[8]; } Scale;
static const Scale SCALES[] = {
    {"minor pentatonic", 5, {0, 3, 5, 7, 10}},
    {"dorian", 7, {0, 2, 3, 5, 7, 9, 10}},
    {"major pentatonic", 5, {0, 2, 4, 7, 9}},
    {"phrygian", 7, {0, 1, 3, 5, 7, 8, 10}},
    {"hirajoshi", 5, {0, 2, 3, 7, 8}},
};
#define SCALE_COUNT (int)(sizeof SCALES / sizeof SCALES[0])
#define ROOT_MIDI 50 /* D3 */

static double midi_freq(int m) { return 440.0 * pow(2.0, (m - 69) / 12.0); }

static int scale_note(int scale, double pos01, int octaves) {
    const Scale *s = &SCALES[scale];
    int deg = (int)(pos01 * s->n * octaves);
    if (deg >= s->n * octaves) deg = s->n * octaves - 1;
    return ROOT_MIDI + 12 * (deg / s->n) + s->steps[deg % s->n];
}

/* ---------- synth ---------- */

enum { SOUND_FILTER_SAW, SOUND_FM, SOUND_PLUCK, SOUND_COUNT };
static const char *SOUND_NAMES[SOUND_COUNT] = {"saw + filter", "FM", "pluck"};

typedef struct {
    int active, kind, src; /* src = which butterfly modulates this voice */
    double freq, amp, env, decay, phase, mod_phase, pan, low, band;
    unsigned int age;
} Voice;

typedef struct {
    Lorenz bf[2];
    int twin;
    double rho, speed, bpm;
    int scale, sound;
    Voice voices[MAX_VOICES];
    unsigned int voice_clock;
    int ctrl_count;
    double step_count;
    unsigned int steps_played;
} Engine;

static Engine eng = {
    .bf = {{1.0, 1.0, 20.0, 1}, {1.0, 1.0, 20.0, 1}},
    .rho = 28.0, .speed = 0.5, .bpm = 104.0,
};

static void note_on(Engine *e, int src, double freq, double amp, double tau, double pan) {
    int pick = 0;
    unsigned int oldest = 0xffffffffu;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!e->voices[i].active) { pick = i; break; }
        if (e->voices[i].age < oldest) { oldest = e->voices[i].age; pick = i; }
    }
    e->voices[pick] = (Voice){
        .active = 1, .kind = e->sound, .src = src, .freq = freq, .amp = amp, .env = 1.0,
        .decay = exp(-1.0 / (tau * SAMPLE_RATE)), .pan = pan, .age = ++e->voice_clock,
    };
}

static double src_pan(const Engine *e, int src) { return e->twin ? (src ? 0.85 : 0.15) : 0.5; }

static void control_tick(Engine *e) {
    double h = e->speed * CTRL_SAMPLES / SAMPLE_RATE;
    int n = e->twin ? 2 : 1;
    for (int b = 0; b < n; b++) {
        Lorenz *l = &e->bf[b];
        lorenz_step(l, e->rho, h);
        int wing = l->x >= 0 ? 1 : -1;
        if (wing != l->wing) { /* wing switch: bass note on the root or fifth */
            l->wing = wing;
            int m = ROOT_MIDI - 12 + (wing > 0 ? 0 : 7);
            note_on(e, b, midi_freq(m), 0.9, 1.6, src_pan(e, b));
        }
    }
}

static void tempo_tick(Engine *e) {
    int n = e->twin ? 2 : 1;
    for (int b = 0; b < n; b++) {
        const Lorenz *l = &e->bf[b];
        double z = norm_z(l);
        if (z < 0.3 && (e->steps_played % 2)) continue; /* low z: sparser */
        int m = scale_note(e->scale, norm_x(l), 2) + 12;
        note_on(e, b, midi_freq(m), 0.25 + 0.6 * z, 0.35, src_pan(e, b));
    }
    e->steps_played++;
}

static void audio_cb(void *ud, Uint8 *stream, int len) {
    Engine *e = ud;
    float *out = (float *)stream;
    int frames = len / (int)(2 * sizeof(float));
    double step_len = SAMPLE_RATE * 60.0 / e->bpm / 4.0; /* sixteenth notes */
    for (int i = 0; i < frames; i++) {
        if (++e->ctrl_count >= CTRL_SAMPLES) { e->ctrl_count = 0; control_tick(e); }
        if (++e->step_count >= step_len) { e->step_count -= step_len; tempo_tick(e); }

        double left = 0.0, right = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            Voice *vo = &e->voices[v];
            if (!vo->active) continue;
            const Lorenz *l = &e->bf[vo->src];
            double p = 2.0 * M_PI * vo->phase, s;
            switch (vo->kind) {
            case SOUND_FM: {
                double index = 0.5 + 4.0 * norm_z(l);
                s = sin(p + index * vo->env * sin(2.0 * M_PI * vo->mod_phase));
                vo->mod_phase += vo->freq * 2.0 / SAMPLE_RATE;
                if (vo->mod_phase >= 1.0) vo->mod_phase -= 1.0;
                break;
            }
            case SOUND_PLUCK:
                s = sin(p) + 0.4 * vo->env * sin(2.0 * p);
                break;
            default: { /* saw through a Chamberlin state-variable low-pass swept by y */
                double raw = 2.0 * vo->phase - 1.0;
                double cutoff = 150.0 * pow(40.0, norm_y(l)); /* 150 Hz .. 6 kHz */
                double f = 2.0 * sin(M_PI * fmin(cutoff, SAMPLE_RATE / 6.0) / SAMPLE_RATE);
                double q = 0.45;
                vo->low += f * vo->band;
                double high = raw - vo->low - q * vo->band;
                vo->band += f * high;
                s = vo->low;
                break;
            }
            }
            double a = s * vo->env * vo->amp;
            left += a * (1.0 - vo->pan);
            right += a * vo->pan;
            vo->phase += vo->freq / SAMPLE_RATE;
            if (vo->phase >= 1.0) vo->phase -= 1.0;
            vo->env *= vo->decay;
            if (vo->env < 0.0005) vo->active = 0;
        }
        out[2 * i] = (float)tanh(left * 0.35);
        out[2 * i + 1] = (float)tanh(right * 0.35);
    }
}

/* ---------- drawing ---------- */

typedef struct { float x, y, z; } P3;

static void project(P3 p, double view, int *sx, int *sy) {
    double c = cos(view), s = sin(view);
    double rx = p.x * c - p.y * s;
    *sx = (int)(SCREEN_W / 2 + rx * 11.0);
    *sy = (int)(620 - (p.z - 5.0) * 10.0);
}

static void draw_trail(SDL_Renderer *r, const P3 *trail, int head, int count, double view,
                       Uint8 cr, Uint8 cg, Uint8 cb) {
    int px = 0, py = 0;
    for (int i = 0; i < count; i++) {
        int idx = (head - count + i + TRAIL) % TRAIL, sx, sy;
        project(trail[idx], view, &sx, &sy);
        if (i > 0) {
            Uint8 alpha = (Uint8)(20 + 235 * i / count);
            SDL_SetRenderDrawColor(r, cr, cg, cb, alpha);
            SDL_RenderDrawLine(r, px, py, sx, sy);
        }
        px = sx; py = sy;
    }
    if (count > 0) {
        SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
        SDL_Rect dot = {px - 4, py - 4, 9, 9};
        SDL_RenderFillRect(r, &dot);
    }
}

static TTF_Font *open_font(int size) {
    const char *paths[] = {"fonts/DejaVuSansMono.ttf", "/usr/share/fonts/truetype/dejavu/DejaVuSansMono.ttf"};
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

/* ---------- main ---------- */

enum { BTN_A = 1, BTN_B = 0, BTN_X = 3, BTN_Y = 2, BTN_L = 4, BTN_R = 5,
       BTN_SELECT = 6, BTN_START = 7, BTN_MENU = 8 }; /* A/B/X/Y from the Brick Pro setup */
enum { ACT_NONE, ACT_SOUND, ACT_TWIN, ACT_SCALE, ACT_FLAP, ACT_SLOWER, ACT_FASTER,
       ACT_RHO_UP, ACT_RHO_DOWN, ACT_SPEED_UP, ACT_SPEED_DOWN };

static void apply(Engine *e, int act) {
    switch (act) {
    case ACT_SOUND: e->sound = (e->sound + 1) % SOUND_COUNT; break;
    case ACT_TWIN:
        e->twin = !e->twin;
        if (e->twin) { e->bf[1] = e->bf[0]; e->bf[1].x += 1e-5; } /* the flap of a wing */
        break;
    case ACT_SCALE: e->scale = (e->scale + 1) % SCALE_COUNT; break;
    case ACT_FLAP: e->bf[0].x += 1e-3; break;
    case ACT_SLOWER: e->bpm = fmax(60.0, e->bpm - 4.0); break;
    case ACT_FASTER: e->bpm = fmin(200.0, e->bpm + 4.0); break;
    case ACT_RHO_UP: e->rho = fmin(45.0, e->rho + 1.0); break;
    case ACT_RHO_DOWN: e->rho = fmax(10.0, e->rho - 1.0); break;
    case ACT_SPEED_UP: e->speed = fmin(3.0, e->speed + 0.1); break;
    case ACT_SPEED_DOWN: e->speed = fmax(0.1, e->speed - 0.1); break;
    default: break;
    }
}

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    printf("video %s, audio %s, joysticks %d\n", SDL_GetCurrentVideoDriver(),
           SDL_GetCurrentAudioDriver(), SDL_NumJoysticks());
    SDL_Window *win = SDL_CreateWindow("Butterfly", 0, 0, SCREEN_W, SCREEN_H, SDL_WINDOW_FULLSCREEN);
    if (!win) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, SCREEN_W, SCREEN_H);
    SDL_SetRenderDrawBlendMode(ren, SDL_BLENDMODE_BLEND);
    SDL_Joystick *joy = SDL_NumJoysticks() > 0 ? SDL_JoystickOpen(0) : NULL;
    TTF_Init();
    TTF_Font *font = open_font(24), *big = open_font(44);

    SDL_AudioSpec want = {0}, have;
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 256;
    want.callback = audio_cb;
    want.userdata = &eng;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!dev) { fprintf(stderr, "audio: %s\n", SDL_GetError()); return 1; }
    if (have.format != AUDIO_F32SYS || have.channels != 2 || have.freq != SAMPLE_RATE) {
        fprintf(stderr, "audio: unexpected format (%d Hz)\n", have.freq);
        return 1;
    }
    SDL_PauseAudioDevice(dev, 0);

    static P3 trail[2][TRAIL];
    int head = 0, count = 0, last_button = -1, select_down = 0, start_down = 0, menu_down = 0;
    int running = 1;
    Uint32 quit_since = 0, start = SDL_GetTicks();

    while (running) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            int act = ACT_NONE;
            if (ev.type == SDL_QUIT) running = 0;
            else if (ev.type == SDL_JOYBUTTONDOWN || ev.type == SDL_JOYBUTTONUP) {
                int down = ev.type == SDL_JOYBUTTONDOWN, b = ev.jbutton.button;
                if (b == BTN_SELECT) select_down = down;
                if (b == BTN_START) start_down = down;
                if (b == BTN_MENU) menu_down = down;
                if (down) {
                    last_button = b;
                    act = b == BTN_A ? ACT_SOUND : b == BTN_B ? ACT_TWIN : b == BTN_X ? ACT_SCALE
                        : b == BTN_Y ? ACT_FLAP : b == BTN_L ? ACT_SLOWER : b == BTN_R ? ACT_FASTER
                        : ACT_NONE;
                }
            } else if (ev.type == SDL_JOYHATMOTION) {
                Uint8 h = ev.jhat.value;
                act = h & SDL_HAT_UP ? ACT_RHO_UP : h & SDL_HAT_DOWN ? ACT_RHO_DOWN
                    : h & SDL_HAT_RIGHT ? ACT_SPEED_UP : h & SDL_HAT_LEFT ? ACT_SPEED_DOWN : ACT_NONE;
            } else if (ev.type == SDL_KEYDOWN) {
                switch (ev.key.keysym.sym) {
                case SDLK_ESCAPE: running = 0; break;
                case SDLK_UP: act = ACT_RHO_UP; break;
                case SDLK_DOWN: act = ACT_RHO_DOWN; break;
                case SDLK_RIGHT: act = ACT_SPEED_UP; break;
                case SDLK_LEFT: act = ACT_SPEED_DOWN; break;
                case SDLK_q: act = ACT_SLOWER; break;
                case SDLK_w: act = ACT_FASTER; break;
                case SDLK_z: act = ACT_SOUND; break;
                case SDLK_x: act = ACT_TWIN; break;
                case SDLK_a: act = ACT_SCALE; break;
                case SDLK_s: act = ACT_FLAP; break;
                default: break;
                }
            }
            if (act != ACT_NONE) {
                SDL_LockAudioDevice(dev);
                apply(&eng, act);
                SDL_UnlockAudioDevice(dev);
                if (act == ACT_TWIN) { /* restart the twin's trail from the shared point */
                    for (int i = 0; i < TRAIL; i++) trail[1][i] = trail[0][i];
                }
            }
        }

        if ((select_down && start_down) || menu_down) {
            if (!quit_since) quit_since = SDL_GetTicks();
            else if (SDL_GetTicks() - quit_since > 1000) running = 0;
        } else {
            quit_since = 0;
        }

        SDL_LockAudioDevice(dev);
        Engine snap = eng;
        SDL_UnlockAudioDevice(dev);
        for (int b = 0; b < 2; b++)
            trail[b][head] = (P3){(float)snap.bf[b].x, (float)snap.bf[b].y, (float)snap.bf[b].z};
        head = (head + 1) % TRAIL;
        if (count < TRAIL) count++;

        double view = (SDL_GetTicks() - start) / 1000.0 * 0.15;
        SDL_SetRenderDrawColor(ren, 8, 10, 16, 255);
        SDL_RenderClear(ren);
        draw_trail(ren, trail[0], head, count, view, 90, 230, 170);
        if (snap.twin) draw_trail(ren, trail[1], head, count, view, 250, 150, 90);

        SDL_Color white = {230, 232, 240, 255}, dim = {130, 136, 150, 255};
        char line[160];
        draw_text(ren, big, 24, 16, white, "Butterfly");
        snprintf(line, sizeof line, "chaos (rho) %.0f %s   speed %.1f   tempo %.0f",
                 snap.rho, snap.rho < RHO_CRITICAL ? "settles" : "chaotic", snap.speed, snap.bpm);
        draw_text(ren, font, 24, 72, white, line);
        snprintf(line, sizeof line, "%s  /  %s", SCALES[snap.scale].name, SOUND_NAMES[snap.sound]);
        draw_text(ren, font, 24, 102, white, line);
        if (snap.twin) {
            double d = sqrt(pow(snap.bf[0].x - snap.bf[1].x, 2) + pow(snap.bf[0].y - snap.bf[1].y, 2)
                            + pow(snap.bf[0].z - snap.bf[1].z, 2));
            snprintf(line, sizeof line, "twin distance %.6f", d);
            draw_text(ren, font, 24, 132, (SDL_Color){250, 150, 90, 255}, line);
        }
        draw_text(ren, font, 24, 700, dim, "pad chaos/speed  L/R tempo  A sound  B twin  X scale  Y flap");
        snprintf(line, sizeof line, "last button #%d   hold SELECT+START to quit", last_button);
        draw_text(ren, font, 24, 732, dim, line);
        SDL_RenderPresent(ren);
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
