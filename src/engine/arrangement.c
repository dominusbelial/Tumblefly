// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <string.h>

void scene_capture(SceneState *a, const Song *s) {
    a->bpm=s->bpm;
    a->root=s->root;
    a->scale=s->scale;
    a->tuning=s->tuning;
    a->enabled=s->enabled;
    a->seed=s->seed;
    a->rhythm=s->rhythm;
    a->progression=s->progression;
    memcpy(a->amp,s->amp,sizeof a->amp);
    memcpy(a->volume,s->volume,sizeof a->volume);
    memcpy(a->send,s->send,sizeof a->send);
    memcpy(a->feel,s->feel,sizeof a->feel);
    memcpy(a->arpeg,s->arpeg,sizeof a->arpeg);
    memcpy(a->harmony,s->harmony,sizeof a->harmony);
    memcpy(a->source,s->source,sizeof a->source);
    memcpy(a->instrument,s->instrument,sizeof a->instrument);
    memcpy(a->pads,s->pads,sizeof a->pads);
    memcpy(a->pad_count,s->pad_count,sizeof a->pad_count);
}

void scene_restore(Song *s, const SceneState *a, bool sounds, int transpose) {
    s->bpm=a->bpm;
    s->root=a->root+transpose;
    if (s->root<0) s->root+=12;
    if (s->root>127) s->root-=12;
    s->scale=a->scale;
    s->tuning=a->tuning;
    s->enabled=a->enabled;
    s->rhythm=a->rhythm;
    s->progression=a->progression;
    memcpy(s->amp,a->amp,sizeof s->amp);
    memcpy(s->volume,a->volume,sizeof s->volume);
    memcpy(s->send,a->send,sizeof s->send);
    memcpy(s->feel,a->feel,sizeof s->feel);
    memcpy(s->arpeg,a->arpeg,sizeof s->arpeg);
    memcpy(s->harmony,a->harmony,sizeof s->harmony);
    if (!sounds) return;
    s->seed=a->seed;
    memcpy(s->source,a->source,sizeof s->source);
    memcpy(s->instrument,a->instrument,sizeof s->instrument);
    memcpy(s->pads,a->pads,sizeof s->pads);
    memcpy(s->pad_count,a->pad_count,sizeof s->pad_count);
}

int scene_add(Song *s, int mute) {
    Arrangement *a=&s->arrangement;
    if (a->count==SCENES || a->length==ORDER_SLOTS) return EMPTY;
    if (!a->length) a->loop=1;
    int id=a->count++;
    SongScene *c=&a->scene[id];
    *c=(SongScene){.bars=4,.fade=1,.mute=mute&s->enabled};
    scene_capture(&c->state,s);
    a->order[a->length++]=id;
    return id;
}

int export_tracks(const Song *s) {
    const Arrangement *a=&s->arrangement;
    if (!a->length) return s->enabled;
    int mask=0;
    for (int i=0; i<a->length; i++) mask|=a->scene[a->order[i]].state.enabled;
    return mask;
}

static int ticks(const SongScene *c) {
    const Meter *m=&meters[c->state.rhythm.meter];
    return m->beats*m->unit*TICKS;
}

static int ramp_ticks(const SongScene *c, int bars) {
    return ticks(c)*(bars && bars<c->ramp ? bars : c->ramp);
}

// Round the absolute interpolation, never a series of rounded differences.
static int tempo(int from, int to, int length, uint64_t tick) {
    if (tick>=(unsigned)length) return to;
    return (from*(length-(int)tick)+to*(int)tick+length/2)/length;
}

// Share the player's integer tick schedule and carry sub-frame overshoot
// across tempo and meter changes. A held scene gets one bar offline.
static uint64_t scene_frames(const Song *s, int from, int scenes, int *bars, uint64_t *units) {
    const Arrangement *a=&s->arrangement;
    bool whole=scenes!=EMPTY;
    int count=0;
    uint64_t frames=0, carry=0;
    *units=0;
    for (int i=0; whole ? i<scenes : count<*bars; i++) {
        const SongScene *c=&a->scene[a->order[i%a->length]];
        int n=c->bars ? c->bars : 1, length=ramp_ticks(c,n);
        if (!whole && n>*bars-count) n=*bars-count;
        count+=n;
        int end=n*ticks(c);
        *units+=(uint64_t)end*TICK_UNITS;
        for (int j=0; j<end;) {
            int bpm=tempo(from,c->state.bpm,length,j);
            int step=j<length ? 1 : end-j;
            uint64_t left=(uint64_t)step*TICK_UNITS-carry;
            uint64_t span=(left+bpm-1)/bpm;
            carry=span*bpm-left;
            frames+=span;
            j+=step;
        }
        from=c->state.bpm;
    }
    *bars=count;
    return frames;
}

