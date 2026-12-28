// SPDX-License-Identifier: GPL-3.0-or-later
// 640x480 drawing routines, included by draw.c to share its primitives,
// instrument illustrations and value formatters. Body starts at y=62 (44 on pickers) and ends at 418.
static void centre(SDL_Renderer *r, int x, int y, int scale, int ink, const char *label) {
    text(r,x-3*scale*(int)strlen(label),y,scale,ink,"%s",label);
}

static void small_header(SDL_Renderer *r, const char *title) {
    text(r,14,27,2,MINT,"%s",title);
}

static void small_play(const UI *u, SDL_Renderer *r) {
    int tiles[TRACKS], n=simple_tiles(&u->song,tiles);
    int first=tile_position(u,tiles,n)/4*4;
    Performance fx=u->playing ? u->live.fx : (Performance){.mute=u->mute,.solo=u->solo};
    bool draw[4]={0};
    for (int i=0; i<4 && first+i<n; i++) {
        int t=tiles[first+i], x=12+312*(i%2), y=65+163*(i/2);
        bool sel=t==(u->add_tile ? EMPTY : u->track);
        int tint=t==EMPTY ? MINT : accents[t];
        rect(r,x,y,304,155,sel ? MINT : LINE);
        rect(r,x+3,y+3,298,149,sel ? 0x203149 : PANEL);
        if (t==EMPTY) {
            centre(r,x+152,y+69,3,sel ? MINT : MUTED,"+ ADD TRACK");
            continue;
        }
        int type=u->song.source[t].param[SOURCE_TYPE], bit=1<<t;
        stick_badge(u,r,t,x+226,y+10);
        int role=type==LOOP ? ROLE_OFF : u->song.harmony[t].role;
        bool muted=(fx.mute&bit) || (fx.solo && !(fx.solo&bit));
        bool idle=!u->keys && !type && !role && !arpeg_enabled(&u->song,t) && !track_has_notes(&u->song,t);
        const Instrument *a=&u->song.instrument[simple_patch(&u->song,t)];
        bool pack=a->param[SLOT]>=SAMPLES && !u->bank->pack;
        bool missing=pack || (uses_sample(a->param[TYPE]) && (*a->folder ? map_find(u->bank,a->folder)==EMPTY : !u->bank->slot[a->param[SLOT]].pcm));
        if (muted) tint=MUTED;
        rect(r,x+11,y+10,45,31,tint);
        text(r,x+17,y+15,3,BG,"T%d",t+1);
        text_fit(r,x+61,y+15,161,3,tint,ALIGN_LEFT,idle ? "EMPTY" : tool_info[type].name);
        const char *label=idle ? "X TOOL" : sound_label(u,a);
        int size=strlen(label)>8 ? 2 : 3;
        text(r,x+13,y+59,size,muted ? MUTED : TEXT,"%.*s",size==2 ? 12 : 8,label);
        if (strlen(label)>12) text(r,x+13,y+78,2,TEXT,"%s",label+12);
        const char *status=muted ? "MUTED" : idle ? "IDLE" : missing ? pack ? "NO PACK" : *a->folder ? "NO INSTR" : "NO SAMPLE" :
            fx.solo&bit ? "SOLO" : arpeg_enabled(&u->song,t) ? "ARPEG" : role ? role_name[role] :
            type==MARKOV ? markov_status(u->song.source[t].param) :
            type==BATTLE && !u->song.battle.count ? "SILENT" : "ON";
        text(r,x+13,y+102,strlen(status)>8 ? 2 : 3,missing ? GOLD : tint,"%s",status);
        draw[i]=!muted && !idle && !missing;
        if (draw[i]) {
            int level=(int)(sqrtf(u->meter[t])*28);
            SDL_Rect bars[16];
            for (int k=0; k<16; k++) bars[k]=(SDL_Rect){x+13+k*9,y+130,7,13};
            color(r,0x364963);
            SDL_RenderFillRects(r,bars,16);
            color(r,tint);
            if (level>0) SDL_RenderFillRects(r,bars,level>16 ? 16 : level);
        }
    }
    // Reuse the same animation geometry at 5/8 scale, separate from text.
    ui_canvas(r,false);
    for (int i=0; i<4; i++) if (draw[i])
        tile_scene(u,r,tiles[first+i],(240+312*(i%2))*8/5,(156+163*(i/2))*8/5);
    ui_canvas(r,true);
    for (int i=0; i<4 && first+i<n; i++)
        tile_pads(u,r,tiles[first+i],174+312*(i%2),111+163*(i/2),42);
    if (u->effect[0]) fx.repeat=u->division;
    if (u->effect[1]) fx.sweep=u->filter ? u->filter : u->sweep;
    char readout[32];
    stick_readout(u,readout);
    if (!u->keys && !u->add_tile && *readout) {
        text_fit(r,14,394,300,2,GOLD,ALIGN_LEFT,readout);
    } else if (u->keys) {
        const Instrument *a=&u->song.instrument[simple_patch(&u->song,u->track)];
        if (a->slices.count>1) text(r,14,394,2,GOLD,"T%d  %d SLICES   BANK %d",u->track+1,a->slices.count,1+(u->octave>0));
        else text(r,14,394,2,GOLD,"T%d  OCT %+d  GRID %s",u->track+1,u->octave,grids[u->prefs.grid]);
    } else if (fx.repeat || fx.sweep || fx.flags || u->effect[1]) {
        const char *div[]={"-","1/4","1/8","1/16","1/32"};
        text(r,14,394,2,GOLD,"REPEAT %s  FILTER %+d  %s %s",div[fx.repeat],fx.sweep,
             fx.flags&TAPE_STOP ? "TAPE STOP" : "",fx.flags&THROW ? "THROW" : "");
        return;
    } else text(r,14,394,2,MUTED,"MENU + START  REC WAV");
    char note[12];
    pitch_name(note,sizeof note,&u->song,atomic_load(&u->queue->last_note)-1);
    int ink=u->midi_name[0] ? MINT : MUTED;
    const char *device=u->midi_name[0] ? u->midi_name : "OFF";
    int chars=strlen(device);
    text(r,322,394,2,ink,"MIDI");
    text_fit(r,382,394,156,2,ink,ALIGN_LEFT,device);
    text_fit(r,394+12*(chars>13 ? 13 : chars),394,82,2,ink,ALIGN_LEFT,note);
}

