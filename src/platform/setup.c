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
#include <string.h>
#include <unistd.h>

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

static void draw(SDL_Renderer *r, int step, const char *note, bool can_skip, bool rerun) {
    SDL_SetRenderDrawColor(r,BG>>16,(BG>>8)&255,BG&255,255);
    SDL_RenderClear(r);
    char line[64];
    draw_text(r,48,40,5,TEXT,"BUTTON SETUP");
    snprintf(line,sizeof line,"STEP %d OF %d",step+1,PROMPTS);
    draw_text(r,48,110,3,MUTED,line);
    draw_text(r,48,260,9,MINT,prompts[step].prompt);
    draw_text(r,48,380,3,MUTED,prompts[step].use);
    if (note) draw_text(r,48,470,3,GOLD,note);
    if (rerun) draw_text(r,48,615,3,TEXT,"HOLD OLD MENU OR B FOR 2 S TO CANCEL");
    if (can_skip) draw_text(r,48,560,3,GOLD,"NO SUCH BUTTON? PRESS A TO SKIP");
    SDL_SetRenderDrawColor(r,MINT>>16,(MINT>>8)&255,MINT&255,255);
    SDL_RenderFillRect(r,&(SDL_Rect){0,670,1024,3});
    draw_text(r,48,705,3,TEXT,can_skip ? "A  SKIP     OTHER BUTTON  ASSIGN" :
              "PRESS AND RELEASE THE SHOWN CONTROL");
    SDL_RenderPresent(r);
}

static bool matches(const Binding *b, Control c) {
    return (c.kind==1 && b->button==c.index) ||
           (c.kind==2 && !c.index && b->hat==c.value) ||
           (c.kind==3 && b->axis==c.index && b->dir==c.value);
}

static bool old_down(SDL_Joystick *joy, SDL_GameController *pad, const Binding *map, int action) {
    const Binding *b=map+action;
    if (b->key && SDL_GetKeyboardState(NULL)[SDL_GetScancodeFromKey(b->key)]) return true;
    if (pad) {
        if (action==CLEAR) return SDL_GameControllerGetButton(pad,SDL_CONTROLLER_BUTTON_B);
        int menu=SDL_CONTROLLER_BUTTON_GUIDE;
        if (SDL_GameControllerGetBindForButton(pad,menu).bindType==SDL_CONTROLLER_BINDTYPE_NONE)
            menu=SDL_CONTROLLER_BUTTON_RIGHTSTICK;
        if (SDL_GameControllerGetBindForButton(pad,menu).bindType==SDL_CONTROLLER_BINDTYPE_NONE)
            return SDL_GameControllerGetAxis(pad,SDL_CONTROLLER_AXIS_TRIGGERLEFT)>AXIS_PRESS;
        return SDL_GameControllerGetButton(pad,menu);
    }
    return (b->button>=0 && SDL_JoystickGetButton(joy,b->button)) ||
           (b->hat && (SDL_JoystickGetHat(joy,0)&b->hat)) ||
           (b->axis>=0 && SDL_JoystickGetAxis(joy,b->axis)*b->dir>AXIS_PRESS);
}

static bool held(SDL_Joystick *joy, Control c, const Sint16 *rest) {
    if (c.kind==1) return SDL_JoystickGetButton(joy,c.index);
    if (c.kind==2) return SDL_JoystickGetHat(joy,c.index)&c.value;
    return abs(SDL_JoystickGetAxis(joy,c.index)-rest[c.index])>AXIS_RELEASE;
}

static Control pressed(const SDL_Event *ev, SDL_JoystickID id, int axes, const Sint16 *rest) {
    if (ev->type==SDL_JOYBUTTONDOWN && ev->jbutton.which==id)
        return (Control){1,ev->jbutton.button,0};
    if (ev->type==SDL_JOYHATMOTION && ev->jhat.which==id) {
        int v=ev->jhat.value;
        if (v==SDL_HAT_UP || v==SDL_HAT_DOWN || v==SDL_HAT_LEFT || v==SDL_HAT_RIGHT)
            return (Control){2,ev->jhat.hat,v};
    }
    if (ev->type==SDL_JOYAXISMOTION && ev->jaxis.which==id && ev->jaxis.axis<axes) {
        int delta=ev->jaxis.value-rest[ev->jaxis.axis];
        if (abs(delta)>AXIS_CAPTURE) return (Control){3,ev->jaxis.axis,delta>0 ? 1 : -1};
    }
    return (Control){0};
}

