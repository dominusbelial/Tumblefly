// SPDX-License-Identifier: GPL-3.0-or-later
#include "engine.h"
#include <stdlib.h>
#include <string.h>

int pad_note(const Song *s, int pad, int octave) {
    return wrap_note(s,scale_note(s,pad)+s->tuning.n*octave);
}

void notes_arm(Engine *e, NoteTake *take, int track, int grid, int bars) {
    take->track=track;
    take->grid=grid;
    take->row=e->row;
    take->start=take->end=e->tempo_clock;
    take->count=0;
    take->full=false;
    take->done=!e->playing || e->loop_phrase!=EMPTY || !track_enabled(&e->song,track);
    take->origin=(uint64_t)e->first_step*TICKS*TICK_UNITS;
    take->limit=bars ? e->tempo_clock+(uint64_t)bars*bar_units(&e->song) : UINT64_MAX;
    if (!take->done) e->take=take;
}

void notes_finish(Engine *e) {
    if (!e->take) return;
    for (int i=0; i<VOICES; i++) {
        LiveVoice *v=&e->live[i];
        if (v->played) v->played->end=e->tempo_clock;
        v->played=NULL;
    }
    ArpegState *p=e->arpeggio+e->take->track;
    if (e->arpeggios&(1<<e->take->track)) for (int i=0; i<p->count; i++) {
        ArpegKey *k=p->key+i;
        if (k->recorded) e->take->note[k->recorded-1].end=e->tempo_clock;
        k->recorded=0;
    }
    e->take->end=e->tempo_clock<e->take->limit ? e->tempo_clock : e->take->limit;
    e->take->done=true;
    e->take=NULL;
}

void undo_free(Undo *undo) {
    free(undo->before); free(undo->after);
    *undo=(Undo){0};
}

// Only restore patterns and links. Mix, patch and transport changes survive.
bool notes_undo(Song *s, Undo *undo) {
    if (!undo->after) return false;
    size_t offset=offsetof(Song,order), size=offsetof(Song,instrument)-offset;
    if (memcmp((char *)s+offset,(char *)undo->after+offset,size)) return false;
    memcpy((char *)s+offset,(char *)undo->before+offset,size);
    undo_free(undo);
    return true;
}

typedef struct {
    int row[ROWS*STEPS], pos[ROWS*STEPS], chains[CHAINS], phrases[PHRASES];
    unsigned char busy[MAX_STEPS];
} Layout;

// Copy on write at the exact order occurrence, including repeated links
// on this track. Never reuse an unlinked pattern with edits in it.
static int writable(Song *s, Layout *l, int t, int bar) {
    int *c=&s->order[l->row[bar]][t];
    if (*c==EMPTY || l->chains[*c]>1) {
        int i=0;
        while (i<CHAINS && l->chains[i]) i++;
        if (i==CHAINS) return EMPTY;
        if (*c!=EMPTY) {
            l->chains[*c]--;
            memcpy(s->chain[i],s->chain[*c],sizeof s->chain[i]);
            for (int j=0; j<STEPS; j++) if (s->chain[i][j]!=EMPTY) l->phrases[s->chain[i][j]]++;
        }
        l->chains[i]=1;
        *c=i;
    }
    int *p=&s->chain[*c][l->pos[bar]];
    if (*p==EMPTY || l->phrases[*p]>1) {
        int i=0;
        while (i<PHRASES && l->phrases[i]) i++;
        if (i==PHRASES) return EMPTY;
        if (*p!=EMPTY) {
            l->phrases[*p]--;
            memcpy(s->rule[i],s->rule[*p],sizeof s->rule[i]);
            memcpy(s->phrase[i],s->phrase[*p],sizeof s->phrase[i]);
        }
        l->phrases[i]=1;
        *p=i;
    }
    return *p;
}

