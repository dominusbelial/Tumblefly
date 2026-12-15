// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_VIEW_H
#define TUMBLEFLY_VIEW_H
#include "../engine/engine.h"
#include "../platform/view_tap.h"

enum { VIEW_EQ, VIEW_WATERFALL, VIEW_SCOPE, VIEW_ORBIT, VIEW_MODES };
enum { FFT_N=2048, VIEW_BANDS=28, DB_RANGE=72, FREQS=217, HISTORY_ROWS=144,
       TRACE_LEN=512, TRAILS=5 };

typedef struct {
    float pcm[2*FFT_N];
    float db[VIEW_BANDS], level[VIEW_BANDS], cap[VIEW_BANDS], hold[VIEW_BANDS], speed[VIEW_BANDS];
    unsigned char waterfall[HISTORY_ROWS][FREQS];
    float trace[TRAILS][TRACE_LEN][2]; // side and mid, also used for the time trace
    unsigned row, trace_at;
} Analysis;

typedef struct {
    Analysis analysis;
    bool fullscreen, active;
    unsigned now, reveal, last;
    float pulse;
    int bar, beat;
} View;

void view_analyse(Analysis *a, float seconds);
#endif
