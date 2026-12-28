// SPDX-License-Identifier: GPL-3.0-or-later
#include "sound.h"
#include "looper.h"
#include "midi_out.h"
#include "tools.h"
#include <math.h>
#include <string.h>

#define TAU 6.283185307179586
enum { PERIOD=TICK_UNITS, MS=RATE/1000 };

static float clamp(float x, float lo, float hi) {
    return x<lo ? lo : x>hi ? hi : x;
}

static void tune(Engine *e, int t, Voice *v) {
    double old=v->base;
    double key=v->note+v->arp+v->pitch/100.0;
    const int *p=v->patch.param;
    const Tuning *a=&e->song.tuning;
    if ((a->id!=TET || a->hz!=440) && !v->patch.slices.count) {
        // The song root is anchored to A4. Samples declare their recorded
        // pitch on the standard 440 Hz grid. Zero tracking stays native.
        double step=degree_cents(a,v->note+v->arp-e->song.root);
        double tuned=e->song.root+step/100;
        if (a->id>=WERCKMEISTER) {
            // Rotate the keyboard independently of the song key. Keep A4 exact.
            tuned=69+(degree_cents(a,v->note+v->arp-a->reference)-
                      degree_cents(a,69-a->reference))/100;
        }
        // Very sparse tables can otherwise send the end keys hundreds
        // of octaves away. Fold extreme pitches back by whole periods.
        double period=a->cents[a->n]/100;
        if (degree_mode(a) && tuned>132) tuned-=ceil((tuned-132)/period)*period;
        if (degree_mode(a) && tuned<0) tuned+=ceil(-tuned/period)*period;
        tuned+=12*log2(a->hz/440.);
        if (p[TYPE]==SAMPLE) key+=(tuned-v->note-v->arp)*p[TRACKING]/100.;
        else key=tuned+v->pitch/100.;
    }
    if (p[TYPE]==SAMPLE) {
        int rate=v->sample.region ? v->sample.region->rate : e->bank ? e->bank->slot[v->sample.slot].rate : 0;
        key+=(v->note-v->sample.root)*(p[TRACKING]-100)/100.;
        v->base=exp2((key-v->sample.root)/12)*rate/RATE;
    } else if (p[TYPE]==GRANULAR) {
        int rate=e->bank ? e->bank->slot[p[SLOT]].rate : 0;
        v->base=exp2((key-p[ROOT_NOTE]+p[TRANSPOSE])/12)*rate/RATE;
    } else v->base=440*exp2((key-69)/12)/RATE;
    // Phrase slides and arpeggios transpose an in-progress pitch ramp too.
    if (old>0) {
        v->cache=0;
        v->steady=false;
        double factor=v->base/old;
        v->increment*=factor;
        v->delta*=factor;
        if (p[TYPE]>=PLUCK || v->patch.orch.model) sound_control(v,e->mod[t],v->increment,false);
    }
}

// Interpolate the three state-variable filter coefficients together, as well
// as pitch, stereo gains and oscillator controls. No transcendental work per
// sample for modulation. New voices start at the current modulation value.
static void coefficients(Engine *e, int t, Voice *v, bool init) {
    const int *p=v->patch.param;
    const float *m=e->mod[t];
    static const float zero[DESTS]={0};
    bool plain=(v->stream<0 || v->stream>=PLACED) && !memcmp(m,zero,sizeof zero);
    bool tangent=v->patch.piece.variant>=TANGENT;
    if (tangent) v->keyboard.pressure=clamp(m[MOD_BRIGHT],v->patch.piece.variant==BEBUNG ? .55f : 0,1);
    bool bite=p[TYPE]==ENSEMBLE && p[BITE] && !v->patch.orch.model;
    if (!init && plain && v->steady && !bite && !tangent) return;
    float oct=m[MOD_CUTOFF]*5, index=p[INDEX]+100*m[MOD_INDEX];
    if ((unsigned)v->stream<2 && e->generator[t].scene.type==BUTTERFLY) {
        Lorenz l=e->generator[t].scene.orbit[v->stream];
        oct+=2.661f*clamp(l.y/27,-1,1);
        index+=40*(clamp(l.z/50,0,1)-0.5f);
    }
    if (bite) {
        if (init) v->section.bite=p[BITE]*.036f;
        else if (v->stage!=RISE) v->section.bite*=.989f;
        if (v->section.bite<1e-6f) v->section.bite=0;
        oct+=v->section.bite;
    }
    float hz=clamp(p[CUTOFF]*exp2f(oct),30,20000);
    float g=tanf((float)(TAU/2)*hz/RATE);
    float k=2-0.018f*clamp(p[RESONANCE]+100*m[MOD_RES],0,100);
    float a=1/(1+g*(g+k));
    PatchFilter *f=&v->filter;
    float pole=g/(1+g), feedback=(2-k)*2.05f;
    // LP only needs the original SVF ramps. Keep the other targets
    // ready for a live switch without advancing three extra ramps.
    if (init) f->mode=p[FILTER_TYPE];
    if (init || (f->mode==LP && !f->fade)) {
        f->dg=f->df=f->dk=0;
        f->k=k;
        f->g=pole;
        f->feedback=feedback;
    } else {
        f->dk=(k-f->k)/CONTROL;
        f->dg=(pole-f->g)/CONTROL;
        f->df=(feedback-f->feedback)/CONTROL;
    }
    float pan=clamp((p[PAN]+v->pan)*0.01f+m[MOD_PAN],-1,1);
    float gain=clamp(p[GAIN]+100*m[MOD_GAIN],0,100);
    if (p[TRIM]) gain*=powf(10.f,p[TRIM]/20.f);
    float target[COEFFS]={a,g*a,g*g*a,gain*(pan>0 ? 1-pan : 1),gain*(pan<0 ? 1+pan : 1),
                          clamp(index,0,100)*0.1f,clamp(p[WIDTH]+100*m[MOD_WIDTH],1,99)*0.01f};
    double inc=v->base*exp2f(m[MOD_PITCH]);
    if (p[TYPE]>=PLUCK || v->patch.orch.model) sound_control(v,m,inc,init);
    if (init) {
        memcpy(v->coeff,target,sizeof target);
        v->increment=inc;
        v->steady=plain;
    } else {
        for (int i=0; i<COEFFS; i++) v->slope[i]=(target[i]-v->coeff[i])/CONTROL;
        v->delta=(inc-v->increment)/CONTROL;
        bool ramp=v->delta || v->color_step || memcmp(target,v->coeff,sizeof target);
        v->steady=plain && !ramp;
        if (ramp) v->cache=0;
    }
}

void update_voices(Engine *e) {
    for (int i=0; i<e->live_count; i++) {
        LiveVoice *v=&e->live[i];
        if (v->voice.stage && track_enabled(&e->song,v->track)) coefficients(e,v->track,&v->voice,false);
    }
    for (int t=0; t<TRACKS; t++) if (track_enabled(&e->song,t)) for (int k=0; k<VOICES; k++) {
        Voice *v=&e->voice[t][k];
        if (v->stage) coefficients(e,t,v,false);
    }
}

static void evict_wave(Engine *e, int slot) {
    // Evicted readers continue from their own exact filter state.
    for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) {
        Voice *a=&e->voice[t][k];
        if (a->cache==slot) a->cache=0;
    }
    for (int j=0; j<e->live_count; j++)
        if (e->live[j].voice.cache==slot) e->live[j].voice.cache=0;
}

static int wave_slot(Engine *e, const Voice *v) {
    const int *p=v->patch.param;
    int type=p[TYPE];
    if (type!=FM && type!=SINE && type!=WAVETABLE) return 0;
    if (!v->steady || p[FILTER_TYPE]!=LP) return 0;
    int ratio=type==FM ? p[RATIO] : 0;
    float color=type==FM ? v->coeff[DEPTH] : v->color;
    int oldest=0;
    for (int i=0; i<WAVE_SLOTS; i++) {
        NoteWave *w=e->cache+i;
        if (w->type==type && w->increment==v->increment && w->color==color &&
            w->ratio==ratio && !memcmp(w->filter,v->coeff,sizeof w->filter)) {
            w->used=++e->stamp;
            return i+1;
        }
        if (w->used<e->cache[oldest].used) oldest=i;
    }
    NoteWave *w=e->cache+oldest;
    w->type=type;
    w->ratio=ratio;
    w->color=color;
    w->increment=v->increment;
    memcpy(w->filter,v->coeff,sizeof w->filter);
    w->used=++e->stamp;
    w->length=0;
    evict_wave(e,oldest+1);
    if (e->fade_units && e->outgoing) evict_wave(e->outgoing,-(oldest+1));
    return oldest+1;
}

static void attack(Engine *e, int t, Voice *v, int note, int inst, int level, int stream, int gesture, int index) {
    e->bus.master.attacks|=1u<<t;
    // A chord is one blow with the force of its loudest note.
    if (e->struck[t].count && e->struck[t].frame==e->frame) {
        if (level>e->struck[t].level) e->struck[t].level=level;
    } else {
        e->struck[t].frame=e->frame;
        e->struck[t].count++;
        e->struck[t].level=level;
    }
    Piece piece=e->song.instrument[inst].piece;
    if (piece.choke) for (int k=0; k<VOICES; k++) {
        Voice *other=&e->voice[t][k];
        if (other->stage && other->patch.piece.choke==piece.choke && !other->choke) other->choke=144;
        LiveVoice *key=e->live+k;
        if (key->track==t && key->voice.stage && key->voice.patch.piece.choke==piece.choke &&
            !key->voice.choke) key->voice.choke=144;
    }
    bool restart=v->stage && e->song.instrument[inst].param[TYPE]==DRUM && v->patch.param[TYPE]==DRUM &&
        (v->patch.piece.choke || v->patch.piece.variant || v->patch.piece.amount || v->patch.piece.detail);
    if (gesture && v->stage) restart=true;
    if (piece.variant>=QUILL && v->patch.piece.variant>=QUILL && v->stage) restart=true;
    if (v->stage && v->patch.orch.model && e->song.instrument[inst].orch.model) restart=true;
    // Re-excite only a still sounding kettle on the same lane and pitch.
    // Retain the complex state, attenuated by the actual release envelope.
    bool roll=restart && note==v->note && v->patch.orch.model==ORCH_KETTLE &&
        e->song.instrument[inst].orch.model==ORCH_KETTLE && v->level && level;
    float x[4], y[4];
    if (roll) for (int i=0; i<4; i++) {
        float carry=.54f*v->env;
        x[i]=carry*v->modes.x[i];
        y[i]=carry*v->modes.y[i];
    }
    // The two hands play one head. Keep the fundamental's direction
    // across lanes too, otherwise a periodic roll locks to the hit rate.
    float axis_x=1, axis_y=0, overlap=0;
    if (e->song.instrument[inst].orch.model==ORCH_KETTLE) {
        float best=1e-5f;
        for (int i=0; i<VOICES; i++) {
            const Voice *hand=e->voice[t]+i;
            if (!hand->stage || hand->note!=note || hand->patch.orch.model!=ORCH_KETTLE) continue;
            if (hand!=v) overlap+=hand->env*(hand->level*.01f);
            float a=hand->modes.x[0], b=hand->modes.y[0], power=a*a+b*b;
            float strength=power*hand->env*hand->env;
            if (strength>best) {
                best=strength;
                float scale=1/sqrtf(power);
                axis_x=a*scale;
                axis_y=b*scale;
            }
        }
    }
    float l=v->last[0], r=v->last[1];
    *v=(Voice){.stage=RISE,.note=note,.instrument=inst,.level=level,.serial=++e->serial,
               .noise=0x12345678u+t,.patch=e->song.instrument[inst],.stream=stream};
    v->gesture=gesture;
    v->string_index=index;
    if (gesture&STRUM_STOP) {
        if (v->patch.orch.model==ORCH_COURSES) v->patch.orch.value[PALM]=96;
        else v->patch.piece.amount=96;
        v->patch.param[RELEASE]=17;
        v->patch.param[ATTACK]=1;
    }
    if (piece.variant>=QUILL && level)
        v->level=100-((100-level)*piece.detail+50)/100;
    if (restart) {
        v->restart=96;
        v->residual[0]=l; v->residual[1]=r;
    }
    if (stream>=PLACED) {
        int dark=(stream-PLACED)%128;
        v->pan=(stream-PLACED)/128-100;
        if (dark) v->patch.param[CUTOFF]=clamp(v->patch.param[CUTOFF]*exp2f(-dark*(1/42.f)),120,20000);
    } else if (stream>=0 && e->generator[t].scene.twin) v->pan=stream ? 70 : -70;
    if (v->patch.param[TYPE]==SAMPLE) sample_start(e->bank,v);
    tune(e,t,v);
    if (v->patch.orch.model) {
        if (v->patch.orch.model==ORCH_BOW) bow_start(e,v);
        else {
            v->noise^=e->song.seed^(uint32_t)v->serial*0x9e3779b9u;
            if (v->patch.orch.model==ORCH_SHAKER) {
                if (left_hand(note)) v->noise^=0xd3ad5eedu;
                for (int i=0; i<2*VOICES; i++) {
                    Voice *old=i<VOICES ? e->voice[t]+i : &e->live[i-VOICES].voice;
                    if (i>=VOICES && e->live[i-VOICES].track!=t) continue;
                    if (old!=v && old->stage && old->instrument==inst && old->patch.orch.model==ORCH_SHAKER &&
                        left_hand(note)==left_hand(old->note) && !old->choke) old->choke=144;
                }
            }
            if (!v->noise) v->noise=1;
        }
        if (expressive(v->patch.orch.model)) v->bow.joined=e->frame;
        if (v->patch.orch.model==ORCH_COURSES) {
            v->keyboard.upstroke=gesture ? !!(gesture&STRUM_UP) : e->upstroke[t];
            if (!gesture) e->upstroke[t]=!e->upstroke[t];
        }
    }
    coefficients(e,t,v,true);
    if (v->patch.orch.model==ORCH_KETTLE) {
        Modes *m=&v->modes;
        // Coherent hands add in amplitude. Reduce the new excitation
        // in proportion to the other hands still ringing on this note.
        float drive=1/(1+.72f*overlap);
        float strike=m->x[0]*(roll ? .58f : 1)*drive;
        m->x[0]=strike*axis_x;
        m->y[0]=strike*axis_y;
        // Replenish the fundamental along its orbit. The mallet still
        // imparts a velocity pulse to the faster-decaying upper modes.
        for (int i=0; i<4; i++) {
            if (i) m->x[i]*=drive*(roll ? .78f : 1);
            if (roll) {
                m->x[i]+=x[i];
                m->y[i]+=y[i];
            }
        }
    }
    if (v->patch.param[TYPE]==ANALOG) {
        double *previous=&e->last_pitch[t][inst];
        if (v->patch.param[GLIDE] && *previous>0) v->synth.glide=*previous/v->base-1;
        *previous=v->base;
    }
    v->cache=wave_slot(e,v);
}

