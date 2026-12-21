// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void settings_load(UI *u) {
    Preferences *p=&u->prefs;
    *p=(Preferences){.captions=1,.gain=75,.grid=1,.seconds=10,.bars=4,.preview=1,.duck=1,.click={.level=CLICK_DEFAULT}};
    u->sampler=(Sampler){.slot=EMPTY,.undo=EMPTY,.position=40,.size=80,.density=80};
    FILE *f=fopen("settings.cfg","r");
    if (!f) return;
    char line[320];
    int delays=0;
    while (fgets(line,sizeof line,f)) {
        line[strcspn(line,"\r\n")]=0;
        if (!strncmp(line,"hw_compressor ",14)) p->hw_compressor_device=!strcmp(line+14,"device");
        if (!strncmp(line,"ui_scale ",9))
            for (int i=0; i<UI_SCALES; i++) if (!strcmp(line+9,scale_label[i])) p->ui_scale=i;
        if (!strncmp(line,"device ",7) && strlen(line+7)<sizeof p->device) strcpy(p->device,line+7);
        char id[MIDI_ID], value[12];
        if (delays<MIDI_PORTS && sscanf(line,"midi_delay %31[a-zA-Z0-9_.-] %11s",id,value)==2) {
            char *end;
            long ms=strtol(value,&end,10);
            if (!*end && ms>=-MIDI_LEAD && ms<=MIDI_MAX_DELAY) {
                MidiDelay *delay=u->midi.delay+delays++;
                strcpy(delay->id,id);
                delay->ms=ms;
            }
        }
        struct { const char *key; int *value, lo, hi; } fields[]={
            {"captions",&p->captions,0,1},{"view_mode",&p->view_mode,0,VIEW_MODES-1},
            {"steer",&p->steer,0,1},{"preview",&p->preview,0,1},{"gain",&p->gain,0,200},{"channel",&p->channel,0,16},{"quantise",&p->grid,0,2},
            {"input_mode",&p->mode,INPUT_AUTO,INPUT_STEREO},{"input_db",&p->db,MIN_DB,MAX_DB},
            {"loop_offset",&p->latency,0,500},{"loop_cycle",&p->mapping[0],0,256},
            {"loop_stop",&p->mapping[1],0,256},
            {"mic_duck",&p->duck,0,1},
            {"click_level",&p->click.level,0,100},{"click_sound",&p->click.sound,0,CLICK_SOUNDS-1},
            {"count_bars",&p->click.bars,0,2},{"practice_click",&p->click.practice,0,1},
            {"record_click",&p->click.record,0,1},
            {"count",&p->beats,0,12},{"threshold",&p->threshold,0,100},
            {"seconds",&p->seconds,1,MAX_SECONDS},{"bars",&p->bars,0,16}
        };
        for (unsigned i=0; i<SDL_arraysize(fields); i++) {
            size_t n=strlen(fields[i].key);
            if (strncmp(line,fields[i].key,n) || line[n]!=' ') continue;
            char *end;
            long v=strtol(line+n+1,&end,10);
            if (!*end && end!=line+n+1 && v>=fields[i].lo && v<=fields[i].hi) *fields[i].value=v;
        }
    }
    fclose(f);
}

void settings_save(UI *u) {
    Preferences *p=&u->prefs;
    FILE *f=fopen("settings.cfg.tmp","w");
    if (f) {
        bool ok=fprintf(f,"device %s\ngain %d\nchannel %d\nquantise %d\ncount %d\n"
                          "threshold %d\nseconds %d\nbars %d\npreview %d\n"
                          "input_mode %d\ninput_db %d\nmic_duck %d\n",
                          p->device,p->gain,p->channel,p->grid,p->beats,p->threshold,p->seconds,p->bars,p->preview,
                          p->mode,p->db,p->duck)>0;
        if (fprintf(f,"loop_offset %d\nloop_cycle %d\nloop_stop %d\n",p->latency,p->mapping[0],p->mapping[1])<0) ok=false;
        ClickSettings *c=&p->click;
        if (fprintf(f,"click_level %d\nclick_sound %d\ncount_bars %d\npractice_click %d\nrecord_click %d\n",
                    c->level,c->sound,c->bars,c->practice,c->record)<0) ok=false;
        if (!p->captions && fprintf(f,"captions 0\n")<0) ok=false;
        if (p->view_mode && fprintf(f,"view_mode %d\n",p->view_mode)<0) ok=false;
        if (p->steer && fprintf(f,"steer 1\n")<0) ok=false;
        if (fprintf(f,"hw_compressor %s\n",p->hw_compressor_device ? "device" : "off")<0) ok=false;
        if (fprintf(f,"ui_scale %s\n",scale_label[p->ui_scale])<0) ok=false;
        for (int i=0; i<MIDI_PORTS; i++) {
            MidiDelay *a=u->midi.delay+i;
            if (a->ms && fprintf(f,"midi_delay %s %d\n",a->id,a->ms)<0) ok=false;
        }
        if (!fclose(f) && ok && !rename("settings.cfg.tmp","settings.cfg")) return;
        remove("settings.cfg.tmp");
    }
    ui_message(u,"Cannot save settings");
}

