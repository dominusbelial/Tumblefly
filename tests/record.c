// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/audio_io.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <signal.h>
#include <sys/resource.h>
#include <sys/stat.h>

static Engine engine;
static Song song;
static NoteTake take;

static void parser(void) {
    MidiParser p={0};
    uint8_t bytes[]={42,0x92,60,0xf8,100,61,0,0xfa,62,0xfc,90,0xf0,42,43,0xf8,0xf7,12,13,
                     0xb0,64,127,64,63,7,110,0xe1,0,0,0,64,127,127,0xc0,10,0x80,50,23};
    MidiEvent want[]={{MIDI_CLOCK,0,0,0},{MIDI_ON,2,60,100},{MIDI_OFF,2,61,0},{MIDI_START,0,0,0},
        {MIDI_STOP,0,0,0},{MIDI_ON,2,62,90},{MIDI_CLOCK,0,0,0},{MIDI_PEDAL,0,64,1},
        {MIDI_PEDAL,0,64,0},{MIDI_BEND,1,0,-8192},{MIDI_BEND,1,0,0},{MIDI_BEND,1,127,8191},
        {MIDI_OFF,0,50,23}};
    unsigned j=0;
    for (unsigned i=0; i<sizeof bytes; i++) {
        MidiEvent m;
        if (!midi_parse(&p,bytes[i],&m)) continue;
        assert(j<sizeof want/sizeof *want && !memcmp(&m,&want[j],sizeof m));
        j++;
    }
    assert(j==sizeof want/sizeof *want);
    puts("MIDI running status, realtime, SysEx, velocities, pedal, bend passed");
}

static void advance(int frames) {
    float buf[512];
    for (; frames>0; frames-=256) engine_render(&engine,buf,frames>256 ? 256 : frames);
}

static void notes(void) {
    Song *s=&song;
    Engine *e=&engine;
    song_init(s);
    s->root=60;
    for (int scale=0; scale<SCALES; scale++) {
        s->scale=scale;
        for (int i=0; i<8; i++) {
            int key=pad_note(s,i,0);
            assert(key==snap_note(s,key) && pad_note(s,i,-1)==key-12 && pad_note(s,i,1)==key+12);
        }
    }
    s->scale=MAJOR;
    assert(pad_note(s,7,0)==72);
    engine_init(e,s,NULL);
    engine_play(e,0,0,EMPTY);
    notes_arm(e,&take,0,0,1);
    advance(4000);
    live_event(e,(MidiEvent){MIDI_ON,0,62,64},0,1,62);
    LiveVoice *v=e->live;
    double base=v->voice.base;
    live_event(e,(MidiEvent){MIDI_BEND,0,0,-8192},0,1,0);
    assert(v->voice.base<base && v->voice.level==50);
    advance(2000);
    live_event(e,(MidiEvent){MIDI_PEDAL,0,64,1},0,1,0);
    live_event(e,(MidiEvent){MIDI_OFF,0,62,0},0,1,0);
    advance(3000);
    assert(v->voice.stage!=TAIL && v->played);
    live_event(e,(MidiEvent){MIDI_PEDAL,0,64,0},0,1,0);
    assert(v->voice.stage==TAIL && !v->played);
    advance(87000);
    assert(take.done && !e->take && take.count==1 && take.note[0].end==9000*120);
    Undo undo={0};
    int skipped;
    assert(notes_apply(s,&take,&undo,&skipped) && !skipped);
    Step *a=&s->phrase[0][0][0];
    assert(a->field[NOTE]==62 && a->field[OFFSET]==4 && a->field[VALUE]==5);
    engine_init(e,s,NULL);
    engine_play(e,0,0,EMPTY);
    advance(4000);
    assert(!e->serial);
    advance(5000);
    assert(e->serial==1 && e->voice[0][0].stage!=TAIL);
    advance(1);
    assert(e->voice[0][0].stage==TAIL);
    assert(notes_undo(s,&undo) && !notes_undo(s,&undo) && s->order[0][0]==EMPTY);
    s->order[0][0]=s->order[0][1]=0;
    s->chain[0][0]=s->chain[0][1]=0;
    s->phrase[0][0][0]=(Step){{55,0,90,GATE,18}};
    for (int grid=1; grid<=2; grid++) {
        take.grid=grid;
        take.note[0].start=7000*120;
        take.note[0].end=19000*120;
        assert(notes_apply(s,&take,&undo,&skipped) && !skipped);
        int c=s->order[0][0], p=s->chain[c][0];
        assert(c!=0 && p!=0 && s->chain[c][1]==0 && s->order[0][1]==0);
        assert(s->phrase[p][0][0].field[NOTE]==55);
        assert(s->phrase[p][grid][1].field[NOTE]==62 && s->phrase[p][grid][1].field[VALUE]==12);
        assert(s->phrase[0][grid][1].field[NOTE]==EMPTY);
        s->bpm=140;
        assert(notes_undo(s,&undo) && s->order[0][0]==0 && s->bpm==140);
    }
    for (int i=0; i<CHAINS; i++) s->chain[i][0]=0;
    assert(!notes_apply(s,&take,&undo,&skipped) && s->order[0][0]==0);
    song_init(s);
    engine_init(e,s,NULL);
    engine_play(e,3,0,EMPTY);
    notes_arm(e,&take,0,1,2);
    for (int i=0; i<2; i++) {
        live_event(e,(MidiEvent){MIDI_ON,1,60+i,100},0,1,60+i);
        advance(6000);
        live_event(e,(MidiEvent){MIDI_OFF,1,60+i,0},0,1,0);
        advance(90000);
    }
    assert(take.done && notes_apply(s,&take,&undo,&skipped));
    int chain=s->order[3][0];
    assert(chain>=0 && row_bars(s,3)==2);
    for (int i=0; i<2; i++) assert(s->phrase[s->chain[chain][i]][0][0].field[NOTE]==60+i);
    assert(notes_undo(s,&undo));
    puts("Keys in all scales, pedal-held note, bend, 1-bar finish, tick replay, both grids, copy/undo and capacity passed");
}