static void release(Voice *v);

static void end_layers(Engine *e, int t, Voice *lead, bool cut) {
    if (!lead->layered) return;
    for (int i=0; i<VOICES; i++) {
        Voice *v=&e->voice[t][i];
        if (v->owner!=lead-e->voice[t]+1) continue;
        if (cut) v->stage=IDLE;
        else release(v);
    }
    lead->layered=false;
}

// Keep lane identity for Tracker effects and generator recording. Only a
// previously idle lane can increase polyphony. Live input has its own pool.
static bool reserve_voice(Engine *e, int track, bool extra) {
    Voice *layer=NULL;
    _Static_assert(VOICE_BUDGET>=3*TRACKS,"Need spare lanes to protect newest notes");
    int total=0, count[TRACKS]={0}, largest=0;
    uint64_t newest[TRACKS]={0};
    for (int t=0; t<TRACKS; t++) if (track_enabled(&e->song,t)) for (int k=0; k<VOICES; k++) {
        Voice *v=&e->voice[t][k];
        if (!v->stage) continue;
        total++;
        if (v->owner && (!layer || v->serial<layer->serial)) layer=v;
        count[t]++;
        newest[t]=v->serial>newest[t] ? v->serial : newest[t];
    }
    if (total<VOICE_BUDGET) return true;
    if (layer) { e->steals++; layer->stage=IDLE; layer->pending.remaining=0; return true; }
    if (extra) return false;
    // Include the requested lane when balancing shares. A busy generator
    // then steals from itself when all tracks have the same number.
    count[track]++;
    for (int t=0; t<TRACKS; t++) if (count[t]>largest) largest=count[t];
    Voice *pick=NULL;
    int best=0;
    for (int t=0; t<TRACKS; t++) if (count[t]==largest) {
        for (int k=0; k<VOICES; k++) {
            Voice *v=&e->voice[t][k];
            if (!v->stage || v->serial==newest[t]) continue;
            // Protect attacks. Prefer quiet notes, then tails, oldest first.
            int rank=v->stage!=RISE && v->env*v->level<10 ? 2 : v->stage==TAIL;
            if (!pick || rank>best || (rank==best && v->serial<pick->serial)) {
                best=rank;
                pick=v;
            }
        }
    }
    // With at least three lanes per track the largest always has a donor.
    e->steals++;
    *pick=(Voice){0};
    return true;
}

static void start_voice(Engine *e, int t, Voice *v, int note, int inst, int level, int stream) {
    attack(e,t,v,note,inst,level,stream,0,note>=64 ? 3 : 0);
}

static void trigger(Engine *e, int t, Voice *v, int note, int inst, int level, int stream) {
    end_layers(e,t,v,false);
    if (!v->stage) reserve_voice(e,t,false);
    start_voice(e,t,v,note,inst,level,stream);
}

static Voice *allocate(Engine *e, int t, bool extra) {
    Voice *pick=e->voice[t];
    for (int k=0; k<VOICES; k++) {
        Voice *v=&e->voice[t][extra ? VOICES-1-k : k];
        if (!v->stage) return v;
        if (v->owner && !pick->owner) pick=v;
        else if (!!v->owner==!!pick->owner && v->serial<pick->serial) pick=v;
    }
    return extra && !pick->owner ? NULL : pick;
}

// Extras borrow spare lanes from the top down. The original lane keeps
// its identity for gates, note-offs, generator takes and Tracker effects.
static void layer_note(Engine *e, int t, Voice *lead) {
    if (!e->song.harmony[t].harmony) return;
    int pitch[2], n=harmony_notes(e,t,lead->note,pitch);
    for (int i=0; i<n; i++) {
        Voice *v=allocate(e,t,true);
        if (!v || (v->stage && v->serial>lead->serial) ||
            (!v->stage && !reserve_voice(e,t,true))) break;
        start_voice(e,t,v,pitch[i],lead->instrument,lead->level*3/4,lead->stream);
        v->owner=lead-e->voice[t]+1;
        lead->layered=true;
    }
}

void note_on(Engine *e, int t, int note, int inst, int level) {
    if (!track_enabled(&e->song,t)) return;
    trigger(e,t,allocate(e,t,false),note,inst,level,EMPTY);
}

// Only sequenced and generated attacks pass through this path. Keep
// humanization independent of source randomness, MIDI and patch previews.
static int velocity(Engine *e, int t, int level, int step) {
    const Song *s=&e->song;
    const Rhythm *r=&s->rhythm;
    if (r->down || r->back || r->off) {
        if (step==EMPTY) step=accent_step(e,t);
        level+=(level*accent_at(s,step)+50)/100;
    }
    int amount=s->feel[t].velocity;
    if (amount) {
        int change=(int)(random_word(&e->rhythm[t].random)%(2*amount+1))-amount;
        level=(level*(100+change)+50)/100;
    }
    return level>100 ? 100 : level;
}

static unsigned jitter(Engine *e, int t) {
    return random_word(&e->rhythm[t].random)%(1+MS*e->song.feel[t].timing);
}

// Latest first, stable for coincident events. One track holds either
// tracker ticks or generated notes. Bound overload by dropping excess hits.
static void postpone(Engine *e, int t, Delayed event) {
    NoteQueue *q=&e->delayed[t];
    if (q->count==DELAYED) return;
    int i=q->count++;
    while (i && event.frame>=q->event[i-1].frame) {
        q->event[i]=q->event[i-1];
        i--;
    }
    q->event[i]=event;
    if (event.frame<e->next_note) e->next_note=event.frame;
}

static void play_generated(Engine *e, int t, Step note, int stream) {
    const Harmony *h=&e->song.harmony[t];
    if (h->follow || h->role) note.note=follow_note(e,t,note.note);
    Voice *v=allocate(e,t,false);
    trigger(e,t,v,note.note,note.instrument,note.level,stream);
    v->gate=note.value;
    layer_note(e,t,v);
    Recording *r=&e->recording;
    if (t!=r->track || r->count>=r->length) return;
    // Keep a ringing bass or bell on its voice lane across step boundaries.
    // A second trigger of that voice within one bin replaces the stolen note.
    r->step[r->count][v-e->voice[t]]=note;
}

void generate_note(Engine *e, int t, Step note, int stream) {
    if (!track_enabled(&e->song,t)) return;
    const TrackPad *pad=e->pad+t;
    if (pad->rx || pad->ry) {
        int type=e->generator[t].scene.type;
        if (type==BUTTERFLY || type==ORRERY || type==FIREFLIES) {
            int shift=lroundf(2*pad->rx);
            note.note=steer_pitch(&e->song,note.note,0,shift);
            note.level=steer_level(note.level,pad->ry);
        }
    }
    // Capture the input to the arp, just like the live keyboard. Generator
    // gates are in local ticks, while note takes use master tempo units.
    NoteTake *a=e->take;
    if (a && a->track==t && e->generator[t].scene.type>=BOUNCING_BALL) {
        uint64_t off=e->tempo_clock+(uint64_t)note.value*TICK_UNITS*4/track_rate(&e->song,t);
        a->note[a->count++]=(Played){e->tempo_clock,off,note.note,note.instrument,note.level};
        if (a->count==MAX_NOTES) { a->full=true; notes_finish(e); }
    }
    if (e->arpeggios&(1<<t)) { arpeg_generate(e,t,note); return; }
    const Harmony *h=&e->song.harmony[t];
    if (h->role==ROLE_ROOT || h->role==ROLE_DRONE ||
        (h->role==ROLE_BASS && e->frame==e->generator[t].bass_frame)) return;
    note.level=velocity(e,t,note.level,EMPTY);
    if (e->song.feel[t].timing) {
        unsigned delay=jitter(e,t);
        if (delay) {
            postpone(e,t,(Delayed){.frame=e->frame+delay,.tick=EMPTY,.note=note,.stream=stream});
            return;
        }
    }
    play_generated(e,t,note,stream);
}

static void release(Voice *v) {
    if (v->stage==IDLE || v->stage==TAIL || v->patch.slices.count) return;
    v->release_start=v->env;
    v->stage=TAIL;
    v->age=0;
}

void note_off(Engine *e, int track) {
    for (int k=0; k<VOICES; k++) {
        e->voice[track][k].pending.remaining=0;
        release(&e->voice[track][k]);
    }
}

void arpeg_on(Engine *e, int t, int note, int inst, int level) {
    Voice *v=allocate(e,t,false);
    trigger(e,t,v,note,inst,level,EMPTY);
    v->arpeggiated=true;
}

void arpeg_off(Engine *e, int t) {
    e->arpeggio[t].release=UINT64_MAX;
    for (int i=0; i<VOICES; i++) {
        Voice *v=e->voice[t]+i;
        if (!v->arpeggiated) continue;
        if (v->patch.slices.count) v->stage=IDLE;
        else release(v);
    }
}

static void live_release(Engine *e, LiveVoice *v) {
    if (v->played) v->played->end=e->tempo_clock;
    v->played=NULL;
    v->held=0;
    v->stroke=false;
    v->voice.pending.remaining=0;
    release(&v->voice);
}

void strum_release(Engine *e) {
    for (int i=0; i<VOICES; i++) {
        LiveVoice *v=e->live+i;
        if (!v->stroke) continue;
        if (e->midi) midi_out_live(e,(MidiEvent){MIDI_OFF,PAD_CHANNEL,v->key,0},v->track,0,i);
        live_release(e,v);
    }
}

static int rank_delay(int rank, int count, int span) {
    return count<2 ? 0 : (rank*span+(count-1)/2)/(count-1);
}

