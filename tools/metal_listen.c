// SPDX-License-Identifier: GPL-3.0-or-later
// Reuse both the song patterns and the M48a analysis, avoiding a second DSP path.
#define KIT_LIBRARY
#include "kitdemo.c"
#define main levels_main
#include "levels.c"
#undef main

static Song demo;
static const char *folder="build/m52a";
static int16_t pcm[2*MAX_FRAMES], stem[TRACKS][2*MAX_FRAMES];

static void save(const char *name, int n, int16_t *audio) {
    char file[160];
    snprintf(file,sizeof file,"%s/%s.wav",folder,name);
    remove(file);
    assert(sample_save(&(Sample){RATE,2,n,audio},file));
}

static void write_take(const char *name, int n, bool match) {
    Level l=measure(n,0,n);
    assert(isfinite(l.full) && l.peak<0);
    // Keep the actual meter readings. Match only comparison copies, never boost.
    double db=match ? fmin(0,-25-l.full) : 0;
    printf("%s\t%.2f\t%.2f\t%.2f\t%llu\t%d\t%.2f\n",name,l.peak,l.full,l.small,
           (unsigned long long)e.serial,n,db);
    double gain=32767*pow(10,db/20);
    for (int j=0; j<2*n; j++) pcm[j]=out[j]*gain;
    save(name,n,pcm);
}

static void render(const char *name, int row, int bars, bool stems, bool match) {
    engine_init(&e,&s,NULL);
    engine_play(&e,row,0,EMPTY);
    int frames=(bars*16*STEP_UNITS+s.bpm-1)/s.bpm, n=frames+RATE;
    assert(n<=MAX_FRAMES);
    float peak[TRACKS]={0};
    for (int i=0; i<n;) {
        if (i==frames) engine_tail(&e);
        int count=stems ? 1 : i<frames ? frames-i : n-i;
        engine_render(&e,out+i*2,count);
        if (stems) for (int t=0; t<TRACKS; t++) for (int j=0; j<2; j++) {
            float x=e.stem[t][j];
            assert(isfinite(x) && fabsf(x)<1);
            peak[t]=fmaxf(peak[t],fabsf(x));
            stem[t][i*2+j]=x*32767;
        }
        i+=count;
    }
    assert(!e.steals);
    write_take(name,n,match);
    if (stems) {
        fprintf(stderr,"%s",name);
        for (int t=0; t<TRACKS; t++) if (track_enabled(&s,t)) {
            char file[120];
            snprintf(file,sizeof file,"%s-T%d",name,t+1);
            assert(peak[t]>0);
            save(file,n,stem[t]);
            fprintf(stderr," T%d %.3f",t+1,peak[t]);
        }
        fprintf(stderr,"\n");
        // Mono speaker proxy.
        float last=0, hp=0;
        for (int i=0; i<n; i++) {
            float x=.5f*(out[i*2]+out[i*2+1]);
            hp=.98056f*(hp+x-last);
            last=x;
            out[i*2]=out[i*2+1]=hp;
        }
        char file[120];
        snprintf(file,sizeof file,"%s-mono150",name);
        write_take(file,n,false);
    }
}

static void part(int row) {
    s=demo;
    scene_restore(&s,&s.arrangement.scene[row].state,true,0);
    s.arrangement=(Arrangement){0};
}

