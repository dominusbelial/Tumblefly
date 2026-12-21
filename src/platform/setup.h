// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_SETUP_H
#define TUMBLEFLY_SETUP_H
#include "input.h"
enum { SETUP_QUIT, SETUP_CANCEL, SETUP_APPLY, SETUP_REDO };
// Only SETUP_APPLY replaces the live map. Keep the SDL pad open until then.
int run_setup(SDL_Renderer *r, SDL_Joystick *joy, SDL_GameController *pad,
              Binding map[ACTIONS], const char *path, bool (*stopping)(void));
#endif
