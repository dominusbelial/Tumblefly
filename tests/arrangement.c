// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

static Song song, loaded;
static Engine e, outgoing, ref, spare;
static Bank bank;

static void start(Engine *a, Engine *b) {
    engine_init(a,&song,&bank);
    engine_init(b,&song,&bank);
    a->outgoing=b;
    engine_play(a,0,0,EMPTY);
}

static void advance(Engine *a, int n) {
    float out[634];
    while (n>0) {
        int k=n>317 ? 317 : n;
        engine_render(a,out,k);
        for (int i=0; i<2*k; i++) assert(isfinite(out[i]) && fabsf(out[i])<=1);
        n-=k;
    }
}

static SongScene *add(int bars) {
    int id=scene_add(&song,0);
    assert(id>=0);
    SongScene *c=&song.arrangement.scene[id];
    c->bars=bars;
    return c;
}

static void end_mode(void) {
    song_init(&song);
    add(1);
    assert(song.arrangement.loop);
    start(&e,&outgoing);
    advance(&e,96001);
    assert(e.playing && e.revision==2 && !e.finished);
    song.arrangement.loop=0;
    add(1);
    assert(!song.arrangement.loop);
    char error[96];
    assert(song_save(&song,"build/stop.tfly"));
    assert(song_load(&loaded,"build/stop.tfly",error,sizeof error));
    assert(!memcmp(&song,&loaded,sizeof song));
    song=loaded;
    start(&e,&outgoing);
    advance(&e,192001);
    assert(e.finished && !e.playing);
    puts("First capture loops, appending and reloading keep Stop");
}

static void boundaries(void) {
    for (int m=0; m<METERS; m++) {
        song_init(&song);
        song.rhythm.meter=m;
        song.bpm=137;
        song.feel[1]=(Feel){TRIPLET_RATE,65,7,11};
        song.order[0][1]=song.chain[0][0]=0;
        song.phrase[0][0][0]=make_step(60,0,80,TEMPO,212,0);
        uint64_t units=bar_units(&song);
        SongScene *a=add(1);
        song.rhythm=(Rhythm){(m+1)%METERS,0,55,1,12,14,22,1};
        song.feel[1]=(Feel){DOUBLE_RATE,0,0,9};
        song.progression=progressions[0];
        song.bpm=213;
        song.root=60;
        song.scale=MAJOR;
        SongScene *b=add(2);
        b->transpose=2;
        song.arrangement.loop=0;
        start(&e,&outgoing);
        int end=(units+136)/137;
        advance(&e,end);
        assert(!e.slot && e.bpm==137 && e.song.rhythm.meter==m);
        advance(&e,1);
        assert(e.slot==1 && !e.bar_step && e.chord==0 && e.bpm==213 && e.song.root==62);
        assert(!memcmp(&song.rhythm,&e.song.rhythm,sizeof(Rhythm)));
        assert(!memcmp(&song.feel,&e.song.feel,sizeof song.feel));
        assert(e.voice[1][0].note==62 && e.rhythm[1].index==1);
        int rest=(2*bar_units(&song)-(end*137-units)+212)/213;
        advance(&e,rest-1);
        assert(e.playing && e.chord==1);
        advance(&e,1);
        assert(e.finished && !e.playing && e.frame==(unsigned)(end+rest));
        engine_stop(&e);
        assert(!memcmp(&e.song,&song,sizeof song));

        a->bars=0;
        song.arrangement.loop=1;
        start(&e,&outgoing);
        advance(&e,end+500);
        assert(!e.slot);
        scene_queue(&e,1);
        advance(&e,(2*units+136)/137-end-500);
        assert(!e.slot && e.queued==1);
        advance(&e,1);
        assert(e.slot==1 && e.queued==EMPTY);
        advance(&e,rest+1);
        assert(e.playing && !e.slot);
    }
    puts("All six meters, tick carry, overrides, hold, cue, loop, stop, chord and tracker lift passed");
}

