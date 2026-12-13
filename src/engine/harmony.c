// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <math.h>

const Scale chord_tones[QUALITIES]={
    {3,{0,4,7}}, {3,{0,3,7}}, {3,{0,3,6}}, {4,{0,4,7,10}},
    {4,{0,4,7,11}}, {4,{0,3,7,10}}, {3,{0,2,7}}, {3,{0,5,7}}
};

const Progression progressions[PROGRESSIONS]={
    {4,{{0,MAJ,1},{7,MAJ,1},{9,MIN,1},{5,MAJ,1}}},
    {4,{{9,MIN,1},{5,MAJ,1},{0,MAJ,1},{7,MAJ,1}}},
    {3,{{2,MIN,1},{7,MAJ,1},{0,MAJ,2}}},
    {4,{{0,MIN,1},{8,MAJ,1},{3,MAJ,1},{10,MAJ,1}}},
    {7,{{0,DOM7,4},{5,DOM7,2},{0,DOM7,2},{7,DOM7,1},{5,DOM7,1},{0,DOM7,1},{7,DOM7,1}}},
    {3,{{0,MIN,1},{5,MIN,1},{7,MIN,1}}},
    {4,{{0,MIN,1},{10,MAJ,1},{8,MAJ,1},{7,MAJ,1}}},
    {1,{{0,MAJ,1}}}
};

int chord_index(const Progression *p, uint64_t bar) {
    if (!p->count) return EMPTY;
    int total=0;
    for (int i=0; i<p->count; i++) total+=p->chord[i].bars;
    int left=bar%total;
    for (int i=0; i<p->count; i++)
        if ((left-=p->chord[i].bars)<0) return i;
    return EMPTY;
}

void update_chord(Engine *e) {
    const Progression *p=e->preview.count ? &e->preview : &e->song.progression;
    uint64_t bar=e->first_step/bar_steps(&e->song)+e->tempo_clock/bar_units(&e->song);
    e->chord=chord_index(p,bar);
}

const Chord *current_chord(const Engine *e) {
    const Progression *p=e->preview.count ? &e->preview : &e->song.progression;
    return e->chord>=0 && e->chord<p->count ? &p->chord[e->chord] : NULL;
}

int role_note(const Song *s, int note, int octave) {
    int base=12*(octave+1);
    const Tuning *a=&s->tuning;
    if (!degree_mode(a)) return base+note%12;
    double cents=(s->root-base)*100+degree_cents(a,note-s->root);
    return wrap_note(s,note-a->n*(int)floor(cents/a->cents[a->n]));
}

// Project each chromatic chord tone onto the tuning, collapsing unisons
// on sparse scales. Search adjacent periods to include inversions.
static unsigned chord_mask(const Tuning *a, const Chord *c) {
    const Scale *ch=&chord_tones[c->quality];
    unsigned mask=0;
    for (int i=0; i<ch->n; i++) {
        int d=nearest_degree(a,100*(c->degree+ch->semitone[i]));
        mask|=1u<<(d%a->n);
    }
    return mask;
}

static int tuned_chord(const Song *s, const Chord *c, int note) {
    const Tuning *a=&s->tuning;
    unsigned mask=chord_mask(a,c);
    int best=note;
    double distance=INFINITY;
    for (int i=0; i<a->n; i++) if (mask&(1u<<i)) {
        int below=note-(note-s->root-i+128*a->n)%a->n;
        for (int k=below; k<=below+a->n; k+=a->n) {
            double d=fabs(degree_cents(a,k-s->root)-degree_cents(a,note-s->root));
            if ((unsigned)k<128 && (d<distance || (d==distance && k<best))) {
                best=k;
                distance=d;
            }
        }
    }
    return best;
}

int follow_note(const Engine *e, int t, int note) {
    const Harmony *h=&e->song.harmony[t];
    const Chord *c=current_chord(e);
    if (c && h->follow) {
        // Give the first sixteenth of each beat to the chord. Off-beat
        // triggers can pass through any scale degree.
        if (h->follow==FOLLOW_CHORD || group_start(&e->song,e->bar_step)) {
            if (degree_mode(&e->song.tuning)) note=tuned_chord(&e->song,c,note);
            else note=snap_pitch(&chord_tones[c->quality],(e->song.root+c->degree)%12,note);
        } else note=snap_note(&e->song,note);
    }
    if (h->role==ROLE_BASS) note=role_note(&e->song,note,h->octave);
    return note;
}

// Stack every other scale degree. In a chord use the next two chord
// tones, wrapping for inversions. Keep the lead literal on unlocked lanes.
int harmony_notes(const Engine *e, int t, int note, int extra[2]) {
    const Harmony *h=&e->song.harmony[t];
    const Chord *c=current_chord(e);
    int mode=h->harmony, n=0;
    if (!mode) return 0;
    const Tuning *a=&e->song.tuning;
    if (degree_mode(a)) {
        int d=(note-e->song.root+128*a->n)%a->n;
        unsigned mask=c && h->follow ? chord_mask(a,c) : 0;
        int offset=0;
        for (int j=1; j<=2; j++) {
            if (mask&(1u<<d)) {
                do offset++; while (!(mask&(1u<<((d+offset)%a->n))));
            } else offset=a->n<=8 ? 2*j : nearest_degree(a,j==1 ? 400 : 700);
            if (j==1 && mode!=TRIAD && mode!=THIRD) continue;
            if (j==2 && mode!=TRIAD && mode!=FIFTH && mode!=POWER) continue;
            int pitch=wrap_note(&e->song,note+offset);
            if (pitch!=note && (!n || pitch!=extra[0])) extra[n++]=pitch;
        }
        if (mode==OCTAVE || mode==POWER) {
            int pitch=note+a->n<=127 ? note+a->n : note-a->n;
            if (!n || pitch!=extra[0]) extra[n++]=pitch;
        }
        return n;
    }
    int root=e->song.root%12, stride=2;
    const Scale *s=&scales[e->song.scale];
    if (c && h->follow) {
        int tonic=(root+c->degree)%12;
        const Scale *tones=&chord_tones[c->quality];
        if (snap_pitch(tones,tonic,note)==note) {
            s=tones;
            root=tonic;
            stride=1;
        }
    }
    int base=snap_pitch(s,root,note);
    int i=0;
    while (s->semitone[i]!=(base-root+12)%12) i++;
    for (int j=1; j<=2; j++) {
        if (j==1 && mode!=TRIAD && mode!=THIRD) continue;
        if (j==2 && mode!=TRIAD && mode!=FIFTH && mode!=POWER) continue;
        int k=i+stride*j;
        int pitch=base-s->semitone[i]+s->semitone[k%s->n]+12*(k/s->n);
        if (s==&scales[CHROMATIC]) pitch=note+(j==1 ? 4 : 7);
        while (pitch>127) pitch-=12;
        if (pitch!=note) extra[n++]=pitch;
    }
    if (mode==OCTAVE || mode==POWER) extra[n++]=note<=115 ? note+12 : note-12;
    return n;
}
