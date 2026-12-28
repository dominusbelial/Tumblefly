// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_QUEUE_H
#define TUMBLEFLY_QUEUE_H
#include "../engine/looper.h"
#include "../engine/midi_out.h"
#include "../engine/sound.h"
#include "../engine/tools.h"
#include "view_tap.h"
#include <stdatomic.h>
#include <string.h>

_Static_assert(ATOMIC_INT_LOCK_FREE==2, "Requires lock-free integer atomics");
enum { SYNC, BROWSE, PREVIEW_CHORD, PREVIEW_SCALE, SET_SCALE, PLAY, STOP, PREVIEW, RELEASE_KEY, RECORD, WRITE_FX, ARM, CANCEL_TAPE, HEAR, INSTALL, EXPORT_STOP, PAD_ON, PAD_OFF, PAD_RESET, PAD_LEAVE, NOTES_ARM, NOTES_END, SET_ORDER, QUEUE_SCENE, INSTALL_MAP, CLICK_CONFIG, LIVE_LOOP, VARY_PREVIEW, STRUM_ON, STRUM_OFF, CALL_TOOL };
enum { NO_LEAD, LEAD_PLAY, LEAD_JAM, LEAD_LIVE, LEAD_NOTES, LEAD_LOOP };
typedef struct {
    int type, track, row, phrase, note, instrument, level, length;
    unsigned id, lesson_epoch;
    int strings[VOICES];
    uint64_t grid; // SYNC pages changed since the preceding snapshot
    int lead;
    ClickSettings click;
    Sample sample;
    Tempo tempo;
    KeyMap *map;
    Looper *looper;
    bool preview, restore, restart; // History cancels picker previews. Rebuild changed orders from their base.
    int view; // Stopped audition scene + 1
    int scene; // Edited letter + 1, zero for ordinary commands
} Command;
enum { CAPACITY=16, MIDI_RING=512, MUTE_SHIFT=14, SOLO_SHIFT=MUTE_SHIFT+TRACKS };
_Static_assert(SOLO_SHIFT+TRACKS<=32,"Live controls must fit one atomic word");
typedef struct {
    LoopView loop;
    unsigned position;
    unsigned revision, transport;
    int slot, letter, sound_letter, queued, bar;
    bool finished, varying;
    uint64_t frame, tempo_clock;
    Scene scene[TRACKS];
    float input[INPUTS], peak[TRACKS], cpu, reduction;
    int recorded, captured, chord, bar_step, remaining;
    unsigned local[TRACKS], phase[TRACKS];
    Performance fx;
    unsigned pad[TRACKS];
    bool pushed[TRACKS];
} Snapshot;
typedef struct {
    unsigned epoch;
    int track, scene, offset, steps, velocity;
} Lesson;
typedef struct {
    atomic_uint head, tail, write, read, ready;
    // Audio stamps live attacks. Only the editor mutates the saved window.
    Lesson lesson[MIDI_RING];
    atomic_uint learned, consumed, overflow;
    unsigned lesson_epoch, editor_epoch;
    uint64_t musical_time, last_on[TRACKS];
    atomic_uint pad[TRACKS], pressure;
    atomic_uint controls, fill, tape_ready, pass_ready, stopped;
    Jam jam;
    Capture input;
    atomic_uint loop_map, loop_buttons;
    unsigned loop_down[2], mapping;
    // A second SPSC lane keeps the device reader independent of UI traffic.
    atomic_uint midi_head, midi_tail, destination, last_note, panic, strum_busy;
    MidiEvent midi[MIDI_RING];
    MidiOut output;
    NoteTake take;
    ClickClock count;
    Command pending; // Downbeat action, owned by audio
    atomic_uint notes_ready;
    Tape tape;
    Automation pass;
    Voice listen;
    atomic_uint listening, retired, meter_master, master[2];
    Bank bank; // Audio-owned slot metadata, PCM remains immutable.
    float cpu; // Callback-owned. The next snapshot carries the completed measurement.
    Snapshot live[CAPACITY];
    Recording result;
    Engine audition; // Private sequencer and voice pool for a single candidate.
    bool preview_scale, pending_end;
    uint64_t preview[TRACKS];
    Engine outgoing;
    unsigned published, started; // Audio-owned
    unsigned editor_revision, requested, last_sync; // UI-owned
    SceneState state[CAPACITY]; // Only written at scene changes
    Command cmd[CAPACITY];
    Song snapshot[CAPACITY], variation;
    ViewTap view;
} Queue;

