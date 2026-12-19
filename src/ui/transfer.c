// SPDX-License-Identifier: GPL-3.0-or-later
#define _GNU_SOURCE
#include "transfer.h"
#include "http.h"
#include "../engine/audio_io.h"
#include "my_sounds.h"
#include "transfer_page.h"
#include <arpa/inet.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <net/route.h>
#include <poll.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <sys/random.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <sys/statvfs.h>
#include <time.h>
#include <unistd.h>

enum { CHUNK=32768, CONNECTIONS=6, SESSIONS=12, STALL=15 };
enum { SONGS, WAVS, SOUNDS, EXPORTS, MAPS, ROOTS };
static const char *const root[]={"songs","samples","sounds","exports","instruments"};
enum { HEADER, PIN, RECEIVE, SEND };
typedef struct {
    int socket, state, fd, dir, root;
    int64_t remaining, size;
    time_t touched;
    bool head, replace, downloading;
    size_t used, sent;
    char name[256], temp[48], buf[CHUNK];
} Client;
typedef struct { char cookie[36]; time_t seen; } Session;
typedef struct {
    Transfer *t;
    Session session[SESSIONS];
    Client client[CONNECTIONS];
} Server;

time_t transfer_now(Transfer *t) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC,&ts);
#ifdef TRANSFER_TEST
    ts.tv_sec+=atomic_load(&t->advance);
#else
    (void)t;
#endif
    return ts.tv_sec;
}

bool transfer_private(uint32_t ip) {
    return ip>>24==10 || ip>>24==127 || ip>>20==0xac1 || ip>>16==0xc0a8 || ip>>16==0xa9fe;
}

static uint32_t private_address(const struct ifaddrs *p) {
    if (!p->ifa_addr || p->ifa_addr->sa_family!=AF_INET ||
        !(p->ifa_flags&IFF_UP) || !(p->ifa_flags&IFF_RUNNING) ||
        (p->ifa_flags&(IFF_LOOPBACK|IFF_POINTOPOINT))) return 0;
    uint32_t ip=((struct sockaddr_in *)p->ifa_addr)->sin_addr.s_addr;
    return transfer_private(ntohl(ip)) && ntohl(ip)>>24!=127 ? ip : 0;
}

// Prefer the lowest-metric usable default. A missing route table or a
// LAN without a gateway still allows local Wi-Fi, then wired Ethernet.
static const struct ifaddrs *select_address(const struct ifaddrs *list, FILE *routes) {
    const struct ifaddrs *best=NULL, *wired=NULL, *wifi=NULL;
    bool multiple=false;
    unsigned metric=0;
    char line[256], name[IFNAMSIZ];
    while (routes && fgets(line,sizeof line,routes)) {
        unsigned dest, flags, cost, mask;
        if (sscanf(line,"%15s %x %*x %x %*u %*u %u %x",name,&dest,&flags,&cost,&mask)!=5 ||
            dest || mask || !(flags&RTF_UP) || (flags&RTF_REJECT) || (best && cost>=metric)) continue;
        for (const struct ifaddrs *p=list; p; p=p->ifa_next) {
            if (strcmp(p->ifa_name,name)) continue;
            if (!private_address(p)) continue;
            best=p;
            metric=cost;
            break;
        }
    }
    if (best) return best;
    for (const struct ifaddrs *p=list; p; p=p->ifa_next) {
        if (!strncmp(p->ifa_name,"wl",2)) {
            if (private_address(p)) return p;
            // With no IPv4 address, getifaddrs still lists link records.
            // Only allow manual renewal on a single unambiguous live WLAN.
            if (!(p->ifa_flags&IFF_UP) || !(p->ifa_flags&IFF_RUNNING) ||
                (p->ifa_flags&(IFF_LOOPBACK|IFF_POINTOPOINT))) continue;
            if (wifi && strcmp(wifi->ifa_name,p->ifa_name)) multiple=true;
            wifi=p;
        } else if (!wired && private_address(p) &&
                   (!strncmp(p->ifa_name,"eth",3) || !strncmp(p->ifa_name,"en",2))) wired=p;
    }
    return wired ? wired : multiple ? NULL : wifi;
}

