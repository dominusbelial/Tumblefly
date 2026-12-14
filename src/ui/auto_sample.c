// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <stdio.h>
#include <string.h>

static int bound(int x, int lo, int hi) { return x<lo ? lo : x>hi ? hi : x; }

static bool midi(void *context, int cmd, int note, int velocity) {
    UI *u=context;
    return midi_sample(&u->midi,cmd,note,velocity);
}

// Read the capture clock, not the UI frame counter. A stalled callback,
// unplugged MIDI port or overrun must terminate even during a long note.
static bool read_input(void *context, int16_t *pcm, int frames) {
    UI *u=context;
    AutoSampler *a=&u->automatic;
    InputStream *s=&a->stream;
    unsigned tail=atomic_load(&s->tail);
    for (int wait=0; ; wait++) {
        if (wait>=500 || atomic_load(&s->overflow) || atomic_load(&u->midi.sampling.lost) ||
            atomic_load(&a->job.cancel)) return false;
        if (atomic_load(&s->head)-tail>=(unsigned)frames) break;
        SDL_Delay(1);
    }
    for (int i=0; i<frames; i++) for (int k=0; k<2; k++)
        pcm[2*i+k]=s->pcm[2*((tail+i)%STREAM_FRAMES)+k];
    atomic_store(&s->tail,tail+frames);
    return true;
}

static int worker(void *data) {
    auto_sample(data);
    return 0;
}

static void stream(UI *u, InputStream *s) {
    SDL_AudioDeviceID id=u->sampler.device;
    if (id) SDL_LockAudioDevice(id);
    u->queue->input.stream=s;
    if (id) SDL_UnlockAudioDevice(id);
}

static void suggest(UI *u) {
    char *name=u->automatic.job.plan.name;
    for (int i=1; i<=MAP_LIMIT+1; i++) {
        snprintf(name,MAP_NAME+1,"KEYS %d",i);
        if (map_find(u->bank,name)==EMPTY) break;
    }
}

void auto_jobs(UI *u) {
    AutoSampler *a=&u->automatic;
    AutoJob *j=&a->job;
    if (!a->thread) return;
    if (u->quit) atomic_store(&j->cancel,1);
    else {
        if (!u->sampler.device) atomic_store(&a->stream.overflow,1);
        if (!atomic_load(&j->done) || !ui_room(u)) return;
    }
    SDL_WaitThread(a->thread,NULL);
    a->thread=NULL;
    stream(u,NULL);
    u->sampler.dialog=AUTO_SETUP;
    if (!j->result) { ui_message(u,j->error); return; }
    KeyMap *m=j->result;
    j->result=NULL;
    u->bank->map[u->bank->maps++]=m;
    u->bank->bytes+=m->bytes;
    if (!u->quit) enqueue(u->queue,(Command){.type=INSTALL_MAP,.map=m},NULL);
    snprintf(u->message,sizeof u->message,"Saved %s - Preset / Instruments",m->name);
    u->message_until=SDL_GetTicks()+6000;
    suggest(u);
}

static void start(UI *u) {
    AutoSampler *a=&u->automatic;
    Sampler *s=&u->sampler;
    AutoJob *j=&a->job;
    if (u->playing || u->recording || u->notes || u->writing || u->capture ||
        atomic_load(&u->queue->input.state) || s->work.thread) {
        ui_message(u,"Stop playback and recording first");
        return;
    }
    if (!s->device) { ui_message(u,"Choose an audio input"); return; }
    if (!*a->port || !u->midi.writer) { ui_message(u,"Choose a MIDI output"); return; }
    if (u->bank->maps>=MAP_LIMIT) { ui_message(u,"Instrument bank full"); return; }
    if (map_find(u->bank,j->plan.name)!=EMPTY) { ui_message(u,"Instrument name already used"); return; }
    s->monitor=false;
    atomic_store(&u->queue->input.gain,0);
    strcpy(u->midi.sampling.id,a->port);
    u->midi.sampling.channel=a->channel-1;
    *j=(AutoJob){.plan=j->plan,.available=MAP_BYTES-u->bank->bytes,.context=u,.midi=midi,.read=read_input};
    atomic_store(&a->stream.head,0);
    atomic_store(&a->stream.tail,0);
    atomic_store(&a->stream.overflow,0);
    stream(u,&a->stream);
    a->thread=SDL_CreateThread(worker,"auto-sample",j);
    if (!a->thread) {
        stream(u,NULL);
        ui_message(u,"Cannot start sampler");
        return;
    }
    s->dialog=AUTO_RUN;
}

// Prefer the ALSA card ID (e.g. Piano.0 -> Roland Digital Piano, USB
// Audio). SDL lists USB before the built-in codec when names differ.
static int match(const char *name, const char *id) {
    int n=strcspn(id,".");
    if (n>=3) for (const char *p=name; *p; p++)
        if (!SDL_strncasecmp(p,id,n)) return 2;
    return !capture_builtin(name);
}

static void choose_input(UI *u, const char *name) {
    Sampler *s=&u->sampler;
    char names[16][256];
    if (!s->device) ui_scan(u,0);
    int count=capture_devices(names,16);
    for (int i=0; i<count; i++) if (!strcmp(names[i],name)) {
        int from=0;
        for (int k=0; k<count; k++) if (!strcmp(names[k],s->name)) from=k;
        if (!s->device || i!=from) ui_scan(u,i-from+count);
        if (s->device && !strcmp(s->name,name)) return;
    }
    ui_message(u,"Input unavailable - choose again");
}

