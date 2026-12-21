// SPDX-License-Identifier: GPL-3.0-or-later
#define CODEC_DRC_TEST
#include "../src/platform/codec_drc.c"
#include <assert.h>

static bool configured, fail_map;
static unsigned maps;
static uint32_t reg;

bool codec_configured(void) { return configured; }
volatile uint32_t *codec_map(void) {
    maps++;
    return fail_map ? NULL : &reg;
}

int main(void) {
    reg=0xa0000000;
    codec_drc_open(false,0);
    codec_drc_tick(1000);
    codec_drc_close();
    assert(!maps && reg==0xa0000000);

    configured=true;
    codec_drc_open(true,0);
    assert(codec_drc_available() && !maps);
    codec_drc_apply(false,10);
    assert(maps==1 && reg==0x80000000 && drc.changed && !drc.reenables);
    reg=0xffffffff;
    codec_drc_tick(1009);
    assert(reg==0xffffffff);
    codec_drc_tick(1010);
    assert(reg==0xdfffffff && drc.reenables==1);
    reg=0xa0000042;
    codec_drc_open(false,1011);
    assert(reg==0x80000042 && drc.reenables==2 && drc.logged==1010 && maps==1);
    reg=0x81000123;
    codec_drc_apply(true,1012);
    assert(reg==0xa1000123 && !drc.changed);
    codec_drc_tick(3000);
    assert(reg==0xa1000123);
    reg=0x80000000;
    codec_drc_close();
    assert(reg==0x80000000);

    codec_drc_open(false,0);
    codec_drc_close();
    assert(reg==0x80000000);
    codec_drc_open(false,UINT32_MAX-500);
    reg=0xa0000000;
    codec_drc_tick(499);
    assert(reg==0x80000000 && drc.reenables==1);
    codec_drc_close();
    assert(reg==0xa0000000);

    reg=0x20000042;
    codec_drc_open(false,0);
    codec_drc_tick(1000);
    assert(drc.warned && !drc.changed && reg==0x20000042);
    codec_drc_close();
    fail_map=true;
    unsigned before=maps;
    codec_drc_open(false,0);
    codec_drc_open(false,10);
    codec_drc_tick(1050);
    assert(!codec_drc_available() && maps==before+1);
    codec_drc_close();
    puts("Codec DRC detection, bit ownership, reopen, polling and failure checks passed");
}
