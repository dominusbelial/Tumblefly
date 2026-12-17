// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Engine e, ref;
static Song song;
static float audio[2*RATE], dry[2*RATE];

static void play(int bpm) {
    song_init(&song);
    song.bpm=bpm;
    song.chain[0][0]=song.order[0][0]=0;
    song.phrase[0][0][0]=make_step(48,0,76,NONE,0,0);
    engine_init(&e,&song,NULL);
    engine_play(&e,0,0,EMPTY);
}

static void bus(void) {
    float y[2];
    for (int bpm=40; bpm<=300; bpm+=65) for (int div=0; div<3; div++) {
        play(bpm);
        e.song.send[0][0]=100;
        e.song.bus[DELAY_TIME]=div;
        int tap=lround(RATE*60.0*(2+div)/(4*bpm));
        for (int i=0; i<=tap; i++,e.frame++) {
            e.stem[0][0]=i ? 0 : 0.5;
            bus_frame(&e,y);
            assert(y[1]==0);
            if (i==tap) assert(fabsf(y[0]-0.2f)<1e-6f);
            else if (i) assert(y[0]==0);
        }
    }
    play(120);
    e.song.send[0][1]=e.song.bus[ROOM_DECAY]=e.song.bus[ROOM_MIX]=100;
    double early=0, late=0;
    for (int i=0; i<30*RATE; i++,e.frame++) {
        e.stem[0][0]=i ? 0 : 0.5;
        bus_frame(&e,y);
        for (int j=0; j<2; j++) {
            assert(isfinite(y[j]) && fpclassify(y[j])!=FP_SUBNORMAL && fabsf(y[j])<1);
            if (i>0 && i<RATE) early+=y[j]*y[j];
            if (i>29*RATE) late+=y[j]*y[j];
        }
    }
    assert(early>0.001 && early<5 && late<1e-20);
    for (int i=0; i<4; i++) for (int j=0; j<2309; j++)
        assert(fpclassify(e.bus.room[i][j])!=FP_SUBNORMAL);
    e.stem[0][0]=500; e.stem[0][1]=-500;
    bus_frame(&e,y);
    assert(y[0]>0.99 && y[0]<1 && y[1]<-0.99 && y[1]>-1);
    play(120);
    e.song.lfo[0][SHAPE]=LFO_SQUARE;
    e.song.mod[0][DEST]=MOD_ROOM_SEND;
    e.song.mod[1][DEST]=MOD_FILTER;
    e.song.mod[1][TARGET]=3;
    e.song.mod[0][AMOUNT]=100;
    e.song.mod[1][AMOUNT]=-80;
    engine_render(&e,audio,4000);
    assert(e.bus.send[0][1]>0.99 && e.bus.lp<0.05f);
    // Throw must work with zero ordinary sends, then feed back at unity
    // while held. Check the actual low-passed second return.
    play(120);
    e.song.bus[DELAY_MIX]=100;
    e.song.bus[DELAY_TIME]=0;
    e.song.bus[TONE]=100;
    e.bus.active.flags=THROW;
    for (int i=0; i<=24300; i++) {
        e.stem[0][0]=i==300 ? 0.5f : 0;
        bus_frame(&e,y);
        if (i==12300) assert(y[0]==0.5f);
        if (i==24300) assert(fabsf(y[0]-0.485f)<1e-6f);
    }
    puts("15 delay taps, unity throw, 30s FDN decay, limiter knee and bus modulation passed");
}

