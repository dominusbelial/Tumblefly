// SPDX-License-Identifier: GPL-3.0-or-later
// Mix the second instrument into a song of tools/gamemusic.c and make a loop of it: what rings on after the
// last bar is added to the first bars, so the end runs into the start without a gap.
// Run: gamemusic_mix SONG.f32 SONG.notes VOICE.f32 VOICE.txt SHOT_DIR SECOND_DB OUT.f32
// Audio files are 48 kHz stereo floats, shots are mono. VOICE.txt has a line "voice note seconds start" for
// every recorded note; the recording starts with a marker one note before time zero.
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

enum { RATE=48000, MAX_NOTES=4096, COMBS=8 };
typedef struct { float *x; long n; } Audio; // n floats
typedef struct { int voice, note; double seconds; long at; float gain; } Take;
static Take take[MAX_NOTES];
static int takes;

static Audio load(const char *path) {
    Audio a={0};
    FILE *f=fopen(path,"rb");
    if (!f) { perror(path); exit(1); }
    fseek(f,0,SEEK_END); a.n=ftell(f)/4; rewind(f);
    a.x=malloc((a.n+4)*sizeof *a.x);
    if (fread(a.x,4,a.n,f)!=(size_t)a.n) exit(1);
    fclose(f);
    return a;
}

// Every voice at the same loudness in its first tenth of a second. Louder parts come from the notes' own level.
static float even(const float *x, long n, int stride) {
    double e=0;
    long k=0, last=n<RATE/10 ? n : RATE/10;
    for (long i=0; i<last; i++, k++) e+=x[i*stride]*x[i*stride];
    return e>0 ? .12/sqrt(e/k) : 0;
}

int main(int argc, char **argv) {
    if (argc!=8) { fprintf(stderr,"Usage: gamemusic_mix SONG.f32 SONG.notes VOICE.f32 VOICE.txt SHOT_DIR SECOND_DB OUT.f32\n"); return 2; }
    Audio song=load(argv[1]), voice=load(argv[3]);
    long marker=RATE/2, frames=song.n/2;
    float top=0;
    for (long i=marker; i<3*RATE; i++) top=fmaxf(top,fabsf(voice.x[2*i]));
    while (fabsf(voice.x[2*marker])<.3f*top) marker++;
    FILE *f=fopen(argv[4],"r");
    if (!f) { perror(argv[4]); return 1; }
    double at;
    while (takes<MAX_NOTES && fscanf(f,"%d %d %lf %lf",&take[takes].voice,&take[takes].note,&take[takes].seconds,&at)==4) take[takes++].at=marker+(long)(at*RATE);
    fclose(f);
    for (int i=0; i<takes; i++) take[i].gain=even(voice.x+2*take[i].at+1,RATE/10,2);

    long room=frames+8*RATE;
    float *dry=calloc(2*room,sizeof *dry), *send=calloc(room,sizeof *send);
    if (!(f=fopen(argv[2],"r"))) { perror(argv[2]); return 1; }
    char line[256], name[32];
    double seconds=0;
    int played=0;
    while (fgets(line,sizeof line,f)) {
        double t, d; int note, level, pan, wet;
        if (sscanf(line,"end %lf",&seconds)==1) continue;
        if (sscanf(line,"%lf %lf %31s %d %d %d %d",&t,&d,name,&note,&level,&pan,&wet)!=7) { fprintf(stderr,"Bad line %s",line); return 1; }
        const float *x; long n; int stride; float gain;
        Audio shot={0};
        if (name[0]>='0' && name[0]<='9') {
            const Take *a=NULL;
            for (int i=0; i<takes; i++) if (take[i].voice==atoi(name) && take[i].note==note && fabs(take[i].seconds-d)<.002) a=take+i;
            if (!a) { fprintf(stderr,"No recording of voice %s note %d %.3f s\n",name,note,d); return 1; }
            x=voice.x+2*a->at; stride=2; gain=a->gain;
            n=(long)((d+(d<1 ? .8 : 1.5))*RATE);
            if (a->at+n>voice.n/2) n=voice.n/2-a->at;
        } else {
            char path[4096];
            snprintf(path,sizeof path,"%s/%s.f32",argv[5],name);
            shot=load(path); x=shot.x; stride=1; n=shot.n; gain=even(x,n,1);
        }
        float loud=gain*level/100.f*(level/100.f), angle=(pan+100)/200.f*1.5707963f;
        long start=(long)llround(t*RATE), out=d<1 ? RATE/8 : RATE/3;
        for (long i=0; i<n && start+i<room; i++) {
            float v=x[i*stride]*loud;
            if (i>n-out) v*=(n-i)/(float)out;
            dry[2*(start+i)]+=v*cosf(angle)*1.414f; dry[2*(start+i)+1]+=v*sinf(angle)*1.414f;
            send[start+i]+=v*wet/100.f;
        }
        free(shot.x);
        played++;
    }
    fclose(f);

    // A small plain reverb, different on each side.
    static const int size[COMBS]={1687,1601,2053,2251,1499,1787,2137,2399};
    float *wet=calloc(2*room,sizeof *wet);
    for (int side=0; side<2; side++) for (int c=0; c<COMBS; c++) {
        int n=size[c]+side*37;
        float *line=calloc(n,sizeof *line), dull=0;
        for (long i=0; i<room; i++) {
            float y=line[i%n];
            dull+=(y-dull)*.45f;
            line[i%n]=send[i]+dull*.84f;
            wet[2*i+side]+=(c&1 ? -y : y)*.32f;
        }
        free(line);
    }

    long loop=(long)llround(seconds*RATE);
    float add=powf(10,atof(argv[6])/20);
    float *out=calloc(2*loop,sizeof *out);
    double a=0, b=0;
    for (long i=0; i<room; i++) for (int k=0; k<2; k++) {
        float first=i<frames ? song.x[2*i+k] : 0, second=(dry[2*i+k]+wet[2*i+k])*add;
        a+=first*first; b+=second*second;
        out[2*(i%loop)+k]+=first+second;
    }
    if (!(f=fopen(argv[7],"wb")) || fwrite(out,4,2*loop,f)!=(size_t)(2*loop) || fclose(f)) { perror(argv[7]); return 1; }
    printf("%s: %d notes, second instrument %.1f dB against the song, loop %.3f s\n",argv[2],played,10*log10(b/a),seconds);
    return 0;
}
