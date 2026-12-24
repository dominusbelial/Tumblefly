// SPDX-License-Identifier: GPL-3.0-or-later
#include "../src/engine/engine.h"
#include <assert.h>
#include <string.h>
#include <stdlib.h>

static Song base, a, b, loaded;

#define SAME(x,y,field) assert(!memcmp(&(x)->field,&(y)->field,sizeof (x)->field))
static void state(const SceneState *x, const SceneState *y, int lock) {
    SAME(x,y,enabled); SAME(x,y,tuning); SAME(x,y,pads); SAME(x,y,pad_count); SAME(x,y,harmony);
    SAME(x,y,rhythm); SAME(x,y,volume); SAME(x,y,progression.count);
    for (int i=0; i<x->progression.count; i++) SAME(x,y,progression.chord[i].bars);
    for (int i=0; i<INSTRUMENTS; i++) {
        SAME(x,y,instrument[i].param[TYPE]); SAME(x,y,instrument[i].slices);
        SAME(x,y,instrument[i].folder); SAME(x,y,instrument[i].param[UNISON]);
        SAME(x,y,instrument[i].param[GRAIN_DENSITY]);
        for (int j=0; j<4; j++) SAME(x,y,instrument[i].param[zone_slot(j)]);
    }
    for (int t=0; t<TRACKS; t++) {
        SAME(x,y,source[t].param[SOURCE_TYPE]); SAME(x,y,source[t].memory);
        SAME(x,y,arpeg[t].mode);
        if (!(lock&(1<<t))) continue;
        SAME(x,y,source[t]); SAME(x,y,arpeg[t]); SAME(x,y,feel[t]); SAME(x,y,send[t]);
        SAME(x,y,instrument[x->source[t].param[PATCH_ID]]);
        for (int j=0; j<x->pad_count[t]; j++) SAME(x,y,instrument[x->pads[t][j]]);
    }
}

static void structure(const Song *x, const Song *y, int lock) {
    SAME(x,y,midi); SAME(x,y,midi_clock); SAME(x,y,pad_cc);
    SAME(x,y,chain); SAME(x,y,order); SAME(x,y,output); SAME(x,y,fx[LIMITER]);
    assert(song_bars(x)==song_bars(y));
    assert(y->bus[FEEDBACK]<=(95-y->fx[PING_PONG]));
    assert(!memcmp(&x->arrangement,&y->arrangement,offsetof(Arrangement,scene)));
    SceneState before, after;
    scene_capture(&before,x);
    scene_capture(&after,y);
    state(&before,&after,lock);
    for (int i=0; i<x->arrangement.count; i++) {
        const SongScene *c=x->arrangement.scene+i, *d=y->arrangement.scene+i;
        assert(!memcmp(c,d,offsetof(SongScene,state)));
        state(&c->state,&d->state,lock);
        assert(d->state.bpm-c->state.bpm==y->bpm-x->bpm);
    }
    for (int i=0; i<MODS; i++) {
        assert(!memcmp(x->mod[i],y->mod[i],AMOUNT*sizeof(int)));
        if (lock&(1<<x->mod[i][TARGET])) SAME(x,y,mod[i]);
    }
    for (int t=0; t<TRACKS; t++) if (lock&(1<<t)) {
        SAME(x,y,automation.lane[t]);
        for (int i=0; i<ROWS; i++) {
            int c=x->order[i][t];
            if (c<0) continue;
            for (int j=0; j<STEPS; j++) {
                int p=x->chain[c][j];
                if (p<0) continue;
                SAME(x,y,phrase[p]); SAME(x,y,rule[p]);
            }
        }
    }
    SAME(x,y,automation.count);
    for (int i=0; i<x->automation.count; i++) {
        SAME(x,y,automation.move[i].fx);
        assert(x->automation.move[i].step/bar_steps(x)==y->automation.move[i].step/bar_steps(y));
    }
    for (int p=0; p<PHRASES; p++) {
        int hits=0;
        for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
            const Step *f=&x->phrase[p][j][k], *g=&y->phrase[p][j][k];
            hits+=((unsigned)f->note<OFF)-((unsigned)g->note<OFF);
            if ((unsigned)f->note>=OFF) continue;
            const int *q=x->instrument[f->instrument].param;
            if (q[TYPE]==DRUM && q[DRUM_MODEL]==KICK && !(j%4))
                assert(f->note==g->note && f->instrument==g->instrument);
        }
        assert(!hits);
    }
}

