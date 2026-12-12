// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_SETUP_H
#define BRICKSYNTH_SETUP_H
#include "input.h"
/* Guided "PRESS A" button setup. Fills map and saves it to path.
 * Returns false only if the app was asked to quit during setup. */
bool run_setup(SDL_Renderer *r, SDL_Joystick *joy, Binding map[ACTIONS], const char *path);
#endif
