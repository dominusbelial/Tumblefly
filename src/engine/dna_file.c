// SPDX-License-Identifier: GPL-3.0-or-later
// UI side only. Keep the first start after each stop in each forward frame.
// A FASTA record boundary never joins two partial reading frames.
#define _POSIX_C_SOURCE 200809L
#include "engine.h"
#include <fcntl.h>
#include <unistd.h>
#include <sys/stat.h>
#include <string.h>

const char *dna_read(DnaFile *out, const char *path) {
    int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    if (fd<0) return "Cannot open DNA";
    struct stat st;
    if (fstat(fd,&st) || !S_ISREG(st.st_mode) || st.st_size>1024*1024) {
        close(fd);
        return "Need a DNA file under 1 MB";
    }
    FILE *f=fdopen(fd,"rb");
    if (!f) { close(fd); return "Cannot read DNA"; }
    uint8_t seq[DNA_LETTERS];
    int n=0, start[3]={-1,-1,-1}, best=0, begin=0, record=0, first=0;
    bool header=false, bol=true;
    const char *error=NULL;
    for (int c, bytes=0; (c=fgetc(f))!=EOF; ) {
        if (++bytes>1024*1024) { error="DNA file too big"; break; }
        if (c=='\r' || c=='\n') { header=false; bol=true; continue; }
        if (c==' ' || c=='\t') continue;
        if (c<32 || c>126) { error="Binary DNA file"; break; }
        if (header) continue;
        if (bol && c=='>') {
            if (n && !first) first=n;
            record=n;
            for (int j=0; j<3; j++) start[j]=-1;
            header=true;
            continue;
        }
        bol=false;
        if (c>='a' && c<='z') c-='a'-'A';
        if (c=='N') continue;
        const char *alphabet="TCAG", *p=strchr(alphabet,c=='U' ? 'T' : c);
        if (!p) { error="Invalid DNA letter"; break; }
        if (n==DNA_LETTERS) continue;
        seq[n++]=p-alphabet;
        if (n-record<3) continue;
        int codon=16*seq[n-3]+4*seq[n-2]+seq[n-1], j=n%3;
        if (codon==35 && start[j]<0) start[j]=n-3; // ATG
        if (codon==10 || codon==11 || codon==14) { // TAA, TAG, TGA
            if (start[j]>=0 && n-start[j]>best) { best=n-start[j]; begin=start[j]; }
            start[j]=-1;
        }
    }
    if (ferror(f)) error="Cannot read DNA";
    fclose(f);
    if (error) return error;
    if (!best) best=(first ? first : n)/3*3;
    if (!best) return "No complete DNA codon";
    *out=(DnaFile){.letters=best};
    for (int i=0; i<best; i++) out->packed[i/4]|=seq[begin+i]<<(2*(i%4));
    return NULL;
}

// Base song and all scenes share immutable runs. Never export abandoned imports.
unsigned dna_used(const Song *s) {
    unsigned used=0;
    for (int i=-1; i<s->arrangement.count; i++) {
        const Source *src=i<0 ? s->source : s->arrangement.scene[i].state.source;
        for (int t=0; t<TRACKS; t++) {
            int slot=src[t].param[DNA_GENE]-DNA_FILE;
            if ((unsigned)slot<DNA_SLOTS) used|=1u<<slot;
        }
    }
    return used;
}