static void stage(void) {
    for (int div=1; div<=4; div++) {
        play(137);
        engine_render(&e,audio,17);
        e.bus.live.repeat=div;
        int period=RATE*60>>(div-1);
        int first=(period+136)/137;
        if (div==4) first=(2*period+136)/137;
        engine_render(&e,audio,first-17);
        assert(!e.bus.repeat);
        engine_render(&e,audio,1);
        assert(e.bus.repeat==div && e.bus.pos==1);
        int at=first+1;
        for (int i=1; i<=4; i++) {
            int edge=((i+1+(div==4))*period+136)/137;
            engine_render(&e,audio,edge-at);
            assert(e.bus.pos>1);
            engine_render(&e,audio,1);
            assert(e.bus.pos==1 && abs(e.bus.length-period/137)<=1);
            at=edge+1;
        }
    }
    float peak=0;
    for (int kind=0; kind<7; kind++) {
        play(120);
        engine_init(&ref,&song,NULL);
        engine_play(&ref,0,0,EMPTY);
        Performance fx[]={{.repeat=3},{.flags=TAPE_STOP},{.flags=CRUSH},{.flags=THROW},
                          {.sweep=-90},{.sweep=90},{.mute=1}};
        float last=0;
        for (int i=0; i<3*RATE/2; i++) {
            if (i==100) e.bus.live=fx[kind];
            if (i==31000) e.bus.live=(Performance){0};
            engine_render(&e,audio,1);
            engine_render(&ref,dry,1);
            assert(e.frame==ref.frame && e.step==ref.step && e.tempo_clock==ref.tempo_clock);
            if (i==18000 && kind==1) assert(fabs(e.bus.lag-3000)<1);
            if (i==30500 && kind==1) assert(fabsf(audio[0])<1e-6f);
            if (i>45000 && kind!=3) assert(fabsf(audio[0]-dry[0])<2e-5f);
            if (i>5000) peak=fmaxf(peak,fabsf(audio[0]-last));
            last=audio[0];
        }
    }
    assert(peak<0.05f);
    printf("repeat grid at 137 BPM, brake pitch/resync, seven moves peak delta %.6f passed\n",peak);
}

static void capture(void) {
    play(137);
    e.writing=true;
    int16_t *pcm=malloc(2*4*MAX_BEAT*2*sizeof *pcm);
    assert(pcm);
    tape_arm(&e,pcm,2);
    int frames=(2*RATE*240+136)/137;
    for (int i=0; i<frames; i++) {
        if (i==50) e.bus.live=(Performance){4,CRUSH|THROW,-34,0,1};
        if (i==18000) e.bus.live=(Performance){0};
        engine_render(&e,audio,1);
        if (i<frames-1) assert(!e.tape.done);
    }
    assert(e.tape.done && e.tape.frames==frames && e.pass_ready);
    assert(e.pass.count==3 && e.pass.move[1].step==1);
    Sample s={RATE,2,frames,pcm}, read={0};
    remove("build/tape.wav");
    assert(sample_save(&s,"build/tape.wav") && !sample_save(&s,"build/tape.wav"));
    assert(sample_load(&read,"build/tape.wav") && read.frames==frames && read.channels==2);
    assert(!memcmp(pcm,read.pcm,frames*4));
    assert(song_save(&e.song,"build/pass.tfly"));
    char error[128];
    assert(song_load(&song,"build/pass.tfly",error,sizeof error));
    engine_init(&ref,&song,NULL);
    engine_play(&ref,0,0,EMPTY);
    for (int i=0; i<frames; i+=317) {
        int n=frames-i<317 ? frames-i : 317;
        engine_render(&ref,audio,n);
        for (int j=0; j<2*n; j++) assert((int16_t)(audio[j]*32767)==pcm[2*i+j]);
    }
    free(read.pcm);
    free(pcm);
    play(120);
    engine_render(&e,audio,99);
    pcm=malloc(4*MAX_BEAT*4);
    assert(pcm);
    tape_arm(&e,pcm,1);
    for (int i=0; i<2; i++) engine_render(&e,audio,RATE);
    assert(e.tape.frames==99);
    e.song.phrase[0][8][0]=make_step(EMPTY,0,100,TEMPO,150,0);
    engine_render(&e,audio,RATE);
    engine_render(&e,audio,RATE);
    assert(e.tape.done && e.tape.frames==86400);
    free(pcm);
    engine_stop(&e);
    note_on(&e,0,60,0,80);
    engine_render(&e,audio,500);
    assert(fabsf(audio[998])>0.01f);
    puts("next-bar arm, tempo change and audition after stop passed");
    puts("two-bar tape, WAV readback, recorded pass vs 317-frame replay across wrap passed");
}

static unsigned word(const unsigned char *p) {
    return p[0]+256u*p[1]+65536u*p[2]+16777216u*p[3];
}

