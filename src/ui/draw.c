// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include "font.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>

enum { BG=0x101622, PANEL=0x1b2638, LINE=0x26354c, TEXT=0xe1eaf5,
       MUTED=0x95adc7, MINT=0x62ebc1, GOLD=0xffc96a };
static const char *const types[]={"SINE","PULSE","SAW","TRIANGLE","NOISE","FM","SAMPLE"};
static const char *const fx[]={"---","ARP","PIT","VOL","RTR","CUT","BPM","GAT"};
static const char *const names[]={"TYPE","GAIN %","PAN","ATTACK MS","DECAY MS","SUSTAIN %",
    "RELEASE MS","CUTOFF HZ","RESONANCE","PULSE WIDTH","FM RATIO","FM INDEX","SAMPLE SLOT"};

static void color(SDL_Renderer *r, int c) {
    SDL_SetRenderDrawColor(r,c>>16,c>>8,c,255);
}
static void rect(SDL_Renderer *r, int x, int y, int w, int h, int c) {
    color(r,c);
    SDL_RenderFillRect(r,&(SDL_Rect){x,y,w,h});
}
static void text(SDL_Renderer *r, int x, int y, int scale, int c, const char *fmt, ...) {
    va_list ap;
    va_start(ap,fmt);
    char buf[96];
    vsnprintf(buf,sizeof buf,fmt,ap);
    va_end(ap);
    color(r,c);
    SDL_Rect pixels[512];
    int n=0;
    for (int i=0; buf[i] && x+scale*5<1024; i++,x+=6*scale) {
        int ch=toupper((unsigned char)buf[i]);
        if (ch>=128) ch='?';
        for (int row=0; row<7; row++) for (int col=0; col<5; col++) {
            if (!(glyph[ch][row] & (16>>col))) continue;
            pixels[n++]=(SDL_Rect){x+scale*col,y+scale*row,scale,scale};
            if (n==512) { SDL_RenderFillRects(r,pixels,n); n=0; }
        }
    }
    if (n) SDL_RenderFillRects(r,pixels,n);
}

void draw_text(SDL_Renderer *r, int x, int y, int scale, int rgb, const char *s) {
    text(r,x,y,scale,rgb,"%s",s);
}

static void cell(SDL_Renderer *r, int x, int y, int w, bool active, const char *s) {
    if (active) rect(r,x-10,y-4,w,28,MINT);
    text(r,x,y,3,active ? BG : TEXT,"%s",s);
}
static void link_cell(SDL_Renderer *r, int x, int y, bool active, int v) {
    char label[16]="--";
    if (v>=0) snprintf(label,sizeof label,"%02X",v);
    cell(r,x,y,58,active,label);
}
static void note_name(char *s, size_t len, int n) {
    const char *notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    if (n==EMPTY || n==OFF) snprintf(s,len,"%s",n==OFF ? "OFF" : "---");
    else snprintf(s,len,"%s%d",notes[n%12],n/12-1);
}

static const char *file_label(int file, char *buf, size_t size) {
    if (file==0) return "DEMO";
    if (file==17) return "NEW";
    snprintf(buf,size,"%02d",file);
    return buf;
}

