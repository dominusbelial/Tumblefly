// SPDX-License-Identifier: GPL-3.0-or-later
// Run from the repo root. Measure stereo master output, including soft clip.
#include "../src/engine/presets.h"
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <unistd.h>

enum { WINDOW=RATE*4/10, HOP=RATE/20, SPEAKER_MIN=-24 };
static Engine e;
static Song s;
static Bank bank;
#ifndef METER_SECONDS
#define METER_SECONDS 27
#endif
enum { MAX_FRAMES=METER_SECONDS*RATE };
static float out[2*MAX_FRAMES];

typedef struct { double x1,x2,y1,y2; } State;
typedef struct { double b0,b1,b2,a1,a2; } Filter;
typedef struct { double peak, full, small; } Level;

static double filter(State *s, Filter f, double x) {
    double y=f.b0*x+f.b1*s->x1+f.b2*s->x2-f.a1*s->y1-f.a2*s->y2;
    s->x2=s->x1; s->x1=x; s->y2=s->y1; s->y1=y;
    return y;
}

static double loudness(int start, int end, bool small) {
    // BS.1770 at 48 kHz. For the small-speaker proxy, precede K weighting
    // with a first-order 150 Hz high-pass. No measured device response.
    _Static_assert(RATE==48000,"recalculate K weighting");
    const Filter shelf={1.53512485958697,-2.69169618940638,1.19839281085285,-1.69065929318241,.73248077421585};
    const Filter roll={1,-2,1,-1.99004745483398,.99007225036621};
    double g=tan(3.141592653589793*150/RATE), a=1/(1+g);
    const Filter hp={a,-a,0,(g-1)*a,0};
    State h[2]={0}, k[2]={0}, r[2]={0};
    double energy[WINDOW/HOP]={0}, best=0;
    for (int i=0; i<end; i++) {
        int j=(i/HOP)%(WINDOW/HOP);
        if (!(i%HOP)) energy[j]=0;
        for (int c=0; c<2; c++) {
            double x=out[2*i+c];
            if (small) x=filter(h+c,hp,x);
            double y=filter(r+c,roll,filter(k+c,shelf,x));
            energy[j]+=y*y;
        }
        if (i+1>=start+WINDOW && !((i+1)%HOP)) {
            double sum=0;
            for (int b=0; b<WINDOW/HOP; b++) sum+=energy[b];
            if (sum>best) best=sum;
        }
    }
    return -.691+10*log10(best/WINDOW);
}

static Level measure(int n, int start, int end) {
    double peak=0;
    for (int i=0; i<2*n; i++) {
        if (!isfinite(out[i])) return (Level){NAN,NAN,NAN};
        peak=fmax(peak,fabs(out[i]));
    }
    return (Level){20*log10(peak),loudness(start,end,false),loudness(start,end,true)};
}

// Use the kit's part order, independent of display names. The Drums group
// starts with the three original hits, followed by one of each drum model.
static int target(int id) {
    int cat=preset[id].category;
    if (id>=COLD_TREMOLO && id<=SHORT_STACK) {
        if (id<=GLASS_CLEAN) return -18;
        if (id==METAL_KICK) return -16;
        if (id<=TOM18) return -19;
        return id==X_HAT || id==DARK_BOW || id==PING_BOW ? -24 : -22;
    }
    if (cat==CAT_ROCK) {
        if (id==NATURAL_KICK) return -16;
        if (id==ROCK_PEDAL || id==BRIGHT_RIDE) return -24;
        if (id==ROCK_OPEN || id==BRIGHT_CRASH1 || id==BRIGHT_CRASH2) return -22;
        return -19;
    }
    if (cat==CAT_BASS) return -16;
    if (cat==CAT_PAD || cat==CAT_TEXTURE || cat==CAT_FX) return -20;
    if (id==MARACAS) return -24;
    if (id==FURRUCO) return -16;
    if (id==CARRACA) return -22;
    if (id==TAMBORA) return -19;
    if (cat==CAT_DRUMS) {
        const int goals[DRUMS]={-16,-19,-24,-22,-19,-19,-22,-22};
        int model=id==OLD_KICK ? KICK : id==OLD_SNARE ? SNARE : id==HAT ? CLOSED_HAT : preset[id].extra[0];
        return goals[model];
    }
    if (cat>=CAT_808 && cat<=CAT_LIVE) {
        int list[ALL_PRESETS];
        if (preset_group(&bank,cat,list)!=5) return 0;
        if (id==list[0]) return -16;
        if (id==list[2]) return cat==CAT_GLITCH ? -22 : -24;
        if (id==list[4] && cat!=CAT_808) return -22;
        return -19;
    }
    return -18; // Includes pitched bells in Mallet.
}

static void reset(void) {
    song_init(&s);
    s.enabled=1;
    s.volume[0]=80;
    memset(s.send,0,sizeof s.send);
}

