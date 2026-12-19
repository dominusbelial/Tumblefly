// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "usb.h"
#include <errno.h>
#include <sys/stat.h>
#include <fcntl.h>
#include <math.h>
#include <unistd.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static unsigned read16(const unsigned char *b) {
    return b[0]+256u*b[1];
}
static unsigned read32(const unsigned char *b) {
    return read16(b)+(read16(b+2)<<16);
}

bool sample_load(Sample *out, const char *path) {
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    return sample_read(out,f);
}

// A NULL destination checks the complete chunk layout without loading PCM.
bool sample_read(Sample *out, FILE *f) {
    unsigned char b[16];
    Sample s={0};
    bool ok=false;
    if (fseek(f,0,SEEK_END)) goto done;
    long length=ftell(f);
    if (length<44 || (out && length>WAV_LIMIT) || length>UINT32_MAX || fseek(f,0,SEEK_SET)) goto done;
    if (fread(b,1,12,f)!=12 || memcmp(b,"RIFF",4) || memcmp(b+8,"WAVE",4) ||
        read32(b+4)!=(unsigned)length-8) goto done;
    unsigned left=(unsigned)length-12;
    while (left) {
        if (left<8 || fread(b,1,8,f)!=8) goto done;
        unsigned len=read32(b+4);
        if (len>left-8 || len+(len&1)>left-8) goto done;
        left-=8+len+(len&1);
        if (!memcmp(b,"fmt ",4)) {
            if (s.rate || len<16 || fread(b,1,16,f)!=16) goto done;
            s.channels=read16(b+2);
            unsigned rate=read32(b+4);
            if (read16(b)!=1 || read16(b+14)!=16 || (s.channels!=1 && s.channels!=2) ||
                !rate || rate>384000 || read16(b+12)!=2u*s.channels ||
                read32(b+8)!=rate*2*s.channels) goto done;
            s.rate=(int)rate;
            len-=16;
        } else if (!memcmp(b,"data",4)) {
            if (!s.rate || s.frames || !len || len%(2*s.channels)) goto done;
            s.frames=len/(2*s.channels);
            if (out) {
                s.pcm=malloc(len);
                if (!s.pcm || fread(s.pcm,1,len,f)!=len) goto done;
                for (unsigned i=0; i<len/2; i++)
                    s.pcm[i]=(int16_t)read16((unsigned char *)(s.pcm+i));
                len=0;
            }
        }
        if (fseek(f,len+(len&1),SEEK_CUR)) goto done;
    }
    ok=s.frames>0;
    if (ok && out) { free(out->pcm); *out=s; }
done:
    if (!ok) free(s.pcm);
    fclose(f);
    return ok;
}

void bank_free(Bank *bank) {
    for (int i=0; i<bank->maps; i++) map_free(bank->map[i]);
    for (int i=0; i<SAMPLES; i++) free(bank->slot[i].pcm);
    if (bank->pack) for (int i=SAMPLES; i<BANK_SLOTS; i++) free(bank->slot[i].pcm);
    *bank=(Bank){0};
}

static void put16(FILE *f, unsigned n) {
    fputc(n&255,f);
    fputc((n>>8)&255,f);
}
static void put32(FILE *f, unsigned n) {
    put16(f,n);
    put16(f,n>>16);
}

static void header(FILE *f, unsigned frames, int rate, int bits, int channels) {
    int stride=channels*(bits/8);
    unsigned bytes=frames*stride;
    fwrite("RIFF",1,4,f);
    put32(f,bytes+36);
    fwrite("WAVEfmt ",1,8,f);
    put32(f,16); put16(f,1); put16(f,channels);
    put32(f,rate); put32(f,rate*stride); put16(f,stride); put16(f,bits);
    fwrite("data",1,4,f);
    put32(f,bytes);
}

