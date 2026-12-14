// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

// Only the editor owns this journal. A step holds the other version of
// each differing chunk. Swapping in place works in either direction.
enum { CHUNK_BYTES=64, CHUNKS=(sizeof(Song)+CHUNK_BYTES-1)/CHUNK_BYTES };
typedef struct Change { uint16_t index; unsigned char data[CHUNK_BYTES]; } Change;
_Static_assert(CHUNKS<=UINT16_MAX && SAMPLES<=64,"history index capacity");

size_t history_limit(void) {
    return sizeof(History)+sizeof(Song)+HISTORY_STEPS*sizeof(Song);
}

size_t history_bytes(const History *h) {
    size_t bytes=sizeof *h+(h->current ? sizeof(Song) : 0);
    for (int i=0; i<h->count; i++) bytes+=h->step[i].count ? h->step[i].count*sizeof(Change) : sizeof(Song);
    return bytes;
}

static void discard(History *h, int keep) {
    while (h->count>keep) free(h->step[--h->count].change);
    h->cursor=keep;
    h->join=false;
}

void history_free(History *h) {
    discard(h,0);
    free(h->current);
    h->current=NULL;
}

void history_reset(UI *u) {
    History *h=&u->history;
    discard(h,0);
    if (!h->current) h->current=malloc(sizeof(Song));
    if (!h->current) { ui_message(u,"No memory for undo"); return; }
    *h->current=u->song;
    if (u->in_scene) scene_restore(h->current,&u->base,true,0);
}

const Edit *history_next(const History *h, bool redo) {
    int i=h->cursor-!redo;
    return i>=0 && i<h->count ? &h->step[i] : NULL;
}

// A freed slot must not acquire unrelated PCM before an undo or redo.
static uint64_t slots(const Song *s) {
    uint64_t mask=0;
    for (int i=-1; i<s->arrangement.count; i++) {
        const Instrument *bank=i<0 ? s->instrument : s->arrangement.scene[i].state.instrument;
        for (int j=0; j<INSTRUMENTS; j++) {
            const int *p=bank[j].param;
            if (*bank[j].folder || !uses_sample(p[TYPE])) continue;
            int n=p[TYPE]==GRANULAR ? 1 : p[ZONES];
            for (int z=0; z<n; z++) {
                int slot=p[zone_slot(z)];
                if ((unsigned)slot<SAMPLES) mask|=UINT64_C(1)<<slot;
            }
        }
    }
    return mask;
}

bool history_reserves(const History *h, int slot) {
    if ((unsigned)slot>=SAMPLES) return false;
    for (int i=0; i<h->count; i++) if ((h->step[i].samples>>slot)&1) return true;
    return false;
}

static size_t width(size_t offset) {
    return sizeof(Song)-offset<CHUNK_BYTES ? sizeof(Song)-offset : CHUNK_BYTES;
}

static void exchange(Song *s, Edit *edit) {
    // A dense edit holds a plain image (count zero). This keeps 100
    // worst-case edits below the memory ceiling as sources grow.
    if (!edit->count) {
        Song *image=(Song *)edit->change;
        for (size_t i=0; i<sizeof *s; i++) {
            unsigned char *a=(unsigned char *)s+i, *b=(unsigned char *)image+i;
            unsigned char c=*a; *a=*b; *b=c;
        }
        return;
    }
    unsigned char tmp[CHUNK_BYTES];
    for (int i=0; i<edit->count; i++) {
        Change *c=edit->change+i;
        size_t offset=c->index*CHUNK_BYTES, n=width(offset);
        unsigned char *p=(unsigned char *)s+offset;
        memcpy(tmp,p,n);
        memcpy(p,c->data,n);
        memcpy(c->data,tmp,n);
    }
}

void history_apply(UI *u, bool redo) {
    History *h=&u->history;
    Edit *edit=&h->step[h->cursor-!redo];
    exchange(h->current,edit);
    h->cursor+=redo ? 1 : -1;
    h->join=false;
    u->song=*h->current;
}

