// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/platform/queue.h"
#include <assert.h>
#include <string.h>
#include <math.h>

static Engine e;
static Song song, copy;
static Queue queue;
static float a[8*RATE], b[8*RATE];

static void start(void) {
    engine_init(&e,&song,NULL);
    engine_play(&e,0,0,EMPTY);
}

static void frames(int n) {
    float block[512];
    while (n>0) {
        engine_render(&e,block,n>256 ? 256 : n);
        n-=256;
    }
}

static void read_file(const char *text, int count) {
    FILE *f=fopen("build/test.fna","wb");
    assert(f && fwrite(text,1,strlen(text),f)==strlen(text) && !fclose(f));
    DnaFile *d=song.dna+(song.source[0].param[DNA_GENE]-DNA_FILE);
    assert(!!dna_read(d,"build/test.fna")==!count);
    if (count) assert(d->letters==count);
}

static void files(void) {
    song_init(&song);
    song.enabled=1;
    Source *s=song.source;
    s->param[SOURCE_TYPE]=DNA;
    s->param[DNA_GENE]=DNA_FILE;
    read_file("",0);
    read_file("Nna",0);
    read_file("BAD",0);
    read_file(">a\nCauGNNuaa\r>long\r\nttATGAaA\rAUGuuuTag",15);
    DnaView v;
    dna_preview(&song,0,&v,1);
    assert(v.amino[0]=='K');
    read_file("ttagggNn",6);
    dna_preview(&song,0,&v,0);
    assert(v.amino[0]=='L');
    FILE *f=fopen("build/test.fna","wb");
    assert(f);
    for (int i=0; i<35000; i++) fputc('c',f);
    fclose(f);
    assert(!dna_read(song.dna,"build/test.fna") && song.dna->letters==DNA_LETTERS);
    f=fopen("build/test.fna","ab");
    assert(f); fputc(0,f); fclose(f);
    DnaFile d;
    assert(dna_read(&d,"build/test.fna"));
    f=fopen("build/test.fna","wb");
    assert(f && !fseek(f,1024*1024,SEEK_SET)); fputc('A',f); fclose(f);
    assert(dna_read(&d,"build/test.fna"));
    assert(scene_add(&song,0)==0);
    s->param[DNA_GENE]++;
    read_file("ATGCAAGAGTAA",12);
    song.mod[1][FROM]=dna_base(0)+DNA_WATER;
    char error[80];
    assert(song_save(&song,"build/test-dna.tfly"));
    remove("build/test.fna");
    assert(song_load(&copy,"build/test-dna.tfly",error,sizeof error));
    assert(!memcmp(&copy,&song,sizeof song));
    start();
    engine_render(&e,a,RATE);
    engine_init(&e,&copy,NULL);
    engine_play(&e,0,0,EMPTY);
    engine_render(&e,b,RATE);
    assert(e.serial && !memcmp(a,b,2*RATE*sizeof(float)));
    f=fopen("build/test-dna.tfly","r");
    FILE *broken=fopen("build/broken-dna.tfly","w+");
    assert(f && broken);
    char line[256];
    while (fgets(line,sizeof line,f)) if (strncmp(line,"#tf-bases",9)) fputs(line,broken);
    fclose(f);
    rewind(broken);
    assert(!song_read(&copy,broken,error,sizeof error));
    assert(!memcmp(&copy,&song,sizeof song));
    const char *bad[]={"0 3 0 ff","0 3 0 0g","0 3 0 0000","0 3 1 00","16 3 0 00",
        "0 2 0 00","0 30003 0 00","0 6 0 00","0 3 0 00\n#tf-bases 0 3 0 00"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        f=fopen("build/broken-dna.tfly","w+");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n"
            "#tf-dna -1 0 33 9 1 0 1 5 0 58 0 0 0\n#tf-bases %s\nend\n",bad[i]);
        rewind(f);
        assert(!song_read(&copy,f,error,sizeof error) && !memcmp(&song,&copy,sizeof song));
    }
}