static void small_record(const UI *u, SDL_Renderer *r, bool armed, int mode) {
    const Sampler *a=&u->sampler;
    const Capture *c=&u->queue->input;
    int red=0xff6372;
    bool focus=a->row==RECORD_KEY, mono=mode!=INPUT_STEREO;
    rect(r,12,81,157,60,focus ? MINT : armed ? red : PANEL);
    centre(r,91,100,3,armed || focus ? BG : TEXT,armed ? "STOP" : "RECORD");
    if (!a->device && !a->resample) {
        text(r,188,85,3,GOLD,"NO INPUT");
        text(r,188,120,2,MUTED,"A TO SCAN OR SELECT RESAMPLE");
        return;
    }
    for (int k=0; k<2; k++) {
        if (mono && mode!=INPUT_LEFT+k) continue;
        int y=mono ? 91 : 81+k*19;
        text(r,180,y,2,TEXT,"%s%c",mono ? "M " : "  ",k ? 'R' : 'L');
        rect(r,223,y,320,13,LINE);
        rect(r,223,y,(int)(320*fminf(1,a->meter[k])),13,a->meter[k]>.94f ? red : MINT);
    }
    if (!a->resample && u->prefs.threshold) rect(r,223+u->prefs.threshold*320/100,81,3,32,GOLD);
    if (!SDL_TICKS_PASSED(SDL_GetTicks(),a->clip_until)) text(r,560,90,2,red,"CLIP");
    unsigned wait=atomic_load(&c->remaining), progress=atomic_load(&c->progress);
    if (a->resample) text(r,183,122,2,TEXT,"MASTER  %.2F S / %d BARS",u->live.captured/(double)RATE,u->bars);
    else if (a->leveling) text(r,183,122,2,GOLD,"LISTENING  %.1F S",(LEVEL_SECONDS*RATE-progress)/(double)RATE);
    else if (armed && wait) text(r,183,122,2,GOLD,"COUNT IN  %.1F S",wait/(double)RATE);
    else if (armed && !progress) text(r,183,122,2,GOLD,"WAITING FOR SOUND");
    else if (armed) text(r,183,122,2,GOLD,"%.2F / %d S%s",progress/(double)RATE,u->prefs.seconds,
                         a->builtin && u->prefs.duck ? "   SONG -12 DB" : "");
    else text(r,183,122,2,MUTED,"MONITOR %s  /  MAX %d S",a->monitor ? "ON" : "OFF",u->prefs.seconds);
}

