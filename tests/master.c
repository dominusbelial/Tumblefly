// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <unistd.h>
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static Engine e, old, ref, spare;
static Song s, loaded;

static void echoes(void) {
    const int bpm[]={40,77,120,137,299,300};
    const double beats[]={0.5,0.75,1,0.25,1./6,1./3,2./3};
    float y[2];
    song_init(&s);
    s.enabled=1;
    s.send[0][0]=100;
    s.bus[DELAY_MIX]=100;
    for (int j=0; j<6; j++) for (int i=0; i<8; i++) {
        s.bpm=bpm[j];
        s.bus[DELAY_TIME]=i<3 ? i : 0;
        s.fx[DELAY_MODE]=i<3 ? BUS_TIME : i-2;
        s.fx[FREE_MS]=j==0 ? 1 : j==1 ? 1500 : 271;
        int tap=i==7 ? 48*s.fx[FREE_MS] : lround(RATE*60.*beats[i]/s.bpm);
        engine_init(&e,&s,NULL);
        for (int k=0; k<=tap; k++) {
            e.stem[0][0]=k ? 0 : 0.4f;
            bus_frame(&e,y);
            assert(!y[1] && y[0]==(!k || k==tap ? 0.4f : 0));
        }
    }
    s.fx[PING_PONG]=1;
    s.fx[DELAY_MODE]=D8T;
    s.bus[TONE]=100;
    s.bus[FEEDBACK]=80;
    engine_init(&e,&s,NULL);
    int tap=RATE*20/s.bpm;
    for (int k=0; k<=6*tap; k++) {
        e.stem[0][0]=e.stem[0][1]=k ? 0 : 0.5f;
        bus_frame(&e,y);
        if (k && !(k%tap)) {
            int side=(k/tap-1)%2;
            assert(y[side]>0.1f && !y[!side]);
        }
    }
    puts("48 exact first echoes including 1 and 1500 ms, six alternating returns passed");
}

static void hall(void) {
    song_init(&s);
    s.enabled=1;
    s.fx[REVERB]=HALL;
    s.bus[ROOM_MIX]=s.send[0][1]=100;
    for (int pass=0; pass<4; pass++) {
        s.fx[HALL_SIZE]=pass==3 ? 0 : 100;
        s.fx[PRE_DELAY]=pass ? 200 : 0;
        s.fx[HALL_DAMP]=pass==2 ? 100 : 0;
        s.bus[ROOM_DECAY]=pass==3 ? 0 : 100;
        engine_init(&e,&s,NULL);
        double energy=0, stereo=0, late=0, diff=0;
        int first=0;
        float y[2], last=0;
        int seconds=pass==3 ? 4 : 12;
        for (int i=0; i<seconds*RATE; i++) {
            e.stem[0][0]=i ? 0 : 0.5f;
            bus_frame(&e,y);
            if (!i) continue;
            if (!first && (y[0] || y[1])) first=i;
            for (int c=0; c<2; c++) {
                assert(isfinite(y[c]) && fpclassify(y[c])!=FP_SUBNORMAL);
                energy+=y[c]*y[c];
                if (i>(seconds-1)*RATE && fabsf(y[c])>late) late=fabsf(y[c]);
            }
            stereo+=fabsf(y[0]-y[1]);
            diff+=fabsf(y[0]-last);
            last=y[0];
        }
        assert(energy>1e-5 && energy<2 && stereo>0.01 && late<0.00003162);
        assert(first==(pass==3 ? 357 : 1429)+48*s.fx[PRE_DELAY]);
        if (pass==2) assert(diff<10);
        if (pass==3) assert(!e.bus.room_left);
        Hall *h=&e.bus.master.hall;
        for (int i=0; i<8; i++) for (int k=0; k<HALL_RING; k++)
            assert(isfinite(h->line[i][k]) && fpclassify(h->line[i][k])!=FP_SUBNORMAL);
        printf("Hall %d first %d, wet energy %.6g, last second peak %.6g, variation %.4g\n",pass,first,energy,late,diff);
    }
}

