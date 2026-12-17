// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/auto_sample.h"
#include "../src/engine/sound.h"
#include "../src/ui/my_sounds.h"
#include <assert.h>
#include <dirent.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

enum { NORMAL, CANCEL, UNPLUG, PORT_LOST, NO_NOTE, LOUD };
typedef struct {
    AutoJob job;
    int fault, key, velocity, age, latency, on, off, finish, elapsed;
    bool held;
    unsigned noise;
} Fake;

static bool midi(void *data, int command, int key, int velocity) {
    Fake *f=data;
    if (command==MIDI_ATTACK) {
        assert(!f->held && f->elapsed>=RATE/8);
        f->held=true;
        f->on++;
        f->age=0;
        f->latency=83+(f->on*719)%3600;
        f->key=key;
        f->velocity=velocity;
    } else if (command==MIDI_RELEASE) {
        assert(f->held && key==f->key);
        if (!f->fault) assert(f->age==f->job.plan.hold*(RATE/10));
        f->off++;
        f->held=false;
        if (f->fault==PORT_LOST && f->on==2) return false;
    } else if (command==MIDI_FINISH) {
        assert(!f->held);
        f->finish++;
    }
    return true;
}

static bool audio(void *data, int16_t *pcm, int n) {
    Fake *f=data;
    if (f->on==2 && f->age>4000) {
        if (f->fault==CANCEL) atomic_store(&f->job.cancel,1);
        if (f->fault==UNPLUG) return false;
    }
    double freq=440*exp2((f->key-69)/12.);
    for (int i=0; i<n; i++,f->age++,f->elapsed++) {
        int t=f->age-f->latency, release=t-f->job.plan.hold*(RATE/10);
        double v=0;
        if (f->on && t>=0 && f->fault!=NO_NOTE)
            v=f->velocity*20*cos(6.283185307*freq*t/RATE)*exp(-t/60000.-(release>0 ? release/1200. : 0));
        if (f->elapsed<1700 || f->fault==LOUD) v=500;
        f->noise=f->noise*1664525+1013904223;
        int noise=(int)(f->noise>>29)-4;
        pcm[2*i]=(int)v+noise;
        pcm[2*i+1]=(int)(v*.6)-noise;
    }
    return true;
}

static KeyMap *record(AutoPlan plan, int fault) {
    Fake f={.job={.plan=plan,.available=MAP_BYTES,.midi=midi,.read=audio},.fault=fault};
    f.job.context=&f;
    auto_sample(&f.job);
    assert(atomic_load(&f.job.done) && !f.held && f.on==f.off && f.finish==1);
    if (fault) {
        assert(f.job.error && !f.job.result && access("instruments/TEST PIANO",F_OK));
        DIR *dir=opendir("instruments");
        struct dirent *d;
        assert(dir);
        while ((d=readdir(dir))) assert(!strncmp(d->d_name,".",1) && strlen(d->d_name)<=2);
        closedir(dir);
        assert(f.on==(fault==LOUD ? 0 : fault==NO_NOTE ? 1 : 2));
    } else assert(!f.job.error && f.on==auto_roots(&plan)*plan.layers);
    return f.job.result;
}

static Song song, loaded;
static Engine engine;
static MySounds sounds;
static Bank bank;

