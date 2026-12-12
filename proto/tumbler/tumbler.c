/*
 * SPDX-License-Identifier: GPL-3.0-or-later
 * Tumbler: physics sequencer prototype for the TrimUI Brick Pro.
 *
 * Balls fall inside a rotating polygon under gravity. Each wall is a note of the
 * chosen scale; when a ball hits a wall hard enough, that note plays, louder for
 * harder hits. Standalone prototype; the idea is meant to become a screen of the
 * main tracker later.
 *
 * Controls (joystick indices are provisional, the screen shows raw button numbers):
 *   A add ball, B remove ball, X next scale, Y next sound,
 *   d-pad left/right spin speed, up/down gravity, L/R shoulder fewer/more sides,
 *   hold SELECT+START (or MENU) for one second to quit.
 * Keyboard (desktop): Z/X add/remove, A/S scale/sound, arrows, Q/W sides, Esc quits.
 */
#include <SDL2/SDL.h>
#include <SDL2/SDL_ttf.h>
#include <math.h>
#include <stdio.h>
#include <string.h>

#define SAMPLE_RATE 48000
#define SCREEN_W 1024
#define SCREEN_H 768
#define MAX_BALLS 12
#define MAX_SIDES 8
#define MIN_SIDES 3
#define MAX_VOICES 24
#define BALL_R 14.0
#define PHYS_DT (1.0 / 480.0)

/* ---------- audio ---------- */

enum { SOUND_PLUCK, SOUND_BELL, SOUND_CHIP, SOUND_COUNT };
static const char *SOUND_NAMES[SOUND_COUNT] = {"pluck", "FM bell", "chip"};

typedef struct {
    int active, kind;
    double freq, amp, env, decay, phase, mod_phase;
    unsigned int age;
} Voice;

static Voice voices[MAX_VOICES];
static unsigned int voice_clock;

static void note_on(int kind, double freq, double amp) {
    /* Take a free voice, else steal the oldest. Called with the audio device locked. */
    int pick = 0;
    unsigned int oldest = 0xffffffffu;
    for (int i = 0; i < MAX_VOICES; i++) {
        if (!voices[i].active) { pick = i; break; }
        if (voices[i].age < oldest) { oldest = voices[i].age; pick = i; }
    }
    double tau = kind == SOUND_BELL ? 1.4 : kind == SOUND_CHIP ? 0.25 : 0.7;
    voices[pick] = (Voice){
        .active = 1, .kind = kind, .freq = freq, .amp = amp, .env = 1.0,
        .decay = exp(-1.0 / (tau * SAMPLE_RATE)), .age = ++voice_clock,
    };
}

static void audio_cb(void *ud, Uint8 *stream, int len) {
    (void)ud;
    float *out = (float *)stream;
    int frames = len / (int)(2 * sizeof(float));
    for (int i = 0; i < frames; i++) {
        double mix = 0.0;
        for (int v = 0; v < MAX_VOICES; v++) {
            Voice *vo = &voices[v];
            if (!vo->active) continue;
            double p = 2.0 * M_PI * vo->phase, s;
            switch (vo->kind) {
            case SOUND_BELL:
                s = sin(p + 2.5 * vo->env * sin(2.0 * M_PI * vo->mod_phase));
                vo->mod_phase += vo->freq * 3.5 / SAMPLE_RATE;
                if (vo->mod_phase >= 1.0) vo->mod_phase -= 1.0;
                break;
            case SOUND_CHIP:
                s = vo->phase < 0.5 ? 0.6 : -0.6;
                break;
            default: /* pluck: the overtone fades faster than the fundamental */
                s = sin(p) + 0.35 * vo->env * sin(2.0 * p) + 0.15 * vo->env * vo->env * sin(3.0 * p);
                break;
            }
            mix += s * vo->env * vo->amp;
            vo->phase += vo->freq / SAMPLE_RATE;
            if (vo->phase >= 1.0) vo->phase -= 1.0;
            vo->env *= vo->decay;
            if (vo->env < 0.0005) vo->active = 0;
        }
        float o = (float)tanh(mix * 0.22); /* soft clip so many hits never wrap */
        out[2 * i] = o;
        out[2 * i + 1] = o;
    }
}

/* ---------- music ---------- */

typedef struct { const char *name; int n; int steps[8]; } Scale;
static const Scale SCALES[] = {
    {"minor pentatonic", 5, {0, 3, 5, 7, 10}},
    {"major pentatonic", 5, {0, 2, 4, 7, 9}},
    {"dorian", 7, {0, 2, 3, 5, 7, 9, 10}},
    {"lydian", 7, {0, 2, 4, 6, 7, 9, 11}},
    {"hirajoshi", 5, {0, 2, 3, 7, 8}},
    {"whole tone", 6, {0, 2, 4, 6, 8, 10}},
};
#define SCALE_COUNT (int)(sizeof SCALES / sizeof SCALES[0])
#define ROOT_MIDI 57 /* A3 */