static void grid(const UI *u, SDL_Renderer *r, unsigned pos) {
    int screen=u->screen, cursor=u->cursor[screen];
    int chain=selected_chain(u), phrase=selected_phrase(u);
    char s[32];
    if (screen==SONG) {
        text(r,38,95,2,MUTED,"FILE");
        cell(r,120,92,100,cursor==0,file_label(u->file,s,sizeof s));
        text(r,300,95,2,MUTED,"BPM");
        snprintf(s,sizeof s,"%d",u->song.bpm);
        cell(r,390,92,88,cursor==1,s);
        text(r,38,145,2,GOLD,"MIX");
        for (int t=0; t<TRACKS; t++) {
            int x=160+t*124;
            const char *short_name[]={"PHR","TMB","BFL"};
            text(r,x,120,2,MUTED,"%d %s",t+1,short_name[u->song.source[t].param[SOURCE_TYPE]]);
            snprintf(s,sizeof s,"%03d",u->song.volume[t]);
            cell(r,x,141,80,cursor==2 && u->track==t,s);
        }
    } else if (screen==CHAIN) {
        text(r,40,105,3,MINT,"CHAIN %02X",chain);
        text(r,160,145,2,MUTED,"PHRASE");
    } else if (screen==PHRASE) {
        text(r,40,105,3,MINT,"PHRASE %02X    LANE %d/6",phrase,u->lane+1);
        for (int k=0; k<VOICES; k++) {
            bool used=false;
            for (int i=0; i<STEPS; i++)
                if (u->song.phrase[phrase][i][k].field[NOTE]!=EMPTY) used=true;
            rect(r,489+25*k,107,17,16,k==u->lane ? MINT : used ? GOLD : LINE);
        }
        text(r,132,145,2,MUTED,"NOTE     INST     VOL      FX       VALUE");
    } else {
        text(r,40,105,3,MINT,"INSTRUMENT %02X",selected_instrument(u));
    }
    int first=screen==SONG && cursor>=3 ? (cursor-3)/STEPS*STEPS : 0;
    for (int i=first; i<first+(screen==PATCH ? PARAMS : STEPS); i++) {
        int y=176+31*(i-first);
        bool selected=cursor==i+(screen==SONG ? 3 : 0);
        if (i%4==0 || selected) rect(r,26,y-5,614,30,selected ? LINE : PANEL);
        int play=screen==SONG ? (pos>>8)&255 : screen==CHAIN ? (pos>>4)&15 : pos&15;
        if (u->playing && screen!=PATCH && play==i) text(r,34,y,3,GOLD,">");
        text(r,64,y+3,2,i%4==0 ? GOLD : MUTED,"%02X",i);
        if (screen==SONG)
            for (int t=0; t<TRACKS; t++)
                link_cell(r,160+t*124,y,selected && t==u->track,u->song.order[i][t]);
        else if (screen==CHAIN) link_cell(r,160,y,selected,u->song.chain[chain][i]);
        else if (screen==PHRASE) {
            const int *v=u->song.phrase[phrase][i][u->lane].field;
            for (int j=0; j<FIELDS; j++) {
                if (j==NOTE) note_name(s,sizeof s,v[j]);
                else if (j==FX) snprintf(s,sizeof s,"%s",fx[v[j]]);
                else snprintf(s,sizeof s,j==INSTRUMENT || (j==VALUE && v[FX]!=TEMPO)
                              ? "%02X" : "%03d",v[j]);
                cell(r,132+108*j,y,92,selected && u->column==j,s);
            }
        } else {
            int v=u->song.instrument[selected_instrument(u)].param[i];
            text(r,130,y,3,TEXT,"%s",names[i]);
            if (i==TYPE) snprintf(s,sizeof s,"%s",types[v]);
            else snprintf(s,sizeof s,i==SLOT ? "%02X" : "%d",v);
            cell(r,448,y,170,selected,s);
        }
    }
}

static void dot(SDL_Renderer *r, int x, int y, int radius, int c) {
    color(r,c);
    for (int i=-radius; i<=radius; i++) {
        int dx=sqrt(radius*radius-i*i);
        SDL_RenderDrawLine(r,x-dx,y+i,x+dx,y+i);
    }
}

