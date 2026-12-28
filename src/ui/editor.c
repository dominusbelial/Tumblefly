// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include "../platform/codec_drc.h"
#include "../engine/presets.h"
#include <stdio.h>
#include <dirent.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>

static int bound(int x, int min, int max) {
    return x<min ? min : x>max ? max : x;
}
static int row(const UI *u) { return bound(u->cursor[SEQUENCE]-3,0,ROWS-1); }
int selected_chain(const UI *u) {
    return u->song.order[row(u)][u->track];
}
int selected_phrase(const UI *u) {
    int c=selected_chain(u);
    return c==EMPTY ? EMPTY : u->song.chain[c][u->cursor[CHAIN]];
}
const Step *selected_step(const UI *u) {
    int p=selected_phrase(u);
    return p==EMPTY ? &empty_step : &u->song.phrase[p][u->cursor[PHRASE]][u->lane];
}
int selected_instrument(const UI *u) {
    if (u->screen==SOUND && !u->step_sound) return simple_patch(&u->song,u->track);
    if (u->screen==SOURCE || u->screen==MATRIX ||
        (u->screen==SEQUENCE && u->song.source[u->track].param[SOURCE_TYPE]))
        return u->song.source[u->track].param[PATCH_ID];
    return selected_step(u)->instrument;
}

// An all-empty legacy song can open directly on ADD TRACK.
static void select_visible(UI *u) {
    u->add_tile=!u->song.enabled;
    if (u->add_tile || track_enabled(&u->song,u->track)) return;
    for (int i=1; i<TRACKS; i++) {
        int t=(u->track+i)%TRACKS;
        if (track_enabled(&u->song,t)) { u->track=t; return; }
    }
}

// Leaving a pack patch must never expose its slots to recording edits.
static void detach_bank(Instrument *a) {
    memset(a->folder,0,sizeof a->folder);
    int *p=a->param;
    if (p[SLOT]<SAMPLES) return;
    for (int z=0; z<4; z++) p[zone_slot(z)]=default_instrument.param[zone_slot(z)];
    p[ZONES]=1;
    p[LOOP_ON]=0;
}

static void bank_warning(UI *u) {
    const char *missing=map_missing(u->bank,&u->song);
    if (missing) {
        snprintf(u->message,sizeof u->message,"Missing %s - using Triangle",missing);
        u->message_until=SDL_GetTicks()+9000;
    } else if (!u->bank->pack && song_needs_pack(&u->song)) {
        ui_message(u,"CC0 PACK MISSING - USING TRIANGLE TONES");
        u->message_until=SDL_GetTicks()+9000;
    }
}

void ui_init(UI *u, Queue *q, Bank *bank, const Song *song) {
    memset(u,0,sizeof *u);
    u->song=*song;
    u->queue=q;
    u->bank=bank;
    u->cursor[SEQUENCE]=3;
    u->file=u->bars=1;
    u->length=16;
    u->preview_track=u->button=u->hat=u->last_patch=EMPTY;
    q->last_sync=0;
    u->division=3;
    u->save_slot=1;
    settings_load(u);
    atomic_store(&q->loop_map,0);
    atomic_store(&q->loop_buttons,0);
    enqueue(q,(Command){.type=CLICK_CONFIG,.click=u->prefs.click},NULL);
    library_init(u);
    sounds_scan(&u->sounds);
    select_visible(u);
    ui_route(u);
    q->bank=*bank;
    engine_init(&q->audition,song,&q->bank);
    engine_init(&q->outgoing,song,&q->bank);
    u->live.slot=u->live.queued=EMPTY;
    u->sticks.click[0]=u->sticks.click[1]=EMPTY;
    for (int i=0; i<TRACKS; i++) atomic_init(&q->pad[i],0);
    atomic_init(&q->view.enabled,0);
    atomic_init(&q->view.head,0);
    atomic_init(&q->view.tail,0);
    atomic_init(&q->controls,0);
    atomic_init(&q->fill,0);
    atomic_init(&q->pass_ready,0);
    atomic_init(&q->tape_ready,0);
    atomic_init(&q->stopped,0);
    atomic_init(&u->job.progress,0);
    atomic_init(&u->job.cancel,false);
    bank_warning(u);
    history_reset(u);
    ui_select_scene(u);
}

void ui_message(UI *u, const char *msg) {
    snprintf(u->message,sizeof u->message,"%s",msg);
    u->message_until=SDL_GetTicks()+3200;
}

// Reserve room for a transport change, snapshot and key-up.
// Only the audio consumer can change the available space between these calls.
bool ui_room(UI *u) {
    Queue *q=u->queue;
    unsigned free=(atomic_load(&q->tail)+CAPACITY-1-atomic_load(&q->head))%CAPACITY;
    if (free>=3) return true;
    ui_message(u,"Audio queue busy");
    return false;
}

// A scene is a working view of the song. Keep the pre-play mix separate
// for Previous inheritance, tempo ramps, save, export and autosave.
static void controls(UI *u);
static void scene_cursor(UI *u);
static void show_scene(UI *u, int slot, bool recall) {
    Song *s=&u->song;
    Arrangement *a=&s->arrangement;
    if (!u->in_scene) scene_capture(&u->base,s);
    u->in_scene=true;
    u->letter=a->order[slot];
    SongScene *c=&a->scene[u->letter];
    // Resolve Previous from the beginning of the order while stopped.
    // Live entry uses the actual predecessor, including manual cues.
    if (!recall && !c->sounds) {
        const SceneState *sounds=&u->base;
        for (int i=slot-1; i>=0; i--) {
            const SongScene *prev=&a->scene[a->order[i]];
            if (prev->sounds) { sounds=&prev->state; break; }
        }
        scene_restore(s,sounds,true,0);
    }
    scene_restore(s,&c->state,recall || c->sounds,c->transpose);
    scene_capture(&u->displayed,s);
    u->mute=u->playing ? 0 : c->mute;
    u->solo=0;
    controls(u);
    scene_cursor(u);
}

void ui_select_scene(UI *u) {
    if (u->playing || !u->song.arrangement.length) return;
    show_scene(u,u->block,false);
    enqueue(u->queue,(Command){.type=SYNC},&u->song);
}

static void saved_scene(UI *u, int id) {
    if (u->notified&(1<<id)) return;
    u->notified|=1<<id;
    u->saved_letter=id;
    u->saved_until=SDL_GetTicks()+1800;
}

// Merge edits against the displayed mix, never against the stored scene.
// In particular, a change to a send must neither capture inherited sounds
// nor overwrite a key or tuning just edited directly on the timeline.
static int save_edits(UI *u) {
    if (!u->in_scene) return 0;
    SongScene *c=&u->song.arrangement.scene[u->letter];
    SceneState *dst=&c->state, *old=&u->displayed;
    SceneState now={0};
    scene_capture(&now,&u->song);
    bool changed=false;
#define UPDATE(field) do { if (memcmp(&now.field,&old->field,sizeof now.field)) { \
    memcpy(&dst->field,&now.field,sizeof now.field); changed=true; } } while (0)
    UPDATE(bpm);
    UPDATE(scale);
    UPDATE(tuning);
    UPDATE(enabled);
    UPDATE(volume);
    UPDATE(amp);
    UPDATE(send);
    UPDATE(rhythm);
    UPDATE(feel);
    UPDATE(progression);
    UPDATE(harmony);
    UPDATE(arpeg);
#undef UPDATE
    if (old->root!=now.root) {
        dst->root=now.root-c->transpose;
        // At the MIDI limits a lift can no longer express the chosen
        // octave. Keep the requested tonic and fold in the lift.
        if (dst->root<0 || dst->root>127) { dst->root=now.root; c->transpose=0; }
        changed=true;
    }
    // Source through pad_count form one inheritance unit in SceneState.
    size_t offset=offsetof(SceneState,source), bytes=sizeof now-offset;
    if (now.seed!=old->seed || memcmp((char *)&now+offset,(char *)old+offset,bytes)) {
        c->sounds=1;
        dst->seed=now.seed;
        memcpy((char *)dst+offset,(char *)&now+offset,bytes);
        changed=true;
    }
    if (!changed) return 0;
    *old=now;
    saved_scene(u,u->letter);
    return u->letter+1;
}

void ui_sync_named(UI *u, const char *name) {
    int scene=save_edits(u);
    history_record(u,name);
    enqueue(u->queue,(Command){.type=SYNC,.scene=scene},&u->song);
}

void ui_sync(UI *u) {
    ui_sync_named(u,NULL);
}

static void send_command(UI *u, Command c) {
    // A fast turn may traverse several detents in one control update.
    // Publish just the final song snapshot instead of one per detent.
    if (u->sticks.turning && c.type==SYNC) { u->sticks.sync=true; return; }
    if (c.type==SYNC) { ui_sync(u); return; }
    if ((c.type==PLAY && c.lead!=LEAD_LIVE && c.phrase==EMPTY) || c.type==WRITE_FX) {
        if (u->in_scene) {
            ui_restore_base(u);
            enqueue(u->queue,(Command){.type=SYNC},&u->song);
        }
        if (u->song.arrangement.length) show_scene(u,0,false);
    }
    enqueue(u->queue,c,&u->song);
}

static void scene_cursor(UI *u) {
    int previous=u->track;
    if (u->screen==HOME || u->screen==SOUND || u->screen==VIEW) select_visible(u);
    if (u->track!=previous || u->add_tile || selected_phrase(u)==EMPTY) u->step_sound=false;
    if (u->track!=previous || u->add_tile) {
        if (u->picker>=STEP_EDITOR && u->picker<VARY_PICKER) u->picker=NO_PICKER;
        stick_leave(u);
        u->sticks.point=0;
    }
    int type=u->song.source[u->track].param[SOURCE_TYPE];
    if (u->sound_row>=sound_rows(u)) u->sound_row=0;
    if (u->cursor[SOURCE]>=source_rows(type)+source_extra(type)+2) u->cursor[SOURCE]=0;
    if (u->chord>=u->song.progression.count) u->chord=0;
    u->drawing=false;
    ui_route(u);
}

void ui_restore_base(UI *u) {
    if (!u->in_scene) return;
    scene_restore(&u->song,&u->base,true,0);
    u->in_scene=false;
    scene_cursor(u);
}

static void receive_lessons(UI *u) {
    Queue *q=u->queue;
    unsigned i=atomic_load(&q->consumed), end=atomic_load(&q->learned);
    if (atomic_exchange(&q->strum_busy,0)) ui_message(u,"Strum skipped - live voices busy");
    if (atomic_exchange(&q->overflow,0)) ui_message(u,"Markov input full - notes skipped");
    if (u->picker==VARY_PICKER || u->picker==VARY_HELP) {
        atomic_store(&q->consumed,end);
        return;
    }
    if (i==end || !ui_room(u)) return;
    bool changed=false;
    for (; i!=end; i++) {
        Lesson a=q->lesson[i%MIDI_RING];
        if (a.epoch!=q->editor_epoch) continue;
        Source *src=u->song.source+a.track;
        // Preserve the destination if a bar boundary crossed in transit.
        if (a.scene!=EMPTY && (!u->in_scene || a.scene!=u->letter)) {
            if (a.scene>=u->song.arrangement.count) continue;
            src=&u->song.arrangement.scene[a.scene].state.source[a.track];
        }
        learn_note(src,a.offset,a.steps,a.velocity);
        changed=true;
    }
    atomic_store(&q->consumed,end);
    if (changed) ui_sync_named(u,"MARKOV LEARN");
}

void ui_receive(UI *u) {
    ui_jobs(u);
    ui_record_jobs(u);
    Queue *q=u->queue;
    unsigned i=atomic_load_explicit(&q->read,memory_order_relaxed);
    unsigned end=atomic_load_explicit(&q->write,memory_order_acquire);
    while (i!=end) {
        Snapshot *s=&q->live[i];
        if (u->lead && s->transport==q->requested) {
            u->remaining=s->remaining;
            if (!u->remaining) u->lead=NO_LEAD;
        }
        if (u->playing && s->transport==q->requested && s->slot!=EMPTY && s->revision!=q->editor_revision) {
            if (!u->in_scene) scene_capture(&u->base,&u->song);
            u->in_scene=true;
            u->mute=u->solo=0;
            if (u->letter!=s->letter) u->history.join=false;
            u->letter=s->letter;
            const SongScene *c=&u->song.arrangement.scene[u->letter];
            // A repeat can already be in the return ring when the edit
            // is made. Use the UI's latest snapshot for owned fields.
            if (!c->sounds && u->picker!=VARY_PICKER && u->picker!=VARY_HELP)
                scene_restore(&u->song,&q->state[i],true,0);
            scene_restore(&u->song,&c->state,c->sounds,c->transpose);
            scene_capture(&u->displayed,&u->song);
            scene_cursor(u);
        }
        q->editor_revision=s->revision;
        if (s->finished && u->playing && s->transport==q->requested) {
            stick_reset(u);
            u->playing=u->recording=false;
            u->song_end=true;
            u->saved_until=0;
            u->block=s->slot!=EMPTY ? s->slot : u->song.arrangement.length-1;
            u->mute=u->song.arrangement.scene[u->letter].mute;
            u->solo=0;
            controls(u);
        }
        for (int t=0; t<TRACKS; t++) {
            int bit=1<<t;
            if (!track_enabled(&u->song,t) || (s->fx.mute&bit) || (s->fx.solo && !(s->fx.solo&bit))) {
                u->meter[t]=0;
                u->count[t]=0;
                continue;
            }
            u->meter[t]*=0.96f;
            if (s->peak[t]>u->meter[t]) u->meter[t]=s->peak[t];
            Scene *a=&s->scene[t];
            bool trail=a->type==BUTTERFLY || a->type==DOUBLE_PENDULUM;
            if (!trail || s->frame<u->live.frame || a->type!=u->live.scene[t].type || a->twin!=u->live.scene[t].twin)
                u->count[t]=0;
            if (trail && s->frame!=u->live.frame) {
                for (int b=0; b<=a->twin; b++) {
                    Lorenz point=a->orbit[b];
                    if (a->type==DOUBLE_PENDULUM) {
                        DoubleBob z=a->pair[b];
                        double l=0.01*u->song.source[t].param[ARM_RATIO];
                        point=(Lorenz){(sin(z.a)+l*sin(z.b))/(1+l),(cos(z.a)+l*cos(z.b))/(1+l),0};
                    }
                    u->trail[t][b][u->head[t]]=point;
                }
                u->head[t]=(u->head[t]+1)%TRAIL;
                if (u->count[t]<TRAIL) u->count[t]++;
            }
        }
        u->live=*s;
        i=(i+1)%CAPACITY;
        atomic_store_explicit(&q->read,i,memory_order_release);
    }
    receive_lessons(u);
    deck_update(u);
    if (!atomic_load_explicit(&q->ready,memory_order_acquire)) return;
    if (q->result.id==u->take_id) {
        if (!ui_room(u) && !u->quit) return;
        int dest=song_insert(&u->song,&q->result,u->rec_row);
        u->recording=false;
        if (dest==EMPTY) ui_message(u,"No free row or pattern space");
        else {
            char label[80];
            snprintf(label,sizeof label,"Take T%d row %02X - select Tracker to play",q->result.track+1,dest);
            ui_message(u,label);
            ui_sync_named(u,"TOOL TAKE");
        }
    }
    atomic_store_explicit(&q->ready,0,memory_order_release);
}

static void stop(UI *u) {
    atomic_store(&u->queue->fill,0);
    stick_reset(u);
    ui_restore_base(u);
    send_command(u,(Command){.type=STOP});
    u->playing=u->looping=u->recording=false;
    u->preview_track=-1;
    ui_select_scene(u);
    atomic_store(&u->queue->controls,(u->mute<<MUTE_SHIFT)|(u->solo<<SOLO_SHIFT));
}

static void song_path(char path[64], int file) {
    if (file==0) strcpy(path,"songs/demo.tfly");
    else if (file==TUTORIAL_FILE) strcpy(path,"songs/tutorial.tfly");
    else if (file==TUTORIAL2_FILE) strcpy(path,"songs/tutorial2.tfly");
    else if (file==TUTORIAL3_FILE) strcpy(path,"songs/tutorial3.tfly");
    else if (file==TUTORIAL4_FILE) strcpy(path,"songs/tutorial4.tfly");
    else if (file==BATTLE_FILE) strcpy(path,"songs/battle.tfly");
    else if (file==MACHINES_FILE) strcpy(path,"songs/machines.tfly");
    else if (file==GAMES_FILE) strcpy(path,"songs/games.tfly");
    else if (file==NATURE_FILE) strcpy(path,"songs/nature.tfly");
    else if (file==GAME_MENU_FILE) strcpy(path,"songs/game-menu.tfly");
    else if (file==GAME_HANGAR_FILE) strcpy(path,"songs/game-hangar.tfly");
    else if (file==GAME_PATROL_FILE) strcpy(path,"songs/game-patrol.tfly");
    else if (file==GAME_BATTLE_FILE) strcpy(path,"songs/game-battle.tfly");
    else if (file==DNA_FILE_ID) strcpy(path,"songs/dna.tfly");
    else if (file==WEATHER_FILE) strcpy(path,"songs/weather.tfly");
    else if (file==BACH_FILE) strcpy(path,"songs/bach.tfly");
    else if (file==CALLS_FILE) strcpy(path,"songs/bright-calls.tfly");
    else if (file==KELLNER_FILE) strcpy(path,"songs/kellner.tfly");
    else if (file==VERTIGE_FILE) strcpy(path,"songs/le-vertigo.tfly");
    else if (file==RAMEAU_FILE) strcpy(path,"songs/rameau.tfly");
    else if (file==FUGUE_FILE) strcpy(path,"songs/bach-fugue.tfly");
    else if (file==RONDO_FILE) strcpy(path,"songs/horn-rondo.tfly");
    else if (file==GOLDBERG_FILE) strcpy(path,"songs/goldberg-1.tfly");
    else if (file==COURANTE_FILE) strcpy(path,"songs/courante.tfly");
    else if (file==ZUMBA_FILE) strcpy(path,"songs/zumba.tfly");
    else if (file==SEIS_FILE) strcpy(path,"songs/seis-derecho.tfly");
    else if (file==GABAN_FILE) strcpy(path,"songs/gaban.tfly");
    else if (file==ZUMBA_START_FILE) strcpy(path,"songs/zumba-start.tfly");
    else if (file==WINTER_FILE) strcpy(path,"songs/winter.tfly");
    else if (file==WTC_FILE) strcpy(path,"songs/bach-wtc.tfly");
    else if (file==KIT_FILE) strcpy(path,"songs/kit-demo.tfly");
    else if (file==DIALOGUE_FILE) strcpy(path,"songs/dialogue.tfly");
    else if (file==FORCES_FILE) strcpy(path,"songs/forces.tfly");
    else if (file==MODELS_FILE) strcpy(path,"songs/models.tfly");
    else if (file==MOTION_FILE) strcpy(path,"songs/motion.tfly");
    else if (file==TOOLS_FILE) strcpy(path,"songs/tools.tfly");
    else if (file==SOUNDS_FILE) strcpy(path,"songs/sounds.tfly");
    else snprintf(path,64,"songs/%02d.tfly",file);
}

const char *file_label(int file, char *buf, size_t size) {
    if (file==0) return "DEMO";
    if (file==TUTORIAL_FILE) return "TUTORIAL";
    if (file==TUTORIAL2_FILE) return "TUTORIAL 2";
    if (file==TUTORIAL3_FILE) return "TUTORIAL 3";
    if (file==TUTORIAL4_FILE) return "TUTORIAL 4";
    if (file==BATTLE_FILE) return "BATTLE";
    if (file==MACHINES_FILE) return "MACHINES";
    if (file==GAMES_FILE) return "GAMES";
    if (file==NATURE_FILE) return "NATURE";
    if (file==GAME_MENU_FILE) return "ALDERAN MENU";
    if (file==GAME_HANGAR_FILE) return "READY ROOM";
    if (file==GAME_PATROL_FILE) return "LONG WATCH";
    if (file==GAME_BATTLE_FILE) return "CONTACT";
    if (file==DNA_FILE_ID) return "DNA";
    if (file==WEATHER_FILE) return "WEATHER";
    if (file==BACH_FILE) return "BACH";
    if (file==CALLS_FILE) return "BRIGHT CALLS";
    if (file==KELLNER_FILE) return "KELLNER";
    if (file==VERTIGE_FILE) return "LE VERTIGO";
    if (file==RAMEAU_FILE) return "RAMEAU PRELUDE";
    if (file==FUGUE_FILE) return "BACH FUGUE";
    if (file==RONDO_FILE) return "HORN RONDO";
    if (file==GOLDBERG_FILE) return "GOLDBERG VAR. 1";
    if (file==COURANTE_FILE) return "COURANTE";
    if (file==ZUMBA_FILE) return "ZUMBA QUE ZUMBA";
    if (file==SEIS_FILE) return "SEIS DERECHO";
    if (file==GABAN_FILE) return "GABAN";
    if (file==ZUMBA_START_FILE) return "ZUMBA START";
    if (file==WINTER_FILE) return "WINTER";
    if (file==WTC_FILE) return "BACH WTC";
    if (file==KIT_FILE) return "KIT DEMO";
    if (file==DIALOGUE_FILE) return "DIALOGUE";
    if (file==FORCES_FILE) return "FORCES";
    if (file==MODELS_FILE) return "MODELS";
    if (file==MOTION_FILE) return "MOTION";
    if (file==TOOLS_FILE) return "TOOLS";
    if (file==SOUNDS_FILE) return "SOUNDS";
    if (file==NEW_FILE) return "NEW";
    snprintf(buf,size,"%02d",file);
    return buf;
}

void usb_suggest(UsbRequest *r, const Song *s, int file, const char *path) {
    *r=(UsbRequest){.bpm=USB_AUTO};
    if (path) {
        const char *leaf=strrchr(path,'/');
        leaf=leaf ? leaf+1 : path;
        for (int i=0; i<NEW_FILE; i++) {
            char candidate[64];
            song_path(candidate,i);
            if (!strcmp(leaf,candidate+6)) { file=i; break; }
        }
    }
    const char *label=s->title;
    if (!*label && (file==0 || (file>=TUTORIAL_FILE && file<NEW_FILE)))
        label=file_label(file,NULL,0);
    char clean[USB_TITLE+1];
    snprintf(clean,sizeof clean,"%.*s",USB_TITLE,label);
    for (char *c=clean; *c; c++)
        if (!strchr("abcdefghijklmnopqrstuvwxyz" SOUND_KEYS,*c)) *c=' ';
    if (!usb_title(r->title,clean))
        snprintf(r->title,sizeof r->title,"Idea %02d",file>0 && file<TUTORIAL_FILE ? file : 1);
}

static void file_action(UI *u, bool save) {
    if (!save && deck_exists(u) && u->deck.prompt!=ASK_LOAD) {
        u->deck.prompt=ASK_LOAD;
        return;
    }
    if (u->notes || atomic_load(&u->queue->input.state) || u->writing || u->capture) { ui_message(u,"Finish recording first"); return; }
    char path[64], error[96];
    song_path(path,u->file);
    if (save) {
        if (u->file==0 || u->file>=TUTORIAL_FILE) ui_message(u,"Choose slot 01-16");
        else {
            SceneState state;
            if (u->in_scene) {
                scene_capture(&state,&u->song);
                scene_restore(&u->song,&u->base,true,0);
            }
            bool saved=song_save(&u->song,path);
            if (saved) u->active_file=u->file;
            ui_message(u,saved ? "Saved" : "Save failed");
            if (u->in_scene) scene_restore(&u->song,&state,true,0);
        }
    } else {
        if (u->file==NEW_FILE) {
            simple_new(&u->song);
        } else if (!song_load(&u->song,path,error,sizeof error)) { ui_message(u,error); return; }
        u->queue->editor_epoch++;
        deck_clear(u);
        u->deck.open=false;
        u->in_scene=false;
        u->notified=u->saved_until=0;
        memset(u->selection,0,sizeof u->selection);
        u->block=u->arrange_row=0;
        stop(u);
        if (!u->in_scene) {
            u->mute=u->solo=0;
            atomic_store(&u->queue->controls,0);
        }
        undo_free(&u->undo);
        history_reset(u);
        u->keys=false;
        u->take_id++;
        u->last_patch=EMPTY;
        u->drawing=false;
        u->step_phrase=EMPTY;
        u->lane=u->cursor[SOURCE]=0;
        if (!u->in_scene) send_command(u,(Command){.type=SYNC});
        u->cursor[CHAIN]=u->cursor[PHRASE]=u->track=u->column=0;
        u->screen=HOME;
        select_visible(u);
        u->sound_row=0;
        if (u->file>0 && u->file<TUTORIAL_FILE) u->save_slot=u->file;
        u->active_file=u->choice=u->file;
        ui_message(u,u->file==NEW_FILE ? "New song" : "Loaded");
        bank_warning(u);
    }
}

