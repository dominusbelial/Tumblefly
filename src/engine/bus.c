// SPDX-License-Identifier: GPL-3.0-or-later
#include "master.h"
#include "looper.h"
#include <math.h>
#include <string.h>

static float bound(float x, float lo, float hi) {
    return x<lo ? lo : x>hi ? hi : x;
}

static float clean(float x) {
    return fabsf(x)<1e-20f ? 0 : x;
}

static float ramp(float x, bool on) {
    return bound(x+(on ? 1 : -1)/256.f,0,1);
}

void tape_arm(Engine *e, int16_t *pcm, int bars) {
    if (e->playing && pcm && bars>=1 && bars<=TAPE_BARS) {
        int cap=bars*bar_steps(&e->song)*MAX_BEAT/4;
        if (cap>(WAV_LIMIT-44)/4) cap=(WAV_LIMIT-44)/4;
        e->tape=(Tape){.pcm=pcm,.bars=bars,.capacity=cap};
    }
}

// A pass is indexed by order step, independent of tempo and callback size.
static Performance step_move(Engine *e) {
    Bus *b=&e->bus;
    e->song_step++;
    if (e->song_step && order_start(e)) {
        e->song_step=e->move=0;
        b->automated=(Performance){0};
        if (e->writing) {
            e->writing=false;
            e->pass_ready=true;
            e->song.automation=e->pass;
        }
    }
    Performance live=b->live;
    live.mute&=e->song.enabled;
    live.solo&=e->song.enabled;
    if (e->writing && !e->write_track) {
        Automation *a=&e->pass;
        if (!a->count || memcmp(&live,&a->move[a->count-1].fx,sizeof live)) {
            if (a->count<MOVES) a->move[a->count++]=(Move){e->song_step,live};
            else { e->writing=false; e->pass_ready=true; }
        }
        return live;
    }
    const Automation *a=&e->song.automation;
    if (e->loop_phrase==EMPTY) {
        while (e->move<a->count) {
            int i=e->move;
            int step=scene_time(e,0,a->move[i].step,i ? a->move[i-1].step : 0,
                                i+1<a->count ? a->move[i+1].step : MAX_STEPS);
            if (step>e->song_step) break;
            b->automated=a->move[e->move++].fx;
        }
    }
    Performance p=b->automated;
    if (live.repeat) p.repeat=live.repeat;
    if (live.sweep) p.sweep=live.sweep;
    p.flags|=live.flags;
    p.mute^=live.mute;
    p.solo^=live.solo;
    p.mute&=e->song.enabled;
    p.solo&=e->song.enabled;
    return p;
}

void performance_tick(Engine *e) {
    Bus *b=&e->bus;
    if (!e->tick) {
        b->master.pulse=!(e->tempo_clock/STEP_UNITS%4);
        if (!e->bar_step && e->looper) looper_downbeat(e);
        Tape *t=&e->tape;
        if (!e->bar_step && t->pcm && !t->started && !t->done) {
            t->started=true;
            t->end=e->tempo_clock-e->clock+(uint64_t)t->bars*bar_units(&e->song);
        }
        Performance p=step_move(e);
        if (e->arranged) {
            const Arrangement *a=&e->song.arrangement;
            const SongScene *c=&a->scene[e->letter];
            p.mute^=e->scene_mute;
            int bars=c->bars ? c->bars : e->offline;
            // Brake for the final quarter note of the outgoing bar.
            if (c->transition==SCENE_FILL && e->bar_step>=bar_steps(&e->song)-4 &&
                (e->queued!=EMPTY || (bars && e->tempo_clock/bar_units(&e->song)+1>=(unsigned)bars)))
                p.flags|=TAPE_STOP;
        }
        if ((p.flags&TAPE_STOP) && !(b->active.flags&TAPE_STOP)) b->age=b->lag=0;
        b->active=p;
    }
    int div=b->active.repeat;
    // Capture one subdivision, then restart it at each real transport edge.
    if (div && !((2*e->step+(e->tick!=0))%(16>>div))) {
        if (b->repeat!=div) {
            // Keep a short correction across a direct division switch.
            if (b->mix[0]) {
                for (int c=0; c<2; c++) b->seam[c]=b->last[c];
                b->cross_repeat=true;
            }
            b->repeat=div;
            b->length=0;
            b->mix[0]=0;
        } else if (!b->length) b->length=b->pos;
        b->pos=0;
    }
}