static void edits(void) {
    song_init(&s);
    s.enabled=1;
    s.bus[ROOM_MIX]=s.send[0][1]=100;
    s.fx[REVERB]=HALL;
    s.fx[PRE_DELAY]=0;
    engine_init(&e,&s,NULL);
    float y[2];
    for (int i=0; i<RATE; i++) {
        e.stem[0][0]=0.2f*sinf(i*0.071f);
        bus_frame(&e,y);
    }
    float last=y[0]-e.stem[0][0];
    assert(fabsf(last)>0.001f);
    e.song.fx[REVERB]=ROOM;
    e.stem[0][0]=0;
    bus_frame(&e,y);
    assert(fabsf(y[0]-last*255/256)<1e-6f);
    for (int i=1; i<256; i++) bus_frame(&e,y);
    assert(!y[0] && !y[1]);
    e.song.fx[REVERB]=HALL;
    for (int i=0; i<2*HALL_RING; i++) {
        bus_frame(&e,y);
        assert(!y[0] && !y[1]);
    }
    // A stopped preview must release its gain before quiet blocks can skip DSP.
    engine_stop(&e);
    e.song.send[0][1]=0;
    e.song.fx[LIMITER]=1;
    e.stem[0][0]=2;
    bus_frame(&e,y);
    assert(e.bus.master.reduction>0.5f);
    float block[512];
    for (int i=0; i<800; i++) engine_render(&e,block,256);
    assert(!e.bus.master.reduction);
    unsigned frame=e.bus.frames;
    engine_render(&e,block,256);
    assert(frame==e.bus.frames);
    puts("Live tank change, no stale Hall tail and stopped limiter recovery passed");
}

static void duck(void) {
    song_init(&s);
    s.enabled=7;
    s.fx[DUCK_KEY]=3;
    s.fx[DUCK_ATTACK]=10;
    s.fx[DUCK_RELEASE]=100;
    s.fx[DUCK_MASK]=5;
    s.fx[DUCK_AMOUNT]=80;
    engine_init(&e,&s,NULL);
    float y[2], prev=1;
    for (int i=0; i<6000; i++) {
        e.stem[0][0]=e.stem[1][0]=0.2f;
        e.stem[2][1]=i ? 0 : -0.3f;
        bus_frame(&e,y);
        float gain=e.stem[0][0]/0.2f;
        assert(e.stem[1][0]==0.2f && y[1]==(i ? 0 : -0.3f));
        assert(i<=480 ? gain<=prev : gain>=prev);
        if (!i) assert(gain>0.99 && gain<1);
        if (i==480) assert(gain>0.2 && gain<0.21);
        if (i==5280) assert(gain>0.99 && gain<1);
        prev=gain;
    }
    s.fx[DUCK_KEY]=PULSE_KEY;
    s.fx[DUCK_ATTACK]=0;
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    for (int i=0; i<2*RATE; i++) {
        engine_render(&e,y,1);
        assert(!y[0] && !y[1]);
        if (!(i%24000)) assert(e.bus.master.depth==1);
        if (i%24000==23999) assert(e.bus.master.depth<1e-6f);
    }
    puts("Right-channel key, attack, depth, release, opt-in, key exemption and four silent pulses passed");
}

