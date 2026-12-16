// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "dhcp.h"
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/un.h>
#include <time.h>
#include <unistd.h>

#define CONTROL "/etc/wifi/sockets"
enum { GRACE=6000, COOLDOWN=30000, ADDRESS_WAIT=15000 };

// The three handheld packages share a binary. Only the stock launcher
// prepends TrimUI's libraries and uses the app directory for data.
bool dhcp_supported(Dhcp *d) {
#ifdef TRANSFER_TEST
    return d->fake && d->fake->root && d->fake->sockets && !d->fake->packaged;
#elif defined(BRICK)
    (void)d;
    const char *path=getenv("LD_LIBRARY_PATH");
    struct stat st;
    return !geteuid() && !getenv("TUMBLEFLY_DATA") && path &&
           !strncmp(path,"/usr/trimui/lib:",16) && !stat(CONTROL,&st) && S_ISDIR(st.st_mode);
#else
    (void)d;
    return false;
#endif
}

static bool carrier(Dhcp *d, uint32_t *count) {
#ifdef TRANSFER_TEST
    d->fake->reads++;
    if (d->fake->carrier<0) return false;
    *count=d->fake->carrier;
    return true;
#else
    char path[80];
    snprintf(path,sizeof path,"/sys/class/net/%s/carrier_changes",d->request.iface);
    FILE *f=fopen(path,"re");
    if (!f) return false;
    bool ok=fscanf(f,"%u",count)==1;
    fclose(f);
    return ok;
#endif
}

// A connected, nonblocking datagram socket accepts only the selected
// supplicant's reply. A private directory avoids predictable /tmp names.
static bool status(Dhcp *d, char *buf, size_t size) {
#ifdef TRANSFER_TEST
    DhcpFake *f=d->fake;
    f->queries++;
    if (f->timeout || !f->status || strlen(f->status)>=size) return false;
    strcpy(buf,f->status);
    return true;
#else
    char dir[]="/tmp/tumblefly-XXXXXX";
    if (!mkdtemp(dir)) return false;
    struct sockaddr_un local={.sun_family=AF_UNIX}, peer={.sun_family=AF_UNIX};
    snprintf(local.sun_path,sizeof local.sun_path,"%s/wpa",dir);
    snprintf(peer.sun_path,sizeof peer.sun_path,CONTROL "/%s",d->request.iface);
    int fd=socket(AF_UNIX,SOCK_DGRAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);
    struct pollfd p={fd,POLLIN,0};
    ssize_t n=-1;
    if (fd>=0 && !bind(fd,(struct sockaddr *)&local,sizeof local) &&
        !connect(fd,(struct sockaddr *)&peer,sizeof peer) && send(fd,"STATUS",6,0)==6 &&
        poll(&p,1,25)>0) n=recv(fd,buf,size,MSG_TRUNC);
    if (fd>=0) close(fd);
    unlink(local.sun_path);
    rmdir(dir);
    if (n<=0 || (size_t)n>=size || memchr(buf,0,n)) return false;
    buf[n]=0;
    return true;
#endif
}

static void read_ssid(Dhcp *d, char *ssid) {
    char buf[4096], *line, *rest=buf, *name=NULL;
    *ssid=0;
    if (!status(d,buf,sizeof buf)) return;
    while ((line=strsep(&rest,"\n"))) {
        if (!strncmp(line,"wpa_state=",10) && strcmp(line+10,"COMPLETED")) return;
        if (strncmp(line,"ssid=",5)) continue; // bssid= is unrelated
        if (name || !line[5] || strlen(line+5)>=DHCP_SSID) return;
        name=line+5;
        for (const unsigned char *s=(unsigned char *)name; *s; s++)
            if (*s<32 || *s==127) return;
    }
    if (name) strcpy(ssid,name);
}