static void small_tabs(SDL_Renderer *r, const char *const *names, int n, int row, int y) {
    int w=624/n;
    for (int i=0; i<n; i++) {
        int x=12+w*i, size=(int)strlen(names[i])*18<=w-10 ? 3 : 2;
        rect(r,x,y,w-7,30,i==row ? MINT : LINE);
        centre(r,x+(w-7)/2,y+(30-7*size)/2,size,i==row ? BG : TEXT,names[i]);
    }
}

static void small_library(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    int pos=0;
    while (pos<a->total && a->order[pos]!=a->slot) pos++;
    int first=pos>4 ? pos-4 : 0;
    char label[64];
    tempo_label(u,a->slot,label);
    text_fit(r,14,84,482,2,BLUE,ALIGN_LEFT,label);
    if (atomic_load(&u->queue->listening)) text(r,510,84,2,GOLD,"PLAYING");
    scrollbar(r,632,106,266,first,5,a->total);
    for (int k=first; k<a->total && k<first+5; k++) {
        int id=a->order[k], y=106+(k-first)*54;
        const Entry *e=a->entry+id;
        const Sample *s=u->bank->slot+id;
        bool sel=id==a->slot;
        rect(r,12,y,616,50,sel ? MINT : PANEL);
        text(r,21,y+5,3,sel ? BG : TEXT,"%s%s",id>=SAMPLES ? "CC0 " : id<2 ? "" : "REC ",e->name);
        text(r,21,y+30,2,sel ? BG : MUTED,"%02X %s %.2FS %s",id,id>=SAMPLES ? "PACK" : id<2 ? "FACTORY" : "USER",
             s->frames/(double)s->rate,s->channels==1 ? "MONO" : "STEREO");
        SDL_Rect bars[THUMB];
        for (int i=0; i<THUMB; i++) {
            int h=e->thumb[i]*21/255;
            bars[i]=(SDL_Rect){318+i*2,y+25-h,2,2*h+1};
        }
        color(r,sel ? BG : MINT);
        SDL_RenderFillRects(r,bars,THUMB);
        char tracks[TRACKS+1]={0};
        int n=0;
        for (int t=0; t<TRACKS; t++) if (e->tracks&(1<<t)) tracks[n++]='1'+t;
        text(r,510,y+7,2,sel ? BG : MUTED,"TRACKS");
        text(r,510,y+29,2,sel ? BG : TEXT,"%s",n ? tracks : "-");
    }
    if (u->picker) text(r,15,388,2,BLUE,"%s",a->total ? "A  USE ON THIS TRACK" : "RECORD A SAMPLE FIRST");
    else {
        const char *actions[]={"PLAY","RENAME","DUPLICATE","DELETE"};
        small_tabs(r,actions,LIB_ACTIONS,a->action,381);
    }
}

static void small_name(SDL_Renderer *r, const char *title, const char *draft, int key, int limit) {
    text(r,18,99,3,TEXT,"%s",title);
    int z=limit>NAME_LEN ? 2 : 4;
    text(r,18,144,z,MINT,"%s",draft);
    rect(r,18+6*z*strlen(draft),178,21,3,MINT);
    for (int i=0; i<40; i++) {
        int x=12+i%10*62, y=200+i/10*54, ink=i==key ? BG : i>=36 ? BLUE : TEXT;
        rect(r,x,y,59,49,i==key ? MINT : LINE);
        if (i==36 || i>=38) centre(r,x+30,y+18,2,ink,i==36 ? "SPC" : i==38 ? "DEL" : "OK");
        else text(r,x+20,y+11,4,ink,"%c",keyboard[i]);
    }
}

