// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>

const int param_min[PARAMS] = {0,0,-100,0,0,0,0,30,0,1,1,0,0};
const int param_max[PARAMS] = {TYPES-1,100,100,5000,5000,100,5000,20000,100,99,16,100,SAMPLES-1};
const int field_min[FIELDS] = {EMPTY,0,0,0,0};
const int field_max[FIELDS] = {OFF,INSTRUMENTS-1,100,EFFECTS-1,300};
const Instrument default_instrument = {{SINE,70,0,5,140,60,180,12000,10,50,2,25,0}};
const Step empty_step = {{EMPTY,0,100,NONE,0}};

void song_init(Song *s) {
    s->bpm = 120;
    for (int t=0; t<TRACKS; t++) s->volume[t] = 80;
    for (int i=0; i<ROWS; i++)
        for (int t=0; t<TRACKS; t++) s->order[i][t] = EMPTY;
    for (int i=0; i<CHAINS; i++)
        for (int j=0; j<ROWS; j++) s->chain[i][j] = EMPTY;
    for (int i=0; i<PHRASES; i++)
        for (int j=0; j<STEPS; j++) s->phrase[i][j] = empty_step;
    for (int i=0; i<INSTRUMENTS; i++) s->instrument[i] = default_instrument;
}

static bool valid(const int *v, const int *lo, const int *hi, int count) {
    for (int i=0; i<count; i++) if (v[i]<lo[i] || v[i]>hi[i]) return false;
    return true;
}

static bool parse_record(Song *s, const char *key, const int *v, int n) {
    if (!strcmp(key,"mix") && n==TRACKS+1 && v[0]>=40 && v[0]<=300) {
        s->bpm = v[0];
        for (int i=0; i<TRACKS; i++) {
            if (v[i+1]<0 || v[i+1]>100) return false;
            s->volume[i] = v[i+1];
        }
    } else if (!strcmp(key,"order") && n==3 &&
               (unsigned)v[0]<ROWS && (unsigned)v[1]<TRACKS && (unsigned)v[2]<CHAINS) {
        s->order[v[0]][v[1]] = v[2];
    } else if (!strcmp(key,"chain") && n==3 &&
               (unsigned)v[0]<CHAINS && (unsigned)v[1]<ROWS && (unsigned)v[2]<PHRASES) {
        s->chain[v[0]][v[1]] = v[2];
    } else if (!strcmp(key,"step") && n==FIELDS+2 && (unsigned)v[0]<PHRASES && (unsigned)v[1]<STEPS &&
               valid(v+2, field_min, field_max, FIELDS)) {
        if (v[2+FX]==TEMPO ? v[2+VALUE]<40 : v[2+VALUE]>255) return false;
        memcpy(s->phrase[v[0]][v[1]].field, v+2, FIELDS*sizeof(int));
    } else if (!strcmp(key,"inst") && n==PARAMS+1 && (unsigned)v[0]<INSTRUMENTS &&
               valid(v+1, param_min, param_max, PARAMS)) {
        memcpy(s->instrument[v[0]].param, v+1, PARAMS*sizeof(int));
    } else return false;
    return true;
}

bool song_load(Song *s, const char *path, char *error, size_t size) {
    FILE *f = fopen(path,"rb");
    if (!f) { snprintf(error,size,"%s",strerror(errno)); return false; }
    Song tmp;
    song_init(&tmp);
    int line=0;
    bool header=false, mix=false, end=false;
    for (;;) {
        char buf[256];
        int c, len=0;
        line++;
        while ((c=fgetc(f))!=EOF && c!='\n') {
            if (!c || len==255) goto bad;
            buf[len++]=(char)c;
        }
        if (c==EOF && !len) break;
        buf[len]=0;
        char *key=strtok(buf," \t\r");
        if (!key || *key=='#') continue;
        int v[PARAMS+1], n=0;
        for (char *p=strtok(NULL," \t\r"); p; p=strtok(NULL," \t\r")) {
            char *tail;
            long x=strtol(p,&tail,10);
            if (*tail || x < -100 || x > 20000 || n==PARAMS+1) goto bad;
            v[n++]=(int)x;
        }
        if (!header) {
            if (strcmp(key,"BRICKSYNTH") || n!=1 || v[0]!=1) goto bad;
            header=true;
        } else if (end) goto bad;
        else if (!strcmp(key,"end") && !n) end=true;
        else {
            if (!parse_record(&tmp,key,v,n)) goto bad;
            if (!strcmp(key,"mix")) mix=true;
        }
    }
    if (!mix || !end || ferror(f)) goto bad;
    fclose(f);
    *s=tmp;
    return true;
bad:
    snprintf(error,size,"Invalid song at line %d",line);
    fclose(f);
    return false;
}

bool song_save(const Song *s, const char *path) {
    char temp[1024];
    if (snprintf(temp,sizeof temp,"%s.tmp",path)>=(int)sizeof temp) return false;
    FILE *f=fopen(temp,"w");
    if (!f) return false;
    fprintf(f,"BRICKSYNTH 1\nmix %d",s->bpm);
    for (int i=0; i<TRACKS; i++) fprintf(f," %d",s->volume[i]);
    fprintf(f,"\n");
    for (int i=0; i<ROWS; i++)
        for (int j=0; j<TRACKS; j++)
            if (s->order[i][j]!=EMPTY) fprintf(f,"order %d %d %d\n",i,j,s->order[i][j]);
    for (int i=0; i<CHAINS; i++)
        for (int j=0; j<ROWS; j++)
            if (s->chain[i][j]!=EMPTY) fprintf(f,"chain %d %d %d\n",i,j,s->chain[i][j]);
    for (int i=0; i<INSTRUMENTS; i++) {
        const int *p=s->instrument[i].param;
        if (!memcmp(p,default_instrument.param,sizeof default_instrument.param)) continue;
        fprintf(f,"inst %d",i);
        for (int j=0; j<PARAMS; j++) fprintf(f," %d",p[j]);
        fprintf(f,"\n");
    }
    for (int i=0; i<PHRASES; i++)
        for (int j=0; j<STEPS; j++) {
            const int *p=s->phrase[i][j].field;
            if (!memcmp(p,empty_step.field,sizeof empty_step.field)) continue;
            fprintf(f,"step %d %d",i,j);
            for (int k=0; k<FIELDS; k++) fprintf(f," %d",p[k]);
            fprintf(f,"\n");
        }
    fprintf(f,"end\n");
    bool ok=!ferror(f);
    if (fclose(f)==0 && ok && rename(temp,path)==0) return true;
    remove(temp);
    return false;
}