static void roundtrip(void) {
    char error[96];
    assert(song_save(&a,"build/varied.tfly"));
    assert(song_load(&loaded,"build/varied.tfly",error,sizeof error));
    SAME(&a,&loaded,vary); SAME(&a,&loaded,title);
    assert(song_hash(&loaded)==song_hash(&a));
    assert(song_save(&b,"build/repeat.tfly"));
    FILE *x=fopen("build/varied.tfly","rb"), *y=fopen("build/repeat.tfly","rb");
    assert(x && y);
    int c;
    do { c=fgetc(x); assert(c==fgetc(y)); } while (c!=EOF);
    fclose(x); fclose(y);
}

// Re-enable one stream at a time. Whitelist only fields it owns,
// then require the rest of each complete image to compare byte for byte.
static void ownership(void) {
    for (int g=0; g<V_GROUPS; g++) {
        song_vary(&base,&a,17,1u<<g,V_WILD);
        b=base;
        b.vary=a.vary;
        memcpy(b.title,a.title,sizeof b.title);
        if (g==V_FX) {
            memcpy(b.bus,a.bus,sizeof b.bus);
            memcpy(b.fx,a.fx,sizeof b.fx);
        } else if (g==V_MOVES) b.automation=a.automation;
        else if (g==V_MODS) {
            memcpy(b.lfo,a.lfo,sizeof b.lfo);
            memcpy(b.mod,a.mod,sizeof b.mod);
        }
        for (int i=-1; i<a.arrangement.count; i++) {
            SceneState x,y;
            if (i<0) { scene_capture(&x,&a); scene_capture(&y,&b); }
            else { x=a.arrangement.scene[i].state; y=b.arrangement.scene[i].state; }
            if (g==V_KEY) { y.root=x.root; y.scale=x.scale; }
            if (g==V_TEMPO) y.bpm=x.bpm;
            if (g==V_GROOVE) memcpy(y.feel,x.feel,sizeof y.feel);
            if (g==V_CHORDS) y.progression=x.progression;
            if (g==V_SOUNDS) memcpy(y.instrument,x.instrument,sizeof y.instrument);
            if (g==V_TOOLS) {
                memcpy(y.source,x.source,sizeof y.source);
                memcpy(y.arpeg,x.arpeg,sizeof y.arpeg);
            }
            if (g==V_FX) memcpy(y.send,x.send,sizeof y.send);
            if (i<0) scene_restore(&b,&y,true,0);
            else b.arrangement.scene[i].state=y;
        }
        for (int p=0; p<PHRASES; p++) for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
            Step *f=&b.phrase[p][j][k], *h=&a.phrase[p][j][k];
            if (g==V_TEMPO && f->fx==TEMPO) f->value=h->value;
            if ((g==V_KEY || g==V_NOTES) && (unsigned)f->note<OFF) {
                assert((unsigned)h->note<OFF);
                if (h->note!=f->note && snap_note(&base,f->note)==f->note)
                    assert(snap_note(&a,h->note)==h->note);
                f->note=h->note;
            }
            if (g==V_GROOVE) {
                b.phrase[p][j][k]=a.phrase[p][j][k];
                b.rule[p][j][k]=a.rule[p][j][k];
            }
        }
        assert(!memcmp(&a,&b,sizeof a));
    }
}

