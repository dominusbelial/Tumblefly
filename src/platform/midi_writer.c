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
#include <time.h>
#include <unistd.h>

enum { PENDING=512 };
typedef struct {
    atomic_int handle; // fd + 1, zero when closed
    atomic_uint channels, clock;
    atomic_uint notes[16][128];
} Wire;
typedef struct {
    MidiPort info;
    char path[256];
    int delay, partial;
    unsigned head, tail;
    uint64_t blocked;
    MidiPacket packet[PENDING];
} Port;

// One writer per app. Publish the actual wire state separately from the
// engine's future events so emergency cleanup never plays queued attacks.
static Wire wire[MIDI_PORTS];

static void panic_port(Wire *w) {
    int fd=atomic_load(&w->handle)-1;
    if (fd<0) return;
    if (atomic_load(&w->clock)) {
        uint8_t stop=0xfc;
        write(fd,&stop,1);
    }
    unsigned mask=atomic_load(&w->channels);
    for (int c=0; c<16; c++) if (mask&(1u<<c)) {
        uint8_t b[]={0xb0+c,64,0};
        write(fd,b,3);
        for (int k=0; k<128; k++) {
            unsigned n=atomic_load(&w->notes[c][k]);
            uint8_t off[]={0x80+c,k,0};
            while (n--) if (write(fd,off,3)!=3) break;
        }
        b[1]=123;
        write(fd,b,3);
    }
}

// Fatal signals cannot safely call SDL, wait for a thread, or allocate.
// Best effort only: neither a dead USB link nor SIGKILL can be recovered here.
static void fatal(int sig) {
    for (int i=0; i<MIDI_PORTS; i++) panic_port(&wire[i]);
    _exit(128+sig);
}

void midi_exit_handlers(void) {
    const int signals[]={SIGABRT,SIGSEGV,SIGBUS,SIGILL,SIGFPE,SIGHUP};
    struct sigaction action={.sa_handler=fatal};
    sigfillset(&action.sa_mask);
    for (unsigned i=0; i<SDL_arraysize(signals); i++) sigaction(signals[i],&action,NULL);
}

static void clear_wire(Wire *w) {
    for (int i=0; i<16; i++) for (int j=0; j<128; j++) atomic_store(&w->notes[i][j],0);
    atomic_store(&w->channels,0);
    atomic_store(&w->clock,0);
}

static void disconnect(Port *p, Wire *w) {
    if (p->info.open) {
        panic_port(w);
        close(atomic_exchange(&w->handle,0)-1);
        clear_wire(w);
    }
    p->info.open=false;
    p->partial=p->blocked=p->head=p->tail=0;
}

static void publish_ports(MidiDevice *d, Port *ports) {
    SDL_LockMutex(d->lock);
    d->list.count=0;
    for (int i=0; i<MIDI_PORTS; i++) {
        Port *p=ports+i;
        if (!p->info.id[0]) continue;
        d->list.port[d->list.count++]=p->info;
        p->delay=0;
        for (int j=0; j<MIDI_PORTS; j++) if (!strcmp(p->info.id,d->delay[j].id))
            p->delay=d->delay[j].ms;
    }
    SDL_UnlockMutex(d->lock);
}

static MidiPort identify(const char *path, const char *cards) {
    const char *base=strrchr(path,'/');
    MidiPort info={0};
    snprintf(info.node,sizeof info.node,"%s",base ? base+1 : path);
    snprintf(info.id,sizeof info.id,"%.31s",info.node);
    unsigned card, device;
    if (!cards || sscanf(info.node,"midiC%uD%u",&card,&device)!=2 || device>255) return info;
    FILE *f=fopen(cards,"r");
    if (!f) return info;
    char line[256], id[20];
    unsigned index;
    while (fgets(line,sizeof line,f)) {
        if (sscanf(line," %u [%19[a-zA-Z0-9_-]",&index,id)==2 && card==index) {
            snprintf(info.id,sizeof info.id,"%s.%u",id,device);
            break;
        }
    }
    fclose(f);
    return info;
}

static void reconnect(MidiOut *m, const char *id) {
    unsigned i=atomic_load(&m->refresh);
    if (i-atomic_load(&m->refreshed)==MIDI_PORTS) {
        atomic_store(&m->panic,1);
        return;
    }
    strcpy(m->connected[i%MIDI_PORTS],id);
    atomic_store(&m->refresh,i+1);
}

