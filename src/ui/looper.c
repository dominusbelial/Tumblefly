// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"

static int bound(int x, int high) { return x<0 ? 0 : x>high ? high : x; }

static void send_loop(UI *u, int op, int index, int value) {
    Deck *d=&u->deck;
    Command c={.type=LIVE_LOOP,.looper=&d->audio,.row=op,.track=index,.level=value,.id=d->serial+1};
    if (enqueue(u->queue,c,NULL)) d->serial++;
    else ui_message(u,"Audio queue busy");
}

static void map_buttons(UI *u) {
    int *m=u->prefs.mapping;
    atomic_store(&u->queue->loop_map,m[0]|(m[1]<<16));
}

void deck_open(UI *u) {
    Deck *d=&u->deck;
    if (!d->audio.pool) {
        if (!looper_init(&d->audio)) { ui_message(u,"No memory for looper"); return; }
        d->bars=4;
        send_loop(u,LP_CLEAR,0,0);
    }
    library_hear(u,false);
    if (!u->sampler.device) ui_scan(u,0);
    d->open=true;
    d->help=d->mapping=false;
    u->message_until=0;
    map_buttons(u);
}

bool deck_exists(const UI *u) {
    const LoopView *v=&u->live.loop;
    return v->total || v->state || u->deck.serial!=v->ack;
}

void deck_clear(UI *u) {
    if (u->deck.audio.pool) send_loop(u,LP_CLEAR,0,0);
}

void ui_request_quit(UI *u) {
    if (!deck_exists(u)) u->quit=true;
    else {
        u->deck.prompt=ASK_QUIT;
        u->consumed[MENU]=u->held[MENU];
        u->consumed[START]=u->held[START];
    }
}

void tempo_prompt(UI *u, int slot) {
    if (slot<0 || !u->bank->tempo[slot].bpm) { ui_message(u,"No tempo"); return; }
    u->deck.prompt=ASK_TEMPO;
    u->deck.slot=slot;
    u->deck.octave=0;
}

static void cycle_loop(UI *u) {
    const LoopView *v=&u->live.loop;
    Deck *d=&u->deck;
    if (!ui_room(u) || u->lead || u->job.pending) return;
    if (u->sampler.work.thread || u->sampler.dialog || u->capture || u->notes ||
        u->recording || u->writing || atomic_load(&u->queue->input.state)) {
        ui_message(u,"Finish other take first");
        return;
    }
    if ((!u->sampler.device || u->sampler.resample) && (v->state!=LP_STOP || !v->layers)) {
        ui_message(u,"Choose audio input on RECORD");
        return;
    }
    if (!v->layers && !v->state) {
        int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm;
        if (bar_units(&u->song)*d->bars>(uint64_t)bpm*LIVE_MAX) {
            ui_message(u,"Too long for stereo WAV - use fewer bars");
            return;
        }
    }
    u->message_until=0;
    if (!u->playing || (!v->layers && !v->state && u->prefs.click.bars)) {
        ui_count_in(u,u->prefs.click.bars ? LEAD_LOOP : NO_LEAD,EMPTY);
        if (v->layers) return; // PLAY itself restarts the loop.
    }
    send_loop(u,LP_CYCLE,d->bars,u->prefs.latency);
}

static void halt_loop(UI *u) {
    if (u->live.loop.state) send_loop(u,LP_HALT,0,0);
    else if (deck_exists(u)) u->deck.prompt=ASK_CLEAR;
    else u->deck.open=false;
}

void deck_update(UI *u) {
    Deck *d=&u->deck;
    const LoopView *v=&u->live.loop;
    if (!d->audio.pool || u->quit) return;
    if (v->error && v->ack!=d->reported) {
        d->reported=v->ack;
        ui_message(u,v->error==LP_LONG ? "Too long - use fewer bars" :
            v->error==LP_FULL ? "Layer or memory limit - delete a layer" :
            v->error==LP_LIMIT ? "Free reached the stereo WAV limit" : "Finish layer first");
    }
    if (d->layer>=v->layers) d->layer=v->layers ? v->layers-1 : 0;
    if (!u->sampler.device && v->state!=LP_STOP && v->state!=LP_PLAY && d->serial==v->ack) {
        send_loop(u,LP_HALT,0,0);
        ui_message(u,"Input lost - unfinished layer cancelled");
    }
    unsigned buttons=atomic_exchange(&u->queue->loop_buttons,0);
    if (d->prompt || d->mapping || u->job.pending || u->sampler.dialog) return;
    if (buttons&2) {
        if (u->lead==LEAD_LOOP) {
            enqueue(u->queue,(Command){.type=STOP},NULL);
            u->playing=false;
            u->lead=u->remaining=0;
        } else halt_loop(u);
    } else if (buttons&1) cycle_loop(u);
}