// Match complete NUL-delimited arguments, including argv[0]. Reject a
// truncated command, duplicate interface selectors and ambiguous forms.
static bool matches(const char *args, size_t n, const char *iface) {
    if (!n || args[n-1]) return false;
    const char *base=strrchr(args,'/');
    if (strcmp(base ? base+1 : args,"udhcpc")) return false;
    bool found=false;
    const char *end=args+n;
    for (const char *arg=args+strlen(args)+1; arg<end; arg+=strlen(arg)+1) {
        // Accept separate stock short options only. Never interpret the
        // value of another option (e.g. a script name) as a selector.
        if (arg[0]!='-' || !arg[1] || arg[2]) return false;
        char option=arg[1];
        if (strchr("fbqvRBnoCS",option)) continue;
        if (!strchr("isptTArVFxO",option)) return false;
        arg+=3;
        if (arg>=end) return false;
        if (option=='i') {
            if (found || strcmp(arg,iface)) return false;
            found=true;
        }
    }
    return found;
}

#ifndef TRANSFER_TEST
static ssize_t proc_read(int dir, const char *name, char *buf, size_t size) {
    int fd=openat(dir,name,O_RDONLY|O_CLOEXEC);
    if (fd<0) return -1;
    ssize_t n=read(fd,buf,size);
    close(fd);
    return n;
}

// Field 22 is the start tick. A process name may itself contain ')'.
static uint64_t started(int dir) {
    char buf[1024];
    ssize_t n=proc_read(dir,"stat",buf,sizeof buf-1);
    if (n<=0) return 0;
    buf[n]=0;
    char *p=strrchr(buf,')');
    for (int i=3; p && i<=22; i++) {
        p=strchr(p,' ');
        if (p) p++;
    }
    return p ? strtoull(p,NULL,10) : 0;
}
#endif

// Require both the applet's argv and an installed system executable.
static bool installed(const char *exe, bool *managed) {
    const char *base=strrchr(exe,'/');
    if (managed && base && (!strcmp(base+1,"NetworkManager") || !strcmp(base+1,"connmand"))) *managed=true;
    return !strcmp(exe,"/bin/busybox") || !strcmp(exe,"/sbin/udhcpc") ||
           !strcmp(exe,"/usr/sbin/udhcpc") || !strcmp(exe,"/bin/udhcpc");
}

// Opening /proc/PID once keeps the reads tied to one process.
static DhcpClient identify(Dhcp *d, int pid, bool *managed) {
    DhcpClient none={0};
    if (pid<=1) return none;
#ifdef TRANSFER_TEST
    for (DhcpProcess *p=d->fake->proc; p->pid; p++) {
        if (p->pid!=pid) continue;
        if (installed(p->exe,managed) && !p->nonroot && p->start &&
            matches(p->args,p->size,d->request.iface)) return (DhcpClient){pid,p->start};
        break;
    }
    return none;
#else
    char path[40], exe[256], args[1024];
    snprintf(path,sizeof path,"/proc/%d",pid);
    int dir=open(path,O_DIRECTORY|O_RDONLY|O_CLOEXEC);
    if (dir<0) return none;
    struct stat st;
    ssize_t len=readlinkat(dir,"exe",exe,sizeof exe);
    uint64_t start=0;
    if (len>0 && len<(ssize_t)sizeof exe) {
        exe[len]=0;
        if (installed(exe,managed) && !fstat(dir,&st) && !st.st_uid) {
            ssize_t n=proc_read(dir,"cmdline",args,sizeof args);
            if (n>0 && n<(ssize_t)sizeof args && matches(args,n,d->request.iface)) start=started(dir);
        }
    }
    close(dir);
    return start ? (DhcpClient){pid,start} : none;
#endif
}