bool transfer_address(Transfer *t, uint32_t *ip) {
#ifdef TRANSFER_TEST
    struct ifaddrs *list=t->interfaces;
    FILE *routes=t->routes ? fmemopen((void *)t->routes,strlen(t->routes),"r") : NULL;
#else
    struct ifaddrs *list;
    if (getifaddrs(&list)) return false; // A failed query is not evidence of a new network.
    FILE *routes=fopen("/proc/net/route","re");
#endif
    const struct ifaddrs *selected=select_address(list,routes);
    *ip=selected ? private_address(selected) : 0;
    t->iface[0]=0;
    if (selected && strlen(selected->ifa_name)<sizeof t->iface) strcpy(t->iface,selected->ifa_name);
    if (routes) fclose(routes);
#ifndef TRANSFER_TEST
    freeifaddrs(list);
#endif
    return true;
}

bool transfer_bind(Transfer *t, uint32_t ip) {
    struct sockaddr_in a={.sin_family=AF_INET,.sin_addr.s_addr=ip};
#ifdef TRANSFER_TEST
    // Exercise the selected Host and QR while keeping all test sockets local.
    a.sin_addr.s_addr=htonl(INADDR_LOOPBACK);
#endif
    if (!ip) return false;
    unsigned pin;
    do {
        if (getrandom(&pin,sizeof pin,0)!=sizeof pin) {
            strcpy(t->last,"RANDOM SOURCE UNAVAILABLE");
            return false;
        }
    } while (pin>=4294000000u || (*t->pin && pin%1000000==strtoul(t->pin,NULL,10)));
    int fd=socket(AF_INET,SOCK_STREAM|SOCK_CLOEXEC|SOCK_NONBLOCK,0);
    socklen_t len=sizeof a;
    if (fd<0 || bind(fd,(struct sockaddr *)&a,len) || listen(fd,CONNECTIONS) ||
        getsockname(fd,(struct sockaddr *)&a,&len)) {
        if (fd>=0) close(fd);
        strcpy(t->last,"CANNOT START SERVER");
        return false;
    }
    char host[INET_ADDRSTRLEN], link[52];
    inet_ntop(AF_INET,&ip,host,sizeof host);
    snprintf(t->url,sizeof t->url,"http://%s:%u/",host,ntohs(a.sin_port));
    snprintf(t->pin,sizeof t->pin,"%06u",pin%1000000);
    snprintf(link,sizeof link,"%s#%s",t->url,t->pin);
    transfer_qr(t->qr,link);
    t->listener=fd;
    strcpy(t->last,"WAITING FOR LOGIN");
    atomic_store(&t->notice,false);
    atomic_store(&t->finished,false);
    atomic_store(&t->running,true);
    return true;
}

static void notice(Transfer *t, const char *label, const char *name) {
    // Keep the newest event even if several requests finish in one UI tick.
    int state=atomic_load(&t->notice);
    if (state==2 || !atomic_compare_exchange_strong(&t->notice,&state,2)) return;
    snprintf(t->message,sizeof t->message,"%s %.44s",label,name);
    atomic_store(&t->notice,1);
}

static void cleanup(Client *c) {
    if (c->fd>=0) close(c->fd);
    if (*c->temp) unlinkat(c->dir,c->temp,0);
    if (c->dir>=0) close(c->dir);
    close(c->socket);
    c->socket=-1;
}

static void header(Client *c, int status, const char *type, long long length, const char *extra) {
    c->state=SEND;
    c->sent=0;
    c->used=snprintf(c->buf,sizeof c->buf,
        "HTTP/1.1 %d %s\r\nConnection: close\r\nContent-Length: %lld\r\nContent-Type: %s\r\n"
        "Cache-Control: no-store\r\nReferrer-Policy: no-referrer\r\nX-Content-Type-Options: nosniff\r\n"
        "Content-Security-Policy: default-src 'none'; script-src 'unsafe-inline'; style-src 'unsafe-inline'; "
        "connect-src 'self'; frame-ancestors 'none'; base-uri 'none'; form-action 'self'\r\n%s\r\n",
        status,status<400 ? "OK" : "Error",length,type,extra);
    c->remaining=0;
}

static void reply(Client *c, int status, const char *body) {
    size_t n=strlen(body);
    header(c,status,*body=='<' ? "text/html; charset=utf-8" : "text/plain; charset=utf-8",n,"");
    if (!c->head) {
        memcpy(c->buf+c->used,body,n);
        c->used+=n;
    }
}