static void preview(UI *u) {
    if (!track_enabled(&u->song,u->track)) { ui_message(u,"Track off"); return; }
    const Step *f=selected_step(u);
    int inst=selected_instrument(u);
    const int *p=u->song.instrument[inst].param;
    int note=(unsigned)f->note<OFF ? f->note :
        degree_mode(&u->song.tuning) && !u->song.instrument[inst].slices.count ? u->song.root : 60;
    int z=p[TYPE]==SAMPLE ? sample_zone(p,note) : 0;
    if (*u->song.instrument[inst].folder) bank_warning(u);
    else if (p[SLOT]>=SAMPLES && !u->bank->pack) bank_warning(u);
    else if (uses_sample(p[TYPE]) && !u->bank->slot[p[zone_slot(z)]].pcm) ui_message(u,"Sample slot empty");
    u->preview_track=u->track;
    send_command(u,(Command){.type=PREVIEW,.track=u->track,.note=note,.instrument=inst,.level=f->level});
}

// SOUND shows only the common controls and those belonging to this engine.
static const int extra[TYPES][16]={
    [PULSE]={WIDTH}, [FM]={RATIO,INDEX},
    [SAMPLE]={SLOT,ROOT_NOTE,TRACKING,LOOP_ON,LOOP_START,LOOP_END,ZONES,
              SPLIT2,SLOT2,ROOT2,SPLIT3,SLOT3,ROOT3,SPLIT4,SLOT4,ROOT4},
    [PLUCK]={DAMPING,BRIGHTNESS,PICK,STRETCH},
    [DRUM]={DRUM_MODEL,SWEEP,CLICK,DRIVE,BODY,LENGTH},
    [WAVETABLE]={POSITION}, [SUPERSAW]={UNISON,DETUNE,SAW_MIX,STEREO},
    [ORGAN]={BAR1,BAR2,BAR3,BAR4,BAR6,KEY_CLICK,ROTARY},
    [MALLET]={MATERIAL,HARDNESS,RING},
    [GRANULAR]={SLOT,ROOT_NOTE,GRAIN_MS,GRAIN_DENSITY,GRAIN_POS,SPRAY,TRANSPOSE},
    [ENSEMBLE]={SECTION_SPREAD,CHORUS,BITE}, [VOICE]={VOWEL,AIR,CHOIR_SIZE},
    [PIPE]={BREATH,OVERBLOW}, [MEMBRANE]={TENSION,SKIN_DAMP,STRIKE},
    [ANALOG]={SUB_LEVEL,GLIDE,SATURATION,DROP}, [CHIP]={CHIP_WAVE,CHIP_DUTY,CHIP_CRUSH}
};
int patch_rows(int type) {
    int n=0;
    while (n<16 && extra[type][n]) n++;
    return WIDTH+2+n;
}
int sound_rows(const UI *u) {
    int id=selected_instrument(u);
    const Instrument *a=u->song.instrument+id;
    int type=a->param[TYPE], model=a->param[DRUM_MODEL];
    if (a->orch.model>=ORCH_FURRUCO) return engine_row(u)+WIDTH+2;
    if (a->orch.model==ORCH_SHAKER) return engine_row(u)+WIDTH+2+4;
    if (a->orch.model>=ORCH_KETTLE) return engine_row(u)+WIDTH+2+
        (a->orch.model==ORCH_KETTLE ? 2 : a->orch.model==ORCH_HAMMER ? HAMMER_DAMP : COURSE_RING+2);
    if (a->orch.model>=ORCH_JET) return engine_row(u)+WIDTH+2+BOW_FIELDS-(a->orch.model==ORCH_JET);
    if (a->orch.model) return engine_row(u)+WIDTH+3+BOW_FIELDS;
    int n=type==PLUCK ? 3 : 0;
    if (type==DRUM) n=1+(a->piece.variant || model==SNARE ? 2 : model==KICK || model==TOM);
    return engine_row(u)+patch_rows(type)+n;
}
int patch_field(int type, int row) {
    if (row==GAIN+1) return TRIM;
    if (row>GAIN) row--;
    if (row==WIDTH) return FILTER_TYPE;
    return row<WIDTH ? row : extra[type][row-WIDTH-1];
}
int piece_field(const Instrument *a, int row) {
    int type=a->param[TYPE], extra=row-patch_rows(type);
    if (a->orch.model>=ORCH_JET && row>=WIDTH+2) {
        int i=row-WIDTH-2;
        if (a->orch.model==ORCH_SHAKER) return BOW_FIELD+i;
        if (a->orch.model==ORCH_COURSES && i>=COURSE_RING) return i==COURSE_RING ? SNAP_FIELD : KEYS_FIELD;
        if (a->orch.model==ORCH_KETTLE) return i ? SKIN_DAMP : STRIKE;
        if (a->orch.model>=ORCH_HAMMER) return BOW_FIELD+1+i;
        return BOW_FIELD+i+(a->orch.model==ORCH_JET && i>=WIND_EXTRA);
    }
    if (a->orch.model && row>=WIDTH+3) return BOW_FIELD+row-WIDTH-3;
    if (extra<0) return patch_field(type,row);
    if (type==PLUCK && !a->piece.variant && extra) return extra==1 ? SNAP_FIELD : KEYS_FIELD;
    if (type==PLUCK) return extra==2 ? DETAIL : extra ? REGISTER : CONTACT;
    return !extra ? CHOKE_GROUP : extra==1 ? CONTACT : DETAIL;
}

int drum_choice(const Instrument *a) {
    return a->piece.variant ? DRUMS+a->piece.variant-1 : a->param[DRUM_MODEL];
}

static void set_model(Instrument *a, int id) {
    if (drum_choice(a)==id) return;
    a->piece=(Piece){.choke=a->piece.choke};
    a->param[DRUM_MODEL]=id<DRUMS ? id : OPEN_HAT;
    if (id>=DRUMS) {
        a->piece.variant=id-DRUMS+1;
        a->piece.amount=35;
        a->piece.detail=50;
    }
}

int amp_count(const Song *s) {
    int count=0;
    for (int t=0; t<TRACKS; t++) if (track_enabled(s,t) && s->amp[t].value[AMP_DRIVE]) count++;
    return count;
}

int amp_choice(const Amp *a) {
    if (!a->value[AMP_DRIVE]) return 0;
    for (int i=0; i<AMP_PRESETS; i++) if (!memcmp(a,amp_preset+i,sizeof *a)) return i+1;
    return AMP_PRESETS+1;
}

static void amp_change(UI *u, int row, int d, bool coarse, bool reset) {
    Amp *a=&u->song.amp[u->track];
    int i=row-AMP_ROW-1, id=amp_choice(a);
    if (i<0) {
        int n=AMP_PRESETS+1;
        int next=reset ? 0 : id==n ? (d>0 ? 1 : AMP_PRESETS) : (id+d+n)%n;
        *a=next ? amp_preset[next-1] : (Amp){0};
    } else {
        if (!id) {
            if (reset || (i==AMP_DRIVE && d<0)) return;
            int sound=preset_id(u->song.instrument+simple_patch(&u->song,u->track));
            int match=matching_amp(sound);
            *a=amp_preset[match==EMPTY ? 0 : match];
            if (i==AMP_DRIVE) return;
        }
        int step=coarse && amp_max[i]>=100 ? 10 : 1;
        int value=reset ? (i==AMP_DRIVE ? 0 : amp_preset[0].value[i]) :
            a->value[i]+d*step*(i==AMP_OUTPUT ? -1 : 1);
        if (i==AMP_DRIVE && value<=0) *a=(Amp){0};
        else a->value[i]=bound(value,amp_min[i],amp_max[i]);
    }
}

int tone_rows(const UI *u, int type) {
    if (type<ENSEMBLE || u->song.source[u->track].param[SOURCE_TYPE]==LOOP) return 2;
    int model=u->song.instrument[selected_instrument(u)].orch.model;
    if (model) return model==ORCH_BOW ? 3 : 2;
    return 2+patch_rows(type)-(WIDTH+2);
}
int tone_field(int type, int row) {
    if (row<2) return row ? RESONANCE : FILTER_TYPE;
    return extra[type][row-2];
}

int source_rows(int type) {
    if (type==LOOP) return LOOP_LENGTH_ROW+BALL_COUNT-L_LENGTH;
    if (type==RINGS) return 8+2+RING_FIELDS;
    return 8+tool_info[type].end-tool_info[type].first;
}

int source_field(const UI *u, int y) {
    int type=u->song.source[u->track].param[SOURCE_TYPE];
    if (y==TRACK_ROW || y>=source_rows(type)) return EMPTY;
    if (type==LOOP && y>=LOOP_LENGTH_ROW) return L_LENGTH+y-LOOP_LENGTH_ROW;
    if (y>TRACK_ROW) y--;
    if (y<3) return y;
    if (y<7) return EMPTY;
    if (type==RINGS && y>=9) return R_STEPS+ring_offset(u->song.source[u->track].param)+y-9;
    return tool_info[type].first+y-7;
}

static void record(UI *u) {
    if (u->song.source[u->track].param[SOURCE_TYPE]==LOOP) {
        ui_message(u,"Use jam REC for loop audio"); return;
    }
    if (arpeg_enabled(&u->song,u->track) && u->song.arpeg[u->track].input!=ARPEG_GENERATOR) {
        ui_message(u,"Set Arpeggiator input to Tool"); return;
    }
    if (!u->playing || u->looping || !track_enabled(&u->song,u->track) || !u->song.source[u->track].param[SOURCE_TYPE]) {
        ui_message(u,"Play a tool first");
        return;
    }
    if (u->notes || u->recording || atomic_load(&u->queue->ready)) { ui_message(u,"Take pending"); return; }
    u->recording=true;
    u->rec_row=row(u);
    u->rec_track=u->track;
    send_command(u,(Command){.type=RECORD,.track=u->track,.length=u->length,.id=++u->take_id});
    ui_message(u,"Recording to free phrases");
}

static bool can_remove(UI *u) {
    if (u->add_tile || !track_enabled(&u->song,u->track)) {
        ui_message(u,"Select a track first"); return false;
    }
    if (u->song.enabled==(1<<u->track)) {
        ui_message(u,"Keep at least one track"); return false;
    }
    if ((u->notes && u->armed_track==u->track) || (u->recording && u->rec_track==u->track) ||
        (atomic_load(&u->queue->input.state) && u->sampler.target==u->track)) {
        ui_message(u,"Finish recording first"); return false;
    }
    return true;
}

static void set_track(UI *u, bool on) {
    int t=u->track;
    if (on==track_enabled(&u->song,t)) return;
    if (on) u->song.enabled|=1<<t;
    else {
        if (!can_remove(u)) return;
        u->song.enabled&=~(1<<t);
        u->mute&=u->song.enabled;
        u->solo&=u->song.enabled;
        u->meter[t]=0;
        u->count[t]=0;
        if (u->screen==HOME || u->screen==SOUND || u->screen==VIEW) select_visible(u);
        controls(u);
    }
    send_command(u,(Command){.type=SYNC});
}

static void delay_choice(Song *s, int choice) {
    s->fx[DELAY_MODE]=choice<3 ? BUS_TIME : choice-2;
    if (choice<3) s->bus[DELAY_TIME]=choice;
}

// Preserve an identifiable factory name when the next edit will make
// the instrument different from its original preset.
static void before_patch_edit(UI *u, Instrument *a, int field) {
    SoundSelection *sel=&u->selection[a-u->song.instrument];
    if (field==TYPE || field==SLOT) *sel=(SoundSelection){0};
    else if (!sel->id) {
        int id=preset_id(a);
        if (id!=EMPTY) sel->factory=id+1;
    }
}

// Reloaded edits have no factory ID. Match the other controls, using
// attack to distinguish e.g. the two bassoons when resetting the bore.
static int orch_default(const Instrument *a, int field) {
    int best=BOW_FIELDS+2, id=SOPRANINO;
    for (int j=SOPRANINO; j<PRESETS; j++) {
        Orchestra o=preset_sound(j).orch;
        if (o.model!=a->orch.model) continue;
        int diff=preset[j].core[ATTACK]!=a->param[ATTACK];
        for (int k=1; k<BOW_FIELDS; k++)
            diff+=k!=field && o.value[k]!=a->orch.value[k];
        if (diff<best) { best=diff; id=j; }
    }
    return id;
}

// Scan on a DNA selection gesture only. A bad entry advances the browser,
// leaving the song alone. Names and FASTA headers never travel with the song.
static int dna_select(UI *u, int d) {
    int t=u->track, gene=u->song.source[t].param[DNA_GENE];
    char *current=u->dna[t].name;
    bool browsing=gene>=DNA_FILE || u->dna[t].skipped;
    if (!browsing && (gene<TELOMERE || d<0)) return bound(gene+d,0,TELOMERE);
    if (!browsing) current[0]=0;
    DIR *dir=opendir("dna");
    bool opened=dir!=NULL;
    char next[256]="";
    if (dir) {
        for (struct dirent *a; (a=readdir(dir)); ) {
            const char *name=a->d_name;
            if (*name=='.' || strlen(name)>=sizeof next) continue;
            if ((d>0 ? strcmp(name,current)>0 : strcmp(name,current)<0) &&
                (!*next || (d>0 ? strcmp(name,next)<0 : strcmp(name,next)>0))) strcpy(next,name);
        }
        closedir(dir);
    }
    if (!*next) {
        if (d<0) { u->dna[t].skipped=false; return TELOMERE; }
        ui_message(u,opened ? "End of DNA files" : "Put a gene in dna/");
        return EMPTY;
    }
    strcpy(current,next);
    char path[264];
    snprintf(path,sizeof path,"dna/%s",next);
    DnaFile data;
    const char *error=dna_read(&data,path);
    if (error) {
        u->dna[t].skipped=true;
        ui_message(u,error);
        return EMPTY;
    }
    unsigned used=dna_used(&u->song);
    if (u->in_scene) for (int i=0; i<TRACKS; i++) {
        int id=u->base.source[i].param[DNA_GENE]-DNA_FILE;
        if (id>=0) used|=1u<<id;
    }
    int slot=EMPTY;
    for (int i=0; i<DNA_SLOTS; i++) {
        if (!memcmp(&u->song.dna[i],&data,sizeof data)) { slot=i; break; }
        if (slot==EMPTY && !(used&(1u<<i))) slot=i;
    }
    if (slot==EMPTY) { u->dna[t].skipped=true; ui_message(u,"16 DNA files in use"); return EMPTY; }
    u->song.dna[slot]=u->dna[t].data=data;
    u->dna[t].skipped=false;
    return DNA_FILE+slot;
}

static void dna_change(UI *u, int field, int d, bool coarse, bool reset) {
    int *p=u->song.source[u->track].param;
    int gene=p[DNA_GENE], max=source_max[field];
    if (field==DNA_GENE) {
        int next=reset ? PHIX_D : dna_select(u,d);
        if (next==EMPTY) return;
        u->dna[u->track].skipped=false;
        if (gene==next && !reset) return;
        p[field]=next;
        p[DNA_START]=1;
        p[DNA_LENGTH]=p[DNA_SECOND]=p[DNA_HBB]=0;
    } else {
        int n=dna_codons(&u->song,gene);
        if (field==DNA_HBB && gene!=HBB) { ui_message(u,"Haemoglobin only"); return; }
        if (field==DNA_SECOND && gene==PHIX_D) max=1;
        if (field==DNA_START) max=n;
        if (field==DNA_LENGTH) max=n-p[DNA_START]+1;
        int jump=max>1000 ? 100 : max>30 ? 10 : 1;
        p[field]=reset ? default_source.param[field] : bound(p[field]+d*(coarse ? jump : 1),source_min[field],max);
        if (field==DNA_START && p[DNA_LENGTH]>n-p[field]+1) p[DNA_LENGTH]=n-p[field]+1;
    }
    send_command(u,(Command){.type=SYNC});
}

static void change(UI *u, int d, bool coarse, bool reset) {
    int fields[FIELDS];
    if ((u->screen==CHAIN && selected_chain(u)==EMPTY) ||
        (u->screen==PHRASE && selected_phrase(u)==EMPTY)) return;
    int y=u->cursor[u->screen], *v, min=0, max=100, def=EMPTY, jump=16;
    switch (u->screen) {
    case EXPORT:
        if (y==EXPORT_FIELDS || (u->job.usb && y==USB_PRESET)) {
            u->job.usb=!reset && !u->job.usb;
            u->cursor[EXPORT]=u->job.usb ? USB_PRESET : EXPORT_FIELDS;
            if (u->job.usb) export_preview(u);
            return;
        }
        if (u->job.usb) return;
        v=&u->song.output[y];
        min=output_min[y]; max=output_max[y]; def=default_output[y];
        if (y==BPM_MIN) max=u->song.output[BPM_MAX];
        if (y==BPM_MAX) min=u->song.output[BPM_MIN];
        def=bound(def,min,max);
        jump=y==CENTISECONDS ? 100 : y==BARS ? 8 : 10;
        break;
    case BUS:
        if (y>=AMP_ROW) {
            amp_change(u,y,d,coarse,reset);
            send_command(u,(Command){.type=SYNC});
            return;
        }
        jump=10;
        if (y==TAPE_LENGTH) {
            if (!u->capture) u->bars=reset ? 1 : bound(u->bars+d,1,TAPE_BARS);
            return;
        }
        if (y==DELAY_TIME) {
            int choice=reset ? default_bus[y] : bound(fx_choice(&u->song,y)+d,0,2+D_MS);
            delay_choice(&u->song,choice);
            send_command(u,(Command){.type=SYNC});
            return;
        }
        if (y>=SPACE_ROW) {
            int i=y-FX_BASE;
            v=&u->song.fx[i];
            if (i==DUCK_MASK || i==PUMP_MASK) {
                if (i==PUMP_MASK && u->track+1==u->song.fx[PUMP_KEY]) return;
                if (reset || d<0) *v&=~(1<<u->track);
                else *v|=1<<u->track;
                send_command(u,(Command){.type=SYNC});
                return;
            }
            min=fx_min[i]; max=fx_max[i]; def=default_fx[i];
            jump=max>=1000 ? 100 : max<=12 ? 1 : 10;
        } else if (y<BUS_FIELDS) {
            v=&u->song.bus[y]; min=bus_min[y]; max=bus_max[y]; def=default_bus[y];
        } else { v=&u->song.send[u->track][y-SEND_DELAY]; def=0; }
        break;
    case SOURCE: {
        if (y==TRACK_ROW) { set_track(u,reset || d>0); return; }
        int type=u->song.source[u->track].param[SOURCE_TYPE];
        if (type==LOOP && y==LOOP_SAMPLE_ROW) return;
        int extra=y-source_rows(type);
        if (type==LOOP && extra>=0) return;
        if (extra>=0) {
            if (extra>=HARMONY_ROWS) return;
            harmony_change(&u->song.harmony[u->track],extra,d,reset);
            send_command(u,(Command){.type=SYNC});
            return;
        }
        int field=source_field(u,y);
        if (y>TRACK_ROW) y--;
        if (type==DNA && field>=DNA_GENE) {
            dna_change(u,field,d,coarse,reset);
            return;
        }
        if (type==LOOP && field>=L_LENGTH) {
            loop_change(u,field,d*(coarse ? (field==L_START || field==L_END ? 100 : 10) : 1),reset);
            send_command(u,(Command){.type=SYNC});
            return;
        }
        if (field>=0) {
            if (field==SOURCE_TYPE && (u->notes || (u->recording && u->rec_track==u->track))) {
                ui_message(u,"Finish recording first"); return;
            }
            v=&u->song.source[u->track].param[field];
            min=source_min[field]; max=source_max[field]; def=default_source.param[field];
            int *p=u->song.source[u->track].param;
            int f=ring_field(field);
            if (f==SELECT_RING) max=p[N_RINGS];
            if (f==R_HITS || f==ROTATION) max=p[R_STEPS+ring_offset(p)]-(f==ROTATION);
            def=bound(def,min,max);
            jump=field==GRAVITY ? 50 : max>=1000 ? 100 : max>30 && field!=SOURCE_TYPE ? 10 : 2;
        } else if (y==3) { v=&u->song.root; max=127; def=50; jump=12; }
        else if (y==4) { v=&u->song.scale; max=SCALES-1; def=0; jump=3; }
        else if (y==5) { v=&u->song.seed; min=1; max=20000; def=1; jump=100; }
        else {
            if (!u->recording) u->length=reset ? 16 : bound(u->length+d*(coarse ? 16 : 1),1,TAKE);
            return;
        }
        break;
    }
    case MATRIX: {
        int i=u->mod_column;
        if (y<MODS) {
            v=&u->song.mod[y][i]; min=route_min[i]; max=route_max[i]; def=0;
            jump=i==AMOUNT ? 10 : i==FROM ? signal_block[signal_find(*v)].count : 2;
        } else {
            v=&u->song.lfo[y-MODS][i]; min=lfo_min[i]; max=lfo_max[i]; def=default_lfo[i];
            jump=i==HZ100 ? 100 : 4;
        }
        break;
    }
    case SEQUENCE:
        if (y==0) {
            u->file=reset ? 1 : file_at(bound(file_index(u->file)+d*(coarse ? 4 : 1),0,NEW_FILE));
            u->choice=u->file;
            if (u->file>0 && u->file<TUTORIAL_FILE) u->save_slot=u->file;
            return;
        }
        if (y==1) { v=&u->song.bpm; min=40; max=300; def=120; jump=10; }
        else if (y==2) { v=&u->song.volume[u->track]; def=80; jump=10; }
        else { v=&u->song.order[row(u)][u->track]; min=EMPTY; max=CHAINS-1; }
        break;
    case CHAIN:
        v=&u->song.chain[selected_chain(u)][y];
        min=EMPTY; max=PHRASES-1;
        break;
    case PHRASE: {
        int i=u->column;
        int defaults[FIELDS];
        step_fields(&empty_step,defaults);
        step_fields(selected_step(u),fields);
        v=&fields[i];
        min=field_min[i]; max=field_max[i]; def=defaults[i];
        if (i==OFFSET && fields[FX]==TEMPO) max=0;
        if (i==VALUE) {
            if (fields[FX]==TEMPO) { max=300; min=40; def=u->song.bpm; jump=10; }
            else if (fields[FX]!=GATE) max=255;
        }
        if (i==NOTE) {
            bool degrees=degree_mode(&u->song.tuning) && !u->song.instrument[fields[INSTRUMENT]].slices.count;
            jump=degrees ? u->song.tuning.n : 12;
            if (*v==EMPTY) { *v=reset ? OFF : degrees ? u->song.root : 60; goto sync; }
        }
        break;
    }
    case SOUND: {
        if (u->sound_row>=SAVE_SOUND_ROW && u->sound_row<engine_row(u)-1) {
            dna_change(u,dna_sound_field(u->sound_row),d,coarse,reset);
            return;
        }
        if (u->sound_row<engine_row(u) || u->sound_row>=sound_rows(u)) return;
        Instrument *a=&u->song.instrument[selected_instrument(u)];
        int *p=a->param;
        y=piece_field(a,u->sound_row-engine_row(u));
        if (y==KEYS_FIELD) {
            u->strum_keys[u->track]=!reset && d>0;
            return;
        }
        if (*a->folder && y>=SLOT && y<=ROOT4 && y!=TRACKING) {
            ui_message(u,"Fixed by instrument manifest");
            return;
        }
        if (p[SLOT]>=SAMPLES && (y==SLOT || y==SLOT2 || y==SLOT3 || y==SLOT4 || y==ZONES)) {
            ui_message(u,"Pack slots fixed - A on Engine, X Presets");
            return;
        }
        a=simple_editable(u,u->track,false);
        if (!a) return;
        p=a->param;
        before_patch_edit(u,a,y);
        if (y==TYPE) { detach_bank(a); a->piece=(Piece){0}; a->orch=(Orchestra){0}; a->snap=a->fret=0; }
        if (y==DRUM_MODEL || y>=PARAMS) {
            if (y==SNAP_FIELD) a->snap=reset ? 0 : bound(a->snap+d*(coarse ? 10 : 1),0,100);
            else if (y>=BOW_FIELD) {
                int i=y-BOW_FIELD;
                bool custom=a->orch.model!=ORCH_BOW;
                int max=custom ? (i==WIND_LINK && a->orch.model!=ORCH_SHAKER ? SLURRED : 100) : bow_max[i];
                int step=coarse && max==100 ? 10 : 1;
                uint8_t *x=a->orch.value+i;
                if (reset) {
                    int id=SOLO_VIOLIN;
                    if (custom) {
                        id=u->selection[a-u->song.instrument].factory-1;
                        if (id<SOPRANINO || id>=PRESETS || preset_sound(id).orch.model!=a->orch.model)
                            id=orch_default(a,i);
                    }
                    *x=preset_sound(id).orch.value[i];
                } else *x=bound(*x+step*d,custom ? 0 : bow_min[i],max);
            } else if (y==DRUM_MODEL) set_model(a,reset ? KICK : bound(drum_choice(a)+d,0,DRUMS+PLATES-2));
            else if (y==REGISTER) {
                int stop=a->piece.variant;
                a->piece.variant=reset ? QUILL : bound(stop+d,QUILL,BEBUNG);
                if (reset || (stop>=TANGENT)!=(a->piece.variant>=TANGENT))
                    a->piece.detail=a->piece.variant>=TANGENT ? 100 : 0;
            }
            else if (y==CHOKE_GROUP) a->piece.choke=reset ? 0 : bound(a->piece.choke+d,0,4);
            else {
                uint8_t *x=y==CONTACT ? &a->piece.amount : &a->piece.detail;
                *x=reset ? 100*(y==DETAIL && a->piece.variant>=TANGENT) : bound(*x+d*(coarse ? 10 : 1),0,100);
            }
            send_command(u,(Command){.type=SYNC});
            return;
        }
        if (y==TYPE || y==SLOT || y==ZONES || y==LOOP_ON)
            a->slices=(SliceMap){0};
        v=p+y;
        min=param_min[y]; max=param_max[y]; def=default_instrument.param[y];
        if (a->orch.model==ORCH_KETTLE && (y==STRIKE || y==SKIN_DAMP))
            def=preset_sound(orch_default(a,EMPTY)).param[y];
        if (y==LOOP_START) max=p[LOOP_END]-1;
        if (y==LOOP_END) min=p[LOOP_START]+1;
        if (y==SPLIT2 || y==SPLIT3) max=p[y+3]-1;
        if (y==SPLIT3 || y==SPLIT4) min=p[y-3]+1;
        def=bound(def,min,max);
        jump=max>=10000 ? 1000 : param_max[y]>=999 ? 100 : param_max[y]==127 ? 12 : 10;
        break;
    }
    default: return;
    }
    if (u->screen==SOURCE && !y && !reset && !coarse) *v=(*v+d+SOURCES)%SOURCES;
    else if (v==&u->song.scale && !reset && !coarse) *v=(*v+d+SCALES)%SCALES;
    else *v=reset ? def : bound(*v+d*(coarse ? jump : 1),min,max);
sync:
    if (u->screen==SOURCE) {
        int field=source_field(u,u->cursor[SOURCE]);
        int *p=u->song.source[u->track].param;
        if (field==LEARN_WINDOW) trim_memory(&u->song.source[u->track]);
        if (field==LAYOUT) pond_layout(&u->song.source[u->track]);
        if (field==N_RINGS && p[SELECT_RING]>p[N_RINGS]) p[SELECT_RING]=p[N_RINGS];
        if (ring_field(field)==R_STEPS) {
            int *r=p+ring_offset(p);
            r[R_HITS]=bound(r[R_HITS],0,r[R_STEPS]);
            r[ROTATION]=bound(r[ROTATION],0,r[R_STEPS]-1);
        }
        if (field==PATTERN || field==FILL) {
            p[DRAWN]=0;
            if (field==FILL && (p[PATTERN]==GLIDER || p[PATTERN]==R_PENT)) p[PATTERN]=RANDOM_GRID;
            p[ROLL]=(p[ROLL]+1)&65535;
        }
    }
    if (u->screen==PHRASE && u->column==NOTE && (unsigned)*v<OFF)
        u->song.enabled|=1<<u->track;
    if (u->screen==PHRASE && u->column==FX) {
        if (fields[FX]==TEMPO) fields[OFFSET]=0;
        if (fields[FX]==TEMPO && fields[VALUE]<40) fields[VALUE]=u->song.bpm;
        if (fields[FX]==TEMPO && fields[VALUE]>300) fields[VALUE]=300;
        if (fields[FX]!=GATE && fields[FX]!=TEMPO && fields[VALUE]>255) fields[VALUE]=255;
    }
    if (u->screen==PHRASE) {
        int p=selected_phrase(u);
        u->song.phrase[p][y][u->lane]=step_from_fields(fields);
        bool used=false;
        for (int k=0; k<VOICES; k++) used|=(unsigned)u->song.phrase[p][y][k].note<OFF;
        if (!used) u->song.strum[p][y]=0;
    }
    send_command(u,(Command){.type=SYNC});
}