static void check(const char *path, unsigned frames, unsigned rate, int bits, bool fade) {
    FILE *f=fopen(path,"rb");
    unsigned char h[44];
    assert(f && fread(h,1,sizeof h,f)==sizeof h);
    assert(!memcmp(h,"RIFF",4) && word(h+24)==rate && h[34]==bits && h[22]==2);
    assert(word(h+40)==frames*(bits/4));
    assert(!fseek(f,0,SEEK_END) && ftell(f)==44+word(h+40));
    if (fade) {
        assert(!fseek(f,-bits/4,SEEK_END));
        for (int i=0; i<bits/4; i++) assert(!fgetc(f));
    }
    fclose(f);
}

static void exports(void) {
    play(120);
    Plan plan;
    Song *s=&e.song;
    s->chain[0][2]=0;
    s->order[2][0]=1;
    assert(export_plan(s,0,&plan) && plan.bars==5 && plan.frames==10*RATE);
    s->output[LENGTH_MODE]=BY_BARS;
    s->output[BARS]=2;
    s->phrase[0][8][0]=make_step(EMPTY,0,0,TEMPO,150,0);
    assert(export_plan(s,0,&plan) && plan.frames==163200);
    assert(export_wav(&e,"build/bars.wav",&plan,NULL,NULL));
    check("build/bars.wav",163200,RATE,16,false);
    s->output[LENGTH_MODE]=BY_TIME;
    s->output[STEMS]=1;
    for (int i=1; i<TRACKS; i++) {
        s->order[0][i]=i;
        s->chain[i][0]=i;
        s->phrase[i][0][0]=make_step(48+3*i,0,45,NONE,0,0);
    }
    assert(export_plan(s,1.23456,&plan) && plan.frames==59259);
    assert(export_wav(&e,"build/mix.wav",&plan,NULL,NULL));
    Sample master={0};
    Bank stem={0};
    assert(sample_load(&master,"build/mix.wav") && master.frames==59259);
    for (int t=0; t<TRACKS; t++) {
        char path[64];
        snprintf(path,sizeof path,"build/mix-T%d.wav",t+1);
        assert(sample_load(&stem.slot[t],path) && stem.slot[t].frames==master.frames);
    }
    engine_init(&ref,s,NULL);
    engine_play(&ref,0,0,EMPTY);
    int max=0;
    bool heard[TRACKS]={0};
    for (int i=0; i<master.frames; i++) {
        float out[2];
        engine_render(&ref,out,1);
        for (int c=0; c<2; c++) {
            int j=2*i+c, d=master.pcm[j];
            float sum=0;
            assert(master.pcm[j]==(int)(out[c]*32767));
            for (int t=0; t<TRACKS; t++) {
                int pcm=stem.slot[t].pcm[j];
                assert(pcm==(int)(ref.stem[t][c]*32767));
                heard[t]|=pcm!=0;
                sum+=ref.stem[t][c];
                d-=pcm;
            }
            assert(fabsf(sum-out[c])<1e-6f);
            if (abs(d)>max) max=abs(d);
        }
    }
    for (int t=0; t<TRACKS; t++) assert(heard[t]);
    // Each independently truncated dry channel contributes less than one LSB.
    assert(max<=TRACKS);
    bank_free(&stem);
    free(master.pcm);
    master=(Sample){0};
    s->output[LENGTH_MODE]=SCORE;
    s->send[0][1]=80;
    s->output[BPM_MIN]=s->output[BPM_MAX]=120;
    assert(export_plan(s,3.25,&plan) && plan.frames==156000 && plan.music==96000);
    assert(export_wav(&e,"build/tail.wav",&plan,NULL,NULL));
    assert(sample_load(&master,"build/tail.wav"));
    int ringing=0;
    for (int i=2*120000; i<2*130000; i++) ringing+=abs(master.pcm[i]);
    assert(ringing && !master.pcm[2*master.frames-1]);
    free(master.pcm);
    master=(Sample){0};
    s->output[BPM_MIN]=100; s->output[BPM_MAX]=125;
    s->output[BIT_DEPTH]=s->output[SAMPLE_RATE]=1;
    assert(export_plan(s,157.4,&plan) && plan.frames==6941340 && plan.bpm>=100 && plan.bpm<=125);
    assert(export_plan(s,3.45678,&plan) && plan.frames==152444 && plan.music>0 && plan.bars>0);
    assert(export_wav(&e,"build/score.wav",&plan,NULL,NULL));
    check("build/score.wav",152444,44100,24,true);
    check("build/score-T8.wav",152444,44100,24,true);
    assert(!e.playing && e.bpm==plan.bpm);
    s->enabled=0x84;
    const char *paths[]={"build/sparse-T1.wav","build/sparse-T2.wav","build/sparse-T3.wav",
        "build/sparse-T4.wav","build/sparse-T5.wav","build/sparse-T6.wav","build/sparse-T7.wav","build/sparse-T8.wav"};
    for (int t=0; t<TRACKS; t++) remove(paths[t]);
    assert(export_wav(&e,"build/sparse.wav",&plan,NULL,NULL));
    check("build/sparse.wav",152444,44100,24,true);
    for (int t=0; t<TRACKS; t++) {
        if (track_enabled(s,t)) check(paths[t],152444,44100,24,true);
        else assert(!fopen(paths[t],"rb"));
    }
    puts("Sparse export kept only T3 and T8 stems");
    assert(!export_plan(s,21600,&plan));
    printf("whole order, variable tempo bars, seconds, dry sum %d LSB, score length/fade 24/44100 passed\n",max);
}

