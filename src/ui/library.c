// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "ui.h"
#include "../engine/presets.h"
#include <ctype.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

const char keyboard[]=SOUND_KEYS;
static int clamp(int x, int lo, int hi) { return x<lo ? lo : x>hi ? hi : x; }

static void path_for(const Bank *b, int slot, char path[280]) {
    if (b->file[slot][0]) snprintf(path,280,"samples/%s",b->file[slot]);
    else snprintf(path,280,"samples/%02X.wav",slot);
}

static void describe(UI *u, int slot) {
    Entry *e=&u->sampler.entry[slot];
    char path[280], numbered[16];
    struct stat st;
    path_for(u->bank,slot,path);
    if (!stat(path,&st)) e->stamp=(int64_t)st.st_mtim.tv_sec*1000000000+st.st_mtim.tv_nsec;
    snprintf(numbered,sizeof numbered,"%02X.wav",slot);
    const char *file=path+8;
    if (slot<2) strcpy(e->name,slot ? "SNARE" : "KICK");
    else if (!strcmp(file,numbered)) snprintf(e->name,sizeof e->name,"%d",slot-1);
    else {
        int n=clamp((int)strlen(file)-4,0,NAME_LEN);
        for (int i=0; i<n; i++) {
            int c=toupper((unsigned char)file[i]);
            e->name[i]=strchr(keyboard,c) ? c : '-';
        }
        e->name[n]=0;
    }
}

static bool save_names(UI *u) {
    FILE *f=fopen("samples/names.cfg.tmp","w");
    if (f) {
        for (int i=2; i<SAMPLES; i++) if (u->bank->slot[i].pcm)
            fprintf(f,"%02X %s\n",i,u->sampler.entry[i].name);
        bool ok=!ferror(f);
        if (!fclose(f) && ok && !rename("samples/names.cfg.tmp","samples/names.cfg")) return true;
        remove("samples/names.cfg.tmp");
    }
    ui_message(u,"Cannot save names");
    return false;
}

static void sort_library(UI *u) {
    Sampler *a=&u->sampler;
    a->total=0;
    for (int j=0; j<SAMPLES; j++) {
        int i=(j+2)%SAMPLES;
        if (!u->bank->slot[i].pcm) continue;
        int k=a->total++;
        while (i>=2 && k && a->entry[a->order[k-1]].stamp<=a->entry[i].stamp) {
            a->order[k]=a->order[k-1];
            k--;
        }
        a->order[k]=i;
    }
    if (u->bank->pack) for (int i=SAMPLES; i<BANK_SLOTS; i++)
        if (u->bank->slot[i].pcm) a->order[a->total++]=i;
}

static bool in_use(const UI *u, int slot) {
    return sample_reserved(&u->song,slot) || history_reserves(&u->history,slot) ||
           (u->in_scene && instrument_reserved(u->base.instrument,slot));
}

// Include muted and disabled tracks, shared patterns, legacy pads and zones.
static void usage(UI *u) {
    const Song *s=&u->song;
    unsigned owners[INSTRUMENTS]={0}, chains[CHAINS]={0}, phrases[PHRASES]={0};
    for (int t=0; t<TRACKS; t++) {
        owners[s->source[t].param[PATCH_ID]]|=1u<<t;
        for (int i=0; i<s->pad_count[t]; i++) owners[s->pads[t][i]]|=1u<<t;
        for (int r=0; r<ROWS; r++) if (s->order[r][t]!=EMPTY) chains[s->order[r][t]]|=1u<<t;
    }
    for (int c=0; c<CHAINS; c++) if (chains[c]) for (int j=0; j<STEPS; j++)
        if (s->chain[c][j]!=EMPTY) phrases[s->chain[c][j]]|=chains[c];
    for (int i=0; i<PHRASES; i++) if (phrases[i]) for (int j=0; j<STEPS; j++)
        for (int k=0; k<VOICES; k++) {
            const Step *f=&s->phrase[i][j][k];
            if ((unsigned)f->note<OFF) owners[f->instrument]|=phrases[i];
        }
    for (int i=0; i<BANK_SLOTS; i++) u->sampler.entry[i].tracks=0;
    for (int i=0; i<INSTRUMENTS; i++) {
        const int *p=s->instrument[i].param;
        if (!*s->instrument[i].folder && uses_sample(p[TYPE])) for (int z=0; z<(p[TYPE]==SAMPLE ? p[ZONES] : 1); z++)
            u->sampler.entry[p[zone_slot(z)]].tracks|=owners[i];
    }
}