static void format(void) {
    Song original;
    char error[96];
    song_init(&original);
    FILE *legacy=fopen("take.tfly","w");
    assert(legacy);
    fputs("BRICKSYNTH 4\nmix 120 80 80 80 80\nkey 50 0 1\npads 3 63\n"
          "step 0 0 60 1 50 7 320 4\nend\n",legacy);
    fclose(legacy);
    assert(song_load(&song,"take.tfly",error,sizeof error));
    assert(!song.enabled); // An unlinked note and pad map do not play.
    assert(song.pads[3][0]==63 && song.phrase[0][0][0].field[OFFSET]==4 && song.order[0][7]==EMPTY);
    FILE *wide=fopen("take.tfly","w");
    assert(wide);
    fputs("BRICKSYNTH 4\norder 0 7 1\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\nchain 1 0 0\nlane 0 0 5 0 0 90 0 0 0\nend\n",wide);
    fclose(wide);
    assert(song_load(&song,"take.tfly",error,sizeof error) && song.order[0][7]==1);
    assert(song.enabled==128);
    original.enabled=5; // Keep empty T1/T3 on and populated T7/T8 off.
    original.volume[7]=47;
    original.send[7][1]=96;
    original.source[6].param[SOURCE_TYPE]=BUTTERFLY;
    original.source[6].param[TWIN]=1;
    original.order[255][7]=127;
    original.chain[127][0]=2;
    original.mod[7][FROM]=49;
    original.mod[7][TARGET]=7;
    original.mod[7][AMOUNT]=100;
    original.automation.count=1;
    original.automation.move[0].fx=(Performance){.mute=255,.solo=128};
    original.pad_count[7]=2;
    original.pads[7][1]=63;
    original.phrase[2][3][4]=(Step){{60,1,50,GATE,65535,5}};
    assert(song_save(&original,"take.tfly") && song_load(&song,"take.tfly",error,sizeof error));
    assert(!memcmp(&original,&song,sizeof song));
    const char *bad[]={"enabled 256","enabled -1","enabled 7 8","enabled","pads 8 0","order 255 8 127","send 8 10 10","mod 7 50 0 0 10",
        "mod 7 49 8 0 10","move 1 0 0 0 256 0","move 1 0 0 0 0 256",
        "mix 120 0 0 0 0","source 8 0 0 0 6 6 900 1 70 100 2 0 28 5 2 2 100 1 0",
        "pads 1 64","pads 0 0 1 2 3 4 5 6 7 8","step 0 0 60 0 80 7 1 6",
        "step 0 0 60 0 80 7 65536 0","step 0 0 60 0 80 6 301 0","step 0 0 60 0 80 7 1"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("take.tfly","w");
        assert(f);
        fprintf(f,"BRICKSYNTH 4\nmix 120 0 0 0 0 0 0 0 0\nkey 60 0 1\n%s\nend\n",bad[i]);
        fclose(f);
        assert(!song_load(&song,"take.tfly",error,sizeof error) && strstr(error,"line 4"));
        assert(!memcmp(&original,&song,sizeof song));
    }
    const char *bad_mix[]={"0 0 0 0 0 0 0","0 0 0 0 0 0 0 101","0 0 0 0\norder 0 4 0",
                           "0 0 0 0\nenabled 16","0 0 0 0\nenabled 1\nenabled 2","0 0 0 0\npads 4 0","0 0 0 0\nmove 0 0 0 0 0 16"};
    for (unsigned i=0; i<sizeof bad_mix/sizeof *bad_mix; i++) {
        FILE *f=fopen("take.tfly","w");
        assert(f);
        fprintf(f,"BRICKSYNTH 4\nmix 120 %s\nkey 60 0 1\nend\n",bad_mix[i]);
        fclose(f);
        assert(!song_load(&song,"take.tfly",error,sizeof error) && strstr(error,"line"));
        assert(!memcmp(&original,&song,sizeof song));
    }
    remove("take.tfly");
    puts("v4 pad map, offset and gate round trip, malformed transactional rejection passed");
}