static inline void callback_load(Queue *q, double seconds, int frames) {
    if (frames>0) q->cpu+=(100*seconds*RATE/frames-q->cpu)/32;
}

// Audio -> editor. Skip a visual update if the reader falls behind. A
// completed take has a separate mailbox and stays pending until delivered.
static inline void publish(Queue *q, Engine *e) {
    if (!atomic_load(&q->notes_ready) && q->take.done) {
        q->take.done=false;
        atomic_store(&q->notes_ready,1);
    }
    if (e->pass_ready && !atomic_load_explicit(&q->pass_ready,memory_order_acquire)) {
        q->pass=e->pass;
        e->pass_ready=false;
        atomic_store_explicit(&q->pass_ready,1,memory_order_release);
    }
    if (e->tape.done && !atomic_load_explicit(&q->tape_ready,memory_order_acquire)) {
        q->tape=e->tape;
        e->tape=(Tape){0};
        atomic_store_explicit(&q->tape_ready,1,memory_order_release);
    }
    Recording *r=&e->recording;
    if (r->length && r->count==r->length && !atomic_load_explicit(&q->ready,memory_order_acquire)) {
        q->result=*r;
        r->length=0;
        atomic_store_explicit(&q->ready,1,memory_order_release);
    }
    if (e->arranged && e->revision!=q->published) {
        q->preview_scale=false;
        atomic_fetch_and(&q->controls,(1u<<MUTE_SHIFT)-1);
    }
    // A full visual ring can outlast the engine's finished flag if a
    // subsequent edit stops the tail. Deliver the end on the next frame.
    if (e->finished) q->pending_end=true;
    unsigned i=atomic_load_explicit(&q->write,memory_order_relaxed), next=(i+1)%CAPACITY;
    if (next==atomic_load_explicit(&q->read,memory_order_acquire)) return;
    Snapshot *s=&q->live[i];
    s->position=e->bpm<<16 | e->row<<8 | e->chain_row<<4 | (e->step&15);
    s->frame=e->frame;
    s->tempo_clock=e->tempo_clock;
    s->remaining=q->count.remaining;
    if (e->looper) s->loop=e->looper->view;
    s->revision=e->revision;
    s->transport=q->started;
    s->slot=e->arranged ? e->slot : EMPTY;
    s->letter=e->letter;
    s->sound_letter=e->sound_letter;
    s->queued=e->queued;
    s->varying=e->variation!=NULL;
    s->finished=q->pending_end;
    q->pending_end=false;
    s->bar=e->arranged ? e->tempo_clock/bar_units(&e->song) : 0;
    if (e->arranged && e->revision!=q->published) {
        scene_capture(&q->state[i],&e->song);
        q->published=e->revision;
    }
    s->chord=e->chord;
    s->bar_step=e->bar_step;
    s->cpu=q->cpu;
    s->fx=e->bus.active;
    s->reduction=e->bus.master.comp.reduction*e->bus.master.comp.mix;
    s->captured=e->tape.frames;
    s->recorded=r->length ? r->count : 0;
    for (int t=0; t<TRACKS; t++) {
        const Engine *a=e->audition;
        const TrackClock *c=&e->rhythm[t];
        bool local=e->independent&(1<<t);
        s->local[t]=local ? (unsigned)(c->row<<8 | c->pos<<4 | (int)(c->step%STEPS)) : s->position;
        s->phase[t]=local ? c->step%bar_steps(&e->song) : (unsigned)e->bar_step;
        s->scene[t]=a && t==a->track ? a->generator[t].scene : e->generator[t].scene;
        s->pad[t]=e->pad[t].target;
        s->pushed[t]=e->generator[t].pushed;
        s->peak[t]=e->peak[t];
        e->peak[t]=0;
    }
    for (int j=0; j<INPUTS; j++) s->input[j]=e->input[j];
    atomic_store_explicit(&q->write,next,memory_order_release);
}