static Session *session(Server *s, char *cookies) {
    if (!cookies) return NULL;
    char *next;
    for (char *p=strtok_r(cookies,"; ",&next); p; p=strtok_r(NULL,"; ",&next))
        for (int i=0; i<SESSIONS; i++)
            if (!strcmp(s->session[i].cookie,p)) return &s->session[i];
    return NULL;
}

static void login(Server *s, Client *c) {
    time_t now=transfer_now(s->t);
    if (now<s->t->locked) return reply(c,429,"Too many attempts. Wait one minute.");
    if (memcmp(c->buf,s->t->pin,6)) {
        if (++s->t->failures<5) return reply(c,401,"Incorrect PIN");
        s->t->failures=0;
        s->t->locked=now+60;
        notice(s->t,"PIN LOCKED","60 SECONDS");
        return reply(c,429,"Too many attempts. Wait one minute.");
    }
    unsigned char token[16];
    if (getrandom(token,sizeof token,0)!=sizeof token) return reply(c,503,"Try again");
    Session *a=s->session;
    for (int i=1; i<SESSIONS; i++) if (s->session[i].seen<a->seen) a=s->session+i;
    a->seen=s->t->activity=now;
    s->t->failures=0;
    strcpy(a->cookie,"tf=");
    for (int i=0; i<16; i++) snprintf(a->cookie+3+2*i,3,"%02x",token[i]);
    char extra[128];
    snprintf(extra,sizeof extra,"Set-Cookie: %s; HttpOnly; SameSite=Strict; Path=/\r\n",a->cookie);
    header(c,200,"text/plain",0,extra);
    notice(s->t,"CLIENT","CONNECTED");
}

static bool allowed(int id, const char *name) {
    if (!*name || *name=='.' || strlen(name)>255 || strpbrk(name,"/\\:\"%?#")) return false;
    for (const unsigned char *p=(const unsigned char *)name; *p; p++)
        if (*p<32 || *p==127) return false;
    if (id==MAPS && !strcmp(name,"manifest")) return true;
    const char *ext=strrchr(name,'.');
    if (!ext) return false;
    if (id==SONGS) return !strcmp(ext,".tfly");
    if (id==SOUNDS) return !strcmp(ext,".tfs");
    return !strcasecmp(ext,".wav");
}

static bool regular(const struct stat *st) {
    return S_ISREG(st->st_mode) && st->st_nlink==1;
}

// Paths have exactly one filename below a fixed directory, plus exactly
// one validated instrument name for maps. Never follow even a root symlink.
static bool resolve(Client *c, char *path, bool list, bool put) {
    if (!http_path(path)) return false;
    char *base=strsep(&path,"/");
    int id=0;
    while (id<ROOTS && strcmp(base,root[id])) id++;
    if (id==ROOTS || (put && id>=EXPORTS)) return false;
    c->root=id;
    char *folder=NULL;
    if (id==MAPS && path) {
        folder=strsep(&path,"/");
        if (!map_name(folder)) return false;
    }
    if (list ? path!=NULL : !path || !allowed(id,path)) return false;
    if (path) strcpy(c->name,path);
    if (put && mkdir(base,0755) && errno!=EEXIST) return false;
    int flags=O_RDONLY|O_DIRECTORY|O_NOFOLLOW|O_CLOEXEC;
    c->dir=open(base,flags);
    if (c->dir>=0 && folder) {
        int child=openat(c->dir,folder,flags);
        close(c->dir);
        c->dir=child;
    }
    if (folder && list) strcpy(c->name,folder);
    return true;
}

static void listing(Client *c, int page, Transfer *t) {
    if (c->dir<0) {
        if (errno!=ENOENT) return reply(c,403,"Unavailable folder");
        header(c,200,"application/json",2,"");
        if (!c->head) { memcpy(c->buf+c->used,"[]",2); c->used+=2; }
        return;
    }
    DIR *dir=fdopendir(c->dir);
    if (!dir) return reply(c,403,"Unavailable folder");
    c->dir=-1;
    bool folders=c->root==MAPS && !*c->name;
    // Each row has a 255-byte leaf, two signed 64-bit numbers and punctuation.
    char json[64*310+2]="[";
    int used=1, skip=page*64, count=0;
    struct dirent *e;
    while (count<64 && atomic_load(&t->running) && (e=readdir(dir))) {
        struct stat st;
        char *name=e->d_name;
        if (folders ? !map_name(name) : !allowed(c->root,name)) continue;
        if (fstatat(dirfd(dir),name,&st,AT_SYMLINK_NOFOLLOW) ||
            (folders ? !S_ISDIR(st.st_mode) : !regular(&st))) continue;
        if (skip) { skip--; continue; }
        used+=snprintf(json+used,sizeof json-used,"%s[\"%s\",%lld,%lld]",count ? "," : "",
                       name,folders ? -1LL : (long long)st.st_size,(long long)st.st_mtime);
        count++;
    }
    closedir(dir);
    json[used++]=']';
    header(c,200,"application/json",used,"");
    if (!c->head) { memcpy(c->buf+c->used,json,used); c->used+=used; }
}