static void small_sample(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const char *panels[]={"RECORD","LIBRARY","EDIT","USE"};
    for (int i=0; i<PANELS; i++) {
        rect(r,12+156*i,62,151,18,i==a->panel ? MINT : LINE);
        centre(r,87+156*i,64,2,i==a->panel ? BG : MUTED,panels[i]);
    }
    if (a->dialog==AUTO_NAME) small_name(r,"INSTRUMENT NAME",a->draft,a->key,NAME_LEN);
    else if (a->dialog>=AUTO_SETUP) auto_panel(u,r);
    else if (a->dialog==RENAME) {
        small_name(r,"RENAME",a->draft,a->key,NAME_LEN);
    } else if (a->panel==REC_PANEL) record_panel(u,r);
    else if (a->slot==EMPTY) centre(r,320,220,3,MUTED,"EMPTY BANK / RECORD A TAKE");
    else if (a->panel==LIB_PANEL) small_library(u,r);
    else {
        // The waveform has one fixed 480-bin analysis. Reuse its full span.
        const Sample *s=&u->bank->slot[a->slot];
        const SampleView *v=&a->view;
        text(r,17,85,2,TEXT,"%s  %.3F S  /  %d SLICES",a->entry[a->slot].name,s->frames/(double)s->rate,v->count);
        int span=v->last-v->first;
        rect(r,12,105,616,78,PANEL);
        if (span>0) {
            SDL_Rect bars[2][WAVE];
            int n[2]={0};
            for (int j=0; j<WAVE; j++) {
                int at=v->first+(int64_t)span*j/WAVE, h=v->wave[j]*34/255;
                int active=at>=a->start && at<a->end;
                bars[active][n[active]++]=(SDL_Rect){80+j,144-h,1,h*2+1};
            }
            for (int i=0; i<2; i++) {
                color(r,i ? MINT : DIM);
                if (n[i]) SDL_RenderFillRects(r,bars[i],n[i]);
            }
            for (int i=0; i<=v->count; i++) {
                int at=!i ? a->start : i==v->count ? a->end : v->cuts[i];
                if (at>=v->first && at<=v->last)
                    rect(r,80+(int64_t)(at-v->first)*479/span,105,2,78,!i || i==v->count ? TEXT : BLUE);
            }
        }
        if (a->panel==EDIT_PANEL) edit_panel(u,r);
        else {
            const char *modes[]={"ONE-SHOT","PITCHED","LOOPED","GRANULAR","SLICES"};
            const char *tip[]={"FIXED PITCH / PLAYS TO END","C4 ROOT / 100% KEY TRACKING","EDIT MARKERS / CROSSFADE",
                               "GRAINS / C4 ROOT","C3 AND UP / L AND R IN KEYS"};
            small_tabs(r,modes,USE_MODES,a->mode,193);
            text(r,16,233,2,MUTED,"%s",tip[a->mode]);
            char value[32];
            snprintf(value,sizeof value,"T%d %s",u->track+1,tool_info[u->song.source[u->track].param[SOURCE_TYPE]].name);
            compact_row(r,259,42,3,a->use_row==USE_TRACK,"USE ON",value);
            if (a->mode==GRAINS_MODE) {
                const char *names[]={"POSITION","SIZE MS","DENSITY"};
                int values[]={a->position,a->size,a->density};
                for (int i=0; i<3; i++) {
                    snprintf(value,sizeof value,"%d",values[i]);
                    compact_row(r,307+i*35,32,3,a->use_row==USE_POS+i,names[i],value);
                }
            }
        }
    }
}

