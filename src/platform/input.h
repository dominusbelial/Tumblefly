// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef BRICKSYNTH_INPUT_H
#define BRICKSYNTH_INPUT_H
#include "../ui/ui.h"
typedef struct { int button, hat; SDL_Keycode key; unsigned sources; } Binding;
bool input_load(Binding map[ACTIONS], const char *path);
void input_event(UI *u, Binding map[ACTIONS], const SDL_Event *ev);
#endif