static void ramp(void) {
    song_init(&song);
    song.bpm=96;
    SongScene *a=add(1);
    a->transition=SCENE_FILL;
    song.bpm=192;
    SongScene *b=add(3);
    b->ramp=2;
    song.bpm=96;
    SongScene *c=add(1);
    c->ramp=1;
    song.arrangement.loop=0;
    start(&e,&outgoing);
    advance(&e,90000);
    assert(!e.bus.active.flags);
    advance(&e,1);
    assert(e.bus.active.flags&TAPE_STOP);
    advance(&e,29999);
    uint64_t units=0;
    for (int i=0; i<4*96; i++) {
        int bpm=i<192 ? 96+(i+1)/2 : i<288 ? 192 : 192-(i-288);
        int n=(TICK_UNITS-units+bpm-1)/bpm;
        advance(&e,n);
        assert(e.bpm==bpm && !(e.bus.active.flags&TAPE_STOP));
        units+=n*bpm-TICK_UNITS;
    }
    Plan plan;
    assert(export_plan(&song,0,&plan) && plan.bars==5 && plan.music==e.frame);
    advance(&e,1);
    assert(e.finished && e.bpm==96);
    puts("Tape-stop fill and exact two-bar up / one-bar down ramp at every tick passed");
}

static void format(void) {
    song_init(&song);
    song.enabled=129;
    song.send[7][1]=91;
    song.volume[0]=46;
    song.seed=488;
    song.rhythm=(Rhythm){SEVEN_EIGHT,2,65,1,8,9,10,1};
    song.feel[7]=(Feel){QUAD_RATE,73,19,27};
    song.harmony[7]=(Harmony){FOLLOW_BOTH,POWER,ROLE_BASS,3};
    song.progression=progressions[4];
    Source *src=&song.source[7];
    src->param[SOURCE_TYPE]=LOOP;
    src->param[PATCH_ID]=63;
    src->cells[4]=253;
    int loop[]={2,FIT_REPITCH,-1,955,RESTART_BARS,3,78,3,KEY_CHORD,8,1};
    memcpy(src->param+L_LENGTH,loop,sizeof loop);
    Instrument *patch=&song.instrument[63];
    patch->param[TYPE]=SAMPLE;
    patch->param[SLOT]=11;
    patch->slices=(SliceMap){2,{0,420,3210000}};
    song.pad_count[1]=1;
    song.pads[1][0]=63;
    SongScene *first=add(1);
    first->sounds=1;
    first->mute=128;
    first->transition=SCENE_FADE;
    first->fade=3;
    *src=default_source;
    *patch=default_instrument;
    song.feel[7].speed=HALF_RATE;
    for (int i=1; i<SCENES; i++) add(i);
    assert(scene_add(&song,0)==EMPTY);
    Arrangement *a=&song.arrangement;
    a->loop=1;
    for (int j=SCENES; j<ORDER_SLOTS; j++) a->order[a->length++]=j%SCENES;
    char error[100];
    assert(sample_reserved(&song,11));
    assert(song_save(&song,"build/scenes.tfly"));
    assert(song_load(&loaded,"build/scenes.tfly",error,sizeof error));
    assert(!memcmp(&song,&loaded,sizeof song));
    start(&e,&outgoing);
    advance(&e,1);
    assert(e.generator[7].scene.type==LOOP && e.bus.active.mute==128 && e.bus.mute[7]==1);
    assert(e.song.send[7][1]==91 && e.song.instrument[63].slices.frame[2]==3210000);
    advance(&e,84000);
    assert(e.slot==1 && !e.bus.active.mute && e.song.source[7].param[SOURCE_TYPE]==LOOP);
    assert(e.song.feel[7].speed==HALF_RATE);
    const char *bad[]={"#tf-order 0 1","#tf-scene 65 0 1 0 0 0 0 0","#tf-s mix 80",
        "#tf-scene 1 0 1 0 0 0 0 1\n#tf-s #tf-rhythm 6 0 0 0 0 0 0 0",
        "#tf-scene 1 0 1 0 0 0 0 1\n#tf-s mix 120 80 80 80 80 80 80 80 80\n#tf-s key 60 0 1\n#tf-order 0 1"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) {
        FILE *f=fopen("build/bad-scene.tfly","w");
        assert(f);
        fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 0 1\n%s\nend\n",bad[i]);
        fclose(f);
        assert(!song_load(&loaded,"build/bad-scene.tfly",error,sizeof error));
        assert(!memcmp(&song,&loaded,sizeof song));
    }
    puts("16 scenes, 48 slots, LOOP and slice map, patch inheritance, masks and atomic validation passed");
}

