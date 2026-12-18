// SPDX-License-Identifier: GPL-3.0-or-later
#include "tools.h"
#include <string.h>

const Arpeggiator default_arpeg={ARPEG_OFF,ARPEG_KEYS,ARPEG_16,1,75,0,1,0};
enum { LANE=PAD_CHANNEL+1, GENERATED };
static const int duration[ARPEG_RATES]={
    4*STEP_UNITS,8*STEP_UNITS/3,2*STEP_UNITS,4*STEP_UNITS/3,
    STEP_UNITS,2*STEP_UNITS/3,STEP_UNITS/2,STEP_UNITS/3
};

int arpeg_rate(const Arpeggiator *a, unsigned pad) {
    int x=pad_axis(pad,2), n=x>0 ? ARPEG_RATES-1-a->rate : a->rate;
    return a->rate+(x*n+(x>0 ? 31 : -31))/PAD_RANGE;
}

int arpeg_gate(const Arpeggiator *a, unsigned pad) {
    int y=pad_axis(pad,3);
    return a->gate+y*(y>0 ? 100-a->gate : a->gate-1)/PAD_RANGE;
}

static void finish(Engine *e, ArpegKey *k) {
    if (k->recorded && e->take) e->take->note[k->recorded-1].end=e->tempo_clock;
    k->recorded=0;
}

static void remove_key(Engine *e, ArpegState *p, int i) {
    finish(e,p->key+i);
    p->count--;
    memmove(p->key+i,p->key+i+1,(p->count-i)*sizeof *p->key);
}

static void lift(Engine *e, int t, int i) {
    ArpegState *p=e->arpeggio+t;
    finish(e,p->key+i);
    p->key[i].down=p->key[i].sustained=false;
    if (!e->song.arpeg[t].latch) remove_key(e,p,i);
}

static ArpegKey *press(Engine *e, int t, ArpegKey k) {
    ArpegState *p=e->arpeggio+t;
    bool held=false;
    for (int i=0; i<p->count; i++) {
        ArpegKey *v=p->key+i;
        if (v->channel==k.channel && v->key==k.key) remove_key(e,p,i--);
        else if (v->down || v->sustained) held=true;
    }
    // Released keys belong to the old chord until the next attack.
    if (!held) {
        p->count=0;
        if (e->song.arpeg[t].retrigger) p->cursor=0;
    }
    if (p->count>=(k.channel==GENERATED ? VOICES : ARPEG_KEYS_MAX)) remove_key(e,p,0);
    k.down=true;
    p->key[p->count]=k;
    return &p->key[p->count++];
}

void arpeg_live(Engine *e, MidiEvent m, int track, int inst, int note) {
    for (int t=0; t<TRACKS; t++) if (e->arpeggios&(1<<t)) {
        ArpegState *p=e->arpeggio+t;
        if (p->input!=ARPEG_KEYS) continue;
        for (int i=p->count-1; i>=0; i--) {
            ArpegKey *k=p->key+i;
            if (k->channel>PAD_CHANNEL) continue;
            if (m.type==MIDI_RESET) {
                if ((m.channel==PAD_CHANNEL)==(k->channel==PAD_CHANNEL)) remove_key(e,p,i);
            } else if (m.channel==k->channel) {
                if (m.type==MIDI_PEDAL) {
                    if (!m.value && k->sustained) lift(e,t,i);
                    continue;
                }
                if (m.key!=k->key) continue;
                if (m.type==MIDI_ON) remove_key(e,p,i);
                if (m.type==MIDI_OFF) {
                    if (m.channel!=PAD_CHANNEL && e->pedal[m.channel]) {
                        k->down=false;
                        k->sustained=true;
                    } else lift(e,t,i);
                }
            }
        }
        if (m.type==MIDI_ON && track==t) {
            if (!e->playing && !p->count) {
                // With transport stopped the first key starts immediately.
                // Keep the subsequent intervals locked to the song tempo.
                p->due=e->idle_clock;
                p->local=e->idle_clock*p->speed/4;
                e->next_arpeg=0;
            }
            int level=(m.value*100+63)/127;
            ArpegKey *k=press(e,t,(ArpegKey){.channel=m.channel,.key=m.key,.note=note,
                                         .instrument=inst,.level=level});
            NoteTake *a=e->take;
            if (a && a->track==t) {
                a->note[a->count++]=(Played){e->tempo_clock,0,note,inst,level};
                k->recorded=a->count;
                if (a->count==MAX_NOTES) { a->full=true; notes_finish(e); }
            }
        }
        if (!p->count) arpeg_off(e,t);
    }
}

