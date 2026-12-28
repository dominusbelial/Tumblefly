// SPDX-License-Identifier: GPL-3.0-or-later
// Damaged songs and live edits, always the same ones for a given seed. The
// loader may refuse a file, but what it accepts must survive a save, and must
// play next to any other song without a bad read. Run it under sanitizers.
#define _POSIX_C_SOURCE 200809L
#include "../src/platform/queue.h"
#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

enum { TEXT=1<<21, LINES=40000 };
static uint32_t state;
static unsigned roll(unsigned n) {
    state^=state<<13; state^=state>>17; state^=state<<5;
    return state%n;
}

static char source[TEXT], text[2*TEXT];
static char *line[LINES];

static int split(char *s) {
    int n=0;
    for (char *p=strtok(s,"\n"); p && n<LINES; p=strtok(NULL,"\n")) line[n++]=p;
    return n;
}

// Replace one number, keeping the record's shape.
static void number(char *out, size_t size, const char *in) {
    static const int edge[]={0,1,-1,2,3,5,7,8,15,16,31,63,64,99,100,127,128,255,300,999,1000,4095,65535,-100,2160000};
    int fields=0, at=0;
    for (const char *p=in; *p; p++) fields+=*p==' ';
    if (!fields) { snprintf(out,size,"%s",in); return; }
    int pick=roll(fields);
    const char *p=in;
    while (*p!=' ' || at++<pick) p++;
    char *end;
    long old=strtol(++p,&end,10);
    long value=roll(3) ? old+(long)roll(9)-4 : edge[roll(sizeof edge/sizeof *edge)];
    snprintf(out,size,"%.*s%ld%s",(int)(p-in),in,value,end);
}

static size_t damage(int lines) {
    size_t n=0;
    int edits=1+roll(3);
    int target[3];
    for (int i=0; i<edits; i++) {
        target[i]=roll(lines);
        // Notes fill most of a file. Look for a rarer record half the time.
        for (int j=0; j<50 && roll(8) && (!strncmp(line[target[i]],"step",4) || !strncmp(line[target[i]],"lane",4)); j++)
            target[i]=roll(lines);
    }
    for (int i=0; i<lines; i++) {
        char edit[600];
        const char *s=line[i];
        for (int j=0; j<edits; j++) if (target[j]==i) {
            unsigned kind=roll(20);
            if (kind<16) { number(edit,sizeof edit,s); s=edit; }
            else if (kind==16) s=NULL;
            else if (kind==17) s=line[roll(lines)];
            else if (kind==18) n+=snprintf(text+n,sizeof text-n,"%s\n",line[roll(lines)]);
            else {
                snprintf(edit,sizeof edit,"%s",s);
                if (*edit) edit[roll(strlen(edit))]=roll(256);
                s=edit;
            }
            break;
        }
        if (s) n+=snprintf(text+n,sizeof text-n,"%s\n",s);
    }
    if (!roll(40)) n=roll(n+1);
    return n;
}

static Song song, again;
static Queue q;
static Engine engine;
static Looper looper;
static Bank bank; // The editor's copy. Audio has its own slots in the queue.
static int16_t *retired; // Freed as soon as the audio side hands it back.
static unsigned loaded, refused;

static bool read_text(Song *s, size_t n) {
    char error[80];
    FILE *f=n ? fmemopen(text,n,"r") : NULL;
    return f && song_read(s,f,error,sizeof error);
}

static void round_trip(const char *path) {
    char error[80];
    assert(song_save(&song,path));
    if (!song_load(&again,path,error,sizeof error)) {
        fprintf(stderr,"A loaded song does not reload: %s (%s)\n",error,path);
        abort();
    }
    assert(song_hash(&song)==song_hash(&again));
}

// Very short, very slow and very fast clips reach every loop and zone edge.
static Sample clip(void) {
    static const int frames[]={1,2,3,40,700,9000,48000}, rate[]={1,300,8000,44100,48000,384000};
    Sample s={rate[roll(6)],1+roll(2),frames[roll(7)],NULL};
    s.pcm=malloc(2*s.frames*s.channels);
    assert(s.pcm);
    for (int j=0; j<s.frames*s.channels; j++) s.pcm[j]=(int)roll(65536)-32768;
    return s;
}

static bool has_detail(const Instrument *a) {
    return a->piece.variant || a->piece.amount || a->piece.choke || a->piece.detail || a->orch.model || a->snap;
}

// Any tool with any legal settings, the way the editor would leave them.
static void tool(void) {
    Source *src=song.source+roll(TRACKS);
    int *p=src->param;
    p[SOURCE_TYPE]=roll(SOURCES);
    for (int i=0; i<20; i++) {
        int k=1+roll(SETTINGS-1);
        p[k]=source_min[k]+roll(source_max[k]-source_min[k]+1);
    }
    if (p[DNA_GENE]>=DNA_FILE) song.dna[p[DNA_GENE]-DNA_FILE]=(DnaFile){.letters=6};
    if (p[SELECT_RING]>p[N_RINGS]) p[SELECT_RING]=p[N_RINGS];
    for (int i=0; i<LOOPS; i++) {
        int *r=p+i*RING_FIELDS;
        if (r[R_HITS]>r[R_STEPS]) r[R_HITS]=r[R_STEPS];
        if (r[ROTATION]>=r[R_STEPS]) r[ROTATION]=r[R_STEPS]-1;
    }
    if (p[L_START]>=p[L_END]) p[L_START]=0;
    trim_memory(src);
    Instrument *a=song.instrument+p[PATCH_ID];
    if (p[SOURCE_TYPE]==LOOP && !*a->folder && a->param[SLOT]<SAMPLES && !has_detail(a)) a->param[TYPE]=SAMPLE;
}