static void download(Client *c, const Request *r) {
    if (c->dir<0) return reply(c,404,"Missing folder");
    c->fd=openat(c->dir,c->name,O_RDONLY|O_NOFOLLOW|O_NONBLOCK|O_CLOEXEC);
    struct stat st;
    if (c->fd<0 || fstat(c->fd,&st) || !regular(&st)) return reply(c,404,"Missing file");
    int64_t first=0, last=st.st_size-1;
    char extra[512]="Accept-Ranges: bytes\r\nContent-Disposition: attachment\r\n";
    if (c->root==EXPORTS)
        snprintf(extra,sizeof extra,"Accept-Ranges: bytes\r\nContent-Disposition: attachment; filename=\"%s\"\r\n",c->name);
    if (r->range) {
        if (!http_range(r->range,st.st_size,&first,&last)) {
            snprintf(extra,sizeof extra,"Content-Range: bytes */%lld\r\n",(long long)st.st_size);
            return header(c,416,"text/plain",0,extra);
        }
        snprintf(extra+strlen(extra),128,"Content-Range: bytes %lld-%lld/%lld\r\n",
                 (long long)first,(long long)last,(long long)st.st_size);
        if (lseek(c->fd,first,SEEK_SET)<0) return reply(c,500,"Read failed");
    }
    int64_t length=last-first+1;
    header(c,r->range ? 206 : 200,"application/octet-stream",length,extra);
    if (!c->head) { c->remaining=length; c->downloading=true; }
}

static bool valid_upload(Client *c, Sample *sample) {
    if (lseek(c->fd,0,SEEK_SET)<0) return false;
    if (c->root==SOUNDS) return sound_read(&(MySound){0},c->name,c->fd);
    // Song comments may precede the version record. Exclude a script
    // interpreter directive even if the rest happens to parse as a song.
    char start[2];
    if (c->root==SONGS && (pread(c->fd,start,2,0)!=2 || !memcmp(start,"#!",2))) return false;
    FILE *f=fdopen(c->fd,"rb");
    if (!f) return false;
    c->fd=-1;
    if (c->root==WAVS) return sample_read(c->size<=WAV_LIMIT ? sample : NULL,f);
    char error[80];
    return song_read(NULL,f,error,sizeof error);
}

static void commit(Transfer *t, Client *c) {
    Sample sample={0};
    if (fsync(c->fd)) return reply(c,507,"Cannot flush upload");
    if (!valid_upload(c,&sample)) return reply(c,422,"Invalid file. WAVs must be PCM16 mono or stereo.");
    // A picker batch can send its next small WAV before the next UI tick.
    // Allow that tick, but keep the queue bounded even during a long export.
    for (int i=0; sample.pcm && i<20 && atomic_load(&t->imported) && atomic_load(&t->running); i++)
        nanosleep(&(struct timespec){.tv_nsec=5000000},NULL);
    if (sample.pcm && atomic_load(&t->imported)) {
        free(sample.pcm);
        return reply(c,503,"Library busy. Finish editing or exporting and retry.");
    }
    if (!atomic_load(&t->running) ||
        renameat2(c->dir,c->temp,c->dir,c->name,c->replace ? 0 : RENAME_NOREPLACE)) {
        int status=errno==EEXIST ? 409 : 500;
        free(sample.pcm);
        return reply(c,status,status==409 ? "File exists. Refresh to replace." : "Cannot rename upload");
    }
    *c->temp=0;
    if (sample.pcm) {
        t->sample=sample;
        strcpy(t->file,c->name);
        t->tempo=tempo_detect(&sample);
        sample_wave(&sample,0,sample.frames,t->thumb,TRANSFER_THUMB);
        atomic_store(&t->imported,true);
    }
    if (c->root==SOUNDS) atomic_store(&t->sounds,true);
    notice(t,"RECEIVED",c->name);
    reply(c,201,c->root==WAVS && !sample.pcm ? "Stored only (over 8 MiB)" : "Saved");
}

