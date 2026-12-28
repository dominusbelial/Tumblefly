// SPDX-License-Identifier: GPL-3.0-or-later
// BAMBOO TUBE, SEASHORE and THUNDERSTORM: tubes against their pace, waves in
// sets, thunder that takes its time, the sounds of their own, the sticks, long
// runs and the example song.
//   weather-test app/songs/weather.tfly
#include "../src/platform/queue.h"
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { MAX=132*RATE, HOP=RATE/10, NOTES=200000 };
static float audio[2*MAX], other[2*MAX];
#define PI 3.141592653589793
#include "tutorial_meter.h"

typedef struct { uint64_t frame, clock; Step step; int track, stream; } Heard;
static Song song, loaded, plain;
static Engine e;
static Queue q;
static Heard heard[NOTES], first[NOTES];
static int notes;
static bool dry; // Count the notes without playing them
static const int first_of[]={TUBE_COUNT,SEA_WEATHER,STORM_SKY,WEATHER_CALL};
static const int note_of[]={TUBE_NOTES,SEA_NOTES,STORM_NOTES}, sound_of[]={TUBE_SOUNDS,SEA_SOUNDS,STORM_SOUNDS};
static const char *const name_of[]={"BAMBOO TUBE","SEASHORE","THUNDERSTORM"};

void __real_generate_note(Engine *, int, Step, int);
void __wrap_generate_note(Engine *a, int t, Step note, int stream) {
    assert(notes<NOTES && (stream==EMPTY || stream>=PLACED));
    assert(note.level>0 && note.level<=100);
    heard[notes++]=(Heard){a->frame,a->tempo_clock,note,t,stream};
    if (!dry) __real_generate_note(a,t,note,stream);
}

static int pan_of(const Heard *h) { return h->stream==EMPTY ? 0 : (h->stream-PLACED)/128-100; }

static void run(int frames, int block) {
    float buf[2*1024];
    while (frames>0) {
        int n=frames<block ? frames : block;
        engine_render(&e,buf,n);
        for (int i=0; i<2*n; i++) assert(isfinite(buf[i]));
        frames-=n;
    }
}

static void render(float *out, int frames, int block) {
    for (int i=0; i<frames; i+=block) engine_render(&e,out+2*i,frames-i<block ? frames-i : block);
}

static void begin(const Song *s) {
    notes=0;
    engine_init(&e,s,NULL);
    engine_play(&e,0,0,EMPTY);
}

// One tool on track 1, notes only.
static int *only(int type) {
    song_init(&plain);
    plain.enabled=1;
    plain.seed=79;
    int *p=plain.source[0].param;
    p[SOURCE_TYPE]=type;
    p[sound_of[type-BAMBOO]]=0;
    return p;
}

static void steer(int x, int y) {
    e.pads_active=true;
    e.pad[0].live=x || y ? pad_set(pad_set(PAD_STEER,0,x),1,y) : 0;
}

static int keep(void) { memcpy(first,heard,notes*sizeof *heard); return notes; }
static bool same(int n) { return n==notes && !memcmp(first,heard,n*sizeof *heard); }

static void sync(void) {
    assert(enqueue(&q,(Command){.type=SYNC,.phrase=EMPTY,.id=1},&plain));
    process_commands(&q,&e);
}

static void call(void) {
    assert(enqueue(&q,(Command){.type=CALL_WEATHER,.track=0,.row=plain.source[0].param[SOURCE_TYPE]},NULL));
    process_commands(&q,&e);
}

static double level(const float *a, int frames) {
    double sum=0;
    for (int i=0; i<2*frames; i++) sum+=a[i]*a[i];
    return 10*log10(sum/(2*frames)+1e-20);
}

// One seed gives the same notes and the same samples in every block size.
// Another seed gives others.
static void seeds(int type) {
    int *p=only(type), frames=20*RATE;
    p[sound_of[type-BAMBOO]]=1;
    if (type==THUNDERSTORM) { p[STORM_FAR]=2; p[STORM_BUILD]=8; }
    begin(&plain); render(audio,frames,256);
    int n=keep();
    assert(n>10);
    for (int i=0; i<3; i++) {
        begin(&plain); render(other,frames,(int[]){1,64,509}[i]);
        assert(same(n) && !memcmp(audio,other,2*frames*sizeof *audio));
    }
    int changed=0;
    for (int i=0; i<4; i++) { plain.seed++; begin(&plain); render(other,frames,256); changed+=!same(n) && memcmp(audio,other,2*frames*sizeof *audio); }
    assert(changed>=3);
}

