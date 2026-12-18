// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"

const char *const shaker_name[]={"R Down","R Up","L Down","L Up","R Accent","L Accent","R Sweep","L Sweep"};
const char *const shape_name[]={"D","G","A7","Dm","Gm","Em","Am","Open"};

// The top four guitar strings and the four middle tiple wires share
// pitches. Cuatro's returning B stays last even when it doubles the D.
int shape_notes(int fret, int shape, int *notes, int *frets) {
    static const int tuning[][4]={{50,55,59,64},{57,62,66,59},
                                  {62,67,71,64},{64,69,74,79}};
    static const int positions[][STRUM_SHAPES][4]={
        {{0,2,3,2},{0,0,0,3},{2,2,2,3},{0,2,3,1},{0,3,3,3},{2,0,0,0},{2,2,1,0},{0}},
        {{0,0,0,3},{2,0,1,0},{0,2,1,2},{0,3,3,3},{1,0,1,3},{2,2,1,0},{0,2,3,1},{0}},
        {{2,0,0,2},{3,2,0,0},{5,4,2,0},{1,0,0,2},{3,1,0,0},{0,2,2,0},{0,3,2,2},{0}}
    };
    // Named shapes use the four treble courses. Custom accepts all six.
    int c=fret==FRET_ANDINA ? 2 : fret==FRET_CUATRO;
    int open=fret==FRET_REQUINTO ? 2 : fret==FRET_ANDINA ? 3 : c;
    if ((unsigned)shape>=STRUM_SHAPES) return 0;
    for (int i=0; i<4; i++) {
        int n=positions[c][shape][i];
        if (frets) frets[i]=n;
        notes[i]=tuning[open][i]+n;
    }
    return 4;
}

const char *strum_conflict(const Song *s, int t, int p, int j, int *inst) {
    if (arpeg_enabled(s,t)) return "Turn Arpeggiator off";
    if (s->harmony[t].harmony || s->harmony[t].role) return "Turn Harmony and Role off";
    int offset=EMPTY;
    for (int k=0; k<VOICES; k++) {
        Step f=s->phrase[p][j][k];
        if (s->rule[p][j][k].hits) return "Remove repeats first";
        if (f.note==EMPTY && f.fx==NONE) continue;
        if ((unsigned)f.note>=OFF || f.fx!=GATE || !f.value) return "Use notes with GAT only";
        if (offset!=EMPTY && (f.instrument!=*inst || f.offset!=offset)) return "Use one slot and offset";
        offset=f.offset;
        *inst=f.instrument;
    }
    if (!plucked(&s->instrument[*inst])) return "Choose Pluck or Courses";
    return NULL;
}