bool live_strum(Engine *e, int t, int inst, const int *note, int count, int gesture, int level, bool preview) {
    if (count<1 || count>VOICES || !track_enabled(&e->song,t) || !plucked(&e->song.instrument[inst])) return false;
    int slots[VOICES], n=0;
    for (int i=0; i<VOICES; i++) {
        LiveVoice *v=e->live+i;
        if (v->stroke || (!v->held && !v->played && (!v->voice.stage || v->voice.stage==TAIL))) slots[n++]=i;
    }
    if (n<count) return false;
    if (gesture&STRUM_STOP) for (int i=0; i<VOICES; i++) {
        LiveVoice *v=e->live+i;
        if (v->stroke && v->track==t && v->voice.instrument==inst) v->voice.patch.param[RELEASE]=17;
    }
    strum_release(e);
    if (e->midi) midi_out_sync(e);
    for (int j=0; j<count; j++) {
        int rank=gesture&STRUM_UP ? count-1-j : j;
        LiveVoice *v=e->live+slots[j];
        v->channel=PAD_CHANNEL;
        v->track=t;
        v->key=PADS+j;
        v->held=1;
        v->stroke=true;
        int delay=rank_delay(rank,count,(gesture&STRUM_MS)*MS);
        v->voice.pending=(struct Attack){delay+1,note[j],inst,level,0,gesture,j};
    }
    e->live_count=VOICES;
    e->stroke_due=1;
    NoteTake *a=e->take;
    if (!preview && a && a->track==t) {
        int i=a->count++;
        e->live[slots[0]].played=&a->note[i];
        a->note[i]=(Played){e->tempo_clock,0,note[0],inst,level};
        a->stroke[i]=(struct StrokeTake){gesture,count,{0}};
        for (int j=0; j<count; j++) a->stroke[i].note[j]=note[j];
        if (a->count==MAX_NOTES) { a->full=true; notes_finish(e); }
    }
    return true;
}

// A pending lane keeps playing its old voice. Replacement, reset and
// steals clear the embedded deadline along with that voice. Remaining
// is one-based so a zeroed lane never fires, even on stopped transport.
static int strokes(Engine *e, int n) {
    e->stroke_due=0;
    struct Attack *waiting[(TRACKS+1)*VOICES];
    int count=0;
    for (int t=0; t<=TRACKS; t++) for (int j=0; j<VOICES; j++) {
        LiveVoice *live=t==TRACKS ? e->live+j : NULL;
        Voice *v=live ? &live->voice : e->voice[t]+j;
        if (!v->pending.remaining) continue;
        // A tempo command on another track can shorten a stroke already
        // in flight. Clamp again before the common gate or step edge.
        if (!live) {
            TrackClock *clock=e->rhythm+t;
            uint64_t end=clock->strum_end;
            uint64_t frames=end>e->tempo_clock ? (end-e->tempo_clock+e->bpm-1)/e->bpm : 0;
            if (e->song.feel[t].timing) frames+=clock->delay;
            if (frames<(unsigned)v->pending.remaining) v->pending.remaining=frames ? frames : 1;
        }
        if (v->pending.remaining>1) {
            if (n>=v->pending.remaining) n=v->pending.remaining-1;
            waiting[count++]=&v->pending;
            continue;
        }
        struct Attack a=v->pending;
        int track=live ? live->track : t;
        v->pending.remaining=0;
        if (!track_enabled(&e->song,track) || !plucked(&e->song.instrument[a.inst])) continue;
        if (!live) {
            end_layers(e,t,v,false);
            if (!v->stage) reserve_voice(e,t,false);
        }
        attack(e,track,v,a.note,a.inst,a.level,EMPTY,a.gesture,a.index);
        v->gate=a.gate;
        if (live && e->midi)
            midi_out_live(e,(MidiEvent){MIDI_ON,PAD_CHANNEL,live->key,(a.level*127+50)/100},track,a.note,j);
    }
    for (int i=0; i<count; i++) if (waiting[i]->remaining) waiting[i]->remaining-=n;
    e->stroke_due=count;
    return n;
}

void live_event(Engine *e, MidiEvent event, int track, int inst, int note) {
    int ch=event.channel;
    if (event.type==MIDI_ON) arpeg_sync(e);
    bool keys=(e->arpeggios&(1<<track)) && e->song.arpeg[track].input==ARPEG_KEYS;
    if (e->arpeggios) arpeg_live(e,event,track,inst,note);
    if (e->midi) {
        midi_out_sync(e);
        if (event.type!=MIDI_ON) midi_out_live(e,event,track,note,0);
        else if (keys) midi_out_live(e,(MidiEvent){MIDI_OFF,ch,event.key,0},track,note,0);
    }
    if (event.type==MIDI_RESET) {
        if (ch!=PAD_CHANNEL) {
            memset(e->pedal,0,sizeof e->pedal);
            memset(e->bend,0,sizeof e->bend);
        }
        for (int i=0; i<VOICES; i++)
            if ((e->live[i].channel==PAD_CHANNEL)==(ch==PAD_CHANNEL)) live_release(e,&e->live[i]);
        return;
    }
    if (event.type==MIDI_PEDAL) e->pedal[ch]=event.value;
    if (event.type==MIDI_BEND) e->bend[ch]=event.value*200/8192;
    for (int i=0; i<VOICES; i++) {
        LiveVoice *v=&e->live[i];
        if (v->channel!=ch) continue;
        if (event.type==MIDI_BEND && v->voice.stage) {
            v->voice.pitch=e->bend[ch];
            tune(e,v->track,&v->voice);
        }
        if (event.type==MIDI_PEDAL && !event.value && !v->held) live_release(e,v);
        if ((event.type==MIDI_ON || event.type==MIDI_OFF) && v->key==event.key) {
            v->held=0;
            if (event.type==MIDI_ON || ch==PAD_CHANNEL || !e->pedal[ch]) live_release(e,v);
        }
    }
    if (keys || event.type!=MIDI_ON || !track_enabled(&e->song,track)) return;
    LiveVoice *pick=NULL;
    for (int i=0; i<VOICES; i++) {
        LiveVoice *v=&e->live[i];
        if (v->stroke) continue;
        if (!pick) pick=v;
        if (!v->voice.stage && !v->played) { pick=v; break; }
        if ((v->voice.stage==TAIL && pick->voice.stage!=TAIL) ||
            ((v->voice.stage==TAIL)==(pick->voice.stage==TAIL) && v->voice.serial<pick->voice.serial))
            pick=v;
    }
    if (!pick) return;
    live_release(e,pick);
    *pick=(LiveVoice){.track=track,.channel=ch,.key=event.key,.held=1};
    int level=(event.value*100+63)/127;
    start_voice(e,track,&pick->voice,note,inst,level,EMPTY);
    if (e->midi) midi_out_live(e,event,track,note,pick-e->live);
    if (ch!=PAD_CHANNEL && e->bend[ch]) {
        pick->voice.pitch=e->bend[ch];
        tune(e,track,&pick->voice);
    }
    e->live_count=VOICES;
    NoteTake *a=e->take;
    if (a && a->track==track) {
        pick->played=&a->note[a->count++];
        *pick->played=(Played){e->tempo_clock,0,note,inst,level};
        if (a->count==MAX_NOTES) { a->full=true; notes_finish(e); }
    }
}

void engine_stop(Engine *e) {
    if (e->variation) apply_variation(e);
    if (e->looper) looper_transport(e->looper,false);
    if (e->midi) midi_out_stop(e);
    if (e->arranged) {
        scene_restore(&e->song,&e->original,true,0);
        e->bpm=e->song.bpm;
    }
    e->arranged=e->finished=false;
    e->slot=e->queued=EMPTY;
    e->scene_row=e->scene_mute=e->transpose=0;
    e->fade_units=0;
    e->audition=NULL;
    e->preview.count=0;
    e->chord=EMPTY;
    notes_finish(e);
    memset(e->upstroke,0,sizeof e->upstroke);
    memset(e->last_pitch,0,sizeof e->last_pitch);
    memset(e->live,0,sizeof e->live);
    for (int t=0; t<TRACKS; t++) e->delayed[t].count=0;
    e->live_count=e->stroke_due=0;
    e->arpeggios=0;
    e->idle_clock=0;
    e->playing=false;
    e->practice=(ClickClock){0};
    e->click_left=e->click_delay=0;
    e->enabled=e->song.enabled;
    e->pending=0;
    memset(e->amp,0,sizeof e->amp);
    e->steals=0;
    memset(e->stem,0,sizeof e->stem);
    memset(e->peak,0,sizeof e->peak);
    if (e->writing) {
        pad_finish(e);
        Automation *a=&e->pass;
        Performance off={0};
        if (!e->write_track && a->count && a->count<MOVES && e->song_step+1<MAX_STEPS &&
            memcmp(&a->move[a->count-1].fx,&off,sizeof off))
            a->move[a->count++]=(Move){e->song_step+1,off};
        e->writing=false;
        e->pass_ready=true;
    }
    if (e->tape.pcm && !e->tape.done) { e->tape.frames=0; e->tape.done=true; }
    e->write_track=0;
    e->pads_active=false;
    memset(e->pad,0,sizeof e->pad);
    memset(&e->bus,0,sizeof e->bus);
    e->recording.length=0;
    memset(e->voice,0,sizeof e->voice);
    memset(e->foley,0,sizeof e->foley);
    e->foleys=0;
    memset(e->input,0,sizeof e->input);
    memset(e->mod,0,sizeof e->mod);
}

void engine_init(Engine *e, const Song *song, const Bank *bank) {
    memset(e,0,sizeof *e);
    for (int i=0; i<SINE_SIZE; i++) e->sine[i]=sin(TAU*i/SINE_SIZE);
    sound_tables(e);
    e->click.level=CLICK_DEFAULT;
    e->song=*song;
    e->slot=e->queued=EMPTY;
    e->chord=EMPTY;
    e->enabled=song->enabled;
    e->bank=bank;
    e->bpm=song->bpm;
    e->loop_phrase=EMPTY;
}

// Apply edits between blocks. Preserve a short stereo correction on the
// master so even a held sample can stop without retaining any voice or send.
void engine_tracks(Engine *e) {
    int mask=e->song.enabled, changed=mask^e->enabled;
    Bus *b=&e->bus;
    e->pending&=mask;
    b->active.mute&=mask;
    b->active.solo&=mask;
    for (int t=0; t<TRACKS; t++) if (changed&(1<<t)) {
        if (track_enabled(&e->song,t)) {
            if (e->playing) {
                const int *p=e->song.source[t].param;
                if (p[SOURCE_TYPE]==LOOP && p[L_JOIN] && e->loop_phrase==EMPTY) {
                    generator_reset(e,t);
                    continue;
                }
                e->pending|=1<<t;
                b->mute[t]=1; // Hold silence until the grid, then use the normal fade.
            }
            continue;
        }
        for (int c=0; c<2; c++) {
            b->residual[c]=b->residual[c]*(b->fade/256.f)+e->stem[t][c];
            e->stem[t][c]=b->send[t][c]=0;
        }
        b->fade=256;
        b->source_fade[t]=0;
        if (e->audition && e->audition->track==t) e->audition=NULL;
        e->peak[t]=b->mute[t]=0;
        e->delayed[t].count=e->rhythm[t].repeats=0;
        e->independent&=~(1<<t);
        memset(e->amp+t,0,sizeof e->amp[t]);
        memset(e->voice[t],0,sizeof e->voice[t]);
        e->generator[t]=(Generator){0};
        e->foley[t]=(Foley){0};
        e->foleys&=~(1<<t);
        if (e->arpeggios&(1<<t)) arpeg_reset(e,t);
        signals_clear(e,t);
        // Preserve the shared bus destinations on track zero.
        memset(e->mod[t],0,MOD_TIME*sizeof(float));
        memset(e->mod[t]+MOD_BRIGHT,0,(DESTS-MOD_BRIGHT)*sizeof(float));
        if (e->take && e->take->track==t) notes_finish(e);
        if (e->recording.track==t) e->recording.length=0;
        for (int i=0; i<e->live_count; i++)
            if (e->live[i].track==t) e->live[i]=(LiveVoice){0};
    }
    e->enabled=mask;
    if (e->midi) midi_out_sync(e);
}

void engine_play(Engine *e, int row, int track, int loop_phrase) {
    engine_play_slot(e,row,track,loop_phrase,0);
}

