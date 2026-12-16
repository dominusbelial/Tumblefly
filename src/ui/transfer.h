// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_TRANSFER_H
#define TUMBLEFLY_TRANSFER_H
#include "../engine/engine.h"
#include "dhcp.h"
#include <stdatomic.h>
#include <time.h>

enum { QR_SIDE=29, TRANSFER_LIMIT=200*1024*1024, TRANSFER_THUMB=88, TRANSFER_IDLE=900 };
typedef struct {
    // UI owns thread and display. Worker publishes status and one decoded
    // sample through independent single-producer/single-consumer mailboxes.
    struct SDL_Thread *thread, *probe;
    Dhcp dhcp;
    char iface[DHCP_IFACE];
    bool renewing, rebinding, stopping, x_pending;
    uint32_t x_since;
    atomic_bool finished;
    bool open, help, waiting;
    uint32_t ip, checked; // network byte order, UI tick of last lookup
    char last[64], url[40], pin[7];
    uint8_t qr[QR_SIDE][QR_SIDE];
    atomic_bool running, playing, imported, sounds;
    atomic_int clients, notice; // notice 0 empty, 1 ready, 2 being copied
    char message[64], file[256];
    Sample sample;
    Tempo tempo;
    uint8_t thumb[TRANSFER_THUMB];
    // Only the worker touches these between launch and join. Sessions
    // belong to the worker, but refresh must not extend the idle timeout.
    int listener, failures;
    time_t locked, activity;
#ifdef TRANSFER_TEST
    atomic_int advance;
    struct ifaddrs *interfaces;
    const char *routes;
#endif
} Transfer;

void transfer_qr(uint8_t qr[QR_SIDE][QR_SIDE], const char *text);
time_t transfer_now(Transfer *t);
bool transfer_address(Transfer *t, uint32_t *ip);
bool transfer_bind(Transfer *t, uint32_t ip);
int transfer_serve(void *data);
bool transfer_private(uint32_t ip);
#endif