static void drums(void) {
    char name[80];
    for (int i=0; i<3; i++) for (int j=0; j<3; j++) {
        part(FEET);
        s.bpm=(int[]){180,220,240}[i];
        if (!j) s.instrument[0]=s.instrument[1]=preset_sound(find_sound("Clay kick"));
        if (j==1) s.instrument[0].piece.amount=s.instrument[1].piece.amount=0;
        snprintf(name,sizeof name,"kick-%s-%d",(const char *[]){"stock","body","trigger"}[j],s.bpm);
        render(name,FEET,2,false,false);
    }
    for (int old=0; old<2; old++) {
        part(SHELLS);
        if (old) {
            s.instrument[3]=preset_sound(find_sound("Ember tom"));
            for (int i=9; i<=14; i++) s.instrument[i]=s.instrument[3];
            for (int p=8; p<12; p++) for (int j=0; j<14; j+=2)
                if (s.phrase[p][j][j/2%6].field[NOTE]!=EMPTY)
                    s.phrase[p][j][j/2%6].field[NOTE]=77-2*j;
        }
        render(old ? "toms-before" : "toms-after",SHELLS,2,false,true);
        part(HANDS);
        if (old) s.instrument[8]=s.instrument[15]=preset_sound(find_sound("Ash snare"));
        render(old ? "snares-before" : "snares-after",HANDS,2,false,true);
        part(HATS);
        if (old) s.instrument[16].piece.choke=0;
        render(old ? "hats-free" : "hats-choke",HATS,2,false,false);
        part(CRASHES);
        if (!old) for (int i=56; i<=61; i++) s.instrument[i].piece.choke=2;
        render(old ? "crashes-free" : "crashes-choke",CRASHES,2,false,false);
        for (int bpm=220; bpm<=240; bpm+=20) {
            part(BAND);
            s.bpm=bpm;
            s.enabled=7;
            if (old) {
                s.instrument[0]=s.instrument[1]=preset_sound(find_sound("Clay kick"));
                s.instrument[8]=preset_sound(find_sound("Ash snare"));
                s.instrument[19]=s.instrument[20]=preset_sound(find_sound("Open hat"));
                for (int i=9; i<=14; i++) s.instrument[i]=preset_sound(find_sound("Ember tom"));
            }
            snprintf(name,sizeof name,"blast-%s-%d",old ? "before" : "after",bpm);
            render(name,BAND,4,true,false);
        }
        part(BAND);
        if (old) {
            memset(s.amp,0,sizeof s.amp);
            for (int i=0; i<64; i++) s.instrument[i].piece=(Piece){0};
        }
        render(old ? "band-before" : "band-after",BAND,4,true,false);
    }
    part(BAND); s.enabled=135;
    render("six-crash-fill",BAND,4,false,false);
    for (int id=X_HAT; id<=SHORT_STACK; id++) for (int j=0; j<2; j++) {
        reset();
        s.instrument[0]=preset_sound(id);
        if (!j) {
            s.instrument[0].piece=(Piece){0};
            if (id==X_HAT) s.instrument[0]=preset_sound(find_sound("Shut hat"));
        }
        engine_init(&e,&s,NULL);
        note_on(&e,0,60,0,100);
        engine_render(&e,out,2*RATE);
        snprintf(name,sizeof name,"%03d-%s",id,j ? "plate" : "fallback");
        write_take(name,2*RATE,true);
    }
}

