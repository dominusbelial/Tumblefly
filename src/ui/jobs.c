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
    if (u->notes || atomic_load(&u->queue->input.state) || u->writing || u->capture || u->recording || atomic_load(&u->queue->ready)) {
        ui_message(u,"Finish recording first"); return;
    }
    // Simple always scores to time. Preserve the Advanced length selection.
    int mode=u->song.output[LENGTH_MODE];
    if (u->simple) u->song.output[LENGTH_MODE]=SCORE;
    bool planned=export_plan(&u->song,0,&j->plan);
    u->song.output[LENGTH_MODE]=mode;
    if (!planned) { ui_message(u,"Too long for WAV"); return; }
    if (mkdir("exports",0755) && errno!=EEXIST) { ui_message(u,"Cannot create exports"); return; }
    for (int i=1; ; i++) {
        snprintf(j->path,sizeof j->path,"exports/%04d.wav",i);
        bool unused=access(j->path,F_OK) && errno==ENOENT;
        for (int t=1; unused && j->plan.stems && t<=TRACKS; t++) {
            if (!track_enabled(&u->song,t-1)) continue;
            char stem[64];
            snprintf(stem,sizeof stem,"exports/%04d-T%d.wav",i,t);
            unused=access(stem,F_OK) && errno==ENOENT;
        }
        if (unused) break;
        if (i==9999) { ui_message(u,"No export slot"); return; }
    }
    j->engine=malloc(sizeof *j->engine);
    if (!j->engine) { ui_message(u,"Out of memory"); return; }
    engine_init(j->engine,&u->song,u->bank);
    atomic_store(&j->progress,0);
    atomic_store(&u->queue->stopped,0);
    enqueue(u->queue,(Command){.type=EXPORT_STOP},NULL);
    u->playing=u->looping=false;
    u->mute=u->solo=0;
    atomic_store(&u->queue->controls,0);
    u->preview_track=EMPTY;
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

static void install(UI *u, Tape t) {
    int patch=free_patch(&u->song), slot=0;
    char path[64], label[64];
    bool used[SAMPLES]={0};
    for (int i=0; i<INSTRUMENTS; i++) {
        const int *p=u->song.instrument[i].param;
        if (p[TYPE]==SAMPLE) used[p[SLOT]]=true;
    }
    for (; slot<SAMPLES; slot++) {
        if (used[slot]) continue;
        snprintf(path,sizeof path,"samples/%02X.wav",slot);
        if (!u->bank->slot[slot].pcm && access(path,F_OK) && errno==ENOENT) break;
    }
    Sample sample={RATE,2,t.frames,t.pcm};
    if (!t.frames) ui_message(u,"Tape cancelled");
    else if (patch==EMPTY || slot==SAMPLES) ui_message(u,"No free sample or patch");
    else if (!sample_save(&sample,path)) ui_message(u,"Cannot write tape");
    else {
        u->bank->slot[slot]=sample;
        int *p=u->song.instrument[patch].param;
        p[TYPE]=SAMPLE; p[SLOT]=slot; p[ATTACK]=p[DECAY]=0; p[SUSTAIN]=100;
        enqueue(u->queue,(Command){.type=INSTALL,.instrument=slot,.sample=sample},NULL);
        enqueue(u->queue,(Command){.type=SYNC},&u->song);
        u->last_patch=patch;
        u->last_slot=slot;
        snprintf(label,sizeof label,"Tape %02X.wav  patch %02X  Select + X to hear",slot,patch);
        ui_message(u,u->simple ? "Tape saved" : label);
        u->capture=NULL;
        return;
    }
    free(u->capture);
    u->capture=NULL;
}

void ui_tape(UI *u) {
    if (u->capture || !u->playing) { ui_message(u,"Play first - one tape at a time"); return; }
    u->capture=malloc(4u*MAX_BEAT*u->bars*2*sizeof(int16_t));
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
        if (q->pass.count) {
            u->song.automation=q->pass;
            enqueue(q,(Command){.type=SYNC},&u->song);
            ui_message(u,q->pass.count==MOVES ? "FX take full" : "FX take saved in song");
        }
        atomic_store(&q->pass_ready,0);
    }
    if (atomic_load(&q->tape_ready) && (u->quit || ui_room(u))) {
        install(u,q->tape);
        atomic_store(&q->tape_ready,0);
    }
}

// Called only after closing the audio device. Join before freeing the bank.
void ui_finish(UI *u) {
    u->quit=true;
    atomic_store(&u->queue->stopped,1);
    ui_receive(u);
    ui_record_finish(u);
    if (u->job.pending) finish_export(u);
    free(u->capture);
    u->capture=NULL;
}
