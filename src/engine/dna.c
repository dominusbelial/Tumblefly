// SPDX-License-Identifier: GPL-3.0-or-later
// Codons use TCAG in the first, second and third positions, as in the sketch.
#include "tools.h"
#include "dna_data.h"
#include <math.h>
#include <string.h>

const char *const dna_name[]={"PHIX174 D","PHIX174 G","PHIX174 J","SPIDER SILK","COLLAGEN",
    "JELLYFISH GLOW","HAEMOGLOBIN","INSULIN","CHROMOSOME END","FROM FILE"};
const char *const dna_about[]={"HELPS BUILD THE SHELL","MAKES SHELL SPIKES",
    "PACKS THE VIRUS DNA","MAKES DRAGLINE SILK","STRENGTHENS TISSUE",
    "EMITS GREEN LIGHT","CARRIES OXYGEN","CONTROLS BLOOD SUGAR",
    "PROTECTS THE ENDS","PRIVATE COPY IN SONG"};
static const char code[]="FFLLSSSSYY**CC*WLLLLPPPPHHQQRRRRIIIMTTTTNNKKSSRRVVVVAAAADDEEGGGG";
static const char order[]="RKNDQEHPYWSTGAMCFLVI";
#define GENE(a) {a,a##_size}
static const struct { const uint8_t *data; int n; } library[DNA_FILE]={
    GENE(phix_d),GENE(phix_g),GENE(phix_j),GENE(silk),GENE(collagen),
    GENE(gfp),GENE(hbb),GENE(insulin),GENE(telomere)
};
#undef GENE

const char *dna_amino(char symbol) {
    static const char *const name[]={"ARGININE","LYSINE","ASPARAGINE","ASPARTATE","GLUTAMINE",
        "GLUTAMATE","HISTIDINE","PROLINE","TYROSINE","TRYPTOPHAN","SERINE","THREONINE",
        "GLYCINE","ALANINE","METHIONINE","CYSTEINE","PHENYLALANINE","LEUCINE","VALINE","ISOLEUCINE"};
    const char *a=symbol ? strchr(order,symbol) : NULL;
    return a ? name[a-order] : "STOP";
}

int dna_codons(const Song *song, int gene) {
    return (gene>=DNA_FILE ? song->dna[gene-DNA_FILE].letters : library[gene].n)/3;
}

static int base(const Song *song, int gene, const uint8_t *delta, int i) {
    const uint8_t *data=gene>=DNA_FILE ? song->dna[gene-DNA_FILE].packed : library[gene].data;
    return ((data[i/4]^(delta ? delta[i/4] : 0))>>(2*(i%4)))&3;
}

static char amino(const Song *song, int gene, const uint8_t *delta, int i) {
    return code[16*base(song,gene,delta,i)+4*base(song,gene,delta,i+1)+base(song,gene,delta,i+2)];
}

// E spans bases 178..453 (zero based within D). Other frames are musical
// experiments only. Never read a partial triplet at the end of the file.
static int partner(const Song *song, int t, int gene, int at) {
    int shift=song->source[t].param[DNA_SECOND], i=3*at+shift;
    if (!shift || i+3>3*dna_codons(song,gene)) return 0;
    if (gene==PHIX_D) return at>=59 && at<=150 ? 1 : 0;
    // NEXT must not turn a request for E into an invented harmony.
    return song->source[t].param[DNA_GENE]==PHIX_D ? 0 : shift;
}

static void picture(const Song *song, DnaView *v, const uint8_t *delta) {
    for (int k=0; k<DNA_WINDOW; k+=3) {
        int i=3*((v->at+k/3-4+4*v->count)%v->count);
        bool silent=amino(song,v->gene,delta,i)==amino(song,v->gene,NULL,i);
        for (int j=0; j<3; j++) {
            int b=base(song,v->gene,delta,i+j);
            v->base[k+j]=b;
            v->mark[k+j]=b==base(song,v->gene,NULL,i+j) ? 0 : silent ? 2 : 1;
        }
    }
    v->amino[0]=amino(song,v->gene,delta,3*v->at);
    v->amino[1]=v->offset ? amino(song,v->gene,delta,3*v->at+v->offset) : 0;
}