static double wall_freq(int scale, int wall, int ball) {
    const Scale *s = &SCALES[scale];
    int midi = ROOT_MIDI + 12 * (wall / s->n) + s->steps[wall % s->n] + 12 * (ball % 2);
    return 440.0 * pow(2.0, (midi - 69) / 12.0);
}

/* ---------- physics ---------- */

typedef struct { double x, y, vx, vy; double cooldown[MAX_SIDES]; } Ball;

typedef struct {
    double cx, cy, radius, angle, spin, gravity;
    int sides;
    Ball balls[MAX_BALLS];
    int nballs;
    double flash[MAX_SIDES];
    unsigned int rng;
} World;

static double frand(World *w) {
    w->rng ^= w->rng << 13; w->rng ^= w->rng >> 17; w->rng ^= w->rng << 5;
    return (double)(w->rng & 0xffffff) / 16777216.0;
}

static void vertex(const World *w, int i, double *x, double *y) {
    double a = w->angle + 2.0 * M_PI * i / w->sides - M_PI / 2.0;
    *x = w->cx + w->radius * cos(a);
    *y = w->cy + w->radius * sin(a);
}

static void add_ball(World *w) {
    if (w->nballs >= MAX_BALLS) return;
    Ball *b = &w->balls[w->nballs++];
    memset(b, 0, sizeof *b);
    b->x = w->cx + (frand(w) - 0.5) * 80.0;
    b->y = w->cy - w->radius * 0.4;
    b->vx = (frand(w) - 0.5) * 300.0;
    b->vy = -100.0 * frand(w);
}

typedef void (*HitFn)(int wall, int ball, double strength, void *ctx);

static void step(World *w, double dt, HitFn on_hit, void *ctx) {
    w->angle += w->spin * dt;
    for (int i = 0; i < MAX_SIDES; i++) w->flash[i] = fmax(0.0, w->flash[i] - dt * 3.0);

    for (int k = 0; k < w->nballs; k++) {
        Ball *b = &w->balls[k];
        b->vy += w->gravity * dt;
        b->x += b->vx * dt;
        b->y += b->vy * dt;
        for (int i = 0; i < MAX_SIDES; i++) b->cooldown[i] = fmax(0.0, b->cooldown[i] - dt);

        for (int i = 0; i < w->sides; i++) {
            double ax, ay, bx, by;
            vertex(w, i, &ax, &ay);
            vertex(w, (i + 1) % w->sides, &bx, &by);
            double ex = bx - ax, ey = by - ay, el = hypot(ex, ey);
            double nx = -ey / el, ny = ex / el; /* unit normal, flipped to point inward */
            if (nx * (w->cx - ax) + ny * (w->cy - ay) < 0) { nx = -nx; ny = -ny; }
            double d = (b->x - ax) * nx + (b->y - ay) * ny;
            if (d >= BALL_R) continue;

            /* The wall moves with the rotation: v_wall = spin x (contact - centre). */
            double px = b->x - nx * d, py = b->y - ny * d;
            double wvx = -w->spin * (py - w->cy), wvy = w->spin * (px - w->cx);
            double rvx = b->vx - wvx, rvy = b->vy - wvy;
            double vn = rvx * nx + rvy * ny;
            if (vn < 0) {
                const double restitution = 0.82, friction = 0.97;
                double tx = rvx - vn * nx, ty = rvy - vn * ny;
                rvx = tx * friction - restitution * vn * nx;
                rvy = ty * friction - restitution * vn * ny;
                b->vx = rvx + wvx;
                b->vy = rvy + wvy;
                if (-vn > 70.0 && b->cooldown[i] <= 0.0) {
                    double strength = fmin(1.0, fmax(0.12, -vn / 1100.0));
                    on_hit(i, k, strength, ctx);
                    b->cooldown[i] = 0.06;
                    w->flash[i] = 1.0;
                }
            }
            b->x += (BALL_R - d) * nx;
            b->y += (BALL_R - d) * ny;
        }
    }

    /* Ball-ball: equal masses, push apart and swap the normal velocity component. */
    for (int a = 0; a < w->nballs; a++) {
        for (int c = a + 1; c < w->nballs; c++) {
            Ball *p = &w->balls[a], *q = &w->balls[c];
            double dx = q->x - p->x, dy = q->y - p->y, dist = hypot(dx, dy);
            if (dist >= 2.0 * BALL_R || dist < 1e-6) continue;
            double nx = dx / dist, ny = dy / dist, push = (2.0 * BALL_R - dist) / 2.0;
            p->x -= nx * push; p->y -= ny * push;
            q->x += nx * push; q->y += ny * push;
            double rel = (q->vx - p->vx) * nx + (q->vy - p->vy) * ny;
            if (rel < 0) {
                double j = -0.9 * rel;
                p->vx -= j * nx; p->vy -= j * ny;
                q->vx += j * nx; q->vy += j * ny;
            }
        }
    }
}