const int fx_first[FX_GROUPS+1]={0,SPACE_ROW,DYNAMICS_ROW,FX_BASE+COMP_ON,FX_BASE+PUMP_ON,AMP_ROW,BUS_ROWS};

int fx_group(int row) {
    int i=0;
    while (i+1<FX_GROUPS && row>=fx_first[i+1]) i++;
    return i;
}

static void direction(UI *u, int action) {
    int d=action==UP || action==RIGHT ? 1 : -1;
    bool vertical=action<=DOWN;
    if (u->held[NAV] && !u->consumed[NAV]) {
        if (vertical) {
            if (u->screen==PHRASE) u->lane=bound(u->lane+d,0,VOICES-1);
            else if (u->screen==SOURCE && action==DOWN && ui_room(u)) record(u);
            else if (u->screen==BUS) {
                if (!ui_room(u)) return;
                if (action==UP) ui_tape(u);
                else if (!u->notes && !u->writing && !u->capture && !u->recording) {
                    u->sticks.take=0;
                    u->playing=u->writing=true;
                    u->looping=false; u->preview_track=EMPTY;
                    send_command(u,(Command){.type=WRITE_FX});
                    ui_message(u,"Replacing FX - stop or finish one pass");
                }
            } else if (action==UP && u->screen!=EXPORT) u->screen=SOURCE;
            else if (u->screen==SEQUENCE) u->screen=BUS;
            return;
        }
    } else if (u->screen==SOURCE && u->drawing) {
        if (vertical) u->cell_y=(u->cell_y+d+LIFE_ROWS)%LIFE_ROWS;
        else u->cell_x=(u->cell_x+d+STEPS)%STEPS;
    } else if ((u->held[EDIT] && !u->consumed[EDIT]) ||
               (!vertical && u->screen==SOURCE && u->cursor[SOURCE]==SOURCE_SCALE_ROW)) {
        if (ui_room(u)) change(u,d,vertical,false);
    } else if (vertical) {
        int type=u->song.source[u->track].param[SOURCE_TYPE];
        const int heights[SCREENS]={[SEQUENCE]=ROWS+3,[CHAIN]=STEPS,[PHRASE]=STEPS,[MATRIX]=MODS+LFOS,
            [SOURCE]=source_rows(type)+source_extra(type)+2,[BUS]=BUS_ROWS,[EXPORT]=u->job.usb ? USB_ROWS : EXPORT_FIELDS+1};
        int *y=&u->cursor[u->screen];
        *y=(*y-d+heights[u->screen])%heights[u->screen];
        if (u->cursor[MATRIX]>=MODS && u->mod_column>=LFO_FIELDS) u->mod_column=LFO_FIELDS-1;
    } else if (u->screen==SEQUENCE || u->screen==SOURCE || u->screen==BUS) {
        u->track=bound(u->track+d,0,TRACKS-1);
        u->cursor[SOURCE]=0;
    } else if (u->screen==EXPORT && (u->cursor[EXPORT]==EXPORT_FIELDS ||
               (u->job.usb && u->cursor[EXPORT]==USB_PRESET))) {
        change(u,d,false,false);
    } else if (u->screen==EXPORT && !u->job.usb && u->cursor[EXPORT]==CENTISECONDS) {
        int *v=&u->song.output[CENTISECONDS];
        *v=bound(*v+d*6000,1,output_max[CENTISECONDS]);
        history_record(u,NULL);
    } else if (u->screen==MATRIX)
        u->mod_column=bound(u->mod_column+d,0,u->cursor[MATRIX]<MODS ? ROUTE_FIELDS-1 : LFO_FIELDS-1);
    else if (u->screen==PHRASE) u->column=bound(u->column+d,0,FIELDS-1);
}

bool stick_home(const UI *u) {
    return (u->screen==HOME || u->screen==VIEW) && !u->transfer.open && !u->picker &&
           !u->keys && !u->deck.open && !u->deck.prompt && !u->help && !u->menu && !u->job.pending;
}

static void controls(UI *u) {
    unsigned bits=(u->mute<<MUTE_SHIFT)|(u->solo<<SOLO_SHIFT);
    int flags=0, sweep=0;
    if (u->layer) {
        if (u->held[LEFT]) bits|=1;
        else if (u->held[UP]) bits|=2;
        else if (u->held[RIGHT]) bits|=3;
        else if (u->held[DOWN]) bits|=4;
        flags=u->held[EDIT]*TAPE_STOP+u->held[CLEAR]*CRUSH+u->held[HELP]*THROW;
        sweep=u->sweep;
    } else if (u->screen==HOME && stick_home(u)) {
        if (u->effect[0]) bits|=u->division;
        if (u->effect[1]) sweep=u->filter ? u->filter : u->sweep;
        if (u->held[CLEAR] && !u->consumed[CLEAR]) flags|=TAPE_STOP;
        if (u->held[NAV] && !u->consumed[NAV]) flags|=THROW;
    }
    atomic_store(&u->queue->controls,bits|(flags<<3)|((sweep&255)<<6));
}

void ui_sweep(UI *u, int value) {
    u->sweep=bound(value,-100,100);
    if (u->screen==HOME && stick_home(u) && u->held[R] && !u->consumed[R] && value) {
        u->effect[1]=true;
        u->filter=0;
    }
    controls(u);
}

static void release_preview(UI *u) {
    if (u->strum_preview) {
        if (!enqueue(u->queue,(Command){.type=STRUM_OFF},NULL)) atomic_store(&u->queue->panic,1);
        u->strum_preview=false;
    }
    if (u->preview_track>=0) {
        send_command(u,(Command){.type=RELEASE_KEY,.track=u->preview_track});
        u->preview_track=-1;
    }
}

void ui_cancel_input(UI *u) {
    atomic_store(&u->queue->fill,0);
    u->history.join=false;
    u->history.gesture=0;
    stick_reset(u);
    if (u->picker==STICK_SETUP) u->picker=NO_PICKER;
    memcpy(u->sticks.axis,u->sticks.centre,sizeof u->sticks.axis);
    release_preview(u);
    if (u->keys && !enqueue(u->queue,(Command){.type=PAD_RESET},NULL)) atomic_store(&u->queue->panic,1);
    memset(u->held,0,sizeof u->held);
    memset(u->consumed,0,sizeof u->consumed);
    u->click_pending=u->pick_tap=u->layer=false;
    u->effect[0]=u->effect[1]=false;
    u->filter=u->sweep=u->exit_since=0;
    controls(u);
}

// Ignore held controls until released across overlay and page transitions.
static void transition(UI *u) {
    stick_leave(u);
    library_hear(u,false);
    release_preview(u);
    if (u->keys) {
        int action=arpeg_enabled(&u->song,u->track) ? PAD_LEAVE : PAD_RESET;
        if (!enqueue(u->queue,(Command){.type=action},NULL)) atomic_store(&u->queue->panic,1);
    }
    u->click_pending=u->pick_tap=u->drawing=u->help=u->layer=false;
    u->filter=0;
    memcpy(u->consumed,u->held,sizeof u->held);
    u->effect[0]=u->effect[1]=false;
    controls(u);
}

static void page(UI *u, int index) {
    u->menu=CLOSED;
    u->keys=false;
    u->step_sound=u->add_tile=false;
    u->screen=index;
    if (index==HOME || index==SOUND || index==VIEW) select_visible(u);
    if (index==VIEW) u->view.fullscreen=false;
    if (index==SOUND && u->sound_row>=sound_rows(u)) u->sound_row=CATEGORY;
    int type=u->song.source[u->track].param[SOURCE_TYPE];
    if (index==SOURCE && u->cursor[SOURCE]>=source_rows(type)+source_extra(type)+2) u->cursor[SOURCE]=0;
    if (index==EXPORT) {
        if (u->job.usb) u->cursor[EXPORT]=EXPORT_FIELDS;
        u->job.usb=false;
        usb_suggest(&u->job.request,&u->song,u->active_file,NULL);
    }
    if (index==ARRANGE) {
        if (u->block>=u->song.arrangement.length) u->block=0;
        u->arrange_row=TIMELINE;
    }
    transition(u);
    if (index==SAMPLE_PAGE) {
        u->message_until=0;
        ui_scan(u,0);
        library_open(u,REC_PANEL);
    }
}

static void select_tile(UI *u, int t) {
    stick_leave(u);
    u->add_tile=t==EMPTY;
    if (!u->add_tile) u->track=t;
    u->cursor[SOURCE]=u->sound_row=0;
}

static void cycle(UI *u, int d) {
    page(u,(u->screen+TABS+d)%TABS);
}

void ui_history(UI *u, bool redo) {
    const Edit *edit=history_next(&u->history,redo);
    if (!edit) { ui_message(u,redo ? "Nothing to redo" : "Nothing to undo"); return; }
    int loop=u->live.loop.state;
    bool restart=u->playing && edit->scene==EMPTY && !u->looping;
    if (u->notes || u->recording || u->writing || u->lead || u->job.pending ||
        (restart && (u->capture || (loop!=LP_STOP && loop!=LP_PLAY) ||
                     u->deck.serial!=u->live.loop.ack))) {
        ui_message(u,"Finish take or export first");
        return;
    }
    if (!ui_room(u)) return;
    // A picker may address a removed track, scene, instrument or chord.
    // Cancel its preview with the restore and consume held directions.
    if (u->keys) enqueue(u->queue,(Command){.type=PAD_LEAVE},NULL);
    u->menu=CLOSED;
    u->picker=NO_PICKER;
    transition(u);
    u->saved_until=u->tap_until=u->taps=u->sticks.point=0;
    u->song_end=false;
    u->deck.help=u->deck.mapping=false;
    bool live=u->in_scene;
    history_apply(u,redo);
    int n=u->song.arrangement.length;
    if (!n || u->block>=n) u->block=0;
    u->in_scene=false;
    if (edit->scene==EMPTY || (edit->scene && (!u->playing || u->looping))) {
        u->notified=u->mute=u->solo=0;
        if (restart) {
            // Queue the base first. Playback resolves Previous on entry.
            enqueue(u->queue,(Command){.type=SYNC,.restore=true,.restart=true},&u->song);
            if (n) show_scene(u,0,false);
        } else if (n) show_scene(u,u->block,false);
    } else if (live && n) {
        // Keep the actual playing predecessor for Previous inheritance.
        scene_capture(&u->base,&u->song);
        scene_restore(&u->song,&u->displayed,true,0);
        if (edit->scene==u->letter+1) {
            const SongScene *c=&u->song.arrangement.scene[u->letter];
            scene_restore(&u->song,&c->state,c->sounds,c->transpose);
            scene_capture(&u->displayed,&u->song);
        }
        u->in_scene=true;
    }
    if (!restart) enqueue(u->queue,(Command){.type=SYNC,.restore=true,.scene=edit->scene},&u->song);
    u->mute&=u->song.enabled;
    u->solo&=u->song.enabled;
    scene_cursor(u);
    if (u->screen==SAMPLE_PAGE && u->sampler.panel==LIB_PANEL && !u->sampler.dialog) library_open(u,LIB_PANEL);
    controls(u);
    snprintf(u->message,sizeof u->message,"%s %s",redo ? "REDO" : "UNDO",edit->label);
    u->message_until=SDL_GetTicks()+1800;
}

// Commit the mix on screen as the ordinary song. STOP releases the
// engine's private base before SYNC, even for a pending scene cue.
static void clear_arrangement(UI *u) {
    bool resume=u->playing;
    u->in_scene=false;
    u->block=u->arrange_row=u->notified=u->saved_until=0;
    memset(&u->song.arrangement,0,sizeof(Arrangement));
    u->mute=u->solo=0;
    u->picker=NO_PICKER;
    stop(u);
    ui_sync(u);
    if (resume) {
        u->playing=true;
        send_command(u,(Command){.type=PLAY,.phrase=EMPTY});
    }
    ui_message(u,"Arrangement cleared - normal loop");
}

static void toggle_mute(UI *u) {
    if (!u->in_scene || u->writing || u->looping) {
        u->mute^=1<<u->track;
        return;
    }
    if (!ui_room(u)) return;
    SongScene *c=&u->song.arrangement.scene[u->letter];
    c->mute^=1<<u->track;
    if (!u->playing || (u->live.slot==EMPTY && u->live.transport==u->queue->requested)) u->mute=c->mute;
    saved_scene(u,u->letter);
    history_record(u,NULL);
    send_command(u,(Command){.type=SET_ORDER,.scene=u->letter+1});
}

static void open_moves(UI *u) {
    u->picker=STICK_EDITOR;
    u->pick=ST_MODE;
    u->sticks.point=0;
    transition(u);
}

static void menu_action(UI *u, int action) {
    if (u->menu==PAGES && action==HELP && u->item==TRANSFER) {
        u->menu=CLOSED;
        u->transfer.open=u->transfer.help=true;
        transition(u);
    } else if (u->menu==PAGES && u->item==HW_COMPRESSOR && action==EDIT) {
        u->prefs.hw_compressor_off=!u->prefs.hw_compressor_off;
        codec_drc_apply(!u->prefs.hw_compressor_off,SDL_GetTicks());
        if (!codec_drc_available()) u->item=DISPLAY_SIZE;
        settings_save(u);
    } else if (u->menu==PAGES && u->item==CAPTION_SETTING && action==EDIT) {
        u->prefs.captions^=1;
        settings_save(u);
    } else if (u->menu==PAGES && u->item==DISPLAY_SIZE && (action==EDIT || action==AUDITION)) {
        u->prefs.ui_scale=(u->prefs.ui_scale+1)%UI_SCALES;
        settings_save(u);
    } else if (action==CLEAR || action==MENU) {
        u->menu=CLOSED;
        transition(u);
    } else if (action<=RIGHT) {
        int d=action==UP || action==LEFT ? -1 : 1;
        if (u->menu==PAGES) {
            if (action>=LEFT) {
                const int start[]={HOME,LOAD_SONG,LOOPER_PAGE,MENU_ITEMS};
                int col=u->item<LOAD_SONG ? 0 : u->item<LOOPER_PAGE ? 1 : 2;
                int next=(col+3+d)%3;
                // Count visible rows in both the source and destination columns.
                int offset=u->item-start[col];
                if (!codec_drc_available()) {
                    if (u->item>HW_COMPRESSOR) offset--;
                    if (start[next]+offset>=HW_COMPRESSOR) offset++;
                }
                u->item=bound(start[next]+offset,start[next],start[next+1]-1);
            } else {
                u->item=(u->item+MENU_ITEMS+d)%MENU_ITEMS;
                if (u->item==HW_COMPRESSOR && !codec_drc_available()) u->item+=d;
            }
        }
        if (u->menu==LOAD_SLOT) u->choice=file_at((file_index(u->choice)+NEW_FILE+d)%NEW_FILE);
        if (u->menu==SAVE_SLOT) u->save_slot=1+(u->save_slot-1+16+d)%16;
    } else if (action==EDIT && ui_room(u)) {
        int menu=u->menu;
        u->menu=CLOSED;
        transition(u);
        if (menu==LOAD_SLOT) u->menu=CONFIRM_LOAD;
        else if (menu==SAVE_SLOT) u->menu=CONFIRM_SAVE;
        else if (menu==CONFIRM_CLEAR) clear_arrangement(u);
        else if (menu==CONFIRM_REMOVE) {
            u->picker=NO_PICKER;
            page(u,HOME);
            set_track(u,false);
            u->sound_row=u->cursor[SOURCE]=0;
        } else if (menu!=PAGES) {
            u->file=menu==CONFIRM_NEW ? NEW_FILE : menu==CONFIRM_SAVE ? u->save_slot : u->choice;
            file_action(u,menu==CONFIRM_SAVE);
        } else if (u->item<TABS) page(u,u->item);
        else switch (u->item) {
        case LOOPER_PAGE: deck_open(u); break;
        case MOVES_PAGE: open_moves(u); break;
        case HISTORY_UNDO: case HISTORY_REDO: ui_history(u,u->item==HISTORY_REDO); break;
        case REMOVE_TRACK: if (can_remove(u)) u->menu=CONFIRM_REMOVE; break;
        case RANDOMISE:
            page(u,HOME);
            simple_randomise(u);
            ui_sync_named(u,"RANDOMISE");
            break;
        case REC_JAM: ui_jam(u); break;
        case KEYS_MODE:
            if (u->keys) { page(u,0); break; }
            if (u->notes) u->track=u->armed_track;
            if (!track_enabled(&u->song,u->track) || (u->add_tile && !u->notes)) {
                ui_message(u,"Select an enabled track first"); break;
            }
            u->add_tile=false;
            u->keys=true;
            u->screen=HOME;
            u->message_until=0;
            controls(u);
            break;
        case NOTE_RECORD: ui_notes(u); break;
        case UNDO_TAKE: ui_undo(u); break;
        case LOAD_SONG:
            if (u->choice==NEW_FILE) u->choice=0;
            u->menu=LOAD_SLOT;
            break;
        case SAVE_SONG: u->menu=SAVE_SLOT; break;
        case NEW_SONG: u->menu=CONFIRM_NEW; break;
        case EXPORT_WAV: page(u,EXPORT); break;
        case SETUP: u->picker=SETUP_PICKER; u->pick=SETUP_BUTTONS; break;
        case TRANSFER: u->transfer.open=true; u->transfer.help=false; break;
        case QUIT: ui_request_quit(u); break;
        }
    }
}

static void live_scene(UI *u);

