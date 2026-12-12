// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_UI_H
#define BRICKSYNTH_UI_H
#include "../platform/queue.h"
#include <SDL2/SDL.h>

enum { UP, DOWN, LEFT, RIGHT, EDIT, CLEAR, AUDITION, HELP, NAV, START, MENU, ACTIONS };
enum { SONG, CHAIN, PHRASE, PATCH, MATRIX, SOURCE, BUS, EXPORT, SCREENS, TRAIL=1024 };
enum { SEND_DELAY=BUS_FIELDS, SEND_ROOM, TAPE_LENGTH, BUS_ROWS };
typedef struct {
    SDL_Thread *thread;
    Engine *engine;
    Plan plan;
    char path[64];
    atomic_int progress;
    bool pending;
} ExportJob;
typedef struct {
    Song song;
    Queue *queue;
    Bank *bank;
    ExportJob job;
    int bars, sweep, mute, solo, last_slot, last_patch;
    int16_t *capture;
    bool writing, layer, consumed[ACTIONS], help_fx;
    int screen, cursor[SCREENS], track, column, file;
    int lane, mod_column, length, rec_row, rec_track;
    unsigned take_id;
    bool recording, patch_source;
    Snapshot live;
    Lorenz trail[TRACKS][2][TRAIL];
    int head[TRACKS], count[TRACKS];
    int button, hat, preview_track;
    bool help, playing, looping, quit, unmapped, held[ACTIONS];
    Uint32 exit_since, repeat, message_until;
    char message[96];
} UI;

void ui_init(UI *u, Queue *q, Bank *bank, const Song *song);
void ui_message(UI *u, const char *msg);
bool ui_room(UI *u);
void ui_export(UI *u);
void ui_tape(UI *u);
void ui_jobs(UI *u);
void ui_finish(UI *u);
void ui_sweep(UI *u, int value);
void ui_action(UI *u, int action, bool down);
void ui_receive(UI *u);
void ui_update(UI *u);
void ui_draw(const UI *u, SDL_Renderer *r, unsigned position);
int source_field(const UI *u, int y);
int selected_chain(const UI *u);
int selected_phrase(const UI *u);
const Step *selected_step(const UI *u);
int selected_instrument(const UI *u);
/* Draw capitals, digits and a little punctuation with the built-in bitmap font. */
void draw_text(SDL_Renderer *r, int x, int y, int scale, int rgb, const char *s);
#endif