static void small_sources(const UI *u, SDL_Renderer *r) {
    int current=u->song.source[u->track].param[SOURCE_TYPE];
    int page=u->pick/PICK_PAGE, first=page*PICK_PAGE;
    char groups[64];
    page_groups(first,groups);
    scrollbar(r,632,79,298,page,1,PICK_PAGES);
    SDL_Texture *grid=picker_owner==r ? picker_grid[page] : NULL;
    char head[128];
    bool on=track_enabled(&u->song,u->track);
    snprintf(head,sizeof head,"T%d  %s   %d/%d   %s",u->track+1,on ? "TOOL" : "TRACK OFF",page+1,PICK_PAGES,groups);
    // Four groups on one page need the room of the gaps.
    if (strlen(head)>51) snprintf(head,sizeof head,"T%d %s %d/%d %s",u->track+1,on ? "TOOL" : "OFF",page+1,PICK_PAGES,groups);
    text(r,16,52,2,MINT,"%s",head);
    for (int j=0; j<PICK_PAGE && first+j<SOURCES; j++) {
        int x=12+j%4*156, y=79+j/4*153, type=pick_order[first+j];
        bool sel=first+j==u->pick;
        int g=tool_info[type].group;
        rect(r,x,y,149,145,sel ? MINT : LINE);
        rect(r,x+2,y+2,145,108,PANEL);
        if (!sel && grid) {
            SDL_Rect from={30+j%4*248,153+j/4*250,220,114};
            SDL_RenderCopy(r,grid,&from,&(SDL_Rect){x+6,y+25,137,71});
        } else {
            ui_canvas(r,false);
            miniature(u,r,type,(x+75)*8/5,(y+60)*8/5,sel ? SDL_GetTicks()*.001 : 0,sel);
            ui_canvas(r,true);
        }
        text(r,x+6,y+6,2,group_ink[g],"%s",group_name[g]);
        const char *name=tool_name(type);
        const char *split=strpbrk(name," -");
        if (strlen(name)>12 && split) {
            char word[16];
            snprintf(word,sizeof word,"%.*s",(int)(split-name),name);
            centre(r,x+75,y+112,2,sel ? BG : TEXT,word);
            centre(r,x+75,y+129,2,sel ? BG : TEXT,split+1);
        } else text_fit(r,x+3,y+120,143,2,sel ? BG : TEXT,ALIGN_CENTRE,name);
        if (type==current) {
            rect(r,x+103,y+3,43,20,BLUE);
            text(r,x+107,y+6,2,BG,"NOW");
        }
    }
    centre(r,320,392,2,TEXT,tool_info[pick_order[u->pick]].about);
}

static void small_scales(const UI *u, SDL_Renderer *r) {
    const SceneState *scene=scale_scene(u);
    const Tuning *t=scene ? &scene->tuning : &u->song.tuning;
    text(r,16,54,2,BLUE,"%s  /  %s  %d HZ",scene ? "SCENE" : "SONG",tuning_name[t->id],t->hz);
    for (int i=0; i<SCALE_GROUPS; i++) {
        const ScaleGroup *g=scale_groups+i;
        for (int j=0; j<g->count; j++) {
            int id=g->id[j], w=624/g->count, x=12+j*w, y=79+i*42;
            const char *name=scale_info[id].name;
            int size=(int)strlen(name)*18>w-12 ? 2 : 3;
            rect(r,x,y,w-5,37,id==u->pick ? MINT : PANEL);
            if (id==(scene ? scene->scale : u->song.scale)) rect(r,x,y+34,w-5,3,BLUE);
            text_fit(r,x+5,y+(37-size*7)/2,w-15,size,id==u->pick ? BG : TEXT,ALIGN_CENTRE,name);
        }
    }
    if (degree_mode(t)) {
        text(r,20,344,3,BLUE,"%d DEGREES / %.1F CENTS",t->n,t->cents[t->n]);
        centre(r,320,388,2,TEXT,"TUNING OVERRIDES SCALE / X TO CHANGE");
    } else {
        char notes[36];
        scale_notes(notes,scene ? scene->root : u->song.root,u->pick);
        for (char *p=notes; *p; p++) if (*p=='b') *p='~';
        centre(r,320,343,strlen(notes)>25 ? 3 : 4,TEXT,notes);
        centre(r,320,388,2,MUTED,scale_info[u->pick].mood);
    }
}

