// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_UI_H
#define TUMBLEFLY_UI_H
#include "../platform/devices.h"
#include <SDL2/SDL.h>

enum { UP, DOWN, LEFT, RIGHT, EDIT, CLEAR, AUDITION, HELP, NAV, START, MENU, L, R, ACTIONS };
enum { SONG, CHAIN, PHRASE, PATCH, MATRIX, SOURCE, BUS, EXPORT, SCREENS, TRAIL=1024 };
enum { HOME, SOUND, SIMPLE_SONG, SIMPLE_PAGES };
enum { RANDOMISE=SIMPLE_PAGES, REMOVE_TRACK, SIMPLE_ITEMS };
enum { TRACK_ROW=1 };
enum { MOTION_FILE=17, TOOLS_FILE, SOUNDS_FILE, NEW_FILE };
enum { CATEGORY, PRESET, LEVEL_ROW, TONE_ROW, SPACE, ECHO, EXTRA };
enum { TEMPO_ROW, KEY_ROW, SCALE_ROW, CHOOSE, SAVE_ROW, TARGET_TIME, SONG_ROWS };
enum { CLOSED, PAGES, LOAD_SLOT, SAVE_SLOT, CONFIRM_NEW, CONFIRM_LOAD, CONFIRM_SAVE, CONFIRM_REMOVE };
enum { REC_JAM, INPUT_PAGE, KEYS_MODE, NOTE_RECORD, UNDO_TAKE, LOAD_SONG, SAVE_SONG, NEW_SONG, EXPORT_WAV, MODE, SETUP, QUIT, MENU_ITEMS };
enum { DEVICE, MONITOR, MON_GAIN, CHANNEL_MODE, INPUT_GAIN, AUTO_LEVEL, MIC_DUCK,
       START_LEVEL, COUNT_IN, LIMIT, CHANNEL, QUANTISE, NOTE_BARS, INPUT_ROWS };
enum { TRIM_START, TRIM_END, NORMALISE, SLICE_MODE, SLICE_COUNT, APPLY, EDIT_ROWS };
typedef struct {
    int gain, channel, grid, beats, threshold, seconds, bars, preview;
    int mode, db, duck;
    char device[256];
} Preferences;
typedef struct {
    SDL_AudioDeviceID device;
    bool builtin, monitor, edit, normalise, transient, leveling;
    int devices, index, row, edit_row, target, slot, start, end, slices, count, cuts[PADS+1];
    float meter[2];
    Uint32 clip_until;
    int wave[480];
    char name[256];
} Sampler;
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
    SDL_Thread *writer;
    MidiDevice midi;
    Preferences prefs;
    Sampler sampler;
    char midi_name[48];
    Undo undo;
    bool input_page, keys, notes;
    int octave, armed_track;
    bool simple, setup, effect[2], add_tile;
    bool picker, pick_tap;
    int pick;
    int page, sound_row, song_row, time_unit, choice, save_slot;
    int menu, item, division, filter;
    Uint32 shoulder[2], menu_since;
    float meter[TRACKS], p95;
    int bars, sweep, mute, solo, last_slot, last_patch;
    int16_t *capture;
    bool writing, layer, consumed[ACTIONS], help_fx;
    int screen, cursor[SCREENS], track, column, file;
    int lane, mod_column, length, rec_row, rec_track;
    unsigned take_id;
    bool recording, patch_source, drawing;
    int cell_x, cell_y;
    Snapshot live;
    Lorenz trail[TRACKS][2][TRAIL];
    int head[TRACKS], count[TRACKS];
    int button, hat, preview_track;
    bool help, playing, looping, quit, unmapped, held[ACTIONS];
    Uint32 exit_since, repeat, message_until;
    char message[96];
} UI;

extern const int pick_order[SOURCES+1];
bool picker_remove(const UI *u);
void settings_load(UI *u);
void settings_save(UI *u);
void ui_jam(UI *u);
void ui_devices(UI *u);
void ui_scan(UI *u, int delta);
void ui_record_jobs(UI *u);
void ui_record_finish(UI *u);
const char *monitor_warning(const Sampler *a);
void sampler_jobs(UI *u);
void sampler_disconnect(UI *u);
void ui_input_action(UI *u, int action);
void ui_notes(UI *u);
void ui_undo(UI *u);
void ui_route(UI *u);
void ui_pad(UI *u, int action, bool down);
int free_patch(const Song *s);
Instrument *simple_editable(UI *u, int t, bool fresh);
void ui_init(UI *u, Queue *q, Bank *bank, const Song *song);
void ui_cancel_input(UI *u);
int menu_pages(const UI *u);
void simple_new(Song *s);
int simple_tiles(const Song *s, int tiles[TRACKS]);
void simple_add(UI *u);
void simple_randomise(UI *u);
int simple_patch(const Song *s, int t);
const char *preset_name(const Instrument *inst);
static inline int ring_offset(const int *p) { return (p[SELECT_RING]-1)*RING_FIELDS; }
static inline int ring_field(int field) {
    return field>=R_STEPS ? R_STEPS+(field-R_STEPS)%RING_FIELDS : field;
}
void ring_preset(int *p);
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
void ui_prepare_picker(SDL_Renderer *r);
void ui_draw(const UI *u, SDL_Renderer *r, unsigned position);
int patch_field(int type, int row);
int patch_rows(int type);
int source_rows(int type);
int source_field(const UI *u, int y);
int selected_chain(const UI *u);
int selected_phrase(const UI *u);
const Step *selected_step(const UI *u);
int selected_instrument(const UI *u);
/* Draw capitals, digits and a little punctuation with the built-in bitmap font. */
void draw_text(SDL_Renderer *r, int x, int y, int scale, int rgb, const char *s);
#endif