static void bamboo(void) {
    dry=true;
    // One tube in free time: filled, poured out and back in its own pace.
    for (int fill=1; fill<=16; fill*=2) {
        int *p=only(BAMBOO);
        plain.bpm=120;
        p[TUBE_COUNT]=1; p[TUBE_FILL]=fill; p[TUBE_UNEVEN]=p[TUBE_POUR]=0; p[TUBE_GRID]=0;
        begin(&plain); run(60*RATE,256);
        double beats=fill+fmin(.22*fill,.5), want=beats*RATE/2;
        assert(notes>2);
        for (int i=1; i<notes; i++) assert(fabs((double)(heard[i].frame-heard[i-1].frame)-want)<.02*want+130);
    }
    // On the beat: every pour and knock is on a line, at any swing.
    for (int grid=0; grid<=GRID_32; grid++) for (int swing=0; swing<50; swing+=40) {
        int *p=only(BAMBOO);
        p[TUBE_COUNT]=6; p[TUBE_FILL]=2; p[TUBE_GRID]=grid+1;
        plain.rhythm.swing=swing;
        begin(&plain); run(30*RATE,64);
        assert(notes>30);
        for (int i=0; i<notes; i++) {
            uint64_t line=grid_after(&e,0,heard[i].clock>200 ? heard[i].clock-200 : 0,grid_units[grid]);
            assert(llabs((long long)(line-heard[i].clock))<=200);
        }
    }
    // Different sizes drift apart and meet; the same size stays together. The
    // first tube is quickest and highest.
    int together[2]={0}, alone[2]={0};
    for (int apart=0; apart<2; apart++) {
        int *p=only(BAMBOO), count[2]={0};
        p[TUBE_COUNT]=2; p[TUBE_SIZES]=100*apart; p[TUBE_UNEVEN]=p[TUBE_POUR]=0; p[TUBE_FILL]=2;
        begin(&plain); run(120*RATE,256);
        for (int i=0; i<notes; i++) {
            bool pair=(i && heard[i-1].clock==heard[i].clock) || (i+1<notes && heard[i+1].clock==heard[i].clock);
            if (pair) together[apart]++; else alone[apart]++;
            count[heard[i].step.note==tube_note(&plain,0,1)]++;
        }
        assert(tube_note(&plain,0,0)>tube_note(&plain,0,1));
        if (apart) assert(count[0]>count[1]*1.1);
    }
    assert(!alone[0] && together[1]>4 && alone[1]>40);
    // A tube that pours into the next one: more knocks follow it, and a run
    // comes within two beats.
    int chained[2]={0}, total[2]={0};
    for (int next=0; next<2; next++) {
        int *p=only(BAMBOO);
        p[TUBE_COUNT]=4; p[TUBE_NEXT]=90*next; p[TUBE_POUR]=0; p[TUBE_FILL]=6; p[TUBE_SIZES]=80;
        begin(&plain); run(120*RATE,256);
        total[next]=notes;
        for (int i=1; i<notes; i++) if (heard[i].step.note==heard[i-1].step.note) continue;
            else if (heard[i].step.note<heard[i-1].step.note && heard[i].clock-heard[i-1].clock<=4u*STEP_UNITS) chained[next]++;
    }
    assert(total[1]>total[0] && chained[1]>1.5*chained[0]);
    // A fuller tube knocks harder. X pours in water, the stick pours or holds
    // it back, and sideways it picks one tube.
    int *p=only(BAMBOO);
    p[TUBE_COUNT]=1; p[TUBE_UNEVEN]=p[TUBE_POUR]=0; p[TUBE_FILL]=8; p[TUBE_GRID]=0;
    begin(&plain); run(RATE/2,64);
    assert(!notes);
    call(); run(RATE,64);
    assert(notes==1);
    int loud=heard[0].step.level;
    run(20*RATE,64);
    assert(notes>=3 && loud>heard[1].step.level+20);
    int count[3];
    for (int way=0; way<3; way++) {
        begin(&plain); steer(0,(way-1)*PAD_RANGE); run(30*RATE,64);
        count[way]=notes;
    }
    assert(count[0]<=1 && count[1]>=4 && count[2]>3*count[1]);
    p=only(BAMBOO);
    p[TUBE_COUNT]=3; p[TUBE_POUR]=0;
    for (int tube=0; tube<3; tube+=2) {
        int n=0;
        begin(&plain); steer((tube-1)*PAD_RANGE,PAD_RANGE); run(20*RATE,64);
        assert(e.generator[0].scene.tube.picked==tube);
        for (int i=0; i<notes; i++) n+=heard[i].step.note==tube_note(&plain,0,tube);
        assert(n>notes*.55);
    }
    printf("Bamboo: pace, lines, drift (%d met, %d alone), runs %d against %d, water by X and stick passed\n",together[1],alone[1],chained[1],chained[0]);
    dry=false;
}

