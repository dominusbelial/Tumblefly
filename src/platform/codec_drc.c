// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "codec_drc.h"

#if defined(CODEC_DRC_TEST) || (defined(__linux__) && defined(BRICK))
#include <stdio.h>
#include <time.h>

#define DAP_ENABLE (1u << 31)
#define DRC_ENABLE (1u << 29)

static struct CodecDrc {
    volatile uint32_t *ctl;
    bool probed, available, off, changed, warned;
    uint32_t checked, logged;
    unsigned reenables;
} drc;

#ifdef CODEC_DRC_TEST
extern bool codec_configured(void);
extern volatile uint32_t *codec_map(void);
#else
#include <errno.h>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

enum { CODEC_BASE=0x05096000, PAGE_BYTES=4096, DAC_DAP_CTL=0xf0 };
static void *page;

static bool codec_configured(void) {
    FILE *f=fopen("/sys/firmware/devicetree/base/soc@03000000/codec@0x05096000/dacdrc_cfg","rb");
    if (!f) {
        if (errno!=ENOENT) perror("codec DRC config");
        return false;
    }
    unsigned char cfg[5];
    size_t n=fread(cfg,1,sizeof cfg,f);
    bool valid=n==4 && !ferror(f);
    if (!valid) fprintf(stderr,"codec DRC skipped (invalid dacdrc_cfg)\n");
    fclose(f);
    // A big-endian u32 is positive if any byte is nonzero.
    return valid && (cfg[0] || cfg[1] || cfg[2] || cfg[3]);
}

static volatile uint32_t *codec_map(void) {
    int fd=open("/dev/mem",O_RDWR|O_SYNC|O_CLOEXEC);
    if (fd<0) { perror("codec DRC open"); return NULL; }
    page=mmap(NULL,PAGE_BYTES,PROT_READ|PROT_WRITE,MAP_SHARED,fd,CODEC_BASE);
    if (page==MAP_FAILED) perror("codec DRC mmap");
    close(fd);
    if (page==MAP_FAILED) return NULL;
    return (volatile uint32_t *)((unsigned char *)page+DAC_DAP_CTL);
}
#endif

static void update(bool restore, uint32_t now) {
    if (restore && !drc.changed) return;
    uint32_t value=*drc.ctl;
    if (!(value&DAP_ENABLE)) {
        if (!drc.warned) fprintf(stderr,"codec DRC skipped (DAP disabled)\n");
        drc.warned=true;
        return;
    }
    if (restore) {
        if (!(value&DRC_ENABLE)) *drc.ctl=value|DRC_ENABLE;
        drc.changed=false;
    } else if (value&DRC_ENABLE) {
        *drc.ctl=value&~DRC_ENABLE;
        drc.changed=true;
        if (drc.off && (++drc.reenables==1 || now-drc.logged>=1000)) {
            fprintf(stderr,"codec DRC re-enabled at %lld (total=%u), cleared again\n",
                    (long long)time(NULL),drc.reenables);
            drc.logged=now;
        }
    }
}

bool codec_drc_available(void) {
    if (!drc.probed) {
        drc.available=codec_configured();
        drc.probed=true;
    }
    return drc.available;
}

void codec_drc_apply(bool device_default, uint32_t now) {
    if (!drc.available) return;
    if (!device_default && !drc.ctl) {
        drc.ctl=codec_map();
        if (!drc.ctl) { drc.available=false; return; }
    }
    update(device_default,now);
    drc.off=!device_default;
    drc.checked=now;
}

void codec_drc_open(bool device_default, uint32_t now) {
    if (codec_drc_available()) codec_drc_apply(device_default,now);
}

void codec_drc_tick(uint32_t now) {
    if (drc.off && now-drc.checked>=1000) {
        drc.checked=now;
        update(false,now);
    }
}

void codec_drc_close(void) {
    update(true,0);
#ifndef CODEC_DRC_TEST
    if (drc.ctl) munmap(page,PAGE_BYTES);
#endif
    drc=(struct CodecDrc){0};
}
#else
bool codec_drc_available(void) { return false; }
void codec_drc_open(bool device_default, uint32_t now) { (void)device_default; (void)now; }
void codec_drc_apply(bool device_default, uint32_t now) { (void)device_default; (void)now; }
void codec_drc_tick(uint32_t now) { (void)now; }
void codec_drc_close(void) {}
#endif