static void strings(void) {
    char name[80];
    for (int k=0; k<4; k++) for (int wet=0; wet<2; wet++) {
        reset(); s.bpm=220;
        s.instrument[0]=preset_sound(COLD_TREMOLO+k);
        if (wet) s.amp[0]=amp_preset[k];
        for (int i=0; i<32; i++) {
            int key=i<8 ? 40 : i<16 ? 38 : i<24 ? 33 : 88;
            if ((i<16 || i>=24) && i%4) continue;
            hit(&s,0,0,i,0,0,key,88,i>=16 && i<24 ? 3 : 22);
            if (i>=8 && i<24) hit(&s,0,0,i,1,0,key+7,76,i<16 ? 22 : 3);
        }
        snprintf(name,sizeof name,"amp-%d-%s",k+1,wet ? "wet" : "dry");
        render(name,0,4,false,true);
    }
    for (int k=0; k<2; k++) for (int bpm=180; bpm<=240; bpm+=bpm==180 ? 40 : 20)
        for (int wet=0; wet<2; wet++) {
            reset(); s.bpm=bpm;
            s.instrument[0]=preset_sound(k ? LOW_A_CHUG : TIGHT_RHYTHM);
            if (wet) s.amp[0]=amp_preset[1+k];
            for (int i=0; i<32; i++) for (int j=0; j<=i/16; j++)
                hit(&s,0,0,i,j,0,(k ? 33 : 38)+j*7,75,4);
            snprintf(name,sizeof name,"%s-%d-%s",k ? "A1" : "D2",bpm,wet ? "wet" : "dry");
            render(name,0,2,false,true);
        }
    for (int cab=0; cab<2; cab++) for (int v=0; v<=100; v+=100) {
        part(BAND);
        s.enabled=112;
        for (int t=4; t<=5; t++) {
            s.amp[t].value[AMP_CAB]=cab;
            s.amp[t].value[AMP_VOICING]=v;
        }
        snprintf(name,sizeof name,"%s-voice-%d",cab ? "open" : "closed",v);
        render(name,BAND,2,false,true);
    }
    for (int i=0; i<3; i++) {
        part(BAND);
        s.enabled=17;
        s.instrument[32]=preset_sound(LOW_A_CHUG); s.amp[4]=amp_preset[2];
        s.amp[4].value[AMP_TIGHT]=(int[]){30,80,110}[i];
        for (int p=72; p<74; p++) for (int j=0; j<16; j++) s.phrase[p][j][0].field[NOTE]=33;
        snprintf(name,sizeof name,"tight-%d",s.amp[4].value[AMP_TIGHT]);
        render(name,BAND,2,false,true);
    }
    for (int wet=0; wet<=1; wet++) {
        reset(); s.enabled=3;
        for (int t=0; t<2; t++) {
            s.instrument[t*8]=preset_sound(GLASS_CLEAN);
            s.instrument[t*8].param[PAN]=t ? 100 : -100;
            s.amp[t]=amp_preset[3];
            for (int i=0; i<32; i+=8) for (int j=0; j<6; j++)
                hit(&s,BAND,t,i,j,0,40+(int[]){0,7,12,15,19,25}[j]+i/8,45,44);
        }
        if (wet) {
            s.lfo[0][HZ100]=52;
            s.mod[0][TARGET]=1; s.mod[0][DEST]=MOD_PITCH; s.mod[0][AMOUNT]=1;
        }
        render(wet ? "glass-chorus" : "glass-double",BAND,2,false,true);
        reset(); s.bpm=220;
        s.instrument[0]=preset_sound(find_sound("Palm bass"));
        if (wet) s.amp[0]=(Amp){{18,30,54,56,42,58,40,0,6}};
        for (int i=0; i<32; i+=2) hit(&s,0,0,i,0,0,28+i/8,80,9);
        render(wet ? "E1-grit" : "E1-bass",0,2,false,true);
    }
}

