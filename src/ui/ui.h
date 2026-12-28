// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_UI_H
#define TUMBLEFLY_UI_H
#include "../platform/devices.h"
#include "my_sounds.h"
#include "transfer.h"
#include "view.h"
#include "../engine/usb.h"
#include <SDL2/SDL.h>

enum { UP, DOWN, LEFT, RIGHT, EDIT, CLEAR, AUDITION, HELP, NAV, START, MENU, L, R, ACTIONS };
enum { HOME, SOUND, SOURCE, SAMPLE_PAGE, SONG, ARRANGE, SEQUENCE, CHAIN, PHRASE, MATRIX, BUS, VIEW,
       TABS, EXPORT=TABS, SCREENS, TRAIL=1024 };
enum { UI_AUTO, UI_NORMAL, UI_SMALL, UI_SCALES };
#ifdef UI_BOUNDS
void ui_bounds(SDL_Renderer *r, int x, int y, int width, int height, const char *label);
void ui_layer(SDL_Renderer *r, bool small);
void ui_check_rect(SDL_Renderer *r, int y, int height);
#endif
extern const char *const scale_label[UI_SCALES];
enum { TRACK_ROW=1, SOURCE_SCALE_ROW=5 };
enum { NO_PICKER, SOURCE_PICKER, SCALE_PICKER, TUNING_PICKER, FX_PICKER, MIDI_EDITOR, PORT_PICKER, CHANNEL_PICKER, PROGRAM_PICKER, MIDI_HELP, SAMPLE_PICKER, LENGTH_PICKER, SLICE_PICKER, CHORD_EDITOR, CHORD_PICKER, PROGRESSION_PICKER, RHYTHM_EDITOR, METER_PICKER, CLICK_EDITOR,
       SCENE_PICKER, TRANSITION_PICKER, KEY_SCALE_PICKER, LIVE_SCENE, STICK_EDITOR, STICK_HELP, STICK_SETUP,
       SETUP_PICKER, BUTTON_CONFIRM, PRESET_PICKER, ENGINE_PICKER, MODEL_PICKER, TONE_EDITOR,
       SAVE_SOUND, RENAME_SOUND, DELETE_SOUND,
       ARPEG_EDITOR, ARPEG_MODE_PICKER, ARPEG_RATE_PICKER, ARPEG_HELP,
       STEP_EDITOR, CONDITION_PICKER, STEP_HELP, STRUM_EDITOR, STRUM_HELP, VARY_PICKER, VARY_HELP, EXPORT_PICKER, EXPORT_NAME };
enum { USB_PRESET, USB_NAME, USB_BPM, USB_KEY, USB_STEMS, USB_ROWS };
enum { STEP_HITS, STEP_RAMP, STEP_CONDITION, STEP_A, STEP_B, STEP_LANE, STEP_PATTERN, STEP_STRUM, STEP_ROWS };
enum { A_MODE, A_INPUT, A_RATE, A_OCTAVES, A_GATE, A_LATCH, A_RETRIGGER, A_ACCENT, A_ROWS };
enum { SETUP_BUTTONS, SETUP_STICKS, SETUP_BACK };
enum { ST_MODE, ST_CC, ST_POINT, ST_X, ST_Y, ST_ECHO, ST_ROOM, ST_DEST, ST_LATCH, ST_ROWS };
enum { ST_AXES=32 };
typedef struct {
    bool tracking;
    float angle, remainder;
} Encoder;
typedef struct {
    // Signed one-based raw axes. Positive motion means right or up.
    int map[4], click[2], raw[ST_AXES], rest[ST_AXES], learn[6], step;
    bool mapped, available, seen, waiting, blocked[2];
    int axis[4], centre[4], direction, repeat, combo, point, take;
    bool turning, sync;
    float virtual[4], smooth[4];
    unsigned word[TRACKS];
    int last_axis, linger;
    unsigned gesture;
    Encoder knob;
    Uint32 last, fraction;
} Sticks;
enum { MIDI_MODE_ROW, MIDI_DEVICE_ROW, MIDI_CHANNEL_ROW, MIDI_PROGRAM_ROW,
       MIDI_DELAY_ROW, MIDI_CLOCK_ROW, MIDI_THRU_ROW, MIDI_ROWS };
