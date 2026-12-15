// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_VIEW_TAP_H
#define TUMBLEFLY_VIEW_TAP_H
#include <stdatomic.h>
#include <string.h>

// SPSC, in stereo frames. Never reuse storage that the UI could be
// reading. A stalled UI loses blocks, never time on the audio thread.
enum { TAP_FRAMES=8192 };
typedef struct {
    atomic_uint enabled, head, tail;
    float pcm[2*TAP_FRAMES];
} ViewTap;

static inline void view_push(ViewTap *tap, const float *pcm, unsigned frames) {
    if (!atomic_load_explicit(&tap->enabled,memory_order_relaxed)) return;
    unsigned head=atomic_load_explicit(&tap->head,memory_order_relaxed);
    unsigned tail=atomic_load_explicit(&tap->tail,memory_order_acquire);
    if (frames>TAP_FRAMES-(head-tail)) return;
    unsigned start=head%TAP_FRAMES, first=TAP_FRAMES-start;
    if (first>frames) first=frames;
    memcpy(tap->pcm+2*start,pcm,2*first*sizeof(float));
    if (first<frames) memcpy(tap->pcm,pcm+2*first,2*(frames-first)*sizeof(float));
    atomic_store_explicit(&tap->head,head+frames,memory_order_release);
}

// Slide the latest frames into the analysis window and discard older
// backlog. A zero-length window just releases pending samples.
static inline unsigned view_pull(ViewTap *tap, float *pcm, unsigned window) {
    unsigned tail=atomic_load_explicit(&tap->tail,memory_order_relaxed);
    unsigned head=atomic_load_explicit(&tap->head,memory_order_acquire);
    unsigned n=head-tail;
    if (n>window) n=window;
    if (n) {
        unsigned start=(head-n)%TAP_FRAMES, first=TAP_FRAMES-start;
        if (first>n) first=n;
        memmove(pcm,pcm+2*n,2*(window-n)*sizeof(float));
        pcm+=2*(window-n);
        memcpy(pcm,tap->pcm+2*start,2*first*sizeof(float));
        if (first<n) memcpy(pcm+2*first,tap->pcm,2*(n-first)*sizeof(float));
    }
    atomic_store_explicit(&tap->tail,head,memory_order_release);
    return n;
}
#endif