// Reconstruct the allowed changes in a clean copy of the original.
// Include dormant storage and bytes omitted by the canonical writer.
static void scoped(void) {
    unsigned owner[PHRASES]={0}, patch[INSTRUMENTS]={0};
    int phrase=0, chain=0;
    for (int r=0; r<ROWS; r++) for (int t=0; t<TRACKS; t++) {
        int c=base.order[r][t];
        if (c==EMPTY) continue;
        for (int j=0; j<STEPS; j++) {
            int p=base.chain[c][j];
            if (p==EMPTY) continue;
            chain=c; phrase=p;
            owner[p]|=1u<<t;
        }
    }
    for (int p=0; p<PHRASES; p++) for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++) {
        const Step *f=&base.phrase[p][j][k];
        if ((unsigned)f->note<OFF) patch[f->instrument]|=owner[p];
    }
    SceneState before;
    scene_capture(&before,&base);
    for (int i=-1; i<base.arrangement.count; i++) {
        const SceneState *s=i<0 ? &before : &base.arrangement.scene[i].state;
        for (int t=0; t<TRACKS; t++) {
            patch[s->source[t].param[PATCH_ID]]|=1u<<t;
            for (int j=0; j<s->pad_count[t]; j++) patch[s->pads[t][j]]|=1u<<t;
        }
    }
    for (int scope=VS_TRACK; scope<VS_COUNT; scope++) for (int seed=0; seed<20; seed++) {
        int t=seed%TRACKS, count=base.arrangement.count;
        int id[]={0,t,before.source[t].param[PATCH_ID],phrase,chain,count ? seed%count : 0,t};
        Variation v={.scope=scope,.id=id[scope],.seed=seed,.amount=seed%3,.groups=V_ALL};
        if ((scope==VS_SOUND || scope==VS_TOOL) && count && seed%2 && base.arrangement.scene[seed%count].sounds)
            v.scene=seed%count+1;
        song_variation(&base,&a,v,NULL);
        song_variation(&base,&b,v,NULL);
        assert(!memcmp(&a,&b,sizeof a));
        structure(&base,&a,0);
        if (!count && scope==VS_SCENE) { assert(!memcmp(&a,&base,sizeof a)); continue; }
        assert(a.vary.groups==vary_groups(scope));
        b=base;
        b.vary=a.vary;
        memcpy(b.title,a.title,sizeof b.title);
        if (scope==VS_TRACK) {
            for (int j=0; j<MODS; j++) if (base.mod[j][TARGET]==t && !bus_dest(base.mod[j][DEST]))
                b.mod[j][AMOUNT]=a.mod[j][AMOUNT];
            for (int j=0; j<base.automation.lane[t].count; j++)
                b.automation.lane[t].point[j].tick=a.automation.lane[t].point[j].tick;
        }
        for (int i=-1; i<count; i++) {
            SceneState x,y;
            if (i<0) { scene_capture(&x,&a); y=before; }
            else { x=a.arrangement.scene[i].state; y=base.arrangement.scene[i].state; }
            if (scope==VS_SCENE && i==v.id) {
                SongScene *dst=b.arrangement.scene+i, *src=a.arrangement.scene+i;
                memcpy(dst->depth,src->depth,sizeof dst->depth);
                memcpy(dst->shift,src->shift,sizeof dst->shift);
                memcpy(y.instrument,x.instrument,sizeof y.instrument);
                memcpy(y.source,x.source,sizeof y.source);
                memcpy(y.arpeg,x.arpeg,sizeof y.arpeg);
                memcpy(y.send,x.send,sizeof y.send);
            }
            if (scope==VS_TRACK) {
                y.feel[t]=x.feel[t];
                memcpy(y.send[t],x.send[t],sizeof y.send[t]);
                for (int j=0; j<INSTRUMENTS; j++) if (patch[j]==(1u<<t)) y.instrument[j]=x.instrument[j];
            }
            if (scope==VS_TRACK || (scope==VS_TOOL && v.scene==i+1)) {
                y.source[t]=x.source[t]; y.arpeg[t].gate=x.arpeg[t].gate;
            }
            if (scope==VS_SOUND && (!v.scene || v.scene==i+1)) y.instrument[v.id]=x.instrument[v.id];
            if (i<0) scene_restore(&b,&y,true,0);
            else b.arrangement.scene[i].state=y;
        }
        for (int p=0; p<PHRASES; p++) {
            bool allowed=(scope==VS_TRACK && owner[p]==(1u<<t)) || (scope==VS_PHRASE && p==phrase);
            if (scope==VS_CHAIN) for (int j=0; j<STEPS; j++) allowed|=base.chain[chain][j]==p;
            if (!allowed) continue;
            memcpy(b.phrase[p],a.phrase[p],sizeof b.phrase[p]);
            memcpy(b.rule[p],a.rule[p],sizeof b.rule[p]);
        }
        assert(!memcmp(&a,&b,sizeof a));
        if (!seed) roundtrip();
    }
}