// Preserve the playhead for ordinary edits. Slot indices, ramps and sound
// inheritance belong to the transport and need rebuilding after a reorder.
static int scene_change(const Arrangement *a, const Arrangement *b) {
    if (memcmp(a,b,offsetof(Arrangement,scene))) return EMPTY;
    int scene=0;
    for (int i=0; i<a->count; i++) {
        const SongScene *x=a->scene+i, *y=b->scene+i;
        if (!memcmp(x,y,sizeof *x)) continue;
        if (scene || memcmp(x,y,offsetof(SongScene,mute))) return EMPTY;
        scene=i+1;
    }
    return scene;
}

static void describe(const UI *u, const Song *old, char label[EDIT_LABEL]) {
    const Song *s=&u->song;
    const Arrangement *a=&s->arrangement, *b=&old->arrangement;
    int t=u->track;
    const char *name=NULL, *track=NULL;
    if (a->length!=b->length) {
        name=!a->length ? "CLEAR ARRANGEMENT" : a->length<b->length ? "REMOVE BLOCK" :
             a->count>b->count ? "CAPTURE SCENE" : "REPEAT BLOCK";
    } else if (a->loop!=b->loop || memcmp(a->order,b->order,sizeof a->order)) name="SCENE ORDER";
    else if (u->picker==STEP_EDITOR && memcmp(s->rule,old->rule,sizeof s->rule))
        track=u->pick<=STEP_RAMP ? "RATCHET" : "CONDITION";
    else if (s->midi_clock!=old->midi_clock) name="MIDI CLOCK";
    else if (memcmp(s->midi,old->midi,sizeof s->midi)) track="MIDI ROUTE";
    else if (s->pad_cc!=old->pad_cc) name="MIDI CC";
    else if (memcmp(s->fx+PUMP_ON,old->fx+PUMP_ON,(FX_FIELDS-PUMP_ON)*sizeof(int))) name="PUMP";
    else if (memcmp(s->fx+COMP_ON,old->fx+COMP_ON,(PUMP_ON-COMP_ON)*sizeof(int))) name="COMPRESSOR";
    else if (memcmp(s->fx,old->fx,sizeof s->fx) || memcmp(s->bus,old->bus,sizeof s->bus)) name="MASTER FX";
    else if (memcmp(s->output,old->output,sizeof s->output)) name="EXPORT SETTINGS";
    else if (memcmp(s->mod,old->mod,sizeof s->mod) || memcmp(s->lfo,old->lfo,sizeof s->lfo)) name="MODULATION";
    else if (memcmp(&s->automation,&old->automation,sizeof s->automation)) name="MOVES";
    else {
        SceneState before={0}, after={0};
        scene_capture(&before,old);
        scene_capture(&after,s);
        int id=EMPTY;
        for (int i=0; i<a->count; i++) if (memcmp(&a->scene[i],&b->scene[i],sizeof(SongScene))) {
            id=i;
            before=b->scene[i].state;
            after=a->scene[i].state;
            break;
        }
#define CHANGED(field) memcmp(&before.field,&after.field,sizeof after.field)
        if (CHANGED(bpm)) name="TEMPO";
        else if (CHANGED(root)) name="KEY";
        else if (CHANGED(scale)) name="SCALE";
        else if (CHANGED(tuning)) name="TUNING";
        else if (CHANGED(rhythm)) name=CHANGED(rhythm.click) ? "METRONOME" : "RHYTHM";
        else if (CHANGED(progression)) name="CHORDS";
        else if (CHANGED(feel)) { track="RHYTHM"; t=u->rhythm_track; }
        else if (CHANGED(harmony)) track="HARMONY";
        else if (CHANGED(volume)) track="LEVEL";
        else if (CHANGED(send)) track="SEND";
        else if (!u->simple && u->screen==PHRASE && memcmp(s->phrase,old->phrase,sizeof s->phrase)) track="NOTE";
        else if (CHANGED(enabled)) {
            for (t=0; t<TRACKS; t++) if ((before.enabled^after.enabled)&(1<<t)) break;
            track=after.enabled&(1<<t) ? (u->simple ? "ADD" : "ENABLE") : (u->simple ? "REMOVE" : "DISABLE");
        } else if (id>=0 && a->scene[id].mute!=b->scene[id].mute) track="MUTE";
        else if (CHANGED(instrument)) {
            bool preset=u->simple && u->page==SOUND && !u->picker &&
                        u->sound_row<=PRESET && after.source[t].param[SOURCE_TYPE]!=LOOP;
            track=preset ? "PRESET" : "PATCH";
        } else if (CHANGED(arpeg)) track="ARPEGGIATOR";
        else if (CHANGED(source) || CHANGED(seed)) track="SOURCE";
        else if (id>=0) {
            snprintf(label,EDIT_LABEL,"SCENE %c",'A'+id);
            return;
        } else if (memcmp(s->phrase,old->phrase,sizeof s->phrase)) track="NOTE";
        else if (memcmp(s->chain,old->chain,sizeof s->chain)) name="CHAIN";
        else name="SONG ROW";
#undef CHANGED
    }
    if (track) snprintf(label,EDIT_LABEL,"%s TRACK %c",track,'1'+t);
    else snprintf(label,EDIT_LABEL,"%s",name);
}

