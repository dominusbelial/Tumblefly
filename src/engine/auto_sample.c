// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "auto_sample.h"
#include <errno.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { MARGIN=RATE/200, QUIET=RATE/8, LATENCY=RATE/2 };
int auto_roots(const AutoPlan *p) { return 1+(p->high-p->low+p->step-1)/p->step; }
int auto_velocity(const AutoPlan *p, int l) {
    static const int v[][3]={{90},{55,115},{40,80,120}};
    return v[p->layers-1][l];
}
int auto_bytes(const AutoPlan *p) {
    return auto_roots(p)*p->layers*((p->hold+p->tail)*(RATE/10)+MARGIN)*4;
}

static int magnitude(const int16_t *x) {
    int a=abs(x[0]), b=abs(x[1]);
    return a>b ? a : b;
}

static const char *take(AutoJob *j, Region *r, int key, int velocity, int16_t *buf, int *peak) {
    const AutoPlan *p=&j->plan;
    int hold=p->hold*(RATE/10), duration=hold+p->tail*(RATE/10);
    int quiet=0, noise=0;
    atomic_store(&j->progress,0);
    atomic_store(&j->phase,AUTO_WAIT);
    // Require a contiguous quiet floor, then measure onset against that floor.
    for (int t=0; quiet<QUIET; t+=BLOCK) {
        if (atomic_load(&j->cancel)) return "Cancelled";
        if (t>=RATE*8) return "Input too loud - wait for silence";
        if (!j->read(j->context,buf,BLOCK)) return "Audio input lost";
        for (int i=0; i<BLOCK; i++) {
            int x=magnitude(buf+2*i);
            if (x>104) quiet=noise=0;
            else { quiet++; if (x>noise) noise=x; }
        }
    }
    if (atomic_load(&j->cancel)) return "Cancelled";
    if (!j->midi(j->context,MIDI_ATTACK,key,velocity)) return "MIDI output lost";
    atomic_store(&j->phase,AUTO_HOLD);
    int onset=EMPTY, threshold=noise*3+12, frames=0, end=duration+LATENCY;
    bool held=true;
    const char *error=NULL;
    while (frames<end || held) {
        if (atomic_load(&j->cancel)) { error="Cancelled"; break; }
        int n=held ? hold-frames : end-frames;
        if (n>BLOCK) n=BLOCK;
        if (!j->read(j->context,buf+2*frames,n)) { error="Input or MIDI lost"; break; }
        if (onset==EMPTY) {
            for (int i=frames; i<frames+n && i<LATENCY; i++)
                if (magnitude(buf+2*i)>threshold) {
                    onset=i;
                    end=duration+i;
                    break;
                }
            if (onset==EMPTY && frames+n>=LATENCY) { error="No note - check input and channel"; break; }
        }
        frames+=n;
        atomic_store(&j->progress,frames<duration ? frames : duration);
        if (held && frames==hold) {
            if (!j->midi(j->context,MIDI_RELEASE,key,0)) return "MIDI output lost";
            held=false;
            atomic_store(&j->phase,AUTO_TAIL);
        }
    }
    if (held) j->midi(j->context,MIDI_RELEASE,key,0);
    if (error) return error;
    // Pad short device latencies to the same five milliseconds of pre-roll.
    int count=duration+MARGIN, lead=onset<MARGIN ? onset : MARGIN;
    int16_t *pcm=calloc(count,4);
    if (!pcm) return "Out of memory";
    memcpy(pcm+2*(MARGIN-lead),buf+2*(onset-lead),4*(duration+lead));
    for (int i=0; i<count*2; i++) if (abs(pcm[i])>*peak) *peak=abs(pcm[i]);
    r->sample=(Sample){RATE,2,count,pcm};
    if (p->loop) {
        // Round the sustain window to whole nominal cycles. The SAMPLE
        // interpolator crossfades into its pre-roll on each wrap.
        double period=RATE/(440*exp2((key-69)/12.0));
        r->start=MARGIN+hold*2/5;
        r->end=r->start+lround(round(.45*hold/period)*period);
    }
    return NULL;
}