static int layout(Layout *l, const Song *s, int t) {
    int n=song_bars(s), b=0;
    for (int r=0; r<ROWS; r++) {
        for (int i=0; i<TRACKS; i++) if (s->order[r][i]!=EMPTY) l->chains[s->order[r][i]]++;
        for (int j=0; b<n && j<row_bars(s,r); j++,b++) {
            l->row[b]=r; l->pos[b]=j;
        }
    }
    for (int c=0; c<CHAINS; c++) for (int j=0; j<STEPS; j++) {
        int p=s->chain[c][j];
        if (p!=EMPTY) {
            l->phrases[p]++;
            if (!l->chains[c]) l->chains[c]=1;
        }
    }
    for (int p=0; p<PHRASES; p++) if (!l->phrases[p])
        for (int j=0; j<STEPS; j++) for (int k=0; k<VOICES; k++)
            if (has_rule(s->rule[p][j][k]) || memcmp(&s->phrase[p][j][k],&empty_step,sizeof(Step))) l->phrases[p]=1;

    // Include held notes and the tail crossing the order wrap.
    int left[VOICES]={0};
    for (int pass=0; pass<2; pass++) for (int i=0; i<n*STEPS; i++) {
        int c=s->order[l->row[i/STEPS]][t];
        int p=c==EMPTY ? EMPTY : s->chain[c][l->pos[i/STEPS]];
        for (int k=0; k<VOICES; k++) {
            if (p==EMPTY) { left[k]=0; continue; }
            const Step *a=&s->phrase[p][i%STEPS][k];
            const int *f=a->field;
            if (f[NOTE]==OFF) left[k]=0;
            else if (f[NOTE]!=EMPTY) left[k]=f[FX]==GATE && f[VALUE] ?
                    (f[OFFSET]+f[VALUE]+TICKS-1)/TICKS : MAX_STEPS;
            if (left[k] || has_rule(s->rule[p][i%STEPS][k]) || memcmp(a,&empty_step,sizeof *a)) l->busy[i]|=1<<k;
            if (left[k]) left[k]--;
        }
    }
    return n*STEPS;
}

static uint64_t quant(uint64_t time, int grid) {
    unsigned ticks=grid ? grid*TICKS : 1, units=ticks*TICK_UNITS;
    return (time+units/2)/units*ticks;
}

bool notes_apply(Song *s, const NoteTake *take, Undo *undo, int *skipped) {
    int t=take->track;
    *skipped=0;
    if (!take->count) return false;
    Layout *l=calloc(1,sizeof *l);
    Song *work=malloc(sizeof *work), *before=malloc(sizeof *before);
    if (!l || !work || !before) goto fail;
    *work=*s;
    int length=layout(l,s,t);
    uint64_t origin=take->origin, base=0;
    int rate=track_rate(s,t);
    // Build enough 16-step slots for the elapsed local time in a blank order.
    bool blank=true;
    for (int r=0; r<ROWS; r++) for (int i=0; i<TRACKS; i++)
        if (track_enabled(s,i) && s->order[r][i]!=EMPTY) blank=false;
    if (blank) {
        uint64_t bar=STEPS*STEP_UNITS, bars=((take->end-take->start)*rate/4+bar-1)/bar;
        if (!bars) bars=1;
        if (bars>STEPS) bars=STEPS;
        base=take->start*rate/4/bar*bar;
        origin=0;
        length=bars*STEPS;
        for (int i=0; i<(int)bars; i++) { l->row[i]=take->row; l->pos[i]=i; }
        if (writable(work,l,t,bars-1)==EMPTY) goto fail;
    }
    for (int i=0; i<take->count; i++) {
        const Played *a=&take->note[i];
        uint64_t on=quant(origin+a->start*rate/4-base,take->grid);
        uint64_t off=quant(origin+a->end*rate/4-base,take->grid);
        uint64_t duration=off>on ? off-on : take->grid ? (unsigned)take->grid*TICKS : 1u;
        int gate=duration>65535 ? 65535 : (int)duration;
        int step=on/TICKS%length, delay=on%TICKS;
        int span=(gate+delay+TICKS-1)/TICKS;
        if (span>length) span=length;
        unsigned busy=0;
        for (int j=0; j<span; j++) busy|=l->busy[(step+j)%length];
        int k=0;
        while (k<VOICES && (busy&(1<<k))) k++;
        if (k==VOICES) { (*skipped)++; continue; }
        for (int j=0; j<span; j++) {
            int x=(step+j)%length;
            l->busy[x]|=1<<k;
            if (j && x%STEPS) continue;
            int p=writable(work,l,t,x/STEPS);
            if (p==EMPTY) goto fail;
            if (!j) work->phrase[p][x%STEPS][k]=(Step){{a->note,a->instrument,a->level,GATE,gate,delay}};
        }
    }
    if (*skipped==take->count) goto fail;
    undo_free(undo);
    *before=*s;
    *s=*work;
    *undo=(Undo){before,work};
    free(l);
    return true;
fail:
    free(l); free(work); free(before);
    return false;
}