static void sampling(void) {
    Capture c={0};
    static float in[RATE*2], out[RATE*2];
    static int16_t pcm[2*RATE];
    capture_arm(&c,pcm,1,25,1,120);
    in[0]=0.9f;
    in[2*24000]=0.2f;
    in[2*24200+1]=-0.5f;
    capture_feed(&c,in,RATE);
    assert(!c.wait && c.frames==RATE-24200 && pcm[1]==-16383);
    atomic_store(&c.gain,50);
    monitor_mix(&c,out,RATE);
    capture_feed(&c,in,256);
    monitor_mix(&c,out,256);
    assert(fabsf(out[0]-0.45f)<1e-6f);
    capture_feed(&c,in,RATE);
    assert(atomic_load(&c.state)==CAP_DONE && c.frames==RATE);
    memset(pcm,0,sizeof pcm);
    pcm[2400]=pcm[2*7000+1]=pcm[2*16000]=10000;
    Sample s={RATE,2,RATE,pcm}, part=sample_trim(&s,1200,2200,true);
    assert(part.frames==1000 && part.pcm[0]==32767 && s.pcm[2400]==10000);
    free(part.pcm);
    assert(!sample_trim(&s,200,200,true).pcm);
    int cuts[9];
    assert(sample_cuts(&s,1200,21200,4,false,cuts)==4 && cuts[1]==6200 && cuts[4]==21200);
    assert(sample_cuts(&s,1200,21200,8,true,cuts)==3 && cuts[1]==7000 && cuts[2]==16000);
    puts("Count-in, threshold crossing on right, cap, gain, trim, normalise, equal and transient slices passed");
}

