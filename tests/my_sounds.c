// SPDX-License-Identifier: GPL-3.0-or-later
#define _POSIX_C_SOURCE 200809L
#include "../src/ui/my_sounds.h"
#include "../src/engine/presets.h"
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

static MySounds list;
static Bank bank;
static Song song, loaded;
static Engine engine;
static Instrument patch[TYPES];

static void playable(Instrument a) {
    song.instrument[0]=a;
    engine_init(&engine,&song,&bank);
    note_on(&engine,0,60,0,100);
    float out[4096];
    engine_render(&engine,out,2048);
    assert(engine.peak[0]>.001f);
}

static void round_trip(void) {
    for (int i=0; i<TYPES; i++) {
        Instrument *a=&patch[i];
        *a=default_instrument;
        a->param[TYPE]=i;
        if (i==ENSEMBLE) a->orch=preset_sound(VIOLA_AMORE).orch;
        if (i==PLUCK) { a->piece.amount=76; a->snap=90; }
        if (i==NOISE) a->orch=preset_sound(MARACAS).orch;
        if (i==DRUM) { a->param[DRUM_MODEL]=OPEN_HAT; a->piece=(Piece){CHINA,2,35,60}; }
        a->param[PAN]=-35;
        a->param[FILTER_TYPE]=i%FILTERS;
        for (int j=SECTION_SPREAD; j<PARAMS; j++) a->param[j]=param_max[j]-1;
        if (uses_sample(i)) a->param[SLOT]=2;
        if (i==SAMPLE) a->slices=(SliceMap){3,{0,100,200,400}};
        char name[NAME_LEN+1];
        sound_suggest(&list,type_name[i],name);
        assert(!sound_save(&list,name,a,&bank));
        song.instrument[i]=*a;
    }
    Instrument multi=patch[SAMPLE];
    multi.slices=(SliceMap){0};
    multi.param[ZONES]=4;
    multi.param[SLOT2]=0;
    multi.param[SLOT3]=1;
    assert(!sound_save(&list,"ZONES",&multi,&bank));
    for (int i=PRESETS; i<ALL_PRESETS; i++) {
        Instrument a=preset_sound(i);
        a.param[FILTER_TYPE]=LADDER;
        a.param[ROOT_NOTE]=53;
        char name[24];
        snprintf(name,sizeof name,"PACK %d",i);
        assert(!sound_save(&list,name,&a,&bank));
    }
    sounds_scan(&list);
    assert(list.count==TYPES+1+ALL_PRESETS-PRESETS);
    for (int i=0; i<list.count; i++) {
        MySound *sound=list.item+i;
        if (i) assert(strcmp(sound[-1].name,sound->name)<0);
        Instrument a;
        const char *warning=sound_load(sound,&a,&bank);
        if (a.param[SLOT]>=SAMPLES) {
            int id=atoi(sound->name+5);
            Instrument expected=preset_sound(id);
            expected.param[FILTER_TYPE]=LADDER;
            expected.param[ROOT_NOTE]=53;
            assert(warning && strstr(warning,"PACK MISSING") && !memcmp(&a,&expected,sizeof a));
            if (id==PRESETS) playable(a);
            bank.pack=true;
            assert(!sound_load(sound,&a,&bank) && !memcmp(&a,&expected,sizeof a));
            bank.pack=false;
        } else {
            const Instrument *expected=!strcmp(sound->name,"ZONES") ? &multi : &patch[a.param[TYPE]];
            assert(!warning && !memcmp(expected,&a,sizeof a));
        }
    }
    MySound *zones=&list.item[sound_find(&list,"ZONES")];
    assert(!strcmp(zones->sample[0].file,"Field take.wav") && !strcmp(zones->sample[3].file,"03.wav"));
    Instrument a;
    strcpy(bank.file[3],"other.wav");
    assert(strstr(sound_load(zones,&a,&bank),"CHANGED") && a.param[TYPE]==TRIANGLE);
    bank.file[3][0]=0;
    bank.slot[3].pcm[0]^=1;
    assert(strstr(sound_load(zones,&a,&bank),"CHANGED"));
    bank.slot[3].pcm[0]^=1;
    bank.slot[3].pcm=NULL;
    assert(strstr(sound_load(zones,&a,&bank),"MISSING") && a.param[TYPE]==TRIANGLE);
    playable(a);
    assert(sound_save(&list,"GONE",&multi,&bank));
    bank.slot[3]=bank.slot[1];
    assert(!sound_load(zones,&a,&bank) && !memcmp(&a,&multi,sizeof a));
    song.instrument[0]=patch[0];
    song.instrument[TYPES]=multi;
    song.instrument[TYPES+1]=preset_sound(PRESETS);
    assert(song_save(&song,"embedded.tfly"));
    while (list.count) assert(!sound_delete(&list,0));
    assert(!rmdir("sounds"));
    char error[96];
    assert(song_load(&loaded,"embedded.tfly",error,sizeof error));
    assert(!memcmp(loaded.instrument,song.instrument,sizeof song.instrument));
    assert(!unlink("embedded.tfly"));
    for (int id=REQUINTO; id<=TAMBORA; id++) {
        Instrument expected=preset_sound(id);
        if (plucked(&expected)) expected.snap=83;
        assert(!sound_save(&list,"EXTRA",&expected,&bank));
        sounds_scan(&list);
        assert(list.count==1 && !sound_load(list.item,&a,&bank));
        assert(!memcmp(&a,&expected,sizeof a));
        assert(!sound_delete(&list,0) && !rmdir("sounds"));
    }
}