// What one wave does, seen from outside: its highest note and when it breaks.
static void seashore(void) {
    dry=true;
    double busy[WEATHERS], high[WEATHERS], uneven[WEATHERS];
    for (int w=0; w<WEATHERS; w++) {
        int *p=only(SEASHORE);
        p[SEA_WEATHER]=w; p[SEA_WIND]=0; p[SEA_SET]=1;
        begin(&plain);
        const Generator *g=e.generator;
        double sum=0, gap=0, square=0;
        int waves=0, last=0, stage[SEA_WAVES]={0};
        uint64_t before=0;
        for (int i=0; i<180*RATE/64; i++) {
            run(64,64);
            for (int k=0; k<SEA_WAVES; k++) {
                if (g->sea.wave[k].stage==2 && stage[k]!=2) {
                    // The crest is on a beat and holds the highest notes.
                    assert(g->sea.wave[k].crest%(4*STEP_UNITS)==0);
                    if (waves) { double d=e.tempo_clock-before; gap+=d; square+=d*d; }
                    before=e.tempo_clock;
                    sum+=g->sea.wave[k].size;
                    waves++;
                    assert(g->sea.wave[k].number>=last);
                    last=g->sea.wave[k].number;
                }
                stage[k]=g->sea.wave[k].stage;
            }
        }
        assert(waves>8);
        busy[w]=notes/3.;
        high[w]=sum/waves;
        gap/=waves-1;
        uneven[w]=sqrt(fmax(0,square/(waves-1)-gap*gap))/gap;
        printf("  %d: %.0f notes a minute, wave %.2f, %.1f beats apart, spread %.2f\n",w,busy[w],high[w],gap/(4*STEP_UNITS),uneven[w]);
    }
    assert(high[SEA_SWELL]>1.6*high[SEA_CALM] && busy[SEA_STORM]>2*busy[SEA_CALM] && busy[SEA_RAIN]>1.5*busy[SEA_CALM]);
    assert(busy[SEA_FOG]<busy[SEA_BREEZE] && uneven[SEA_STORM]>uneven[SEA_CALM]);
    // Bigger waves reach higher, notes climb up to the break, and the burst
    // is on top and loudest. Drops and ripples are off in a swell.
    int *p=only(SEASHORE);
    p[SEA_WEATHER]=SEA_SWELL; p[SEA_WIND]=100; p[SEA_SET]=1; p[SEA_EVERY]=4;
    int top[2]={0};
    for (int large=0; large<2; large++) {
        p[SEA_SIZE]=large ? 100 : 25;
        begin(&plain); run(60*RATE,256);
        for (int i=0; i<notes; i++) if (heard[i].step.note>top[large]) top[large]=heard[i].step.note;
    }
    assert(top[1]>top[0]+4);
    int rises=0, falls=0, crest=0, loudest=0;
    for (int i=0; i<notes; i++) if (heard[i].step.level>loudest) loudest=heard[i].step.level;
    for (int i=1; i<notes; i++) {
        if (heard[i].step.note==heard[i-1].step.note) continue;
        if (pan_of(heard+i)<-20 && pan_of(heard+i-1)<-20) { if (heard[i].step.note>heard[i-1].step.note) rises++; else falls++; }
        crest+=heard[i].step.level>.8*loudest;
    }
    assert(rises>20 && rises>5*falls && crest>=4);
    // The wind carries it from one side to the other and back again.
    for (int way=-1; way<2; way+=2) {
        p[SEA_WIND]=100*way;
        begin(&plain); run(40*RATE,256);
        double early=0, late=0;
        int a=0, b=0;
        for (int i=0; i<notes; i++) { double x=pan_of(heard+i); if (heard[i].step.value>2*TICKS) continue; if (x*way<0) { early+=x; a++; } else { late+=x; b++; } }
        assert(a>10 && b>4 && early/a*way<-15 && late/b*way>5);
    }
    // A set builds up and fades.
    p=only(SEASHORE);
    p[SEA_WEATHER]=SEA_CALM; p[SEA_SET]=5;
    begin(&plain);
    double set[5]={0};
    for (int i=0; i<240*RATE/256; i++) {
        run(256,256);
        for (int k=0; k<SEA_WAVES; k++) if (e.generator[0].sea.wave[k].stage) set[e.generator[0].sea.wave[k].number%5]=e.generator[0].sea.wave[k].size;
    }
    assert(set[2]>set[1] && set[2]>set[3] && set[1]>set[0] && set[3]>set[4]);
    // From calm to storm over eight bars, and it stays there. A new goal
    // during the song starts from now.
    p=only(SEASHORE);
    plain.bpm=240;
    p[SEA_WEATHER]=SEA_CALM; p[SEA_OVER]=8;
    begin(&plain); run(20*RATE,64);
    assert(e.generator[0].scene.sea.mix==0);
    p[SEA_TO]=SEA_STORM+1; sync(); run(4*RATE,64);
    assert(fabsf(e.generator[0].scene.sea.mix-.5f)<.02f);
    run(5*RATE,64);
    assert(e.generator[0].scene.sea.mix==1);
    // X and the stick push up a wave of full size, soon.
    for (int stick=0; stick<2; stick++) {
        p=only(SEASHORE);
        plain.bpm=120;
        p[SEA_WEATHER]=SEA_CALM; p[SEA_EVERY]=8;
        begin(&plain); run(7*RATE,64);
        if (stick) { steer(0,PAD_RANGE); run(RATE/10,64); steer(0,0); }
        else call();
        float most=0;
        for (int i=0; i<5*RATE/64; i++) { run(64,64); most=fmaxf(most,e.generator[0].scene.sea.foam); }
        assert(most>.97f);
    }
    // A foghorn only in fog.
    int horns[WEATHERS]={0};
    for (int w=0; w<WEATHERS; w++) {
        p=only(SEASHORE);
        p[SEA_WEATHER]=w;
        begin(&plain); run(60*RATE,64);
        for (int i=0; i<notes; i++) horns[w]+=heard[i].step.value==16*TICKS;
        assert(w==SEA_FOG ? horns[w]>=1 && horns[w]<=6 : !horns[w]);
    }
    puts("Seashore: six weathers, climbs, sets, wind, a change of weather, big waves and foghorn passed");
    dry=false;
}

static bool low(const Heard *h) { return h->step.note<storm_note(&plain,0,0); }

static int *still(void) { int *p=only(THUNDERSTORM); p[STORM_OVER]=0; return p; }

