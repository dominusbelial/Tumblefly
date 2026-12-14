// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "audio_io.h"
#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

_Static_assert(ATOMIC_LLONG_LOCK_FREE==2,"Requires lock-free frame counter");

// Reserve a JUNK chunk so a continuous take can graduate to RF64 in place.
enum { HEADER=80 };
static void put(unsigned char *p, uint64_t x, int bytes) {
    for (int i=0; i<bytes; i++, x>>=8) p[i]=x;
}

static bool checkpoint(Jam *j) {
    uint64_t data=4*j->frames, size=data+HEADER-8;
    bool wide=size>UINT32_MAX;
    unsigned char h[HEADER]={0};
    memcpy(h,wide ? "RF64" : "RIFF",4);
    put(h+4,wide ? UINT32_MAX : size,4);
    memcpy(h+8,wide ? "WAVEds64" : "WAVEJUNK",8);
    put(h+16,28,4);
    if (wide) {
        put(h+20,size,8); put(h+28,data,8); put(h+36,j->frames,8);
    }
    memcpy(h+48,"fmt ",4);
    put(h+52,16,4); put(h+56,1,2); put(h+58,2,2);
    put(h+60,RATE,4); put(h+64,4*RATE,4); put(h+68,4,2); put(h+70,16,2);
    memcpy(h+72,"data",4);
    put(h+76,wide ? UINT32_MAX : data,4);
    j->checkpoint=j->frames;
    return pwrite(j->fd,h,sizeof h,0)==sizeof h && !fdatasync(j->fd);
}

bool jam_begin(Jam *j) {
    return jam_prepare(j,false);
}

bool jam_prepare(Jam *j, bool counted) {
    if (mkdir("exports",0755) && errno!=EEXIST) return false;
    for (unsigned i=1; ; i++) {
        snprintf(j->path,sizeof j->path,"exports/jam-%04u.wav",i);
        snprintf(j->temp,sizeof j->temp,"%s.tmp",j->path);
        if (!access(j->path,F_OK)) continue;
        if (errno!=ENOENT) return false;
        j->fd=open(j->temp,O_WRONLY|O_CREAT|O_EXCL,0644);
        if (j->fd>=0) break;
        if (errno!=EEXIST) return false;
    }
    j->frames=j->checkpoint=0;
    if (!checkpoint(j)) { close(j->fd); unlink(j->temp); return false; }
    atomic_store(&j->elapsed,0);
    atomic_store(&j->head,0);
    atomic_store(&j->tail,0);
    atomic_store(&j->failed,0);
    atomic_store(&j->drops,0);
    j->counted=counted;
    atomic_store(&j->enabled,counted ? JAM_WAITING : JAM_RUNNING);
    return true;
}

// The UI disables the producer and waits for any in-flight copy before joining.
void jam_push(Jam *j, const float *pcm, unsigned frames) {
    if (atomic_load(&j->enabled)!=JAM_RUNNING) return;
    atomic_store(&j->copying,1);
    if (atomic_load(&j->enabled)==JAM_RUNNING) {
        atomic_fetch_add(&j->elapsed,frames);
        unsigned head=atomic_load(&j->head);
        while (frames) {
            if (head-atomic_load_explicit(&j->tail,memory_order_acquire)>=BLOCKS) {
                atomic_fetch_add(&j->drops,(frames+BLOCK-1)/BLOCK);
                break;
            }
            Block *b=&j->ring[head%BLOCKS];
            unsigned n=frames>BLOCK ? BLOCK : frames;
            b->count=n;
            memcpy(b->pcm,pcm,2*n*sizeof(float));
            atomic_store_explicit(&j->head,++head,memory_order_release);
            frames-=n; pcm+=2*n;
        }
    }
    atomic_store(&j->copying,0);
}

bool jam_drain(Jam *j) {
    unsigned tail=atomic_load(&j->tail), head=atomic_load_explicit(&j->head,memory_order_acquire);
    while (tail!=head) {
        const Block *b=&j->ring[tail%BLOCKS];
        unsigned char pcm[BLOCK*4];
        for (unsigned k=0; k<2*b->count; k++)
            put(pcm+2*k,(uint16_t)(int16_t)(b->pcm[k]*32767),2);
        ssize_t bytes=pwrite(j->fd,pcm,4*b->count,HEADER+4*j->frames);
        if (bytes<0 && errno==EINTR) continue;
        if (bytes>0) j->frames+=bytes/4;
        if (bytes!=4*b->count || (j->frames-j->checkpoint>=2*RATE && !checkpoint(j))) {
            atomic_store(&j->enabled,0);
            atomic_store(&j->failed,1);
            return false;
        }
        atomic_store_explicit(&j->tail,++tail,memory_order_release);
    }
    return true;
}

bool jam_end(Jam *j) {
    if (j->counted && !atomic_load(&j->elapsed)) {
        int error=close(j->fd);
        return !unlink(j->temp) && !error;
    }
    bool complete=!atomic_load(&j->failed) && jam_drain(j);
    bool ok=!ftruncate(j->fd,HEADER+4*j->frames) && checkpoint(j);
    if (close(j->fd) || !ok || rename(j->temp,j->path)) return false;
    return complete;
}