uint64_t arrangement_frames(const Song *s, int *bars, bool whole) {
    uint64_t units;
    return scene_frames(s,s->bpm,whole ? s->arrangement.length : EMPTY,bars,&units);
}

// A battle runs on through scenes played in order. Anywhere else in the
// song it continues from the second at which a full play reaches the slot.
void battle_seek(Engine *e, int slot) {
    if (!e->song.battle.count) return;
    int bars;
    uint64_t units;
    e->fight_frames=(double)scene_frames(&e->song,e->original.bpm,slot,&bars,&units)-e->frame;
    e->fight_units=units;
    e->fight_origin++;
}

// The tracker order starts again. Without any order there is nothing to loop
// and the battle runs on.
void battle_wrap(Engine *e) {
    if (!e->song.battle.count) return;
    bool order=false;
    for (int i=0; i<ROWS && !order; i++) for (int t=0; t<TRACKS; t++)
        order|=track_enabled(&e->song,t) && e->song.order[i][t]!=EMPTY;
    if (!order) return;
    e->fight_units=(int64_t)e->clock-(int64_t)e->tempo_clock;
    e->fight_frames=e->clock/(double)e->bpm-e->frame;
    e->fight_origin++;
}

static SongScene *current(Engine *e) {
    Arrangement *a=&e->song.arrangement;
    return &a->scene[e->letter];
}

static void enter(Engine *e, int slot) {
    e->slot=slot;
    e->letter=e->song.arrangement.order[slot];
    e->queued=EMPTY;
    e->revision++;
    e->refresh_sends=true;
    SongScene *c=current(e);
    if (c->sounds) e->sound_letter=e->letter;
    e->scene_row=c->row;
    e->scene_mute=c->mute;
    e->bus.live.mute=e->bus.live.solo=0;
    e->from_bpm=e->bpm;
    e->ramp_ticks=ramp_ticks(c,c->bars ? c->bars : e->offline);
    scene_restore(&e->song,&c->state,c->sounds,c->transpose);
    // A tonic wrapped at a MIDI boundary can move by a different number
    // of key addresses than the requested lift. Keep its degree offsets.
    e->transpose=degree_mode(&e->song.tuning) ? e->song.root-c->state.root : c->transpose;
    if (!e->tempo_lock && !e->ramp_ticks) e->bpm=e->song.bpm;
}

void arrangement_start(Engine *e, int slot) {
    e->sound_letter=EMPTY;
    e->arranged=true;
    scene_capture(&e->original,&e->song);
    const Arrangement *a=&e->song.arrangement;
    if ((unsigned)slot>=(unsigned)a->length) slot=0;
    battle_seek(e,slot);
    // Direct audition resolves Previous just like a stopped editor.
    for (int i=slot-1; i>=0 && !a->scene[a->order[slot]].sounds; i--) {
        int id=a->order[i];
        if (!a->scene[id].sounds) continue;
        e->sound_letter=id;
        scene_restore(&e->song,&a->scene[id].state,true,0);
        break;
    }
    enter(e,slot);
}

void scene_queue(Engine *e, int slot) {
    if (e->playing && e->loop_phrase==EMPTY && (unsigned)slot<(unsigned)e->song.arrangement.length)
        e->queued=slot;
}

