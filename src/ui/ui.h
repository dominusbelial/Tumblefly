// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_UI_H
#define BRICKSYNTH_UI_H
#include "../platform/queue.h"
#include <SDL2/SDL.h>

enum { UP, DOWN, LEFT, RIGHT, EDIT, CLEAR, AUDITION, HELP, NAV, START, MENU, L, R, ACTIONS };
enum { SONG, CHAIN, PHRASE, PATCH, MATRIX, SOURCE, BUS, EXPORT, SCREENS, TRAIL=1024 };
enum { HOME, SOUND, SIMPLE_SONG, SIMPLE_PAGES };
enum { PRESET, LEVEL_ROW, TONE_ROW, SPACE, ECHO, EXTRA };
enum { TEMPO_ROW, KEY_ROW, SCALE_ROW, CHOOSE, SAVE_ROW, TARGET_TIME, SONG_ROWS };
enum { CLOSED, PAGES, LOAD_SLOT, SAVE_SLOT, CONFIRM_NEW, CONFIRM_LOAD, CONFIRM_SAVE };
enum { LOAD_SONG, SAVE_SONG, NEW_SONG, EXPORT_WAV, MODE, SETUP, QUIT, MENU_ITEMS };
enum { HOLD_MS=200 };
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
    bool simple, setup, effect[2];
    int page, sound_row, song_row, time_unit, choice, save_slot;
    int menu, item, division, filter;
    Uint32 shoulder[2], menu_since;
    float meter[TRACKS];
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
void ui_cancel_input(UI *u);
int menu_pages(const UI *u);
void simple_new(Song *s);
void simple_randomise(UI *u);
int simple_patch(const Song *s, int t);
const char *preset_name(const Instrument *inst);
int sound_field(int type, int row);
bool simple_change(UI *u, int delta);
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
