// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_CODEC_DRC_H
#define TUMBLEFLY_CODEC_DRC_H
#include <stdbool.h>
#include <stdint.h>

// Main thread only. Call after every successful playback open, before unpausing.
void codec_drc_open(bool device_default, uint32_t now);
bool codec_drc_available(void);
void codec_drc_apply(bool device_default, uint32_t now);
void codec_drc_tick(uint32_t now);
void codec_drc_close(void);
#endif