static void limits(void) {
    song_init(&song);
    song.enabled=1;
    int *p=song.source->param;
    p[SOURCE_TYPE]=DNA;
    p[DNA_GENE]=DNA_FILE;
    p[DNA_RANGE]=8;
    song.root=60;
    song.tuning=tuning_builtin(EDO24,440);
    read_file("CGTATTATT",9);
    for (int shift=1; shift<=2; shift++) {
        p[DNA_SECOND]=shift;
        start();
        frames(1);
        DnaView *v=&e.generator->scene.dna;
        assert(v->amino[0]=='R' && v->offset==shift && (unsigned)v->note[0]<128);
        frames(shift*4000);
        assert(v->note[1]>0 && v->note[1]<128);
        frames(24000-shift*4000);
        assert(!v->offset && v->amino[0]=='I' && v->note[0]<128);
    }
    read_file("GGC",3);
    start();
    frames(RATE);
    assert(e.generator->scene.dna.count==1 && !e.generator->scene.dna.offset);
    remove("build/test.fna");
}

static void heads(void) {
    char error[80];
    assert(song_load(&song,"build/dna.tfly",error,sizeof error));
    song.rhythm.swing=0;
    song.enabled=1;
    int *p=song.source->param;
    DnaView *v=&e.generator->scene.dna;
    start();
    frames(59*12000);
    assert(!v->offset && !v->note[1]);
    frames(4000);
    assert(v->at==59 && v->offset==1 && v->amino[1]=='M' && !v->note[1]);
    frames(1);
    assert(v->note[1]==scale_note(&song,14));
    frames(91*12000);
    assert(v->at==150 && v->amino[1]=='*');
    frames(2*12000);
    assert(v->at==152 && v->amino[0]=='*' && !v->offset);
    frames(12000);
    assert(v->at==152);
    frames(12000);
    assert(!v->at && v->amino[0]=='M');
    p[DNA_NEXT]=1;
    start(); frames(154*12000+1);
    assert(v->gene==PHIX_G && !v->offset);
    p[DNA_NEXT]=0;
    p[DNA_GENE]=HBB; p[DNA_START]=7;
    start(); frames(1); assert(v->amino[0]=='E');
    p[DNA_HBB]=1;
    start(); frames(1); assert(v->amino[0]=='V' && v->mark[13]==1);
    p[DNA_GENE]=COLLAGEN;
    for (int i=0; i<dna_codons(&song,COLLAGEN); i+=3) {
        DnaView d;
        dna_preview(&song,0,&d,i);
        assert(d.amino[0]=='G');
    }
    p[DNA_GENE]=PHIX_J; p[DNA_LENGTH]=2; p[DNA_NEXT]=1;
    start(); frames(24001); assert(v->gene==SILK);
}

static void mutations(void) {
    int *p=song.source->param;
    p[DNA_GENE]=PHIX_D; p[DNA_NEXT]=0; p[DNA_START]=1; p[DNA_LENGTH]=16;
    p[DNA_MUTATION]=100;
    start(); engine_render(&e,a,4*RATE);
    start(); engine_render(&e,b,4*RATE);
    assert(!memcmp(a,b,sizeof a));
    song.seed++;
    start(); engine_render(&e,b,4*RATE);
    assert(memcmp(a,b,sizeof a));
    bool stop=false;
    for (int i=0; i<256; i++) {
        DnaView *v=&e.generator->scene.dna;
        if (v->amino[0]=='*') { assert(v->at>=4); stop=true; }
        frames(12000);
    }
    assert(stop);
    p[DNA_MUTATION]=0;
    p[DNA_GENE]=TELOMERE;
    start(); frames(12001);
    DnaView *v=&e.generator->scene.dna;
    Command c={.type=CALL_TOOL,.track=0,.row=DNA};
    bool silent=false;
    for (int i=0; i<64; i++) {
        assert(enqueue(&queue,c,NULL)); process_commands(&queue,&e);
        int changed=0;
        for (int k=12; k<15; k++) {
            changed+=!!v->mark[k];
            if (v->mark[k]==2) { assert(v->amino[0]=='G'); silent=true; }
        }
        assert(changed==1);
        c.restore=true;
        assert(enqueue(&queue,c,NULL)); process_commands(&queue,&e);
        assert(!v->mark[12] && !v->mark[13] && !v->mark[14]);
        c.restore=false;
    }
    assert(silent && !memcmp(song.source,e.song.source,sizeof(Source)));
}

int main(void) {
    files();
    limits();
    heads();
    mutations();
    puts("DNA files, scenes, reading frames, mutation and restore passed");
}
