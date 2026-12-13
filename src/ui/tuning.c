// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "ui.h"
#include <dirent.h>
#include <fcntl.h>
#include <string.h>
#include <strings.h>
#include <sys/stat.h>
#include <unistd.h>

// Only the editor sees files. Keep the alphabetically first names in a
// bounded list, and re-check the opened descriptor on confirmation.
void tuning_scan(TuningList *list) {
    DIR *dir=opendir("songs");
    if (!dir) return;
    struct dirent *entry;
    while ((entry=readdir(dir))) {
        const char *name=entry->d_name, *ext=strrchr(name,'.');
        if (*name=='.' || !ext || strcasecmp(ext,".scl") || strlen(name)>=sizeof list->file[0]) continue;
        struct stat st;
        if (fstatat(dirfd(dir),name,&st,AT_SYMLINK_NOFOLLOW) || !S_ISREG(st.st_mode)) continue;
        int i=list->files;
        while (i && strcmp(list->file[i-1],name)>0) {
            if (i<SCL_FILES) strcpy(list->file[i],list->file[i-1]);
            i--;
        }
        if (i<SCL_FILES) strcpy(list->file[i],name);
        if (list->files<SCL_FILES) list->files++;
    }
    closedir(dir);
}

bool tuning_read(Tuning *dest, const char *name, int hz) {
    if (*name=='.' || strchr(name,'/')) return false;
    int dir=open("songs",O_DIRECTORY|O_RDONLY);
    if (dir<0) return false;
    int fd=openat(dir,name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK);
    close(dir);
    if (fd<0) return false;
    struct stat st;
    char buf[SCL_BYTES+1];
    bool ok=false;
    if (!fstat(fd,&st) && S_ISREG(st.st_mode) && st.st_size<=SCL_BYTES) {
        size_t n=0;
        while (n<sizeof buf) {
            ssize_t got=read(fd,buf+n,sizeof buf-n);
            if (got<0) break;
            if (!got) { ok=scala_parse(dest,buf,n,hz); break; }
            n+=got;
        }
    }
    close(fd);
    return ok;
}