static Level single(int id, bool paired, bool bass) {
    reset();
    s.instrument[0]=preset_sound(id);
    if (id==ARPA && bass) s.instrument[0].param[TRIM]=4;
    if (paired) s.amp[0]=amp_preset[matching_amp(id)];
    int cat=preset[id].category;
    bool pad=cat==CAT_PAD, weather=cat==CAT_TEXTURE && id>=PRESETS;
    int hold=weather ? 7*RATE : pad ? 3*RATE : RATE*8/10;
    int n=weather || pad ? hold+RATE : 2*RATE;
    engine_init(&e,&s,&bank);
    note_on(&e,0,bass || cat==CAT_BASS ? 36 : 60,0,100);
    engine_render(&e,out,hold);
    note_off(&e,0);
    engine_render(&e,out+2*hold,n-hold);
    return measure(n,pad ? RATE*3/2 : 0,pad || weather ? hold : n);
}

// Solo the actual T3 pattern from the Sounds regression test. Keep its
// velocities and tom fill. Five-piece kits use the same hat on both lanes.
static bool kits(bool check, bool save) {
    char error[128];
    if (!song_load(&s,"app/songs/sounds.tfly",error,sizeof error)) {
        fprintf(stderr,"Sounds: %s\n",error);
        return false;
    }
    s.enabled=1<<2;
    s.volume[2]=80;
    memset(s.send,0,sizeof s.send);
    int n=(int)((int64_t)song_bars(&s)*4*60*RATE/s.bpm);
    if (n<WINDOW || n>MAX_FRAMES) return false;
    int drums[ALL_PRESETS];
    if (preset_group(&bank,CAT_DRUMS,drums)!=3+DRUMS+(SHORT_STACK+1-METAL_KICK)+4) return false;
    bool ok=true;
    int count=2+categories(&bank)-CAT_808;
    for (int k=0; k<=count; k++) {
        int cat=k<2 ? CAT_DRUMS : CAT_808+k-2;
        int part[ALL_PRESETS];
        if (k==count) {
            cat=CAT_DRUMS;
            memcpy(part,(int[]){METAL_KICK,METAL_SNARE,X_HAT,TOM12,SHORT_STACK},5*sizeof(int));
        } else if (cat==CAT_DRUMS) {
            for (int j=0; j<3; j++) part[j]=drums[3*k+j];
            part[3]=drums[3+TOM];
            part[4]=drums[3+RIM];
        } else if (preset_group(&bank,cat,part)!=(cat==CAT_ROCK ? 13 : 5)) return false;
        const int patch[]={2,8,9,12,11};
        for (int j=0; j<5; j++) s.instrument[patch[j]]=preset_sound(part[j]);
        s.instrument[10]=cat==CAT_ROCK ? preset_sound(ROCK_OPEN) :
                         cat==CAT_DRUMS ? preset_sound(drums[3+OPEN_HAT]) : s.instrument[9];
        engine_init(&e,&s,&bank);
        engine_play(&e,0,0,EMPTY);
        engine_render(&e,out,n);
        Level l=measure(n,0,n);
        printf("kit\t%s\t%s\t-\t-\t-\t%.2f\t%.2f\t%.2f\t-15\n",preset[part[0]].name,
               category_name[cat],l.peak,l.full,l.small);
        if (check && (!isfinite(l.full) || l.peak>=0 || fabs(l.full+15)>1.5)) {
            fprintf(stderr,"%s pattern outside level limits\n",preset[part[0]].name);
            ok=false;
        }
        if (save && isfinite(l.full)) {
            static int16_t pcm[2*MAX_FRAMES];
            for (int j=0; j<2*n; j++) pcm[j]=out[j]*32767;
            char file[64];
            snprintf(file,sizeof file,"build/kit-%d.wav",k);
            remove(file);
            if (!sample_save(&(Sample){RATE,2,n,pcm},file)) { perror(file); return false; }
        }
    }
    return ok;
}

