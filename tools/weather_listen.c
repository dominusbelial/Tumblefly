// SPDX-License-Identifier: GPL-3.0-or-later
// Writes one WAV for every weather sound and one for each of the three tools
// with notes, sounds and both, and prints what can be measured without ears.
// make weather-listen, then build/weather-listen FOLDER. With --cost it times them.
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/presets.h"
#include "../src/engine/tools.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

enum { MOST=100*RATE, FFT=4096, PARTS=8 };
static const double PI=3.14159265358979;
static float pcm[MOST][2];
static Engine e;
static Bank bank;
static Song song;
static FILE *list;
static const char *folder;

static void fft(double *re, double *im) {
    for (int i=1, j=0; i<FFT; i++) {
        int bit=FFT>>1;
        for (; j&bit; bit>>=1) j^=bit;
        j^=bit;
        if (i<j) { double x=re[i]; re[i]=re[j]; re[j]=x; }
    }
    for (int n=2; n<=FFT; n*=2) for (int i=0; i<FFT; i+=n) for (int k=0; k<n/2; k++) {
        double a=-2*PI*k/n, c=cos(a), s=sin(a), x=re[i+k+n/2]*c-im[i+k+n/2]*s, y=re[i+k+n/2]*s+im[i+k+n/2]*c;
        re[i+k+n/2]=re[i+k]-x; im[i+k+n/2]=im[i+k]-y;
        re[i+k]+=x; im[i+k]+=y;
    }
}

static double db(double x) { return x>1e-9 ? 20*log10(x) : -180; }
static void put(FILE *f, unsigned x, int bytes) { while (bytes--) { fputc(x&255,f); x>>=8; } }

static void wav(const char *name, int n) {
    char path[1024];
    snprintf(path,sizeof path,"%s/%s.wav",folder,name);
    FILE *f=fopen(path,"wb");
    assert(f);
    fputs("RIFF",f); put(f,36+n*4,4); fputs("WAVEfmt ",f); put(f,16,4); put(f,1,2); put(f,2,2);
    put(f,RATE,4); put(f,RATE*4,4); put(f,4,2); put(f,16,2); fputs("data",f); put(f,n*4,4);
    for (int i=0; i<n; i++) for (int c=0; c<2; c++) {
        float x=pcm[i][c];
        put(f,(unsigned)(int)lrintf(32767*(x>1 ? 1 : x<-1 ? -1 : x))&0xffff,2);
    }
    assert(!fclose(f));
}

// Level, loudest tenth of a second, DC, energy in octave bands, loss in mono
// and the share of the side below 150 Hz. A click is a step far above the usual
// ones around it, so the largest step is set against that hundredth of a second.
static void measure(const char *name, const char *what, int n) {
    static const float edge[PARTS+1]={20,80,200,500,1200,3000,6000,12000,24000};
    double sum=0, mid=0, dc=0, peak=0, loud=0, part=0, band[PARTS]={0}, low=0, lowside=0, total=0, centre=0;
    int over=0;
    for (int i=0; i<n; i++) {
        double l=pcm[i][0], r=pcm[i][1], x=(l*l+r*r)/2, m=(l+r)/2;
        assert(isfinite(l) && isfinite(r));
        sum+=x; mid+=m*m; dc+=m;
        peak=fmax(peak,fmax(fabs(l),fabs(r)));
        over+=fabs(l)>=1 || fabs(r)>=1;
        part+=x;
        if (i%4800==4799) { loud=fmax(loud,part/4800); part=0; }
    }
    static double re[FFT], im[FFT];
    for (int at=0; at+FFT<=n; at+=FFT) {
        // Left in the real part and right in the imaginary one.
        for (int i=0; i<FFT; i++) { double w=.5-.5*cos(2*PI*i/FFT); re[i]=w*(pcm[at+i][0]+pcm[at+i][1]); im[i]=w*(pcm[at+i][0]-pcm[at+i][1]); }
        fft(re,im);
        for (int k=1; k<FFT/2; k++) {
            double a=re[k], b=im[k], c=re[FFT-k], d=im[FFT-k], hz=k*(double)RATE/FFT;
            double m=((a+c)*(a+c)+(b-d)*(b-d))/4, s=((b+d)*(b+d)+(c-a)*(c-a))/4;
            for (int j=0; j<PARTS; j++) if (hz>=edge[j] && hz<edge[j+1]) band[j]+=m+s;
            total+=m+s; centre+=hz*(m+s);
            if (hz<150) { low+=m+s; lowside+=s; }
        }
    }
    double click=0;
    for (int i=480; i+480<n; i+=240) for (int c=0; c<2; c++) {
        double most=0, all=1e-9;
        for (int k=i-480; k<i+480; k++) { double d=fabs(pcm[k+1][c]-pcm[k][c]); all+=d*d; most=fmax(most,d); }
        // Only steps that could be heard count.
        if (most>.02) click=fmax(click,most/sqrt(all/960));
    }
    printf("%-22s %5.1fs peak %5.1f rms %6.1f loud %6.1f dc %.5f mono %4.1f lowside %4.1f%% centre %5.0f step %4.1f over %d |",name,n/(double)RATE,db(peak),db(sqrt(sum/n)),
           db(sqrt(loud)),dc/n,db(sqrt(mid/(sum+1e-20))),low ? 100*lowside/low : 0,centre/(total+1e-20),click,over);
    for (int j=0; j<PARTS; j++) printf(" %3.0f",100*band[j]/(total+1e-20));
    puts("");
    // How it rises and falls: the level of each quarter of a second.
    if (getenv("SHAPE")) {
        for (int i=0; i+RATE/4<=n; i+=RATE/4) {
            double x=0;
            for (int k=i; k<i+RATE/4; k++) x+=pcm[k][0]*pcm[k][0]+pcm[k][1]*pcm[k][1];
            printf(" %.0f",db(sqrt(x*2/RATE)));
        }
        puts("");
    }
    if (list) fprintf(list,"| %s.wav | %s | %.0f s | %.1f | %.1f | %.0f |\n",name,what,n/(double)RATE,db(peak),db(sqrt(sum/n)),centre/(total+1e-20));
}