static void sharing(void) {
    song_init(&base);
    base.order[0][1]=base.order[1][2]=base.chain[0][0]=base.chain[0][1]=base.chain[1][0]=0;
    base.phrase[0][0][0]=make_step(60,0,80,NONE,0,0);
    base.rule[0][0][0]=(StepRule){3,RAMP_UP,0,0,0};
    base.instrument[0].param[TYPE]=DRUM;
    for (int i=0; i<2; i++) base.arrangement.scene[scene_add(&base,0)].sounds=1;
    base.automation.count=1;
    base.automation.move[0].step=6;
    base.mod[0][AMOUNT]=60;
    Variation v={.scope=VS_PHRASE,.track=1,.copy=V_HERE,.groups=V_ALL,.seed=14};
    assert(vary_sharing(&base,v)==V_SHARED);
    song_variation(&base,&a,v,NULL);
    assert(a.order[0][1]==16 && a.order[1][2]==0 && a.chain[16][0]==16 && a.chain[16][1]==0);
    assert(a.phrase[16][0][0].level!=80 && a.rule[16][0][0].hits==3);
    SAME(&a,&base,phrase[0]); SAME(&a,&base,rule[0]); SAME(&a,&base,chain[0]); SAME(&a,&base,chain[1]);
    v.scope=VS_CHAIN;
    song_variation(&base,&b,v,NULL);
    assert(b.chain[16][0]==16 && b.chain[16][1]==16);
    SAME(&a,&b,phrase[16]); SAME(&base,&b,phrase[0]);
    v.scope=VS_TRACK; v.id=1;
    song_variation(&base,&b,v,NULL);
    SAME(&a,&b,phrase[16]); SAME(&base,&b,phrase[0]);
    v.scope=VS_PHRASE; v.id=0; v.copy=V_EVERYWHERE;
    song_variation(&base,&b,v,NULL);
    SAME(&base,&b,chain); SAME(&base,&b,order);
    assert(b.phrase[0][0][0].level!=80);
    for (int i=0; i<3; i++) {
        Variation next={.scope=i==0 ? VS_SCENE : i==1 ? VS_SOUND : VS_SONG,.groups=V_DEFAULT,
                        .seed=i+1,.amount=V_WILD,.overrides=1u<<V_SOUNDS,.group={[V_SOUNDS]=52}};
        song_variation(&a,&a,next,NULL);
    }
    assert(a.prior_count==3 && a.arrangement.scene[0].shift[0]);
    b=a;
    roundtrip();
    SAME(&a,&loaded,prior);
    assert(vary_replay(&base,&loaded,&b,loaded.vary,NULL));
    assert(!memcmp(&a,&b,sizeof a));
    for (int i=0; i<20; i++) song_variation(&a,&a,v,NULL);
    assert(a.prior_count==V_HISTORY-1);
    b=a;
    roundtrip();
    for (int i=16; i<32; i++) base.phrase[i][0][0]=base.phrase[0][0][0];
    assert(vary_sharing(&base,v)==V_SHARED);
    for (int i=LEGACY_IDS; i<PHRASES; i++) base.phrase[i][0][0]=base.phrase[0][0][0];
    assert(vary_sharing(&base,v)==V_FULL);
    v.copy=V_HERE;
    song_variation(&base,&a,v,NULL);
    assert(!memcmp(&a,&base,sizeof a));

    // M49 stored only the song-wide line.
    FILE *f=fopen("build/old-vary.tfly","w");
    assert(f);
    fputs("TUMBLEFLY 7\nmix 120 80 80 80 80 80 80 80 80\nkey 50 0 1\n"
          "#tf-vary 3 1020 1 0 0 0 7 0 0 0 0 0 0 0 0 0 0 Song v3\nend\n",f);
    fclose(f);
    char error[96];
    assert(song_load(&loaded,"build/old-vary.tfly",error,sizeof error));
    assert(!loaded.prior_count && !loaded.vary.scope && loaded.vary.seed==3);
}

