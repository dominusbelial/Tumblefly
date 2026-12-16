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
    t.routes="Iface Destination Gateway Flags RefCnt Use Metric Mask MTU Window IRTT\n"
             "wlan0 00000000 0100A8C0 0003 0 0 600 00000000 0 0 0\n"
             "en1 00000000 0100A8C0 0003 0 0 100 00000000 0 0 0\n"
             "br0 00000000 0100A8C0 0003 0 0 200 00000000 0 0 0\n"
             "eth0 00000000 00000000 0001 0 0 0 000000FF 0 0 0\n"
             "eth0 00000000 00000000 0000 0 0 0 00000000 0 0 0\n"
             "wl1 00000000 00000000 0201 0 0 0 00000000 0 0 0\n";
    assert(transfer_address(&t,&ip) && ip==addr[1].sin_addr.s_addr);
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

static void *worker(void *t) { transfer_serve(t); return NULL; }

int main(int argc, char **argv) {
    if (argc==1) { fuzz(); addresses(); return 0; }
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
