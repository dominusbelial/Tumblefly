// SPDX-License-Identifier: GPL-3.0-or-later
/*
 * Guided button setup: asks for one control at a time ("PRESS A"), records the
 * joystick button, hat direction or axis direction that answered, waits for it to
 * be released, and saves buttons.cfg. Keyboard keys already in the map are kept.
 *
 * Axes are compared with their resting value, sampled when the screen opens, so
 * analog-stick drift is ignored and triggers that rest at one end still register.
 */
#include "setup.h"
#include <stdio.h>
#include <stdlib.h>

enum { BG=0x101622, TEXT=0xe1eaf5, MUTED=0x95adc7, MINT=0x62ebc1, GOLD=0xffc96a };
enum { AXIS_CAPTURE=24000, AXIS_RELEASE=8000, MAX_AXES=16, SKIP_AFTER_MS=6000 };

typedef struct { int action; const char *prompt, *use; bool optional; } Prompt;
static const Prompt prompts[]={
    {UP,"PRESS UP","D-PAD UP - MOVE",false},
    {DOWN,"PRESS DOWN","D-PAD DOWN - MOVE",false},
    {LEFT,"PRESS LEFT","D-PAD LEFT - MOVE",false},
    {RIGHT,"PRESS RIGHT","D-PAD RIGHT - MOVE",false},
    {EDIT,"PRESS A","A - CHOOSE OR EDIT",false},
    {CLEAR,"PRESS B","B - BACK OR CLEAR",false},
    {AUDITION,"PRESS X","X - SOURCE OR PREVIEW",true},
    {HELP,"PRESS Y","Y - SOUND OR HELP",true},
    {NAV,"PRESS SELECT","SELECT - DELAY THROW OR SHORTCUTS",false},
    {START,"PRESS START","START - PLAY AND STOP",false},
    {L,"PRESS L","L - PREVIOUS PAGE OR BEAT REPEAT",true},
    {R,"PRESS R","R - NEXT PAGE OR FILTER",true},
    {MENU,"PRESS MENU","MENU - PAGES OR HOLD TO EXIT",false},
};
enum { PROMPTS=sizeof prompts/sizeof prompts[0] };

typedef struct { int kind, index, value; } Control; /* kind: 1 button, 2 hat, 3 axis */

static bool same(Control a, Control b) {
    return a.kind==b.kind && a.index==b.index && a.value==b.value;
}

static void draw(SDL_Renderer *r, int step, const char *note, int note_color, bool can_skip) {
    SDL_SetRenderDrawColor(r,BG>>16,(BG>>8)&255,BG&255,255);
    SDL_RenderClear(r);
    char line[64];
    draw_text(r,48,40,5,TEXT,"BUTTON SETUP");
    snprintf(line,sizeof line,"STEP %d OF %d",step+1,PROMPTS);
    draw_text(r,48,110,3,MUTED,line);
    draw_text(r,48,260,9,MINT,prompts[step].prompt);
    draw_text(r,48,380,3,MUTED,prompts[step].use);
    if (note) draw_text(r,48,470,3,note_color,note);
    if (can_skip) draw_text(r,48,560,3,GOLD,"NO SUCH BUTTON? PRESS A TO SKIP");
    SDL_SetRenderDrawColor(r,MINT>>16,(MINT>>8)&255,MINT&255,255);
    SDL_RenderFillRect(r,&(SDL_Rect){0,670,1024,3});
    draw_text(r,48,705,3,TEXT,can_skip ? "A  SKIP     OTHER BUTTON  ASSIGN" :
              "PRESS AND RELEASE THE SHOWN CONTROL");
    SDL_RenderPresent(r);
}

/* Wait until the control is back at rest, so one press never answers two steps. */
static bool wait_release(SDL_Joystick *joy, Control c, const Sint16 *rest) {
    for (;;) {
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) if (ev.type==SDL_QUIT) return false;
        bool held=false;
        if (c.kind==1) held=SDL_JoystickGetButton(joy,c.index);
        if (c.kind==2) held=(SDL_JoystickGetHat(joy,c.index)&c.value)!=0;
        if (c.kind==3) held=abs(SDL_JoystickGetAxis(joy,c.index)-rest[c.index])>AXIS_RELEASE;
        if (!held) return true;
        SDL_Delay(10);
    }
}

