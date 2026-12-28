// SPDX-License-Identifier: GPL-3.0-or-later
// make dna-listen. Keep the patch and tempo fixed for the comparison.
#include "../src/engine/engine.h"
#include <math.h>
#include <assert.h>
#include <stdlib.h>

static Engine e;
static Song song;
static int last, intervals, repeats, hits;

void __real_generate_note(Engine *, int, Step, int);
void __wrap_generate_note(Engine *engine, int t, Step step, int stream) {
    if (hits++) { intervals+=abs(step.note-last); repeats+=step.note==last; }
    last=step.note;
    __real_generate_note(engine,t,step,stream);
}

static void put(FILE *f, unsigned x, int bytes) {
    while (bytes--) { fputc(x&255,f); x>>=8; }
}

static void render(FILE *list, const char *name, int seconds, bool rising) {
    int n=seconds*RATE, rests=0, at=-1;
    char path[96];
    snprintf(path,sizeof path,"listen/%s.wav",name);
    FILE *f=fopen(path,"wb");
    assert(f);
    fputs("RIFF",f); put(f,36+n*4,4); fputs("WAVEfmt ",f); put(f,16,4); put(f,1,2); put(f,2,2);
    put(f,RATE,4); put(f,RATE*4,4); put(f,4,2); put(f,16,2); fputs("data",f); put(f,n*4,4);
    hits=intervals=repeats=0;
    engine_init(&e,&song,NULL);
    engine_play(&e,0,0,EMPTY);
    double sum=0, peak=0;
    for (int i=0; i<n; i+=128) {
        float audio[256];
        if (rising) e.song.source[0].param[DNA_MUTATION]=100*i/(n-128);
        engine_render(&e,audio,128);
        const DnaView *v=&e.generator[0].scene.dna;
        if (at!=v->at) { rests+=v->amino[0]=='P'; at=v->at; }
        for (int k=0; k<256; k++) {
            float x=audio[k];
            if (n-i<RATE) x*=(n-i-k/2)/(float)RATE;
            assert(isfinite(x) && fabs(x)<1);
            sum+=x*x;
            peak=fmax(peak,fabs(x));
            put(f,(unsigned)lrintf(32767*x),2);
        }
    }
    assert(!fclose(f) && hits>1 && sum>0);
    fprintf(list,"| [%s](%s.wav) | %d | %.2f | %d | %.2f | %.1f | %.3f | %.3f |\n",
        name,name,seconds,hits/(double)seconds,rests,intervals/(hits-1.),100.*repeats/(hits-1),peak,sqrt(sum/(2*n)));
}

int main(void) {
    static const char *const name[]={"phiX-D-E","phiX-G","phiX-J","silk","collagen","glow","haemoglobin","insulin","chromosome-end"};
    char error[128];
    assert(song_load(&song,"build/dna.tfly",error,sizeof error));
    FILE *list=fopen("listen/LIST.md","w");
    assert(list);
    fputs("<!-- SPDX-License-Identifier: GPL-3.0-or-later -->\n# DNA listening copies\n\n"
        "Nobody has listened yet. Stereo 48 kHz PCM16 with a one-second fade. "
        "All solos use Moon harp at 120 BPM. Only D includes the real upper voice. "
        "Mutation rises from 0 to 100% on a 16-codon loop. The example adds collagen on marimba. "
        "Rests count prolines on the first head. Intervals and repeats compare consecutive attacks across voices.\n\n"
        "| Take | Seconds | Notes/s | Rests | Mean absolute semitones | Repeat % | Peak | RMS |\n"
        "|---|---:|---:|---:|---:|---:|---:|---:|\n",list);
    render(list,"DNA",40,false);
    song.enabled=1;
    int *p=song.source[0].param;
    for (int i=0; i<DNA_FILE; i++) {
        p[DNA_GENE]=i; p[DNA_SECOND]=i==PHIX_D;
        render(list,name[i],30,false);
    }
    p[DNA_GENE]=HBB; p[DNA_HBB]=1;
    render(list,"haemoglobin-GTG",30,false);
    p[DNA_GENE]=PHIX_D; p[DNA_LENGTH]=16;
    render(list,"mutation",32,true);
    return fclose(list)!=0;
}