void library_select(UI *u, int slot) {
    Sampler *a=&u->sampler;
    a->slot=slot;
    a->start=a->focus=a->zoom=a->db=a->edit_row=0;
    a->end=slot==EMPTY ? 0 : u->bank->slot[slot].frames;
    a->fade_ms=50;
    a->sensitivity=50;
    a->slices=4;
    a->normalise=a->reverse=a->fade_in=a->fade_out=a->transient=false;
    a->view=(SampleView){0};
    a->refresh=slot!=EMPTY;
    a->action=LIB_PLAY;
}

void library_init(UI *u) {
    Sampler *a=&u->sampler;
    for (int i=0; i<SAMPLES; i++) if (u->bank->slot[i].pcm) describe(u,i);
    for (int i=PRESETS; i<ALL_PRESETS; i++) {
        Instrument patch=preset_sound(i);
        for (int z=0; z<patch.param[ZONES]; z++) {
            Entry *entry=a->entry+patch.param[zone_slot(z)];
            if (z) snprintf(entry->name,NAME_LEN+1,"%.9s %c",preset[i].name,'1'+z);
            else snprintf(entry->name,NAME_LEN+1,"%.12s",preset[i].name);
        }
    }
    for (int i=0; i<(u->bank->pack ? BANK_SLOTS : SAMPLES); i++) if (u->bank->slot[i].pcm) {
        bank_tempo(u->bank,i);
    }
    FILE *f=fopen("samples/names.cfg","r");
    if (f) {
        char line[64];
        while (fgets(line,sizeof line,f)) {
            unsigned id;
            line[strcspn(line,"\r\n")]=0;
            if (strlen(line)>3 && line[2]==' ' && sscanf(line,"%2x",&id)==1 &&
                id>=2 && id<SAMPLES && u->bank->slot[id].pcm && strlen(line+3)<=NAME_LEN &&
                strspn(line+3,keyboard)==strlen(line+3)) strcpy(a->entry[id].name,line+3);
        }
        fclose(f);
    }
    sort_library(u);
    library_select(u,a->total ? a->order[0] : EMPTY);
}

static int vacant(UI *u) {
    for (int i=2; i<SAMPLES; i++) {
        if (u->bank->slot[i].pcm || in_use(u,i)) continue;
        char path[280];
        path_for(u->bank,i,path);
        if (access(path,F_OK) && errno==ENOENT) return i;
    }
    return EMPTY;
}

bool library_room(UI *u) {
    if (vacant(u)!=EMPTY) return true;
    ui_message(u,"No free sample slot");
    return false;
}