void engine_play_slot(Engine *e, int row, int track, int loop_phrase, int slot) {
    engine_stop(e);
    if (e->looper) looper_transport(e->looper,true);
    e->playing=true;
    e->bpm=e->song.bpm;
    e->frame=0;
    if (loop_phrase==EMPTY && e->song.arrangement.length) {
        arrangement_start(e,slot);
        row=e->scene_row;
        e->enabled=e->song.enabled;
        for (int t=0; t<TRACKS; t++) e->bus.mute[t]=(e->scene_mute>>t)&1;
    }
    e->song_step=-1;
    if (!e->arranged) for (int i=0; i<row; i++) e->song_step+=STEPS*row_bars(&e->song,i);
    e->first_step=e->song_step+1;
    e->move=0;
    e->frame=e->serial=e->tempo_clock=0;
    memset(e->struck,0,sizeof e->struck);
    if (!e->arranged) {
        e->fight_units=(int64_t)e->first_step*STEP_UNITS;
        e->fight_frames=e->fight_units/(double)e->bpm;
    }
    if (e->midi) memset(e->midi->released,0,sizeof e->midi->released);
    update_chord(e);
    e->next_orbit=e->next_free=e->next_track=e->next_note=UINT64_MAX;
    e->independent=e->edges=e->bar_step=0;
    e->row=row;
    e->chain_row=0;
    e->step=-1;
    e->tick=TICKS-1;
    e->clock=PERIOD;
    e->loop_phrase=loop_phrase;
    e->track=track;
    restart_tracks(e);
}

void restart_tracks(Engine *e) {
    memset(e->passes,0,sizeof e->passes);
    e->next_repeat=UINT64_MAX;
    e->arpeggios=0;
    e->next_arpeg=UINT64_MAX;
    for (int i=0; i<LFOS; i++)
        e->lfo[i]=(LfoState){.rng=0x37af501du*(i+1)^e->song.seed};
    for (int t=0; t<TRACKS; t++) {
        if (track_enabled(&e->song,t)) generator_reset(e,t);
        else e->generator[t]=(Generator){0};
    }
}

void engine_record(Engine *e, int track, int length, unsigned id) {
    if (!e->playing || e->loop_phrase!=EMPTY || (unsigned)track>=TRACKS ||
        !track_enabled(&e->song,track) || !e->song.source[track].param[SOURCE_TYPE] ||
        e->song.source[track].param[SOURCE_TYPE]==LOOP || length<1 || length>TAKE) return;
    Recording *r=&e->recording;
    r->id=id;
    r->track=track;
    r->length=length;
    r->count=0;
    for (int i=0; i<length; i++) for (int k=0; k<VOICES; k++) r->step[i][k]=empty_step;
}

// Keep legacy streams stable and allocate disjoint IDs beyond the original bank.
static int stream_id(int t, int p) {
    return p<LEGACY_IDS ? t*LEGACY_IDS+p : TRACKS*LEGACY_IDS+(p-LEGACY_IDS)*TRACKS+t;
}

// Draw once per lane and pass. Address the random stream by musical
// position so muting, block sizes and other lanes cannot move the draw.
static bool accepts(const Engine *e, int t, int p, int step, int k, StepRule r) {
    uint32_t pass=e->passes[t][p];
    switch (r.condition) {
    case CHANCE: {
        uint32_t seed=e->song.seed*0x9e3779b9u ^ pass*0x85ebca6bu ^
                      ((stream_id(t,p)*STEPS+step)*VOICES+k)*0xc2b2ae35u;
        return random_word(&seed)%100<r.a;
    }
    case EVERY: return (pass-1)%r.b+1==r.a;
    case FIRST_PASS: return pass==1;
    case LATER_PASS: return pass>1;
    case ON_FILL: return e->fill;
    case NO_FILL: return !e->fill;
    default: return true;
    }
}

// Draw independently of humanisation, rule chance and generator streams.
// A fill borrows one real attack, never its effects, offsets or ratchets.
static unsigned density_roll(const Engine *e, int t, int p, int step, int k) {
    uint32_t seed=e->song.seed*0x9e3779b9u ^ e->passes[t][p]*0x85ebca6bu ^
                  ((stream_id(t,p)*STEPS+step)*(VOICES+1)+k)*0x27d4eb2du;
    return random_word(&seed)%PAD_RANGE;
}

static void tracker_fill(Engine *e, int t, int p, int step, int density) {
    if (density<=0 || (int)density_roll(e,t,p,step,VOICES)>=density) return;
    for (int k=0; k<VOICES; k++) {
        const Step *f=&e->song.phrase[p][step][k];
        if (f->note!=EMPTY || f->fx!=NONE) return;
    }
    for (int j=1; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
        const Step *f=&e->song.phrase[p][(step+STEPS-j)%STEPS][k];
        if ((unsigned)f->note<OFF) {
            e->rhythm[t].fill=make_step(f->note,f->instrument,f->level,GATE,TICKS,0);
            return;
        }
    }
}

// Fixed, latest-first list. Subdivide the interval left after a tick
// offset in straight time, then map each deadline through swing and speed.
static void plan_step(Engine *e, int t, int p, int step, int beat, bool roll) {
    TrackClock *c=e->rhythm+t;
    c->skip=c->repeats=0;
    c->fill=empty_step;
    if (p==EMPTY) return;
    // A track enabled mid-phrase joins its first pass immediately.
    if (!step || !e->passes[t][p]) e->passes[t][p]++;
    int density=pad_axis(c->steer,1);
    if (density>0) tracker_fill(e,t,p,step,density);
    for (int k=0; k<VOICES; k++) {
        StepRule r=e->song.rule[p][step][k];
        if (r.condition && !accepts(e,t,p,step,k,r)) { c->skip|=1<<k; continue; }
        const Step *f=&e->song.phrase[p][step][k];
        if (density<0 && (unsigned)f->note<OFF && (int)density_roll(e,t,p,step,k)<-density) {
            c->skip|=1<<k;
            continue;
        }
        if (!roll || !r.hits || (unsigned)f->note>=OFF) continue;
        c->phrase=p;
        c->position=step;
        c->beat=beat;
        uint64_t end=(local_step(e,t)+1)*STEP_UNITS;
        unsigned gap=(TICKS-f->offset)*TICK_UNITS/r.hits;
        for (int h=1; h<r.hits; h++) {
            uint64_t due=track_deadline(&e->song,t,end-(r.hits-h)*gap);
            int i=c->repeats++;
            while (i && due>=c->repeat[i-1].due) {
                c->repeat[i]=c->repeat[i-1];
                i--;
            }
            c->repeat[i]=(Repeat){due,k,h};
            if (due<e->next_repeat) e->next_repeat=due;
        }
    }
}

// Lane pairs 1/2, 3/4, 5/6 carry independent lines. Only an explicit
// one-tick overlap can donate a voice. The higher lane still awaits its
// gate decrement in voice_tick. A fresh arrival cannot donate again.
static bool link_voice(Engine *e, int t, int k, int note, int inst, int level, int offset) {
    Instrument *a=e->song.instrument+inst;
    const uint8_t *p=a->orch.value;
    Voice *dst=&e->voice[t][k];
    for (int i=0; i<2; i++) {
        int lane=k^i;
        Voice *v=&e->voice[t][lane];
        if (!v->stage || v->stage==TAIL || v->owner || v->arpeggiated ||
            v->gate!=1+(lane>k) || v->patch.orch.model!=a->orch.model || v->bow.joined==e->frame) continue;
        if (i && !offset && !v->bow.offset) continue;
        const uint8_t *old=v->patch.orch.value;
        int model=a->orch.model;
        if (model==ORCH_BOW) {
            if (old[BOW_BODY]!=p[BOW_BODY] || old[PLAYERS]!=p[PLAYERS] ||
                !!old[BOW_RING]!=!!p[BOW_RING]) continue;
        } else if (old[WIND_COLOR]!=p[WIND_COLOR] || old[WIND_REGISTER]!=p[WIND_REGISTER] ||
                   v->patch.param[TYPE]!=a->param[TYPE]) continue;
        end_layers(e,t,v,false);
        if (v!=dst) {
            end_layers(e,t,dst,false);
            memcpy(dst,v,model==ORCH_BOW ? offsetof(Voice,bow)+sizeof(Bow) :
                   model==ORCH_JET ? offsetof(Voice,wind)+sizeof v->wind : offsetof(Voice,wind.jet));
            v->stage=IDLE;
            v->gate=v->effect=0;
        }
        Bow *b=&dst->bow;
        b->joined=e->frame;
        b->previous=fmin(.45,dst->increment);
        b->old_mip=b->mip;
        memcpy(b->old,b->phase,sizeof b->old);
        b->cross=144;
        b->prior_level=dst->level;
        if (model==ORCH_BOW) {
            b->mix=.22f+.007f*p[BOW_POSITION];
            b->spread=.00003466f*a->param[SECTION_SPREAD];
        }
        dst->patch=*a;
        dst->instrument=inst;
        dst->note=note;
        dst->level=level;
        dst->serial=++e->serial;
        dst->pitch=dst->arp=dst->gate=0;
        dst->base=0;
        tune(e,t,dst);
        dst->increment=dst->base*exp2f(e->mod[t][MOD_PITCH]);
        if (model==ORCH_LIP) {
            struct Wind *w=&dst->wind;
            if (w->remaining) b->previous=fmin(.45,b->previous*(1+w->slide));
            w->remaining=p[WIND_EXTRA]*144;
            if (w->remaining) {
                w->slide=b->previous/dst->increment-1;
                w->step=-w->slide/w->remaining;
            }
        }
        dst->steady=false;
        coefficients(e,t,dst,false);
        return true;
    }
    return false;
}

static void start_step(Engine *e, int t, int k, Voice *v, int phrase, int step, int tick, int beat, int hit, int skip, const Step *fill, const struct Attack *stroke) {
    if (phrase==EMPTY && !tick && step==0) {
        end_layers(e,t,v,false);
        release(v);
    }
    const Step *f=phrase==EMPTY || (skip&(1<<k)) ? &empty_step : &e->song.phrase[phrase][step][k];
    StepRule r=phrase==EMPTY ? (StepRule){0} : e->song.rule[phrase][step][k];
    if (!tick && !k && !hit && fill && fill->note!=EMPTY && !(skip&1)) {
        f=fill;
        r=(StepRule){0};
    }
    if (hit) {
        if ((unsigned)f->note>=OFF || hit>=r.hits) return;
        tick=f->offset;
    }
    if (v->owner && ((unsigned)f->note>=OFF || f->offset!=tick)) {
        return;
    }
    if (!tick && v->arp) { v->arp=0; tune(e,t,v); }
    if (!tick) v->effect=NONE;
    if ((unsigned)f->note<OFF && f->offset!=tick) return;
    if (tick && (unsigned)f->note>=OFF) return;
    if (f->note==OFF) { v->pending.remaining=0; end_layers(e,t,v,false); release(v); }
    else if (f->note!=EMPTY) {
        bool lock=e->song.source[t].param[LOCK] && !e->song.instrument[f->instrument].slices.count;
        for (int i=0; i<e->song.pad_count[t]; i++)
            if (f->instrument==e->song.pads[t][i]) lock=false;
        const Harmony *h=&e->song.harmony[t];
        int note=f->note;
        bool pads=fixed_pads(e->song.instrument[f->instrument].orch.model);
        if (!pads && e->transpose && !e->song.instrument[f->instrument].slices.count &&
            e->song.instrument[f->instrument].param[TYPE]!=DRUM) {
            note+=e->transpose;
            note=wrap_note(&e->song,note);
        }
        unsigned steer=e->rhythm[t].steer;
        if (!pads && steer) note=tracker_pitch(&e->song,note,steer);
        if (!pads && lock && !(h->follow && current_chord(e))) note=snap_note(&e->song,note);
        if (!pads && (h->follow || h->role)) note=follow_note(e,t,note);
        int level=velocity(e,t,f->level,beat);
        if (steer) level=steer_level(level,pad_axis(steer,3)/(float)PAD_RANGE);
        if (r.hits && r.ramp) {
            int last=r.hits-1, i=r.ramp==RAMP_UP ? hit : last-hit;
            level=(level*(last+i)+last)/(2*last);
        }
        if (stroke) {
            v->pending=*stroke;
            v->pending.note=note;
            v->pending.level=level;
            e->stroke_due=1;
            return;
        }
        const Orchestra *o=&e->song.instrument[f->instrument].orch;
        if (!expressive(o->model) || o->value[STROKE]!=(o->model==ORCH_BOW ? LEGATO : SLURRED) || r.hits || !link_voice(e,t,k,note,f->instrument,level,f->offset))
            trigger(e,t,v,note,f->instrument,level,EMPTY);
        if (expressive(o->model)) v->bow.offset=f->offset;
#ifdef TUTORIAL_TEST
        extern void tutorial_attack(const Engine *, int, int, StepRule, int);
        tutorial_attack(e,t,f->fx,r,hit);
#endif
        if (!pads) layer_note(e,t,v);
    }
    // The roll owns retrigger timing. The final hit releases at the
    // next grid step, even for an otherwise sustained synth or MIDI key.
    v->effect=r.hits && f->fx==RETRIG ? NONE : f->fx;
    v->value=f->value;
    if (v->effect==GATE) v->gate=v->value;
    if (r.hits && (unsigned)f->note<OFF) {
        // Bound every gate so cancelling a roll mid-step cannot leave
        // the previous hit held. Fractional hits round up to a tick.
        int left=((TICKS-f->offset)*(r.hits-hit)+r.hits-1)/r.hits;
        if (!v->gate || v->gate>left) v->gate=left;
    }
}

