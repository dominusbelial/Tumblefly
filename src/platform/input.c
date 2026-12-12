// SPDX-License-Identifier: GPL-3.0-or-later
#include "input.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const names[]={"up","down","left","right","edit","clear","audition",
                                  "help","nav","start","menu","l","r"};
static const int hats[]={SDL_HAT_UP,SDL_HAT_DOWN,SDL_HAT_LEFT,SDL_HAT_RIGHT};

bool input_load(Binding map[ACTIONS], const char *path) {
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
        Binding b={.button=-1,.axis=-1};
        if (btn[0]=='a') { /* axis direction, e.g. a2+ */
            char *end;
            long n=strtol(btn+1,&end,10);
            if (end==btn+1 || n<0 || n>255 || (*end!='+' && *end!='-') || end[1]) break;
            b.axis=(int)n;
            b.dir=*end=='+' ? 1 : -1;
        } else if (strcmp(btn,"-")) {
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
    // Eleven-action maps predate shoulders. Never shadow an existing binding.
    for (int i=L; i<=R; i++) if (!(seen&(1u<<i))) {
        Binding b={.button=4+i-L,.axis=-1,.key=i==L ? SDLK_q : SDLK_e};
        for (int j=0; j<ACTIONS; j++) if (seen&(1u<<j)) {
            if (map[j].button==b.button) b.button=-1;
            if (map[j].key==b.key) b.key=0;
        }
        map[i]=b;
    }
    bool ok=feof(f) && (seen&((1u<<L)-1))==(1u<<L)-1;
    fclose(f);
    return ok;
}

void input_event(UI *u, Binding map[ACTIONS], const SDL_Event *ev) {
    if (ev->type==SDL_AUDIODEVICEREMOVED && ev->adevice.iscapture &&
        ev->adevice.which==u->sampler.device) {
        sampler_disconnect(u);
        ui_message(u,"Audio input disconnected");
        return;
    }
    if (ev->type==SDL_JOYAXISMOTION && !ev->jaxis.axis) {
        bool mapped=false;
        for (int i=0; i<ACTIONS; i++) if (!map[i].axis) mapped=true;
        int x=ev->jaxis.value;
        if (!mapped) ui_sweep(u,abs(x)<4096 ? 0 : (x-(x<0 ? -4096 : 4096))*100/28671);
    }
    if ((ev->type==SDL_KEYDOWN || ev->type==SDL_KEYUP) && !ev->key.repeat) {
        int k=ev->key.keysym.sym;
        if (k==SDLK_LEFTBRACKET || k==SDLK_RIGHTBRACKET)
            ui_sweep(u,ev->type==SDL_KEYUP ? 0 : k==SDLK_LEFTBRACKET ? -70 : 70);
    }
    if (ev->type==SDL_WINDOWEVENT && ev->window.event==SDL_WINDOWEVENT_FOCUS_LOST) {
        for (int i=0; i<ACTIONS; i++) map[i].sources=0;
        ui_cancel_input(u);
        return;
    }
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
        case SDL_JOYAXISMOTION:
            if (b->axis<0 || ev->jaxis.axis!=b->axis) continue;
            source=8; down=ev->jaxis.value*b->dir>AXIS_PRESS;
            if (down==((b->sources&8)!=0)) continue; /* only report edges */
            break;
        default: return;
        }
        if (down) b->sources|=source;
        else b->sources&=~source;
        ui_action(u,i,b->sources!=0);
    }
}

bool input_provisional(const char *path) {
    FILE *f=fopen(path,"r");
    if (!f) return false;
    char line[160];
    bool provisional=false;
    while (fgets(line,sizeof line,f))
        if (line[0]=='#' && strstr(line,"provisional")) provisional=true;
    fclose(f);
    return provisional;
}

/* Write the map atomically: a temporary file renamed over the old one. */
bool input_save(const Binding map[ACTIONS], const char *path) {
    char tmp[512];
    if (snprintf(tmp,sizeof tmp,"%s.tmp",path)>=(int)sizeof tmp) return false;
    FILE *f=fopen(tmp,"w");
    if (!f) return false;
    fprintf(f,"# SPDX-License-Identifier: GPL-3.0-or-later\n"
              "# Action   button   hat0    SDL key name\n"
              "# Written by the button setup screen. A dash disables a binding.\n");
    for (int i=0; i<ACTIONS; i++) {
        const Binding *b=&map[i];
        char btn[16]="-";
        const char *hat="-";
        if (b->button>=0) snprintf(btn,sizeof btn,"%d",b->button);
        else if (b->axis>=0) snprintf(btn,sizeof btn,"a%d%c",b->axis,b->dir>0 ? '+' : '-');
        for (int j=0; j<4; j++) if (b->hat==hats[j]) hat=names[j];
        const char *key=b->key ? SDL_GetKeyName(b->key) : "-";
        fprintf(f,"%-10s %-8s %-7s %s\n",names[i],btn,hat,*key ? key : "-");
    }
    bool ok=!ferror(f);
    ok=!fclose(f) && ok;
    if (ok && rename(tmp,path)) ok=false;
    if (!ok) remove(tmp);
    return ok;
}
