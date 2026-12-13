// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <string.h>

void scene_capture(SceneState *a, const Song *s) {
    a->bpm=s->bpm;
    a->root=s->root;
    a->scale=s->scale;
    a->enabled=s->enabled;
    a->seed=s->seed;
    a->rhythm=s->rhythm;
    a->progression=s->progression;
    memcpy(a->volume,s->volume,sizeof a->volume);
    memcpy(a->send,s->send,sizeof a->send);
    memcpy(a->feel,s->feel,sizeof a->feel);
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
    s->enabled=a->enabled;
    s->rhythm=a->rhythm;
    s->progression=a->progression;
    memcpy(s->volume,a->volume,sizeof s->volume);
    memcpy(s->send,a->send,sizeof s->send);
    memcpy(s->feel,a->feel,sizeof s->feel);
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
uint64_t arrangement_frames(const Song *s, int *bars, bool whole) {
    const Arrangement *a=&s->arrangement;
    int from=s->bpm, count=0;
    uint64_t frames=0, carry=0;
    for (int i=0; whole ? i<a->length : count<*bars; i++) {
        const SongScene *c=&a->scene[a->order[i%a->length]];
        int n=c->bars ? c->bars : 1, length=ramp_ticks(c,n);
        if (!whole && n>*bars-count) n=*bars-count;
        count+=n;
        int end=n*ticks(c);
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

static SongScene *current(Engine *e) {
    Arrangement *a=&e->song.arrangement;
    return &a->scene[a->order[e->slot]];
}

static void enter(Engine *e, int slot) {
    e->slot=slot;
    e->queued=EMPTY;
    e->revision++;
    e->refresh_sends=true;
    SongScene *c=current(e);
    e->scene_mute=c->mute;
    e->bus.live.mute=e->bus.live.solo=0;
    e->transpose=c->transpose;
    e->from_bpm=e->bpm;
    e->ramp_ticks=ramp_ticks(c,c->bars ? c->bars : e->offline);
    scene_restore(&e->song,&c->state,c->sounds,c->transpose);
    if (!e->tempo_lock && !e->ramp_ticks) e->bpm=e->song.bpm;
}

void arrangement_start(Engine *e) {
    e->arranged=true;
    scene_capture(&e->original,&e->song);
    enter(e,0);
}

void scene_queue(Engine *e, int slot) {
    if (e->playing && e->loop_phrase==EMPTY && (unsigned)slot<(unsigned)e->song.arrangement.length)
        e->queued=slot;
}

// Retain the actual running generators, clips, clocks and sounding voices.
// The two transports have independent wave caches but share a single FX bus.
static void preserve(Engine *e) {
    Engine *o=e->outgoing;
    memcpy(&o->song,&e->song,offsetof(Song,arrangement));
    o->bank=e->bank;
    o->enabled=e->enabled;
    o->pending=e->pending;
    o->preview=e->preview;
    o->chord=e->chord;
    o->tempo_lock=true;
    o->transpose=e->transpose;
    o->bus.active=e->bus.active;
    o->live_count=e->live_count;
    memcpy(o->live,e->live,sizeof o->live);
    for (int i=0; i<o->live_count; i++) {
        o->live[i].played=NULL;
        o->live[i].voice.cache=0;
    }
    memcpy(o->bus.mute,e->bus.mute,sizeof o->bus.mute);
    memcpy(o->bus.send,e->bus.send,sizeof o->bus.send);
    memcpy(o->voice,e->voice,sizeof o->voice);
    for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) o->voice[t][k].cache=0;
    memcpy(o->generator,e->generator,sizeof o->generator);
    memcpy(o->player,e->player,sizeof o->player);
    memcpy(o->lfo,e->lfo,sizeof o->lfo);
    memcpy(o->input,e->input,sizeof o->input);
    memcpy(o->mod,e->mod,sizeof o->mod);
    o->first_step=e->first_step;
    memcpy(o->bend,e->bend,sizeof o->bend);
    // Contiguous sequencer state, from bpm through the track deadlines.
    memcpy((char *)o+offsetof(Engine,bpm),(char *)e+offsetof(Engine,bpm),
           offsetof(Engine,click_left)-offsetof(Engine,bpm));
    o->playing=true;
}

static void switch_scene(Engine *e, int slot) {
    const SongScene *old=e->arranged ? current(e) : NULL;
    int fade=old && old->transition==SCENE_FADE && e->outgoing ? old->fade : 0;
    bool interrupted=e->tempo_clock<e->fade_units;
    if (fade) preserve(e);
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
    enter(e,slot);
    int bars=current(e)->bars;
    if (!bars && e->offline) bars=1;
    if (bars && fade>bars) fade=bars;
    e->fade_units=fade*bar_units(&e->song);
    if (fade && !interrupted) memset(e->bus.source_fade,0,sizeof e->bus.source_fade);
    e->audition=NULL;
    e->pending=e->independent=e->edges=0;
    e->enabled=e->song.enabled;
    e->row=e->chain_row=e->first_step=e->bar_step=0;
    e->step=-1;
    e->tick=TICKS-1;
    e->clock=TICK_UNITS;
    e->tempo_clock=0;
    e->next_free=e->next_orbit=e->next_track=e->next_note=UINT64_MAX;
    memset(e->mod,0,sizeof e->mod);
    memset(e->input,0,sizeof e->input);
    memset(e->live,0,sizeof e->live);
    e->live_count=0;
    for (int t=0; t<TRACKS; t++) {
        e->delayed[t].count=0;
        e->bus.mute[t]=(e->scene_mute>>t)&1;
        if (!track_enabled(&e->song,t)) memset(e->voice[t],0,sizeof e->voice[t]);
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
    }
}