static void key_change(void) {
    song_init(&song);
    song.enabled=1;
    song.root=60;
    song.scale=MAJOR;
    song.source[0].param[SOURCE_TYPE]=RINGS;
    int *p=song.source[0].param;
    p[N_RINGS]=1;
    p[R_STEPS]=p[R_HITS]=16;
    p[DEGREE]=2;
    add(1);
    song.root=62;
    song.scale=MINOR;
    add(1)->transpose=1;
    start(&e,&outgoing);
    advance(&e,1);
    int pitch=e.voice[0][0].note;
    assert(pitch%12==4);
    advance(&e,96000);
    assert(e.voice[0][0].note%12==6);
    puts("Rings re-snaps on first attack in transposed minor key");
}

static void fade(void) {
    static int16_t pcm[RATE];
    for (int i=0; i<RATE; i++) pcm[i]=13000*sin(6.283185307179586*100*i/RATE);
    bank.slot[0]=(Sample){RATE,1,RATE,pcm};
    song_init(&song);
    song.instrument[0].param[TYPE]=SAMPLE;
    for (int t=0; t<2; t++) {
        song.source[t].param[SOURCE_TYPE]=LOOP;
        song.source[t].param[L_RESTART]=RESTART_FREE;
        song.send[t][0]=song.send[t][1]=60;
    }
    song.enabled=1;
    SongScene *a=add(1);
    a->transition=SCENE_FADE;
    a->fade=2;
    song.enabled=2;
    add(3);
    song.arrangement.loop=1;
    song.output[STEMS]=1;
    start(&e,&outgoing);
    start(&ref,&spare);
    for (int i=0; i<3*96000; i+=256) {
        float x[512],y[512];
        engine_render(&e,x,256);
        engine_render(&ref,y,79);
        engine_render(&ref,y+158,177);
        assert(!memcmp(x,y,sizeof x));
    }
    Plan p;
    assert(export_plan(&song,0,&p) && p.arranged && p.bars==4 && p.music==384000);
    assert(p.frames==p.music+TAIL_SECONDS*RATE);
    engine_init(&e,&song,&bank);
    assert(export_wav(&e,"build/arranged.wav",&p,NULL,NULL));
    Sample x={0}, y={0}, mix={0};
    assert(sample_load(&x,"build/arranged-T1.wav") && sample_load(&y,"build/arranged-T2.wav"));
    assert(sample_load(&mix,"build/arranged.wav") && mix.frames==(int)p.frames);
    int peak=0, tail=0;
    for (int i=1; i<mix.frames; i++) {
        int delta=abs(x.pcm[2*i]-x.pcm[2*i-2])+abs(y.pcm[2*i]-y.pcm[2*i-2]);
        if (delta>peak) peak=delta;
        if (i<96000) assert(!y.pcm[2*i]);
        if (i>=288000) assert(!x.pcm[2*i]);
        if (i>384256 && mix.pcm[2*i]) tail++;
    }
    for (int i=120; i<192000; i+=480) {
        int first=x.pcm[2*1080], j=2*(96000+i);
        if (i%RATE>1024 && i%RATE<RATE-1024) {
            assert(first>1000);
            assert(fabs(x.pcm[j]-first*(1-i/192000.0))<3);
            assert(fabs(y.pcm[j]-first*(i/192000.0))<3);
        }
    }
    assert(tail>1000 && peak<180 && !mix.pcm[2*mix.frames-1] && !mix.pcm[2*mix.frames-2]);
    printf("Two-bar LOOP stem crossfade, peak step %d, %d wet tail frames and silent endpoint passed\n",peak,tail);
    free(x.pcm); free(y.pcm); free(mix.pcm);
    a->bars=0;
    song.output[LENGTH_MODE]=BY_BARS;
    song.output[BARS]=7;
    assert(export_plan(&song,0,&p) && p.music==7*96000 && p.frames==p.music);
    song.output[LENGTH_MODE]=WHOLE_SONG;
    song.output[SAMPLE_RATE]=1;
    assert(export_plan(&song,0,&p) && p.frames==12*44100);
}

