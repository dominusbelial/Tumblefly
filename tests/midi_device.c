// SPDX-License-Identifier: GPL-3.0-or-later
#define _DEFAULT_SOURCE
#define _XOPEN_SOURCE 600
#include "../src/platform/devices.h"
#include <assert.h>
#include <errno.h>
#include <fcntl.h>
#include <poll.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/wait.h>
#include <termios.h>
#include <unistd.h>

static MidiDevice d;
static Engine e;
static Queue q;
static MidiOut *const m=&q.output;
static atomic_int fault;
static int master;
static const char *node="build/midiC1D0";

ssize_t __real_write(int fd, const void *p, size_t n);
ssize_t __wrap_write(int fd, const void *p, size_t n) {
    int error=atomic_exchange(&fault,0);
    if (error>0) { errno=error; return -1; }
    return __real_write(fd,p,error<0 ? 1 : n);
}

static uint64_t now(void) {
    return midi_ns(SDL_GetPerformanceCounter(),SDL_GetPerformanceFrequency());
}

static void receive(const uint8_t *bytes, size_t length) {
    uint8_t buf[128];
    assert(length<=sizeof buf);
    size_t pos=0;
    while (pos<length) {
        struct pollfd f={master,POLLIN,0};
        assert(poll(&f,1,1500)==1);
        ssize_t n=read(master,buf+pos,length-pos);
        assert(n>0);
        pos+=n;
    }
    for (size_t i=0; i<length; i++) {
        if (buf[i]!=bytes[i]) fprintf(stderr,"byte %zu expected %02x got %02x\n",i,bytes[i],buf[i]);
        assert(buf[i]==bytes[i]);
    }
}
#define EXPECT(...) receive((uint8_t[]){__VA_ARGS__},sizeof((uint8_t[]){__VA_ARGS__}))

static void start(void) {
    memset(m,0,sizeof *m);
    static Song s;
    song_init(&s);
    s.midi[0]=(MidiRoute){OUT_BOTH,2,128,"Piano.0"};
    s.order[0][0]=s.chain[0][0]=0;
    s.bpm=250;
    s.enabled=1;
    d.delay[0]=(MidiDelay){"Piano.0",15};
    engine_init(&e,&s,NULL);
    e.midi=m;
    assert(midi_start(&d,&q,0));
    for (int i=0; i<500; i++) {
        SDL_LockMutex(d.lock);
        bool ready=!strcmp(d.name,"midiC1D0") && d.list.count==1 && !strcmp(d.list.port[0].id,"Piano.0");
        SDL_UnlockMutex(d.lock);
        if (ready) return;
        SDL_Delay(2);
    }
    assert(0);
}

static void render(int n) {
    float out[512];
    m->start_ns=now();
    m->offset=0;
    render_block(&q,&e,out,n);
}

static void duplex(void) {
    atomic_store(&fault,-1); // Short first program change
    note_on(&e,0,64,0,100);
    render(1);
    EXPECT(0xc1,127,0xb1,7,102,0xb1,10,64,0x91,64,127);
    assert(now()-m->start_ns>=20000000);
    uint8_t input[]={0x90,60,86,0xb0,64,127,0x80,60,0,0xb0,64,0};
    for (int i=0; i<2; i++) {
        atomic_store(&m->thru,i);
        unsigned before=atomic_load(&q.midi_head);
        assert(write(master,input,sizeof input)==sizeof input);
        for (int j=0; j<500 && atomic_load(&q.midi_head)!=before+4; j++) SDL_Delay(2);
        assert(atomic_load(&q.midi_head)==before+4);
        render(1);
        if (!i) {
            struct pollfd f={master,POLLIN,0};
            assert(!poll(&f,1,45));
        } else EXPECT(0x91,60,86,0xb1,64,127,0x81,60,0,0xb1,64,0);
    }
    puts("Duplex PTY: reader + writer, 20 ms deadline, short write, no echo, Thru and sustain passed");
}

static void recover(void) {
    int errors[]={EPIPE,ENODEV};
    for (int i=0; i<2; i++) {
        atomic_store(&fault,errors[i]);
        e.song.volume[0]=i ? 80 : 100;
        render(1);
        // Fail just one write: the fake can still verify the attempted panic.
        EXPECT(0xb1,64,0,0x81,64,0,0xb1,123,0);
        atomic_store(&d.rescan,1);
        for (int j=0; j<1000 && atomic_load(&m->refresh)==atomic_load(&m->refreshed); j++) SDL_Delay(2);
        assert(atomic_load(&m->refresh)!=atomic_load(&m->refreshed));
        render(1);
        EXPECT(0x81,64,0,0xb1,64,0,0xb1,123,0,0xc1,127,0xb1,7,i ? 102 : 127,0xb1,10,64,0x91,64,127);
    }
    assert(!unlink(node));
    atomic_store(&d.rescan,1);
    EXPECT(0xb1,64,0,0x81,64,0,0xb1,123,0);
    assert(!symlink(ptsname(master),node));
    atomic_store(&d.rescan,1);
    for (int i=0; i<1000 && atomic_load(&m->refresh)==atomic_load(&m->refreshed); i++) SDL_Delay(2);
    assert(atomic_load(&m->refresh)!=atomic_load(&m->refreshed));
    atomic_store(&fault,EAGAIN);
    render(1);
    EXPECT(0x81,64,0,0xb1,64,0,0xb1,123,0,0xc1,127,0xb1,7,102,0xb1,10,64,0x91,64,127);
    atomic_store(&m->panic,1);
    EXPECT(0xb1,64,0,0x81,64,0,0xb1,123,0);
    while (atomic_load(&m->panic)) SDL_Delay(1);
    engine_stop(&e);
    EXPECT(0x81,64,0,0xb1,64,0,0xb1,123,0);
    puts("EPIPE, ENODEV, reconnect, EAGAIN, node removal, overflow panic and stop passed");
}