static void playback(KeyMap *m) {
    assert(m->roots==30 && m->layers==3 && m->key[29]==108);
    for (int z=0; z<30; z++) for (int l=0; l<3; l++) {
        const Region *r=&m->region[z][l];
        const Sample *s=&r->sample;
        assert(s->frames==RATE*7/10+RATE/200 && s->rate==RATE && s->channels==2);
        for (int i=0; i<RATE/200; i++) assert(abs(s->pcm[2*i])<60);
        assert(abs(s->pcm[2*(RATE/200)]-29000*(l+1)/3)<150);
        assert(r->start>RATE/8 && r->start<r->end && r->end<RATE/2);
    }
    song_init(&song);
    song.enabled=1;
    Instrument a=map_patch(m);
    a.param[TRIM]=-9;
    song.instrument[0]=a;
    assert(!sample_reserved(&song,0) && !map_missing(&bank,&song));
    for (int k=0; k<128; k++) for (int level=0; level<=100; level++) {
        Voice v={.note=k,.patch=a,.level=level};
        sample_start(&bank,&v);
        int z=k<21 ? 0 : k>=108 ? 29 : (k-21+1)/3;
        int vel=(level*127+50)/100, l=vel<60 ? 0 : vel<100 ? 1 : 2;
        assert(v.sample.root==21+z*3 && v.sample.region==&m->region[z][l].sample);
    }
    float previous=0;
    for (int l=0; l<3; l++) {
        engine_init(&engine,&song,&bank);
        note_on(&engine,0,61,0,30+l*30);
        float peak=0;
        for (int i=0; i<300; i++) {
            float out[512];
            engine_render(&engine,out,256);
            assert(engine.stem[1][0]==0 && isfinite(engine.stem[0][0]));
            if (i>200) peak=fmaxf(peak,fabsf(engine.stem[0][0]));
        }
        assert(peak>previous);
        previous=peak;
    }
    assert(!sound_save(&sounds,"STAGE",&a,&bank));
    assert(!sound_save(&sounds,"OLD",&default_instrument,&bank));
    sounds_scan(&sounds);
    Instrument copy;
    assert(sounds.count==2 && !sound_load(&sounds.item[1],&copy,&bank) && !memcmp(&a,&copy,sizeof a));
    assert(!sound_load(&sounds.item[0],&copy,&bank));
    assert(sound_load(&sounds.item[1],&copy,NULL) && !strcmp(copy.folder,m->name));
    assert(scene_add(&song,0)==0);
    song.instrument[0].param[FILTER_TYPE]=BP;
    char error[100];
    assert(song_save(&song,"keys.tfly") && song_load(&loaded,"keys.tfly",error,sizeof error));
    assert(!memcmp(loaded.instrument,song.instrument,sizeof loaded.instrument));
    assert(!memcmp(&loaded.arrangement.scene[0].state.instrument[0],&a,sizeof a));
    loaded.instrument[0]=default_instrument;
    assert(!strcmp(map_missing(NULL,&loaded),m->name));
    engine_init(&engine,&song,NULL);
    note_on(&engine,0,60,0,100);
    float out[4096];
    engine_render(&engine,out,2048);
    assert(engine.peak[0]>.001 && !strcmp(engine.song.instrument[0].folder,m->name));
    assert(song_save(&engine.song,"missing.tfly") && song_load(&loaded,"missing.tfly",error,sizeof error));
    assert(!strcmp(loaded.instrument[0].folder,m->name));
}

static void invalid(void) {
    const char *bad[]={"TFMAP 2\n1 1\n21 40 0 0\n","TFMAP 1\n45 1\n","TFMAP 1\n1 0\n",
        "TFMAP 1\n1 4\n","TFMAP 1\n1 1\n21 40 1 9999999\n","TFMAP 1\n1 1\n21 40 5 2\n",
        "TFMAP 1\n1 1\n21 40 0 0\nextra","TFMAP 1\n1 1\n21 40 0 0 ../a\n",
        "TFMAP 1\n1 2\n21 40 0 0\n21 40 0 0\n","TFMAP 1\n2 1\n21 40 0 0\n21 40 0 0\n",
        "TFMAP 1\n1 1\n21 40 0 0","TFMAP 1\n1 1\n128 40 0 0\n","TFMAP 1\n1 1\n21 42 0 0\n"};
    assert(!symlink("021-040.wav","instruments/TEST PIANO/021-042.wav"));
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("instruments/TEST PIANO/manifest","w");
        assert(f && fputs(bad[i],f)>=0 && !fclose(f));
        map_scan(&bank,"instruments");
        assert(!bank.maps);
    }
}

int main(void) {
    char dir[]="build/auto-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    AutoPlan p={21,108,3,3,5,2,true,"TEST PIANO"};
    for (int fault=CANCEL; fault<=LOUD; fault++) record(p,fault);
    KeyMap *m=record(p,NORMAL);
    assert(m && m->bytes==auto_bytes(&p));
    map_scan(&bank,"instruments");
    assert(bank.maps==1 && bank.bytes==m->bytes && !bank.slot[0].pcm);
    map_free(m);
    playback(bank.map[0]);
    bank_free(&bank);
    assert(!unlink("instruments/TEST PIANO/108-120.wav"));
    map_scan(&bank,"instruments");
    assert(!bank.maps);
    invalid();
    p=(AutoPlan){60,70,4,2,5,0,false,"NO LOOP"};
    m=record(p,NORMAL);
    assert(m->roots==4 && m->key[3]==70 && !m->region[0][0].end);
    map_free(m);
    assert(!map_name("../x") && !map_name("A ") && !map_name("1234567890123"));
    puts("Auto-sampler: 90 takes, jitter, trim, shared gain, loops, cancellation, device loss, maps, stems and storage passed");
}
