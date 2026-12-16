// SPDX-License-Identifier: GPL-3.0-or-later
#define _DEFAULT_SOURCE
#define _POSIX_C_SOURCE 200809L
#include "../src/ui/http.h"
#include "../src/ui/transfer.h"
#include <arpa/inet.h>
#include <assert.h>
#include <ifaddrs.h>
#include <net/if.h>
#include <pthread.h>
#include <signal.h>
#include <stdlib.h>
#include <string.h>
#include <sys/statvfs.h>

static bool full;
int __real_fstatvfs(int fd, struct statvfs *s);
int __wrap_fstatvfs(int fd, struct statvfs *s) {
    int rc=__real_fstatvfs(fd,s);
    if (full) s->f_bavail=0;
    return rc;
}

static unsigned random_word(void) {
    static unsigned x=0x34a71923;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return x;
}

static void fuzz(void) {
    const char seed[]="PUT /file/samples/Kick%20one.wav HTTP/1.1\r\nHost: 127.0.0.1\r\n"
                      "Content-Length: 123\r\nRange: bytes=5-99\r\nCookie: tf=abcdef\r\n\r\n";
    for (int i=0; i<100000; i++) {
        size_t n=i%4 ? sizeof seed-1 : random_word()%512;
        char *buf=malloc(n+1);
        assert(buf);
        if (i%4) memcpy(buf,seed,n);
        else for (size_t j=0; j<n; j++) buf[j]=random_word();
        if (n) for (int j=i%9; j; j--) buf[random_word()%n]=random_word();
        buf[n]=0;
        Request r;
        int64_t a,b;
        if (http_parse(&r,buf,n)) {
            if (r.range) http_range(r.range,100,&a,&b);
            http_path(r.target+1);
        } else {
            http_range(buf,100,&a,&b);
            http_path(buf);
        }
        free(buf);
    }
    assert(transfer_private(0x7f000001) && transfer_private(0xa9fe0001) && transfer_private(0xc0a80101));
    assert(transfer_private(0xac100001) && transfer_private(0xac1fffff) && transfer_private(0x0affffff));
    assert(!transfer_private(0xac200001) && !transfer_private(0xac0fffff) && !transfer_private(0x08080808));
    assert(!transfer_private(0) && !transfer_private(0xffffffff) && !transfer_private(0x64400001));
    uint8_t qr[QR_SIDE][QR_SIDE];
    transfer_qr(qr,"http://192.168.123.123:65535/#102938");
    unsigned hash=2166136261u;
    for (int i=0; i<QR_SIDE; i++) for (int j=0; j<QR_SIDE; j++) hash=(hash^qr[i][j])*16777619u;
    assert(hash==0x4c933a3b);
    printf("100000 HTTP mutations, address boundaries, QR %08x\n",hash);
}

static void addresses(void) {
    struct sockaddr_in addr[5]={0};
    struct ifaddrs list[5]={0};
    char *name[]={"eth0","en1","wlan0","br0","wl1"};
    for (int i=0; i<5; i++) {
        addr[i].sin_family=AF_INET;
        addr[i].sin_addr.s_addr=htonl(0xc0a80001+i);
        list[i].ifa_name=name[i];
        list[i].ifa_addr=(struct sockaddr *)&addr[i];
        list[i].ifa_flags=IFF_UP|IFF_RUNNING;
        if (i) list[i-1].ifa_next=&list[i];
    }
    Transfer t={.interfaces=list};
    uint32_t ip;
    assert(transfer_address(&t,&ip) && ip==addr[2].sin_addr.s_addr);
    assert(!strcmp(t.iface,"wlan0"));
    t.routes="Iface Destination Gateway Flags RefCnt Use Metric Mask MTU Window IRTT\n"
             "wlan0 00000000 0100A8C0 0003 0 0 600 00000000 0 0 0\n"
             "en1 00000000 0100A8C0 0003 0 0 100 00000000 0 0 0\n"
             "br0 00000000 0100A8C0 0003 0 0 200 00000000 0 0 0\n"
             "eth0 00000000 00000000 0001 0 0 0 000000FF 0 0 0\n"
             "eth0 00000000 00000000 0000 0 0 0 00000000 0 0 0\n"
             "wl1 00000000 00000000 0201 0 0 0 00000000 0 0 0\n";
    assert(transfer_address(&t,&ip) && ip==addr[1].sin_addr.s_addr);
    assert(!strcmp(t.iface,"en1"));
    list[1].ifa_flags=IFF_UP;
    assert(transfer_address(&t,&ip) && ip==addr[3].sin_addr.s_addr);
    addr[3].sin_addr.s_addr=htonl(0x08080808);
    assert(transfer_address(&t,&ip) && ip==addr[2].sin_addr.s_addr);
    t.routes="garbage\n";
    list[2].ifa_flags|=IFF_POINTOPOINT;
    list[4].ifa_flags|=IFF_LOOPBACK;
    list[1].ifa_flags|=IFF_RUNNING;
    assert(transfer_address(&t,&ip) && ip==addr[0].sin_addr.s_addr);
    addr[0].sin_addr.s_addr=htonl(INADDR_LOOPBACK);
    addr[1].sin_family=AF_INET6;
    assert(transfer_address(&t,&ip) && !ip);
    puts("Private IPv4 default routes, metrics, interface flags and LAN fallback passed");
}

