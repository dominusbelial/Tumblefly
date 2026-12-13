// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "engine.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

static int canonical(const char *file) {
    unsigned slot;
    char name[16];
    if (sscanf(file,"%2x",&slot)!=1 || slot>=SAMPLES) return EMPTY;
    snprintf(name,sizeof name,"%02X.wav",slot);
    return strcasecmp(file,name) ? EMPTY : (int)slot;
}

static int wav(const struct dirent *d) {
    const char *ext=strrchr(d->d_name,'.');
    return ext && !strcasecmp(ext,".wav") && !strpbrk(d->d_name,"\r\n");
}

static bool load(Bank *b, int slot, const char *dir, const char *file) {
    char path[4096];
    struct stat st;
    if (snprintf(path,sizeof path,"%s/%s",dir,file)>=(int)sizeof path ||
        lstat(path,&st) || !S_ISREG(st.st_mode) || !sample_load(&b->slot[slot],path)) {
        fprintf(stderr,"Invalid or unreadable sample: %s\n",file);
        return false;
    }
    strcpy(b->file[slot],file);
    return true;
}

// Numbered files take precedence. Keep arbitrary WAV names in place, with
// stable slot assignments across additions, deletions and offline exports.
bool bank_load(Bank *b, const char *dir, const Song *song) {
    char path[4096], temp[4096], mapped[SAMPLES][256]={0};
    if (snprintf(path,sizeof path,"%s/slots.cfg",dir)>=(int)sizeof path ||
        snprintf(temp,sizeof temp,"%s.tmp",path)>=(int)sizeof temp) return false;
    struct dirent **files;
    int n=scandir(dir,&files,wav,alphasort);
    if (n<0) return errno==ENOENT;
    FILE *f=fopen(path,"r");
    if (f) {
        char line[270];
        while (fgets(line,sizeof line,f)) {
            unsigned slot;
            line[strcspn(line,"\r\n")]=0;
            if (strlen(line)>3 && line[2]==' ' && sscanf(line,"%2x",&slot)==1 &&
                slot>=2 && slot<SAMPLES && strlen(line+3)<256) strcpy(mapped[slot],line+3);
        }
        fclose(f);
    }
    bool changed=false;
    for (int pass=0; pass<3; pass++) for (int i=0; i<n; i++) {
        if (!files[i]) continue;
        const char *file=files[i]->d_name;
        int slot=canonical(file);
        if (pass==0 && slot==EMPTY) continue;
        if (pass==1) {
            for (slot=2; slot<SAMPLES; slot++) if (!strcmp(mapped[slot],file)) break;
            if (slot==SAMPLES || b->slot[slot].pcm) continue;
        }
        if (pass==2) {
            for (slot=2; slot<SAMPLES; slot++)
                if (!b->slot[slot].pcm && !sample_reserved(song,slot)) break;
        }
        if (slot==SAMPLES || b->slot[slot].pcm) fprintf(stderr,"Sample slot unavailable: %s\n",file);
        else if (load(b,slot,dir,file) && pass==2) changed=true;
        free(files[i]);
        files[i]=NULL;
    }
    free(files);
    if (!changed) return true;
    f=fopen(temp,"w");
    if (!f) return false;
    for (int i=2; i<SAMPLES; i++) if (b->file[i][0] && canonical(b->file[i])==EMPTY)
        fprintf(f,"%02X %s\n",i,b->file[i]);
    bool ok=!ferror(f);
    if (!fclose(f) && ok && !rename(temp,path)) return true;
    remove(temp);
    return false;
}