static void small_chords(const UI *u, SDL_Renderer *r) {
    const Progression *p=&u->song.progression;
    int root=u->song.root;
    if (u->picker==CHORD_EDITOR) {
        int bars=0;
        for (int i=0; i<p->count; i++) bars+=p->chord[i].bars;
        rect(r,12,46,156,29,u->chord<0 ? MINT : LINE);
        text(r,23,54,2,u->chord<0 ? BG : TEXT,"X  PRESETS");
        text(r,195,54,2,BLUE,"%d/16   %d BARS   KEY %s",p->count,bars,chord_pitch[root%12]);
        for (int i=0; i<CHORDS; i++) {
            int x=12+156*(i%4), y=82+76*(i/4);
            bool sel=u->chord==i;
            rect(r,x,y,150,70,sel ? MINT : PANEL);
            text(r,x+7,y+6,2,sel ? BG : MUTED,"%02d",i+1);
            if (i<p->count) {
                if (u->playing && i==u->live.chord) text(r,x+42,y+6,2,sel ? BG : GOLD,"NOW");
                text(r,x+94,y+6,2,sel ? BG : MUTED,"%2d B",p->chord[i].bars);
                char name[32];
                chord_label(name,root,p->chord[i],false);
                centre(r,x+75,y+26,3,sel ? BG : TEXT,name);
                chord_label(name,root,p->chord[i],true);
                centre(r,x+75,y+52,2,sel ? BG : MINT,name);
            } else if (!i) centre(r,x+75,y+31,3,sel ? BG : TEXT,"+ ADD");
        }
        centre(r,320,392,2,MUTED,"SET FOLLOW TO CHORD TO HEAR THE CHANGES");
    } else if (u->picker==CHORD_PICKER) {
        int degree=u->pick%12, q=u->pick/12;
        text(r,15,52,2,MUTED,"CHORD %02d  /  LEFT AND RIGHT FOR DEGREE",u->chord+1);
        for (int i=0; i<12; i++) {
            int x=9+i*52;
            rect(r,x,79,50,59,i==degree ? MINT : PANEL);
            centre(r,x+25,85,2,i==degree ? BG : MUTED,degree_name[i]);
            centre(r,x+25,109,3,i==degree ? BG : TEXT,chord_pitch[(root+i)%12]);
        }
        for (int i=0; i<QUALITIES; i++) {
            int x=12+i/4*312, y=152+i%4*51;
            char name[32];
            chord_label(name,root,(Chord){degree,i,1},false);
            rect(r,x,y,304,46,i==q ? MINT : PANEL);
            text(r,x+10,y+12,3,i==q ? BG : TEXT,"%s",quality_name[i]);
            text(r,x+293-12*strlen(name),y+16,2,i==q ? BG : MINT,"%s",name);
            if (p->count && p->chord[u->chord].degree==degree && p->chord[u->chord].quality==i)
                rect(r,x,y+42,304,4,BLUE);
        }
        const Scale *s=chord_tones+q;
        for (int i=0; i<s->n; i++) centre(r,320+(2*i+1-s->n)*57,369,4,BLUE,chord_pitch[(root+degree+s->semitone[i])%12]);
    } else for (int i=0; i<PROGRESSIONS; i++) {
        int x=12+i%2*312,y=49+i/2*91;
        bool sel=u->pick==i;
        rect(r,x,y,304,85,sel ? MINT : PANEL);
        text(r,x+8,y+9,3,sel ? BG : BLUE,"%s",progression_name[i]);
        const Progression *preset=progressions+i;
        if (!memcmp(preset,p,sizeof *p)) text(r,x+256,y+12,2,sel ? BG : BLUE,"NOW");
        for (int j=0; j<preset->count; j++) {
            char name[32];
            chord_label(name,root,preset->chord[j],false);
            text(r,x+9+(j%4)*73,y+39+j/4*21,2,sel ? BG : TEXT,"%s",name);
        }
    }
}