static void finish(const char *name, const char *what, int n) {
    if (folder) wav(name,n);
    measure(name,what,n);
}

// One sound by itself, straight from its maker.
enum { RAIN_LIGHT, RAIN_HARD, WIND, SURF, WASH, PEBBLES, STREAM, POUR, FOGHORN, STRUCK, STORMS };
static void alone(int kind, int form, float km, float force, int seconds, const char *name, const char *what) {
    song_init(&song);
    song.seed=79;
    song.source[0].param[SOURCE_TYPE]=kind==STORMS || kind<=WIND ? THUNDERSTORM : kind==STREAM || kind==POUR || kind==STRUCK ? BAMBOO : SEASHORE;
    song.volume[0]=100;
    engine_init(&e,&song,&bank);
    memset(pcm,0,sizeof pcm);
    Bolt b;
    storm_bolt(&song,0,1,BOLT_STEPS_MAX,&b);
    int hits=0;
    for (int at=0; at<seconds*RATE; at+=CONTROL) {
        double s=at/(double)RATE;
        float bed[BEDS]={0};
        bool on=s<seconds-1.5;
        if (kind==RAIN_LIGHT) bed[BED_RAIN]=.25f*on;
        if (kind==RAIN_HARD) bed[BED_RAIN]=on;
        if (kind==WIND) bed[BED_WIND]=.8f*on;
        if (kind==STREAM) bed[BED_STREAM]=.5f*on;
        if (kind==SURF || kind==WASH || kind==PEBBLES) {
            // One wave every five seconds.
            float u=fmod(s,5), left=u<2 ? 0 : 1-(u-2)/3;
            if (kind!=PEBBLES) bed[BED_SURF]=on*(u<2 ? .5f*powf(u/2,4) : left*left);
            if (kind!=PEBBLES) bed[BED_WASH]=on*(u<2 ? 0 : .75f*powf(left,1.5f));
            if (kind!=SURF) bed[BED_PEBBLES]=on*(u<2 ? 0 : fminf(1,2*left));
        }
        if (kind<=STREAM) { foley_beds(&e,0,form,bed); foley_surf(&e,0,.7f,0); }
        else if (s>=hits*(double)(kind==STRUCK ? .9 : kind==POUR ? 2.5 : seconds)) {
            float f=force ? force : .25f+.25f*(hits%4);
            if (kind==STRUCK) foley_knock(&e,0,(int[]){57,60,64,67,72}[hits%5],f,0,form);
            if (kind==POUR) foley_pour(&e,0,f);
            if (kind==FOGHORN) foley_horn(&e,0,43,1.9f);
            if (kind==STORMS) foley_thunder(&e,0,f,km,form,&b);
            hits++;
        }
        foley_block(&e,0,pcm+at,CONTROL);
    }
    finish(name,what,seconds*RATE);
}