static void polygon(SDL_Renderer *r, const Scene *s) {
    const double tau=6.283185307179586;
    int n=s->sides;
    for (int i=0; i<n; i++) {
        double a=s->angle+tau*i/n, b=a+tau/n, f=s->flash[i];
        int w=2+5*f;
        int wall=((int)(93+162*f)<<16) | ((int)(134+67*f)<<8) | (int)(178-72*f);
        color(r,wall);
        int x=264+208*sin(a), y=362-208*cos(a), x2=264+208*sin(b), y2=362-208*cos(b);
        bool steep=abs(y2-y)>abs(x2-x);
        for (int j=-w; j<=w; j++) {
            int dx=steep ? j : 0, dy=steep ? 0 : j;
            SDL_RenderDrawLine(r,x+dx,y+dy,x2+dx,y2+dy);
        }
        dot(r,x,y,w,wall);
    }
    for (int i=0; i<s->count; i++) {
        int x=264+s->x[i]*208/300, y=362+s->y[i]*208/300;
        dot(r,x,y,10,i%2 ? 0x86beff : MINT);
        dot(r,x-3,y-3,3,TEXT);
    }
}

static void orbits(const UI *u, SDL_Renderer *r) {
    int t=u->track, n=u->count[t];
    double a=u->live.frame*0.15/RATE, c=cos(a), s=sin(a);
    SDL_RenderSetClipRect(r,&(SDL_Rect){30,140,472,438});
    for (int b=0; b<=u->live.scene[t].twin; b++) {
        int x=0, y=0;
        for (int i=0; i<n; i++) {
            Lorenz l=u->trail[t][b][(u->head[t]+TRAIL-n+i)%TRAIL];
            int nx=264+(l.x*c-l.y*s)*8, ny=570-l.z*7.3;
            int f=45+155*i/n;
            color(r,b ? ((55+f)<<16 | (50+f/2)<<8 | (60+f/5)) :
                        ((25+f/3)<<16 | (55+f)<<8 | (40+f*3/4)));
            if (i) {
                SDL_RenderDrawLine(r,x,y,nx,ny);
                SDL_RenderDrawLine(r,x+1,y,nx+1,ny);
            }
            x=nx; y=ny;
        }
        if (n) { dot(r,x,y,7,b ? GOLD : MINT); dot(r,x,y,3,TEXT); }
    }
    SDL_RenderSetClipRect(r,NULL);
}

static void source(const UI *u, SDL_Renderer *r) {
    const char *labels[]={"SOURCE","INSTRUMENT","PHRASE LOCK","SIDES","SPIN RAD/S","GRAVITY",
        "BALLS","THRESHOLD","VELOCITY %","SPREAD OCT","TIMING","CHAOS","SPEED","NOTE RATE",
        "OCTAVES","DENSITY %","WING BASS","TWIN"};
    const char *global[]={"SONG ROOT","SONG SCALE","SONG SEED","REC STEPS"};
    const char *scales[]={"CHROMATIC","MAJOR","MINOR","DORIAN","PHRYGIAN","LYDIAN",
                          "MAJ PENT","MIN PENT","HIRAJOSHI","WHOLE TONE"};
    const char *kind[]={"PHRASES","TUMBLER","BUTTERFLY"};
    const char *timing[]={"FREE","1/16","1/32"}, *rate[]={"1/4","1/8","1/16"};
    const int *p=u->song.source[u->track].param;
    int type=p[SOURCE_TYPE], height=type==TUMBLER ? 15 : type==BUTTERFLY ? 14 : 7;
    const Scene *s=&u->live.scene[u->track];
    rect(r,26,86,480,570,PANEL);
    text(r,52,106,3,MINT,"T%d  %s",u->track+1,kind[type]);
    text(r,380,110,2,GOLD,"%d BPM",u->playing ? (int)(u->live.position>>16) : u->song.bpm);
    if (!type) {
        text(r,63,315,3,TEXT,"PLAYS SONG LINKS");
        text(r,63,364,2,MUTED,"SELECT + RIGHT TO SONG");
    } else if (s->type!=type || (!s->sides && type==TUMBLER) || (type==BUTTERFLY && !u->count[u->track]))
        text(r,63,347,3,MUTED,"START TO PLAY");
    else if (type==TUMBLER) polygon(r,s);
    else orbits(u,r);
    text(r,52,592,2,TEXT,"LEFT / RIGHT   CHANGE TRACK");
    if (u->recording) text(r,52,623,2,GOLD,"REC T%d   %d / %d STEPS",u->rec_track+1,u->live.recorded,u->length);
    else text(r,52,623,2,GOLD,"SELECT + DOWN   RECORD");
    for (int i=0; i<height; i++) {
        int y=100+37*i, field=source_field(u,i);
        int v=field>=0 ? p[field] : 0;
        char buf[32];
        if (i==3) note_name(buf,sizeof buf,u->song.root);
        else if (i==4) snprintf(buf,sizeof buf,"%s",scales[u->song.scale]);
        else if (i==5 || i==6) snprintf(buf,sizeof buf,"%d",i==5 ? u->song.seed : u->length);
        else if (field==SOURCE_TYPE) snprintf(buf,sizeof buf,"%s",kind[v]);
        else if (field==PATCH_ID) snprintf(buf,sizeof buf,"%02X %s",v,types[u->song.instrument[v].param[TYPE]]);
        else if (field==LOCK || field==BASS || field==TWIN) snprintf(buf,sizeof buf,"%s",v ? "ON" : "OFF");
        else if (field==TIMING) snprintf(buf,sizeof buf,"%s",timing[v]);
        else if (field==DIVISION) snprintf(buf,sizeof buf,"%s",rate[v]);
        else if (field==SPIN || field==SPEED) snprintf(buf,sizeof buf,"%.1f",v*0.1);
        else snprintf(buf,sizeof buf,"%d",v);
        text(r,538,y+3,2,i==u->cursor[SOURCE] ? MINT : MUTED,"%s",field<0 ? global[i-3] : labels[field]);
        cell(r,763,y,235,i==u->cursor[SOURCE],buf);
    }
}

