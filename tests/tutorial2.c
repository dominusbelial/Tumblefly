// SPDX-License-Identifier: GPL-3.0-or-later
// Low Water. Meter the actual render, then null each part against a matched mute.
#include "../src/engine/engine.h"
#include <assert.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

enum { LETTERS=12, MUSIC=9204948, MAX=MUSIC+4*RATE, HOP=RATE/10 };
static const int begin[]={0,768000,1536000,2304000,3072000,3830545,4596948,5364948,
                          6132948,6900948,7668948,8436948,MUSIC,MAX};
static const int row[]={0,1,2,3,4,6,7,9,10,11,13,15,16};
static const int parts[]={3,0x27,0x2f,0xe7,0xa7,0x68,0x3f,0xdf,0x68,0xb2,0x5f,3};
static Engine e, old, twin, other;
static Song song;
static Bank bank;
static float audio[2*MAX];
static int kinds[TYPES], sources[SOURCES], filters[FILTERS], routes;
static int take=-1, fill[3][2], ramps[3][3], lanes[4], rows, voices[LETTERS], outgoing;
static int fade, brake, chords[LETTERS], speeds[LETTERS], overlap;
typedef struct { int attacks, repeats, kind, source; double energy, peak, diff; } Part;
static Part part[LETTERS][TRACKS];

static void start(Engine *a, Engine *b) {
    engine_init(a,&song,&bank);
    engine_init(b,&song,&bank);
    a->outgoing=b;
    engine_play(a,0,0,EMPTY);
}

void tutorial_attack(const Engine *a, int t, int effect, StepRule r, int hit) {
    if (take<0 || a!=&e || (a->bus.active.mute&(1<<t))) return;
    assert(effect==NONE || effect==GATE);
    if (r.condition==ON_FILL || r.condition==NO_FILL) {
        assert(t==1 && a->letter==9 && a->row==12 && a->chain_row>=2);
        fill[take][r.condition==ON_FILL]++;
    }
    if (hit) {
        ramps[take][r.ramp]++;
        if (!take) part[a->letter][t].repeats++;
    }
}

static void grid(void) {
    static Song copy;
    char err[128];
    assert(song_save(&song,"build/tutorial2-roundtrip.tfly"));
    assert(song_load(&copy,"build/tutorial2-roundtrip.tfly",err,sizeof err));
    assert(!memcmp(&song,&copy,sizeof song));
    assert(song.bpm==120 && song.seed==5007 && song.root==55 && song.scale==DORIAN);
    assert(song.enabled==255 && !song.progression.count && song_bars(&song)==96);
    const Arrangement *a=&song.arrangement;
    assert(!a->loop && a->length==LETTERS && a->count==LETTERS);
    for (int i=0; i<LETTERS; i++) {
        const SongScene *c=a->scene+i;
        assert(a->order[i]==i && c->row==row[i] && c->bars==8 && c->sounds==(i!=11));
        assert(c->transition==(i==4 ? SCENE_FILL : i==8 ? SCENE_FADE : SCENE_CUT) && c->fade==1);
        assert(c->ramp==(i==4 ? 4 : i==5 ? 2 : 0) && c->transpose==(i==8 ? 12 : 0));
        assert(c->mute==(i==11 ? 4 : 0));
        assert(c->state.enabled==(i==0 ? 255 : i==11 ? 7 : parts[i]));
        for (int j=0; j<CAPTIONS; j++) {
            const Caption *p=c->caption+j;
            assert(p->bar==(j==0 ? 1 : j==1 ? 5 : 0));
            if (p->bar) for (int k=0; k<2; k++) {
                const char *b=p->line[k];
                assert(*b && strlen(b)<=40);
                for (; *b; b++) assert(*b>=32 && *b<=126 && *b!='|');
            }
        }
    }
    int uses[PHRASES]={0}, links=0, unique=0, shared=0;
    printf("Grid chains");
    for (int t=0; t<TRACKS; t++) {
        int count=0;
        bool seen[CHAINS]={0};
        for (int r=0; r<16; r++) {
            int c=song.order[r][t];
            if (c==EMPTY || seen[c]) continue;
            assert(c/16==t);
            seen[c]=true;
            count++;
            for (int j=0; j<STEPS; j++) {
                int p=song.chain[c][j];
                assert((p!=EMPTY)==(j<row_bars(&song,r)));
                if (p==EMPTY) continue;
                assert(p/16==t);
                uses[p]++;
                links++;
            }
        }
        const int expected[]={3,9,10,8,3,2,5,2};
        assert(count==expected[t]);
        printf(" %d",count);
    }
    for (int p=0; p<PHRASES; p++) { unique+=!!uses[p]; shared+=uses[p]>1; }
    printf(" links %d phrases %d repeated %d reused %d\n",links,unique,shared,links-unique);
    assert(links==240 && unique==53 && shared==47 && links-unique==187);
}

