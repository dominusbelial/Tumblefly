// SPDX-License-Identifier: GPL-3.0-or-later
// Included by draw.c for the shared bitmap font and controller hints.
static const char *const loop_state[]={"STOP","ARM","REC","PLAY","ARM DUB","DUB"};

static void mapping_name(char name[32], int value) {
    if (!value) strcpy(name,"OFF");
    else if (value<=128) snprintf(name,32,"NOTE %d",value-1);
    else snprintf(name,32,"CC %d",value-129);
}

static void deck_draw(const UI *u, SDL_Renderer *r) {
    const Deck *d=&u->deck;
    const LoopView *v=&u->live.loop;
    bool small=small_ui(u);
    int z=small ? 2 : 3, x=8*z, w=small ? 640 : 1024, bottom=small ? 419 : 678;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    rect(r,0,bottom,w,100,0x080e19);
    if (d->help) {
        static const char *const lines[]={
            "CHOOSE INPUT AND GAIN ON SAMPLE / RECORD.",
            "X   RECORD ON THE DOWNBEAT OR COUNT-IN.",
            "FREE   X AGAIN ROUNDS TO THE NEAREST BAR.",
            "X   ADD ONE PASS. X AGAIN ENDS A DUB EARLY.",
            "A ON STOP. AGAIN ASKS TO CLEAR. B BACK.",
            "START   STOP OR RESTART WITH THE SONG.",
            "INPUT OFFSET   ADVANCE NEW AUDIO BY MS.",
            "MIDI   MAP A NOTE OR CC. SUSTAIN IS CC 64.",
            "A   BOUNCE MIX TO A NEW WAV BEFORE QUITTING.",
            "ON LOOP SOUND OR LIBRARY   SELECT + A TEMPO."
        };
        text(r,x,14*z,z,MINT,"LIVE LOOPER");
        for (unsigned i=0; i<SDL_arraysize(lines); i++) text(r,x,(32+17*i)*z,z,TEXT,"%s",lines[i]);
        if (d->prompt || u->lead || u->held[MENU]) return;
        hint_line(r,small,0,"Y / B","BACK",NULL);
        return;
    }
    if (d->mapping) {
        text(r,x,14*z,z,MINT,"MIDI / %s",d->row==DECK_CYCLE ? "CYCLE" : "STOP AND CLEAR");
        int first=d->pick<4 ? 0 : d->pick>252 ? 248 : d->pick-4;
        scrollbar(r,w-x+4,32*z,160*z,first,9,257);
        for (int i=first; i<first+9; i++) {
            int y=(32+(i-first)*18)*z;
            bool sel=d->pick==i;
            char name[32];
            mapping_name(name,i);
            rect(r,x,y,w-2*x,16*z,sel ? MINT : PANEL);
            text(r,x+5*z,y+4*z,z,sel ? BG : TEXT,"%s",name);
            if (i==193) text(r,w/2,y+4*z,z,sel ? BG : GOLD,"SUSTAIN PEDAL");
        }
        if (d->prompt || u->lead || u->held[MENU]) return;
        hint_line(r,small,0,"UP/DOWN","PICK","LEFT/RIGHT","JUMP 16","X","OFF",NULL);
        hint_line(r,small,1,"A","CHOOSE","B","CANCEL",NULL);
        return;
    }
    int bar=v->frames ? 1+(int64_t)v->pos*v->bars/v->frames : 0;
    int slots=v->frames ? LIVE_POOL/v->frames : LIVE_LAYERS;
    if (slots>LIVE_LAYERS) slots=LIVE_LAYERS;
    int ink=v->state==LP_REC || v->state==LP_DUB ? 0xff6372 : MINT;
    text(r,x,14*z,z,ink,"LOOPER %s  %d/%d LAYERS",loop_state[v->state],v->layers,slots);
    int width=w-2*x;
    rect(r,x,26*z,width,5*z,LINE);
    if (v->frames) {
        rect(r,x,26*z,(int64_t)width*v->pos/v->frames,5*z,ink);
        for (int i=1; i<v->bars; i++) rect(r,x+width*i/v->bars,26*z,2,5*z,BG);
    }
    double left=v->layers ? (slots-v->layers)*v->frames/(double)RATE :
        ((v->frames ? v->frames : LIVE_MAX)-v->pos)/(double)RATE;
    text_fit(r,x,37*z,134*z,z,MUTED,ALIGN_LEFT,u->sampler.resample ? "SELECT MIC OR USB" : u->sampler.device ? u->sampler.name : "NO INPUT");
    text(r,w-164*z,37*z,z,GOLD,"BAR %d/%d   %.1F S LEFT",bar,v->bars,left);
    static const char *const labels[]={"LENGTH","STOP / CLEAR","LAYER","LAYER LEVEL","LAYER MUTE","DELETE LAYER","UNDO LAST LAYER","REDO LAYER",
        "LOOP LEVEL","LOOP MUTE","ECHO + ROOM SEND","INPUT OFFSET","MIDI CYCLE","MIDI STOP / CLEAR","BOUNCE LOOP TO SAMPLE"};
    int top=d->row<4 ? 0 : d->row>DECK_ROWS-4 ? DECK_ROWS-7 : d->row-3;
    int step=small ? 40 : 67;
    scrollbar(r,w-x+4,51*z,7*step-4,top,7,DECK_ROWS);
    for (int i=top; i<top+7; i++) {
        char value[32]="OPEN";
        const LoopLayer *a=&v->layer[d->layer];
        switch (i) {
        case DECK_LENGTH:
            if (!d->bars && !v->layers) strcpy(value,"FREE");
            else {
                int n=v->layers ? v->bars : d->bars;
                snprintf(value,32,"%d BAR%s",n,n==1 ? "" : "S");
            }
            break;
        case DECK_LAYER: snprintf(value,32,"%d / %d",d->layer+1,v->layers); break;
        case DECK_LEVEL: snprintf(value,32,"%d%%",a->level); break;
        case DECK_MUTE: strcpy(value,a->mute ? "ON" : "OFF"); break;
        case DECK_VOLUME: snprintf(value,32,"%d%%",v->volume); break;
        case DECK_SILENT: strcpy(value,v->mute ? "ON" : "OFF"); break;
        case DECK_SEND: snprintf(value,32,"%d%%",v->send); break;
        case DECK_LATENCY: snprintf(value,32,"%d MS",u->prefs.latency); break;
        case DECK_CYCLE: case DECK_STOP: mapping_name(value,u->prefs.mapping[i-DECK_CYCLE]); break;
        }
        if ((i>=DECK_LAYER && i<=DECK_UNDO && !v->layers) || (i==DECK_REDO && v->layers==v->total)) strcpy(value,"-");
        bool sel=d->row==i;
        int y=51*z+(i-top)*step;
        rect(r,x,y,width,step-4,sel ? MINT : PANEL);
        text(r,x+5*z,y+5*z,z+1,sel ? BG : TEXT,"%s",labels[i]);
        text(r,w-x-6*z-(int)strlen(value)*6*z,y+6*z,z,sel ? BG : GOLD,"%s",value);
    }
    if (u->sampler.work.thread) text(r,x,bottom-13*z,z,GOLD,"SAVING WAV");
    else text(r,x,bottom-13*z,z,MUTED,"%d/%d   %s",d->row+1,DECK_ROWS,top ? "BOUNCE TO KEEP AUDIO BEFORE EXIT" : "UP FOR BOUNCE, MIDI AND MIX");
    if (u->lead || u->held[MENU] || d->prompt) return;
    hint_line(r,small,0,"X","REC / PLAY / DUB","B","BACK","Y","HELP",NULL);
    hint_line(r,small,1,"PAD","EDIT","A","RUN","START","SONG","MENU","BACK",NULL);
}
