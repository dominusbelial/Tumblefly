// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/app.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>

static int duration(const char *arg) {
    char *end;
    long n=strtol(arg,&end,10);
    return *end || n<1 || n>21600 ? -1 : (int)n;
}

int main(int argc, char **argv) {
    bool offline=argc>=2 && !strcmp(argv[1],"--render");
    bool setup=argc==2 && !strcmp(argv[1],"--setup");
    bool joystick=setup || (argc==2 && !strcmp(argv[1],"--joystick"));
    int demo=argc==3 && !strcmp(argv[1],"--demo") ? duration(argv[2]) : 0;
    int seconds=offline && argc==5 ? duration(argv[4]) : 30;
    if (seconds<0 || demo<0 || (offline ? argc<4 || argc>5 : argc>1 && !joystick && !setup && !demo)) {
        fprintf(stderr,"Usage: bricksynth [--joystick | --setup | --demo seconds | --render song.bsong out.wav [seconds]]\n");
        return 2;
    }
#ifdef BRICK
    joystick=true;
#endif
    char *base=SDL_GetBasePath();
    if (!base) { fprintf(stderr,"Cannot locate app directory\n"); return 1; }
    Bank bank={0};
    int status=1;
    for (int i=0; i<SAMPLES; i++) {
        char path[4096];
        if (snprintf(path,sizeof path,"%ssamples/%02X.wav",base,i)>=(int)sizeof path) goto done;
        if (!access(path,F_OK) && !sample_load(&bank.slot[i],path))
            fprintf(stderr,"Invalid or unreadable sample: %s\n",path);
    }
    if (!offline && chdir(base)) { perror(base); goto done; }
    const char *path=offline ? argv[2] : "songs/demo.bsong";
    if (!offline && !demo && (!access("songs/autosave.bsong",F_OK) || errno!=ENOENT))
        path="songs/autosave.bsong";
    Song song;
    char error[128];
    if (!song_load(&song,path,error,sizeof error)) {
        fprintf(stderr,"%s: %s\n",path,error);
        goto done;
    }
    if (offline) {
        Engine e;
        engine_init(&e,&song,&bank);
        if (render_wav(&e,argv[3],seconds)) status=0;
        else fprintf(stderr,"Failed to write %s\n",argv[3]);
    } else status=run_app(&song,&bank,demo,joystick,setup);
done:
    bank_free(&bank);
    SDL_free(base);
    return status;
}