// Job inputs are snapshots. The worker never mutates the editor or a published
// sample. CAP_DONE gives it exclusive ownership of the raw recording.
static int worker(void *ptr) {
    SampleJob *j=ptr;
    SampleView *v=&j->view;
    atomic_store(&j->progress,2);
    if (j->kind==INDEX_BANK) {
        for (int i=0; i<BANK_SLOTS; i++) {
            Sample *s=&j->bank[i];
            if (s->pcm) sample_wave(s,0,s->frames,j->thumb[i],THUMB);
            atomic_store(&j->progress,3+95*i/BANK_SLOTS);
        }
    } else if (j->kind==ANALYSE) {
        sample_wave(&j->src,v->first,v->last,v->wave,WAVE);
        atomic_store(&j->progress,50);
        v->count=sample_detect(&j->src,j->edit.start,j->edit.end,j->slices,j->sensitivity,v->cuts);
    } else if (j->kind==CALIBRATE) {
        if (!capture_level(j->input,&j->db)) j->db=MIN_DB-1;
    } else {
        Sample *s=&j->result;
        if (j->kind==BOUNCE) *s=looper_bounce(&j->loop,j->pool);
        else if (j->kind==TAKE_INPUT || j->kind==TAKE_TAPE) {
            *s=j->kind==TAKE_INPUT ? capture_finish(j->input) : j->src;
            if (j->kind==TAKE_INPUT) sample_trim_silence(s);
            int16_t *pcm=realloc(s->pcm,sizeof *pcm*s->channels*s->frames);
            if (pcm) s->pcm=pcm;
        } else *s=sample_process(&j->src,j->edit,&j->progress);
        atomic_store(&j->progress,72);
        if (!s->pcm || (mkdir("samples",0755) && errno!=EEXIST) || !sample_save(s,j->path)) {
            atomic_store(&j->progress,-1);
            return 1;
        }
        atomic_store(&j->progress,95);
        sample_wave(s,0,s->frames,j->thumb[j->slot],THUMB);
        j->tempo=tempo_detect(s);
    }
    atomic_store(&j->progress,100);
    return 0;
}

static bool launch(UI *u, int kind) {
    SampleJob *j=&u->sampler.work;
    j->kind=kind;
    atomic_store(&j->progress,0);
    j->thread=SDL_CreateThread(worker,"sample",j);
    if (!j->thread) ui_message(u,"Cannot start sample worker");
    return j->thread!=NULL;
}

static void analyse(UI *u) {
    Sampler *a=&u->sampler;
    SampleJob *j=&a->work;
    if (j->thread || a->slot==EMPTY || !a->refresh) return;
    j->src=u->bank->slot[a->slot];
    j->slot=a->slot;
    int len=j->src.frames, span=(len-1)/(1<<a->zoom)+1;
    int center=a->focus ? a->end : a->start;
    int left=clamp(center-span/2,0,len-span);
    j->view=(SampleView){.first=left,.last=left+span};
    j->edit=(SampleEdit){.start=a->start,.end=a->end};
    j->slices=a->slices;
    j->sensitivity=a->transient ? a->sensitivity : 0;
    if (launch(u,ANALYSE)) a->refresh=false;
}

void library_hear(UI *u, bool play) {
    Sampler *a=&u->sampler;
    if (!play && !a->hearing) return;
    if (play && a->slot==EMPTY) return;
    bool region=a->panel==EDIT_PANEL;
    Command c={.type=HEAR,.instrument=play ? a->slot : EMPTY,
               .row=region ? a->start : 0,.length=region ? a->end : 0};
    if (enqueue(u->queue,c,NULL)) a->hearing=play;
    else ui_message(u,"Audio queue busy");
}

void library_open(UI *u, int panel) {
    Sampler *a=&u->sampler;
    library_hear(u,false);
    a->dialog=DIALOG_NONE;
    a->panel=panel;
    if (panel==REC_PANEL) a->row=RECORD_KEY;
    if (panel==LIB_PANEL) {
        usage(u);
        if (!a->indexed && !a->work.thread) {
            memcpy(a->work.bank,u->bank->slot,sizeof a->work.bank);
            for (int i=0; i<BANK_SLOTS; i++) if (a->entry[i].cached || (i>=SAMPLES && !u->bank->pack))
                a->work.bank[i].pcm=NULL;
            launch(u,INDEX_BANK);
        }
    }
    if (panel>=EDIT_PANEL) analyse(u);
}

