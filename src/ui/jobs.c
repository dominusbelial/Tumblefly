// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <arpa/inet.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static void progress(void *data, int percent) {
    ExportJob *j=data;
    if (percent<100) atomic_store(&j->progress,percent);
}

static int worker(void *data) {
    ExportJob *j=data;
    bool ok=j->usb ? usb_write(j->engine,"exports",&j->set,progress,j,&j->cancel) :
                    export_wav(j->engine,j->path,&j->plan,progress,j);
    atomic_store(&j->progress,ok ? 100 : -1);
    return !ok;
}

static void finish_export(UI *u) {
    ExportJob *j=&u->job;
    if (j->thread) {
        SDL_WaitThread(j->thread,NULL);
        j->thread=NULL;
    }
    free(j->engine);
    j->engine=NULL;
    j->pending=false;
    ui_message(u,atomic_load(&j->progress)==100 ? j->path :
               atomic_load(&j->cancel) ? "Export cancelled" : "Export failed");
    if (j->usb && !u->quit) export_preview(u);
}

// Both the preview and the worker must start with the pre-scene mix.
bool export_preview(UI *u) {
    ExportJob *j=&u->job;
    SceneState live;
    if (u->in_scene) {
        scene_capture(&live,&u->song);
        scene_restore(&u->song,&u->base,true,0);
    }
    bool planned;
    if (j->usb) {
        j->preview=0;
        j->set=(UsbSet){0};
        j->error=mkdir("exports",0755) && errno!=EEXIST ? "Export media unavailable" :
            usb_prepare(&u->song,u->bank,&j->request,"exports",&j->set);
        planned=!j->error;
    } else planned=export_plan(&u->song,0,&j->plan);
    if (u->in_scene) scene_restore(&u->song,&live,true,0);
    return planned;
}

static bool standard_path(UI *u) {
    ExportJob *j=&u->job;
    if (!export_preview(u)) { ui_message(u,"Too long for WAV"); return false; }
    if (mkdir("exports",0755) && errno!=EEXIST) { ui_message(u,"Cannot create exports"); return false; }
    for (int i=1; ; i++) {
        snprintf(j->path,sizeof j->path,"exports/%04d.wav",i);
        bool unused=access(j->path,F_OK) && errno==ENOENT;
        for (int t=1; unused && j->plan.stems && t<=TRACKS; t++) {
            if (!(export_tracks(&u->song)&(1<<(t-1)))) continue;
            char stem[64];
            snprintf(stem,sizeof stem,"exports/%04d-T%d.wav",i,t);
            unused=access(stem,F_OK) && errno==ENOENT;
        }
        if (unused) return true;
        if (i==9999) { ui_message(u,"No export slot"); return false; }
    }
}

void ui_export(UI *u) {
    ExportJob *j=&u->job;
    if (u->sampler.work.thread || u->notes || atomic_load(&u->queue->input.state) || u->writing || u->capture || u->recording || atomic_load(&u->queue->ready)) {
        ui_message(u,"Finish recording first"); return;
    }
    if (j->usb) {
        UsbSet prior=j->set;
        export_preview(u);
        if (j->error) { ui_message(u,j->error); return; }
        if (strcmp(prior.leaf,j->set.leaf) || prior.mask!=j->set.mask || prior.bytes!=j->set.bytes) {
            ui_message(u,"Plan changed - review first");
            return;
        }
        j->plan=j->set.plan;
        snprintf(j->path,sizeof j->path,"exports/%s",j->set.leaf);
    } else if (!standard_path(u)) return;
    atomic_store(&j->cancel,false);
    j->engine=malloc(sizeof *j->engine);
    if (!j->engine) { ui_message(u,"Out of memory"); return; }
    ui_restore_base(u);
    engine_init(j->engine,&u->song,u->bank);
    atomic_store(&j->progress,0);
    atomic_store(&u->queue->stopped,0);
    enqueue(u->queue,(Command){.type=EXPORT_STOP},NULL);
    stick_reset(u);
    u->playing=u->looping=false;
    u->mute=u->solo=0;
    atomic_store(&u->queue->controls,0);
    u->preview_track=EMPTY;
    ui_select_scene(u);
    j->pending=true;
    if (j->plan.score) printf("Score: %d BPM, %d bars, %.6f s tail\n",j->plan.bpm,j->plan.bars,
        j->plan.frames/(double)j->plan.rate-j->plan.music/(double)RATE);
}

int free_patch(const Song *s) {
    bool used[INSTRUMENTS]={0};
    for (int t=0; t<TRACKS; t++) used[s->source[t].param[PATCH_ID]]=true;
    for (int t=0; t<TRACKS; t++) for (int i=0; i<s->pad_count[t]; i++) used[s->pads[t][i]]=true;
    for (int i=0; i<PHRASES; i++) for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++)
        used[s->phrase[i][j][k].instrument]=true;
    for (int i=INSTRUMENTS-1; i>=0; i--)
        if (!used[i] && !memcmp(&s->instrument[i],&default_instrument,sizeof default_instrument)) return i;
    return EMPTY;
}