static void quick_direction(UI *u, int action) {
    int d=action==UP || action==LEFT ? -1 : 1;
    if (u->screen==HOME) {
        if (u->held[L] && !u->consumed[L]) {
            const int div[]={2,4,1,3};
            u->division=div[action];
            u->effect[0]=true;
            controls(u);
        } else if (u->held[R] && !u->consumed[R]) {
            u->effect[1]=true;
            u->filter=action<=DOWN ? 0 : bound(u->filter+15*d,-100,100);
            controls(u);
        } else {
            int tiles[TRACKS], n=simple_tiles(&u->song,tiles);
            int pos=tile_position(u,tiles,n), cols=small_ui(u) ? 2 : 4;
            if (action==UP && pos<cols) { live_scene(u); return; }
            int next=pos+(action<=DOWN ? cols : 1)*d;
            // SMALL is two rows per page. Cross horizontally into the
            // same row, or vertically into the same column. A short
            // final page ends at the last visible tile (often Add).
            if (action>=LEFT && next/cols!=pos/cols) {
                if (cols!=2 || (d>0 ? pos>=4 || n<=4 : pos<4)) return;
                next=pos+3*d;
            }
            if (cols==2 && pos<4 && next>=4 && n>4 && next>=n) next=n-1;
            if (next<0 || next>=n) return;
            select_tile(u,tiles[next]);
        }
    } else if (u->screen==SOUND && u->sound_row>=SAVE_SOUND_ROW && u->sound_row!=engine_row(u)-1 &&
               (action>=LEFT || (u->held[EDIT] && !u->consumed[EDIT]))) {
        if (ui_room(u)) change(u,action==UP || action==RIGHT ? 1 : -1,action<=DOWN,false);
    } else if (action<=DOWN) {
        int *y=u->screen==SOUND ? &u->sound_row : &u->song_row;
        int n=u->screen==SOUND ? sound_rows(u) : SONG_ROWS;
        *y=(*y+n+d)%n;
    } else if (ui_room(u) && simple_change(u,d)) send_command(u,(Command){.type=SYNC});
}

static bool tracker_transport(const UI *u) {
    return u->screen==SOURCE || (u->screen>=SEQUENCE && u->screen<=BUS);
}

void ui_count_in(UI *u, int lead, int phrase) {
    if (lead!=LEAD_LIVE) {
        u->playing=true;
        u->looping=phrase!=EMPTY;
        if (!u->looping && u->song.arrangement.length) u->mute=u->solo=0;
    }
    u->preview_track=EMPTY;
    u->message_until=u->tap_until=0;
    u->lead=lead;
    send_command(u,(Command){.type=PLAY,.row=tracker_transport(u) ? row(u) : 0,.track=u->track,.phrase=phrase,
        .lead=lead,.click=u->prefs.click,.level=u->prefs.grid,.length=u->prefs.bars});
    u->remaining=u->prefs.click.bars*meters[u->song.rhythm.meter].beats;
    controls(u);
}

static void transport(UI *u) {
    if (u->playing) { stop(u); return; }
    bool loop=tracker_transport(u) && u->held[EDIT] && !u->consumed[EDIT];
    int phrase=loop ? selected_phrase(u) : EMPTY;
    if (loop && !track_enabled(&u->song,u->track)) { ui_message(u,"Track off"); return; }
    if (loop && phrase==EMPTY) { ui_message(u,"No phrase selected"); return; }
    if (u->prefs.click.bars) {
        if (atomic_load(&u->queue->input.state)) { ui_message(u,"Finish recording first"); return; }
        ui_count_in(u,LEAD_PLAY,phrase);
        return;
    }
    u->playing=true;
    // Give a welcome cue its full reading time on immediate Start.
    if (u->prefs.captions && u->song.arrangement.length && !strcmp(u->message,"Loaded"))
        u->message_until=0;
    if (!loop && u->song.arrangement.length) u->mute=u->solo=0;
    u->looping=loop;
    u->preview_track=EMPTY;
    send_command(u,(Command){.type=PLAY,.track=u->track,.row=tracker_transport(u) ? row(u) : 0,.phrase=phrase});
    controls(u);
}

const ScaleGroup scale_groups[SCALE_GROUPS]={
    {3,{CHROMATIC,MAJOR,MINOR}},
    {5,{DORIAN,PHRYGIAN,LYDIAN,MIXOLYDIAN,LOCRIAN}},
    {4,{HARMONIC_MINOR,MELODIC_MINOR,HUNGARIAN_MINOR,PHRYGIAN_DOMINANT}},
    {3,{MAJOR_PENT,MINOR_PENT,BLUES}},
    {4,{HIRAJOSHI,IN_SEN,IWATO,PELOG}},
    {3,{WHOLE,DIM_HALF_WHOLE,DIM_WHOLE_HALF}}
};

static int move_scale(int scale, int action, int d) {
    for (int i=0; i<SCALE_GROUPS; i++) {
        const ScaleGroup *g=scale_groups+i;
        for (int j=0; j<g->count; j++) if (g->id[j]==scale) {
            if (action>=LEFT) return g->id[(j+d+g->count)%g->count];
            // Choose the tile directly above/below the highlighted centre.
            const ScaleGroup *next=&scale_groups[(i+d+SCALE_GROUPS)%SCALE_GROUPS];
            return next->id[(2*j+1)*next->count/(2*g->count)];
        }
    }
    return scale;
}

static void open_scales(UI *u) {
    u->picker=SCALE_PICKER;
    u->pick=u->song.scale;
    u->message_until=0;
    transition(u);
}

static void browse(UI *u) {
    if (!u->playing) return;
    if (u->picker==CHORD_PICKER || u->picker==PROGRESSION_PICKER)
        send_command(u,(Command){.type=PREVIEW_CHORD,.row=u->prefs.preview ? u->pick : EMPTY,
                                .phrase=u->picker==PROGRESSION_PICKER});
    else if (u->picker==SCALE_PICKER)
        send_command(u,u->prefs.preview ? (Command){.type=PREVIEW_SCALE,.row=u->pick} :
                                         (Command){.type=SET_SCALE,.row=u->song.scale});
    else if (track_enabled(&u->song,u->track)) {
        int type=u->prefs.preview ? pick_order[u->pick] : EMPTY;
        const Instrument *a=&u->song.instrument[u->song.source[u->track].param[PATCH_ID]];
        const int *v=a->param;
        if (type==LOOP && (*a->folder || !uses_sample(v[TYPE]) || !u->bank->slot[v[SLOT]].pcm)) type=EMPTY;
        send_command(u,(Command){.type=BROWSE,.track=u->track,.row=type});
    }
}

static void open_picker(UI *u) {
    u->pick_tap=false;
    if (u->notes || (u->recording && u->track==u->rec_track)) {
        ui_message(u,"Finish recording first");
        return;
    }
    u->picker=SOURCE_PICKER;
    u->message_until=0;
    u->pick=0;
    while (pick_order[u->pick]!=u->song.source[u->track].param[SOURCE_TYPE]) u->pick++;
    transition(u);
    if (u->looping && u->prefs.preview) browse(u);
}

static void open_chords(UI *u) {
    u->picker=CHORD_EDITOR;
    u->chord=0;
    u->message_until=0;
    transition(u);
}

enum { RESET_FIELD=ACTIONS, RESEED };

static void chord_action(UI *u, int action) {
    Progression *p=&u->song.progression;
    int i=u->chord, n=p->count;
    int d=action==UP || action==LEFT ? -1 : 1;
    if (action==START) {
        transport(u);
        if (u->picker!=CHORD_EDITOR && u->prefs.preview) browse(u);
        return;
    }
    if (u->picker!=CHORD_EDITOR) {
        bool preset=u->picker==PROGRESSION_PICKER;
        if (action<=RIGHT) {
            if (preset) u->pick=(u->pick+PROGRESSIONS+(action<=DOWN ? 2*d : d))%PROGRESSIONS;
            else if (action<=DOWN) u->pick=(u->pick+12*(d+QUALITIES))%(12*QUALITIES);
            else u->pick=u->pick/12*12+(u->pick+12+d)%12;
            if (u->prefs.preview) browse(u);
        } else if (action==AUDITION) {
            u->prefs.preview=!u->prefs.preview;
            browse(u);
            settings_save(u);
        } else if (action==EDIT || action==CLEAR || action==MENU) {
            if (action==EDIT) {
                if (preset) { *p=progressions[u->pick]; u->chord=0; }
                else {
                    if (!n) *p=progressions[PROGRESSIONS-1];
                    p->chord[i].degree=u->pick%12;
                    p->chord[i].quality=u->pick/12;
                }
                send_command(u,(Command){.type=SYNC});
            }
            if (u->playing && u->prefs.preview)
                send_command(u,(Command){.type=PREVIEW_CHORD,.row=EMPTY});
            u->picker=CHORD_EDITOR;
            transition(u);
        }
        return;
    }
    bool insert=action==EDIT && u->held[NAV];
    if (action==CLEAR || action==MENU) {
        u->picker=NO_PICKER;
        transition(u);
    } else if (action<=RIGHT) {
        if (action==UP) u->chord=i<4 ? EMPTY : i-4;
        else if (action==DOWN) u->chord=i<0 ? 0 : i+4<n ? i+4 : EMPTY;
        else u->chord=n ? (i<0 ? 0 : (i+n+d)%n) : 0;
    } else if (!insert && (action==EDIT || action==AUDITION)) {
        if (i<0 || action==AUDITION) {
            u->picker=PROGRESSION_PICKER;
            u->pick=0;
            for (int j=0; j<PROGRESSIONS; j++)
                if (!memcmp(p,&progressions[j],sizeof *p)) u->pick=j;
        } else {
            u->picker=CHORD_PICKER;
            u->pick=n ? p->chord[i].quality*12+p->chord[i].degree : 0;
        }
        transition(u);
        if (u->prefs.preview) browse(u);
    } else if (i>=0 && (insert || action==RESET_FIELD || ((action==L || action==R) && n))) {
        if (action==RESET_FIELD) {
            if (!n) return;
            memmove(p->chord+i,p->chord+i+1,(n-i-1)*sizeof(Chord));
            p->chord[--p->count]=(Chord){0};
            if (i && i==n-1) u->chord--;
        } else if (insert) {
            if (n==CHORDS) { ui_message(u,"16 chord limit"); return; }
            if (!n) *p=progressions[PROGRESSIONS-1];
            else {
                memmove(p->chord+i+1,p->chord+i,(n-i)*sizeof(Chord));
                p->count++;
                u->chord++;
            }
        } else {
            int bars=p->chord[i].bars;
            p->chord[i].bars=action==L ? (bars==1 ? 4 : bars/2) : (bars==4 ? 1 : bars*2);
        }
        send_command(u,(Command){.type=SYNC});
    }
}

static void loop_picker(UI *u, int picker) {
    const int *p=u->song.source[u->track].param;
    const Instrument *a=&u->song.instrument[p[PATCH_ID]];
    u->picker=picker;
    u->message_until=0;
    transition(u);
    if (picker==SAMPLE_PICKER) {
        library_open(u,LIB_PANEL);
        if (uses_sample(a->param[TYPE]) && (a->param[SLOT]<SAMPLES || u->bank->pack) && u->bank->slot[a->param[SLOT]].pcm)
            library_select(u,a->param[SLOT]);
    } else if (picker==LENGTH_PICKER) u->pick=(p[L_LENGTH]+1)%8;
    else u->pick=p[L_START]<0 && -p[L_START]<=a->slices.count ? -p[L_START] : 0;
}

static void loop_pick_action(UI *u, int action) {
    int *p=u->song.source[u->track].param;
    bool sample=u->picker==SAMPLE_PICKER;
    if (action==START) { transport(u); return; }
    if (action==CLEAR || action==MENU) {
        u->picker=NO_PICKER;
        transition(u);
        return;
    }
    if (action!=EDIT) {
        if (sample) {
            if (action<=DOWN || action==AUDITION) library_action(u,action);
        } else if (action<=RIGHT) {
            int n=u->picker==LENGTH_PICKER ? 8 : 1+u->song.instrument[p[PATCH_ID]].slices.count;
            u->pick=(u->pick+n+(action==UP || action==LEFT ? -1 : 1))%n;
        }
        return;
    }
    if (sample) {
        int slot=u->sampler.slot;
        if (slot==EMPTY) return;
        // Do not rewrite the track's backing phrases or a shared instrument.
        int old=p[SOURCE_TYPE], id=p[PATCH_ID];
        p[SOURCE_TYPE]=LOOP;
        Instrument *a=&u->song.instrument[id];
        if (*a->folder || !uses_sample(a->param[TYPE]) || a->param[SLOT]!=slot) {
            a=simple_editable(u,u->track,!uses_sample(a->param[TYPE]));
            if (!a) { p[SOURCE_TYPE]=old; return; }
            p[PATCH_ID]=a-u->song.instrument;
            if (!uses_sample(a->param[TYPE])) {
                *a=default_instrument;
                a->param[ROOT_NOTE]=u->song.root;
                a->param[GAIN]=100;
            }
            detach_bank(a);
            a->piece=(Piece){0}; a->orch=(Orchestra){0}; a->snap=a->fret=0;
            a->param[TYPE]=SAMPLE;
            a->param[SLOT]=slot;
            a->param[ZONES]=1;
            a->param[LOOP_ON]=0;
            a->slices=(SliceMap){0};
            p[L_START]=0;
            p[L_END]=1000;
        }
        if (old!=LOOP) u->cursor[SOURCE]=u->sound_row=0;
        ui_route(u);
    } else if (u->picker==LENGTH_PICKER) p[L_LENGTH]=(u->pick+7)%8;
    else {
        p[L_START]=-u->pick;
        loop_change(u,L_END,0,false);
    }
    u->picker=NO_PICKER;
    transition(u);
    send_command(u,(Command){.type=SYNC});
}

static void open_rhythm(UI *u, bool track) {
    u->picker=RHYTHM_EDITOR;
    u->pick=track ? RATE_ROW : METER_ROW;
    u->rhythm_track=u->track;
    transition(u);
}

static void click_action(UI *u, int action) {
    ClickSettings *c=&u->prefs.click;
    int *values[]={&u->song.rhythm.click,&c->level,&c->sound,&c->bars,&c->practice,&c->record};
    const int maximum[]={1,100,CLICK_SOUNDS-1,2,1,1};
    int i=u->pick, d=action==UP || action==LEFT ? -1 : 1;
    if (action==CLEAR || action==MENU) {
        if (u->quick_click) {
            u->quick_click=false;
            u->picker=u->previous_picker;
            u->pick=u->previous_pick;
            transition(u);
        } else {
            u->picker=RHYTHM_EDITOR;
            u->pick=CLICK_ROW;
        }
    } else if (action<=DOWN) u->pick=(i+d+CLICK_ROWS)%CLICK_ROWS;
    else if (action<=EDIT || action==RESET_FIELD) {
        int v=*values[i];
        if (action==RESET_FIELD) v=i==CLICK_LEVEL ? CLICK_DEFAULT : 0;
        else if (i==CLICK_LEVEL) v=bound(v+(action==EDIT ? 10 : d),0,100);
        else v=(v+maximum[i]+1+d)%(maximum[i]+1);
        *values[i]=v;
        if (i==CLICK_ON) send_command(u,(Command){.type=SYNC});
        else {
            enqueue(u->queue,(Command){.type=CLICK_CONFIG,.click=*c},NULL);
            settings_save(u);
        }
    }
}

static void rhythm_action(UI *u, int action) {
    Rhythm *r=&u->song.rhythm;
    Feel *f=&u->song.feel[u->rhythm_track];
    int d=action==LEFT || action==UP || action==L ? -1 : 1;
    if (action==START) { transport(u); return; }
    if (u->picker==CLICK_EDITOR) { click_action(u,action); return; }
    if (action==EDIT && u->picker==RHYTHM_EDITOR && u->pick==CLICK_ROW) {
        u->quick_click=false;
        u->picker=CLICK_EDITOR;
        u->pick=CLICK_ON;
        return;
    }
    if (u->picker==METER_PICKER) {
        if (action<=RIGHT) u->pick=(u->pick+METERS+d)%METERS;
        if (action==EDIT) {
            if (r->meter!=u->pick) { r->meter=u->pick; r->group=0; }
            send_command(u,(Command){.type=SYNC});
        }
        if (action==EDIT || action==CLEAR || action==MENU) {
            u->picker=RHYTHM_EDITOR;
            u->pick=METER_ROW;
        }
        return;
    }
    bool loop=u->song.source[u->rhythm_track].param[SOURCE_TYPE]==LOOP;
    int n=loop ? RATE_ROW+1 : RHYTHM_ROWS;
    if (action==CLEAR || action==MENU) { u->picker=NO_PICKER; transition(u); }
    else if (action==L || action==R) {
        u->rhythm_track=(u->rhythm_track+d+TRACKS)%TRACKS;
        if (u->pick>=RATE_ROW) u->pick=RATE_ROW;
    } else if (action<=DOWN) u->pick=(u->pick+d+n)%n;
    else if (action==EDIT && u->pick==METER_ROW) {
        u->picker=METER_PICKER;
        u->pick=r->meter;
    } else if (action==RIGHT || action==LEFT || action==RESET_FIELD) {
        int *field[]={&r->meter,&r->group,&r->swing,&r->eighth,&r->down,&r->back,&r->off,
                      &r->click,&f->speed,&f->swing,&f->timing,&f->velocity};
        int hi[]={METERS-1,meters[r->meter].groups-1,75,1,100,100,100,1,RATES-1,75,20,30};
        int i=u->pick, lo=i==OVERRIDE_ROW ? EMPTY : 0;
        int v=*field[i]+d;
        if (action==RESET_FIELD) v=lo;
        else if (i==RATE_ROW) {
            // The neutral setting has file ID zero.
            const int ordered[]={QUARTER_RATE,HALF_RATE,NORMAL_RATE,TRIPLET_RATE,DOUBLE_RATE,QUAD_RATE};
            int j=0;
            while (ordered[j]!=f->speed) j++;
            v=ordered[(j+d+RATES)%RATES];
        } else if (i==METER_ROW || i==GROUP_ROW || hi[i]==1) v=(v+hi[i]+1)%(hi[i]+1);
        if (i==METER_ROW) r->group=0;
        *field[i]=bound(v,lo,hi[i]);
        send_command(u,(Command){.type=SYNC});
    }
}

static void live_scene(UI *u) {
    int n=u->song.arrangement.length;
    u->picker=LIVE_SCENE;
    if (n && u->playing) u->block=(u->live.slot+1)%n;
    if (u->block>=n) u->block=0;
    u->arrange_row=TIMELINE;
    u->message_until=0;
    transition(u);
}

static void remove_block(Arrangement *a, int pos) {
    int id=a->order[pos];
    a->length--;
    memmove(a->order+pos,a->order+pos+1,(a->length-pos)*sizeof(int));
    a->order[a->length]=0;
    for (int i=0; i<a->length; i++) if (a->order[i]==id) return;
    // Removing the last occurrence frees the letter for a new capture.
    a->count--;
    memmove(a->scene+id,a->scene+id+1,(a->count-id)*sizeof(SongScene));
    memset(&a->scene[a->count],0,sizeof(SongScene));
    for (int i=0; i<a->length; i++) if (a->order[i]>id) a->order[i]--;
}

static void arrange_action(UI *u, int action) {
    Arrangement *a=&u->song.arrangement;
    int n=a->length, i=u->block, row=u->arrange_row, inserted=0;
    SongScene *c=n ? &a->scene[a->order[i]] : NULL;
    int d=action==UP || action==LEFT ? -1 : 1;
    bool live=u->picker==LIVE_SCENE, select=u->held[NAV] && !u->consumed[NAV];
    if (action==AUDITION && select && c && !u->deck.prompt) { u->deck.prompt=ASK_UPDATE; return; }
    if (action==START) { transport(u); return; }
    if ((action==CLEAR || action==MENU) && u->picker) {
        u->picker=NO_PICKER;
        transition(u);
        return;
    }
    if (!u->picker && !select && row==CLEAR_ROW && action==EDIT && n) {
        u->menu=CONFIRM_CLEAR;
        transition(u);
        return;
    }
    if (!live && u->picker) {
        int count=row==PART_ROW ? a->count : TRANSITIONS;
        if (action<=RIGHT) {
            if (row==MODE_ROW) u->pick=move_scale(u->pick,action,d);
            else {
                if (row==PART_ROW && action<=DOWN && count>4) d*=4;
                u->pick=(u->pick+count+d)%count;
            }
            return;
        }
        if (action!=EDIT) return;
        if (row==PART_ROW) a->order[i]=u->pick;
        else if (row==MODE_ROW) c->state.scale=u->pick;
        else c->transition=u->pick;
        u->picker=NO_PICKER;
        transition(u);
    } else if (action==AUDITION || (!n && action==EDIT)) {
        int mute=u->mute, solo=u->solo;
        if (u->playing) {
            mute=u->live.fx.mute;
            solo=u->live.fx.solo;
        }
        if (solo) mute|=TRACK_MASK^solo;
        if (u->deck.prompt==ASK_UPDATE && c) {
            scene_capture(&c->state,&u->song);
            c->mute=mute&u->song.enabled;
            c->transpose=0;
        } else {
            if (scene_add(&u->song,mute)==EMPTY) { ui_message(u,"Scene or order full"); return; }
            u->block=n;
            c=&a->scene[a->order[n]];
        }
        if (u->playing && u->live.position>>16) c->state.bpm=u->live.position>>16;
        ui_message(u,u->deck.prompt==ASK_UPDATE ? "Scene updated" : "Captured - Sounds defaults to Previous");
    } else if (!n) return;
    else if ((action==CLEAR || (select && action==EDIT)) && !live) {
        if (action==CLEAR) {
            if (u->playing) { ui_message(u,"Stop before removing a block"); return; }
            if (n==1) { u->menu=CONFIRM_CLEAR; transition(u); return; }
            int count=a->count, id=a->order[i];
            remove_block(a,i);
            if (a->count<count) {
                int mask=(1<<id)-1;
                u->notified=(u->notified&mask)|((u->notified>>1)&~mask);
                u->saved_until=0;
            }
            if (i && i>=a->length) u->block--;
            u->arrange_row=TIMELINE;
        } else {
            if (n==ORDER_SLOTS) { ui_message(u,"Order full"); return; }
            memmove(a->order+i+1,a->order+i,(n-i)*sizeof(int));
            a->length++;
            inserted=++u->block;
        }
    } else if (action==EDIT && (live || row==TIMELINE)) {
        if (u->playing) send_command(u,(Command){.type=QUEUE_SCENE,.row=i});
        else {
            show_scene(u,i,true);
            send_command(u,(Command){.type=SYNC});
            ui_message(u,"Snapshot recalled");
        }
        if (live) { u->picker=NO_PICKER; transition(u); }
        return;
    } else if (action<=DOWN && !live) {
        u->arrange_row=(row+ARRANGE_ROWS+d)%ARRANGE_ROWS;
        return;
    } else if (action<=RIGHT && (live || row==TIMELINE)) {
        if (live && action<=DOWN && n>8) d*=8;
        u->block=(i+n+d)%n;
        ui_select_scene(u);
        return;
    } else if (!live && (action==LEFT || action==RIGHT || action==EDIT)) {
        if (row==PART_ROW || row==EXIT_ROW || row==MODE_ROW) {
            if (action==EDIT || row==PART_ROW || row==MODE_ROW) {
                u->picker=row==PART_ROW ? SCENE_PICKER : row==EXIT_ROW ? TRANSITION_PICKER : KEY_SCALE_PICKER;
                u->pick=row==PART_ROW ? a->order[i] : row==EXIT_ROW ? c->transition : c->state.scale;
                transition(u);
                return;
            }
            c->transition=(c->transition+d+TRANSITIONS)%TRANSITIONS;
        } else if (row==SOUNDS_ROW) c->sounds^=1;
        else if (row==END_ROW) a->loop^=1;
        else if (action==EDIT) return;
        else if (row==START_ROW) c->row=bound(c->row+d,0,ROWS-1);
        else if (row==ROOT_ROW) c->state.root=bound(c->state.root+d,0,127);
        else if (row==DURATION_ROW) c->bars=bound(c->bars+d,0,SCENE_BARS);
        else if (row==FADE_ROW) c->fade=bound(c->fade+d,1,TRANSITION_BARS);
        else if (row==RAMP_ROW) c->ramp=bound(c->ramp+d,0,TRANSITION_BARS);
        else if (row==LIFT_ROW) c->transpose=bound(c->transpose+d,-12,12);
    } else return;
    if (!n && u->playing) {
        // A first capture during ordinary playback starts on the next
        // bar. Until then the same mix is already in the editor.
        scene_capture(&u->base,&u->song);
        u->displayed=u->base;
        u->in_scene=true;
        u->letter=0;
    }
    history_record(u,NULL);
    if (!u->playing) ui_select_scene(u);
    else {
        send_command(u,(Command){.type=SET_ORDER,.row=inserted});
        if (!n && !u->looping) send_command(u,(Command){.type=QUEUE_SCENE,.row=0});
    }
}