static void thunderstorm(void) {
    dry=true;
    // Half a beat for every kilometre between the flash and its thunder.
    for (int km=0; km<=STORM_FARTHEST; km++) {
        int *p=still();
        plain.bpm=120;
        p[STORM_FAR]=km; p[STORM_BUILD]=16; p[STORM_RAIN]=0; p[STORM_ON]=NEXT_BAR; p[STORM_UNEVEN]=0;
        begin(&plain);
        uint64_t flash=0, thunder=0;
        int flashes=0, seen=0;
        for (int i=0; i<50*RATE/64; i++) {
            float before=e.generator[0].scene.storm.flash;
            int n=notes;
            run(64,64);
            if (e.generator[0].scene.storm.flash>before+.2f) { flash=e.tempo_clock; flashes++; thunder=0; assert((flash+2000)%(STEPS*STEP_UNITS)<2u*2000+64*120); }
            for (int k=n; k<notes; k++) if (flash && !thunder && low(heard+k)) {
                thunder=heard[k].clock;
                double beats=(double)(int64_t)(thunder-flash)/(4*STEP_UNITS);
                assert(fabs(beats-.5*lround(km-.4))<.05);
                seen++;
            }
        }
        assert(flashes>=4 && seen>=flashes-1);
    }
    // A longer wait gives a bigger strike and a longer rumble.
    float before=0;
    for (int part=1; part<=4; part++) {
        int *p=still();
        plain.bpm=120;
        p[STORM_FAR]=2; p[STORM_BUILD]=32; p[STORM_UNEVEN]=0; p[STORM_RAIN]=0;
        begin(&plain);
        // The cloud begins half full. The first strike resets it.
        call(); run(3*RATE,64);
        run(part*3*RATE,64);
        call(); run(RATE/20,64);
        assert(e.generator[0].storm.force>before+.1f);
        before=e.generator[0].storm.force;
    }
    // The stick calls one as well, at once.
    int *p=still();
    p[STORM_FAR]=0; p[STORM_BUILD]=64;
    begin(&plain); run(2*RATE,64);
    assert(!e.generator[0].storm.number && e.generator[0].storm.at==EMPTY);
    steer(PAD_RANGE,0); run(3*RATE,64); steer(0,0);
    assert(e.generator[0].storm.number==1);
    // Rain is denser when near, and holds its breath before a big strike.
    double wet[3];
    for (int i=0; i<3; i++) {
        p=still();
        p[STORM_FAR]=6*i; p[STORM_BUILD]=64; p[STORM_RAIN]=80;
        begin(&plain); run(12*RATE,64);
        wet[i]=notes;
    }
    assert(wet[0]>2*wet[1] && wet[1]>wet[2]);
    p=still();
    plain.bpm=120;
    p[STORM_FAR]=0; p[STORM_BUILD]=16; p[STORM_RAIN]=100; p[STORM_UNEVEN]=0; p[STORM_HUSH]=100;
    begin(&plain);
    double calm=0, pour=0;
    int a=0, b=0;
    for (int i=0; i<60*RATE/64; i++) {
        int n=notes;
        run(64,64);
        double wait=e.generator[0].storm.goal-e.generator[0].storm.age;
        if (e.generator[0].storm.at!=EMPTY || e.generator[0].storm.age<8*STEP_UNITS) continue;
        if (wait<8*STEP_UNITS) { calm+=notes-n; a++; } else if (wait>20*STEP_UNITS) { pour+=notes-n; b++; }
    }
    assert(a>100 && b>100 && calm/a<.35*pour/b);
    // It comes closer over the bars it was given, also from the middle.
    p=still();
    plain.bpm=240;
    p[STORM_FAR]=12;
    begin(&plain); run(20*RATE,64);
    assert(fabsf(e.generator[0].scene.storm.km-12)<.01f);
    p[STORM_TO]=0; p[STORM_OVER]=8; sync(); run(4*RATE,64);
    assert(fabsf(e.generator[0].scene.storm.km-6)<.2f);
    run(6*RATE,64);
    assert(!e.generator[0].scene.storm.km);
    // The next sky is another storm.
    p=still();
    p[STORM_FAR]=0;
    begin(&plain); run(30*RATE,256); int n=keep(), differ=0;
    for (int i=0; i<4; i++) { p[STORM_SKY]++; begin(&plain); run(30*RATE,256); differ+=!same(n); }
    assert(differ>=3);
    printf("Thunderstorm: delay for 0 to %d km, strength, calls, rain (%.0f, %.0f, %.0f), hush and approach passed\n",STORM_FARTHEST,wet[0],wet[1],wet[2]);
    dry=false;
}

// Largest step between two samples, and that step against its neighbours.
static float step_of(const float *a, int frames) {
    float most=0;
    for (int i=2; i<2*frames; i++) most=fmaxf(most,fabsf(a[i]-a[i-2]));
    return most;
}

static void straight(Song *s) {
    memset(s->bus,0,sizeof s->bus);
    memset(s->fx,0,sizeof s->fx);
    memset(s->send,0,sizeof s->send);
}