static void microphone(void) {
    const struct { int mode, expected; float l, r; } cases[]={
        {INPUT_AUTO,INPUT_LEFT,-0.5f,50/32767.f}, {INPUT_AUTO,INPUT_RIGHT,0,0.25f},
        {INPUT_AUTO,INPUT_STEREO,0.5f,-0.2f}, {INPUT_AUTO,INPUT_STEREO,0,0},
        {INPUT_AUTO,INPUT_STEREO,0.1f,104/32767.f}, {INPUT_LEFT,INPUT_LEFT,0.5f,-0.3f},
        {INPUT_RIGHT,INPUT_RIGHT,0.6f,-0.4f}, {INPUT_STEREO,INPUT_STEREO,0.5f,0}
    };
    static int16_t pcm[RATE*2];
    for (unsigned i=0; i<sizeof cases/sizeof *cases; i++) {
        Capture c={0};
        float l=cases[i].l, r=cases[i].r, in[]={l,r,-l,-r}, out[4]={0};
        int mode=cases[i].expected;
        capture_config(&c,cases[i].mode,0,false);
        atomic_store(&c.gain,100);
        capture_arm(&c,pcm,1,0,0,120);
        capture_feed(&c,in,2);
        assert(capture_mode(&c)==mode && pcm[0]==(int16_t)(l*32767) && pcm[1]==(int16_t)(r*32767));
        monitor_mix(&c,out,2);
        assert(out[0]==(mode==INPUT_RIGHT ? r : l) && out[1]==(mode==INPUT_LEFT ? l : r));
        atomic_store(&c.state,CAP_STOP);
        capture_feed(&c,in,2);
        Sample s=capture_finish(&c);
        assert(s.frames==2 && s.channels==(mode==INPUT_STEREO ? 2 : 1));
        for (int j=0; j<2*s.channels; j++) {
            int k=s.channels==2 ? j : 2*j+(mode==INPUT_RIGHT);
            assert(s.pcm[j]==(int16_t)(in[k]*32767));
        }
    }
    {   // New takes lose leading and trailing silence, keeping 10 ms before and 100 ms after.
        int16_t *buf=calloc(3*RATE,sizeof *buf);
        assert(buf);
        for (int i=RATE; i<RATE+RATE/2; i++) buf[i]=8000;
        Sample t={RATE,1,3*RATE,buf};
        sample_trim_silence(&t);
        assert(t.frames==RATE/2+RATE/100+RATE/10 && t.pcm[RATE/100]==8000 && t.pcm[RATE/100-1]==0);
        for (int i=0; i<3*RATE; i++) buf[i]=(int16_t)((i*7919)%1201-600); // steady noise, about -38 dBFS
        for (int i=RATE; i<RATE+RATE/2; i++) buf[i]=(i%2 ? 16000 : -16000);
        Sample noisy={RATE,1,3*RATE,buf};
        sample_trim_silence(&noisy);
        assert(noisy.frames==RATE/2+RATE/100+RATE/10);
        Sample quiet={RATE,1,1000,calloc(1000,sizeof(int16_t))};
        sample_trim_silence(&quiet);
        assert(quiet.frames==1000);
        free(quiet.pcm);
        free(buf);
    }
    {   // Long takes stay saveable: stereo is cut to the WAV limit, mono keeps everything.
        Capture big={0};
        int16_t *buf=calloc(2u*RATE*MAX_SECONDS,sizeof *buf);
        assert(buf && MAX_SECONDS*RATE<=(WAV_LIMIT-44)/2);
        capture_config(&big,INPUT_STEREO,0,false);
        capture_arm(&big,buf,MAX_SECONDS,0,0,120);
        big.frames=MAX_SECONDS*RATE;
        Sample st=capture_finish(&big);
        assert(st.channels==2 && st.frames==(WAV_LIMIT-44)/4);
        capture_config(&big,INPUT_LEFT,0,false);
        big.frames=MAX_SECONDS*RATE;
        Sample mo=capture_finish(&big);
        assert(mo.channels==1 && mo.frames==MAX_SECONDS*RATE);
        free(buf);
    }
    Capture c={0};
    static float in[2*RATE];
    in[0]=0.5f; in[2*RATE-1]=-0.25f;
    capture_arm(&c,pcm,1,0,0,120);
    capture_feed(&c,in,RATE/2);
    capture_feed(&c,in+RATE,RATE/2);
    assert(capture_mode(&c)==INPUT_RIGHT && capture_finish(&c).channels==2);
    int db=0;
    assert(capture_level(&c,&db) && db==0);
    capture_config(&c,INPUT_RIGHT,-24,false);
    assert(capture_level(&c,&db) && db==6);
    assert(capture_finish(&c).pcm[RATE-1]==(int16_t)(-8191*powf(10,-1.2f)));
    capture_config(&c,INPUT_LEFT,12,false);
    in[0]=0.01f; in[2]=0.9f; in[4]=-0.9f;
    capture_arm(&c,pcm,1,0,0,120);
    capture_feed(&c,in,RATE);
    assert(capture_level(&c,&db) && db==-5);
    Sample mono=capture_finish(&c);
    assert(mono.channels==1 && pcm[0]==(int16_t)(327*powf(10,0.6f)) && pcm[1]==32767 && pcm[2]==-32768);
    Sample part=sample_trim(&mono,1,4,true);
    assert(part.channels==1 && part.frames==3 && part.pcm[1]==-32767);
    free(part.pcm);
    pcm[12000]=28000;
    int cuts[9];
    assert(sample_cuts(&mono,0,RATE,8,true,cuts)==2 && cuts[1]==12000);
    remove("mono.wav");
    assert(sample_save(&mono,"mono.wav"));
    Bank bank={0};
    assert(sample_load(&bank.slot[0],"mono.wav"));
    assert(bank.slot[0].channels==1 && bank.slot[0].frames==RATE && !memcmp(bank.slot[0].pcm,pcm,RATE*2));
    remove("mono.wav");
    song_init(&song);
    int *p=song.instrument[0].param;
    p[TYPE]=SAMPLE; p[SLOT]=p[ATTACK]=p[DECAY]=p[PAN]=0; p[SUSTAIN]=100;
    engine_init(&engine,&song,&bank);
    live_event(&engine,(MidiEvent){MIDI_ON,0,60,100},0,0,60);
    float out[2*BLOCK];
    engine_render(&engine,out,BLOCK);
    assert(out[2]!=0);
    for (int i=0; i<BLOCK; i++) assert(out[2*i]==out[2*i+1]);
    bank_free(&bank);
    memset(in,0,sizeof in);
    in[0]=0.01f;
    capture_arm(&c,pcm,1,0,0,120);
    capture_feed(&c,in,RATE);
    assert(capture_level(&c,&db) && db==MAX_DB);
    capture_config(&c,INPUT_RIGHT,0,false);
    assert(!capture_level(&c,&db) && db==MAX_DB);
    puts("AUTO L/R/stereo/silent, forced modes, whole-take peaks, level, clip, mono WAV/edit/centred playback passed");
}