static void render_sizes(void) {
    play(240);
    for (int t=0; t<TRACKS; t++) {
        int *p=song.source[t].param;
        p[SOURCE_TYPE]=t%2 ? BUTTERFLY : TUMBLER;
        p[TWIN]=p[BASS]=1;
        p[N_BALLS]=12;
        p[THRESHOLD]=0;
        p[GRAVITY]=2500;
        p[SPEED]=30;
    }
    song.instrument[0].param[TYPE]=FM;
    song.instrument[0].param[RATIO]=16;
    song.instrument[0].param[INDEX]=100;
    song.instrument[0].param[RELEASE]=3000;
    engine_init(&e,&song,NULL);
    engine_init(&ref,&song,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_play(&ref,0,0,EMPTY);
    for (int block=0; block<384; block++) {
        engine_render(&e,audio,256);
        for (int i=0; i<256; i++) engine_render(&ref,dry+2*i,1);
        assert(!memcmp(audio,dry,512*sizeof(float)));
    }
    assert(e.serial>VOICE_BUDGET && e.serial==ref.serial);
    puts("Eight generators at maximum FM ratio/depth, 1 vs 256 frames bit-identical passed");
}

// Compare the cached path with ordinary synthesis under re-use, eviction,
// controller changes and release, including partial checkpoint intervals.
static void reuse(void) {
    song_init(&song);
    song.instrument[0].param[TYPE]=FM;
    song.instrument[1].param[TYPE]=WAVETABLE;
    song.instrument[2].param[TYPE]=SINE;
    engine_init(&e,&song,NULL);
    engine_init(&ref,&song,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_play(&ref,0,0,EMPTY);
    for (int i=0; i<340; i++) {
        if (i<4 || (i>=80 && i<120)) {
            int note=i<4 ? 60 : i;
            for (int t=0; t<3; t++) {
                note_on(&e,t,note,t,50+i%50);
                note_on(&ref,t,note,t,50+i%50);
            }
        }
        if (i==10 || i==11 || i==18) {
            MidiEvent m={i==18 ? MIDI_BEND : MIDI_ON,0,60,i==18 ? 4096 : 85};
            live_event(&e,m,3,0,60);
            live_event(&ref,m,3,0,60);
        }
        if (i==19) {
            e.song.mod[0][DEST]=MOD_CUTOFF;
            e.song.mod[0][AMOUNT]=100;
            e.song.mod[1][TARGET]=1;
            e.song.mod[1][DEST]=MOD_POSITION;
            e.song.mod[1][AMOUNT]=70;
            ref.song=e.song;
        }
        if (i==300) for (int t=0; t<3; t++) { note_off(&e,t); note_off(&ref,t); }
        for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) ref.voice[t][k].cache=0;
        for (int k=0; k<ref.live_count; k++) ref.live[k].voice.cache=0;
        engine_render(&e,audio,317);
        engine_render(&ref,dry,317);
        assert(!memcmp(audio,dry,634*sizeof(float)));
    }
    puts("Wave reuse vs uncached, edits, bend, eviction, long notes and tails passed");
}

static void idle(void) {
    song_init(&song);
    song.send[0][0]=song.send[0][1]=80;
    song.bus[FEEDBACK]=0;
    song.instrument[0].param[RELEASE]=20;
    engine_init(&e,&song,NULL);
    engine_render(&e,audio,256);
    assert(!e.bus.frames);
    note_on(&e,0,60,0,80);
    engine_render(&e,audio,256);
    assert(e.bus.echo_left && e.bus.room_left);
    note_off(&e,0);
    engine_render(&e,audio,RATE);
    assert(fabsf(audio[36000])+fabsf(audio[36001])>0.0001f);
    for (int i=0; i<12; i++) engine_render(&e,audio,RATE);
    unsigned before=e.bus.frames;
    memset(audio,1,sizeof audio);
    engine_render(&e,audio,RATE);
    assert(before==e.bus.frames);
    for (int i=0; i<2*RATE; i++) assert(!audio[i]);
    live_event(&e,(MidiEvent){MIDI_ON,0,61,96},0,0,61);
    engine_render(&e,audio,256);
    assert(audio[500]);
    engine_stop(&e);
    engine_render(&e,audio,256);
    assert(!e.bus.frames && !audio[500]);
    puts("Stopped silence, preview delay/room tails, MIDI wake and stop passed");
}

static void owner(void) {
    Bank bank={0};
    char error[96];
    assert(song_load(&song,"tests/fixtures/owner-4tools.tfly",error,sizeof error));
    assert(sample_load(&bank.slot[0],"app/samples/00.wav"));
    engine_init(&e,&song,&bank);
    engine_init(&ref,&song,&bank);
    engine_play(&e,0,0,EMPTY);
    engine_play(&ref,0,0,EMPTY);
    uint32_t hash=2166136261u;
    for (int i=0; i<20*RATE/256; i++) {
        engine_render(&e,audio,256);
        engine_render(&ref,dry,107);
        engine_render(&ref,dry+214,149);
        assert(!memcmp(audio,dry,512*sizeof(float)));
        for (int j=0; j<512; j++) hash=(hash^(uint16_t)(int16_t)(audio[j]*32767))*16777619u;
    }
    printf("Owner 20s PCM %08x, 256 vs 107+149 frames identical\n",hash);
    assert(hash==0x8f244947u || hash==0xf3e693f8u); // Host and Bullseye libm baselines.
    bank_free(&bank);
}

static void format(void) {
    const char *path="build/version.tfly";
    FILE *f=fopen(path,"w");
    char error[128];
    assert(f);
    fputs("BRICKSYNTH 2\nmix 120 80 80 80 80\nkey 50 3 99\norder 0 2 1\nchain 1 15 0\nlane 0 1 2 60 2 70 7 9\nend\n",f);
    fclose(f);
    assert(song_load(&song,path,error,sizeof error) && song.phrase[0][1][2].note==60);
    assert(song.enabled==4);
    for (int t=4; t<TRACKS; t++)
        assert(song.order[0][t]==EMPTY && !song.source[t].param[SOURCE_TYPE]);
    assert(!song.send[0][0] && !song.automation.count && !song.bus[FILTER]);
    const char *bad[]={"bus 1 50 120 0 0 0 0","bus 1 0","send 4 90 80","send 1 -1 0",
        "move 65536 0 0 0 0 0","move 2 5 0 0 0 0","move 1 1 8 0 0 0","move 0 0 0 0 16 0",
        "move 1 1 1 1 1 1\nmove 0 0 0 0 0 0","export 3 8 100 1 1 1 130 120",
        "export 4 8 100 1 1 1 110 120","mod 1 0 0 20 10","key 50 2 20001"};
    for (size_t i=0; i<=sizeof bad/sizeof *bad; i++) {
        f=fopen(path,"w");
        assert(f);
        fputs("BRICKSYNTH 3\nmix 120 80 80 80 80\nkey 50 0 1\n",f);
        if (i<sizeof bad/sizeof *bad) fprintf(f,"%s\n",bad[i]);
        else for (int j=0; j<=MOVES; j++) fprintf(f,"move %d 0 0 0 0 0\n",j);
        fputs("end\n",f);
        fclose(f);
        assert(!song_load(&song,path,error,sizeof error) && strstr(error,"line") && song.seed==99);
    }
    puts("v2 migration and transactional malformed v3 including move capacity passed");
}

int main(void) {
    bus();
    stage();
    capture();
    exports();
    render_sizes();
    reuse();
    idle();
    owner();
    format();
}