static void commit(UI *u) {
    Sampler *a=&u->sampler;
    SampleJob *j=&a->work;
    int id=j->slot;
    u->bank->slot[id]=j->result;
    u->bank->tempo[id]=j->tempo;
    snprintf(u->bank->file[id],sizeof u->bank->file[id],"%02X.wav",id);
    describe(u,id);
    a->entry[id].cached=true;
    memcpy(a->entry[id].thumb,j->thumb[id],THUMB);
    sort_library(u);
    enqueue(u->queue,(Command){.type=INSTALL,.instrument=id,.sample=j->result,.tempo=j->tempo},NULL);
    if (j->kind==PROCESS) a->undo=a->slot;
    library_select(u,id);
    if (j->kind==PROCESS) {
        a->slices=j->slices;
        a->transient=j->sensitivity!=0;
        if (a->transient) a->sensitivity=j->sensitivity;
    }
    if (j->kind==BOUNCE && u->deck.open) {
        u->deck.open=false;
        u->screen=SAMPLE_PAGE;
    }
    if (j->kind==TAKE_TAPE && a->fx_tape) {
        int patch=free_patch(&u->song);
        if (patch!=EMPTY) {
            int *p=u->song.instrument[patch].param;
            p[TYPE]=SAMPLE; p[SLOT]=id; p[ATTACK]=p[DECAY]=0; p[SUSTAIN]=100;
            ui_sync_named(u,"TAPE SOUND");
            u->last_patch=patch;
            u->last_slot=id;
        }
        if (patch==EMPTY) u->last_patch=EMPTY;
        ui_message(u,patch==EMPTY ? "Tape saved in library" : "Tape saved - Select + X to hear");
    } else {
        if (u->screen==SAMPLE_PAGE) {
            a->panel=j->kind==PROCESS ? EDIT_PANEL : LIB_PANEL;
            usage(u);
        }
        ui_message(u,j->kind==PROCESS ? "New WAV saved - A on Undo" : "Saved - Select + down to edit");
    }
}

void sample_take(UI *u, int kind) {
    Sampler *a=&u->sampler;
    SampleJob *j=&a->work;
    Capture *c=&u->queue->input;
    j->input=c;
    j->result=(Sample){0};
    if (kind!=CALIBRATE) {
        j->slot=vacant(u);
        if (j->slot==EMPTY) { ui_message(u,"No free sample slot"); goto fail; }
        path_for(u->bank,j->slot,j->path);
    }
    if (kind==BOUNCE) {
        j->loop=u->live.loop;
        j->pool=u->deck.audio.pool;
    }
    if (kind==TAKE_TAPE) j->src=(Sample){RATE,2,u->queue->tape.frames,u->capture};
    if (kind==PROCESS || kind==DUPLICATE) {
        j->src=u->bank->slot[a->slot];
        j->slices=a->slices;
        j->sensitivity=a->transient ? a->sensitivity : 0;
        int fade=(int64_t)j->src.rate*a->fade_ms/1000;
        j->edit=kind==DUPLICATE ? (SampleEdit){.end=j->src.frames} :
            (SampleEdit){a->start,a->end,a->fade_in ? fade : 0,a->fade_out ? fade : 0,
                         a->db,a->normalise,a->reverse};
    }
    if (launch(u,kind)) return;
fail:
    if (kind==TAKE_TAPE) { free(u->capture); u->capture=NULL; }
    if (kind==TAKE_INPUT || kind==CALIBRATE) {
        free(c->pcm); c->pcm=NULL; a->leveling=false;
        atomic_store(&c->state,CAP_IDLE);
    }
}