static void matrix(const UI *u, SDL_Renderer *r) {
    const char *dest[]={"CUTOFF","RESONANCE","GAIN","PAN","PITCH","FM INDEX","WIDTH",
                        "SPIN","GRAVITY","CHAOS","SPEED","DLY SEND","ROOM SEND","DLY TIME",
                        "FEEDBACK","DLY TONE","DELAY OUT","DECAY","ROOM OUT","FILTER"};
    const char *shape[]={"SINE","TRIANGLE","SAW","SQUARE","S/H"};
    int row=u->cursor[MATRIX], col=u->mod_column;
    char buf[32];
    text(r,42,103,2,MUTED,"SLOT   SOURCE            TRACK     DESTINATION       AMOUNT       SIGNAL");
    for (int i=0; i<MODS; i++) {
        int y=143+i*43;
        const int *m=u->song.mod[i];
        int src=m[FROM], axis=src-LFOS;
        if (row==i || !(i%2)) rect(r,26,y-8,972,37,row==i ? LINE : PANEL);
        text(r,50,y,3,m[AMOUNT] ? GOLD : MUTED,"%d",i+1);
        if (src<LFOS) snprintf(buf,sizeof buf,"LFO %d",src+1);
        else snprintf(buf,sizeof buf,"T%d %s%c",axis/6+1,axis%6>=3 ? "TWIN " : "","XYZ"[axis%3]);
        cell(r,126,y,190,row==i && col==FROM,buf);
        if (m[DEST]>=MOD_TIME) snprintf(buf,sizeof buf,"BUS");
        else snprintf(buf,sizeof buf,"T%d",m[TARGET]+1);
        cell(r,342,y,72,row==i && col==TARGET,buf);
        cell(r,461,y,195,row==i && col==DEST,dest[m[DEST]]);
        snprintf(buf,sizeof buf,"%+d",m[AMOUNT]);
        cell(r,680,y,102,row==i && col==AMOUNT,buf);
        rect(r,823,y+8,146,4,LINE);
        rect(r,895,y,2,20,MUTED);
        int offset=u->live.input[src]*70;
        rect(r,896+(offset<0 ? offset : 0),y+5,abs(offset),10,m[AMOUNT] ? MINT : MUTED);
    }
    text(r,42,518,2,MUTED,"LFO    SHAPE             FREE HZ         SYNC IN STEPS");
    for (int i=0; i<LFOS; i++) {
        const int *p=u->song.lfo[i];
        int y=561+47*i;
        text(r,50,y,3,GOLD,"%d",i+1);
        cell(r,126,y,190,row==i+MODS && col==SHAPE,shape[p[SHAPE]]);
        snprintf(buf,sizeof buf,"%.2f",p[HZ100]*0.01);
        cell(r,342,y,140,row==i+MODS && col==HZ100,buf);
        if (p[SYNC_STEPS]) snprintf(buf,sizeof buf,"%d",p[SYNC_STEPS]);
        else snprintf(buf,sizeof buf,"FREE");
        cell(r,535,y,118,row==i+MODS && col==SYNC_STEPS,buf);
    }
    text(r,710,562,2,MUTED,"ZERO AMOUNT MUTES");
    text(r,710,610,2,MUTED,"ZERO SYNC USES HZ");
}