// Tracker takes store the source, including gate and tick offset. Release
// every old lane first so simultaneous replacements form a single chord.
void arpeg_tick(Engine *e, int t, int phrase, int step, int tick) {
    ArpegState *p=e->arpeggio+t;
    if (p->input==ARPEG_HARMONY) return;
    const Step *row=phrase==EMPTY ? NULL : e->song.phrase[phrase][step];
    const TrackClock *c=e->rhythm+t;
    bool fill=row && !tick && c->fill.note!=EMPTY;
    for (int i=p->count-1; i>=0; i--) {
        ArpegKey *k=p->key+i;
        if (k->channel<LANE || !k->down) continue;
        bool end=k->ticks && !--k->ticks;
        if (k->channel==LANE) {
            const Step *f=row && !(e->rhythm[t].skip&(1<<k->key)) ? &row[k->key] : &empty_step;
            if (fill && !k->key && !(c->skip&1)) end=true;
            if ((!row && !tick && !step) || (f->note==OFF && !tick) ||
                ((unsigned)f->note<OFF && f->offset==tick)) end=true;
        }
        if (end) lift(e,t,i);
    }
    if (row) for (int i=0; i<VOICES; i++) {
        if (e->rhythm[t].skip&(1<<i)) continue;
        const Step *f=fill && !i ? &c->fill : &row[i];
        if ((unsigned)f->note>=OFF || f->offset!=tick) continue;
        int note=f->note, inst=f->instrument;
        const Instrument *a=e->song.instrument+inst;
        if (e->transpose && !a->slices.count && a->param[TYPE]!=DRUM && a->orch.model!=ORCH_SHAKER)
            note=wrap_note(&e->song,note+e->transpose);
        if (c->steer && a->orch.model!=ORCH_SHAKER) note=tracker_pitch(&e->song,note,c->steer);
        // Generator bins can reuse a lane while earlier pitches still
        // ring. Recreate that pool by pitch, just like a live collision.
        bool hit=p->input==ARPEG_GENERATOR;
        press(e,t,(ArpegKey){.channel=hit ? GENERATED : LANE,.key=hit ? note : i,
                              .note=note,.instrument=inst,.level=f->level,
                              .ticks=hit ? 4*TICKS : f->fx==GATE ? f->value : 0});
    }
    if (!p->count) arpeg_off(e,t);
}

void arpeg_generate(Engine *e, int t, Step note) {
    if (e->song.arpeg[t].input!=ARPEG_GENERATOR) return;
    note.note=follow_note(e,t,note.note);
    note.fx=GATE;
    note.value=4*TICKS;
    press(e,t,(ArpegKey){.channel=GENERATED,.key=note.note,.note=note.note,
                         .instrument=note.instrument,.level=note.level,.ticks=note.value});
    Recording *r=&e->recording;
    if (t==r->track && r->count<r->length) {
        Step *bin=r->step[r->count];
        int lane=0;
        while (lane<VOICES-1 && bin[lane].note!=EMPTY) lane++;
        bin[lane]=note;
    }
}

static uint64_t now(const Engine *e) {
    return e->playing || e->parent ? e->tempo_clock : e->idle_clock;
}