static void musical(void) {
    song_init(&base);
    base.root=60; base.scale=MINOR;
    base.order[0][0]=base.chain[0][0]=base.chain[0][1]=0;
    const int melody[]={60,63,63,70,65,60};
    for (int j=0; j<6; j++) base.phrase[0][j][0]=make_step(melody[j],0,75,GATE,2,0);
    for (int scope=VS_TRACK; scope<=VS_CHAIN; scope++) {
        if (scope==VS_SOUND) continue;
        bool changed=false;
        for (int seed=0; seed<20; seed++) {
            Variation v={.seed=seed,.scope=scope,.amount=V_WILD,.groups=1u<<V_NOTES};
            song_variation(&base,&a,v,NULL);
            changed|=memcmp(a.phrase,base.phrase,sizeof a.phrase)!=0;
            for (int j=0; j<6; j++) {
                int n=a.phrase[0][j][0].note;
                assert(snap_note(&base,n)==n);
                if (j==2) assert(n==a.phrase[0][1][0].note);
                else if (j) assert((n-a.phrase[0][j-1][0].note)*(melody[j]-melody[j-1])>0);
            }
            v.overrides=v.groups;
            v.group[V_NOTES]=v.seed;
            v.seed=42;
            song_variation(&base,&b,v,NULL);
            SAME(&a,&b,phrase);
        }
        assert(changed);
    }

    // Two simultaneous renders share an identical first scene. Only the
    // target letter can hear either the route edit or the moved gesture.
    static Engine dry, wet;
    static Bank bank;
    base.mod[0][AMOUNT]=80;
    base.mod[0][DEST]=MOD_GAIN;
    base.automation.count=1;
    base.automation.move[0]=(Move){6,{.mute=1}};
    base.automation.lane[0].count=1;
    base.automation.lane[0].point[0]=(PadMove){8*TICKS+2,PAD_LEFT|20};
    for (int i=0; i<2; i++) base.arrangement.scene[scene_add(&base,0)].bars=1;
    for (int g=V_MODS; g<=V_MOVES; g+=2) {
        song_variation(&base,&a,(Variation){.scope=VS_SCENE,.id=1,.seed=3,.amount=V_MEDIUM,.groups=1u<<g},NULL);
        engine_init(&dry,&base,&bank); engine_init(&wet,&a,&bank);
        engine_play(&dry,0,0,EMPTY); engine_play(&wet,0,0,EMPTY);
        bool heard=false, stem=false, pad=false;
        for (int i=0; i<750; i++) {
            float x[512], y[512];
            engine_render(&dry,x,256); engine_render(&wet,y,256);
            heard|=memcmp(x,y,sizeof x)!=0;
            stem|=memcmp(dry.stem[0],wet.stem[0],sizeof dry.stem[0])!=0;
            pad|=dry.pad[0].playback!=wet.pad[0].playback;
            if (i<375) assert(!heard && !stem && !pad);
        }
        assert(heard && (g==V_MODS ? stem : pad));
    }
    // Both editors materialize the inherited source bank on first edit.
    base.arrangement.scene[0].sounds=1;
    base.arrangement.scene[0].state.instrument[0].param[TYPE]=SAW;
    base.arrangement.scene[0].state.source[0].param[SOURCE_TYPE]=TUMBLER;
    for (int i=0; i<2; i++) {
        Variation v={.scope=i ? VS_TOOL : VS_SOUND,.scene=2,.inherit=1,.groups=V_DEFAULT};
        song_variation(&base,&a,v,NULL);
        assert(a.arrangement.scene[1].sounds);
        const SceneState *s=&a.arrangement.scene[1].state;
        assert(s->instrument[0].param[TYPE]==SAW && s->source[0].param[SOURCE_TYPE]==TUMBLER);
        SAME(&a,&base,arrangement.scene[0]); SAME(&a,&base,instrument); SAME(&a,&base,source);
    }
}