static void performance(const UI *u, SDL_Renderer *r, int x, int y) {
    Performance p=u->live.fx;
    if (!u->playing) p=(Performance){.mute=u->mute,.solo=u->solo};
    const char *div[]={"----","1/4","1/8","1/16","1/32"};
    text(r,x,y,4,p.repeat ? GOLD : MUTED,"REPEAT %s",div[p.repeat]);
    text(r,x,y+50,4,p.flags&TAPE_STOP ? GOLD : MUTED,"STOP");
    text(r,x+125,y+50,4,p.flags&CRUSH ? GOLD : MUTED,"CRUSH");
    text(r,x+278,y+50,4,p.flags&THROW ? GOLD : MUTED,"THROW");
    text(r,x,y+103,3,p.sweep ? GOLD : MUTED,"LP");
    rect(r,x+55,y+110,280,5,LINE);
    rect(r,x+191+p.sweep*13/10,y+103,9,20,p.sweep ? GOLD : MINT);
    text(r,x+355,y+103,3,p.sweep ? GOLD : MUTED,"HP");
    for (int t=0; t<TRACKS; t++) {
        int bit=1<<t;
        text(r,x+t*104,y+155,3,u->track==t ? MINT : TEXT,"T%d",t+1);
        text(r,x+t*104,y+191,3,(p.mute|p.solo)&bit ? GOLD : MUTED,
             "%s",p.mute&bit ? "MUTE" : p.solo&bit ? "SOLO" : "----");
    }
}

static void bus_page(const UI *u, SDL_Renderer *r) {
    const char *labels[]={"SYNC","FEEDBACK","TONE","DELAY OUT","DECAY","ROOM OUT","FILTER",
                          "TO DELAY","TO ROOM","TAPE BARS"};
    const char *div[]={"1/8","1/8 DOT","1/4"};
    rect(r,26,86,468,574,PANEL);
    text(r,52,110,3,MINT,"MASTER FX");
    text(r,323,114,2,GOLD,"%d BPM",u->playing ? (int)(u->live.position>>16) : u->song.bpm);
    for (int i=0; i<BUS_ROWS; i++) {
        int y=162+42*i+(i>=SEND_DELAY ? 60 : 0);
        int v=i<BUS_FIELDS ? u->song.bus[i] : i==TAPE_LENGTH ? u->bars : u->song.send[u->track][i-SEND_DELAY];
        char buf[32];
        if (i==DELAY_TIME) snprintf(buf,sizeof buf,"%s",div[v]);
        else if (i==FILTER && v) snprintf(buf,sizeof buf,"%s %d",v<0 ? "LP" : "HP",abs(v));
        else snprintf(buf,sizeof buf,"%d",v);
        if (i==SEND_DELAY) text(r,52,y-56,3,MINT,"T%d   LEFT / RIGHT",u->track+1);
        text(r,52,y,3,TEXT,"%s",labels[i]);
        cell(r,310,y,160,u->cursor[BUS]==i,buf);
    }
    rect(r,512,86,486,327,PANEL);
    text(r,546,111,3,u->layer ? GOLD : MINT,"%s",u->layer ? "LIVE" : "HOLD X / C TO PERFORM");
    performance(u,r,546,166);
    text(r,538,442,2,TEXT,"D-PAD REPEAT   A STOP   B CRUSH");
    text(r,538,473,2,TEXT,"Y THROW   STICK FILTER   START MUTE");
    text(r,538,504,2,TEXT,"SELECT SOLO   RELEASE X TO EDIT");
    if (u->writing) text(r,538,553,3,GOLD,"REC FX  START TO END");
    else text(r,538,553,2,MINT,"SELECT + DOWN  REDO FX  %d MOVES",u->song.automation.count);
    if (u->capture) text(r,538,590,3,GOLD,"TAPE %5.1F SEC",u->live.captured/(double)RATE);
    else text(r,538,590,2,MINT,"SELECT + UP    CAPTURE NEXT BAR");
    if (u->last_patch>=0) text(r,538,627,2,GOLD,"PATCH %02X / %02X.WAV   SELECT + X PLAY",u->last_patch,u->last_slot);
    else text(r,538,627,2,MUTED,"SELECT + RIGHT   EXPORT");
}

