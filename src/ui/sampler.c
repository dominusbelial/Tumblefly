// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

void sampler_disconnect(UI *u) {
    Sampler *a=&u->sampler;
    Capture *c=&u->queue->input;
    if (a->device) SDL_CloseAudioDevice(a->device);
    a->device=0;
    a->devices=0;
    a->monitor=false;
    atomic_store(&c->gain,0);
    if (atomic_load(&c->state)!=CAP_IDLE) atomic_store(&c->state,CAP_DONE);
}

void ui_scan(UI *u, int delta) {
    Sampler *a=&u->sampler;
    if (atomic_load(&u->queue->input.state)!=CAP_IDLE) return;
    a->devices=SDL_WasInit(SDL_INIT_AUDIO) ? SDL_GetNumAudioDevices(1) : 0;
    if (a->devices<=0) { sampler_disconnect(u); return; }
    int index=0, total=a->devices;
    for (int i=0; i<total; i++) {
        const char *name=SDL_GetAudioDeviceName(i,1);
        if (name && !strcmp(name,delta ? a->name : u->prefs.device)) index=i;
    }
    SDL_AudioSpec want={.freq=RATE,.channels=2,.samples=BLOCK,.format=AUDIO_F32SYS,
                        .userdata=&u->queue->input,.callback=capture_callback};
    for (int i=0; i<(delta ? 1 : total); i++) {
        a->index=(index+delta+total+i)%total;
        const char *name=SDL_GetAudioDeviceName(a->index,1);
        if (!name) continue;
        if (a->device && !strcmp(name,a->name) &&
            SDL_GetAudioDeviceStatus(a->device)!=SDL_AUDIO_STOPPED) return;
        snprintf(a->name,sizeof a->name,"%s",name);
        sampler_disconnect(u);
        a->devices=total;
        a->device=SDL_OpenAudioDevice(a->name,1,&want,NULL,0);
        if (a->device) { SDL_PauseAudioDevice(a->device,0); break; }
    }
    // A temporary fallback must not discard a remembered USB device.
    if (a->device && (delta || !u->prefs.device[0])) {
        strcpy(u->prefs.device,a->name);
        settings_save(u);
    }
}

static void cuts(UI *u) {
    Sampler *a=&u->sampler;
    a->count=sample_cuts(&u->bank->slot[a->slot],a->start,a->end,a->slices,a->transient,a->cuts);
}

static int find_slot(UI *u, int first) {
    for (int i=first; i<SAMPLES; i++) {
        if (u->bank->slot[i].pcm) continue;
        bool used=sample_reserved(&u->song,i);
        char path[32];
        snprintf(path,sizeof path,"samples/%02X.wav",i);
        if (!used && access(path,F_OK) && errno==ENOENT) return i;
    }
    return EMPTY;
}

// Commit immutable PCM, patches and links together. The original take remains
// in the bank when editing. On failure remove only files created in this batch.
static bool install(UI *u, Sample *samples, int n, int t) {
    int slot[PADS], saved=0;
    char paths[PADS][32];
    Song *before=malloc(sizeof *before);
    if (!before) { ui_message(u,"Out of memory"); return false; }
    *before=u->song;
    Instrument *main=simple_editable(u,t,true);
    if (!main) goto fail;
    u->song.source[t].param[PATCH_ID]=main-u->song.instrument;
    u->song.pad_count[t]=0;
    memset(u->song.pads[t],0,sizeof u->song.pads[t]);
    for (int i=0; i<n; i++) {
        int id=i ? free_patch(&u->song) : (int)(main-u->song.instrument);
        slot[i]=find_slot(u,i ? slot[i-1]+1 : 2);
        if (id==EMPTY || slot[i]==EMPTY) { ui_message(u,"No free sample or patch"); goto fail; }
        u->song.instrument[id]=default_instrument;
        int *p=u->song.instrument[id].param;
        p[TYPE]=SAMPLE; p[SLOT]=slot[i]; p[GAIN]=p[SUSTAIN]=100;
        p[ATTACK]=p[DECAY]=p[RESONANCE]=0; p[RELEASE]=15; p[CUTOFF]=16000;
        if (n>1) u->song.pads[t][u->song.pad_count[t]++]=id;
        snprintf(paths[i],sizeof paths[i],"samples/%02X.wav",slot[i]);
        if (!sample_save(&samples[i],paths[i])) { ui_message(u,"Cannot write sample"); goto fail; }
        saved++;
    }
    free(before);
    for (int i=0; i<n; i++) {
        u->bank->slot[slot[i]]=samples[i];
        enqueue(u->queue,(Command){.type=INSTALL,.instrument=slot[i],.sample=samples[i]},NULL);
    }
    enqueue(u->queue,(Command){.type=SYNC},&u->song);
    Sampler *a=&u->sampler;
    if (n==1) {
        a->slot=slot[0]; a->start=0; a->end=samples[0].frames;
        for (int j=0; j<480; j++) {
            int peak=0;
            for (int i=2*(a->end*j/480); i<2*(a->end*(j+1)/480); i++) {
                int v=abs(samples[0].pcm[i]);
                if (v>peak) peak=v;
            }
            a->wave[j]=peak*68/32768;
        }
        a->slices=1; a->normalise=a->transient=false;
        cuts(u);
    }
    char msg[80];
    if (n==1) snprintf(msg,sizeof msg,"Rec %d on T%d - Menu Keys to play",slot[0]-1,t+1);
    else snprintf(msg,sizeof msg,"%d slices on T%d - Menu Keys to play",n,t+1);
    ui_message(u,msg);
    return true;
fail:
    u->song=*before;
    free(before);
    for (int i=0; i<saved; i++) remove(paths[i]);
    return false;
}

