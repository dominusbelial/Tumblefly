// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "devices.h"
#include <errno.h>
#include <fcntl.h>
#include <glob.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

// SDL enumeration order need not match ALSA card numbers. Match explicit
// card identifiers and codec names only. USB Audio CODEC is a common USB name.
bool capture_builtin(const char *name) {
    if (!strcmp(name,CAPTURE_DEFAULT)) return true;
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
    // USB devices first, so a connected instrument is preferred over the built-in mic.
    for (int pass=0; pass<2; pass++) for (int i=0; i<total; i++) {
        const char *name=SDL_GetAudioDeviceName(i,1);
        if (name && capture_builtin(name)==(pass==0)) continue;
        n=add_name(names,n,max,name);
    }
    // On the Brick, opening the listed codec by name fails ("Couldn't set hardware audio
    // parameters") while the system default capture (an ALSA plug over the codec) works.
    const char *driver=SDL_GetCurrentAudioDriver();
    if (driver && !strcmp(driver,"alsa")) n=add_name(names,n,max,CAPTURE_DEFAULT);
    return n;
}

// Consult the active ALSA configuration, including its includes and private
// PCMs without enumeration hints. SDL's ALSA driver already loads this library.
// Fail closed when another backend or an older libasound lacks the config API.
static bool has_pcm(const char *name) {
    void *lib=SDL_LoadObject("libasound.so.2");
    if (!lib) return false;
    typedef struct _snd_config Config;
    int (*update)(Config **)=SDL_LoadFunction(lib,"snd_config_update_ref");
    int (*search)(Config *, const char *, const char *, Config **)=SDL_LoadFunction(lib,"snd_config_search_definition");
    int (*destroy)(Config *)=SDL_LoadFunction(lib,"snd_config_delete");
    void (*unref)(Config *)=SDL_LoadFunction(lib,"snd_config_unref");
    Config *root=NULL, *pcm=NULL;
    bool found=false;
    if (update && search && destroy && unref && update(&root)>=0) {
        found=search(root,"pcm",name,&pcm)>=0;
        if (found) destroy(pcm);
        unref(root);
    }
    SDL_UnloadObject(lib);
    return found;
}

SDL_AudioDeviceID open_default_audio(int capture, const SDL_AudioSpec *want, SDL_AudioSpec *have) {
    SDL_AudioDeviceID id=SDL_OpenAudioDevice(NULL,capture,want,have,0);
    const char *driver=SDL_GetCurrentAudioDriver();
    if (id || getenv("AUDIODEV") || !driver || strcmp(driver,"alsa")) return id;
    char error[256];
    snprintf(error,sizeof error,"%s",SDL_GetError());
    const char *pcm=capture ? "Capture" : "Playback";
    if (!has_pcm(pcm) || setenv("AUDIODEV",pcm,1)) {
        SDL_SetError("%s",error);
        return 0;
    }
    id=SDL_OpenAudioDevice(NULL,capture,want,have,0);
    unsetenv("AUDIODEV");
    if (id) fprintf(stderr,"default %s unusable (%s): using %s\n",capture ? "capture" : "playback",
                    error,capture ? "Capture" : "Playback");
    else SDL_SetError("%s",error);
    return id;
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
                if (midi_read(&parser,bytes[i],&m,atomic_load(&d->queue->loop_map)!=0) && m.type<MIDI_CLOCK &&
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
    if (!d->lock) return false;
    signal(SIGPIPE,SIG_IGN);
    d->thread=SDL_CreateThread(reader,"rawmidi",d);
    d->writer=SDL_CreateThread(midi_writer,"midi-out",d);
    return d->thread && d->writer;
}

void midi_stop(MidiDevice *d) {
    atomic_store(&d->stop,1);
    if (d->writer) SDL_WaitThread(d->writer,NULL);
    d->writer=NULL;
    if (d->thread) SDL_WaitThread(d->thread,NULL);
    if (d->lock) SDL_DestroyMutex(d->lock);
    d->thread=NULL;
    d->lock=NULL;
}