static void seek(Engine *e, int t) {
    const Song *s=&e->song;
    ArpegState *p=e->arpeggio+t;
    p->speed=track_rate(s,t);
    p->swing=track_swing(s,t);
    p->eighth=s->rhythm.eighth;
    p->meter=s->rhythm.meter;
    uint64_t clock=now(e), local=clock*p->speed/4;
    unsigned unit=duration[arpeg_rate(s->arpeg+t,e->pad[t].target)];
    p->local=(local-local%bar_units(s))/unit*unit;
    while ((p->due=track_deadline(s,t,p->local))<clock) p->local+=unit;
    e->next_arpeg=0;
}

void arpeg_reset(Engine *e, int t) {
    ArpegState *p=e->arpeggio+t;
    const Song *s=&e->song;
    if (e->arpeggios&(1<<t)) {
        for (int i=0; i<p->count; i++) finish(e,p->key+i);
        arpeg_off(e,t);
        e->arpeggios&=~(1<<t);
    }
    if (!track_enabled(s,t) || !arpeg_enabled(s,t) ||
        (e->playing && e->loop_phrase!=EMPTY && e->track!=t)) return;
    e->arpeggios|=1<<t;
    *p=(ArpegState){.input=s->arpeg[t].input,.source=s->source[t].param[SOURCE_TYPE],
                    .chord=EMPTY,.release=UINT64_MAX,.seed=s->seed,
                    .random=0x94d049bbu*(t+1)^s->seed,.human=0x85ebca6bu*(t+1)^s->seed};
    seek(e,t);
}

// UI edits arrive between render calls. Changing rate takes effect on
// the next step. A change of input or transport drops the old pool.
void arpeg_sync(Engine *e) {
    const Song *s=&e->song;
    for (int t=0; t<TRACKS; t++) {
        bool active=e->arpeggios&(1<<t);
        bool on=track_enabled(s,t) && arpeg_enabled(s,t) && !(e->pending&(1<<t)) &&
                (!e->playing || e->loop_phrase==EMPTY || e->track==t);
        ArpegState *p=e->arpeggio+t;
        if (!on) {
            if (active) arpeg_reset(e,t);
            continue;
        }
        if (!active || p->input!=s->arpeg[t].input || p->source!=s->source[t].param[SOURCE_TYPE] ||
            p->seed!=s->seed) {
            if (!active && e->playing) {
                note_off(e,t);
                e->generator[t].role=ROLE_OFF;
                e->delayed[t].count=0;
            }
            arpeg_reset(e,t);
        } else if (p->speed!=track_rate(s,t) || p->swing!=track_swing(s,t) ||
                   p->eighth!=s->rhythm.eighth || p->meter!=s->rhythm.meter) seek(e,t);
        if (!s->arpeg[t].latch && p->input!=ARPEG_HARMONY) {
            for (int i=p->count-1; i>=0; i--)
                if (!p->key[i].down && !p->key[i].sustained) remove_key(e,p,i);
            if (!p->count && p->release!=UINT64_MAX) arpeg_off(e,t);
        }
    }
}

static void chord(Engine *e, int t) {
    const Song *s=&e->song;
    ArpegState *p=e->arpeggio+t;
    const Chord *c=current_chord(e);
    int degree=c ? c->degree : 0, octave=s->harmony[t].octave;
    const Scale *tones=c ? chord_tones+c->quality : chord_tones+MAJ;
    int base=degree_mode(&s->tuning) ? nearest_degree(&s->tuning,100*degree) : degree;
    int root=role_note(s,s->root+base,octave);
    int id=root*QUALITIES+(c ? c->quality : MAJ);
    if (id!=p->chord && s->arpeg[t].retrigger) p->cursor=0;
    p->chord=id;
    p->count=tones->n;
    for (int i=0; i<tones->n; i++) {
        int offset=tones->semitone[i];
        if (degree_mode(&s->tuning))
            offset=nearest_degree(&s->tuning,100*(degree+offset))-base;
        else if (!c && s->scale!=CHROMATIC) offset=scales[s->scale].semitone[2*i];
        p->key[i]=(ArpegKey){.note=wrap_note(s,root+offset),.level=80,.instrument=s->source[t].param[PATCH_ID]};
    }
}

