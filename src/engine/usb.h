// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_USB_H
#define TUMBLEFLY_USB_H
#include "engine.h"
#include <stdatomic.h>

// 43 + " 300 Bbm 9999 T8.wav" fits a 64-byte leaf including NUL.
enum { USB_TITLE=43, USB_KEYS=25, USB_AUTO=-1 };
typedef struct {
    char title[USB_TITLE+1];
    int bpm, key; // AUTO uses a constant effective tempo. Zero omits a label.
    bool stems;
} UsbRequest;
typedef struct {
    Plan plan;
    char leaf[64];
    int files, mask;
    uint64_t bytes;
    bool check_key;
} UsbSet;

extern const char *const usb_keys[USB_KEYS];
bool usb_title(char out[USB_TITLE+1], const char *input);
bool usb_plan(const Song *song, bool stems, Plan *p);
const char *usb_prepare(const Song *song, const Bank *bank, const UsbRequest *request,
                        const char *directory, UsbSet *set);
const char *usb_space(const Plan *p, int files, uint64_t available);
void usb_leaf(char leaf[64], const char *master, int track);
bool wav_stream(Engine *e, const Plan *p, FILE **f, const int *track, int files,
                void (*progress)(void *,int), void *data, const atomic_bool *cancel);
bool usb_write(Engine *e, const char *directory, const UsbSet *set,
               void (*progress)(void *,int), void *data, const atomic_bool *cancel);
#endif