void ui_tape(UI *u) {
    if (u->capture || !u->playing) { ui_message(u,"Play first - one tape at a time"); return; }
    if (u->sampler.work.thread || atomic_load(&u->queue->input.state) || !library_room(u)) return;
    u->sampler.fx_tape=u->screen!=SAMPLE_PAGE;
    size_t bytes=(u->song.arrangement.length ? 24 : bar_steps(&u->song))*MAX_BEAT*u->bars;
    u->capture=malloc(bytes>WAV_LIMIT ? WAV_LIMIT : bytes);
    if (!u->capture) { ui_message(u,"Out of memory"); return; }
    enqueue(u->queue,(Command){.type=ARM,.length=u->bars,.sample.pcm=u->capture},NULL);
    ui_message(u,"Tape armed for next bar");
}

// The worker owns the listener, clients and session table. Join before
// changing the URL or PIN that it reads. Leave completed imports queued.
static void close_server(Transfer *t) {
    if (t->thread) {
        atomic_store(&t->running,false);
        SDL_WaitThread(t->thread,NULL);
        t->thread=NULL;
    }
    atomic_store(&t->notice,0);
    t->rebinding=t->waiting=false;
    t->listener=-1;
    t->url[0]=0;
    memset(t->qr,0,sizeof t->qr);
}

// Only this short-lived job scans processes, contacts wpa_supplicant or
// waits between signals. It owns the DHCP state until completion.
static int probe_wifi(void *data) {
    Dhcp *d=data;
    d->message=dhcp_check(d);
    atomic_store(&d->done,true);
    return 0;
}

static void request_stop(Transfer *t) {
    t->stopping=true;
    t->waiting=t->rebinding=t->renewing=t->x_pending=false;
    atomic_store(&t->dhcp.cancel,true);
    atomic_store(&t->running,false);
}

static void finish_stop(Transfer *t) {
    Dhcp *d=&t->dhcp;
    close_server(t);
    if (t->probe) SDL_WaitThread(t->probe,NULL);
    t->probe=NULL;
    d->lease=(Lease){0};
    d->awaiting=t->stopping=false; // retain the 30 s limit across toggles
}

static void check_wifi(UI *u, uint32_t ip) {
    Transfer *t=&u->transfer;
    Dhcp *d=&t->dhcp;
    if (t->probe) return;
    if (dhcp_supported(d)) {
        d->request=(DhcpRequest){.now=t->checked,.ip=ip,.manual=t->renewing};
        strcpy(d->request.iface,t->iface);
        atomic_store(&d->done,false);
        atomic_store(&d->cancel,false);
        t->probe=SDL_CreateThread(probe_wifi,"wifi",d);
    }
    if (!t->probe && t->renewing) ui_message(u,DHCP_UNAVAILABLE);
    t->renewing=false;
}

enum { ADDRESS_START, ADDRESS_POLL, ADDRESS_MANUAL };

static void check_address(UI *u, int reason) {
    Transfer *t=&u->transfer;
    if (t->rebinding || t->stopping) return;
    t->checked=SDL_GetTicks();
    uint32_t ip;
    if (!transfer_address(t,&ip)) {
        if (!t->thread) strcpy(t->last,"CANNOT CHECK NETWORK");
        if (reason==ADDRESS_MANUAL) ui_message(u,t->renewing ? DHCP_UNAVAILABLE : "CANNOT CHECK NETWORK");
        t->renewing=false;
        return;
    }
    char host[INET_ADDRSTRLEN], message[48];
    inet_ntop(AF_INET,&ip,host,sizeof host);
    if (!t->thread && !t->waiting) {
        // X while off checks connectivity without starting a server.
        snprintf(message,sizeof message,"ADDRESS %s",host);
        ui_message(u,ip ? message : "NO NETWORK");
        return;
    }
    if (ip==t->ip && t->thread) {
        if (reason==ADDRESS_MANUAL && !t->renewing) ui_message(u,"ADDRESS UNCHANGED");
        check_wifi(u,ip);
        return;
    }
    bool changed=ip!=t->ip;
    if (changed) {
        if (t->thread) {
            // The listener may be polling or writing to the card. Reap it
            // on a later frame, then take a fresh address snapshot.
            t->rebinding=t->waiting=true;
            strcpy(t->last,"CHECKING ADDRESS");
            atomic_store(&t->running,false);
            return;
        }
        t->ip=ip;
        t->failures=0;
        t->locked=0;
        t->waiting=true;
    }
    if (transfer_now(t)-t->activity>=TRANSFER_IDLE) {
        request_stop(t);
        strcpy(t->last,"SERVER STOPPED / IDLE");
        return;
    }
    bool manual=t->renewing;
    check_wifi(u,ip);
    if (!ip) {
        strcpy(t->last,"NO NETWORK - WAITING");
        if (changed && !manual && !t->open) ui_message(u,t->last);
        else if (changed && !manual) u->message_until=0;
        return;
    }
    if (!transfer_bind(t,ip)) {
        if (changed || reason==ADDRESS_MANUAL) ui_message(u,t->last);
        return;
    }
    atomic_store(&t->playing,u->playing || u->writer || u->live.loop.state);
    t->thread=SDL_CreateThread(transfer_serve,"transfer",t);
    if (!t->thread) {
        close(t->listener);
        atomic_store(&t->running,false);
        request_stop(t);
        strcpy(t->last,"CANNOT START WORKER");
        return;
    }
    t->waiting=false;
    if (reason!=ADDRESS_START) {
        snprintf(message,sizeof message,"NEW ADDRESS %s",host);
        ui_message(u,message);
    }
}