// ROOT and BASS take their attack from the chord boundary, independent
// of the source rhythm. A drone keeps its original pair until stopped.
static bool role_tick(Engine *e, int t) {
    const Harmony *h=&e->song.harmony[t];
    Generator *g=&e->generator[t];
    const Chord *c=current_chord(e);
    int root=12*(h->octave+1)+(e->song.root+(c ? c->degree : 0))%12;
    const Tuning *a=&e->song.tuning;
    int fifth=7;
    if (degree_mode(a)) {
        int degree=c ? nearest_degree(a,c->degree*100) : 0;
        root=role_note(&e->song,e->song.root+degree,h->octave);
        fifth=nearest_degree(a,700);
    }
    int inst=e->song.source[t].param[PATCH_ID];
    int anchor=h->role==ROLE_DRONE ? 12*(h->octave+1)+e->song.root%12 : root;
    int quality=c && h->role!=ROLE_DRONE ? c->quality : EMPTY;
    if (h->role!=g->role || anchor!=g->role_root || quality!=g->role_quality || inst!=g->role_patch) {
        g->role=h->role;
        g->role_root=anchor;
        g->role_quality=quality;
        g->role_patch=inst;
        note_off(e,t);
        if (!h->role) return false;
        Voice *v=allocate(e,t,false);
        trigger(e,t,v,root,inst,velocity(e,t,85,e->bar_step),EMPTY);
        if (h->role==ROLE_BASS) {
            v->gate=4*TICKS;
            g->bass_frame=e->frame;
        }
        if (h->role==ROLE_DRONE) note_on(e,t,wrap_note(&e->song,root+fifth),inst,65);
        return true;
    }
    return h->role==ROLE_ROOT || h->role==ROLE_DRONE;
}

static void voice_tick(Engine *e, int t, bool tracker, int phrase, int step, int tick, int beat, int skip, const Step *fill) {
    int g=tracker && phrase!=EMPTY ? e->song.strum[phrase][step] : 0;
    int inst=0, count=0, mask=0, span=(g&STRUM_MS)*MS;
    if (g && (!fill || fill->note==EMPTY) && !strum_conflict(&e->song,t,phrase,step,&inst)) {
        int ticks=TICKS-tick;
        for (int k=0; k<VOICES; k++) {
            Step f=e->song.phrase[phrase][step][k];
            if (f.note==EMPTY || f.offset!=tick || (skip&(1<<k))) continue;
            if (ticks>f.value) ticks=f.value;
            mask|=1<<k;
            count++;
        }
        if (count) {
            uint64_t start=local_step(e,t)*STEP_UNITS+tick*TICK_UNITS;
            uint64_t end=track_deadline(&e->song,t,start+ticks*TICK_UNITS);
            uint64_t due=track_deadline(&e->song,t,start);
            e->rhythm[t].strum_end=end;
            int limit=(end-due)/e->bpm-1;
            // Already queued jittered ticks can arrive before their
            // nominal spacing, especially across two unequal swing halves.
            const NoteQueue *q=e->delayed+t;
            for (int i=q->count-1; i>=0; i--) {
                const Delayed *next=q->event+i;
                if (next->tick==EMPTY || next->hit) continue;
                if (!next->tick || next->tick>=tick+ticks) {
                    int available=(int)(next->frame-e->frame)-1;
                    if (limit>available) limit=available;
                    break;
                }
            }
            if (span>limit) span=limit>0 ? limit : 0;
        }
    }
    int rank=0, index=0;
    for (int k=0; k<VOICES; k++) {
        Voice *v=&e->voice[t][k];
        if (v->pending.remaining && (!tick || --v->pending.gate<=0)) v->pending.remaining=0;
        if (count && (g&STRUM_STOP) && v->stage && v->instrument==inst) {
            if (v->stage==TAIL) { v->age=0; v->release_start=v->env; }
            v->patch.param[RELEASE]=17;
            release(v);
        }
        if (v->gate && !--v->gate) { end_layers(e,t,v,false); release(v); }
        if (tracker) {
            struct Attack a={0};
            if (mask&(1<<k)) {
                int j=g&STRUM_UP ? count-1-rank : rank;
                a=(struct Attack){1+rank_delay(j,count,span),0,inst,0,e->song.phrase[phrase][step][k].value,g,index};
                rank++;
            }
            if (count && e->song.phrase[phrase][step][k].note!=EMPTY) index++;
            start_step(e,t,k,v,phrase,step,tick,beat,0,skip,fill,a.remaining ? &a : NULL);
        }
        if (!v->stage) continue;
        int x=v->value & 255, delta=x>=128 ? x-256 : x;
        if (v->effect==CUT && tick==x) { end_layers(e,t,v,true); v->stage=IDLE; v->env=0; }
        if (!tick) continue;
        switch (v->effect) {
        case ARP:
            v->arp=tick%3==1 ? x>>4 : tick%3==2 ? x&15 : 0;
            if (e->song.harmony[t].follow && current_chord(e))
                v->arp=follow_note(e,t,v->note+v->arp)-v->note;
            else if (e->song.source[t].param[LOCK])
                v->arp=snap_note(&e->song,v->note+v->arp)-v->note;
            tune(e,t,v);
            break;
        case PITCH:
            v->pitch=clamp(v->pitch+delta,-4800,4800);
            tune(e,t,v);
            break;
        case VOLUME: v->level=clamp(v->level+delta,0,100); break;
        case RETRIG:
            if (x && tick%x==0) {
                int note=e->song.harmony[t].follow ? follow_note(e,t,v->note) : v->note;
                trigger(e,t,v,note,v->instrument,v->level,EMPTY);
                layer_note(e,t,v);
                v->effect=RETRIG;
                v->value=x;
            }
            break;
        }
    }
}

static void tracker_event(Engine *e, int t, const Delayed *a) {
    if (a->hit) start_step(e,t,a->stream,&e->voice[t][a->stream],a->phrase,a->step,0,a->beat,a->hit,0,NULL,NULL);
    else voice_tick(e,t,true,a->phrase,a->step,a->tick,a->beat,a->skip,&a->note);
}

static void schedule(Engine *e, int t, Delayed event) {
    TrackClock *c=e->rhythm+t;
    if (!e->song.feel[t].timing) { tracker_event(e,t,&event); return; }
    event.frame=e->frame+c->delay;
    if (event.frame<c->last_due) event.frame=c->last_due;
    c->last_due=event.frame;
    postpone(e,t,event);
}

static void repeats(Engine *e) {
    e->next_repeat=UINT64_MAX;
    for (int t=0; t<TRACKS; t++) {
        TrackClock *c=e->rhythm+t;
        if (!track_enabled(&e->song,t) || (e->arpeggios&(1<<t))) c->repeats=0;
        while (c->repeats) {
            Repeat a=c->repeat[c->repeats-1];
            if (a.due>e->tempo_clock) {
                if (a.due<e->next_repeat) e->next_repeat=a.due;
                break;
            }
            c->repeats--;
            schedule(e,t,(Delayed){.phrase=c->phrase,.step=c->position,.beat=c->beat,.stream=a.lane,.hit=a.hit});
        }
    }
}

static void pending_notes(Engine *e) {
    e->next_note=UINT64_MAX;
    for (int t=0; t<TRACKS; t++) {
        NoteQueue *q=&e->delayed[t];
        while (q->count) {
            const Delayed *a=&q->event[q->count-1];
            if (a->frame>e->frame) {
                if (a->frame<e->next_note) e->next_note=a->frame;
                break;
            }
            q->count--;
            if (e->arpeggios&(1<<t)) continue;
            if (a->tick==EMPTY) play_generated(e,t,a->note,a->stream);
            else tracker_event(e,t,a);
        }
    }
}

static void tick_tracks(Engine *e, bool boundary) {
    track_edges(e,boundary);
    int ready=e->enabled & ~e->pending;
    for (int t=0; t<TRACKS; t++) if (ready&(1<<t)) {
        if (e->generator[t].scene.type==LOOP) continue;
        bool arpeg=e->arpeggios&(1<<t);
        int role=arpeg ? ROLE_OFF : e->song.harmony[t].role;
        bool skip=role==ROLE_ROOT || role==ROLE_DRONE;
        if (!arpeg && boundary && (role || e->generator[t].role) && (e->loop_phrase==EMPTY || t==e->track))
            skip=role_tick(e,t);
        if (!(e->edges&(1<<t))) continue;
        bool tracker=e->loop_phrase!=EMPTY || !e->song.source[t].param[SOURCE_TYPE];
        TrackClock *c=&e->rhythm[t];
        int tick=local_tick(e,t), step=e->step, phrase=EMPTY;
        if (tracker) {
            bool local=e->independent&(1<<t);
            if (local) step=c->step%STEPS;
            if (e->loop_phrase>=LOOP_CHAIN) {
                int chain=e->song.order[e->row][t];
                if (t==e->track && chain!=EMPTY) {
                    int pos=e->loop_phrase-LOOP_LINK;
                    if (e->loop_phrase==LOOP_CHAIN) {
                        int n=STEPS;
                        while (n>1 && e->song.chain[chain][n-1]==EMPTY) n--;
                        pos=local_step(e,t)/STEPS%n;
                    }
                    if ((unsigned)pos<STEPS) phrase=e->song.chain[chain][pos];
                }
            } else if (e->loop_phrase!=EMPTY) phrase=t==e->track ? e->loop_phrase : EMPTY;
            else phrase=phrase_index(&e->song,t,local ? c->row : e->row,local ? c->pos : e->chain_row);
            // Tempo follows the swung grid, never human jitter or roles.
            if (phrase!=EMPTY && !tick && !e->tempo_lock && !e->arranged) for (int k=0; k<VOICES; k++) {
                const Step *f=&e->song.phrase[phrase][step][k];
                if (f->fx==TEMPO) e->bpm=f->value;
            }
        }
        int beat=e->bar_step;
        if (tracker && (e->independent&(1<<t)))
            beat=c->step*4/track_rate(&e->song,t)%bar_steps(&e->song);
        if (tracker && !tick) {
            c->steer=tracker_pad(e,t,boundary);
            plan_step(e,t,phrase,step,beat,!arpeg && !skip);
        }
        if (arpeg) {
            arpeg_tick(e,t,phrase,step,tick);
            continue;
        }
        if (skip) continue;
        if (tracker && e->song.feel[t].timing) {
            if (!tick) {
                c->delay=jitter(e,t);
                if (c->repeats) {
                    // Leave room after the last repeat even on a short
                    // swung step.
                    uint64_t end=track_deadline(&e->song,t,(local_step(e,t)+1)*STEP_UNITS);
                    uint64_t limit=(end-c->repeat[0].due)/(2*e->bpm);
                    if (c->delay>limit) c->delay=limit;
                }
                // A very late preceding step can overlap an entire short
                // step. Shift the roll and any following step as units
                // until caught up. Its last attack needs at least one
                // audio frame before the next tick can close its MIDI gate.
                bool overlap=c->last_due>=e->frame+c->delay && e->frame;
                c->rolling=c->repeats || (phrase!=EMPTY && e->song.strum[phrase][step]) || (c->rolling && overlap);
                if (c->rolling && overlap) c->delay=c->last_due-e->frame+1;
            }
            schedule(e,t,(Delayed){.phrase=phrase,.step=step,.tick=tick,.beat=beat,.skip=c->skip,.note=c->fill});
        } else voice_tick(e,t,tracker,phrase,step,tick,beat,c->skip,&c->fill);
    }
}