static int index_at(ArpegState *p, int mode, int n) {
    if (n==1) return 0;
    if (mode==ARPEG_RANDOM) return random_word(&p->random)%n;
    int i=p->cursor%n;
    if (mode==ARPEG_UP_DOWN || mode==ARPEG_DOWN_UP) {
        i=p->cursor%(2*n-2);
        if (i>=n) i=2*n-2-i;
    }
    return mode==ARPEG_DOWN || mode==ARPEG_DOWN_UP ? n-1-i : i;
}

static void attack(Engine *e, int t) {
    const Song *s=&e->song;
    const Arpeggiator *a=s->arpeg+t;
    ArpegState *p=e->arpeggio+t;
    if (a->input==ARPEG_HARMONY) chord(e,t);
    // Deduplicate overlapping octaves and unisons, preserving input
    // order for AS PLAYED. Sorted modes cover the full expanded range.
    int n=0;
    struct Tone { int note, key; } list[4*ARPEG_KEYS_MAX];
    for (int j=0; j<a->octaves; j++) for (int i=0; i<p->count; i++) {
        if (j && s->instrument[p->key[i].instrument].orch.model==ORCH_SHAKER) continue;
        int note=p->key[i].note+s->tuning.n*j;
        if (note>127) continue;
        int k=0;
        while (k<n && list[k].note!=note && (a->mode==ARPEG_PLAYED || list[k].note<note)) k++;
        if (k<n && list[k].note==note) continue;
        memmove(list+k+1,list+k,(n-k)*sizeof *list);
        list[k]=(struct Tone){note,i};
        n++;
    }
    if (!n) { if (!a->retrigger) p->cursor++; return; }
    int count=a->mode==ARPEG_CHORD ? (n>VOICES ? VOICES : n) : 1;
    int first=a->mode==ARPEG_CHORD ? 0 : index_at(p,a->mode,n);
    int beat=(p->local*4/p->speed/STEP_UNITS)%bar_steps(s);
    int amount=s->feel[t].velocity;
    for (int i=first; i<first+count; i++) {
        const ArpegKey *k=p->key+list[i].key;
        int level=k->level;
        if (a->accent && p->cursor%4) level=(level*3+2)/4;
        level+=(level*accent_at(s,beat)+50)/100;
        if (amount) level=(level*(100+(int)(random_word(&p->human)%(2*amount+1))-amount)+50)/100;
        arpeg_on(e,t,list[i].note,k->instrument,level>100 ? 100 : level);
    }
    p->cursor++;
}

void arpeg_frame(Engine *e) {
    uint64_t clock=now(e);
    if (clock<e->next_arpeg) return;
    e->next_arpeg=UINT64_MAX;
    for (unsigned mask=e->arpeggios; mask; mask&=mask-1) {
        int t=__builtin_ctz(mask);
        ArpegState *p=e->arpeggio+t;
        const Arpeggiator *a=e->song.arpeg+t;
        if (clock>=p->release || (clock>=p->due && p->release!=UINT64_MAX)) arpeg_off(e,t);
        if (clock>=p->due) {
            unsigned pad=e->pad[t].target;
            uint64_t local=p->local+duration[arpeg_rate(a,pad)];
            uint64_t next=track_deadline(&e->song,t,local);
            if (e->playing || e->parent || a->input==ARPEG_KEYS) attack(e,t);
            if (p->count) p->release=p->due+((next-p->due)*arpeg_gate(a,pad)+99)/100;
            p->local=local;
            p->due=next;
            int timing=e->song.feel[t].timing;
            if (timing) {
                uint64_t delay=random_word(&p->human)%(1+RATE/1000*timing)*e->bpm;
                uint64_t limit=(track_deadline(&e->song,t,local+duration[ARPEG_32T])-next)/2;
                p->due+=delay<limit ? delay : limit;
            }
        }
        if (p->due<e->next_arpeg) e->next_arpeg=p->due;
        if (p->release<e->next_arpeg) e->next_arpeg=p->release;
    }
}
