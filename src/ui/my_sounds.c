// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "my_sounds.h"
#include "../engine/presets.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

enum { FILE_LIMIT=4096 };

static bool valid_name(const char *s) {
    size_t n=strlen(s);
    return n && n<=NAME_LEN && *s!=' ' && s[n-1]!=' ' && strspn(s,SOUND_KEYS)==n;
}

int sound_find(const MySounds *list, const char *name) {
    for (int i=0; i<list->count; i++) if (!strcmp(list->item[i].name,name)) return i;
    return EMPTY;
}

void sound_suggest(const MySounds *list, const char *base, char name[NAME_LEN+1]) {
    for (int i=1; i<=SOUND_LIMIT+1; i++) {
        char number[8];
        int digits=snprintf(number,sizeof number," %d",i), n=0;
        while (base[n] && n<NAME_LEN-digits) {
            int c=toupper((unsigned char)base[n]);
            name[n++]=strchr(SOUND_KEYS,c) ? c : '-';
        }
        while (n && name[n-1]==' ') n--;
        strcpy(name+n,number);
        if (sound_find(list,name)==EMPTY) return;
    }
}

static int zones(const Instrument *a) {
    if (*a->folder) return 0;
    const int *p=a->param;
    if (p[SLOT]>=SAMPLES) return 0; // Read-only pack, no user files.
    return p[TYPE]==SAMPLE ? p[ZONES] : p[TYPE]==GRANULAR;
}

static bool valid_patch(const Instrument *a) {
    const int *p=a->param;
    const SliceMap *m=&a->slices;
    if (*a->folder && (!map_name(a->folder) || p[TYPE]!=SAMPLE || p[ZONES]!=1 ||
        p[SLOT] || p[LOOP_ON] || m->count)) return false;
    int pack=pack_preset(p[SLOT]);
    if (pack!=EMPTY && (p[TYPE]!=SAMPLE || p[ZONES]!=preset_sound(pack).param[ZONES] || m->count)) return false;
    for (int i=0; i<PARAMS; i++) {
        if (pack!=EMPTY && (i==SLOT || i==SLOT2 || i==SLOT3 || i==SLOT4)) {
            int z=i==SLOT ? 0 : 1+(i-SLOT2)/3;
            if (z<p[ZONES]) {
                if (p[i]!=p[SLOT]+z) return false;
                continue;
            }
        }
        if (p[i]<param_min[i] || p[i]>param_max[i]) return false;
    }
    if (p[LOOP_START]>=p[LOOP_END] || p[SPLIT2]>=p[SPLIT3] || p[SPLIT3]>=p[SPLIT4]) return false;
    if (!m->count) return true;
    if ((unsigned)m->count>SLICES || p[TYPE]!=SAMPLE || p[LOOP_ON] || p[ZONES]!=1) return false;
    for (int i=0; i<=m->count; i++)
        if ((unsigned)m->frame[i]>(WAV_LIMIT-44)/2 || (i && m->frame[i]<=m->frame[i-1])) return false;
    return true;
}

// Compare decoded audio, including same-name replacements in numbered slots.
// Only done on save or selection, never while drawing or rendering.
static uint32_t fingerprint(const Sample *s) {
    uint32_t h=2166136261u;
    h=(h^s->rate)*16777619u;
    h=(h^s->channels)*16777619u;
    for (int i=0; i<s->frames*s->channels; i++) h=(h^(uint16_t)s->pcm[i])*16777619u;
    return h;
}

static void sample_file(const Bank *b, int slot, char file[256]) {
    if (*b->file[slot]) strcpy(file,b->file[slot]);
    else snprintf(file,256,"%02X.wav",slot);
}

const char *sound_load(const MySound *sound, Instrument *a, const Bank *bank) {
    *a=sound->patch;
    if (*a->folder && map_find(bank,a->folder)==EMPTY) return "INSTRUMENT MISSING - USING TRIANGLE";
    if (a->param[SLOT]>=SAMPLES && !bank->pack) return "CC0 PACK MISSING - USING TRIANGLE TONES";
    for (int z=0; z<zones(a); z++) {
        int slot=a->param[zone_slot(z)];
        const Sample *s=&bank->slot[slot];
        char file[256];
        sample_file(bank,slot,file);
        if (!s->pcm || strcmp(file,sound->sample[z].file) || fingerprint(s)!=sound->sample[z].hash ||
            (a->slices.count && a->slices.frame[a->slices.count]>s->frames)) {
            *a=default_instrument;
            a->param[TYPE]=TRIANGLE;
            return s->pcm ? "SAMPLE CHANGED - USING TRIANGLE" : "SAMPLE MISSING - USING TRIANGLE";
        }
    }
    return NULL;
}