enum { TIMELINE, PART_ROW, DURATION_ROW, EXIT_ROW, FADE_ROW, RAMP_ROW, LIFT_ROW, ROOT_ROW,
       MODE_ROW, SOUNDS_ROW, END_ROW, START_ROW, CLEAR_ROW, ARRANGE_ROWS };
enum { METER_ROW, GROUP_ROW, SWING_ROW, GRID_ROW, DOWNBEAT_ROW, BACKBEAT_ROW, OFFBEAT_ROW,
       CLICK_ROW, RATE_ROW, OVERRIDE_ROW, TIMING_ROW, VELOCITY_ROW, RHYTHM_ROWS };
enum { CLICK_ON, CLICK_LEVEL, CLICK_SOUND, CLICK_COUNT, CLICK_PRACTICE, CLICK_RECORD, CLICK_ROWS };
enum { SCALE_GROUPS=6 };
typedef struct { int count, id[5]; } ScaleGroup;
extern const ScaleGroup scale_groups[SCALE_GROUPS];
enum { TUTORIAL_FILE=17, TUTORIAL2_FILE, TUTORIAL3_FILE, KIT_FILE, BACH_FILE, WTC_FILE, DIALOGUE_FILE, FORCES_FILE, MODELS_FILE, MOTION_FILE, TOOLS_FILE, SOUNDS_FILE, CALLS_FILE, WINTER_FILE, KELLNER_FILE,
       VERTIGE_FILE, RAMEAU_FILE, FUGUE_FILE, RONDO_FILE, GOLDBERG_FILE, COURANTE_FILE,
       ZUMBA_FILE, SEIS_FILE, GABAN_FILE, ZUMBA_START_FILE, TUTORIAL4_FILE, BATTLE_FILE, MACHINES_FILE, GAMES_FILE, NATURE_FILE,
       GAME_MENU_FILE, GAME_HANGAR_FILE, GAME_PATROL_FILE, GAME_BATTLE_FILE, WEATHER_FILE, DNA_FILE_ID, NEW_FILE };
enum { LATE_FILES=NEW_FILE-TUTORIAL4_FILE }; // Newest IDs, listed after TUTORIAL 3
// Keep saved file IDs stable while grouping the newer songs after BACH WTC.
// TUTORIAL 4, BATTLE, MACHINES, GAMES, NATURE, the four songs of AllegianceCore, WEATHER and DNA have the newest IDs but are listed right after TUTORIAL 3.
static inline int file_index(int id) {
    if (id<=TUTORIAL3_FILE || id>=NEW_FILE) return id;
    if (id>=TUTORIAL4_FILE) return TUTORIAL3_FILE+1+(id-TUTORIAL4_FILE);
    if (id>=CALLS_FILE) return WTC_FILE+1+LATE_FILES+(id-CALLS_FILE);
    return id>=DIALOGUE_FILE ? id+LATE_FILES+(TUTORIAL4_FILE-CALLS_FILE) : id+LATE_FILES;
}
static inline int file_at(int i) {
    if (i<=TUTORIAL3_FILE || i>=NEW_FILE) return i;
    if (i<=TUTORIAL3_FILE+LATE_FILES) return TUTORIAL4_FILE+(i-TUTORIAL3_FILE-1);
    i-=LATE_FILES;
    int last=WTC_FILE+(TUTORIAL4_FILE-CALLS_FILE);
    if (i>WTC_FILE && i<=last) return CALLS_FILE+(i-WTC_FILE-1);
    return i>last ? i-(TUTORIAL4_FILE-CALLS_FILE) : i;
}
enum { CATEGORY, PRESET, LEVEL_ROW, TONE_ROW, SPACE, ECHO, SAVE_SOUND_ROW, ENGINE_ROW };
enum { TEMPO_ROW, KEY_ROW, SCALE_ROW, CHORDS_ROW, PUMP_ROW, COMP_ROW, RHYTHM_ROW, MIDI_OUT_ROW, VARY_ROW, SONG_ROWS };
enum { FOLLOW_ROW, HARMONY_ROW, ROLE_ROW, OCTAVE_ROW, HARMONY_ROWS };
static inline int source_extra(int type) { return type==LOOP ? 0 : HARMONY_ROWS+1; }
enum { LOOP_SAMPLE_ROW=3, LOOP_LENGTH_ROW=7 };