static void review(SDL_Renderer *r, const Binding *out, int seconds) {
    SDL_SetRenderDrawColor(r,BG>>16,(BG>>8)&255,BG&255,255);
    SDL_RenderClear(r);
    draw_text(r,48,36,5,TEXT,"REVIEW NEW BUTTONS");
    for (int i=0; i<PROMPTS; i++) {
        int x=48+480*(i/7), y=125+60*(i%7);
        const Binding *b=out+prompts[i].action;
        char input[32]="SKIPPED";
        if (b->button>=0) snprintf(input,sizeof input,"BUTTON %d",b->button);
        if (b->axis>=0) snprintf(input,sizeof input,"AXIS %d%c",b->axis,b->dir>0 ? '+' : '-');
        if (b->hat) snprintf(input,sizeof input,"HAT %s",b->hat==SDL_HAT_UP ? "UP" :
            b->hat==SDL_HAT_DOWN ? "DOWN" : b->hat==SDL_HAT_LEFT ? "LEFT" : "RIGHT");
        draw_text(r,x,y,4,MINT,prompts[i].prompt+6);
        draw_text(r,x+184,y+4,3,b->button<0 && !b->hat && b->axis<0 ? MUTED : TEXT,input);
    }
    char line[64];
    snprintf(line,sizeof line,"KEEP OLD MAP IN %d S OR HOLD ANY INPUT FOR 3 S",seconds);
    draw_text(r,48,582,3,GOLD,line);
    draw_text(r,48,676,4,TEXT,"NEW BUTTONS    A = SAVE    B = REDO");
    SDL_RenderPresent(r);
}

enum { CANCEL_MS=2000, HOLD_CANCEL_MS=3000, REVIEW_MS=15000 };

// A and B only count on release. Require neutral before accepting a
// fresh answer, even if the final prompt was answered with a chord.
static int check_map(SDL_Renderer *r, SDL_Joystick *joy, int axes, const Sint16 *rest, const Binding *out,
                     bool (*stopping)(void)) {
    Uint32 start=SDL_GetTicks(), since=start;
    int shown=0, answer=0;
    bool ready=false, active=false;
    SDL_JoystickID id=SDL_JoystickInstanceID(joy);
    for (;;) {
        if (stopping && stopping()) return SETUP_QUIT;
        Uint32 now=SDL_GetTicks(), elapsed=now-start;
        if (elapsed>=REVIEW_MS) return SETUP_CANCEL;
        int seconds=(REVIEW_MS-elapsed+999)/1000;
        if (seconds!=shown) { review(r,out,seconds); shown=seconds; }
        SDL_Event ev;
        while (SDL_PollEvent(&ev)) {
            if (ev.type==SDL_QUIT) return SETUP_QUIT;
            if (ev.type==SDL_WINDOWEVENT && ev.window.event==SDL_WINDOWEVENT_FOCUS_LOST) return SETUP_CANCEL;
            if (!ready) continue;
            Control c=pressed(&ev,id,axes,rest);
            if (c.kind) {
                answer=matches(out+EDIT,c) ? SETUP_APPLY : matches(out+CLEAR,c) ? SETUP_REDO : 0;
                ready=false;
            }
        }
        if (!SDL_JoystickGetAttached(joy)) return SETUP_CANCEL;
        bool down=false;
        for (int i=0; i<SDL_JoystickNumButtons(joy); i++) down|=SDL_JoystickGetButton(joy,i)!=0;
        for (int i=0; i<SDL_JoystickNumHats(joy); i++) down|=SDL_JoystickGetHat(joy,i)!=0;
        for (int i=0; i<axes; i++) down|=abs(SDL_JoystickGetAxis(joy,i)-rest[i])>AXIS_RELEASE;
        int n;
        const Uint8 *keys=SDL_GetKeyboardState(&n);
        down|=memchr(keys,1,n)!=NULL;
        // Cancellation wins even when the release arrives on the deadline.
        if (active && now-since>=HOLD_CANCEL_MS) return SETUP_CANCEL;
        if (!down) {
            if (answer) return answer;
            ready=true;
        } else if (!active) since=now;
        active=down;
        SDL_Delay(10);
    }
}

