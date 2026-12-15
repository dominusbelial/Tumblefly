// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *monitor_warning(const Sampler *a) {
    return a->builtin && a->monitor ? "SPEAKER FEEDS THE MIC: USE HEADPHONES" : NULL;
}

static void configure(UI *u) {
    Sampler *a=&u->sampler;
    Preferences *p=&u->prefs;
    a->builtin=a->device && capture_builtin(a->name);
    capture_config(&u->queue->input,p->mode,p->db,a->builtin && p->duck && !a->leveling);
    atomic_store(&u->queue->input.gain,a->monitor ? p->gain : 0);
}

void sampler_disconnect(UI *u) {
    Sampler *a=&u->sampler;
    Capture *c=&u->queue->input;
    if (a->device) SDL_CloseAudioDevice(a->device);
    a->device=0;
    a->devices=0;
    a->monitor=a->builtin=false;
    a->clip_until=0;
    atomic_store(&c->gain,0);
    atomic_store(&c->detected,INPUT_STEREO);
    for (int i=0; i<2; i++) {
        a->meter[i]=0;
        c->active[i]=0;
        atomic_store(&c->peak[i],0);
    }
    if (atomic_load(&c->state)!=CAP_IDLE) atomic_store(&c->state,CAP_DONE);
}

void ui_scan(UI *u, int delta) {
    Sampler *a=&u->sampler;
    if (atomic_load(&u->queue->input.state)!=CAP_IDLE) return;
    static char list[16][256];
    a->devices=capture_devices(list,16);
    if (a->devices<=0) { sampler_disconnect(u); return; }
    int index=0, total=a->devices;
    bool found=false;
    for (int i=0; i<total; i++)
        if (!strcmp(list[i],delta ? a->name : u->prefs.device)) { index=i; found=true; }
    // Entering SAMPLE rescans. Keep a running fallback while the remembered
    // device is absent: reopening probes the codec mid-song and drops playback.
    if (!delta && !found && a->device && SDL_GetAudioDeviceStatus(a->device)!=SDL_AUDIO_STOPPED)
        return;
    SDL_AudioSpec want={.freq=RATE,.channels=2,.samples=BLOCK,.format=AUDIO_F32SYS,
                        .userdata=&u->queue->input,.callback=capture_callback};
    for (int i=0; i<(delta ? 1 : total); i++) {
        a->index=(index+delta+total+i)%total;
        const char *name=list[a->index];
        if (a->device && !strcmp(name,a->name) &&
            SDL_GetAudioDeviceStatus(a->device)!=SDL_AUDIO_STOPPED) return;
        snprintf(a->name,sizeof a->name,"%s",name);
        sampler_disconnect(u);
        a->devices=total;
        a->device=strcmp(a->name,CAPTURE_DEFAULT) ? SDL_OpenAudioDevice(a->name,1,&want,NULL,0)
                                                  : open_default_audio(1,&want,NULL);
        if (a->device) { configure(u); SDL_PauseAudioDevice(a->device,0); break; }
    }
    // A temporary fallback must not discard a remembered USB device.
    if (a->device && (delta || !u->prefs.device[0])) {
        strcpy(u->prefs.device,a->name);
        settings_save(u);
    }
}

void sampler_jobs(UI *u) {
    Sampler *a=&u->sampler;
    Capture *c=&u->queue->input;
    if (a->device && !u->quit && SDL_GetAudioDeviceStatus(a->device)==SDL_AUDIO_STOPPED) {
        sampler_disconnect(u);
        ui_message(u,"Audio input disconnected");
    }
    bool master=a->resample && u->screen==SAMPLE_PAGE && a->panel==REC_PANEL;
    atomic_store(&u->queue->meter_master,master);
    int mode=master ? INPUT_STEREO : u->prefs.mode;
    float gain=master || a->dialog>=AUTO_SETUP ? 1 : capture_multiplier(c);
    for (int k=0; k<2; k++) {
        unsigned raw=atomic_exchange(&c->peak[k],0);
        if (master) raw=atomic_exchange(&u->queue->master[k],0);
        float level=raw*(gain/32768);
        a->meter[k]*=0.91f;
        if (level>a->meter[k]) a->meter[k]=level;
        if ((mode==INPUT_AUTO || mode==INPUT_STEREO || mode==INPUT_LEFT+k) && (raw>=32767 || level>=1))
            a->clip_until=SDL_GetTicks()+1200;
    }
    if (atomic_load(&c->state)!=CAP_DONE || a->work.thread) return;
    if (a->leveling && (c->frames!=c->limit || !a->device)) {
        if (a->device) ui_message(u,"Auto level cancelled");
        a->leveling=false;
        configure(u);
    } else if (c->frames) {
        sample_take(u,a->leveling ? CALIBRATE : TAKE_INPUT);
        return;
    } else ui_message(u,"Sample cancelled");
    free(c->pcm);
    c->pcm=NULL;
    atomic_store(&c->state,CAP_IDLE);
}