void harmony_change(Harmony *h, int row, int d, bool reset);
enum { CLOSED, PAGES, LOAD_SLOT, SAVE_SLOT, CONFIRM_NEW, CONFIRM_LOAD, CONFIRM_SAVE, CONFIRM_REMOVE, CONFIRM_CLEAR };
enum { LOAD_SONG=TABS, SAVE_SONG, NEW_SONG, EXPORT_WAV, TRANSFER,
       REC_JAM, NOTE_RECORD, UNDO_TAKE, KEYS_MODE,
       LOOPER_PAGE, MOVES_PAGE, RANDOMISE, REMOVE_TRACK, HISTORY_UNDO, HISTORY_REDO,
       SETUP, DISPLAY_SIZE, HW_COMPRESSOR, CAPTION_SETTING, QUIT, MENU_ITEMS };
enum { RECORD_KEY, DEVICE, MONITOR, MON_GAIN, CHANNEL_MODE, INPUT_GAIN, AUTO_LEVEL, MIC_DUCK,
       START_MODE, START_LEVEL, COUNT_IN, LIMIT, CHANNEL, QUANTISE, NOTE_BARS, AUTO_SAMPLE_ROW, INPUT_ROWS };
enum { REC_PANEL, LIB_PANEL, EDIT_PANEL, USE_PANEL, PANELS };
enum { LIB_PLAY, LIB_RENAME, LIB_COPY, LIB_DELETE, LIB_ACTIONS };
enum { DIALOG_NONE, RENAME, DELETE_SAMPLE, AUTO_SETUP, AUTO_LIST, AUTO_NAME, AUTO_HELP, AUTO_RUN };
enum { AS_PORT, AS_INPUT, AS_CHANNEL, AS_LOW, AS_HIGH, AS_STEP, AS_LAYERS, AS_HOLD,
       AS_TAIL, AS_LOOP, AS_NAME, AS_GO, AS_ROWS };
typedef struct {
    AutoJob job;
    SDL_Thread *thread;
    InputStream stream;
    char port[MIDI_ID], list[16][256];
    int channel, row, pick, count;
} AutoSampler;
enum { TRIM_START, TRIM_END, ZOOM, NORMALISE, REVERSE, FADE_IN, FADE_OUT, FADE_MS, EDIT_DB,
       SLICE_MODE, SLICE_COUNT, SENSITIVITY_ROW, APPLY, EDIT_UNDO, EDIT_ROWS };