int midi_delay(const UI *u) {
    const char *id=u->song.midi[u->track].device;
    for (int i=0; i<MIDI_PORTS; i++)
        if (!strcmp(id,u->midi.delay[i].id)) return u->midi.delay[i].ms;
    return 0;
}

void midi_adjust(UI *u, int delta) {
    const char *id=u->song.midi[u->track].device;
    if (!*id) return;
    MidiDevice *d=&u->midi;
    int slot=EMPTY;
    for (int i=0; i<MIDI_PORTS; i++) {
        if (!strcmp(id,d->delay[i].id)) { slot=i; break; }
        if (!d->delay[i].ms) slot=i;
    }
    if (slot==EMPTY) return;
    int value=midi_delay(u)+delta;
    if (value< -MIDI_LEAD || value>MIDI_MAX_DELAY) return;
    if (d->lock) SDL_LockMutex(d->lock);
    strcpy(d->delay[slot].id,id);
    d->delay[slot].ms=value;
    if (d->lock) SDL_UnlockMutex(d->lock);
    atomic_store(&d->rescan,1);
    settings_save(u);
}

static int write_jam(void *data) {
    Jam *j=data;
    while (atomic_load(&j->enabled)) {
        if (!jam_drain(j)) break;
        SDL_Delay(4);
    }
    while (atomic_load(&j->copying)) SDL_Delay(1);
    return !jam_end(j);
}

void ui_jam(UI *u) {
    Jam *j=&u->queue->jam;
    if (u->writer) {
        atomic_store(&j->enabled,0);
        int error;
        SDL_WaitThread(u->writer,&error);
        u->writer=NULL;
        if (!error && j->counted && !j->frames) { ui_message(u,"Count-in cancelled"); return; }
        char message[96];
        snprintf(message,sizeof message,"%s  %u drops",error ? "REC write error - check exports" :
                 j->path,atomic_load(&j->drops));
        printf("%s  frames=%llu\n",message,(unsigned long long)j->frames);
        ui_message(u,message);
    } else if (u->prefs.click.bars && (u->notes || u->writing || u->recording || u->capture ||
               atomic_load(&u->queue->input.state))) {
        ui_message(u,"Finish recording first");
    } else if (u->prefs.click.bars && !ui_room(u)) return;
    else if (jam_prepare(j,u->prefs.click.bars!=0)) {
        u->writer=SDL_CreateThread(write_jam,"jam",j);
        if (!u->writer) {
            atomic_store(&j->enabled,0);
            write_jam(j);
            ui_message(u,"Cannot start REC writer");
        } else if (u->prefs.click.bars)
            ui_count_in(u,u->playing ? LEAD_JAM : LEAD_LIVE,u->looping ? selected_phrase(u) : EMPTY);
    } else ui_message(u,"Cannot create jam file");
}

void ui_route(UI *u) {
    int t=u->notes ? u->armed_track : u->track;
    // A disabled Advanced column has no instrument destination. Still send
    // note-offs, pedal and reset events so notes held elsewhere can end.
    bool valid=track_enabled(&u->song,t) && (!u->add_tile || u->notes);
    atomic_store(&u->queue->destination,t+TRACKS*(valid ? simple_patch(&u->song,t) : INSTRUMENTS));
}

void ui_pad(UI *u, int action, bool down) {
    int track=u->notes ? u->armed_track : u->track;
    if (down && !track_enabled(&u->song,track)) return;
    Command c={.type=down ? PAD_ON : PAD_OFF,.track=track,.row=action,
               .instrument=simple_patch(&u->song,track),.note=pad_note(&u->song,action,u->octave)};
    const Instrument *a=&u->song.instrument[c.instrument];
    if (u->strum_keys[track] && plucked(a)) {
        if (action<=RIGHT) {
            if (down) u->live_shape=(u->live_shape&4)+action;
            return;
        }
        if (!down && action!=u->strum_button) return;
        if (down && (arpeg_enabled(&u->song,track) || u->song.harmony[track].harmony || u->song.harmony[track].role)) {
            ui_message(u,"Turn Arp, Harmony and Role off"); return;
        }
        u->strum_button=down ? action : EMPTY;
        c.type=down ? STRUM_ON : STRUM_OFF;
        c.note=9|((action==CLEAR || action==HELP) ? STRUM_UP : 0)|(action>=AUDITION ? STRUM_STOP : 0);
        c.length=shape_notes(a->fret,u->live_shape,c.strings,NULL);
        c.level=80;
    } else if (a->slices.count>1)
        c.note=SLICE_C3+action+(u->octave>0 ? PADS : 0);
    if (!enqueue(u->queue,c,NULL)) {
        atomic_store(&u->queue->panic,1);
        ui_message(u,"Audio queue busy");
    }
}