bool sample_save(const Sample *s, const char *path) {
    if (!s->pcm || (s->channels!=1 && s->channels!=2) || s->frames<1 || s->frames>(WAV_LIMIT-44)/(2*s->channels)) return false;
    FILE *f=fopen(path,"wbx");
    if (!f) return false;
    header(f,s->frames,s->rate,16,s->channels);
    for (int i=0; i<s->channels*s->frames; i++) put16(f,s->pcm[i]);
    bool ok=!ferror(f);
    if (!fclose(f) && ok) return true;
    remove(path);
    return false;
}

// Merge local step deadlines just like the player. Only Tracker tempo
// commands can change the duration. Jitter never moves a tempo command.
static double grid_seconds(const Song *s, uint64_t end, int *effective) {
    int bpm=s->bpm, row[TRACKS]={0}, pos[TRACKS]={0};
    uint64_t frames=0, clock=0, next[TRACKS], step[TRACKS]={0};
    for (int t=0; t<TRACKS; t++)
        next[t]=track_enabled(s,t) && !s->source[t].param[SOURCE_TYPE] ? 0 : end;
    while (clock<end) {
        uint64_t due=end;
        for (int t=0; t<TRACKS; t++) {
            if (next[t]<=clock) {
                int i=step[t]%STEPS;
                if (!i && step[t]) advance_order(s,&row[t],&pos[t]);
                int p=phrase_index(s,t,row[t],pos[t]);
                if (p!=EMPTY) for (int k=0; k<VOICES; k++) {
                    const Step *f=&s->phrase[p][i][k];
                    if (f->fx==TEMPO) bpm=f->value;
                }
                next[t]=track_deadline(s,t,++step[t]*STEP_UNITS);
            }
            if (next[t]<due) due=next[t];
        }
        if (!frames) *effective=bpm;
        else if (bpm!=*effective) *effective=0;
        uint64_t count=(due-clock+bpm-1)/bpm;
        clock+=count*bpm;
        frames+=count;
    }
    return (frames-(clock-end)/(double)bpm)/RATE;
}

static bool plan_for(const Song *s, const int *v, double seconds, Plan *p) {
    for (int i=0; i<EXPORT_FIELDS; i++)
        if (v[i]<output_min[i] || v[i]>output_max[i]) return false;
    if (v[BPM_MIN]>v[BPM_MAX]) return false;
    *p=(Plan){.bpm=s->bpm,.bits=v[BIT_DEPTH] ? 24 : 16,.rate=v[SAMPLE_RATE] ? 44100 : RATE,
              .stems=v[STEMS],.score=v[LENGTH_MODE]==SCORE};
    if (s->arrangement.length && v[LENGTH_MODE]<=BY_BARS) {
        p->arranged=v[LENGTH_MODE]==WHOLE_SONG;
        p->bars=v[BARS];
        uint64_t frames=arrangement_frames(s,&p->bars,p->arranged);
        if (frames>21600u*RATE) return false;
        p->music=frames;
        seconds=frames/(double)RATE+(p->arranged ? TAIL_SECONDS : 0);
    } else if (v[LENGTH_MODE]<=BY_BARS) {
        uint64_t end=v[LENGTH_MODE]==BY_BARS ? v[BARS]*bar_units(s) :
                     (uint64_t)song_bars(s)*STEPS*STEP_UNITS;
        p->bars=end/bar_units(s);
        seconds=grid_seconds(s,end,&p->effective);
    } else if (!seconds) seconds=v[CENTISECONDS]/100.0;
    if (!isfinite(seconds) || seconds<=0 || seconds>21600) return false;
    p->frames=llround(seconds*p->rate);
    if (!p->frames || p->frames>(UINT32_MAX-36)/(p->bits/4)) return false;
    if (!p->score) return true;
    // Prefer the original feel and about 1.5 seconds for the release.
    double unit=bar_units(s)/(double)RATE;
    double best=1e9, tail=fmin(1.5,seconds*0.15);
    for (int bpm=v[BPM_MIN]; bpm<=v[BPM_MAX]; bpm++) {
        int near=(int)((seconds-tail)*bpm/unit);
        for (int n=near; n<=near+1; n++) {
            double remaining=seconds-n*unit/bpm;
            if (!n || remaining<fmin(0.25,seconds*0.05)) continue;
            double cost=fabs(remaining-tail)+0.035*abs(bpm-s->bpm);
            if (cost>=best) continue;
            best=cost;
            p->bpm=bpm;
            p->bars=n;
            p->music=(n*bar_units(s)+bpm-1)/bpm;
        }
    }
    if (!p->bars) {
        p->bpm=v[BPM_MAX];
        p->music=llround(seconds*0.85*RATE);
    }
    return true;
}