enum { ONE_SHOT, PITCHED, LOOPED, GRAINS_MODE, SLICE_KEYS, USE_MODES };
enum { USE_TYPE, USE_TRACK, USE_POS, USE_SIZE, USE_DENSITY, USE_ROWS };
enum { THUMB=TRANSFER_THUMB, WAVE=480 };
enum { INDEX_BANK, ANALYSE, TAKE_INPUT, TAKE_TAPE, DUPLICATE, PROCESS, CALIBRATE, BOUNCE };
typedef struct {
    char name[NAME_LEN+1];
    uint8_t thumb[THUMB];
    int64_t stamp;
    unsigned tracks;
    bool cached;
} Entry;
typedef struct {
    int first, last, count, cuts[SLICES+1];
    uint8_t wave[WAVE];
} SampleView;
typedef struct {
    SDL_Thread *thread;
    atomic_int progress;
    int kind, slot, slices, sensitivity, db;
    SampleEdit edit;
    Sample src, result;
    LoopView loop;
    const int16_t *pool;
    Tempo tempo;
    Capture *input;
    SampleView view;
    Sample bank[BANK_SLOTS];
    uint8_t thumb[BANK_SLOTS][THUMB];
    char path[280];
} SampleJob;
typedef struct {
    int gain, channel, grid, beats, threshold, seconds, bars, preview;
    int mode, db, duck, ui_scale, steer, view_mode, captions;
    bool hw_compressor_off;  // false = DEVICE (stock firmware compressor, the default)
    ClickSettings click;
    int latency, mapping[2];
    char device[256];
} Preferences;
typedef struct {
    SDL_AudioDeviceID device;
    bool builtin, monitor, resample, leveling, fx_tape;
    bool indexed, refresh, normalise, reverse, fade_in, fade_out, transient, hearing;
    int devices, index, row, target, panel, slot, total, order[BANK_SLOTS], action, dialog, key;
    int start, end, focus, slices, sensitivity, edit_row, zoom, fade_ms, db, undo;
    int mode, use_row, position, size, density;
    char draft[NAME_LEN+1];
    Entry entry[BANK_SLOTS]; // LOOP thumbnails include read-only pack slots
    SampleView view;
    SampleJob work;
    int16_t *retired;
    float meter[2];
    Uint32 clip_until;
    char name[256];
} Sampler;
enum { SCL_FILES=32 };
typedef struct {
    int files, hz, reference;
    Tuning current;
    bool scene;
    char file[SCL_FILES][256];
} TuningList;
void tuning_scan(TuningList *list);
bool tuning_read(Tuning *dest, const char *name, int hz);
// Keep file IDs stable. Group the circulating temperaments with Meantone.
static inline int tuning_row(int id) {
    return id>=WERCKMEISTER ? RAST+id-WERCKMEISTER : id>=RAST ? id+4 : id;
}
static inline int tuning_id(int row) {
    return row<RAST ? row : row<RAST+4 ? WERCKMEISTER+row-RAST : row-4;
}
static inline bool well_row(int row) { return row>=RAST && row<RAST+4; }
static inline int first_file(const TuningList *list) { return TUNINGS-1+(list->current.id==SCALA); }
enum { HOLD_MS=200 };
enum { SEND_DELAY=BUS_FIELDS, SEND_ROOM, TAPE_LENGTH,
       FX_BASE=TAPE_LENGTH, SPACE_ROW=FX_BASE+FREE_MS, DYNAMICS_ROW=FX_BASE+DUCK_KEY,
       AMP_ROW=FX_BASE+FX_FIELDS, BUS_ROWS=AMP_ROW+1+AMP_FIELDS };
enum { FX_GROUPS=6 };
extern const int fx_first[FX_GROUPS+1];
int fx_group(int row);
static inline bool fx_list(int row) {
    return row==DELAY_TIME || row==FX_BASE+REVERB || row==FX_BASE+DUCK_KEY || row==FX_BASE+PUMP_KEY;
}
static inline int fx_choice(const Song *s, int row) {
    if (row!=DELAY_TIME) return s->fx[row-FX_BASE];
    return s->fx[DELAY_MODE] ? 2+s->fx[DELAY_MODE] : s->bus[DELAY_TIME];
}
typedef struct {
    SDL_Thread *thread;
    Engine *engine;
    Plan plan;
    char path[80];
    bool usb;
    UsbRequest request;
    UsbSet set;
    const char *error;
    char draft[USB_TITLE+1];
    int key, preview;
    atomic_bool cancel;
    atomic_int progress;
    bool pending;
} ExportJob;
typedef struct {
    unsigned id;
    int factory; // One-based preset before editing, for name suggestions.
    bool fallback;
} SoundSelection;
enum { DECK_LENGTH, DECK_HALT, DECK_LAYER, DECK_LEVEL, DECK_MUTE, DECK_DELETE, DECK_UNDO, DECK_REDO,
       DECK_VOLUME, DECK_SILENT, DECK_SEND, DECK_LATENCY, DECK_CYCLE, DECK_STOP, DECK_SAVE, DECK_ROWS };