static void small_list(const UI *u, SDL_Renderer *r) {
    const MidiRoute *route=u->song.midi+u->track;
    const TuningList *list=&u->tunings;
    const int *p=u->song.source[u->track].param;
    const Instrument *a=&u->song.instrument[p[PATCH_ID]];
    int kind=u->picker, row=fx_picker_row(u), n=0, current=EMPTY;
    bool amp=row==AMP_ROW, comp=row==FX_BASE+COMP_ON, pump=row==FX_BASE+PUMP_KEY;
    bool time=row==DELAY_TIME, verb=row==FX_BASE+REVERB;
    int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm;
    switch (kind) {
    case TUNING_PICKER:
        n=first_file(list)+list->files;
        current=tuning_row(list->current.id);
        text(r,15,51,3,BLUE,"A4  %d HZ",list->hz);
        if (well_row(u->pick)) text(r,252,54,2,MUTED,"X REF %s  L/R HZ",reference_name[list->reference]);
        else text(r,252,54,2,MUTED,"L/R 415  432  440  442");
        break;
    case PORT_PICKER:
        n=u->ports.count+1;
        text(r,16,53,2,GOLD,"%s",n>1 ? "ALSA CARD.PORT  /  RAW MIDI NODE" : "NO PORT FOUND / SCANNING");
        break;
    case CHANNEL_PICKER: n=16; current=route->channel-1; break;
    case PROGRAM_PICKER: n=129; current=route->program; break;
    case LENGTH_PICKER: n=8; current=(p[L_LENGTH]+1)%8; break;
    case SLICE_PICKER: n=1+a->slices.count; current=-p[L_START]; break;
    case FX_PICKER:
        n=amp ? AMP_PRESETS+1 : time ? SDL_arraysize(division_name) : verb ? 2 : comp ? COMP_PRESETS : pump ? TRACKS+1 : PULSE_KEY+1;
        current=amp ? amp_choice(u->song.amp+u->track) : comp ? compressor_preset(&u->song) : fx_choice(&u->song,row);
        text(r,15,52,3,BLUE,"%s",amp ? "AMP PRESETS" : time ? "DELAY TIME" : verb ? "REVERB" : comp ? "COMPRESSOR" : pump ? "PUMP TRIGGER" : "DUCK TRIGGER");
        break;
    }
    int first=u->pick>4 ? u->pick-4 : 0;
    if (first+9>n) first=n>9 ? n-9 : 0;
    text(r,548,54,2,MUTED,"%d/%d",u->pick+1,n);
    scrollbar(r,632,80,330,first,9,n);
    for (int i=first; i<n && i<first+9; i++) {
        char label[64]="", value[264]="";
        bool now=i==current;
        if (kind==PORT_PICKER) {
            const MidiPort *port=i ? u->ports.port+i-1 : NULL;
            snprintf(label,sizeof label,"%s",port ? port->id : "NONE");
            if (port) snprintf(value,sizeof value,"%s",port->node);
            now=port ? !strcmp(route->device,port->id) : !route->device[0];
        } else if (kind==CHANNEL_PICKER) snprintf(label,sizeof label,"CHANNEL %02d",i+1);
        else if (kind==PROGRAM_PICKER) gm_program(label,sizeof label,i);
        else if (kind==LENGTH_PICKER) loop_value(u,L_LENGTH,(i+7)%8,label);
        else if (kind==SLICE_PICKER) {
            if (i) snprintf(label,sizeof label,"SLICE %d / FRAME %d",i,a->slices.frame[i-1]);
            else strcpy(label,"FROM START");
        } else if (kind==TUNING_PICKER) {
            int f=first_file(list);
            strcpy(label,i<f ? tuning_name[tuning_id(i)] : "SCALA");
            snprintf(value,sizeof value,"%s",i<f ? tuning_info[tuning_id(i)] : list->file[i-f]);
        } else if (kind==FX_PICKER) {
            strcpy(label,amp ? amp_name(i) : time ? division_name[i] : verb ? verb_name[i] : comp ? comp_name[i] : key_name[i]);
            if (amp) amp_info(value,sizeof value,i);
            else if (time) {
                static const int units[]={6,9,12,3,2,4,8,0};
                double ms=units[i] ? 5000.*units[i]/bpm : u->song.fx[FREE_MS];
                snprintf(value,sizeof value,"%.1F MS %s",ms,i==7 ? "FIXED" : "SYNC");
            } else if (comp) strcpy(value,comp_info[i]);
            else if (verb) strcpy(value,i ? "WIDE TAIL" : "COMPACT");
            else strcpy(value,!i ? "NO DUCKING" : i==PULSE_KEY ? "QUARTER NOTES" :
                        !track_enabled(&u->song,i-1) ? "TRACK OFF" :
                        pump && !u->song.fx[PUMP_MODE] ? "NOTE ON" : "TRACK LEVEL");
        }
        if (now) strcat(value," NOW");
        compact_row(r,80+37*(i-first),34,3,i==u->pick,label,value);
    }
}