static void controls(Engine *e) {
    Bus *b=&e->bus;
    const int *p=e->song.bus;
    const float *m=e->mod[0]+MOD_TIME;
    int time=bound(p[0]+2*m[0]+0.5f,0,2);
    int tap=(RATE*60*(2+time)+2*e->bpm)/(4*e->bpm);
    const int *fx=e->song.fx;
    if (fx[DELAY_MODE]==D_MS) tap=fx[FREE_MS]*(RATE/1000);
    else if (fx[DELAY_MODE]!=BUS_TIME) {
        // Twelfths of a quarter. Round once to the nearest audio frame.
        static const int units[]={0,3,2,4,8};
        tap=(RATE*5*units[fx[DELAY_MODE]]+e->bpm/2)/e->bpm;
    }
    if (!b->tap) b->tap=tap;
    if (tap!=b->tap && !b->cross) {
        b->old_tap=b->tap;
        b->tap=tap;
        b->cross=256;
    }
    for (int i=1; i<FILTER; i++)
        b->param[i]=bound(p[i]*0.01f+m[i],0,bus_max[i]*0.01f);
    master_controls(b,fx);
    float f=bound(p[FILTER]*0.01f+m[FILTER]+b->active.sweep*0.01f,-1,1);
    b->lp_target=f<0 ? 1-expf(-6*exp2f(10*f)) : 1;
    b->hp_target=f>0 ? 1-expf(-0.002f*exp2f(10*f)) : 0;
    if (!b->frames) { b->lp=b->lp_target; b->hp=b->hp_target; }
    for (int t=0; t<TRACKS; t++) if (track_enabled(&e->song,t)) {
        TrackPad *pad=&e->pad[t];
        pad->ramp=b->frames && (pad->slew&((1u<<MOD_DELAY_SEND)|(1u<<MOD_ROOM_SEND)));
        if (pad->ramp) memcpy(pad->previous,b->send[t],sizeof pad->previous);
        for (int j=0; j<2; j++)
            b->send[t][j]=bound(e->song.send[t][j]*0.01f+e->mod[t][MOD_DELAY_SEND+j],0,1);
        // Hold through the first echo even for a quick tap. No song edit.
        if (pad->assist[0]) b->return_hold[0]=tap+RATE/4;
        if (pad->assist[1]) b->return_hold[1]=RATE/2;
    }
    for (int j=0; j<2; j++) if (b->return_hold[j]>0 || b->return_floor[j]) {
        int mix=j ? ROOM_MIX : DELAY_MIX;
        float *floor=b->return_floor+j;
        *floor=bound(*floor+(b->return_hold[j]>0 ? .04f : -.004f),0,.35f);
        b->return_hold[j]-=CONTROL;
        if (b->param[mix]<*floor) b->param[mix]=*floor;
    }
}

// Four unequal lines. The reflection about their mean is orthogonal.
// Damping and a loop gain below unity dissipate energy on every round trip.
static void room(Bus *b, float *in, float *out) {
    static const int length[]={1423,1699,1999,2309};
    if (b->room_left) b->room_left--;
    float sum=0;
    for (int i=0; i<4; i++) {
        float x=b->room[i][b->room_pos[i]];
        b->damp[i]=clean(0.62f*b->damp[i]+0.38f*x);
        sum+=b->damp[i];
    }
    float gain=0.28f+0.66f*b->param[ROOM_DECAY];
    for (int i=0; i<4; i++) {
        int c=i&1;
        float x=0.45f*in[c]+gain*(sum*0.5f-b->damp[i]);
        b->room[i][b->room_pos[i]]=clean(x);
        // Require a full pass of zero writes with no remaining IIR state.
        if (x || b->damp[i]) b->room_left=length[3];
        if (++b->room_pos[i]==length[i]) b->room_pos[i]=0;
        out[c]+=b->param[ROOM_MIX]*b->damp[i]*(i<2 ? 0.6f : -0.6f);
    }
}

