// SPDX-License-Identifier: GPL-3.0-or-later
// Rime Meridian. Trace the arranged score independently of the WAV writer.
#include "../src/engine/presets.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { LETTERS=12, MUSIC=9675643, MAX=MUSIC+4*RATE, HOP=RATE/10 };
static const int begin[]={0,720000,1488000,2024102,2861920,3699738,4572466,5724465,
                          6265437,6745437,8099223,8907644,MUSIC,MAX};
static const int parts[]={0x34,0x3f,255,0x7f,255,0x3f,0xc0,0xc2,0x3c,255,255,0xc0};
static const int bars[]={8,8,8,16,16,8,12,8,8,24,16,8};
static const int tempo[]={112,150,180,220,220,132,90,144,168,208,228,90};
static const int steps[]={14,20,16,16,16,20,12,12,14,16,16,12};
static const int row[]={0,1,2,3,4,5,6,7,8,9,11,12};
static Engine e, old;
static Song song, copy;
static Bank bank;
static float audio[2*MAX];
static int first[141], rows, attacks[LETTERS][TRACKS], rtr[LETTERS], rolls[LETTERS];
static int lane[TRACKS][VOICES];
static double energy[LETTERS][TRACKS], peak[TRACKS];
static bool tracing;
#include "tutorial_meter.h"

static void start(const Song *s) {
    engine_init(&e,s,&bank);
    engine_init(&old,s,&bank);
    e.outgoing=&old;
    engine_play(&e,0,0,EMPTY);
}

static void grid(void) {
    char err[128];
    assert(song_save(&song,"build/tutorial3-roundtrip.tfly"));
    assert(song_load(&copy,"build/tutorial3-roundtrip.tfly",err,sizeof err));
    assert(!memcmp(&song,&copy,sizeof song));
    assert(song.bpm==120 && song.root==52 && song.scale==MINOR && song.seed==5203);
    assert(song.enabled==255 && song_bars(&song)==135);
    const Arrangement *a=&song.arrangement;
    assert(!a->loop && a->length==LETTERS && a->count==LETTERS);
    for (int i=1; i<=140; i++) {
        int n=i;
        first[i]=arrangement_frames(&song,&n,false);
        assert(n==i);
    }
    int count=0, cards=0;
    for (int i=0; i<LETTERS; i++) {
        const SongScene *c=a->scene+i;
        const SceneState *s=&c->state;
        assert(a->order[i]==i && c->row==row[i] && c->bars==bars[i] && c->sounds);
        assert(!c->mute && !c->transition && !c->transpose && s->bpm==tempo[i]);
        assert(c->ramp==(i==2 || i==7 || i==9 ? 4 : 0));
        assert(s->enabled==(i ? parts[i] : 255) && first[count]==begin[i]);
        assert(s->progression.count==(!i || i==8 ? 2 : 4));
        assert(s->rhythm.group==(i==5));
        for (int j=0; j<CAPTIONS; j++) {
            const Caption *p=c->caption+j;
            int n=(int[]){2,2,1,2,2,2,3,1,1,3,2,2}[i];
            assert(p->bar==(j<n ? 1+j*(bars[i]>=16 ? 8 : 4) : 0));
            if (!p->bar) continue;
            int end=j+1<n ? c->caption[j+1].bar-1 : c->bars;
            assert(first[count+end]-first[count+p->bar-1]>=RATE*72/10);
            for (int k=0; k<2; k++) {
                const char *line=p->line[k];
                assert(*line && strlen(line)<=38);
                for (; *line; line++) assert(*line>=32 && *line<=126 && *line!='|');
            }
            cards++;
        }
        count+=bars[i];
        for (int t=0; t<TRACKS; t++) {
            assert(!s->source[t].param[SOURCE_TYPE] && !s->source[t].param[LOCK]);
            assert(!s->feel[t].speed && !s->arpeg[t].mode && !s->harmony[t].role && !s->harmony[t].harmony);
            assert(s->harmony[t].follow==((i==1 || i==5) && t==3 ? FOLLOW_CHORD : FOLLOW_SCALE));
            if ((t!=4 && t!=5) || !(parts[i]&(1<<t))) { assert(!s->amp[t].value[AMP_DRIVE]); continue; }
            int amp=(int[]){3,3,2,0,0,3,-1,-1,1,2,0,-1}[i];
            assert(!memcmp(s->amp[t].value,amp_preset[amp].value,AMP_OUTPUT));
            int patch=s->source[t].param[PATCH_ID];
            assert(patch==8*t+(amp==0 ? 1 : amp==2 ? 2 : 0));
            assert(s->instrument[patch].param[PAN]==(t==4 ? -100 : 100));
            assert(!s->send[t][0] && !s->send[t][1]);
        }
    }
    assert(count==140 && first[count]==MUSIC && cards==23);
    bool chains[CHAINS]={0}, used[PHRASES]={0};
    int nc=0,np=0;
    for (int r=0; r<13; r++) {
        int mask=0, length=(int[]){7,10,8,16,16,10,9,6,7,16,8,16,6}[r];
        assert(row_bars(&song,r)==length);
        for (int t=0; t<TRACKS; t++) {
            int c=song.order[r][t];
            if (c==EMPTY) continue;
            mask|=1<<t;
            assert(c/16==t);
            if (!chains[c]) nc++;
            chains[c]=true;
            for (int j=0; j<STEPS; j++) {
                int p=song.chain[c][j];
                assert((p!=EMPTY)==(j<length));
                if (p==EMPTY) continue;
                if (!used[p]) np++;
                used[p]=true;
                int notes=0;
                for (int k=0; k<16; k++) for (int v=0; v<VOICES; v++)
                    notes+=song.phrase[p][k][v].field[NOTE]!=EMPTY;
                assert(!!notes==(p!=0x7e));
            }
        }
        assert(mask==parts[r-(r>=10)]);
    }
    printf("Grid %d chains, %d phrases, %d bars, %d captions\n",nc,np,count,cards);
    assert(nc==52 && np==121);
    assert(song.instrument[song.phrase[0x2b][0][0].field[INSTRUMENT]].piece.variant==RIDE_BELL);
    assert(song.phrase[0x79][4][0].field[NOTE]==64);
    assert(song.phrase[0x16][14][0].field[FX]==RETRIG && song.phrase[0x16][14][0].field[VALUE]==3);
    assert(song.rule[0x18][14][0].hits==2 && song.rule[0x18][14][0].ramp==RAMP_UP);
    const int tune[][8]={{64,64,67,69,71,71,69,69},{72,72,72,71,67,67,64,64},
                          {62,62,67,67,71,71,74,74},{72,71,69,69,66,66,63,63}};
    for (int i=0; i<64; i++) {
        int pitch=tune[i/16][i%16/2];
        for (int side=0; side<2; side++) {
            int *f=song.phrase[0x47+side*16+i/16][i%16][0].field;
            assert(f[NOTE]==pitch && f[VALUE]==5 && f[FX]==GATE);
        }
        if (!(i%16) || pitch!=tune[i/16][(i%16-1)/2]) {
            assert(song.phrase[0x70+i/16][i%16][0].field[NOTE]==pitch+12);
            assert(song.phrase[song.chain[0x71][i/16]][i%16][0].field[NOTE]==pitch);
        }
    }
}