enum { ASK_NONE, ASK_CLEAR, ASK_DELETE, ASK_QUIT, ASK_LOAD, ASK_TEMPO, ASK_FORGET, ASK_MOVES, ASK_REPLACE, ASK_UPDATE, ASK_PATTERN, ASK_SEED };
typedef struct {
    Looper audio;
    unsigned serial, reported;
    bool open, help, mapping;
    int row, layer, bars, pick, prompt, slot, octave;
} Deck;
enum { HISTORY_STEPS=100, EDIT_LABEL=24, TURN_GESTURE=ACTIONS+1, MOVE_GESTURE };
typedef struct {
    struct Change *change;
    int count;
    int scene; // 0 shared, letter + 1 for a mix, EMPTY for an order rebuild
    uint64_t samples;
    char label[EDIT_LABEL];
} Edit;
typedef struct {
    Song *current; // Canonical song, without the live scene overlay.
    Edit step[HISTORY_STEPS];
    int cursor, count, gesture;
    bool join;
} History;
enum { VAR_SEED, VAR_AMOUNT, VAR_KEEP, VAR_REBUILD, VAR_GROUP, VAR_TRACK=VAR_GROUP+V_GROUPS,
       VAR_EXPAND=VAR_TRACK+TRACKS, VAR_SEEDS, VAR_ROWS=VAR_SEEDS+V_GROUPS, VAR_TARGET=VAR_ROWS };
typedef struct {
    Variation edit;
    Song *candidate, *origin;
    bool preview, compare, rebuild, expanded, edited, started;
    bool prompt, full, toggle;
    int slot;
    Uint32 note_time;
} VaryPanel;
int vary_rows(const VaryPanel *p, int *rows);
int vary_tab(int screen);
typedef struct {
    VaryPanel vary;
    Transfer transfer;
    History history;
    Deck deck;
    Song song;
    Queue *queue;
    Bank *bank;
    ExportJob job;
    SDL_Thread *writer;
    MidiDevice midi;
    MidiList ports;
    int midi_row;
    Preferences prefs;
    View view;
    int active_file;
    int lead, remaining, taps;
    Uint32 tap[8], tap_until;
    Sticks sticks;
    Sampler sampler;
    AutoSampler automatic;
    MySounds sounds;
    SoundSelection selection[INSTRUMENTS];
    Instrument pending_sound;
    int pending_slot;
    char midi_name[48];
    Undo undo;
    bool keys, notes, strum_keys[TRACKS], strum_confirm, strum_preview;
    int strum_shape, strum_field, gesture, strum_button, strum_inst, live_shape;
    int octave, armed_track;
    bool compact_output, letterbox, setup, effect[2], add_tile;
    bool pick_tap, click_pending, quick_click;
    Uint32 click_since;
    int previous_picker, previous_pick;
    int picker, pick, chord, rhythm_track, category;
    TuningList tunings;
    int block, arrange_row;
    bool in_scene, song_end;
    int letter, notified, saved_letter;
    Uint32 saved_until;
    struct {
        unsigned transport, revision;
        int bar, index, preview;
        Uint32 last, elapsed, since;
    } cue;
    SceneState base, displayed;
    int sound_row, song_row, choice, save_slot;
    struct { char name[256]; DnaFile data; bool skipped; } dna[TRACKS];
    int menu, item, division, filter;
    Uint32 shoulder[2], menu_since;
    float meter[TRACKS], p95;
    int bars, sweep, mute, solo, last_slot, last_patch;
    int16_t *capture;
    bool writing, layer, consumed[ACTIONS], controls_help;
    int screen, cursor[SCREENS], track, column, file;
    int lane, step_phrase, mod_column, length, rec_row, rec_track;
    unsigned take_id;
    bool recording, drawing, step_sound;
    int cell_x, cell_y;
    Snapshot live;
    Lorenz trail[TRACKS][2][TRAIL];
    int head[TRACKS], count[TRACKS];
    int button, hat, preview_track;
    bool help, playing, looping, quit, unmapped, held[ACTIONS];
    Uint32 exit_since, repeat, message_until;
    char message[96];
    bool amp_warned;
} UI;