static void delay(Bus *b, float *in, float *out) {
    const float *p=b->param;
    int read=b->write-b->tap, old=b->write-b->old_tap;
    if (read<0) read+=MAX_BEAT+1;
    if (old<0) old+=MAX_BEAT+1;
    float send=b->mix[3], feedback=p[FEEDBACK]+send*(1-p[FEEDBACK]);
    bool ping=b->master.setting[PING_PONG];
    float mono=0;
    if (ping) {
        mono=0.5f*(in[0]+in[1]);
        mono+=send*(0.5f*(out[0]+out[1])-mono);
    }
    for (int c=0; c<2; c++) {
        float d=b->delay[read][c];
        if (b->cross) d+=(b->delay[old][c]-d)*(b->cross/256.f);
        float f=b->feedback[c];
        b->feedback[c]=clean(f+(0.03f+0.94f*p[TONE])*(d-f));
        if (!ping) {
            float x=in[c]+send*(out[c]-in[c])+feedback*b->feedback[c];
            b->delay[b->write][c]=clean(bound(x,-4,4));
        }
        out[c]+=p[DELAY_MIX]*d;
    }
    if (ping) {
        b->delay[b->write][0]=clean(bound(mono+feedback*b->feedback[1],-4,4));
        b->delay[b->write][1]=clean(bound(feedback*b->feedback[0],-4,4));
    }
    if (b->delay[b->write][0] || b->delay[b->write][1] || b->feedback[0] || b->feedback[1])
        b->echo_left=MAX_BEAT+1;
    else if (b->echo_left) b->echo_left--;
    if (++b->write>MAX_BEAT) b->write=0;
    if (b->cross) b->cross--;
}

static void perform(Engine *e, float *out) {
    Bus *b=&e->bus;
    float *mix=b->mix;
    bool looping=b->repeat && b->repeat==b->active.repeat;
    mix[0]=ramp(mix[0],looping && b->length);
    if (!looping && !mix[0]) b->repeat=b->length=0;
    mix[1]=ramp(mix[1],b->active.flags&TAPE_STOP);
    mix[2]=ramp(mix[2],b->active.flags&CRUSH);
    int i=(int)b->lag, j=b->history_pos-i;
    if (j<0) j+=MAX_BEAT+2;
    float frac=b->lag-i, brake=bound((1-b->age)*10,0,1);
    b->lp+=0.01f*(b->lp_target-b->lp);
    b->hp=clean(b->hp+0.01f*(b->hp_target-b->hp));
    for (int c=0; c<2; c++) {
        float x=out[c];
        if (b->length) {
            float y=b->loop[b->pos][c];
            if (!b->pos) b->seam[c]=b->last[c]-y;
            y+=b->seam[c];
            b->seam[c]=clean(b->seam[c]*0.96f);
            x+=mix[0]*(y-x);
        } else if (b->repeat) {
            if (b->pos<MAX_BEAT) b->loop[b->pos][c]=x;
            if (b->cross_repeat) {
                if (!b->pos) b->seam[c]-=x;
                x+=b->seam[c];
                b->seam[c]=clean(b->seam[c]*0.96f);
            }
        }
        b->last[c]=x;
        b->history[b->history_pos][c]=x;
        if (mix[1]) {
            float a=b->history[j][c], next=b->history[j ? j-1 : MAX_BEAT+1][c];
            x+=mix[1]*((a+frac*(next-a))*brake-x);
        }
        if (!b->crush) b->held[c]=roundf(x*64)/64;
        x+=mix[2]*(b->held[c]-x);
        b->filter[c]=clean(b->filter[c]+b->lp*(x-b->filter[c]));
        b->high[c]=clean(b->high[c]+b->hp*(b->filter[c]-b->high[c]));
        if (!b->hp_target) b->high[c]=clean(0.98f*b->high[c]);
        x=b->filter[c]-b->high[c];
        // Unity gain below the knee preserves the sum of clean stems.
        out[c]=b->master.processing ? x : soft_clip(x);
    }
    if (!b->repeat || b->length) b->cross_repeat=false;
    if (b->repeat && b->pos<(b->length ? b->length-1 : MAX_BEAT)) b->pos++;
    if (mix[1] && b->age<1) {
        b->lag+=b->age;
        b->age+=e->bpm/(60.0*RATE);
    }
    if (++b->history_pos==MAX_BEAT+2) b->history_pos=0;
    b->crush=(b->crush+1)%8;
}