void dna_preview(const Song *song, int t, DnaView *v, int at) {
    const Source *src=song->source+t;
    int gene=src->param[DNA_GENE], n=dna_codons(song,gene);
    if (!n) { gene=PHIX_D; n=phix_d_size/3; }
    *v=(DnaView){.gene=gene,.count=n,.at=at%n,.offset=partner(song,t,gene,at%n)};
    uint8_t h[sizeof hbb]={0};
    if (gene==HBB && src->param[DNA_HBB]) h[19/4]=2u<<(2*(19%4)); // A -> T
    picture(song,v,gene==HBB ? h : NULL);
}

static void restore_letters(Generator *g, const Source *src) {
    memset(g->dna.change,0,sizeof g->dna.change);
    if (g->scene.dna.gene==HBB && src->param[DNA_HBB])
        g->dna.change[19/4]=2u<<(2*(19%4));
}

static void begin(Engine *e, int t, int gene) {
    Generator *g=e->generator+t;
    const Song *song=&e->song;
    const Source *src=song->source+t;
    DnaView *v=&g->scene.dna;
    int count=dna_codons(song,gene), start=src->param[DNA_START]-1, len=src->param[DNA_LENGTH];
    if (!count) { gene=PHIX_D; count=phix_d_size/3; }
    if (start>=count) start=0;
    *v=(DnaView){.gene=gene,.count=count,.at=start};
    g->dna.next=g->dna.begin=start;
    g->dna.end=len && start+len<count ? start+len : count;
    restore_letters(g,src);
    picture(&e->song,v,g->dna.change);
}

void dna_reset(Engine *e, int t) {
    const Source *src=e->song.source+t;
    begin(e,t,src->param[DNA_GENE]);
    grid_seek(e,t,grid_units[src->param[DNA_SPEED]]/6);
}

void dna_edit(Engine *e, int t, const Source *old, bool reseed) {
    const Source *src=e->song.source+t;
    const int *p=src->param, *q=old->param;
    if (reseed || p[DNA_GENE]!=q[DNA_GENE] || p[DNA_START]!=q[DNA_START] ||
        p[DNA_LENGTH]!=q[DNA_LENGTH] || p[DNA_HBB]!=q[DNA_HBB]) generator_reset(e,t);
    else if (grid_moved(e,t,grid_units[p[DNA_SPEED]]/6)) grid_seek(e,t,grid_units[p[DNA_SPEED]]/6);
}

static void change(Generator *g, const Song *song, int i) {
    int shift=2*(i%4), first=random_word(&g->rng)%3;
    uint8_t *p=g->dna.change+i/4, old=*p;
    DnaView *v=&g->scene.dna;
    for (int j=0; j<3; j++) {
        *p=old^((1+(first+j)%3)<<shift);
        if (4*(i/3-g->dna.begin)<g->dna.end-g->dna.begin &&
            amino(song,v->gene,g->dna.change,i-i%3)=='*') continue;
        if (v->gene==PHIX_D && i>=178 && i<247 &&
            amino(song,PHIX_D,g->dna.change,i-(i-178)%3)=='*') continue;
        return;
    }
    *p=old;
}

static void play(Engine *e, int t, int voice, char a) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    const Song *s=&e->song;
    if (a=='P' || (voice && !p[DNA_LEVEL]) || e->frame<g->ready[voice]) return;
    int octave=scale_size(s), span=(octave*p[DNA_RANGE]+1)/2;
    // Allow a whole-period transposition and the upper voice even in 24 EDO.
    if (degree_mode(&s->tuning) && span>129-2*octave) span=129-2*octave;
    int degree=a=='*' ? 0 : (strchr(order,a)-order)*span/20;
    int note=ascending_note(s,degree+voice*octave,span+octave);
    int level=strchr("KRDEH*",a) ? 95 : 76;
    if (voice) level=(level*p[DNA_LEVEL]+99)/100;
    int ticks=grid_units[p[DNA_SPEED]]/TICK_UNITS;
    int gate=a=='*' ? ticks*2 : strchr("VLIFMWA",a) ? ticks+ticks/2 : strchr("NQ",a) ? ticks/2 : ticks*3/4;
    generate_note(e,t,make_step(note,p[PATCH_ID],level,GATE,gate,0),EMPTY);
    g->scene.dna.note[voice]=note;
    g->scene.glow[voice]=1;
    g->ready[voice]=e->frame+RATE/32;
}

