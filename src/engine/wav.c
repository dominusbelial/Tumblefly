// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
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
    unsigned char b[16];
    Sample s={0};
    bool ok=false;
    if (fseek(f,0,SEEK_END)) goto done;
    long length=ftell(f);
    if (length<44 || length>8*1024*1024 || fseek(f,0,SEEK_SET)) goto done;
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
            if (!s.rate || s.pcm || !len || len%(2*s.channels)) goto done;
            s.frames=len/(2*s.channels);
            s.pcm=malloc(len);
            if (!s.pcm || fread(s.pcm,1,len,f)!=len) goto done;
            for (unsigned i=0; i<len/2; i++)
                s.pcm[i]=(int16_t)read16((unsigned char *)(s.pcm+i));
            len=0;
        }
        if (fseek(f,len+(len&1),SEEK_CUR)) goto done;
    }
    if (s.pcm) { free(out->pcm); *out=s; ok=true; }
done:
    if (!ok) free(s.pcm);
    fclose(f);
    return ok;
}

void bank_free(Bank *bank) {
    for (int i=0; i<SAMPLES; i++) free(bank->slot[i].pcm);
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

bool render_wav(Engine *e, const char *path, unsigned seconds) {
    if (!seconds || seconds>21600) return false;
    FILE *f=fopen(path,"wb");
    if (!f) return false;
    unsigned bytes=seconds*RATE*4;
    fwrite("RIFF",1,4,f);
    put32(f,bytes+36);
    fwrite("WAVEfmt ",1,8,f);
    put32(f,16); put16(f,1); put16(f,2);
    put32(f,RATE); put32(f,RATE*4); put16(f,4); put16(f,16);
    fwrite("data",1,4,f);
    put32(f,bytes);
    engine_play(e,0,0,EMPTY);
    float out[960];
    for (unsigned i=0; i<seconds*100 && !ferror(f); i++) {
        engine_render(e,out,480);
        for (int j=0; j<960; j++) put16(f,(int)(out[j]*32767));
    }
    bool ok=!ferror(f);
    return fclose(f)==0 && ok;
}