// Pluck and Pipe own the 8 KiB delay line. Preserve all common fields and
// the active union member without pulling unused lines through the cache.
static void copy_voice(Voice *dst, const Voice *src) {
    size_t n=offsetof(Voice,string);
    if (src->patch.orch.model>=ORCH_FURRUCO) n+=sizeof src->percussion;
    else if (src->patch.orch.model==ORCH_SHAKER) n+=sizeof src->shaker;
    else if (src->patch.orch.model>=ORCH_HAMMER) n+=sizeof src->keyboard;
    else if (src->patch.orch.model>=ORCH_JET && src->patch.orch.model<=ORCH_LIP)
        n=src->patch.orch.model==ORCH_JET ? offsetof(Voice,wind)+sizeof src->wind : offsetof(Voice,wind.jet);
    else switch (src->patch.param[TYPE]) {
    case PLUCK: case PIPE: n=sizeof *src; break;
    case SAMPLE: n+=sizeof src->sample; break;
    case GRANULAR: n+=sizeof src->cloud; break;
    case ORGAN: n+=sizeof src->organ; break;
    case ENSEMBLE: n+=src->patch.orch.model ? sizeof src->bow : sizeof src->section; break;
    case VOICE: n+=sizeof src->choir; break;
    case ANALOG: case CHIP: n+=sizeof src->synth; break;
    case MALLET: case MEMBRANE: n+=sizeof src->modes; break;
    case DRUM: n+=sizeof src->drum; break;
    case WAVETABLE: case SUPERSAW: n+=sizeof src->saw; break;
    }
    memcpy(dst,src,n);
    dst->cache=-src->cache;
}

// These voices no longer get control ticks. Hold the instantaneous
// coefficients instead of extrapolating a 64-frame ramp for 12 ms.
static void hold_controls(Voice *v) {
    v->steady=true;
    v->color_step=0;
}

