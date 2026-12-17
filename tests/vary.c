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
            const int *f=x->phrase[p][j][k].field,*g=y->phrase[p][j][k].field;
            hits+=((unsigned)f[NOTE]<OFF)-((unsigned)g[NOTE]<OFF);
            if ((unsigned)f[NOTE]>=OFF) continue;
            const int *q=x->instrument[f[INSTRUMENT]].param;
            if (q[TYPE]==DRUM && q[DRUM_MODEL]==KICK && !(j%4))
                assert(f[NOTE]==g[NOTE] && f[INSTRUMENT]==g[INSTRUMENT]);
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
            int *f=b.phrase[p][j][k].field, *h=a.phrase[p][j][k].field;
            if (g==V_TEMPO && f[FX]==TEMPO) f[VALUE]=h[VALUE];
            if ((g==V_KEY || g==V_NOTES) && (unsigned)f[NOTE]<OFF) {
                assert((unsigned)h[NOTE]<OFF);
                if (h[NOTE]!=f[NOTE] && snap_note(&base,f[NOTE])==f[NOTE])
                    assert(snap_note(&a,h[NOTE])==h[NOTE]);
                f[NOTE]=h[NOTE];
            }
            if (g==V_GROOVE) {
                b.phrase[p][j][k]=a.phrase[p][j][k];
                b.rule[p][j][k]=a.rule[p][j][k];
            }
        }
        assert(!memcmp(&a,&b,sizeof a));
    }
}

static void isolated(void) {
    song_init(&base);
    base.root=60; base.scale=MINOR;
    base.order[0][0]=base.order[1][1]=base.chain[0][0]=0;
    int pitches[]={60,63,67,65,70,69,62};
    for (int i=0; i<7; i++) base.phrase[0][i][0].field[NOTE]=pitches[i];
    for (int seed=0; seed<50; seed++) {
        song_vary(&base,&a,seed,3|(1<<V_NOTES),V_MEDIUM);
        assert(a.scale==MINOR || a.scale==DORIAN || a.scale==PHRYGIAN || a.scale==HARMONIC_MINOR);
        for (int i=0; i<STEPS; i++) {
            int n=a.phrase[0][i][0].field[NOTE];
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

int main(int argc, char **argv) {
    isolated();
    for (int i=1; i<argc; i++) {
        char error[96];
        assert(song_load(&base,argv[i],error,sizeof error));
        uint32_t hash=song_hash(&base);
        assert(hash && !*base.title);
        ownership();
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
        printf("Vary %s: 150 structures, 24 locks and 10 disabled streams passed\n",argv[i]);
    }
}