static void ducking(void) {
    static int16_t pcm[2*RATE];
    float in[2*BLOCK]={0}, out[2*BLOCK];
    for (int duck=0; duck<=1; duck++) {
        Capture c={0};
        capture_config(&c,INPUT_LEFT,6,duck);
        capture_arm(&c,pcm,1,35,0,120);
        atomic_store(&c.gain,50);
        for (int i=0; i<BLOCK; i++) { in[2*i]=0; in[2*i+1]=1; }
        for (int i=0; i<2*BLOCK; i++) out[i]=0.5f;
        capture_feed(&c,in,BLOCK);
        monitor_mix(&c,out,BLOCK);
        assert(!c.frames && out[2*BLOCK-1]==0.5f);
        for (int i=0; i<BLOCK; i++) in[2*i]=0.2f;
        capture_feed(&c,in,BLOCK);
        assert(c.frames==BLOCK);
        monitor_mix(&c,out,BLOCK);
        float expected=0.5f*(duck ? powf(10,-0.6f) : 1)+0.1f*powf(10,0.3f);
        assert(fabsf(out[2*BLOCK-1]-expected)<1e-6f && out[2*BLOCK-2]==out[2*BLOCK-1]);
        atomic_store(&c.state,CAP_STOP);
        for (int i=0; i<2*BLOCK; i++) out[i]=0.5f;
        monitor_mix(&c,out,BLOCK);
        assert(out[2*BLOCK-1]==0.5f);
    }
    puts("Selected channel and gain at threshold, centred monitor, -12 dB duck on/off and release passed");
}