int run_setup(SDL_Renderer *r, SDL_Joystick *joy, SDL_GameController *pad,
              Binding map[ACTIONS], const char *path, bool (*stopping)(void)) {
    Sint16 rest[MAX_AXES]={0};
    int axes=SDL_JoystickNumAxes(joy);
    if (axes>MAX_AXES) axes=MAX_AXES;
    SDL_JoystickID id=SDL_JoystickInstanceID(joy);
    Binding out[ACTIONS];
    bool rerun=pad || !access(path,F_OK) || input_load(out,path);
    SDL_Delay(200); /* let the driver report initial axis positions */
    SDL_JoystickUpdate();
    for (int i=0; i<axes; i++) rest[i]=SDL_JoystickGetAxis(joy,i);

    for (;;) {
        for (int i=0; i<ACTIONS; i++) out[i]=(Binding){.button=-1,.axis=-1,.key=map[i].key};
        Uint32 since[2]={0};
        bool holding[2]={false};
        for (int step=0; step<PROMPTS; step++) {
            const char *note=NULL;
            Uint32 asked=SDL_GetTicks();
            Control c={0};
            bool redraw=true, skip=false;
            for (;;) {
                if (stopping && stopping()) return SETUP_QUIT;
                Uint32 now=SDL_GetTicks();
                bool can_skip=prompts[step].optional && now-asked>SKIP_AFTER_MS;
                if (redraw || can_skip!=skip) draw(r,step,note,can_skip,rerun);
                redraw=false;
                skip=can_skip;
                SDL_Event ev;
                while (SDL_PollEvent(&ev)) {
                    if (ev.type==SDL_QUIT) return SETUP_QUIT;
                    if (ev.type==SDL_WINDOWEVENT && ev.window.event==SDL_WINDOWEVENT_FOCUS_LOST) return SETUP_CANCEL;
                    if (!c.kind) c=pressed(&ev,id,axes,rest);
                }
                if (!SDL_JoystickGetAttached(joy)) return SETUP_CANCEL;
                // Also check while waiting for release and on duplicate assignments.
                if (rerun) for (int i=0; i<2; i++) {
                    bool down=old_down(joy,pad,map,i ? MENU : CLEAR);
                    if (!holding[i]) since[i]=now;
                    else if (now-since[i]>=CANCEL_MS) return SETUP_CANCEL;
                    holding[i]=down;
                }
                if (!c.kind || held(joy,c,rest)) { SDL_Delay(10); continue; }
                if (can_skip && matches(out+EDIT,c)) break;
                bool dup=false;
                for (int i=0; i<ACTIONS; i++) if (matches(out+i,c)) dup=true;
                if (dup || (c.kind==2 && c.index)) {
                    note=dup ? "ALREADY USED - TRY ANOTHER" : "USE THE MAIN D-PAD";
                    c=(Control){0};
                    redraw=true;
                    continue;
                }
                Binding *b=out+prompts[step].action;
                if (c.kind==1) b->button=c.index;
                if (c.kind==2) b->hat=c.value;
                if (c.kind==3) { b->axis=c.index; b->dir=c.value; }
                break;
            }
        }
        if (!rerun) break; // No previous map. Keep automatic first-run completion.
        int choice=check_map(r,joy,axes,rest,out,stopping);
        if (choice==SETUP_REDO) continue;
        if (choice!=SETUP_APPLY) return choice;
        break;
    }
    bool saved=input_save(out,path);
    if (saved || !rerun) memcpy(map,out,sizeof out);
    SDL_SetRenderDrawColor(r,BG>>16,(BG>>8)&255,BG&255,255);
    SDL_RenderClear(r);
    draw_text(r,48,260,7,saved ? MINT : GOLD,saved ? "ALL SET" : "COULD NOT SAVE");
    draw_text(r,48,380,3,MUTED,saved ? "BUTTONS SAVED. STARTING..." :
              rerun ? "KEEPING OLD BUTTONS" : "USING THESE BUTTONS FOR NOW");
    SDL_RenderPresent(r);
    SDL_Delay(1500);
    fprintf(stderr,"button setup %s\n",saved ? "saved" : "NOT saved");
    return saved || !rerun ? SETUP_APPLY : SETUP_CANCEL;
}