// The UI publishes full snapshots in order. Only the producer writes
// phrase/rule storage in the ring, so the preceding grid stays readable
// even if audio is updating that slot's live scene. Compare before reuse.
enum { PAGE_PHRASES=32 };
_Static_assert(PHRASES==64*PAGE_PHRASES,"one grid mask per sync");
static inline uint64_t grid_changes(const Song *a, const Song *b) {
    uint64_t mask=0;
    for (int i=0; i<PHRASES; i+=PAGE_PHRASES)
        if (memcmp(a->phrase+i,b->phrase+i,PAGE_PHRASES*sizeof a->phrase[0]) ||
            memcmp(a->strum+i,b->strum+i,PAGE_PHRASES*sizeof a->strum[0]) ||
            memcmp(a->rule+i,b->rule+i,PAGE_PHRASES*sizeof a->rule[0]))
            mask|=UINT64_C(1)<<(i/PAGE_PHRASES);
    return mask;
}

static inline void sync_song(Song *dst, const Song *src, uint64_t mask) {
    if (mask==UINT64_MAX) memcpy(dst,src,offsetof(Song,arrangement));
    else {
        memcpy(dst,src,offsetof(Song,phrase));
        memcpy(dst->instrument,src->instrument,sizeof dst->instrument);
        if (dst->battle.id!=src->battle.id) dst->battle=src->battle; // Only a load changes it
        for (int i=0; mask; i+=PAGE_PHRASES,mask>>=1) if (mask&1) {
            memcpy(dst->phrase+i,src->phrase+i,PAGE_PHRASES*sizeof dst->phrase[0]);
            memcpy(dst->rule+i,src->rule+i,PAGE_PHRASES*sizeof dst->rule[0]);
            memcpy(dst->strum+i,src->strum+i,PAGE_PHRASES*sizeof dst->strum[0]);
        }
    }
    if (src->arrangement.length) dst->arrangement=src->arrangement;
    else if (dst->arrangement.length) memset(&dst->arrangement,0,sizeof dst->arrangement);
}

// The producer owns an entry until publishing head. Only edits copy a song.
static inline bool enqueue(Queue *q, Command cmd, const Song *s) {
    unsigned i=atomic_load_explicit(&q->head,memory_order_relaxed);
    unsigned next=(i+1)%CAPACITY;
    if (next==atomic_load_explicit(&q->tail,memory_order_acquire)) return false;
    if (cmd.type==SET_SCALE || cmd.type==PREVIEW_SCALE) cmd.id=q->editor_revision;
    if (cmd.type==PLAY || cmd.type==WRITE_FX) cmd.id=++q->requested;
    if (!s) {
        if (cmd.type==SYNC || cmd.type==VARY_PREVIEW || cmd.type==SET_ORDER) return false;
    } else if (cmd.type==VARY_PREVIEW) {
        q->last_sync=0; // A preview can replace the grid at a future boundary.
        Song *next=&q->snapshot[i];
        *next=*s;
        if (cmd.view) {
            const SongScene *c=&s->arrangement.scene[cmd.view-1];
            if (!c->sounds && cmd.row)
                scene_restore(next,&s->arrangement.scene[cmd.row-1].state,true,0);
            scene_restore(next,&c->state,c->sounds,c->transpose);
        }
    } else if (cmd.type==SYNC) {
        cmd.grid=q->last_sync ? grid_changes(&q->snapshot[q->last_sync-1],s) : UINT64_MAX;
        q->last_sync=i+1;
        cmd.lesson_epoch=q->editor_epoch;
        cmd.id=cmd.restart ? ++q->requested : q->editor_revision;
        // Arranged edits publish live parameters and their saved scene together.
        if (!s->arrangement.length) {
            memcpy(&q->snapshot[i],s,offsetof(Song,arrangement));
            q->snapshot[i].arrangement.length=0;
        } else q->snapshot[i]=*s;
    } else if (cmd.type==SET_ORDER) q->snapshot[i].arrangement=s->arrangement;
    q->cmd[i]=cmd;
    atomic_store_explicit(&q->head,next,memory_order_release);
    return true;
}

