// SPDX-License-Identifier: GPL-3.0-or-later
#include "devices.h"
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <poll.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// SDL enumeration order need not match ALSA card numbers. Match explicit
// card identifiers and codec names only. USB Audio CODEC is a common USB name.
bool capture_builtin(const char *name) {
    static const char *const names[]={"sunxi","codec","hw:0","card 0","card=0","pcmC0D"};
    bool matched=false;
    for (const char *s=name; *s; s++) {
        if (!SDL_strncasecmp(s,"usb",3)) return false;
        for (unsigned i=0; i<SDL_arraysize(names); i++) {
            size_t n=strlen(names[i]);
            if (!SDL_strncasecmp(s,names[i],n) &&
                (names[i][n-1]!='0' || s[n]<'0' || s[n]>'9')) matched=true;
        }
    }
    return matched;
}

static int add_name(char names[][256], int n, int max, const char *name) {
    if (n>=max || !name || !*name) return n;
    for (int i=0; i<n; i++) if (!strcmp(names[i],name)) return n;
    snprintf(names[n],256,"%s",name);
    return n+1;
}

int capture_devices(char names[][256], int max) {
    int n=0;
    if (!SDL_WasInit(SDL_INIT_AUDIO)) return 0;
    int total=SDL_GetNumAudioDevices(1);
    for (int i=0; i<total; i++) n=add_name(names,n,max,SDL_GetAudioDeviceName(i,1));
    const char *driver=SDL_GetCurrentAudioDriver();
    if (!driver || strcmp(driver,"alsa")) return n;
    // USB cards first, so a connected instrument is preferred over the built-in mic.
    for (int pass=0; pass<2; pass++) for (int card=0; card<8; card++) {
        char path[96], id[64]={0};
        snprintf(path,sizeof path,"/proc/asound/card%d/id",card);
        FILE *f=fopen(path,"r");
        if (!f) continue;
        if (!fgets(id,sizeof id,f)) id[0]=0;
        fclose(f);
        id[strcspn(id,"\r\n")]=0;
        snprintf(path,sizeof path,"/proc/asound/card%d/usbid",card);
        bool is_usb=!access(path,F_OK);
        if (is_usb!=(pass==0) || !id[0]) continue;
        for (int dev=0; dev<4; dev++) {
            snprintf(path,sizeof path,"/proc/asound/card%d/pcm%dc",card,dev);
            if (access(path,F_OK)) continue;
            char name[128];
            snprintf(name,sizeof name,"plughw:CARD=%s,DEV=%d",id,dev);
            n=add_name(names,n,max,name);
        }
    }
    if (!n) n=add_name(names,n,max,"default");
    return n;
}

void capture_callback(void *data, Uint8 *stream, int bytes) {
    capture_feed(data,(float *)stream,bytes/(2*sizeof(float)));
}

static void device_name(MidiDevice *d, const char *path) {
    const char *base=strrchr(path,'/');
    SDL_LockMutex(d->lock);
    snprintf(d->name,sizeof d->name,"%s",base ? base+1 : path);
    atomic_store(&d->queue->last_note,0);
    SDL_UnlockMutex(d->lock);
}

static int scan(MidiDevice *d) {
    const char *pattern=getenv("TUMBLEFLY_MIDI_GLOB");
    glob_t paths={0};
    int fd=-1;
    if (!glob(pattern ? pattern : "/dev/snd/midiC*D*",0,NULL,&paths)) {
        for (size_t i=0; i<paths.gl_pathc; i++) {
            fd=open(paths.gl_pathv[i],O_RDONLY|O_NONBLOCK);
            if (fd<0) continue;
            device_name(d,paths.gl_pathv[i]);
            break;
        }
    }
    globfree(&paths);
    return fd;
}

static void deliver(MidiDevice *d, MidiEvent m) {
    while (!atomic_load(&d->stop) && !midi_enqueue(d->queue,m)) SDL_Delay(1);
}

static int reader(void *data) {
    MidiDevice *d=data;
    int channel=atomic_load(&d->channel);
    while (!atomic_load(&d->stop)) {
        int fd=scan(d);
        MidiParser parser={0};
        while (fd>=0 && !atomic_load(&d->stop)) {
            int filter=atomic_load(&d->channel);
            if (filter!=channel) {
                channel=filter;
                deliver(d,(MidiEvent){.type=MIDI_RESET});
            }
            struct pollfd p={fd,POLLIN,0};
            int ready=poll(&p,1,20);
            if (!ready || (ready<0 && errno==EINTR)) continue;
            if (ready<0 || !(p.revents&POLLIN)) break;
            uint8_t bytes[256];
            ssize_t n=read(fd,bytes,sizeof bytes);
            if (n<0 && (errno==EAGAIN || errno==EINTR)) continue;
            if (n<=0) break;
            for (int i=0; i<n; i++) {
                MidiEvent m;
                if (midi_parse(&parser,bytes[i],&m) && m.type<MIDI_CLOCK &&
                    (!channel || channel==m.channel+1)) deliver(d,m);
            }
        }
        if (fd>=0) {
            close(fd);
            deliver(d,(MidiEvent){.type=MIDI_RESET});
            device_name(d,"");
        }
        for (int i=0; i<100 && !atomic_load(&d->stop); i++) SDL_Delay(20);
    }
    return 0;
}

bool midi_start(MidiDevice *d, Queue *q, int channel) {
    d->queue=q;
    atomic_store(&d->channel,channel);
    atomic_store(&d->stop,0);
    d->lock=SDL_CreateMutex();
    if (d->lock) d->thread=SDL_CreateThread(reader,"rawmidi",d);
    return d->thread!=NULL;
}

void midi_stop(MidiDevice *d) {
    atomic_store(&d->stop,1);
    if (d->thread) SDL_WaitThread(d->thread,NULL);
    if (d->lock) SDL_DestroyMutex(d->lock);
    d->thread=NULL;
    d->lock=NULL;
}