void deck_action(UI *u, int action) {
    Deck *d=&u->deck;
    const LoopView *v=&u->live.loop;
    int delta=action==UP || action==LEFT ? -1 : 1;
    if (d->prompt==ASK_DELETE) {
        if (action==EDIT) send_loop(u,LP_DELETE,d->layer,0);
        return;
    }
    if (d->mapping) {
        if (action<=RIGHT) d->pick=(d->pick+257+delta*(action<=DOWN ? 1 : 16))%257;
        else if (action==AUDITION) d->pick=0;
        else if (action==CLEAR || action==MENU) d->mapping=false;
        else if (action==EDIT) {
            int i=d->row-DECK_CYCLE;
            if (d->pick && d->pick==u->prefs.mapping[1-i]) u->prefs.mapping[1-i]=0;
            u->prefs.mapping[i]=d->pick;
            d->mapping=false;
            map_buttons(u);
            settings_save(u);
        }
        return;
    }
    if (action==HELP) { d->help=!d->help; return; }
    if (d->help) {
        if (action==MENU || action==CLEAR) d->help=false;
        return;
    }
    if (action==MENU) { d->open=false; return; }
    if (action==CLEAR) { halt_loop(u); return; }
    if (action==AUDITION) { cycle_loop(u); return; }
    if (action<=DOWN) {
        d->row=(d->row+DECK_ROWS+delta)%DECK_ROWS;
        u->message_until=0;
        return;
    }
    if (action!=EDIT && action!=LEFT && action!=RIGHT) return;
    bool a=action==EDIT;
    if (d->row>=DECK_LAYER && d->row<=DECK_UNDO && !v->layers) {
        ui_message(u,"X to record first layer");
        return;
    }
    switch (d->row) {
    case DECK_LENGTH:
        if (v->state || v->total) ui_message(u,"Clear loop to change bars");
        else if (delta>0) d->bars=d->bars==16 ? 0 : d->bars ? 2*d->bars : 1;
        else d->bars=d->bars ? d->bars/2 : 16;
        break;
    case DECK_LAYER: d->layer=(d->layer+v->layers+delta)%v->layers; break;
    case DECK_LEVEL: send_loop(u,LP_LEVEL,d->layer,bound(v->layer[d->layer].level+5*delta,150)); break;
    case DECK_MUTE: send_loop(u,LP_MUTE,d->layer,0); break;
    case DECK_DELETE: if (a) d->prompt=ASK_DELETE; break;
    case DECK_UNDO: if (a) send_loop(u,LP_UNDO,0,0); break;
    case DECK_REDO:
        if (v->total==v->layers) ui_message(u,"No layer to redo");
        else if (a) send_loop(u,LP_REDO,0,0);
        break;
    case DECK_VOLUME: send_loop(u,LP_VOLUME,0,bound(v->volume+5*delta,150)); break;
    case DECK_SILENT: send_loop(u,LP_SILENT,0,0); break;
    case DECK_SEND: send_loop(u,LP_SEND,0,bound(v->send+5*delta,100)); break;
    case DECK_LATENCY:
        u->prefs.latency=bound(u->prefs.latency+(a ? 10 : delta),500);
        settings_save(u);
        break;
    case DECK_CYCLE: case DECK_STOP:
        if (a) { d->mapping=true; d->pick=u->prefs.mapping[d->row-DECK_CYCLE]; }
        break;
    case DECK_SAVE:
        if (!a) break;
        // The acknowledged snapshot names immutable slots. Only CYCLE
        // writes PCM, and is gated until the sample worker has joined.
        if (u->sampler.work.thread || d->serial!=v->ack || !v->layers ||
            (v->state!=LP_PLAY && v->state!=LP_STOP)) ui_message(u,"Finish layer first");
        else sample_take(u,BOUNCE);
        break;
    }
}