static unsigned read32(const unsigned char *p) {
    return p[0]+256u*p[1]+65536u*p[2]+16777216u*p[3];
}

static void streamer(void) {
    static Jam j;
    assert(jam_begin(&j));
    float block[BLOCK*2];
    // Hold the consumer back 13 blocks past capacity on every wrap.
    for (int pass=0; pass<24; pass++) {
        for (int i=0; i<BLOCKS+13; i++) {
            for (int k=0; k<BLOCK*2; k++) block[k]=((i+pass+k)%512-256)/256.f;
            jam_push(&j,block,BLOCK);
        }
        assert(jam_drain(&j));
        if (!pass) {
            unsigned char h[80];
            FILE *f=fopen(j.temp,"rb");
            assert(f && fread(h,1,80,f)==80 && !memcmp(h,"RIFF",4));
            assert(read32(h+76)==2*RATE*4 && read32(h+4)==2*RATE*4+72);
            fclose(f);
        }
    }
    atomic_store(&j.enabled,0);
    assert(jam_end(&j) && access(j.temp,F_OK) && j.frames==24*BLOCKS*BLOCK && atomic_load(&j.drops)==24*13);
    unsigned char h[80];
    FILE *f=fopen(j.path,"rb");
    assert(f && fread(h,1,80,f)==80 && read32(h+76)==j.frames*4 && read32(h+4)==j.frames*4+72);
    for (int pass=0; pass<24; pass++) for (int i=0; i<BLOCKS; i++) for (int k=0; k<BLOCK*2; k++) {
        int lo=fgetc(f), hi=fgetc(f);
        assert(lo>=0 && hi>=0 && (int16_t)(lo+256*hi)==(int16_t)(((i+pass+k)%512-256)/256.f*32767));
    }
    assert(fgetc(f)==EOF);
    fclose(f);
    remove(j.path);
    assert(jam_begin(&j));
    j.frames=1ull<<30; // Sparse file exercises the 4 GiB boundary.
    atomic_store(&j.enabled,0);
    assert(jam_end(&j));
    f=fopen(j.path,"rb");
    assert(f && fread(h,1,80,f)==80 && !memcmp(h,"RF64",4) && !memcmp(h+12,"ds64",4) && read32(h+32)==1);
    fclose(f);
    remove(j.path);
    // A deterministic short write inside a stereo frame, without filling disk.
    struct rlimit old;
    assert(!getrlimit(RLIMIT_FSIZE,&old));
    assert(jam_begin(&j));
    struct rlimit cap={80+4*BLOCK+7,old.rlim_max};
    assert(signal(SIGXFSZ,SIG_IGN)!=SIG_ERR && !setrlimit(RLIMIT_FSIZE,&cap));
    jam_push(&j,block,BLOCK);
    jam_push(&j,block,BLOCK);
    assert(!jam_drain(&j) && atomic_load(&j.failed) && !atomic_load(&j.enabled));
    assert(!jam_end(&j) && !setrlimit(RLIMIT_FSIZE,&old));
    Sample partial={0};
    assert(sample_load(&partial,j.path) && partial.frames==BLOCK+1);
    free(partial.pcm);
    remove(j.path);
    puts("Partial stereo write recovered to last complete frame");
    puts("65.536 s streamed, 312 forced drops counted, every PCM sample, checkpoint, rename and sparse RF64 passed");
}