static void master(Engine *e, float *echo, float *verb, float *out) {
    Bus *b=&e->bus;
    if (b->fade) {
        float gain=--b->fade/256.f;
        for (int c=0; c<2; c++) out[c]+=gain*b->residual[c];
    }
    b->mix[3]=ramp(b->mix[3],b->active.flags&THROW);
    // An empty circular buffer has no absolute phase. Keep crossfade
    // time moving even when both taps are known to contain only zeros.
    if (b->echo_left || echo[0] || echo[1] || b->mix[3]) {
        delay(b,echo,out);
    } else if (b->cross) b->cross--;
    Master *m=&b->master;
    if (b->room_left || verb[0] || verb[1] || m->smooth) {
        float dry[]={out[0],out[1]};
        if (m->setting[REVERB]==HALL) hall_frame(b,verb,out);
        else room(b,verb,out);
        // Smooth live changes of tank or read position without a second tank.
        if (m->smooth) {
            float f=--m->smooth/256.f;
            for (int c=0; c<2; c++) out[c]+=f*(m->previous[c]-(out[c]-dry[c]));
        }
        for (int c=0; c<2; c++) m->wet[c]=out[c]-dry[c];
    }
    perform(e,out);
}

// Audio detection taps the two scenes before either ducking stage. This
// avoids a feedback loop even if the two keys are each other's targets.
static bool audio_key(const Engine *e, int t) {
    const Performance *p=&e->bus.active;
    int bit=1<<t;
    return (track_enabled(&e->song,t) || (e->amp_mask&bit)) && !((p->mute|e->pending)&bit) && (!p->solo || p->solo&bit) &&
           (e->song.midi[t].mode!=OUT_MIDI || e->song.source[t].param[SOURCE_TYPE]==LOOP);
}

static void pump_block(Engine *e, float stem[][CONTROL][2], Engine *o, float old[][CONTROL][2],
                       const float *fade, uint64_t hits, float *gain, int n) {
    Master *m=&e->bus.master;
    const int *fx=m->setting;
    int t=fx[PUMP_KEY]-1, time=fx[PUMP_TIME];
    double step=time ? (double)e->bpm/(STEP_UNITS<<(time-1)) : 1000./(RATE*fx[PUMP_MS]);
    float (*key)[2]=NULL, (*prev)[2]=NULL;
    if (fx[PUMP_MODE]==PUMP_AUDIO) {
        if (audio_key(e,t)) key=stem ? stem[t] : &e->stem[t];
        if (o && audio_key(o,t)) prev=old[t];
        hits=0;
    }
    for (int i=0; i<n; i++) {
        float hit=(hits>>i)&1;
        if (key || prev) for (int c=0; c<2; c++) {
            float x=key ? key[i][c] : 0;
            if (o && (o->amp_mask&(1u<<t))) x+=prev ? prev[i][c] : 0;
            else if (o) x=x*fade[i]+(prev ? prev[i][c]*(1-fade[i]) : 0);
            if (4*fabsf(x)>hit) hit=bound(4*fabsf(x),0,1);
        }
        if (hit>m->pump) m->pump=hit;
        float d=m->pump;
        if (fx[PUMP_CURVE]==PUMP_FAST) d*=d;
        if (fx[PUMP_CURVE]==PUMP_SLOW) d*=2-d;
        gain[i]=1-fx[PUMP_DEPTH]*0.01f*d;
        m->pump=m->pump>step ? m->pump-step : 0;
    }
}