static void tick(Engine *e) {
    if (++e->tick==TICKS) {
        e->tick=0;
        if (++e->step==STEPS) {
            e->step=0;
            if (e->loop_phrase==EMPTY) advance_order(&e->song,&e->row,&e->chain_row);
            if (!e->row && !e->chain_row && e->tempo_clock>=TICK_UNITS && !e->arranged && !e->borrowed) battle_wrap(e);
        }
        e->bar_step=e->tempo_clock/STEP_UNITS%bar_steps(&e->song);
        if (!e->bar_step) update_chord(e);
        if (e->pending) {
            for (int t=0; t<TRACKS; t++) if (e->pending&(1<<t)) generator_reset(e,t);
            e->pending=0;
        }
    }
    tick_tracks(e,true);
}

static void envelope(Voice *v, const int *p) {
    int attack=p[ATTACK]*MS, decay=p[DECAY]*MS, release=p[RELEASE]*MS;
    float sustain=p[SUSTAIN]*0.01f;
    if (v->stage==RISE) {
        if (++v->age<attack) { v->env=(float)v->age/attack; return; }
        v->age=0;
        v->stage=FALL;
        v->env=1;
        if (attack) return;
    }
    if (v->stage==FALL) {
        if (++v->age<decay) { v->env=1-(1-sustain)*v->age/decay; return; }
        v->env=sustain;
        v->stage=HOLD;
    } else if (v->stage==TAIL) {
        if (++v->age<release) v->env=v->release_start*(1-(float)v->age/release);
        else { v->stage=IDLE; v->env=0; }
    }
}

// Reduce to within pi/256 of a table entry. Angle addition with a short
// Taylor residual keeps double precision through both stages of FM.
static inline double sine(const Engine *e, double x) {
    int i=(int)(x*(SINE_SIZE/TAU)+(x<0 ? -0.5 : 0.5));
    double d=x-i*(TAU/SINE_SIZE), z=d*d;
    double s=d*(1+z*(-1.0/6+z*(1.0/120)));
    double c=1+z*(-0.5+z*(1.0/24-z*(1.0/720)));
    return e->sine[i&(SINE_SIZE-1)]*c+e->sine[(i+SINE_SIZE/4)&(SINE_SIZE-1)]*s;
}

static inline float oscillator(const Engine *e, Voice *v, int type) {
    double x=v->phase;
    v->phase+=v->increment;
    if (v->phase>=1) v->phase-=floor(v->phase);
    switch (type) {
    case SINE: return sine(e,TAU*x);
    case PULSE: return x<v->coeff[DUTY] ? 1 : -1;
    case SAW: return 2*x-1;
    case TRIANGLE: return 1-4*fabs(x-0.5);
    case NOISE:
        v->noise^=v->noise<<13;
        v->noise^=v->noise>>17;
        v->noise^=v->noise<<5;
        return (v->noise&65535)/32767.5f-1;
    case FM: return sine(e,TAU*x+v->coeff[DEPTH]*sine(e,TAU*x*v->patch.param[RATIO]));
    default: return 0;
    }
}

// Four trapezoidal one-poles. Solve the feedback loop at the current
// sample rather than adding a delay. Loop gain stays below the four-pole
// oscillation threshold of 4, even at the highest cutoff.
static inline float ladder(PatchFilter *f, int ch, float x) {
    float *z=f->z[ch], g=f->g, k=f->feedback;
    float memory=((z[0]*g+z[1])*g+z[2])*g+z[3];
    float gg=g*g;
    x=x/(1+.32f*fabsf(x));
    x=(x*(1+.55f*k)-k*(1-g)*memory)/(1+k*gg*gg);
    for (int i=0; i<4; i++) {
        float d=g*(x-z[i]);
        x=z[i]+d;
        z[i]=x+d;
    }
    return x;
}

static inline float response(int mode, float x, float low, float band, float k, float warm) {
    switch (mode) {
    case HP: return x-low-k*band;
    case BP: return band;
    case NOTCH: return x-k*band;
    case LADDER: return warm;
    default: return low;
    }
}

static inline float filtered(Voice *v, int ch, float x) {
    PatchFilter *f=&v->filter;
    if (f->mode==LADDER && !f->fade) return ladder(f,ch,x);
    const float *c=v->coeff;
    float diff=x-v->low[ch];
    float band=c[A1]*v->band[ch]+c[A2]*diff;
    float low=v->low[ch]+c[A2]*v->band[ch]+c[A3]*diff;
    v->band[ch]=2*band-v->band[ch];
    v->low[ch]=2*low-v->low[ch];
    if ((v->patch.param[TYPE]>=PLUCK || f->mode) && fabsf(low)+fabsf(band)<1e-20f && !x)
        v->band[ch]=v->low[ch]=0;
    if (!f->mode && !f->fade) return low;
    if (!f->fade) return response(f->mode,x,low,band,f->k,0);
    float warm=f->mode==LADDER || f->previous==LADDER ? ladder(f,ch,x) : 0;
    float y=response(f->mode,x,low,band,f->k,warm);
    float old=response(f->previous,x,low,band,f->k,warm);
    return y+(old-y)*(f->fade*(1.f/CONTROL));
}

static inline void filter_step(PatchFilter *f, bool moving) {
    if (f->fade) f->fade--;
    if (moving) {
        f->g+=f->dg;
        f->feedback+=f->df;
        f->k+=f->dk;
    }
}

// Finish a crossfade before accepting another change. Both channels use
// the same ramp. Never bring an old ladder or SVF tail back into the mix.
static void switch_filter(Voice *v, int mode) {
    PatchFilter *f=&v->filter;
    if (f->fade) return;
    if (mode==LADDER) memset(f->z,0,sizeof f->z);
    if (f->mode==LADDER) {
        memset(v->band,0,sizeof v->band);
        memset(v->low,0,sizeof v->low);
    }
    v->cache=0;
    f->previous=f->mode;
    f->mode=mode;
    f->fade=CONTROL;
}

// Clear decaying ladder tails once per control block, before they can
// fall into subnormal arithmetic. Do not tie the threshold to callback size.
static void ladder_clean(PatchFilter *f) {
    for (int ch=0; ch<2; ch++) for (int i=0; i<4; i++)
        if (fabsf(f->z[ch][i])<1e-20f) f->z[ch][i]=0;
}

static void mix_loop(Engine *e, int t, float out[][2], int n) {
    float raw[CONTROL][2];
    loop_block(e,t,raw,n);
    LoopPlayer *l=&e->player[t];
    if (!l->started || !l->bpm || l->done) return;
    Voice *v=&l->filter;
    const Instrument *a=&e->song.instrument[e->song.source[t].param[PATCH_ID]];
    if (!v->stage || !(e->frame%CONTROL)) {
        if (!v->stage || v->patch.param[TRIM]!=a->param[TRIM] ||
            memcmp(v->patch.param+GAIN,a->param+GAIN,(RESONANCE-GAIN+1)*sizeof(int))) {
            memcpy(v->patch.param,a->param,sizeof a->param);
            v->patch.param[TYPE]=SAMPLE;
            v->steady=false;
        }
        if (v->stage && v->filter.mode!=a->param[FILTER_TYPE]) switch_filter(v,a->param[FILTER_TYPE]);
        if (v->filter.mode==LADDER) ladder_clean(&v->filter);
        v->stream=EMPTY;
        coefficients(e,t,v,!v->stage);
        v->stage=HOLD;
    }
    int channels=e->bank->slot[l->slot].channels;
    float gain=e->song.volume[t]*0.000045f;
    for (int i=0; i<n; i++) {
        for (int c=0; c<channels; c++) {
            raw[i][c]=filtered(v,c,raw[i][c])*gain;
            if (fabsf(v->low[c])+fabsf(v->band[c])<1e-20f) v->low[c]=v->band[c]=0;
        }
        out[i][0]+=raw[i][0]*v->coeff[LEFT_GAIN];
        out[i][1]+=raw[i][channels-1]*v->coeff[RIGHT_GAIN];
        filter_step(&v->filter,!v->steady);
        if (!v->steady) for (int j=0; j<COEFFS; j++) v->coeff[j]+=v->slope[j];
    }
}

// Keep the steady and FM specializations inlined when the optional drum
// path raises the compiler's estimate of voice_block's size.
#ifdef __GNUC__
__attribute__((always_inline))
#endif
static inline void mix(Engine *e, int t, Voice *v, float *out, int type, bool steady) {
    const int *p=v->patch.param;
    envelope(v,p);
    float src[2]={0};
    int channels=1;
    if (type==SAMPLE) {
        channels=sample_frame(e->bank,v,src);
        if (!channels) return;
    } else if (type>=PLUCK) {
        channels=sound_frame(e,v,src);
        if (!channels) return;
    } else src[0]=oscillator(e,v,type);

    float *c=v->coeff;
    float gain=v->env*v->level*e->song.volume[t]*0.00000045f;
    // Synths and mono samples need only one filter before panning.
    for (int ch=0; ch<channels; ch++) {
        src[ch]=filtered(v,ch,src[ch])*gain;
    }
    out[0]+=src[0]*c[LEFT_GAIN];
    out[1]+=src[channels-1]*c[RIGHT_GAIN];
    if (v->filter.mode || v->filter.fade) filter_step(&v->filter,!steady);
    if (steady) return;
    for (int i=0; i<COEFFS; i++) c[i]+=v->slope[i];
    v->increment+=v->delta;
}

// Cache before velocity, ADSR, track level and pan. Extend on demand
// with exactly the same oscillator and filter as an uncached voice.
static void cached_block(Engine *e, int t, Voice *restrict v, float (*restrict out)[2], int n) {
    NoteWave *w=v->cache<0 ? &e->borrowed[-v->cache-1] : &e->cache[v->cache-1];
    const int *p=v->patch.param;
    if (v->stage==TAIL) {
        int left=p[RELEASE]*MS-v->age;
        if (n>left) n=left>0 ? left : 1;
    }
    int start=v->cursor, end=start+n;
    int ready=(end<w->length ? end : w->length)/CHECKPOINT*CHECKPOINT;
    if (ready>start) {
        FilterState a=w->state[ready/CHECKPOINT-1];
        if (w->type==WAVETABLE) v->saw.phase[0]=(uint32_t)a.phase;
        else v->phase=a.phase;
        v->low[0]=a.low;
        v->band[0]=a.band;
    } else ready=start;
    for (int i=ready; i<end; i++) {
        float x[2];
        if (w->type==WAVETABLE) sound_frame(e,v,x);
        else x[0]=oscillator(e,v,w->type);
        w->sample[i]=filtered(v,0,x[0]);
        if (!((i+1)%CHECKPOINT)) {
            double phase=w->type==WAVETABLE ? v->saw.phase[0] : v->phase;
            w->state[i/CHECKPOINT]=(FilterState){phase,v->low[0],v->band[0]};
        }
    }
    if (end>w->length) w->length=end;
    v->cursor=end;
    // The common case stays inside one ADSR segment. Keep integer age
    // and the original divide (multiplying by a reciprocal changes PCM).
    int age=v->age, stage=v->stage;
    int limit=MS*p[stage==RISE ? ATTACK : stage==FALL ? DECAY : RELEASE];
    if (stage!=HOLD && age+n>=limit) {
        for (int i=0; i<n && v->stage; i++) {
            envelope(v,p);
            float gain=v->env*v->level*e->song.volume[t]*0.00000045f;
            float x=w->sample[start+i]*gain;
            out[i][0]+=x*v->coeff[LEFT_GAIN];
            out[i][1]+=x*v->coeff[RIGHT_GAIN];
        }
        return;
    }
    float env=v->env;
    for (int i=0; i<n; i++) {
        int at=age+i+1;
        if (stage==RISE) env=(float)at/limit;
        if (stage==FALL) env=1-(1-p[SUSTAIN]*0.01f)*at/limit;
        if (stage==TAIL) env=v->release_start*(1-(float)at/limit);
        float gain=env*v->level*e->song.volume[t]*0.00000045f;
        float x=w->sample[start+i]*gain;
        out[i][0]+=x*v->coeff[LEFT_GAIN];
        out[i][1]+=x*v->coeff[RIGHT_GAIN];
    }
    if (stage!=HOLD) v->age+=n;
    v->env=env;
}