void transfer_refresh(UI *u, bool renew) {
    Transfer *t=&u->transfer;
    if (renew && !t->waiting && !atomic_load(&t->running)) {
        ui_message(u,"START TRANSFER TO RENEW");
        return;
    }
    t->renewing|=renew;
    check_address(u,ADDRESS_MANUAL);
}

void transfer_toggle(UI *u) {
    Transfer *t=&u->transfer;
    u->message_until=0;
    if (t->stopping) {
        t->waiting=!t->waiting; // rapid stop / start, wait for old workers
        strcpy(t->last,t->waiting ? "CHECKING ADDRESS" : "STOPPED");
    } else if (t->thread || t->waiting) {
        request_stop(t);
        strcpy(t->last,"STOPPED");
    } else {
        t->waiting=true;
        t->activity=transfer_now(t);
        check_address(u,ADDRESS_START);
    }
}

static void transfer_poll(UI *u) {
    Transfer *t=&u->transfer;
    if (t->stopping) {
        if ((t->thread && !atomic_load(&t->finished)) ||
            (t->probe && !atomic_load(&t->dhcp.done))) return;
        bool restart=t->waiting;
        finish_stop(t);
        if (restart) transfer_toggle(u);
        return;
    }
    if (!t->thread && !t->waiting) return;
    if (t->probe && atomic_load(&t->dhcp.done)) {
        SDL_WaitThread(t->probe,NULL);
        t->probe=NULL;
        if (t->dhcp.message) ui_message(u,t->dhcp.message);
    }
    if (t->rebinding) {
        if (!atomic_load(&t->finished)) return;
        close_server(t);
        t->waiting=true;
        check_address(u,ADDRESS_POLL);
        return;
    }
    bool due=SDL_GetTicks()-t->checked>=2000;
    if ((t->thread && !atomic_load(&t->running)) ||
        (t->waiting && due && transfer_now(t)-t->activity>=TRANSFER_IDLE)) {
        request_stop(t);
        strcpy(t->last,"SERVER STOPPED / IDLE");
        return;
    }
    if (due || (t->renewing && !t->probe)) check_address(u,ADDRESS_POLL);
}

void ui_jobs(UI *u) {
    Queue *q=u->queue;
    ExportJob *j=&u->job;
    if (j->pending && !j->thread && atomic_load(&q->stopped)) {
        j->thread=SDL_CreateThread(worker,"wav",j);
        if (!j->thread) finish_export(u);
    }
    int progress=atomic_load(&j->progress);
    if (j->thread && (progress<0 || progress==100)) finish_export(u);
    if (atomic_load(&q->pass_ready) && (u->quit || ui_room(u))) {
        u->writing=false;
        bool full=q->pass.count==MOVES;
        for (int t=0; t<TRACKS; t++) if (q->pass.lane[t].count==MOVES) full=true;
        if (q->pass.count || u->sticks.take) {
            u->sticks.point=0;
            u->song.automation=q->pass;
            ui_sync_named(u,u->sticks.take ? "STICK TAKE" : "FX TAKE");
            ui_message(u,full ? "FX take full" : "FX take saved in song");
        }
        u->sticks.take=0;
        atomic_store(&q->pass_ready,0);
    }
    sample_jobs(u);
    transfer_poll(u);
    transfer_jobs(u);
    if (!u->sampler.work.thread && atomic_load(&q->tape_ready) && (u->quit || ui_room(u))) {
        if (q->tape.frames) sample_take(u,TAKE_TAPE);
        else { free(u->capture); u->capture=NULL; ui_message(u,"Tape cancelled"); }
        atomic_store(&q->tape_ready,0);
    }
}

// Called only after closing the audio device. Join before freeing the bank.
void ui_finish(UI *u) {
    u->quit=true;
    request_stop(&u->transfer);
    finish_stop(&u->transfer);
    if (atomic_exchange(&u->transfer.imported,false)) free(u->transfer.sample.pcm);
    atomic_store(&u->queue->stopped,1);
    ui_receive(u);
    ui_restore_base(u);
    sample_finish(u);
    ui_record_finish(u);
    sample_finish(u);
    if (u->job.pending) finish_export(u);
    free(u->vary.origin);
    free(u->vary.candidate);
    history_free(&u->history);
    free(u->deck.audio.pool);
    u->deck.audio.pool=NULL;
    free(u->capture);
    u->capture=NULL;
}