static void complete(UI *u) {
    Sampler *a=&u->sampler;
    SampleJob *j=&a->work;
    Capture *c=&u->queue->input;
    SDL_WaitThread(j->thread,NULL);
    j->thread=NULL;
    if (j->kind==INDEX_BANK) {
        for (int i=0; i<BANK_SLOTS; i++) if (j->bank[i].pcm) {
            memcpy(a->entry[i].thumb,j->thumb[i],THUMB);
            a->entry[i].cached=true;
        }
        a->indexed=true;
    } else if (j->kind==ANALYSE) {
        if (!a->refresh && j->slot==a->slot) a->view=j->view;
    } else if (j->kind==CALIBRATE) {
        if (j->db>=MIN_DB && a->device) {
            char msg[64];
            u->prefs.db=j->db;
            snprintf(msg,sizeof msg,"Auto level   Input gain %+d dB",j->db);
            ui_message(u,msg);
            settings_save(u);
        } else ui_message(u,"Too quiet - gain unchanged");
        free(c->pcm);
        a->leveling=false;
        capture_config(c,u->prefs.mode,u->prefs.db,a->builtin && u->prefs.duck);
    } else {
        if (atomic_load(&j->progress)==100) commit(u);
        else { free(j->result.pcm); ui_message(u,"Cannot write sample"); }
        if (j->kind==TAKE_TAPE) u->capture=NULL;
    }
    if (j->kind==TAKE_INPUT || j->kind==CALIBRATE) {
        c->pcm=NULL;
        atomic_store(&c->state,CAP_IDLE);
    }
}

void sample_jobs(UI *u) {
    Sampler *a=&u->sampler;
    SampleJob *j=&a->work;
    if (a->hearing && atomic_load(&u->queue->head)==atomic_load(&u->queue->tail) &&
        !atomic_load(&u->queue->listening)) a->hearing=false;
    if (a->retired && atomic_exchange(&u->queue->retired,0)) {
        free(a->retired);
        a->retired=NULL;
    }
    if (j->thread) {
        int progress=atomic_load(&j->progress);
        if (progress>=0 && progress<100) return;
        if (!u->quit && !ui_room(u)) return;
        complete(u);
    }
    // Loaded songs can show LOOP before the first library visit.
    if (!u->quit && !j->thread) for (int t=0; t<TRACKS; t++) {
        const int *p=u->song.source[t].param;
        if (p[SOURCE_TYPE]!=LOOP) continue;
        int id=u->song.instrument[p[PATCH_ID]].param[SLOT];
        if (a->indexed && id<SAMPLES) continue;
        Entry *entry=&a->entry[id];
        const Sample *s=&u->bank->slot[id];
        if (!entry->cached && s->pcm) {
            sample_wave(s,0,s->frames,entry->thumb,THUMB);
            entry->cached=true;
            break;
        }
    }
    if (!u->quit && u->screen==SAMPLE_PAGE && !j->thread) {
        if (a->panel==LIB_PANEL && !a->indexed) library_open(u,LIB_PANEL);
        if (a->panel>=EDIT_PANEL) analyse(u);
    }
}

void sample_finish(UI *u) {
    Sampler *a=&u->sampler;
    while (a->work.thread) complete(u);
    free(a->retired);
    a->retired=NULL;
}

static void remove_sample(UI *u) {
    Sampler *a=&u->sampler;
    int slot=a->slot;
    if (slot<2 || slot>=SAMPLES || in_use(u,slot)) { ui_message(u,"In use by song or history"); return; }
    if (a->retired || !ui_room(u)) { ui_message(u,"Audio busy - try again"); return; }
    char path[280];
    path_for(u->bank,slot,path);
    if (unlink(path)) { ui_message(u,"Cannot delete WAV"); return; }
    library_hear(u,false);
    a->retired=u->bank->slot[slot].pcm;
    enqueue(u->queue,(Command){.type=INSTALL,.instrument=slot},NULL);
    u->bank->slot[slot]=(Sample){0};
    u->bank->tempo[slot]=(Tempo){0};
    u->bank->file[slot][0]=0;
    a->entry[slot]=(Entry){0};
    if (a->undo==slot) a->undo=EMPTY;
    sort_library(u);
    library_select(u,a->total ? a->order[0] : EMPTY);
    if (save_names(u)) ui_message(u,"Deleted");
}

