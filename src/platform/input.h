// SPDX-License-Identifier: GPL-3.0-or-later
#ifndef TUMBLEFLY_INPUT_H
#define TUMBLEFLY_INPUT_H
#include "../ui/ui.h"
/* An action can come from a joystick button, a hat direction, an axis direction
 * (axis = -1 when unused, dir = +1/-1; pressed past half of the range) and a key. */
typedef struct { int button, hat, axis, dir; SDL_Keycode key; unsigned sources; } Binding;
enum { AXIS_PRESS=16000 };
bool input_load(Binding map[ACTIONS], const char *path);
bool input_save(const Binding map[ACTIONS], const char *path);
/* True when the file still carries the shipped "provisional" marker. */
bool input_provisional(const char *path);
void input_sticks(UI *u, Binding map[ACTIONS], SDL_Joystick *joy, SDL_GameController *pad, const char *path);
void input_event(UI *u, Binding map[ACTIONS], const SDL_Event *ev);
SDL_GameController *input_controller(void);
void controller_event(UI *u, Binding map[ACTIONS], SDL_GameController *pad, const SDL_Event *ev);
#endif
