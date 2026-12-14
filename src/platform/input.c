// SPDX-License-Identifier: GPL-3.0-or-later
#include "input.h"
#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static const char *const names[]={"up","down","left","right","edit","clear","audition",
                                  "help","nav","start","menu","l","r"};
static const int hats[]={SDL_HAT_UP,SDL_HAT_DOWN,SDL_HAT_LEFT,SDL_HAT_RIGHT};

static bool load_one(Binding dest[ACTIONS], const char *path) {
    Binding map[ACTIONS];
    FILE *f=fopen(path,"r");
    if (!f) return false;
    char line[160], action[24], btn[16], hat[16], key[64];
    unsigned seen=0;
    while (fgets(line,sizeof line,f)) {
        if (!strchr(line,'\n') && !feof(f)) goto invalid;
        if (line[0]=='#' || line[0]=='\n') continue;
        if (sscanf(line,"%23s %15s %15s %63[^\r\n]",action,btn,hat,key)!=4) goto invalid;
        int i=0;
        while (i<ACTIONS && strcmp(action,names[i])) i++;
        if (i==ACTIONS || (seen&(1u<<i))) goto invalid;
        Binding b={.button=-1,.axis=-1};
        if (btn[0]=='a') { /* axis direction, e.g. a2+ */
            char *end;
            long n=strtol(btn+1,&end,10);
            if (end==btn+1 || n<0 || n>255 || (*end!='+' && *end!='-') || end[1]) goto invalid;
            b.axis=(int)n;
            b.dir=*end=='+' ? 1 : -1;
        } else if (strcmp(btn,"-")) {
            char *end;
            long n=strtol(btn,&end,10);
            if (*end || n<0 || n>255) goto invalid;
            b.button=(int)n;
        }
        if (strcmp(hat,"-")) {
            for (int j=0; j<4; j++) if (!strcmp(hat,names[j])) b.hat=hats[j];
            if (!b.hat) goto invalid;
        }
        if (strcmp(key,"-")) {
            b.key=SDL_GetKeyFromName(key);
            if (!b.key) goto invalid;
        }
        for (int j=0; j<ACTIONS; j++) if (seen&(1u<<j)) {
            if ((b.button>=0 && map[j].button==b.button) || (b.hat && map[j].hat==b.hat) ||
                (b.axis>=0 && map[j].axis==b.axis && map[j].dir==b.dir)) goto invalid;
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
    if (ferror(f) || (seen&((1u<<L)-1))!=(1u<<L)-1) goto invalid;
    fclose(f);
    memcpy(dest,map,sizeof map);
    return true;
invalid:
    fclose(f);
    return false;
}

// Resolve the whole file together, including the provisional marker and sticks.
static const char *resolve(Binding *map, const char *path, char backup[512]) {
    if (load_one(map,path)) return path;
    if (snprintf(backup,512,"%s.bak",path)>=512) return NULL;
    return load_one(map,backup) ? backup : NULL;
}

bool input_load(Binding map[ACTIONS], const char *path) {
    char backup[512];
    return resolve(map,path,backup)!=NULL;
}

static FILE *open_map(const char *path) {
    char backup[512];
    Binding map[ACTIONS];
    const char *name=resolve(map,path,backup);
    return name ? fopen(name,"r") : NULL;
}

// A comment keeps the optional map readable by older button parsers.
// The wizard rewrites the button rows, so preserve this line on remaps.
static bool read_axes(const char *path, int a[6]) {
    FILE *f=open_map(path);
    if (!f) return false;
    char line[160], extra;
    bool ok=false;
    while (fgets(line,sizeof line,f)) {
        if (sscanf(line,"#sticks %4d %4d %4d %4d %4d %4d %c",
                   a,a+1,a+2,a+3,a+4,a+5,&extra)!=6) continue;
        ok=a[4]>=-1 && a[4]<=255 && a[5]>=-1 && a[5]<=255 && (a[4]<0 || a[4]!=a[5]);
        for (int i=0; i<4; i++) {
            if (!a[i] || abs(a[i])>ST_AXES) ok=false;
            for (int j=0; j<i; j++) if (abs(a[i])==abs(a[j])) ok=false;
        }
        break;
    }
    fclose(f);
    return ok;
}

static bool save_map(const Binding map[ACTIONS], const char *path, const int *axes);
static bool reserved(const Binding *map, int axis, int button) {
    for (int i=0; i<ACTIONS; i++)
        if ((axis>=0 && map[i].axis==axis) || (button>=0 && map[i].button==button)) return true;
    return false;
}

static void install_axes(Sticks *s, const int *a) {
    for (int i=0; i<4; i++) {
        int axis=abs(a[i])-1;
        s->map[i]=a[i];
        int x=s->raw[axis]*(a[i]<0 ? -1 : 1);
        s->centre[i]=s->axis[i]=abs(x)<8192 ? x : 0;
    }
    s->click[0]=a[4];
    s->click[1]=a[5];
    s->available=true;
}

void input_sticks(UI *u, Binding map[ACTIONS], SDL_Joystick *joy, SDL_GameController *pad, const char *path) {
    Sticks *s=&u->sticks;
    *s=(Sticks){.mapped=pad!=NULL,.click={-1,-1}};
    int a[6]={1,-2,3,-4,-1,-1};
    if (pad) {
        SDL_GameControllerUpdate();
        for (int i=0; i<4; i++) s->raw[i]=SDL_GameControllerGetAxis(pad,i);
        install_axes(s,a);
        s->available=SDL_GameControllerGetBindForAxis(pad,SDL_CONTROLLER_AXIS_LEFTX).bindType!=SDL_CONTROLLER_BINDTYPE_NONE ||
                     SDL_GameControllerGetBindForAxis(pad,SDL_CONTROLLER_AXIS_RIGHTX).bindType!=SDL_CONTROLLER_BINDTYPE_NONE;
    } else if (joy) {
        SDL_JoystickUpdate();
        int n=SDL_JoystickNumAxes(joy);
        for (int i=0; i<n && i<ST_AXES; i++) s->raw[i]=SDL_JoystickGetAxis(joy,i);
        if (!read_axes(path,a)) return;
        for (int i=0; i<4; i++) {
            int j=abs(a[i])-1;
            if (j>=n || reserved(map,j,-1)) return;
        }
        install_axes(s,a);
    }
}

static void axes_event(UI *u, int axis, int value) {
    Sticks *s=&u->sticks;
    if (axis>=ST_AXES) return;
    s->raw[axis]=value;
    for (int i=0; i<4; i++) if (abs(s->map[i])==axis+1) {
        s->axis[i]=value*(s->map[i]<0 ? -1 : 1);
        if (!i) {
            int x=s->axis[0]-s->centre[0];
            int span=28671+(x<0 ? s->centre[0] : -s->centre[0]);
            ui_sweep(u,abs(x)<4096 ? 0 : (x-(x<0 ? -4096 : 4096))*100/span);
        }
    }
}

static bool learn_axes(UI *u, Binding *map, const SDL_Event *ev) {
    Sticks *s=&u->sticks;
    if (ev->type==SDL_JOYAXISMOTION && ev->jaxis.axis<ST_AXES) {
        int j=ev->jaxis.axis, delta=ev->jaxis.value-s->rest[j];
        s->raw[j]=ev->jaxis.value;
        if (reserved(map,j,-1)) return false; // e.g. B on a trigger can still cancel
        if (s->waiting) {
            if (abs(s->learn[s->step])==j+1 && abs(delta)<4096) {
                s->waiting=false;
                s->step++;
            }
        } else if (s->step<4 && abs(delta)>22000) {
            for (int i=0; i<s->step; i++) if (abs(s->learn[i])==j+1) return true;
            s->learn[s->step]=(j+1)*(delta<0 ? -1 : 1);
            s->waiting=true;
        }
        return true;
    }
    if (ev->type==SDL_JOYBUTTONDOWN && s->step>=4) {
        int b=ev->jbutton.button;
        if (b==map[EDIT].button) b=-1;
        else if (reserved(map,-1,b)) return false;
        if (s->step==5 && b>=0 && b==s->learn[4]) return true;
        s->learn[s->step++]=b;
        if (s->step==6) {
            bool ok=save_map(map,"buttons.cfg",s->learn);
            install_axes(s,s->learn);
            u->picker=NO_PICKER;
            ui_cancel_input(u);
            ui_message(u,ok ? "Sticks saved" : "Sticks active - save failed");
        }
        return true;
    }
    return false;
}

void input_event(UI *u, Binding map[ACTIONS], const SDL_Event *ev) {
    if (ev->type==SDL_AUDIODEVICEREMOVED && ev->adevice.iscapture &&
        ev->adevice.which==u->sampler.device) {
        sampler_disconnect(u);
        ui_message(u,"Audio input disconnected");
        return;
    }
    if (ev->type==SDL_JOYDEVICEREMOVED) {
        for (int i=0; i<ACTIONS; i++) map[i].sources=0;
        ui_cancel_input(u);
        return;
    }
    if (u->picker==STICK_SETUP && learn_axes(u,map,ev)) return;
    if (ev->type==SDL_JOYAXISMOTION) axes_event(u,ev->jaxis.axis,ev->jaxis.value);
    if (ev->type==SDL_JOYBUTTONDOWN && !reserved(map,-1,ev->jbutton.button))
        for (int i=0; i<2; i++) if (ev->jbutton.button==u->sticks.click[i]) {
            stick_click(u,i);
            return;
        }
    if (ev->type==SDL_JOYAXISMOTION && !ev->jaxis.axis && !u->sticks.map[0]) {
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
    if (ev->type==SDL_QUIT) { ui_request_quit(u); return; }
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
    FILE *f=open_map(path);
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
    int axes[6];
    return save_map(map,path,read_axes(path,axes) ? axes : NULL);
}

// Copy verbatim, including comments and legacy layouts. Never rotate a
// broken primary over the backup we just recovered from.
static bool backup_map(const char *path) {
    char backup[512], tmp[512];
    if (snprintf(backup,sizeof backup,"%s.bak",path)>=(int)sizeof backup ||
        snprintf(tmp,sizeof tmp,"%s.tmp",backup)>=(int)sizeof tmp) return false;
    FILE *src=fopen(path,"rb");
    if (!src) return errno==ENOENT;
    FILE *dst=fopen(tmp,"wb");
    if (!dst) { fclose(src); return false; }
    char block[1024];
    size_t n;
    while ((n=fread(block,1,sizeof block,src)) && fwrite(block,1,n,dst)==n) {}
    bool ok=!n && !ferror(src) && !ferror(dst);
    fclose(src);
    ok=!fclose(dst) && ok;
    Binding check[ACTIONS];
    if (ok && !load_one(check,tmp) && load_one(check,backup)) {
        remove(tmp);
        return true;
    }
    if (ok && !rename(tmp,backup)) return true;
    remove(tmp);
    return false;
}

static bool save_map(const Binding map[ACTIONS], const char *path, const int *axes) {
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
    if (axes) fprintf(f,"#sticks %d %d %d %d %d %d\n",
                      axes[0],axes[1],axes[2],axes[3],axes[4],axes[5]);
    bool ok=!ferror(f);
    ok=!fclose(f) && ok;
    Binding check[ACTIONS];
    if (ok) ok=load_one(check,tmp) && backup_map(path) && !rename(tmp,path);
    if (!ok) remove(tmp);
    return ok;
}

// Keep the joystick wizard available for explicit remaps or incomplete mappings.
// SDL already loads firmware and SDL_GAMECONTROLLERCONFIG mappings on init.
static const SDL_GameControllerButton buttons[ACTIONS]={
    SDL_CONTROLLER_BUTTON_DPAD_UP, SDL_CONTROLLER_BUTTON_DPAD_DOWN,
    SDL_CONTROLLER_BUTTON_DPAD_LEFT, SDL_CONTROLLER_BUTTON_DPAD_RIGHT,
    SDL_CONTROLLER_BUTTON_A, SDL_CONTROLLER_BUTTON_B,
    SDL_CONTROLLER_BUTTON_X, SDL_CONTROLLER_BUTTON_Y,
    SDL_CONTROLLER_BUTTON_BACK, SDL_CONTROLLER_BUTTON_START,
    SDL_CONTROLLER_BUTTON_GUIDE, SDL_CONTROLLER_BUTTON_LEFTSHOULDER,
    SDL_CONTROLLER_BUTTON_RIGHTSHOULDER
};

static bool bound(SDL_GameController *pad, SDL_GameControllerButton b) {
    return SDL_GameControllerGetBindForButton(pad,b).bindType!=SDL_CONTROLLER_BINDTYPE_NONE;
}

SDL_GameController *input_controller(void) {
    char path[4096];
    char *base=SDL_GetBasePath();
    if (base && snprintf(path,sizeof path,"%sgamecontrollerdb.txt",base)<(int)sizeof path)
        SDL_GameControllerAddMappingsFromFile(path);
    SDL_free(base);
    for (int i=0; i<SDL_NumJoysticks(); i++) {
        if (!SDL_IsGameController(i)) continue;
        SDL_GameController *pad=SDL_GameControllerOpen(i);
        if (!pad) continue;
        bool usable=true;
        for (int j=0; j<ACTIONS; j++)
            if (j!=MENU && !bound(pad,buttons[j])) usable=false;
        if (usable && (bound(pad,buttons[MENU]) || bound(pad,SDL_CONTROLLER_BUTTON_RIGHTSTICK) ||
            SDL_GameControllerGetBindForAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT).bindType!=SDL_CONTROLLER_BINDTYPE_NONE))
            return pad;
        SDL_GameControllerClose(pad);
    }
    return NULL;
}

void controller_event(UI *u, Binding map[ACTIONS], SDL_GameController *pad, const SDL_Event *ev) {
    if (ev->type>=SDL_JOYAXISMOTION && ev->type<=SDL_JOYDEVICEREMOVED) return;
    if (ev->type!=SDL_CONTROLLERBUTTONDOWN && ev->type!=SDL_CONTROLLERBUTTONUP &&
        ev->type!=SDL_CONTROLLERAXISMOTION && ev->type!=SDL_CONTROLLERDEVICEREMOVED) {
        input_event(u,map,ev);
        return;
    }
    if (ev->cdevice.which!=SDL_JoystickInstanceID(SDL_GameControllerGetJoystick(pad))) return;
    if (ev->type==SDL_CONTROLLERDEVICEREMOVED) {
        for (int i=0; i<ACTIONS; i++) map[i].sources=0;
        ui_cancel_input(u);
        return;
    }
    int action=MENU;
    bool down=ev->type==SDL_CONTROLLERBUTTONDOWN;
    if (ev->type==SDL_CONTROLLERAXISMOTION) {
        if (ev->caxis.axis<=SDL_CONTROLLER_AXIS_RIGHTY) {
            axes_event(u,ev->caxis.axis,ev->caxis.value);
            return;
        }
        if (ev->caxis.axis!=SDL_CONTROLLER_AXIS_TRIGGERLEFT || bound(pad,buttons[MENU]) ||
            bound(pad,SDL_CONTROLLER_BUTTON_RIGHTSTICK)) return;
        down=ev->caxis.value>AXIS_PRESS;
    } else {
        int b=ev->cbutton.button;
        if (b==SDL_CONTROLLER_BUTTON_RIGHTSTICK && !bound(pad,buttons[MENU])) b=buttons[MENU];
        if (b==SDL_CONTROLLER_BUTTON_LEFTSTICK || b==SDL_CONTROLLER_BUTTON_RIGHTSTICK) {
            if (down) stick_click(u,b==SDL_CONTROLLER_BUTTON_RIGHTSTICK);
            return;
        }
        for (action=0; action<ACTIONS && (int)buttons[action]!=b; action++) {}
        if (action==ACTIONS) return;
    }
    if (down) map[action].sources|=2;
    else map[action].sources&=~2u;
    ui_action(u,action,map[action].sources!=0);
}