static void export_page(const UI *u, SDL_Renderer *r) {
    const char *labels[]={"LENGTH","BARS","TIME","BITS","RATE HZ","STEMS","BPM MIN","BPM MAX"};
    const char *modes[]={"SONG","BARS","SECONDS","SCORE"};
    const int *v=u->song.output;
    int mode=v[LENGTH_MODE];
    rect(r,26,86,468,574,PANEL);
    text(r,52,112,3,MINT,"WAV EXPORT");
    for (int i=0; i<EXPORT_FIELDS; i++) {
        int y=170+54*i, a=v[i];
        char buf[32];
        if (i==LENGTH_MODE) snprintf(buf,sizeof buf,"%s",modes[a]);
        else if (i==CENTISECONDS) snprintf(buf,sizeof buf,"%dM%02d.%02dS",a/6000,a/100%60,a%100);
        else if (i==STEMS) snprintf(buf,sizeof buf,"%s",a ? "ON" : "OFF");
        else snprintf(buf,sizeof buf,"%d",i==BIT_DEPTH ? a ? 24 : 16 : i==SAMPLE_RATE ? a ? 44100 : RATE : a);
        bool dim=(i>=BPM_MIN && mode!=SCORE) || (i==BARS && mode!=BY_BARS) || (i==CENTISECONDS && mode<BY_TIME);
        text(r,52,y,3,dim ? MUTED : TEXT,"%s",labels[i]);
        cell(r,260,y,215,u->cursor[EXPORT]==i,buf);
    }
    text(r,52,617,2,MUTED,"TIME  LEFT / RIGHT FOR MINUTES");
    Plan p;
    if (!export_plan(&u->song,0,&p)) { text(r,543,126,3,GOLD,"TOO LONG FOR WAV"); return; }
    text(r,542,111,3,MINT,"RENDER PLAN");
    text(r,542,169,4,TEXT,"%.3F S",p.frames/(double)p.rate);
    text(r,542,224,3,MUTED,"%u FRAMES",p.frames);
    if (p.bars) text(r,542,277,3,TEXT,"%d BARS",p.bars);
    if (p.score) {
        text(r,542,330,3,GOLD,"%d BPM",p.bpm);
        text(r,542,383,3,GOLD,"%.3F S TAIL",p.frames/(double)p.rate-p.music/(double)RATE);
    }
    text(r,542,447,2,MUTED,"%s",p.stems ? "MASTER + 4 DRY TRACKS" : "STEREO MASTER");
    int n=atomic_load(&u->job.progress);
    if (u->job.pending) {
        text(r,542,512,3,GOLD,"RENDERING %d%%",n);
        text(r,542,617,2,TEXT,"%s",u->job.path);
    } else {
        text(r,542,512,3,MINT,"START TO EXPORT");
        text(r,542,617,2,TEXT,"SELECT + LEFT  MASTER FX");
    }
    rect(r,542,565,420,16,LINE);
    if (n>0) rect(r,542,565,n*420/100,16,MINT);
}