static void small_picker(const UI *u, SDL_Renderer *r) {
    const Arrangement *a=&u->song.arrangement;
    switch (u->picker) {
    case SOURCE_PICKER: small_sources(u,r); break;
    case SCALE_PICKER: case KEY_SCALE_PICKER: small_scales(u,r); break;
    case MIDI_EDITOR: case MIDI_HELP: midi_page(u,r); break;
    case CHORD_EDITOR: case CHORD_PICKER: case PROGRESSION_PICKER: small_chords(u,r); break;
    case SAMPLE_PICKER: small_library(u,r); break;
    case CLICK_EDITOR: case RHYTHM_EDITOR: rhythm_page(u,r); break;
    case METER_PICKER:
        for (int i=0; i<METERS; i++) {
            const Meter *m=meters+i;
            bool sel=i==u->pick, now=i==u->song.rhythm.meter;
            int y=51+i*60, group=now ? u->song.rhythm.group : 0;
            rect(r,12,y,616,54,sel ? MINT : PANEL);
            text(r,26,y+13,4,sel ? BG : TEXT,"%s",m->name);
            text(r,143,y+17,3,sel ? BG : BLUE,"%s",m->group[group]);
            for (int j=0; j<m->beats; j++) {
                int h=m->starts[group]&(1u<<j) ? 31 : 17;
                rect(r,291+21*j,y+42-h,15,h,sel ? BG : MINT);
            }
            if (now) text(r,559,y+17,3,sel ? BG : BLUE,"NOW");
        }
        break;
    case TRANSITION_PICKER: {
        const char *hint[]={"CHANGE AT THE BAR LINE","CROSSFADE INTO THE NEXT SCENE","TAPE STOP ON THE LAST QUARTER NOTE"};
        for (int i=0; i<TRANSITIONS; i++) {
            int y=59+115*i;
            rect(r,12,y,616,105,i==u->pick ? MINT : PANEL);
            text(r,30,y+15,4,i==u->pick ? BG : BLUE,"%s",transition_name[i]);
            text(r,30,y+67,2,i==u->pick ? BG : TEXT,"%s",hint[i]);
        }
        break;
    }
    case SCENE_PICKER:
        for (int i=0; i<SCENES; i++) {
            int x=12+i%4*156,y=48+i/4*92;
            bool sel=u->pick==i;
            rect(r,x,y,149,85,sel ? MINT : PANEL);
            text(r,x+10,y+9,4,sel ? BG : i<a->count ? TEXT : DIM,"%c",'A'+i);
            if (i>=a->count) continue;
            const SongScene *c=&a->scene[i];
            text(r,x+48,y+16,2,sel ? BG : TEXT,"%d BPM",c->state.bpm);
            text(r,x+9,y+44,2,sel ? BG : BLUE,"%s",meters[c->state.rhythm.meter].name);
            text(r,x+9,y+65,2,sel ? BG : TEXT,c->bars ? "%d BARS" : "HOLD",c->bars);
        }
        break;
    case LIVE_SCENE: arrange_page(u,r); break;
    default: small_list(u,r);
    }
}

static void small_draw(const UI *u, SDL_Renderer *r, unsigned pos) {
    static const char *const titles[]={
        "", "TOOL","SCALE","TUNING","FX","MIDI OUT","DEVICE","CHANNEL","GM PROGRAM","MIDI HELP",
        "LOOP SAMPLE","LOOP LENGTH","LOOP START","CHORDS","CHORD","PRESETS","RHYTHM","METER","METRONOME",
        "PICK SCENE","TRANSITION","SCENE SCALE","SCENE"
    };
    ui_canvas(r,true);
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker) {
        small_picker(u,r);
        small_header(r,titles[u->picker]);
    } else if (u->screen==SAMPLE_PAGE) small_sample(u,r);
    else if (u->screen==HOME) small_play(u,r);
    else if (u->screen==SOUND || u->screen==SONG) simple_page(u,r);
    else if (u->screen==SOURCE) source(u,r);
    else if (u->screen==MATRIX) matrix(u,r);
    else if (u->screen==SEQUENCE || u->screen==CHAIN || u->screen==PHRASE) grid(u,r,pos);
    else if (u->screen==BUS) bus_page(u,r,true);
    else if (u->screen==ARRANGE) arrange_page(u,r);
    else {
        ui_canvas(r,false);
        export_page(u,r);
        ui_canvas(r,true);
    }
    hint_bar(u,r);
}
