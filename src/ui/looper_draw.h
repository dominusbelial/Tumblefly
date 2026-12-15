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
    if (d->prompt) {
        bool tempo=d->prompt==ASK_TEMPO;
        const char *titles[]={"","CLEAR LOOP?","DELETE LAYER?","QUIT?","CHANGE SONG?","SET SONG TEMPO?",
            "CLEAR MARKOV MEMORY?", "CLEAR MOVES?", "REPLACE MOVES?", "UPDATE SCENE?", "REPLACE RINGS?", "SAVE SEED ROW?"};
        text(r,x,18*z,z+2,GOLD,"%s",titles[d->prompt]);
        if (tempo) {
            Tempo t=u->bank->tempo[d->slot];
            int bpm=tempo_choice(t,d->octave);
            int bars=loop_bars(&u->song,u->bank->slot+d->slot,u->bank->slot[d->slot].frames,bpm);
            text(r,x,51*z,z,TEXT,"%s  /  %s",u->sampler.entry[d->slot].name,t.weak ? "LOW CONFIDENCE" : "DETECTED");
            for (int i=-1; i<=1; i++) {
                int a=x+(i+1)*(w-2*x)/3, b=tempo_choice(t,i);
                bool sel=d->octave==i;
                rect(r,a,74*z,(w-2*x)/3-5,38*z,sel ? MINT : PANEL);
                text(r,a+6*z,80*z,z,sel ? BG : MUTED,"%s",i<0 ? "/2" : i ? "X2" : "ORIGINAL");
                text(r,a+6*z,97*z,z,sel ? BG : b<40 || b>300 ? DIM : TEXT,"%d BPM",b);
            }
            text(r,x,132*z,z,MINT,"%d BPM  >  %d BPM    /    %d BAR%s",u->song.bpm,bpm,bars,bars==1 ? "" : "S");
            text(r,x,153*z,z,MUTED,"ONLY TEMPO CHANGES. RANGE 40-300 BPM.");
            hint_line(r,small,1,"LEFT/RIGHT","HALF / ORIGINAL / DOUBLE",NULL);
        } else if (d->prompt>=ASK_FORGET) {
            text(r,x,65*z,z,TEXT,"THIS REPLACES THE CURRENT SETTINGS.");
        } else if (d->prompt==ASK_QUIT && !deck_exists(u)) {
            text(r,x,65*z,z,TEXT,"EXIT TUMBLEFLY?");
        } else {
            text(r,x,65*z,z,TEXT,"%s",d->prompt==ASK_DELETE ? "REMOVE THE SELECTED LAYER?" : "LIVE LAYERS WILL BE LOST.");
            text(r,x,90*z,z,MUTED,"BOUNCED WAV FILES STAY IN THE LIBRARY.");
            if (d->prompt!=ASK_DELETE) text(r,x,120*z,z,GOLD,"CANCEL TO BOUNCE THE LOOP FIRST.");
        }
        hint_line(r,small,0,"A",d->prompt==ASK_QUIT ? "YES" : "CONFIRM","B",d->prompt==ASK_QUIT ? "NO" : "CANCEL",NULL);
        return;
    }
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
        text(r,x,10*z,z+1,MINT,"LIVE LOOPER");
        for (unsigned i=0; i<SDL_arraysize(lines); i++) text(r,x,(32+17*i)*z,z,TEXT,"%s",lines[i]);
        hint_line(r,small,0,"Y / B","BACK",NULL);
        return;
    }
    if (d->mapping) {
        text(r,x,10*z,z+1,MINT,"MIDI / %s",d->row==DECK_CYCLE ? "CYCLE" : "STOP AND CLEAR");
        int first=d->pick<4 ? 0 : d->pick>252 ? 248 : d->pick-4;
        for (int i=first; i<first+9; i++) {
            int y=(32+(i-first)*18)*z;
            bool sel=d->pick==i;
            char name[32];
            mapping_name(name,i);
            rect(r,x,y,w-2*x,16*z,sel ? MINT : PANEL);
            text(r,x+5*z,y+4*z,z,sel ? BG : TEXT,"%s",name);
            if (i==193) text(r,w/2,y+4*z,z,sel ? BG : GOLD,"SUSTAIN PEDAL");
        }
        hint_line(r,small,0,"UP/DOWN","PICK","LEFT/RIGHT","JUMP 16","X","OFF",NULL);
        hint_line(r,small,1,"A","CHOOSE","B","CANCEL",NULL);
        return;
    }
    int bar=v->frames ? 1+(int64_t)v->pos*v->bars/v->frames : 0;
    int slots=v->frames ? LIVE_POOL/v->frames : LIVE_LAYERS;
    if (slots>LIVE_LAYERS) slots=LIVE_LAYERS;
    int ink=v->state==LP_REC || v->state==LP_DUB ? 0xff6372 : MINT;
    text(r,x,8*z,z+1,TEXT,"LOOPER");
    text(r,80*z,8*z,z+1,ink,"%s",loop_state[v->state]);
    text(r,w-145*z,10*z,z,TEXT,"%d/%d LAYERS   BAR %d/%d",v->layers,slots,bar,v->bars);
    int width=w-2*x;
    rect(r,x,26*z,width,5*z,LINE);
    if (v->frames) {
        rect(r,x,26*z,(int64_t)width*v->pos/v->frames,5*z,ink);
        for (int i=1; i<v->bars; i++) rect(r,x+width*i/v->bars,26*z,2,5*z,BG);
    }
    double left=v->layers ? (slots-v->layers)*v->frames/(double)RATE :
        ((v->frames ? v->frames : LIVE_MAX)-v->pos)/(double)RATE;
    text(r,x,37*z,z,MUTED,"%.21s",u->sampler.resample ? "SELECT MIC OR USB" : u->sampler.device ? u->sampler.name : "NO INPUT");
    text(r,w-164*z,37*z,z,GOLD,"%d BPM   %.1F S LEFT",u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm,left);
    static const char *const labels[]={"LENGTH","STOP / CLEAR","LAYER","LAYER LEVEL","LAYER MUTE","DELETE LAYER","UNDO LAST LAYER","REDO LAYER",
        "LOOP LEVEL","LOOP MUTE","ECHO + ROOM SEND","INPUT OFFSET","MIDI CYCLE","MIDI STOP / CLEAR","BOUNCE LOOP TO SAMPLE"};
    int top=d->row<4 ? 0 : d->row>DECK_ROWS-4 ? DECK_ROWS-7 : d->row-3;
    int step=small ? 40 : 67;
    for (int i=top; i<top+7; i++) {
        char value[32]="A";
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
    if (u->sampler.work.thread || !SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until))
        text(r,x,bottom-13*z,z,GOLD,"%.49s",u->sampler.work.thread ? "SAVING WAV" : u->message);
    else text(r,x,bottom-13*z,z,MUTED,"%d/%d   %s",d->row+1,DECK_ROWS,top ? "BOUNCE TO KEEP AUDIO BEFORE EXIT" : "UP FOR BOUNCE, MIDI AND MIX");
    hint_line(r,small,0,"X","REC / PLAY / DUB","B","BACK","Y","HELP",NULL);
    hint_line(r,small,1,"PAD","EDIT","A","RUN","START","SONG","MENU","BACK",NULL);
}
