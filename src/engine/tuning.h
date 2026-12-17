// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_TUNING_H
#define TUMBLEFLY_TUNING_H
#include <stdbool.h>
#include <stddef.h>

// File IDs. Degree zero is implicit, cents[n] is the repeating interval.
enum { TET, JUST_MAJOR, JUST_MINOR, PYTHAGOREAN, MEANTONE, RAST, BAYATI, HIJAZ,
       SLENDRO, TUNE_PELOG, EDO19, EDO24, BOHLEN_PIERCE, SCALA, WERCKMEISTER, KIRNBERGER, VALLOTTI, YOUNG, TUNINGS };
enum { DEGREES=24, A4_MIN=415, A4_MAX=466, SCL_BYTES=16384 };
typedef struct {
    int id, hz, n, reference;
    double cents[DEGREES+1];
} Tuning;
extern const char *const tuning_name[TUNINGS];
Tuning tuning_builtin(int id, int hz);
bool tuning_custom(Tuning *out, int hz, const int *milli, int n);
bool scala_parse(Tuning *out, const char *data, size_t len, int hz);
double degree_cents(const Tuning *a, int degree);
int nearest_degree(const Tuning *a, double cents);
static inline bool degree_mode(const Tuning *a) {
    return a->n!=12 || a->cents[12]!=1200;
}
#endif