static void sounds(void) {
    static float part[3][2*20*RATE];
    int frames=20*RATE;
    for (int type=BAMBOO; type<=THUNDERSTORM; type++) {
        int k=type-BAMBOO, *p=only(type), n[3];
        straight(&plain);
        plain.volume[0]=40;
        if (type==THUNDERSTORM) { p[STORM_FAR]=2; p[STORM_BUILD]=8; }
        if (type==SEASHORE) p[SEA_WEATHER]=SEA_STORM;
        // Notes, sounds, both. Each switch works alone, and both add up.
        for (int mode=0; mode<3; mode++) {
            p[note_of[k]]=mode!=1; p[sound_of[k]]=mode!=0;
            begin(&plain); render(part[mode],frames,256);
            n[mode]=notes;
            assert((e.foley[0].luck!=0)==(mode!=0));
        }
        assert(n[0]>10 && !n[1] && n[2]==n[0]);
        double off=0;
        for (int i=0; i<2*frames; i++) off=fmax(off,fabs(part[0][i]+part[1][i]-part[2][i]));
        double notes_only=level(part[0],frames), sounds_only=level(part[1],frames);
        // The sound itself: stereo that keeps its lows in the centre, little
        // lost in mono, no constant part.
        double mid=0, all=0, dc=0, side=0, deep=0;
        double s=0, m=0, s1=0, m1=0, s2=0, m2=0, s3=0, m3=0;
        float peak=0;
        for (int i=0; i<frames; i++) {
            double l=part[1][2*i], r=part[1][2*i+1];
            mid+=(l+r)*(l+r)/4; all+=(l*l+r*r)/2; dc+=(l+r)/2;
            s1+=.012*((l-r)/2-s1); m1+=.012*((l+r)/2-m1); // 90 Hz, four poles
            s2+=.012*(s1-s2); m2+=.012*(m1-m2); s3+=.012*(s2-s3); m3+=.012*(m2-m3); s+=.012*(s3-s); m+=.012*(m3-m);
            side+=s*s; deep+=m*m;
            peak=fmaxf(peak,fmax(fabs(l),fabs(r)));
        }
        printf("  %s: notes %.1f dB, sounds %.1f dB, peak %.2f, mono %.1f dB, side in the lows %.1f%%, sum off by %.1e\n",
               name_of[k],notes_only,sounds_only,peak,10*log10(mid/all),100*side/(side+deep),off);
        assert(off<2e-6 && sounds_only>-60 && peak<1 && fabs(dc/frames)<1e-3 && 10*log10(mid/all)>-2.5 && side<.1*deep);
        // Level, and none at all when it is zero.
        int amount=type==BAMBOO ? TUBE_LEVEL : type==SEASHORE ? SEA_LEVEL : STORM_LEVEL, old=p[amount];
        p[note_of[k]]=0; p[amount]=old/2;
        begin(&plain); render(other,frames,256);
        assert(fabs(level(other,frames)-sounds_only+20*log10((double)old/p[amount]))<.05);
        p[amount]=0;
        begin(&plain); render(other,frames,256);
        assert(level(other,frames)<-120);
        // They obey pan, mute and solo of the track.
        p[amount]=old;
        plain.instrument[p[PATCH_ID]].param[PAN]=100;
        begin(&plain); render(other,frames,256);
        double left=0, right=0;
        for (int i=0; i<frames; i++) { left+=other[2*i]*other[2*i]; right+=other[2*i+1]*other[2*i+1]; }
        assert(left<1e-9 && right>1e-5);
        plain.instrument[p[PATCH_ID]].param[PAN]=0;
        begin(&plain); e.bus.live.mute=1; run(RATE/2,64); render(other,frames,256);
        assert(level(other,frames)<-120);
        plain.enabled=3;
        begin(&plain); e.bus.live.solo=2; run(RATE/2,64); render(other,frames,256);
        assert(level(other,frames)<-120);
        plain.enabled=1;
        // The lighter setting sounds the same but costs less.
        p[type==BAMBOO ? TUBE_DETAIL : type==SEASHORE ? SEA_DETAIL : STORM_DETAIL]=DETAIL_LIGHT;
        begin(&plain); render(other,frames,256);
        assert(fabs(level(other,frames)-sounds_only)<3);
    }
    // Three knocks and three thunders, each with its own shape. No two blows
    // in a row are the same.
    static float take[3][2*20*RATE];
    for (int kind=0; kind<2; kind++) {
        int *p=only(kind ? THUNDERSTORM : BAMBOO);
        straight(&plain);
        p[kind ? STORM_NOTES : TUBE_NOTES]=0; p[kind ? STORM_SOUNDS : TUBE_SOUNDS]=1;
        if (kind) { p[STORM_RAIN]=0; p[STORM_FAR]=1; p[STORM_BUILD]=8; }
        for (int i=0; i<3; i++) {
            p[kind ? STORM_THUNDER : TUBE_KNOCK]=i;
            begin(&plain); render(take[i],frames,256);
            assert(level(take[i],frames)>-55);
            for (int j=0; j<i; j++) {
                double difference=0, sum=0;
                for (int k=0; k<2*frames; k++) { difference+=(take[i][k]-take[j][k])*(take[i][k]-take[j][k]); sum+=take[i][k]*take[i][k]; }
                assert(difference>.2*sum);
            }
        }
    }
    // Mixed thunder goes by the distance, with another one now and then.
    // Mixed tubes keep one knock each.
    for (int far=0; far<3; far++) {
        int heard[THUNDERS]={0};
        only(THUNDERSTORM);
        begin(&plain);
        for (int i=0; i<400; i++) {
            memset(e.foley[0].thunder,0,sizeof e.foley[0].thunder);
            foley_thunder(&e,0,.8f,(float[]){1,5,10}[far],THUNDER_MIXED,NULL);
            heard[e.foley[0].thunder[0].kind]++;
        }
        static const int usual[]={THUNDER_BOLT,THUNDER_ROLLING,THUNDER_DEEP};
        assert(heard[usual[far]]>250 && !heard[THUNDER_MIXED]);
        for (int i=0; i<THUNDER_MIXED; i++) assert(heard[i]>20);
    }
    {
        int *p=only(BAMBOO), heard=0;
        p[TUBE_COUNT]=3; p[TUBE_KNOCK]=KNOCK_MIXED; p[TUBE_SOUNDS]=1;
        begin(&plain);
        for (int i=0; i<30*RATE; i+=64) { run(64,64); for (int k=0; k<KNOCK_VOICES; k++) if (e.foley[0].knock[k].left) heard|=1<<e.foley[0].knock[k].kind; }
        assert(heard==7);
    }
    // Nothing clicks when a foghorn, the smoothest sound, is cut off: by the
    // switch, the mute, another tool or its level, and at the end of a song.
    // No step is larger than those of the horn that goes on.
    float usual=0;
    for (int way=0; way<6; way++) {
        int *p=only(SEASHORE);
        straight(&plain);
        p[SEA_NOTES]=0; p[SEA_SOUNDS]=1; p[SEA_WEATHER]=SEA_FOG; p[SEA_LEVEL]=100;
        begin(&plain);
        while (!e.foley[0].horn) { assert(e.frame<60*RATE); run(64,64); }
        run(3*RATE/4,64);
        assert(e.foley[0].horn_level>.5f);
        render(audio,64,64);
        if (way==1) p[SEA_SOUNDS]=0;
        if (way==2) e.bus.live.mute=1;
        if (way==3) p[SOURCE_TYPE]=ORRERY;
        if (way==4) p[SEA_LEVEL]=10;
        if (way==5) engine_tail(&e);
        if (way==1 || way==3 || way==4) sync();
        dry=true; // Another tool, but not its notes
        render(audio+128,3*RATE,64);
        float most=step_of(audio,RATE);
        dry=false;
        if (!way) usual=most;
        assert(usual>.001f && most<=1.05f*usual);
        if (way && way!=4) assert(level(audio+2*(way==5 ? 2*RATE+3*RATE/4 : 3*RATE/4),RATE/4)<-60);
    }
    // Stop is silence, play again is the first time again.
    int *p=only(SEASHORE);
    p[SEA_SOUNDS]=1;
    begin(&plain); render(audio,5*RATE,256);
    engine_stop(&e);
    assert(!e.foleys);
    render(other,RATE/4,256);
    assert(level(other+RATE/4,RATE/8)<-120);
    // Several tracks at once: the solo renders add up to the mix.
    song_init(&plain);
    straight(&plain);
    plain.enabled=7;
    for (int t=0; t<3; t++) { plain.source[t].param[SOURCE_TYPE]=BAMBOO+t; plain.volume[t]=35; }
    plain.source[2].param[STORM_FAR]=1; plain.source[2].param[STORM_BUILD]=8;
    begin(&plain); render(audio,frames,256);
    memset(other,0,2*frames*sizeof *other);
    for (int t=0; t<3; t++) {
        begin(&plain); e.bus.live.solo=1<<t;
        for (int i=0; i<TRACKS; i++) if (i!=t) e.bus.mute[i]=1;
        render(part[0],frames,256);
        for (int i=0; i<2*frames; i++) other[i]+=part[0][i];
    }
    double off=0;
    for (int i=2*RATE; i<2*frames; i++) off=fmax(off,fabs(audio[i]-other[i]));
    printf("  three solo stems against the mix: off by %.1e\n",off);
    assert(off<2e-5);
    puts("Sounds: switches, level, pan, mute, solo, versions, cut-offs, stop and stems passed");
}