void transfer_toggle(UI *u);
void transfer_refresh(UI *u, bool renew);
void transfer_jobs(UI *u);
void deck_open(UI *u);
void deck_action(UI *u, int action);
void deck_update(UI *u);
void deck_clear(UI *u);
bool deck_exists(const UI *u);
void ui_request_quit(UI *u);
void tempo_prompt(UI *u, int slot);
void loop_change(UI *u, int field, int delta, bool reset);
enum { PICK_COLUMNS=4, PICK_PAGE=8, PICK_PAGES=(SOURCES+PICK_PAGE-1)/PICK_PAGE };
extern const int cell_presets[6];
extern const int pick_order[SOURCES];
enum { WRITE_GROUP, CHAOS_GROUP, PHYSICS_GROUP, RHYTHM_GROUP, TEXTURE_GROUP, WEATHER_GROUP };
typedef struct {
    const char *code, *name, *title; // SONG, elsewhere, and in full if longer
    int group, first, end;           // Settings on the tool page, end excluded
    const char *about, *action, *tip; // Picker line, X hint and X on the help page
} ToolInfo;
extern const ToolInfo tool_info[SOURCES];
int midi_delay(const UI *u);
void midi_adjust(UI *u, int delta);
void settings_load(UI *u);
void settings_save(UI *u);
void ui_jam(UI *u);
void ui_count_in(UI *u, int lead, int phrase);
void ui_tap_tempo(UI *u, Uint32 now);
void ui_devices(UI *u);
void ui_scan(UI *u, int delta);
void ui_record_jobs(UI *u);
void ui_record_finish(UI *u);
bool input_label(const UI *u, char label[288]);
const char *monitor_warning(const Sampler *a);
extern const char keyboard[];
bool name_edit(char *draft, int limit, int *key, int action);
bool name_action(Sampler *a, int action);
int my_sound_index(const UI *u, const Instrument *a);
int next_category(const UI *u, int cat, int d, bool recordings);
void apply_sound(UI *u, Instrument *a, int category, int index);
void library_init(UI *u);
void library_open(UI *u, int panel);
void library_select(UI *u, int slot);
void library_action(UI *u, int action);
bool library_room(UI *u);
void library_hear(UI *u, bool play);
void sample_jobs(UI *u);
void sample_finish(UI *u);
void sample_take(UI *u, int kind);
void auto_open(UI *u);
void auto_action(UI *u, int action);
void auto_jobs(UI *u);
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
void view_frame(UI *u, Uint32 now);
static inline int engine_row(const UI *u) {
    return ENGINE_ROW+(!u->step_sound && u->song.source[u->track].param[SOURCE_TYPE]==DNA ? 3 : 0);
}
static inline int dna_sound_field(int row) {
    const int fields[]={DNA_GENE,DNA_SPEED,DNA_MUTATION};
    return fields[row-SAVE_SOUND_ROW];
}
int sound_rows(const UI *u);
int piece_field(const Instrument *a, int row);
int drum_choice(const Instrument *a);
enum { CONTACT=PARAMS, DETAIL, CHOKE_GROUP, REGISTER, SNAP_FIELD, KEYS_FIELD, BOW_FIELD };
enum { AMP_BUDGET=4 };
int amp_count(const Song *s);
int amp_choice(const Amp *a);
void simple_new(Song *s);
int strum_notes(const UI *u, int *notes, int *frets);
int simple_tiles(const Song *s, int tiles[TRACKS]);
void simple_add(UI *u);
void simple_randomise(UI *u);
int simple_patch(const Song *s, int t);
const char *preset_name(const Instrument *inst);
static inline int ring_offset(const int *p) { return (p[SELECT_RING]-1)*RING_FIELDS; }
static inline int ring_field(int field) {
    return field>=R_STEPS && field<L_LENGTH ? R_STEPS+(field-R_STEPS)%RING_FIELDS : field;
}
void ring_preset(int *p);
enum { COMP_PRESETS=4 };
int compressor_preset(const Song *s);
void set_compressor(Song *s, int preset);
static inline int fx_picker_row(const UI *u) {
    return u->screen==SONG ? FX_BASE+(u->song_row==COMP_ROW ? COMP_ON : PUMP_KEY) : u->cursor[BUS];
}
bool simple_change(UI *u, int delta);
void ui_message(UI *u, const char *msg);
bool ui_room(UI *u);
const char *file_label(int file, char *buf, size_t size);
void usb_suggest(UsbRequest *r, const Song *s, int file, const char *path);
bool export_preview(UI *u);
int export_choices(const UI *u);
void ui_export(UI *u);
void ui_restore_base(UI *u);
void ui_select_scene(UI *u);
void ui_sync(UI *u);
void ui_sync_named(UI *u, const char *name);
void history_reset(UI *u);
void history_free(History *h);
void history_record(UI *u, const char *name);
const Edit *history_next(const History *h, bool redo);
void history_apply(UI *u, bool redo);
bool history_reserves(const History *h, int slot);
size_t history_bytes(const History *h);
size_t history_limit(void);
void ui_history(UI *u, bool redo);
void ui_tape(UI *u);
void ui_jobs(UI *u);
void ui_finish(UI *u);
void ui_sweep(UI *u, int value);
// Percent ranges describe the signed pad offset. Other units are
// destination values or discrete offsets as indicated by the action.
enum { PAD_PERCENT, PAD_STEPS, PAD_RATE, PAD_GATE, PAD_R, PAD_REPEAT, PAD_SLICE, PAD_IDLE };
typedef struct {
    const char *name;
    int min, max, unit;
    bool flick;
} StickAxis;
typedef struct {
    const char *mode;
    StickAxis axis[4];
} StickMap;
StickMap stick_map(const UI *u, int t, bool steer, bool legacy);
unsigned pad_display(const UI *u, int t);
bool stick_steer(const UI *u, int t);
void stick_readout(const UI *u, char out[32]);
extern const char *const arpeg_rates[ARPEG_RATES];
void stick_mode(UI *u);
void stick_reset(UI *u);
void stick_leave(UI *u);
void stick_tick(UI *u);
void stick_click(UI *u, int side);
void stick_direction(UI *u, int action);
void stick_edit(UI *u, int action, int detents);
int encoder_turn(Encoder *knob, float x, float y);
bool stick_home(const UI *u);
void ui_action(UI *u, int action, bool down);
void ui_receive(UI *u);
void ui_update(UI *u);
static inline bool small_ui(const UI *u) {
    return u->prefs.ui_scale==UI_SMALL || (u->prefs.ui_scale==UI_AUTO && u->compact_output);
}
void ui_layout(UI *u, SDL_Renderer *r);
void ui_canvas(SDL_Renderer *r, bool small);
int tile_position(const UI *u, const int *tiles, int n);
void ui_prepare_picker(SDL_Renderer *r);
void ui_draw(const UI *u, SDL_Renderer *r, unsigned position);
int patch_field(int type, int row);
int patch_rows(int type);
int tone_field(int type, int row);
int tone_rows(const UI *u, int type);
static inline bool page_list(const UI *u) {
    return u->screen==SOUND || u->screen==SOURCE || u->screen==SONG || u->screen==BUS;
}
enum { SOUND_PAGE_ROWS=9 };
static inline int tool_page_size(const UI *u) { return small_ui(u) ? 13 : 17; }
int source_rows(int type);
static inline bool arpeg_row(int type, int row) {
    return type!=LOOP && row==source_rows(type)+HARMONY_ROWS;
}
int source_field(const UI *u, int y);
int selected_chain(const UI *u);
int selected_phrase(const UI *u);
const Step *selected_step(const UI *u);
int selected_instrument(const UI *u);
/* Draw capitals, digits and a little punctuation with the built-in bitmap font. */
void draw_text(SDL_Renderer *r, int x, int y, int scale, int rgb, const char *s);
#endif
