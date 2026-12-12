// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <stdio.h>
#include <string.h>

static int bound(int x, int min, int max) {
    return x<min ? min : x>max ? max : x;
}
static int row(const UI *u) { return bound(u->cursor[SONG]-3,0,ROWS-1); }
int selected_chain(const UI *u) {
    return u->song.order[row(u)][u->track];
}
int selected_phrase(const UI *u) {
    int c=selected_chain(u);
    return c==EMPTY ? EMPTY : u->song.chain[c][u->cursor[CHAIN]];
}
const Step *selected_step(const UI *u) {
    int p=selected_phrase(u);
    return p==EMPTY ? &empty_step : &u->song.phrase[p][u->cursor[PHRASE]];
}
int selected_instrument(const UI *u) {
    return selected_step(u)->field[INSTRUMENT];
}

void ui_init(UI *u, Queue *q, const Bank *bank, const Song *song) {
    *u=(UI){.song=*song,.queue=q,.bank=bank,.cursor={3},.file=1,
            .preview_track=-1,.button=-1,.hat=-1};
}

static void message(UI *u, const char *msg) {
    snprintf(u->message,sizeof u->message,"%s",msg);
    u->message_until=SDL_GetTicks()+3200;
}

static void send_command(UI *u, Command c) {
    // Backpressure is confined to the producer. Never drop a release.
    while (!enqueue(u->queue,c,&u->song)) SDL_Delay(1);
}

static void stop(UI *u) {
    send_command(u,(Command){.type=STOP});
    u->playing=u->looping=false;
    u->preview_track=-1;
}

static void file_action(UI *u, bool save) {
    char path[64], error[96];
    if (u->file==0) strcpy(path,"songs/demo.bsong");
    else snprintf(path,sizeof path,"songs/%02d.bsong",u->file);
    if (save) {
        if (u->file==0 || u->file==17) message(u,"Choose slot 01-16");
        else message(u,song_save(&u->song,path) ? "Saved" : "Save failed");
    } else {
        if (u->file==17) song_init(&u->song);
        else if (!song_load(&u->song,path,error,sizeof error)) { message(u,error); return; }
        stop(u);
        send_command(u,(Command){.type=SYNC});
        u->screen=SONG;
        u->cursor[CHAIN]=u->cursor[PHRASE]=u->cursor[PATCH]=u->track=u->column=0;
        message(u,u->file==17 ? "Blank song" : "Loaded");
    }
}

static void preview(UI *u) {
    const int *f=selected_step(u)->field;
    int inst=selected_instrument(u);
    const int *p=u->song.instrument[inst].param;
    if (p[TYPE]==SAMPLE && !u->bank->slot[p[SLOT]].pcm) message(u,"Sample slot empty");
    u->preview_track=u->track;
    send_command(u,(Command){.type=PREVIEW,.track=u->track,.note=f[NOTE]>=0 && f[NOTE]<OFF ?
                 f[NOTE] : 60,.instrument=inst,.level=f[LEVEL]});
}

static void change(UI *u, int d, bool coarse, bool reset) {
    int y=u->cursor[u->screen], *v, min=0, max=100, def=EMPTY, jump=16;
    switch (u->screen) {
    case SONG:
        if (y==0) {
            u->file=reset ? 1 : bound(u->file+d*(coarse ? 4 : 1),0,17);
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
        int *fields=u->song.phrase[selected_phrase(u)][y].field;
        v=&fields[i];
        min=field_min[i]; max=field_max[i]; def=empty_step.field[i];
        if (i==VALUE) {
            if (fields[FX]==TEMPO) { min=40; def=u->song.bpm; jump=10; }
            else max=255;
        }
        if (i==NOTE) {
            jump=12;
            if (*v==EMPTY) { *v=reset ? OFF : 60; goto sync; }
        }
        break;
    }
    default:
        v=&u->song.instrument[selected_instrument(u)].param[y];
        min=param_min[y]; max=param_max[y]; def=default_instrument.param[y];
        jump=max>=10000 ? 1000 : max>=1000 ? 100 : 10;
    }
    *v=reset ? def : bound(*v+d*(coarse ? jump : 1),min,max);
sync:
    if (u->screen==PHRASE && u->column==FX) {
        int *fields=u->song.phrase[selected_phrase(u)][y].field;
        if (fields[FX]==TEMPO && fields[VALUE]<40) fields[VALUE]=u->song.bpm;
        if (fields[FX]!=TEMPO && fields[VALUE]>255) fields[VALUE]=255;
    }
    send_command(u,(Command){.type=SYNC});
}

static void direction(UI *u, int action) {
    int d=action==UP || action==RIGHT ? 1 : -1;
    bool vertical=action<=DOWN;
    if (u->held[NAV]) {
        if (vertical) return;
        if (d>0 && ((u->screen==SONG && (u->cursor[SONG]<3 || selected_chain(u)==EMPTY)) ||
                    (u->screen==CHAIN && selected_phrase(u)==EMPTY))) {
            message(u,"Set a link with A + RIGHT");
            return;
        }
        u->screen=bound(u->screen+d,0,SCREENS-1);
    } else if (u->held[EDIT]) change(u,d,vertical,false);
    else if (vertical) {
        const int heights[]={ROWS+3,ROWS,STEPS,PARAMS};
        int *y=&u->cursor[u->screen];
        *y=(*y-d+heights[u->screen])%heights[u->screen];
    } else if (u->screen==SONG) u->track=bound(u->track+d,0,TRACKS-1);
    else if (u->screen==PHRASE) u->column=bound(u->column+d,0,FIELDS-1);
}

void ui_action(UI *u, int action, bool down) {
    if (down==u->held[action]) return;
    u->held[action]=down;
    if (!down) {
        if (action==AUDITION && u->preview_track>=0) {
            send_command(u,(Command){.type=RELEASE_KEY,.track=u->preview_track});
            u->preview_track=-1;
        }
        return;
    }
    if (action==HELP && (!u->held[NAV] || u->help)) { u->help=!u->help; return; }
    if (u->help) return;
    if (action<=RIGHT) {
        direction(u,action);
        u->repeat=SDL_GetTicks()+350;
    } else if (u->held[NAV]) {
        if (action==HELP || action==CLEAR) file_action(u,action==HELP);
    } else if (action==CLEAR) change(u,0,false,true);
    else if (action==AUDITION) preview(u);
    else if (action==START) {
        if (u->playing) { stop(u); return; }
        int phrase=u->held[EDIT] ? selected_phrase(u) : EMPTY;
        if (u->held[EDIT] && phrase==EMPTY) { message(u,"No phrase selected"); return; }
        u->playing=true;
        u->looping=phrase!=EMPTY;
        u->preview_track=-1;
        send_command(u,(Command){.type=PLAY,.track=u->track,.row=row(u),.phrase=phrase});
    }
}

void ui_update(UI *u) {
    Uint32 now=SDL_GetTicks();
    if (u->held[MENU] || (u->held[NAV] && u->held[START])) {
        if (!u->exit_since) u->exit_since=now;
        else if (now-u->exit_since>=1000) u->quit=true;
    } else u->exit_since=0;
    if (!u->help && !u->held[NAV] && SDL_TICKS_PASSED(now,u->repeat)) {
        for (int i=UP; i<=RIGHT; i++) if (u->held[i]) direction(u,i);
        u->repeat=now+85;
    }
}
