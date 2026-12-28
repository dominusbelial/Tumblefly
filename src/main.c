// SPDX-License-Identifier: GPL-3.0-or-later
#include "platform/app.h"
#include "ui/ui.h"
#include <SDL2/SDL.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/stat.h>
#include <errno.h>
#include <math.h>
#include <signal.h>

static int duration(const char *arg) {
    char *end;
    long n=strtol(arg,&end,10);
    return *end || n<1 || n>21600 ? -1 : (int)n;
}

static int usage(void) {
    fprintf(stderr,"Usage: tumblefly [--joystick | --setup | --demo seconds |\n"
            "  --render song.tfly directory --usb [--title NAME] [--key Am] [--bpm 40..300|omit] [--stems] |\n"
            "  --render song.tfly out.wav [--whole | --bars N | --seconds S | --score-to S]\n"
            "  [--tempo-min A --tempo-max B] [--bits 16|24] [--rate 44100|48000] [--stems]]\n");
    return 2;
}

static bool portable_options(int argc, char **argv, UsbRequest *request) {
    UsbRequest r={.bpm=USB_AUTO};
    bool usb=false;
    for (int i=4; i<argc; i++) {
        const char *arg=argv[i];
        if (!usb && !strcmp(arg,"--usb")) { usb=true; continue; }
        if (!r.stems && !strcmp(arg,"--stems")) { r.stems=true; continue; }
        if (++i>=argc) return false;
        const char *value=argv[i];
        if (!*r.title && !strcmp(arg,"--title")) {
            if (!usb_title(r.title,value)) return false;
        } else if (!r.key && !strcmp(arg,"--key")) {
            for (r.key=0; r.key<USB_KEYS; r.key++)
                if (!strcmp(usb_keys[r.key],value)) break;
            if (!r.key || r.key==USB_KEYS) return false;
        } else if (r.bpm==USB_AUTO && !strcmp(arg,"--bpm")) {
            if (!strcmp(value,"omit")) r.bpm=0;
            else {
                r.bpm=duration(value);
                if (r.bpm<40 || r.bpm>300 || strspn(value,"0123456789")!=strlen(value)) return false;
            }
        } else return false;
    }
    *request=r;
    return usb;
}

// Leave file cleanup to the ordinary worker path, outside the signal handler.
static atomic_bool cancelled;
static void cancel_render(int sig) {
    (void)sig;
    atomic_store(&cancelled,true);
}

static int portable_render(char **argv, const Song *song, const Bank *bank, UsbRequest r) {
    if (!*r.title) {
        UsbRequest suggestion;
        usb_suggest(&suggestion,song,EMPTY,argv[2]);
        strcpy(r.title,suggestion.title);
    }
    UsbSet set;
    const char *error=usb_prepare(song,bank,&r,argv[3],&set);
    if (error) { fprintf(stderr,"%s\n",error); return 1; }
    if (!set.plan.effective) fprintf(stderr,"Tempo changes. Check the BPM label.\n");
    if (set.check_key) fprintf(stderr,"Check sounding key (tuning, Lift or key change).\n");
    printf("%u frames, 44100 Hz, 16 bit, %d files, %llu bytes\n",
           set.plan.frames,set.files,(unsigned long long)set.bytes);
    for (int i=0; i<=TRACKS; i++) if (!i || (set.mask&(1<<(i-1)))) {
        char leaf[64];
        usb_leaf(leaf,set.leaf,i);
        puts(leaf);
    }
    Engine *e=malloc(sizeof *e);
    if (!e) return 1;
    engine_init(e,song,bank);
    signal(SIGINT,cancel_render);
    signal(SIGTERM,cancel_render);
    bool ok=usb_write(e,argv[3],&set,NULL,NULL,&cancelled);
    free(e);
    if (!ok && atomic_load(&cancelled)) fprintf(stderr,"USB WAV export cancelled\n");
    else if (!ok) fprintf(stderr,"Cannot publish USB WAV set in %s\n",argv[3]);
    return !ok;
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
    bool usb=false;
    UsbRequest request;
    if (offline) for (int i=4; i<argc; i++)
        if (!strcmp(argv[i],"--usb") || !strcmp(argv[i],"--title") ||
            !strcmp(argv[i],"--bpm") || !strcmp(argv[i],"--key")) usb=true;
    if (usb && !portable_options(argc,argv,&request)) return usage();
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
    if (!offline && !setup) mkdir("dna",0700);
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
    if (snprintf(dir,sizeof dir,"%s/samples",offline ? data : ".")>=(int)sizeof dir || !bank_scan(&bank,dir,&song,!usb))
        fprintf(stderr,"Could not read bank or persist sample slots\n");
    if (snprintf(dir,sizeof dir,"%s/instruments",offline ? data : ".")<(int)sizeof dir) map_scan(&bank,dir);
    const char *missing=map_missing(&bank,&song);
    if (missing && !usb) fprintf(stderr,"Missing instrument: %s. Using triangle. Restore instruments/%s and restart.\n",missing,missing);
    if (!pack_load(&bank,base) && !usb && song_needs_pack(&song))
        fprintf(stderr,"CC0 sound pack missing or incomplete. Using triangle tones. Install Tumblefly-SoundPack-CC0.zip beside the app and restart.\n");
    status=usb ? portable_render(argv,&song,&bank,request) :
           offline ? offline_render(argc,argv,&song,&bank) :
           run_app(&song,&bank,demo,joystick,setup,!strcmp(path,"songs/autosave.tfly"));
done:
    bank_free(&bank);
    SDL_free(base);
    return status;
}