static void apply(UI *u) {
    Sampler *a=&u->sampler;
    Queue *q=u->queue;
    if ((atomic_load(&q->tail)+CAPACITY-1-atomic_load(&q->head))%CAPACITY<(unsigned)a->count+2) {
        ui_message(u,"Audio queue busy"); return;
    }
    Sample part[PADS]={0};
    for (int i=0; i<a->count; i++) {
        part[i]=sample_trim(&u->bank->slot[a->slot],a->cuts[i],a->cuts[i+1],a->normalise);
        if (!part[i].pcm) { ui_message(u,"Out of memory"); goto fail; }
    }
    if (install(u,part,a->count,u->track)) { a->edit=false; return; }
fail:
    for (int i=0; i<PADS; i++) free(part[i].pcm);
}

void sampler_jobs(UI *u) {
    Sampler *a=&u->sampler;
    Capture *c=&u->queue->input;
    if (a->device && !u->quit && SDL_GetAudioDeviceStatus(a->device)==SDL_AUDIO_STOPPED) {
        sampler_disconnect(u);
        ui_message(u,"Audio input disconnected");
    }
    float peak=atomic_exchange(&c->peak,0)*0.001f;
    a->meter*=0.91f;
    if (peak>a->meter) a->meter=peak;
    if (atomic_load(&c->state)!=CAP_DONE || (!u->quit && !ui_room(u))) return;
    Sample s={RATE,2,c->frames,c->pcm};
    if (!s.frames) ui_message(u,"Sample cancelled");
    if (s.frames && install(u,&s,1,a->target)) {
        a->edit=true;
        a->edit_row=0;
    } else free(c->pcm);
    c->pcm=NULL;
    atomic_store(&c->state,CAP_IDLE);
}

static void record_input(UI *u) {
    Capture *c=&u->queue->input;
    unsigned state=CAP_ARMED;
    if (atomic_compare_exchange_strong(&c->state,&state,CAP_STOP) || state!=CAP_IDLE) return;
    if (!u->sampler.device) { ui_scan(u,0); return; }
    if (u->notes || u->recording) { ui_message(u,"Finish note take first"); return; }
    Preferences *p=&u->prefs;
    int16_t *pcm=malloc(4u*p->seconds*RATE);
    if (!pcm) { ui_message(u,"Out of memory"); return; }
    int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm;
    u->sampler.target=u->track;
    capture_arm(c,pcm,p->seconds,p->threshold,p->beats,bpm);
    u->message_until=0;
}

static int clamp(int v, int lo, int hi) { return v<lo ? lo : v>hi ? hi : v; }

void ui_input_action(UI *u, int action) {
    Sampler *a=&u->sampler;
    Preferences *p=&u->prefs;
    int d=action==LEFT || action==UP ? -1 : 1;
    if (action==CLEAR && a->edit) { a->edit=false; return; }
    if (!a->edit && action==AUDITION) { record_input(u); return; }
    if (atomic_load(&u->queue->input.state)) return;
    if (action==HELP && a->slot>=0) { a->edit=!a->edit; return; }
    if (action<=DOWN) {
        int *row=a->edit ? &a->edit_row : &a->row;
        int rows=a->edit ? EDIT_ROWS : INPUT_ROWS;
        *row=(*row+d+rows)%rows;
        return;
    }
    if (a->edit) {
        if (action==EDIT && u->notes) { ui_message(u,"Finish note take first"); return; }
        if (action==EDIT) { apply(u); return; }
        if (action!=LEFT && action!=RIGHT) return;
        int jump=d*(u->held[NAV] ? 48 : 480);
        switch (a->edit_row) {
        case TRIM_START: a->start=clamp(a->start+jump,0,a->end-1); break;
        case TRIM_END: a->end=clamp(a->end+jump,a->start+1,u->bank->slot[a->slot].frames); break;
        case NORMALISE: a->normalise=!a->normalise; break;
        case SLICE_MODE: a->transient=!a->transient; if (a->slices==1) a->slices=PADS; break;
        case SLICE_COUNT: a->slices=clamp(a->slices+d,1,PADS); break;
        }
        cuts(u);
        return;
    }
    if (action!=LEFT && action!=RIGHT && action!=EDIT) return;
    switch (a->row) {
    case DEVICE: ui_scan(u,action==EDIT ? 0 : d); return;
    case MONITOR: if (a->device) a->monitor=!a->monitor; break;
    case MON_GAIN: p->gain=clamp(p->gain+5*d,0,200); break;
    case START_LEVEL: p->threshold=clamp(p->threshold+d,0,100); break;
    case COUNT_IN: p->beats=clamp(p->beats+d,0,8); break;
    case LIMIT: p->seconds=clamp(p->seconds+d,1,MAX_SECONDS); break;
    case CHANNEL: p->channel=(p->channel+d+17)%17; break;
    case QUANTISE: p->grid=(p->grid+d+3)%3; break;
    case NOTE_BARS: p->bars=clamp(p->bars+d,0,16); break;
    }
    atomic_store(&u->queue->input.gain,a->monitor ? p->gain : 0);
    atomic_store(&u->midi.channel,p->channel);
    settings_save(u);
}