bool name_edit(char *draft, int limit, int *key, int action) {
    int n=strlen(draft);
    if (action<=RIGHT) {
        const int step[]={-10,10,-1,1};
        *key=(*key+step[action]+40)%40;
    } else if (action==AUDITION || (action==EDIT && *key==38)) {
        if (n) draft[n-1]=0;
    } else if (action==START || (action==EDIT && *key==39)) {
        return true;
    } else if (action==EDIT && n<limit) {
        draft[n]=keyboard[*key];
        draft[n+1]=0;
    }
    return false;
}

bool name_action(Sampler *a, int action) {
    return name_edit(a->draft,NAME_LEN,&a->key,action);
}

static void dialog(UI *u, int action) {
    Sampler *a=&u->sampler;
    if (action==CLEAR) { a->dialog=DIALOG_NONE; return; }
    if (a->dialog==DELETE_SAMPLE) {
        if (action==EDIT) { a->dialog=DIALOG_NONE; remove_sample(u); }
        return;
    }
    if (name_action(a,action)) {
        if (!a->draft[strspn(a->draft," ")]) { ui_message(u,"Enter a name"); return; }
        Entry *e=&a->entry[a->slot];
        char old[NAME_LEN+1];
        strcpy(old,e->name);
        strcpy(e->name,a->draft);
        if (save_names(u)) { a->dialog=DIALOG_NONE; ui_message(u,"Name saved"); }
        else strcpy(e->name,old);
    }
}

static void browse(UI *u, int action, int d) {
    Sampler *a=&u->sampler;
    if (action<=DOWN) {
        int k=0;
        while (k<a->total && a->order[k]!=a->slot) k++;
        library_hear(u,false);
        library_select(u,a->order[(k+d+a->total)%a->total]);
    } else if (action<=RIGHT) {
        a->action=(a->action+d+LIB_ACTIONS)%LIB_ACTIONS;
    } else if (action==EDIT) {
        if (u->held[NAV]) tempo_prompt(u,a->slot);
        else if (a->action==LIB_PLAY) library_hear(u,true);
        else if (a->action==LIB_COPY) sample_take(u,DUPLICATE);
        else if (a->slot<2 || a->slot>=SAMPLES) ui_message(u,"Read only - duplicate first");
        else if (a->action==LIB_RENAME) {
            a->dialog=RENAME;
            a->key=0;
            strcpy(a->draft,a->entry[a->slot].name);
        } else if (in_use(u,a->slot)) ui_message(u,"In use by song or history");
        else a->dialog=DELETE_SAMPLE;
    }
}

static void edit_sample(UI *u, int action, int d) {
    Sampler *a=&u->sampler;
    int n=u->bank->slot[a->slot].frames;
    if (action==EDIT) library_hear(u,false);
    if (action==EDIT && a->edit_row==EDIT_UNDO) {
        if (a->undo==EMPTY) { ui_message(u,"No edit to undo"); return; }
        library_select(u,a->undo);
        a->undo=EMPTY;
        ui_message(u,"Original restored - copy kept in library");
    } else if (action==EDIT) sample_take(u,PROCESS);
    else if (action<=DOWN) {
        a->edit_row=(a->edit_row+d+EDIT_ROWS)%EDIT_ROWS;
        if (a->edit_row<=TRIM_END) {
            a->focus=a->edit_row;
            if (a->zoom) a->refresh=true;
        }
    } else if (action<=RIGHT) {
        bool fine=u->held[L] || u->held[R];
        int step=clamp(u->bank->slot[a->slot].rate/100>>a->zoom,1,n);
        if (fine) {
            step=1;
            u->consumed[L]=u->held[L]; u->consumed[R]=u->held[R];
        }
        switch (a->edit_row) {
        case TRIM_START: a->start=clamp(a->start+d*step,0,a->end-1); break;
        case TRIM_END: a->end=clamp(a->end+d*step,a->start+1,n); break;
        case ZOOM: a->zoom=clamp(a->zoom+d,0,10); break;
        case NORMALISE: a->normalise=!a->normalise; return;
        case REVERSE: a->reverse=!a->reverse; return;
        case FADE_IN: a->fade_in=!a->fade_in; return;
        case FADE_OUT: a->fade_out=!a->fade_out; return;
        case FADE_MS: a->fade_ms=clamp(a->fade_ms+d*(fine ? 1 : 10),1,5000); return;
        case EDIT_DB: a->db=clamp(a->db+d,-48,24); return;
        case SLICE_MODE: a->transient=!a->transient; break;
        case SLICE_COUNT: a->slices=clamp(d>0 ? 2*a->slices : a->slices/2,2,SLICES); break;
        case SENSITIVITY_ROW: a->sensitivity=clamp(a->sensitivity+5*d,5,100); break;
        default: return;
        }
        a->refresh=true;
    }
    analyse(u);
}