static void scan_ports(MidiDevice *d, Port *ports, bool initial) {
    const char *pattern=getenv("TUMBLEFLY_MIDI_GLOB");
    const char *cards=pattern ? getenv("TUMBLEFLY_MIDI_CARDS") : "/proc/asound/cards";
    glob_t paths={0};
    glob(pattern ? pattern : "/dev/snd/midiC*D*",0,NULL,&paths);
    for (int i=0; i<MIDI_PORTS; i++) {
        Port *p=ports+i;
        if (!p->info.id[0]) continue;
        bool found=false;
        for (size_t j=0; j<paths.gl_pathc; j++) if (!strcmp(paths.gl_pathv[j],p->path)) {
            MidiPort info=identify(p->path,cards);
            found=!strcmp(info.id,p->info.id);
        }
        if (!found || p->info.failed) {
            disconnect(p,wire+i);
            p->info=(MidiPort){0};
        }
    }
    for (size_t j=0; j<paths.gl_pathc; j++) {
        const char *path=paths.gl_pathv[j];
        if (strlen(path)>=sizeof ports->path) continue;
        MidiPort info=identify(path,cards);
        int empty=EMPTY;
        for (int i=0; i<MIDI_PORTS; i++) {
            if (!strcmp(ports[i].info.id,info.id)) { empty=EMPTY; break; }
            if (empty==EMPTY && !ports[i].info.id[0]) empty=i;
        }
        if (empty==EMPTY) continue;
        Port *p=ports+empty;
        p->info=info;
        strcpy(p->path,path);
        if (!initial) reconnect(&d->queue->output,info.id);
    }
    globfree(&paths);
    publish_ports(d,ports);
}

static bool transmit(Port *p, Wire *w, uint64_t now) {
    int fd=atomic_load(&w->handle)-1;
    while (p->tail!=p->head) {
        MidiPacket *msg=&p->packet[p->tail%PENDING];
        if (msg->ns>now) break;
        uint8_t *b=msg->byte;
        int c=b[0]&15, type=b[0]>>4, len=type==15 ? 1 : type==12 ? 2 : 3;
        ssize_t n=write(fd,b+p->partial,len-p->partial);
        if (n<0 && errno!=EAGAIN && errno!=EINTR) return false;
        if (n>0) p->partial+=n;
        if (p->partial<len) {
            if (!p->blocked) p->blocked=now;
            return now-p->blocked<50000000;
        }
        p->blocked=p->partial=0;
        p->tail++;
        if (type==11 && b[1]==123) atomic_fetch_and(&w->channels,~(1u<<c));
        else if (type!=15) atomic_fetch_or(&w->channels,1u<<c);
        if (type==9) atomic_fetch_add(&w->notes[c][b[1]],1);
        if (type==8 && atomic_load(&w->notes[c][b[1]])) atomic_fetch_sub(&w->notes[c][b[1]],1);
        if (b[0]==0xfa || b[0]==0xfc) atomic_store(&w->clock,b[0]==0xfa);
    }
    return true;
}

static void schedule(MidiDevice *d, Port *ports, const MidiPacket *msg) {
    for (int i=0; i<MIDI_PORTS; i++) {
        Port *p=ports+i;
        if (strcmp(p->info.id,msg->device) || p->info.failed) continue;
        if (!p->info.open) {
            // The independent reader retains its O_RDONLY descriptor.
            int fd=open(p->path,O_WRONLY|O_NONBLOCK|O_CLOEXEC);
            p->info.failed=fd<0;
            p->info.open=fd>=0;
            if (fd>=0) atomic_store(&wire[i].handle,fd+1);
            publish_ports(d,ports);
            if (fd<0) return;
        }
        if (p->head-p->tail==PENDING) {
            atomic_fetch_add(&d->queue->output.drops,1);
            atomic_store(&d->queue->output.panic,1);
            return;
        }
        MidiPacket *a=p->packet+p->head++%PENDING;
        *a=*msg;
        a->ns+=(MIDI_LEAD+p->delay)*1000000;
        return;
    }
}

bool midi_sample(MidiDevice *d, int command, int note, int velocity) {
    if (!d->writer || atomic_load(&d->stop)) return false;
    d->sampling.note=note;
    d->sampling.velocity=velocity;
    atomic_store(&d->sampling.request,command+1);
    while (atomic_load(&d->sampling.request)) {
        if (atomic_load(&d->stop)) return false;
        SDL_Delay(1);
    }
    return !atomic_load(&d->sampling.lost);
}