// Repeat the planning pass cells with identical note times. Compare
// the picked line alone, with a synth fifth, and with a shared drive.
static void cells(void) {
    static const char *const labels[]={"pick","fizz","chug","cluster","double","bass","eight"};
    for (int i=0; i<7; i++) for (int wet=0; wet<=1; wet++) {
        reset();
        char name[64];
        bool clean=i==3 || i==4;
        s.bpm=clean ? 108 : 220;
        int n=i==6 ? 8 : i==4 || (!wet && (i==1 || i==5)) ? 2 : 1;
        int bars=clean ? 2 : i==6 ? 4 : 3;
        s.enabled=(1<<n)-1;
        for (int t=0; t<n; t++) {
            int id=i==2 ? TIGHT_RHYTHM : clean ? GLASS_CLEAN : COLD_TREMOLO;
            if (wet) s.amp[t]=amp_preset[id-COLD_TREMOLO];
            if (i==5) {
                id=find_sound(t ? "Hot wire" : "Palm bass");
                if (wet) s.amp[t]=(Amp){{18,30,54,56,42,58,40,0,6}};
            } else if (!wet) id=find_sound(t && i==1 ? "Brass wing" : i==2 ? "Mute wire" : "Fir guitar");
            s.instrument[8*t]=preset_sound(id);
            int *p=s.instrument[8*t].param;
            if (!wet && (i==0 || (i==1 && !t) || i==6)) {
                p[PICK]=6; p[BRIGHTNESS]=100; p[FILTER_TYPE]=HP; p[CUTOFF]=170; p[TRIM]=1;
            }
            if (!wet && i==2) {
                p[DAMPING]=100; p[DECAY]=55; p[SUSTAIN]=0; p[RELEASE]=25;
                p[FILTER_TYPE]=LADDER; p[CUTOFF]=3500; p[TRIM]=14;
            }
            if (i==4) {
                s.volume[t]=59; p[PAN]=t ? 37 : -28;
                s.lfo[0][HZ100]=52; s.mod[0][TARGET]=1; s.mod[0][DEST]=MOD_PITCH; s.mod[0][AMOUNT]=1;
            }
            if (i==5 && t) p[GLIDE]=p[DROP]=0;
            int chain=BAND*8+t;
            for (int j=0; j<bars*16; j++) {
                int root=(int[]){40,41,46,43}[j/4%4];
                // Allocate consecutive phrase pairs with a spare pair per track.
                int lane=4*t+j/16;
                s.order[BAND][t]=chain; s.chain[chain][j/16]=lane;
                Step *a=s.phrase[lane][j%16];
                if (clean && !(j%8)) for (int k=0; k<3; k++) {
                    int key=(int[][3]){{52,59,65},{53,59,64},{52,58,62},{51,57,64}}[j/8][k];
                    a[k]=(Step){{key,8*t,t ? 42 : 64,GATE,40}};
                }
                if (i<3 && (i!=2 || j%4!=3)) *a=(Step){{root+7*t,8*t,t ? 32 : 77,GATE,i==2 ? 3 : 5}};
                if (i==5 && !(j%2)) *a=(Step){{root-12,t*8,t ? 38 : 74,GATE,t ? 9 : 10}};
                if (i==6) {
                    *a=(Step){{40+4*t+j/4%3,8*t,27}};
                    s.rule[lane][j%16][0].hits=2;
                }
            }
        }
        if (!wet && (i==1 || i==2 || i==5)) s.fx[WARMTH]=100;
        if (!wet && i==1) { s.fx[EQ_LOW]=-6; s.fx[EQ_HIGH]=5; s.send[0][1]=16; }
        if (!wet && i==4) {
            s.fx[DELAY_MODE]=D_MS; s.fx[FREE_MS]=17; s.bus[FEEDBACK]=0; s.send[1][0]=62;
            s.fx[REVERB]=HALL; s.send[0][1]=s.send[1][1]=28;
        }
        snprintf(name,sizeof name,"cell-%s-%s",labels[i],wet ? "after" : "before");
        render(name,BAND,bars,false,true);
    }
}

static void rock_takes(void) {
    char error[128];
    folder="build/m53";
    assert(song_load(&demo,"app/songs/kit-demo.tfly",error,sizeof error));
    s=demo;
    s.arrangement.length=2;
    s.arrangement.order[0]=ROCK;
    s.arrangement.order[1]=SOLOS;
    Plan plan;
    assert(export_plan(&s,0,&plan) && plan.music==28*RATE);
    engine_init(&e,&s,NULL);
    assert(export_wav(&e,"build/m53/rock.wav",&plan,NULL,NULL));
    part(ROCK);
    render("groove",ROCK,4,true,false);
    s.enabled=0x87;
    render("kit",ROCK,4,false,false);
    for (int i=0; i<5; i++) for (int wet=0; wet<=1; wet++) {
        part(SOLOS);
        int t=solo_track(i);
        s.enabled=1<<t;
        int *chain=s.chain[s.order[SOLOS][t]];
        chain[0]=chain[2*i];
        chain[1]=chain[2*i+1];
        if (!wet) s.amp[t]=(Amp){0};
        char name[40];
        snprintf(name,sizeof name,"%d-%s",i+1,wet ? "amp" : "dry");
        render(name,SOLOS,2,false,true);
    }
}

int main(int argc, char **argv) {
    puts("name\tpeak\tfull\tHP150\tstarts\tframes\tlistenGain");
    if (argc==2 && !strcmp(argv[1],"--rock")) {
        rock_takes();
        return 0;
    }
    if (argc!=1) return 2;
    compose(&demo);
    drums();
    strings();
    cells();
    return 0;
}