// BS.1770 stereo K weighting at 48 kHz, 400 ms blocks with 75% overlap.
typedef struct { double a,b,c,d; } State;
static double stage(State *s, double x, double a, double b, double c, double d, double f) {
    double y=x*a+s->a*b+s->b*c-s->c*d-s->d*f;
    *s=(State){x,s->a,y,s->c};
    return y;
}

static void weight(int first, int last, double *hop) {
    State shelf[2]={0}, roll[2]={0};
    int length=last-first;
    for (int i=0; i<length; i++) for (int c=0; c<2; c++) {
        double x=stage(shelf+c,audio[2*(first+i)+c],1.53512485958697,-2.69169618940638,
                       1.19839281085285,-1.69065929318241,.73248077421585);
        double y=stage(roll+c,x,1,-2,1,-1.99004745483398,.99007225036621);
        hop[i/HOP]+=y*y;
    }
}

static double lufs(int first, int last) {
    double hop[MAX/HOP+1]={0};
    int length=last-first;
    weight(first,last,hop);
    double gate=pow(10,(-70+.691)/10), mean=0;
    for (int pass=0; pass<2; pass++) {
        double sum=0;
        int n=0;
        for (int j=3; j<length/HOP; j++) {
            double power=(hop[j]+hop[j-1]+hop[j-2]+hop[j-3])/(4*HOP);
            if (power>=gate) { sum+=power; n++; }
        }
        if (!n) return -INFINITY;
        mean=sum/n;
        gate=fmax(gate,mean/10);
    }
    return -.691+10*log10(mean);
}

// Three fractional phases plus the original sample, Blackman-windowed
// sinc. Carry the interpolation window across scene boundaries.
static void measure(const char *name, int first, int last) {
    enum { HALF=16 };
    double h[3][2*HALF], peak=0, tp=0;
    const double pi=acos(-1);
    for (int phase=0; phase<3; phase++) for (int k=0; k<2*HALF; k++) {
        double x=k-HALF+1-.25*(phase+1), w=pi*x/HALF;
        h[phase][k]=sin(pi*x)/(pi*x)*(.42+.5*cos(w)+.08*cos(2*w));
    }
    for (int i=2*first; i<2*last; i++) {
        assert(isfinite(audio[i]));
        peak=fmax(peak,fabs(audio[i]));
        for (int j=0; j<3; j++) {
            double x=0;
            for (int k=0; k<2*HALF; k++) {
                int at=i+2*(k-HALF+1);
                if ((unsigned)at<2u*begin[LETTERS+1]) x+=h[j][k]*audio[at];
            }
            tp=fmax(tp,fabs(x));
        }
    }
    tp=fmax(tp,peak);
    printf("%s %d %.3fs %.2f LUFS %.2f dBFS %.2f dBTP\n",name,first,first/(double)RATE,lufs(first,last),
           20*log10(peak),20*log10(tp));
    assert(tp<=pow(10,-1./20));
}

static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

// Three-second windows, one second stride. Gate in power, then rank.
static double range(int length) {
    double hop[MAX/HOP+1]={0}, power[MAX/RATE], sum=0;
    weight(0,length,hop);
    int n=0;
    for (int i=0; i+30<=length/HOP; i+=10) {
        double p=0;
        for (int j=i; j<i+30; j++) p+=hop[j];
        p/=3*RATE;
        if (p<pow(10,(-70+.691)/10)) continue;
        sum+=p;
        power[n++]=p;
    }
    assert(n);
    double gate=sum/n/100;
    int m=0;
    for (int i=0; i<n; i++) if (power[i]>=gate) power[m++]=power[i];
    assert(m);
    qsort(power,m,sizeof *power,compare);
    double lo=10*log10(power[(m-1)*10/100])-.691, hi=10*log10(power[(m-1)*95/100])-.691;
    printf("LRA %d frames gates -70 %.2f survivors %d %d P10 %.2f P95 %.2f range %.2f\n",
           length,10*log10(gate)-.691,n,m,lo,hi,hi-lo);
    return hi-lo;
}