void tutorial_attack(const Engine *a, int t, int effect, StepRule r, int hit) {
    if (!tracing || a!=&e) return;
    int i=a->letter, step=a->tempo_clock/STEP_UNITS;
    assert(parts[i]&(1<<t));
    attacks[i][t]++;
    if (effect==RETRIG) { assert(t==1 && !r.hits); rtr[i]++; }
    if (hit) { assert(t==1 && hit==1 && r.hits==2 && r.ramp==RAMP_UP); rolls[i]++; }
    if (i==3 && step<48 && t<2) assert(t==step%2);
    if (i==9 && step>=380) assert(t==3 || t>=6);
    if (t==3 && (i==1 || i==5)) assert(a->voice[t][0].note==((int[]){28,29,35,35})[a->chord]);
}

static void trace(int n, uint64_t before) {
    int i=e.letter, step=e.song_step;
    assert(n>=begin[i] && n<begin[i+1] && !e.steals && !e.fade_units);
    assert(e.row==row[i]+(i==9 && step>=256));
    rows|=1<<e.row;
    if (before!=e.serial) for (int t=0; t<TRACKS; t++) for (int k=0; k<VOICES; k++) {
        const Voice *v=&e.voice[t][k];
        if (v->stage && v->serial>before) lane[t][k]++;
    }
    int sweep=i==9 && step>=256 ? (int[]){-38,-30,-22,-14,-7,0}[(step-256)/24] : 0;
    assert(e.bus.active.sweep==sweep);
    for (int t=0; t<TRACKS; t++) for (int k=0; k<2; k++) {
        double x=e.stem[t][k];
        assert(isfinite(x) && fabs(x)<1);
        if (n>begin[i]+256) energy[i][t]+=x*x;
        peak[t]=fmax(peak[t],fabs(x));
    }
}

