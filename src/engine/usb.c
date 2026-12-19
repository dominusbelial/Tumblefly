// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "usb.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <sys/statvfs.h>
#include <sys/stat.h>
#include <unistd.h>

const char *const usb_keys[USB_KEYS]={
    "Omit","C","Db","D","Eb","E","F","Gb","G","Ab","A","Bb","B",
    "Cm","Dbm","Dm","Ebm","Em","Fm","Gbm","Gm","Abm","Am","Bbm","Bm"
};

bool usb_title(char out[USB_TITLE+1], const char *input) {
    char name[USB_TITLE+1], sep=0;
    int n=0;
    for (; *input; input++) {
        char c=*input;
        if (c==' ' || c=='-') {
            if (n && (!sep || c=='-')) sep=c;
            continue;
        }
        if (!((c>='a' && c<='z') || (c>='A' && c<='Z') || (c>='0' && c<='9'))) return false;
        if (n+!!sep>=USB_TITLE) return false;
        if (sep) name[n++]=sep;
        sep=0;
        name[n++]=c;
    }
    name[n]=0;
    if (!n || !strcasecmp(name,"CON") || !strcasecmp(name,"AUX") ||
        !strcasecmp(name,"PRN") || !strcasecmp(name,"NUL") ||
        (n==4 && name[3]>='1' && name[3]<='9' &&
         (!strncasecmp(name,"COM",3) || !strncasecmp(name,"LPT",3)))) return false;
    strcpy(out,name);
    return true;
}

void usb_leaf(char leaf[64], const char *master, int track) {
    if (!track) strcpy(leaf,master);
    else snprintf(leaf,64,"%.*s T%d.wav",(int)strlen(master)-4,master,track);
}

const char *usb_space(const Plan *p, int files, uint64_t available) {
    uint64_t bytes=44+4ull*p->frames;
    if (bytes>=2000000000) return "USB WAV too large";
    // Reserve both sets plus 4 MiB for allocation rounding and directory growth.
    return available<2*bytes*files+4*1024*1024 ? "Not enough free space" : NULL;
}

static const char unavailable[]="Export media unavailable";