static int *with(const char *name) {
    for (int i=0; i<PRESETS; i++) if (!strcmp(name,preset[i].name)) {
        song.instrument[0]=preset_sound(i);
        return song.source[0].param;
    }
    assert(0);
    return NULL;
}

static void scene(int type, int mode) {
    song_init(&song);
    song.seed=79; song.bpm=92; song.scale=DORIAN; song.root=50; song.enabled=1; song.volume[0]=100; song.send[0][1]=22;
    int *p=with(type==BAMBOO ? "Marimba" : type==SEASHORE ? "Moon harp" : "Warm mist");
    p[SOURCE_TYPE]=type;
    p[type==BAMBOO ? TUBE_NOTES : type==SEASHORE ? SEA_NOTES : STORM_NOTES]=mode!=1;
    p[type==BAMBOO ? TUBE_SOUNDS : type==SEASHORE ? SEA_SOUNDS : STORM_SOUNDS]=mode!=0;
    if (type==SEASHORE) { p[SEA_TO]=SEA_STORM+1; p[SEA_OVER]=12; }
    if (type==THUNDERSTORM) { p[STORM_FAR]=8; p[STORM_TO]=0; p[STORM_OVER]=14; p[STORM_BUILD]=12; }
    engine_init(&e,&song,&bank);
    engine_play(&e,0,0,EMPTY);
    int n=45*RATE;
    for (int at=0; at<n; at+=512) engine_render(&e,pcm[at],512<n-at ? 512 : n-at);
    char name[64], what[128];
    const char *tool=type==BAMBOO ? "bamboo" : type==SEASHORE ? "seashore" : "thunderstorm";
    const char *means=type==BAMBOO ? "Three tubes on the beat" : type==SEASHORE ? "From a breeze to a storm" : "From eight kilometres to right here";
    snprintf(name,sizeof name,"tool-%s-%s",tool,(const char *[]){"notes","sounds","both"}[mode]);
    snprintf(what,sizeof what,"%s, %s",means,(const char *[]){"notes only","sounds only","notes and sounds"}[mode]);
    finish(name,what,n);
}

// A storm that comes from far away and stays, with every kind of thunder.
static void storm(void) {
    song_init(&song);
    song.seed=79; song.bpm=92; song.scale=DORIAN; song.root=50; song.enabled=1; song.volume[0]=100;
    int *p=with("Warm mist"), n=100*RATE;
    p[SOURCE_TYPE]=THUNDERSTORM; p[STORM_NOTES]=0; p[STORM_SOUNDS]=1; p[STORM_THUNDER]=THUNDER_MIXED;
    p[STORM_FAR]=11; p[STORM_TO]=0; p[STORM_OVER]=26; p[STORM_BUILD]=10; p[STORM_RAIN]=60;
    engine_init(&e,&song,&bank);
    engine_play(&e,0,0,EMPTY);
    for (int at=0; at<n; at+=512) engine_render(&e,pcm[at],512<n-at ? 512 : n-at);
    finish("storm-mixed","Mixed: from eleven kilometres to right here, all three thunders",n);
}

static double seconds(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec*1e-9; }

