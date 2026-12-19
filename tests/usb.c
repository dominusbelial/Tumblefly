// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "../src/engine/usb.h"
#include <assert.h>
#include <dirent.h>
#include <errno.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/resource.h>
#include <sys/statvfs.h>
#include <unistd.h>

static Song song;
static Engine engine;
static Bank bank;
static atomic_bool cancel;
static int fail, published;
static bool full;

int __real_fstatvfs(int, struct statvfs *);
int __wrap_fstatvfs(int fd, struct statvfs *fs) {
    int rc=__real_fstatvfs(fd,fs);
    if (!rc && full) fs->f_bavail=1;
    return rc;
}

int __real_renameat2(int,const char *,int,const char *,unsigned);
int __wrap_renameat2(int a,const char *from,int b,const char *to,unsigned flags) {
    assert(flags==RENAME_NOREPLACE);
    assert(!faccessat(a,from,F_OK,0));
    if (++published==3) assert(!strcmp(to,"Pulso 129 Am.wav") || !strcmp(to,"standard.wav"));
    if (fail==published) {
        // A competing publisher wins after an earlier stem was committed.
        FILE *f=fopen(to,"wx");
        assert(f && fputs("other",f)>=0 && !fclose(f));
    }
    return __real_renameat2(a,from,b,to,flags);
}

static void stop(void *data, int percent) {
    (void)data;
    if (percent>0) atomic_store(&cancel,true);
}

static void only(const char *leaf) {
    DIR *d=opendir(".");
    assert(d);
    struct dirent *e;
    while ((e=readdir(d))) {
        if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..")) continue;
        assert(leaf && !strcmp(leaf,e->d_name));
        char buf[8];
        FILE *f=fopen(leaf,"r");
        assert(f && fgets(buf,sizeof buf,f) && !strcmp(buf,"other") && !fclose(f));
        assert(!remove(leaf));
        leaf=NULL;
    }
    assert(!leaf && !closedir(d));
}

static bool render(UsbSet *set, bool interrupt) {
    engine_init(&engine,&song,&bank);
    published=0;
    atomic_store(&cancel,false);
    return usb_write(&engine,".",set,interrupt ? stop : NULL,NULL,&cancel);
}

int main(void) {
    char dir[]="build/usb-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    UsbRequest r={.bpm=USB_AUTO,.key=22,.stems=true};
    const char *bad[]={""," - ","/","..","CON","aux","pRn","NuL","Com1"," LPT9 ","a.b","A#","B_b","á","a\nb",
                       "12345678901234567890123456789012345678901234"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) assert(!usb_title(r.title,bad[i]));
    assert(usb_title(r.title," -A - - B  7--") && !strcmp(r.title,"A-B 7"));
    assert(usb_title(r.title,"1234567890123456789012345678901234567890123"));
    char longest[64], stem[64];
    snprintf(longest,sizeof longest,"%s 300 Bbm 9999.wav",r.title);
    usb_leaf(stem,longest,8);
    assert(strlen(stem)==63 && !strcmp(stem+56," T8.wav"));
    strcpy(r.title,"Pulso");
    song_init(&song);
    song.enabled=5;
    song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0]=make_step(60,0,100,TEMPO,129,0);
    song.output[LENGTH_MODE]=SCORE;
    song.output[BIT_DEPTH]=1;
    UsbSet set;
    assert(usb_prepare(&song,&bank,&r,"absent",&set));
    full=true;
    assert(usb_prepare(&song,&bank,&r,".",&set));
    full=false;
    song.instrument[0].param[TYPE]=SAMPLE;
    assert(usb_prepare(&song,&bank,&r,".",&set));
    song.instrument[0]=default_instrument;
    assert(!usb_prepare(&song,&bank,&r,".",&set));
    assert(set.files==3 && set.mask==5 && !strcmp(set.leaf,"Pulso 129 Am.wav"));
    assert(set.plan.frames==82047 && set.bytes==3ull*(44+4*82047));
    assert(song.output[LENGTH_MODE]==SCORE && song.output[BIT_DEPTH] && !song.output[STEMS]);
    Plan p={.frames=(2000000000-44)/4};
    assert(usb_space(&p,1,UINT64_MAX));
    p.frames--;
    uint64_t need=2*9*1999999996ull+4*1024*1024;
    assert(!usb_space(&p,9,need) && usb_space(&p,9,need-1));
    for (fail=1; fail<=3; fail++) {
        assert(!render(&set,false));
        only(fail==1 ? "Pulso 129 Am T3.wav" : fail==2 ? "Pulso 129 Am T1.wav" : set.leaf);
    }
    // A failed master rename must also roll back Standard's new stems.
    fail=3;
    published=0;
    engine_init(&engine,&song,&bank);
    assert(!export_wav(&engine,"standard.wav",&set.plan,NULL,NULL));
    only("standard.wav");
    fail=0;
    assert(!render(&set,true) && atomic_load(&cancel));
    only(NULL);
    struct rlimit saved;
    assert(!getrlimit(RLIMIT_FSIZE,&saved));
    signal(SIGXFSZ,SIG_IGN);
    assert(!setrlimit(RLIMIT_FSIZE,&(struct rlimit){1024,saved.rlim_max}));
    assert(!render(&set,false));
    assert(!setrlimit(RLIMIT_FSIZE,&saved));
    only(NULL);
    const char *stale="Pulso 129 Am T3.tmp";
    FILE *f=fopen(stale,"wx");
    assert(f && fputs("other",f)>=0 && !fclose(f));
    assert(!render(&set,false));
    assert(!usb_prepare(&song,&bank,&r,".",&set) && !strcmp(set.leaf,"Pulso 129 Am 2.wav"));
    only(stale);
    song.phrase[0][1][0]=make_step(60,0,100,TEMPO,118,0);
    assert(!usb_prepare(&song,&bank,&r,".",&set) && !set.plan.effective && !strcmp(set.leaf,"Pulso Am.wav"));
    scene_add(&song,0);
    SongScene *c=song.arrangement.scene;
    c->state.bpm=135;
    c->transpose=1;
    assert(!usb_prepare(&song,&bank,&r,".",&set) && set.plan.effective==135 && set.check_key);
    c->ramp=1;
    assert(!usb_prepare(&song,&bank,&r,".",&set) && !set.plan.effective);
    c->bars=10000;
    assert(usb_prepare(&song,&bank,&r,".",&set));
    assert(!chdir("../..") && !rmdir(dir));
    puts("USB labels, size and free space, stale temps, cancel, short writes and partial publication passed");
}