static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

// Generate two seconds of real engine clocks with known absolute deadlines.
// Measure at the PTY master, including the receiving thread's wakeup.
static void jitter(void) {
    enum { N=200 };
    double late[N];
    e.song.midi_clock=1;
    engine_play(&e,0,0,EMPTY);
    m->start_ns=now();
    m->offset=0;
    uint64_t start=m->start_ns+20000000;
    for (int i=0; i<N; i++) {
        float out[480*2];
        engine_render(&e,out,480);
        if (!i) EXPECT(0xc1,127,0xb1,7,102,0xb1,10,64,0xfa);
        EXPECT(0xf8);
        int64_t delta=now()-(start+i*10000000ULL);
        assert(delta>=0);
        late[i]=delta/1e6;
    }
    engine_stop(&e);
    EXPECT(0xb1,64,0,0xb1,123,0,0xfc);
    qsort(late,N,sizeof *late,compare);
    printf("PTY %d clocks at 250 BPM, deadline lateness ms: p50 %.3f p95 %.3f max %.3f\n",
           N,late[99],late[189],late[199]);
}

static void sampling(void) {
    strcpy(d.sampling.id,"Piano.0");
    d.sampling.channel=4;
    for (int run=0; run<2; run++) {
        assert(midi_sample(&d,MIDI_CLAIM,0,0));
        EXPECT(0xb4,64,0);
        atomic_store(&fault,-1);
        assert(midi_sample(&d,MIDI_ATTACK,69,80));
        EXPECT(0x94,69,80);
        atomic_store(&fault,run ? ENODEV : EAGAIN);
        assert(midi_sample(&d,MIDI_RELEASE,69,0)==!run);
        if (run) EXPECT(0xb4,64,0,0x84,69,0,0xb4,123,0);
        else EXPECT(0x84,69,0);
        assert(midi_sample(&d,MIDI_FINISH,0,0)==!run);
        if (!run) EXPECT(0xb4,64,0,0xb4,123,0);
    }
    puts("Auto-sample PTY short writes, EAGAIN, lost output and emergency note cleanup passed");
}

static void held(void) {
    note_on(&e,0,70,0,100);
    render(1);
    EXPECT(0xc1,127,0xb1,7,102,0xb1,10,64,0x91,70,127);
}

int main(void) {
    assert(!setenv("TUMBLEFLY_MIDI_GLOB","build/midiC*D*",1));
    assert(!setenv("TUMBLEFLY_MIDI_CARDS","build/test-cards",1));
    FILE *cards=fopen("build/test-cards","w");
    assert(cards);
    fputs(" 1 [Piano          ]: USB-Audio - FP-60X\n",cards);
    assert(!fclose(cards));
    master=posix_openpt(O_RDWR|O_NOCTTY|O_NONBLOCK);
    assert(master>=0 && !grantpt(master) && !unlockpt(master));
    int slave=open(ptsname(master),O_RDWR|O_NOCTTY);
    struct termios raw;
    assert(slave>=0 && !tcgetattr(slave,&raw));
    cfmakeraw(&raw);
    assert(!tcsetattr(slave,TCSANOW,&raw));
    unlink(node);
    assert(!symlink(ptsname(master),node));
    start();
    sampling();
    duplex();
    recover();
    jitter();
    held();
    midi_stop(&d);
    EXPECT(0xb1,64,0,0x81,70,0,0xb1,123,0);
    pid_t child=fork();
    assert(child>=0);
    if (!child) {
        midi_exit_handlers();
        start();
        held();
        raise(SIGHUP);
        _exit(1);
    }
    int status;
    assert(waitpid(child,&status,0)==child && WIFEXITED(status) && WEXITSTATUS(status)==128+SIGHUP);
    EXPECT(0xb1,64,0,0x81,70,0,0xb1,123,0);
    close(master);
    close(slave);
    unlink(node);
    unlink("build/test-cards");
    puts("Normal exit and fatal signal PTY cleanup passed");
}