bool run_setup(SDL_Renderer *r, SDL_Joystick *joy, Binding map[ACTIONS], const char *path) {
    Sint16 rest[MAX_AXES]={0};
    int axes=SDL_JoystickNumAxes(joy);
    if (axes>MAX_AXES) axes=MAX_AXES;
    SDL_Delay(200); /* let the driver report initial axis positions */
    SDL_JoystickUpdate();
    for (int i=0; i<axes; i++) rest[i]=SDL_JoystickGetAxis(joy,i);

    Control used[PROMPTS];
    int nused=0;
    Binding out[ACTIONS];
    for (int i=0; i<ACTIONS; i++) out[i]=(Binding){.button=-1,.axis=-1,.key=map[i].key};

    for (int step=0; step<PROMPTS; step++) {
        const char *note=NULL;
        int note_color=GOLD;
        Uint32 asked=SDL_GetTicks();
        for (;;) {
            bool can_skip=prompts[step].optional && SDL_GetTicks()-asked>SKIP_AFTER_MS;
            draw(r,step,note,note_color,can_skip);
            SDL_Event ev;
            Control c={0};
            while (!c.kind && SDL_PollEvent(&ev)) {
                if (ev.type==SDL_QUIT) return false;
                if (ev.type==SDL_JOYBUTTONDOWN)
                    c=(Control){1,ev.jbutton.button,0};
                else if (ev.type==SDL_JOYHATMOTION) {
                    int v=ev.jhat.value;
                    /* Only a single direction: ignore diagonals. */
                    if (v==SDL_HAT_UP || v==SDL_HAT_DOWN || v==SDL_HAT_LEFT || v==SDL_HAT_RIGHT)
                        c=(Control){2,ev.jhat.hat,v};
                } else if (ev.type==SDL_JOYAXISMOTION && ev.jaxis.axis<axes) {
                    int delta=ev.jaxis.value-rest[ev.jaxis.axis];
                    if (abs(delta)>AXIS_CAPTURE) c=(Control){3,ev.jaxis.axis,delta>0 ? 1 : -1};
                }
            }
            if (!c.kind) { SDL_Delay(10); continue; }

            /* A only skips an optional step once A has been learned and the hint shows. */
            const Binding *a=&out[EDIT];
            if (can_skip && c.kind==1 && c.index==a->button) {
                if (!wait_release(joy,c,rest)) return false;
                break;
            }
            bool dup=false;
            for (int i=0; i<nused; i++) if (same(used[i],c)) dup=true;
            if (c.kind==2 && c.index!=0) dup=true; /* the app reads hat 0 only */
            if (dup) {
                note=c.kind==2 && c.index!=0 ? "USE THE MAIN D-PAD" : "ALREADY USED - TRY ANOTHER";
                if (!wait_release(joy,c,rest)) return false;
                continue;
            }
            Binding *b=&out[prompts[step].action];
            if (c.kind==1) b->button=c.index;
            if (c.kind==2) b->hat=c.value;
            if (c.kind==3) { b->axis=c.index; b->dir=c.value; }
            used[nused++]=c;
            if (!wait_release(joy,c,rest)) return false;
            break;
        }
    }

    for (int i=0; i<ACTIONS; i++) map[i]=out[i];
    bool saved=input_save(map,path);
    SDL_SetRenderDrawColor(r,BG>>16,(BG>>8)&255,BG&255,255);
    SDL_RenderClear(r);
    draw_text(r,48,260,7,saved ? MINT : GOLD,saved ? "ALL SET" : "COULD NOT SAVE");
    draw_text(r,48,380,3,MUTED,saved ? "BUTTONS SAVED. STARTING..." : "USING THESE BUTTONS FOR NOW");
    SDL_RenderPresent(r);
    SDL_Delay(1500);
    fprintf(stderr,"button setup %s\n",saved ? "saved" : "NOT saved");
    return true;
}