static void record_input(UI *u, bool leveling) {
    Capture *c=&u->queue->input;
    unsigned state=CAP_ARMED;
    if (atomic_compare_exchange_strong(&c->state,&state,CAP_STOP) || state!=CAP_IDLE) return;
    if (!leveling && !library_room(u)) return;
    if (!u->sampler.device) { ui_scan(u,0); return; }
    if (u->notes || u->recording) { ui_message(u,"Finish note take first"); return; }
    Preferences *p=&u->prefs;
    int seconds=leveling ? LEVEL_SECONDS : p->seconds;
    int16_t *pcm=malloc(4u*seconds*RATE);
    if (!pcm) { ui_message(u,"Out of memory"); return; }
    int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm;
    u->sampler.target=u->track;
    u->sampler.leveling=leveling;
    configure(u);
    capture_arm(c,pcm,seconds,leveling ? 0 : p->threshold,leveling ? 0 : p->beats,bpm*(4/meters[u->song.rhythm.meter].unit));
    u->message_until=0;
}

static int clamp(int v, int lo, int hi) { return v<lo ? lo : v>hi ? hi : v; }

static void source(UI *u, int d) {
    Sampler *a=&u->sampler;
    if (!d) { a->resample=false; ui_scan(u,0); return; }
    if (a->resample) {
        a->resample=false;
        ui_scan(u,0);
        if (a->devices>1) ui_scan(u,(d>0 ? 0 : a->devices-1)-a->index);
    } else if (!a->devices || a->index+d<0 || a->index+d>=a->devices) {
        a->resample=true;
        a->monitor=false;
        configure(u);
    } else ui_scan(u,d);
}

void ui_input_action(UI *u, int action) {
    Sampler *a=&u->sampler;
    Preferences *p=&u->prefs;
    int d=action==LEFT || action==UP ? -1 : 1;
    if (a->dialog>=AUTO_SETUP) { auto_action(u,action); return; }
    if (a->dialog) { library_action(u,action); return; }
    if (a->work.thread && (a->work.kind!=ANALYSE || action>RIGHT)) return;
    if (atomic_load(&u->queue->input.state) || u->capture) {
        if (action==EDIT || (action==AUDITION && !u->capture)) {
            if (u->capture) enqueue(u->queue,(Command){.type=CANCEL_TAPE},NULL);
            else record_input(u,false);
        }
        return;
    }
    if ((action==UP || action==DOWN) && u->held[NAV]) {
        library_open(u,(a->panel+d+PANELS)%PANELS);
        u->consumed[action]=true;
        return;
    }
    if (a->panel!=REC_PANEL) { library_action(u,action); return; }
    if (action==EDIT && u->held[NAV]) { deck_open(u); return; }
    if ((action==AUDITION && u->held[NAV]) || (action==EDIT && a->row==AUTO_SAMPLE_ROW)) {
        auto_open(u);
        return;
    }
    if (action==AUDITION || (action==EDIT && a->row==RECORD_KEY)) {
        if (a->resample) { if (ui_room(u)) ui_tape(u); }
        else record_input(u,false);
        return;
    }
    if (action<=DOWN) {
        int rows=a->resample ? 3 : INPUT_ROWS;
        a->row=(a->row+d+rows)%rows;
        return;
    }
    if (action!=LEFT && action!=RIGHT && action!=EDIT) return;
    if (a->row==DEVICE) { source(u,action==EDIT ? 0 : d); return; }
    if (a->resample) {
        if (a->row==2) u->bars=clamp(u->bars+d,1,TAPE_BARS);
        return;
    }
    switch (a->row) {
    case MONITOR:
        if (a->device) {
            a->monitor=!a->monitor;
            const char *warning=monitor_warning(a);
            ui_message(u,warning ? warning : a->monitor ? "Monitor on" : "Monitor off");
        }
        break;
    case MON_GAIN: p->gain=clamp(p->gain+5*d,0,200); break;
    case CHANNEL_MODE: p->mode=(p->mode+d+4)%4; break;
    case INPUT_GAIN: p->db=clamp(p->db+d,MIN_DB,MAX_DB); break;
    case AUTO_LEVEL: if (action==EDIT) record_input(u,true); return;
    case MIC_DUCK: p->duck=!p->duck; break;
    case START_MODE: {
        int mode=((p->beats ? 2 : p->threshold ? 1 : 0)+3+d)%3;
        p->beats=mode==2 ? meters[u->song.rhythm.meter].beats : 0;
        p->threshold=mode==1 ? 10 : 0;
        break;
    }
    case START_LEVEL: p->threshold=clamp(p->threshold+d,0,100); break;
    case COUNT_IN: p->beats=clamp(p->beats+d,0,12); break;
    case LIMIT: p->seconds=clamp(p->seconds+d,1,MAX_SECONDS); break;
    case CHANNEL: p->channel=(p->channel+d+17)%17; break;
    case QUANTISE: p->grid=(p->grid+d+3)%3; break;
    case NOTE_BARS: p->bars=clamp(p->bars+d,0,16); break;
    default: return;
    }
    configure(u);
    atomic_store(&u->midi.channel,p->channel);
    settings_save(u);
}