bool export_plan(const Song *s, double seconds, Plan *p) {
    return plan_for(s,s->output,seconds,p);
}

bool usb_plan(const Song *s, bool stems, Plan *p) {
    int v[EXPORT_FIELDS];
    memcpy(v,default_output,sizeof v);
    v[LENGTH_MODE]=WHOLE_SONG;
    v[SAMPLE_RATE]=1;
    v[BIT_DEPTH]=0;
    v[STEMS]=stems;
    if (!plan_for(s,v,0,p)) return false;
    const Arrangement *a=&s->arrangement;
    for (int i=0; i<a->length; i++) {
        const SongScene *c=&a->scene[a->order[i]];
        if (!i) p->effective=c->ramp ? s->bpm : c->state.bpm;
        if (p->effective!=c->state.bpm) p->effective=0;
    }
    return true;
}

enum { TAPS=32, PHASES=147, CHANNELS=2*(1+TRACKS) };
// 48000 -> 44100 advances 160/147 samples per frame. Precompute a
// normalized windowed sinc for each fractional position, shared by stems.
static void kernels(float h[PHASES][TAPS]) {
    const double pi=3.141592653589793;
    for (int i=0; i<PHASES; i++) {
        double sum=0;
        for (int j=0; j<TAPS; j++) {
            double x=j-(TAPS/2-1)-i/(double)PHASES;
            double w=0.5+0.5*cos(2*pi*x/TAPS);
            h[i][j]=w*(x ? sin(pi*0.88*x)/(pi*x) : 0.88);
            sum+=h[i][j];
        }
        for (int j=0; j<TAPS; j++) h[i][j]/=sum;
    }
}

static void pcm(FILE *f, int bits, float x) {
    int n=(int)(fmaxf(-1,fminf(1,x))*(bits==16 ? 32767 : 8388607));
    put16(f,n);
    if (bits==24) fputc(((unsigned)n>>16)&255,f);
}

bool wav_stream(Engine *e, const Plan *p, FILE **f, const int *track, int files,
                void (*progress)(void *,int), void *data, const atomic_bool *cancel) {
    bool ok=true;
    for (int i=0; i<files; i++) {
        header(f[i],p->frames,p->rate,p->bits,2);
        if (ferror(f[i])) return false;
    }
    Engine *storage=NULL;
    if (e->song.arrangement.length && !e->outgoing) {
        storage=malloc(sizeof *storage);
        if (storage) {
            engine_init(storage,&e->song,e->bank);
            e->outgoing=storage;
        } else ok=false;
    }
    e->offline=true;
    e->fill=false;
    engine_play(e,0,0,EMPTY);
    e->tempo_lock=p->score;
    if (p->score) e->bpm=p->bpm;
    float h[PHASES][TAPS], ring[TAPS][CHANNELS]={0};
    bool convert=p->rate!=RATE;
    if (convert) kernels(h);
    unsigned src=0, fade=p->rate/5;
    if (fade>p->frames/3) fade=p->frames/3;
    if (!fade) fade=1;
    for (unsigned n=0; ok && n<p->frames; n++) {
        uint64_t time=(uint64_t)n*160;
        unsigned center=convert ? time/PHASES : n;
        while (src<=center+(convert ? TAPS/2 : 0)) {
            if ((p->score || p->arranged) && src==p->music) engine_tail(e);
            float *frame=ring[src%TAPS];
            engine_render(e,frame,1);
            for (int i=1; i<files; i++) memcpy(frame+2*i,e->stem[track[i]],sizeof e->stem[0]);
            src++;
        }
        float gain=1;
        if ((p->score || p->arranged) && p->frames-n<=fade) gain=(p->frames-n-1)/(float)fade;
        for (int c=0; c<2*files; c++) {
            float x=ring[center%TAPS][c];
            if (convert) {
                x=0;
                for (int j=0; j<TAPS; j++) x+=ring[(src+j)%TAPS][c]*h[time%PHASES][j];
                // Band-limited interpolation can overshoot the master sample ceiling.
                if (c<2 && e->song.fx[LIMITER] && fabsf(x)>LIMIT_CEILING)
                    x=copysignf(LIMIT_CEILING,x);
            }
            pcm(f[c/2],p->bits,x*gain);
        }
        if (!(n%4096)) {
            for (int i=0; i<files; i++) if (ferror(f[i])) ok=false;
            if (progress) progress(data,(uint64_t)n*100/p->frames);
            if (cancel && atomic_load(cancel)) ok=false;
        }
    }
    e->tempo_lock=e->offline=false;
    if (storage) { e->outgoing=NULL; free(storage); }
    return ok;
}