static void help(SDL_Renderer *r, bool second) {
    static const char *const live[]={
        "SONG SELECT+DOWN    MASTER FX",
        "FX SELECT+RIGHT     EXPORT",
        "FX LEFT / RIGHT     CHANGE TRACK",
        "FX SELECT+DOWN      REPLACE FX FROM TOP",
        "FX SELECT+UP        TAPE NEXT N BARS",
        "FX SELECT+X         PREVIEW NEW SAMPLE",
        "HOLD X / C ON FX    PERFORMANCE LAYER",
        "LEFT UP RIGHT DOWN  1/4 1/8 1/16 1/32",
        "A / Z               TAPE STOP",
        "B / X               BIT + RATE CRUSH",
        "Y / H               DELAY THROW",
        "STICK X             LP LEFT / HP RIGHT",
        "START / SELECT      MUTE / SOLO TRACK",
        "RELEASE X           RETURN TO EDIT",
        "EXPORT START        WRITE WAV FILES",
        "SCORE MODE          TIME + TEMPO RANGE",
        "LEFT RIGHT   EDIT HELP     Y / H CLOSE"
    };
    static const char *const lines[]={
        "D-PAD / ARROWS      MOVE CURSOR",
        "A / Z + LEFT RIGHT  EDIT BY ONE",
        "A / Z + UP DOWN     LARGE CHANGE",
        "B / X               RESET CELL OR ADD OFF",
        "X / C               HOLD TO PREVIEW",
        "SELECT / SPACE      + LEFT RIGHT FOR PAGE",
        "START / ENTER       PLAY FROM ROW OR STOP",
        "A + START           LOOP SELECTED PHRASE",
        "SONG FILE           01-16 / DEMO / NEW",
        "SELECT + Y          SAVE TO FILE SLOT",
        "SELECT + B          LOAD OR START NEW",
        "MENU / ESC          HOLD 1 SECOND TO EXIT",
        "SONG SELECT + LEFT  SOURCE THEN MODS",
        "SOURCE LEFT RIGHT   CHANGE TRACK",
        "SOURCE SELECT+DOWN  RECORD NEXT N STEPS",
        "PHRASE SELECT+U/D   CHANGE NOTE LANE",
        "LEFT RIGHT   FX HELP       Y / H CLOSE"
    };
    rect(r,0,63,1024,655,BG);
    rect(r,64,65,896,640,MINT);
    rect(r,68,69,888,632,BG);
    text(r,112,104,4,MINT,"%s",second ? "PERFORMANCE" : "CONTROLS");
    for (int i=0; i<17; i++) text(r,112,161+31*i,3,TEXT,"%s",second ? live[i] : lines[i]);
}