static void render(void) {
    FILE *file[9];
    for (int i=0; i<=8; i++) {
        char path[64]="build/tutorial3.wav";
        if (i) snprintf(path,sizeof path,"build/tutorial3-T%d.wav",i);
        file[i]=fopen(path,"rb");
        assert(file[i] && !fseek(file[i],44,SEEK_SET));
    }
    start(&song);
    tracing=true;
    int bar=0, last=-1;
    double gr[LETTERS+1]={0};
    for (int n=0; n<MAX; n++) {
        if (n==MUSIC) engine_tail(&e);
        float *x=audio+2*n;
        uint64_t before=e.serial;
        engine_render(&e,x,1);
        int i=n<MUSIC ? e.letter : LETTERS;
        if (n<MUSIC) {
            trace(n,before);
            if (last!=e.song_step) {
                last=e.song_step;
                assert(e.bar_step==last%steps[i] && e.chord==last/steps[i]%e.song.progression.count);
                if (!e.bar_step) {
                    assert(n==first[bar++]);
                    if (!last) {
                        assert(e.bpm==(e.ramp_ticks ? tempo[i-1] : tempo[i]));
                        if (i==1 || i==5) {
                            assert(accent_at(&e.song,i==1 ? 12 : 8)==20 && !accent_at(&e.song,i==1 ? 8 : 12));
                            assert(track_swing(&e.song,2)==14 && e.song.feel[2].timing==2);
                        }
                    }
                    if (last>=4*steps[i]) assert(e.bpm==tempo[i]);
                    if (i==9 && last%128==0) printf("J%d frame %d\n",1+last/16,n);
                }
            }
        }
        Master *m=&e.bus.master;
        double reduction=-20*log10(1-m->comp.mix*m->comp.reduction);
        assert(!m->reduction && isfinite(reduction) && reduction<=3);
        gr[i]=fmax(gr[i],reduction);
        float gain=MAX-n<=RATE/5 ? (MAX-n-1)/(float)(RATE/5) : 1;
        for (int t=0; t<=TRACKS; t++) for (int k=0; k<2; k++) {
            float y=(t ? e.stem[t-1][k] : x[k])*gain;
            assert(isfinite(y) && fabsf(y)<1);
            if (!t) x[k]=y;
            unsigned v=(unsigned)(int)(y*8388607);
            for (int j=0; j<24; j+=8) assert(fgetc(file[t])==(int)((v>>j)&255));
        }
    }
    tracing=false;
    assert(bar==140 && rows==0x1fff && gr[10]>=1);
    for (int i=0; i<=8; i++) assert(fgetc(file[i])==EOF && !ferror(file[i]) && !fclose(file[i]));
    for (int i=0; i<=LETTERS; i++) {
        char label[]={'A'+i,0};
        printf("GR %.3f ",gr[i]);
        measure(i==LETTERS ? "Tail" : label,begin[i],begin[i+1]);
        if (i==LETTERS) break;
        double target=(double[]){-16,-12,-9.5,-8,-8,-12,-17,-11,-11,-8,-7.6,-15}[i];
        assert(fabs(lufs(begin[i],begin[i+1])-target)<1);
        printf("Starts %c",i+'A');
        for (int t=0; t<TRACKS; t++) {
            printf(" %d",attacks[i][t]);
            assert(!!attacks[i][t]==!!(parts[i]&(1<<t)));
            if (attacks[i][t]) assert(energy[i][t]>.01);
        }
        printf(" RTR %d X2 %d\n",rtr[i],rolls[i]);
        assert(rtr[i]==(i==2 ? 1 : i==9 ? 2 : 0));
        assert(rolls[i]==(i==3 ? 8 : i==9 ? 18 : 0));
    }
    for (int t=0; t<TRACKS; t++) {
        printf("T%d peak %.4f starts by lane",1+t,peak[t]);
        for (int k=0; k<VOICES; k++) printf(" %d",lane[t][k]);
        printf(" RMS by scene");
        for (int i=0; i<LETTERS; i++)
            printf(" %.1f",10*log10(energy[i][t]/(2*(begin[i+1]-begin[i]-257))));
        puts("");
    }
    measure("Master",0,MAX);
    double loud=lufs(0,MAX), spread=range(MAX);
    assert(loud>=-10.5 && loud<=-9.5 && spread>=7 && spread<=10);
}