void dna_call(Engine *e, int t, bool restore) {
    Generator *g=e->generator+t;
    const Source *src=e->song.source+t;
    DnaView *v=&g->scene.dna;
    char before=v->amino[0];
    if (restore) restore_letters(g,src);
    else change(g,&e->song,3*v->at+random_word(&g->rng)%3);
    picture(&e->song,v,g->dna.change);
    if (before!=v->amino[0]) {
        g->dna.repeat[0]=0;
        g->dna.replay=true;
        if (v->amino[0]=='*') { g->dna.next=g->dna.end; g->dna.breath=true; }
    }
}

// Change each visited letter once per pass. Prepare the one or two shared
// letters ahead of the lower head, so the upper head hears the same bases.
static void step(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Source *src=e->song.source+t;
    const int *p=src->param;
    DnaView *v=&g->scene.dna;
    if (g->dna.breath) {
        g->dna.breath=false;
        v->offset=0;
        v->amino[1]=0;
        return;
    }
    if (g->dna.next>=g->dna.end) {
        if (p[DNA_NEXT]) begin(e,t,v->gene>=TELOMERE ? PHIX_D : v->gene+1);
        g->dna.next=g->dna.begin;
        g->dna.closed=false;
    }
    v->at=g->dna.next++;
    g->dna.replay=false;
    v->offset=g->dna.closed ? 0 : partner(&e->song,t,v->gene,v->at);
    int from=v->at==g->dna.begin ? 3*v->at : g->dna.prepared;
    g->dna.prepared=3*v->at+3+v->offset;
    if (p[DNA_MUTATION]) for (int i=from; i<g->dna.prepared; i++)
        if ((int)(random_word(&g->rng)%100)<p[DNA_MUTATION]) change(g,&e->song,i);
    picture(&e->song,v,g->dna.change);
    char a=v->amino[0];
    play(e,t,0,a);
    if (a=='*') { g->dna.next=g->dna.end; g->dna.breath=true; }
    if (a=='N' || a=='Q') g->dna.repeat[0]=a;
}

// Six lines per codon. A frame shift costs two lines per letter and the
// second note of an N or Q falls three lines after its first.
void dna_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    DnaView *v=&g->scene.dna;
    for (int i=0; i<6 && e->tempo_clock>=g->grid.due; i++) {
        int line=g->grid.line%6;
        if (!line) step(e,t);
        if (v->offset && line==2*v->offset) {
            char a=v->amino[1];
            play(e,t,1,a);
            if (a=='*') g->dna.closed=true;
            if (a=='N' || a=='Q') g->dna.repeat[1]=a;
        }
        for (int j=0; j<2; j++) if (g->dna.repeat[j] && line==(j ? g->dna.again : 3)) {
            play(e,t,j,g->dna.repeat[j]);
            g->dna.repeat[j]=0;
        }
        if (v->offset && line==2*v->offset) g->dna.again=(line+3)%6;
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

void dna_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    DnaView *v=&g->scene.dna;
    float x=e->pad[t].x, y=e->pad[t].y;
    bool push=fabsf(x)>.3f || fabsf(y)>.3f;
    if (pad_flick(e,t,push,!push)) dna_call(e,t,y< -fabsf(x));
    if (g->dna.replay && e->frame>=g->ready[0]) {
        play(e,t,0,v->amino[0]);
        g->dna.replay=false;
    }
    for (int j=0; j<2; j++) dim_light(g->scene.glow+j,5);
    double part=(e->tempo_clock-g->grid.last)/(double)(g->grid.due-g->grid.last+1);
    v->part=((g->grid.line+5)%6+fmin(1,part))/6;
    float *out=e->input+dna_base(t);
    out[DNA_POSITION]=v->at/(float)v->count;
    out[DNA_WATER]=v->amino[0]=='*' ? 0 : (strchr(order,v->amino[0])-order)/19.f;
}
