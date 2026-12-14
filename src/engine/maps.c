// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "engine.h"
#include <dirent.h>
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>

bool map_name(const char *name) {
    size_t n=strlen(name);
    return n && n<=MAP_NAME && *name!=' ' && name[n-1]!=' ' &&
           strspn(name,"ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 -")==n;
}

int map_find(const Bank *b, const char *name) {
    if (b && *name) for (int i=0; i<b->maps; i++)
        if (!strcmp(b->map[i]->name,name)) return i;
    return EMPTY;
}

const char *map_missing(const Bank *b, const Song *s) {
    for (int i=-1; i<s->arrangement.count; i++) {
        const Instrument *a=i<0 ? s->instrument : s->arrangement.scene[i].state.instrument;
        for (int j=0; j<INSTRUMENTS; j++)
            if (*a[j].folder && map_find(b,a[j].folder)==EMPTY) return a[j].folder;
    }
    return NULL;
}

Instrument map_patch(const KeyMap *m) {
    Instrument a=default_instrument;
    strcpy(a.folder,m->name);
    a.param[TYPE]=SAMPLE;
    a.param[ATTACK]=a.param[DECAY]=0;
    a.param[SUSTAIN]=100;
    a.param[RELEASE]=650;
    a.param[CUTOFF]=18000;
    return a;
}

void map_free(KeyMap *m) {
    if (!m) return;
    for (int z=0; z<m->roots; z++)
        for (int l=0; l<m->layers; l++) free(m->region[z][l].sample.pcm);
    free(m);
}

// The manifest contains no paths. Each row selects one canonical key/velocity
// filename. Read bounded decimal fields with an exact record terminator.
static int number(FILE *f, int max, int delimiter) {
    int c=fgetc(f), n=0, digits=0;
    while (c>='0' && c<='9') {
        if (++digits>8 || (n=n*10+c-'0')>max) return -1;
        c=fgetc(f);
    }
    return digits && c==delimiter ? n : -1;
}

static bool load_map(KeyMap *m, const char *dir, int remaining) {
    char path[4096];
    struct stat st;
    if (lstat(dir,&st) || !S_ISDIR(st.st_mode) ||
        snprintf(path,sizeof path,"%s/manifest",dir)>=(int)sizeof path ||
        lstat(path,&st) || !S_ISREG(st.st_mode) || st.st_size>8192) return false;
    FILE *f=fopen(path,"rb");
    if (!f) return false;
    char header[8];
    bool ok=false;
    if (fread(header,1,8,f)!=8 || memcmp(header,"TFMAP 1\n",8)) goto done;
    m->roots=number(f,MAP_ROOTS,' ');
    m->layers=number(f,MAP_LAYERS,'\n');
    if (m->roots<1 || m->layers<1) goto done;
    for (int z=0; z<m->roots; z++) for (int l=0; l<m->layers; l++) {
        int key=number(f,127,' '), vel=number(f,127,' ');
        if (key<0 || vel<1 || (z && key<=m->key[z-1]) || (l && key!=m->key[z]) ||
            (l && vel<=m->velocity[l-1]) || (z && vel!=m->velocity[l])) goto done;
        m->key[z]=key;
        m->velocity[l]=vel;
        Region *r=&m->region[z][l];
        r->start=number(f,WAV_LIMIT/2,' ');
        r->end=number(f,WAV_LIMIT/2,'\n');
        if (r->start<0 || r->end<0 || ((r->end || r->start) && r->end-r->start<4)) goto done;
        if (snprintf(path,sizeof path,"%s/%03d-%03d.wav",dir,key,vel)>=(int)sizeof path ||
            lstat(path,&st) || !S_ISREG(st.st_mode) || st.st_size>remaining-m->bytes+44 ||
            !sample_load(&r->sample,path) || r->end>r->sample.frames) goto done;
        m->bytes+=r->sample.frames*r->sample.channels*2;
    }
    ok=fgetc(f)==EOF && !ferror(f);
done:
    fclose(f);
    return ok;
}

void map_scan(Bank *b, const char *dir) {
    struct stat st;
    if (lstat(dir,&st) || !S_ISDIR(st.st_mode)) return;
    DIR *d=opendir(dir);
    if (!d) return;
    struct dirent *e;
    while ((e=readdir(d))) {
        if (!map_name(e->d_name) || map_find(b,e->d_name)!=EMPTY) continue;
        char path[4096];
        KeyMap *m=b->maps<MAP_LIMIT ? calloc(1,sizeof *m) : NULL;
        if (!m || snprintf(path,sizeof path,"%s/%s",dir,e->d_name)>=(int)sizeof path ||
            !load_map(m,path,MAP_BYTES-b->bytes)) {
            fprintf(stderr,"Skipping invalid, incomplete or excess instrument: %s\n",e->d_name);
            map_free(m);
            continue;
        }
        strcpy(m->name,e->d_name);
        b->map[b->maps++]=m;
        b->bytes+=m->bytes;
    }
    closedir(d);
}
