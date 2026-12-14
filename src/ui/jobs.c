// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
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
    bool ok=export_wav(j->engine,j->path,&j->plan,progress,j);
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
    ui_message(u,atomic_load(&j->progress)==100 ? j->path : "Export failed");
}

void ui_export(UI *u) {
    ExportJob *j=&u->job;
    if (u->sampler.work.thread || u->notes || atomic_load(&u->queue->input.state) || u->writing || u->capture || u->recording || atomic_load(&u->queue->ready)) {
        ui_message(u,"Finish recording first"); return;
    }
    // Simple exports one complete arrangement, or scores an unarranged song.
    SceneState live;
    if (u->in_scene) {
        scene_capture(&live,&u->song);
        scene_restore(&u->song,&u->base,true,0);
    }
    int mode=u->song.output[LENGTH_MODE];
    if (u->simple) u->song.output[LENGTH_MODE]=u->song.arrangement.length ? WHOLE_SONG : SCORE;
    bool planned=export_plan(&u->song,0,&j->plan);
    u->song.output[LENGTH_MODE]=mode;
    if (u->in_scene) scene_restore(&u->song,&live,true,0);
    if (!planned) { ui_message(u,"Too long for WAV"); return; }
    if (mkdir("exports",0755) && errno!=EEXIST) { ui_message(u,"Cannot create exports"); return; }
    for (int i=1; ; i++) {
        snprintf(j->path,sizeof j->path,"exports/%04d.wav",i);
        bool unused=access(j->path,F_OK) && errno==ENOENT;
        for (int t=1; unused && j->plan.stems && t<=TRACKS; t++) {
            if (!(export_tracks(&u->song)&(1<<(t-1)))) continue;
            char stem[64];
            snprintf(stem,sizeof stem,"exports/%04d-T%d.wav",i,t);
            unused=access(stem,F_OK) && errno==ENOENT;
        }
        if (unused) break;
        if (i==9999) { ui_message(u,"No export slot"); return; }
    }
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
        used[s->phrase[i][j][k].field[INSTRUMENT]]=true;
    for (int i=INSTRUMENTS-1; i>=0; i--)
        if (!used[i] && !memcmp(&s->instrument[i],&default_instrument,sizeof default_instrument)) return i;
    return EMPTY;
}

void ui_tape(UI *u) {
    if (u->capture || !u->playing) { ui_message(u,"Play first - one tape at a time"); return; }
    if (u->sampler.work.thread || atomic_load(&u->queue->input.state) || !library_room(u)) return;
    u->sampler.fx_tape=!u->input_page;
    size_t bytes=(u->song.arrangement.length ? 24 : bar_steps(&u->song))*MAX_BEAT*u->bars;
    u->capture=malloc(bytes>WAV_LIMIT ? WAV_LIMIT : bytes);
    if (!u->capture) { ui_message(u,"Out of memory"); return; }
    enqueue(u->queue,(Command){.type=ARM,.length=u->bars,.sample.pcm=u->capture},NULL);
    ui_message(u,"Tape armed for next bar");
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
    if (u->transfer.thread) transfer_toggle(u);
    if (atomic_exchange(&u->transfer.imported,false)) free(u->transfer.sample.pcm);
    atomic_store(&u->queue->stopped,1);
    ui_receive(u);
    ui_restore_base(u);
    sample_finish(u);
    ui_record_finish(u);
    sample_finish(u);
    if (u->job.pending) finish_export(u);
    history_free(&u->history);
    free(u->deck.audio.pool);
    u->deck.audio.pool=NULL;
    free(u->capture);
    u->capture=NULL;
}

void transfer_toggle(UI *u) {
    Transfer *t=&u->transfer;
    if (t->thread) {
        bool on=atomic_exchange(&t->running,false);
        SDL_WaitThread(t->thread,NULL);
        t->thread=NULL;
        atomic_store(&t->notice,false);
        strcpy(t->last,on ? "STOPPED" : "SERVER STOPPED / IDLE");
    } else if (transfer_bind(t)) {
        atomic_store(&t->playing,u->playing);
        t->thread=SDL_CreateThread(transfer_serve,"transfer",t);
        if (!t->thread) {
            close(t->listener);
            atomic_store(&t->running,false);
            strcpy(t->last,"CANNOT START WORKER");
        }
    }
}