static void isolated(void) {
    song_init(&base);
    base.root=60; base.scale=MINOR;
    base.order[0][0]=base.order[1][1]=base.chain[0][0]=0;
    int pitches[]={60,63,67,65,70,69,62};
    for (int i=0; i<7; i++) base.phrase[0][i][0].note=pitches[i];
    for (int seed=0; seed<50; seed++) {
        song_vary(&base,&a,seed,3|(1<<V_NOTES),V_MEDIUM);
        assert(a.scale==MINOR || a.scale==DORIAN || a.scale==PHRYGIAN || a.scale==HARMONIC_MINOR);
        for (int i=0; i<STEPS; i++) {
            int n=a.phrase[0][i][0].note;
            if (i>=7) assert(n==EMPTY);
            else if (i==5) assert(n==69+a.root-base.root);
            else assert(snap_note(&a,n)==n);
        }
        assert(abs(a.bpm-base.bpm)<=9);
    }
    song_variation(&base,&a,(Variation){.groups=V_ALL,.locks=2,.seed=7},NULL);
    SAME(&a,&base,phrase); SAME(&a,&base,instrument[0]);
    song_vary(&base,&a,42,1<<V_SOUNDS,V_WILD);
    Variation v={.seed=17,.groups=V_DEFAULT,.overrides=1<<V_SOUNDS,.group={[V_SOUNDS]=42},.amount=V_WILD};
    song_variation(&base,&b,v,NULL);
    SAME(&a,&b,instrument);
    song_vary(&base,&a,17,1<<V_GROOVE,V_WILD);
    SAME(&a,&base,phrase);
    v.groups=1<<V_GROOVE; v.drums=1;
    song_variation(&base,&a,v,NULL);
    assert(memcmp(a.phrase,base.phrase,sizeof a.phrase));
    song_variation(&base,&b,v,NULL);
    roundtrip();
}

// Every tool needs its own two settings. One left out must not turn the
// track into another tool.
static void tools_varied(void) {
    for (int type=1; type<SOURCES; type++) {
        int moved=0;
        song_init(&base);
        for (int t=0; t<TRACKS; t++) base.source[t].param[SOURCE_TYPE]=type;
        for (int seed=1; seed<=8; seed++) {
            song_vary(&base,&a,seed,1u<<V_TOOLS,V_WILD);
            for (int t=0; t<TRACKS; t++) {
                assert(a.source[t].param[SOURCE_TYPE]==type);
                moved+=!!memcmp(a.source[t].param,base.source[t].param,sizeof a.source[t].param);
            }
        }
        assert(moved);
    }
}

int main(int argc, char **argv) {
    isolated();
    tools_varied();
    sharing();
    musical();
    for (int i=1; i<argc; i++) {
        char error[96];
        assert(song_load(&base,argv[i],error,sizeof error));
        uint32_t hash=song_hash(&base);
        assert(hash && !*base.title);
        ownership();
        if (!base.arrangement.count) {
            // Also exercise real scene edits on the non-arranged examples.
            scene_add(&base,0);
            base.arrangement.scene[0].sounds=1;
            scene_add(&base,0);
            scoped();
            memset(&base.arrangement,0,sizeof base.arrangement);
        } else scoped();
        for (int amount=0; amount<=V_WILD; amount++) for (int seed=1; seed<=50; seed++) {
            Variation v={.amount=amount,.seed=seed,.groups=V_ALL};
            song_variation(&base,&a,v,NULL);
            assert(a.vary.hash==hash);
            structure(&base,&a,0);
            if (seed<=8) {
                song_vary(&base,&b,seed,V_ALL,amount);
                assert(!memcmp(&a,&b,sizeof a));
                roundtrip();
                v.locks=1u<<(seed-1);
                song_variation(&base,&a,v,NULL);
                structure(&base,&a,v.locks);
            }
        }
        // Each locked stream is entirely independent of its override.
        for (int g=0; g<V_GROUPS; g++) {
            Variation v={.seed=17,.amount=V_MEDIUM,.groups=V_ALL^(1u<<g)};
            song_variation(&base,&a,v,NULL);
            v.overrides=1u<<g; v.group[g]=UINT32_MAX;
            song_variation(&base,&b,v,NULL);
            b.vary=a.vary;
            assert(!memcmp(&a,&b,sizeof a));
        }
        assert(song_hash(&base)==hash);
        printf("Vary %s: 120 scoped checks, 150 structures, 24 locks and 10 disabled streams passed\n",argv[i]);
    }
}