static void calibration(void) {
    for (int i=0; i<30*RATE; i++) audio[2*i]=.1*sin(2*acos(-1)*1000*i/RATE);
    assert(range(30*RATE)<.01);
    for (int i=0; i<15*RATE; i++) audio[2*i]*=.25f;
    assert(fabs(range(30*RATE)-20*log10(4))<.01);
}

static int occupancy(const Engine *a, uint64_t before) {
    int n=0;
    for (int t=0; t<TRACKS; t++) {
        int active=0;
        for (int k=0; k<VOICES; k++) active+=!!a->voice[t][k].stage;
        // Generator allocation can only steal when a track fills all six lanes.
        static int previous[2][TRACKS];
        int *last=&previous[a==&old][t];
        if (a->song.source[t].param[SOURCE_TYPE] && *last && a->serial!=before) {
            int fresh=0;
            for (int k=0; k<VOICES; k++) fresh+=a->voice[t][k].serial>before;
            assert(*last+fresh<=VOICES);
        }
        *last=active;
        n+=active;
    }
    assert(n<VOICE_BUDGET);
    return n;
}

static void trace(int n, uint64_t serial, uint64_t previous) {
    int i=e.letter;
    assert(n>=begin[i] && n<begin[i+1] && e.row>=row[i] && e.row<row[i+1]);
    if (n==begin[i]) assert(e.row==row[i] && !e.chain_row);
    if (!(rows&(1<<e.row))) {
        printf("Row %02X frame %d\n",e.row,n);
        if (e.row!=row[i]) assert(n==(i==4 ? 3452840 : begin[i]+8*RATE));
    }
    rows|=1<<e.row;
    if (e.chord>=0) chords[i]|=1<<e.chord;
    assert(e.bpm>=120 && e.bpm<=122);
    speeds[i]|=1<<(e.bpm-120);
    if (e.bus.active.flags&TAPE_STOP) { assert(i==4); brake++; }
    int active=occupancy(&e,serial);
    if (active>voices[i]) voices[i]=active;
    if (e.fade_units) {
        assert(i==9 && old.song.enabled==0x68 && old.song.source[5].param[SOURCE_TYPE]==FIREFLIES);
        int m=occupancy(&old,fade ? previous : serial);
        if (m>outgoing) outgoing=m;
        if (m+active>overlap) overlap=m+active;
        fade++;
    }
    for (int t=0; t<TRACKS; t++) {
        Part *p=&part[i][t];
        if (!(parts[i]&(1<<t))) {
            if (n>=begin[i]+256 && !(i==9 && n<begin[i]+2*RATE))
                assert(!e.stem[t][0] && !e.stem[t][1]);
            continue;
        }
        int source=e.song.source[t].param[SOURCE_TYPE];
        if (serial!=e.serial && e.song.order[e.row][t]!=EMPTY) for (int k=0; k<VOICES; k++) {
            Voice *v=&e.voice[t][k];
            if (!v->stage || v->serial<=serial || !v->level) continue;
            p->kind=v->patch.param[TYPE]; p->source=source;
            p->attacks++;
            kinds[p->kind]++; sources[source]++; filters[v->patch.param[FILTER_TYPE]]++;
            if (t==3) {
                int chain=e.song.order[e.row][t], phrase=e.song.chain[chain][e.chain_row];
                int step=i==5 || i==8 ? 0 : e.bar_step;
                assert(k<4 && v->note==song.phrase[phrase][step][k].field[NOTE]+e.transpose);
            }
            if (t==1) {
                assert(k<4 && v->instrument==8+k);
                lanes[k]++;
            }
        }
        for (int c=0; c<2; c++) {
            double x=e.stem[t][c];
            p->energy+=x*x;
            p->peak=fmax(p->peak,fabs(x));
        }
    }
    if (!(n%CONTROL)) for (int j=0; j<3; j++) {
        const int *m=song.mod[j];
        if ((j<2 || i==6) && fabs(e.stem[m[TARGET]][0])>.0001 && fabs(e.input[m[FROM]])>.001 &&
            fabs(e.mod[m[TARGET]][m[DEST]])>.0001) routes|=1<<j;
    }
}