static void upload(Client *c, const Request *r) {
    if (r->length<=0) return reply(c,400,"Missing length");
    if (r->length>TRANSFER_LIMIT || (c->root==SOUNDS && r->length>4096))
        return reply(c,413,"File too large");
    if (c->dir<0) return reply(c,403,"Unavailable folder");
    struct stat st;
    if (!fstatat(c->dir,c->name,&st,AT_SYMLINK_NOFOLLOW)) {
        if (!regular(&st)) return reply(c,403,"Invalid destination");
        if (!r->replace || strcmp(r->replace,"yes")) return reply(c,409,"Replace?");
        c->replace=true;
    } else if (errno!=ENOENT) return reply(c,403,"Cannot check destination");
    struct statvfs space;
    if (fstatvfs(c->dir,&space) || !space.f_frsize ||
        space.f_bavail<((uint64_t)r->length+1048576+space.f_frsize-1)/space.f_frsize)
        return reply(c,507,"Not enough free space");
    uint64_t nonce;
    if (getrandom(&nonce,sizeof nonce,0)!=sizeof nonce) return reply(c,503,"Try again");
    char tmp[48];
    snprintf(tmp,sizeof tmp,".incoming-%016llx",(unsigned long long)nonce);
    c->fd=openat(c->dir,tmp,O_RDWR|O_NOFOLLOW|O_CREAT|O_EXCL|O_CLOEXEC,0600);
    if (c->fd<0) return reply(c,507,"Cannot create upload");
    strcpy(c->temp,tmp);
    c->state=RECEIVE;
    c->remaining=c->size=r->length;
}

static void route(Server *s, Client *c, Request *r) {
    Transfer *t=s->t;
    c->head=r->head;
    size_t hostlen=strlen(t->url)-8;
    if (strlen(r->host)!=hostlen || strncmp(r->host,t->url+7,hostlen) ||
        (r->origin && (strlen(r->origin)!=hostlen+7 || strncmp(r->origin,t->url,hostlen+7))))
        return reply(c,403,"Wrong host or origin");
    bool get=r->head || !strcmp(r->method,"GET");
    Session *a=session(s,r->cookie);
    time_t now=transfer_now(t);
    if (a) a->seen=now;
    if (get && !strcmp(r->target,"/")) {
        if (a) s->t->activity=now;
        return reply(c,200,a ? files_page : login_page);
    }
    if (!strcmp(r->method,"POST") && !strcmp(r->target,"/login")) {
        if (r->length!=6) return reply(c,400,"Enter six digits");
        c->state=PIN;
        c->remaining=6;
        return;
    }
    if (!a) return reply(c,401,"PIN required");
    if (get && !strcmp(r->target,"/ping")) return reply(c,200,"");
    s->t->activity=now;
    if (get && !strncmp(r->target,"/list/",6)) {
        char *path=r->target+6, *page=strsep(&path,"/");
        if (!path || !*page || strlen(page)>6 || page[strspn(page,"0123456789")] ||
            !resolve(c,path,true,false)) return reply(c,403,"Invalid folder");
        return listing(c,atoi(page),t);
    }
    bool put=!strcmp(r->method,"PUT");
    if ((!get && !put) || strncmp(r->target,"/file/",6) ||
        !resolve(c,r->target+6,false,put)) return reply(c,403,"Invalid path or type");
    if (put) upload(c,r);
    else download(c,r);
}

static void throttle(Transfer *t) {
    if (atomic_load(&t->playing)) nanosleep(&(struct timespec){.tv_nsec=8000000},NULL);
}

