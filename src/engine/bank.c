// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "presets.h"
#include <math.h>
#include <dirent.h>
#include <unistd.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>

int bank_number(const char *file) {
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
    bank_tempo(b,slot);
    strcpy(b->file[slot],file);
    return true;
}

// Numbered files take precedence. Keep arbitrary WAV names in place, with
// stable slot assignments across additions, deletions and offline exports.
bool bank_scan(Bank *b, const char *dir, const Song *song, bool persist) {
    char path[4096], mapped[SAMPLES][256]={0};
    if (snprintf(path,sizeof path,"%s/slots.cfg",dir)>=(int)sizeof path) return false;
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
        int slot=bank_number(file);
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
    return !persist || !changed || bank_save_slots(b,dir);
}

bool bank_load(Bank *b, const char *dir, const Song *song) {
    return bank_scan(b,dir,song,true);
}

bool bank_save_slots(const Bank *b, const char *dir) {
    char path[4096], temp[4096];
    if (snprintf(path,sizeof path,"%s/slots.cfg",dir)>=(int)sizeof path ||
        snprintf(temp,sizeof temp,"%s/.slots-XXXXXX",dir)>=(int)sizeof temp) return false;
    int fd=mkstemp(temp);
    if (fd<0) return false;
    FILE *f=fdopen(fd,"w");
    if (!f) { close(fd); remove(temp); return false; }
    for (int i=2; i<SAMPLES; i++) if (b->file[i][0] && bank_number(b->file[i])==EMPTY)
        fprintf(f,"%02X %s\n",i,b->file[i]);
    bool ok=!ferror(f);
    if (!fclose(f) && ok && !rename(temp,path)) return true;
    remove(temp);
    return false;
}

// Start up before opening audio. Reject incomplete installs as a unit so
// every zone of a patch uses the same timbre. No render-time disk access.
bool pack_load(Bank *b, const char *base) {
    char path[4096];
    int bytes=0;
    if (b->pack) return true;
    for (int i=0; i<PACK_SAMPLES; i++) {
        Sample s={0};
        struct stat st;
        if (snprintf(path,sizeof path,"%s/soundpack/%02X.wav",base,i)>=(int)sizeof path ||
            lstat(path,&st) || !S_ISREG(st.st_mode) || !sample_load(&s,path) ||
            s.rate!=44100 || (bytes+=2*s.channels*s.frames)>64*1024*1024) {
            free(s.pcm);
            for (int j=0; j<i; j++) free(b->slot[SAMPLES+j].pcm);
            // A shared quiet triangle at the original root keeps even LOOP
            // audible. Upper slots borrow this static buffer until restart.
            static int16_t tone[64000];
            for (int k=0; k<64000; k++) tone[k]=400*(abs((k+16)%64-32)-16);
            for (int j=PRESETS; j<ALL_PRESETS; j++) {
                Instrument a=preset_sound(j);
                for (int z=0; z<a.param[ZONES]; z++) {
                    int slot=a.param[zone_slot(z)], root=a.param[zone_slot(z)+1];
                    int rate=lround(64*440*exp2((root-69)/12.0));
                    b->slot[slot]=(Sample){rate,1,64000,tone};
                }
            }
            return false;
        }
        b->slot[SAMPLES+i]=s;
    }
    for (int i=SAMPLES; i<BANK_SLOTS; i++) bank_tempo(b,i);
    return b->pack=true;
}