static void tuning_action(UI *u, int action) {
    TuningList *list=&u->tunings;
    Arrangement *a=&u->song.arrangement;
    SceneState *state=list->scene ? &a->scene[a->order[u->block]].state : NULL;
    Tuning *dest=state ? &state->tuning : &u->song.tuning;
    int first=first_file(list), count=first+list->files;
    if (action==UP || action==DOWN) u->pick=(u->pick+count+(action==UP ? -1 : 1))%count;
    else if (action==LEFT || action==RIGHT) list->hz=bound(list->hz+(action==LEFT ? -1 : 1),A4_MIN,A4_MAX);
    else if (action==L && well_row(u->pick) && list->hz==440) list->hz=415;
    else if (action==L || action==R) {
        const int preset[]={415,432,440,442};
        int i=0;
        if (action==L) {
            while (i<4 && preset[i]<list->hz) i++;
            i=(i+3)%4;
        } else {
            while (i<4 && preset[i]<=list->hz) i++;
            i%=4;
        }
        list->hz=preset[i];
    } else if (action==AUDITION && well_row(u->pick)) list->reference=(list->reference+1)%12;
    else if (action==RESET_FIELD) { list->reference=0; list->hz=440; u->pick=TET; }
    else if (action==START) transport(u);
    else if (action==CLEAR || action==MENU) {
        u->pick=state ? state->scale : u->song.scale;
        u->picker=state ? KEY_SCALE_PICKER : SCALE_PICKER;
        transition(u);
    } else if (action==EDIT) {
        if (u->pick>=first) {
            if (!tuning_read(dest,list->file[u->pick-first],list->hz)) {
                ui_message(u,"Invalid or unreadable Scala file");
                return;
            }
        } else if (tuning_id(u->pick)==SCALA) {
            *dest=list->current;
            dest->hz=list->hz;
        } else {
            *dest=tuning_builtin(tuning_id(u->pick),list->hz);
            if (well_row(u->pick)) dest->reference=list->reference;
        }
        if (state) history_record(u,"SCENE TUNING");
        if (state && u->in_scene && !u->playing) ui_select_scene(u);
        else send_command(u,(Command){.type=state ? SET_ORDER : SYNC});
        u->picker=NO_PICKER;
        transition(u);
    }
    u->message_until=0;
}

static void open_midi(UI *u) {
    u->picker=MIDI_EDITOR;
    u->message_until=0;
    atomic_store(&u->midi.rescan,1);
    transition(u);
}

static void midi_action(UI *u, int action) {
    int row=u->midi_row, d=action==LEFT || action==UP ? -1 : 1;
    MidiRoute *a=u->song.midi+u->track;
    bool back=action==MENU || action==CLEAR;
    if (action==START) { transport(u); return; }
    if (u->picker==MIDI_HELP) {
        if (back || action==HELP) { u->picker=MIDI_EDITOR; transition(u); }
        return;
    }
    if (u->picker!=MIDI_EDITOR) {
        int n=u->picker==PORT_PICKER ? 1+u->ports.count : u->picker==CHANNEL_PICKER ? 16 : 129;
        if (action<=RIGHT) {
            int jump=action<=DOWN ? 1 : n>=10 ? 8 : 1;
            u->pick=(u->pick+n+d*jump)%n;
        } else if (action==EDIT || back) {
            if (!back) {
                if (u->picker==PORT_PICKER) {
                    memset(a->device,0,sizeof a->device);
                    if (u->pick) strcpy(a->device,u->ports.port[u->pick-1].id);
                } else if (u->picker==CHANNEL_PICKER) a->channel=u->pick+1;
                else a->program=u->pick;
                send_command(u,(Command){.type=SYNC});
            }
            u->picker=MIDI_EDITOR;
            transition(u);
        }
        return;
    }
    if (back || action==HELP) {
        u->picker=back ? NO_PICKER : MIDI_HELP;
        if (back && u->screen==SONG) { select_visible(u); ui_route(u); }
        transition(u);
    } else if (action==L || action==R) {
        u->track=(u->track+TRACKS+(action==L ? -1 : 1))%TRACKS;
        u->sound_row=u->cursor[SOURCE]=0;
        ui_route(u);
    } else if (action==UP || action==DOWN) u->midi_row=(row+MIDI_ROWS+d)%MIDI_ROWS;
    else if (action==AUDITION) atomic_store(&u->midi.rescan,1);
    else if (action==EDIT || action==LEFT || action==RIGHT) {
        if (row<=MIDI_PROGRAM_ROW && u->song.source[u->track].param[SOURCE_TYPE]==LOOP) return;
        if (row==MIDI_DEVICE_ROW || (action==EDIT && (row==MIDI_CHANNEL_ROW || row==MIDI_PROGRAM_ROW))) {
            if (row==MIDI_DEVICE_ROW) {
                u->picker=PORT_PICKER;
                u->pick=0;
                for (int i=0; i<u->ports.count; i++)
                    if (!strcmp(a->device,u->ports.port[i].id)) u->pick=i+1;
                atomic_store(&u->midi.rescan,1);
            } else {
                u->picker=row==MIDI_PROGRAM_ROW ? PROGRAM_PICKER : CHANNEL_PICKER;
                u->pick=row==MIDI_PROGRAM_ROW ? a->program : a->channel-1;
            }
            transition(u);
            return;
        }
        if (row==MIDI_DELAY_ROW) { midi_adjust(u,action==EDIT ? -midi_delay(u) : d); return; }
        if (row==MIDI_THRU_ROW) {
            atomic_uint *thru=&u->queue->output.thru;
            atomic_store(thru,action==EDIT ? !atomic_load(thru) : d>0);
            return;
        }
        if (row==MIDI_MODE_ROW) a->mode=(a->mode+3+d)%3;
        if (row==MIDI_CHANNEL_ROW) a->channel=bound(a->channel+d,1,16);
        if (row==MIDI_PROGRAM_ROW) a->program=bound(a->program+d,0,128);
        if (row==MIDI_CLOCK_ROW) u->song.midi_clock=action==EDIT ? !u->song.midi_clock : d>0;
        send_command(u,(Command){.type=SYNC});
    }
}

static void stick_panel(UI *u, int action) {
    Sticks *s=&u->sticks;
    int t=u->track, row=u->pick;
    PadLane *lane=&u->song.automation.lane[t];
    bool back=action==CLEAR || action==MENU;
    bool select=u->deck.prompt ? u->deck.prompt==ASK_MOVES : u->held[NAV] && !u->consumed[NAV];
    if (back || (action==HELP && u->picker!=STICK_SETUP)) {
        if (u->picker==STICK_SETUP) u->picker=SETUP_PICKER;
        else if (u->picker==STICK_HELP) u->picker=STICK_EDITOR;
        else u->picker=back ? NO_PICKER : STICK_HELP;
        transition(u);
        return;
    }
    if (u->picker!=STICK_EDITOR) return;
    if (action==START) { transport(u); return; }
    if (action<=DOWN) {
        u->pick=(row+ST_ROWS+(action==UP ? -1 : 1))%ST_ROWS;
        return;
    }
    if (action==AUDITION && lane->count && !u->writing && !u->deck.prompt) {
        u->deck.prompt=select ? ASK_MOVES : ASK_REPLACE;
        return;
    }
    if (action==AUDITION && !select) {
        if (u->notes || u->writing || u->capture || u->recording || !track_enabled(&u->song,t)) return;
        u->playing=u->writing=true;
        u->looping=false;
        u->preview_track=EMPTY;
        s->take=t+1;
        send_command(u,(Command){.type=WRITE_FX,.track=t,.length=1});
        u->picker=NO_PICKER;
        transition(u);
        return;
    }
    int d=action==LEFT ? -1 : 1;
    if (action==LEFT || action==RIGHT || action==EDIT) {
        if (row==ST_MODE) {
            if (action==EDIT || u->prefs.steer!=(d>0)) stick_mode(u);
            return;
        }
        if (row==ST_POINT) {
            if (lane->count) s->point=bound(s->point+d*(u->held[EDIT] ? 16 : 1),0,lane->count-1);
            return;
        }
        if (u->writing) return;
        if (row==ST_CC) {
            if (action==EDIT || !!(u->song.pad_cc&(1<<t))!=(d>0)) u->song.pad_cc^=1<<t;
        } else {
            if (!lane->count) return;
            unsigned *v=&lane->point[s->point].word;
            if (row==ST_DEST) *v^=PAD_STEER;
            else if (row==ST_LATCH) {
                unsigned latch=((*v>>28)+d)&3;
                *v=(*v&~(PAD_LEFT|PAD_RIGHT))|(latch<<28);
            } else {
                int i=row-ST_X, value=pad_axis(*v,i)+d;
                // The opposite pad can add points during a hold. Edit
                // the entire held value, including copies at those points.
                unsigned flag=i<2 ? PAD_LEFT : PAD_RIGHT;
                int first=s->point, last=first;
                if (*v&flag) {
                    while (first && (lane->point[first-1].word&flag)) first--;
                    while (last+1<lane->count && (lane->point[last+1].word&flag)) last++;
                }
                for (int j=first; j<=last; j++) {
                    unsigned *word=&lane->point[j].word;
                    *word=pad_set(*word,i,action==EDIT ? 0 : bound(value,-PAD_RANGE,PAD_RANGE));
                }
            }
        }
    } else if (select && action==AUDITION && !u->writing) {
        u->song.automation.legacy_pads&=~(1u<<t);
        memset(lane,0,sizeof *lane);
        s->point=0;
    } else return;
    send_command(u,(Command){.type=SYNC});
}

static void setup_action(UI *u, int action) {
    bool back=action==CLEAR || action==MENU;
    if (u->picker==BUTTON_CONFIRM) {
        if (!back && action!=EDIT) return;
        u->picker=back ? SETUP_PICKER : NO_PICKER;
        u->setup=!back;
        transition(u);
        return;
    } else if (action<=RIGHT) {
        u->pick=(u->pick+(action==UP || action==LEFT ? 2 : 1))%3;
        return;
    } else if (!back) {
        if (action!=EDIT) return;
        if (u->pick==SETUP_BUTTONS) {
            u->picker=BUTTON_CONFIRM;
            transition(u);
            return;
        }
        if (u->pick==SETUP_STICKS) {
            Sticks *s=&u->sticks;
            if (s->mapped) {
                u->picker=NO_PICKER;
                ui_message(u,"Sticks mapped by SDL");
            } else {
                s->waiting=false;
                s->step=0;
                memcpy(s->rest,s->raw,sizeof s->rest);
                u->picker=STICK_SETUP;
            }
            transition(u);
            return;
        }
    }
    u->picker=NO_PICKER;
    u->menu=PAGES;
    transition(u);
}

static void sound_picker(UI *u, int kind) {
    int id=selected_instrument(u);
    const Instrument *a=&u->song.instrument[id];
    u->picker=kind;
    u->pick=0;
    if (kind==ENGINE_PICKER) u->pick=a->param[TYPE];
    if (kind==MODEL_PICKER) u->pick=drum_choice(a);
    int mine=my_sound_index(u,a);
    if (kind==PRESET_PICKER && mine!=EMPTY) {
        u->category=MY_SOUNDS;
        u->pick=mine;
    } else if (kind==PRESET_PICKER && map_find(u->bank,a->folder)!=EMPTY) {
        u->category=CAT_MAPS;
        u->pick=map_find(u->bank,a->folder);
    } else if (kind==PRESET_PICKER) {
        int cat=preset_category(a);
        u->category=cat>=categories(u->bank) ? CAT_KEYS : cat;
        int current=preset_id(a);
        if (current>=PRESETS && !u->bank->pack) current=EMPTY;
        for (int i=0; i<current; i++)
            if (preset[i].category==u->category) u->pick++;
    }
    u->message_until=0;
    transition(u);
}

static void sound_dialog(UI *u, int kind) {
    Sampler *keys=&u->sampler;
    if (kind==SAVE_SOUND) {
        if (u->sounds.count==SOUND_LIMIT) { ui_message(u,SOUND_FULL); return; }
        // Freeze the patch before entering a name, even across scene changes.
        u->pending_slot=selected_instrument(u);
        const Instrument *a=&u->song.instrument[u->pending_slot];
        u->pending_sound=*a;
        const SoundSelection *sel=&u->selection[u->pending_slot];
        const char *base=preset_name(a);
        if (sel->factory && preset[sel->factory-1].core[TYPE]==a->param[TYPE] && preset_id(a)==EMPTY)
            base=preset[sel->factory-1].name;
        for (int i=0; i<u->sounds.count; i++) {
            const MySound *sound=&u->sounds.item[i];
            if (sel->id==sound->id && a->param[TYPE]==sound->patch.param[TYPE]) base=sound->name;
        }
        sound_suggest(&u->sounds,base,keys->draft);
    } else strcpy(keys->draft,u->sounds.item[u->pick].name);
    keys->key=0;
    u->picker=kind;
    u->message_until=0;
    transition(u);
}

static void sound_dialog_action(UI *u, int action) {
    int kind=u->picker;
    MySounds *list=&u->sounds;
    char *name=u->sampler.draft;
    if (action!=CLEAR && action!=MENU) {
        const char *error;
        if (kind==DELETE_SOUND) {
            if (action!=EDIT) return;
            error=sound_delete(list,u->pick);
            if (!error && u->pick>=list->count) u->pick=0;
        } else {
            if (!name_action(&u->sampler,action)) return;
            while (*name==' ') name++;
            size_t n=strlen(name);
            while (n && name[n-1]==' ') name[--n]=0;
            if (kind==SAVE_SOUND) {
                error=sound_save(list,name,&u->pending_sound,u->bank);
                if (!error && !memcmp(&u->pending_sound,&u->song.instrument[u->pending_slot],sizeof(Instrument)))
                    u->selection[u->pending_slot]=(SoundSelection){.id=list->serial};
            } else {
                error=sound_rename(list,u->pick,name);
                if (!error) u->pick=sound_find(list,name);
            }
        }
        if (error) { ui_message(u,error); return; }
        ui_message(u,kind==SAVE_SOUND ? "Saved to My Sounds" :
                     kind==RENAME_SOUND ? "Sound renamed" : "Sound deleted");
    } else u->message_until=0;
    u->picker=kind==SAVE_SOUND || !list->count ? NO_PICKER : PRESET_PICKER;
    transition(u);
}

static void arpeg_action(UI *u, int action) {
    Arpeggiator *a=u->song.arpeg+u->track;
    int *value[]={&a->mode,&a->input,&a->rate,&a->octaves,&a->gate,&a->latch,&a->retrigger,&a->accent};
    const int count[]={ARPEG_MODES,ARPEG_INPUTS,ARPEG_RATES,4,100,2,2,2};
    int row=u->pick, d=action==UP || action==LEFT ? -1 : 1;
    bool back=action==CLEAR || action==MENU;
    if (action==START) { transport(u); return; }
    if (u->picker==ARPEG_HELP) {
        if (!back && action!=HELP) return;
        u->picker=ARPEG_EDITOR;
    } else if (u->picker!=ARPEG_EDITOR) {
        int field=u->picker==ARPEG_MODE_PICKER ? A_MODE : A_RATE;
        if (action<=RIGHT) {
            u->pick=(row+count[field]+d)%count[field];
            return;
        }
        if (!back && action!=EDIT) return;
        if (!back) { *value[field]=row; send_command(u,(Command){.type=SYNC}); }
        u->picker=ARPEG_EDITOR;
        u->pick=field;
    } else if (back) u->picker=NO_PICKER;
    else if (action==HELP) u->picker=ARPEG_HELP;
    else if (action==EDIT && (row==A_MODE || row==A_RATE)) {
        u->picker=row==A_MODE ? ARPEG_MODE_PICKER : ARPEG_RATE_PICKER;
        u->pick=*value[row];
    } else if (action<=DOWN) {
        u->pick=(row+A_ROWS+d)%A_ROWS;
        return;
    } else if (action<=RIGHT || action==EDIT) {
        int *v=value[row], lo=row==A_OCTAVES;
        if (row==A_GATE) *v=bound(*v+d*(action==EDIT ? 5 : 1),1,100);
        else *v=lo+(*v-lo+count[row]+d)%count[row];
        send_command(u,(Command){.type=SYNC});
        return;
    } else return;
    transition(u);
}

static void sound_action(UI *u, int action) {
    if (u->picker>=ARPEG_EDITOR) { arpeg_action(u,action); return; }
    if (u->picker>=SAVE_SOUND) { sound_dialog_action(u,action); return; }
    int kind=u->picker, t=u->track;
    int id=selected_instrument(u);
    int type=u->song.instrument[id].param[TYPE];
    if (action==START) { transport(u); return; }
    if (action==CLEAR || action==MENU || (kind==TONE_EDITOR && action==EDIT)) {
        u->picker=NO_PICKER;
        transition(u);
        return;
    }
    if (kind==ENGINE_PICKER && action==AUDITION) {
        sound_picker(u,PRESET_PICKER);
        return;
    }
    int d=action==UP || action==LEFT ? -1 : 1;
    if (kind==TONE_EDITOR) {
        int rows=tone_rows(u,type);
        if (u->pick>=rows) u->pick=0;
        if (action<=DOWN) u->pick=(u->pick+rows+d)%rows;
        else if (action<=RIGHT) {
            Instrument *a=simple_editable(u,t,false);
            if (!a) return;
            int field=tone_field(type,u->pick);
            before_patch_edit(u,a,field);
            int step=field==GLIDE ? 10 : param_max[field]>=100 ? 5 : 1;
            int n=a->param[field]+step*d;
            if (step==1) n=(n+param_max[field]+1)%(param_max[field]+1);
            a->param[field]=bound(n,param_min[field],param_max[field]);
            send_command(u,(Command){.type=SYNC});
        }
        return;
    }
    if (kind==MODEL_PICKER) {
        int count=DRUMS+PLATES-1;
        if (action<=RIGHT) u->pick=(u->pick+count+d*(action<=DOWN ? 4 : 1))%count;
        else if (action==EDIT) {
            Instrument *a=simple_editable(u,t,false);
            if (a && a->param[TYPE]==DRUM) {
                before_patch_edit(u,a,DRUM_MODEL);
                set_model(a,u->pick);
                ui_sync_named(u,"DRUM MODEL");
            }
            u->picker=NO_PICKER;
            transition(u);
        }
        return;
    }
    int list[ALL_PRESETS], count=TYPES;
    if (kind==PRESET_PICKER) {
        if (action==LEFT || action==RIGHT) {
            int cat=next_category(u,u->category,d,false);
            if (cat<CAT_808 || u->category<CAT_808 || cat>=CAT_MAPS || u->category>=CAT_MAPS ||
                u->pick>=5) u->pick=0;
            u->category=cat;
            return;
        }
        if (u->category==MY_SOUNDS) {
            if (action==AUDITION) {
                sound_dialog(u,u->held[NAV] ? DELETE_SOUND : RENAME_SOUND);
                return;
            }
            count=u->sounds.count;
        } else if (u->category==CAT_MAPS) count=u->bank->maps;
        else count=preset_group(u->bank,u->category,list);
    }
    if (action<=RIGHT) {
        if (kind==ENGINE_PICKER && action<=DOWN) d*=4;
        u->pick=(u->pick+count+d)%count;
    } else if (action==EDIT) {
        Instrument *a=simple_editable(u,t,false);
        if (a && kind==ENGINE_PICKER) {
            if (type!=u->pick) {
                before_patch_edit(u,a,TYPE);
                a->piece=(Piece){0}; a->orch=(Orchestra){0}; a->snap=a->fret=0;
                detach_bank(a);
                a->slices=(SliceMap){0};
            }
            a->param[TYPE]=u->pick;
        } else if (a) {
            apply_sound(u,a,u->category,u->category>=CAT_MAPS ? u->pick : list[u->pick]);
        }
        u->picker=NO_PICKER;
        if (a) {
            char label[EDIT_LABEL];
            snprintf(label,sizeof label,"%s TRACK %c",kind==ENGINE_PICKER ? "ENGINE" : "PRESET",'1'+t);
            ui_sync_named(u,label);
        }
        transition(u);
    }
}

// The track shortcut visits each linked phrase once, in order of first use.
static int linked_phrase(const UI *u, int current, int d) {
    bool seen[PHRASES]={0};
    int list[PHRASES], count=0, index=0;
    for (int row=0; row<ROWS; row++) {
        int c=u->song.order[row][u->track];
        if (c==EMPTY) continue;
        for (int i=0; i<STEPS; i++) {
            int p=u->song.chain[c][i];
            if (p==EMPTY || seen[p]) continue;
            seen[p]=true;
            if (p==current) index=count;
            list[count++]=p;
        }
    }
    return count ? list[(index+count+d)%count] : EMPTY;
}

static void open_steps(UI *u) {
    int p=u->screen!=PHRASE ? linked_phrase(u,u->step_phrase,0) : selected_phrase(u);
    if (p==EMPTY) { ui_message(u,"Record notes or link a phrase first"); return; }
    u->step_phrase=p;
    u->pick=STEP_HITS;
    u->picker=STEP_EDITOR;
    transition(u);
}

int strum_notes(const UI *u, int *notes, int *frets) {
    int n=shape_notes(u->song.instrument[u->strum_inst].fret,u->strum_shape,notes,frets);
    if (n) return n;
    const Step *row=u->song.phrase[u->step_phrase][u->cursor[PHRASE]];
    for (int k=0; k<VOICES; k++) if ((unsigned)row[k].note<OFF) notes[n++]=row[k].note;
    return n;
}