static inline bool midi_enqueue(Queue *q, MidiEvent m) {
    unsigned head=atomic_load(&q->midi_head);
    if (head-atomic_load(&q->midi_tail)==MIDI_RING) return false;
    q->midi[head%MIDI_RING]=m;
    atomic_store(&q->midi_head,head+1);
    return true;
}

static inline void musical_event(Queue *q, Engine *e, MidiEvent m, int track, int inst, int note) {
    if (q->count.remaining) return;
    if (m.type==MIDI_ON && (inst==INSTRUMENTS || !track_enabled(&e->song,track))) return;
    const int *p=e->song.source[track].param;
    if (m.type==MIDI_ON && p[SOURCE_TYPE]==MARKOV && p[LEARN_MODE]!=IMPROVISE) {
        unsigned head=atomic_load(&q->learned);
        if (head-atomic_load(&q->consumed)<MIDI_RING) {
            uint64_t time=q->musical_time+1;
            uint64_t elapsed=q->last_on[track] ? time-q->last_on[track] : STEP_UNITS;
            int steps=elapsed>=16*STEP_UNITS ? 16 : (elapsed+STEP_UNITS/2)/STEP_UNITS;
            q->last_on[track]=time;
            q->lesson[head%MIDI_RING]=(Lesson){q->lesson_epoch,track,e->arranged ? e->letter : EMPTY,
                                              note-e->song.root,steps,m.value};
            atomic_store(&q->learned,head+1);
            Generator *g=e->generator+track;
            if (e->playing && g->scene.type==MARKOV) {
                g->scene.glow[0]=1;
                g->learner.last_call=e->tempo_clock;
                g->learner.waiting=true;
            }
        } else atomic_store(&q->overflow,1);
    }
    int pad=m.channel==PAD_CHANNEL ? m.key : m.key-60;
    if ((unsigned)inst<INSTRUMENTS && fixed_pads(e->song.instrument[inst].orch.model)) {
        if (m.channel==PAD_CHANNEL) note=60+pad;
    } else if (pad>=0 && pad<e->song.pad_count[track]) {
        inst=e->song.pads[track][pad];
        note=60;
    }
    live_event(e,m,track,inst,note);
    if (m.type==MIDI_ON && m.channel!=PAD_CHANNEL) atomic_store(&q->last_note,m.key+1);
}

static inline void silence_slot(Voice *v, int slot) {
    int type=v->patch.param[TYPE];
    if ((type==SAMPLE && v->sample.slot==slot) || (type==GRANULAR && v->patch.param[SLOT]==slot))
        v->stage=IDLE;
}

// Mapping codes are OFF, 1..128 for notes and 129..256 for controllers.
// Latch per channel so a continuous pedal produces one press per stroke.
static inline bool loop_button(Queue *q, MidiEvent m) {
    unsigned map=atomic_load(&q->loop_map);
    if (m.type==MIDI_RESET || map!=q->mapping) {
        q->mapping=map;
        q->loop_down[0]=q->loop_down[1]=0;
    }
    if (!map) return false;
    bool cc=m.type==MIDI_PEDAL || m.type==MIDI_CC;
    if (!cc && m.type!=MIDI_ON && m.type!=MIDI_OFF) return false;
    unsigned key=m.key+(cc ? 129 : 1);
    for (int i=0; i<2; i++) if (((map>>(16*i))&65535)==key) {
        unsigned bit=1u<<m.channel;
        bool down=m.type==MIDI_ON || (cc && m.value>=(m.type==MIDI_PEDAL ? 1 : 64));
        if (!down) q->loop_down[i]&=~bit;
        else if (!(q->loop_down[i]&bit)) {
            q->loop_down[i]|=bit;
            atomic_fetch_or(&q->loop_buttons,1u<<i);
        }
        return true;
    }
    return false;
}