static void pair_input(UI *u, bool ports) {
    AutoSampler *a=&u->automatic;
    char names[16][256];
    int n=capture_devices(names,16), best=-1, score=0;
    if (ports && u->ports.count) strcpy(a->port,u->ports.port[0].id);
    for (int k=0; k<(ports ? u->ports.count : 1); k++) {
        const char *id=ports ? u->ports.port[k].id : a->port;
        for (int i=0; i<n; i++) if (match(names[i],id)>score) {
            score=match(names[i],id);
            best=i;
            if (ports) strcpy(a->port,id);
        }
    }
    if (best>=0) choose_input(u,names[best]);
}

void auto_open(UI *u) {
    AutoSampler *a=&u->automatic;
    if (!a->channel) {
        a->channel=1;
        a->job.plan=(AutoPlan){.low=21,.high=108,.step=3,.layers=1,.hold=30,.tail=15};
        suggest(u);
    }
    u->sampler.dialog=AUTO_SETUP;
    u->sampler.clip_until=0;
    u->sampler.resample=false;
    u->sampler.monitor=false;
    atomic_store(&u->queue->input.gain,0);
    u->message_until=0;
    if (!*a->port) pair_input(u,true);
}

static void open_list(UI *u) {
    AutoSampler *a=&u->automatic;
    a->pick=0;
    if (a->row==AS_PORT || a->row==AS_INPUT) {
        atomic_store(&u->midi.rescan,1);
        if (a->row==AS_PORT) {
            a->count=u->ports.count;
            for (int i=0; i<a->count; i++) strcpy(a->list[i],u->ports.port[i].id);
        } else a->count=capture_devices(a->list,16);
        if (!a->count) { ui_message(u,"No devices - connect and retry"); return; }
        for (int i=0; i<a->count; i++)
            if (!strcmp(a->list[i],a->row==AS_PORT ? a->port : u->sampler.name)) a->pick=i;
    } else if (a->row==AS_CHANNEL) {
        a->count=16;
        a->pick=a->channel-1;
    } else {
        a->count=128;
        a->pick=a->row==AS_LOW ? a->job.plan.low : a->job.plan.high;
    }
    u->sampler.dialog=AUTO_LIST;
}

static void set_key(AutoPlan *p, int row, int key) {
    if (row==AS_LOW) p->low=bound(key,0,p->high);
    else p->high=bound(key,p->low,127);
}

void auto_action(UI *u, int action) {
    AutoSampler *a=&u->automatic;
    Sampler *s=&u->sampler;
    AutoPlan *p=&a->job.plan;
    int d=action==LEFT || action==UP ? -1 : 1;
    if (s->dialog==AUTO_RUN) {
        if (action==CLEAR) atomic_store(&a->job.cancel,1);
        return;
    }
    if (action==CLEAR) {
        s->dialog=s->dialog==AUTO_SETUP ? DIALOG_NONE : AUTO_SETUP;
        u->message_until=0;
        return;
    }
    if (s->dialog==AUTO_NAME) {
        if (name_action(s,action)) {
            if (!map_name(s->draft)) { ui_message(u,"Enter a name without edge spaces"); return; }
            strcpy(p->name,s->draft);
            s->dialog=AUTO_SETUP;
        }
        return;
    }
    if (s->dialog==AUTO_HELP) {
        if (action==EDIT || action==HELP) s->dialog=AUTO_SETUP;
        return;
    }
    if (s->dialog==AUTO_LIST) {
        if (action<=RIGHT) {
            int jump=action<=DOWN || a->count<=6 ? 1 : a->count==128 ? 12 : 6;
            a->pick=(a->pick+a->count+jump*d)%a->count;
        } else if (action==EDIT) {
            if (a->row==AS_PORT) {
                strcpy(a->port,a->list[a->pick]);
                pair_input(u,false);
            } else if (a->row==AS_INPUT) choose_input(u,a->list[a->pick]);
            else if (a->row==AS_CHANNEL) a->channel=a->pick+1;
            else set_key(p,a->row,a->pick);
            s->dialog=AUTO_SETUP;
        }
        return;
    }
    u->message_until=0;
    if (action==HELP) { s->dialog=AUTO_HELP; return; }
    if (action==START || (action==EDIT && a->row==AS_GO)) { start(u); return; }
    if (action<=DOWN) { a->row=(a->row+d+AS_ROWS)%AS_ROWS; return; }
    if (action>EDIT) return;
    if (a->row<=AS_INPUT || (a->row<=AS_HIGH && action==EDIT)) { open_list(u); return; }
    switch (a->row) {
    case AS_CHANNEL: a->channel=1+(a->channel-1+d+16)%16; break;
    case AS_LOW: case AS_HIGH: set_key(p,a->row,(a->row==AS_LOW ? p->low : p->high)+d); break;
    case AS_STEP: {
        int steps[]={3,4,6}, i=p->step==3 ? 0 : p->step==4 ? 1 : 2;
        p->step=steps[(i+3+d)%3];
        break;
    }
    case AS_LAYERS: p->layers=1+(p->layers-1+d+3)%3; break;
    case AS_HOLD: p->hold=bound(p->hold+d,5,100); break;
    case AS_TAIL: p->tail=bound(p->tail+d,0,50); break;
    case AS_LOOP: p->loop=!p->loop; break;
    case AS_NAME:
        if (action==EDIT) {
            s->key=0;
            strcpy(s->draft,p->name);
            s->dialog=AUTO_NAME;
        }
        break;
    }
}
