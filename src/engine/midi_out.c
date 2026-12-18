// SPDX-License-Identifier: GPL-3.0-or-later
#include "midi_out.h"
#include <string.h>

static void send_packet(MidiOut *m, const char *id, int status, int a, int b) {
    if (atomic_load(&m->panic)) return;
    unsigned i=atomic_load_explicit(&m->head,memory_order_relaxed);
    if (i-atomic_load_explicit(&m->tail,memory_order_acquire)==MIDI_CAPACITY) {
        atomic_fetch_add(&m->drops,1);
        atomic_store(&m->panic,1);
        return;
    }
    MidiPacket *p=&m->packet[i%MIDI_CAPACITY];
    p->ns=m->start_ns+m->offset*1000000000/RATE;
    memcpy(p->device,id,MIDI_ID);
    p->byte[0]=status; p->byte[1]=a; p->byte[2]=b;
    atomic_store_explicit(&m->head,i+1,memory_order_release);
}

static void channel(MidiOut *m, int t, int status, int a, int b) {
    const MidiRoute *r=&m->track[t].route;
    send_packet(m,r->device,status+r->channel-1,a,b);
}

static void end_live(MidiOut *m, MidiHeld *v) {
    if (v->sent) channel(m,v->track,0x80,v->sent-1,0);
    v->sent=0;
}

// Store bipolar offsets, so unused controls never emit a message.
static void filter_cc(MidiOut *m, int t, unsigned word) {
    for (int i=0; i<2; i++) {
        int *old=&m->track[t].filter[i], next=pad_axis(word,i);
        if (*old!=next) channel(m,t,0xb0,i ? 71 : 74,64+next);
        *old=next;
    }
}

// Some receivers stop all copies of a key on the first note-off.
// Balance every wire attack, but release the copies together.
static void key_off(MidiOut *m, int t, int lane, const Engine *e) {
    MidiTrack *a=m->track+t;
    int key=a->key[lane]-1;
    a->key[lane]=0;
    if (e) for (int j=0; j<VOICES; j++) {
        const Voice *v=e->voice[t]+j;
        if (a->key[j]==key+1 && v->gesture && v->stage && v->stage!=TAIL &&
            v->serial==a->serial[j] && a->unison[key]<VOICES) {
            a->unison[key]++;
            return;
        }
    }
    for (int i=0; i<=a->unison[key]; i++) channel(m,t,0x80,key,0);
    a->unison[key]=0;
}

static void silence(MidiOut *m, int t) {
    MidiTrack *a=m->track+t;
    for (int i=0; i<VOICES; i++) {
        if (a->key[i]) key_off(m,t,i,NULL);
        if (m->live[i].track==t) end_live(m,m->live+i);
    }
    filter_cc(m,t,0);
    channel(m,t,0xb0,64,0);
    channel(m,t,0xb0,123,0);
    *a=(MidiTrack){0};
}

void midi_out_stop(Engine *e) {
    MidiOut *m=e->midi;
    for (int t=0; t<TRACKS; t++) {
        if (m->track[t].route.mode) silence(m,t);
        m->released[t]=e->serial; // One-shot slices may keep sounding internally through a tail.
    }
    for (int i=0; i<m->clocks; i++) send_packet(m,m->clock[i],0xfc,0,0);
    m->clocks=m->active=0;
}

static bool routed(const Song *s, int t) {
    return track_enabled(s,t) && s->source[t].param[SOURCE_TYPE]!=LOOP &&
           s->midi[t].mode && s->midi[t].device[0];
}

// CCs, sustain and all-notes-off affect an entire channel. Give it one owner.
bool midi_conflict(const Song *s, int t) {
    if (!routed(s,t)) return false;
    for (int i=0; i<t; i++) if (routed(s,i) && s->midi[i].channel==s->midi[t].channel &&
        !strcmp(s->midi[i].device,s->midi[t].device)) return true;
    return false;
}

static void pan(Engine *e, int t, int patch) {
    MidiTrack *a=e->midi->track+t;
    int value=((100+e->song.instrument[patch].param[PAN])*127+100)/200;
    if (a->pan!=value) channel(e->midi,t,0xb0,10,value);
    a->pan=value;
    a->patch=patch;
}

static bool contains(char ids[][MIDI_ID], int n, const char *id) {
    for (int i=0; i<n; i++) if (!strcmp(ids[i],id)) return true;
    return false;
}