/* ---------- drawing ---------- */

static void fill_circle(SDL_Renderer *r, int cx, int cy, int rad) {
    for (int dy = -rad; dy <= rad; dy++) {
        int dx = (int)sqrt((double)(rad * rad - dy * dy));
        SDL_RenderDrawLine(r, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

static void thick_line(SDL_Renderer *r, double ax, double ay, double bx, double by, int half) {
    double ex = bx - ax, ey = by - ay, el = hypot(ex, ey);
    double nx = -ey / el, ny = ex / el;
    for (int t = -half; t <= half; t++)
        SDL_RenderDrawLine(r, (int)(ax + nx * t), (int)(ay + ny * t), (int)(bx + nx * t), (int)(by + ny * t));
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

typedef struct { SDL_AudioDeviceID dev; int scale, sound; } HitCtx;

static void play_hit(int wall, int ball, double strength, void *vctx) {
    HitCtx *ctx = vctx;
    SDL_LockAudioDevice(ctx->dev);
    note_on(ctx->sound, wall_freq(ctx->scale, wall, ball), strength);
    SDL_UnlockAudioDevice(ctx->dev);
}

/* Provisional "TRIMUI Player1" indices, same guesses as the hello synth. */
enum { BTN_A = 1, BTN_B = 0, BTN_X = 3, BTN_Y = 2, BTN_L = 4, BTN_R = 5,
       BTN_SELECT = 6, BTN_START = 7, BTN_MENU = 8 }; /* A/B/X/Y from the Brick Pro setup */

int main(void) {
    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_AUDIO | SDL_INIT_JOYSTICK) != 0) {
        fprintf(stderr, "SDL_Init: %s\n", SDL_GetError());
        return 1;
    }
    printf("video %s, audio %s, joysticks %d\n", SDL_GetCurrentVideoDriver(),
           SDL_GetCurrentAudioDriver(), SDL_NumJoysticks());
    SDL_Window *win = SDL_CreateWindow("Tumbler", 0, 0, SCREEN_W, SCREEN_H, SDL_WINDOW_FULLSCREEN);
    if (!win) { fprintf(stderr, "window: %s\n", SDL_GetError()); return 1; }
    SDL_Renderer *ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
    if (!ren) ren = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE);
    if (!ren) { fprintf(stderr, "renderer: %s\n", SDL_GetError()); return 1; }
    SDL_RenderSetLogicalSize(ren, SCREEN_W, SCREEN_H);
    SDL_Joystick *joy = SDL_NumJoysticks() > 0 ? SDL_JoystickOpen(0) : NULL;
    if (joy) printf("joystick: %s, %d buttons, %d hats\n", SDL_JoystickName(joy),
                    SDL_JoystickNumButtons(joy), SDL_JoystickNumHats(joy));
    TTF_Init();
    TTF_Font *font = open_font(24), *big = open_font(44);

    SDL_AudioSpec want = {0}, have;
    want.freq = SAMPLE_RATE;
    want.format = AUDIO_F32SYS;
    want.channels = 2;
    want.samples = 256;
    want.callback = audio_cb;
    SDL_AudioDeviceID dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (!dev) { fprintf(stderr, "audio: %s\n", SDL_GetError()); return 1; }
    if (have.format != AUDIO_F32SYS || have.channels != 2) {
        fprintf(stderr, "audio: unexpected format\n");
        return 1;
    }
    printf("audio: %d Hz, %d samples\n", have.freq, have.samples);
    SDL_PauseAudioDevice(dev, 0);

    World w = {.cx = SCREEN_W / 2.0, .cy = 420.0, .radius = 300.0, .spin = 0.6,
               .gravity = 900.0, .sides = 6, .rng = 0x9e3779b9u};
    add_ball(&w);
    HitCtx ctx = {.dev = dev, .scale = 0, .sound = SOUND_PLUCK};

    int running = 1, last_button = -1, select_down = 0, start_down = 0, menu_down = 0;
    Uint32 quit_since = 0;
    Uint64 prev = SDL_GetPerformanceCounter();
    double acc = 0.0;

    while (running) {
        SDL_Event e;
        while (SDL_PollEvent(&e)) {
            int action = -1; /* 0 add,1 remove,2 scale,3 sound,4 sides-,5 sides+ */
            if (e.type == SDL_QUIT) running = 0;
            else if (e.type == SDL_JOYBUTTONDOWN || e.type == SDL_JOYBUTTONUP) {
                int down = e.type == SDL_JOYBUTTONDOWN, b = e.jbutton.button;
                if (b == BTN_SELECT) select_down = down;
                if (b == BTN_START) start_down = down;
                if (b == BTN_MENU) menu_down = down;
                if (down) {
                    last_button = b;
                    action = b == BTN_A ? 0 : b == BTN_B ? 1 : b == BTN_X ? 2 : b == BTN_Y ? 3
                           : b == BTN_L ? 4 : b == BTN_R ? 5 : -1;
                }
            } else if (e.type == SDL_JOYHATMOTION) {
                Uint8 h = e.jhat.value;
                if (h & SDL_HAT_RIGHT) w.spin = fmin(4.0, w.spin + 0.2);
                if (h & SDL_HAT_LEFT) w.spin = fmax(-4.0, w.spin - 0.2);
                if (h & SDL_HAT_UP) w.gravity = fmin(2500.0, w.gravity + 150.0);
                if (h & SDL_HAT_DOWN) w.gravity = fmax(0.0, w.gravity - 150.0);
            } else if (e.type == SDL_KEYDOWN) {
                switch (e.key.keysym.sym) {
                case SDLK_ESCAPE: running = 0; break;
                case SDLK_z: action = 0; break;
                case SDLK_x: action = 1; break;
                case SDLK_a: action = 2; break;
                case SDLK_s: action = 3; break;
                case SDLK_q: action = 4; break;
                case SDLK_w: action = 5; break;
                case SDLK_RIGHT: w.spin = fmin(4.0, w.spin + 0.2); break;
                case SDLK_LEFT: w.spin = fmax(-4.0, w.spin - 0.2); break;
                case SDLK_UP: w.gravity = fmin(2500.0, w.gravity + 150.0); break;
                case SDLK_DOWN: w.gravity = fmax(0.0, w.gravity - 150.0); break;
                default: break;
                }
            }
            switch (action) {
            case 0: add_ball(&w); break;
            case 1: if (w.nballs > 0) w.nballs--; break;
            case 2: ctx.scale = (ctx.scale + 1) % SCALE_COUNT; break;
            case 3: ctx.sound = (ctx.sound + 1) % SOUND_COUNT; break;
            case 4: if (w.sides > MIN_SIDES) w.sides--; break;
            case 5: if (w.sides < MAX_SIDES) w.sides++; break;
            default: break;
            }
        }

        if ((select_down && start_down) || menu_down) {
            if (!quit_since) quit_since = SDL_GetTicks();
            else if (SDL_GetTicks() - quit_since > 1000) running = 0;
        } else {
            quit_since = 0;
        }

        Uint64 now = SDL_GetPerformanceCounter();
        acc += (double)(now - prev) / (double)SDL_GetPerformanceFrequency();
        prev = now;
        if (acc > 0.1) acc = 0.1; /* after a stall, don't try to catch up */
        while (acc >= PHYS_DT) { step(&w, PHYS_DT, play_hit, &ctx); acc -= PHYS_DT; }

        SDL_SetRenderDrawColor(ren, 10, 12, 18, 255);
        SDL_RenderClear(ren);

        for (int i = 0; i < w.sides; i++) {
            double ax, ay, bx, by;
            vertex(&w, i, &ax, &ay);
            vertex(&w, (i + 1) % w.sides, &bx, &by);
            double f = w.flash[i];
            SDL_SetRenderDrawColor(ren, (Uint8)(70 + 185 * f), (Uint8)(80 + 120 * f), (Uint8)(110 - 40 * f), 255);
            thick_line(ren, ax, ay, bx, by, 2 + (int)(4 * f));
        }
        for (int k = 0; k < w.nballs; k++) {
            if (k % 2) SDL_SetRenderDrawColor(ren, 120, 200, 255, 255);
            else SDL_SetRenderDrawColor(ren, 90, 230, 160, 255);
            fill_circle(ren, (int)w.balls[k].x, (int)w.balls[k].y, (int)BALL_R);
        }

        SDL_Color white = {230, 232, 240, 255}, dim = {130, 136, 150, 255};
        char line[160];
        draw_text(ren, big, 24, 16, white, "Tumbler");
        snprintf(line, sizeof line, "%d sides  %d balls  spin %+.1f  gravity %.0f",
                 w.sides, w.nballs, w.spin, w.gravity);
        draw_text(ren, font, 24, 72, white, line);
        snprintf(line, sizeof line, "%s  /  %s", SCALES[ctx.scale].name, SOUND_NAMES[ctx.sound]);
        draw_text(ren, font, 24, 102, white, line);
        draw_text(ren, font, 24, 700, dim, "A add  B remove  X scale  Y sound  L/R sides  pad spin/gravity");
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
