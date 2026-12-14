// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>
#include <string.h>

int loop_bars(const Song *song, const Sample *s, int frames, int bpm) {
    if (!s || !s->rate) return 1;
    uint64_t unit=bar_units(song)/RATE*s->rate;
    int bars=((uint64_t)frames*bpm+unit/2)/unit;
    return bars ? bars : 1;
}

// Negative starts name exact slice boundaries. A replacement WAV or
// instrument may have fewer cuts, so always intersect with the live slot.
void loop_region(const Instrument *a, const int *p, int frames, int *first, int *limit) {
    int start=p[L_START];
    *first=start>=0 ? (int64_t)frames*start/1000 :
        -start<=a->slices.count ? a->slices.frame[-start-1] : 0;
    if (*first>=frames) *first=0;
    *limit=((int64_t)frames*p[L_END]+999)/1000;
    if (*limit<=*first) *limit=frames;
}

static bool plays(const Engine *e, int t, uint64_t pass) {
    const int *p=e->song.source[t].param;
    uint32_t x=e->song.seed ^ (0x9e3779b9u*(t+1)) ^ (uint32_t)pass*0x85ebca6bu;
    x^=x>>16; x*=0x7feb352d; x^=x>>15; x*=0x846ca68b; x^=x>>16;
    return !(pass%p[L_SKIP]) && (int)(x%100)<p[L_CHANCE];
}

static void crossfade(LoopPlayer *l, int ms) {
    l->fade=l->cross=ms*(RATE/1000);
    l->age=0;
    l->previous=0;
}

// Positions here and in the grain search are relative to the selected region.
static inline float read_at(const Sample *s, int first, int len, double x, int c) {
    if (x>=len) {
        // Reflect very short clips at the edges instead of reading outside
        // the selection or introducing a discontinuity within a grain.
        x=fmod(x,2.*len);
        if (x>=len) x=2.*len-x;
    }
    int i=(int)x;
    if (i>=len-1) return s->pcm[(first+len-1)*s->channels+c];
    const int16_t *a=s->pcm+(first+i)*s->channels+c;
    return a[0]+(float)(x-i)*(a[s->channels]-a[0]);
}

// Share the interpolation index and fraction across stereo channels.
static inline void read_frame(const Sample *s, int first, int len, double x, float *frame) {
    if (s->channels==2 && x<len-1) {
        int i=(int)x;
        const int16_t *a=s->pcm+2*(first+i);
        float f=x-i;
        frame[0]=a[0]+f*(a[2]-a[0]);
        frame[1]=a[1]+f*(a[3]-a[1]);
    } else {
        frame[0]=read_at(s,first,len,x,0);
        if (s->channels==2) frame[1]=read_at(s,first,len,x,1);
    }
}

enum { OVERLAP=384, TAPS=16 };
// Waveform-similarity overlap-add. Compare a sparse 8 ms excerpt of the
// outgoing grain against candidates within 6 ms of the grid position.
// Refine the best offset to one output frame. Both channels move together.
static double match(const Sample *s, LoopPlayer *l, double target, double rate) {
    int len=l->limit-l->first;
    double max=len-(l->hop+OVERLAP)*rate;
    if (max<=0 || fabs(target-l->grain)<1e-6) return target;
    if (target>max) target=max;
    float ref[TAPS];
    int channel=0;
    if (s->channels==2) {
        float energy[2]={0};
        for (int c=0; c<2; c++) for (int i=0; i<TAPS; i++)
            energy[c]+=fabsf(read_at(s,l->first,len,l->grain+i*(OVERLAP/TAPS)*rate,c));
        channel=energy[1]>energy[0];
    }
    for (int i=0; i<TAPS; i++)
        ref[i]=read_at(s,l->first,len,l->grain+i*(OVERLAP/TAPS)*rate,channel);
    double best=target;
    float score=INFINITY;
    for (int step=6; step; step/=6) {
        double center=best;
        int range=step==6 ? 288 : 5;
        for (int j=-range; j<=range; j+=step) {
            double x=center+j*rate;
            if (x<0 || x>max) continue;
            float err=0;
            for (int i=0; i<TAPS; i++) {
                float d=read_at(s,l->first,len,x+i*(OVERLAP/TAPS)*rate,channel)-ref[i];
                err+=d*d;
                if (err>score) break;
            }
            if (err<score || (err==score && fabs(x-target)<fabs(best-target))) {
                score=err;
                best=x;
            }
        }
    }
    return best;
}

