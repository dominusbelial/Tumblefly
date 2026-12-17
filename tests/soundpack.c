// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

static Engine e;
static Song song, loaded;
static Bank bank;
static int16_t pcm[2*RATE*10];
static float out[2*256];

static float render(int frames, int *pos) {
    float max=0, stem=0;
    while (frames) {
        int n=frames>256 ? 256 : frames;
        engine_render(&e,out,n);
        for (int j=0; j<2*n; j++) {
            assert(isfinite(out[j]) && fabsf(out[j])<1 && *pos<(int)(sizeof pcm/sizeof *pcm));
            max=fmaxf(max,fabsf(out[j]));
            pcm[(*pos)++]=(int16_t)(32767*out[j]);
        }
        for (int c=0; c<2; c++) {
            assert(!e.stem[1][c] && isfinite(e.stem[0][c]) && fabsf(e.stem[0][c])<1);
            stem=fmaxf(stem,fabsf(e.stem[0][c]));
        }
        frames-=n;
    }
    if (max>.01f) assert(stem>.00001f);
    return max;
}

static void preview(int id) {
    Instrument a=preset_sound(id);
    int *p=a.param, pos=0;
    float peak=0;
    engine_init(&e,&song,&bank);
    e.song.instrument[0]=a;
    for (int z=0; z<p[ZONES]; z++) {
        int root=p[zone_slot(z)+1];
        note_on(&e,0,root,0,100);
        int hold=p[ZONES]==4 ? RATE : p[LOOP_ON] ? 8*RATE : RATE*2;
        float level=render(hold,&pos);
        assert(level>.005f);
        peak=fmaxf(level,peak);
        note_off(&e,0);
    }
    render(RATE,&pos);
    // Exercise every sustain through a wrap, including the very high notes.
    if (p[LOOP_ON]) for (int z=0; z<p[ZONES]; z++) {
        engine_init(&e,&song,&bank);
        e.song.instrument[0]=a;
        note_on(&e,0,p[zone_slot(z)+1],0,100);
        const Sample *s=&bank.slot[p[zone_slot(z)]];
        int frames=(int)((int64_t)s->frames*RATE/s->rate)+RATE/4;
        while (frames>0) {
            int n=frames>256 ? 256 : frames;
            engine_render(&e,out,n);
            frames-=n;
        }
        int scratch=pos;
        assert(render(RATE/4,&scratch)>.001f);
    }
    char path[128];
    snprintf(path,sizeof path,"build/soundpack-preview/%02d-%s.wav",id-PRESETS,preset[id].name);
    for (char *c=path; *c; c++) if (*c==' ') *c='-';
    remove(path);
    assert(sample_save(&(Sample){RATE,2,pos/2,pcm},path));
    printf("PACK %-14s peak %.4f\n",preset[id].name,peak);
}

static void malformed(void) {
    static const char *bad[]={"#tf-pack -1 0 1", "#tf-pack -1 0 -1", "#tf-pack -1 0 68",
                              "#tf-pack -1 0 75", "#tf-pack 0 0 4", "#tf-pack -1 64 0",
                              "#tf-pack -1 0", "#tf-pack -1 0 0 0", "#tf-pack -1 0 0\n#tf-pack -1 0 0"};
    for (size_t j=0; j<sizeof bad/sizeof *bad; j++) {
        FILE *f=fopen("build/pack-invalid.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 0 1\ninst 0 %d",TRIANGLE);
        Instrument a=preset_sound(PRESETS);
        for (int i=1; i<FILTER_TYPE; i++) fprintf(f," %d",a.param[i]>param_max[i] ? 0 : a.param[i]);
        fprintf(f,"\n%s\nend\n",bad[j]);
        assert(!fclose(f));
        char error[96];
        assert(!song_load(&loaded,"build/pack-invalid.tfly",error,sizeof error));
    }
}

int main(int argc, char **argv) {
    (void)argv;
    song_init(&song);
    song.enabled=1;
    assert(!song_needs_pack(&song));
    assert(sample_load(&bank.slot[SAMPLES-1],"app/samples/00.wav"));
    int16_t *user=bank.slot[SAMPLES-1].pcm;
    assert(!pack_load(&bank,"build/absent") && !bank.pack);
    int list[ALL_PRESETS], slots=0;
    assert(!preset_group(&bank,CAT_LIVE,list));
    for (int i=PRESETS; i<ALL_PRESETS; i++) {
        Instrument a=preset_sound(i);
        int *p=a.param;
        assert(p[TYPE]==SAMPLE && preset_id(&a)==i && preset_category(&a)==preset[i].category);
        assert(p[SLOT]==SAMPLES+slots && (p[ZONES]==4 || p[ZONES]==1));
        for (int k=0; k<128; k++) {
            int z=sample_zone(p,k);
            assert(z>=0 && z<p[ZONES] && p[zone_slot(z)]==p[SLOT]+z);
            for (int j=0; j<p[ZONES]; j++)
                assert(abs(k-p[zone_slot(z)+1])<=abs(k-p[zone_slot(j)+1]));
        }
        slots+=p[ZONES];
        song.instrument[i-PRESETS]=a;
    }
    assert(slots==PACK_SAMPLES && song_needs_pack(&song));
    for (int i=0; i<SAMPLES; i++) assert(!sample_reserved(&song,i));
    song.instrument[0].param[FILTER_TYPE]=HP;
    song.instrument[0].param[CUTOFF]=300;
    song.instrument[0].param[SPLIT2]++;
    song.order[0][0]=song.chain[0][0]=0;
    song.phrase[0][0][0]=make_step(60,0,90,NONE,0,0);
    assert(scene_add(&song,0)==0);
    song.arrangement.scene[0].sounds=1;
    char error[128];
    assert(song_save(&song,"build/cc0-pack.tfly") && song_load(&loaded,"build/cc0-pack.tfly",error,sizeof error));
    assert(!memcmp(&song,&loaded,sizeof song));
    for (int i=0; i<INSTRUMENTS; i++) loaded.instrument[i]=default_instrument;
    assert(song_needs_pack(&loaded)); // scene only
    malformed();
    engine_init(&e,&song,&bank);
    note_on(&e,0,60,1,100);
    int pos=0;
    assert(render(RATE/2,&pos)>.01f);
    int16_t fallback[512];
    memcpy(fallback,pcm+pos-512,sizeof fallback);
    puts("Pack zones, scenes, malformed tags, missing-pack tone and slot isolation passed");
    if (argc>1 || !access("build/soundpack/00.wav",F_OK)) {
        assert(pack_load(&bank,"build") && bank.pack);
        assert(preset_group(&bank,CAT_LIVE,list)==5);
        engine_init(&e,&song,&bank);
        note_on(&e,0,60,1,100);
        pos=0;
        assert(render(RATE/2,&pos)>.01f && memcmp(fallback,pcm+pos-512,sizeof fallback));
        for (int i=PRESETS; i<ALL_PRESETS; i++) preview(i);
    }
    assert(bank.slot[SAMPLES-1].pcm==user);
    bank_free(&bank);
}