static void record(UI *u, const char *name) {
    History *h=&u->history;
    Song *s=&u->song, *old=h->current;
    if (!old || !memcmp(s,old,sizeof *s)) return;
    Edit e={0};
    // Rebuild a held edit against the start of the gesture. Its footprint
    // can grow (e.g. a preset isolates a shared chain) or shrink to zero.
    if (h->join && !name) {
        exchange(old,&h->step[h->cursor-1]);
        discard(h,h->cursor-1);
    }
    uint16_t changed[CHUNKS];
    for (size_t i=0; i<sizeof *s; i+=CHUNK_BYTES)
        if (memcmp((char *)s+i,(char *)old+i,width(i))) changed[e.count++]=i/CHUNK_BYTES;
    if (!e.count) return;
    if (name) snprintf(e.label,sizeof e.label,"%s",name);
    else describe(u,old,e.label);
    discard(h,h->cursor);
    if (h->count==HISTORY_STEPS) {
        free(h->step[0].change);
        memmove(h->step,h->step+1,(--h->count)*sizeof(Edit));
    }
    if (e.count*sizeof(Change)>=sizeof(Song)) e.count=0;
    e.change=malloc(e.count ? e.count*sizeof(Change) : sizeof(Song));
    if (!e.change) {
        discard(h,0);
        *old=*s;
        ui_message(u,"Low memory - undo history cleared");
        return;
    }
    e.scene=scene_change(&s->arrangement,&old->arrangement);
    e.samples=slots(old)|slots(s);
    if (!e.count) {
        memcpy(e.change,old,sizeof *old);
        *old=*s;
    }
    for (int j=0; j<e.count; j++) {
        Change *c=&e.change[j];
        c->index=changed[j];
        size_t i=c->index*CHUNK_BYTES;
        memcpy(c->data,(char *)old+i,width(i));
        memcpy((char *)old+i,(char *)s+i,width(i));
    }
    h->step[h->count++]=e;
    h->cursor=h->count;
    // Named jobs (e.g. a take arriving while a key is held) are
    // independent transactions, even between repeats of one input.
    h->join=h->gesture && !name;
}

void history_record(UI *u, const char *name) {
    // Compare exactly what Save Song would see. Playback and browsing a
    // different letter change the overlay but never enter the journal.
    SceneState live;
    int pages=menu_pages(u);
    if (u->in_scene) {
        scene_capture(&live,&u->song);
        scene_restore(&u->song,&u->base,true,0);
    }
    record(u,name);
    if (u->in_scene) scene_restore(&u->song,&live,true,0);
    if ((u->menu==PAGES || u->picker==PAGE_HELP) && u->item>=pages)
        u->item+=menu_pages(u)-pages;
}
