// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_TRANSFER_H
#define TUMBLEFLY_TRANSFER_H
#include "../engine/engine.h"
#include <stdatomic.h>

enum { QR_SIDE=29, TRANSFER_LIMIT=200*1024*1024, TRANSFER_THUMB=88 };
typedef struct {
    // UI owns thread and display. Worker publishes status and one decoded
    // sample through independent single-producer/single-consumer mailboxes.
    struct SDL_Thread *thread;
    bool open, help;
    char last[64], url[40], pin[7];
    uint8_t qr[QR_SIDE][QR_SIDE];
    atomic_bool running, playing, imported, sounds;
    atomic_int clients, notice; // notice 0 empty, 1 ready, 2 being copied
    char message[64], file[256];
    Sample sample;
    Tempo tempo;
    uint8_t thumb[TRANSFER_THUMB];
    int listener;
#ifdef TRANSFER_TEST
    atomic_int advance;
#endif
} Transfer;

void transfer_qr(uint8_t qr[QR_SIDE][QR_SIDE], const char *text);
bool transfer_bind(Transfer *t);
int transfer_serve(void *data);
bool transfer_private(uint32_t ip);
#endif