// The writer remains the sole owner of the raw port and the emergency
// note ledger. Hold the connection through silence and tail checks too.
static void sample_request(MidiDevice *d, Port *ports, int *owned) {
    int cmd=atomic_load(&d->sampling.request)-1;
    if (*owned>=0 && !ports[*owned].info.open) atomic_store(&d->sampling.lost,1);
    if (cmd<0) return;
    int ch=d->sampling.channel;
    if (cmd==MIDI_CLAIM) {
        atomic_store(&d->sampling.lost,1);
        for (int i=0; i<MIDI_PORTS; i++) {
            Port *p=ports+i;
            if (!*p->info.id || strcmp(p->info.id,d->sampling.id)) continue;
            disconnect(p,wire+i);
            int fd=open(p->path,O_WRONLY|O_NONBLOCK|O_CLOEXEC);
            if (fd<0) break;
            atomic_store(&wire[i].handle,fd+1);
            p->info.open=true;
            p->info.failed=false;
            *owned=i;
            atomic_store(&d->sampling.lost,0);
            publish_ports(d,ports);
            break;
        }
    }
    int i=*owned;
    if (i>=0 && !atomic_load(&d->sampling.lost)) {
        Port *p=ports+i;
        // Clear a latched pedal before recording. Use the regular retry
        // path for CC123 too, with emergency cleanup on a failed write.
        MidiPacket msg={.byte={0xb0+ch,64,0}};
        if (cmd==MIDI_ATTACK || cmd==MIDI_RELEASE) {
            msg.byte[0]=(cmd==MIDI_ATTACK ? 0x90 : 0x80)+ch;
            msg.byte[1]=d->sampling.note;
            msg.byte[2]=d->sampling.velocity;
        }
        p->packet[p->head++%PENDING]=msg;
        if (cmd==MIDI_FINISH) {
            msg.byte[1]=123;
            p->packet[p->head++%PENDING]=msg;
        }
        uint64_t hz=SDL_GetPerformanceFrequency();
        while (p->head!=p->tail) {
            if (!transmit(p,wire+i,midi_ns(SDL_GetPerformanceCounter(),hz))) {
                disconnect(p,wire+i);
                atomic_store(&d->sampling.lost,1);
                break;
            }
            if (p->head!=p->tail) SDL_Delay(1);
        }
        if (cmd==MIDI_FINISH) disconnect(p,wire+i);
    }
    if (cmd==MIDI_FINISH && i>=0) {
        *owned=EMPTY;
        publish_ports(d,ports);
        reconnect(&d->queue->output,d->sampling.id);
    }
    atomic_store(&d->sampling.request,0);
}

int midi_writer(void *data) {
    MidiDevice *d=data;
    MidiOut *m=&d->queue->output;
    Port *ports=calloc(MIDI_PORTS,sizeof *ports);
    if (!ports) { atomic_store(&d->stop,1); return 1; }
    int owned=EMPTY;
    uint64_t hz=SDL_GetPerformanceFrequency(), next=0;
    while (!atomic_load(&d->stop)) {
        uint64_t now=midi_ns(SDL_GetPerformanceCounter(),hz);
        if (atomic_exchange(&d->rescan,0) || now>=next) {
            scan_ports(d,ports,!next);
            next=now+1000000000;
        }
        if (atomic_load(&m->panic)) {
            atomic_store(&m->tail,atomic_load(&m->head));
            for (int i=0; i<MIDI_PORTS; i++) disconnect(ports+i,wire+i);
            publish_ports(d,ports);
            reconnect(m,"");
            atomic_store(&m->panic,0);
        }
        unsigned tail=atomic_load(&m->tail), end=atomic_load(&m->head);
        sample_request(d,ports,&owned);
        while (tail!=end) {
            const MidiPacket *msg=&m->packet[tail++%MIDI_CAPACITY];
            if (owned<0 || strcmp(msg->device,d->sampling.id)) schedule(d,ports,msg);
        }
        atomic_store(&m->tail,tail);
        long sleep_ns=4000000;
        now=midi_ns(SDL_GetPerformanceCounter(),hz);
        for (int i=0; i<MIDI_PORTS; i++) {
            Port *p=ports+i;
            if (!p->info.open) continue;
            if (sleep_ns>1000000) sleep_ns=1000000;
            struct pollfd f={atomic_load(&wire[i].handle)-1,0,0};
            if (poll(&f,1,0)>0 || !transmit(p,wire+i,now)) {
                disconnect(p,wire+i);
                p->info.failed=true;
                publish_ports(d,ports);
            } else if (p->head!=p->tail) {
                uint64_t due=p->packet[p->tail%PENDING].ns;
                uint64_t left=due>now ? due-now : 400000;
                if (left<(unsigned long)sleep_ns) sleep_ns=left;
            } else if (i!=owned && !atomic_load(&wire[i].channels) && !atomic_load(&wire[i].clock)) {
                disconnect(p,wire+i);
                publish_ports(d,ports);
            }
        }
        nanosleep(&(struct timespec){.tv_nsec=sleep_ns},NULL);
    }
    for (int i=0; i<MIDI_PORTS; i++) disconnect(ports+i,wire+i);
    free(ports);
    return 0;
}