static void sidebar(const UI *u, SDL_Renderer *r, unsigned pos) {
    grid(u,r,pos);
    rect(r,660,86,338,579,PANEL);
    text(r,685,110,3,MINT,"%s",u->playing ? (u->looping ? "LOOP" : "PLAY") : "STOP");
    text(r,845,115,2,TEXT,"%d BPM",u->playing ? (int)(pos>>16) : u->song.bpm);
    text(r,685,158,2,MUTED,"ROW    CHAIN    STEP");
    text(r,685,190,3,GOLD,"%02X   %02X    %02X",(pos>>8)&255,(pos>>4)&15,pos&15);
    text(r,685,253,2,MUTED,"TRACK %d    INST %02X",u->track+1,selected_instrument(u));
    const int *p=u->song.instrument[selected_instrument(u)].param;
    text(r,685,286,3,TEXT,"%s",types[p[TYPE]]);
    if (p[TYPE]==SAMPLE) text(r,685,322,2,GOLD,"%02X.WAV %s",p[SLOT],
                              u->bank->slot[p[SLOT]].pcm ? "READY" : "MISSING");
    if (u->screen==PHRASE) {
        text(r,685,370,2,MUTED,"ARP XY    PIT / VOL +/-");
        text(r,685,402,2,MUTED,"RTR 1-5   CUT 0-5");
        text(r,685,434,2,MUTED,"BPM 40-300   GAT TICKS");
    } else {
        text(r,685,370,2,TEXT,"SELECT + Y   SAVE");
        text(r,685,402,2,TEXT,"SELECT + B   LOAD");
        char label[16];
        text(r,685,434,2,GOLD,"FILE %s",file_label(u->file,label,sizeof label));
    }
    if (u->screen==PHRASE) text(r,685,468,2,GOLD,"SELECT + U/D   LANE");
    else if (u->screen==SONG) text(r,685,468,2,GOLD,"SELECT + DOWN   FX");
    else text(r,685,468,2,GOLD,"SELECT + UP   SOURCE");
    text(r,685,507,2,MUTED,"A + D-PAD     EDIT");
    text(r,685,540,2,MUTED,"SELECT + L/R  PAGE");
    text(r,685,573,2,MUTED,"X   PREVIEW   B   RESET");
    text(r,685,613,2,MINT,"Y / H   CONTROLS");
}

void ui_draw(const UI *u, SDL_Renderer *r, unsigned pos) {
    const char *tabs[]={"SONG","CHAIN","PHRASE","PATCH","MODS","SOURCE","FX","EXPORT"};
    color(r,BG);
    SDL_RenderClear(r);
    text(r,30,26,4,TEXT,"BRICKSYNTH");
    for (int i=0; i<SCREENS; i++) {
        int x=293+i*90;
        text(r,x,34,2,u->screen==i ? MINT : MUTED,"%s",tabs[i]);
        if (u->screen==i) rect(r,x,60,74,4,MINT);
    }
    if (u->screen==MATRIX) matrix(u,r);
    else if (u->screen==SOURCE) source(u,r);
    else if (u->screen==BUS) bus_page(u,r);
    else if (u->screen==EXPORT) export_page(u,r);
    else sidebar(u,r,pos);

    if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until))
        text(r,32,681,3,GOLD,"%.53s",u->message);
    else if (u->screen==BUS) text(r,32,681,2,TEXT,"START PLAY / STOP    SELECT + LEFT SONG    SELECT + RIGHT EXPORT");
    else if (u->screen==EXPORT) text(r,32,681,2,TEXT,"A + ARROWS EDIT     SCORE LOCKS TEMPO AND FADES THE TAIL");
    else if (u->playing && (u->live.fx.flags || u->live.fx.repeat || u->live.fx.sweep || u->live.fx.mute || u->live.fx.solo))
        text(r,32,677,4,GOLD,"FX %s%s%s%s%s%s",u->live.fx.repeat ? "REPEAT " : "",
             u->live.fx.flags&TAPE_STOP ? "STOP " : "",u->live.fx.flags&CRUSH ? "CRUSH " : "",
             u->live.fx.flags&THROW ? "THROW " : "",u->live.fx.sweep ? "FILTER " : "",
             (u->live.fx.mute || u->live.fx.solo) ? "MIX" : "");
    else text(r,32,681,2,TEXT,"START / ENTER   PLAY-STOP       A + START   PHRASE LOOP");
    if (u->help) help(r,u->help_fx);
    text(r,32,730,2,u->unmapped ? GOLD : MUTED,"BUTTON #%d %s   HAT %d",u->button,
         u->unmapped ? "UNMAPPED" : "",u->hat);
    text(r,666,730,2,MUTED,"HOLD MENU / ESC TO EXIT");
    SDL_RenderPresent(r);
}