// Called at command/transport boundaries, after step mute and solo decisions.
void midi_out_sync(Engine *e) {
    MidiOut *m=e->midi;
    if (atomic_load(&m->panic)) return;
    unsigned read=atomic_load(&m->refreshed), end=atomic_load(&m->refresh);
    bool thru=atomic_load(&m->thru);
    bool scene=e->revision!=m->revision;
    m->revision=e->revision;
    if (m->forward && !thru) midi_out_live(e,(MidiEvent){.type=MIDI_RESET},0,0,0);
    m->forward=thru;
    char clock[TRACKS][MIDI_ID];
    int count=0, active=0, restart=0;
    const Song *s=&e->song;
    Performance fx=e->bus.active;
    for (int t=0; t<TRACKS; t++) {
        const MidiRoute *r=s->midi+t;
        MidiTrack *a=m->track+t;
        int bit=1<<t;
        bool on=routed(s,t) && !midi_conflict(s,t);
        bool refresh=false;
        for (unsigned i=read; i!=end; i++) {
            const char *id=m->connected[i%MIDI_PORTS];
            if (!*id || !strcmp(id,r->device)) refresh=true;
        }
        if (on && e->playing && s->midi_clock && !contains(clock,count,r->device)) {
            if (refresh) restart|=1<<count;
            memcpy(clock[count++],r->device,MIDI_ID);
        }
        if (((fx.mute|e->pending)&bit) || (fx.solo && !(fx.solo&bit))) on=false;
        if (on) active|=bit;
        if (a->route.mode && a->source!=s->source[t].param[SOURCE_TYPE] && !scene)
            m->released[t]=e->serial;
        if (a->route.mode && (!on || scene || refresh || a->source!=s->source[t].param[SOURCE_TYPE] ||
            memcmp(r,&a->route,sizeof *r))) silence(m,t);
    }
    if (read!=end) atomic_store(&m->refreshed,end);
    // Release the old owners first, including when two tracks swap channels.
    for (int t=0; t<TRACKS; t++) if (active&(1<<t)) {
        MidiTrack *a=m->track+t;
        const MidiRoute *r=s->midi+t;
        if (!a->route.mode) {
            a->route=*r;
            a->source=s->source[t].param[SOURCE_TYPE];
            a->patch=s->source[t].param[PATCH_ID];
            a->pan=a->volume=EMPTY;
            if (r->program) channel(m,t,0xc0,r->program-1,0);
        }
        // A pedal pressed before switching to Keys must no longer hold
        // the output gates. The input pool still sees the physical pedal.
        if (a->pedal && arpeg_enabled(s,t) && s->arpeg[t].input==ARPEG_KEYS) {
            a->pedal=0;
            channel(m,t,0xb0,64,0);
        }
        int volume=(s->volume[t]*127+50)/100;
        if (volume!=a->volume) channel(m,t,0xb0,7,volume);
        a->volume=volume;
        unsigned pad=e->pad[t].target;
        filter_cc(m,t,e->playing && (s->pad_cc&(1<<t)) && !(pad&PAD_STEER) ? pad : 0);
        pan(e,t,a->source ? s->source[t].param[PATCH_ID] : a->patch);
    }
    for (int i=0; i<m->clocks; i++) if (!contains(clock,count,m->clock[i]))
        send_packet(m,m->clock[i],0xfc,0,0);
    for (int i=0; i<count; i++) if ((restart&(1<<i)) || !contains(m->clock,m->clocks,clock[i]))
        send_packet(m,clock[i],0xfa,0,0);
    memcpy(m->clock,clock,count*MIDI_ID);
    m->clocks=count;
    m->active=active;
}

// Follow the final lanes after gates, harmony, steals, cuts and retriggers.
// A change that never survives to a single audio frame is not an attack.
void midi_out_span(Engine *e, bool tick) {
    MidiOut *m=e->midi;
    if (tick) for (int i=0; i<m->clocks; i++) send_packet(m,m->clock[i],0xf8,0,0);
    for (int t=0; t<TRACKS; t++) if (m->active&(1<<t)) {
        MidiTrack *a=m->track+t;
        // A repeated key may move to a lower numbered lane at a roll
        // or chord boundary. Finish old notes before sending any attacks.
        for (int i=0; i<VOICES; i++) {
            const Voice *v=e->voice[t]+i;
            if (a->key[i] && (a->serial[i]!=v->serial || !v->stage || v->stage==TAIL)) {
                key_off(m,t,i,e);
            }
        }
        for (int i=0; i<VOICES; i++) {
            const Voice *v=&e->voice[t][i];
            // TF-M21 follow-up: channel allocation and tuning bends belong
            // here. The wire currently carries only integer 12-TET keys.
            int key=v->note+v->arp;
            bool held=v->stage && v->stage!=TAIL && v->serial>m->released[t];
            int sent=held && v->level && (unsigned)key<128 ? key+1 : 0;
            if (a->serial[i]==v->serial && a->key[i]==sent) continue;
            if (a->key[i]) key_off(m,t,i,NULL);
            if (sent) {
                pan(e,t,v->instrument);
                channel(m,t,0x90,key,(v->level*127+50)/100);
            }
            a->serial[i]=v->serial;
            a->key[i]=sent;
        }
    }
}

// Live keys can arrive and leave in one callback. Remember their original
// destination, even if the player moves the cursor while holding a key.
void midi_out_live(Engine *e, MidiEvent event, int t, int note, int lane) {
    MidiOut *m=e->midi;
    int ch=event.channel;
    bool pad=ch==PAD_CHANNEL, reset=event.type==MIDI_RESET;
    if (!pad && !m->forward && !reset) {
        // A local-only attack can still steal a pad's internal voice.
        if (event.type==MIDI_ON) end_live(m,m->live+lane);
        return;
    }
    if (reset || event.type==MIDI_OFF || event.type==MIDI_ON) {
        for (int i=0; i<VOICES; i++) {
            MidiHeld *v=m->live+i;
            if (reset ? (v->channel==PAD_CHANNEL)==pad : v->channel==ch && v->key==event.key)
                end_live(m,v);
        }
    }
    if (event.type==MIDI_ON) {
        MidiHeld *v=m->live+lane;
        end_live(m,v);
        if ((m->active&(1<<t)) && (unsigned)note<128) {
            *v=(MidiHeld){t,ch,event.key,note+1};
            pan(e,t,e->live[lane].voice.instrument);
            channel(m,t,0x90,note,event.value);
        }
    }
    if (pad || (!reset && event.type!=MIDI_PEDAL)) return;
    for (int i=0; i<TRACKS; i++) if (m->active&(1<<i)) {
        MidiTrack *a=m->track+i;
        int old=a->pedal;
        if (reset) a->pedal=0;
        else if (!event.value) a->pedal&=~(1<<ch);
        else if (t==i && !(arpeg_enabled(&e->song,t) && e->song.arpeg[t].input==ARPEG_KEYS))
            a->pedal|=1<<ch;
        if (!!old!=!!a->pedal) channel(m,i,0xb0,64,a->pedal ? 127 : 0);
    }
}