static const char *choose_name(const char *directory, const char *base, UsbSet *set) {
    int fd=open(directory,O_DIRECTORY|O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if (fd<0) return unavailable;
    DIR *dir=fdopendir(fd);
    if (!dir) { close(fd); return unavailable; }
    struct statvfs fs;
    const char *error=unavailable;
    if (!fstatvfs(fd,&fs) && !(fs.f_flag&ST_RDONLY) && !faccessat(fd,".",W_OK|X_OK,0))
        error=usb_space(&set->plan,set->files,(uint64_t)fs.f_bavail*fs.f_frsize);
    if (error) { closedir(dir); return error; }

    // Scan once even on a card containing thousands of takes. Count every
    // directory entry, including broken links, as occupied.
    bool used[10000]={0};
    size_t len=strlen(base);
    struct dirent *entry;
    errno=0;
    while ((entry=readdir(dir))) {
        const char *s=entry->d_name;
        if (strncasecmp(s,base,len)) continue;
        s+=len;
        int take=1;
        if (*s==' ' && s[1]>='1' && s[1]<='9') {
            take=0;
            for (s++; *s>='0' && *s<='9' && take<10000; s++) take=take*10+*s-'0';
            if (take<2 || take>=10000) continue;
        }
        if (*s==' ' && (s[1]=='t' || s[1]=='T') && s[2]>='1' && s[2]<='8' &&
            (set->mask&(1<<(s[2]-'1')))) s+=3;
        if (!strcasecmp(s,".wav") || !strcasecmp(s,".tmp")) used[take]=true;
    }
    int failed=errno;
    if (closedir(dir) || failed) return unavailable;
    for (int i=1; i<10000; i++) if (!used[i]) {
        if (i==1) snprintf(set->leaf,sizeof set->leaf,"%s.wav",base);
        else snprintf(set->leaf,sizeof set->leaf,"%s %d.wav",base,i);
        return NULL;
    }
    return "No free USB take";
}

const char *usb_prepare(const Song *s, const Bank *bank, const UsbRequest *r,
                        const char *directory, UsbSet *set) {
    *set=(UsbSet){.files=1};
    char title[USB_TITLE+1];
    if (!usb_title(title,r->title)) return "Invalid USB title";
    if ((unsigned)r->key>=USB_KEYS || (r->bpm!=USB_AUTO && r->bpm && (r->bpm<40 || r->bpm>300)))
        return "Invalid USB label";
    if (!usb_plan(s,r->stems,&set->plan)) return "USB WAV too large";
    if (r->stems) set->mask=export_tracks(s);
    for (int i=0; i<TRACKS; i++) if (set->mask&(1<<i)) set->files++;
    set->bytes=set->files*(44+4ull*set->plan.frames);
    const char *error=usb_space(&set->plan,set->files,UINT64_MAX);
    if (error) return error;
    set->check_key=s->tuning.id!=TET || s->tuning.hz!=440;
    const Arrangement *a=&s->arrangement;
    for (int i=0; i<a->length; i++) {
        const SongScene *c=&a->scene[a->order[i]];
        if (c->transpose || c->state.root!=s->root || c->state.scale!=s->scale ||
            c->state.tuning.id!=TET || c->state.tuning.hz!=440) set->check_key=true;
    }
    if (!bank->pack && song_needs_pack(s)) return "Missing sound pack";
    if (map_missing(bank,s)) return "Missing instrument";
    for (int i=0; i<SAMPLES; i++)
        if (!bank->slot[i].pcm && sample_reserved(s,i)) return "Missing sample";
    int bpm=r->bpm==USB_AUTO ? set->plan.effective : r->bpm;
    char base[USB_TITLE+9], tempo[5]="";
    if (bpm) snprintf(tempo,sizeof tempo," %d",bpm);
    snprintf(base,sizeof base,"%s%s%s%s",title,tempo,r->key ? " " : "",r->key ? usb_keys[r->key] : "");
    return choose_name(directory,base,set);
}

typedef struct {
    char leaf[64], temp[64];
    struct stat id;
    bool published;
} Output;

static bool owned(int fd, const Output *o) {
    struct stat st;
    return !fstatat(fd,o->published ? o->leaf : o->temp,&st,AT_SYMLINK_NOFOLLOW) &&
           st.st_dev==o->id.st_dev && st.st_ino==o->id.st_ino;
}

static bool clear_names(int fd, Output *out, int files) {
    int scan=openat(fd,".",O_DIRECTORY|O_RDONLY|O_CLOEXEC);
    if (scan<0) return false;
    DIR *dir=fdopendir(scan);
    if (!dir) { close(scan); return false; }
    struct dirent *entry;
    errno=0;
    while ((entry=readdir(dir))) for (int i=0; i<files; i++)
        if (!strcasecmp(out[i].leaf,entry->d_name)) { closedir(dir); return false; }
    int failed=errno;
    return !closedir(dir) && !failed;
}

bool usb_write(Engine *e, const char *directory, const UsbSet *set,
               void (*progress)(void *,int), void *data, const atomic_bool *cancel) {
    int fd=open(directory,O_DIRECTORY|O_RDONLY|O_NOFOLLOW|O_CLOEXEC);
    if (fd<0) return false;
    int track[1+TRACKS]={-1}, files=1;
    for (int t=0; t<TRACKS; t++) if (set->mask&(1<<t)) track[files++]=t;
    Output out[1+TRACKS]={0};
    FILE *f[1+TRACKS]={0};
    bool ok=true;
    int opened=0;
    for (int i=0; i<files; i++) {
        Output *o=out+i;
        usb_leaf(o->leaf,set->leaf,track[i]+1);
        strcpy(o->temp,o->leaf);
        strcpy(strrchr(o->temp,'.'),".tmp");
        int file=openat(fd,o->temp,O_CREAT|O_EXCL|O_WRONLY|O_CLOEXEC,0644);
        if (file<0) { ok=false; break; }
        if (fstat(file,&o->id) || !(f[i]=fdopen(file,"wb"))) {
            close(file);
            unlinkat(fd,o->temp,0);
            ok=false;
            break;
        }
        opened++;
    }
    if (ok) ok=wav_stream(e,&set->plan,f,track,files,progress,data,cancel);
    for (int i=0; i<opened; i++) {
        if (ferror(f[i]) || (ok && (fflush(f[i]) || fsync(fileno(f[i]))))) ok=false;
        if (fclose(f[i])) ok=false;
    }
    // Check case aliases again after the potentially long render. The final
    // no-replace rename also closes the exact-name race on each filesystem.
    if (ok) ok=clear_names(fd,out,files);
    for (int i=files-1; ok && i>=0; i--) {
        Output *o=out+i;
        if ((cancel && atomic_load(cancel)) || !owned(fd,o) ||
            renameat2(fd,o->temp,fd,o->leaf,RENAME_NOREPLACE)) ok=false;
        else o->published=true;
    }
    if (!ok) for (int i=0; i<opened; i++) {
        Output *o=out+i;
        if (owned(fd,o)) unlinkat(fd,o->published ? o->leaf : o->temp,0);
    }
    close(fd);
    if (ok && progress) progress(data,100);
    return ok;
}