static void dynamics(void) {
    float y[2];
    song_init(&s);
    s.enabled=1;
    s.fx[GLUE]=100;
    engine_init(&e,&s,NULL);
    for (int i=0; i<RATE; i++) {
        e.stem[0][0]=0.64f; e.stem[0][1]=-0.32f;
        bus_frame(&e,y);
        assert(y[0]==-2*y[1]);
        if (!i) assert(y[0]>0.63f);
    }
    assert(fabsf(y[0]-0.4f)<0.001f);
    e.song.fx[GLUE]=0;
    e.song.fx[WARMTH]=100;
    bus_frame(&e,y);
    assert(y[0]>0.46f && y[0]<0.49f && y[1]<-0.28f);
    for (int band=0; band<3; band++) {
        int hz[]={40,800,12000};
        s.fx[GLUE]=0;
        for (int i=0; i<3; i++) s.fx[EQ_LOW+i]=i==band ? 6 : 0;
        engine_init(&e,&s,NULL);
        double energy=0;
        for (int i=0; i<RATE; i++) {
            e.stem[0][0]=0.1f*sinf(i*6.2831853f*hz[band]/RATE);
            bus_frame(&e,y);
            energy+=y[0]*y[0];
        }
        assert(energy>600 && energy<1050);
    }
    song_init(&s);
    s.fx[LIMITER]=1;
    s.instrument[0].param[GAIN]=s.instrument[0].param[SUSTAIN]=100;
    for (int t=0; t<TRACKS; t++) {
        s.order[0][t]=s.chain[0][0]=0;
        for (int k=0; k<VOICE_BUDGET/TRACKS; k++)
            s.phrase[0][0][k]=make_step(60,0,100,NONE,0,0);
    }
    engine_init(&e,&s,NULL);
    engine_play(&e,0,0,EMPTY);
    float out[512], max=0;
    for (int i=0; i<RATE; i+=256) {
        engine_render(&e,out,256);
        for (int k=0; k<512; k++) {
            assert(fabsf(out[k])<=LIMIT_CEILING);
            if (fabsf(out[k])>max) max=fabsf(out[k]);
        }
    }
    assert(max>0.949f && e.serial==32 && e.bus.master.reduction>0.8f);
    int voices=0;
    for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) voices+=!!e.voice[t][k].stage;
    assert(voices==32);
    Plan p={.frames=44100,.rate=44100,.bits=16};
    assert(export_wav(&e,"build/limited.wav",&p,NULL,NULL));
    Sample mix={0};
    assert(sample_load(&mix,"build/limited.wav"));
    for (int i=0; i<2*mix.frames; i++) assert(abs(mix.pcm[i])<=32767*LIMIT_CEILING);
    free(mix.pcm);
    printf("Linked glue, warmth, three EQ bands and %d voices, peak %.6f including 44.1 kHz ceiling passed\n",voices,max);
}

static void arrangement(void) {
    song_init(&s);
    s.enabled=3;
    s.order[0][0]=s.order[0][1]=s.chain[0][0]=0;
    s.phrase[0][0][0]=make_step(57,0,90,NONE,0,0);
    s.instrument[0].param[SUSTAIN]=95;
    s.send[0][0]=s.send[1][1]=80;
    assert(scene_add(&s,0)==0);
    s.arrangement.scene[0].bars=1;
    s.arrangement.scene[0].transition=SCENE_FADE;
    s.send[1][0]=60;
    assert(scene_add(&s,0)==1);
    SongScene *c=&s.arrangement.scene[1];
    c->bars=2; c->ramp=1; c->state.bpm=180; c->transpose=5;
    int *f=s.fx;
    f[DELAY_MODE]=D4T; f[PING_PONG]=1; f[REVERB]=HALL;
    f[DUCK_KEY]=1; f[DUCK_MASK]=2; f[DUCK_AMOUNT]=60;
    f[GLUE]=60; f[LIMITER]=1; f[WARMTH]=40; f[EQ_MID]=-4;
    assert(song_save(&s,"build/master.tfly"));
    char err[96];
    assert(song_load(&loaded,"build/master.tfly",err,sizeof err));
    assert(!memcmp(&loaded,&s,sizeof s));
    engine_init(&e,&s,NULL); engine_init(&old,&s,NULL); e.outgoing=&old;
    engine_init(&ref,&s,NULL); engine_init(&spare,&s,NULL); ref.outgoing=&spare;
    engine_play(&e,0,0,EMPTY); engine_play(&ref,0,0,EMPTY);
    int fades=0;
    for (int i=0; i<192000; i+=256) {
        float x[512],y[512];
        int before=e.bus.master.hall.write;
        engine_render(&e,x,256);
        for (int k=0; k<256; k++) engine_render(&ref,y+2*k,1);
        assert(!memcmp(x,y,sizeof x) && e.bus.frames==(unsigned)i+256 && !old.bus.frames);
        if (e.fade_units) {
            assert(e.bus.master.hall.write==((before+256)&(HALL_RING-1)));
            assert(labs(e.bus.tap-lround(RATE*40./e.bpm))<160);
            fades++;
        }
    }
    assert(fades>200 && e.bpm==180 && e.bus.tap==10667);
    Plan p={.frames=192000,.rate=RATE,.bits=16,.stems=true};
    assert(export_wav(&e,"build/master.wav",&p,NULL,NULL));
    memcpy(s.fx,default_fx,sizeof s.fx);
    engine_init(&ref,&s,NULL);
    assert(export_wav(&ref,"build/dry.wav",&p,NULL,NULL));
    Sample a={0}, b={0};
    const char *path[]={"build/master.wav","build/master-T1.wav","build/master-T2.wav"};
    const char *dry[]={"build/dry.wav","build/dry-T1.wav","build/dry-T2.wav"};
    for (int i=0; i<3; i++) {
        assert(sample_load(&a,path[i]) && sample_load(&b,dry[i]));
        assert(a.frames==b.frames);
        long long sum=0, base=0;
        for (int j=0; j<2*a.frames; j++) {
            sum+=abs(a.pcm[j]); base+=abs(b.pcm[j]);
            if (i==1) assert(a.pcm[j]==b.pcm[j]);
            if (i==2) assert(abs(a.pcm[j])<=abs(b.pcm[j])+1);
        }
        if (i==2) assert(sum<base*0.9);
        if (!i) assert(sum!=base);
    }
    free(a.pcm); free(b.pcm);
    puts("Shared FX on FADE, 120-180 BPM, single-frame vs block, unchanged key and ducked stem passed");
}