// A big blow pushes every other track down at once and lets it swell back.
// Fill the gain ramp. Kept out of line like accent_track, so that songs
// without an accent run the same mixing loop as before.
static __attribute__((noinline)) void accent_block(Bus *b, float *gain, int n) {
    for (int i=0; i<n; i++) {
        if (b->accent_hold) {
            b->accent_hold--;
            b->accent+=(b->accent_depth-b->accent)*(1/60.f);
        } else b->accent-=b->accent*(1/7200.f);
        if (!b->accent_hold && b->accent<.0005f) b->accent=0;
        gain[i]=1-b->accent;
    }
}

static __attribute__((noinline)) void accent_track(float (*a)[2], const float *gain, int n) {
    for (int i=0; i<n; i++) for (int c=0; c<2; c++) a[i][c]*=gain[i];
}

// Inputs span at most one control interval. Accumulate in track order
// and still run time-dependent FX in frame order. Keep the final dry
// frame for stem export and the track-removal fade.
void bus_block(Engine *e, float stem[][CONTROL][2], float *out, int n) {
    Bus *b=&e->bus;
    if (!(b->frames%CONTROL) || e->refresh_sends) {
        controls(e);
        e->refresh_sends=false;
    }
    if (e->fade_units && e->tempo_clock>=e->fade_units) {
        e->fade_units=0;
        for (int t=0; t<TRACKS; t++)
            if (!track_enabled(&e->song,t)) memset(e->stem[t],0,sizeof e->stem[t]);
    }
    Engine *o=e->fade_units ? e->outgoing : NULL;
    float old[TRACKS][CONTROL][2], gain[CONTROL]={0};
    const int *fx=b->master.setting;
    unsigned trigger=fx[PUMP_KEY] ? 1u<<(fx[PUMP_KEY]-1) : 0;
    int targets=fx[PUMP_ON] && trigger && fx[PUMP_DEPTH] ? fx[PUMP_MASK]&~trigger : 0;
    uint64_t hits=!!(b->master.attacks&trigger);
    b->master.attacks=0;
    if (o) {
        o->fill=e->fill;
        hits|=outgoing_block(o,old,n,trigger);
        // Apply short equal-power gains before the audio key and sends.
        if (o->amp_mask && o->amp_age<AMP_RELEASE) {
            for (int i=0; i<n && o->amp_age<AMP_RELEASE; i++,o->amp_age++) {
                float angle=o->amp_age*(1.570796327f/AMP_RELEASE);
                float in=sinf(angle), tail=cosf(angle);
                for (int t=0; t<TRACKS; t++) if (o->amp_mask&(1u<<t)) {
                    for (int c=0; c<2; c++) {
                        if (track_enabled(&e->song,t)) (stem ? stem[t] : &e->stem[t])[i][c]*=in;
                        old[t][i][c]*=tail;
                    }
                }
            }
        }
        double scale=1.0/e->fade_units;
        for (int i=0; i<n; i++) gain[i]=(e->tempo_clock+i*e->bpm)*scale;
    }
    b->frames+=n;
    float echo[CONTROL][2], verb[CONTROL][2];
    memset(out,0,2*n*sizeof(float));
    memset(echo,0,n*sizeof *echo);
    memset(verb,0,n*sizeof *verb);
    float pump[CONTROL]={0};
    if (targets) pump_block(e,stem,o,old,gain,hits,pump,n);
    else b->master.pump=0;
    int mask=fx[DUCK_KEY] && fx[DUCK_AMOUNT] ? fx[DUCK_MASK] : 0;
    int key=mask ? fx[DUCK_KEY]-1 : EMPTY;
    float duck[CONTROL], dip[CONTROL];
    unsigned dipped=0;
    if (b->accent_hold || b->accent) {
        accent_block(b,dip,n);
        dipped=~b->accent_mask;
    }
    if (key==TRACKS) duck_block(e,NULL,duck,n);
    // Mix an audible key first, once, to detect the actual blended signal.
    // Without ducking even the original summation order is unchanged.
    for (int j=key>=0 && key<TRACKS ? -1 : 0; j<TRACKS; j++) {
        if (j==key) continue;
        int t=j<0 ? key : j;
        bool enabled=track_enabled(&e->song,t);
        bool short_tail=o && (o->amp_mask&(1u<<t));
        bool previous=short_tail || (o && track_enabled(&o->song,t));
        if (!enabled && !previous && !b->source_fade[t]) {
            if (j<0) duck_block(e,NULL,duck,n);
            continue;
        }
        int bit=1<<t;
        bool muted=((b->active.mute|e->pending)&bit) || (b->active.solo && !(b->active.solo&bit));
        float (*a)[2]=stem ? stem[t] : &e->stem[t];
        if (!enabled || (e->song.midi[t].mode==OUT_MIDI && e->song.source[t].param[SOURCE_TYPE]!=LOOP))
            memset(a,0,n*sizeof *a);
        if (previous && o->song.midi[t].mode==OUT_MIDI && o->song.source[t].param[SOURCE_TYPE]!=LOOP)
            memset(old[t],0,n*sizeof old[t][0]);
        if (muted || b->mute[t]) for (int i=0; i<n; i++) {
            b->mute[t]=ramp(b->mute[t],muted);
            for (int c=0; c<2; c++) a[i][c]*=1-b->mute[t];
        }
        bool ducked=j>=0 && (mask&bit);
        if (ducked) for (int i=0; i<n; i++) {
            for (int c=0; c<2; c++) {
                a[i][c]*=duck[i];
                if (previous) old[t][i][c]*=duck[i];
            }
        }
        if (targets&bit) for (int i=0; i<n; i++) for (int c=0; c<2; c++) {
            a[i][c]*=pump[i];
            if (previous) old[t][i][c]*=pump[i];
        }
        if (dipped&bit) {
            accent_track(a,dip,n);
            if (previous) accent_track(old[t],dip,n);
        }
        if (o) for (int i=0; i<n; i++) for (int c=0; c<2; c++) {
            float x=short_tail ? a[i][c] : a[i][c]*gain[i];
            float y=previous ? old[t][i][c]*(1-o->bus.mute[t])*(short_tail ? 1 : 1-gain[i]) : 0;
            echo[i][c]+=x*b->send[t][0]+y*o->bus.send[t][0];
            verb[i][c]+=x*b->send[t][1]+y*o->bus.send[t][1];
            a[i][c]=x+y;
        }
        // Crossfade the last audible stereo value into the new source.
        // A second change mid-fade starts from the actual blended stem.
        if (b->source_fade[t]) for (int i=0; i<n && b->source_fade[t]; i++) {
            float f=--b->source_fade[t]/256.f;
            for (int c=0; c<2; c++) a[i][c]+=f*(b->previous[t][c]-a[i][c]);
        }
        if (j<0) duck_block(e,a,duck,n);
        float peak=e->peak[t];
        for (int i=0; i<n; i++) for (int c=0; c<2; c++) {
            float x=a[i][c];
            if (fabsf(x)>peak) peak=fabsf(x);
            out[2*i+c]+=x;
        }
        e->peak[t]=peak;
        if (!o && e->pad[t].ramp) {
            const float *prev=e->pad[t].previous;
            for (int i=0; i<n; i++) {
                float f=((b->frames-n+i)%CONTROL+1)/(float)CONTROL;
                float d=prev[0]+f*(b->send[t][0]-prev[0]), v=prev[1]+f*(b->send[t][1]-prev[1]);
                for (int c=0; c<2; c++) {
                    echo[i][c]+=a[i][c]*d;
                    verb[i][c]+=a[i][c]*v;
                }
            }
        } else if (!o && (b->send[t][0] || b->send[t][1]))
            for (int i=0; i<n; i++) for (int c=0; c<2; c++) {
                echo[i][c]+=a[i][c]*b->send[t][0];
                verb[i][c]+=a[i][c]*b->send[t][1];
            }
        if (stem) memcpy(e->stem[t],a[n-1],sizeof *a);
    }
    if (e->looper) looper_mix(e,out,echo,verb,n);
    b->master.pulse=false;
    for (int i=0; i<n; i++) master(e,echo[i],verb[i],out+2*i);
    if (b->master.processing) output_block(&b->master,out,n);
}

void bus_frame(Engine *e, float *out) {
    bus_block(e,NULL,out,1);
}