// Disabled tracks cost nothing, muted ones go on, other tools never wake it.
static void tracks(void) {
    for (int type=BAMBOO; type<=THUNDERSTORM; type++) {
        int *p=only(type);
        p[sound_of[type-BAMBOO]]=1;
        begin(&plain); run(10*RATE,64);
        int n=keep();
        begin(&plain); e.bus.live.mute=1; run(10*RATE,64);
        assert(same(n));
        plain.enabled=2;
        begin(&plain); run(2*RATE,64);
        assert(!notes && !e.generator[0].scene.type && !e.foleys);
        // Older songs know nothing of these settings, so they keep still.
        plain.enabled=1;
        p[SOURCE_TYPE]=ORRERY;
        begin(&plain); render(audio,5*RATE,64);
        n=keep();
        for (int f=TUBE_COUNT; f<SETTINGS; f++) p[f]=source_max[f];
        begin(&plain); render(other,5*RATE,64);
        assert(same(n) && !memcmp(audio,other,10*RATE*sizeof *audio));
        assert(!e.foleys && !e.foley[0].luck);
        for (int i=0; i<WEATHER_SIGNALS; i++) assert(!e.input[weather_base(0)+i]);
        // On to the sounds and off again while it plays. All of it dies away.
        p[SOURCE_TYPE]=type; p[sound_of[type-BAMBOO]]=1;
        sync(); run(4*RATE,64);
        assert(e.foleys==1);
        p[sound_of[type-BAMBOO]]=0;
        sync(); run(20*RATE,64);
        assert(!e.foleys);
    }
    puts("Muted, disabled and other tools passed");
}