static const char *save(AutoJob *j, KeyMap *m, const char *dest, int peak) {
    char tmp[]="instruments/.take-XXXXXX", path[128];
    if (!mkdtemp(tmp)) return "Cannot create instrument";
    snprintf(path,sizeof path,"%s/manifest",tmp);
    FILE *f=fopen(path,"wx");
    bool ok=f && fprintf(f,"TFMAP 1\n%d %d\n",m->roots,m->layers)>0;
    for (int z=0; ok && z<m->roots; z++) for (int l=0; ok && l<m->layers; l++) {
        Region *r=&m->region[z][l];
        Sample *s=&r->sample;
        if (atomic_load(&j->cancel)) { ok=false; break; }
        // One gain across every key, channel and velocity, with ~1 dB headroom.
        for (int i=0; i<s->frames*2; i++) s->pcm[i]=s->pcm[i]*29000/peak;
        snprintf(path,sizeof path,"%s/%03d-%03d.wav",tmp,m->key[z],m->velocity[l]);
        ok=sample_save(s,path) && fprintf(f,"%d %d %d %d\n",m->key[z],m->velocity[l],r->start,r->end)>0;
        if (ok) atomic_fetch_add(&j->written,1);
    }
    if (f && fclose(f)) ok=false;
    struct stat st;
    if (ok && !atomic_load(&j->cancel) && lstat(dest,&st) && errno==ENOENT && !rename(tmp,dest)) return NULL;
    for (int z=0; z<m->roots; z++) for (int l=0; l<m->layers; l++) {
        snprintf(path,sizeof path,"%s/%03d-%03d.wav",tmp,m->key[z],m->velocity[l]);
        unlink(path);
    }
    snprintf(path,sizeof path,"%s/manifest",tmp);
    unlink(path);
    rmdir(tmp);
    return atomic_load(&j->cancel) ? "Cancelled" : "Cannot write instrument";
}

static const char *run(AutoJob *j) {
    const AutoPlan *p=&j->plan;
    if (!map_name(p->name) || p->low<0 || p->low>p->high || p->high>127 ||
        (p->step!=3 && p->step!=4 && p->step!=6) || p->layers<1 || p->layers>3 ||
        p->hold<5 || p->hold>100 || p->tail<0 || p->tail>50) return "Invalid instrument settings";
    if (auto_bytes(p)>j->available) return "Bank full - shorten range or hold";
    struct stat st;
    char dest[64];
    snprintf(dest,sizeof dest,"instruments/%s",p->name);
    if ((mkdir("instruments",0755) && errno!=EEXIST) || lstat("instruments",&st) || !S_ISDIR(st.st_mode))
        return "Cannot create instruments folder";
    if (!lstat(dest,&st) || errno!=ENOENT) return "Instrument name already used";
    KeyMap *m=calloc(1,sizeof *m);
    int16_t *buf=malloc(4*((p->hold+p->tail)*(RATE/10)+LATENCY));
    if (!m || !buf) { free(m); free(buf); return "Out of memory"; }
    strcpy(m->name,p->name);
    m->roots=auto_roots(p);
    m->layers=p->layers;
    m->bytes=auto_bytes(p);
    int peak=0;
    const char *error=NULL;
    if (!j->midi(j->context,MIDI_CLAIM,0,0)) error="MIDI output unavailable";
    for (int z=0; !error && z<m->roots; z++) {
        m->key[z]=z==m->roots-1 ? p->high : p->low+p->step*z;
        for (int l=0; !error && l<m->layers; l++) {
            atomic_store(&j->index,z*m->layers+l);
            m->velocity[l]=auto_velocity(p,l);
            error=take(j,&m->region[z][l],m->key[z],m->velocity[l],buf,&peak);
        }
    }
    if (!j->midi(j->context,MIDI_FINISH,0,0) && !error) error="MIDI output lost";
    free(buf);
    if (!error) {
        atomic_store(&j->phase,AUTO_WRITE);
        error=save(j,m,dest,peak);
    }
    if (error) map_free(m);
    else j->result=m;
    return error;
}

void auto_sample(AutoJob *j) {
    j->error=run(j);
    if (j->error && atomic_load(&j->cancel)) j->error="Cancelled - takes discarded";
    atomic_store(&j->done,1);
}