static void strum_action(UI *u, int action) {
    int p=u->step_phrase, j=u->cursor[PHRASE];
    Step *row=u->song.phrase[p][j];
    if (u->picker==STRUM_HELP) {
        if (action==CLEAR || action==HELP || action==MENU) u->picker=STRUM_EDITOR;
        return;
    }
    if (action==HELP) { u->picker=STRUM_HELP; return; }
    if (action==CLEAR || action==MENU) { u->picker=STEP_EDITOR; return; }
    if (action<=RIGHT) {
        u->strum_confirm=false;
        int d=action==LEFT || action==UP ? -1 : 1;
        if (action<=DOWN) u->strum_field=(u->strum_field+d+4)%4;
        else if (!u->strum_field) u->strum_shape=(u->strum_shape+d+STRUM_SHAPES+1)%(STRUM_SHAPES+1);
        else if (u->strum_field==2)
            u->gesture=(u->gesture&~STRUM_MS)|bound((u->gesture&STRUM_MS)+d,1,24);
        else u->gesture^=u->strum_field==1 ? STRUM_UP : STRUM_STOP;
        return;
    }
    Command c={.type=STRUM_ON,.track=u->track,.instrument=u->strum_inst,.note=u->gesture,.level=80};
    c.length=strum_notes(u,c.strings,NULL);
    if (!c.length) { ui_message(u,"Custom needs notes with GAT"); return; }
    if (action==AUDITION) {
        c.preview=true;
        u->strum_preview=enqueue(u->queue,c,NULL);
        return;
    }
    if (action!=EDIT) return;
    int gate=u->gesture&STRUM_STOP ? 2 : 8;
    if (u->strum_shape<STRUM_SHAPES) {
        bool conflict=false;
        int offset=0;
        for (int k=0; k<VOICES; k++) {
            if (k>=4 && (row[k].note!=EMPTY || has_rule(u->song.rule[p][j][k]))) {
                ui_message(u,"Extra lanes - use Custom"); return;
            }
            if (row[k].note!=EMPTY) {
                offset=row[k].offset;
                conflict|=row[k].note!=c.strings[k];
            }
        }
        if (conflict && !u->strum_confirm) { u->strum_confirm=true; return; }
        for (int k=0; k<4; k++)
            row[k]=make_step(c.strings[k],c.instrument,row[k].note==EMPTY ? 80 : row[k].level,GATE,gate,offset);
    } else if ((u->gesture^u->song.strum[p][j])&STRUM_STOP) {
        for (int k=0; k<VOICES; k++) if (row[k].note!=EMPTY) row[k].value=gate;
    }
    u->song.strum[p][j]=u->gesture;
    u->picker=STEP_EDITOR;
    ui_sync_named(u,"STRUM");
}

static void step_action(UI *u, int action) {
    if (u->picker==STRUM_EDITOR || u->picker==STRUM_HELP) { strum_action(u,action); return; }
    int *pos=&u->cursor[PHRASE];
    StepRule *r=&u->song.rule[u->step_phrase][*pos][u->lane];
    int d=action==UP || action==LEFT || action==L ? -1 : 1;
    bool back=action==CLEAR || action==MENU;
    if (action==START) { transport(u); return; }
    if (u->picker==STEP_HELP) {
        if (!back && action!=HELP) return;
        u->picker=STEP_EDITOR;
    } else if (u->picker==CONDITION_PICKER) {
        if (action<=RIGHT) { u->pick=(u->pick+CONDITIONS+d)%CONDITIONS; return; }
        if (!back && action!=EDIT) return;
        int condition=u->pick;
        u->picker=STEP_EDITOR;
        u->pick=STEP_CONDITION;
        if (!back && r->condition!=condition) {
            r->condition=condition;
            r->a=condition==EVERY ? 1 : condition==CHANCE ? 50 : 0;
            r->b=condition==EVERY ? 4 : 0;
            ui_sync(u);
        }
    } else if (back) u->picker=NO_PICKER;
    else if (action==HELP) u->picker=STEP_HELP;
    else if (action==L || action==R) {
        *pos=(*pos+STEPS+d)%STEPS;
        if (u->pick==STEP_A || u->pick==STEP_B) u->pick=STEP_CONDITION;
        return;
    } else if (action<=DOWN) {
        int n=u->screen!=PHRASE ? STEP_STRUM : STEP_ROWS;
        do u->pick=(u->pick+n+d)%n;
        while ((u->screen==PHRASE && u->pick==STEP_PATTERN) || (u->pick==STEP_A && r->condition!=CHANCE && r->condition!=EVERY) ||
               (u->pick==STEP_B && r->condition!=EVERY));
        return;
    } else if (action==EDIT || action==LEFT || action==RIGHT || action==RESET_FIELD) {
        bool reset=action==RESET_FIELD;
        switch (u->pick) {
        case STEP_STRUM: {
            int p=u->step_phrase;
            uint8_t *g=&u->song.strum[p][*pos];
            if (reset) { *g=0; ui_sync_named(u,"REMOVE STRUM"); return; }
            u->strum_inst=simple_patch(&u->song,u->track);
            const char *why=strum_conflict(&u->song,u->track,p,*pos,&u->strum_inst);
            if (why) { ui_message(u,why); return; }
            u->gesture=*g ? *g : 9;
            u->strum_shape=0;
            for (int k=0; k<VOICES; k++) if (u->song.phrase[p][*pos][k].note!=EMPTY) u->strum_shape=STRUM_SHAPES;
            u->strum_field=0;
            u->strum_confirm=false;
            u->picker=STRUM_EDITOR;
            transition(u);
            return;
        }
        case STEP_PATTERN:
            u->step_phrase=linked_phrase(u,reset ? EMPTY : u->step_phrase,reset ? 0 : d);
            if (u->step_phrase==EMPTY) { u->picker=NO_PICKER; transition(u); }
            return;
        case STEP_LANE: u->lane=reset ? 0 : (u->lane+VOICES+d)%VOICES; return;
        case STEP_HITS: {
            int hits=reset ? 0 : ((r->hits ? r->hits-1 : 0)+4+d)%4;
            r->hits=hits ? hits+1 : 0;
            if (!hits) r->ramp=RAMP_FLAT;
            break;
        }
        case STEP_RAMP:
            if (!r->hits) return;
            r->ramp=reset ? RAMP_FLAT : (r->ramp+3+d)%3;
            break;
        case STEP_CONDITION:
            if (!reset) {
                u->picker=CONDITION_PICKER;
                u->pick=r->condition;
                transition(u);
                return;
            }
            r->a=r->b=r->condition=0;
            break;
        case STEP_A:
            if (r->condition==CHANCE) r->a=reset ? 50 : bound(r->a+(action==EDIT ? 10 : d),1,99);
            else r->a=reset ? 1 : bound(r->a+d,1,r->b);
            break;
        case STEP_B:
            r->b=reset ? 4 : bound(r->b+d,2,8);
            if (r->a>r->b) r->a=r->b;
            break;
        }
        ui_sync(u);
        return;
    } else return;
    transition(u);
}

// BPM choices 0 and 1 are automatic and omitted. The rest span 40..300.
int export_choices(const UI *u) {
    int row=u->cursor[EXPORT];
    return row==USB_BPM ? 263 : row==USB_KEY ? USB_KEYS : 2;
}

static void open_export_choice(UI *u) {
    ExportJob *j=&u->job;
    int row=u->cursor[EXPORT];
    u->picker=EXPORT_PICKER;
    u->pick=j->usb;
    if (row==USB_NAME) {
        strcpy(j->draft,j->request.title);
        j->key=0;
        u->picker=EXPORT_NAME;
    } else if (row==USB_KEY) u->pick=j->request.key;
    else if (row==USB_BPM) u->pick=j->request.bpm>0 ? j->request.bpm-38 : j->request.bpm+1;
    else if (row==USB_STEMS) u->pick=j->request.stems;
    transition(u);
}

static void export_choice(UI *u, int action) {
    ExportJob *j=&u->job;
    int row=u->cursor[EXPORT];
    if (action!=CLEAR && action!=MENU) {
        if (u->picker==EXPORT_NAME) {
            if (!name_edit(j->draft,USB_TITLE,&j->key,action)) return;
            if (!usb_title(j->request.title,j->draft)) { ui_message(u,"Invalid USB title"); return; }
        } else if (action<=RIGHT) {
            int n=export_choices(u);
            int by=action<=DOWN || n==2 ? 1 : row==USB_BPM ? 10 : 6;
            u->pick=(u->pick+n+(action==UP || action==LEFT ? -by : by))%n;
            return;
        } else if (action==AUDITION && row==USB_BPM) {
            u->pick=(j->set.plan.effective ? j->set.plan.effective : u->song.bpm)-38;
            return;
        } else if (action!=EDIT) return;
        else if (row==USB_BPM) j->request.bpm=u->pick<2 ? u->pick-1 : u->pick+38;
        else if (row==USB_KEY) j->request.key=u->pick;
        else if (row==USB_STEMS) j->request.stems=u->pick;
        else {
            j->usb=u->pick;
            u->cursor[EXPORT]=j->usb ? USB_PRESET : EXPORT_FIELDS;
        }
        if (j->usb) export_preview(u);
    }
    u->picker=NO_PICKER;
    transition(u);
}

static void picker_action(UI *u, int action) {
    if (!ui_room(u)) return;
    if (u->picker==EXPORT_PICKER || u->picker==EXPORT_NAME) { export_choice(u,action); return; }
    if (u->picker>=STEP_EDITOR) { step_action(u,action); return; }
    if (u->picker>=PRESET_PICKER) { sound_action(u,action); return; }
    if (u->picker>=SETUP_PICKER) { setup_action(u,action); return; }
    if (u->picker>=STICK_EDITOR) { stick_panel(u,action); return; }
    if (u->picker==TUNING_PICKER) { tuning_action(u,action); return; }
    if (action==AUDITION && (u->picker==SCALE_PICKER || u->picker==KEY_SCALE_PICKER)) {
        bool scene=u->picker==KEY_SCALE_PICKER;
        if (!scene && u->playing && u->prefs.preview)
            send_command(u,(Command){.type=SET_SCALE,.row=u->song.scale});
        Arrangement *a=&u->song.arrangement;
        const Tuning *t=scene ? &a->scene[a->order[u->block]].state.tuning : &u->song.tuning;
        u->tunings=(TuningList){.hz=t->hz,.current=*t,.scene=scene};
        tuning_scan(&u->tunings);
        u->tunings.reference=t->reference;
        u->pick=tuning_row(t->id);
        u->picker=TUNING_PICKER;
        u->message_until=0;
        transition(u);
        return;
    }
    if (u->picker>=MIDI_EDITOR && u->picker<=MIDI_HELP) { midi_action(u,action); return; }
    if (u->picker==FX_PICKER) {
        int row=fx_picker_row(u);
        int count=row==AMP_ROW ? AMP_PRESETS+1 : row==DELAY_TIME ? 3+D_MS : row==FX_BASE+COMP_ON ? COMP_PRESETS : fx_max[row-FX_BASE]+1;
        if (action<=RIGHT) {
            int d=action==LEFT || action==UP ? -1 : 1;
            u->pick=(u->pick+count+d)%count;
        } else if (action==START) transport(u);
        else if (action==EDIT || action==CLEAR || action==MENU) {
            if (action==EDIT) {
                if (row==AMP_ROW) u->song.amp[u->track]=u->pick ? amp_preset[u->pick-1] : (Amp){0};
                else if (row==DELAY_TIME) delay_choice(&u->song,u->pick);
                else if (row==FX_BASE+COMP_ON) set_compressor(&u->song,u->pick);
                else {
                    u->song.fx[row-FX_BASE]=u->pick;
                    if (u->screen==SONG && !u->pick) u->song.fx[PUMP_ON]=0;
                }
                send_command(u,(Command){.type=SYNC});
            }
            u->picker=NO_PICKER;
            transition(u);
        }
        return;
    }
    if (u->picker>=SCENE_PICKER) { arrange_action(u,action); return; }
    if (u->picker>=SAMPLE_PICKER && u->picker<=SLICE_PICKER) { loop_pick_action(u,action); return; }
    if (u->picker>=RHYTHM_EDITOR) { rhythm_action(u,action); return; }
    if (u->picker>=CHORD_EDITOR) { chord_action(u,action); return; }
    if (action<=RIGHT || (u->picker==SOURCE_PICKER && (action==L || action==R))) {
        int d=action==UP || action==LEFT || action==L ? -1 : 1;
        if (u->picker==SCALE_PICKER) u->pick=move_scale(u->pick,action,d);
        else if (action==L || action==R) {
            int pages=PICK_PAGES;
            int page=(u->pick/PICK_PAGE+d+pages)%pages;
            u->pick=bound(page*PICK_PAGE+u->pick%PICK_PAGE,0,SOURCES-1);
        } else {
            int n=SOURCES;
            if (action<=DOWN) {
                int rows=(n+PICK_COLUMNS-1)/PICK_COLUMNS;
                do u->pick=(u->pick+(rows+d)*PICK_COLUMNS)%(rows*PICK_COLUMNS);
                while (u->pick>=n);
            } else u->pick=(u->pick+d+n)%n;
        }
        if (u->prefs.preview) browse(u);
    } else if (action==AUDITION || (action==EDIT && u->held[NAV])) {
        u->prefs.preview=!u->prefs.preview;
        browse(u);
        settings_save(u);
    } else if (action==START) {
        if (u->picker==SCALE_PICKER && u->playing && u->prefs.preview)
            send_command(u,(Command){.type=SET_SCALE,.row=u->song.scale});
        transport(u);
        if (u->prefs.preview) browse(u);
    } else if (action==EDIT || action==CLEAR || action==MENU) {
        if (u->picker==SCALE_PICKER) {
            if (action==EDIT) u->song.scale=u->pick;
            if (action==EDIT || (u->playing && u->prefs.preview))
                send_command(u,(Command){.type=SET_SCALE,.row=u->song.scale});
            if (action==EDIT && u->in_scene) ui_sync(u);
            else if (action==EDIT) history_record(u,"SCALE");
            u->picker=NO_PICKER;
            transition(u);
            return;
        }
        int type=pick_order[u->pick];
        int *current=&u->song.source[u->track].param[SOURCE_TYPE];
        if (action==EDIT && type==LOOP) {
            int id=simple_patch(&u->song,u->track);
            const int *v=u->song.instrument[id].param;
            if (*u->song.instrument[id].folder || !uses_sample(v[TYPE]) || !u->bank->slot[v[SLOT]].pcm) {
                if (u->playing && u->prefs.preview)
                    send_command(u,(Command){.type=BROWSE,.track=u->track,.row=EMPTY});
                loop_picker(u,SAMPLE_PICKER);
                return;
            }
            u->song.source[u->track].param[PATCH_ID]=id;
        }
        if (action==EDIT && *current!=type) {
            *current=type;
            u->cursor[SOURCE]=u->sound_row=0;
            send_command(u,(Command){.type=SYNC});
        } else if (u->playing && u->prefs.preview && (type!=*current || u->looping))
            send_command(u,(Command){.type=BROWSE,.track=u->track,.row=EMPTY});
        u->picker=NO_PICKER;
        transition(u);
    }
}

const int cell_presets[6]={30,90,110,184,54,150};

static void forget_notes(UI *u) {
    u->queue->editor_epoch++;
    u->song.source[u->track].memory=(Memory){0};
    ui_sync_named(u,"CLEAR MARKOV");
    ui_message(u,"Markov cleared");
}

static void cell_action(UI *u) {
    int *p=u->song.source[u->track].param;
    if (source_field(u,u->cursor[SOURCE])==CELL_SEED) {
        const Scene *s=&u->live.scene[u->track];
        if (s->type!=AUTOMATON) { ui_message(u,"Play the automaton first"); return; }
        p[ROW_LOW]=s->ca.row[0]&65535;
        p[ROW_HIGH]=s->ca.row[0]>>16;
        p[CELL_SEED]=CELL_PREVIOUS;
        ui_message(u,"Row saved as previous take");
    } else {
        int i=0;
        while (i<6 && p[CELL_RULE]!=cell_presets[i]) i++;
        p[CELL_RULE]=cell_presets[i==6 ? 0 : (i+1)%6];
        ui_message(u,"Next rule preset");
    }
    send_command(u,(Command){.type=SYNC});
}

// Step through useful groups of kinds. Any other mix starts over with
// every kind.
static void hear_next(UI *u) {
    static const struct { int mask; const char *name; } sets[]={
        {(1<<BATTLE_KINDS)-1,"Hears everything"}, {1<<SHOT_BURST,"Hears shots"},
        {1<<MISSILE_LAUNCH|1<<MISSILE_HIT,"Hears missiles"},
        {1<<BLAST_SMALL|1<<BLAST_MIDDLE|1<<BLAST_LARGE,"Hears blasts"},
        {1<<BLAST_MIDDLE|1<<BLAST_LARGE|1<<STATION_LOST,"Hears big blows"},
        {1<<STATION_HIT|1<<STATION_LOST|1<<GATE_JUMP,"Hears stations and gates"}
    };
    int *hear=u->song.source[u->track].param+HEAR_KIND, mask=0, i=0;
    for (int k=0; k<BATTLE_KINDS; k++) if (hear[k]) mask|=1<<k;
    while (i<(int)SDL_arraysize(sets) && sets[i].mask!=mask) i++;
    i=i>=(int)SDL_arraysize(sets)-1 ? 0 : i+1;
    for (int k=0; k<BATTLE_KINDS; k++) hear[k]=sets[i].mask>>k&1;
    send_command(u,(Command){.type=SYNC});
    ui_message(u,sets[i].name);
}

// Water, a wave or a strike right now.
static void tool_call(UI *u) {
    static const char *const text[]={"Water poured in","A big wave is coming","Strike called"};
    int t=u->track, type=u->song.source[t].param[SOURCE_TYPE];
    if (!u->playing || u->looping || !track_enabled(&u->song,t)) { ui_message(u,"Play it first"); return; }
    bool restore=type==DNA && u->held[NAV];
    enqueue(u->queue,(Command){.type=CALL_TOOL,.track=t,.row=type,.restore=restore},NULL);
    if (type==DNA) { ui_message(u,restore ? "DNA restored" : "One letter changed"); return; }
    ui_message(u,text[type-BAMBOO]);
}

// The next set of teeth, table, seedling, switches, break, markers, sky, moon
// or places. All are ordinary settings, so undo takes them back.
static void machine_next(UI *u) {
    static const int teeth[][WHEELS]={{3,5,7,8},{3,4,5,7},{4,6,9,16},{5,7,9,11},{3,4,8,16},{7,8,11,13}};
    int *p=u->song.source[u->track].param, i=0, n=SDL_arraysize(teeth);
    if (p[SOURCE_TYPE]==GEARS) {
        while (i<n && memcmp(p+GEAR_TEETH,teeth[i],sizeof *teeth)) i++;
        memcpy(p+GEAR_TEETH,teeth[i>=n-1 ? 0 : i+1],sizeof *teeth);
        ui_message(u,"Next set of teeth");
    } else {
        static const struct { int field; const char *text; } next[]={
            {PIN_TABLE,"Next table"}, {PLANT_SEED,"New seedling"}, {RUN_START,"Next switches"},
            {CUE_SHOT,"Next break"}, {SKIN_LAYOUT,"Next places"}, {BOLT_SKY,"Next sky"},
            {TIDE_PHASE,"Moon 2 moves ahead"}, {SLIME_PLACES,"Next places"}
        };
        i=p[SOURCE_TYPE]-PINBALL;
        int *v=p+next[i].field;
        *v=(*v+1)%(source_max[next[i].field]+1);
        ui_message(u,next[i].text);
    }
    send_command(u,(Command){.type=SYNC});
}

static void scatter_flies(UI *u) {
    int *v=&u->song.source[u->track].param[SCATTER];
    *v=(*v+1)&65535;
    send_command(u,(Command){.type=SYNC});
    ui_message(u,"Scattered");
}

static void motion_action(UI *u) {
    int *p=u->song.source[u->track].param;
    if (p[SOURCE_TYPE]==DOUBLE_PENDULUM) {
        if (!u->playing || u->looping || !track_enabled(&u->song,u->track)) {
            ui_message(u,"Play the pendulum first"); return;
        }
        p[IMPULSE]=(p[IMPULSE]+1)&65535;
    } else ring_preset(p);
    send_command(u,(Command){.type=SYNC});
}

static void stone_action(UI *u) {
    Source *src=&u->song.source[u->track];
    int *n=&src->param[N_STONES], cell=u->cell_y*STEPS+u->cell_x;
    int i=0;
    while (i<STONES && src->stone[i]!=cell) i++;
    if (i<*n) {
        if (*n==3) { ui_message(u,"Keep at least 3 stones"); return; }
        src->stone[i]=src->stone[--*n];
        src->stone[*n]=cell;
    } else {
        if (*n==STONES) { ui_message(u,"Remove a stone first"); return; }
        if (i<STONES) src->stone[i]=src->stone[*n];
        src->stone[(*n)++]=cell;
    }
    send_command(u,(Command){.type=SYNC});
}

static void draw_action(UI *u, int action) {
    Source *src=&u->song.source[u->track];
    int *p=src->param;
    const Scene *s=&u->live.scene[u->track];
    if (!track_enabled(&u->song,u->track)) { ui_message(u,"Track off"); return; }
    if (action==AUDITION) { u->drawing=!u->drawing; return; }
    if (p[SOURCE_TYPE]==RAIN) {
        if (action==EDIT) stone_action(u);
        else if (action==CLEAR) u->drawing=false;
        return;
    }
    if (action==EDIT) {
        // Base a live stroke on the visible generation. If another edit
        // is in flight, keep working on the newer editor copy instead.
        if (u->playing && s->type==LIFE && s->roll==p[ROLL]) memcpy(src->cells,s->cells,STEPS);
        else life_seed(&u->song,u->track,0,src->cells);
        src->cells[u->cell_x]^=1<<u->cell_y;
    } else if (action==CLEAR) memset(src->cells,0,STEPS);
    else if (action!=RESEED) return;
    p[DRAWN]=action!=RESEED;
    p[ROLL]=(p[ROLL]+1)&65535;
    send_command(u,(Command){.type=SYNC});
}

// The editor and journal stay on the original while audio compares
// immutable copies. Only Keep changes the canonical song.
int vary_tab(int screen) {
    switch (screen) {
    case HOME: return VS_TRACK;
    case SOUND: return VS_SOUND;
    case SOURCE: return VS_TOOL;
    case PHRASE: return VS_PHRASE;
    case CHAIN: return VS_CHAIN;
    case ARRANGE: return VS_SCENE;
    default: return VS_SONG;
    }
}

// Navigation and drawing share the same filtered list of logical rows.
int vary_rows(const VaryPanel *p, int *rows) {
    const Variation *v=&p->edit;
    unsigned mask=vary_groups(v->scope);
    int n=0;
    for (int i=0; i<VAR_GROUP; i++) rows[n++]=i;
    if (p->toggle) rows[n++]=VAR_TARGET;
    for (int i=0; i<V_GROUPS; i++) if (mask&(1u<<i)) rows[n++]=VAR_GROUP+i;
    if (!v->scope || v->scope==VS_SCENE)
        for (int i=0; i<TRACKS; i++) rows[n++]=VAR_TRACK+i;
    else if (mask&(1u<<V_GROOVE)) rows[n++]=VAR_TRACK+v->track;
    rows[n++]=VAR_EXPAND;
    if (p->expanded) for (int i=0; i<V_GROUPS; i++) if (mask&(1u<<i)) rows[n++]=VAR_SEEDS+i;
    return n;
}

static void vary_prompt(UI *u) {
    VaryPanel *p=&u->vary;
    int share=vary_sharing(u->history.current,p->edit);
    p->prompt=share!=V_PRIVATE;
    p->full=share==V_FULL;
    p->edit.copy=p->full ? V_EVERYWHERE : p->prompt ? V_HERE : V_PROTECT;
}

static void vary_toggle(UI *u) {
    VaryPanel *p=&u->vary;
    if (p->preview) { ui_message(u,"Discard before changing target"); return; }
    Variation *v=&p->edit;
    v->scope=v->scope==VS_CHAIN ? VS_PHRASE : VS_CHAIN;
    v->id=v->scope==VS_CHAIN ? selected_chain(u) : selected_phrase(u);
    u->pick=VAR_SEED;
    vary_prompt(u);
}