#define PROC(pid,exe,argv) {pid,exe,argv,sizeof(argv),1000+pid,false}
static DhcpFake stock(void) {
    return (DhcpFake){.root=true,.sockets=true,.carrier=120,
        .status="bssid=11:22:33:44:55:66\nssid=Home\nwpa_state=COMPLETED\n",
        .proc={
            PROC(10,"/bin/busybox","udhcpc\0-i\0wlan1"),
            PROC(11,"/bin/busybox","sh\0-c\0udhcpc\0-i\0wlan0"),
            PROC(12,"/bin/bash","udhcpc\0-i\0wlan0"),
            PROC(13,"/sbin/udhcpc","udhcpc\0-i\0wlan00"),
            PROC(14,"/bin/busybox","/sbin/udhcpc\0-f\0-i\0wlan0\0-s\0/script"),
            PROC(15,"/bin/busybox","udhcpc\0-ui\0wlan0"),
            PROC(16,"/bin/busybox","udhcpc\0-i\0wlan0\0-i\0eth0"),
            PROC(17,"/bin/busybox","udhcpc\0-i")
        }};
}

static const char *tick(Dhcp *d, uint32_t now) {
    d->request.now=now;
    return dhcp_check(d);
}

static void pair_sent(DhcpFake *f, int i) {
    assert(f->signals==i+2 && f->target[i]==14 && f->target[i+1]==14);
    assert(f->sent[i]==SIGUSR2 && f->sent[i+1]==SIGUSR1);
}