// The outgoing clock advances the order even without tracker lanes. Freeze
// linked phrase data only when it can be read, including delayed attacks
// whose link may already have been edited away.
static void preserve(Engine *e) {
    Engine *o=e->outgoing;
    memcpy(&o->song,&e->song,offsetof(Song,automation));
    size_t start=offsetof(Song,source);
    memcpy((char *)&o->song+start,(char *)&e->song+start,offsetof(Song,phrase)-start);
    memcpy(o->amp,e->amp,sizeof o->amp);
    memcpy(o->song.instrument,e->song.instrument,sizeof o->song.instrument);
    if (o->song.battle.id!=e->song.battle.id) o->song.battle=e->song.battle;
    // A fade keeps the outgoing letter's modulation until its tail ends.
    if (e->arranged) for (int i=0; i<MODS; i++)
        o->song.mod[i][AMOUNT]=scene_depth(current(e),e->song.mod[i],i);
    bool phrases[PHRASES]={0};
    for (int t=0; t<TRACKS; t++) {
        if (e->generator[t].scene.type==LOOP) o->player[t]=e->player[t];
        if (track_enabled(&e->song,t) && !e->song.source[t].param[SOURCE_TYPE]) {
            for (int i=0; i<ROWS; i++) {
                int c=e->song.order[i][t];
                if (c==EMPTY) continue;
                for (int j=0; j<STEPS; j++) {
                    int p=e->song.chain[c][j];
                    if (p!=EMPTY) phrases[p]=true;
                }
            }
        }
        NoteQueue *q=&e->delayed[t];
        o->delayed[t].count=q->count;
        memcpy(o->delayed[t].event,q->event,q->count*sizeof(Delayed));
        for (int i=0; i<q->count; i++)
            if (q->event[i].tick!=EMPTY && q->event[i].phrase!=EMPTY) phrases[q->event[i].phrase]=true;
        for (int k=0; k<VOICES; k++) copy_voice(&o->voice[t][k],&e->voice[t][k]);
    }
    for (int i=0; i<PHRASES; i++) if (phrases[i]) {
        memcpy(o->song.phrase[i],e->song.phrase[i],sizeof e->song.phrase[i]);
        memcpy(o->song.rule[i],e->song.rule[i],sizeof e->song.rule[i]);
        memcpy(o->song.strum[i],e->song.strum[i],sizeof e->song.strum[i]);
    }
    // Only inherited voices borrow the original wave slots. New attacks
    // use the outgoing engine's private cache to avoid thrashing both keys.
    // Both render serially and evict_wave detaches borrowed readers too.
    o->borrowed=e->cache;
    o->bank=e->bank;
    memcpy(o->upstroke,e->upstroke,sizeof o->upstroke);
    memcpy(o->last_pitch,e->last_pitch,sizeof o->last_pitch);
    o->enabled=e->enabled;
    o->pending=e->pending;
    o->preview=e->preview;
    o->chord=e->chord;
    o->tempo_lock=true;
    o->transpose=e->transpose;
    o->bus.active=e->bus.active;
    o->stroke_due=e->stroke_due;
    o->live_count=e->live_count;
    for (int i=0; i<o->live_count; i++) {
        copy_voice(&o->live[i].voice,&e->live[i].voice);
        o->live[i].track=e->live[i].track;
        o->live[i].played=NULL;
    }
    memcpy(o->bus.mute,e->bus.mute,sizeof o->bus.mute);
    memcpy(o->bus.send,e->bus.send,sizeof o->bus.send);
    memcpy(o->generator,e->generator,sizeof o->generator);
    // Its own sounds go on in both scenes. Alike they add up to one.
    o->foleys=e->foleys;
    for (int t=0; t<TRACKS; t++) if (e->foley[t].luck || o->foley[t].luck) o->foley[t]=e->foley[t];
    memcpy(o->struck,e->struck,sizeof o->struck);
    memcpy(o->lfo,e->lfo,sizeof o->lfo);
    memcpy(o->input,e->input,sizeof o->input);
    memcpy(o->mod,e->mod,sizeof o->mod);
    memcpy(o->pad,e->pad,sizeof o->pad);
    o->pads_active=e->pads_active;
    o->song.automation.legacy_pads=e->song.automation.legacy_pads;
    o->first_step=e->first_step;
    memcpy(o->bend,e->bend,sizeof o->bend);
    // Contiguous sequencer state, from bpm through the track deadlines.
    memcpy((char *)o+offsetof(Engine,bpm),(char *)e+offsetof(Engine,bpm),
           offsetof(Engine,delayed)-offsetof(Engine,bpm));
    o->independent=e->independent;
    o->edges=e->edges;
    o->bar_step=e->bar_step;
    o->playing=true;
    // Finish existing amplified voices, without triggering a second chord
    // on the downbeat. Other tracks keep their full arrangement clocks.
    o->amp_age=o->amp_mask=0;
    for (int t=0; t<TRACKS; t++) if (track_enabled(&o->song,t) &&
            (o->song.amp[t].value[AMP_DRIVE] || o->amp[t].tail)) {
        o->amp_mask|=1u<<t;
        for (int k=0; k<VOICES; k++) hold_controls(&o->voice[t][k]);
        for (int j=0; j<o->live_count; j++)
            if (o->live[j].track==t) hold_controls(&o->live[j].voice);
        if (o->generator[t].scene.type==LOOP) hold_controls(&o->player[t].filter);
        o->rhythm[t].repeats=o->delayed[t].count=0;
    }
    o->song.enabled&=~o->amp_mask;
    o->enabled&=~o->amp_mask;
    o->arpeggios&=~o->amp_mask;
}

// Vary preserves link lengths, meter, type and order. Resolve the same
// sounding letter (including Previous reached by a manual cue), retaining
// the clock, active voices and tails. A scene switch resets its own clocks.
static void replace_music(Engine *e, bool entering) {
    SceneState old;
    scene_capture(&old,&e->song);
    e->song=*e->variation;
    e->variation=NULL;
    if (e->arranged) {
        scene_capture(&e->original,&e->song);
        SongScene *c=current(e);
        if (!c->sounds && e->sound_letter!=EMPTY)
            scene_restore(&e->song,&e->song.arrangement.scene[e->sound_letter].state,true,0);
        scene_restore(&e->song,&c->state,c->sounds,c->transpose);
        e->transpose=degree_mode(&e->song.tuning) ? e->song.root-c->state.root : c->transpose;
        e->from_bpm+=e->song.bpm-old.bpm;
    }
    if (!e->tempo_lock) e->bpm+=e->song.bpm-old.bpm;
    if (entering || !e->playing) return;
    update_chord(e);
    for (int t=0; t<TRACKS; t++) if (track_enabled(&e->song,t)) {
        if (old.feel[t].swing!=e->song.feel[t].swing || old.feel[t].timing!=e->song.feel[t].timing) {
            uint64_t now=e->tempo_clock;
            // Seek from the exact tick, before its fractional overshoot.
            if (e->clock>=TICK_UNITS) e->tempo_clock-=e->clock-TICK_UNITS;
            clock_reset(e,t);
            e->tempo_clock=now;
        }
        if (e->loop_phrase==EMPTY) generator_edit(e,t,&old.source[t],false);
    }
    arpeg_sync(e);
}