static bool number(char **cursor, int *value) {
    char *s=*cursor, *end;
    if (*s!=' ' || (s[1]!='-' && !isdigit((unsigned char)s[1]))) return false;
    errno=0;
    long x=strtol(s+1,&end,10);
    if (errno || end==s+1 || x<INT_MIN || x>INT_MAX) return false;
    *value=x;
    *cursor=end;
    return true;
}

static bool read_sound(MySound *sound, const char *file) {
    char path[280];
    snprintf(path,sizeof path,"sounds/%s",file);
    int fd=open(path,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    if (fd<0) return false;
    bool ok=sound_read(sound,file,fd);
    close(fd);
    return ok;
}

bool sound_read(MySound *sound, const char *file, int fd) {
    char data[FILE_LIMIT+1];
    struct stat st;
    bool ok=!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size>0 && st.st_size<=FILE_LIMIT;
    ssize_t size=ok ? read(fd,data,sizeof data) : -1;
    if (size<=0 || size!=st.st_size || memchr(data,0,size)) return false;
    data[size]=0;
    char *s=data;
    bool v2=!strncmp(s,"TFSOUND 2\n",10);
    if (!v2 && strncmp(s,"TFSOUND 1\n",10)) return false;
    s+=10;
    char *end=strchr(s,'\n');
    if (!end) return false;
    *end=0;
    if (!valid_name(s)) return false;
    strcpy(sound->name,s);
    strcpy(sound->file,file);
    s=end+1;
    if (strncmp(s,"inst",4)) return false;
    s+=4;
    Instrument *a=&sound->patch;
    *a=(Instrument){0};
    for (int i=0; i<SOUND_END; i++) if (!number(&s,&a->param[i])) return false;
    a->param[TRIM]=0;
    if (!strncmp(s,"\ntrim",5)) {
        s+=5;
        if (!number(&s,&a->param[TRIM])) return false;
    }
    if (!strncmp(s,"\npiece",6)) {
        int v,m,g,d=0;
        s+=6;
        if (!number(&s,&v) || !number(&s,&m) || !number(&s,&g) ||
            (*s==' ' && !number(&s,&d)) || !piece_read(a,v,m,g,d)) return false;
    }
    if (!strncmp(s,"\norch",5)) {
        int v[1+BOW_FIELDS];
        s+=5;
        for (int i=0; i<=BOW_FIELDS; i++) if (!number(&s,v+i)) return false;
        if (!orch_read(a,v)) return false;
    }
    if (!strncmp(s,"\nshaker",7)) {
        int v[4];
        s+=7;
        for (int i=0; i<4; i++) if (!number(&s,v+i)) return false;
        if (!shaker_read(a,v)) return false;
    }
    if (!strncmp(s,"\nperc",5)) {
        int model;
        s+=5;
        if (!number(&s,&model) || !percussion_read(a,model)) return false;
    }
    bool courses=!strncmp(s,"\ncourses",8);
    if (courses || !strncmp(s,"\nstrings",8)) {
        int snap,fret;
        s+=8;
        if (!number(&s,&snap) || !number(&s,&fret) || courses!=(fret>FRET_TIPLE) || !strings_read(a,snap,fret)) return false;
    }
    if (strncmp(s,"\nslices",7)) return false;
    s+=7;
    SliceMap *m=&a->slices;
    if (!number(&s,&m->count) || (unsigned)m->count>SLICES) return false;
    if (m->count) for (int i=0; i<=m->count; i++) if (!number(&s,&m->frame[i])) return false;
    if (v2 && !strncmp(s,"\nfolder ",8)) {
        s+=8;
        end=strchr(s,'\n');
        if (!end || end==s || end-s>MAP_NAME) return false;
        memcpy(a->folder,s,end-s);
        s=end;
    }
    if (!valid_patch(a)) return false;
    for (int z=0; z<zones(a); z++) {
        if (strncmp(s,"\nsample",7)) return false;
        s+=7;
        int slot;
        if (!number(&s,&slot) || slot!=a->param[zone_slot(z)] || *s!=' ' ||
            strspn(s+1,"0123456789abcdef")!=8 || s[9]!=' ') return false;
        sound->sample[z].hash=strtoul(s+1,NULL,16);
        s+=10;
        end=strchr(s,'\n');
        if (!end || end==s || end-s>=256) return false;
        memcpy(sound->sample[z].file,s,end-s);
        if (strpbrk(sound->sample[z].file,"/\r")) return false;
        s=end;
    }
    return !strcmp(s,"\nend\n");
}

static int by_name(const void *a, const void *b) {
    return strcmp(((const MySound *)a)->name,((const MySound *)b)->name);
}

void sounds_scan(MySounds *list) {
    list->count=0;
    DIR *dir=opendir("sounds");
    if (!dir) {
        if (errno!=ENOENT) perror("sounds");
        return;
    }
    struct dirent *e;
    while ((e=readdir(dir))) {
        const char *ext=strrchr(e->d_name,'.');
        if (!ext || strcmp(ext,".tfs")) continue;
        MySound sound={0};
        const char *error=NULL;
        if (list->count==SOUND_LIMIT) error="limit reached";
        else if (!read_sound(&sound,e->d_name)) error="invalid or oversized file";
        else if (sound_find(list,sound.name)!=EMPTY) error="duplicate name";
        if (error) fprintf(stderr,"Skipping sounds/%s: %s\n",e->d_name,error);
        else {
            sound.id=++list->serial;
            list->item[list->count++]=sound;
        }
    }
    closedir(dir);
    qsort(list->item,list->count,sizeof(MySound),by_name);
}

static bool write_sound(const MySound *sound) {
    char path[280], tmp[]="sounds/.tmp-XXXXXX";
    snprintf(path,sizeof path,"sounds/%s",sound->file);
    int fd=mkstemp(tmp);
    if (fd<0) return false;
    FILE *f=fdopen(fd,"w");
    if (!f) { close(fd); unlink(tmp); return false; }
    const Instrument *a=&sound->patch;
    fprintf(f,"TFSOUND %d\n%s\ninst",*a->folder ? 2 : 1,sound->name);
    for (int i=0; i<SOUND_END; i++) fprintf(f," %d",a->param[i]);
    if (a->param[TRIM]) fprintf(f,"\ntrim %d",a->param[TRIM]);
    piece_write(f,a,EMPTY,EMPTY);
    orch_write(f,a,EMPTY,EMPTY);
    fprintf(f,"\nslices %d",a->slices.count);
    if (a->slices.count)
        for (int i=0; i<=a->slices.count; i++) fprintf(f," %d",a->slices.frame[i]);
    if (*a->folder) fprintf(f,"\nfolder %s",a->folder);
    for (int z=0; z<zones(a); z++)
        fprintf(f,"\nsample %d %08x %s",a->param[zone_slot(z)],sound->sample[z].hash,sound->sample[z].file);
    fprintf(f,"\nend\n");
    bool ok=!ferror(f) && !fflush(f) && !fsync(fd);
    if (!fclose(f) && ok && !rename(tmp,path)) return true;
    unlink(tmp);
    return false;
}

const char *sound_save(MySounds *list, const char *name, const Instrument *a, const Bank *bank) {
    if (list->count>=SOUND_LIMIT) return SOUND_FULL;
    if (!valid_name(name)) return "Enter a name";
    if (sound_find(list,name)!=EMPTY) return "Name already used";
    if (!valid_patch(a)) return "Invalid instrument";
    MySound sound={.patch=*a};
    strcpy(sound.name,name);
    for (int z=0; z<zones(a); z++) {
        int slot=a->param[zone_slot(z)];
        const Sample *s=&bank->slot[slot];
        if (!s->pcm) return "Cannot save - sample missing";
        sample_file(bank,slot,sound.sample[z].file);
        sound.sample[z].hash=fingerprint(s);
    }
    if (mkdir("sounds",0755) && errno!=EEXIST) return "Cannot create sounds folder";
    // Never reuse the path of a skipped file.
    for (int i=1; ; i++) {
        char path[280];
        struct stat st;
        if (i>9999) return "No free sound file";
        snprintf(sound.file,sizeof sound.file,"%04d.tfs",i);
        snprintf(path,sizeof path,"sounds/%s",sound.file);
        if (lstat(path,&st)) {
            if (errno!=ENOENT) return "Cannot access sounds folder";
            break;
        }
    }
    if (!write_sound(&sound)) return "Cannot save sound";
    sound.id=++list->serial;
    list->item[list->count++]=sound;
    qsort(list->item,list->count,sizeof(MySound),by_name);
    return NULL;
}

const char *sound_rename(MySounds *list, int index, const char *name) {
    if ((unsigned)index>=(unsigned)list->count || !valid_name(name)) return "Enter a name";
    int other=sound_find(list,name);
    if (other==index) return NULL;
    if (other!=EMPTY) return "Name already used";
    MySound sound=list->item[index];
    strcpy(sound.name,name);
    if (!write_sound(&sound)) return "Cannot rename sound";
    list->item[index]=sound;
    qsort(list->item,list->count,sizeof(MySound),by_name);
    return NULL;
}

const char *sound_delete(MySounds *list, int index) {
    if ((unsigned)index>=(unsigned)list->count) return "No such sound";
    char path[280];
    snprintf(path,sizeof path,"sounds/%s",list->item[index].file);
    if (unlink(path)) return "Cannot delete sound";
    list->count--;
    memmove(list->item+index,list->item+index+1,(list->count-index)*sizeof(MySound));
    return NULL;
}
