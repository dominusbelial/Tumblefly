// SPDX-License-Identifier: GPL-3.0-or-later
#include "input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

bool input_load(Binding map[ACTIONS], const char *path) {
    static const char *const names[]={"up","down","left","right","edit","clear","audition",
                                      "help","nav","start","menu"};
    const int hats[]={SDL_HAT_UP,SDL_HAT_DOWN,SDL_HAT_LEFT,SDL_HAT_RIGHT};
    FILE *f=fopen(path,"r");
    if (!f) return false;
    char line[160], action[24], btn[16], hat[16], key[64];
    unsigned seen=0;
    while (fgets(line,sizeof line,f)) {
        if (line[0]=='#' || line[0]=='\n') continue;
        if (sscanf(line,"%23s %15s %15s %63[^\r\n]",action,btn,hat,key)!=4) break;
        int i=0;
        while (i<ACTIONS && strcmp(action,names[i])) i++;
        if (i==ACTIONS || (seen&(1u<<i))) break;
        Binding b={.button=-1};
        if (strcmp(btn,"-")) {
            char *end;
            long n=strtol(btn,&end,10);
            if (*end || n<0 || n>255) break;
            b.button=(int)n;
        }
        if (strcmp(hat,"-")) {
            for (int j=0; j<4; j++) if (!strcmp(hat,names[j])) b.hat=hats[j];
            if (!b.hat) break;
        }
        if (strcmp(key,"-")) {
            b.key=SDL_GetKeyFromName(key);
            if (!b.key) break;
        }
        map[i]=b;
        seen|=1u<<i;
    }
    bool ok=feof(f) && seen==(1u<<ACTIONS)-1;
    fclose(f);
    return ok;
}

void input_event(UI *u, Binding map[ACTIONS], const SDL_Event *ev) {
    if (ev->type==SDL_QUIT) { u->quit=true; return; }
    if (ev->type==SDL_JOYBUTTONDOWN) {
        u->button=ev->jbutton.button;
        u->unmapped=true;
    }
    if (ev->type==SDL_JOYHATMOTION && !ev->jhat.hat) u->hat=ev->jhat.value;
    for (int i=0; i<ACTIONS; i++) {
        Binding *b=&map[i];
        unsigned source;
        bool down;
        switch (ev->type) {
        case SDL_KEYDOWN: case SDL_KEYUP:
            if (ev->key.repeat || !b->key || ev->key.keysym.sym!=b->key) continue;
            source=1; down=ev->type==SDL_KEYDOWN;
            break;
        case SDL_JOYBUTTONDOWN: case SDL_JOYBUTTONUP:
            if (ev->jbutton.button!=b->button) continue;
            source=2; down=ev->type==SDL_JOYBUTTONDOWN;
            if (down) u->unmapped=false;
            break;
        case SDL_JOYHATMOTION:
            if (ev->jhat.hat || !b->hat) continue;
            source=4; down=(ev->jhat.value&b->hat)!=0;
            break;
        case SDL_WINDOWEVENT:
            if (ev->window.event!=SDL_WINDOWEVENT_FOCUS_LOST) continue;
            source=7; down=false;
            break;
        default: return;
        }
        if (down) b->sources|=source;
        else b->sources&=~source;
        ui_action(u,i,b->sources!=0);
    }
}
