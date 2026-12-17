// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/app.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <math.h>

static int duration(const char *arg) {
    char *end;
    long n=strtol(arg,&end,10);
    return *end || n<1 || n>21600 ? -1 : (int)n;
}

static int usage(void) {
    fprintf(stderr,"Usage: tumblefly [--joystick | --setup | --demo seconds |\n"
            "  --render song.tfly out.wav [--whole | --bars N | --seconds S | --score-to S]\n"
            "  [--tempo-min A --tempo-max B] [--bits 16|24] [--rate 44100|48000] [--stems]]\n");
    return 2;
}

static int offline_render(int argc, char **argv, Song *song, Bank *bank) {
    int *v=song->output;
    v[LENGTH_MODE]=WHOLE_SONG;
    v[STEMS]=0;
    bool length=false, range=false;
    double seconds=0;
    for (int i=4; i<argc; i++) {
        const char *arg=argv[i];
        if (!strcmp(arg,"--stems")) { v[STEMS]=1; continue; }
        bool legacy=i==4 && argc==5 && *arg!='-';
        if (!legacy && strcmp(arg,"--whole") && ++i>=argc) return usage();
        const char *value=argv[i];
        if (!strcmp(arg,"--bits") && (!strcmp(value,"16") || !strcmp(value,"24")))
            v[BIT_DEPTH]=!strcmp(value,"24");
        else if (!strcmp(arg,"--rate") && (!strcmp(value,"44100") || !strcmp(value,"48000")))
            v[SAMPLE_RATE]=!strcmp(value,"44100");
        else if (!strcmp(arg,"--tempo-min") || !strcmp(arg,"--tempo-max")) {
            v[!strcmp(arg,"--tempo-min") ? BPM_MIN : BPM_MAX]=duration(value);
            range=true;
        } else {
            if (length) return usage();
            length=true;
            if (!strcmp(arg,"--whole")) continue;
            if (!strcmp(arg,"--bars")) {
                v[LENGTH_MODE]=BY_BARS;
                v[BARS]=duration(value);
            } else if (legacy || !strcmp(arg,"--seconds") || !strcmp(arg,"--score-to")) {
                v[LENGTH_MODE]=!strcmp(arg,"--score-to") ? SCORE : BY_TIME;
                char *end;
                seconds=strtod(value,&end);
                if (*end || !isfinite(seconds) || seconds<=0) return usage();
            } else return usage();
        }
    }
    Plan plan;
    if ((range && v[LENGTH_MODE]!=SCORE) || !export_plan(song,seconds,&plan)) return usage();
    if (plan.score) printf("Score: %d BPM, %d bars, %.6f s tail\n",plan.bpm,plan.bars,
                           plan.frames/(double)plan.rate-plan.music/(double)RATE);
    printf("%u frames, %d Hz, %d bit%s\n",plan.frames,plan.rate,plan.bits,plan.stems ? " + stems" : "");
    Engine *e=malloc(sizeof *e);
    if (!e) return 1;
    engine_init(e,song,bank);
    bool ok=export_wav(e,argv[3],&plan,NULL,NULL);
    free(e);
    if (!ok) fprintf(stderr,"Failed to write %s\n",argv[3]);
    return !ok;
}

int main(int argc, char **argv) {
    bool offline=argc>=2 && !strcmp(argv[1],"--render");
    bool setup=argc==2 && !strcmp(argv[1],"--setup");
    bool joystick=setup || (argc==2 && !strcmp(argv[1],"--joystick"));
    int demo=argc==3 && !strcmp(argv[1],"--demo") ? duration(argv[2]) : 0;
    if (demo<0 || (offline ? argc<4 : argc>1 && !joystick && !setup && !demo)) return usage();
#ifdef BRICK
    joystick=true;
#endif
    char *base=SDL_GetBasePath();
    if (!base) { fprintf(stderr,"Cannot locate app directory\n"); return 1; }
    Bank bank={0};
    int status=1;
    const char *data=getenv("TUMBLEFLY_DATA");
    if (!data || !*data) data=base;
    if (!offline && chdir(data)) { perror(data); goto done; }
    const char *path=offline ? argv[2] : "songs/demo.tfly";
    if (!offline && !demo && (!access("songs/autosave.tfly",F_OK) || errno!=ENOENT))
        path="songs/autosave.tfly";
    static Song song;
    char error[128];
    if (!song_load(&song,path,error,sizeof error)) {
        fprintf(stderr,"%s: %s\n",path,error);
        goto done;
    }
    char dir[4096];
    if (snprintf(dir,sizeof dir,"%s/samples",offline ? data : ".")>=(int)sizeof dir || !bank_load(&bank,dir,&song))
        fprintf(stderr,"Could not read bank or persist sample slots\n");
    if (snprintf(dir,sizeof dir,"%s/instruments",offline ? data : ".")<(int)sizeof dir) map_scan(&bank,dir);
    const char *missing=map_missing(&bank,&song);
    if (missing) fprintf(stderr,"Missing instrument: %s. Using triangle. Restore instruments/%s and restart.\n",missing,missing);
    if (!pack_load(&bank,base) && song_needs_pack(&song))
        fprintf(stderr,"CC0 sound pack missing or incomplete. Using triangle tones. Install Tumblefly-SoundPack-CC0.zip beside the app and restart.\n");
    status=offline ? offline_render(argc,argv,&song,&bank) : run_app(&song,&bank,demo,joystick,setup,!strcmp(path,"songs/autosave.tfly"));
done:
    bank_free(&bank);
    SDL_free(base);
    return status;
}