void ui_notes(UI *u) {
    if (u->notes) {
        enqueue(u->queue,(Command){.type=NOTES_END},NULL);
        return;
    }
    if (u->add_tile || !track_enabled(&u->song,u->track)) { ui_message(u,"Select an enabled track first"); return; }
    if ((!u->playing && !u->prefs.click.bars) || u->looping) { ui_message(u,"Start song first"); return; }
    int type=u->song.source[u->track].param[SOURCE_TYPE];
    bool model=type>=BOUNCING_BALL;
    if (arpeg_enabled(&u->song,u->track) && u->song.arpeg[u->track].input!=(model ? ARPEG_GENERATOR : ARPEG_KEYS)) {
        ui_message(u,model ? "Set Arpeggiator input to Tool" : "Set Arpeggiator input to Keys first"); return;
    }
    if (type && !model) {
        ui_message(u,"On Play use X to choose Tracker"); return;
    }
    if (u->recording || u->writing || (u->capture && u->prefs.click.bars) || atomic_load(&u->queue->input.state)) { ui_message(u,"Finish recording first"); return; }
    if (!ui_room(u)) return;
    u->notes=true;
    u->armed_track=u->track;
    ui_route(u);
    if (u->prefs.click.bars) { ui_count_in(u,LEAD_NOTES,EMPTY); return; }
    enqueue(u->queue,(Command){.type=NOTES_ARM,.track=u->track,.level=u->prefs.grid,
                               .length=u->prefs.bars},NULL);
    ui_message(u,"Recording notes - Select in Keys to end");
}

void ui_undo(UI *u) {
    if (u->notes || !notes_undo(&u->song,&u->undo)) {
        ui_message(u,"No unchanged take to undo"); return;
    }
    ui_sync_named(u,"REMOVE NOTE TAKE");
    ui_message(u,"Last note take undone");
}

void ui_devices(UI *u) {
    if (!midi_start(&u->midi,u->queue,u->prefs.channel)) ui_message(u,"Cannot start MIDI threads");
    ui_scan(u,0);
}

void ui_record_jobs(UI *u) {
    Queue *q=u->queue;
    if (u->writer && atomic_load(&q->jam.failed)) ui_jam(u);
    if (u->midi.lock) {
        SDL_LockMutex(u->midi.lock);
        strcpy(u->midi_name,u->midi.name);
        if (u->picker==PORT_PICKER && u->pick) {
            // Keep the highlighted instrument stable across a hot-plug.
            const char *id=u->ports.port[u->pick-1].id;
            u->pick=0;
            for (int i=0; i<u->midi.list.count; i++)
                if (!strcmp(id,u->midi.list.port[i].id)) u->pick=i+1;
        }
        u->ports=u->midi.list;
        SDL_UnlockMutex(u->midi.lock);
    }
    if (atomic_load(&q->notes_ready) && (u->quit || ui_room(u))) {
        int skipped=0;
        if (notes_apply(&u->song,&q->take,&u->undo,&skipped)) {
            ui_sync_named(u,"NOTE TAKE");
            char msg[96];
            snprintf(msg,sizeof msg,"%d notes saved  %d skipped%s",q->take.count-skipped,skipped,
                     q->take.full ? "  take full" : "");
            ui_message(u,msg);
        } else ui_message(u,q->take.count ? "No room for notes" : "Empty take");
        u->notes=false;
        atomic_store(&q->notes_ready,0);
    }
    sampler_jobs(u);
    auto_jobs(u);
    ui_route(u);
}

void ui_record_finish(UI *u) {
    if (u->writer) ui_jam(u);
    auto_jobs(u);
    midi_stop(&u->midi);
    sampler_disconnect(u);
    Capture *c=&u->queue->input;
    if (atomic_load(&c->state)!=CAP_IDLE) {
        atomic_store(&c->state,CAP_DONE);
        sampler_jobs(u);
    }
    undo_free(&u->undo);
}