// Consume at most one ring per callback, even under continuous input.
static inline void process_commands(Queue *q, Engine *e) {
    e->outgoing=&q->outgoing;
    unsigned i=atomic_load_explicit(&q->tail,memory_order_relaxed);
    unsigned end=atomic_load_explicit(&q->head,memory_order_acquire);
    while (i!=end) {
        Command c=q->cmd[i];
        switch (c.type) {
        case LIVE_LOOP:
            e->looper=c.looper;
            looper_command(e->looper,e,c.row,c.track,c.level);
            e->looper->view.ack=c.id;
            break;
        case CLICK_CONFIG: e->click=c.click; break;
        case NOTES_ARM: notes_arm(e,&q->take,c.track,c.level,c.length); break;
        case NOTES_END: notes_finish(e); break;
        case CALL_TOOL:
            // A scene or tool change can overtake the display.
            if (e->playing && e->loop_phrase==EMPTY && track_enabled(&e->song,c.track) &&
                e->generator[c.track].scene.type==c.row) {
                if (c.row==DNA) dna_call(e,c.track,c.restore);
                if (c.row==BAMBOO) bamboo_call(e,c.track);
                if (c.row==SEASHORE) seashore_call(e,c.track);
                if (c.row==THUNDERSTORM) thunder_call(e,c.track);
            }
            break;
        case STRUM_ON:
            if (!q->count.remaining && !live_strum(e,c.track,c.instrument,c.strings,c.length,c.note,c.level,c.preview))
                atomic_store(&q->strum_busy,1);
            break;
        case STRUM_OFF: strum_release(e); break;
        case PAD_LEAVE:
            strum_release(e);
            // Leaving Keys lifts the pads but preserves a latched chord.
            for (int key=0; key<PADS; key++)
                live_event(e,(MidiEvent){MIDI_OFF,PAD_CHANNEL,key,0},0,0,0);
            break;
        case PAD_RESET: live_event(e,(MidiEvent){.type=MIDI_RESET,.channel=PAD_CHANNEL},0,0,0); break;
        case PAD_ON: case PAD_OFF:
            musical_event(q,e,(MidiEvent){c.type==PAD_ON ? MIDI_ON : MIDI_OFF,PAD_CHANNEL,c.row,115},
                          c.track,c.instrument,c.note);
            break;
        case BROWSE: engine_browse(e,&q->audition,c.track,c.row); break;
        case PREVIEW_CHORD:
            if (c.row==EMPTY) e->preview.count=0;
            else if (c.phrase) e->preview=progressions[c.row];
            else e->preview=(Progression){1,{{c.row%12,c.row/12,1}}};
            update_chord(e);
            break;
        case PREVIEW_SCALE: case SET_SCALE:
            // Leave sounding voices and the sequencer untouched.
            q->preview_scale=c.type==PREVIEW_SCALE;
            if (!e->arranged || c.id==e->revision) e->song.scale=c.row;
            break;
        case QUEUE_SCENE: scene_queue(e,c.row); break;
        case SET_ORDER:
            // Repeating a block earlier in the order moves the active
            // and cued positions one place to the right.
            if (c.row>0) {
                if (e->slot>=c.row) e->slot++;
                if (e->queued>=c.row) e->queued++;
            }
            e->song.arrangement=q->snapshot[i].arrangement;
            if (e->arranged && c.scene==e->letter+1)
                e->scene_mute=e->song.arrangement.scene[e->letter].mute;
            break;
        case VARY_PREVIEW:
            // No editor pointers survive consumption. A newer request
            // replaces an unplayed candidate, even across a ring wrap.
            e->vary_scene=c.scene && e->arranged;
            if (c.restore || !e->playing) {
                e->variation=&q->snapshot[i];
                apply_variation(e);
            } else {
                q->variation=q->snapshot[i];
                e->variation=&q->variation;
            }
            break;
        case SYNC: {
            e->variation=NULL;
            if (q->lesson_epoch!=c.lesson_epoch) {
                q->lesson_epoch=c.lesson_epoch;
                memset(q->last_on,0,sizeof q->last_on);
            }
            if (c.restore) {
                e->audition=NULL;
                e->preview.count=0;
                q->preview_scale=false;
            }
            // A restored order may invalidate every active and queued slot.
            // Stop, replace and play in this single queue entry.
            if (c.restart || e->finished) engine_stop(e);
            // If the audio clock crossed a bar, preserve the new live
            // mix. A repeat of the edited letter still owns the edit,
            // including any change from Previous to Captured.
            if (e->arranged && c.id!=e->revision) {
                Song *next=&q->snapshot[i];
                SceneState current;
                scene_capture(&current,&e->song);
                scene_restore(next,&current,true,0);
                if (c.scene==e->letter+1) {
                    SongScene *part=&next->arrangement.scene[e->letter];
                    scene_restore(next,&part->state,part->sounds,part->transpose);
                }
            }
            int scale=e->song.scale;
            bool reseed=e->song.seed!=q->snapshot[i].seed;
            if (!e->playing && e->song.rhythm.meter!=q->snapshot[i].rhythm.meter)
                e->practice=(ClickClock){0};
            if (e->song.bpm!=q->snapshot[i].bpm) e->bpm=q->snapshot[i].bpm;
            Source old[TRACKS];
            Rhythm rhythm=e->song.rhythm;
            Feel feel[TRACKS];
            memcpy(feel,e->song.feel,sizeof feel);
            for (int t=0; t<TRACKS; t++) {
                old[t]=e->song.source[t];
                int slot=old[t].param[DNA_GENE]-DNA_FILE;
                if ((unsigned)slot<DNA_SLOTS && memcmp(e->song.dna+slot,q->snapshot[i].dna+slot,sizeof(DnaFile)))
                    old[t].param[DNA_GENE]=EMPTY;
            }
            sync_song(&e->song,&q->snapshot[i],c.grid);
            if (c.restore && e->arranged && c.scene==e->letter+1)
                e->scene_mute=e->song.arrangement.scene[e->letter].mute;
            // A recording may finish and publish an edit mid-audition.
            if (q->preview_scale) e->song.scale=scale;
            update_chord(e);
            engine_tracks(e);
            if (e->playing) for (int t=0; t<TRACKS; t++) {
                if (old[t].param[SOURCE_TYPE]!=e->song.source[t].param[SOURCE_TYPE])
                    engine_choose(e,t);
                if (track_enabled(&e->song,t) && !(e->pending&(1<<t))) {
                    const Rhythm *r=&e->song.rhythm;
                    const Feel *f=&e->song.feel[t];
                    bool meter=rhythm.meter!=r->meter;
                    bool timing=meter || rhythm.swing!=r->swing || rhythm.eighth!=r->eighth ||
                                f->speed!=feel[t].speed || f->swing!=feel[t].swing;
                    int type=e->generator[t].scene.type;
                    if (timing && (type==ORRERY || type==PENDULUMS)) tools_reset(e,t);
                    if (timing || reseed || f->timing!=feel[t].timing) clock_reset(e,t);
                }
                if (e->loop_phrase!=EMPTY) continue;
                if (!track_enabled(&e->song,t) || (e->pending&(1<<t))) continue;
                generator_edit(e,t,&old[t],reseed);
            }
            arpeg_sync(e);
            if (c.restart) {
                q->pending_end=false;
                q->started=c.id;
                engine_play(e,0,0,EMPTY);
            }
            break;
        }
        case PLAY:
            q->pending_end=false;
            q->started=c.id;
            if (c.lead==LEAD_LIVE) engine_stop(e);
            else engine_play_slot(e,c.row,c.track,c.phrase,c.scene);
            if (c.lead) {
                q->pending=c;
                q->count=(ClickClock){.remaining=c.click.bars*meters[e->song.rhythm.meter].beats};
                q->listen.stage=IDLE;
                atomic_store(&q->listening,0);
            }
            for (int t=0; t<TRACKS; t++) q->preview[t]=0;
            break;
        case STOP:
            q->count=(ClickClock){0};
            engine_stop(e);
            break;
        case PREVIEW:
            if (q->count.remaining) break;
            note_on(e,c.track,c.note,c.instrument,c.level);
            q->preview[c.track]=e->serial;
            break;
        case RELEASE_KEY:
            for (int k=0; k<VOICES; k++) {
                Voice *v=&e->voice[c.track][k];
                if (v->stage && v->serial==q->preview[c.track]) {
                    v->release_start=v->env; v->age=0; v->stage=TAIL;
                }
            }
            break;
        case WRITE_FX:
            q->pending_end=false;
            q->started=c.id;
            engine_play(e,0,0,EMPTY);
            e->writing=true;
            if (c.length) {
                e->write_track=c.track+1;
                e->pass=e->song.automation;
                e->pass.legacy_pads&=~(1u<<c.track);
                memset(&e->pass.lane[c.track],0,sizeof(PadLane));
            } else memset(&e->pass,0,sizeof e->pass);
            break;
        case ARM: tape_arm(e,c.sample.pcm,c.length); break;
        case CANCEL_TAPE:
            if (e->tape.pcm) { e->tape.done=true; e->tape.frames=0; }
            break;
        case HEAR:
            q->listen.stage=IDLE;
            if (c.instrument>=0) {
                const Sample *s=&q->bank.slot[c.instrument];
                q->listen.sample=(SampleVoice){.slot=c.instrument,.stop=c.length};
                q->listen.position=c.row;
                q->listen.increment=(double)s->rate/RATE;
                q->listen.stage=HOLD;
            }
            atomic_store(&q->listening,c.instrument+1);
            break;
        case INSTALL_MAP:
            q->bank.map[q->bank.maps++]=c.map;
            q->bank.bytes+=c.map->bytes;
            e->bank=&q->bank;
            break;
        case INSTALL:
            q->bank.slot[c.instrument]=c.sample;
            q->bank.tempo[c.instrument]=c.tempo;
            e->bank=&q->bank;
            if (!c.sample.pcm) {
                // The editor reclaims the old buffer only after this handoff.
                // A released voice can outlive a patch change.
                for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                    silence_slot(&e->voice[t][k],c.instrument);
                for (int k=0; k<e->live_count; k++) silence_slot(&e->live[k].voice,c.instrument);
                if (e->fade_units) {
                    for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++)
                        silence_slot(&q->outgoing.voice[t][k],c.instrument);
                    for (int k=0; k<q->outgoing.live_count; k++)
                        silence_slot(&q->outgoing.live[k].voice,c.instrument);
                }
                atomic_store(&q->retired,1);
            }
            break;
        case EXPORT_STOP:
            engine_stop(e);
            atomic_store_explicit(&q->stopped,1,memory_order_release);
            break;
        case RECORD: engine_record(e,c.track,c.length,c.id); break;
        }
        i=(i+1)%CAPACITY;
        atomic_store_explicit(&q->tail,i,memory_order_release);
    }
    unsigned tail=atomic_load(&q->midi_tail), head=atomic_load(&q->midi_head);
    unsigned dest=atomic_load(&q->destination);
    for (; tail!=head; tail++) {
        MidiEvent m=q->midi[tail%MIDI_RING];
        if (!loop_button(q,m) && m.type!=MIDI_CC)
            musical_event(q,e,m,dest%TRACKS,dest/TRACKS,m.key);
    }
    atomic_store(&q->midi_tail,tail);
    if (atomic_exchange(&q->panic,0) && !q->count.remaining) live_event(e,(MidiEvent){.type=MIDI_RESET,.channel=PAD_CHANNEL},0,0,0);
    // A dense stream of stick changes must never crowd out a button release.
    for (int t=0; t<TRACKS; t++) {
        unsigned word=atomic_load_explicit(&q->pad[t],memory_order_relaxed);
        e->pad[t].live=word;
        if (word) e->pads_active=true;
    }
    e->pressure=atomic_load_explicit(&q->pressure,memory_order_relaxed);
    e->fill=atomic_load_explicit(&q->fill,memory_order_relaxed);
    unsigned bits=atomic_load_explicit(&q->controls,memory_order_relaxed);
    int sweep=(bits>>6)&255;
    e->bus.live=(Performance){bits&7,(bits>>3)&7,sweep>127 ? sweep-256 : sweep,
                              (bits>>MUTE_SHIFT)&e->song.enabled,(bits>>SOLO_SHIFT)&e->song.enabled};
}
// At most one new beat fits in BLOCK, even at 300 BPM in eighths.
// Keep the click out of the music until the selected Jam tap has run.
static inline void render_mix(Queue *q, Engine *e, float *samples, int count) {
    float input[2*BLOCK];
    bool pulling=looper_recording(e->looper);
    if (pulling) {
        capture_pull(&q->input,input,count);
        e->looper->input=input;
    }
    // Continue timing while stopped, including silent gaps between keys.
    q->musical_time+=(uint64_t)e->bpm*count;
    e->defer_click=true;
    engine_render(e,samples,count);
    e->defer_click=false;
    if (atomic_load(&q->meter_master)) for (int ch=0; ch<2; ch++) {
        float peak=0;
        for (int i=ch; i<2*count; i+=2) {
            float x=samples[i];
            if (x<0) x=-x;
            if (x>peak) peak=x;
        }
        unsigned level=peak>=1 ? 32768 : (unsigned)(peak*32768);
        if (level>atomic_load(&q->master[ch])) atomic_store(&q->master[ch],level);
    }
    if (q->listen.stage) for (int i=0; i<count; i++) {
        float src[2];
        int n=sample_frame(&q->bank,&q->listen,src);
        if (!n) { atomic_store(&q->listening,0); break; }
        for (int c=0; c<2; c++) {
            float x=samples[2*i+c]+.65f*src[c%n];
            samples[2*i+c]=x>1 ? 1 : x< -1 ? -1 : x;
        }
    }
    if (pulling) {
        e->looper->input=NULL;
        monitor_pulled(&q->input,input,samples,count);
    } else monitor_mix(&q->input,samples,count);
    if (!e->click.record) jam_push(&q->jam,samples,count);
    if (!e->playing && e->song.rhythm.click && e->click.practice)
        click_beats(e,&e->practice,samples,count,false);
    else if (e->playing && e->song.rhythm.click) {
        if (e->click_left) click_mix(e,samples,count);
    } else if (e->practice.until || e->practice.beat || e->click_left) {
        e->practice=(ClickClock){0};
        e->click_left=0;
    }
    if (e->click.record) jam_push(&q->jam,samples,count);
}