static void begin_pass(Engine *e, int t, const Sample *s, uint64_t start, bool join, uint64_t clock) {
    const int *p=e->song.source[t].param;
    LoopPlayer *l=&e->player[t];
    int len=l->limit-l->first;
    int detected=l->length==LENGTH_DETECT ? e->bank->tempo[s-e->bank->slot].bpm : 0;
    int bars=loop_bars(&e->song,s,len,detected ? detected : e->bpm);
    uint64_t bar=bar_units(&e->song);
    uint64_t duration=l->length && l->length!=LENGTH_DETECT ? (bar/2)<<(l->length-1) : bar*bars;
    if (l->fit!=FIT_TRIM && l->mode!=RESTART_FREE)
        duration=duration*4/track_rate(&e->song,t);
    if (join) {
        uint64_t interval=l->interval*bar;
        if (l->mode==RESTART_BARS) {
            uint64_t groups=clock/interval;
            start=groups*interval;
            l->pass=groups*((interval+duration-1)/duration);
            l->restart=start+interval;
        }
        uint64_t extra=(clock-start)/duration;
        start+=extra*duration;
        l->pass+=extra;
    }
    l->start=start;
    l->end=start+duration;
    l->position=0;
    if (join || (l->fit!=FIT_TRIM && l->mode!=RESTART_FREE)) {
        if (l->mode==RESTART_FREE) {
            double x=e->frame*(double)s->rate/RATE;
            l->pass=(uint64_t)(x/len);
            l->position=fmod(x,len);
        } else {
            double phase=(clock-start)/(double)duration;
            l->position=l->fit==FIT_TRIM ? phase*duration/e->bpm*s->rate/RATE : phase*len;
            if (l->fit!=FIT_STRETCH) l->position*=l->speed;
        }
    }
    l->audible=plays(e,t,l->pass);
    l->started=true;
    l->grain=l->position;
    crossfade(l,p[L_FADE]);
    if (!l->audible) l->cross=0;
    e->generator[t].scene.loop.bars=bars;
}

int loop_cuts(const SliceMap *map, int first, int limit, int *cuts) {
    int n=0;
    for (int i=0; i<map->count; i++) {
        int at=map->frame[i];
        if (at<first || at>=limit) continue;
        if (cuts) cuts[n]=at-first;
        n++;
    }
    return n;
}

// Return a note denominator, or zero at rest. The separate performance
// head never moves pass boundaries, skip decisions or the Stretch search.
int loop_repeat(int y) {
    return y<-33 ? 4 : y<-6 ? 8 : y>33 ? 32 : y>6 ? 16 : 0;
}

int loop_slice(int x, int count) {
    if (x>=-6 && x<=6) return 0;
    int bin=x<0 ? x+63 : x+50;
    return 1+bin*count/114;
}

static void bridge(LoopPlayer *l) {
    l->blend=96;
    memcpy(l->seam,l->history[(l->write-1)&1023],sizeof l->seam);
}

static void clip_move(LoopPlayer *l, const SliceMap *map, unsigned word, uint64_t clock) {
    int scrub=pad_axis(word,0), repeat=loop_repeat(pad_axis(word,1));
    int len=l->limit-l->first, cuts[SLICES], n=0;
    int x=pad_axis(word,2);
    if (x) n=loop_cuts(map,l->first,l->limit,cuts);
    int slice=loop_slice(x,n ? n : 8);
    if (slice==l->slice && scrub==l->scrub && repeat==l->repeat) return;
    double pos=l->position;
    if (slice) pos=slice==l->slice ? l->cursor-l->scrub*(double)len/126 :
                   n ? cuts[slice-1] : (slice-1)*len/8.;
    pos+=scrub*(double)len/126;
    l->anchor=l->cursor=fmod(pos+2.*len,len);
    l->slice=slice;
    l->scrub=scrub;
    l->repeat=repeat;
    if (repeat) l->until=clock+16*STEP_UNITS/repeat;
    bridge(l);
}