bool export_wav(Engine *e, const char *path, const Plan *p, void (*progress)(void *,int), void *data) {
    int files=1, track[1+TRACKS];
    int mask=export_tracks(&e->song);
    if (p->stems) for (int t=0; t<TRACKS; t++)
        if (mask&(1<<t)) track[files++]=t;
    FILE *f[1+TRACKS]={0};
    char name[1+TRACKS][4096], temp[1+TRACKS][4104];
    size_t len=strlen(path);
    if (len+12>=sizeof name[0]) return false;
    if (len>=4 && !strcmp(path+len-4,".wav")) len-=4;
    bool ok=true;
    bool fresh[1+TRACKS]={0};
    struct stat identity[1+TRACKS];
    int opened=0;
    for (int i=0; i<files; i++) {
        if (i) snprintf(name[i],sizeof name[i],"%.*s-T%d.wav",(int)len,path,track[i]+1);
        else strcpy(name[i],path);
        snprintf(temp[i],sizeof temp[i],"%.*s.tmp",(int)sizeof name[i]-1,name[i]);
        // Preserve explicit Standard overwrites. A fresh path stays exclusive
        // through publication, even if another renderer finishes first.
        struct stat st;
        fresh[i]=lstat(name[i],&st) && errno==ENOENT;
        f[i]=fopen(temp[i],"wbx");
        if (!f[i]) { ok=false; break; }
        opened++;
        if (fstat(fileno(f[i]),&identity[i])) { ok=false; break; }
    }
    if (ok) ok=wav_stream(e,p,f,track,files,progress,data,NULL);
    for (int i=0; i<opened; i++) {
        if (ferror(f[i])) ok=false;
        if (fclose(f[i])) ok=false;
    }
    for (int i=opened-1; i>=0; i--) {
        if (ok && renameat2(AT_FDCWD,temp[i],AT_FDCWD,name[i],fresh[i] ? RENAME_NOREPLACE : 0)) {
            ok=false;
            for (int k=i+1; k<opened; k++) {
                struct stat st;
                if (fresh[k] && !lstat(name[k],&st) && st.st_dev==identity[k].st_dev &&
                    st.st_ino==identity[k].st_ino) remove(name[k]);
            }
        }
        if (!ok) remove(temp[i]);
    }
    if (ok && progress) progress(data,100);
    return ok;
}

bool render_wav(Engine *e, const char *path, unsigned seconds) {
    if (!seconds || seconds>21600) return false;
    Plan plan={.frames=seconds*RATE,.rate=RATE,.bits=16};
    return export_wav(e,path,&plan,NULL,NULL);
}