static void editing(void) {
    int16_t pcm[]={100,-100,200,-200,300,-300,400,-400,500,-500};
    Sample s={24000,2,5,pcm};
    SampleEdit edits[]={{.start=1,.end=4},{.end=5,.normalise=true},{.end=5,.reverse=true},
                        {.end=5,.fade_in=5},{.end=5,.fade_out=3},{.end=5,.db=6}};
    int want[][5]={{200,300,400},{6553,13106,19660,26213,32767},{500,400,300,200,100},
                   {0,50,150,300,500},{100,200,300,200,0},{199,399,598,798,997}};
    for (int i=0; i<6; i++) {
        Sample a=sample_process(&s,edits[i],NULL);
        assert(a.rate==24000 && a.channels==2 && a.frames==(i ? 5 : 3));
        for (int j=0; j<a.frames; j++) assert(a.pcm[2*j]==want[i][j] && a.pcm[2*j+1]==-want[i][j]);
        free(a.pcm);
    }
    int16_t peaks[16000]={0};
    peaks[3000]=700; peaks[8999]=-32768;
    Sample mono={32000,1,16000,peaks};
    int cuts[SLICES+1];
    for (int k=2; k<=16; k*=2) {
        assert(sample_detect(&mono,0,16000,k,0,cuts)==k);
        for (int i=0; i<=k; i++) assert(cuts[i]==i*16000/k);
    }
    assert(sample_detect(&mono,0,16000,16,50,cuts)==2 && cuts[1]==8999);
    assert(sample_detect(&mono,0,16000,16,90,cuts)==3 && cuts[1]==3000 && cuts[2]==8999);
    uint8_t wave[4];
    sample_wave(&mono,0,16000,wave,4);
    assert(wave[0]==5 && !wave[1] && wave[2]==255 && !wave[3]);
    Sample hot=sample_process(&mono,(SampleEdit){.end=16000,.db=12},NULL);
    assert(hot.pcm[8999]==-32768);
    free(hot.pcm);
    puts("Exact trim, normalise, reverse, stereo fades, dB gain, saturation, cuts and peak cache passed");

    Bank b={0};
    mkdir("bank",0755);
    remove("bank/voice A.WAV"); remove("bank/B.wav"); remove("bank/07.wav"); remove("bank/slots.cfg");
    song_init(&song);
    assert(sample_save(&mono,"bank/voice A.WAV") && sample_save(&s,"bank/07.wav"));
    assert(bank_load(&b,"bank",&song) && b.slot[2].frames==16000 && b.slot[7].frames==5);
    bank_free(&b);
    assert(sample_save(&s,"bank/B.wav") && bank_load(&b,"bank",&song));
    assert(b.slot[2].frames==16000 && b.slot[3].frames==5);
    bank_free(&b);
    puts("Numbered and arbitrary WAVs retain slots after adding earlier filename");
    song.instrument[0].param[TYPE]=SAMPLE;
    song.instrument[0].slices=(SliceMap){2,{0,3000000,(WAV_LIMIT-44)/2}};
    char error[128];
    static Song roundtrip;
    assert(song_save(&song,"slices.tfly") && song_load(&roundtrip,"slices.tfly",error,sizeof error));
    assert(!memcmp(&roundtrip,&song,sizeof song));
    int invalid[]={-1,0,(WAV_LIMIT-44)/2,(WAV_LIMIT-44)/2+1};
    for (unsigned i=0; i<sizeof invalid/sizeof *invalid; i++) {
        song.instrument[0].slices.frame[1]=invalid[i];
        assert(song_save(&song,"bad-slices.tfly") && !song_load(&roundtrip,"bad-slices.tfly",error,sizeof error));
        assert(roundtrip.instrument[0].slices.frame[1]==3000000);
    }
    puts("Large slice offsets, reversed, empty and out-of-range intervals checked");
}

int main(void) {
    assert(!chdir("build/record-fixture"));
    editing(); parser(); notes(); format(); sampling(); microphone(); ducking(); streamer();
    return 0;
}