static void compressor(void) {
    float y[2];
    song_init(&s);
    s.enabled=1;
    s.fx[COMP_ON]=1;
    s.fx[COMP_ATTACK]=5;
    s.fx[COMP_RELEASE]=75;
    const float level[]={0.05f,0.25f,0.4f,0.7f,1};
    for (int r=0; r<3; r++) for (int j=0; j<5; j++) {
        s.fx[COMP_RATIO]=r;
        engine_init(&e,&s,NULL);
        double x=level[j], threshold=pow(10,-12./20);
        double gain=x>threshold ? pow(threshold/x,1-1./(2<<r)) : 1;
        for (int i=1; i<=4800; i++) {
            e.stem[0][0]=-x/2;
            e.stem[0][1]=x;
            bus_frame(&e,y);
            if (i==240) assert(fabs(e.bus.master.comp.reduction-(1-gain)*(1-exp(-1)))<1e-5);
        }
        assert(y[0]==-y[1]/2 && fabs(y[1]-gain*x)<1e-5);
        for (int i=1; i<=3600; i++) {
            e.stem[0][0]=e.stem[0][1]=0;
            bus_frame(&e,y);
            assert(!y[0] && !y[1]);
        }
        assert(fabs(e.bus.master.comp.reduction-(1-gain)*exp(-1))<3e-5);
    }
    for (int i=0; i<120000; i++) {
        bus_frame(&e,y);
        assert(!y[0] && !y[1] && fpclassify(e.bus.master.comp.reduction)!=FP_SUBNORMAL);
    }
    assert(!e.bus.master.comp.reduction);
    s.fx[COMP_MAKEUP]=6;
    engine_init(&e,&s,NULL);
    e.stem[0][0]=.1f;
    bus_frame(&e,y);
    assert(fabs(y[0]-.1*pow(10,.3))<1e-6);
    e.song.fx[COMP_AUTO]=1;
    float last=y[0];
    for (int i=0; i<319; i++) {
        bus_frame(&e,y);
        assert(fabsf(y[0]-last)<.001f);
        last=y[0];
    }
    assert(fabs(y[0]-.1*pow(10,5.25/20))<1e-6);
    e.song.fx[COMP_ON]=0;
    for (int i=0; i<256; i++) {
        bus_frame(&e,y);
        assert(fabsf(y[0]-last)<.001f);
        last=y[0];
    }
    assert(y[0]==.1f);
    puts("Compressor curves, stereo link, attack, release, silence, manual / auto makeup and bypass passed");
}