static void check_pcm(FILE *f, float x) {
    int v=(int)(x*8388607);
    for (int j=0; j<24; j+=8) assert(fgetc(f)==(int)(((unsigned)v>>j)&255));
}

static void render(int pass) {
    static FILE *files[TRACKS+1];
    int end=pass==2 ? begin[10] : MAX;
    double peak[LETTERS+1]={0}, reduction=0;
    int limited=0;
    start(&e,&old);
    if (!pass) {
        start(&twin,&other);
        for (int i=0; i<=TRACKS; i++) {
            char name[64]="build/tutorial2.wav";
            if (i) snprintf(name,sizeof name,"build/tutorial2-T%d.wav",i);
            files[i]=fopen(name,"rb");
            assert(files[i] && !fseek(files[i],44,SEEK_SET));
        }
    }
    take=pass;
    for (int n=0; n<end; n++) {
        e.fill=pass && n>=begin[9]+8*RATE && n<begin[10]-(pass==2 ? 2*RATE : 0);
        if (n==MUSIC) { engine_tail(&e); if (!pass) engine_tail(&twin); }
        float *x=audio+2*n, check[2];
        uint64_t before=e.serial, previous=old.serial;
        engine_render(&e,x,1);
        double gr=-20*log10(1-e.bus.master.comp.mix*e.bus.master.comp.reduction);
        int l=n<MUSIC ? e.letter : LETTERS;
        assert(isfinite(gr) && gr<=2);
        peak[l]=fmax(peak[l],gr);
        reduction=fmax(reduction,gr);
        limited+=e.bus.master.reduction>0;
        if (!pass) {
            engine_render(&twin,check,1);
            assert(!memcmp(x,check,sizeof check) && !memcmp(e.stem,twin.stem,sizeof e.stem));
            if (n<MUSIC) trace(n,before,previous);
        }
        float gain=MAX-n<=RATE/5 ? (MAX-n-1)/(float)(RATE/5) : 1;
        for (int t=0; t<=TRACKS; t++) for (int c=0; c<2; c++) {
            float y=t ? e.stem[t-1][c] : x[c];
            assert(isfinite(y) && fabsf(y)<1);
            if (!pass) check_pcm(files[t],y*gain);
            if (!t) x[c]*=gain;
        }
    }
    take=-1;
    printf("Take %d rim %d snare %d repeats up/down %d/%d\n",pass,fill[pass][0],fill[pass][1],
           ramps[pass][RAMP_UP],ramps[pass][RAMP_DOWN]);
    assert(fill[pass][0]==(pass==0 ? 4 : pass==1 ? 0 : 2));
    assert(fill[pass][1]==(pass==0 ? 0 : pass==1 ? 10 : 5));
    assert(ramps[pass][RAMP_UP]==6+fill[pass][1]/5 && ramps[pass][RAMP_DOWN]==2*fill[pass][1]/5);
    if (pass==2) return;
    if (!pass) for (int i=0; i<=TRACKS; i++) assert(fgetc(files[i])==EOF && !ferror(files[i]) && !fclose(files[i]));
    for (int i=0; i<=LETTERS; i++) {
        char label[]={'A'+i,0};
        printf("GR %.3f ",peak[i]);
        measure(i==LETTERS ? "Tail" : label,begin[i],begin[i+1]);
    }
    measure(pass ? "Held" : "Master",0,MAX);
    printf("Peak reduction %.3f limiter frames %d\n",reduction,limited);
    assert(!limited && reduction>0 && peak[10]>0);
    double loud=lufs(0,MAX);
    assert(loud>=-12 && loud<=-11 && range(MUSIC)>=6 && range(MAX)>=6);
}
static double db(double power, int frames) {
    return 10*log10(power/(2*frames));
}