// Compare with the same song muted one track at a time. Muting keeps
// the performance clock, voice allocation and randomness intact.
static void coverage(void) {
    for (int t=0; t<=TRACKS; t++) {
        copy=song;
        if (t==TRACKS) copy.automation.count=0;
        else for (int i=0; i<LETTERS; i++) copy.arrangement.scene[i].mute|=1<<t;
        start(&copy);
        if (t==TRACKS) printf("Delta FX"); else printf("Delta T%d",t+1);
        for (int i=0; i<LETTERS; i++) {
            double sum=0;
            for (int n=begin[i]; n<begin[i+1]; ) {
                float x[512];
                int size=begin[i+1]-n;
                if (size>256) size=256;
                engine_render(&e,x,size);
                assert(e.letter==i);
                for (int j=0; j<2*size; j++) {
                    double d=x[j]-audio[2*n+j];
                    if (t==TRACKS && n+j/2<first[108]) assert(!d);
                    sum+=d*d;
                }
                n+=size;
            }
            if (t==TRACKS ? i==9 : parts[i]&(1<<t)) assert(sum>.01);
            printf(" %.1f",10*log10(sum/(2*(begin[i+1]-begin[i]))));
        }
        puts("");
    }
}

static void plain(void) {
    copy=song;
    copy.arrangement.length=0;
    start(&copy);
    for (int r=0; r<13; r++) {
        double sum[TRACKS]={0};
        for (int n=0; n<row_bars(&copy,r)*2*RATE; n+=128) {
            float x[256];
            engine_render(&e,x,128);
            assert(e.row==r && !e.arranged && e.bpm==120);
            for (int k=0; k<256; k++) assert(isfinite(x[k]));
            for (int t=0; t<TRACKS; t++) if (n>256)
                sum[t]+=fabs(e.stem[t][0])+fabs(e.stem[t][1]);
        }
        for (int t=0; t<TRACKS; t++) if (song.order[r][t]!=EMPTY) assert(sum[t]>1);
    }
    float x[2];
    engine_render(&e,x,1);
    assert(!e.row && e.frame==270*RATE+1);
    puts("Plain loop, all 135 links and every written part");
}

static void vary(unsigned seed) {
    Variation v={.scope=VS_PHRASE,.track=4,.row=3,.id=0x47,.scene=4,.inherit=4,.copy=V_HERE,
                 .groups=vary_groups(VS_PHRASE),.seed=seed,.amount=V_MEDIUM};
    assert(vary_sharing(&song,v)==V_SHARED);
    song_variation(&song,&copy,v,"Rime Meridian");
    assert(copy.order[3][4]==0x45 && copy.chain[0x45][0]==0x4f);
    assert(memcmp(copy.phrase[0x4f],song.phrase[0x47],sizeof song.phrase[0]));
    for (int j=1; j<16; j++) assert(copy.chain[0x45][j]==song.chain[0x43][j]);
    for (int r=0; r<13; r++) for (int t=0; t<8; t++)
        if (r!=3 || t!=4) assert(copy.order[r][t]==song.order[r][t]);
    for (int p=0; p<PHRASES; p++) if (p!=0x4f)
        assert(!memcmp(copy.phrase[p],song.phrase[p],sizeof song.phrase[p]));
    assert(!memcmp(copy.chain[0x43],song.chain[0x43],sizeof song.chain[0]));
    start(&copy);
    // Same fixed mix and tail. Keep the one-frame limiter check on the changed bar.
    for (int n=0; n<MAX; ) {
        if (n==MUSIC) engine_tail(&e);
        int size=(n<MUSIC ? MUSIC : MAX)-n;
        if (size>256) size=256;
        if (n+size>=begin[3] && n<first[26]) size=1;
        engine_render(&e,audio+2*n,size);
        assert(!e.bus.master.reduction);
        n+=size;
    }
    for (int n=MAX-RATE/5; n<MAX; n++) for (int k=0; k<2; k++)
        audio[2*n+k]*=(MAX-n-1)/(float)(RATE/5);
    printf("Only Here %u ",seed);
    measure("Master",0,MAX);
    double loud=lufs(0,MAX);
    assert(loud>=-10.5 && loud<=-9.5);
}

int main(void) {
    char err[128];
    assert(song_load(&song,"app/songs/tutorial3.tfly",err,sizeof err) && !song_needs_pack(&song));
    Plan plan;
    assert(export_plan(&song,0,&plan) && plan.arranged && plan.bars==140 && plan.stems);
    assert(plan.music==MUSIC && plan.frames==MAX && plan.bits==24 && plan.rate==RATE);
    assert(song.fx[REVERB]==HALL && !song.fx[GLUE] && !song.fx[PUMP_ON] && !song.fx[DUCK_AMOUNT]);
    assert(song.fx[COMP_ON] && !song.fx[COMP_AUTO] && !song.fx[COMP_MAKEUP] && song.fx[LIMITER]);
    grid();
    calibration();
    engine_init(&e,&song,&bank);
    assert(export_wav(&e,"build/tutorial3.wav",&plan,NULL,NULL));
    render();
    coverage();
    plain();
    vary(1); vary(11); vary(5203);
}