static DhcpClient find_client(Dhcp *d) {
    DhcpClient client={0};
    bool managed=false;
#ifdef TRANSFER_TEST
    for (DhcpProcess *p=d->fake->proc; p->pid; p++) {
        int pid=p->pid;
#else
    DIR *dir=opendir("/proc");
    if (!dir) return client;
    struct dirent *entry;
    while ((entry=readdir(dir))) {
        if (entry->d_name[0]<'1' || entry->d_name[0]>'9') continue;
        int pid=atoi(entry->d_name);
#endif
        if (atomic_load(&d->cancel)) { managed=true; break; }
        DhcpClient c=identify(d,pid,&managed);
        if (!c.pid) continue;
        if (client.pid) { managed=true; break; } // ambiguous
        client=c;
    }
#ifndef TRANSFER_TEST
    closedir(dir);
#endif
    return managed ? (DhcpClient){0} : client;
}

static bool same(DhcpClient a, DhcpClient b) {
    return a.pid && a.pid==b.pid && a.start==b.start;
}

static bool send_signal(Dhcp *d, DhcpClient client, int sig) {
#ifdef TRANSFER_TEST
    DhcpFake *f=d->fake;
    for (DhcpProcess *p=f->proc; p->pid; p++) if (p->pid==client.pid) {
        if (f->vanish) p->pid++;
        if (f->replace && sig==SIGUSR1) p->start++;
    }
#endif
    if (!same(client,identify(d,client.pid,NULL))) return false;
#ifdef TRANSFER_TEST
    f->target[f->signals]=client.pid;
    f->sent[f->signals++]=sig;
    return true;
#else
    return !kill(client.pid,sig);
#endif
}

static const char *renew(Dhcp *d, DhcpClient client) {
    if (!same(client,find_client(d)) || !dhcp_supported(d) || atomic_load(&d->cancel) ||
        !send_signal(d,client,SIGUSR2)) return DHCP_UNAVAILABLE;
    d->limited=d->awaiting=true;
    d->asked=d->request.now;
#ifndef TRANSFER_TEST
    struct timespec pause={.tv_nsec=5000000};
    while (nanosleep(&pause,&pause) && errno==EINTR) {}
#endif
    // Complete the pair even if Stop was pressed during the short gap.
    if (!send_signal(d,client,SIGUSR1)) return DHCP_UNAVAILABLE;
    return d->request.manual ? "RENEWING ADDRESS" : "NEW NETWORK - ASKING FOR ADDRESS";
}

const char *dhcp_check(Dhcp *d) {
    if (atomic_load(&d->cancel)) return NULL;
    DhcpRequest *r=&d->request;
    Lease *l=&d->lease;
    const char *idle=r->manual ? DHCP_UNAVAILABLE : NULL;
    if (d->limited && r->now-d->asked>=COOLDOWN) d->limited=false;
    if (r->ip) d->awaiting=false;
    if (d->awaiting && r->now-d->asked>=ADDRESS_WAIT) {
        d->awaiting=false;
        idle="NO ADDRESS - TURN WI-FI OFF AND ON";
    }
    if (strncmp(r->iface,"wl",2) || strchr(r->iface,'/') || !dhcp_supported(d)) {
        if (*r->iface) *l=(Lease){0};
        return idle;
    }

    uint32_t count=0;
    bool known=carrier(d,&count);
    // The normal two-second poll needs just the link count and the
    // known PID. Scan at discovery, on replacement and before a nudge.
    DhcpClient client=identify(d,l->client.pid,NULL);
    if (!client.pid) client=find_client(d);
    if (!client.pid) { *l=(Lease){0}; return idle; }
    bool baseline=strcmp(l->iface,r->iface) || !same(l->client,client) ||
                  (known && (!l->known || count<l->carrier)) ||
                  (r->ip && r->ip!=l->ip);
    if (baseline) {
        *l=(Lease){.client=client};
        strcpy(l->iface,r->iface);
        read_ssid(d,l->ssid);
    } else if (known && count>l->carrier) {
        l->pending=true;
        l->changed=r->now;
    }
    if (r->ip) l->ip=r->ip;
    if (known) { l->known=true; l->carrier=count; }
    if (!r->manual && (!known || !l->pending || r->now-l->changed<GRACE)) return idle;
    if (d->limited) return r->manual ? "RENEW ADDRESS - WAIT 30 SECONDS" : idle;

    char current[DHCP_SSID];
    read_ssid(d,current);
    l->pending=false;
    if (!r->manual && *current && !strcmp(current,l->ssid)) return idle;
    strcpy(l->ssid,current);
    return renew(d,client);
}