// Ten minutes and more of each tool with everything at one end, then the
// other, then at random and changed while it plays.
static void long_run(int type) {
    int from=first_of[type-BAMBOO], to=first_of[type-BAMBOO+1], busiest=0, total=0;
    uint32_t luck=type;
    float peak=0;
    for (int mode=0; mode<3; mode++) {
        int *p=only(type);
        straight(&plain);
        plain.bpm=mode ? 300 : 40;
        plain.volume[0]=100;
        plain.feel[0].speed=mode ? QUAD_RATE : QUARTER_RATE;
        for (int f=from; f<to; f++) p[f]=mode ? source_max[f] : source_min[f];
        p[sound_of[type-BAMBOO]]=1;
        if (mode==1) {
            p[TUBE_FILL]=1; p[TUBE_SIZES]=0; p[TUBE_GRID]=0;
            p[SEA_WEATHER]=SEA_STORM; p[SEA_TO]=0; p[SEA_EVERY]=4;
            p[STORM_FAR]=p[STORM_TO]=0; p[STORM_BUILD]=source_min[STORM_BUILD]; p[STORM_ON]=NEXT_BEAT;
        }
        begin(&plain);
        for (int second=0; second<(mode==2 ? 420 : 120); second++) {
            if (mode==2) {
                int f=from+(random_word(&luck)>>8)%(to-from);
                plain.source[0].param[f]=source_min[f]+(random_word(&luck)>>8)%(source_max[f]-source_min[f]+1);
                if (second%3==0) p[sound_of[type-BAMBOO]]=1;
                plain.bpm=40+(random_word(&luck)>>8)%200;
                if (second%9==0) plain.rhythm.meter=(random_word(&luck)>>8)%METERS;
                if (second%5==0) plain.feel[0].speed=(random_word(&luck)>>8)%RATES;
                if (second%7==0) plain.rhythm.swing=(random_word(&luck)>>8)%50;
                sync();
                if (second%4==0) call();
                steer((int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE,(int)((random_word(&luck)>>8)%(2*PAD_RANGE+1))-PAD_RANGE);
            }
            int before=notes;
            // The sounds alone never reach full scale, also at full level.
            dry=true;
            render(audio,RATE,512);
            dry=false;
            for (int i=0; i<2*RATE; i++) { assert(isfinite(audio[i])); peak=fmaxf(peak,fabsf(audio[i])); }
            if (notes-before>busiest) busiest=notes-before;
            for (int i=0; i<WEATHER_SIGNALS; i++) {
                float x=e.input[weather_base(0)+i];
                assert(x>=0 && x<=1 && (!x || fpclassify(x)==FP_NORMAL));
            }
            const Generator *g=e.generator;
            if (type==BAMBOO) for (int i=0; i<TUBES_MAX; i++) assert(g->tube.water[i]>=0 && g->tube.water[i]<=2);
            if (type==SEASHORE) for (int i=0; i<SEA_WAVES; i++) assert(g->sea.wave[i].size>=0 && g->sea.wave[i].size<=1);
        }
        total+=notes;
        notes=0;
    }
    printf("%s: 11 minutes at the limits and with live edits, %d notes, busiest second %d, loudest sound %.2f\n",name_of[type-BAMBOO],total,busiest,peak);
    assert(peak<1 && busiest<=(type==BAMBOO ? 2*8*TUBES_MAX+TUBES_MAX : 33*4));
}

static void overlaps(void) {
    only(BAMBOO)[TUBE_SOUNDS]=1;
    begin(&plain);
    Foley *f=e.foley;
    for (int i=0; i<TUBES_MAX; i++) foley_knock(&e,0,60+i,1,.1f*i,KNOCK_STONE);
    // Each tube must have both a first impact and a delayed bounce.
    for (int i=0; i<TUBES_MAX; i++) {
        int hits=0, later=0;
        for (int j=0; j<KNOCK_VOICES; j++) {
            Knock *k=f->knock+j;
            if (k->left && k->pan==.1f*i) { hits++; later+=k->wait>0; }
        }
        assert(hits==2 && later==1);
    }
    run(RATE/10,64);
    int ringing=0;
    for (int i=0; i<KNOCK_VOICES; i++) ringing+=f->knock[i].left && !f->knock[i].wait;
    assert(ringing==2*TUBES_MAX);

    // A long, fading pipe is cheaper than an unheard short knock or bounce.
    begin(&plain);
    foley_knock(&e,0,60,1,0,KNOCK_TUBE);
    run(RATE/10,64);
    for (int i=1; i<KNOCK_VOICES-2; i++) foley_knock(&e,0,60,1,0,KNOCK_BAMBOO);
    foley_knock(&e,0,60,1,0,KNOCK_STONE);
    foley_knock(&e,0,60,1,1,KNOCK_BAMBOO);
    assert(f->knock[0].pan==1);

    // Steal twice on one sample. With the new attacks silenced, the first
    // sample must continue the old sound, even across a split block.
    begin(&plain);
    for (int i=0; i<KNOCK_VOICES; i++) foley_knock(&e,0,60+i,1,0,KNOCK_BAMBOO);
    float block[CONTROL][2]={0}, next[1][2]={0};
    foley_block(&e,0,block,37);
    Foley before=*f;
    foley_block(&e,0,next,1);
    *f=before;
    for (int i=0; i<2; i++) foley_knock(&e,0,60,1,1,KNOCK_BAMBOO);
    int stolen=0;
    for (int i=0; i<KNOCK_VOICES; i++) if (f->knock[i].pan==1) {
        f->knock[i].left=0;
        stolen++;
    }
    assert(stolen==2);
    memset(block,0,sizeof block);
    foley_block(&e,0,block,CONTROL);
    assert(fabsf(block[0][0]-next[0][0])<1e-6f);

    // Even a short roll must start before it can be stolen.
    only(THUNDERSTORM)[STORM_SOUNDS]=1;
    begin(&plain);
    foley_thunder(&e,0,1,12,THUNDER_DEEP,NULL);
    run(RATE,64);
    for (int i=1; i<THUNDER_VOICES; i++) foley_thunder(&e,0,.1f,0,THUNDER_ROLLING,NULL);
    foley_thunder(&e,0,1,0,THUNDER_BOLT,NULL);
    assert(f->thunder[0].kind==THUNDER_BOLT);

    // Six distant flashes. As soon as one has been heard, a new flash
    // can use its place without cancelling any of the other five.
    int *p=still();
    p[STORM_FAR]=6;
    p[STORM_BUILD]=32;
    begin(&plain);
    Generator *g=e.generator;
    for (int i=0; i<STORM_ROLLS; i++) {
        call();
        e.tempo_clock=g->grid.due;
        thunder_hits(&e,0);
    }
    int64_t due=g->storm.roll[0].line;
    while (g->grid.line<=due) { e.tempo_clock=g->grid.due; thunder_hits(&e,0); }
    call();
    e.tempo_clock=g->grid.due;
    thunder_hits(&e,0);
    assert(g->storm.roll[0].number==STORM_ROLLS);
    for (int i=1; i<STORM_ROLLS; i++) assert(g->storm.roll[i].number==i);
}

static void format(void) {
    char error[96];
    song_init(&plain);
    for (int i=0; i<3; i++) {
        int *p=plain.source[i].param;
        p[SOURCE_TYPE]=BAMBOO+i;
        for (int f=TUBE_COUNT; f<SETTINGS; f++) p[f]=i&1 ? source_min[f] : source_max[f];
        for (int k=0; k<2; k++) {
            int *r=plain.mod[2*i+k];
            r[FROM]=weather_base(i)+2*i+k; r[TARGET]=i; r[DEST]=MOD_PAN; r[AMOUNT]=20;
        }
    }
    assert(song_save(&plain,"build/weather-round.tfly") && song_load(&loaded,"build/weather-round.tfly",error,sizeof error));
    for (int i=0; i<3; i++) assert(!memcmp(plain.source[i].param,loaded.source[i].param,sizeof plain.source[i].param));
    assert(!memcmp(plain.mod,loaded.mod,sizeof plain.mod));
    // Old counter values still round-trip. Restoring one in either
    // direction must never act like a live call.
    for (int type=BAMBOO; type<=THUNDERSTORM; type++) {
        int *p=only(type);
        begin(&plain);
        run(CONTROL,CONTROL);
        Generator before=e.generator[0];
        p[WEATHER_CALL]=65535;
        sync();
        assert(!memcmp(&before,e.generator,sizeof before));
        p[WEATHER_CALL]=0;
        sync();
        assert(!memcmp(&before,e.generator,sizeof before));
    }
    // A song without these tools has no line of theirs.
    song_init(&plain);
    assert(song_save(&plain,"build/weather-round.tfly"));
    FILE *f=fopen("build/weather-round.tfly","r");
    char line[4096];
    while (fgets(line,sizeof line,f)) assert(!strstr(line,"#tf-weather"));
    fclose(f);
    remove("build/weather-round.tfly");
    puts("Settings and routes in a song file passed");
}

static void example(const char *path) {
    char error[96];
    if (!song_load(&song,path,error,sizeof error)) { fprintf(stderr,"%s\n",error); exit(1); }
    int bars, length=arrangement_frames(&song,&bars,true);
    printf("%s: %d bars, %.1f s\n",path,bars,length/(double)RATE);
    assert(bars==44 && length<=MAX);
    begin(&song);
    float peak[TRACKS]={0};
    int count[TRACKS]={0}, strikes=0, knocks=0;
    for (int i=0; i<length; i+=64) {
        float flash=e.generator[2].scene.storm.flash, knock=e.input[weather_base(1)+TUBE_FLASH];
        engine_render(&e,audio+2*i,length-i<64 ? length-i : 64);
        strikes+=e.generator[2].scene.storm.flash>flash+.2f;
        knocks+=e.input[weather_base(1)+TUBE_FLASH]>knock+.3f;
        for (int t=0; t<TRACKS; t++) peak[t]=fmaxf(peak[t],e.peak[t]);
    }
    for (int i=0; i<notes; i++) count[heard[i].track]++;
    measure("  whole song",0,length);
    int at=0;
    for (int i=0; i<song.arrangement.length; i++) {
        char name[16];
        snprintf(name,sizeof name,"  scene %c",'A'+i);
        int n=length/bars*song.arrangement.scene[song.arrangement.order[i]].bars;
        measure(name,at,at+n);
        at+=n;
    }
    for (int t=0; t<6; t++) printf("  T%d %d notes, peak %.1f dBFS\n",t+1,count[t],20*log10(peak[t]));
    int gap=0, longest=0;
    for (int i=0; i<length; i++) {
        gap=fabsf(audio[2*i])+fabsf(audio[2*i+1])<.001f ? gap+1 : 0;
        if (gap>longest) longest=gap;
    }
    printf("  longest silence %.2f s, %d strikes, %d knocks\n",longest/(double)RATE,strikes,knocks);
    double loud=lufs(0,length);
    assert(loud>-19 && loud<-12 && longest<RATE/2);
    assert(count[0]>40 && count[1]>40 && count[2]>40 && strikes>=5 && knocks>=30);
    // The same twice, to the sample.
    engine_init(&e,&song,NULL);
    engine_play(&e,0,0,EMPTY);
    float out[128];
    for (int i=0; i+64<=length; i+=64) { engine_render(&e,out,64); assert(!memcmp(out,audio+2*i,sizeof out)); }
}

int main(int argc, char **argv) {
    assert(argc>1);
    setvbuf(stdout,NULL,_IOLBF,0);
    calibration();
    overlaps();
    for (int type=BAMBOO; type<=THUNDERSTORM; type++) seeds(type);
    puts("Same seed, same notes and samples in four block sizes; other seeds differ");
    bamboo();
    seashore();
    thunderstorm();
    sounds();
    tracks();
    format();
    for (int type=BAMBOO; type<=THUNDERSTORM; type++) long_run(type);
    example(argv[1]);
}