static void assign(UI *u) {
    Sampler *a=&u->sampler;
    int t=u->track, n=u->bank->slot[a->slot].frames;
    if (a->slot>=SAMPLES) { ui_message(u,"Duplicate pack sample in library first"); return; }
    if (!track_enabled(&u->song,t)) { ui_message(u,"Select an enabled track"); return; }
    if (u->notes || u->recording) { ui_message(u,"Finish recording first"); return; }
    // No slices marked in EDIT yet: cut the sample into equal pieces instead of refusing.
    if (a->mode==SLICE_KEYS && a->view.count<2) {
        int count=n>=8*480 ? 8 : n>=2*480 ? 2 : 0;
        if (!count) { ui_message(u,"Sample too short to slice"); return; }
        a->view.count=count;
        for (int k=0; k<=count; k++) a->view.cuts[k]=(int)((int64_t)n*k/count);
    }
    if (!ui_room(u)) return;
    Instrument *inst=simple_editable(u,t,false);
    if (!inst) return;
    u->song.source[t].param[PATCH_ID]=inst-u->song.instrument;
    u->song.pad_count[t]=0;
    memset(u->song.pads[t],0,sizeof u->song.pads[t]);
    *inst=default_instrument;
    int *p=inst->param;
    p[TYPE]=a->mode==GRAINS_MODE ? GRANULAR : SAMPLE;
    p[SLOT]=a->slot;
    p[GAIN]=p[SUSTAIN]=100;
    p[ATTACK]=p[DECAY]=p[RESONANCE]=0;
    p[RELEASE]=15; p[CUTOFF]=16000;
    // Generators play around the song key, so treat the recording as one octave above the key
    // root: notes land near the sample's natural pitch instead of two or three octaves down.
    int root=u->song.root+12;
    if (root>108) root=108;
    p[ROOT_NOTE]=root;
    if (a->mode==LOOPED) {
        p[LOOP_ON]=1;
        p[LOOP_START]=(int64_t)a->start*1000/n;
        p[LOOP_END]=((int64_t)a->end*1000+n-1)/n;
    } else if (a->mode==GRAINS_MODE) {
        p[GRAIN_POS]=a->position; p[GRAIN_MS]=a->size; p[GRAIN_DENSITY]=a->density;
    } else if (a->mode==SLICE_KEYS || a->mode==ONE_SHOT) {
        p[TRACKING]=0;
        if (a->mode==ONE_SHOT) inst->slices=(SliceMap){1,{0,n}};
        else {
            inst->slices.count=a->view.count;
            memcpy(inst->slices.frame,a->view.cuts,(a->view.count+1)*sizeof(int));
        }
    }
    library_hear(u,false);
    u->octave=0;
    u->sound_row=0;
    ui_sync_named(u,"ASSIGN SAMPLE");
    ui_route(u);
    char msg[64];
    snprintf(msg,sizeof msg,"REC %s on T%d - Menu Keys to play",a->entry[a->slot].name,t+1);
    ui_message(u,msg);
}