static void switches(void) {
    DhcpFake f=stock();
    Dhcp d={.fake=&f,.request={.iface="wlan0",.ip=1}};
    assert(!tick(&d,0) && f.queries==1);
    f.status="ssid=Studio\nwpa_state=COMPLETED\n";
    assert(!tick(&d,2000) && f.queries==1); // no carrier edge
    f.carrier+=2;
    assert(!tick(&d,4000) && !tick(&d,9999) && !f.signals);
    assert(!strcmp(tick(&d,10000),"NEW NETWORK - ASKING FOR ADDRESS"));
    pair_sent(&f,0);
    d.request.ip=2;
    assert(!tick(&d,12000));
    f.carrier+=2;
    f.status="ssid=Home\n";
    assert(!tick(&d,14000) && !tick(&d,20000) && !tick(&d,39999));
    pair_sent(&f,0);
    assert(tick(&d,40000));
    pair_sent(&f,2);
    d.request.ip=0;
    assert(!tick(&d,54999));
    assert(!strcmp(tick(&d,55000),"NO ADDRESS - TURN WI-FI OFF AND ON"));
    assert(!tick(&d,80000));
    pair_sent(&f,2);
    d.request.manual=true;
    assert(!strcmp(tick(&d,81000),"RENEWING ADDRESS"));
    pair_sent(&f,4);
    assert(strstr(tick(&d,82000),"WAIT"));
    pair_sent(&f,4);

    for (int i=0; i<12; i++) {
        f=stock();
        d=(Dhcp){.fake=&f,.request={.iface="wlan0",.ip=1}};
        if (i==0) f.status=NULL; // missing baseline
        assert(!tick(&d,UINT32_MAX-3000));
        f.carrier+=2;
        f.status="ssid=Studio\n";
        assert(!tick(&d,UINT32_MAX-1999));
        switch (i) {
        case 0: break;
        case 1: f.status="bssid=garbage\nssidx=Home\n"; break;
        case 2: f.timeout=true; break;
        case 3: f.status=NULL; break;
        case 4: f.status="bssid=changed\nssid=Home\n"; break;
        case 5: f.proc[4].pid=24; break;
        case 6: f.proc[4].start++; break; // reused PID
        case 7: f.proc[4].nonroot=true; break;
        case 8: d.request.ip=2; break;
        case 9: f.carrier=1; break;
        case 10: atomic_store(&d.cancel,true); break;
        case 11: f.vanish=true; break;
        }
        tick(&d,1000);
        tick(&d,4000);
        tick(&d,40000);
        if (i<4) pair_sent(&f,0);
        else assert(!f.signals);
    }

    for (int i=0; i<11; i++) {
        f=stock();
        d=(Dhcp){.fake=&f,.request={.iface="wlan0",.manual=true}};
        switch (i) {
        case 0: f.root=false; break;
        case 1: f.sockets=false; break;
        case 2: f.packaged=true; break;
        case 3: strcpy(d.request.iface,"eth0"); break;
        case 4: f.proc[4].size--; break; // truncated argv
        case 5: f.proc[4].exe="/tmp/udhcpc"; break;
        case 6: f.proc[8]=(DhcpProcess)PROC(20,"/usr/sbin/NetworkManager","NetworkManager"); break;
        case 7: f.proc[8]=(DhcpProcess)PROC(20,"/usr/sbin/connmand","connmand"); break;
        case 8: f.proc[8]=(DhcpProcess)PROC(20,"/sbin/udhcpc","udhcpc\0-i\0wlan0"); break;
        case 9: f.vanish=true; break;
        case 10: f.replace=true; break;
        }
        assert(!strcmp(tick(&d,1000),DHCP_UNAVAILABLE));
        assert(f.signals==(i==10));
    }
    // A newly acquired initial lease while waiting supersedes a link
    // event. No stale address exists to release in this case.
    f=stock();
    d=(Dhcp){.fake=&f,.request={.iface="wlan0"}};
    assert(!tick(&d,0));
    f.carrier+=2;
    f.status="ssid=Studio\n";
    assert(!tick(&d,2000));
    d.request.ip=1;
    assert(!tick(&d,4000) && !tick(&d,8000) && !f.signals);
    f.carrier=-1;
    f.status="ssid=Venue\n";
    assert(!tick(&d,10000) && !tick(&d,20000) && !f.signals);
    d.request.manual=true;
    assert(tick(&d,21000)); // manual needs no sysfs trigger
    pair_sent(&f,0);
    puts("DHCP switch, grace, PID, argv, SSID, timeout, cooldown and stock checks passed");
}

static void *worker(void *t) { transfer_serve(t); return NULL; }

int main(int argc, char **argv) {
    if (argc==1) { fuzz(); addresses(); switches(); return 0; }
    Transfer t={0};
    full=!strcmp(argv[1],"full");
    t.activity=transfer_now(&t);
    assert(!atomic_load(&t.running) && transfer_bind(&t,htonl(INADDR_LOOPBACK)));
    atomic_store(&t.playing,!strcmp(argv[1],"playing"));
    pthread_t thread;
    assert(!pthread_create(&thread,NULL,worker,&t));
    printf("%s %s\n",t.url,t.pin);
    fflush(stdout);
    int delta;
    while (scanf("%d",&delta)==1 && delta>=0) {
        atomic_fetch_add(&t.advance,delta);
        printf("%d %d\n",atomic_load(&t.running),atomic_load(&t.clients));
        fflush(stdout);
    }
    atomic_store(&t.running,false);
    assert(!pthread_join(thread,NULL));
    if (atomic_load(&t.imported)) free(t.sample.pcm);
    return 0;
}
