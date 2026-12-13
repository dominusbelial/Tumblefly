// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include <stdio.h>

const char *const scale_label[UI_SCALES]={"AUTO","NORMAL","SMALL"};

void ui_layout(UI *u, SDL_Renderer *r) {
    int w,h;
    if (SDL_GetRendererOutputSize(r,&w,&h) || w<=0 || h<=0) return;
    // The canvas always fits inside the display, even on square panels.
    u->compact_output=h<600 || w<1024*3/4;
    u->letterbox=w*3!=h*4;
    printf("output=%dx%d layout=%s\n",w,h,small_ui(u) ? "SMALL" : "NORMAL");
}

void ui_canvas(SDL_Renderer *r, bool small) {
    int w,h, width=small ? 640 : 1024, height=small ? 480 : 768;
    SDL_RenderGetLogicalSize(r,&w,&h);
    if (w!=width || h!=height) SDL_RenderSetLogicalSize(r,width,height);
}

int tile_position(const UI *u, const int *tiles, int n) {
    int pos=0;
    while (pos<n-1 && tiles[pos]!=(u->add_tile ? EMPTY : u->track)) pos++;
    return pos;
}