// Keep the normal mix loop small enough to inline for steady voices.
// Drums and keyboard stops smooth same-lane restarts over 2 ms.
#ifdef __GNUC__
__attribute__((noinline))
#endif
static void piece_block(Engine *e, int t, Voice *v, float out[][2], int n) {
    for (int i=0; i<n && v->stage; i++) {
        envelope(v,v->patch.param);
        float src[2]={0};
        float level=v->level;
        if (expressive(v->patch.orch.model) && v->bow.cross)
            level+=(v->bow.prior_level-level)*(v->bow.cross/144.f);
        sound_frame(e,v,src);
        float gain=v->env*level*e->song.volume[t]*0.00000045f;
        float x=filtered(v,0,src[0])*gain;
        if (v->level && v->patch.param[TYPE]==DRUM) x+=v->drum.fixed*v->env*e->song.volume[t]*.000045f;
        float fade=v->choke ? v->choke/144.f : 1;
        for (int j=0; j<2; j++) {
            v->last[j]=(x*v->coeff[LEFT_GAIN+j]+v->residual[j]*(v->restart/96.f))*fade;
            out[i][j]+=v->last[j];
        }
        if (v->restart) v->restart--;
        if (v->choke && !--v->choke) v->stage=IDLE;
        if (v->filter.mode || v->filter.fade) filter_step(&v->filter,!v->steady);
        if (!v->steady) {
            for (int j=0; j<COEFFS; j++) v->coeff[j]+=v->slope[j];
            v->increment+=v->delta;
        }
    }
}

static void voice_block(Engine *e, int t, Voice *v, float (*restrict out)[2], int n) {
    int mode=e->song.instrument[v->instrument].param[FILTER_TYPE];
    if (mode!=v->filter.mode) switch_filter(v,mode);
    if (v->cache && v->cursor+n<=WAVE_LENGTH) {
        cached_block(e,t,v,out,n);
        return;
    }
    v->cache=0;
    // Dispatch once per span so the steady and modulated FM loops can
    // drop zero ramps or stereo/source tests respectively.
    int type=v->patch.param[TYPE];
    if (mode==LADDER && !(e->bus.frames%CONTROL)) ladder_clean(&v->filter);
    if (!e->playing && type==ENSEMBLE && !(e->bus.frames%CONTROL)) coefficients(e,t,v,false);
    Piece p=v->patch.piece;
    if (v->patch.orch.model || (type==PLUCK && (p.variant || v->gesture)) ||
        (type==DRUM && (p.variant || p.amount || p.detail || p.choke || v->restart))) {
        piece_block(e,t,v,out,n);
    } else if (v->steady) {
        for (int i=0; i<n && v->stage; i++) mix(e,t,v,out[i],type,true);
    } else if (type==FM) {
        for (int i=0; i<n && v->stage; i++) mix(e,t,v,out[i],FM,false);
    } else {
        for (int i=0; i<n && v->stage; i++) mix(e,t,v,out[i],type,false);
    }
}

void engine_tail(Engine *e) {
    if (e->midi) midi_out_stop(e);
    if (e->arranged) {
        if (!e->tempo_lock && e->tempo_clock/TICK_UNITS>=(unsigned)e->ramp_ticks)
            e->bpm=e->song.bpm;
        notes_finish(e);
        e->audition=NULL;
        e->fade_units=0;
        if (e->tape.pcm) e->tape.done=true;
        for (int i=0; i<e->live_count; i++) {
            Voice *v=&e->live[i].voice;
            live_release(e,&e->live[i]);
            memset(v->slope,0,sizeof v->slope);
            v->filter.dg=v->filter.df=v->filter.dk=0;
            v->delta=v->color_step=0;
        }
        if (e->writing) { e->writing=false; e->pass_ready=true; }
        for (int t=0; t<TRACKS; t++) {
            if (!track_enabled(&e->song,t)) memset(e->stem[t],0,sizeof e->stem[t]);
            else if (e->generator[t].scene.type==LOOP) {
                memcpy(e->bus.previous[t],e->stem[t],sizeof e->stem[t]);
                e->bus.source_fade[t]=256;
            }
        }
    }
    for (int t=0; t<TRACKS; t++) if (e->foleys&(1<<t)) foley_leave(e,t,2.5f);
    e->arpeggios=0;
    e->idle_clock=0;
    e->playing=false;
    e->bus.active.repeat=e->bus.active.flags=e->bus.active.sweep=0;
    for (int t=0; t<TRACKS; t++) {
        note_off(e,t);
        for (int k=0; k<VOICES; k++) {
            Voice *v=&e->voice[t][k];
            memset(v->slope,0,sizeof v->slope);
            v->filter.dg=v->filter.df=v->filter.dk=0;
            v->delta=0;
            v->color_step=0;
        }
    }
}

// Stop resets the mixer immediately. Auditions, MIDI, track fades and
// score release can still sound with the transport off.
static bool quiet(const Engine *e) {
    const Bus *b=&e->bus;
    const Master *m=&b->master;
    if (m->comp.reduction || m->pump || m->smooth || m->compression || m->reduction || m->depth) return false;
    if (m->eq && (m->low[0] || m->low[1] || m->high[0] || m->high[1])) return false;
    if (e->foleys || e->stroke_due || e->live_count || b->fade || b->echo_left || b->room_left || b->repeat ||
        b->mix[1] || b->mix[2] || b->mix[3] || b->active.flags ||
        b->filter[0] || b->filter[1] || b->high[0] || b->high[1]) return false;
    for (int t=0; t<TRACKS; t++) {
        if (e->amp[t].tail || e->stem[t][0] || e->stem[t][1]) return false;
        for (int k=0; k<VOICES; k++) if (e->voice[t][k].stage) return false;
    }
    return true;
}

// Stop before anything can change the voice list or its coefficients.
// Tick and orbit deadlines are in tempo units. Physics runs on frame
// PHYSICS-1 of each interval, control on frame zero.
static int span(const Engine *e, int n) {
    int control=CONTROL-e->frame%CONTROL;
    if (n>control) n=control;
    int physics=PHYSICS-(e->frame+1)%PHYSICS;
    if (n>physics) n=physics;
    if (e->next_free-e->frame<(unsigned)n) n=e->next_free-e->frame;
    if (e->next_note-e->frame<(unsigned)n) n=e->next_note-e->frame;
    uint64_t left=e->next_orbit-e->tempo_clock;
    if (e->arpeggios && left>e->next_arpeg-e->tempo_clock) left=e->next_arpeg-e->tempo_clock;
    if (left>e->next_repeat-e->tempo_clock) left=e->next_repeat-e->tempo_clock;
    if (left>e->next_track-e->tempo_clock) left=e->next_track-e->tempo_clock;
    if (e->take && left>e->take->limit-e->tempo_clock) left=e->take->limit-e->tempo_clock;
    if (left>PERIOD-e->clock) left=PERIOD-e->clock;
    if (left<(unsigned)(n*e->bpm)) n=(left+e->bpm-1)/e->bpm;
    return n ? n : 1;
}

static void source_fade(Engine *e, int t) {
    memcpy(e->bus.previous[t],e->stem[t],sizeof e->stem[t]);
    e->bus.source_fade[t]=256;
}

// Keep the real track running for tempo commands, modulation routes and
// voice stealing. Auditions replace only its sequenced audio before FX.
void engine_browse(Engine *e, Engine *a, int t, int type) {
    if (!e->playing || !track_enabled(&e->song,t)) return;
    if (type==EMPTY || (e->loop_phrase==EMPTY && type==e->song.source[t].param[SOURCE_TYPE])) {
        if (e->audition) source_fade(e,t);
        e->audition=NULL;
        return;
    }
    source_fade(e,t);
    if (!e->audition || a->track!=t) {
        // Freeze only the auditioned track's reachable grid, including an
        // isolated loop whose link may already have been removed.
        memcpy(&a->song,&e->song,offsetof(Song,phrase));
        memcpy(a->song.instrument,e->song.instrument,sizeof a->song.instrument);
        if (a->song.battle.id!=e->song.battle.id) a->song.battle=e->song.battle;
        bool used[PHRASES]={0};
        if ((unsigned)e->loop_phrase<PHRASES) used[e->loop_phrase]=true;
        for (int i=0; i<ROWS; i++) {
            int c=e->song.order[i][t];
            if (c==EMPTY) continue;
            for (int j=0; j<STEPS; j++) {
                int p=e->song.chain[c][j];
                if (p!=EMPTY) used[p]=true;
            }
        }
        for (int p=0; p<PHRASES; p++) if (used[p]) {
            memcpy(a->song.phrase[p],e->song.phrase[p],sizeof a->song.phrase[p]);
            memcpy(a->song.rule[p],e->song.rule[p],sizeof a->song.rule[p]);
            memcpy(a->song.strum[p],e->song.strum[p],sizeof a->song.strum[p]);
        }
    }
    if (a->stroke_due) memset(a->voice,0,sizeof a->voice);
    a->stroke_due=0;
    a->parent=e;
    a->bank=e->bank;
    if (a->track!=t) { a->generator[a->track]=(Generator){0}; a->delayed[a->track].count=0; }
    a->arpeggios=0;
    a->track=t;
    a->enabled=a->song.enabled=1<<t;
    a->song.source[t].param[SOURCE_TYPE]=type;
    a->loop_phrase=type==PHRASE_SOURCE && t==e->track ? e->loop_phrase : EMPTY;
    a->tempo_lock=true;
    a->clock=e->clock;
    a->frame=e->frame;
    a->tempo_clock=e->tempo_clock;
    a->fight_units=e->fight_units;
    a->fight_frames=e->fight_frames;
    a->fight_origin=e->fight_origin;
    a->chord=e->chord;
    a->next_free=a->next_orbit=a->next_track=a->next_note=UINT64_MAX;
    a->first_step=e->first_step;
    a->scene_row=e->scene_row;
    a->next_repeat=UINT64_MAX;
    memcpy(a->passes[t],e->passes[t],sizeof a->passes[t]);
    a->independent=0;
    memcpy(a->mod[t],e->mod[t],sizeof a->mod[t]);
    memset(a->foley,0,sizeof a->foley);
    a->foleys=0;
    a->upstroke[t]=e->upstroke[t];
    memcpy(a->last_pitch[t],e->last_pitch[t],sizeof a->last_pitch[t]);
    generator_reset(a,t);
    e->audition=a;
}

// On acceptance carry the simulation and ringing notes across. Voice
// serials and wave cache slots are private to their originating engine.
void engine_choose(Engine *e, int t) {
    Engine *a=e->audition;
    if (!a || a->track!=t) {
        if (track_enabled(&e->song,t) && e->loop_phrase==EMPTY) source_fade(e,t);
        return;
    }
    e->audition=NULL;
    if (e->loop_phrase!=EMPTY || (e->pending&(1<<t)) ||
        a->generator[t].scene.type!=e->song.source[t].param[SOURCE_TYPE]) {
        source_fade(e,t);
        return;
    }
    e->upstroke[t]=a->upstroke[t];
    memcpy(e->last_pitch[t],a->last_pitch[t],sizeof e->last_pitch[t]);
    e->generator[t]=a->generator[t];
    e->foley[t]=a->foley[t];
    e->foleys=(e->foleys&~(1<<t))|(a->foleys&(1<<t));
    if (a->arpeggios&(1<<t)) {
        if (e->take && e->take->track==t) notes_finish(e);
        e->arpeggios|=1<<t;
        e->arpeggio[t]=a->arpeggio[t];
        e->next_arpeg=0;
    }
    e->rhythm[t]=a->rhythm[t];
    memcpy(e->passes[t],a->passes[t],sizeof e->passes[t]);
    e->next_repeat=0;
    e->delayed[t]=a->delayed[t];
    e->independent=(e->independent&~(1<<t))|a->independent;
    e->next_track=e->next_note=0;
    if (e->generator[t].scene.type==LOOP) e->player[t]=a->player[t];
    for (int i=0; i<DESTS; i++) if (!bus_dest(i)) e->mod[t][i]=a->mod[t][i];
    e->next_orbit=0;
    memset(e->voice[t],0,sizeof e->voice[t]);
    if (a->stroke_due) {
        e->stroke_due=1;
        for (int k=0; k<VOICES; k++) e->voice[t][k].pending=a->voice[t][k].pending;
    }
    for (;;) {
        int k=EMPTY;
        for (int j=0; j<VOICES; j++) {
            Voice *v=&a->voice[t][j];
            if (v->stage && (k==EMPTY || v->serial<a->voice[t][k].serial)) k=j;
        }
        if (k==EMPTY) break;
        if (!reserve_voice(e,t,a->voice[t][k].owner!=0)) {
            a->voice[t][k].stage=IDLE;
            continue;
        }
        Voice *v=&e->voice[t][k];
        *v=a->voice[t][k];
        v->serial=++e->serial;
        v->cache=0;
        a->voice[t][k].stage=IDLE;
    }
}