static void send(Command c, const Song *s) { enqueue(&q,c,s); }

static void live(void) {
    int t=roll(TRACKS), inst=roll(INSTRUMENTS), n=song.arrangement.length;
    switch (roll(19)) {
    case 0: case 1: case 2: tool(); send((Command){.type=SYNC,.phrase=EMPTY},&song); break;
    case 3: send((Command){.type=SYNC,.restore=true,.restart=true},&song); break;
    case 4: send((Command){.type=PLAY,.phrase=roll(3) ? EMPTY : (int)roll(PHRASES),.row=roll(4),.track=t},NULL); break;
    case 5: send((Command){.type=STOP},NULL); break;
    case 6: send((Command){.type=PREVIEW,.track=t,.note=roll(128),.instrument=inst,.level=100},NULL); break;
    case 7: if (n) send((Command){.type=QUEUE_SCENE,.row=roll(n)},NULL); break;
    case 8: send((Command){.type=BROWSE,.track=t,.row=(int)roll(SOURCES+1)-1},NULL); break;
    case 9: atomic_store(&q.pad[t],((unsigned)roll(65536)<<16)|roll(65536)); break;
    case 10: atomic_store(&q.controls,((unsigned)roll(65536)<<14)|(((int)roll(201)-100)&255)<<6|roll(8)<<3|roll(5)); break;
    case 11: midi_enqueue(&q,(MidiEvent){roll(3) ? MIDI_ON : MIDI_OFF,roll(2) ? PAD_CHANNEL : 0,roll(8)+48*roll(2),roll(128)}); break;
    case 12: send((Command){.type=RECORD,.track=t,.length=1+roll(TAKE),.id=1},NULL); break;
    case 13: send((Command){.type=NOTES_ARM,.track=t,.level=roll(2),.length=1+roll(4)},NULL); break;
    case 14: send((Command){.type=WRITE_FX,.length=roll(2),.track=t},NULL); break;
    case 15: send((Command){.type=LIVE_LOOP,.looper=&looper,.row=roll(LP_SEND+1),.track=roll(3),.level=roll(100)},NULL); break;
    case 16: {
        static const int strings[VOICES]={40,45,50,55,59,64};
        Command c={.type=STRUM_ON,.track=t,.instrument=inst,.level=90,.length=5};
        memcpy(c.strings,strings,sizeof strings);
        send(c,NULL);
        send((Command){.type=STRUM_OFF},NULL);
        break;
    }
    case 17: {
        // Delete a sample the way the library does, while it may be sounding.
        int slot=roll(SAMPLES);
        Sample *s=bank.slot+slot;
        if (!s->pcm) *s=clip();
        else if (retired) break;
        else { retired=s->pcm; *s=(Sample){0}; }
        send((Command){.type=INSTALL,.instrument=slot,.sample=*s},NULL);
        break;
    }
    case 18:
        song_vary(&song,&again,roll(1000),V_ALL,roll(3));
        send((Command){.type=VARY_PREVIEW,.scene=roll(2)},&again);
    }
}

static void play(int blocks) {
    float out[2*700];
    for (int i=0; i<blocks; i++) {
        if (!roll(6)) live();
        int n=1+roll(700);
        render_block(&q,&engine,out,n);
        for (int j=0; j<2*n; j++) assert(isfinite(out[j]));
        atomic_store(&q.read,atomic_load(&q.write));
        atomic_store(&q.ready,0);
        atomic_store(&q.pass_ready,0);
        atomic_store(&q.notes_ready,0);
        if (retired && atomic_exchange(&q.retired,0)) { free(retired); retired=NULL; }
    }
}

int main(int argc, char **argv) {
    // fuzz TEMPORARY-FILE SEED ROUNDS SONG...
    assert(argc>4);
    unsigned seed=atoi(argv[2]), rounds=atoi(argv[3]);
    state=seed*2654435761u|1;
    for (int i=0; i<SAMPLES; i++) if (roll(8)) bank.slot[i]=clip();
    assert(looper_init(&looper));
    q.bank=bank;
    song_init(&song);
    engine_init(&engine,&song,&q.bank);
    for (int i=4; i<argc; i++) {
        FILE *f=fopen(argv[i],"rb");
        assert(f);
        size_t n=fread(source,1,sizeof source-1,f);
        fclose(f);
        source[n]=0;
        int lines=split(source);
        for (unsigned r=0; r<rounds; r++) {
            state=(seed*1000003u+i*8191u+r)*2654435761u|1;
            if (!read_text(&song,damage(lines))) { refused++; continue; }
            loaded++;
            round_trip(argv[1]);
            send((Command){.type=roll(2) ? SYNC : STOP},&song);
            send((Command){.type=SYNC,.restart=!roll(2)},&song);
            send((Command){.type=PLAY,.phrase=EMPTY},NULL);
            play(12);
            round_trip(argv[1]);
        }
    }
    remove(argv[1]);
    bank_free(&bank);
    free(looper.pool);
    printf("Fuzz: %u damaged songs played and saved again, %u refused\n",loaded,refused);
    return 0;
}
