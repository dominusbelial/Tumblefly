// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_TOOLS_H
#define TUMBLEFLY_TOOLS_H
#include "engine.h"

static inline uint32_t random_word(uint32_t *seed) {
    uint32_t x=*seed;
    x^=x<<13; x^=x>>17; x^=x<<5;
    return *seed=x;
}

// Notes above this stream carry their own place: pan and darkness.
enum { PLACED=256 };
static inline int place(int pan, int dark) { return PLACED+(pan+100)*128+dark; }
void grid_seek(Engine *e, int t, int unit);
bool grid_moved(const Engine *e, int t, int unit);
void grid_next(Engine *e, int t);
uint64_t grid_after(const Engine *e, int t, uint64_t at, int unit);
bool grid_hit(Engine *e, int t, int part, int level, int grid, uint64_t *due);
unsigned stick_target(const Engine *e, int t, float *x, float *y);
void gears_reset(Engine *e, int t);
void gears_edit(Engine *e, int t, const Source *old);
void gears_control(Engine *e, int t);
void gears_hits(Engine *e, int t);
void pinball_reset(Engine *e, int t);
void pinball_edit(Engine *e, int t, const Source *old, bool reseed);
void pinball_control(Engine *e, int t);
void pinball_hits(Engine *e, int t);
void plant_reset(Engine *e, int t);
void plant_edit(Engine *e, int t, const Source *old, bool reseed);
void plant_control(Engine *e, int t);
void plant_hits(Engine *e, int t);
void marbles_reset(Engine *e, int t);
void marbles_edit(Engine *e, int t, const Source *old, bool reseed);
void marbles_control(Engine *e, int t);
void marbles_hits(Engine *e, int t);
void billiards_reset(Engine *e, int t);
void billiards_edit(Engine *e, int t, const Source *old, bool reseed);
void billiards_control(Engine *e, int t);
void billiards_hits(Engine *e, int t);
void skin_reset(Engine *e, int t);
void skin_edit(Engine *e, int t, const Source *old, bool reseed);
void skin_control(Engine *e, int t);
void skin_hits(Engine *e, int t);
void lightning_reset(Engine *e, int t);
void lightning_edit(Engine *e, int t, const Source *old, bool reseed);
void lightning_control(Engine *e, int t);
void lightning_hits(Engine *e, int t);
void tides_reset(Engine *e, int t);
void tides_edit(Engine *e, int t, const Source *old, bool reseed);
void tides_control(Engine *e, int t);
void tides_hits(Engine *e, int t);
void slime_reset(Engine *e, int t);
void slime_edit(Engine *e, int t, const Source *old, bool reseed);
void slime_control(Engine *e, int t);
void slime_hits(Engine *e, int t);
void bamboo_reset(Engine *e, int t);
void bamboo_call(Engine *e, int t);
void bamboo_edit(Engine *e, int t, const Source *old, bool reseed);
void bamboo_control(Engine *e, int t);
void bamboo_hits(Engine *e, int t);
void seashore_reset(Engine *e, int t);
void seashore_call(Engine *e, int t);
void seashore_edit(Engine *e, int t, const Source *old, bool reseed);
void seashore_control(Engine *e, int t);
void seashore_hits(Engine *e, int t);
void dna_reset(Engine *e, int t);
void dna_edit(Engine *e, int t, const Source *old, bool reseed);
void dna_control(Engine *e, int t);
void dna_hits(Engine *e, int t);
void dna_call(Engine *e, int t, bool restore);
void thunder_reset(Engine *e, int t);
void thunder_call(Engine *e, int t);
void thunder_edit(Engine *e, int t, const Source *old, bool reseed);
void thunder_control(Engine *e, int t);
void thunder_hits(Engine *e, int t);
// Sounds of a tool itself, mixed into its track before the amp. A track that
// asks for none has no state here and costs nothing.
void foley_block(Engine *e, int t, float out[][2], int n);
void foley_beds(Engine *e, int t, int light, const float target[BEDS]);
void foley_surf(Engine *e, int t, float bright, float sway);
void foley_pour(Engine *e, int t, float force);
void foley_knock(Engine *e, int t, int note, float force, float pan, int kind);
void foley_thunder(Engine *e, int t, float force, float km, int kind, const Bolt *b);
void foley_horn(Engine *e, int t, int note, float seconds);
void foley_leave(Engine *e, int t, float seconds);
void foley_stay(Engine *e, int t);
// A soft fall of a light after a note.
static inline void dim_light(float *x, float rate) {
    if (*x>0) { *x-=rate*CONTROL/RATE; if (*x<.001f) *x=0; }
}
void battle_reset(Engine *e, int t);
void battle_edit(Engine *e, int t);
void battle_control(Engine *e, int t);
void battle_hits(Engine *e, int t);
void duet_reset(Engine *e, int t);
void duet_control(Engine *e, int t);
void duet_step(Engine *e, int t);
void force_reset(Engine *e, int t);
void force_control(Engine *e, int t);
void force_step(Engine *e, int t);
void model_reset(Engine *e, int t);
void model_edit(Engine *e, int t, const Source *old, bool reseed);
void model_control(Engine *e, int t);
void model_step(Engine *e, int t);
void motion_reset(Engine *e, int t);
void motion_edit(Engine *e, int t, const Source *old, bool reseed);
void motion_control(Engine *e, int t);
void motion_step(Engine *e, int t);
void wave_hits(Engine *e, int t);
double bob_energy(DoubleBob z, const int *p);
void tools_reset(Engine *e, int t);
void tools_control(Engine *e, int t);
void orrery_hits(Engine *e);
void tools_step(Engine *e, int t);
#endif