// Follow the parent's row, tick and tempo exactly. Split only the
// candidate at its own orbit deadlines, never the other tracks' DSP.
static void audition_block(Engine *e, float out[][2], int n, bool boundary) {
    Engine *a=e->audition;
    int t=a->track;
    a->fill=e->fill;
    a->row=e->row;
    a->chain_row=e->chain_row;
    a->step=e->step;
    a->tick=e->tick;
    a->clock=e->clock;
    a->bpm=e->bpm;
    a->chord=e->chord;
    a->bar_step=e->bar_step;
    a->fight_units=e->fight_units;
    a->fight_frames=e->fight_frames;
    a->fight_origin=e->fight_origin;
    memset(out,0,n*sizeof *out);
    while (n) {
        if (boundary || a->tempo_clock>=a->next_track) tick_tracks(a,boundary);
        else a->edges=0;
        if (a->tempo_clock>=a->next_repeat) repeats(a);
        if (a->frame>=a->next_note) pending_notes(a);
        generator_frame(a,boundary);
        if (a->arpeggios) arpeg_frame(a);
        int count=span(a,n);
        if (a->stroke_due) count=strokes(a,count);
        if (a->generator[t].scene.type==LOOP) mix_loop(a,t,out,count);
        for (int k=0; k<VOICES; k++) {
            Voice *v=&a->voice[t][k];
            if (v->stage) voice_block(a,t,v,out,count);
        }
        if (a->foleys&(1<<t)) foley_block(a,t,out,count);
        boundary=false;
        a->frame+=count;
        a->tempo_clock+=count*a->bpm;
        a->clock+=count*a->bpm;
        n-=count;
        out+=count;
    }
}

// Run the outgoing scene on its old clock until the crossfade ends.
// Its dry stems join the incoming stems before the single master bus.
uint64_t outgoing_block(Engine *e, float stem[][CONTROL][2], int n, unsigned trigger) {
    if (e->amp_mask) {
        int left=AMP_RELEASE-e->amp_age;
        int frames=left<n ? left : n;
        for (int t=0; t<TRACKS; t++) if (e->amp_mask&(1u<<t)) {
            memset(stem[t],0,n*sizeof *stem[t]);
            if (!frames) continue;
            if (e->generator[t].scene.type==LOOP) mix_loop(e,t,stem[t],frames);
            for (int k=0; k<VOICES; k++) {
                Voice *v=&e->voice[t][k];
                if (v->stage) voice_block(e,t,v,stem[t],frames);
            }
            for (int k=0; k<e->live_count; k++) {
                LiveVoice *v=e->live+k;
                if (v->track==t && v->voice.stage) voice_block(e,t,&v->voice,stem[t],frames);
            }
            if (e->foleys&(1<<t)) foley_block(e,t,stem[t],frames);
        }
        if (frames) amp_tracks(e,stem,frames,e->amp_mask);
        if (frames && frames==left) for (int t=0; t<TRACKS; t++) if (e->amp_mask&(1u<<t)) {
            e->amp[t].tail=0;
            for (int k=0; k<VOICES; k++) e->voice[t][k].stage=IDLE;
            for (int k=0; k<e->live_count; k++)
                if (e->live[k].track==t) e->live[k].voice.stage=IDLE;
        }
        if (!e->song.enabled) {
            e->frame+=frames;
            e->tempo_clock+=frames*e->bpm;
            return 0;
        }
    }
    // The old clock can cross several note boundaries inside one incoming span.
    uint64_t hits=0;
    e->bus.master.attacks=0;
    for (int i=0; i<n;) {
        bool boundary=e->clock>=PERIOD;
        if (boundary) { e->clock-=PERIOD; tick(e); }
        else if (e->tempo_clock>=e->next_track) tick_tracks(e,false);
        else e->edges=0;
        if (e->tempo_clock>=e->next_repeat) repeats(e);
        if (e->frame>=e->next_note) pending_notes(e);
        generator_frame(e,boundary);
        if (e->arpeggios) arpeg_frame(e);
        if (e->bus.master.attacks&trigger) hits|=UINT64_C(1)<<i;
        e->bus.master.attacks=0;
        int count=span(e,n-i);
        if (e->stroke_due) count=strokes(e,count);
        for (int t=0; t<TRACKS; t++) if (track_enabled(&e->song,t)) {
            float (*a)[2]=stem[t]+i;
            memset(a,0,count*sizeof *a);
            if (e->generator[t].scene.type==LOOP) mix_loop(e,t,a,count);
            for (int k=0; k<VOICES; k++) {
                Voice *v=&e->voice[t][k];
                if (v->stage) voice_block(e,t,v,a,count);
            }
            if (e->foleys&(1<<t)) foley_block(e,t,a,count);
        }
        for (int j=0; j<e->live_count; j++) {
            LiveVoice *v=&e->live[j];
            if (v->voice.stage && track_enabled(&e->song,v->track))
                voice_block(e,v->track,&v->voice,stem[v->track]+i,count);
        }
        e->frame+=count;
        e->tempo_clock+=count*e->bpm;
        e->clock+=count*e->bpm;
        i+=count;
    }
    return hits;
}

static void click_start(Engine *e, int step) {
    e->click_left=RATE/100;
    e->click_pitch=!step ? 10 : group_start(&e->song,step) ? 7 : 5;
}

void click_mix(Engine *e, float *out, int frames) {
    int pitch=e->click_pitch;
    float gain=e->click.level/(float)CLICK_DEFAULT;
    float limit=e->bus.master.setting[LIMITER] ? LIMIT_CEILING : 1;
    for (int i=e->click_delay; i<frames && e->click_left; i++) {
        int age=RATE/100-e->click_left--;
        // Preserve the original double table lookup and multiplication order.
        float x=e->sine[age*pitch%SINE_SIZE]*e->click_left*0.0003f;
        if (e->click.sound==CLICK_WOOD) {
            float body=e->sine[age*(pitch+3)/2%SINE_SIZE];
            x=(.65f*body+.35f*e->sine[age*(pitch+2)%SINE_SIZE])*e->click_left*e->click_left*0.000000625f;
        } else if (e->click.sound==CLICK_HAT) {
            // Inharmonic square partials, independent of every song RNG.
            int a=age*(pitch+21), b=age*(pitch+29), d=age*(pitch+36);
            x=(((a&128) ? 1 : -1)+((b&128) ? 1 : -1)+((d&128) ? 1 : -1))*e->click_left*.0001f;
        }
        if (gain) for (int c=2*i; c<2*i+2; c++) out[c]=clamp(out[c]+x*gain,-limit,limit);
    }
    e->click_delay=0;
}

// Stopped practice and lead-in share a straight clock. Carry fractional
// overshoot across beats, including the bar line in a two-bar count.
int click_beats(Engine *e, ClickClock *clock, float *out, int frames, bool counting) {
    const Meter *m=&meters[e->song.rhythm.meter];
    int bpm=counting && e->playing ? e->bpm : e->song.bpm;
    int done=0;
    while (done<frames) {
        if (clock->until<=0) {
            click_start(e,clock->beat*m->unit);
            clock->beat=(clock->beat+1)%m->beats;
            clock->until+=m->unit*STEP_UNITS;
        }
        int n=(clock->until+bpm-1)/bpm;
        if (n>frames-done) n=frames-done;
        if (counting) memset(out+2*done,0,2*n*sizeof *out);
        if (e->click_left) click_mix(e,out+2*done,n);
        done+=n;
        clock->until-=bpm*n;
        if (counting && clock->until<=0 && !--clock->remaining) break;
    }
    return done;
}

void engine_render(Engine *e, float *out, size_t frames) {
    float *start=out;
    if (e->enabled!=e->song.enabled) engine_tracks(e);
    if (!frames) return;
    if (e->midi) midi_out_sync(e);
    if (e->playing || e->arpeggios) arpeg_sync(e);
    bool idle_keys=false;
    if (!e->playing && e->arpeggios) for (int t=0; t<TRACKS; t++)
        if ((e->arpeggios&(1<<t)) && e->arpeggio[t].count) idle_keys=true;
    if (!e->playing && !idle_keys && quiet(e)) {
        if (e->midi && e->midi->active) midi_out_span(e,false);
        memset(out,0,2*frames*sizeof *out);
        return;
    }
    float stem[TRACKS][CONTROL][2];
    while (frames) {
        int n=CONTROL-e->bus.frames%CONTROL;
        if (frames<(unsigned)n) n=frames;
        bool boundary=false;
        if (e->playing && e->clock>=PERIOD && (e->arranged || e->queued!=EMPTY || e->variation))
            arrangement_tick(e);
        if (e->playing) {
            boundary=e->clock>=PERIOD;
            if (boundary) {
                e->clock-=PERIOD;
                tick(e);
                if (!e->tick && e->metronome && e->song.rhythm.click &&
                    !(e->bar_step%meters[e->song.rhythm.meter].unit)) {
                    click_start(e,e->bar_step);
                    if (e->defer_click) e->click_delay=(out-start)/2;
                }
                if (!e->tick || e->tick==TICKS/2) performance_tick(e);
                pad_tick(e);
            } else if (e->tempo_clock>=e->next_track) tick_tracks(e,false);
            else e->edges=0;
            if (e->tempo_clock>=e->next_repeat) repeats(e);
            if (e->frame>=e->next_note) pending_notes(e);
            generator_frame(e,boundary);
            if (e->arpeggios) arpeg_frame(e);
            if (n>1) n=span(e,n);
        } else if (idle_keys) {
            arpeg_frame(e);
            uint64_t left=e->next_arpeg-e->idle_clock;
            if (left<(unsigned)(n*e->bpm)) n=(left+e->bpm-1)/e->bpm;
            e->idle_clock+=n*e->bpm;
        }
        if (e->stroke_due) n=strokes(e,n);
        if (e->midi) {
            if (boundary && !e->tick) midi_out_sync(e);
            if (e->midi->active || e->midi->clocks) midi_out_span(e,boundary);
            e->midi->offset+=n;
        }
        for (int t=0; t<TRACKS; t++) {
            if (!track_enabled(&e->song,t)) continue;
            memset(stem[t],0,n*sizeof stem[t][0]);
            if (e->playing && e->generator[t].scene.type==LOOP) mix_loop(e,t,stem[t],n);
            for (int k=0; k<VOICES; k++) {
                Voice *v=&e->voice[t][k];
                if (v->stage) voice_block(e,t,v,stem[t],n);
            }
            if (e->foleys&(1<<t)) foley_block(e,t,stem[t],n);
        }
        if (e->audition) audition_block(e,stem[e->audition->track],n,boundary);
        for (int j=0; j<e->live_count; j++) {
            LiveVoice *v=&e->live[j];
            if (v->voice.stage && v->channel==PAD_CHANNEL && v->voice.patch.piece.variant>=TANGENT) {
                float base=v->voice.patch.piece.variant==BEBUNG ? .55f : 0;
                v->voice.keyboard.pressure=base+(1-base)*e->pressure/PAD_RANGE;
            }
            if (v->voice.stage && v->channel==PAD_CHANNEL && expressive(v->voice.patch.orch.model))
                v->voice.bow.stick=(float)e->pressure/PAD_RANGE;
            if (v->voice.stage) voice_block(e,v->track,&v->voice,stem[v->track],n);
        }
        while (e->live_count && !e->live[e->live_count-1].stroke && !e->live[e->live_count-1].voice.stage) e->live_count--;
        amp_tracks(e,stem,n,e->song.enabled);
        bus_block(e,stem,out,n);
        if (e->playing) {
            Tape *t=&e->tape;
            uint64_t clock=e->tempo_clock;
            if (t->started && !t->done) for (int i=0; i<n; i++) {
                for (int c=0; c<2; c++) t->pcm[2*t->frames+c]=(int16_t)(out[2*i+c]*32767);
                t->frames++;
                clock+=e->bpm;
                if (clock>=t->end || t->frames>=t->capacity) { t->done=true; break; }
            }
            if (e->click_left && !e->defer_click) click_mix(e,out,n);
            e->frame+=n;
            e->clock+=n*e->bpm;
            e->tempo_clock+=n*e->bpm;
            if (e->take && e->tempo_clock>=e->take->limit) notes_finish(e);
        }
        out+=2*n;
        frames-=n;
    }
}
