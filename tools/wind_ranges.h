// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef WIND_RANGES_H
#define WIND_RANGES_H
#include "../src/engine/presets.h"
// Sounding MIDI exercise bounds, independent of the factory C4 gate.
static const int wind_ranges[][2]={
    {77,103},{65,91},{62,88},{59,96},{74,108},
    {58,91},{34,75},{48,94},{22,58},
    {53,86},{34,77},{54,86},{34,77},{40,72}
};
_Static_assert(sizeof wind_ranges/sizeof *wind_ranges==PRESETS-SOPRANINO,"wind ranges");
#endif