static void vary_open(UI *u) {
    if (u->notes || u->writing || u->recording || u->capture || u->job.pending ||
        atomic_load(&u->queue->input.state) || atomic_load(&u->queue->ready)) {
        ui_message(u,"Finish recording or export first"); return;
    }
    int scope=vary_tab(u->screen), id=0;
    const Arrangement *a=&u->song.arrangement;
    if (scope==VS_TRACK || scope==VS_TOOL) id=u->track;
    if (scope==VS_SOUND) id=selected_instrument(u);
    if (scope==VS_CHAIN) id=selected_chain(u);
    if (scope==VS_PHRASE) id=selected_phrase(u);
    if (scope==VS_SCENE) id=u->block<a->length ? a->order[u->block] : EMPTY;
    if (id==EMPTY || (scope==VS_TRACK && u->add_tile)) {
        transition(u);
        u->help=true;
        u->controls_help=false;
        return;
    }
    VaryPanel *p=&u->vary;
    if (!p->candidate) p->candidate=malloc(sizeof(Song));
    if (!p->candidate || !u->history.current) { ui_message(u,"No memory for Vary"); return; }
    p->edit=(Variation){.scope=scope,.id=id,.amount=V_MEDIUM,.groups=V_DEFAULT&vary_groups(scope)};
    Variation *v=&p->edit;
    if (*u->song.title && !scope && !u->song.vary.scope) *v=u->song.vary;
    p->slot=scope==VS_SCENE ? u->block : u->playing ? u->live.slot : u->block;
    if (scope) {
        v->track=u->track;
        v->row=row(u);
        v->link=u->cursor[CHAIN];
        if (u->in_scene && (scope==VS_SOUND || scope==VS_TOOL || scope==VS_PHRASE || scope==VS_CHAIN)) {
            v->scene=u->letter+1;
            if (u->playing) v->inherit=u->live.sound_letter+1;
            else for (int i=p->slot-1; i>=0; i--) if (a->scene[a->order[i]].sounds) {
                v->inherit=a->order[i]+1;
                break;
            }
        }
    }
    p->toggle=scope==VS_CHAIN && selected_phrase(u)!=EMPTY;
    vary_prompt(u);
    p->preview=p->compare=p->rebuild=p->expanded=p->edited=false;
    p->started=!u->playing;
    u->picker=VARY_PICKER;
    u->pick=0;
    u->message_until=0;
    transition(u);
}

// A saved variation may have been rearranged since Keep. Never put a
// different order or a different set of generators under a running clock.
static bool vary_compatible(const Song *x, const Song *y) {
    if (memcmp(&x->arrangement,&y->arrangement,offsetof(Arrangement,scene)) ||
        memcmp(x->order,y->order,sizeof x->order) || memcmp(x->chain,y->chain,sizeof x->chain)) return false;
    SceneState base, original;
    scene_capture(&base,x);
    scene_capture(&original,y);
    for (int i=-1; i<x->arrangement.count; i++) {
        const SceneState *a=&base, *b=&original;
        if (i>=0) {
            const SongScene *c=x->arrangement.scene+i, *d=y->arrangement.scene+i;
            if (memcmp(c,d,offsetof(SongScene,caption))) return false;
            a=&c->state; b=&d->state;
        }
        if (a->enabled!=b->enabled || a->rhythm.meter!=b->rhythm.meter) return false;
        for (int t=0; t<TRACKS; t++)
            if (a->source[t].param[SOURCE_TYPE]!=b->source[t].param[SOURCE_TYPE]) return false;
    }
    return true;
}

static bool vary_original(UI *u) {
    VaryPanel *p=&u->vary;
    if (!*u->song.title) return true;
    uint32_t hash=u->song.prior_count ? u->song.prior[0].hash : u->song.vary.hash;
    bool found=hash && p->origin && song_hash(p->origin)==hash;
    if (!p->origin) p->origin=calloc(1,sizeof(Song));
    if (!p->origin) { ui_message(u,"No memory for original"); return false; }
    char path[64], error[96];
    for (int i=0; hash && !found && i<NEW_FILE; i++) {
        song_path(path,i);
        found=song_load(p->origin,path,error,sizeof error) && song_hash(p->origin)==hash;
    }
    if (!found) ui_message(u,"Original missing - load the base song");
    return found;
}

static void vary_send(UI *u, const Song *song, bool scene) {
    VaryPanel *p=&u->vary;
    const Variation *v=&p->edit;
    bool note=p->started && v->scope==VS_SOUND;
    bool loop=p->started && (v->scope==VS_PHRASE || v->scope==VS_CHAIN);
    if (note) release_preview(u);
    Command cmd={.type=VARY_PREVIEW,.scene=scene};
    if ((note || loop) && u->in_scene) { cmd.view=u->letter+1; cmd.row=v->inherit; }
    enqueue(u->queue,cmd,song);
    if (note) {
        u->preview_track=v->track;
        p->note_time=SDL_GetTicks();
        enqueue(u->queue,(Command){.type=PREVIEW,.track=v->track,.instrument=v->id,
                .note=degree_mode(&u->song.tuning) ? u->song.root : 60,.level=90},NULL);
    } else if (!u->playing) {
        u->playing=true;
        u->looping=loop;
        int slot=v->scope==VS_SCENE || v->scope==VS_TOOL ? p->slot : 0;
        int phrase=!loop ? EMPTY : v->scope==VS_CHAIN ? LOOP_CHAIN : LOOP_LINK+v->link;
        enqueue(u->queue,(Command){.type=PLAY,.phrase=phrase,.track=v->scope ? v->track : u->track,
                                  .row=loop ? v->row : 0,.scene=slot},NULL);
    }
}

static void vary_close(UI *u, bool keep) {
    VaryPanel *p=&u->vary;
    if (keep && !p->preview) { ui_message(u,"Press X to preview first"); return; }
    if (keep && !p->rebuild && (!p->candidate->prior_count || p->origin)) {
        if (!p->origin) p->origin=malloc(sizeof(Song));
        if (!p->origin) { ui_message(u,"No memory for original"); return; }
        if (!p->candidate->prior_count) *p->origin=*u->history.current;
        else if (u->song.prior_count==V_HISTORY-1 && song_hash(p->origin)==u->song.prior[0].hash)
            song_variation(p->origin,p->origin,u->song.prior[0],NULL);
    }
    u->picker=NO_PICKER;
    transition(u);
    if (!p->preview) return;
    if (keep) {
        bool scene=u->in_scene;
        u->in_scene=false;
        u->song=*p->candidate;
        history_record(u,"VARY");
        if (scene) show_scene(u,u->playing && u->live.slot>=0 ? u->live.slot : u->block,false);
        if (p->compare || !u->playing) {
            const Song *image=u->playing && !u->looping ? u->history.current : &u->song;
            enqueue(u->queue,(Command){.type=VARY_PREVIEW},image);
        }
        ui_message(u,u->song.title);
    } else if (p->started) {
        if (u->playing) stop(u);
        enqueue(u->queue,(Command){.type=SYNC,.restore=true},&u->song);
    } else {
        enqueue(u->queue,(Command){.type=VARY_PREVIEW,.restore=true},u->history.current);
    }
}

static void vary_action(UI *u, int action) {
    VaryPanel *p=&u->vary;
    Variation *v=&p->edit;
    int row=u->pick, rows[VAR_ROWS+1];
    if (u->picker==VARY_HELP) {
        if (action==CLEAR || action==HELP || action==MENU) u->picker=VARY_PICKER;
        return;
    }
    if (p->prompt) {
        if (action==CLEAR || action==MENU) vary_close(u,false);
        else if (action==HELP) u->picker=VARY_HELP;
        else if (p->toggle && (action==L || action==R)) vary_toggle(u);
        else if (action==EDIT) p->prompt=false;
        else if (!p->full && action<=RIGHT) v->copy=v->copy==V_HERE ? V_EVERYWHERE : V_HERE;
        return;
    }
    if (action==UP || action==DOWN || action==L || action==R) {
        int d=action==UP ? -1 : action==DOWN ? 1 : action==L ? -8 : 8;
        int n=vary_rows(p,rows), i=0;
        while (i<n && rows[i]!=row) i++;
        u->pick=rows[(i+2*n+d)%n];
        return;
    }
    if (action==HELP) { u->picker=VARY_HELP; return; }
    if (!ui_room(u)) return;
    if (action==CLEAR || action==MENU) { vary_close(u,false); return; }
    if (row==VAR_TARGET && (action==LEFT || action==RIGHT || action==EDIT)) { vary_toggle(u); return; }
    if (action==NAV && p->preview) {
        p->compare=!p->compare;
        const Song *base=p->rebuild ? p->origin : u->history.current;
        vary_send(u,p->compare ? base : p->candidate,false);
        return;
    }
    if (action==LEFT || action==RIGHT) {
        int d=action==LEFT ? -1 : 1;
        if (row==VAR_SEED) { v->seed=(v->seed%10000+10000+d)%10000; p->edited=true; }
        else if (row==VAR_AMOUNT) v->amount=(v->amount+3+d)%3;
        else if (row==VAR_EXPAND) p->expanded=!p->expanded;
        else if (row>=VAR_SEEDS) {
            int i=row-VAR_SEEDS;
            unsigned bit=1u<<i;
            uint32_t x=v->overrides&bit ? v->group[i] : v->seed;
            x=(x%10000+10000+d)%10000;
            if (x==v->seed) { v->overrides&=~bit; v->group[i]=0; }
            else { v->overrides|=bit; v->group[i]=x; }
        } else if (row>=VAR_TRACK) {
            unsigned bit=1u<<(row-VAR_TRACK);
            int x=v->locks&bit ? 1 : v->drums&bit ? 2 : 0;
            x=(x+3+d)%3;
            v->locks=(v->locks&~bit)|(x==1 ? bit : 0);
            v->drums=(v->drums&~bit)|(x==2 ? bit : 0);
        } else if (row>=VAR_GROUP) v->groups^=1u<<(row-VAR_GROUP);
        return;
    }
    if (action!=EDIT && action!=AUDITION) return;
    if (action==EDIT && row==VAR_KEEP) { vary_close(u,true); return; }
    if (action==EDIT && row==VAR_EXPAND) { p->expanded=!p->expanded; return; }
    if (action==EDIT && row==VAR_REBUILD) {
        if (!vary_original(u)) return;
        p->rebuild=!!*u->song.title;
    } else {
        if (v->scope || u->song.vary.scope) p->rebuild=false;
        if (action==AUDITION || !p->edited) v->seed=(v->seed+1)%10000;
    }
    const Song *base=p->rebuild ? p->origin : u->history.current;
    char title[48]="Song";
    if (*u->song.title) {
        strcpy(title,u->song.title);
        char *end=strrchr(title,' ');
        if (end && end[1]=='v') *end=0;
    } else if (u->active_file==TUTORIAL_FILE) strcpy(title,"Slip Angle");
    else if (u->active_file==TUTORIAL3_FILE) strcpy(title,"Rime Meridian");
    else if (u->active_file==TUTORIAL4_FILE) strcpy(title,"Slip Angle Wide");
    else if (u->active_file==BATTLE_FILE) strcpy(title,"Proving Ground");
    else if (u->active_file==MACHINES_FILE) strcpy(title,"Greenhouse Clock");
    else if (u->active_file==GAMES_FILE) strcpy(title,"Back Room");
    else if (u->active_file==NATURE_FILE) strcpy(title,"Storm Tide");
    else if (u->active_file==GAME_MENU_FILE) strcpy(title,"Alderan Menu");
    else if (u->active_file==GAME_HANGAR_FILE) strcpy(title,"Ready Room");
    else if (u->active_file==GAME_PATROL_FILE) strcpy(title,"Long Watch");
    else if (u->active_file==GAME_BATTLE_FILE) strcpy(title,"Contact");
    else if (u->active_file==DNA_FILE_ID) strcpy(title,"DNA");
    else if (u->active_file==WEATHER_FILE) strcpy(title,"Harbour Garden");
    else if (u->active_file==KIT_FILE) strcpy(title,"Kit Demo");
    else if (u->active_file==TUTORIAL2_FILE) strcpy(title,"Low Water");
    else if ((unsigned)u->active_file<NEW_FILE) {
        char path[64];
        song_path(path,u->active_file);
        *strrchr(path,'.')=0;
        snprintf(title,sizeof title,"%.34s",path+6);
    }
    if (p->rebuild) {
        Variation last=u->song.vary;
        if (!last.scope && !v->scope) last=*v;
        if (!vary_replay(base,u->history.current,p->candidate,last,title) ||
            !vary_compatible(u->history.current,p->candidate)) {
            // Replay may have overwritten a candidate already queued on
            // audio. Discard that preview too on a layout mismatch.
            if (p->preview) vary_close(u,false);
            p->preview=p->rebuild=false;
            ui_message(u,"Order or tracks changed - load original");
            return;
        }
    } else song_variation(base,p->candidate,*v,title);
    p->preview=true;
    p->compare=p->edited=false;
    vary_send(u,p->candidate,true);
}

static void quick_action(UI *u, int action) {
    int type=u->song.source[u->track].param[SOURCE_TYPE];
    if (action==START) transport(u);
    else if (u->screen==SOUND) {
        if (action==EDIT && (u->sound_row==engine_row(u)-1 || u->held[NAV])) sound_dialog(u,SAVE_SOUND);
        else if (action==EDIT && (u->sound_row==engine_row(u) || (u->sound_row>engine_row(u) &&
                 piece_field(&u->song.instrument[selected_instrument(u)],u->sound_row-engine_row(u))==DRUM_MODEL)))
            u->pick_tap=true;
        else if (action==EDIT && u->sound_row==TONE_ROW) sound_picker(u,TONE_EDITOR);
        else if (action==EDIT && type!=LOOP && u->sound_row<=PRESET) sound_picker(u,PRESET_PICKER);
        else if (type==LOOP && ((action==EDIT && u->sound_row==CATEGORY) || action==AUDITION))
            loop_picker(u,SAMPLE_PICKER);
        else if (action==AUDITION && type==PHRASE_SOURCE && u->sound_row<engine_row(u)) open_steps(u);
        else if (action==AUDITION) preview(u);
    } else if (u->screen==HOME) {
        if (u->add_tile) {
            if (action==EDIT) {
                simple_add(u);
                send_command(u,(Command){.type=SYNC});
                open_picker(u);
            }
            return;
        }
        if (action==EDIT) toggle_mute(u);
        if (action==AUDITION) open_picker(u);
        controls(u);
    } else if (u->screen==SONG && ((u->song_row==PUMP_ROW && action==AUDITION) ||
               (u->song_row==COMP_ROW && action==EDIT))) {
        u->picker=FX_PICKER;
        u->pick=u->song_row==COMP_ROW ? compressor_preset(&u->song)%COMP_PRESETS : u->song.fx[PUMP_KEY];
        transition(u);
    } else if (u->screen==SONG && u->song_row==PUMP_ROW && action==EDIT) {
        int *f=u->song.fx;
        if (!f[PUMP_KEY]) {
            for (int t=0; t<TRACKS; t++) if (track_enabled(&u->song,t)) { f[PUMP_KEY]=t+1; break; }
            if (!f[PUMP_KEY]) { ui_message(u,"Add a track first"); return; }
        }
        f[PUMP_ON]=!f[PUMP_ON];
        if (f[PUMP_ON] && !f[PUMP_MASK]) f[PUMP_MASK]=TRACK_MASK;
        send_command(u,(Command){.type=SYNC});
    } else if (u->screen==SONG && action==EDIT) {
        if (u->song_row==VARY_ROW) vary_open(u);
        if (u->song_row==SCALE_ROW) open_scales(u);
        if (u->song_row==MIDI_OUT_ROW) open_midi(u);
        if (u->song_row==RHYTHM_ROW) open_rhythm(u,false);
        if (u->song_row==CHORDS_ROW) open_chords(u);
    }
}

// Treat the shoulder as a modifier from the first direction. A held
// direction repeats the jump, and releasing the shoulder never changes tabs.
static void jump_list(UI *u, int d) {
    if (u->screen==BUS) {
        int group=fx_group(u->cursor[BUS]);
        u->cursor[BUS]=fx_first[(group+d+FX_GROUPS)%FX_GROUPS];
    } else if (u->screen==SOUND) {
        int y=u->sound_row, next=bound(y+SOUND_PAGE_ROWS*d,0,sound_rows(u)-1);
        if ((y<engine_row(u) && next>engine_row(u)) || (y>engine_row(u) && next<engine_row(u))) next=engine_row(u);
        u->sound_row=next;
    } else if (u->screen==SONG) {
        u->song_row=bound(u->song_row+4*d,0,SONG_ROWS-1);
    } else {
        int type=u->song.source[u->track].param[SOURCE_TYPE];
        int last=source_rows(type)+source_extra(type)+1;
        u->cursor[SOURCE]=bound(u->cursor[SOURCE]+d*tool_page_size(u),0,last);
    }
}

static void move(UI *u, int action) {
    if (u->picker==VARY_PICKER || u->picker==VARY_HELP) vary_action(u,action);
    else if (u->menu) menu_action(u,action);
    else if (u->picker) picker_action(u,action);
    else if (u->deck.open) deck_action(u,action);
    else if (u->screen==SAMPLE_PAGE) ui_input_action(u,action);
    else if (u->screen==ARRANGE) arrange_action(u,action);
    else if (u->screen==VIEW) return;
    else if (page_list(u) && !u->drawing && action<=DOWN && (u->held[L] || u->held[R])) {
        u->consumed[L]=u->held[L];
        u->consumed[R]=u->held[R];
        jump_list(u,action==UP ? -1 : 1);
    } else if (u->screen==HOME || u->screen==SONG || u->screen==SOUND) quick_direction(u,action);
    else direction(u,action);
}

// Keep encoder detents on the ordinary editing paths. On grids
// a horizontal button alone would change the column or track.
void stick_edit(UI *u, int action, int detents) {
    if (u->help) return;
    int gesture=detents ? TURN_GESTURE : MOVE_GESTURE+action;
    if (gesture!=u->history.gesture) u->history.join=false;
    u->history.gesture=gesture;
    if (!detents) { move(u,action); return; }
    Sticks *s=&u->sticks;
    int picker=u->picker;
    s->turning=true;
    for (int i=0; i<detents && picker==u->picker; i++) {
        if (u->menu || u->picker || (u->screen<SEQUENCE && u->screen!=SOURCE) || u->drawing) move(u,action);
        else if (ui_room(u)) {
            u->pick_tap=false;
            change(u,action==RIGHT ? 1 : -1,false,false);
        }
    }
    s->turning=false;
    if (s->sync) {
        s->sync=false;
        send_command(u,(Command){.type=SYNC});
    }
}

void ui_tap_tempo(UI *u, Uint32 now) {
    if (u->taps && now-u->tap[u->taps-1]>2000) u->taps=0;
    if (u->taps==8) {
        memmove(u->tap,u->tap+1,7*sizeof *u->tap);
        u->taps--;
    }
    u->tap[u->taps++]=now;
    u->tap_until=now+2000;
    if (u->taps<2) return;
    Uint32 elapsed=now-u->tap[0];
    int bpm=elapsed ? (60000*(u->taps-1)+elapsed/2)/elapsed : 300;
    u->song.bpm=bound(bpm,40,300);
    send_command(u,(Command){.type=SYNC});
}

// Resolve on the first release too: an input event can precede the
// frame that would detect the hold. Never toggle on the way to settings.
static void click_shortcut(UI *u, Uint32 now) {
    u->click_pending=false;
    if (now-u->click_since<HOLD_MS) {
        if (ui_room(u)) {
            u->song.rhythm.click^=1;
            send_command(u,(Command){.type=SYNC});
        }
    } else if (!u->menu && !u->deck.open && !u->sampler.dialog && !u->layer &&
               u->picker!=CLICK_EDITOR && u->picker!=BUTTON_CONFIRM && u->picker!=STICK_SETUP) {
        u->previous_picker=u->picker;
        u->previous_pick=u->pick;
        u->quick_click=true;
        u->picker=CLICK_EDITOR;
        u->pick=CLICK_ON;
        transition(u);
    }
}

enum { RENEW_MS=600 };
static void transfer_x(UI *u, Uint32 now) {
    u->transfer.x_pending=false;
    transfer_refresh(u,now-u->transfer.x_since>=RENEW_MS);
}