static void coverage(void) {
    printf("Rows %04x routes %x fade %d outgoing %d overlap %d brake %d\n",rows,routes,fade,outgoing,overlap,brake);
    assert(rows==0xffff && routes==7 && fade==2*RATE && outgoing && brake>23000 && brake<24000);
    // Mute the same track throughout, preserving tool scheduling, random
    // streams, and the histories feeding the shared returns and sidechains.
    for (int t=0; t<TRACKS; t++) {
        int mute[LETTERS];
        for (int i=0; i<LETTERS; i++) {
            SongScene *c=song.arrangement.scene+i;
            mute[i]=c->mute;
            c->mute|=1<<t;
        }
        start(&e,&old);
        for (int i=0; i<LETTERS; i++) {
            for (int n=begin[i]; n<begin[i+1]; n+=256) {
                float x[512];
                int length=begin[i+1]-n;
                if (length>256) length=256;
                engine_render(&e,x,length);
                assert(e.letter==i);
                for (int k=0; k<2*length; k++) {
                    double d=x[k]-audio[2*n+k];
                    part[i][t].diff+=d*d;
                }
            }
            song.arrangement.scene[i].mute=mute[i];
        }
    }
    for (int i=0; i<LETTERS; i++) {
        int frames=begin[i+1]-begin[i];
        printf("Scene %c voices %d chords %x speeds %x\n",'A'+i,voices[i],chords[i],speeds[i]);
        assert(speeds[i]==(i==4 || i==5 ? 7 : 1));
        assert(chords[i]==(strchr("CFGHIK",'A'+i) ? 15 : !i || i==11 ? 0 : 1));
        for (int t=0; t<TRACKS; t++) {
            const Part *p=&part[i][t];
            if (!(parts[i]&(1<<t))) { assert(!p->attacks); continue; }
            printf("Part %c T%d %s %d %d %d %.2f %.2f %.2f\n",'A'+i,t+1,type_name[p->kind],
                   p->source,p->attacks,p->repeats,db(p->energy,frames),20*log10(p->peak),db(p->diff,frames));
            assert(p->attacks && p->energy>.01 && p->diff>.01);
            if (t==3) assert(p->attacks==(i==5 || i==8 ? 32 : 64));
        }
    }
    int types=0, tools=0;
    for (int i=0; i<TYPES; i++) if (kinds[i]) {
        types++;
        printf("Kind %s %d\n",type_name[i],kinds[i]);
    }
    for (int i=0; i<SOURCES; i++) if (sources[i]) {
        tools+=i!=PHRASE_SOURCE;
        printf("Source %d %d\n",i,sources[i]);
    }
    for (int i=0; i<4; i++) { printf("Lane %d %d\n",i,lanes[i]); assert(lanes[i]); }
    printf("Filters LP HP BP %d %d %d\n",filters[LP],filters[HP],filters[BP]);
    assert(types==15 && tools==9 && filters[LP] && filters[HP] && filters[BP]);
}

// Start two isolated copies from the same scene. No changes to the master
// or transport except the one bypass under test.
static void probe(int i, int test) {
    song.arrangement.order[0]=i;
    start(&e,&old);
    start(&twin,&other);
    song.arrangement.order[0]=0;
    switch (test) {
    case 0: twin.song.send[3][0]=0; break;
    case 1: e.song.send[3][0]=twin.song.send[3][0]=0; twin.song.bus[DELAY_MIX]=0; break;
    case 2: twin.song.bus[ROOM_MIX]=0; break;
    case 3: twin.song.fx[PUMP_ON]=0; break;
    case 4: twin.song.fx[DUCK_AMOUNT]=0; break;
    case 5: twin.scene_mute=1; break;
    case 6: twin.scene_mute=128; break;
    case 7: twin.scene_mute=0; break;
    }
    double diff=0, bass=0, strings=0, early=0, late=0;
    for (int n=0; n<4*RATE; n++) {
        float a[2], b[2];
        engine_render(&e,a,1);
        engine_render(&twin,b,1);
        if (test<3) assert(!memcmp(e.stem,twin.stem,sizeof e.stem));
        if (test==6) {
            assert(!twin.bus.master.depth);
            if (n<RATE) early=fmax(early,e.bus.master.depth);
            else if (n<2*RATE) late=fmax(late,e.bus.master.depth);
        }
        for (int c=0; c<2; c++) {
            diff+=fabs(a[c]-b[c]);
            bass+=fabs(e.stem[2][c]-twin.stem[2][c]);
            strings+=fabs(e.stem[6][c]-twin.stem[6][c]);
        }
    }
    printf("Probe %c %d delta %.2f bass %.2f strings %.2f duck %.3f/%.3f\n",
           'A'+i,test,diff,bass,strings,early,late);
    assert(diff>1);
    if (test==3 || test==7) assert(bass>1 && !strings);
    if (test==4 || test==6) assert(strings>1 && !bass);
    if (test==5) assert(!bass && !strings);
    if (test==6) assert(early>late && late>0);
}