static void pump(void) {
    float y[2];
    song_init(&s);
    s.enabled=15;
    int *f=s.fx;
    f[PUMP_ON]=1; f[PUMP_KEY]=3; f[PUMP_MASK]=7; f[PUMP_DEPTH]=80;
    int bpm[]={40,93,120,177,300};
    for (int j=0; j<5; j++) for (int k=0; k<=PUMP_2; k++) {
        s.bpm=bpm[j];
        f[PUMP_TIME]=k;
        f[PUMP_CURVE]=j%3;
        engine_init(&e,&s,NULL);
        double duration=k ? (double)(STEP_UNITS<<(k-1))/s.bpm : RATE*.25;
        for (int i=-1; i<=ceil(duration); i++) {
            if (!i) note_on(&e,2,60,0,100);
            for (int t=0; t<4; t++) e.stem[t][0]=.1f;
            bus_frame(&e,y);
            double d=i<0 ? 0 : fmax(0,1-i/duration);
            if (j%3==PUMP_FAST) d*=d;
            if (j%3==PUMP_SLOW) d*=2-d;
            assert(fabs(e.stem[0][0]-.1*(1-.8*d))<1e-6);
            assert(e.stem[0][0]==e.stem[1][0] && e.stem[2][0]==.1f && e.stem[3][0]==.1f);
        }
    }
    f[PUMP_MODE]=PUMP_AUDIO;
    engine_init(&e,&s,NULL);
    e.stem[2][1]=-.25f; e.stem[1][1]=.25f;
    bus_frame(&e,y);
    assert(e.stem[2][1]==-.25f && fabsf(e.stem[1][1]-.05f)<1e-6f);
    s.midi[2].mode=OUT_MIDI;
    s.bpm=120;
    s.chain[0][0]=s.order[0][2]=0;
    s.phrase[0][1][0]=make_step(60,0,100,NONE,0,0);
    s.rule[0][1][0].hits=2;
    f[PUMP_TIME]=PUMP_16;
    for (int audio=0; audio<=1; audio++) {
        f[PUMP_MODE]=audio;
        engine_init(&e,&s,NULL);
        engine_play(&e,0,0,EMPTY);
        float block[512];
        for (int i=0; i<6000; i+=250) engine_render(&e,block,250);
        assert(!e.bus.master.pump);
        for (int i=0; i<=9000; i++) {
            engine_render(&e,y,1);
            assert(!y[0] && !y[1]);
            int age=i<3000 ? i : i-3000;
            assert(fabs(e.bus.master.pump-(audio ? 0 : fmax(0,1-(age+1)/6000.)))<1e-8);
        }
    }
    puts("Pump depth, three curves, release at five tempos, audio key and MIDI-only ratchets passed");
}

// Only the outgoing scene still has a trigger track. Its second hit
// falls between incoming span boundaries during a tempo ramp.
static void pump_fade(void) {
    song_init(&s);
    s.bpm=120;
    s.enabled=3;
    s.order[0][0]=s.chain[0][0]=0;
    s.order[0][1]=s.chain[1][0]=1;
    s.phrase[0][1][0]=make_step(48,0,90,NONE,0,0);
    s.phrase[1][0][0]=make_step(60,0,100,NONE,0,0);
    s.instrument[0].param[SUSTAIN]=100;
    s.fx[PUMP_ON]=s.fx[PUMP_KEY]=s.fx[COMP_ON]=1;
    s.fx[PUMP_DEPTH]=100;
    s.fx[PUMP_MASK]=2;
    assert(scene_add(&s,0)==0);
    s.arrangement.scene[0].bars=1;
    s.arrangement.scene[0].transition=SCENE_FADE;
    s.enabled=2;
    s.bpm=180;
    assert(scene_add(&s,0)==1);
    s.arrangement.scene[1].ramp=1;
    for (int mode=0; mode<=1; mode++) {
        s.fx[PUMP_MODE]=mode;
        engine_init(&e,&s,NULL); engine_init(&old,&s,NULL); e.outgoing=&old;
        engine_init(&ref,&s,NULL); engine_init(&spare,&s,NULL); ref.outgoing=&spare;
        engine_play(&e,0,0,EMPTY); engine_play(&ref,0,0,EMPTY);
        bool hit=false;
        for (int i=0; i<108000; i+=253) {
            float x[506], y[506];
            engine_render(&e,x,253);
            for (int j=0; j<253; j++) {
                engine_render(&ref,y+2*j,1);
                if (i+j==102000 && !mode) {
                    assert(ref.bus.master.pump>.99 && !ref.stem[1][0] && !ref.stem[1][1]);
                }
            }
            assert(!memcmp(x,y,sizeof x));
            if (e.fade_units && e.bus.master.pump>.1) hit=true;
        }
        assert(hit);
    }
    puts("Outgoing Note and Audio pump during tempo ramp, 253 vs single frames passed");
}