static inline void render_block(Queue *q, Engine *e, float *samples, int count) {
    const float *master=samples;
    int frames=count;
    process_commands(q,e);
    e->metronome=true;
    if (q->count.remaining) {
        // Bound the clear to the actual count-in prefix, even when the
        // downbeat falls inside this callback.
        int n=click_beats(e,&q->count,samples,count,true);
        if (looper_recording(e->looper) && !atomic_load(&q->input.gain)) {
            float discard[2*BLOCK];
            for (int left=n; left>0; left-=BLOCK)
                capture_pull(&q->input,discard,left>BLOCK ? BLOCK : left);
        } else monitor_mix(&q->input,samples,n);
        if (e->midi) e->midi->offset+=n;
        samples+=2*n;
        count-=n;
        if (!q->count.remaining) {
            const Command *c=&q->pending;
            if (c->lead==LEAD_NOTES) notes_arm(e,&q->take,c->track,c->level,c->length);
            if (c->lead==LEAD_JAM || c->lead==LEAD_LIVE) {
                unsigned waiting=JAM_WAITING;
                atomic_compare_exchange_strong(&q->jam.enabled,&waiting,JAM_RUNNING);
            }
        }
    }
    while (count>0) {
        int n=count>BLOCK ? BLOCK : count;
        render_mix(q,e,samples,n);
        count-=n;
        samples+=2*n;
    }
    view_push(&q->view,master,frames);
    publish(q,e);
}
#endif