// In the plain grid zero one kit sound at a time. Identical sequencer
// events and RNG consumption isolate its contribution to T2 and the mix.
static void kit(void) {
    for (int lane=0; lane<4; lane++) {
        start(&e,&old); start(&twin,&other);
        twin.song.instrument[8+lane].param[GAIN]=0;
        int row=lane==3 ? 5 : lane==2 ? 9 : 0;
        engine_play(&e,row,0,EMPTY); engine_play(&twin,row,0,EMPTY);
        double stem=0, master=0;
        for (int n=0; n<4*RATE; n++) {
            float a[2], b[2];
            engine_render(&e,a,1); engine_render(&twin,b,1);
            for (int c=0; c<2; c++) {
                double x=e.stem[1][c]-twin.stem[1][c], y=a[c]-b[c];
                stem+=x*x; master+=y*y;
            }
        }
        printf("Kit %d stem %.2f mix %.2f\n",lane,db(stem,4*RATE),db(master,4*RATE));
        assert(stem>.01 && master>.01);
    }
}

static void plain(void) {
    song.arrangement.length=0;
    kit();
    start(&e,&old);
    int mask=0;
    for (int r=0; r<16; r++) {
        double energy[TRACKS]={0};
        for (int j=0; j<row_bars(&song,r)*2*RATE; j++) {
            float x[2];
            engine_render(&e,x,1);
            assert(e.row==r && !e.arranged && e.bpm==120 && isfinite(x[0]) && isfinite(x[1]));
            mask|=1<<e.row;
            if (j>256) for (int t=0; t<TRACKS; t++) energy[t]+=fabs(e.stem[t][0]);
        }
        for (int t=0; t<TRACKS; t++) if (song.order[r][t]!=EMPTY) assert(energy[t]>1);
    }
    assert(mask==0xffff && e.frame==192*RATE);
    float x[2];
    engine_render(&e,x,1);
    assert(!e.row);
    puts("Plain loop 96 bars, all written parts sound");
}

int main(void) {
    char error[128];
    assert(song_load(&song,"app/songs/tutorial2.tfly",error,sizeof error));
    assert(!song_needs_pack(&song) && sample_load(&bank.slot[1],"app/samples/01.wav"));
    Plan plan;
    assert(export_plan(&song,0,&plan) && plan.arranged && plan.bars==96 && plan.stems);
    assert(plan.music==MUSIC && plan.frames==MAX && plan.bits==24 && plan.rate==RATE);
    assert(plan.frames>=150*RATE && plan.frames<=210*RATE);
    const int *f=song.fx;
    assert(f[REVERB]==ROOM && f[PING_PONG] && f[PUMP_ON] && f[PUMP_KEY]==1 && f[PUMP_MASK]==4);
    assert(f[DUCK_KEY]==8 && f[DUCK_MASK]==64 && f[LIMITER] && f[COMP_ON]);
    assert(!f[COMP_AUTO] && !f[COMP_MAKEUP] && !f[GLUE] && f[WARMTH]<=40);
    for (int j=EQ_LOW; j<=EQ_HIGH; j++) assert(abs(f[j])<=3);
    grid();
    calibration();
    engine_init(&e,&song,&bank);
    assert(export_wav(&e,"build/tutorial2.wav",&plan,NULL,NULL));
    render(0);
    coverage();
    render(1);
    render(2);
    for (int j=0; j<8; j++) probe(j<2 ? 2 : j==2 ? 8 : j==7 ? 11 : 3,j);
    plain();
    bank_free(&bank);
}