static bool record(Song *dest, const char *line) {
    char err[100];
    FILE *f=tmpfile();
    assert(f);
    fprintf(f,"TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 60 0 1\n"
              "#tf-scene 4 0 1 0 0 0 0 1\n#tf-s mix 120 80 80 80 80 80 80 80 80\n"
              "#tf-s key 60 0 1\n#tf-order 0 0\n%s\nend\n",line);
    rewind(f);
    return song_read(dest,f,err,sizeof err);
}

static void tutorial_records(void) {
    const char *ok="#tf-row 0 255\n#tf-caption 0 64 later\n#tf-caption 0 1 100%  here|two lines  \r\n"
                   "#tf-caption 0 3 1234567890123456789012345678901234567890|1234567890123456789012345678901234567890\n"
                   "#tf-caption 0 2 single\n#future skipped";
    assert(record(NULL,"#tf-row 0 0"));
    assert(record(NULL,ok) && record(&song,ok));
    SongScene *a=song.arrangement.scene;
    assert(a->row==255 && a->caption[3].bar==64 && !strcmp(a->caption[0].line[1],"two lines  "));
    assert(song_save(&song,"build/cues.tfly"));
    char err[100];
    assert(song_load(&loaded,"build/cues.tfly",err,sizeof err) && !memcmp(&song,&loaded,sizeof song));
    const char *bad[]={"caption 0 1 bare","#tf-caption 0 0 no","#tf-caption 0 65 no",
        "#tf-caption 1 1 no","#tf-caption 0 1 a|b|c","#tf-caption 0 1 |b","#tf-caption 0 1 a|",
        "#tf-caption 0 1 a|   ","#tf-caption 0 1 a\tb","#tf-caption 0 1 \177","#tf-caption 0 1",
        "#tf-caption 0 1 abc\n#tf-caption 0 1 xyz","#tf-caption a 3 no","#tf-caption 0 2x test",
        "#tf-caption 0 1 12345678901234567890123456789012345678901",
        "#tf-caption 0 1 x|12345678901234567890123456789012345678901",
        "#tf-caption 0 1 a\n#tf-caption 0 2 b\n#tf-caption 0 3 c\n#tf-caption 0 4 d\n#tf-caption 0 5 e",
        "#tf-row 0 256","#tf-row 0 -1","#tf-row 1 1","#tf-row 0 1\n#tf-row 0 2"};
    for (unsigned i=0; i<sizeof bad/sizeof *bad; i++) assert(!record(NULL,bad[i]));

    song_init(&song);
    song.enabled=3;
    song.feel[1].swing=20;
    for (int i=0; i<6; i++) {
        song.order[i][0]=song.order[i][1]=song.chain[i][0]=i;
        song.phrase[i][0][0]=make_step(60+i,0,80,GATE,24,0);
    }
    a=add(2); a->row=1; a->transition=SCENE_FADE;
    SongScene *b=add(1); b->row=4; b->transition=SCENE_FILL;
    add(1)->row=5;
    start(&e,&outgoing);
    advance(&e,256);
    assert(e.row==1 && e.voice[0][0].note==61 && e.voice[1][0].note==61 && e.peak[1]>0);
    advance(&e,96000);
    assert(e.row==2 && e.voice[1][0].note==62);
    advance(&e,96000);
    assert(e.row==4 && e.voice[1][0].note==64 && outgoing.row==3 && outgoing.voice[1][0].note==63);
    advance(&e,92000);
    assert(e.bus.active.flags&TAPE_STOP);
    advance(&e,4000);
    assert(e.row==5 && e.voice[0][0].note==65 && e.voice[1][0].note==65 && !(e.bus.active.flags&TAPE_STOP));
    puts("Caption bounds, Start row, independent swing, advance, Fade and Fill passed");
}

int main(void) {
    tutorial_records();
    end_mode();
    boundaries();
    ramp();
    format();
    key_change();
    fade();
    printf("Song %zu bytes, Engine %zu bytes\n",sizeof(Song),sizeof(Engine));
}