int main(int argc, char **argv) {
    bool check=false, required=false, save=false;
    for (int i=1; i<argc; i++) {
        if (!strcmp(argv[i],"--check")) check=true;
        else if (!strcmp(argv[i],"--require-pack")) required=true;
        else if (!strcmp(argv[i],"--kits")) save=true;
        else { fprintf(stderr,"Usage: %s [--check] [--require-pack] [--kits]\n",argv[0]); return 2; }
    }
    song_init(&s);
    if (!bank_load(&bank,"app/samples",&s) || !bank.slot[0].pcm || !bank.slot[1].pcm) {
        fprintf(stderr,"Missing factory samples in app/samples\n");
        bank_free(&bank);
        return 2;
    }
    if (!pack_load(&bank,"build")) {
        if (required || !access("build/soundpack",F_OK)) {
            fprintf(stderr,"Missing or incomplete build/soundpack\n");
            bank_free(&bank);
            return 2;
        }
        fprintf(stderr,"Optional pack absent. Checking built-ins only. Run make soundpack for all presets.\n");
    }
    int failed=0, count=bank.pack ? ALL_PRESETS : PRESETS;
    puts("id\tname\tcategory\tkind\tgain\ttrim\tpeak\tLUFSm\tHP150\ttarget");
    for (int i=0; i<count; i++) {
        Instrument a=preset_sound(i);
        int goal=target(i);
        if (matching_amp(i)!=EMPTY) {
            Level wet=single(i,true,false);
            printf("amp\t%s\t%s\tAmp\t-\t-\t%.2f\t%.2f\t%.2f\t%d\n",
                   preset[i].name,category_name[preset[i].category],wet.peak,wet.full,wet.small,goal);
            if (!isfinite(wet.full) || !isfinite(wet.small) || fabs(wet.full-goal)>1.5 ||
                wet.peak>=0 || (goal==-16 && wet.small<SPEAKER_MIN)) {
                if (check) fprintf(stderr,"%s AMP outside limits (%.2f vs %d, HP150 %.2f)\n",
                                   preset[i].name,wet.full,goal,wet.small);
                failed++;
            }
        }
        if (i==CELLO || i==VIOLONE || i==BASSOON || i==CONTRABASSOON || i==TROMBONE ||
            i==ARPA || i==THEORBO || i==ALTO_GUITAR || (i>=TIMPANI && i<=TIMPANI_HARD)) {
            Level low=single(i,false,true);
            printf("C2\t%s\t%s\t%s\t-\t-\t%.2f\t%.2f\t%.2f\t-16\n",
                   preset[i].name,category_name[preset[i].category],i==ARPA ? "Pluck +4" : a.orch.model==ORCH_COURSES ? "Courses" : i>=TIMPANI ? "Kettle" : i==TROMBONE ? "Lip" : i>=SOPRANINO ? "Reed" : "Bow",low.peak,low.full,low.small);
            if (!isfinite(low.full) || !isfinite(low.small) || low.peak>=0 ||
                fabs(low.full+16)>1.5 || low.small<SPEAKER_MIN) {
                if (check) fprintf(stderr,"%s outside C2 bass limits\n",preset[i].name);
                failed++;
            }
        }
        Level l=single(i,false,false);
        printf("%d\t%s\t%s\t%s\t%d\t%d\t%.2f\t%.2f\t%.2f\t%d\n",i,preset[i].name,
               category_name[preset[i].category],type_name[a.param[TYPE]],a.param[GAIN],a.param[TRIM],
               l.peak,l.full,l.small,goal);
        if (!isfinite(l.full) || !isfinite(l.small) || l.peak>=0 || fabs(l.full-goal)>1.5 ||
            (goal==-16 && l.small<SPEAKER_MIN)) {
            if (check) fprintf(stderr,"%s outside level limits (%.2f vs %d, HP150 %.2f)\n",preset[i].name,l.full,goal,l.small);
            failed++;
        }
    }
    // The two-hand probe sums two independent -22 hands (+3 dB).
    static const struct { int id, key, goal; const char *label; } pads[]={
        {MARACAS,61,-24,"hit61"},{MARACAS,62,-24,"hit62"},{MARACAS,63,-24,"hit63"},
        {MARACAS,64,-22,"hit64"},{MARACAS,65,-22,"hit65"},{MARACAS,66,-22,"hit66"},
        {MARACAS,67,-22,"hit67"},{MARACAS,66,-19,"both"},
        {CARRACA,61,-22,"scrape"},{TAMBORA,61,-22,"aro"}
    };
    for (unsigned i=0; i<sizeof pads/sizeof *pads; i++) {
        int id=pads[i].id, key=pads[i].key, goal=pads[i].goal, hold=RATE*8/10;
        reset();
        s.instrument[0]=preset_sound(id);
        engine_init(&e,&s,&bank);
        note_on(&e,0,key,0,100);
        if (id==MARACAS && goal==-19) note_on(&e,0,65,0,100);
        engine_render(&e,out,hold);
        note_off(&e,0);
        engine_render(&e,out+2*hold,2*RATE-hold);
        Level l=measure(2*RATE,0,2*RATE);
        printf("%s\t%s\tDrums\t%s\t-\t-\t%.2f\t%.2f\t%.2f\t%d\n",pads[i].label,
               preset[id].name,id==MARACAS ? "Shaker" : "Perc",l.peak,l.full,l.small,goal);
        if (!isfinite(l.full) || !isfinite(l.small) || l.peak>=0 || fabs(l.full-goal)>1.5) {
            if (check) fprintf(stderr,"%s probe %d outside level limits\n",preset[id].name,key);
            failed++;
        }
    }
    bool ok=kits(check,save);
    bank_free(&bank);
    return !ok || (check && failed) ? 1 : 0;
}