// Nanoseconds a sample for one track, best of a few runs.
static void cost(int type, int mode, int light) {
    song_init(&song);
    song.enabled=1;
    int *p=song.source[0].param;
    p[SOURCE_TYPE]=type;
    p[type==BAMBOO ? TUBE_NOTES : type==SEASHORE ? SEA_NOTES : STORM_NOTES]=mode&1;
    p[type==BAMBOO ? TUBE_SOUNDS : type==SEASHORE ? SEA_SOUNDS : STORM_SOUNDS]=mode>>1;
    p[type==BAMBOO ? TUBE_DETAIL : type==SEASHORE ? SEA_DETAIL : STORM_DETAIL]=light ? DETAIL_LIGHT : DETAIL_FULL;
    if (type==BAMBOO) { p[TUBE_COUNT]=6; p[TUBE_FILL]=1; }
    if (type==SEASHORE) p[SEA_WEATHER]=SEA_STORM;
    if (type==THUNDERSTORM) { p[STORM_FAR]=0; p[STORM_BUILD]=4; p[STORM_THUNDER]=THUNDER_BOLT; p[STORM_RAIN]=100; }
    double best=1e9, worst=0;
    for (int run=0; run<5; run++) {
        engine_init(&e,&song,&bank);
        engine_play(&e,0,0,EMPTY);
        double sum=0, most=0;
        for (int i=0; i<1200; i++) {
            double from=seconds();
            engine_render(&e,pcm[0],512);
            double took=seconds()-from;
            sum+=took;
            if (i>20 && took>most) most=took;
        }
        best=fmin(best,sum);
        worst=run ? fmin(worst,most) : most;
    }
    printf("%-13s %-7s %-6s mean %6.1f ns/sample, busiest block %6.1f ns/sample\n",type==BAMBOO ? "Bamboo" : type==SEASHORE ? "Seashore" : "Thunderstorm",
           (const char *[]){"silent","notes","sounds","both"}[mode],light ? "light" : "full",best*1e9/(1200*512),worst*1e9/512);
}

int main(int argc, char **argv) {
    if (argc>1 && !strcmp(argv[1],"--cost")) {
        for (int type=BAMBOO; type<=THUNDERSTORM; type++) {
            for (int mode=0; mode<4; mode++) cost(type,mode,0);
            cost(type,2,1);
        }
        return 0;
    }
    if (argc>1) {
        folder=argv[1];
        char path[1024];
        snprintf(path,sizeof path,"%s/LIST.md",folder);
        list=fopen(path,"w");
        if (!list) { perror(path); return 1; }
        fputs("# TF79: sounds to listen to\n\nNobody has listened to these yet. Levels are in dB below full scale, the middle\nof the spectrum is in Hz. 48 kHz, 16 bit, stereo. `tool-` files hold a whole tool.\n\n"
              "| File | What it is | Length | Peak | Mean level | Middle |\n|---|---|---|---|---|---|\n",list);
    }
    static const char *const knock[]={"bamboo","tube","stone"}, *const thunder[]={"rolling","bolt","deep"};
    static const char *const knocks[]={"Bamboo: air in the tube and its wall","Tube: a short pipe, struck","Stone: a hard clack with a thud, bounces"};
    static const char *const thunders[]={"noise that swells and sinks","one clap for each step of the bolt","low resonances under a falling tone"};
    alone(RAIN_LIGHT,0,0,0,10,"rain-light","Light rain");
    alone(RAIN_HARD,0,0,0,10,"rain-hard","Hard rain");
    alone(WIND,0,0,0,14,"wind","Wind in gusts");
    alone(SURF,0,0,0,16,"wave","Three waves, one every five seconds, without stones");
    alone(WASH,0,0,0,16,"wave-pebbles","The same waves running back over pebbles");
    alone(PEBBLES,0,0,0,16,"pebbles","Only the pebbles");
    alone(STREAM,0,0,0,10,"trickle","Water running into a tube");
    alone(POUR,0,0,0,10,"pour","A tube empties, four times, fuller each time");
    alone(FOGHORN,0,0,0,5,"foghorn","The foghorn");
    for (int k=0; k<3; k++) {
        char name[64], what[128];
        snprintf(name,sizeof name,"knock-%d-%s",k+1,knock[k]);
        alone(STRUCK,k,0,0,10,name,knocks[k]);
        for (int far=0; far<3; far++) {
            snprintf(name,sizeof name,"thunder-%d-%s-%s",k+1,thunder[k],(const char *[]){"near","middle","far"}[far]);
            snprintf(what,sizeof what,"%c%s, %s",thunder[k][0]-32,thunder[k]+1,(const char *[]){"right here","3 km away","9 km away"}[far]);
            alone(STORMS,k,(float[]){0,3,9}[far],1,9,name,far ? what : (snprintf(what,sizeof what,"%c%s, right here: %s",thunder[k][0]-32,thunder[k]+1,thunders[k]),what));
        }
    }
    for (int type=BAMBOO; type<=THUNDERSTORM; type++) for (int mode=0; mode<3; mode++) scene(type,mode);
    storm();
    if (list) {
        fputs("\nBamboo is the first knock. Mixed is the first thunder: `storm-mixed.wav`.\n",list);
        assert(!fclose(list));
    }
    return 0;
}