static void bow_files(void) {
    Instrument a=preset_sound(VIOLIN_SECTION);
    assert(!sound_save(&list,"BOW",&a,&bank));
    FILE *f=fopen("sounds/0001.tfs","r");
    char data[1024]={0};
    assert(f && fread(data,1,sizeof data,f)>0 && feof(f) && !fclose(f));
    char *line=strstr(data,"\norch ");
    assert(line);
    *line=0;
    const char *bad[]={"orch 1 0 45 22 0 4 100 0","orch 1 0 45 22 0 1 100",
        "orch 1 0 45 22 0 1 100 0\norch 1 0 45 22 0 1 100 0",
        "piece 7 0 0\norch 1 0 45 22 0 1 100 0"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        f=tmpfile();
        assert(f && fprintf(f,"%s\n%s\nslices 0\nend\n",data,bad[i])>0);
        rewind(f);
        MySound entry;
        assert(!sound_read(&entry,"bad.tfs",fileno(f)));
        fclose(f);
    }
    assert(!sound_delete(&list,0) && !rmdir("sounds"));
}

static void bad_files(void) {
    assert(!sound_save(&list,"ORIGINAL",&patch[CHIP],&bank));
    assert(!link("sounds/0001.tfs","sounds/duplicate.tfs"));
    assert(!symlink("0001.tfs","sounds/link.tfs"));
    assert(!mkfifo("sounds/pipe.tfs",0600));
    FILE *f=fopen("sounds/big.tfs","w");
    assert(f && !fseek(f,4096,SEEK_SET) && fputc('x',f)!=EOF && !fclose(f));
    f=fopen("sounds/0001.tfs","r");
    char data[1024]={0};
    assert(f && fread(data,1,sizeof data,f)>0 && feof(f) && !fclose(f));
    memcpy(strstr(data,"ORIGINAL"),"BAD FILE",8);
    char *tail=strstr(data,"\nslices");
    assert(tail);
    *tail=0;
    const char *invalid[]={"\nslices 0\nend\nextra","\nslices 999999999999999999999",
                           "\nslices 1 0 30\nend\n","\nslices -1\nend\n","\nslices 0\n"};
    for (unsigned i=0; i<sizeof invalid/sizeof *invalid; i++) {
        f=fopen("sounds/bad.tfs","w");
        assert(f && fprintf(f,"%s%s",data,invalid[i])>0 && !fclose(f));
        sounds_scan(&list);
        assert(list.count==1);
    }
    const char *bad[]={"duplicate","link","pipe","big","bad","0001"};
    for (int i=0; i<6; i++) {
        char path[64];
        snprintf(path,sizeof path,"sounds/%s.tfs",bad[i]);
        assert(!unlink(path));
    }
    sounds_scan(&list);
    assert(!list.count);
    assert(!rmdir("sounds"));
}

int main(void) {
    song_init(&song);
    assert(sample_load(&bank.slot[0],"app/samples/00.wav") && sample_load(&bank.slot[1],"app/samples/01.wav"));
    bank.slot[2]=bank.slot[0];
    bank.slot[3]=bank.slot[1];
    strcpy(bank.file[2],"Field take.wav");
    char dir[]="build/sounds-XXXXXX";
    assert(mkdtemp(dir) && !chdir(dir));
    assert(!pack_load(&bank,"."));
    round_trip();
    bow_files();
    for (int i=SOPRANINO; i<PRESETS; i++) {
        Instrument patch=preset_sound(i);
        assert(!sound_save(&list,"ORCHESTRA",&patch,&bank));
        sounds_scan(&list);
        assert(list.count==1 && !memcmp(&patch,&list.item[0].patch,sizeof patch));
        assert(!sound_delete(&list,0));
    }
    assert(!rmdir("sounds"));
    bad_files();
    assert(!sound_save(&list,"B",&patch[FM],&bank));
    assert(!sound_save(&list,"A",&patch[SAW],&bank));
    assert(sound_rename(&list,0,"B") && sound_save(&list,"B",&patch[FM],&bank));
    assert(!sound_rename(&list,0,"Z"));
    sounds_scan(&list);
    assert(sound_find(&list,"Z")==1 && list.item[1].patch.param[TYPE]==SAW);
    assert(!rename("sounds","away"));
    assert(sound_rename(&list,1,"OTHER") && sound_delete(&list,1) && list.count==2);
    assert(!rename("away","sounds"));
    for (int i=list.count; i<SOUND_LIMIT; i++) {
        char name[NAME_LEN+1];
        sound_suggest(&list,"long name here",name);
        assert(!sound_save(&list,name,&patch[FM],&bank));
    }
    sounds_scan(&list);
    assert(list.count==SOUND_LIMIT && !strcmp(sound_save(&list,"FULL",&patch[FM],&bank),SOUND_FULL));
    while (list.count) assert(!sound_delete(&list,0));
    assert(!rmdir("sounds") && !chdir("../..") && !rmdir(dir));
    bank.slot[2]=bank.slot[3]=(Sample){0};
    bank_free(&bank);
    puts("My Sounds: all engines, slices, packs, sample identity, fallback, song independence, bad files and limit passed");
}