static void receive(Server *s, Client *c) {
    size_t cap=c->state==HEADER ? HTTP_HEADER-c->used :
        c->remaining<CHUNK ? (size_t)c->remaining : CHUNK;
    ssize_t n=recv(c->socket,c->buf+c->used,cap,0);
    if (n<0 && (errno==EAGAIN || errno==EINTR)) return;
    if (n<=0) return cleanup(c);
    c->used+=n;
    c->touched=transfer_now(s->t);
    if (c->state==HEADER) {
        char *end=memmem(c->buf,c->used,"\r\n\r\n",4);
        if (!end) {
            if (c->used==HTTP_HEADER) reply(c,431,"Header too large");
            return;
        }
        size_t length=end-c->buf+4;
        Request r;
        if (!http_parse(&r,c->buf,length)) return reply(c,400,"Invalid request");
        bool expect=r.expect && !strcasecmp(r.expect,"100-continue");
        if (r.expect && !expect) return reply(c,417,"Unsupported expectation");
        route(s,c,&r);
        if (c->state==SEND) return;
        c->used-=length;
        if (c->used>(uint64_t)c->remaining) return reply(c,400,"Excess data");
        memmove(c->buf,c->buf+length,c->used);
        if (!c->used) {
            if (expect && send(c->socket,"HTTP/1.1 100 Continue\r\n\r\n",25,MSG_NOSIGNAL)!=25) cleanup(c);
            return;
        }
    }
    if (c->state==PIN) {
        c->remaining=6-c->used;
        if (!c->remaining) login(s,c);
        return;
    }
    if (write(c->fd,c->buf,c->used)!=(ssize_t)c->used) return reply(c,507,"Cannot write upload");
    s->t->activity=c->touched;
    c->remaining-=c->used;
    c->used=0;
    throttle(s->t);
    if (!c->remaining) commit(s->t,c);
}

static void transmit(Server *s, Client *c) {
    if (c->sent==c->used) {
        ssize_t n=read(c->fd,c->buf,c->remaining<CHUNK ? c->remaining : CHUNK);
        if (n<=0) return cleanup(c);
        c->sent=0;
        c->used=n;
        c->remaining-=n;
        throttle(s->t);
    }
    ssize_t n=send(c->socket,c->buf+c->sent,c->used-c->sent,MSG_NOSIGNAL);
    if (n<0 && (errno==EAGAIN || errno==EINTR)) return;
    if (n<=0) return cleanup(c);
    c->sent+=n;
    c->touched=transfer_now(s->t);
    if (c->downloading) s->t->activity=c->touched;
    if (c->sent==c->used && !c->remaining) {
        if (c->downloading) notice(s->t,"SENT",c->name);
        cleanup(c);
    }
}

static void incoming(Server *s) {
    struct sockaddr_in peer;
    socklen_t n=sizeof peer;
    int fd=accept4(s->t->listener,(struct sockaddr *)&peer,&n,SOCK_CLOEXEC|SOCK_NONBLOCK);
    if (fd<0) return;
    if (transfer_private(ntohl(peer.sin_addr.s_addr))) {
        for (int i=0; i<CONNECTIONS; i++) if (s->client[i].socket<0) {
            s->client[i]=(Client){.socket=fd,.dir=-1,.fd=-1,.touched=transfer_now(s->t)};
            return;
        }
    }
    close(fd);
}

int transfer_serve(void *data) {
    Transfer *t=data;
    setpriority(PRIO_PROCESS,0,10);
    Server *s=calloc(1,sizeof *s);
    if (s) {
        s->t=t;
        for (int i=0; i<CONNECTIONS; i++) s->client[i].socket=-1;
        while (atomic_load(&t->running)) {
            time_t now=transfer_now(t);
            if (now-t->activity>=TRANSFER_IDLE) break;
            struct pollfd p[CONNECTIONS+1]={{t->listener,POLLIN,0}};
            int active=0;
            for (int i=0; i<SESSIONS; i++)
                if (*s->session[i].cookie && now-s->session[i].seen<45) active++;
            atomic_store(&t->clients,active);
            for (int i=0; i<CONNECTIONS; i++) {
                Client *c=s->client+i;
                if (c->socket>=0 && now-c->touched>=STALL) cleanup(c);
                p[i+1]=(struct pollfd){c->socket,c->state==SEND ? POLLOUT : POLLIN,0};
            }
            if (poll(p,CONNECTIONS+1,100)<0) {
                if (errno==EINTR) continue;
                break;
            }
            if (!atomic_load(&t->running)) break;
            if (p[0].revents&POLLIN) incoming(s);
            for (int i=0; i<CONNECTIONS; i++) {
                Client *c=s->client+i;
                int events=p[i+1].revents;
                if (events&POLLOUT) transmit(s,c);
                else if (events&POLLIN) receive(s,c);
                else if (events) cleanup(c);
            }
        }
        for (int i=0; i<CONNECTIONS; i++) if (s->client[i].socket>=0) cleanup(s->client+i);
        free(s);
    }
    close(t->listener);
    atomic_store(&t->clients,0);
    atomic_store(&t->running,false);
    atomic_store(&t->finished,true);
    return 0;
}