void apply_variation(Engine *e) { replace_music(e,false); }

static void switch_scene(Engine *e, int slot) {
    const SongScene *old=e->arranged ? current(e) : NULL;
    int fade=old && old->transition==SCENE_FADE && e->outgoing ? old->fade : 0;
    bool interrupted=e->tempo_clock<e->fade_units;
    if (fade) preserve(e);
    int from=e->arranged ? e->slot : ORDER_SLOTS;
    memset(e->amp,0,sizeof e->amp);
    if (!fade || interrupted) for (int t=0; t<TRACKS; t++) {
        memcpy(e->bus.previous[t],e->stem[t],sizeof e->stem[t]);
        e->bus.source_fade[t]=256;
    }
    notes_finish(e);
    unsigned carry=e->clock-TICK_UNITS;
    if (e->tape.started && !e->tape.done) e->tape.end-=e->tempo_clock-carry;
    if (!e->arranged) {
        scene_capture(&e->original,&e->song);
        e->arranged=true;
    }
    if (e->variation) replace_music(e,true);
    if (slot!=from+1) battle_seek(e,slot);
    else e->fight_units+=e->tempo_clock-carry;
    enter(e,slot);
    int bars=current(e)->bars;
    if (!bars && e->offline) bars=1;
    if (bars && fade>bars) fade=bars;
    e->fade_units=fade*bar_units(&e->song);
    if (fade && !interrupted) memset(e->bus.source_fade,0,sizeof e->bus.source_fade);
    e->audition=NULL;
    e->pending=e->independent=e->edges=0;
    e->enabled=e->song.enabled;
    e->row=e->scene_row;
    e->chain_row=e->first_step=e->bar_step=0;
    e->step=-1;
    e->tick=TICKS-1;
    e->clock=TICK_UNITS;
    e->tempo_clock=0;
    e->next_free=e->next_orbit=e->next_track=e->next_note=UINT64_MAX;
    memset(e->mod,0,sizeof e->mod);
    memset(e->input,0,sizeof e->input);
    strum_release(e);
    e->stroke_due=0;
    if (e->live_count) memset(e->live,0,sizeof e->live);
    e->live_count=0;
    for (int t=0; t<TRACKS; t++) {
        e->delayed[t].count=0;
        e->bus.mute[t]=(e->scene_mute>>t)&1;
        if (track_enabled(&e->song,t)) continue;
        clear_lanes(e->voice[t]);
        e->foley[t]=(Foley){0};
        e->foleys&=~(1<<t);
    }
    restart_tracks(e);
    e->tempo_clock=carry;
    e->clock+=carry;
}

// Called before the first sample of a master tick, before note generation.
void arrangement_tick(Engine *e) {
    uint64_t tick=e->tempo_clock/TICK_UNITS;
    // Reach the old ramp's value at this exact boundary before taking
    // the starting tempo of a new ramp (including an early live cue).
    if (e->arranged && !e->tempo_lock)
        e->bpm=tempo(e->from_bpm,e->song.bpm,e->ramp_ticks,tick);
    if (tick && !(tick%(bar_steps(&e->song)*TICKS))) {
        int next=e->queued;
        if (e->arranged) {
            SongScene *c=current(e);
            int bars=c->bars ? c->bars : e->offline;
            if (next==EMPTY && bars && tick>=(unsigned)(bars*bar_steps(&e->song)*TICKS)) {
                Arrangement *a=&e->song.arrangement;
                if (e->slot+1==a->length && !a->loop && !e->offline) {
                    engine_tail(e);
                    e->finished=true;
                    return;
                }
                next=(e->slot+1)%a->length;
            }
        }
        if (next!=EMPTY) switch_scene(e,next);
        else if (e->variation && !e->vary_scene) apply_variation(e);
    }
}
