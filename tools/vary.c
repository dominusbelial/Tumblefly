// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/engine/engine.h"
#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <time.h>

static Song input, output, one;

static void usage(void) {
    fprintf(stderr,"vary in.tfly --seed N [--groups all|key,tempo,...] [--amount small|medium|wild]\n"
                   "     [--scope song|track:3|sound:10|phrase:23|chain:20|scene:G|tool:2]\n"
                   "     [--lock 1,3] [--drums 2] [--group-seed sounds=42] [-o out.tfly] [--wav out.wav]\n");
    exit(2);
}
static uint32_t number(const char *s) {
    char *end;
    errno=0;
    unsigned long x=strtoul(s,&end,10);
    if (errno || *s<'0' || *s>'9' || *end || x>UINT32_MAX) usage();
    return x;
}
static int lookup(const char *s, const char *const *names, int n) {
    for (int i=0; i<n; i++) if (!strcasecmp(s,names[i])) return i;
    usage();
    return 0;
}
static void scope(Variation *v, char *s) {
    static const char *const names[]={"song","track","sound","phrase","chain","scene","tool"};
    char *arg=strchr(s,':');
    if (arg) *arg++=0;
    v->scope=lookup(s,names,VS_COUNT);
    v->id=0;
    if (!v->scope) { if (arg) usage(); return; }
    if (!arg || !*arg) usage();
    if (v->scope==VS_TRACK || v->scope==VS_TOOL) {
        unsigned n=number(arg+(*arg=='T' || *arg=='t'));
        if (!n || n>TRACKS) usage();
        v->id=n-1;
    } else if (v->scope==VS_SCENE) {
        if (arg[1]) usage();
        v->id=(*arg>='a' ? *arg-'a' : *arg-'A');
    } else {
        if (strlen(arg)>(v->scope==VS_PHRASE ? 3u : 2u) || arg[strspn(arg,"0123456789abcdefABCDEF")]) usage();
        v->id=strtol(arg,NULL,16);
    }
    if (!vary_valid(*v)) usage();
}
static unsigned mask(char *s, bool tracks) {
    if (!strcasecmp(s,"all")) return tracks ? TRACK_MASK : V_ALL;
    if (!strcasecmp(s,"none")) return 0;
    unsigned m=0;
    for (char *p=strtok(s,","); p; p=strtok(NULL,",")) {
        if (tracks) {
            unsigned i=number(p+(*p=='T' || *p=='t'));
            if (!i || i>TRACKS) usage();
            m|=1u<<(i-1);
        } else m|=1u<<lookup(p,vary_group,V_GROUPS);
    }
    if (!m) usage();
    return m;
}

static double render(const char *wav) {
    static Bank bank;
    static Engine engine;
    const char *base=getenv("TUMBLEFLY_DATA");
    if (!base || !*base) base="app";
    char path[4096];
    snprintf(path,sizeof path,"%s/samples",base);
    if (!bank_load(&bank,path,&output)) return -1;
    snprintf(path,sizeof path,"%s/instruments",base);
    map_scan(&bank,path);
    if (map_missing(&bank,&output) || (song_needs_pack(&output) &&
        !pack_load(&bank,base) && !pack_load(&bank,"build"))) {
        fprintf(stderr,"Missing mapped instrument or sound pack\n");
        return -1;
    }
    Plan plan;
    output.output[LENGTH_MODE]=WHOLE_SONG;
    output.output[STEMS]=0;
    output.output[SAMPLE_RATE]=0;
    output.output[BIT_DEPTH]=1;
    if (!export_plan(&output,0,&plan)) return -1;
    engine_init(&engine,&output,&bank);
    clock_t start=clock();
    bool ok=export_wav(&engine,wav,&plan,NULL,NULL);
    double cpu=100.*(clock()-start)/CLOCKS_PER_SEC*plan.rate/plan.frames;
    bank_free(&bank);
    return ok ? cpu : -1;
}

int main(int argc, char **argv) {
    Variation v={.amount=V_MEDIUM,.groups=V_DEFAULT};
    const char *dest=NULL, *wav=NULL;
    bool seeded=false;
    for (int i=2; i<argc; i+=2) {
        if (i+1>=argc) usage();
        char *k=argv[i], *x=argv[i+1];
        if (!strcmp(k,"--seed")) { v.seed=number(x); seeded=true; }
        else if (!strcmp(k,"--scope")) scope(&v,x);
        else if (!strcmp(k,"--amount")) v.amount=lookup(x,vary_amount,3);
        else if (!strcmp(k,"--groups")) v.groups=mask(x,false);
        else if (!strcmp(k,"--lock")) v.locks=mask(x,true);
        else if (!strcmp(k,"--drums")) v.drums=mask(x,true);
        else if (!strcmp(k,"--group-seed")) {
            char *eq=strchr(x,'=');
            if (!eq) usage();
            *eq++=0;
            int g=lookup(x,vary_group,V_GROUPS);
            v.overrides|=1u<<g;
            v.group[g]=number(eq);
        } else if (!strcmp(k,"-o") || !strcmp(k,"--out")) dest=x;
        else if (!strcmp(k,"--wav")) wav=x;
        else usage();
    }
    if (!seeded) usage();
    char err[128], path[4096], name[256];
    if (!song_load(&input,argv[1],err,sizeof err)) { fprintf(stderr,"%s\n",err); return 1; }
    if (v.scope==VS_SCENE && v.id>=input.arrangement.count) usage();
    v.groups&=vary_groups(v.scope);
    const char *file=strrchr(argv[1],'/');
    snprintf(name,sizeof name,"%s",file ? file+1 : argv[1]);
    char *ext=strrchr(name,'.');
    if (ext) *ext=0;
    if (!dest) {
        snprintf(path,sizeof path,"%s-v%u.tfly",name,v.seed);
        dest=path;
    }
    const char *title=!strcmp(name,"tutorial") ? "Slip Angle" : name;
    song_variation(&input,&output,v,title);
    if (!strcmp(dest,argv[1]) || !song_save(&output,dest)) { fprintf(stderr,"Cannot write %s\n",dest); return 1; }
    if (!wav) return 0;
    double cpu=render(wav);
    if (cpu<0) { fprintf(stderr,"Cannot render %s\n",wav); return 1; }
    const char *keys[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    const char *scale[SCALES]={"chromatic","major","minor","Dorian","Phrygian","Lydian","major pent","minor pent",
        "Hirajoshi","whole","Mixolydian","Locrian","harmonic minor","melodic minor","blues","In Sen","Iwato","Pelog",
        "Phrygian dominant","Hungarian minor","dim HW","dim WH"};
    printf("%u | %s %s | %d | %.2f%% | ",v.seed,keys[output.root%12],degree_mode(&output.tuning) ?
           tuning_name[output.tuning.id] : scale[output.scale],output.bpm,cpu);
    bool any=false;
    for (int i=0; i<V_GROUPS; i++) if (v.groups&(1u<<i)) {
        Variation single=v;
        single.groups=1u<<i;
        song_variation(&input,&one,single,title);
        size_t start=offsetof(Song,bpm);
        if (!memcmp((char *)&one+start,(char *)&input+start,sizeof one-start)) continue;
        printf("%s%s",any ? ", " : "",vary_group[i]);
        any=true;
    }
    puts(any ? "" : "none");
}
