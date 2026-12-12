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
    return p==EMPTY ? &empty_step : &u->song.phrase[p][u->cursor[PHRASE]][u->lane];
}
int selected_instrument(const UI *u) {
    if (u->screen==SOURCE || u->screen==MATRIX || (u->screen==PATCH && u->patch_source) ||
        (u->screen==SONG && u->song.source[u->track].param[SOURCE_TYPE]))
        return u->song.source[u->track].param[PATCH_ID];
    return selected_step(u)->field[INSTRUMENT];
}

void ui_init(UI *u, Queue *q, const Bank *bank, const Song *song) {
    *u=(UI){.song=*song,.queue=q,.bank=bank,.cursor={3},.file=1,.length=16,
            .preview_track=-1,.button=-1,.hat=-1};
}

static void message(UI *u, const char *msg) {
    snprintf(u->message,sizeof u->message,"%s",msg);
    u->message_until=SDL_GetTicks()+3200;
}

// Each input action needs at most two commands. Leave room for a key-up.
// Only the audio consumer can change the available space between these calls.
static bool room(UI *u) {
    Queue *q=u->queue;
    unsigned free=(atomic_load(&q->tail)+CAPACITY-1-atomic_load(&q->head))%CAPACITY;
    if (free>=3) return true;
    message(u,"Audio queue busy");
    return false;
}

static void send_command(UI *u, Command c) {
    enqueue(u->queue,c,&u->song);
}

void ui_receive(UI *u) {
    Queue *q=u->queue;
    unsigned i=atomic_load_explicit(&q->read,memory_order_relaxed);
    unsigned end=atomic_load_explicit(&q->write,memory_order_acquire);
    while (i!=end) {
        Snapshot *s=&q->live[i];
        for (int t=0; t<TRACKS; t++) {
            Scene *a=&s->scene[t];
            if (s->frame<u->live.frame || a->type!=BUTTERFLY || a->twin!=u->live.scene[t].twin)
                u->count[t]=0;
            if (a->type==BUTTERFLY && s->frame!=u->live.frame) {
                for (int b=0; b<=a->twin; b++) u->trail[t][b][u->head[t]]=a->orbit[b];
                u->head[t]=(u->head[t]+1)%TRAIL;
                if (u->count[t]<TRAIL) u->count[t]++;
            }
        }
        u->live=*s;
        i=(i+1)%CAPACITY;
        atomic_store_explicit(&q->read,i,memory_order_release);
    }
    if (!atomic_load_explicit(&q->ready,memory_order_acquire)) return;
    if (q->result.id==u->take_id) {
        if (!room(u) && !u->quit) return;
        int dest=song_insert(&u->song,&q->result,u->rec_row);
        u->recording=false;
        if (dest==EMPTY) message(u,"No free row or pattern space");
        else {
            char label[80];
            snprintf(label,sizeof label,"Take T%d row %02X - switch source to phrases",q->result.track+1,dest);
            message(u,label);
            send_command(u,(Command){.type=SYNC});
        }
    }
    atomic_store_explicit(&q->ready,0,memory_order_release);
}

static void stop(UI *u) {
    send_command(u,(Command){.type=STOP});
    u->playing=u->looping=u->recording=false;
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
        u->take_id++;
        u->lane=u->cursor[SOURCE]=0;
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

int source_field(const UI *u, int y) {
    int type=u->song.source[u->track].param[SOURCE_TYPE];
    if (y<3) return y;
    if (y<7) return EMPTY;
    return (type==TUMBLER ? N_SIDES : CHAOS)+y-7;
}

static void record(UI *u) {
    if (!u->playing || u->looping || !u->song.source[u->track].param[SOURCE_TYPE]) {
        message(u,"Play a generator first");
        return;
    }
    if (u->recording || atomic_load(&u->queue->ready)) { message(u,"Take pending"); return; }
    u->recording=true;
    u->rec_row=row(u);
    u->rec_track=u->track;
    send_command(u,(Command){.type=RECORD,.track=u->track,.length=u->length,.id=++u->take_id});
    message(u,"Recording to free phrases");
}

static void change(UI *u, int d, bool coarse, bool reset) {
    int y=u->cursor[u->screen], *v, min=0, max=100, def=EMPTY, jump=16;
    switch (u->screen) {
    case SOURCE: {
        int field=source_field(u,y);
        if (field>=0) {
            if (field==SOURCE_TYPE && u->recording && u->rec_track==u->track) {
                message(u,"Finish recording first"); return;
            }
            v=&u->song.source[u->track].param[field];
            min=source_min[field]; max=source_max[field]; def=default_source.param[field];
            jump=max>=1000 ? 100 : max>30 ? 10 : 2;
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
            jump=i==AMOUNT ? 10 : i==FROM ? 6 : 2;
        } else {
            v=&u->song.lfo[y-MODS][i]; min=lfo_min[i]; max=lfo_max[i]; def=default_lfo[i];
            jump=i==HZ100 ? 100 : 4;
        }
        break;
    }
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
        int *fields=u->song.phrase[selected_phrase(u)][y][u->lane].field;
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
        int *fields=u->song.phrase[selected_phrase(u)][y][u->lane].field;
        if (fields[FX]==TEMPO && fields[VALUE]<40) fields[VALUE]=u->song.bpm;
        if (fields[FX]!=TEMPO && fields[VALUE]>255) fields[VALUE]=255;
    }
    send_command(u,(Command){.type=SYNC});
}

static void direction(UI *u, int action) {
    int d=action==UP || action==RIGHT ? 1 : -1;
    bool vertical=action<=DOWN;
    if (u->held[NAV]) {
        if (vertical) {
            if (u->screen==PHRASE) u->lane=bound(u->lane+d,0,VOICES-1);
            else if (u->screen==SOURCE && action==DOWN && room(u)) record(u);
            else if (action==UP) u->screen=SOURCE;
            return;
        }
        int next=(u->screen+d+SCREENS)%SCREENS;
        if (next==CHAIN && (u->cursor[SONG]<3 || selected_chain(u)==EMPTY)) {
            message(u,"Set a link with A + RIGHT");
            return;
        }
        if (next==PHRASE && (selected_phrase(u)==EMPTY || (u->screen==PATCH && u->patch_source))) {
            if (u->screen==CHAIN) { message(u,"Set a link with A + RIGHT"); return; }
            next=SONG;
        }
        if (next==PATCH) u->patch_source=u->screen==MATRIX;
        u->screen=next;
    } else if (u->held[EDIT]) { if (room(u)) change(u,d,vertical,false); }
    else if (vertical) {
        int type=u->song.source[u->track].param[SOURCE_TYPE];
        const int heights[]={ROWS+3,STEPS,STEPS,PARAMS,MODS+LFOS,type==TUMBLER ? 15 : type==BUTTERFLY ? 14 : 7};
        int *y=&u->cursor[u->screen];
        *y=(*y-d+heights[u->screen])%heights[u->screen];
        if (u->cursor[MATRIX]>=MODS && u->mod_column>=LFO_FIELDS) u->mod_column=LFO_FIELDS-1;
    } else if (u->screen==SONG || u->screen==SOURCE) {
        u->track=bound(u->track+d,0,TRACKS-1);
        u->cursor[SOURCE]=0;
    } else if (u->screen==MATRIX)
        u->mod_column=bound(u->mod_column+d,0,u->cursor[MATRIX]<MODS ? ROUTE_FIELDS-1 : LFO_FIELDS-1);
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
    } else if (!room(u)) return;
    else if (u->held[NAV]) {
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
    ui_receive(u);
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