void ui_action(UI *u, int action, bool down) {
    if (down==u->held[action]) return;
    if (!down && action==AUDITION && u->strum_preview) release_preview(u);
    if (down) receive_lessons(u);
    u->history.join=false;
    u->history.gesture=down && action<=RIGHT ? action+1 : 0;
    if (down) u->song_end=false;
    Uint32 now=SDL_GetTicks();
    if (down && u->screen==VIEW && u->view.fullscreen && action!=AUDITION &&
        action!=START && action!=LEFT && action!=RIGHT) u->view.reveal=now+2400;
    u->held[action]=down;
    bool consumed=u->consumed[action];
    if (!down) u->consumed[action]=false;
    if (down && action!=EDIT) u->pick_tap=false;
    if (!down && (action==MENU || action==EDIT)) atomic_store(&u->queue->fill,0);
    Sticks *s=&u->sticks;
    Deck *d=&u->deck;
    if (u->picker==VARY_PICKER || u->picker==VARY_HELP) {
        if (down) {
            u->consumed[action]=action>RIGHT;
            u->repeat=now+340;
            vary_action(u,action);
        }
        return;
    }
    if (d->prompt) {
        if (!down) return;
        u->consumed[action]=true;
        if (action==CLEAR || action==MENU) d->prompt=ASK_NONE;
        else if (action==EDIT && ui_room(u)) {
            if (d->prompt==ASK_QUIT) u->quit=true;
            else if (d->prompt==ASK_LOAD) file_action(u,false);
            else if (d->prompt==ASK_CLEAR) deck_clear(u);
            else if (d->prompt==ASK_DELETE) deck_action(u,EDIT);
            else if (d->prompt==ASK_FORGET) forget_notes(u);
            else if (d->prompt==ASK_MOVES || d->prompt==ASK_REPLACE) stick_panel(u,AUDITION);
            else if (d->prompt==ASK_UPDATE) arrange_action(u,AUDITION);
            else if (d->prompt==ASK_PATTERN) motion_action(u);
            else if (d->prompt==ASK_SEED) cell_action(u);
            else if (d->prompt==ASK_TEMPO) {
                u->song.bpm=tempo_choice(u->bank->tempo[d->slot],d->octave);
                ui_sync(u);
                ui_message(u,"Song tempo set");
            }
            d->prompt=ASK_NONE;
        } else if (d->prompt==ASK_TEMPO && (action==LEFT || action==RIGHT)) {
            int choice=bound(d->octave+(action==LEFT ? -1 : 1),-1,1);
            int bpm=tempo_choice(u->bank->tempo[d->slot],choice);
            if (bpm>=40 && bpm<=300) d->octave=choice;
        }
        return;
    }
    // Poll the transport acknowledgement before the first downbeat pad
    // press. Input events normally arrive just before ui_update.
    if (u->lead && down) ui_receive(u);
    if (u->lead && down) {
        u->consumed[action]=true;
        if ((action==CLEAR || action==START) && ui_room(u)) {
            if (u->lead==LEAD_NOTES) u->notes=false;
            stop(u);
            if (u->lead==LEAD_JAM || u->lead==LEAD_LIVE) ui_jam(u);
            u->lead=u->remaining=0;
            ui_message(u,"Count-in cancelled");
        }
        return;
    }
    if (u->transfer.open) {
        Transfer *t=&u->transfer;
        if (action!=AUDITION && down) t->x_pending=false;
        if (action==AUDITION && !t->help) {
            if (down) {
                u->consumed[action]=true;
                t->x_pending=true;
                t->x_since=now;
            } else if (t->x_pending) transfer_x(u,now);
        } else if (action==MENU) {
            if (down) u->menu_since=now;
            else if (!consumed) { u->transfer.open=false; transition(u); }
        } else if (down) {
            u->consumed[action]=true;
            if (action==HELP) u->transfer.help=!u->transfer.help;
            else if (action==CLEAR) {
                if (u->transfer.help) u->transfer.help=false;
                else { u->transfer.open=false; transition(u); }
            } else if (action==EDIT && !u->transfer.help) transfer_toggle(u);
            else if (action==START && ui_room(u)) {
                if (u->held[MENU]) { u->consumed[MENU]=true; ui_jam(u); }
                else transport(u);
            }
        }
        return;
    }
    // Menu is a modifier even in pickers. Defer their back action until
    // release, leaving the existing Menu + L/R virtual sticks in control.
    if (u->click_pending && !down && (action==UP || action==MENU)) {
        click_shortcut(u,now);
        return;
    }
    if (action==MENU && consumed) return;
    if (u->help) {
        if (down && (action==LEFT || action==RIGHT)) u->controls_help=!u->controls_help;
        if (down && (action==HELP || action==CLEAR || action==MENU)) {
            u->help=false;
            memcpy(u->consumed,u->held,sizeof u->held);
        }
        return;
    }
    if (down && action==START && u->held[NAV] && !u->layer) {
        u->exit_since=now;
        return;
    }
    if (down && action==EDIT && u->held[MENU] && !s->combo && !u->layer && !u->menu &&
        !u->deck.open && !u->job.pending && !u->sampler.dialog) {
        u->consumed[MENU]=u->consumed[EDIT]=true;
        atomic_store(&u->queue->fill,1);
        return;
    }
    if (down && u->held[MENU] && action<=RIGHT && !s->combo && !u->job.pending) {
        u->consumed[MENU]=u->consumed[action]=true;
        if (action>=LEFT) { ui_history(u,action==RIGHT); return; }
        if (!ui_room(u)) return;
        if (action==UP) {
            u->click_since=now;
            u->click_pending=true;
        } else ui_tap_tempo(u,now);
        return;
    }
    if (action==MENU && (u->picker || (u->screen==SAMPLE_PAGE && u->sampler.dialog && !u->menu))) {
        if (down) u->menu_since=now;
        else if (u->menu) menu_action(u,MENU);
        else if (u->picker) picker_action(u,MENU);
        else ui_input_action(u,CLEAR);
        return;
    }
    if (stick_home(u) && !u->add_tile && down && u->held[MENU] &&
        (action==L || action==R || action==AUDITION || action==HELP)) {
        u->consumed[MENU]=u->consumed[action]=true;
        s->seen=true;
        if (action==HELP) open_moves(u);
        else if (action==AUDITION) stick_mode(u);
        else {
            s->combo=1+action-L;
            u->effect[action-L]=false;
            controls(u);
        }
        return;
    }
    if (s->combo) {
        if (action==L+s->combo-1 && !down) {
            memset(s->virtual,0,sizeof s->virtual);
            s->combo=0;
            return;
        }
        if (action<=EDIT) {
            if (down && action==EDIT) stick_click(u,s->combo-1);
            if (down && action<=RIGHT) stick_direction(u,action);
            u->consumed[action]=down;
            return;
        }
    }

    if (down && action==HELP && u->held[NAV] && !u->consumed[NAV] && !u->menu && !u->picker &&
        !u->keys && !u->layer && !d->open && vary_tab(u->screen)) {
        vary_open(u);
        return;
    }
    if (down && action==HELP && !u->layer && !u->job.pending && !d->open &&
        (!u->keys || u->menu || u->held[MENU] || u->picker) && !(u->menu==PAGES && u->item==TRANSFER) &&
        u->picker!=MIDI_EDITOR && u->picker!=MIDI_HELP && u->picker!=STICK_EDITOR &&
        u->picker!=STICK_HELP && u->picker!=STEP_EDITOR && u->picker!=STEP_HELP && u->picker!=STRUM_EDITOR && u->picker!=STRUM_HELP &&
        u->picker!=ARPEG_EDITOR && u->picker!=ARPEG_HELP &&
        !(u->screen==SAMPLE_PAGE && (u->sampler.dialog==AUTO_SETUP || u->sampler.dialog==AUTO_HELP))) {
        bool drawing=u->drawing;
        transition(u);
        u->drawing=drawing;
        u->controls_help=u->menu==PAGES && !(u->keys && u->item==KEYS_MODE);
        u->help=true;
        return;
    }
    // On rows where A opens a list or commits a value, wait for release.
    // Otherwise holding A to clear would edit or leave the row before B.
    bool reset_editor=u->picker==STEP_EDITOR || u->picker==CLICK_EDITOR || u->picker==RHYTHM_EDITOR ||
                      u->picker==CHORD_EDITOR || u->picker==TUNING_PICKER;
    bool draw_life=u->drawing && u->song.source[u->track].param[SOURCE_TYPE]==LIFE;
    if (action==EDIT && !u->held[NAV] && !u->menu && !u->keys && !d->open &&
        (reset_editor || (!u->picker && (u->screen==ARRANGE || draw_life)))) {
        if (down) u->pick_tap=true;
        else if (u->pick_tap && !consumed && ui_room(u)) {
            u->pick_tap=false;
            if (reset_editor) picker_action(u,EDIT);
            else if (u->drawing) draw_action(u,EDIT);
            else arrange_action(u,EDIT);
        }
        return;
    }
    bool reset=(u->held[EDIT] && !u->consumed[EDIT]) || (u->held[NAV] && !u->consumed[NAV]);
    if (u->picker) {
        if (down) {
            if (action==CLEAR && reset && !u->menu && reset_editor) action=RESET_FIELD;
            if (u->menu) menu_action(u,action);
            else picker_action(u,action);
            if (action<=RIGHT) u->repeat=now+350;
        }
        return;
    }
    if (action==START && down && u->held[MENU] && !u->menu && !u->job.pending && u->sampler.dialog<AUTO_SETUP) {
        u->consumed[MENU]=u->consumed[START]=true;
        ui_jam(u);
        return;
    }
    if (d->open) {
        if (action==MENU) {
            if (down) u->menu_since=now;
            else if (!consumed) deck_action(u,MENU);
        } else if (down) {
            if (action==START && !d->help && !d->mapping && ui_room(u)) transport(u);
            else deck_action(u,action);
            if (action<=RIGHT) u->repeat=now+350;
        }
        return;
    }
    if (u->screen==SAMPLE_PAGE && u->sampler.dialog && !u->menu) {
        if (down) ui_input_action(u,action);
        if (down && action<=RIGHT) u->repeat=now+350;
        return;
    }
    if (action==MENU) {
        if (consumed) return;
        if (down) u->menu_since=now;
        else if (now-u->menu_since>=1000) ui_request_quit(u);
        else if (!u->job.pending) {
            if (u->menu) menu_action(u,MENU);
            else {
                u->menu=PAGES;
                u->item=u->keys ? KEYS_MODE : u->screen==EXPORT ? EXPORT_WAV : u->screen;
                transition(u);
            }
        }
        return;
    }
    if (u->job.pending) {
        if (down && action==CLEAR && u->job.usb) atomic_store(&u->job.cancel,true);
        u->consumed[action]=down;
        return;
    }
    if (!u->menu && u->keys) {
        if (!down && consumed) return;
        if (action<=HELP) ui_pad(u,action,down);
        else if (down && (action==L || action==R)) {
            const Instrument *a=&u->song.instrument[simple_patch(&u->song,u->track)];
            if (u->strum_keys[u->track] && plucked(a)) u->live_shape^=4;
            else if (fixed_pads(a->orch.model)) return;
            else if (a->slices.count>1) u->octave=action==R;
            else u->octave=bound(u->octave+(action==L ? -1 : 1),-5,5);
        }
        else if (down && ui_room(u)) {
            if (action==NAV) ui_notes(u);
            if (action==START) transport(u);
        }
        return;
    }
    if (down && !u->menu && !u->layer && u->held[NAV] && !u->consumed[NAV] &&
        (action==LEFT || action==RIGHT) && u->screen!=EXPORT) {
        int d=action==LEFT ? -1 : 1;
        if (u->screen==BUS) u->cursor[BUS]=fx_first[(fx_group(u->cursor[BUS])+FX_GROUPS+d)%FX_GROUPS];
        else page(u,(u->screen+TABS+d)%TABS);
        u->consumed[NAV]=false;
        return;
    }
    if (!u->menu && u->screen==VIEW) {
        if (!down) return;
        if (action==LEFT || action==RIGHT) {
            int d=action==LEFT ? -1 : 1;
            u->prefs.view_mode=(u->prefs.view_mode+VIEW_MODES+d)%VIEW_MODES;
            settings_save(u);
        } else if (action==AUDITION) {
            u->view.fullscreen=!u->view.fullscreen;
            u->view.reveal=now;
        } else if (action==CLEAR) page(u,HOME);
        else if (action==L || action==R) cycle(u,action==L ? -1 : 1);
        else if (action==START && ui_room(u)) transport(u);
        return;
    }
    if (!u->menu && u->screen==SAMPLE_PAGE) {
        Sampler *a=&u->sampler;
        if (action==L || action==R) {
            if (down) u->shoulder[action-L]=now;
            else if (!consumed && now-u->shoulder[action-L]<HOLD_MS) {
                cycle(u,action==L ? -1 : 1);
            }
        } else if (down) {
            if (action==CLEAR) {
                if (a->hearing) library_hear(u,false);
                else if (a->panel>=EDIT_PANEL) library_open(u,LIB_PANEL);
                else page(u,HOME);
            } else if (action==START && ui_room(u)) transport(u);
            else ui_input_action(u,action);
            if (action<=RIGHT) u->repeat=now+350;
        }
        return;
    }
    if (!u->menu && u->screen==BUS && !u->help &&
        action==AUDITION && down && !u->held[NAV]) u->layer=true;
    if (u->layer) {
        if (action==AUDITION && !down) u->layer=false;
        if (down && track_enabled(&u->song,u->track)) {
            if (action==START) toggle_mute(u);
            if (action==NAV) u->solo^=1<<u->track;
        }
        u->consumed[action]=down;
        controls(u);
        return;
    }
    if (action==L || action==R) {
        if (!u->menu && u->screen==EXPORT && down && u->job.usb && !u->job.error) {
            int n=u->job.set.files;
            u->job.preview=(u->job.preview+n+(action==L ? -1 : 1))%n;
        }
        if (u->menu || u->screen==EXPORT) return;
        if (down) {
            u->shoulder[action-L]=now;
            if (!stick_home(u) && !page_list(u)) cycle(u,action==L ? -1 : 1);
        } else if (page_list(u) && !consumed) {
            cycle(u,action==L ? -1 : 1);
        } else if (stick_home(u) && !consumed) {
            bool active=u->effect[action-L];
            u->effect[action-L]=false;
            if (action==R) u->filter=0;
            for (int i=UP; i<=RIGHT; i++) if (u->held[i]) u->consumed[i]=true;
            if (!active && now-u->shoulder[action-L]<HOLD_MS) cycle(u,action==L ? -1 : 1);
            controls(u);
        }
        return;
    }
    if (!down) {
        if (action==EDIT && u->pick_tap && !consumed && ui_room(u)) {
            if (u->screen==EXPORT) open_export_choice(u);
            else if (u->screen==SOUND) sound_picker(u,u->sound_row==engine_row(u) ? ENGINE_PICKER : MODEL_PICKER);
            else if (u->screen==BUS) {
                u->picker=FX_PICKER;
                int row=u->cursor[BUS];
                u->pick=row==AMP_ROW ? amp_choice(u->song.amp+u->track)%(AMP_PRESETS+1) : fx_choice(&u->song,row);
                transition(u);
            } else if (u->cursor[SOURCE]==LOOP_LENGTH_ROW) loop_picker(u,LENGTH_PICKER);
            else if (u->cursor[SOURCE]==LOOP_LENGTH_ROW+L_START-L_LENGTH) loop_picker(u,SLICE_PICKER);
            else if (u->cursor[SOURCE]==SOURCE_SCALE_ROW) open_scales(u);
            else open_picker(u);
        }
        if (action==AUDITION) release_preview(u);
        if (stick_home(u)) controls(u);
        return;
    }
    if (action<=RIGHT) {
        move(u,action);
        u->repeat=now+350;
    } else if (u->menu) menu_action(u,action);
    else if (action==CLEAR) {
        if (u->drawing) {
            if (reset && ui_room(u)) draw_action(u,CLEAR);
            else u->drawing=false;
        } else if (reset && u->screen!=HOME) {
            if (u->screen==ARRANGE && u->song.arrangement.length && ui_room(u)) arrange_action(u,CLEAR);
            else if (ui_room(u)) change(u,0,false,true);
        } else if (u->screen==HOME) controls(u);
        else page(u,HOME);
    } else if (stick_home(u) && action==NAV) controls(u);
    else if (!ui_room(u)) return;
    else if (action==AUDITION && (u->screen==SOURCE || (u->screen==SOUND && !u->step_sound)) &&
             u->song.source[u->track].param[SOURCE_TYPE]==DNA) tool_call(u);
    else if (action==AUDITION && !u->held[NAV] &&
             ((u->screen==SONG && u->song_row==TEMPO_ROW) ||
              (u->screen==SEQUENCE && u->cursor[SEQUENCE]==1))) ui_tap_tempo(u,now);
    else if (action==EDIT && u->held[NAV] && u->song.source[u->track].param[SOURCE_TYPE]==LOOP &&
             (u->screen==SOUND || u->screen==SOURCE)) {
        const int *p=u->song.source[u->track].param;
        tempo_prompt(u,u->song.instrument[p[PATCH_ID]].param[SLOT]);
    } else if (u->screen==HOME || u->screen==SOUND || u->screen==SONG) quick_action(u,action);
    else if (u->screen==ARRANGE) arrange_action(u,action);
    else if (u->held[NAV] && !u->consumed[NAV]) {
        if (action==EDIT && u->drawing && u->song.source[u->track].param[SOURCE_TYPE]==LIFE) draw_action(u,RESEED);
        else if (action==EDIT && u->screen==PHRASE) open_steps(u);
        else if (action==AUDITION && u->screen==PHRASE && selected_phrase(u)!=EMPTY &&
                 track_enabled(&u->song,u->track) && !u->song.source[u->track].param[SOURCE_TYPE]) {
            page(u,SOUND);
            u->step_sound=true;
            u->sound_row=engine_row(u);
        }
        else if (action==AUDITION && u->screen==SEQUENCE) open_midi(u);
        else if (action==EDIT && u->screen==SEQUENCE) page(u,ARRANGE);
        else if (action==AUDITION && u->screen==BUS && u->last_patch>=0 && track_enabled(&u->song,u->track)) {
            u->preview_track=u->track;
            send_command(u,(Command){.type=PREVIEW,.track=u->track,.note=60,
                                      .instrument=u->last_patch,.level=100});
        }
    } else if (u->screen==EXPORT && action==EDIT &&
               (u->job.usb || u->cursor[EXPORT]==EXPORT_FIELDS)) u->pick_tap=true;
    else if (u->screen==BUS && action==EDIT && (fx_list(u->cursor[BUS]) || u->cursor[BUS]==AMP_ROW)) u->pick_tap=true;
    else if (u->screen==SOURCE && u->song.source[u->track].param[SOURCE_TYPE]==LOOP &&
             (action==AUDITION || (action==EDIT && u->cursor[SOURCE]==LOOP_SAMPLE_ROW)))
        loop_picker(u,SAMPLE_PICKER);
    else if (u->screen==SOURCE && action==EDIT && u->song.source[u->track].param[SOURCE_TYPE]==LOOP &&
             (source_field(u,u->cursor[SOURCE])==L_LENGTH || source_field(u,u->cursor[SOURCE])==L_START))
        u->pick_tap=true;
    else if (u->screen==SOURCE && action==AUDITION && u->song.source[u->track].param[SOURCE_TYPE]==MARKOV)
        d->prompt=ASK_FORGET;
    else if (u->screen==SOURCE && action==AUDITION && u->song.source[u->track].param[SOURCE_TYPE]==BATTLE)
        hear_next(u);
    else if (u->screen==SOURCE && action==AUDITION && u->song.source[u->track].param[SOURCE_TYPE]>=BAMBOO)
        tool_call(u);
    else if (u->screen==SOURCE && action==AUDITION && u->song.source[u->track].param[SOURCE_TYPE]>=GEARS)
        machine_next(u);
    else if (u->screen==SOURCE && action==AUDITION && u->song.source[u->track].param[SOURCE_TYPE]==AUTOMATON) {
        if (source_field(u,u->cursor[SOURCE])==CELL_SEED) d->prompt=ASK_SEED;
        else cell_action(u);
    }
    else if (u->screen==SOURCE && action==AUDITION && u->song.source[u->track].param[SOURCE_TYPE]==FIREFLIES)
        scatter_flies(u);
    else if (u->screen==SOURCE && action==AUDITION &&
             (u->song.source[u->track].param[SOURCE_TYPE]==DOUBLE_PENDULUM ||
              u->song.source[u->track].param[SOURCE_TYPE]==RINGS)) {
        if (u->song.source[u->track].param[SOURCE_TYPE]==RINGS) d->prompt=ASK_PATTERN;
        else motion_action(u);
    }
    else if (u->screen==SOURCE && (u->song.source[u->track].param[SOURCE_TYPE]==LIFE ||
                                    u->song.source[u->track].param[SOURCE_TYPE]==RAIN) &&
             (action==AUDITION || (u->drawing && action>=EDIT && action<=HELP))) draw_action(u,action);
    else if (action==EDIT && u->screen==SOURCE &&
             arpeg_row(u->song.source[u->track].param[SOURCE_TYPE],u->cursor[SOURCE]))
        sound_picker(u,ARPEG_EDITOR);
    else if (action==EDIT && u->screen==SOURCE &&
             u->cursor[SOURCE]==source_rows(u->song.source[u->track].param[SOURCE_TYPE])+
                                source_extra(u->song.source[u->track].param[SOURCE_TYPE]))
        open_chords(u);
    else if (action==EDIT && u->screen==SOURCE && (!u->cursor[SOURCE] || u->cursor[SOURCE]==SOURCE_SCALE_ROW)) u->pick_tap=true;
    else if (action==EDIT && u->screen==SOURCE &&
             u->cursor[SOURCE]==source_rows(u->song.source[u->track].param[SOURCE_TYPE])+
                                source_extra(u->song.source[u->track].param[SOURCE_TYPE])+1)
        open_rhythm(u,true);
    else if (action==AUDITION) preview(u);
    else if (action==START) {
        if (u->screen==EXPORT) ui_export(u);
        else transport(u);
    }
}

// Called once per presented frame. The transport clock already accounts
// for tempo changes, meter, phrase loops and scene restarts.
void view_frame(UI *u, Uint32 now) {
    View *v=&u->view;
    v->now=now;
    uint64_t clock=u->playing ? u->live.tempo_clock : 0;
    const Meter *m=&meters[u->song.rhythm.meter];
    unsigned unit=m->unit*STEP_UNITS;
    v->bar=clock/bar_units(&u->song)+1;
    v->beat=clock/unit%m->beats+1;
    v->pulse=u->playing ? (v->beat==1 ? 1 : .48f)*expf(-6.f*(clock%unit)/unit) : 0;
    if (!v->active) return;
    float dt=v->last ? fminf(.25f,(now-v->last)*.001f) : 1.f/30;
    v->last=now;
    if (view_pull(&u->queue->view,v->analysis.pcm,FFT_N)) view_analyse(&v->analysis,dt);
}

static void view_sync(UI *u) {
    View *v=&u->view;
    bool active=false;
    if (u->screen==VIEW && stick_home(u)) {
        active=u->playing || u->lead || u->sampler.monitor || u->live.loop.state!=LP_STOP;
        // MIDI and release tails can sound with the transport stopped.
        for (int t=0; !active && t<TRACKS; t++) active=u->meter[t]>.001f;
    }
    if (active==v->active) return;
    v->active=active;
    ViewTap *tap=&u->queue->view;
    if (active) view_pull(tap,NULL,0);
    atomic_store_explicit(&tap->enabled,active,memory_order_relaxed);
    if (!active) {
        memset(&v->analysis,0,sizeof v->analysis);
        v->last=0;
    }
}

// Only the UI tracks reading time. A repeated letter is a new visit.
static void captions(UI *u, Uint32 now) {
    int preview=u->screen==ARRANGE && !u->arrange_row ? u->block+1 : 0;
    if (preview!=u->cue.preview) {
        u->cue.preview=preview;
        u->cue.since=now;
    }
    const Snapshot *s=&u->live;
    if (!u->prefs.captions || !u->playing || u->looping || u->lead ||
        s->transport!=u->queue->requested || s->slot==EMPTY ||
        (unsigned)s->letter>=(unsigned)u->song.arrangement.count) {
        u->cue.index=u->cue.bar=0;
        return;
    }
    if (u->cue.transport!=s->transport || u->cue.revision!=s->revision) {
        u->cue.index=u->cue.bar=0;
        u->cue.transport=s->transport;
        u->cue.revision=s->revision;
    }
    const Caption *list=u->song.arrangement.scene[s->letter].caption;
    for (int i=0; i<CAPTIONS; i++) if (list[i].bar>u->cue.bar && list[i].bar<=s->bar+1) {
        u->cue.index=i+1;
        u->cue.elapsed=0;
        u->cue.last=now;
    }
    u->cue.bar=s->bar+1;
    bool busy=u->help || (u->screen==VIEW && u->view.fullscreen) ||
        (u->screen==SAMPLE_PAGE && u->sampler.work.thread) ||
        (u->tap_until && !SDL_TICKS_PASSED(now,u->tap_until)) ||
        (u->message_until && !SDL_TICKS_PASSED(now,u->message_until)) ||
        (u->saved_until && !SDL_TICKS_PASSED(now,u->saved_until));
    if (!busy && u->cue.index) {
        u->cue.elapsed+=now-u->cue.last;
        if (u->cue.elapsed>=7200) u->cue.index=0;
    }
    u->cue.last=now;
}

void ui_update(UI *u) {
    ui_receive(u);
    static const char warning[]="Many amps - watch CPU for dropouts";
    bool heavy=amp_count(&u->song)>AMP_BUDGET;
    if (heavy && !u->amp_warned) ui_message(u,warning);
    if (!heavy && u->amp_warned && !strcmp(u->message,warning)) u->message_until=0;
    u->amp_warned=heavy;
    view_sync(u);
    captions(u,SDL_GetTicks());
    if (u->lead || u->deck.prompt) return;
    Uint32 now=SDL_GetTicks();
    Sticks *s=&u->sticks;
    if ((u->picker==VARY_PICKER || u->picker==VARY_HELP) && u->preview_track>=0 &&
        now-u->vary.note_time>=320 && ui_room(u)) release_preview(u);
    Uint32 elapsed=now-s->last;
    s->last=now;
    s->fraction+=60*(elapsed>50 ? 50 : elapsed);
    while (s->fraction>=1000) {
        s->fraction-=1000;
        if (s->available || s->seen) stick_tick(u);
    }
    if (u->click_pending && now-u->click_since>=HOLD_MS) click_shortcut(u,now);
    if (u->held[MENU] && !u->consumed[MENU] && now-u->menu_since>=1000) {
        ui_request_quit(u);
        return;
    }
    if (u->transfer.open) {
        if (u->transfer.x_pending && u->held[AUDITION] && now-u->transfer.x_since>=RENEW_MS)
            transfer_x(u,now);
        return;
    }
    if (!u->layer && !u->consumed[START] && !u->consumed[NAV] && u->held[NAV] && u->held[START]) {
        if (!u->exit_since) u->exit_since=now;
        else if (now-u->exit_since>=1000) { ui_request_quit(u); return; }
    } else u->exit_since=0;
    if (u->screen==HOME && stick_home(u)) for (int i=L; i<=R; i++) {
        if (u->held[i] && !u->consumed[i] && !u->effect[i-L] && now-u->shoulder[i-L]>=HOLD_MS) {
            u->effect[i-L]=true;
            controls(u);
        }
    }
    if ((!u->keys || u->menu) && !u->job.pending && !u->layer && !u->help && !u->held[NAV] &&
        SDL_TICKS_PASSED(now,u->repeat)) {
        for (int i=UP; i<=RIGHT; i++) if (u->held[i] && !u->consumed[i]) move(u,i);
        u->repeat=now+85;
    }
}