// Fractional tick lengths (e.g. half a 7/8 bar at 4x) split locally.
// The shortest possible pass is longer than an engine span.
void loop_block(Engine *e, int t, float out[][2], int n) {
    LoopPlayer *l=&e->player[t];
    Scene *scene=&e->generator[t].scene;
    const int *p=e->song.source[t].param;
    const Instrument *a=&e->song.instrument[p[PATCH_ID]];
    const int *v=a->param;
    const Sample *s=e->bank ? &e->bank->slot[v[SLOT]] : NULL;
    memset(out,0,n*sizeof *out);
    scene->loop.audible=false;
    if (*a->folder || !s || !s->pcm || !uses_sample(v[TYPE])) {
        l->bpm=0;
        l->start=e->tempo_clock;
        return;
    }
    int first, limit;
    loop_region(a,p,s->frames,&first,&limit);
    int len=limit-first;
    uint64_t clock=e->tempo_clock, bar=bar_units(&e->song);
    bool free_run=p[L_RESTART]==RESTART_FREE;
    bool stretch=!free_run && p[L_FIT]==FIT_STRETCH;
    const Chord *ch=p[L_FOLLOW]==KEY_CHORD ? current_chord(e) : NULL;
    int shift=p[L_FOLLOW] && !free_run ?
        (e->song.root+(ch ? ch->degree : 0)-v[ROOT_NOTE]+150)%12-6 : 0;
    const Tuning *tuning=&e->song.tuning;
    double offset=0;
    int hz=p[L_FOLLOW] && !free_run ? tuning->hz : 440;
    if (ch && !free_run && tuning->id!=TET) {
        int degree=degree_mode(tuning) ? nearest_degree(tuning,ch->degree*100) : ch->degree;
        offset=degree_cents(tuning,degree)/100-ch->degree;
    }
    if (l->shift!=shift || l->offset!=offset || l->hz!=hz || !l->speed) {
        l->hz=hz;
        l->shift=shift;
        l->offset=offset;
        l->speed=exp2((shift+offset)/12.)*(hz/440.);
        if (stretch && l->started && l->audible) { l->grain=l->position; crossfade(l,p[L_FADE]); }
    }
    if (l->done && p[L_RESTART]==RESTART_ONCE) return;
    int rate=p[L_FIT]==FIT_TRIM ? NORMAL_RATE : e->song.feel[t].speed;
    bool timing=!free_run && (l->meter!=e->song.rhythm.meter || l->rate!=rate || l->fit!=p[L_FIT] || l->length!=p[L_LENGTH] ||
                   (p[L_RESTART]==RESTART_BARS && l->interval!=p[L_BARS]));
    if (!l->bpm || l->slot!=v[SLOT] || l->first!=first || l->limit!=limit ||
        l->mode!=p[L_RESTART] || timing) {
        bool join=l->started || ((p[L_JOIN] || e->parent) && p[L_RESTART]!=RESTART_ONCE);
        l->meter=e->song.rhythm.meter; l->rate=rate;
        l->slot=v[SLOT]; l->first=first; l->limit=limit;
        l->fit=p[L_FIT]; l->mode=p[L_RESTART]; l->interval=p[L_BARS]; l->length=p[L_LENGTH];
        l->scrub=l->slice=l->repeat=l->blend=0;
        l->done=l->started=false;
        l->pass=0;
        l->hop=1104+13*t; // stagger searches on simultaneous tracks
        uint64_t at=l->bpm ? clock : l->start;
        l->bpm=e->bpm;
        l->start=join ? 0 : ((at+bar-1)/bar)*bar;
        l->restart=l->mode==RESTART_BARS ? l->start+bar*l->interval : UINT64_MAX;
        if (join) begin_pass(e,t,s,0,true,clock);
    }
    if (l->done || clock<l->start) return;
    if (!l->started) begin_pass(e,t,s,l->start,false,clock);
    if (l->bpm!=e->bpm) {
        // A Tracker tempo command on the downbeat arrives just after
        // tick() carried the fractional-frame overshoot into e->clock.
        bool downbeat=clock%bar<(unsigned)l->bpm;
        l->bpm=e->bpm;
        if (!free_run && l->fit==FIT_TRIM && l->mode!=RESTART_ONCE) {
            uint64_t next=downbeat ? clock-clock%bar : ((clock+bar-1)/bar)*bar;
            if (next<l->end && next>l->start) l->end=next;
        }
    }
next_span:
    if (!free_run && (clock>=l->end || clock>=l->restart)) {
        if (l->mode==RESTART_ONCE) { l->done=true; return; }
        uint64_t next=l->end;
        if (clock>=l->restart) {
            next=l->restart;
            l->restart+=bar*l->interval;
        }
        l->pass++;
        begin_pass(e,t,s,next,false,clock);
    }
    double natural=s->rate/(double)RATE*l->speed;
    double step=free_run || l->fit==FIT_TRIM ? natural :
                len*(double)e->bpm/(l->end-l->start)*(stretch ? 1 : l->speed);
    uint64_t stop=l->restart<l->end ? l->restart : l->end;
    // Count output frames including the current one. A region ending
    // exactly one frame short still needs the ramp into digital silence.
    double left=free_run ? 0 : (double)((stop-clock+e->bpm-1)/e->bpm);
    int count=!free_run && left<n ? (int)left : n;
    bool ending=!free_run && left<n+10*RATE/1000 &&
                (l->mode==RESTART_ONCE || !plays(e,t,l->pass+1));
    bool pad=!free_run && l->fit==FIT_TRIM && len-l->position<=step*(left-1)+1e-6;
    if (e->pad[t].clip || l->scrub || l->slice || l->repeat)
        clip_move(l,&a->slices,e->pad[t].clip,clock);
    bool moving=l->scrub || l->slice || l->repeat;
    for (int i=0; i<count; i++) {
        if (l->position>=len && (free_run || l->fit==FIT_REPITCH)) {
            if (free_run) {
                l->pass+=(uint64_t)(l->position/len);
                l->audible=plays(e,t,l->pass);
            }
            l->position=fmod(l->position,len);
            crossfade(l,p[L_FADE]);
        }
        if (moving) {
            if (l->repeat && clock+(uint64_t)i*e->bpm>=l->until) {
                l->cursor=l->anchor;
                l->until+=16*STEP_UNITS/l->repeat;
                bridge(l);
            }
            if (l->cursor>=len) {
                l->cursor=fmod(l->cursor,len);
                bridge(l);
            }
        }
        if (l->audible && (moving || l->position<len)) {
            if (stretch && l->age==l->hop) {
                l->previous=l->grain;
                l->grain=match(s,l,l->position,natural);
                l->age=0;
            }
            float gain=1;
            if (ending) gain=fmin(1,(left-i)/l->fade);
            if (pad && !moving)
                gain=fmin(gain,(len-l->position)/(step*l->fade));
            read_frame(s,first,len,moving ? l->cursor : stretch ? l->grain : l->position,out[i]);
            if (!moving && stretch && l->previous>0 && l->age<OVERLAP) {
                float old[2]={0};
                read_frame(s,first,len,l->previous,old);
                for (int c=0; c<s->channels; c++)
                    out[i][c]=old[c]+(out[i][c]-old[c])*(l->age/(float)OVERLAP);
            }
            for (int c=0; c<s->channels; c++) out[i][c]*=gain/32768;
            if (stretch) {
                l->grain+=natural;
                if (l->previous>0) l->previous+=natural;
                l->age++;
            }
        }
        if (moving) l->cursor+=stretch ? natural : step;
        if (l->blend) {
            float w=--l->blend/96.f;
            for (int c=0; c<s->channels; c++) out[i][c]+=w*(l->seam[c]-out[i][c]);
        }
        // Mirror the last few milliseconds into the incoming head. The
        // history is bounded and a new restart can interrupt a crossfade.
        if (l->cross) {
            int j=(l->write-1-2*(l->fade-l->cross))&1023;
            float w=--l->cross/(float)l->fade;
            for (int c=0; c<s->channels; c++)
                out[i][c]+=w*(l->history[j][c]-out[i][c]);
        }
        memcpy(l->history[l->write],out[i],sizeof *out);
        l->write=(l->write+1)&1023;
        l->position+=step;
    }
    if (count<n) {
        n-=count;
        out+=count;
        clock+=count*e->bpm;
        scene->loop.audible=false;
        goto next_span;
    }
    scene->loop.head=(first+fmin(moving ? l->cursor : l->position,len))/s->frames;
    scene->loop.audible=l->audible && (moving || l->position<len);
}