void library_action(UI *u, int action) {
    Sampler *a=&u->sampler;
    int d=action==LEFT || action==UP ? -1 : 1;
    if (a->dialog) { dialog(u,action); return; }
    if (a->slot==EMPTY) return;
    if (action==AUDITION) { library_hear(u,true); return; }
    if (a->panel==LIB_PANEL) browse(u,action,d);
    else if (a->panel==EDIT_PANEL) edit_sample(u,action,d);
    else if (action==EDIT) assign(u);
    else if (action<=DOWN) {
        int n=a->mode==GRAINS_MODE ? USE_ROWS : 2;
        a->use_row=(a->use_row+n+d)%n;
    } else if (action<=RIGHT) switch (a->use_row) {
        case USE_TYPE: a->mode=(a->mode+d+USE_MODES)%USE_MODES; break;
        case USE_TRACK:
            if (u->song.enabled) {
                do u->track=(u->track+TRACKS+d)%TRACKS;
                while (!track_enabled(&u->song,u->track));
            }
            u->cursor[SOURCE]=u->sound_row=0;
            ui_route(u);
            break;
        case USE_POS: a->position=clamp(a->position+5*d,0,100); break;
        case USE_SIZE: a->size=clamp(a->size+5*d,10,250); break;
        case USE_DENSITY: a->density=clamp(a->density+5*d,0,100); break;
    }
}

// Consume a validated WAV on the UI thread. Keep the bank stable while a
// sample job or offline render still owns a snapshot of its PCM pointers.
void transfer_jobs(UI *u) {
    Transfer *t=&u->transfer;
    Sampler *a=&u->sampler;
    Bank *b=u->bank;
    if (t->thread && atomic_load(&t->running)) {
        atomic_store(&t->playing,u->playing || u->writer || u->live.loop.state);
        int ready=1;
        if (atomic_compare_exchange_strong(&t->notice,&ready,2)) {
            strcpy(t->last,t->message);
            atomic_store(&t->notice,false);
        }
    }
    if (u->quit || u->picker || a->dialog || u->job.pending || u->automatic.thread) return;
    if (atomic_exchange(&t->sounds,false)) sounds_scan(&u->sounds);
    if (!atomic_load(&t->imported) || a->retired || a->work.thread || !ui_room(u)) return;
    int slot=bank_number(t->file);
    if (slot==EMPTY) {
        for (int i=2; i<SAMPLES; i++) if (!strcmp(b->file[i],t->file)) slot=i;
        if (slot==EMPTY) slot=vacant(u);
    }
    if (slot==EMPTY || (b->slot[slot].pcm && *b->file[slot] && strcmp(b->file[slot],t->file))) {
        free(t->sample.pcm);
        strcpy(t->last,"STORED / SLOT UNAVAILABLE");
    } else {
        bool replace=b->slot[slot].pcm!=NULL;
        if (replace) {
            library_hear(u,false);
            a->retired=b->slot[slot].pcm;
            enqueue(u->queue,(Command){.type=INSTALL,.instrument=slot},NULL);
        }
        b->slot[slot]=t->sample;
        b->tempo[slot]=t->tempo;
        strcpy(b->file[slot],t->file);
        enqueue(u->queue,(Command){.type=INSTALL,.instrument=slot,.sample=t->sample,.tempo=t->tempo},NULL);
        Entry *entry=&a->entry[slot];
        char old[NAME_LEN+1];
        strcpy(old,entry->name);
        describe(u,slot);
        if (replace && *old) strcpy(entry->name,old);
        memcpy(entry->thumb,t->thumb,THUMB);
        entry->cached=true;
        sort_library(u);
        usage(u);
        if (a->slot==EMPTY || a->slot==slot) library_select(u,slot);
        if (!replace && bank_number(t->file)==EMPTY && !bank_save_slots(b,"samples"))
            strcpy(t->last,"LOADED / SLOT MAP SAVE FAILED");
    }
    atomic_store(&t->imported,false);
}