static void recordings(void) {
    static Queue q;
    static int16_t tape[2*RATE*2];
    song_init(&s);
    s.enabled=3;
    s.bpm=120;
    s.chain[0][0]=s.order[0][0]=s.order[0][1]=0;
    for (int i=0; i<STEPS; i+=4) s.phrase[0][i][0]=make_step(57,0,95,NONE,0,0);
    s.instrument[0].param[SUSTAIN]=100;
    s.fx[PUMP_KEY]=1; s.fx[PUMP_MASK]=3; s.fx[PUMP_DEPTH]=90;
    s.fx[COMP_AMOUNT]=24; s.fx[COMP_AUTO]=1;
    Plan p={.frames=2*RATE,.bits=16,.rate=RATE,.stems=true};
    Sample mix[3]={0}, key[3]={0}, pad[3]={0};
    assert(!chdir("build"));
    for (int i=0; i<3; i++) {
        s.fx[PUMP_ON]=i>0;
        s.fx[COMP_ON]=i==2;
        engine_init(&e,&s,NULL);
        assert(export_wav(&e,"pump.wav",&p,NULL,NULL));
        assert(sample_load(&mix[i],"pump.wav") && sample_load(&key[i],"pump-T1.wav") && sample_load(&pad[i],"pump-T2.wav"));
        if (i) {
            assert(!memcmp(key[i].pcm,key[0].pcm,sizeof tape));
            assert(memcmp(mix[i].pcm,mix[i-1].pcm,sizeof tape));
            assert(!!memcmp(pad[i].pcm,pad[i-1].pcm,sizeof tape)==(i==1));
        }
    }
    assert(song_save(&s,"pump.tfly"));
    engine_play(&e,0,0,EMPTY);
    tape_arm(&e,tape,1);
    assert(jam_begin(&q.jam));
    for (int i=0; i<2*RATE; i+=BLOCK) {
        float out[2*BLOCK];
        render_block(&q,&e,out,BLOCK);
    }
    atomic_store(&q.jam.enabled,0);
    assert(jam_end(&q.jam) && !atomic_load(&q.jam.drops));
    Sample jam={0};
    assert(sample_load(&jam,q.jam.path) && jam.frames==2*RATE);
    assert(atomic_load(&q.tape_ready) && q.tape.done && q.tape.frames==2*RATE);
    assert(!memcmp(tape,mix[2].pcm,sizeof tape) && !memcmp(jam.pcm,tape,sizeof tape));
    free(jam.pcm);
    remove(q.jam.path);
    for (int i=0; i<3; i++) { free(mix[i].pcm); free(key[i].pcm); free(pad[i].pcm); }
    assert(!chdir(".."));
    puts("Pump stems, compressor master, offline WAV vs Jam REC and tape resample PCM passed");
}

static void format(void) {
    char err[96];
    song_init(&s);
    memcpy(s.fx,fx_max,sizeof s.fx);
    s.fx[EQ_LOW]=-12;
    assert(song_save(&s,"build/fx-bound.tfly"));
    assert(song_load(&loaded,"build/fx-bound.tfly",err,sizeof err));
    assert(!memcmp(&s,&loaded,sizeof s));
    for (int part=0; part<2; part++) {
        int start=part ? COMP_ON : 0, end=part ? FX_FIELDS : COMP_ON;
        for (int i=start; i<end+2; i++) {
            FILE *f=fopen("build/fx-bad.tfly","w");
            assert(f);
            fputs("TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 3 1\n",f);
            for (int j=0; j<1+(i==end+1); j++) {
                fputs(part ? "#tf-dynamics" : "#tf-fx",f);
                for (int k=start; k<end-(i==end); k++)
                    fprintf(f," %d",i==k ? fx_max[k]+1 : s.fx[k]);
                fputc('\n',f);
            }
            fputs("end\n",f);
            fclose(f);
            assert(!song_load(&loaded,"build/fx-bad.tfly",err,sizeof err));
            assert(!memcmp(&s,&loaded,sizeof s));
        }
    }
    puts("FX record extremes, invalid values, width, duplicate and transactional load passed");
}

int main(void) {
    echoes();
    hall();
    edits();
    duck();
    dynamics();
    arrangement();
    compressor();
    pump();
    pump_fade();
    recordings();
    format();
}
