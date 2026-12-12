// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include "font.h"
#include <ctype.h>
#include <stdarg.h>
#include <stdio.h>

enum { BG=0x101622, PANEL=0x1b2638, LINE=0x26354c, TEXT=0xe1eaf5,
       MUTED=0x95adc7, MINT=0x62ebc1, GOLD=0xffc96a };
static const char *const types[]={"SINE","PULSE","SAW","TRIANGLE","NOISE","FM","SAMPLE"};
static const char *const fx[]={"---","ARP","PIT","VOL","RTR","CUT","BPM"};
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
            text(r,x,120,2,MUTED,"TR %d",t+1);
            snprintf(s,sizeof s,"%03d",u->song.volume[t]);
            cell(r,x,141,80,cursor==2 && u->track==t,s);
        }
    } else if (screen==CHAIN) {
        text(r,40,105,3,MINT,"CHAIN %02X",chain);
        text(r,160,145,2,MUTED,"PHRASE");
    } else if (screen==PHRASE) {
        text(r,40,105,3,MINT,"PHRASE %02X",phrase);
        text(r,132,145,2,MUTED,"NOTE     INST     VOL      FX       VALUE");
    } else {
        text(r,40,105,3,MINT,"INSTRUMENT %02X",selected_instrument(u));
    }
    for (int i=0; i<(screen==PATCH ? PARAMS : STEPS); i++) {
        int y=176+31*i;
        bool selected=cursor==i+(screen==SONG ? 3 : 0);
        if (i%4==0 || selected) rect(r,26,y-5,614,30,selected ? LINE : PANEL);
        int play=screen==SONG ? (pos>>8)&15 : screen==CHAIN ? (pos>>4)&15 : pos&15;
        if (u->playing && screen!=PATCH && play==i) text(r,34,y,3,GOLD,">");
        text(r,64,y+3,2,i%4==0 ? GOLD : MUTED,"%02X",i);
        if (screen==SONG)
            for (int t=0; t<TRACKS; t++)
                link_cell(r,160+t*124,y,selected && t==u->track,u->song.order[i][t]);
        else if (screen==CHAIN) link_cell(r,160,y,selected,u->song.chain[chain][i]);
        else if (screen==PHRASE) {
            const int *v=u->song.phrase[phrase][i].field;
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

static void help(SDL_Renderer *r) {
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
        "Y / H               CLOSE HELP"
    };
    rect(r,64,60,896,640,MINT);
    rect(r,68,64,888,632,BG);
    text(r,112,104,4,MINT,"CONTROLS");
    for (int i=0; i<13; i++) text(r,112,166+39*i,3,TEXT,"%s",lines[i]);
}

void ui_draw(const UI *u, SDL_Renderer *r, unsigned pos) {
    const char *tabs[]={"SONG","CHAIN","PHRASE","INSTRUMENT"};
    color(r,BG);
    SDL_RenderClear(r);
    text(r,30,26,4,TEXT,"BRICKSYNTH");
    for (int i=0; i<SCREENS; i++) {
        int x=300+i*173;
        text(r,x,34,2,u->screen==i ? MINT : MUTED,"%s",tabs[i]);
        if (u->screen==i) rect(r,x,60,136,4,MINT);
    }
    grid(u,r,pos);
    rect(r,660,86,338,579,PANEL);
    text(r,685,110,3,MINT,"%s",u->playing ? (u->looping ? "LOOP" : "PLAY") : "STOP");
    text(r,845,115,2,TEXT,"%d BPM",u->playing ? (int)(pos>>12) : u->song.bpm);
    text(r,685,158,2,MUTED,"ROW    CHAIN    STEP");
    text(r,685,190,3,GOLD,"%02X   %02X    %02X",(pos>>8)&15,(pos>>4)&15,pos&15);
    text(r,685,253,2,MUTED,"TRACK %d    INST %02X",u->track+1,selected_instrument(u));
    const int *p=u->song.instrument[selected_instrument(u)].param;
    text(r,685,286,3,TEXT,"%s",types[p[TYPE]]);
    if (p[TYPE]==SAMPLE) text(r,685,322,2,GOLD,"%02X.WAV %s",p[SLOT],
                              u->bank->slot[p[SLOT]].pcm ? "READY" : "MISSING");
    if (u->screen==PHRASE) {
        text(r,685,370,2,MUTED,"ARP XY    PIT / VOL +/-");
        text(r,685,402,2,MUTED,"RTR 1-5   CUT 0-5");
        text(r,685,434,2,MUTED,"BPM 40-300 DECIMAL");
    } else {
        text(r,685,370,2,TEXT,"SELECT + Y   SAVE");
        text(r,685,402,2,TEXT,"SELECT + B   LOAD");
        char label[16];
        text(r,685,434,2,GOLD,"FILE %s",file_label(u->file,label,sizeof label));
    }
    text(r,685,507,2,MUTED,"A + D-PAD     EDIT");
    text(r,685,540,2,MUTED,"SELECT + L/R  PAGE");
    text(r,685,573,2,MUTED,"X   PREVIEW   B   RESET");
    text(r,685,613,2,MINT,"Y / H   CONTROLS");
    if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until))
        text(r,32,681,3,GOLD,"%.53s",u->message);
    else text(r,32,681,2,TEXT,"START / ENTER   PLAY-STOP       A + START   PHRASE LOOP");
    if (u->help) help(r);
    text(r,32,730,2,u->unmapped ? GOLD : MUTED,"BUTTON #%d %s   HAT %d",u->button,
         u->unmapped ? "UNMAPPED" : "",u->hat);
    text(r,666,730,2,MUTED,"HOLD MENU / ESC TO EXIT");
    SDL_RenderPresent(r);
}
