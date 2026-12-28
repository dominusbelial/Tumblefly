// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include "../platform/codec_drc.h"
#include "../engine/presets.h"
#include "font.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

// Mint marks the cursor and selections, including muted tracks and
// destructive rows. Gold is reserved for warnings and live state (REC,
// STEER, playheads). Blue is secondary text. Track and group colours
// identify content only, never the cursor.
enum { BLUE=0x91bcff, BG=0x101622, PANEL=0x1b2638, LINE=0x26354c, TEXT=0xe1eaf5,
       DIM=0x69778b, MUTED=0x95adc7, MINT=0x62ebc1, GOLD=0xffc96a };

static const char *const arpeg_inputs[]={"KEYS / MIDI","HARMONY","TOOL"};
static const char *const arpeg_modes[]={"OFF","UP","DOWN","UP-DOWN","DOWN-UP","RANDOM","AS PLAYED","CHORD"};
const char *const arpeg_rates[ARPEG_RATES]={"1/4","1/4T","1/8","1/8T","1/16","1/16T","1/32","1/32T"};
static const char *const fx[]={"---","ARP","PIT","VOL","RTR","CUT","BPM","GAT"};
static const char *const names[]={"ENGINE","GAIN %","PAN","ATTACK MS","DECAY MS","SUSTAIN %",
    "RELEASE MS","CUTOFF HZ","RESONANCE","PULSE WIDTH","FM RATIO","FM INDEX","SAMPLE SLOT",
    "ROOT NOTE","KEY TRACK %","LOOP","LOOP START","LOOP END","ZONES",
    "ZONE 2 FROM","ZONE 2 SLOT","ZONE 2 ROOT","ZONE 3 FROM","ZONE 3 SLOT","ZONE 3 ROOT",
    "ZONE 4 FROM","ZONE 4 SLOT","ZONE 4 ROOT","DAMPING","BRIGHTNESS","PICK POSITION","STRETCH",
    "MODEL","PITCH SWEEP","CLICK","DRIVE","BODY","LENGTH","POSITION",
    "SAWS","DETUNE","MIX","STEREO SPREAD","HARMONIC 1","HARMONIC 2","HARMONIC 3",
    "HARMONIC 4","HARMONIC 6","KEY CLICK","ROTARY","MATERIAL","HARDNESS","RING",
    "GRAIN MS","DENSITY","POSITION","SPRAY","SEMITONES",
    "FILTER","SPREAD","CHORUS","BITE","VOWEL","BREATH","SIZE","BREATH","OVERBLOW",
    "TENSION","DAMPING","STRIKE","SUB","GLIDE MS","DRIVE","PITCH DROP","WAVE","DUTY","CRUSH","TRIM"};
_Static_assert(sizeof names/sizeof *names==PARAMS,"Label every patch field");

static void patch_value(char *s, size_t n, int field, int value) {
    static const char *const wave[]={"Pulse","Triangle","Noise"};
    static const char *const duty[]={"12.5%","25%","50%","75%"};
    if (field==FILTER_TYPE) snprintf(s,n,"%s",filter_name[value]);
    else if (field==TRIM) snprintf(s,n,"%+d DB",value);
    else if (field==CHIP_WAVE) snprintf(s,n,"%s",wave[value]);
    else if (field==CHIP_DUTY) snprintf(s,n,"%s",duty[value]);
    else if (field==VOWEL) {
        int i=value/25;
        if (value%25) snprintf(s,n,"%c-%c %d%%","AEIOU"[i],"AEIOU"[i+1],4*(value%25));
        else snprintf(s,n,"%c","AEIOU"[i]);
    } else snprintf(s,n,"%d",value);
}
static const char *const drums[]={"Kick","Snare","Hat shut","Hat open","Tom","Clap","Rim","Cowbell",
    "Crash","Ride bow","Ride bell","China","Splash","Stack"};
static const char *const material[]={"Marimba","Vibes","Glass","Bell"};

static void color(SDL_Renderer *r, int c) {
    SDL_SetRenderDrawColor(r,c>>16,c>>8,c,255);
}
static void rect(SDL_Renderer *r, int x, int y, int w, int h, int c) {
#ifdef UI_BOUNDS
    if (c!=0x080e19) ui_check_rect(r,y,h);
#endif
    color(r,c);
    SDL_RenderFillRect(r,&(SDL_Rect){x,y,w,h});
}
// Accelerated renderers tint one white atlas. Software SDL is faster
// batching opaque glyph pixels than scaling and blending each character.
static SDL_Texture *font_atlas(SDL_Renderer *r) {
    static SDL_Renderer *owner;
    static SDL_Texture *atlas;
    if (owner==r) return atlas;
    owner=r;
    atlas=NULL;
    SDL_RendererInfo info;
    if (!SDL_GetRendererInfo(r,&info) && (info.flags&SDL_RENDERER_SOFTWARE)) return NULL;
    SDL_Surface *s=SDL_CreateRGBSurfaceWithFormat(0,128*6,7,32,SDL_PIXELFORMAT_ARGB8888);
    if (!s) return NULL;
    Uint32 *px=s->pixels;
    for (int ch=0; ch<128; ch++) for (int row=0; row<7; row++) for (int col=0; col<6; col++)
        px[row*(s->pitch/4)+ch*6+col]=col<5 && (glyph[ch][row] & (16>>col)) ? 0xffffffffu : 0;
    atlas=SDL_CreateTextureFromSurface(r,s);
    SDL_FreeSurface(s);
    if (atlas) SDL_SetTextureBlendMode(atlas,SDL_BLENDMODE_BLEND);
    return atlas;
}

// Each 5-pixel row contains at most three opaque runs. Compute them once
// on the UI thread so software SDL can fill fewer rectangles per glyph.
typedef struct { Uint8 col, row, width; } Run;
typedef struct { int count; Run run[7*3]; } GlyphRuns;

static const GlyphRuns *software_font(void) {
    static GlyphRuns table[128];
    static bool ready;
    if (!ready) {
        for (int ch=0; ch<128; ch++) {
            GlyphRuns *g=table+ch;
            for (int row=0; row<7; row++) for (int col=0; col<5; col++) {
                if (!(glyph[ch][row] & (16>>col))) continue;
                int start=col;
                while (col<4 && (glyph[ch][row] & (8>>col))) col++;
                g->run[g->count++]=(Run){start,row,col-start+1};
            }
        }
        ready=true;
    }
    return table;
}

static void text(SDL_Renderer *r, int x, int y, int scale, int c, const char *fmt, ...) {
    va_list ap;
    va_start(ap,fmt);
    char buf[96];
    vsnprintf(buf,sizeof buf,fmt,ap);
    va_end(ap);
#ifdef UI_BOUNDS
    if (*buf) ui_bounds(r,x,y,(6*(int)strlen(buf)-1)*scale,7*scale,buf);
#endif
    SDL_Texture *atlas=font_atlas(r);
    if (atlas) {
        SDL_SetTextureColorMod(atlas,(c>>16)&255,(c>>8)&255,c&255);
        for (int i=0; buf[i] && x+scale*5<1024; i++,x+=6*scale) {
            int ch=toupper((unsigned char)buf[i]);
            if (ch>=128) ch='?';
            if (ch==' ') continue;
            SDL_RenderCopy(r,atlas,&(SDL_Rect){ch*6,0,5,7},&(SDL_Rect){x,y,5*scale,7*scale});
        }
        return;
    }
    color(r,c);
    const GlyphRuns *font=software_font();
    SDL_Rect pixels[512];
    int n=0;
    for (int i=0; buf[i] && x+scale*5<1024; i++,x+=6*scale) {
        int ch=toupper((unsigned char)buf[i]);
        if (ch>=128) ch='?';
        const GlyphRuns *g=font+ch;
        for (int j=0; j<g->count; j++) {
            Run run=g->run[j];
            pixels[n++]=(SDL_Rect){x+scale*run.col,y+scale*run.row,scale*run.width,scale};
            if (n==512) { SDL_RenderFillRects(r,pixels,n); n=0; }
        }
    }
    if (n) SDL_RenderFillRects(r,pixels,n);
}

void draw_text(SDL_Renderer *r, int x, int y, int scale, int rgb, const char *s) {
    text(r,x,y,scale,rgb,"%s",s);
}

// Widths are logical pixels. Count the five ink columns and the
// inter-character gap, but no trailing gap. Keep the chosen font size.
enum { ALIGN_LEFT, ALIGN_CENTRE, ALIGN_RIGHT };
static void text_fit(SDL_Renderer *r, int x, int y, int width, int scale, int ink, int align, const char *label) {
    int limit=(width+scale)/(6*scale);
    if (limit<=0) return;
    char buf[96];
    if (limit>95) limit=95;
    int n=strlen(label);
    if (n>limit) {
        n=limit;
        int keep=n>3 ? n-3 : 0;
        memcpy(buf,label,keep);
        memset(buf+keep,'.',n-keep);
        buf[n]=0;
        label=buf;
    }
    int space=width-(6*n-1)*scale;
    text(r,x+(align==ALIGN_RIGHT ? space : align==ALIGN_CENTRE ? space/2 : 0),y,scale,ink,"%s",label);
}

static void scrollbar(SDL_Renderer *r, int x, int y, int h, int first, int shown, int total) {
    if (shown>=total) return;
    int thumb=h*shown/total;
    if (thumb<8) thumb=8;
    rect(r,x,y,4,h,LINE);
    rect(r,x,y+first*(h-thumb)/(total-shown),4,thumb,MINT);
}

static void cell(SDL_Renderer *r, int x, int y, int w, bool active, const char *s) {
    if (active) rect(r,x-10,y-4,w,28,MINT);
    text_fit(r,x,y,w-11,3,active ? BG : TEXT,ALIGN_LEFT,s);
}
static void grid_cell(SDL_Renderer *r, bool small, int x, int y, int width, bool active, const char *label) {
    if (!small) { cell(r,x,y,width,active,label); return; }
    if (active) rect(r,x-5,y-2,width,18,MINT);
    text_fit(r,x,y,width-8,2,active ? BG : TEXT,ALIGN_LEFT,label);
}

static void link_cell(SDL_Renderer *r, bool small, int x, int y, bool active, int v, bool enabled) {
    char label[16]="--";
    if (v>=0) snprintf(label,sizeof label,"%02X",v);
    if (!enabled && !active) text(r,x,y,small ? 2 : 3,DIM,"%s",label);
    else grid_cell(r,small,x,y,v>255 ? (small ? 52 : 70) : (small ? 42 : 58),active,label);
}
static void note_name(char *s, size_t len, int n) {
    const char *notes[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
    if ((unsigned)n>=OFF) snprintf(s,len,"%s",n==OFF ? "OFF" : "---");
    else snprintf(s,len,"%s%d",notes[n%12],n/12-1);
}

static void pitch_name(char *s, size_t len, const Song *song, int n) {
    if (degree_mode(&song->tuning) && (unsigned)n<OFF) snprintf(s,len,"%+d",n-song->root);
    else note_name(s,len,n);
}

static const char *const speed_names[]={"1X","1/4X","1/2X","3/2X","2X","4X"};

static void grid(const UI *u, SDL_Renderer *r, unsigned pos) {
    int screen=u->screen, cursor=u->cursor[screen];
    bool small=small_ui(u);
    int head=small ? 69 : 105, columns=small ? 108 : 145;
    int z=small ? 2 : 3;
    int chain=selected_chain(u), phrase=selected_phrase(u);
    char s[32];
    if ((screen==CHAIN && chain==EMPTY) || (screen==PHRASE && phrase==EMPTY)) {
        text(r,40,240,4,GOLD,"NO %s SELECTED",screen==CHAIN ? "CHAIN" : "PHRASE");
        text(r,40,310,3,TEXT,"ON %s CHOOSE A ROW",chain==EMPTY ? "SEQUENCE" : "CHAIN");
        text(r,40,358,3,TEXT,"A + RIGHT ADDS A LINK");
        return;
    }
    if (small) {
        int id=selected_instrument(u);
        text(r,384,69,2,MUTED,"T%d I%02X %s",u->track+1,id,type_name[u->song.instrument[id].param[TYPE]]);
    }
    if (screen==SEQUENCE) {
        text(r,small ? 12 : 38,small ? 69 : 95,2,MUTED,"FILE");
        const char *file=file_label(u->file,s,sizeof s);
        bool wide=u->file==CALLS_FILE || u->file==RAMEAU_FILE || u->file==FUGUE_FILE ||
                  u->file==RONDO_FILE || u->file==GOLDBERG_FILE ||
                  (u->file>=ZUMBA_FILE && u->file<=ZUMBA_START_FILE) || u->file==TUTORIAL2_FILE || u->file==TUTORIAL3_FILE ||
                  u->file==TUTORIAL4_FILE;
        if (!small && wide) {
            if (!cursor) rect(r,110,88,165,28,MINT);
            text_fit(r,120,95,154,2,cursor ? TEXT : BG,ALIGN_LEFT,file);
        } else grid_cell(r,small,small ? 74 : 120,small ? 69 : 92,
                         wide ? 132 : 165,cursor==0,file);
        text(r,small ? 211 : 300,small ? 69 : 95,2,MUTED,"BPM");
        snprintf(s,sizeof s,"%d",u->song.bpm);
        grid_cell(r,small,small ? 264 : 390,small ? 69 : 92,88,cursor==1,s);
        text(r,small ? 12 : 38,columns,2,BLUE,"MIX");
        for (int t=0; t<TRACKS; t++) {
            int x=small ? 72+t*70 : 113+t*66;
            bool enabled=track_enabled(&u->song,t);
            text(r,x,small ? 89 : 120,2,u->track==t ? MINT : enabled ? MUTED : DIM,"%d %s",t+1,
                 enabled ? tool_info[u->song.source[t].param[SOURCE_TYPE]].code : "OFF");
            snprintf(s,sizeof s,"%03d",u->song.volume[t]);
            if (!enabled && !(cursor==2 && u->track==t)) text(r,x,small ? columns : 141,z,DIM,"%s",s);
            else grid_cell(r,small,x,small ? columns : 141,65,cursor==2 && u->track==t,s);
        }
    } else if (screen==CHAIN) {
        text(r,40,head,z,MINT,"CHAIN %02X",chain);
        text(r,160,columns,2,MUTED,"PHRASE");
        if (small) {
            text(r,335,157,2,MUTED,"ROW   CHAIN   STEP");
            text(r,335,183,2,GOLD,"%02X    %02X      %02X",(pos>>8)&255,(pos>>4)&15,pos&15);
        }
    } else if (screen==PHRASE) {
        text(r,40,head,z,MINT,"PHRASE %02X    LANE %d/6",phrase,u->lane+1);
        for (int k=0; k<VOICES; k++) {
            bool used=false;
            for (int i=0; i<STEPS; i++)
                if (u->song.phrase[phrase][i][k].note!=EMPTY) used=true;
            rect(r,small ? 40+22*k : 489+25*k,small ? 89 : 107,17,small ? 8 : 16,k==u->lane ? MINT : used ? BLUE : LINE);
        }
        text(r,small ? 95 : 132,columns,2,MUTED,"%s   INST   VOL    FX     VALUE  TICK",degree_mode(&u->song.tuning) ? "DEG " : "NOTE");
    }
    int first=screen==SEQUENCE && cursor>=3 ? (cursor-3)/STEPS*STEPS : 0;
    if (screen==SEQUENCE) scrollbar(r,small ? 632 : 646,small ? 127 : 171,small ? 288 : 495,first,STEPS,ROWS);
    int phase=0, bar=bar_steps(&u->song);
    if (screen==PHRASE || screen==CHAIN) {
        int slot=screen==PHRASE ? u->cursor[CHAIN] : 0;
        for (int i=0; i<u->cursor[SEQUENCE]-3; i++) slot+=row_bars(&u->song,i);
        phase=slot*STEPS%bar;
        if (u->playing) {
            pos=u->live.local[u->track];
            phase=(u->live.phase[u->track]+2*bar-(pos&15))%bar;
            if (screen==CHAIN) phase=(phase+STEPS*STEPS*bar-((pos>>4)&15)*STEPS)%bar;
        }
    }
    int rows=STEPS;
    for (int i=first; i<first+rows; i++) {
        int y=small ? 129+18*(i-first) : 176+31*(i-first);
        bool selected=cursor==i+(screen==SEQUENCE ? 3 : 0);
        int beat=(phase+i*(screen==CHAIN ? STEPS : 1))%bar;
        bool stripe=screen==PHRASE ? group_start(&u->song,beat) : screen==CHAIN ? !beat : !(i%4);
        if (stripe || selected) rect(r,small ? 9 : 26,y-(small ? 2 : 5),small && screen==CHAIN ? 284 : 614,small ? 18 : 30,selected ? LINE : PANEL);
        int play=screen==SEQUENCE ? (pos>>8)&255 : screen==CHAIN ? (pos>>4)&15 : pos&15;
        if (u->playing && play==i) text(r,small ? 12 : 34,y,z,GOLD,">");
        if (screen==PHRASE && !beat) rect(r,small ? 68 : 99,y-2,5,small ? 18 : 26,MINT);
        text(r,small ? 33 : 64,small ? y : y+3,2,stripe ? BLUE : MUTED,"%02X",i);
        if (screen==SEQUENCE)
            for (int t=0; t<TRACKS; t++)
                link_cell(r,small,small ? 78+t*70 : 122+t*66,y,selected && t==u->track,u->song.order[i][t],track_enabled(&u->song,t));
        else if (screen==CHAIN) link_cell(r,small,160,y,selected,u->song.chain[chain][i],true);
        else if (screen==PHRASE) {
            StepRule rule=u->song.rule[phrase][i][u->lane];
            if (rule.hits) text(r,small ? 593 : 611,small ? y : y+3,2,MINT,"X%d",rule.hits);
            if (rule.condition) rect(r,small ? 581 : 611,small ? y : y+20,small ? 5 : 23,small ? 14 : 4,BLUE);
            int v[FIELDS];
            step_fields(&u->song.phrase[phrase][i][u->lane],v);
            for (int j=0; j<FIELDS; j++) {
                if (j==NOTE && u->song.instrument[v[INSTRUMENT]].slices.count) note_name(s,sizeof s,v[j]);
                else if (j==NOTE) pitch_name(s,sizeof s,&u->song,v[j]);
                else if (j==FX) snprintf(s,sizeof s,"%s",fx[v[j]]);
                else snprintf(s,sizeof s,j==INSTRUMENT || (j==VALUE && v[FX]!=TEMPO)
                              ? "%02X" : "%03d",v[j]);
                grid_cell(r,small,(small ? 95 : 132)+84*j,y,j==OFFSET ? 66 : 81,selected && u->column==j,s);
            }
        }
    }
}

static void dot(SDL_Renderer *r, int x, int y, int radius, int c) {
    SDL_Rect lines[2*radius+1];
    for (int i=-radius; i<=radius; i++) {
        int dx=sqrt(radius*radius-i*i);
        lines[i+radius]=(SDL_Rect){x-dx,y+i,2*dx+1,1};
    }
    color(r,c);
    SDL_RenderFillRects(r,lines,2*radius+1);
}

static void polygon(SDL_Renderer *r, const Scene *s, int cx, int cy, int size) {
    const double tau=6.283185307179586;
    int n=s->sides;
    for (int i=0; i<n; i++) {
        double a=s->angle+tau*i/n, b=a+tau/n, f=s->flash[i];
        int w=1+size/150+size*f/42;
        int wall=((int)(93+162*f)<<16) | ((int)(134+67*f)<<8) | (int)(178-72*f);
        color(r,wall);
        int x=cx+size*sin(a), y=cy-size*cos(a), x2=cx+size*sin(b), y2=cy-size*cos(b);
        bool steep=abs(y2-y)>abs(x2-x);
        for (int j=-w; j<=w; j++) {
            int dx=steep ? j : 0, dy=steep ? 0 : j;
            SDL_RenderDrawLine(r,x+dx,y+dy,x2+dx,y2+dy);
        }
        dot(r,x,y,w,wall);
    }
    for (int i=0; i<s->count; i++) {
        int x=cx+s->x[i]*size/300, y=cy+s->y[i]*size/300;
        dot(r,x,y,size/20+1,i%2 ? 0x86beff : MINT);
        if (size>100) dot(r,x-3,y-3,3,TEXT);
    }
}

static void orbits(const UI *u, SDL_Renderer *r, int t, int cx, int cy, int size, double angle) {
    int n=u->picker ? 0 : u->count[t];
    bool preview=!n;
    if (preview) n=400;
    double c=cos(angle), s=sin(angle);
    SDL_RenderSetClipRect(r,&(SDL_Rect){cx-size,cy-size,2*size,2*size});
    for (int b=0; b<=(u->picker ? 0 : u->live.scene[t].twin); b++) {
        // Submit short gradient bands as polylines, keeping both strokes
        // and every orbit point without a draw call per segment.
        SDL_Point line[17], edge[17];
        int used=0;
        Lorenz start={1,1,20};
        for (int i=0; i<n; i++) {
            Lorenz l=u->trail[t][b][(u->head[t]+TRAIL-n+i)%TRAIL];
            if (preview) {
                lorenz_step(&start,28,0.01);
                l=start;
            }
            int nx=cx+(l.x*c-l.y*s)*size/26, ny=cy+size-l.z*size/28.5;
            line[used]=(SDL_Point){nx,ny};
            edge[used++]=(SDL_Point){nx+1,ny};
            if (used==17 || i==n-1) {
                int f=45+155*i/n;
                color(r,b ? ((55+f)<<16 | (50+f/2)<<8 | (60+f/5)) :
                            ((25+f/3)<<16 | (55+f)<<8 | (40+f*3/4)));
                if (used>1) {
                    SDL_RenderDrawLines(r,line,used);
                    SDL_RenderDrawLines(r,edge,used);
                }
                line[0]=line[used-1];
                edge[0]=edge[used-1];
                used=1;
            }
        }
        dot(r,line[0].x,line[0].y,size/40+2,b ? BLUE : MINT);
        dot(r,line[0].x,line[0].y,2,TEXT);
    }
    SDL_RenderSetClipRect(r,NULL);
}

// Batch the horizontal spans of a whole layer, including all 32 glows.
typedef struct { SDL_Rect spans[FLIES*37]; int n; } Discs;

static void disc(Discs *b, int x, int y, int radius) {
    for (int i=-radius; i<=radius; i++) {
        int dx=sqrt(radius*radius-i*i);
        b->spans[b->n++]=(SDL_Rect){x-dx,y+i,dx*2+1,1};
    }
}

static void paint(SDL_Renderer *r, Discs *b, int tint) {
    if (!b->n) return;
    color(r,tint);
    SDL_RenderFillRects(r,b->spans,b->n);
    b->n=0;
}

static SDL_Point ellipse(int cx, int cy, double size, double aspect, double phase) {
    double a=phase*6.283185307179586;
    return (SDL_Point){cx+lround(size*cos(a)),cy-lround(size*aspect*sin(a))};
}

static void planets(SDL_Renderer *r, const int *p, const Scene *s, int cx, int cy, bool full) {
    int radius=full ? 196 : 56, n=p[N_PLANETS];
    double ecc=p[ECCENTRICITY]*0.01, aspect=sqrt(1-ecc*ecc);
    for (int i=0; i<p[PICKUPS]; i++) {
        SDL_Point a=ellipse(cx,cy,radius,aspect,(double)i/p[PICKUPS]);
        color(r,s && s->flash[i]>0.1 ? GOLD : 0x926442);
        SDL_RenderDrawLine(r,cx,cy,a.x,a.y);
    }
    Discs layer;
    layer.n=0;
    SDL_Point pos[PLANETS];
    for (int i=0; i<n; i++) {
        double size=radius*(0.15+0.85*(i+1)/n), phase=s ? s->phase[i] : 0.12+0.19*i;
        SDL_Point arc[97];
        for (int j=0; j<=96; j++) arc[j]=ellipse(cx,cy,size,aspect,j/96.0);
        color(r,0x496483);
        SDL_RenderDrawLines(r,arc,97);
        int trail[]={0x39677a,0x3a9d9d,0x56d8b0};
        for (int k=0; k<3; k++) {
            for (int j=0; j<=8; j++) arc[j]=ellipse(cx,cy,size,aspect,phase+(8*k+j-24)/160.0);
            color(r,trail[k]);
            SDL_RenderDrawLines(r,arc,9);
        }
        pos[i]=arc[8];
        disc(&layer,pos[i].x,pos[i].y,full ? 9 : 3);
    }
    paint(r,&layer,MINT);
    for (int i=0; i<n; i++) disc(&layer,pos[i].x-1,pos[i].y-1,full ? 4 : 1);
    paint(r,&layer,TEXT);
    disc(&layer,cx,cy,full ? 18 : 6); paint(r,&layer,0x995636);
    disc(&layer,cx,cy,full ? 13 : 4); paint(r,&layer,BLUE);
    disc(&layer,cx-1,cy-1,full ? 7 : 2); paint(r,&layer,0xfff7cb);
}

static void swarm(SDL_Renderer *r, const int *p, const Scene *s, int cx, int cy, bool full, double time) {
    SDL_Point pos[FLIES];
    int w=full ? 199 : 92, h=full ? 170 : 47;
    for (int i=0; i<p[N_FLIES]; i++) {
        double a=i*2.39996323, t=time*(0.24+0.012*i);
        pos[i]=(SDL_Point){cx+w*(0.73*sin(a)+0.27*sin(t+a*3)),
                           cy+h*(0.69*cos(a*1.71)+0.31*sin(t*0.87+a))-h/14};
    }
    Discs layer;
    layer.n=0;
    const int tint[]={0x444b3a,0x7e7946,0xa5bd7e,0xffd963,0xffffd8};
    for (int k=0; k<5; k++) {
        for (int i=0; i<p[N_FLIES]; i++) {
            float f=s ? s->glow[i] : (i%5==1 ? 0.75f : 0);
            if ((k!=2 && f<0.05f) || (k==4 && f<0.3f)) continue;
            int radius[]={7+11*f,4+8*f,4,4+3*f,3};
            disc(&layer,pos[i].x,pos[i].y,full ? radius[k] : (radius[k]+1)/2);
        }
        paint(r,&layer,tint[k]);
    }
    int y=cy+h+(full ? 15 : 9);
    rect(r,cx-w,y,2*w,5,0x43546b);
    rect(r,cx-w,y,s ? 2*w*s->order : 0,5,GOLD);
    if (full) text(r,cx-w,y+19,2,GOLD,"SYNC %3d%%",s ? (int)(s->order*100) : 0);
}

static void garden(const UI *u, SDL_Renderer *r, int t, const Scene *s, int cx, int cy, bool full) {
    uint8_t seed[STEPS];
    if (!s) life_seed(&u->song,t,0,seed);
    const uint8_t *cells=s ? s->cells : seed;
    int pitch=full ? 25 : 12, gap=full ? 3 : 2;
    int x=cx-STEPS*pitch/2, y=cy-LIFE_ROWS*pitch/2;
    if (s) rect(r,x+s->column*pitch-1,y-5,pitch-gap+2,pitch*LIFE_ROWS+10-gap,GOLD);
    SDL_Rect boxes[4][STEPS*LIFE_ROWS];
    int n[4]={0}, tint[]={0x314460,MINT,0x886743,0xfffada};
    for (int j=0; j<LIFE_ROWS; j++) {
        int row=y+(LIFE_ROWS-1-j)*pitch;
        if (full) {
            char note[12];
            pitch_name(note,sizeof note,&u->song,life_note(&u->song,j));
            text(r,x-36,row+5,2,MUTED,"%s",note);
        }
        for (int i=0; i<STEPS; i++) {
            bool live=cells[i]&(1<<j);
            int k=live;
            if (s && i==s->column) {
                if (!live) k=2;
                if (s->glow[0]>0 && (s->sounding&(1<<j))) k=3;
            }
            boxes[k][n[k]++]=(SDL_Rect){x+i*pitch,row,pitch-gap,pitch-gap};
        }
    }
    for (int i=0; i<4; i++) if (n[i]) {
        color(r,tint[i]);
        SDL_RenderFillRects(r,boxes[i],n[i]);
    }
    if (!full) return;
    for (int i=0; i<STEPS; i+=4) text(r,x+pitch*i+4,y-28,2,BLUE,"%d",i+1);
    if (u->drawing) {
        int a=x+pitch*u->cell_x-3, b=y+pitch*(LIFE_ROWS-1-u->cell_y)-3;
        SDL_Rect cursor[]={{a,b,28,4},{a,b+24,28,4},{a,b,4,28},{a+24,b,4,28}};
        color(r,MINT);
        SDL_RenderFillRects(r,cursor,4);
        text(r,52,542,3,0xff96b0,"DRAW   COL %02d   ROW %d",u->cell_x+1,u->cell_y+1);
    } else if (s) text(r,52,542,3,MINT,"%d LIVE   %d BIRTHS",s->population,s->births);
    text(r,52,587,2,MUTED,"X  %s",u->drawing ? "BACK TO PARAMETERS" : "DRAW CELLS");
}

static void wave_row(SDL_Renderer *r, const int *p, const Scene *s, int cx, int cy, bool full) {
    int n=p[N_BOBS], w=full ? 302 : 140, h=full ? 318 : 96, top=cy-h/2;
    int bars=8<<p[CYCLE];
    rect(r,cx-w/2-9,top-4,w+18,5,0x64829c);
    Discs b;
    b.n=0;
    SDL_Point pos[BOBS];
    for (int i=0; i<n; i++) {
        double ratio=bars/(double)(bars+i);
        double a=(s ? s->swing[i] : 0.01*p[AMPLITUDE]*sin(0.83*i))*(full ? 0.21 : 0.36);
        int x=cx-w/2+w*i/(n-1);
        int dx=h*ratio*ratio*sin(a), dy=h*ratio*ratio*cos(a);
        pos[i]=(SDL_Point){x+dx,top+dy};
        color(r,0x7199ad);
        SDL_RenderDrawLine(r,x,top,x+dx,top+dy);
        disc(&b,x,top,full ? 4 : 2);
    }
    paint(r,&b,MUTED);
    for (int k=0; k<3; k++) {
        for (int i=0; i<n; i++) {
            float f=s ? s->glow[i] : 0;
            if (k==1 && f<0.05f) continue;
            int size=k==2 ? 3 : 8+6*f;
            disc(&b,pos[i].x,pos[i].y,full ? size : (size+1)/2);
        }
        paint(r,&b,k==0 ? MINT : k==1 ? GOLD : TEXT);
    }
    if (full) {
        text(r,54,572,2,MUTED,"ALIGNMENT");
        rect(r,181,574,286,8,LINE);
        rect(r,181,574,s ? s->order*286 : 0,8,GOLD);
    }
}

static void arms(const UI *u, SDL_Renderer *r, int t, const Scene *s, int cx, int cy, bool full) {
    const int *p=u->song.source[t].param;
    int radius=full ? 192 : 55;
    double l=p[ARM_RATIO]*0.01, len=radius/(1+l);
    for (int b=s ? s->twin : 0; b>=0; b--) {
        int tint=b ? 0xff8e9c : MINT;
        double angle=p[START_ANGLE]*6.283185307179586/360;
        DoubleBob z=s ? s->pair[b] : (DoubleBob){angle,0.75*angle,0,0};
        int n=s && !u->picker ? (u->count[t]<384 ? u->count[t] : 384) : 0;
        for (int i=0; i<n-1; i+=32) {
            SDL_Point line[33];
            int end=i+32<n ? i+32 : n-1;
            for (int j=i; j<=end; j++) {
                Lorenz a=u->trail[t][b][(u->head[t]+TRAIL-n+j)%TRAIL];
                line[j-i]=(SDL_Point){cx+radius*a.x,cy+radius*a.y};
            }
            int v=25+140*end/n;
            color(r,b ? ((68+v)<<16 | (39+v/3)<<8 | (55+v/3)) :
                       ((26+v/4)<<16 | (57+v)<<8 | (72+v*3/4)));
            SDL_RenderDrawLines(r,line,end-i+1);
        }
        int x=cx+len*sin(z.a),y=cy+len*cos(z.a);
        int a=x+len*l*sin(z.b),d=y+len*l*cos(z.b);
        SDL_Point arm[]={{cx,cy},{x,y},{a,d}};
        color(r,tint);
        SDL_RenderDrawLines(r,arm,3);
        Discs bob;
        bob.n=0;
        disc(&bob,x,y,full ? 8 : 3);
        disc(&bob,a,d,full ? 12 : 5);
        paint(r,&bob,tint);
        disc(&bob,cx,cy,full ? 5 : 2);
        disc(&bob,a,d,full ? 6 : 2);
        paint(r,&bob,s && s->glow[b]>0 ? GOLD : TEXT);
    }
    if (full) text(r,54,584,2,MUTED,"X  KICK     %s",p[SECOND_PAIR] ? "STEREO TWINS" : "SINGLE PAIR");
}

static void pond(const UI *u, SDL_Renderer *r, int t, const Scene *s, int cx, int cy, bool full) {
    const Source *src=&u->song.source[t];
    int pitch=full ? 28 : 13, h=pitch*8, x=cx-h,y=cy-h/2;
    bool edit=full && u->drawing;
    rect(r,x-2,y-2,h*2+4,h+4,0x36546c);
    rect(r,x,y,h*2,h,0x122034);
    SDL_RenderSetClipRect(r,&(SDL_Rect){x,y,h*2,h});
    if (edit) {
        SDL_Rect points[128];
        for (int i=0; i<128; i++)
            points[i]=(SDL_Rect){x+pitch*(i%16)+pitch/2-1,y+pitch*(i/16)+pitch/2-1,3,3};
        color(r,0x406680);
        SDL_RenderFillRects(r,points,128);
    }
    for (int i=0; i<(s ? s->count : 3); i++) {
        Ripple w=s ? s->wave[i] : (Ripple){0.49f+i*0.52f,0.45f+0.23f*(i%2),0.4f-i*0.12f};
        SDL_Point arc[97];
        int n=full ? 96 : 48;
        for (int j=0; j<=n; j++) arc[j]=ellipse(x+w.x*h,y+(1-w.y)*h,w.r*h,1,j/(double)n);
        color(r,w.r<0.3 ? 0x67cce5 : w.r<0.8 ? 0x4086aa : 0x2b5470);
        SDL_RenderDrawLines(r,arc,n+1);
    }
    SDL_RenderSetClipRect(r,NULL);
    for (int i=0; i<src->param[N_STONES]; i++) {
        int j=src->stone[i], a=x+pitch*(j%16)+pitch/2, b=y+pitch*(7-j/16)+pitch/2;
        float glow=s ? s->glow[i] : 0;
        Discs layer;
        layer.n=0;
        disc(&layer,a,b,full ? 11+6*glow : 5+3*glow);
        paint(r,&layer,glow>0 ? GOLD : MINT);
        if (full) text(r,a-5,b-7,2,BG,"%d",i+1);
    }
    if (full) {
        for (int i=0; i<src->param[N_STONES]; i++) {
            char note[12];
            pitch_name(note,sizeof note,&u->song,scale_note(&u->song,5+i));
            text(r,51+54*i,511,2,MINT,"%s",note);
        }
        if (edit) {
            int a=x+pitch*u->cell_x-2,b=y+pitch*(7-u->cell_y)-2;
            SDL_Rect cursor[]={{a,b,32,4},{a,b+28,32,4},{a,b,4,32},{a+28,b,4,32}};
            color(r,MINT);
            SDL_RenderFillRects(r,cursor,4);
            text(r,54,564,3,0xff96b0,"EDIT STONES    %d / 8",src->param[N_STONES]);
        } else text(r,54,567,2,MUTED,"X  EDIT STONES");
    }
}

static void birds(const UI *u, SDL_Renderer *r, int t, const Scene *s, int cx, int cy, bool full) {
    const int *p=u->song.source[t].param;
    int w=full ? 370 : 194, h=full ? 360 : u->picker ? 100 : 112, x=cx-w/2+(full ? 20 : 0), y=cy-h/2;
    for (int i=0; i<p[BANDS]; i++) {
        int row=y+h-(i+1)*h/p[BANDS];
        rect(r,x,row,w,h/p[BANDS]-1,s && s->glow[i]>0 ? 0x5b5144 : i%2 ? 0x21324a : 0x192c41);
        if (full) {
            char note[12];
            pitch_name(note,sizeof note,&u->song,scale_note(&u->song,i));
            text(r,x-55,row+h/(2*p[BANDS])-7,2,MUTED,"%s",note);
        }
    }
    SDL_RenderSetClipRect(r,&(SDL_Rect){x,y,w,h});
    Discs b;
    b.n=0;
    const int tint[]={TEXT,MINT,0x449d94,0x36697a,0x304d65};
    for (int k=4; k>=0; k--) {
        for (int i=0; i<p[N_BOIDS]; i++) {
            Boid a=s ? s->flock[i] : (Boid){0.5+0.34*sin(i*2.4),0.5+0.34*cos(i*3.1),0.25,0.2};
            float f=k*(full ? 7 : 3)/sqrtf(a.vx*a.vx+a.vy*a.vy+1e-8f);
            disc(&b,x+w*a.x-f*a.vx,y+h-h*a.y+f*a.vy,full ? 5-k : k ? 1 : 2);
        }
        paint(r,&b,tint[k]);
    }
    SDL_RenderSetClipRect(r,NULL);
    if (full) text(r,54,579,2,MUTED,"FLOCK DENSITY   %d%%",s ? (int)(100*u->live.input[motion_base(t)+COMPACTNESS]) : 0);
}

static void loops(SDL_Renderer *r, const int *p, const Scene *s, int cx, int cy, bool full) {
    int radius=full ? 181 : 53;
    for (int i=0; i<p[N_RINGS]; i++) {
        const int *q=p+i*RING_FIELDS;
        int size=radius-i*(full ? 42 : 12), n=q[R_STEPS];
        bool selected=i+1==p[SELECT_RING];
        SDL_Point arc[97];
        for (int j=0; j<=96; j++) arc[j]=ellipse(cx,cy,size,1,j/96.);
        color(r,selected ? MINT : 0x3e5570);
        SDL_RenderDrawLines(r,arc,97);
        Discs b;
        b.n=0;
        for (int k=0; k<3; k++) {
            for (int j=0; j<n; j++) {
                bool hit=euclidean_hit(j,n,q[R_HITS],q[ROTATION]);
                if (k!=(hit ? (j==q[ROTATION] ? 2 : 1) : 0)) continue;
                SDL_Point pt=ellipse(cx,cy,size,1,0.25+(s ? s->phase[i] : 0)-(double)j/n);
                int rad=full ? (k ? 8 : 4) : (k ? 3 : 1);
                if (rad*n>size*3) rad=size*3/n;
                disc(&b,pt.x,pt.y,rad);
            }
            paint(r,&b,k==2 ? BLUE : k ? (selected ? MINT : 0x73b1bf) : 0x516984);
        }
        if (s && s->glow[i]>0) {
            disc(&b,cx,cy-size,full ? 5+7*s->glow[i] : 4);
            paint(r,&b,TEXT);
        }
    }
    rect(r,cx-1,cy-radius-(full ? 22 : 7),3,radius+(full ? 22 : 7),s ? GOLD : BLUE);
    if (full) {
        const int *q=p+ring_offset(p);
        text(r,53,575,3,MINT,"RING %d    %d IN %d",p[SELECT_RING],q[R_HITS],q[R_STEPS]);
        text(r,53,605,2,MUTED,"X  NEXT PATTERN");
    }
}

static const char *const loop_label[]={"LENGTH","FIT","START","END","RESTART","EVERY N BARS",
    "CHANCE","SKIP","FOLLOW KEY","CROSSFADE","JOIN"};

static void tempo_label(const UI *u, int slot, char label[64]) {
    Tempo t=slot>=0 ? u->bank->tempo[slot] : (Tempo){0};
    if (!t.bpm) { strcpy(label,"NO TEMPO"); return; }
    const Sample *s=u->bank->slot+slot;
    int bars=loop_bars(&u->song,s,s->frames,t.bpm);
    snprintf(label,64,"%d BPM%s / %d BAR%s   /2 %d  X2 %d",t.bpm,t.weak ? "?" : "",
             bars,bars==1 ? "" : "S",tempo_choice(t,-1),tempo_choice(t,1));
}

static void loop_value(const UI *u, int field, int v, char buf[32]) {
    const int *p=u->song.source[u->track].param;
    const Instrument *a=&u->song.instrument[p[PATCH_ID]];
    const Sample *s=&u->bank->slot[a->param[SLOT]];
    const char *fit[]={"TRIM","STRETCH","REPITCH"}, *key[]={"OFF","SONG","CHORD"};
    const char *restart[]={"EVERY LOOP","EVERY N","ONCE","FREE"};
    const char *skip[]={"","OFF","EVERY 2ND","EVERY 3RD","EVERY 4TH"};
    switch (field) {
    case L_LENGTH:
        if (v==LENGTH_DETECT) {
            int bpm=u->bank->tempo[a->param[SLOT]].bpm, first,end;
            loop_region(a,p,s->frames,&first,&end);
            if (!bpm) strcpy(buf,"DETECT / AUTO");
            else {
                int bars=loop_bars(&u->song,s,end-first,bpm);
                snprintf(buf,32,"DETECT %d BAR%s",bars,bars==1 ? "" : "S");
            }
        } else if (!v) {
            int first,end;
            loop_region(a,p,s->frames,&first,&end);
            int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm;
            int bars=loop_bars(&u->song,s,end-first,bpm);
            const Scene *live=&u->live.scene[u->track];
            if (u->playing && !p[L_LENGTH] && live->type==LOOP && live->loop.bars) bars=live->loop.bars;
            snprintf(buf,32,"AUTO %d BAR%s",bars,bars==1 ? "" : "S");
        } else if (v==1) strcpy(buf,"1/2 BAR");
        else snprintf(buf,32,"%d BAR%s",1<<(v-2),v==2 ? "" : "S");
        break;
    case L_FIT: strcpy(buf,fit[v]); break;
    case L_START: case L_END:
        if (v<0) snprintf(buf,32,"SLICE %d",-v);
        else snprintf(buf,32,"%d.%d%%",v/10,v%10);
        break;
    case L_RESTART: strcpy(buf,restart[v]); break;
    case L_BARS: snprintf(buf,32,"%d",v); break;
    case L_CHANCE: snprintf(buf,32,"%d%%",v); break;
    case L_SKIP: strcpy(buf,skip[v]); break;
    case L_FOLLOW: strcpy(buf,key[v]); break;
    case L_FADE: snprintf(buf,32,"%d MS",v); break;
    case L_JOIN: strcpy(buf,v ? "IN PHASE" : "NEXT BAR"); break;
    }
}

static void clip_wave(const UI *u, SDL_Renderer *r, int t, const Scene *live, int x, int y, bool full) {
    const int *p=u->song.source[t].param;
    const Instrument *a=&u->song.instrument[p[PATCH_ID]];
    int slot=a->param[SLOT], frames=u->bank->slot[slot].frames;
    if (!uses_sample(a->param[TYPE]) || !frames) {
        text(r,x-78,y-8,2,BLUE,"X PICK SAMPLE");
        return;
    }
    const Entry *entry=&u->sampler.entry[slot];
    int step=full ? 5 : 2, width=THUMB*step, height=full ? 122 : 47;
    x-=width/2;
    int first,end;
    loop_region(a,p,frames,&first,&end);
    int left=(int64_t)width*first/frames, right=(int64_t)width*end/frames;
    SDL_Rect bars[THUMB];
    for (int i=0; i<THUMB; i++) {
        int h=height*entry->thumb[i]/255;
        bars[i]=(SDL_Rect){x+i*step,y-h,step-1,2*h+1};
    }
    color(r,DIM);
    SDL_RenderFillRects(r,bars,THUMB);
    color(r,MINT);
    SDL_RenderFillRects(r,bars+left/step,(right+step-1)/step-left/step);
    rect(r,x+left,y-height,2,2*height,MINT);
    rect(r,x+right-1,y-height,2,2*height,MINT);
    if (live && live->loop.audible) {
        int at=x+width*live->loop.head;
        rect(r,at-1,y-height,3,height*2,GOLD);
        rect(r,at-5,y-height,11,6,GOLD);
    }
    if (full) {
        text(r,54,181,3,TEXT,"%02X   %s",slot,entry->name);
        text(r,54,533,3,TEXT,"%.2F S   /   %s",(end-first)/(double)u->bank->slot[slot].rate,
             u->playing ? live && live->loop.audible ? "PLAYING" : "WAIT" : "STOP");
        char label[64];
        tempo_label(u,slot,label);
        text(r,54,581,2,BLUE,"%s",label);
        text(r,54,613,2,MUTED,"X SAMPLE   SELECT + A TEMPO");
    }
}

#include "duet_draw.h"
#include "forces_draw.h"
#include "models_draw.h"
#include "battle_draw.h"
#include "machines_draw.h"
#include "games_draw.h"
#include "nature_draw.h"
#include "weather_draw.h"
#include "dna_draw.h"

static void tool_scene(const UI *u, SDL_Renderer *r, int t, int cx, int cy, bool full) {
    const int *p=u->song.source[t].param;
    const Scene *s=&u->live.scene[t];
    if (!u->playing || s->type!=p[SOURCE_TYPE] || (s->type==LIFE && s->roll!=p[ROLL])) s=NULL;
    if (p[SOURCE_TYPE]==LOOP) clip_wave(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]==ORRERY) {
        planets(r,p,s,cx,cy,full);
        if (full) for (int i=0; i<p[N_PLANETS]; i++) {
            char note[12];
            pitch_name(note,sizeof note,&u->song,scale_note(&u->song,i*p[NOTE_SPREAD]));
            text(r,48+55*i,586,2,i%2 ? TEXT : MINT,"%s",note);
        }
    } else if (p[SOURCE_TYPE]==FIREFLIES) swarm(r,p,s,cx,cy,full,s ? u->live.frame/(double)RATE : 0);
    else if (p[SOURCE_TYPE]==LIFE) garden(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]==PENDULUMS) wave_row(r,p,s,cx,cy,full);
    else if (p[SOURCE_TYPE]==DOUBLE_PENDULUM) arms(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]==RAIN) pond(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]==SWARM) birds(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]==PREDATOR_PREY) populations(r,s,cx,cy,full,0);
    else if (p[SOURCE_TYPE]==MARKOV) piano_roll(r,u->song.source+t,s,cx,cy,full,0);
    else if (p[SOURCE_TYPE]==BATTLE) fight(u,r,p,s,cx,cy,full,0);
    else if (p[SOURCE_TYPE]==DNA) dna_scene(u,r,t,s,cx,cy,full,0);
    else if (p[SOURCE_TYPE]>=BAMBOO) weather_scene(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]>=LIGHTNING) nature_scene(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]>=MARBLES) game_scene(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]>=GEARS) machine_scene(u,r,t,s,cx,cy,full);
    else if (p[SOURCE_TYPE]>=BOUNCING_BALL) model_scene(r,p[SOURCE_TYPE],p,s,cx,cy,full);
    else loops(r,p,s,cx,cy,full);
}

static void source_value(char *buf, size_t size, int field, int value) {
    field=ring_field(field);
    const char *layout[]={"POOL","ZIGZAG","CLUSTER"};
    const char *ratios[]={"3:4:5","2:3","4:5:6:7","FRACTIONS","GOLDEN"};
    const char *rules[]={"CONWAY","HIGHLIFE","SEEDS"}, *period[]={"EACH STEP","1 BAR","2 BARS","4 BARS"};
    const char *pattern[]={"RANDOM","GLIDER","R-PENT","MIRROR"}, *grid[]={"FREE","1/16","1/8"};
    const char *division[]={"1/4","1/8","1/16"}, *sync[]={"NOW","BEAT","BAR"};
    const char *mode[]={"MELODY","RHYTHM","BOTH"}, *seed[]={"SINGLE","RANDOM","PREVIOUS"};
    const char *pluck[]={"MANUAL","BAR","1/2","1/4","1/8","1/16"};
    const char *meet[]={"1/4","1/8","1/8T","1/16","1/16T","1/32"}, *aim[]={"FIGURE","LEFT-RIGHT","STRENGTH","ROOT"};
    const char *distance[]={"NOTHING","OCTAVE","FILTER","BOTH"};
    const char *later[]={"BEAT","BAR","2 BARS"}, *call[]={"OFF","START","END","BOTH"}, *then[]={"HOLD","PRUNE","START AGAIN"};
    const char *line[]={"FREE","1/16","1/32"};
    const char *exits[]={"ACROSS","FROM MIDDLE","DRUM LANES"}, *rack[]={"TRIANGLE","RING","SCATTERED"}, *bars[]={"BAR","2 BARS","4 BARS"};
    const char *answer[]={"OFF","ROOT","OCTAVE","CHORD"}, *way[]={"BOTH WAYS","RISING","FALLING"};
    const char *knock[]={"BAMBOO","TUBE","STONE","MIXED"}, *thunder[]={"ROLLING","BOLT","DEEP","MIXED"};
    const char *drop[]={"CENTRE","RANDOM","STICK"}, *mapping[]={"ROWS","COLUMNS","DRUM LANES"};
    const char *name=field>=HEAR_KIND && field<FIGHT_CLOCK ? (value ? "ON" : "OFF") :
        field==FIGHT_CLOCK ? (value ? "TEMPO" : "SECONDS") : field==FIGHT_END ? (value ? "REPEAT" : "STOP") :
        field==FIGHT_GRID || field==GEAR_RATE || field==PLANT_RATE || field==RUN_RATE ||
        field==BOLT_RATE || field==TIDE_GRID || field==SLIME_RATE ? meet[value] : field==FIGHT_PITCH ? aim[value] : field==FIGHT_FAR ? distance[value] :
        field==GEAR_DRUMS || field==SLIME_NOTES ? (value ? "DRUM LANES" : "NOTES") : field==PIN_NEXT || field==BOLT_ON ? later[value] : field==PIN_CALL ? call[value] :
        field==PIN_GRID || field==CUE_GRID || field==SKIN_GRID ? line[value] :
        field==RUN_NOTES ? exits[value] : field==CUE_LAYOUT ? rack[value] : field==CUE_NEXT ? bars[value] :
        field==CUE_CHANGE ? (value ? "A NEW ONE" : "THE SAME") : field==SKIN_LAYOUT ? mark_layout[value] : field==SKIN_FROM && !value ? "CLOCK" :
        field==BOLT_RETURN ? answer[value] : field==TIDE_WAY ? way[value] : field==SLIME_MOVE && !value ? "NEVER" :
        field==TUBE_NOTES || field==TUBE_SOUNDS || field==SEA_NOTES || field==SEA_SOUNDS || field==STORM_NOTES || field==STORM_SOUNDS ? (value ? "ON" : "OFF") :
        field==TUBE_DETAIL || field==SEA_DETAIL || field==STORM_DETAIL ? (value ? "FULL" : "LIGHT") : field==TUBE_KNOCK ? knock[value] : field==STORM_THUNDER ? thunder[value] :
        field==TUBE_GRID ? (value ? meet[value-1] : "FREE") : field==SEA_GRID ? meet[value] : field==STORM_ON ? later[value] :
        field==SEA_WEATHER ? weather_name[value] : field==SEA_TO ? (value ? weather_name[value-1] : "STAYS") : field==STORM_OVER && !value ? "STAYS" :
        (field==TUBE_NEXT || field==TUBE_POUR) && !value ? "OFF" : field==SEA_WIND && !value ? "NONE" :
        field==PLANT_RULE ? plant_name[value] : field==PLANT_THEN ? then[value] :
        field==LEARN_MODE ? learn_modes[value] : field==PLUCK_RATE ? pluck[value] : field==GRAIN_RATE ? division[value] :
        field==DROP_POS ? drop[value] : field==GRAIN_MAP ? mapping[value] : field==REDROP ? sync[value] : field==HEIGHT_SYNC ? (value ? "1/16" : "100 MS") :
        field==MAP_MODE ? mode[value] : field==MAP_PERIOD ? (value ? "ON" : "OFF") :
        field==MAP_RATE || field==CELL_RATE ? division[value] : field==CELL_SEED ? seed[value] :
        field==CELL_WRAP ? (value ? "WRAP" : "FIXED") : field==CELL_DRUMS ? (value ? "DRUM LANES" : "DEGREES") :
        field==RATIO_SET ? ratios[value] : field==RULE ? rules[value] :
        field==GENERATION ? period[value] : field==PATTERN ? pattern[value] :
        field==LAYOUT ? layout[value] : field==EXTREMES ? (value ? "EXTREMES" : "BOTTOM") :
        field==SECOND_PAIR ? (value ? "ON" : "OFF") :
        (field==FLASH_GRID || field==RAIN_GRID || field==FLOCK_GRID) ? grid[value] : NULL;
    if (name) snprintf(buf,size,"%s",name);
    else if (field==GRID_SIZE) snprintf(buf,size,"%d X %d",value,value);
    else if (field==SKIN_FROM) snprintf(buf,size,"T%d",value);
    else if (field==CUE_AIM) snprintf(buf,size,"%+d DEG",value);
    else if (field==RUN_EVERY) snprintf(buf,size,"%d LINE%s",value,value==1 ? "" : "S");
    else if (field==RUN_AFTER) snprintf(buf,size,"%d MARBLE%s",value,value==1 ? "" : "S");
    else if (field==GEAR_HOLD || field==PLANT_HOLD || field==RUN_HOLD || field==CUE_HOLD || field==SKIN_HOLD ||
             field==SKIN_EVERY || field==SKIN_CROSS || field==BOLT_HOLD || field==BOLT_RING || field==TIDE_HOLD || field==SLIME_HOLD ||
             field==TIDE_PHASE || field==TUBE_HOLD || field==SEA_HOLD || field==STORM_HOLD || field==STORM_RING) snprintf(buf,size,"%d/16",value);
    else if (field==PIN_TABLE || field==PLANT_SEED || field==RUN_START || field==CUE_SHOT ||
             field==BOLT_SKY || field==SLIME_PLACES || field==STORM_SKY) snprintf(buf,size,"%02d",value);
    else if (field==PLANT_TURN || field==PLANT_LIFT || field==RUN_SPREAD || field==SKIN_SPREAD ||
             field==TIDE_SPREAD || field==SLIME_SPREAD || field==BOLT_RANGE ||
             field==TUBE_SPREAD || field==SEA_RANGE || field==STORM_RANGE) snprintf(buf,size,"%d STEP%s",value,value==1 ? "" : "S");
    else if (field==FIGHT_HOLD || field==FIGHT_GAP) snprintf(buf,size,field==FIGHT_HOLD ? "%d/16" : "%d LINE%s",value,value==1 ? "" : "S");
    else if (field==FIGHT_OCTAVE || field==GEAR_OCTAVE || field==PIN_OCTAVE || field==PLANT_OCTAVE ||
             field==RUN_OCTAVE || field==CUE_OCTAVE || field==SKIN_OCTAVE ||
             field==BOLT_OCTAVE || field==TIDE_OCTAVE || field==SLIME_OCTAVE ||
             field==TUBE_OCTAVE || field==SEA_OCTAVE || field==STORM_OCTAVE) snprintf(buf,size,"%+d",value);
    else if (field==PAUSE_BEATS || field==BOLT_BUILD || field==TUBE_FILL || field==SEA_EVERY || field==STORM_BUILD) snprintf(buf,size,"%d BEAT%s",value,value==1 ? "" : "S");
    else if (field==RELEASE_BARS || field==CHASE_BARS || field==PIN_LONGEST || field==PLANT_GROW || field==PLANT_STAY ||
             field==TIDE_MOON1 || field==TIDE_MOON2 || field==SLIME_FADE || field==SLIME_MOVE ||
             field==SEA_OVER || field==STORM_OVER) snprintf(buf,size,"%d BAR%s",value,value==1 ? "" : "S");
    else if (field==STORM_FAR || field==STORM_TO) snprintf(buf,size,value ? "%d KM" : "RIGHT HERE",value);
    else if (field==SEA_WIND) snprintf(buf,size,"%s %d%%",value<0 ? "LEFT" : "RIGHT",abs(value));
    else if (field==MAP_R) snprintf(buf,size,"%.3f",value*.001);
    else if (field==RESTITUTION) snprintf(buf,size,"%.2f",value*.01);
    else if (field==CYCLE) snprintf(buf,size,"%d BARS",8<<value);
    else if (field==ARM_RATIO || field==MASS_RATIO || field==RIPPLE_SPEED) snprintf(buf,size,"%.2f",0.01*value);
    else if (field==SPIN || field==SPEED || field==DROP_RATE) snprintf(buf,size,"%.1f",0.1*value);
    else if (field==DENSITY || field==FILL || field==FREQ_SPREAD || field==COUPLING ||
             field==SWING || field==ECCENTRICITY || field==AMPLITUDE || field==WAVE_DAMP ||
             field==SPRING_TENSION || field==SPRING_DAMP || field==PLUCK_POS || field==PROBE_POS ||
             field==FIGHT_SNAP || field==FIGHT_WIDTH || field==FIGHT_FEEL || field==FIGHT_ACCENT ||
             field==GEAR_ACCENT || field==PIN_SLOPE || field==PIN_KICK || field==PIN_SKILL || field==PLANT_CHANGE ||
             field==RUN_ACCENT || field==CUE_POWER || field==CUE_ROLL || field==CUE_RAILS || field==SKIN_FORCE || field==SKIN_SPOT ||
             field==SKIN_WANDER || field==SKIN_RING || field==SKIN_HEAR ||
             field==BOLT_UNEVEN || field==BOLT_ECHO || field==BOLT_JAG || field==TIDE_PULL || field==TIDE_WIND || field==TIDE_REACH ||
             field==TIDE_ACCENT || field==SLIME_FOLLOW || field==SLIME_ACCENT ||
             field==TUBE_SIZES || field==TUBE_UNEVEN || field==TUBE_NEXT || field==TUBE_POUR || field==TUBE_ACCENT || field==TUBE_LEVEL ||
             field==SEA_SIZE || field==SEA_LEVEL || field==STORM_UNEVEN || field==STORM_RAIN || field==STORM_HUSH || field==STORM_LEVEL ||
             field==MAGNET_PULL || field==MAGNET_DRAG || field==BIRTH_RATE || field==PREDATION ||
             field==BALANCE || field==CHASE_NOISE || field==PLAY_DENSITY || field==TEMPERATURE ||
             field==FRICTION || field==WATER_DAMP || field==COHESION || field==FLOCK_SPEED || field==PROBABILITY) snprintf(buf,size,"%d%%",value);
    else snprintf(buf,size,"%d",value);
}

static const struct { const char *name, *mood; } scale_info[SCALES]={
    [CHROMATIC]={"CHROMATIC","Every colour, no resting place"},
    [MAJOR]={"MAJOR","Bright and resolved"},
    [MINOR]={"MINOR","Soft and wistful"},
    [DORIAN]={"DORIAN","Cool with a hopeful lift"},
    [PHRYGIAN]={"PHRYGIAN","Dark and close"},
    [LYDIAN]={"LYDIAN","Airy and weightless"},
    [MAJOR_PENT]={"MAJ PENT","Open and sunny"},
    [MINOR_PENT]={"MIN PENT","Earthy and soulful"},
    [HIRAJOSHI]={"HIRAJOSHI","Quiet and spacious"},
    [WHOLE]={"WHOLE TONE","Dreamy and drifting"},
    [MIXOLYDIAN]={"MIXOLYDIAN","Warm and laid back"},
    [LOCRIAN]={"LOCRIAN","Uneasy and unresolved"},
    [HARMONIC_MINOR]={"HARM MIN","Dramatic pull toward home"},
    [MELODIC_MINOR]={"MELOD MIN","Smooth and bittersweet"},
    [BLUES]={"BLUES","Gritty and expressive"},
    [IN_SEN]={"IN-SEN","Sparse and meditative"},
    [IWATO]={"IWATO","Hushed and mysterious"},
    [PELOG]={"PELOG","Shimmering and resonant"},
    [PHRYGIAN_DOMINANT]={"PHRYG DOM","Bold and fiery"},
    [HUNGARIAN_MINOR]={"HUNG MIN","Restless and dramatic"},
    [DIM_HALF_WHOLE]={"DIM H-W","Tense with a jazzy edge"},
    [DIM_WHOLE_HALF]={"DIM W-H","Suspenseful and shifting"}
};
static const char *const harmony_label[]={"FOLLOW","HARMONY","ROLE","ROLE OCTAVE","CHORDS"};
static const char *const role_name[]={"OFF","ROOT","BASS","DRONE"};

static void harmony_value(const UI *u, int row, char buf[32]) {
    const char *follow[]={"SCALE","CHORD","CHORD+SCALE"};
    const char *mode[]={"OFF","+3RD","+5TH","TRIAD","OCTAVE","POWER"};
    const Harmony *h=&u->song.harmony[u->track];
    if (row==OCTAVE_ROW) snprintf(buf,32,"%d",h->octave);
    else if (row==HARMONY_ROWS && u->song.progression.count)
        snprintf(buf,32,"%d CHORD%s",u->song.progression.count,u->song.progression.count==1 ? "" : "S");
    else snprintf(buf,32,"%s",row==FOLLOW_ROW ? follow[h->follow] :
                  row==HARMONY_ROW ? mode[h->harmony] : row==ROLE_ROW ? role_name[h->role] : "OFF");
}

static const char *const chord_pitch[]={"C","C#","D","E~","E","F","F#","G","A~","A","B~","B"};
static const char *const degree_name[]={"I","~II","II","~III","III","IV","~V","V","~VI","VI","~VII","VII"};

// The bitmap font normally folds case. Reserve four glyphs for chord notation.
static void chord_label(char buf[32], int root, Chord c, bool numeral) {
    const char *suffix[]={"","m","*","7","MAJ7","m7","SUS2","SUS4"};
    const char *roman[]={"","","*","7","MAJ7","7","SUS2","SUS4"};
    snprintf(buf,32,"%s%s",numeral ? degree_name[c.degree] : chord_pitch[(root+c.degree)%12],
             numeral ? roman[c.quality] : suffix[c.quality]);
    if (numeral && (c.quality==MIN || c.quality==MIN7 || c.quality==DIMINISHED))
        for (char *p=buf; *p; p++) {
            if (*p=='I') *p='|';
            if (*p=='V') *p='^';
        }
    for (char *p=buf; *p; p++) if (*p=='m') *p='@';
}

static void chord_pair(SDL_Renderer *r, int x, int y, int width, int root, Chord c, bool focus) {
    char a[32], b[32];
    chord_label(a,root,c,true);
    chord_label(b,root,c,false);
    int scale=18*(int)(strlen(a)+strlen(b)+1)>width ? 2 : 3;
    text(r,x,y,scale,focus ? BG : TEXT,"%s",a);
    text(r,x+width-6*scale*(int)strlen(b),y,scale,focus ? BG : MINT,"%s",b);
}

static void chord_editor(const UI *u, SDL_Renderer *r) {
    const Progression *p=&u->song.progression;
    int bars=0;
    for (int i=0; i<p->count; i++) bars+=p->chord[i].bars;
    text(r,25,46,3,TEXT,"CHORDS");
    rect(r,24,91,235,53,u->chord<0 ? MINT : LINE);
    text(r,55,107,3,u->chord<0 ? BG : MINT,"X  PRESETS");
    if (bars) text(r,304,107,3,MUTED,"%d / 16     %d BAR LOOP",p->count,bars);
    else text(r,304,107,3,MUTED,"OFF   /   A TO ADD A CHORD");
    text(r,842,107,3,BLUE,"KEY %s",chord_pitch[u->song.root%12]);
    for (int i=0; i<CHORDS; i++) {
        int x=24+246*(i%4), y=165+109*(i/4);
        bool focus=u->chord==i, now=u->playing && i==u->live.chord && i<p->count;
        rect(r,x,y,236,99,focus ? MINT : i<p->count ? PANEL : 0x151f30);
        text(r,x+15,y+15,2,focus ? BG : DIM,"%02d",i+1);
        if (now) {
            rect(r,x+51,y+8,57,27,GOLD);
            text(r,x+62,y+15,2,BG,"NOW");
        }
        if (i<p->count) {
            int len=p->chord[i].bars;
            text(r,x+144,y+15,2,focus ? BG : MUTED,"%d BAR%s",len,len==1 ? "" : "S");
            chord_pair(r,x+15,y+54,206,u->song.root,p->chord[i],focus);
        } else if (!i) text(r,x+15,y+54,3,focus ? BG : TEXT,"+ ADD");
    }
    text(r,28,626,3,MUTED,"SET %s / FOLLOW TO CHORD TO HEAR THE CHANGES","TOOL");
}

static const char *const quality_name[]={"MAJOR","MINOR","DIMINISHED","DOMINANT 7","MAJOR 7","MINOR 7","SUS 2","SUS 4"};

static void chord_picker(const UI *u, SDL_Renderer *r) {
    int degree=u->pick%12, q=u->pick/12, root=u->song.root;
    text(r,25,46,3,TEXT,"CHORD %02d",u->chord+1);
    text(r,27,99,2,MUTED,"LEFT / RIGHT   DEGREE IN %s",chord_pitch[root%12]);
    for (int i=0; i<12; i++) {
        int x=26+81*i;
        rect(r,x,131,76,88,i==degree ? MINT : PANEL);
        text(r,x+38-6*(int)strlen(degree_name[i]),147,2,i==degree ? BG : MUTED,"%s",degree_name[i]);
        const char *name=chord_pitch[(root+i)%12];
        text(r,x+38-9*(int)strlen(name),180,3,i==degree ? BG : TEXT,"%s",name);
    }
    text(r,27,246,2,MUTED,"UP / DOWN   QUALITY");
    const Progression *p=&u->song.progression;
    for (int j=0; j<QUALITIES; j++) {
        int x=26+492*(j/4), y=276+72*(j%4);
        bool active=j==q;
        rect(r,x,y,478,64,active ? MINT : PANEL);
        text(r,x+16,y+24,2,active ? BG : MUTED,"%s",quality_name[j]);
        if (p->count && p->chord[u->chord].degree==degree && p->chord[u->chord].quality==j)
            text(r,x+156,y+24,2,active ? BG : BLUE,"NOW");
        chord_pair(r,x+215,y+21,246,root,(Chord){degree,j,1},active);
    }
    const Scale *s=&chord_tones[q];
    for (int i=0; i<s->n; i++)
        text(r,491-68*(s->n-1)+136*i,597,6,BLUE,"%s",chord_pitch[(root+degree+s->semitone[i])%12]);
}

static const char *const progression_name[]={"POP","MINOR START","TURNAROUND","MINOR LOOP","12-BAR BLUES","MINOR CADENCE","ANDALUSIAN","I ONLY"};

static void progression_picker(const UI *u, SDL_Renderer *r) {
    text(r,25,46,3,TEXT,"PRESETS");
    for (int j=0; j<PROGRESSIONS; j++) {
        int x=26+492*(j%2), y=94+139*(j/2);
        const Progression *p=&progressions[j];
        bool active=u->pick==j;
        rect(r,x,y,478,128,active ? MINT : PANEL);
        text(r,x+18,y+16,2,active ? BG : BLUE,"%s",progression_name[j]);
        if (!memcmp(p,&u->song.progression,sizeof *p))
            text(r,x+414,y+16,2,active ? BG : BLUE,"NOW");
        for (int line=0; line<2; line++) {
            int scale=p->count>4 ? 2 : 3, spacing=p->count>4 ? 63 : 110;
            for (int i=0; i<p->count; i++) {
                char buf[32];
                chord_label(buf,u->song.root,p->chord[i],!line);
                text(r,x+18+i*spacing,y+47+40*line,scale,active ? BG : line ? MINT : TEXT,"%s",buf);
            }
        }
    }
}

static void tool_row(SDL_Renderer *r, bool small, int y, bool active, const char *name, const char *value) {
    if (small) {
        int split=334+12*(int)strlen(name)+12;
        rect(r,324,y-5,304,24,active ? MINT : PANEL);
        text(r,334,y,2,active ? BG : TEXT,"%s",name);
        text_fit(r,split,y,622-split,2,active ? BG : MINT,ALIGN_RIGHT,value);
    } else {
        text_fit(r,538,y+3,207,2,active ? MINT : MUTED,ALIGN_LEFT,name);
        cell(r,763,y,235,active,value);
    }
}

static const char *tool_name(int type) {
    return tool_info[type].title ? tool_info[type].title : tool_info[type].name;
}

static void source(const UI *u, SDL_Renderer *r) {
    const char *labels[]={"TOOL","INSTRUMENT","PHRASE LOCK","SIDES","SPIN RAD/S","GRAVITY",
        "BALLS","THRESHOLD","VELOCITY %","SPREAD OCT","TIMING","CHAOS","SPEED","NOTE RATE",
        "OCTAVES","DENSITY %","WING BASS","TWIN",
        "PLANETS","RATIO SET","SPREAD STEPS","PICKUPS","ECCENTRICITY","SWING",
        "COUNT","COUPLING","FREQ SPREAD","QUANTISE",
        "RULE","DENSITY","GENERATION","MAX NOTES","SEED PATTERN","AUTO RE-SEED",
        [N_BOBS]="COUNT","CYCLE","SPREAD STEPS","AMPLITUDE","DAMPING","TRIGGER",
        "ARM RATIO","MASS RATIO","START DEGREES","DAMPING","NOTES / SEC","TWIN",
        "DROPS / SEC","RIPPLE SPEED","STONES","LAYOUT","DAMPING","QUANTISE",
        "BOIDS","COHESION","SPEED","ZONES","ZONE HITS / SEC","QUANTISE",
        "RINGS","EDIT RING",[R_STEPS]="STEPS","HITS","ROTATION","NOTE DEGREE","VELOCITY","PROBABILITY","ACCENT",
        [BALL_COUNT]="BALLS","RESTITUTION","DROP HEIGHT","HEIGHT UNIT","RE-DROP","FLOOR TILT","ZONES","DRIFT / HIT",
        "BALL 1 DEGREE","BALL 2 DEGREE","BALL 3 DEGREE","BALL 4 DEGREE",
        [MAP_R]="R","RATE","OCTAVES","MODE","THRESHOLD %","PERIOD QUANTISE",
        [CELL_RULE]="RULE","WIDTH","RATE","MAX NOTES","EDGES","SEED","COLUMNS",
        [MASSES]="MASSES","TENSION","DAMPING","PLUCK POSITION","PLUCK RATE","PROBE POSITION",
        [MAGNETS]="MAGNETS","STRENGTH","FRICTION","RELEASE AFTER",
        [GRID_SIZE]="GRID","DROP RATE","DROP POSITION","MAX NOTES","PLAY BY",
        [BIRTH_RATE]="BIRTH RATE","PREDATION","CYCLE","PREY BALANCE","NOISE",
        [LEARN_MODE]="MODE","ORDER","TEMPERATURE","LEARN WINDOW","DENSITY","PAUSE",
        [HEAR_KIND]="SHOT BURSTS","LAUNCHES","MISSILE HITS","SMALL BLASTS","MID BLASTS","LARGE BLASTS",
        "STATION HITS","STATION LOST","GATE JUMPS",
        "CLOCK","AT THE END","SNAP","GRID","GAP","LONGEST","PITCH","RANGE","OCTAVE","DISTANCE","WIDTH",
        "FEEL","WEAKEST","ACCENT",
        [GEAR_WHEELS]="WHEELS","WHEEL 1 TEETH","WHEEL 2 TEETH","WHEEL 3 TEETH","WHEEL 4 TEETH",
        "WHEEL 1 NOTE","WHEEL 2 NOTE","WHEEL 3 NOTE","WHEEL 4 NOTE","ONE TOOTH","OCTAVE","LENGTH","MEETING ACCENT","PLAY BY",
        [PIN_BUMPERS]="BUMPERS","TABLE","SLOPE","BUMPER KICK","SKILL","QUANTISE","NEXT BALL","LONGEST BALL","RANGE","OCTAVE","CALLS",
        [PLANT_RULE]="RULE","BRANCHING","GROWS IN","THEN","STAYS FOR","TURN","BRANCH LIFT","SMALL CHANGES",
        "NOTE RATE","OCTAVE","LENGTH","SEEDLING",
        [RUN_ROWS]="ROWS","SWITCHES","FLIPS AFTER","ONE ROW","DROP EVERY","CHUTES","NOTES","SPREAD","OCTAVE","LENGTH","RARE ACCENT",
        [CUE_BALLS]="BALLS","SET UP","BREAK","NEXT ONE IS","AIM","POWER","ROLL","CUSHIONS","QUANTISE","BREAKS ON","RANGE","OCTAVE","LENGTH",
        [SKIN_FROM]="STRUCK BY","STRIKE EVERY","FORCE","OFF CENTRE","WANDER","CROSSES IN","RING","MARKERS","PLACES","HEARING",
        "QUANTISE","SPREAD","OCTAVE","LENGTH",
        [BOLT_SKY]="SKY","CHARGES IN","UNEVEN","STRIKES ON","ONE STEP","STEPS","BRANCHES","BRANCH LEVEL","JAGGED","RETURN STROKE","FLICKER",
        "RANGE","OCTAVE","LENGTH","RETURN LENGTH",
        [TIDE_MOON1]="MOON 1 ROUND","MOON 2 ROUND","MOON 2 PULL","MOON 2 AHEAD","WIND","MARKS","TOP MARK","PLAYS","QUANTISE","SPREAD","SPEED ACCENT",
        "OCTAVE","LENGTH",
        [SLIME_PLACES]="PLACES","FOOD SPOTS","FORAGERS","ONE CELL","FOLLOW TRAIL","TRAIL LASTS","FOOD MOVES","PLAY BY","SPREAD",
        "BUSY ACCENT","OCTAVE","LENGTH",
        [TUBE_COUNT]="TUBES","FILLS IN","SIZES APART","UNEVEN","INTO THE NEXT","SNAPS TO","POUR NOTE","SPREAD","FULL ACCENT","OCTAVE","LENGTH",
        "NOTES","SOUNDS","SOUND LEVEL","SOUND DETAIL","KNOCK",
        [SEA_WEATHER]="WEATHER","MOVES TO","IN BARS","WAVE EVERY","WAVE SIZE","WAVES IN A SET","WIND","ONE STEP","RANGE","BURST NOTES","OCTAVE","LENGTH",
        "NOTES","SOUNDS","SOUND LEVEL","SOUND DETAIL",
        [STORM_SKY]="SKY","DISTANCE","MOVES TO","IN BARS","CHARGES IN","UNEVEN","STRIKES ON","STEPS","RAIN","HUSH",
        "RANGE","OCTAVE","LENGTH","THUNDER LENGTH","NOTES","SOUNDS","SOUND LEVEL","SOUND DETAIL","THUNDER",
        [DNA_GENE]="DNA","START","LENGTH","SPEED","RANGE","SECOND VOICE","VOICE LEVEL","MUTATION","NEXT","HBB CODON 7"};
    const char *global[]={"SONG ROOT","SONG SCALE","SONG SEED","REC STEPS"};
    const char *timing[]={"FREE","1/16","1/32"}, *rate[]={"1/4","1/8","1/16"};
    const int *p=u->song.source[u->track].param;
    int type=p[SOURCE_TYPE], height=source_rows(type);
    const Scene *s=&u->live.scene[u->track];
    bool small=small_ui(u);
    if (small) rect(r,16,64,300,346,PANEL);
    else rect(r,26,86,480,570,PANEL);
    int left=small ? 28 : 63, middle=small ? 196 : 315, z=small ? 2 : 3;
    text(r,small ? 28 : 52,small ? 72 : 106,z,MINT,"T%d  %s",u->track+1,tool_name(type));
    if (!track_enabled(&u->song,u->track)) {
        text(r,left,middle,z,MUTED,"TRACK OFF");
        text(r,left,small ? 224 : 360,2,TEXT,small ? "A + RIGHT TO ENABLE" : "TRACK ROW   A + RIGHT TO ENABLE");
    } else if (!type && arpeg_enabled(&u->song,u->track)) {
        const Arpeggiator *a=u->song.arpeg+u->track;
        text(r,left,middle,z,TEXT,"ARPEG / %s",arpeg_inputs[a->input]);
        text(r,left,small ? 224 : 360,z,MINT,"%s  %s  %d%%",arpeg_modes[a->mode],arpeg_rates[a->rate],a->gate);
    } else if (!type) {
        int role=u->song.harmony[u->track].role;
        text(r,left,middle,z,TEXT,"%s",role ? role_name[role] : "PLAYS SEQUENCE LINKS");
    } else if (type<ORRERY && (s->type!=type || (!s->sides && type==TUMBLER) ||
                              (type==BUTTERFLY && !u->count[u->track])))
        text(r,left,small ? 216 : 347,z,MUTED,"START TO PLAY");
    else {
        if (small) ui_canvas(r,false);
        if (type>=ORRERY) tool_scene(u,r,u->track,264,362,true);
        else if (type==TUMBLER) polygon(r,s,264,362,208);
        else orbits(u,r,u->track,264,362,216,u->live.frame*0.15/RATE);
        if (small) ui_canvas(r,true);
    }
    if (u->recording) text(r,small ? 26 : 52,small ? 390 : 623,2,GOLD,"REC T%d   %d / %d STEPS",
                           u->rec_track+1,u->live.recorded,u->length);

    int total=height+source_extra(type)+2;
    int visible=tool_page_size(u);
    int top=u->cursor[SOURCE]>=visible ? u->cursor[SOURCE]+1-visible : 0;
    scrollbar(r,small ? 632 : 1008,small ? 66 : 98,small ? 336 : 555,top,visible,total);
    for (int row=top; row<total && row<top+visible; row++) {
        int y=small ? 71+26*(row-top) : 100+(total>16 ? 33 : 35)*(row-top);
        int field=source_field(u,row);
        bool active=!u->drawing && row==u->cursor[SOURCE];
        if (row==total-1) {
            tool_row(r,small,y,active,"RHYTHM",meters[u->song.rhythm.meter].name);
            continue;
        }
        if (arpeg_row(type,row)) {
            tool_row(r,small,y,active,"ARPEGGIATOR",arpeg_modes[u->song.arpeg[u->track].mode]);
            continue;
        }
        if (row>=height) {
            char value[32];
            int h=row==total-2 ? HARMONY_ROWS : row-height;
            harmony_value(u,h,value);
            tool_row(r,small,y,active,harmony_label[h],value);
            continue;
        }
        if (row==TRACK_ROW) {
            tool_row(r,small,y,active,"TRACK ON/OFF",track_enabled(&u->song,u->track) ? "ON" : "OFF");
            continue;
        }
        int i=row-(row>TRACK_ROW);
        int v=field>=0 ? p[field] : 0;
        char buf[32];
        if (type==LOOP && (row==LOOP_SAMPLE_ROW || field>=L_LENGTH)) {
            bool sample=row==LOOP_SAMPLE_ROW;
            if (sample) {
                const int *a=u->song.instrument[p[PATCH_ID]].param;
                snprintf(buf,sizeof buf,"%s",uses_sample(a[TYPE]) ? u->sampler.entry[a[SLOT]].name : "PICK");
            } else loop_value(u,field,v,buf);
            tool_row(r,small,y,active,sample ? "SAMPLE" : loop_label[field-L_LENGTH],buf);
            continue;
        }
        if (i==3) note_name(buf,sizeof buf,u->song.root);
        else if (i==4) snprintf(buf,sizeof buf,"%s",degree_mode(&u->song.tuning) ? tuning_name[u->song.tuning.id] : scale_info[u->song.scale].name);
        else if (i==5 || i==6) snprintf(buf,sizeof buf,"%d",i==5 ? u->song.seed : u->length);
        else if (field>=DNA_GENE) dna_value(u,field,buf,sizeof buf);
        else if (field==SOURCE_TYPE) snprintf(buf,sizeof buf,"%s",tool_info[v].name);
        else if (field==PATCH_ID) snprintf(buf,sizeof buf,"%02X %s",v,type_name[u->song.instrument[v].param[TYPE]]);
        else if (field==LOCK || field==BASS || field==TWIN || field==AUTO_SEED) snprintf(buf,sizeof buf,"%s",v ? "ON" : "OFF");
        else if (field==TIMING) snprintf(buf,sizeof buf,"%s",timing[v]);
        else if (field==DIVISION) snprintf(buf,sizeof buf,"%s",rate[v]);
        else if (field==SKIN_FROM && v==u->track+1) snprintf(buf,sizeof buf,"OWN = CLOCK");
        else if (field==PATTERN && p[DRAWN]) snprintf(buf,sizeof buf,"DRAWN");
        else if (ring_field(field)==DEGREE || (field>=BALL_1 && field<=BALL_4) || (field>=GEAR_NOTE && field<GEAR_RATE)) {
            char note[12];
            int octave=field>=GEAR_NOTE ? p[GEAR_OCTAVE]*u->song.tuning.n : 0;
            pitch_name(note,sizeof note,&u->song,wrap_note(&u->song,scale_note(&u->song,v)+octave));
            snprintf(buf,sizeof buf,"%d  %s",v,note);
        } else if (field==LAYOUT) {
            Source tmp=u->song.source[u->track];
            pond_layout(&tmp);
            if (memcmp(tmp.stone,u->song.source[u->track].stone,STONES)) snprintf(buf,sizeof buf,"CUSTOM");
            else source_value(buf,sizeof buf,field,v);
        } else source_value(buf,sizeof buf,field,v);
        tool_row(r,small,y,active,field<0 ? global[i-3] : labels[ring_field(field)],buf);
    }
}

static void matrix(const UI *u, SDL_Renderer *r) {
    const char *dest[]={"CUTOFF","RESONANCE","GAIN","PAN","PITCH","FM INDEX","WIDTH",
                        "SPIN","GRAVITY","CHAOS","SPEED","DLY SEND","ROOM SEND","DLY TIME",
                        "FEEDBACK","DLY TONE","DELAY OUT","DECAY","ROOM OUT","FILTER",
                        "BRIGHT","DAMPING","DRIVE","BODY","WAVE POS","DETUNE","SAW MIX",
                        "ROTARY","HARDNESS","GRAIN POS","DENSITY"};
    const char *shape[]={"SINE","TRIANGLE","SAW","SQUARE","S/H"};
    int row=u->cursor[MATRIX], col=u->mod_column;
    char buf[32];
    bool small=small_ui(u);
    if (small) text(r,13,73,2,MUTED,"#   TOOL          TRACK  DESTINATION  AMT   SIGNAL");
    else text(r,42,103,2,MUTED,"SLOT   TOOL              TRACK   DESTINATION       AMOUNT       SIGNAL");
    for (int i=0; i<MODS; i++) {
        int y=small ? 102+i*27 : 143+i*43;
        const int *m=u->song.mod[i];
        int src=m[FROM], axis=src-LFOS;
        if (row==i || !(i%2)) rect(r,small ? 9 : 26,y-(small ? 5 : 8),small ? 620 : 972,small ? 24 : 37,row==i ? LINE : PANEL);
        text(r,small ? 14 : 50,y,small ? 2 : 3,m[AMOUNT] ? BLUE : MUTED,"%d",i+1);
        if (src<LFOS) snprintf(buf,sizeof buf,"LFO %d",src+1);
        else if (src>=DNA_BASE) {
            int id=src-DNA_BASE;
            snprintf(buf,sizeof buf,"T%d DNA %s",1+id/DNA_SIGNALS,id%DNA_SIGNALS ? "WATER" : "POSITION");
        }
        else if (src>=WEATHER_BASE) {
            const char *signal[]={"WATER","KNOCK","WAVE","FOAM","CHARGE","FLASH"};
            int id=src-WEATHER_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/WEATHER_SIGNALS,signal[id%WEATHER_SIGNALS]);
        } else if (src>=NATURE_BASE) {
            const char *signal[]={"CHARGE","FLASH","WATER","CURRENT","SETTLED","PLACE"};
            int id=src-NATURE_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/NATURE_SIGNALS,signal[id%NATURE_SIGNALS]);
        } else if (src>=GAME_BASE) {
            const char *signal[]={"MARBLES","EXIT","ENERGY","ROLLING","SKIN","CENTRE"};
            int id=src-GAME_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/GAME_SIGNALS,signal[id%GAME_SIGNALS]);
        } else if (src>=MACHINE_BASE) {
            const char *signal[]={"CYCLE","MEETING","BALL Y","BALL SPEED","GROWTH","REACH"};
            int id=src-MACHINE_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/MACHINE_SIGNALS,signal[id%MACHINE_SIGNALS]);
        } else if (src>=BATTLE_BASE) {
            int id=src-BATTLE_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/BATTLE_SIGNALS,id%BATTLE_SIGNALS ? "BLOW" : "FIGHT");
        } else if (src>=DUET_BASE) {
            const char *signal[]={"PREY","PREDATORS","NOVELTY","DENSITY"};
            int id=src-DUET_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/DUET_SIGNALS,signal[id%DUET_SIGNALS]);
        } else if (src>=FORCE_BASE) {
            const char *signal[]={"SPRING","PROBE","NEAREST","SPEED","TOPPLES","FILL"};
            int id=src-FORCE_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/FORCE_SIGNALS,signal[id%FORCE_SIGNALS]);
        } else if (src>=MODEL_BASE) {
            const char *signal[]={"IMPACT","HEIGHT","MAP X","MAP R","LIVE","CHANGE"};
            int id=src-MODEL_BASE;
            snprintf(buf,sizeof buf,"T%d %s",1+id/MODEL_SIGNALS,signal[id%MODEL_SIGNALS]);
        } else if (src>=V6_INPUTS) {
            const char *signal[]={"W ALIGN","ANGLE","SIN 1","SIN 2","SPEED 1","SPEED 2","ENERGY",
                "DROPS","RIPPLES","DENSE","SPREAD","HEADING","PHASE 1","PHASE 2","PHASE 3","PHASE 4","HITS"};
            int id=src-V6_INPUTS;
            snprintf(buf,sizeof buf,"T%d %s",1+id/MOTION_SIGNALS,signal[id%MOTION_SIGNALS]);
        } else if (src>=V5_INPUTS) {
            const char *signal[]={"ALIGN","SYNC","PHASE","POP","BIRTHS","COLUMN"};
            int t=(src-V5_INPUTS)/SIGNALS, id=(src-V5_INPUTS)%SIGNALS;
            if (id<ALIGNMENT) snprintf(buf,sizeof buf,"T%d P%d %s",t+1,id/2+1,id%2 ? "COS" : "SIN");
            else snprintf(buf,sizeof buf,"T%d %s",t+1,signal[id-ALIGNMENT]);
        } else snprintf(buf,sizeof buf,"T%d %s%c",axis/6+1,axis%6>=3 ? "TWIN " : "","XYZ"[axis%3]);
        grid_cell(r,small,small ? 62 : 126,y,small ? 158 : 228,row==i && col==FROM,buf);
        if (bus_dest(m[DEST])) snprintf(buf,sizeof buf,"BUS");
        else snprintf(buf,sizeof buf,"T%d",m[TARGET]+1);
        grid_cell(r,small,small ? 232 : 360,y,small ? 54 : 72,row==i && col==TARGET,buf);
        grid_cell(r,small,small ? 312 : 461,y,small ? 130 : 195,row==i && col==DEST,dest[m[DEST]]);
        snprintf(buf,sizeof buf,"%+d",m[AMOUNT]);
        grid_cell(r,small,small ? 460 : 680,y,small ? 64 : 102,row==i && col==AMOUNT,buf);
        if (small) {
            int offset=u->live.input[src]*38;
            rect(r,539,y+5,82,4,LINE);
            rect(r,579,y,2,14,MUTED);
            rect(r,580+(offset<0 ? offset : 0),y+3,abs(offset),8,m[AMOUNT] ? MINT : MUTED);
            continue;
        }
        rect(r,823,y+8,146,4,LINE);
        rect(r,895,y,2,20,MUTED);
        int offset=u->live.input[src]*70;
        rect(r,896+(offset<0 ? offset : 0),y+5,abs(offset),10,m[AMOUNT] ? MINT : MUTED);
    }
    if (small) text(r,13,331,2,MUTED,"LFO SHAPE         FREE HZ      SYNC IN STEPS");
    else text(r,42,518,2,MUTED,"LFO    SHAPE             FREE HZ         SYNC IN STEPS");
    for (int i=0; i<LFOS; i++) {
        const int *p=u->song.lfo[i];
        int y=small ? 361+29*i : 561+47*i;
        text(r,small ? 14 : 50,y,small ? 2 : 3,BLUE,"%d",i+1);
        grid_cell(r,small,small ? 62 : 126,y,small ? 152 : 190,row==i+MODS && col==SHAPE,shape[p[SHAPE]]);
        snprintf(buf,sizeof buf,"%.2f",p[HZ100]*0.01);
        grid_cell(r,small,small ? 232 : 342,y,small ? 112 : 140,row==i+MODS && col==HZ100,buf);
        if (p[SYNC_STEPS]) snprintf(buf,sizeof buf,"%d",p[SYNC_STEPS]);
        else snprintf(buf,sizeof buf,"FREE");
        grid_cell(r,small,small ? 383 : 535,y,small ? 88 : 118,row==i+MODS && col==SYNC_STEPS,buf);
    }
    if (small) return;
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
        int tx=x+(t%4)*108, ty=y+150+45*(t/4);
        text(r,tx,ty,3,u->track==t ? MINT : TEXT,"T%d",t+1);
        text(r,tx+41,ty+4,2,(p.mute|p.solo)&bit ? GOLD : MUTED,
             "%s",!track_enabled(&u->song,t) ? "OFF" : p.mute&bit ? "MUTE" : p.solo&bit ? "SOLO" : "----");
    }
}

static const char *const division_name[]={"1/8","1/8 DOT","1/4","1/16","1/16 T","1/8 T","1/4 T","FREE MS"};
static const char *const verb_name[]={"ROOM","HALL"};
static const char *const comp_name[]={"OFF","GLUE","PUNCH","LOUD","CUSTOM"};
static const char *const comp_info[]={"BYPASS","2:1 / GENTLE BLEND","4:1 / LET ATTACKS THROUGH","8:1 / FAST AND DENSE"};
static const char *const pump_time[]={"FREE MS","1/16","1/8","1/4","1/2"};
static const char *const pump_curve[]={"LINEAR","FAST","SLOW"};
static const char *const key_name[]={"OFF","T1","T2","T3","T4","T5","T6","T7","T8","PULSE"};

static void gm_program(char *buf, size_t size, int pc) {
    static const char *const gm[129]={
        "KEEP", "GRAND PIANO", "BRIGHT PIANO", "ELEC GRAND", "HONKY TONK", "E.PIANO 1",
        "E.PIANO 2", "HARPSICHORD", "CLAVINET", "CELESTA", "GLOCKENSPIEL",
        "MUSIC BOX", "VIBRAPHONE", "MARIMBA", "XYLOPHONE", [17]="DRAWBAR ORGAN",
        [20]="CHURCH ORGAN", [25]="NYLON GUITAR", [33]="ACOUSTIC BASS", [41]="VIOLIN",
        [43]="CELLO", [47]="HARP", [49]="STRINGS 1", [50]="STRINGS 2", [53]="CHOIR AAHS",
        [57]="TRUMPET", [66]="ALTO SAX", [74]="FLUTE", [90]="WARM PAD"
    };
    if (pc) snprintf(buf,size,"%03d %s",pc,gm[pc] ? gm[pc] : "");
    else snprintf(buf,size,"%s",gm[0]);
}

static void compact_row(SDL_Renderer *r, int y, int h, int size, bool focus, const char *name, const char *value);

static void midi_page(const UI *u, SDL_Renderer *r) {
    color(r,BG);
    SDL_RenderClear(r);
    bool small=small_ui(u);
    int t=u->track, row=u->midi_row;
    const MidiRoute *a=u->song.midi+t;
    bool loop=u->song.source[t].param[SOURCE_TYPE]==LOOP;
    if (u->picker==MIDI_HELP) {
        static const char *const lines[]={
            "SONG MIDI OUT A / SEQUENCE SELECT + X",
            "L / R               CHOOSE TRACK",
            "DEVICE              SELECT THE USB PORT",
            "BOTH                LOCAL AND EXTERNAL",
            "MIDI                EXTERNAL ONLY",
            "CHANNEL             ONE PER TRACK",
            "GM PROGRAM          KEEP OR SEND 1-128",
            "CC7 / CC10          VOLUME / SOUND PAN",
            "DELAY               PER DEVICE IN MS",
            "CLOCK               24 TICKS PER BEAT",
            "MIDI THRU           FORWARD INPUT + PEDAL",
            "LEAVE THRU OFF TO PREVENT FEEDBACK",
            "LOOP PLAYS AUDIO ONLY",
            "ROUTING APPLIES TO THE WHOLE SONG",
            "START STOPS NOTES AND RELEASES PEDALS"
        };
        if (small) {
            for (unsigned i=0; i<SDL_arraysize(lines); i++)
                text(r,24,58+23*i,2,i==11 ? GOLD : TEXT,"%s",lines[i]);
            return;
        }
        text(r,36,46,3,TEXT,"MIDI HELP");
        rect(r,44,102,936,538,PANEL);
        for (unsigned i=0; i<SDL_arraysize(lines); i++)
            text(r,84,131+33*i,3,i==11 ? GOLD : TEXT,"%s",lines[i]);
        return;
    }
    if (u->picker!=MIDI_EDITOR) {
        bool port=u->picker==PORT_PICKER, channel=u->picker==CHANNEL_PICKER;
        text(r,36,46,3,TEXT,"%s",port ? "DEVICE" : channel ? "CHANNEL" : "GM PROGRAM");
        text(r,48,99,3,MUTED,"%s",port ? u->ports.count ? "ALSA CARD.PORT       RAW MIDI NODE" : "NO PORT FOUND / SCANNING" :
             channel ? "USE A SEPARATE CHANNEL FOR EACH TRACK" : "GENERAL MIDI / DEVICE SOUNDS MAY DIFFER");
        int n=port ? 1+u->ports.count : channel ? 16 : 129;
        int first=u->pick>4 ? u->pick-4 : 0;
        if (first+10>n) first=n>10 ? n-10 : 0;
        scrollbar(r,991,150,504,first,10,n);
        for (int i=first; i<n && i<first+10; i++) {
            int y=150+51*(i-first), ink=i==u->pick ? BG : TEXT;
            rect(r,42,y,940,45,u->pick==i ? MINT : PANEL);
            bool current;
            if (port) {
                const MidiPort *p=i ? u->ports.port+i-1 : NULL;
                text_fit(r,67,y+12,392,3,ink,ALIGN_LEFT,p ? p->id : "NONE");
                if (p) text_fit(r,479,y+12,380,3,ink,ALIGN_LEFT,p->node);
                current=p ? !strcmp(a->device,p->id) : !a->device[0];
            } else if (channel) {
                text(r,67,y+12,3,ink,"CHANNEL %02d",i+1);
                current=i+1==a->channel;
            } else {
                char name[32];
                gm_program(name,sizeof name,i);
                text(r,67,y+12,3,ink,"%s",name);
                current=i==a->program;
            }
            if (current) text(r,879,y+12,3,i==u->pick ? BG : BLUE,"NOW");
        }
        return;
    }
    static const char *const labels[]={"OUTPUT","DEVICE","CHANNEL","GM PROGRAM","DELAY","CLOCK OUT","MIDI THRU"};
    static const char *const mode[]={"INTERNAL","MIDI","BOTH"};
    static const char *const hint[]={"CHOOSE INTERNAL, MIDI OR BOTH","SELECT THE CARD AND PORT FOR THIS TRACK",
        "USE ONE CHANNEL PER TRACK ON EACH DEVICE","GENERAL MIDI / KEEP LEAVES THE SOUND ALONE",
        "POSITIVE DELAYS MIDI / NEGATIVE SENDS EARLIER","START, STOP AND 24 CLOCKS PER QUARTER NOTE",
        "FORWARDS KEYS AND PEDAL / WATCH FOR FEEDBACK"};
    if (!small) {
        text(r,36,46,3,TEXT,"MIDI OUT");
        text(r,45,101,4,MINT,"TRACK %d",t+1);
    }
    const MidiPort *port=NULL;
    for (int i=0; i<u->ports.count; i++)
        if (!strcmp(u->ports.port[i].id,a->device)) port=u->ports.port+i;
    const char *status=loop ? "LOOP / AUDIO ONLY" : !track_enabled(&u->song,t) ? "TRACK OFF" :
        midi_conflict(&u->song,t) ? "CHANNEL IN USE" : !*a->device ? "CHOOSE DEVICE" : !port ? "OFFLINE" :
        port->failed ? "OPEN ERROR" : port->open ? "CONNECTED" : "AVAILABLE";
    if (small) text(r,16,54,3,GOLD,"T%d   %s",t+1,status);
    else text(r,310,107,3,GOLD,"%s",status);
    if (port && !small) text_fit(r,704,111,270,2,MUTED,ALIGN_LEFT,port->node);
    for (int i=0; i<MIDI_ROWS; i++) {
        int y=160+59*i+(i>=MIDI_DELAY_ROW ? 22 : 0), ink=row==i ? BG : TEXT;
        char v[48];
        if (loop && i<=MIDI_PROGRAM_ROW) strcpy(v,"-");
        else if (i==MIDI_MODE_ROW) strcpy(v,mode[a->mode]);
        else if (i==MIDI_DEVICE_ROW) strcpy(v,*a->device ? a->device : "NONE");
        else if (i==MIDI_CHANNEL_ROW) snprintf(v,sizeof v,"%02d",a->channel);
        else if (i==MIDI_PROGRAM_ROW) gm_program(v,sizeof v,a->program);
        else if (i==MIDI_DELAY_ROW) snprintf(v,sizeof v,"%+d MS",midi_delay(u));
        else strcpy(v,(i==MIDI_CLOCK_ROW ? u->song.midi_clock : (int)atomic_load(&u->queue->output.thru)) ? "ON" : "OFF");
        if (small) {
            compact_row(r,88+42*i,38,3,i==row,labels[i],v);
            continue;
        }
        rect(r,40,y,944,52,i==row ? MINT : PANEL);
        text(r,63,y+16,3,ink,"%s",labels[i]);
        text_fit(r,389,y+16,i>=MIDI_DELAY_ROW ? 400 : 572,3,ink,ALIGN_LEFT,v);
        if (i>=MIDI_DELAY_ROW) text(r,810,y+19,2,i==row ? BG : MUTED,"%s",
            i==MIDI_DELAY_ROW ? "DEVICE" : i==MIDI_CLOCK_ROW ? "SONG" : "SESSION");
    }
    text(r,small ? 15 : 46,small ? 390 : 624,small ? 2 : 3,MUTED,"%s",loop && row<=MIDI_PROGRAM_ROW ? "LOOP TRACKS HAVE NO MIDI NOTES" : hint[row]);
}

static const char *amp_name(int id) {
    return !id ? "Off" : id>AMP_PRESETS ? "Custom" : preset[amp_sound[id-1]].name;
}

static void amp_info(char *line, size_t size, int id) {
    if (!id) snprintf(line,size,"BYPASS");
    else {
        const uint8_t *v=amp_preset[id-1].value;
        snprintf(line,size,"DRIVE %d / %s",v[AMP_DRIVE],v[AMP_CAB] ? "OPEN" : "4X12");
    }
}

static void fx_picker(const UI *u, SDL_Renderer *r) {
    int row=fx_picker_row(u);
    bool comp=row==FX_BASE+COMP_ON, pump=row==FX_BASE+PUMP_KEY;
    bool amp=row==AMP_ROW;
    int current=amp ? amp_choice(u->song.amp+u->track) : comp ? compressor_preset(&u->song) : fx_choice(&u->song,row);
    bool time=row==DELAY_TIME, verb=row==FX_BASE+REVERB;
    int n=amp ? AMP_PRESETS+1 : time ? SDL_arraysize(division_name) : verb ? 2 : comp ? COMP_PRESETS : pump ? TRACKS+1 : PULSE_KEY+1;
    const char *const *name=time ? division_name : verb ? verb_name : comp ? comp_name : key_name;
    int bpm=u->playing && (u->live.position>>16) ? (int)(u->live.position>>16) : u->song.bpm;
    color(r,BG);
    SDL_RenderClear(r);
    text(r,32,46,3,TEXT,"%s",amp ? "AMP PRESETS" : time ? "DELAY TIME" : verb ? "REVERB" : comp ? "COMPRESSOR" : pump ? "PUMP TRIGGER" : "DUCK TRIGGER");
    text(r,48,97,3,MUTED,"%s",amp ? "PAIR WITH THE SAME NAME ON SOUND" : time ? "T = TRIPLET    DOT = DOTTED" :
         comp ? "STEREO MIX / AUTO MAKEUP" : pump ? "THE TRIGGER KEEPS ITS LEVEL" :
         verb ? "USE REVERB SEND AND DECAY ON MIX" : "SET AMOUNT AND TURN ON DUCK FOR EACH TARGET");
    for (int i=0; i<n; i++) {
        int y=150+51*i, ink=u->pick==i ? BG : TEXT;
        rect(r,42,y,940,45,u->pick==i ? MINT : PANEL);
        text(r,67,y+12,3,ink,"%s",amp ? amp_name(i) : name[i]);
        if (amp) {
            char info[32];
            amp_info(info,sizeof info,i);
            text(r,350,y+12,3,ink,"%s",info);
        } else if (time) {
            static const int units[]={6,9,12,3,2,4,8,0};
            double ms=units[i] ? 5000.*units[i]/bpm : u->song.fx[FREE_MS];
            text(r,307,y+12,3,ink,"%6.1F MS   %s",ms,i==7 ? "FIXED" : "SYNC");
        } else if (comp) {
            text(r,260,y+12,3,ink,"%s",comp_info[i]);
        } else if (verb) {
            text(r,260,y+12,3,ink,"%s",i ? "WIDE TAIL / SIZE AND DAMPING" : "COMPACT / LIGHTER ON CPU");
        } else {
            text(r,260,y+12,3,ink,"%s",!i ? "NO DUCKING" : i==PULSE_KEY ? "SILENT QUARTER NOTES" :
                 !track_enabled(&u->song,i-1) ? "TRACK OFF" :
                 pump && !u->song.fx[PUMP_MODE] ? "NOTE ON" : "FOLLOW TRACK LEVEL");
        }
        if (i==current) text(r,879,y+12,3,u->pick==i ? BG : BLUE,"NOW");
    }
}

static void fx_take(const UI *u, SDL_Renderer *r, int x, int y, int stride) {
    text(r,x,y,3,u->writing ? GOLD : MINT,"%s   %d MOVES",u->writing ? "REC FX" : "FX PASS",u->song.automation.count);
    if (u->capture) text(r,x,y+stride,3,GOLD,"TAPE %5.1F SEC",u->live.captured/(double)RATE);
    else text(r,x,y+stride,3,MUTED,"TAPE READY");
    if (u->last_patch>=0) text(r,x,y+2*stride,3,BLUE,"SOUND %02X / %02X.WAV",u->last_patch,u->last_slot);
}

static void bus_page(const UI *u, SDL_Renderer *r, bool compact) {
    static const char *const labels[BUS_ROWS]={
        "DELAY TIME","FEEDBACK","TONE","DELAY OUT","DECAY","REVERB OUT","FILTER",
        "TO DELAY","TO REVERB","TAPE BARS",
        "FREE TIME","PING-PONG","REVERB","HALL SIZE","PRE-DELAY","DAMPING",
        "DUCK TRIGGER","AMOUNT","ATTACK","RELEASE","DUCK TRACK",
        "GLUE","LIMITER","WARMTH","LOW","MID","HIGH",
        "COMPRESSOR","AMOUNT","RATIO","ATTACK","RELEASE","MAKEUP","AUTO MAKEUP",
        "PUMP","TRIGGER","MODE","DUCK TRACK","DEPTH","RELEASE","FREE TIME","CURVE"
    };
    const Song *s=&u->song;
    int row=u->cursor[BUS];
    const int *first=fx_first;
    const char *title[]={"MIX","SPACE","DYNAMICS","COMP","PUMP"};
    int page=fx_group(row);
    int rows=first[page+1]-first[page];
    int stride=rows>9 ? 320/rows : 35;
    bool live=compact && u->layer;
    if (!compact) rect(r,26,86,468,574,PANEL);
    if (row>=AMP_ROW) {
        text(r,compact ? 20 : 52,compact ? 68 : 116,2,MINT,"AMP  /  TRACK %d",u->track+1);
        int count=amp_count(s);
        if (count>AMP_BUDGET)
            text(r,compact ? 370 : 281,compact ? 68 : 116,2,GOLD,"%d AMPS / CPU RISK",count);
        else text(r,compact ? 370 : 295,compact ? 68 : 116,2,BLUE,"PRE-SEND");
    } else for (int i=0,x=compact ? 20 : 52; i<5; i++) {
        int w=strlen(title[i])*12;
        text(r,x,compact ? 68 : 116,2,i==page ? MINT : MUTED,"%s",title[i]);
        if (i==page) rect(r,x,compact ? 86 : 141,w,3,MINT);
        x+=w+(compact ? 45 : 30);
    }
    if (live) {
        rect(r,12,95,616,222,PANEL);
        performance(u,r,112,100);
        fx_take(u,r,24,329,32);
        return;
    }
    if (row>=AMP_ROW) {
        static const char *const control[]={"PRESET","DRIVE","TIGHT","BASS","MID","TREBLE","VOICING","PRESENCE","CAB","OUTPUT"};
        const Amp *amp=s->amp+u->track;
        int id=amp_choice(amp);
        for (int i=0; i<=AMP_FIELDS; i++) {
            char buf[32];
            int k=i-1, v=i ? amp->value[k] : 0;
            bool active=row==AMP_ROW+i;
            if (!i) strcpy(buf,amp_name(id));
            else if (!id) strcpy(buf,"-");
            else if (k==AMP_CAB) strcpy(buf,v ? "Open Back" : "Closed 4x12");
            else if (k==AMP_OUTPUT) snprintf(buf,sizeof buf,"%d DB",-v);
            else snprintf(buf,sizeof buf,k==AMP_TIGHT ? "%d HZ" : "%d",v);
            if (compact) compact_row(r,94+stride*i,stride-2,3,active,control[i],buf);
            else {
                text(r,52,169+42*i,3,TEXT,"%s",control[i]);
                cell(r,223,169+42*i,248,active,buf);
            }
        }
    } else scrollbar(r,compact ? 632 : 499,compact ? 94 : 169,compact ? 318 : 436,first[page],rows,AMP_ROW);
    for (int i=first[page]; i<first[page+1] && i<AMP_ROW; i++) {
        int y=169+40*(i-first[page]);
        if (!page && i>=SEND_DELAY) y+=52;
        if (page==2 && i>=FX_BASE+GLUE) y+=20;
        int k=i-FX_BASE;
        int v=i<BUS_FIELDS ? s->bus[i] : i==TAPE_LENGTH ? u->bars :
              i>=SPACE_ROW ? s->fx[k] : s->send[u->track][i-SEND_DELAY];
        char buf[32];
        if (i==DELAY_TIME) snprintf(buf,sizeof buf,"%s",division_name[fx_choice(s,i)]);
        else if (i==FILTER && v) snprintf(buf,sizeof buf,"%s %d",v<0 ? "LP" : "HP",abs(v));
        else if (i==FX_BASE+REVERB) snprintf(buf,sizeof buf,"%s",verb_name[v]);
        else if (i==FX_BASE+DUCK_KEY || i==FX_BASE+PUMP_KEY) snprintf(buf,sizeof buf,"%s",key_name[v]);
        else if (i==FX_BASE+DUCK_MASK) snprintf(buf,sizeof buf,"T%d %s",u->track+1,v&(1<<u->track) ? "ON" : "OFF");
        else if (k==PUMP_MASK) snprintf(buf,sizeof buf,"T%d %s",u->track+1,
            s->fx[PUMP_KEY]==u->track+1 ? "KEY" : v&(1<<u->track) ? "ON" : "OFF");
        else if (k==PUMP_MODE) strcpy(buf,v ? "AUDIO" : "NOTE");
        else if (k==PUMP_TIME) strcpy(buf,pump_time[v]);
        else if (k==PUMP_CURVE) strcpy(buf,pump_curve[v]);
        else if (k==COMP_RATIO) snprintf(buf,sizeof buf,"%d:1",2<<v);
        else if (k==COMP_AMOUNT) snprintf(buf,sizeof buf,"%d DB",-v);
        else if (k==COMP_ATTACK || k==COMP_RELEASE || k==PUMP_MS) snprintf(buf,sizeof buf,"%d MS",v);
        else if (k==COMP_ON || k==COMP_AUTO || k==PUMP_ON || k==PING_PONG || k==LIMITER) snprintf(buf,sizeof buf,"%s",v ? "ON" : "OFF");
        else if ((k>=EQ_LOW && k<=EQ_HIGH) || k==COMP_MAKEUP) snprintf(buf,sizeof buf,"%+d DB",v);
        else if (i==SPACE_ROW || i==FX_BASE+PRE_DELAY || i==FX_BASE+DUCK_ATTACK || i==FX_BASE+DUCK_RELEASE)
            snprintf(buf,sizeof buf,"%d MS",v);
        else if (i==TAPE_LENGTH || i==FILTER) snprintf(buf,sizeof buf,"%d",v);
        else snprintf(buf,sizeof buf,"%d%%",v);
        if (compact) {
            char label[40];
            if (i==SEND_DELAY || i==SEND_ROOM) snprintf(label,sizeof label,"T%d %s",u->track+1,labels[i]);
            else strcpy(label,labels[i]);
            compact_row(r,94+stride*(i-first[page]),stride-2,3,row==i,label,buf);
            continue;
        }
        if (i==SEND_DELAY) text(r,52,y-47,3,MINT,"TRACK %d",u->track+1);
        if (i==FX_BASE+GLUE) rect(r,52,y-23,415,2,LINE);
        text(r,52,y,3,TEXT,"%s",labels[i]);
        cell(r,310,y,160,row==i,buf);
    }
    if (compact && page<3) return;
    if (page==1) {
        text(r,52,455,3,MINT,"DELAY %s",division_name[fx_choice(s,DELAY_TIME)]);
        text(r,52,500,2,MUTED,"SELECT FREE MS ON MIX FOR FREE TIME");
        text(r,52,553,3,MINT,"DECAY %d%%",s->bus[ROOM_DECAY]);
        text(r,52,598,2,MUTED,"SIZE PRE-DELAY AND DAMPING USE HALL");
    }
    if (page==3) {
        float db=u->live.reduction>0 ? -20*log10f(fmaxf(0.001f,1-u->live.reduction)) : 0;
        int x=compact ? 20 : 52, y=compact ? 378 : 524, w=compact ? 600 : 412;
        text(r,x,compact ? 348 : 480,3,MINT,"REDUCTION  %4.1F DB",db);
        rect(r,x,y,w,18,LINE);
        rect(r,x,y,(int)(w*fminf(db/24,1)),18,GOLD);
        if (compact) text(r,20,401,2,MUTED,"0           6           12          18          24");
        else {
            text(r,52,558,2,MUTED,"0       6       12      18      24");
            text(r,52,595,2,TEXT,"%s",s->fx[COMP_AUTO] ? "AUTO REPLACES MANUAL MAKEUP" : "AMOUNT SETS THE THRESHOLD");
        }
    } else if (page==4) {
        text(r,compact ? 22 : 52,compact ? 380 : 510,3,MINT,"TARGETS");
        for (int t=0; t<TRACKS; t++) {
            int ink=t+1==s->fx[PUMP_KEY] ? BLUE : s->fx[PUMP_MASK]&(1<<t) ? MINT : DIM;
            text(r,compact ? 180+t*56 : 52+t*52,compact ? 380 : 553,3,ink,"T%d",t+1);
        }
        if (!compact) text(r,52,595,2,TEXT,"%s",!s->fx[PUMP_KEY] ? "A ON TRIGGER TO CHOOSE A TRACK" :
             s->fx[PUMP_MODE] ? "BLUE KEY / FOLLOW AUDIO PEAKS" : "BLUE KEY / FOLLOW NOTE ONS");
    }
    if (compact) return;
    text(r,52,628,2,BLUE,"UP / DOWN   %d / %d   %d BPM",row>=AMP_ROW ? row-AMP_ROW+1 : row+1,row>=AMP_ROW ? AMP_FIELDS+1 : AMP_ROW,
         u->playing ? (int)(u->live.position>>16) : s->bpm);
    rect(r,512,86,486,327,PANEL);
    text(r,546,111,3,u->layer ? GOLD : MINT,"%s",u->layer ? "LIVE" : "PERFORMANCE");
    performance(u,r,546,166);
    fx_take(u,r,538,463,61);
}

static void export_page(const UI *u, SDL_Renderer *r) {
    const char *labels[]={"LENGTH","BARS","TIME","BITS","RATE HZ","STEMS","BPM MIN","BPM MAX"};
    const char *modes[]={"SONG","BARS","SECONDS","SCORE"};
    const int *v=u->song.output;
    int mode=v[LENGTH_MODE];
    rect(r,26,86,468,574,PANEL);
    text(r,52,112,3,MINT,"WAV EXPORT");
    text(r,52,165,3,TEXT,"PRESET");
    cell(r,260,165,215,u->cursor[EXPORT]==EXPORT_FIELDS,"STANDARD");
    for (int i=0; i<EXPORT_FIELDS; i++) {
        int y=217+52*i, a=v[i];
        char buf[32];
        if (i==LENGTH_MODE) snprintf(buf,sizeof buf,"%s",modes[a]);
        else if (i==CENTISECONDS) snprintf(buf,sizeof buf,"%dM%02d.%02dS",a/6000,a/100%60,a%100);
        else if (i==STEMS) snprintf(buf,sizeof buf,"%s",a ? "ON" : "OFF");
        else snprintf(buf,sizeof buf,"%d",i==BIT_DEPTH ? a ? 24 : 16 : i==SAMPLE_RATE ? a ? 44100 : RATE : a);
        bool dim=(i>=BPM_MIN && mode!=SCORE) || (i==BARS && mode!=BY_BARS) || (i==CENTISECONDS && mode<BY_TIME);
        text(r,52,y,3,dim ? MUTED : TEXT,"%s",labels[i]);
        cell(r,260,y,215,u->cursor[EXPORT]==i,buf);
    }

    Plan p;
    if (!export_plan(&u->song,0,&p)) { text(r,543,126,3,GOLD,"TOO LONG FOR WAV"); return; }
    text(r,542,111,3,MINT,"RENDER PLAN");
    text(r,542,169,4,TEXT,"%.3F S",p.frames/(double)p.rate);
    text(r,542,224,3,MUTED,"%u FRAMES",p.frames);
    if (!p.arranged && u->song.output[LENGTH_MODE]==WHOLE_SONG && song_bars(&u->song)*STEPS%bar_steps(&u->song))
        text(r,542,277,3,TEXT,"%d STEPS",song_bars(&u->song)*STEPS);
    else if (p.bars) text(r,542,277,3,TEXT,"%d BARS",p.bars);
    if (p.arranged) text(r,542,330,3,BLUE,"+ %d S TAIL",TAIL_SECONDS);
    if (p.score) {
        text(r,542,330,3,BLUE,"%d BPM",p.bpm);
        text(r,542,383,3,BLUE,"%.3F S TAIL",p.frames/(double)p.rate-p.music/(double)RATE);
    }
    int count=0;
    for (int t=0; t<TRACKS; t++) if (export_tracks(&u->song)&(1<<t)) count++;
    if (p.stems) text(r,542,447,2,MUTED,"MASTER + %d DRY TRACKS",count);
    else text(r,542,447,2,MUTED,"STEREO MASTER");
    int n=atomic_load(&u->job.progress);
    if (u->job.pending) {
        text(r,542,512,3,GOLD,"RENDERING %d%%",n);
        text(r,542,617,2,TEXT,"%s",u->job.path);
    }
    rect(r,542,565,420,16,LINE);
    if (n>0) rect(r,542,565,n*420/100,16,MINT);
}

static void sidebar(const UI *u, SDL_Renderer *r, unsigned pos) {
    grid(u,r,pos);
    rect(r,660,86,338,579,PANEL);
    text(r,685,110,3,MINT,"%s",u->playing ? (u->looping ? "LOOP" : "PLAY") : "STOP");
    text(r,845,115,2,TEXT,"%d BPM",u->playing ? (int)(pos>>16) : u->song.bpm);
    if (u->playing && (u->screen==CHAIN || u->screen==PHRASE)) pos=u->live.local[u->track];
    text(r,685,158,2,MUTED,"ROW    CHAIN    STEP");
    text(r,685,190,3,GOLD,"%02X   %02X    %02X",(pos>>8)&255,(pos>>4)&15,pos&15);
    text(r,685,253,2,MUTED,"TRACK %d    INST %02X",u->track+1,selected_instrument(u));
    const int *p=u->song.instrument[selected_instrument(u)].param;
    text(r,685,286,3,TEXT,"%s",type_name[p[TYPE]]);
    const char *folder=u->song.instrument[selected_instrument(u)].folder;
    if (*folder) {
        int id=map_find(u->bank,folder);
        text(r,685,322,2,GOLD,"%s  %s",folder,id==EMPTY ? "MISSING" : "READY");
    } else if (uses_sample(p[TYPE])) {
        int slot=p[SLOT];
        if (slot>=SAMPLES) text(r,685,322,2,GOLD,"PACK %02X.WAV %s",slot-SAMPLES,u->bank->pack ? "READY" : "MISSING");
        else text(r,685,322,2,GOLD,"%02X.WAV %s",slot,u->bank->slot[slot].pcm ? "READY" : "MISSING");
    }
    if (u->screen==PHRASE) {
        text(r,685,370,2,MUTED,"ARP XY    PIT / VOL +/-");
        text(r,685,402,2,MUTED,"RTR 1-5   CUT 0-5");
        text(r,685,434,2,MUTED,"BPM 40-300   GAT TICKS");
    } else {
        char label[16];
        text(r,685,434,2,BLUE,"FILE %s",file_label(u->file,label,sizeof label));
    }
    text(r,685,477,2,MINT,"%s   %s    T%d %s",meters[u->song.rhythm.meter].name,
         meters[u->song.rhythm.meter].group[u->song.rhythm.group],u->track+1,speed_names[u->song.feel[u->track].speed]);
    if (u->screen==PHRASE && degree_mode(&u->song.tuning)) {
        char root[12];
        note_name(root,sizeof root,u->song.root);
        text(r,685,592,2,BLUE,"%s   %d HZ",tuning_name[u->song.tuning.id],u->song.tuning.hz);
        text(r,685,625,2,TEXT,"+0 = %s   PERIOD %d",root,u->song.tuning.n);
    }
}

static const char *const tabs[SCREENS]={"PLAY","SOUND","TOOL","SAMPLE","SONG","ARRANGE","SEQUENCE","CHAIN","PHRASE","MODS","FX","VIEW","EXPORT"};
static const int accents[]={MINT,BLUE,0xff99c7,0xe0a6ff,0xff9985,0x71dafa,0xb5eb77,0xffa9d3};

static void pattern(const UI *u, SDL_Renderer *r, int t, int x, int y, int accent, int step) {
    int c=u->song.order[u->playing && step>=0 ? (u->live.local[t]>>8)&255 : 0][t];
    int p=c==EMPTY ? EMPTY : u->song.chain[c][u->playing && step>=0 ? (u->live.local[t]>>4)&15 : 0];
    for (int i=0; i<STEPS; i++) {
        int height=6;
        for (int k=0; p!=EMPTY && k<VOICES; k++) {
            const Step *f=&u->song.phrase[p][i][k];
            if ((unsigned)f->note<OFF) height+=8+f->level/5;
        }
        if (height>94) height=94;
        bool now=i==step;
        rect(r,x+i*9,y-height/2,6,height,now ? TEXT : height>6 ? accent : LINE);
        if (now) rect(r,x+i*9,y+54,6,5,TEXT);
    }
    if (p==EMPTY) text(r,x,y-36,3,MUTED,"NO NOTES");
}

static const char *const group_name[]={"WRITE","CHAOS","PHYSICS","RHYTHM","TEXTURE","WEATHER"};
static const int group_ink[]={0x72dbed,0xff99c7,BLUE,0xb5eb77,0xc5a4ff,0xffc27a};

// List distinct tags in the order they appear on this page.
static void page_groups(int first, char label[64]) {
    unsigned seen=0;
    *label=0;
    for (int i=first; i<first+PICK_PAGE && i<SOURCES; i++) {
        int g=tool_info[pick_order[i]].group;
        if (seen&(1u<<g)) continue;
        size_t len=strlen(label);
        snprintf(label+len,64-len,"%s%s",seen ? " / " : "",group_name[g]);
        seen|=1u<<g;
    }
}

// The picker uses the same small drawings as PLAY. A short illustrative
// loop also works with the transport stopped or audition disabled.
static void miniature(const UI *u, SDL_Renderer *r, int type, int x, int y, double time, bool active) {
    int t=u->track;
    const int *p=u->song.source[t].param;
    Scene demo={0};
    const Scene *s=&u->live.scene[t];
    bool live=active && u->playing && u->prefs.preview && s->type==type && track_enabled(&u->song,t);
    if (!live) s=active ? &demo : NULL;
    switch (type) {
    case PHRASE_SOURCE:
        pattern(u,r,t,x-72,y,MINT,!active ? EMPTY : live ? (int)(u->live.position&15) : (int)(time*7)%16);
        break;
    case BUTTERFLY:
        orbits(u,r,t,x,y,55,time*0.55);
        break;
    case DOUBLE_PENDULUM:
        demo.pair[0]=(DoubleBob){1.8*sin(time*2.1+1),2.8*sin(time*3.5),0,0};
        arms(u,r,t,s,x,y,false);
        break;
    case TUMBLER:
        if (!s || !s->sides) {
            demo.sides=p[N_SIDES];
            demo.angle=time*0.7;
            demo.count=p[N_BALLS];
            for (int i=0; i<demo.count; i++) {
                demo.x[i]=100*sin(time*2+i*2.4);
                demo.y[i]=105*cos(time*4+i*1.6);
            }
            s=&demo;
        }
        polygon(r,s,x,y,54);
        break;
    case PENDULUMS:
        for (int i=0; i<p[N_BOBS]; i++) demo.swing[i]=0.8*sin(time*3+i*0.56);
        wave_row(r,p,s,x,y,false);
        break;
    case ORRERY:
        for (int i=0; i<p[N_PLANETS]; i++) demo.phase[i]=i*0.19+time*(0.4+i*0.08);
        planets(r,p,s,x,y,false);
        break;
    case RINGS:
        for (int i=0; i<p[N_RINGS]; i++) demo.phase[i]=time*7/p[R_STEPS+i*RING_FIELDS];
        loops(r,p,s,x,y,false);
        break;
    case FIREFLIES:
        for (int i=0; i<p[N_FLIES]; i++) demo.glow[i]=fmax(0,sin(i*1.7+time*5));
        swarm(r,p,s,x,y-3,false,time);
        break;
    case RAIN:
        demo.count=4;
        for (int i=0; i<4; i++) demo.wave[i]=(Ripple){0.4+i*0.43,0.35+0.3*(i%2),fmod(time*0.38+i*0.2,0.8)};
        pond(u,r,t,s,x,y,false);
        break;
    case SWARM:
        for (int i=0; i<p[N_BOIDS]; i++)
            demo.flock[i]=(Boid){0.5+0.38*sin(time+i*2.4),0.5+0.37*cos(time+i*3.1),cos(time+i*2.4),-sin(time+i*3.1)};
        birds(u,r,t,s,x,y,false);
        break;
    case LIFE:
        if (s==&demo) {
            life_seed(&u->song,t,0,demo.cells);
            demo.column=(int)(time*7)%16;
        }
        garden(u,r,t,s,x,y,false);
        break;
    case PREDATOR_PREY:
        populations(r,live ? s : NULL,x,y,false,time);
        break;
    case MARKOV:
        piano_roll(r,NULL,live && s->prediction.count ? s : NULL,x,y,false,time);
        break;
    case BATTLE:
        fight(live ? u : NULL,r,p,live ? s : NULL,x,y,false,time);
        break;
    case GEARS: case PINBALL: case PLANT:
        machine_miniature(u,r,type,t,live ? s : NULL,x,y,time);
        break;
    case MARBLES: case BILLIARDS: case DRUM_SKIN:
        game_miniature(u,r,type,t,live ? s : NULL,x,y,time);
        break;
    case LIGHTNING: case TIDES: case SLIME:
        nature_miniature(u,r,type,t,live ? s : NULL,x,y,time);
        break;
    case DNA: dna_scene(u,r,t,live ? s : NULL,x,y,false,time); break;
    case BAMBOO: case SEASHORE: case THUNDERSTORM:
        weather_miniature(u,r,type,t,live ? s : NULL,x,y,time);
        break;
    case BOUNCING_BALL: case LOGISTIC: case AUTOMATON:
    case SPRING_CHAIN: case MAGNET_PENDULUM: case SANDPILE:
        if (live) model_scene(r,type,p,s,x,y,false);
        else model_miniature(r,type,p,x,y,time);
        break;
    case LOOP: {
        SDL_Rect bars[72];
        for (int j=0; j<72; j++) {
            int h=3+fabs(sin(j*0.37)*cos(j*1.3))*40;
            bars[j]=(SDL_Rect){x-72+2*j,y-h,1,2*h};
        }
        color(r,MINT);
        SDL_RenderFillRects(r,bars,72);
        rect(r,x-72+(active ? (int)(time*62)%144 : 47),y-46,3,92,GOLD);
        break;
    }
    }
}

static void pick_tile(const UI *u, SDL_Renderer *r, int i, bool active) {
    int type=pick_order[i], g=tool_info[type].group;
    int x=22+i%4*248,y=100+i%PICK_PAGE/4*250;
    rect(r,x,y,236,234,active ? MINT : LINE);
    int edge=active ? 4 : 2;
    rect(r,x+edge,y+edge,236-2*edge,234-2*edge,active ? 0x263951 : PANEL);
    text(r,x+13,y+15,2,group_ink[g],"%s",group_name[g]);
    miniature(u,r,type,x+118,y+110,active ? SDL_GetTicks()*0.001 : 0,active);
    if (active) rect(r,x+4,y+189,228,41,MINT);
    text_fit(r,x+8,y+202,220,2,active ? BG : TEXT,ALIGN_CENTRE,tool_name(type));
}

static void pick_background(const UI *u, SDL_Renderer *r, int first) {
    color(r,BG);
    SDL_RenderClear(r);
    for (int i=first; i<first+PICK_PAGE && i<SOURCES; i++) pick_tile(u,r,i,false);
}

// Spell seven-note scales by letter, including raised fourths and leading
// tones. Use common enharmonics for other collections and double accidentals.
static void scale_notes(char out[36], int root, int id) {
    static const char *const pitch[]={"C","C#","D","Eb","E","F","F#","G","Ab","A","Bb","B"};
    static const int natural[]={0,2,4,5,7,9,11};
    const Scale *scale=&scales[id];
    static const char letters[]="CDEFGAB";
    int first=strchr(letters,pitch[root%12][0])-letters;
    for (int i=0; i<scale->n; i++) {
        int key=(root+scale->semitone[i])%12, letter=(first+i)%7;
        int shift=(key-natural[letter]+18)%12-6;
        if (i) *out++=' ';
        if (scale->n==7 && abs(shift)<=1) {
            *out++=letters[letter];
            if (shift) *out++=shift>0 ? '#' : 'b';
        } else {
            const char *name=pitch[key];
            while (*name) *out++=*name++;
        }
    }
    *out=0;
}

enum { SCALE_TOP=82, GROUP_HEIGHT=76, GRID_HEIGHT=SCALE_GROUPS*GROUP_HEIGHT };
static const int scale_tint[]={MINT,BLUE,0xff99c7,0xb5eb77,0xc5a4ff,0x72dbed};

static const SceneState *scale_scene(const UI *u) {
    const Arrangement *a=&u->song.arrangement;
    return u->picker==KEY_SCALE_PICKER ? &a->scene[a->order[u->block]].state : NULL;
}

static void scale_tiles(SDL_Renderer *r, int top, const UI *u, bool cached) {
    static const char *const group[]={"BASIC","MODES","MINOR COLOURS","PENTATONIC + BLUES",
                                      "JAPAN + GAMELAN","SYMMETRIC"};
    for (int i=0; i<SCALE_GROUPS; i++) {
        const ScaleGroup *g=scale_groups+i;
        int y=top+GROUP_HEIGHT*i, tint=scale_tint[i];
        if (!cached) text(r,22,y,2,tint,"%s",group[i]);
        for (int j=0; j<g->count; j++) {
            int id=g->id[j], x=22+990*j/g->count, w=990/g->count-10;
            bool active=u && u->pick==id;
            if (!cached || active) {
                const char *name=scale_info[id].name;
                rect(r,x,y+20,w,46,active ? MINT : PANEL);
                if (!active) rect(r,x,y+20,3,46,tint);
                int size=(int)strlen(name)*18>w-16 ? 2 : 3;
                text_fit(r,x+8,y+20+(46-7*size)/2,w-16,size,active ? BG : TEXT,ALIGN_CENTRE,name);
            }
            if (u && (scale_scene(u) ? scale_scene(u)->scale : u->song.scale)==id) {
                rect(r,x+w-50,y-1,50,21,TEXT);
                text(r,x+w-42,y+2,2,BG,"NOW");
            }
        }
    }
}

// Build the fixed illustrations once before opening audio. Upload a
// regular opaque texture so this also works without GPU render targets.
static SDL_Texture *picker_grid[PICK_PAGES], *scale_grid, *view_grid;
static SDL_Renderer *picker_owner;

void ui_prepare_picker(SDL_Renderer *r) {
    UI *demo=calloc(1,sizeof *demo);
    if (!demo) return;
    demo->picker=SOURCE_PICKER;
    demo->song.source[0]=default_source;
    demo->song.source[0].param[N_BALLS]=5;
    demo->song.enabled=3;
    for (int i=0; i<STEPS; i++) {
        for (int k=0; k<VOICES; k++) demo->song.phrase[0][i][k]=empty_step;
        if (i%3) demo->song.phrase[0][i][0]=make_step(60,0,40+i*4,NONE,0,0);
    }
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    if (!surface) { free(demo); return; }
    SDL_Renderer *canvas=SDL_CreateSoftwareRenderer(surface);
    if (canvas) {
        SDL_SetSurfaceBlendMode(surface,SDL_BLENDMODE_NONE);
        for (int page=0; page<PICK_PAGES; page++) {
            pick_background(demo,canvas,page*PICK_PAGE);
            SDL_RenderPresent(canvas);
            picker_grid[page]=SDL_CreateTextureFromSurface(r,surface);
        }
        color(canvas,BG);
        SDL_RenderClear(canvas);
        scale_tiles(canvas,0,NULL,false);
        SDL_RenderPresent(canvas);
        SDL_DestroyRenderer(canvas);
        scale_grid=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STATIC,1024,GRID_HEIGHT);
        if (scale_grid) SDL_SetTextureBlendMode(scale_grid,SDL_BLENDMODE_NONE);
        if (scale_grid && SDL_UpdateTexture(scale_grid,NULL,surface->pixels,surface->pitch)) {
            SDL_DestroyTexture(scale_grid);
            scale_grid=NULL;
        }
        view_grid=SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,FREQS,HISTORY_ROWS);
        picker_owner=r;
    }
    free(demo);
    SDL_FreeSurface(surface);
}

static const char *const reference_name[]={"C","C#","D","D#","E","F","F#","G","G#","A","A#","B"};
static const char *const tuning_info[]={
        "12 EQUAL STEPS / STANDARD","5-LIMIT / PURE MAJOR TRIAD","5-LIMIT / 16/9 SEVENTH",
        "CHAIN OF PURE FIFTHS","NARROW FIFTHS / PURE THIRDS",
        "7 STEPS / NEUTRAL THIRD","7 STEPS / NEUTRAL SECOND","7 STEPS / RAST ABOVE FOURTH",
        "5 STEPS / GAMELAN RATIOS","7 STEPS / GAMELAN RATIOS","19 EQUAL STEPS PER OCTAVE",
        "24 STEPS / QUARTER TONES","13 EQUAL STEPS TO 3/1","SAVED IN SONG",
        "FOUR NARROW FIFTHS","PURE MAJOR THIRD","F TO B NARROW","C TO F# NARROW"
    };

static void tuning_picker(const UI *u, SDL_Renderer *r) {
    const TuningList *list=&u->tunings;
    int first=first_file(list), count=first+list->files;
    int top=u->pick-4;
    if (top>count-9) top=count-9;
    if (top<0) top=0;
    color(r,BG);
    SDL_RenderClear(r);
    text(r,32,46,3,TEXT,"TUNING");
    text(r,203,46,3,MUTED,"%s",list->scene ? "SCENE" : "SONG");
    text(r,44,97,4,BLUE,"A4   %d HZ",list->hz);
    if (well_row(u->pick)) text(r,756,46,3,BLUE,"X REF %s",reference_name[list->reference]);
    text(r,420,104,2,MUTED,well_row(u->pick) ? "L FROM 440   BAROQUE 415" : "L/R   415   432   440   442");
    scrollbar(r,992,156,435,top,9,count);
    for (int j=0; j<9; j++) {
        int i=top+j, y=156+49*j;
        bool focus=i==u->pick;
        rect(r,42,y,940,43,focus ? MINT : PANEL);
        int ink=focus ? BG : TEXT;
        text(r,60,y+12,3,ink,"%s",i<first ? tuning_name[tuning_id(i)] : "SCALA FILE");
        text_fit(r,372,y+12,506,3,focus ? BG : MUTED,ALIGN_LEFT,i<first ? tuning_info[tuning_id(i)] : list->file[i-first]);
        if (i==tuning_row(list->current.id)) text(r,896,y+12,3,focus ? BG : BLUE,"NOW");
    }
    text(r,46,624,3,MUTED,"%s",u->pick>=first ? "A IMPORTS FROM SONGS / SAVED WITH SONG" :
              (tuning_id(u->pick)==SCALA ? degree_mode(&list->current) : u->pick>=RAST+4) ? "TABLE DEGREES REPLACE THE SCALE" : "USES THE SELECTED SONG SCALE");
    text(r,855,625,3,TEXT,"%2d/%d",u->pick+1,count);
}

static void scale_picker(const UI *u, SDL_Renderer *r) {
    rect(r,0,0,1024,SCALE_TOP,BG);
    rect(r,0,SCALE_TOP+GRID_HEIGHT,1024,678-SCALE_TOP-GRID_HEIGHT,BG);
    SDL_Rect area={0,SCALE_TOP,1024,GRID_HEIGHT};
    bool cached=picker_owner==r && scale_grid && !SDL_RenderCopy(r,scale_grid,NULL,&area);
    if (!cached) rect(r,0,SCALE_TOP,1024,GRID_HEIGHT,BG);
    scale_tiles(r,SCALE_TOP,u,cached);
    text(r,25,46,3,TEXT,"SCALE");
    text(r,143,49,2,MUTED,"%s",scale_scene(u) ? "SCENE" : tabs[u->screen]);
    const Tuning *a=scale_scene(u) ? &scale_scene(u)->tuning : &u->song.tuning;
    text(r,263,49,2,BLUE,"%s  %d HZ",tuning_name[a->id],a->hz);
    if (degree_mode(a)) {
        text(r,62,565,4,TEXT,"%d DEGREES   /   %.1F CENT PERIOD",a->n,a->cents[a->n]);
        text(r,62,620,3,GOLD,"TUNING OVERRIDES SCALE   /   X TO CHANGE");
        return;
    }
    char notes[36];
    scale_notes(notes,scale_scene(u) ? scale_scene(u)->root : u->song.root,u->pick);
    for (char *c=notes; *c; c++) if (*c=='b') *c='~';
    int size=strlen(notes)>26 ? 5 : 6;
    text(r,512-3*size*(int)strlen(notes),560,size,TEXT,"%s",notes);
    const char *mood=scale_info[u->pick].mood;
    text(r,512-12*(int)strlen(mood),625,4,MUTED,"%s",mood);
}

static void picker(const UI *u, SDL_Renderer *r) {
    int page=u->pick/PICK_PAGE, first=page*PICK_PAGE;
    SDL_Texture *grid=picker_grid[page];
    if (picker_owner!=r || !grid || SDL_RenderCopy(r,grid,NULL,NULL)) pick_background(u,r,first);
    char groups[64];
    page_groups(first,groups);
    pick_tile(u,r,u->pick,true);
    int current=u->song.source[u->track].param[SOURCE_TYPE];
    for (int i=first; i<first+PICK_PAGE && i<SOURCES; i++) if (pick_order[i]==current) {
        int x=22+i%4*248,y=100+i%PICK_PAGE/4*250;
        rect(r,x+177,y+10,49,24,TEXT);
        text(r,x+185,y+15,2,BG,"NOW");
    }
    text(r,25,46,3,TEXT,"T%d TOOL",u->track+1);
    text(r,198,50,2,MINT,"%d/%d   %s",page+1,PICK_PAGES,groups);
    scrollbar(r,1008,100,484,page,1,PICK_PAGES);
    const char *label=tool_info[pick_order[u->pick]].about;
    int size=strlen(label)>41 ? 3 : 4;
    text(r,512-3*size*(int)strlen(label),630,size,TEXT,"%s",label);
}

static const char *sound_label(const UI *u, const Instrument *a) {
    int mine=my_sound_index(u,a);
    if (mine!=EMPTY) return u->selection[a-u->song.instrument].fallback ? "TRIANGLE" : u->sounds.item[mine].name;
    if (*a->folder) return a->folder;
    int slot=a->param[SLOT];
    if (slot<SAMPLES && uses_sample(a->param[TYPE]) && u->sampler.entry[slot].name[0] && preset_id(a)==EMPTY) {
        static char label[NAME_LEN+5];
        snprintf(label,sizeof label,"REC %s",u->sampler.entry[slot].name);
        return label;
    }
    return preset_name(a);
}

static void tile_scene(const UI *u, SDL_Renderer *r, int t, int cx, int cy) {
    const int *p=u->song.source[t].param;
    int type=p[SOURCE_TYPE], accent=accents[t];
    if (type>=ORRERY) tool_scene(u,r,t,cx,cy,false);
    else if (type==BUTTERFLY) orbits(u,r,t,cx,cy,62,u->live.frame*0.15/RATE);
    else if (type==TUMBLER) {
        Scene s=u->live.scene[t];
        if (!s.sides || s.type!=TUMBLER) {
            s=(Scene){.sides=p[N_SIDES],.count=p[N_BALLS]};
            for (int i=0; i<s.count; i++) { s.x[i]=(i%4-1.5)*65; s.y[i]=80-i/4*60; }
        }
        polygon(r,&s,cx,cy,59);
    } else if (arpeg_enabled(&u->song,t)) {
        const Arpeggiator *a=u->song.arpeg+t;
        const char *name=arpeg_modes[a->mode];
        int y=cy+(small_ui(u) ? 42 : 10);
        text(r,cx-6*(int)strlen(name),y,2,accent,"%s",name);
        if (!small_ui(u)) text(r,cx-6*(int)strlen(arpeg_inputs[a->input]),y+24,2,MUTED,"%s",arpeg_inputs[a->input]);
    } else pattern(u,r,t,cx-72,cy,accent,u->playing ? (int)(u->live.local[t]&15) : EMPTY);
}

static void stick_badge(const UI *u, SDL_Renderer *r, int t, int x, int y) {
    if (u->keys || u->menu || !stick_steer(u,t)) return;
    rect(r,x,y,70,22,GOLD);
    text(r,x+6,y+4,2,BG,"STEER");
}

// Keep the track name, level meter and status visible while performing.
static void pad_plot(SDL_Renderer *r, int x, int y, int size, int gap, unsigned v) {
    for (int j=0; j<2; j++,x+=size+gap) {
        int half=size/2, range=half-7;
        bool held=v&(j ? PAD_RIGHT : PAD_LEFT);
        int ink=held ? GOLD : j ? 0x8cbaff : MINT;
        rect(r,x,y,size,size,held ? GOLD : LINE);
        rect(r,x+2,y+2,size-4,size-4,BG);
        rect(r,x+half,y+3,1,size-6,0x38516b);
        rect(r,x+3,y+half,size-6,1,0x38516b);
        dot(r,x+half+range*pad_axis(v,2*j)/PAD_RANGE,y+half-range*pad_axis(v,2*j+1)/PAD_RANGE,4,ink);
    }
}

static void tile_pads(const UI *u, SDL_Renderer *r, int t, int x, int y, int size) {
    if (t==EMPTY || u->keys) return;
    unsigned v=pad_display(u,t);
    if (v || (t==u->track && u->sticks.combo))
        pad_plot(r,x,y,size,small_ui(u) ? 48 : 104,v);
}

static void tile(const UI *u, SDL_Renderer *r, int pos, int t) {
    int x=22+248*(pos%4), y=92+274*(pos/4);
    if (t==EMPTY) {
        int tint=u->add_tile ? MINT : MUTED;
        rect(r,x,y,236,258,u->add_tile ? MINT : 0x394d66);
        rect(r,x+4,y+4,228,250,u->add_tile ? PANEL : BG);
        rect(r,x+91,y+100,54,8,tint);
        rect(r,x+114,y+77,8,54,tint);
        text(r,x+39,y+159,3,tint,"ADD TRACK");
        return;
    }
    int accent=accents[t];
    bool selected=!u->add_tile && t==u->track;
    Performance live=u->playing ? u->live.fx : (Performance){.mute=u->mute,.solo=u->solo};
    const int *p=u->song.source[t].param;
    int type=p[SOURCE_TYPE], bit=1<<t;
    bool mute=(live.mute&bit) || (live.solo && !(live.solo&bit));
    if (mute) {
        rect(r,x,y,236,258,selected ? MINT : 0x414650);
        rect(r,x+4,y+4,228,250,selected ? 0x2d313a : 0x20242b);
        text(r,x+12,y+20,3,0xabb0ba,"T%d %s",t+1,tool_info[type].name);
        const char *label=sound_label(u,&u->song.instrument[simple_patch(&u->song,t)]);
        text(r,x+16,y+61,strlen(label)>11 ? 2 : 3,0x939aa6,"%s",label);
        text(r,x+60,y+142,4,0xbfc5cf,"MUTED");
        stick_badge(u,r,t,x+150,y+219);
        return;
    }
    if (!u->keys && type==PHRASE_SOURCE && !arpeg_enabled(&u->song,t) && !u->song.harmony[t].role && !track_has_notes(&u->song,t)) {
        // Idle: no animation, no meter, nothing that changes from frame to frame.
        rect(r,x,y,236,258,selected ? MINT : LINE);
        rect(r,x+4,y+4,228,250,selected ? 0x1a2740 : BG);
        rect(r,x+13,y+13,45,35,LINE);
        text(r,x+19,y+20,3,MUTED,"T%d",t+1);
        text(r,x+65,y+20,3,MUTED,"EMPTY");
        if (!pad_display(u,t) && !(t==u->track && u->sticks.combo)) {
            text(r,x+16,y+110,2,MUTED,"X  CHOOSE TOOL");
            text(r,x+16,y+140,2,MUTED,"OR RECORD NOTES");
        }
        text(r,x+16,y+222,3,MUTED,"IDLE");
        stick_badge(u,r,t,x+150,y+219);
        return;
    }
    rect(r,x,y,236,258,selected ? MINT : LINE);
    rect(r,x+4,y+4,228,250,selected ? 0x203149 : PANEL);
    rect(r,x+13,y+13,45,35,accent);
    text(r,x+19,y+20,3,BG,"T%d",t+1);
    text(r,x+65,y+20,3,accent,"%s",tool_info[type].name);
    const Instrument *a=&u->song.instrument[simple_patch(&u->song,t)];
    const char *label=sound_label(u,a);
    text(r,x+16,y+61,strlen(label)>11 ? 2 : 3,TEXT,"%s",label);
    int cx=x+118, cy=y+152;
    tile_scene(u,r,t,cx,cy);
    bool missing_pack=a->param[SLOT]>=SAMPLES && !u->bank->pack;
    bool folder=*a->folder;
    if (missing_pack || (type!=LOOP && uses_sample(a->param[TYPE]) &&
        (folder ? map_find(u->bank,a->folder)==EMPTY : !u->bank->slot[a->param[SLOT]].pcm))) {
        rect(r,x+30,cy-16,176,32,BG);
        text(r,x+39,cy-10,3,GOLD,missing_pack ? "NO PACK" : folder ? "NO INSTR" : "NO SAMPLE");
    }
    int role=type==LOOP ? ROLE_OFF : u->song.harmony[t].role;
    const char *state=live.solo&bit ? "SOLO" : arpeg_enabled(&u->song,t) ? "ARPEG" : role ? role_name[role] : type==MARKOV ? markov_status(p) :
        type==BATTLE && !u->song.battle.count ? "SILENT" : "ON";
    text(r,x+16,y+222,strlen(state)>4 ? 2 : 3,TEXT,"%s",state);
    int badge=strlen(state)>2 ? 96 : 56;
    stick_badge(u,r,t,x+badge,y+219);
    int start=!u->keys && !u->menu && stick_steer(u,t) ? badge+76 : 96;
    int count=(224-start)/8;
    int bars=(int)(sqrtf(u->meter[t])*28*count/16);
    SDL_Rect bar[16];
    for (int i=0; i<count; i++) bar[i]=(SDL_Rect){x+start+8*i,y+223,6,18};
    if (bars>count) bars=count;
    if (bars) {
        color(r,accent);
        SDL_RenderFillRects(r,bar,bars);
    }
    if (bars<count) {
        color(r,0x364963);
        SDL_RenderFillRects(r,bar+bars,count-bars);
    }
}

// A row's two fields share a line. Keep the primary values at Brick size,
// using the next smaller integer font only for long labels or file names.
static void compact_row(SDL_Renderer *r, int y, int h, int size, bool focus, const char *name, const char *value) {
    int left=size, right=size;
    int n=strlen(name), m=strlen(value);
    while (left*n+right*m>96 && (left>2 || right>2)) {
        if (left>2 && (right==2 || left*n>=right*m)) left--;
        else right--;
    }
    rect(r,12,y,616,h,focus ? MINT : PANEL);
    if (left>2 && 6*left*n>432) left--;
    int split=23+6*left*n;
    if (split>455) split=455;
    text_fit(r,23,y+(h-7*left)/2,split-23,left,focus ? BG : TEXT,ALIGN_LEFT,name);
    text_fit(r,split+12,y+(h-7*right)/2,606-split,right,focus ? BG : MINT,ALIGN_RIGHT,value);
}

static void simple_row(SDL_Renderer *r, bool small, int row, int y, bool focus, const char *name, const char *value) {
    if (small) {
        compact_row(r,98+row*34,32,4,focus,name,value);
        return;
    }
    rect(r,26,y,972,49,focus ? MINT : PANEL);
    text_fit(r,54,y+13,494,4,focus ? BG : TEXT,ALIGN_LEFT,name);
    if (focus && (!strcmp(name,"VARY") || !strcmp(name,"MIDI OUT") || !strcmp(name,"ARRANGE") || !strcmp(name,"RHYTHM") ||
                  !strcmp(name,"CHORDS") || !strcmp(name,"SAMPLE") || !strcmp(name,"SAVE AS MY SOUND"))) text(r,947,y+13,4,BG,">");
    else if (focus) {
        text(r,561,y+13,4,BG,"<");
        text(r,947,y+13,4,BG,">");
    }
    int scale=strlen(value)>13 ? 3 : 4;
    text_fit(r,595,y+13,344,scale,focus ? BG : MINT,ALIGN_CENTRE,value);
}

static void simple_page(const UI *u, SDL_Renderer *r) {
    const Song *s=&u->song;
    const int *p=s->source[u->track].param;
    int type=p[SOURCE_TYPE];
    bool small=small_ui(u);
    char buf[32];
    if (u->screen==HOME) {
        int tiles[TRACKS], n=simple_tiles(s,tiles);
        for (int i=0; i<n; i++) {
            tile(u,r,i,tiles[i]);
            tile_pads(u,r,tiles[i],34+248*(i%4),183+274*(i/4),54);
        }
    } else if (u->screen==SOUND) {
        const char *label[]={"CATEGORY","PRESET","VOLUME","TONE","SPACE","ECHO","SAVE AS MY SOUND"};
        const Instrument *a=&s->instrument[selected_instrument(u)];
        char voice[24];
        if (u->step_sound) snprintf(voice,sizeof voice,"STEP INST %02X",selected_instrument(u));
        const char *track=u->step_sound ? voice : tool_info[type].name;
        if (small) {
            text(r,16,68,3,accents[u->track],"T%d / %s",u->track+1,track);
            if (type!=LOOP) text(r,620-18*(int)strlen(type_name[a->param[TYPE]]),68,3,MUTED,"%s",type_name[a->param[TYPE]]);
        } else {
            text(r,36,103,4,accents[u->track],"TRACK %d   /   %s",u->track+1,track);
            if (type!=LOOP) text(r,968-18*(int)strlen(type_name[a->param[TYPE]]),109,3,MUTED,"%s",type_name[a->param[TYPE]]);
        }
        if (type==LOOP) {
            char label[64];
            tempo_label(u,a->param[SLOT],label);
            text_fit(r,small ? 200 : 490,small ? 72 : 110,small ? 426 : 510,2,BLUE,ALIGN_RIGHT,label);
        }
        // The divider takes a visual line but is never a cursor stop.
        int rows=sound_rows(u)+1, focus=u->sound_row+(u->sound_row>=engine_row(u));
        if (plucked(a) && u->sound_row<rows-3) rows-=2;
        int standard=engine_row(u)+patch_rows(a->param[TYPE]);
        if (u->sound_row<standard && !a->orch.model && !a->piece.variant && !a->piece.amount && !a->piece.choke && !a->piece.detail)
            rows=standard+1;
        int top=focus>6 ? focus-6 : 0;
        if (top>rows-SOUND_PAGE_ROWS) top=rows-SOUND_PAGE_ROWS;
        // Scrollbar tracks selectable settings, excluding the divider.
        int first=top-(top>engine_row(u));
        scrollbar(r,small ? 632 : 1007,small ? 98 : 155,small ? 304 : 489,first,SOUND_PAGE_ROWS,rows-1);
        for (int line=0; line<SOUND_PAGE_ROWS; line++) {
            int i=top+line, y=155+line*55;
            if (i==engine_row(u)) {
                int mid=small ? 114+line*34 : y+24;
                text(r,small ? 22 : 54,mid-(small ? 7 : 10),small ? 2 : 3,BLUE,"ALL SETTINGS");
                rect(r,small ? 184 : 300,mid,small ? 435 : 696,2,LINE);
                continue;
            }
            const char *name;
            if (i>engine_row(u)) {
                const int *p=a->param;
                int f=piece_field(a,i-engine_row(u)-1), v=f<PARAMS ? p[f] : 0;
                name=f<PARAMS ? names[f] : NULL;
                if (f==SNAP_FIELD) {
                    name="SNAP";
                    snprintf(buf,sizeof buf,"%d",a->snap);
                } else if (f==KEYS_FIELD) {
                    name="TRACK KEYS";
                    strcpy(buf,u->strum_keys[u->track] ? "STRUM" : "NOTES");
                } else if (f>=BOW_FIELD) {
                    static const char *const labels[]={"STROKE","POSITION","ROSIN","BODY","PLAYERS","VIBRATO","RING"};
                    static const char *const stroke[]={"DETACHE","SPICCATO","SAUTILLE","LEGATO","BRIDGE"};
                    static const char *const body[]={"VIOLIN","VIOLA","CELLO","16 FT BASS"};
                    int j=f-BOW_FIELD, value=a->orch.value[j];
                    static const char *const fields[][BOW_FIELDS]={
                        {"ATTACK TYPE","BREATH","OVERBLOW","TONGUE","REGISTER",NULL,"VIBRATO"},
                        {"ATTACK TYPE","BORE","REED","TONGUE","BREAK","AIR","VIBRATO"},
                        {"ATTACK TYPE","BELL","BLOOM","TONGUE","SETTLE","SLIDE","VIBRATO"},
                        {NULL},
                        {NULL,"HAMMER","UNISON","BOARD","DAMPING"},
                        {NULL,"COURSE","SPLIT","PICK","PALM","RING"},
                        {"SEEDS","SHELL","DRAG","CONTRAST"}
                    };
                    bool wind=a->orch.model>=ORCH_JET;
                    name=wind ? fields[a->orch.model-ORCH_JET][j] : labels[j];
                    if (wind && a->orch.model!=ORCH_SHAKER && j==WIND_LINK) strcpy(buf,value ? "SLURRED" : "TONGUED");
                    else if (wind) snprintf(buf,sizeof buf,"%d",value);
                    else if (j==STROKE) strcpy(buf,stroke[value]);
                    else if (j==BOW_BODY) strcpy(buf,body[value]);
                    else snprintf(buf,sizeof buf,"%d",value);
                } else if (f==REGISTER) {
                    static const char *const stops[]={"8'", "8'+8'", "8'+4'", "TANGENT", "BEBUNG"};
                    name="REGISTER";
                    strcpy(buf,stops[a->piece.variant-QUILL]);
                } else if (f==DETAIL && p[TYPE]==PLUCK) {
                    name="VEL SENS";
                    snprintf(buf,sizeof buf,"%d",a->piece.detail);
                } else if (f==CHOKE_GROUP) {
                    name="CHOKE";
                    if (a->piece.choke) snprintf(buf,sizeof buf,"%d",a->piece.choke);
                    else strcpy(buf,"OFF");
                } else if (f>=PARAMS) {
                    name=f==DETAIL ? (a->piece.variant ? "SIZE" : "TRIGGER") : p[TYPE]==PLUCK ? "PALM MUTE" :
                         a->piece.variant ? "BRIGHTNESS" : p[DRUM_MODEL]==SNARE ? "RIMSHOT" :
                         p[DRUM_MODEL]==TOM ? "TUNING" : "TRIGGER";
                    snprintf(buf,sizeof buf,"%d",f==DETAIL ? a->piece.detail : a->piece.amount);
                } else if (*a->folder && f>=SLOT && f<=ROOT4 && f!=TRACKING)
                    snprintf(buf,sizeof buf,"AUTO");
                else if (f==TYPE) snprintf(buf,sizeof buf,"%s",type_name[v]);
                else if (f>=FILTER_TYPE) patch_value(buf,sizeof buf,f,v);
                else if (f==DRUM_MODEL) snprintf(buf,sizeof buf,"%s",drums[drum_choice(a)]);
                else if (f==MATERIAL) snprintf(buf,sizeof buf,"%s",material[v]);
                else if (f==LOOP_ON) snprintf(buf,sizeof buf,"%s",v ? "ON" : "OFF");
                else if (f==LOOP_START || f==LOOP_END) snprintf(buf,sizeof buf,"%d.%d%%",v/10,v%10);
                else if (f==ROOT_NOTE || f==ROOT2 || f==ROOT3 || f==ROOT4 ||
                         f==SPLIT2 || f==SPLIT3 || f==SPLIT4) note_name(buf,sizeof buf,v);
                else if ((f==SLOT || f==SLOT2 || f==SLOT3 || f==SLOT4) && v>=SAMPLES)
                    snprintf(buf,sizeof buf,"PACK %02X",v-SAMPLES);
                else snprintf(buf,sizeof buf,f==SLOT || f==SLOT2 || f==SLOT3 || f==SLOT4 ? "%02X" : "%d",v);
            } else {
                if (i==engine_row(u)-1) name=label[SAVE_SOUND_ROW];
                else if (i>=SAVE_SOUND_ROW) {
                    int f=dna_sound_field(i);
                    name=f==DNA_GENE ? "DNA" : f==DNA_SPEED ? "SPEED" : "MUTATION";
                    dna_value(u,f,buf,sizeof buf);
                    simple_row(r,small,line,y,focus==i,name,buf);
                    continue;
                } else name=label[i];
                if (i==engine_row(u)-1) strcpy(buf,"OPEN");
                else if (type==LOOP && i==CATEGORY) {
                    name="SAMPLE";
                    snprintf(buf,sizeof buf,"%s",uses_sample(a->param[TYPE]) ? u->sampler.entry[a->param[SLOT]].name : "PICK");
                } else if (type==LOOP && i==PRESET) {
                    name="ROOT NOTE";
                    note_name(buf,sizeof buf,a->param[ROOT_NOTE]);
                } else if (i==CATEGORY) snprintf(buf,sizeof buf,"%s",category_name[my_sound_index(u,a)!=EMPTY ? MY_SOUNDS : preset_category(a)]);
                else if (i==PRESET) snprintf(buf,sizeof buf,"%s",sound_label(u,a));
                else if (i==TONE_ROW && (a->param[FILTER_TYPE] || u->sound_row==i))
                    snprintf(buf,sizeof buf,"%s %d HZ",filter_name[a->param[FILTER_TYPE]],a->param[CUTOFF]);
                else if (i==TONE_ROW) snprintf(buf,sizeof buf,"%d HZ",a->param[CUTOFF]);
                else snprintf(buf,sizeof buf,"%d%%",i==LEVEL_ROW ? s->volume[u->track] :
                                          s->send[u->track][i==SPACE]);
            }
            simple_row(r,small,line,y,focus==i,name,buf);
        }
    } else {
        const char *label[]={"TEMPO","KEY","SCALE","CHORDS","PUMP","COMPRESSOR","RHYTHM","MIDI OUT","VARY"};
        if (small) text(r,16,68,3,MINT,"SONG SETTINGS");
        else text(r,36,103,4,MINT,"SONG SETTINGS");
        // Keep the eight-row window and reveal Vary on the lower page.
        int first=u->song_row>=PUMP_ROW;
        for (int i=first; i<first+8; i++) {
            switch (i) {
            case PUMP_ROW:
                snprintf(buf,sizeof buf,"%s %s %d%%",s->fx[PUMP_ON] ? "ON" : "OFF",
                         s->fx[PUMP_KEY] ? key_name[s->fx[PUMP_KEY]] : "--",s->fx[PUMP_DEPTH]);
                break;
            case COMP_ROW: strcpy(buf,comp_name[compressor_preset(s)]); break;
            case VARY_ROW:
                if (*s->title) snprintf(buf,sizeof buf,"V%u",s->vary.seed);
                else strcpy(buf,"OPEN");
                break;
            case MIDI_OUT_ROW: snprintf(buf,sizeof buf,"TRACK %d",u->track+1); break;
            case TEMPO_ROW: snprintf(buf,sizeof buf,"%d BPM",s->bpm); break;
            case KEY_ROW: note_name(buf,sizeof buf,s->root); break;
            case SCALE_ROW: snprintf(buf,sizeof buf,"%s",degree_mode(&s->tuning) ? tuning_name[s->tuning.id] : scale_info[s->scale].name); break;
            case RHYTHM_ROW: snprintf(buf,sizeof buf,"%s   %d%%",meters[s->rhythm.meter].name,s->rhythm.swing); break;
            case CHORDS_ROW: harmony_value(u,HARMONY_ROWS,buf); break;
            }
            simple_row(r,small,i-first,155+56*(i-first),u->song_row==i,label[i],buf);
        }
    }
}
static const char *const grids[]={"OFF","1/16","1/8"};

static void small_record(const UI *u, SDL_Renderer *r, bool armed, int mode);

// Compare full SDL names before shortening them for the handheld.
bool input_label(const UI *u, char label[288]) {
    const char *saved=u->prefs.device;
    const char *active=u->sampler.builtin ? "BUILT-IN MIC" : u->sampler.name;
    bool fallback=*saved && strcmp(saved,u->sampler.name);
    if (!fallback) snprintf(label,288,"%s  %s",*saved ? "REMEMBERED" : "USING",active);
    else {
        const char *missing=capture_builtin(saved) ? "BUILT-IN MIC" : saved;
        if (strlen(missing)+strlen(active)<=26)
            snprintf(label,288,"%.26s - NOT CONNECTED, USING %.26s",missing,active);
        else snprintf(label,288,"DEVICE MISSING / USING %s",active);
    }
    return fallback;
}

static void record_panel(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const Capture *c=&u->queue->input;
    const Preferences *p=&u->prefs;
    bool tape=a->resample, armed=tape ? u->capture!=NULL : atomic_load(&c->state)!=CAP_IDLE;
    int red=0xff6372, mode=tape ? INPUT_STEREO : capture_mode(c);
    bool mono=mode!=INPUT_STEREO;
    int tint=a->row==RECORD_KEY ? MINT : armed ? red : PANEL;
    bool small=small_ui(u);
    if (small) small_record(u,r,armed,mode);
    else {
        rect(r,28,150,280,112,tint);
        if (armed) rect(r,54,191,30,30,BG);
        else dot(r,69,206,17,red);
        text(r,102,192,4,tint==PANEL ? TEXT : BG,"%s",armed ? "STOP" : "RECORD");
        if (a->device || tape) {
            if (mono) {
                rect(r,330,161,36,36,MINT);
                text(r,340,169,3,BG,"M");
            }
            SDL_Rect bars[88];
            int colors[]={LINE,MINT,GOLD,red};
            for (int j=0; j<4; j++) {
                int n=0;
                for (int k=0; k<2; k++) {
                    if (mono && mode!=INPUT_LEFT+k) continue;
                    int y=mono ? 160 : 150+30*k;
                    if (!j) text(r,380,y+3,3,TEXT,"%c",k ? 'R' : 'L');
                    for (int i=0; i<44; i++) {
                        int shade=i>=44*a->meter[k] ? 0 : i<33 ? 1 : i<41 ? 2 : 3;
                        if (shade==j) bars[n++]=(SDL_Rect){410+11*i,y,9,mono ? 36 : 23};
                    }
                }
                color(r,colors[j]);
                if (n) SDL_RenderFillRects(r,bars,n);
            }
            if (!tape && p->threshold) rect(r,410+p->threshold*484/100,148,3,57,TEXT);
            if (!SDL_TICKS_PASSED(SDL_GetTicks(),a->clip_until)) text(r,912,167,3,red,"CLIP");
        } else text(r,335,168,3,GOLD,"NO AUDIO INPUT - CONNECT USB");
        unsigned wait=atomic_load(&c->remaining), progress=atomic_load(&c->progress);
        if (tape && armed) text(r,335,229,3,red,"MASTER    %.2F S   /   %d BARS",u->live.captured/(double)RATE,u->bars);
        else if (tape) text(r,335,229,3,MUTED,"%s",u->playing ? "STARTS ON NEXT BAR" : "PRESS START TO PLAY SONG");
        else if (a->leveling) text(r,335,229,3,GOLD,"AUTO LEVEL   LISTENING   %.1F S",(LEVEL_SECONDS*RATE-progress)/(double)RATE);
        else if (armed && wait) text(r,335,229,3,GOLD,"COUNT IN   %.1F S",wait/(double)RATE);
        else if (armed && !progress) text(r,335,229,3,GOLD,"ARMED   WAITING FOR SOUND");
        else if (armed) text(r,335,229,3,red,"%.2F / %d S%s",progress/(double)RATE,p->seconds,
                             a->builtin && p->duck ? "   SONG -12 DB" : "");
        else text(r,335,229,3,MUTED,"MONITOR %s    /    MAX %d S",a->monitor ? "ON" : "OFF",p->seconds);
    }
    const char *modes[]={"AUTO","LEFT","RIGHT","STEREO"};
    const char *label[]={"","INPUT","MONITOR","MONITOR GAIN","CHANNEL MODE","INPUT GAIN","AUTO LEVEL",
                         "DUCK SONG ON MIC","START MODE","START LEVEL","COUNT IN","MAX LENGTH","MIDI CHANNEL","NOTE GRID","NOTE TAKE","AUTO-SAMPLE"};
    bool show_input=a->device && !tape;
    if (show_input) {
        char status[288];
        bool fallback=input_label(u,status);
        text_fit(r,small ? 16 : 32,small ? 149 : 278,small ? 608 : 960,small ? 2 : 3,
                 fallback ? GOLD : MINT,ALIGN_LEFT,status);
    }
    int first=a->row<=8 ? 1 : INPUT_ROWS-8;
    for (int k=0; k<8; k++) {
        int i=k+first;
        if (tape && i>2) break;
        char v[288];
        switch (i) {
        case DEVICE:
            if (tape) strcpy(v,"RESAMPLE TUMBLEFLY");
            else if (!a->device && (small || a->devices)) strcpy(v,"NO INPUT");
            else if (a->devices>0) snprintf(v,sizeof v,"%d/%d %s",a->index+1,a->devices,a->builtin ? "BUILT-IN MIC" : a->name);
            else strcpy(v,"SCAN");
            break;
        case MONITOR:
            if (tape) snprintf(v,sizeof v,"%d BARS",u->bars);
            else strcpy(v,a->monitor ? "ON" : "OFF");
            break;
        case MON_GAIN: snprintf(v,sizeof v,"%d%%",p->gain); break;
        case CHANNEL_MODE: strcpy(v,modes[p->mode]); break;
        case INPUT_GAIN: snprintf(v,sizeof v,"%+d DB",p->db); break;
        case AUTO_LEVEL: strcpy(v,a->leveling ? "LISTENING" : "OPEN / 3 S"); break;
        case MIC_DUCK: strcpy(v,p->duck ? "ON   /   -12 DB" : "OFF"); break;
        case START_MODE: strcpy(v,p->beats ? p->threshold ? "COUNT + SOUND" : "COUNT IN" :
                               p->threshold ? "ON SOUND" : "IMMEDIATE"); break;
        case START_LEVEL: snprintf(v,sizeof v,"%d%%",p->threshold); break;
        case COUNT_IN: snprintf(v,sizeof v,"%d %s",p->beats,meters[u->song.rhythm.meter].unit==2 ?
                                "EIGHTHS" : "QUARTERS"); break;
        case LIMIT: snprintf(v,sizeof v,"%d S",p->seconds); break;
        case CHANNEL: if (p->channel) snprintf(v,sizeof v,"%d",p->channel); else strcpy(v,"OMNI"); break;
        case QUANTISE: strcpy(v,grids[p->grid]); break;
        case AUTO_SAMPLE_ROW: strcpy(v,"OPEN / MIDI + AUDIO"); break;
        default: if (p->bars) snprintf(v,sizeof v,"%d BARS",p->bars); else strcpy(v,"UNTIL STOP");
        }
        int y=show_input ? 308+k*40 : 279+k*44;
        bool sel=i==a->row;
        if (small) {
            compact_row(r,show_input ? 169+k*30 : 148+k*32,show_input ? 28 : 30,3,sel,tape && i==2 ? "LENGTH" : label[i],v);
            continue;
        }
        rect(r,28,y,968,39,sel ? MINT : PANEL);
        text(r,48,y+9,3,sel ? BG : TEXT,"%s",tape && i==2 ? "LENGTH" : label[i]);
        text_fit(r,365,y+9,608,3,sel ? BG : MINT,ALIGN_RIGHT,v);
    }
    if (small) {
        if (!tape) scrollbar(r,632,show_input ? 169 : 148,show_input ? 238 : 254,first-1,8,INPUT_ROWS-1);
        else text(r,18,261,3,MUTED,"STEREO MASTER / 48 KHZ");
        return;
    }
    if (!tape) scrollbar(r,1001,show_input ? 308 : 279,show_input ? 319 : 347,first-1,8,INPUT_ROWS-1);
    else {
        text(r,42,435,4,TEXT,"STEREO MASTER   /   48 KHZ");
        text(r,42,502,3,MUTED,"INCLUDES TRACK FX AND LIVE PLAYING");
        text(r,42,553,3,MUTED,"A CANCELS AN UNFINISHED PASS");
    }
}

static void library_panel(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    int pos=0;
    while (pos<a->total && a->order[pos]!=a->slot) pos++;
    char label[64];
    tempo_label(u,a->slot,label);
    text(r,30,154,3,TEXT,"LIBRARY   %d",a->total);
    text(r,433,158,2,BLUE,"%s",label);
    int first=pos>4 ? pos-4 : 0;
    scrollbar(r,1002,198,344,first,5,a->total);
    for (int k=first; k<a->total && k<first+5; k++) {
        int id=a->order[k], y=198+70*(k-first);
        const Entry *e=&a->entry[id];
        const Sample *s=&u->bank->slot[id];
        bool sel=id==a->slot;
        int ink=sel ? BG : TEXT;
        rect(r,28,y,968,64,sel ? MINT : PANEL);
        text(r,44,y+11,3,ink,"%s%s",id>=SAMPLES ? "CC0 " : id<2 ? "" : "REC ",e->name);
        text(r,44,y+41,2,sel ? BG : id<2 ? BLUE : MUTED,"%02X   %s",id,id>=SAMPLES ? "PACK / READ ONLY" : id<2 ? "FACTORY / READ ONLY" : "USER");
        SDL_Rect bars[THUMB];
        for (int i=0; i<THUMB; i++) {
            int h=e->thumb[i]*24/255;
            bars[i]=(SDL_Rect){360+2*i,y+32-h,2,2*h+1};
        }
        color(r,sel ? BG : MINT);
        SDL_RenderFillRects(r,bars,THUMB);
        text(r,576,y+11,3,ink,"%.2F S",s->frames/(double)s->rate);
        text(r,576,y+41,2,sel ? BG : MUTED,"%s",s->channels==1 ? "MONO" : "STEREO");
        char tracks[TRACKS+1]={0};
        int n=0;
        for (int t=0; t<TRACKS; t++) if (e->tracks&(1<<t)) tracks[n++]='1'+t;
        text(r,801,y+12,2,ink,"%s",n ? "ON TRACKS" : "UNASSIGNED");
        if (n) text(r,801,y+33,3,ink,"%s",tracks);
    }
    if (u->picker==SAMPLE_PICKER) {
        text(r,32,586,3,BLUE,"%s",a->total ? "A  USE ON THIS TRACK" : "RECORD A SAMPLE ON THE SAMPLE PAGE");
        if (atomic_load(&u->queue->listening)) text(r,635,586,3,MINT,"PLAYING");
        return;
    }
    const char *actions[]={"PLAY","RENAME","DUPLICATE","DELETE"};
    for (int i=0; i<LIB_ACTIONS; i++) {
        int x=28+244*i;
        bool focus=i==a->action;
        rect(r,x,566,236,56,focus ? MINT : LINE);
        text(r,x+118-9*strlen(actions[i]),584,3,focus ? BG : TEXT,"%s",actions[i]);
    }
    if (atomic_load(&u->queue->listening)) text(r,34,644,3,MINT,"PLAYING   /   B TO STOP");
}

static void loop_options(const UI *u, SDL_Renderer *r) {
    color(r,BG);
    SDL_RenderClear(r);
    bool length=u->picker==LENGTH_PICKER;
    text(r,25,46,3,TEXT,"T%d LOOP / %s",u->track+1,length ? "LENGTH" : u->picker==SAMPLE_PICKER ? "SAMPLE" : "START");
    if (u->picker==SAMPLE_PICKER) { library_panel(u,r); return; }
    const int *p=u->song.source[u->track].param;
    const Instrument *a=&u->song.instrument[p[PATCH_ID]];
    int n=length ? 8 : a->slices.count+1;
    int top=u->pick>7 ? u->pick-7 : 0;
    scrollbar(r,962,110,488,top,8,n);
    for (int i=top; i<n && i<top+8; i++) {
        char buf[32];
        if (length) loop_value(u,L_LENGTH,(i+7)%8,buf);
        else if (!i) strcpy(buf,"FROM START");
        else snprintf(buf,sizeof buf,"SLICE %d   /   FRAME %d",i,a->slices.frame[i-1]);
        int y=110+(i-top)*62;
        bool sel=i==u->pick;
        rect(r,72,y,880,54,sel ? MINT : PANEL);
        text(r,108,y+14,4,sel ? BG : TEXT,"%s",buf);
        if ((length ? (p[L_LENGTH]+1)%8 : -p[L_START])==i) text(r,853,y+18,3,sel ? BG : BLUE,"NOW");
    }
    text(r,72,635,2,MUTED,"%s",length ? "DETECT USES FILE TEMPO. AUTO USES SONG TEMPO." :
         "FOR A PERCENTAGE USE LEFT / RIGHT ON THE START ROW");
}

static void normal_name(SDL_Renderer *r, const char *title, const char *draft, int key, int limit) {
    text(r,48,171,4,TEXT,"%s",title);
    text(r,788,181,3,MUTED,"%d / %d",(int)strlen(draft),limit);
    rect(r,48,225,928,76,PANEL);
    int z=strlen(draft)>28 ? 3 : 5;
    text(r,70,246,z,MINT,"%s",draft);
    rect(r,70+6*z*strlen(draft),285,25,4,MINT);
    for (int i=0; i<40; i++) {
        int x=48+94*(i%10), y=333+74*(i/10);
        bool sel=key==i;
        rect(r,x,y,82,62,sel ? MINT : LINE);
        int ink=sel ? BG : i>=36 ? BLUE : TEXT;
        if (i==36 || i>=38) text(r,x+41-(i==36 ? 30 : i==38 ? 18 : 12),y+24,2,ink,"%s",
                                  i==36 ? "SPACE" : i==38 ? "DEL" : "OK");
        else text(r,x+30,y+17,4,ink,"%c",keyboard[i]);
    }
}

static void waveform(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const Sample *s=&u->bank->slot[a->slot];
    const SampleView *v=&a->view;
    int span=v->last-v->first;
    text(r,32,150,3,TEXT,"%s%s",a->slot<2 ? "" : "REC ",a->entry[a->slot].name);
    text(r,397,150,3,MUTED,"%.3F S",s->frames/(double)s->rate);
    text(r,752,150,3,BLUE,"%d SLICES",v->count);
    rect(r,32,188,960,124,PANEL);
    if (!span) return;
    SDL_Rect bars[2][WAVE];
    int n[2]={0};
    for (int j=0; j<WAVE; j++) {
        int at=v->first+(int64_t)span*j/WAVE, h=v->wave[j]*57/255;
        int active=at>=a->start && at<a->end;
        bars[active][n[active]++]=(SDL_Rect){32+j*2,250-h,2,2*h+1};
    }
    for (int i=0; i<2; i++) {
        color(r,i ? MINT : DIM);
        if (n[i]) SDL_RenderFillRects(r,bars[i],n[i]);
    }
    for (int i=0; i<=v->count; i++) {
        int at=i==0 ? a->start : i==v->count ? a->end : v->cuts[i];
        if (at<v->first || at>v->last) continue;
        int x=32+(int64_t)(at-v->first)*957/span;
        if (i==0 || i==v->count) {
            rect(r,x,183,3,134,TEXT);
            rect(r,x-(i ? 11 : 0),183,14,8,TEXT);
        } else rect(r,x,191,2,118,BLUE);
    }
}

static void edit_panel(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const char *names[]={"TRIM START","TRIM END","ZOOM","NORMALISE","REVERSE","FADE IN","FADE OUT",
                         "FADE LENGTH","GAIN","SLICE","COUNT","SENSITIVITY","APPLY","UNDO"};
    for (int i=0; i<EDIT_ROWS; i++) {
        int x=28+i/7*490, y=330+i%7*43;
        char v[32];
        switch (i) {
        case TRIM_START: case TRIM_END: snprintf(v,sizeof v,"%d",i ? a->end : a->start); break;
        case ZOOM: snprintf(v,sizeof v,"%dX",1<<a->zoom); break;
        case NORMALISE: strcpy(v,a->normalise ? "ON" : "OFF"); break;
        case REVERSE: strcpy(v,a->reverse ? "ON" : "OFF"); break;
        case FADE_IN: strcpy(v,a->fade_in ? "ON" : "OFF"); break;
        case FADE_OUT: strcpy(v,a->fade_out ? "ON" : "OFF"); break;
        case FADE_MS: snprintf(v,sizeof v,"%d MS",a->fade_ms); break;
        case EDIT_DB: snprintf(v,sizeof v,"%+d DB",a->db); break;
        case SLICE_MODE: strcpy(v,a->transient ? "TRANSIENT" : "EQUAL"); break;
        case SLICE_COUNT: snprintf(v,sizeof v,"%s%d",a->transient ? "MAX " : "",a->slices); break;
        case SENSITIVITY_ROW: snprintf(v,sizeof v,"%d%%",a->sensitivity); break;
        case APPLY: strcpy(v,"NEW WAV"); break;
        default: strcpy(v,a->undo==EMPTY ? "-" : "OPEN");
        }
        bool sel=a->edit_row==i;
        if (small_ui(u)) {
            int first=a->edit_row<7 ? 0 : 7;
            if (i==first) scrollbar(r,632,190,222,first,7,EDIT_ROWS);
            if (i>=first && i<first+7) compact_row(r,190+(i-first)*32,30,3,sel,names[i],v);
            continue;
        }
        rect(r,x,y,478,38,sel ? MINT : PANEL);
        text(r,x+16,y+9,3,sel ? BG : TEXT,"%s",names[i]);
        text(r,x+460-18*strlen(v),y+9,3,sel ? BG : i>=SLICE_MODE ? BLUE : MINT,"%s",v);
    }
    if (!small_ui(u)) text(r,30,648,2,MUTED,"MARKERS IN FRAMES    /    USE SLICES PLAYS CUTS WITHOUT APPLY");
}

static void use_panel(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const char *modes[]={"ONE-SHOT","PITCHED","LOOPED","GRANULAR","SLICES"};
    const char *help[]={"FIXED PITCH   /   PLAYS TO END","C4 ROOT   /   100% KEY TRACKING",
                        "EDIT MARKERS   /   CROSSFADE","GRAINS   /   C4 ROOT","C3 AND UP   /   L AND R IN KEYS"};
    for (int i=0; i<USE_MODES; i++) {
        int x=28+195*i;
        bool sel=a->mode==i;
        rect(r,x,337,188,54,sel ? MINT : LINE);
        text(r,x+94-9*strlen(modes[i]),354,3,sel ? BG : TEXT,"%s",modes[i]);
    }
    text(r,34,413,3,MUTED,"%s",help[a->mode]);
    bool track=a->use_row==USE_TRACK;
    rect(r,28,462,968,68,track ? MINT : PANEL);
    text(r,52,482,4,track ? BG : TEXT,"USE ON TRACK %d",u->track+1);
    text(r,638,486,3,track ? BG : BLUE,"%s",tool_info[u->song.source[u->track].param[SOURCE_TYPE]].name);
    if (a->mode==GRAINS_MODE) {
        const char *labels[]={"POSITION","SIZE MS","DENSITY"};
        int values[]={a->position,a->size,a->density};
        for (int i=0; i<3; i++) {
            int x=28+i*325;
            bool sel=a->use_row==USE_POS+i;
            rect(r,x,549,318,67,sel ? MINT : PANEL);
            text(r,x+18,572,3,sel ? BG : TEXT,"%s",labels[i]);
            text(r,x+237,572,3,sel ? BG : MINT,"%d",values[i]);
        }
    }
}

static void auto_panel(const UI *u, SDL_Renderer *r) {
    static const char *const labels[]={"MIDI OUT","AUDIO IN","MIDI CHANNEL","LOW KEY","HIGH KEY","STEP",
        "LAYERS","HOLD","TAIL","SUSTAIN LOOP","NAME","AUTO-SAMPLE"};
    const Sampler *s=&u->sampler;
    const AutoSampler *a=&u->automatic;
    const AutoJob *j=&a->job;
    const AutoPlan *p=&j->plan;
    bool small=small_ui(u), running=s->dialog==AUTO_RUN;
    int x=small ? 14 : 28, w=small ? 612 : 968, y=small ? 87 : 150, z=small ? 2 : 3;
    int dy=small ? 32 : 49;
    text(r,x,y,z+1,MINT,"AUTO-SAMPLE");
    if (s->dialog==AUTO_HELP) {
        const char *help[]={"CHOOSE MIDI OUT THEN CHECK AUDIO IN.",
            "USE THE KEYBOARD SOUND YOU WANT TO KEEP.",
            "STOP THE SONG FIRST. MONITOR STAYS OFF.",
            "HOLD IS KEY DOWN. TAIL FOLLOWS RELEASE.",
            "LOOP STEADY SOUNDS. LEAVE OFF FOR PIANO.",
            "ONE GAIN FOR ALL NOTES. AVOID INPUT CLIP.",
            "B RELEASES THE KEY AND DISCARDS ALL TAKES.",
            "LOAD FROM SOUND / PRESET / INSTRUMENTS."};
        for (int i=0; i<8; i++) text(r,x,y+(i+1)*dy,z,TEXT,"%s",help[i]);
        return;
    }
    if (s->dialog==AUTO_LIST) {
        text(r,x+w/2,y,z,BLUE,"%s  %d/%d",labels[a->row],a->pick+1,a->count);
        int first=a->count<=8 || a->pick<4 ? 0 : a->pick+4>=a->count ? a->count-8 : a->pick-3;
        scrollbar(r,x+w+5,y+dy,8*dy-2,first,8,a->count);
        for (int i=first; i<a->count && i<first+8; i++) {
            int top=y+(1+i-first)*dy;
            char value[256];
            if (a->row<=AS_INPUT) strcpy(value,a->list[i]);
            else if (a->row==AS_CHANNEL) snprintf(value,sizeof value,"CHANNEL %d",i+1);
            else {
                char note[12];
                note_name(note,sizeof note,i);
                snprintf(value,sizeof value,"%s    MIDI %d",note,i);
            }
            rect(r,x,top,w,dy-2,i==a->pick ? MINT : PANEL);
            text_fit(r,x+5*z,top+4*z,w-10*z,z,i==a->pick ? BG : TEXT,ALIGN_LEFT,value);
        }
        return;
    }
    if (!SDL_TICKS_PASSED(SDL_GetTicks(),s->clip_until)) text(r,x+110*z,y,z,0xff6372,"CLIP");
    int total=auto_roots(p)*p->layers, i=running ? atomic_load(&j->index) : 0;
    int duration=(p->hold+p->tail)*(RATE/10);
    int progress=running ? atomic_load(&j->progress) : 0;
    int secs=(int)ceil((total-i)*((p->hold+p->tail)*.1+.125)-progress/(double)RATE);
    for (int k=0; k<2; k++) {
        int left=x+w/2, length=w/2-8*z, top=y+8*z*k;
        float level=sqrtf(s->meter[k]);
        text(r,left,top,z,MUTED,"%c",k ? 'R' : 'L');
        rect(r,left+8*z,top,length,4*z,LINE);
        rect(r,left+8*z,top,(int)(length*fminf(1,level)),4*z,level>=1 ? 0xff6372 : MINT);
    }
    y+=dy;
    text(r,x,y,z,auto_bytes(p)>MAP_BYTES-u->bank->bytes ? 0xff6372 : BLUE,
         "%d TAKE%s   /   EST %d:%02d   /   %.1F MIB",total,total==1 ? "" : "S",secs/60,secs%60,auto_bytes(p)/1048576.);
    y+=dy;
    if (running) {
        const char *phase[]={"WAITING FOR QUIET","HOLD","RELEASE TAIL","SAVING WAV FILES"};
        char note[12];
        int key=p->low+(i/p->layers)*p->step, state=atomic_load(&j->phase);
        note_name(note,sizeof note,key>p->high ? p->high : key);
        text(r,x,y,z+1,TEXT,"%s    %d / %d",p->name,i+1,total);
        rect(r,x,y+dy,w,6*z,LINE);
        int filled=state==AUTO_WRITE ? w : (int)((int64_t)w*(i*duration+progress)/(total*duration));
        if (filled) rect(r,x,y+dy,filled,6*z,MINT);
        text(r,x,y+2*dy,z+2,MINT,"%s   VEL %d",note,auto_velocity(p,i%p->layers));
        text(r,x,y+4*dy,z+1,GOLD,"%s",atomic_load(&j->cancel) ? "CANCELLING" : phase[state]);
        if (state==AUTO_WRITE) text(r,x,y+5*dy,z,TEXT,"%d / %d FILES",atomic_load(&j->written),total);
        text_fit(r,x,y+6*dy,w-52*z,z,TEXT,ALIGN_LEFT,a->port);
        text(r,x+w-48*z,y+6*dy,z,TEXT,"CH %d",a->channel);
        text_fit(r,x,y+7*dy,w,z,MUTED,ALIGN_LEFT,s->name);
        return;
    }
    int first=a->row<6 ? 0 : 6;
    scrollbar(r,x+w+5,y,6*dy-2,first,6,AS_ROWS);
    for (int row=first; row<first+6; row++) {
        char value[256];
        switch (row) {
        case AS_PORT: strcpy(value,*a->port ? a->port : "OPEN"); break;
        case AS_INPUT: strcpy(value,s->device ? s->name : "OPEN"); break;
        case AS_CHANNEL: snprintf(value,sizeof value,"%d",a->channel); break;
        case AS_LOW: case AS_HIGH: note_name(value,sizeof value,row==AS_LOW ? p->low : p->high); break;
        case AS_STEP: snprintf(value,sizeof value,"%d SEMITONES",p->step); break;
        case AS_LAYERS: strcpy(value,p->layers==1 ? "1   /   90" : p->layers==2 ? "2   /   55 115" : "3   /   40 80 120"); break;
        case AS_HOLD: case AS_TAIL: snprintf(value,sizeof value,"%.1F S",(row==AS_HOLD ? p->hold : p->tail)*.1); break;
        case AS_LOOP: strcpy(value,p->loop ? "ON" : "OFF"); break;
        case AS_NAME: strcpy(value,p->name); break;
        default: strcpy(value,"OPEN");
        }
        bool sel=row==a->row;
        rect(r,x,y,w,dy-2,sel ? MINT : PANEL);
        text(r,x+4*z,y+4*z,z,sel ? BG : TEXT,"%s",labels[row]);
        text_fit(r,x+88*z,y+4*z,w-92*z,z,sel ? BG : MINT,ALIGN_RIGHT,value);
        y+=dy;
    }
    text(r,x,y+4*z,z,MUTED,"%d / 2    %s",first ? 2 : 1,first ? "UP FOR DEVICE AND KEYS" : "DOWN FOR LAYERS AND TIME");
}

static void input_page(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const char *panels[]={"RECORD","LIBRARY","EDIT","USE"};
    for (int i=0; i<PANELS; i++) {
        int x=28+244*i;
        rect(r,x,82,236,47,i==a->panel ? MINT : LINE);
        text(r,x+118-9*strlen(panels[i]),95,3,i==a->panel ? BG : MUTED,"%s",panels[i]);
    }
    if (a->dialog==AUTO_NAME) normal_name(r,"INSTRUMENT NAME",a->draft,a->key,NAME_LEN);
    else if (a->dialog>=AUTO_SETUP) auto_panel(u,r);
    else if (a->dialog==RENAME) normal_name(r,"RENAME",a->draft,a->key,NAME_LEN);
    else if (a->panel==REC_PANEL) record_panel(u,r);
    else if (a->slot==EMPTY) text(r,65,284,4,MUTED,"EMPTY BANK   /   RECORD A TAKE");
    else if (a->panel==LIB_PANEL) library_panel(u,r);
    else {
        waveform(u,r);
        if (a->panel==EDIT_PANEL) edit_panel(u,r);
        else use_panel(u,r);
    }
}

static void status_line(const UI *u, SDL_Renderer *r, bool effects) {
    int n=atomic_load(&u->queue->last_note);
    char name[12];
    pitch_name(name,sizeof name,&u->song,n-1);
    int ink=u->midi_name[0] ? MINT : MUTED;
    text(r,28,642,3,ink,"MIDI");
    text_fit(r,136,642,250,3,ink,ALIGN_LEFT,u->midi_name[0] ? u->midi_name : "OFF");
    text(r,412,642,3,ink,"%s",name);
    if (u->keys) {
        int pads=u->song.pad_count[u->track];
        int slices=u->song.instrument[simple_patch(&u->song,u->track)].slices.count;
        if (slices>1) text(r,510,642,3,BLUE,"%d SLICES   BANK %d",slices,1+(u->octave>0));
        else if (pads) text(r,520,642,3,BLUE,"%d PADS   C4 UP",pads);
        else text(r,520,642,3,BLUE,"KEYS  T%d  OCT %+d  %s",u->track+1,u->octave,grids[u->prefs.grid]);
    } else if (!effects) text(r,548,642,3,MUTED,"MENU + START   /   REC");
}

static void page_menu(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u), compressor=codec_drc_available();
    int z=small ? 2 : 3, dy=small ? 29 : 47, w=small ? 208 : 328;
    const char *items[]={ "LOAD SONG","SAVE SONG","NEW SONG","EXPORT","TRANSFER",
        u->writer ? "STOP REC WAV" : "REC JAM WAV",u->notes ? "END NOTES" : "RECORD NOTES",
        "UNDO NOTE TAKE",u->keys ? "LEAVE KEYS" : "KEYS","LOOPER","MOVES","RANDOMISE",
        "REMOVE TRACK","UNDO","REDO","BUTTON SETUP","DISPLAY SIZE",
        "HW COMPRESSOR",u->prefs.captions ? "CAPTIONS ON" : "CAPTIONS OFF","QUIT"};
    _Static_assert(SDL_arraysize(items)==MENU_ITEMS-TABS,"Label every menu entry");
    const int first[]={HOME,LOAD_SONG,REC_JAM,LOOPER_PAGE,SETUP,MENU_ITEMS};
    const char *group[]={"PAGES","FILE","RECORD","TOOLS","SYSTEM"};
    const int col[]={0,1,1,2,2}, row[]={0,0,7,0,8};
    rect(r,0,small ? 44 : 80,small ? 640 : 1024,small ? 375 : 598,BG);
    for (int g=0; g<5; g++) {
        int x=(small ? 10 : 24)+w*col[g], y=(small ? 64 : 91)+dy*row[g];
        text(r,x+5*z,y+3*z,z,MINT,"%s",group[g]);
        // Keep the eleven-row window. Expose VIEW as the cursor
        // approaches the bottom, before it moves past FX.
        bool tail=!g && (u->item==MATRIX || u->item==BUS || u->item==VIEW);
        int begin=first[g]+tail, end=first[g+1]-(!g && !tail);
        // The System column has room for three items.
        if (g==4 && compressor) {
            begin=u->item<=DISPLAY_SIZE ? SETUP : u->item-1;
            if (begin>QUIT-2) begin=QUIT-2;
            end=begin+3;
        } else if (g==4) {
            if (u->item>=CAPTION_SETTING) begin++;
            else if (u->item==DISPLAY_SIZE) end--;
        }
        if (tail) scrollbar(r,x+w-4*z,y+dy,11*dy-z,1,11,TABS);
        for (int i=begin; i<end; i++) {
            if (!compressor && (i==HW_COMPRESSOR ||
                (i==CAPTION_SETTING && u->item<DISPLAY_SIZE))) continue;
            y+=dy;
            bool focus=u->item==i;
            rect(r,x,y,w-4*z,dy-z,focus ? MINT : PANEL);
            const char *label=i<TABS ? tabs[i] : items[i-TABS];
            char history[40];
            if (i==HISTORY_UNDO || i==HISTORY_REDO) {
                const Edit *edit=history_next(&u->history,i==HISTORY_REDO);
                if (edit) {
                    snprintf(history,sizeof history,"%s %s",label,edit->label);
                    label=history;
                }
            }
            text_fit(r,x+4*z,y+4*z,w-11*z,z,focus ? BG : TEXT,ALIGN_LEFT,label);
        }
    }
}

static bool confirming(const UI *u) {
    return u->deck.prompt || u->menu>=CONFIRM_NEW || u->picker==DELETE_SOUND ||
           u->picker==BUTTON_CONFIRM || (u->screen==SAMPLE_PAGE && u->sampler.dialog==DELETE_SAMPLE);
}

// Keep all destructive paths in one box. The file chooser uses the same
// geometry but still has a separate, reversible slot-selection step.
static void overlay(const UI *u, SDL_Renderer *r) {
    const Deck *d=&u->deck;
    char title[64]="", detail[96]="", note[96]="";
    if (d->prompt) {
        const char *titles[]={"","CLEAR LOOP?","DELETE LAYER?","QUIT?","CHANGE SONG?","SET SONG TEMPO?",
            "CLEAR MARKOV MEMORY?", "CLEAR MOVES?", "REPLACE MOVES?", "UPDATE SCENE?", "REPLACE RINGS?", "SAVE SEED ROW?"};
        strcpy(title,titles[d->prompt]);
        if (d->prompt==ASK_TEMPO) {
            Tempo t=u->bank->tempo[d->slot];
            int bpm=tempo_choice(t,d->octave);
            const Sample *sample=u->bank->slot+d->slot;
            int bars=loop_bars(&u->song,sample,sample->frames,bpm);
            snprintf(detail,sizeof detail,"%s   %s",u->sampler.entry[d->slot].name,t.weak ? "LOW CONFIDENCE" : "DETECTED");
            snprintf(note,sizeof note,"%d BPM > %d BPM   %d BAR%s   %s",u->song.bpm,bpm,bars,bars==1 ? "" : "S",
                     d->octave<0 ? "HALF" : d->octave ? "DOUBLE" : "ORIGINAL");
        } else if (d->prompt>=ASK_FORGET) {
            strcpy(detail,"THIS REPLACES THE CURRENT SETTINGS.");
        } else if (d->prompt==ASK_QUIT && !deck_exists(u)) strcpy(detail,"EXIT TUMBLEFLY?");
        else {
            strcpy(detail,d->prompt==ASK_DELETE ? "REMOVE THE SELECTED LAYER?" : "LIVE LAYERS WILL BE LOST.");
            strcpy(note,"BOUNCED WAV FILES STAY IN THE LIBRARY.");
        }
    } else if (u->picker==BUTTON_CONFIRM) {
        strcpy(title,"REDO ALL BUTTONS?");
        strcpy(detail,"USE YOUR CURRENT BUTTONS TO CHOOSE.");
        strcpy(note,"REVIEW THE NEW MAP BEFORE SAVING.");
    } else if (u->picker==DELETE_SOUND) {
        snprintf(title,sizeof title,"DELETE %s?",u->sampler.draft);
        strcpy(detail,"SONGS AND SAMPLE FILES WILL STAY.");
    } else if (u->screen==SAMPLE_PAGE && u->sampler.dialog==DELETE_SAMPLE) {
        snprintf(title,sizeof title,"DELETE REC %s?",u->sampler.entry[u->sampler.slot].name);
        strcpy(detail,"THIS REMOVES THE WAV FROM THE BANK.");
        strcpy(note,"OTHER SAVED SONGS MAY USE THIS FILE.");
    } else if (u->menu==CONFIRM_CLEAR) {
        strcpy(title,"CLEAR ARRANGEMENT?");
        strcpy(detail,"REMOVE ALL SCENES AND BLOCKS.");
        strcpy(note,"KEEP THIS MIX AS A NORMAL LOOP.");
    } else if (u->menu==CONFIRM_REMOVE) {
        snprintf(title,sizeof title,"REMOVE TRACK %d?",u->track+1);
        strcpy(detail,"KEEPS NOTES. ADD TRACK BRINGS IT BACK.");
    } else {
        bool save=u->menu==SAVE_SLOT || u->menu==CONFIRM_SAVE;
        int file=u->menu==CONFIRM_NEW ? NEW_FILE : save ? u->save_slot : u->choice;
        snprintf(title,sizeof title,"%s SONG%s",file==NEW_FILE ? "NEW" : save ? "SAVE" : "LOAD",confirming(u) ? "?" : "");
        if (file>0 && file<TUTORIAL_FILE) snprintf(detail,sizeof detail,"SLOT %02d",file);
        else if (file==KELLNER_FILE) strcpy(detail,"KELLNER FANTASIA");
        else strcpy(detail,file==NEW_FILE ? "STARTER SONG" : file_label(file,NULL,0));
        if (confirming(u)) strcpy(note,save ? "WRITE SONG TO THIS SLOT?" : "REPLACE CURRENT SONG AND EDITS?");
    }
    bool small=small_ui(u);
    int z=small ? 2 : 3, x=small ? 32 : 80, y=small ? 132 : 202, w=(small ? 640 : 1024)-2*x;
#ifdef UI_BOUNDS
    ui_layer(r,small_ui(u));
#endif
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,3,8,17,194);
    // Blend only the exposed margins. The centre is completely opaque.
    int top=!small ? 86 : u->picker || d->open || u->transfer.open || u->help ? 44 : 62;
    int bottom=small ? 419 : 678, height=103*z;
    SDL_Rect shade[]={{0,top,w+2*x,y-top},{0,y,x,height},{x+w,y,x,height},
                      {0,y+height,w+2*x,bottom-y-height}};
    SDL_RenderFillRects(r,shade,SDL_arraysize(shade));
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    rect(r,x,y,w,height,MINT);
    rect(r,x+z,y+z,w-2*z,101*z,BG);
    text_fit(r,x+8*z,y+12*z,w-16*z,z+1,TEXT,ALIGN_CENTRE,title);
    text_fit(r,x+8*z,y+36*z,w-16*z,z,GOLD,ALIGN_CENTRE,detail);
    text_fit(r,x+8*z,y+52*z,w-16*z,z,TEXT,ALIGN_CENTRE,note);
    if (u->menu==LOAD_SLOT || u->menu==SAVE_SLOT) {
        bool save=u->menu==SAVE_SLOT;
        // Keep slots and the first two lessons at their familiar positions.
        // The next interval is shared by the third lesson and the kit.
        int last=CALLS_FILE-KIT_FILE-2, pos=3*last*u->choice;
        if (u->choice>TUTORIAL2_FILE) {
            int offset=u->choice==TUTORIAL3_FILE ? 1 : 2*(1+u->choice-KIT_FILE);
            if (u->choice>=DIALOGUE_FILE) offset-=4;
            pos=TUTORIAL2_FILE*(6*last+offset)/2;
            // Share the interval before FORCES among the new songs and DIALOGUE.
            if ((u->choice>=CALLS_FILE && u->choice<TUTORIAL4_FILE) || u->choice==DIALOGUE_FILE)
                pos=TUTORIAL2_FILE*(3*last+2)+TUTORIAL2_FILE*(file_index(u->choice)-file_index(CALLS_FILE))/(TUTORIAL4_FILE-CALLS_FILE+1);
            // The later examples from TUTORIAL 4 through DNA sit between TUTORIAL 3 and the kit.
            if (u->choice==TUTORIAL4_FILE) pos=TUTORIAL2_FILE*(6*last+1)/2+TUTORIAL2_FILE/4;
            if (u->choice==BATTLE_FILE) pos=TUTORIAL2_FILE*(6*last+1)/2+3*TUTORIAL2_FILE/8;
            if (u->choice==MACHINES_FILE) pos=TUTORIAL2_FILE*(6*last+1)/2+7*TUTORIAL2_FILE/16;
            if (u->choice==GAMES_FILE) pos=TUTORIAL2_FILE*(6*last+1)/2+15*TUTORIAL2_FILE/32;
            if (u->choice>=NATURE_FILE && u->choice<NEW_FILE)
                pos=TUTORIAL2_FILE*(6*last+1)/2+31*TUTORIAL2_FILE/64+(u->choice-NATURE_FILE)*TUTORIAL2_FILE/(64*(NEW_FILE-NATURE_FILE));
            if (u->choice==BACH_FILE || u->choice==WTC_FILE)
                pos=TUTORIAL2_FILE*(3*last+1)+TUTORIAL2_FILE*(u->choice-KIT_FILE)/3;
        }
        scrollbar(r,x+w-6*z,y+8*z,56*z,save ? u->save_slot-1 : pos,1,save ? 16 : 4*last*TUTORIAL2_FILE+1);
    }
    rect(r,x+8*z,y+69*z,w-16*z,z,LINE);
    text_fit(r,x,y+80*z,w,z+1,MINT,ALIGN_CENTRE,confirming(u) ? "A YES / B NO" : "A CHOOSE / B BACK");
}

// Each row is a series of button/action pairs. Keep the two lines visible
// during notifications, including on top of modal screens.
static const char *short_hint(const char *s) {
    static const char *const names[][2]={
        {"LEFT / RIGHT","LFT/RGT"},{"LEFT/RIGHT","LFT/RGT"},{"UP / DOWN","UP/DN"},{"UP/DOWN","UP/DN"},
        {"B / MENU","B"},
        {"SELECT + X","SELECT+X"},{"D-PAD","PAD"},{"UP AT TOP","UP"},
        {"A + LEFT / RIGHT","A+DIR"},{"A + LEFT","A+LEFT"},{"A + RIGHT","A+RIGHT"},
        {"ROW / CHANGE","EDIT"},{"ROW / TRACK","ROW/TRK"},
        {"SHORTCUTS","MORE"},{"RELEASE TO EDIT","EDIT"},
        {"EDIT RHYTHM","RHYTHM"},{"PICK TOOL","TOOL"},
        {"INSERT","ADD"},{"DELETE","DEL"},{"PLAY TRIM","PLAY"},
        {"STOP / BACK","BACK"},{"RECORD TOOL","REC TOOL"},{"RECORD FX","REC FX"},
        {"RE-SEED","SEED"},{"PARAMETERS","EDIT"},{"HOLD EDIT","EDIT"},{"PREVIEW","HEAR"}
    };
    for (unsigned i=0; i<SDL_arraysize(names); i++) if (!strcmp(s,names[i][0])) return names[i][1];
    return s;
}

static int hint_pair(SDL_Renderer *r, bool small, int line, int x, const char *key, const char *label) {
    int y=small ? 442+21*line : 712+34*line;
    int width=12*strlen(key)+(small ? 6 : 12);
    int left=x+width+(small ? 4 : 9);
    int end=left+12*strlen(label);
    if (end>(small ? 640 : 1024)) return 0;
    rect(r,x,y-(small ? 3 : 6),width,small ? 19 : 26,line ? BLUE : MINT);
    text(r,x+(small ? 4 : 7),y,2,BG,"%s",key);
    text(r,left,y,2,TEXT,"%s",label);
    return end+(small ? 9 : 23);
}

static void hint_line(SDL_Renderer *r, bool small, int line, const char *key, ...) {
    int x=small ? 9 : 22;
    va_list args;
    va_start(args,key);
    while (key && x) {
        const char *label=va_arg(args,const char *);
        x=hint_pair(r,small,line,x,small ? short_hint(key) : key,small ? short_hint(label) : label);
        key=va_arg(args,const char *);
    }
    va_end(args);
}

// The tab bar has one reading order on both canvases. Omit inactive
// buttons at the source. Never shorten, rescale or clip a tab hint.
static void tab_hints(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    int screen=u->screen, row=u->cursor[screen], type=u->song.source[u->track].param[SOURCE_TYPE];
    const char *pad="MOVE", *a="EDIT", *b="BACK", *x="PREVIEW", *select=NULL, *what=NULL;
    bool edit=true;
    switch (screen) {
    case HOME:
        edit=false;
        pad="TRACK";
        a=u->add_tile ? "ADD" : (u->playing ? u->live.fx.mute : u->mute)&(1<<u->track) ? "UNMUTE" : "MUTE";
        b="TAPE STOP";
        x=u->add_tile ? NULL : "TOOL";
        select="SELECT"; what="THROW";
        break;
    case SOUND:
        row=u->sound_row;
        pad=row==engine_row(u)+GAIN+1 ? "TRIM DB" : "EDIT";
        edit=false;
        a=row==engine_row(u) ? "ENGINE" : row==engine_row(u)-1 ? "SAVE" : row==TONE_ROW ? "FILTER" :
          row==CATEGORY && type==LOOP ? "SAMPLE" : row<=PRESET && type!=LOOP ? "PRESETS" : NULL;
        int model=u->song.instrument[selected_instrument(u)].orch.model;
        if (row>engine_row(u) && model) pad=model==ORCH_BOW ? "BOW EDIT" :
            model==ORCH_KETTLE ? "KETTLE" : model==ORCH_HAMMER ? "HAMMER" :
            model==ORCH_COURSES ? "COURSES" : model==ORCH_SHAKER ? "SHAKER" : model>=ORCH_FURRUCO ? "PERC" : "WIND EDIT";
        if (row>engine_row(u) && u->song.instrument[selected_instrument(u)].piece.variant>=QUILL) {
            int field=piece_field(&u->song.instrument[selected_instrument(u)],row-engine_row(u));
            if (field==REGISTER) pad="REGISTER";
            if (field==DETAIL) pad="VEL SENS";
        }
        if (row>engine_row(u) && piece_field(&u->song.instrument[selected_instrument(u)],row-engine_row(u))==DRUM_MODEL) a="MODEL";
        x=type==DNA && !u->step_sound ? "MUTATE" : type==LOOP ? "SAMPLE" : !type && row<engine_row(u) ? "STEPS" : "PREVIEW";
        if (type==LOOP) { select="SELECT+A"; what="TEMPO"; }
        else if (type==DNA && !u->step_sound) { select="SELECT+X"; what="RESTORE"; }
        else if (row>=engine_row(u)) { select="SELECT+B"; what="RESET"; }
        break;
    case SOURCE: {
        int end=source_rows(type)+source_extra(type);
        pad="ROW/TRACK";
        if (!row) a="TOOL";
        else if (row==SOURCE_SCALE_ROW) { pad="EDIT"; a="SCALE"; }
        else if (row==end) a="CHORDS";
        else if (row==end+1) a="RHYTHM";
        else if (arpeg_row(type,row)) a="ARPEG";
        else if (type==LOOP && (row==LOOP_SAMPLE_ROW || source_field(u,row)==L_LENGTH ||
                                source_field(u,row)==L_START)) a="PICK";
        else a=NULL;
        edit=!a;
        if (edit) a="EDIT";
        if (tool_info[type].action) x=tool_info[type].action;
        if (type==AUTOMATON && source_field(u,row)==CELL_SEED) x="SEED";
        if (type==LOOP) { select="SELECT+A"; what="TEMPO"; }
        else if (type) { select="SELECT+DOWN"; what="REC TOOL"; }
        break;
    }
    case SAMPLE_PAGE: {
        const Sampler *s=&u->sampler;
        edit=false;
        pad="EDIT";
        b=s->hearing ? "STOP" : "BACK";
        if (s->panel==REC_PANEL) {
            bool armed=atomic_load(&u->queue->input.state) || u->capture;
            a=s->leveling || u->capture ? "CANCEL" : armed ? "STOP" : s->row==AUTO_SAMPLE_ROW ? "OPEN" :
              s->row==RECORD_KEY ? "RECORD" : s->row==DEVICE ? "SCAN" : s->row==AUTO_LEVEL ? "LISTEN" : "NEXT";
            x=u->capture ? NULL : armed ? a : "RECORD";
            if (armed) { pad=NULL; break; }
        } else {
            if (s->panel==LIB_PANEL) pad="PICK";
            a=s->panel==LIB_PANEL ? "RUN" : s->panel==EDIT_PANEL ? s->edit_row==EDIT_UNDO ? "UNDO" : "APPLY" : "USE";
            x="PLAY";
        }
        select="SELECT+UP/DOWN"; what="PANEL";
        break;
    }
    case SONG:
        edit=false;
        pad="EDIT";
        a=u->song_row==PUMP_ROW ? "ON/OFF" : u->song_row>=SCALE_ROW ? "OPEN" : NULL;
        x=u->song_row==TEMPO_ROW ? "TAP BPM" : u->song_row==PUMP_ROW ? "TRIGGER" : NULL;
        break;
    case ARRANGE:
        edit=false;
        row=u->arrange_row;
        pad=u->song.arrangement.length ? "EDIT" : NULL;
        a=!pad ? NULL : !row ? u->playing ? "QUEUE" : "RECALL" :
            row==SOUNDS_ROW || row==END_ROW ? "SWITCH" : row==CLEAR_ROW ? "CLEAR" :
            row==PART_ROW || row==EXIT_ROW || row==MODE_ROW ? "PICK" : NULL;
        x="CAPTURE";
        if (pad) { select="SELECT+A"; what="REPEAT"; }
        break;
    case SEQUENCE:
        pad="ROW/TRACK";
        if (row==1) x="TAP BPM";
        select="SELECT"; what="MORE";
        break;
    case CHAIN:
    case PHRASE:
        if ((screen==CHAIN ? selected_chain(u) : selected_phrase(u))==EMPTY) {
            pad=a=NULL;
        } else if (screen==PHRASE) { select="SELECT+A"; what="STEPS"; }
        else { select="SELECT+B"; what="UNLINK"; }
        break;
    case MATRIX:
        select="SELECT+B"; what="RESET";
        break;
    case VIEW:
        pad="MODE"; a=NULL; b="TO PLAY"; x="FULL"; edit=false;
        break;
    case BUS:
        pad="ROW/TRACK";
        edit=!fx_list(row);
        a=edit ? "EDIT" : "PICK";
        x="HOLD FX";
        select="SELECT"; what="MORE";
        break;
    }
    const char *key[]={screen==VIEW ? "LEFT/RIGHT" : "D-PAD",edit ? "A+D-PAD" : "A","B","X","Y","START","L/R",select ? select : "MENU"};
    const char *label[]={pad,a,b,x,"HELP",u->playing ? "STOP" : "PLAY","TAB",select ? what : "PAGES"};
    int at=0;
    for (int i=0; i<8; i++) {
        if (!i || i==5) at=small ? 9 : 22;
        if (!label[i]) continue;
        at=hint_pair(r,small,i>=5,at,key[i],label[i]);
#ifdef UI_BOUNDS
        if (!at) { fprintf(stderr,"Tab %d hint overflow: %s %s\n",screen,key[i],label[i]); abort(); }
#endif
        if (!at) return;
    }
}

static void hints(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    rect(r,0,small ? 419 : 678,small ? 640 : 1024,small ? 61 : 90,0x080e19);
    rect(r,0,small ? 419 : 678,small ? 640 : 1024,2,LINE);
    if (confirming(u)) {
        if (u->deck.prompt==ASK_TEMPO) hint_line(r,small,0,"LEFT/RIGHT","HALF / ORIGINAL / DOUBLE",NULL);
        else if (u->picker==BUTTON_CONFIRM) hint_line(r,small,0,"HOLD","OLD MENU OR B FOR 2 S TO ABORT SETUP",NULL);
        else if (u->deck.prompt && deck_exists(u)) hint_line(r,small,0,"B","BACK TO BOUNCE FIRST",NULL);
        return;
    }
    const char *start=u->playing ? "STOP" : "PLAY";
    int screen=u->screen;
    const char *clear="RESET";
    int source_type=u->song.source[u->track].param[SOURCE_TYPE];
    bool steering=stick_steer(u,u->track);
    StickMap map=stick_map(u,u->track,steering,u->playing && !u->sticks.word[u->track] &&
                          !u->writing && (u->song.automation.legacy_pads&(1<<u->track)) && pad_display(u,u->track));
    char axis[2][32];
    for (int j=0; j<2; j++) {
        const StickAxis *a=&map.axis[2*j];
        if (a[1].unit==PAD_IDLE || !strcmp(a->name,a[1].name)) snprintf(axis[j],32,"%s",a->name);
        else snprintf(axis[j],32,"%s/%s",a->name,a[1].name);
    }
    if (screen==CHAIN || (screen==SEQUENCE && u->cursor[screen]>=3)) clear="UNLINK";
    if (screen==PHRASE && u->column==NOTE) clear=selected_step(u)->note==EMPTY ? "ADD OFF" : "CLEAR";
    if (u->lead) {
        hint_line(r,small,0,"B / START","CANCEL COUNT-IN",NULL);
        hint_line(r,small,1,"BEAT 1",u->lead==LEAD_PLAY ? "PLAYBACK STARTS" : "RECORDING STARTS",NULL);
    } else if (atomic_load(&u->queue->fill)) {
        hint_line(r,small,0,"MENU + A","RELEASE TO END FILL",NULL);
    } else if (u->click_pending) {
        hint_line(r,small,0,"UP","RELEASE TO TOGGLE CLICK",NULL);
        hint_line(r,small,1,"MENU+UP","HOLD FOR METRONOME SETTINGS",NULL);
    } else if (u->held[MENU] && !u->consumed[MENU] && !u->job.pending) {
        hint_line(r,small,0,"LEFT","UNDO","RIGHT","REDO","UP","CLICK/HOLD SET","DOWN","TAP",NULL);
        if (u->keys && !u->menu) hint_line(r,small,1,"Y","KEYS HELP","START","REC WAV",NULL);
        else if (stick_home(u) && !u->add_tile)
            hint_line(r,small,1,"A","HOLD FILL","L/R","XY","X","MODE","Y","MOVES",NULL);
        else if (u->picker || u->menu || u->sampler.dialog)
            hint_line(r,small,1,"MENU","RELEASE TO GO BACK",NULL);
        else hint_line(r,small,1,"A","HOLD FILL","HOLD MENU","QUIT PROMPT","START","REC WAV",NULL);
    } else if (u->picker==EXPORT_NAME) {
        hint_line(r,small,0,"D-PAD","MOVE","A","TYPE","X","ERASE","B","CANCEL",NULL);
        hint_line(r,small,1,"START","KEEP TITLE",NULL);
    } else if (u->picker==EXPORT_PICKER) {
        hint_line(r,small,0,"UP/DOWN","CHOOSE","A","PICK","B","CANCEL",NULL);
        hint_line(r,small,1,"LEFT/RIGHT",u->cursor[EXPORT]==USB_BPM ? "JUMP 10" : "PAGE",
                  u->cursor[EXPORT]==USB_BPM ? "X" : NULL,"SONG BPM",NULL);
    } else if (u->picker==VARY_PICKER) {
        if (u->vary.prompt) {
            hint_line(r,small,0,"D-PAD","CHOOSE","A","CONTINUE","B","BACK",NULL);
            if (u->vary.toggle) hint_line(r,small,1,"L/R","CHAIN / PHRASE","Y","HELP",NULL);
            return;
        }
        const char *a=u->pick==VAR_KEEP ? "KEEP" : u->pick==VAR_REBUILD ? "REBUILD" :
                      u->pick==VAR_EXPAND || u->pick==VAR_TARGET ? "TOGGLE" : "VARY";
        hint_line(r,small,0,"D-PAD","EDIT","L/R","PAGE","A",a,"X","AGAIN",NULL);
        hint_line(r,small,1,"SELECT","A/B","B","DISCARD","Y","HELP",NULL);
    } else if (u->picker==VARY_HELP) {
        hint_line(r,small,0,"Y / B","BACK",NULL);
    } else if (u->picker==STRUM_EDITOR) {
        hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","CHANGE","X","HOLD TO HEAR",NULL);
        hint_line(r,small,1,"A","APPLY","B","CANCEL","Y","HELP",NULL);
    } else if (u->picker==STRUM_HELP) {
        hint_line(r,small,0,"B / Y","BACK",NULL);
    } else if (u->picker==STEP_EDITOR) {
        hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","EDIT","L/R","STEP","B","BACK",NULL);
        hint_line(r,small,1,"A",u->pick==STEP_CONDITION ? "LIST" : "CHANGE","A+B / SELECT+B","RESET","Y","HELP","START",start,"MENU+A","FILL",NULL);
    } else if (u->picker==CONDITION_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","APPLY","B","CANCEL","START",start,NULL);
    } else if (u->picker==STEP_HELP) {
        hint_line(r,small,0,"Y / B","BACK","START",start,"MENU+A","HOLD FILL",NULL);
    } else if (u->picker==SAVE_SOUND || u->picker==RENAME_SOUND) {
        hint_line(r,small,0,"D-PAD","MOVE","A","TYPE","X","ERASE",NULL);
        hint_line(r,small,1,"START","SAVE","B","CANCEL",NULL);
    } else if (u->picker==ARPEG_HELP) {
        hint_line(r,small,0,"Y / B","BACK","START",start,NULL);
    } else if (u->picker==ARPEG_EDITOR) {
        hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","CHANGE","Y","HELP","B","BACK",NULL);
        hint_line(r,small,1,"A",u->pick==A_MODE || u->pick==A_RATE ? "LIST" :
                  u->pick==A_GATE ? "ADD 5" : "CHANGE","START",start,"MENU","BACK",NULL);
    } else if (u->picker==ARPEG_MODE_PICKER || u->picker==ARPEG_RATE_PICKER) {
        hint_line(r,small,0,"D-PAD","MOVE","A","CHOOSE","B","CANCEL","START",start,NULL);
    } else if (u->picker==PRESET_PICKER) {
        hint_line(r,small,0,"LEFT/RIGHT","CATEGORY","UP/DOWN","SOUND","A","PICK","B","CANCEL",NULL);
        if (u->category==MY_SOUNDS) hint_line(r,small,1,"X","RENAME","SELECT+X","DELETE","START",start,NULL);
        else if (u->bank->pack) hint_line(r,small,1,"START",start,"MENU","CANCEL","PACK","CC0 SAMPLES",NULL);
        else hint_line(r,small,1,"START",start,"MENU","CANCEL",NULL);
    } else if (u->picker==MODEL_PICKER) {
        hint_line(r,small,0,"D-PAD","MODEL","A","PICK","B","CANCEL","Y","HELP",NULL);
    } else if (u->picker==ENGINE_PICKER) {
        hint_line(r,small,0,"D-PAD","ENGINE","A","PICK","X","PRESETS","B","CANCEL",NULL);
        hint_line(r,small,1,"START",start,"MENU","CANCEL",NULL);
    } else if (u->picker==TONE_EDITOR) {
        hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","CHANGE","A / B","DONE",NULL);
        hint_line(r,small,1,"START",start,"MENU","BACK",NULL);
    } else if (u->picker==SETUP_PICKER) {
        hint_line(r,small,0,"D-PAD","MOVE","A","CHOOSE","B","BACK",NULL);
        hint_line(r,small,1,"SETUP","BUTTONS / STICKS",NULL);
    } else if (u->picker==STICK_SETUP) {
        hint_line(r,small,0,"B","CANCEL","A","SKIP CLICK",NULL);
        hint_line(r,small,1,"STICKS","USE UNASSIGNED AXES AND BUTTONS",NULL);
    } else if (u->picker==STICK_HELP) {
        hint_line(r,small,0,"Y / B","MOVES",NULL);
        hint_line(r,small,1,"PLAY","MENU + Y OPENS MOVES",NULL);
    } else if (u->picker==STICK_EDITOR) {
        hint_line(r,small,0,"PAD","ROW / EDIT","X","REC MOVES","Y","HELP","B","BACK",NULL);
        hint_line(r,small,1,"SELECT + X","CLEAR MOVES","START",start,NULL);
    } else if (stick_home(u) && u->sticks.combo) {
        hint_line(r,small,0,"PAD",axis[u->sticks.combo-1],"A","LATCH / RELEASE",NULL);
        hint_line(r,small,1,"RELEASE",u->sticks.combo==2 ? "R TO CENTRE" : "L TO CENTRE","MENU + Y","MOVES",NULL);
    } else if (stick_home(u) && !u->add_tile && !u->held[L] && !u->held[R] &&
               (u->sticks.word[u->track] || pad_display(u,u->track))) {
        if (map.axis[1].flick)
            hint_line(r,small,0,"FLICK",map.axis[1].name,"RELEASE","CENTRE TO REARM",
                      "RIGHT",arpeg_enabled(&u->song,u->track) ? "ARP" : "SAME",NULL);
        else hint_line(r,small,0,"LEFT",axis[0],"RIGHT",axis[1],"L3/R3","LATCH",NULL);
        hint_line(r,small,1,"MENU+L/R","XY","MENU+X","MODE","MENU+Y","MOVES",NULL);
    } else if (u->sticks.available && u->sticks.knob.tracking && !u->layer && !u->keys && !u->menu && !u->help) {
        hint_line(r,small,0,"LEFT STICK","MOVE","TURN RIGHT STICK","EDIT",NULL);
        hint_line(r,small,1,"D-PAD","MOVE",screen==SOUND || screen==SONG || u->picker ? "LEFT/RIGHT" : "A + LEFT/RIGHT","EDIT",NULL);
    } else if (u->picker==TUNING_PICKER) {
        hint_line(r,small,0,"UP/DOWN","TUNING","LEFT/RIGHT","1 HZ","L/R","PRESETS","A+B / SELECT+B","RESET",NULL);
        hint_line(r,small,1,"A","APPLY","B / MENU","BACK","START",start,NULL);
    } else if (u->picker==KEY_SCALE_PICKER || u->picker==SCALE_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B","CANCEL","X","TUNING",NULL);
        if (u->picker==KEY_SCALE_PICKER) hint_line(r,small,1,"START",start,"MENU","BACK",NULL);
        else hint_line(r,small,1,"START",start,"SELECT+A",u->prefs.preview ? "PREVIEW ON" : "PREVIEW OFF","MENU","BACK",NULL);
    } else if (u->picker==MIDI_EDITOR) {
        if (source_type==LOOP && u->midi_row<=MIDI_PROGRAM_ROW)
            hint_line(r,small,0,"UP / DOWN","ROW","L/R","TRACK","LOOP","AUDIO ONLY",NULL);
        else hint_line(r,small,0,"UP / DOWN","ROW","LEFT / RIGHT","CHANGE","A",u->midi_row==MIDI_DELAY_ROW ? "ZERO" :
            u->midi_row>=MIDI_CLOCK_ROW || !u->midi_row ? "SWITCH" : "PICK","L/R","TRACK",NULL);
        hint_line(r,small,1,"START",start,"X","RESCAN","Y","HELP","B / MENU","BACK",NULL);
    } else if (u->picker==MIDI_HELP) {
        hint_line(r,small,0,"Y / B","BACK","START",start,NULL);
    } else if (u->picker>=PORT_PICKER && u->picker<=PROGRAM_PICKER) {
        hint_line(r,small,0,"UP / DOWN","MOVE","LEFT / RIGHT","JUMP","A","PICK","B / MENU","CANCEL",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==FX_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==LIVE_SCENE && !u->song.arrangement.length) {
        hint_line(r,small,0,"X","CAPTURE","B","BACK","Y","HELP",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==LIVE_SCENE) {
        hint_line(r,small,0,"D-PAD","BLOCK","A",u->playing ? "QUEUE" : "RECALL","X","CAPTURE","B","BACK",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker>=SCENE_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==CLICK_EDITOR) {
        hint_line(r,small,0,"D-PAD","EDIT","A",u->pick==CLICK_LEVEL ? "ADD 10" : "CHANGE","A+B / SELECT+B","RESET","B","BACK",NULL);
        hint_line(r,small,1,"MENU+UP","CLICK","MENU+DOWN","TAP BPM","START",start,NULL);
    } else if (u->picker==RHYTHM_EDITOR) {
        if (u->pick==CLICK_ROW) hint_line(r,small,0,"LEFT/RIGHT","ON/OFF","A","CLICK SETTINGS","A+B / SELECT+B","RESET",NULL);
        else if (u->pick==METER_ROW) hint_line(r,small,0,"D-PAD","ROW / CHANGE","A","METER LIST","A+B / SELECT+B","RESET","L/R","TRACK",NULL);
        else hint_line(r,small,0,"D-PAD","ROW / CHANGE","A+B / SELECT+B","RESET","L/R","TRACK",NULL);
        hint_line(r,small,1,"START",start,"B / MENU","BACK",NULL);
    } else if (u->picker==METER_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker>=SAMPLE_PICKER && u->picker<=SLICE_PICKER) {
        hint_line(r,small,0,"UP / DOWN","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        if (u->picker==SAMPLE_PICKER) hint_line(r,small,1,"X","LISTEN","START",start,NULL);
        else hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==CHORD_EDITOR) {
        hint_line(r,small,0,"D-PAD","MOVE","A","PICK","L/R","BARS","SELECT+A","INSERT","SELECT+B","DELETE",NULL);
        hint_line(r,small,1,"X","PRESETS","START",start,"B / MENU","BACK",NULL);
    } else if (u->picker) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B","CANCEL","X",u->prefs.preview ? "PREVIEW ON" : "PREVIEW OFF",NULL);
        if (u->picker==SOURCE_PICKER) hint_line(r,small,1,"L/R","PAGE","START",start,"MENU","CANCEL",NULL);
        else hint_line(r,small,1,"START",start,"MENU","CANCEL",NULL);
        if (small) return;
        if (u->writer) {
            unsigned drops=atomic_load(&u->queue->jam.drops);
            if (drops) text(r,525,746,2,0xff889b,"REC   %u DROPS",drops);
            else text(r,525,746,2,0xff889b,"REC   AUDITIONS GO TO JAM WAV");
        } else if (u->picker==SOURCE_PICKER && !track_enabled(&u->song,u->track)) text(r,672,746,2,GOLD,"TRACK OFF");
    } else if (u->job.pending) {
        hint_line(r,small,0,"EXPORT","WRITING WAV",NULL);
        if (u->job.usb) hint_line(r,small,1,"B","CANCEL EXPORT",NULL);
        else hint_line(r,small,1,"MENU","HOLD TO QUIT AFTER EXPORT",NULL);
    } else if (u->menu) {
        hint_line(r,small,0,"D-PAD",u->menu==PAGES ? "MOVE" : "SLOT","A","CHOOSE","B","CLOSE",NULL);
        if (u->menu==PAGES && (u->item==HISTORY_UNDO || u->item==HISTORY_REDO)) {
            const Edit *e=history_next(&u->history,u->item==HISTORY_REDO);
            hint_line(r,small,1,u->item==HISTORY_REDO ? "REDO" : "UNDO",e ? e->label : "EMPTY",NULL);
        } else if (u->menu==PAGES && u->item==CAPTION_SETTING)
            hint_line(r,small,1,"A","TOGGLE CAPTIONS","Y","HELP",NULL);
        else if (u->menu==PAGES && u->item==HW_COMPRESSOR)
            hint_line(r,small,1,"A","HW COMPRESSOR",u->prefs.hw_compressor_off ? "OFF" : "DEVICE","","Y","HELP",NULL);
        else if (u->menu==PAGES && u->item==DISPLAY_SIZE)
            hint_line(r,small,1,"A","DISPLAY SIZE",scale_label[u->prefs.ui_scale],"","Y","HELP",NULL);
        else hint_line(r,small,1,"Y","HELP","MENU","CLOSE",NULL);
    } else if (screen==SAMPLE_PAGE && u->sampler.dialog) {
        const Sampler *a=&u->sampler;
        if (a->dialog==AUTO_SETUP) {
            hint_line(r,small,0,"PAD","ROW / EDIT","A","CHOOSE","Y","HELP",NULL);
            hint_line(r,small,1,"START","AUTO-SAMPLE","B","BACK",NULL);
        } else if (a->dialog==AUTO_RUN) {
            hint_line(r,small,0,"B","CANCEL AND DISCARD ALL TAKES",NULL);
        } else if (a->dialog==AUTO_LIST) {
            hint_line(r,small,0,"UP/DOWN","PICK","LEFT/RIGHT","JUMP",NULL);
            hint_line(r,small,1,"A","CHOOSE","B","CANCEL",NULL);
        } else if (a->dialog==AUTO_HELP) {
            hint_line(r,small,0,"B","RETURN TO AUTO-SAMPLE",NULL);
        } else if (a->dialog==RENAME || a->dialog==AUTO_NAME) {
            hint_line(r,small,0,"D-PAD","MOVE","A","TYPE","X","ERASE",NULL);
            hint_line(r,small,1,"START","SAVE","B","CANCEL",NULL);
        }
    } else if (u->keys) {
        char n[8][16];
        bool slices=u->song.instrument[simple_patch(&u->song,u->track)].slices.count>1;
        for (int i=0; i<8; i++) {
            if (i<u->song.pad_count[u->track]) snprintf(n[i],sizeof n[i],"P%d",i+1);
            else if (slices) note_name(n[i],sizeof n[i],SLICE_C3+i+(u->octave>0 ? PADS : 0));
            else pitch_name(n[i],sizeof n[i],&u->song,pad_note(&u->song,i,u->octave));
        }
        const Instrument *held=&u->song.instrument[simple_patch(&u->song,u->track)];
        if (u->strum_keys[u->track] && plucked(held)) {
            int i=u->live_shape&4;
            hint_line(r,small,0,"UP",shape_name[i],"DOWN",shape_name[i+1],"LEFT",shape_name[i+2],"RIGHT",shape_name[i+3],"L/R","BANK",NULL);
            hint_line(r,small,1,"A/B","DOWN/UP","X/Y","STOP","SELECT",u->notes ? "END" : "REC",NULL);
            return;
        }
        if (held->orch.model>=ORCH_FURRUCO) {
            int model=held->orch.model;
            if (model==ORCH_FURRUCO) hint_line(r,small,0,"ALL PADS","HOLD FOR STROKE",NULL);
            else hint_line(r,small,0,"UP LEFT A X",model==ORCH_CARRACA ? "STRIKE" : "HEAD",
                           "DN RIGHT B Y",model==ORCH_CARRACA ? "SCRAPE" : "ARO",NULL);
            hint_line(r,small,1,"SELECT",u->notes ? "END" : "REC","MENU","EXIT KEYS",NULL);
            return;
        }
        if (held->orch.model==ORCH_SHAKER) {
            hint_line(r,small,0,"UP","R DN","DOWN","R UP","LEFT","L DN","RIGHT","L UP",NULL);
            hint_line(r,small,1,"A/B","R/L ACCENT","X/Y","R/L SWEEP","SELECT",u->notes ? "END" : "REC",NULL);
            return;
        }
        if (expressive(held->orch.model) || held->piece.variant>=TANGENT) {
            hint_line(r,small,0,"LEFT STICK UP",held->orch.model>=ORCH_JET ? "PRESSURE" : held->orch.model ? "VIBRATO" : "BEBUNG","L/R","OCTAVE",NULL);
            hint_line(r,small,1,"SELECT",u->notes ? "END" : "REC","MENU","EXIT KEYS",NULL);
            return;
        }
        if (small) {
            hint_line(r,true,0,"UP",n[0],"DOWN",n[1],"LEFT",n[2],"RIGHT",n[3],"L/R",slices ? "BANK" : "OCT",NULL);
            hint_line(r,true,1,"A",n[4],"B",n[5],"X",n[6],"Y",n[7],"SELECT",u->notes ? "END" : "REC",NULL);
            return;
        }
        hint_line(r,small,0,"UP",n[0],"DOWN",n[1],"LEFT",n[2],"RIGHT",n[3],"A",n[4],"B",n[5],"X",n[6],"Y",n[7],NULL);
        hint_line(r,small,1,"L/R",slices ? "BANK" : "OCTAVE","START",start,"SELECT",u->notes ? "END TAKE" : "REC NOTES","MENU","EXIT KEYS",NULL);
    } else if (u->held[NAV] && !u->consumed[NAV] && !u->layer &&
               (screen==HOME || screen==SOUND || screen==ARRANGE)) {
        hint_line(r,small,0,"Y","VARY","LEFT/RIGHT","TAB","START","QUIT PROMPT",NULL);
        if (screen==HOME) hint_line(r,small,1,"SELECT","THROW",NULL);
        else hint_line(r,small,1,"A",screen==SOUND ? "SAVE SOUND" : "REPEAT","B",screen==SOUND ? "RESET" : "REMOVE",NULL);
    } else if (screen==HOME && (u->held[L] || u->held[R])) {
        if (u->held[L]) hint_line(r,small,0,"L","REPEAT","LEFT","1/4","UP","1/8","RIGHT","1/16","DOWN","1/32",NULL);
        else hint_line(r,small,0,"R","FILTER","STICK","SWEEP","LEFT / RIGHT","LOW / HIGH","UP / DOWN","CENTER",NULL);
        hint_line(r,small,1,"B","TAPE STOP","SELECT","THROW","START",start,"MENU","PAGES",NULL);
    } else if (page_list(u) && (u->held[L] || u->held[R]) && !u->drawing) {
        hint_line(r,small,0,"UP/DOWN",screen==BUS ? "JUMP GROUP" : "JUMP PAGE",NULL);
        hint_line(r,small,1,"L/R","TAP FOR TAB",NULL);
    } else if (u->layer) {
        hint_line(r,small,0,"D-PAD","REPEAT","A","TAPE STOP","B","CRUSH","Y","THROW",NULL);
        hint_line(r,small,1,"STICK","FILTER","START","MUTE","SELECT","SOLO","X","RELEASE",NULL);
    } else if ((screen==SOURCE || (screen>=SEQUENCE && screen<=BUS)) && u->held[NAV] && !u->consumed[NAV]) {
        if (screen==BUS) hint_line(r,small,0,"UP","TAPE","DOWN","RECORD FX","X","TAPE PLAY",NULL);
        else if (screen==PHRASE) hint_line(r,small,0,"A","STEP OPTIONS","UP / DOWN","LANE",source_type ? NULL : "X","SOUND",NULL);
        else if (screen==SOURCE) hint_line(r,small,0,source_type==LOOP ? "A" : "DOWN",source_type==LOOP ? "SET TEMPO" : "RECORD TOOL",NULL);
        else if (screen==SEQUENCE) hint_line(r,small,0,"A","ARRANGE","X","MIDI","UP","TOOL","DOWN","FX",NULL);
        else hint_line(r,small,0,"UP","TOOL",NULL);
        hint_line(r,small,1,"LEFT/RIGHT",screen==BUS ? "GROUP" : "TAB","B",clear,"START","QUIT PROMPT",
                  vary_tab(screen) ? "Y" : NULL,"VARY",NULL);
    } else if (screen==SOURCE && u->drawing) {
        if (source_type==RAIN) hint_line(r,small,0,"D-PAD","MOVE","A","PLACE / REMOVE","X / B","PARAMETERS",NULL);
        else hint_line(r,small,0,"D-PAD","MOVE","A","TOGGLE","B","BACK","SELECT+A","SEED",NULL);
        hint_line(r,small,1,"A+B / SELECT+B","CLEAR","Y","HELP",NULL);
    } else if (screen==EXPORT && u->job.usb) {
        hint_line(r,small,0,"UP/DOWN","ROW","A","CHOOSE","B","BACK","Y","HELP",NULL);
        hint_line(r,small,1,"START","EXPORT",u->job.set.files>1 ? "L/R" : NULL,"FILE PREVIEW",NULL);
    } else if (screen==EXPORT) {
        hint_line(r,small,0,"D-PAD","ROW","A+D-PAD","EDIT","B","BACK","Y","HELP",NULL);
        hint_line(r,small,1,"START","EXPORT","A ON PRESET","CHOOSE",NULL);
    } else if (u->held[EDIT] && !u->consumed[EDIT] &&
               (screen==SOURCE || (screen>=SEQUENCE && screen<=BUS))) {
        hint_line(r,small,0,"LEFT/RIGHT","FINE","UP/DOWN","COARSE","B",clear,NULL);
        hint_line(r,small,1,"START",u->playing ? "STOP" : "LOOP PHRASE",NULL);
    } else tab_hints(u,r);
}

static void click_icon(SDL_Renderer *r, int x, int y, int z) {
    // Trapezoid case, swinging arm and sliding weight.
    color(r,MINT);
    for (int i=0; i<2*z; i++) {
        SDL_RenderDrawLine(r,x+i,y+8*z,x+2*z+i,y+z);
        SDL_RenderDrawLine(r,x+5*z+i,y+z,x+7*z+i,y+8*z);
        SDL_RenderDrawLine(r,x+3*z+i,y+8*z,x+8*z+i,y);
    }
    rect(r,x+2*z,y+z,5*z,z,MINT);
    rect(r,x,y+8*z,9*z,z,MINT);
    rect(r,x+6*z,y+2*z,3*z,2*z,BLUE);
}

#include "looper_draw.h"

// One badge, in priority order. Count-in also owns the transport digit
// so an armed notes or jam take cannot hide the countdown.
static int status_badge(const UI *u, char badge[32]) {
    const Jam *jam=&u->queue->jam;
    const LoopView *v=&u->live.loop;
    *badge=0;
    if (u->writer) {
        unsigned sec=atomic_load(&jam->elapsed)/RATE;
        snprintf(badge,32,"REC %02u:%02u",sec/60,sec%60);
        return GOLD;
    }
    if (u->recording || u->capture || atomic_load(&u->queue->input.state)) {
        strcpy(badge,u->recording ? "REC TOOL" : u->capture ? "REC TAPE" : "REC INPUT");
        return GOLD;
    }
    if (u->notes) snprintf(badge,32,"NOTES REC T%d",u->armed_track+1);
    else if (atomic_load(&u->queue->fill)) strcpy(badge,"FILL");
    else if (deck_exists(u)) {
        if (v->state==LP_PLAY && v->frames && v->bars) {
            int bar=1+(int64_t)v->pos*v->bars/v->frames;
            snprintf(badge,32,"LOOP \1 %d/%d",bar>v->bars ? v->bars : bar,v->bars);
        } else snprintf(badge,32,"LOOP %s",loop_state[v->state]);
        return v->state==LP_DUB || v->state==LP_REC ? GOLD : MINT;
    } else if (u->lead) snprintf(badge,32,"%s IN %d",u->lead==LEAD_PLAY ? "PLAY" :
        u->lead==LEAD_LOOP ? "LOOP" : u->lead==LEAD_NOTES ? "NOTES" : "REC",u->remaining);
    return GOLD;
}

static void status_header(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u), modal=u->picker || u->deck.open || u->transfer.open || u->help;
    int z=small ? 2 : 3, w=small ? 640 : 1024;
    int y=modal ? (small ? 4 : 9) : (small ? 26 : 39);
    int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : u->song.bpm;
    if (u->lead) text(r,5*z,y,z,GOLD,"IN%2d",u->remaining);
    else text(r,5*z,y,z,u->playing ? MINT : TEXT,"%s",u->playing ? "PLAY" : "STOP");
    text(r,35*z,y,z,TEXT,"%3d BPM",bpm);
    char badge[32];
    int ink=status_badge(u,badge);
    if (*badge) {
        rect(r,81*z,y-z,84*z,9*z,ink);
        text_fit(r,83*z,y,80*z,z,BG,ALIGN_CENTRE,badge);
    }
    if (u->song.rhythm.click || u->lead) {
#ifdef UI_BOUNDS
        ui_bounds(r,171*z,y-z,10*z,9*z,"CLICK");
#endif
        click_icon(r,171*z,y-z,z);
    }
    if (u->transfer.waiting) text(r,186*z,y,z,GOLD,"WAIT");
    else if (atomic_load(&u->transfer.running)) text(r,186*z,y,z,MINT,"WIFI");
    int cpu=(int)fminf(u->live.cpu+0.5f,999);
    int tint=cpu>=100 ? 0xff6372 : cpu>=75 ? GOLD : MINT;
    int meter=w-106;
    text(r,meter,y,2,tint,"CPU %3d%%",cpu);
#ifdef UI_BOUNDS
    ui_bounds(r,meter,y+15,94,2,"CPU BAR");
#endif
    rect(r,meter,y+15,94,2,LINE);
    if (cpu) rect(r,meter,y+15,94*(cpu>100 ? 100 : cpu)/100,2,tint);
    unsigned drops=u->writer ? atomic_load(&u->queue->jam.drops) : 0;
    if (drops) text(r,215*z,y,2,GOLD,"DROP %u",drops>999 ? 999 : drops);
    else if (u->p95>0) text(r,215*z,y,2,MUTED,small ? "P95 %4.1F" : "P95 %4.1F MS",fminf(u->p95,99.9f));

    // Scene and chord have their own line. Modal titles share its left half.
    if (u->picker==VARY_PICKER || u->picker==VARY_HELP) return;
    int line=modal ? (small ? 27 : 46) : (small ? 46 : 64);
    int x=modal ? (small ? 376 : 665) : (small ? 10 : 16);
    if (!modal && u->screen==HOME && !u->keys) {
        if (!u->add_tile) text(r,x,line,2,stick_steer(u,u->track) ? GOLD : BLUE,"T%d STICK %s",u->track+1,stick_steer(u,u->track) ? "STEER" : "FX");
        else text(r,x,line,2,MUTED,"ADD TRACK");
        x+=186;
        if (small) {
            int tiles[TRACKS], n=simple_tiles(&u->song,tiles);
            if (n>4) text(r,594,line,2,MUTED,"%d/2",1+tile_position(u,tiles,n)/4);
        } else {
            char readout[32]="";
            stick_readout(u,readout);
            text_fit(r,602,line,404,2,*readout || u->writing ? GOLD : BLUE,ALIGN_RIGHT,*readout ? readout : u->writing ? "REC MOVES" : "MENU+X MODE");
        }
    }
    const Arrangement *a=&u->song.arrangement;
    bool running=a->length && u->playing && !u->looping && u->live.transport==u->queue->requested &&
                 (unsigned)u->live.slot<(unsigned)a->length;
    bool cue=running && (unsigned)u->live.queued<(unsigned)a->length;
    char info[48]="";
    if (a->length) {
        int id=u->letter, bars=a->scene[id].bars, bar=running ? u->live.bar+1 : 1;
        if (bar>bars) bar=bars;
        bool ending=running && !cue && !a->loop && bars && u->live.slot==a->length-1 && bar>=bars-1;
        char count[16], state[16];
        if (!running) strcpy(count,u->looping ? "PHR" : u->playing ? "CUE" : "EDIT");
        else if (!bars) strcpy(count,"HOLD");
        else snprintf(count,sizeof count,"%d/%d",bar,bars);
        if (cue) snprintf(state,sizeof state,"NEXT %c",'A'+a->order[u->live.queued]);
        else strcpy(state,ending ? (bar==bars ? "ENDS NOW" : "END NEXT") : a->loop ? "LOOP" : "END STOP");
        snprintf(info,sizeof info,"%c %s  %s",'A'+id,count,state);
    }
    if (!cue && u->song.progression.count) {
        char name[32];
        int i=u->playing && (unsigned)u->live.chord<(unsigned)u->song.progression.count ? u->live.chord : 0;
        chord_label(name,u->song.root,u->song.progression.chord[i],false);
        if (!*info) snprintf(info,sizeof info,"CHORD %s",name);
        else {
            if (modal && small) {
                char *state=strstr(info,"  ");
                if (state) *state=0;
            }
            snprintf(info+strlen(info),sizeof info-strlen(info),"  %s%s",
                     !modal && (!small || u->screen==HOME) ? "CHORD " : "/ ",name);
        }
    }
    if (*info) text_fit(r,x,line,modal ? w-x-10 : small && u->screen!=HOME ? 320 : 390,2,GOLD,modal ? ALIGN_RIGHT : ALIGN_LEFT,info);
    if (!modal && u->screen!=HOME) {
        const char *hint=u->screen==BUS ? u->layer ? "X LIVE FX" : "SELECT+LEFT/RIGHT GROUP" :
            u->screen==EXPORT ? "START RENDER" :
            u->screen==SOUND || u->screen==SOURCE || u->screen==SONG ? "HOLD L/R + UP/DOWN PAGE" : "L/R TAB";
        if (u->screen==BUS && u->cursor[BUS]>=AMP_ROW && !u->layer && amp_count(&u->song)>AMP_BUDGET)
            hint="DRIVE 0 BYPASSES AMP";
        if (u->screen==VIEW)
            text(r,w-184,line,2,stick_steer(u,u->track) ? GOLD : BLUE,"T%d STICK %s",u->track+1,stick_steer(u,u->track) ? "STEER" : "FX");
        else if (small && u->screen==BUS && u->capture)
            text(r,430,line,2,GOLD,"TAPE %5.1F SEC",u->live.captured/(double)RATE);
        else text_fit(r,small ? 343 : 660,line,small ? 287 : 350,2,MUTED,ALIGN_RIGHT,hint);
    }
}

static const Caption *playing_caption(const UI *u) {
    if (!u->prefs.captions || !u->playing || !u->cue.index || u->live.slot==EMPTY ||
        u->cue.transport!=u->queue->requested || u->cue.revision!=u->live.revision ||
        (unsigned)u->live.letter>=(unsigned)u->song.arrangement.count) return NULL;
    return &u->song.arrangement.scene[u->live.letter].caption[u->cue.index-1];
}

static void caption_line(SDL_Renderer *r, int x, int y, int z, const char *line) {
    char buf[CAPTION_WIDTH+1];
    const char *music="^@*~";
    strcpy(buf,line);
    for (char *p=buf; *p; p++) {
        const char *slot=strchr(music,*p);
        if (slot) *p=2+(slot-music);
    }
    text(r,x,y,z,BLUE,"%s",buf);
}

static void toast(const UI *u, SDL_Renderer *r) {
    Uint32 now=SDL_GetTicks();
    char buf[64];
    const char *message=u->message;
    if (u->screen==SAMPLE_PAGE && !u->picker && u->sampler.work.thread) {
        snprintf(buf,sizeof buf,"WORKING  %d%%",atomic_load(&u->sampler.work.progress));
        message=buf;
    } else if (u->tap_until && !SDL_TICKS_PASSED(now,u->tap_until)) {
        if (u->taps<2) strcpy(buf,"TEMPO   TAP AGAIN");
        else snprintf(buf,sizeof buf,"TAP TEMPO   %d BPM",u->song.bpm);
        message=buf;
    } else if (!u->message_until || SDL_TICKS_PASSED(now,u->message_until)) {
        if (!u->saved_until || SDL_TICKS_PASSED(now,u->saved_until)) {
            const Caption *p=playing_caption(u);
            bool small=small_ui(u);
            if (p && u->screen!=VIEW)
                caption_line(r,small ? 10 : 22,small ? 422 : 682,small ? 2 : 3,
                             p->line[u->cue.elapsed>=3600 && *p->line[1]]);
            return;
        }
        snprintf(buf,sizeof buf,"SAVED TO SCENE %c",'A'+u->saved_letter);
        message=buf;
    }
    bool small=small_ui(u);
    int margin=small ? (!strcmp(message,DHCP_UNAVAILABLE) ? 3 : 10) : 22;
    text_fit(r,margin,small ? 422 : 682,(small ? 640 : 1024)-2*margin,small ? 2 : 3,GOLD,ALIGN_LEFT,message);
}

// Leave the status line independent of the scrolling window, even during REC.
static void tab_header(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    int w=small ? 640 : 1024, z=small ? 2 : 3, n=small ? 5 : 7;
    int first=u->screen-n/2;
    if (first<0) first=0;
    if (first>TABS-n) first=TABS-n;

    if (u->keys && !u->menu) {
        text(r,8*z,3*z,z,MINT,"KEYS  /  T%d",u->track+1);
        if (u->strum_keys[u->track] && plucked(&u->song.instrument[simple_patch(&u->song,u->track)]))
            text(r,106*z,3*z,z,GOLD,"STRUM  %s",shape_name[u->live_shape]);
        text(r,w-80*z,3*z,z,BLUE,"MENU+Y HELP");
    } else if (u->screen==EXPORT) text(r,8*z,3*z,z,MINT,"EXPORT");
    else {
        int cell=(w-24*z)/n;
        if (first) text(r,4*z,2*z,z,BLUE,"<");
        if (first+n<TABS) text(r,w-10*z,2*z,z,BLUE,">");
        for (int i=0; i<n; i++) {
            int tab=first+i, mid=12*z+i*cell+cell/2;
            bool sel=tab==u->screen;
            int size=tab==SEQUENCE && !small ? 2 : z;
            if (sel) rect(r,mid-cell/2+1,z,cell-2,10*z,MINT);
            text(r,mid-3*size*(int)strlen(tabs[tab]),6*z-7*size/2,size,sel ? BG : MUTED,"%s",tabs[tab]);
        }
    }
}

static void hint_bar(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    if (!u->picker && !u->deck.open && !u->transfer.open) tab_header(u,r);
    status_header(u,r);
    if (u->song_end && !u->menu && !u->lead && u->screen!=VIEW) {
        rect(r,0,small ? 419 : 678,small ? 640 : 1024,small ? 61 : 90,0x080e19);
        text(r,small ? 12 : 24,small ? 442 : 710,small ? 2 : 3,GOLD,"SONG END  /  PRESS START ON PLAY TO REPLAY");
        text(r,small ? 12 : 24,small ? 462 : 742,2,TEXT,"ARRANGE  /  UP TO CLEAR ARRANGEMENT");
    } else hints(u,r);
}

// Show the actual group boundaries and one full bar of velocity emphasis.
static void beat_strip(SDL_Renderer *r, const Song *s, int y, int play) {
    int n=bar_steps(s), width=920/n;
    for (int i=0; i<n; i++) {
        int x=52+i*width, h=10+accent_at(s,i)/3;
        if (group_start(s,i)) h+=13;
        rect(r,x,y-h,width-5,h,i==play ? TEXT : !i ? MINT : group_start(s,i) ? BLUE : i%2 ? LINE : DIM);
    }
}

static const char *const transition_name[]={"CUT","FADE","FILL"};

static void arrange_page(const UI *u, SDL_Renderer *r) {
    const Arrangement *a=&u->song.arrangement;
    bool live=u->picker==LIVE_SCENE;
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker==TRANSITION_PICKER) {
        const char *hint[]={"CHANGE AT THE BAR LINE","CROSSFADE INTO THE NEXT SCENE","TAPE STOP ON THE LAST QUARTER NOTE"};
        text(r,26,46,3,TEXT,"TRANSITION");
        for (int i=0; i<TRANSITIONS; i++) {
            int y=128+164*i;
            bool active=u->pick==i;
            rect(r,28,y,968,147,active ? MINT : PANEL);
            text(r,58,y+27,5,active ? BG : BLUE,"%s",transition_name[i]);
            text(r,58,y+94,3,active ? BG : TEXT,"%s",hint[i]);
            for (int j=0; j<20; j++) {
                int height=i==SCENE_CUT ? 46 : i==SCENE_FILL ? 46-j*j/9 : 46-2*j;
                rect(r,700+j*13,y+70-height,10,height,active ? BG : MINT);
                if (i==SCENE_FADE) rect(r,700+j*13,y+19,10,2*j,active ? PANEL : BLUE);
            }
        }
        return;
    }
    if (u->picker==SCENE_PICKER) {
        text(r,26,46,3,TEXT,"PICK SCENE");
        for (int i=0; i<SCENES; i++) {
            int x=26+(i%4)*245, y=98+i/4*139;
            bool active=u->pick==i;
            rect(r,x,y,235,129,active ? MINT : PANEL);
            text(r,x+16,y+17,5,active ? BG : i<a->count ? MINT : DIM,"%c",'A'+i);
            if (i>=a->count) continue;
            const SongScene *c=&a->scene[i];
            text(r,x+77,y+26,3,active ? BG : TEXT,"%d BPM",c->state.bpm);
            text(r,x+16,y+84,3,active ? BG : BLUE,"%s",meters[c->state.rhythm.meter].name);
            text(r,x+110,y+87,2,active ? BG : TEXT,!c->bars ? "HOLD" : c->bars==1 ? "1 BAR" : "%d BARS",c->bars);
        }
        return;
    }
    bool small=small_ui(u);
    int z=small ? 2 : 3;
    if (live && !small) text(r,26,46,3,TEXT,"SCENE");
    if (!a->length) {
        rect(r,small ? 12 : 26,41*z,small ? 616 : 972,135*z,PANEL);
        text(r,22*z,59*z,small ? 3 : 5,MINT,"CAPTURE YOUR FIRST SCENE");
        text(r,22*z,91*z,z,TEXT,"SET TRACKS, KEY, TEMPO AND RHYTHM.");
        text(r,22*z,108*z,z,TEXT,"PRESS X TO ADD THIS MIX TO THE TIMELINE.");
        text(r,22*z,137*z,z,BLUE,"CHOOSE CAPTURED TO RECALL SOUNDS TOO.");
        return;
    }
    int pos=u->block, id=a->order[pos], top=pos/8*8;
    const SongScene *c=&a->scene[id];
    int order_y=small ? 64 : 88, y=small ? 86 : 125, w=small ? 71 : 111, h=small ? 62 : 102;
    scrollbar(r,small ? 632 : 1005,y,h,top,a->length-top<8 ? a->length-top : 8,a->length);
    text(r,small ? 12 : 28,order_y,2,MUTED,"ORDER  %02d / %02d",pos+1,a->length);
    if (u->playing && u->live.slot>=0)
        text(r,small ? 208 : 338,order_y,2,MINT,"PLAYING  %02d   BAR %d",u->live.slot+1,u->live.bar+1);
    if (u->playing && u->live.queued>=0)
        text(r,small ? 494 : 763,order_y,2,GOLD,"QUEUED  %02d",u->live.queued+1);
    for (int i=top; i<top+8 && i<a->length; i++) {
        int x=small ? 12+77*(i-top) : 26+123*(i-top), letter=a->order[i];
        const SongScene *b=&a->scene[letter];
        bool focus=pos==i && (live || u->arrange_row==TIMELINE);
        int tint=scale_tint[letter%SCALE_GROUPS];
        rect(r,x,y,w,h,focus ? MINT : PANEL);
        text(r,x+w/2-5*z,y+2*z,2*z,focus ? BG : tint,"%c",'A'+letter);
        char length[16]="HOLD";
        if (b->bars) snprintf(length,sizeof length,small ? "%d" : b->bars==1 ? "%d BAR" : "%02d BARS",b->bars);
        text_fit(r,x,y+h-12*z,w,2,focus ? BG : TEXT,ALIGN_CENTRE,length);
        if (i==pos) rect(r,x,y+h-2*z,w,2*z,focus ? TEXT : MINT);
        if (u->playing && (i==u->live.slot || i==u->live.queued))
            rect(r,x,y-3*z,w,2*z,i==u->live.slot ? MINT : GOLD);
    }
    const SceneState *s=&c->state;
    char root[12];
    note_name(root,sizeof root,s->root);
    if (live) {
        text(r,10*z,96*z,z+1,MINT,"SCENE %c",'A'+id);
        char key[80];
        snprintf(key,sizeof key,"%s   %s   %+d",root,
                 degree_mode(&s->tuning) ? tuning_name[s->tuning.id] : scale_info[s->scale].name,c->transpose);
        text_fit(r,126*z,100*z,190*z,z,TEXT,ALIGN_LEFT,key);
        text(r,10*z,123*z,z+1,TEXT,"%d BPM   %s   SWING %d%%",s->bpm,meters[s->rhythm.meter].name,s->rhythm.swing);
        for (int t=0; t<TRACKS; t++) {
            int x=small ? 12+77*t : 26+123*t, bit=1<<t;
            bool on=s->enabled&bit;
            rect(r,x,152*z,w,w,PANEL);
            text(r,x+w/2-6*z,158*z,z,on ? TEXT : DIM,"T%d",t+1);
            text_fit(r,x,174*z,w,2,on ? BLUE : DIM,ALIGN_CENTRE,!on ? "OFF" : c->mute&bit ? "MUTE" : "ON");
        }
    } else {
        const char *label[]={"","SCENE","LENGTH","EXIT","FADE","BPM RAMP","LIFT","KEY","SCALE","SOUNDS","END"};
        char value[ARRANGE_ROWS][24];
        snprintf(value[PART_ROW],24,"%c  >",'A'+id);
        snprintf(value[DURATION_ROW],24,!c->bars ? "HOLD" : c->bars==1 ? "1 BAR" : "%d BARS",c->bars);
        snprintf(value[EXIT_ROW],24,"%s  >",transition_name[c->transition]);
        snprintf(value[FADE_ROW],24,c->fade==1 ? "1 BAR" : "%d BARS",c->fade);
        snprintf(value[RAMP_ROW],24,!c->ramp ? "OFF" : c->ramp==1 ? "1 BAR" : "%d BARS",c->ramp);
        snprintf(value[LIFT_ROW],24,"%+d",c->transpose);
        snprintf(value[ROOT_ROW],24,"%s",root);
        snprintf(value[MODE_ROW],24,"%s",degree_mode(&s->tuning) ? tuning_name[s->tuning.id] : scale_info[s->scale].name);
        snprintf(value[SOUNDS_ROW],24,"%s",c->sounds ? "CAPTURED" : "PREVIOUS");
        snprintf(value[END_ROW],24,"%s",a->loop ? "LOOP" : "STOP");
        for (int i=1; i<START_ROW; i++) {
            int x=small ? 12+(i>5)*311 : 26+(i>5)*493, top=(small ? 158 : 253)+(i-1)%5*(small ? 38 : 61);
            bool active=u->arrange_row==i;
            rect(r,x,top,small ? 305 : 480,small ? 34 : 53,active ? MINT : PANEL);
            text(r,x+5*z,top+5*z,z,active ? BG : TEXT,"%s",label[i]);
            int size=strlen(value[i])>14 ? 2 : z;
            text_fit(r,x+60*z,top+5*z,small ? 176 : 279,size,active ? BG : MINT,ALIGN_RIGHT,value[i]);
        }
        bool clear=u->arrange_row==CLEAR_ROW;
        rect(r,small ? 323 : 519,small ? 348 : 558,small ? 305 : 480,small ? 34 : 53,clear ? MINT : PANEL);
        text(r,small ? 333 : 536,small ? 358 : 575,z,clear ? BG : GOLD,"CLEAR ARRANGEMENT      >");
        if (u->arrange_row==START_ROW || c->row || c->caption[0].bar || u->arrange_row==END_ROW) {
            bool focus=u->arrange_row==START_ROW;
            rect(r,small ? 12 : 26,small ? 348 : 558,small ? 305 : 480,small ? 34 : 53,focus ? MINT : PANEL);
            text(r,small ? 22 : 41,small ? 358 : 573,z,focus ? BG : TEXT,"START ROW            %02X",c->row);
        } else text(r,small ? 12 : 28,small ? 358 : 579,z,BLUE,"%c   %d BPM   %s   %d%%",'A'+id,s->bpm,
             meters[s->rhythm.meter].name,s->rhythm.swing);
    }
    const char *tip[]={"EDITING A SCENE CHANGES ALL ITS BLOCKS","A PICKS A SCENE FOR THIS BLOCK",
        "HOLD WAITS FOR A LIVE CUE. EXPORT PLAYS ONE BAR.","A PICKS HOW THIS SCENE ENDS",
        "FADE LENGTH USES THE NEXT SCENE METER","RAMP FROM THE LAST TEMPO TO THIS SCENE",
        "TRANSPOSE IN SEMITONES","SET THE SCENE ROOT BEFORE LIFT","A PICKS THE SCALE",
        "CAPTURED RESTORES TOOLS, SOUNDS AND SEED","LOOP REPEATS THE ENTIRE ORDER","FIRST SEQUENCE ROW / LEFT AND RIGHT EDIT",
        "KEEP THIS MIX AND RETURN TO A NORMAL LOOP"};
    if (!live && u->prefs.captions && !u->arrange_row && c->caption[0].bar) {
        int n=1;
        while (n<CAPTIONS && c->caption[n].bar) n++;
        const Caption *cue=c->caption+(SDL_GetTicks()-u->cue.since)/7200%n;
        int y=small ? 384 : 618;
        text(r,small ? 12 : 28,y,2,MINT,"%c BAR %02d",'A'+id,cue->bar);
        for (int i=0; i<2; i++) caption_line(r,small ? 130 : 162,y+18*i,2,cue->line[i]);
        return;
    }
    const char *line=live ? u->playing ? "A QUEUES THIS BLOCK FOR THE NEXT BAR" : "A RECALLS ALL CAPTURED SETTINGS" : tip[u->arrange_row];
    text_fit(r,small ? 12 : 28,small ? 396 : 634,small ? 616 : 968,z,MUTED,ALIGN_LEFT,line);
}

static void click_page(const UI *u, SDL_Renderer *r) {
    const ClickSettings *c=&u->prefs.click;
    const char *label[]={"METRONOME","CLICK LEVEL","SOUND","COUNT-IN","PRACTICE CLICK","CLICK IN RECORDINGS"};
    const char *tip[]={"SAVED WITH THE SONG OR SCENE","50% IS THE ORIGINAL BEEP LEVEL","BEAT ONE HAS THE HIGHEST PITCH",
        "BEFORE PLAY, JAM REC AND NOTE TAKES","TURN ON METRONOME TO PLAY WHILE STOPPED","INCLUDE THE CLICK IN JAM WAV ONLY"};
    const char *sound[]={"BEEP","WOOD","HAT"}, *bars[]={"OFF","1 BAR","2 BARS"};
    char level[16];
    snprintf(level,sizeof level,"%d%%",c->level);
    const char *value[]={u->song.rhythm.click ? "ON" : "OFF",level,sound[c->sound],bars[c->bars],
                         c->practice ? "ON" : "OFF",c->record ? "ON" : "OFF"};
    bool small=small_ui(u);
    int z=small ? 2 : 3, x=small ? 16 : 46, w=small ? 608 : 932, top=small ? 54 : 99;
    if (!small) text(r,28,46,3,TEXT,"METRONOME");
    for (int i=0; i<CLICK_ROWS; i++) {
        bool active=u->pick==i;
        int y=top+i*23*z+(i ? 5*z : 0);
        rect(r,x,y,w,21*z,active ? MINT : PANEL);
        text(r,x+6*z,y+7*z,z,active ? BG : TEXT,"%s",label[i]);
        text(r,x+w-6*z-6*(z+1)*(int)strlen(value[i]),y+5*z,z+1,active ? BG : MINT,"%s",value[i]);
    }
    text(r,x,top+148*z,z,BLUE,"%s",tip[u->pick]);
    text(r,x,top+161*z,z,MUTED,"ONLY METRONOME ON/OFF IS SAVED WITH THE SONG");
}

static void rhythm_page(const UI *u, SDL_Renderer *r) {
    const Song *s=&u->song;
    const Rhythm *a=&s->rhythm;
    const Meter *m=&meters[a->meter];
    int t=u->rhythm_track;
    const Feel *f=&s->feel[t];
    bool loop=s->source[t].param[SOURCE_TYPE]==LOOP;
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker==CLICK_EDITOR) { click_page(u,r); return; }
    if (u->picker==METER_PICKER) {
        text(r,28,46,3,TEXT,"METER");
        for (int i=0; i<METERS; i++) {
            int y=98+92*i;
            bool active=u->pick==i;
            const Meter *v=&meters[i];
            rect(r,26,y,972,82,active ? MINT : PANEL);
            text(r,52,y+23,5,active ? BG : TEXT,"%s",v->name);
            text(r,238,y+30,3,active ? BG : BLUE,"%s",v->group[i==a->meter ? a->group : 0]);
            for (int j=0; j<v->beats; j++) {
                unsigned starts=v->starts[i==a->meter ? a->group : 0];
                int h=starts&(1u<<j) ? 36 : 22;
                rect(r,452+35*j,y+59-h,26,h,active ? BG : MINT);
            }
            if (i==a->meter) text(r,900,y+29,3,active ? BG : MINT,"NOW");
        }
        return;
    }
    bool small=small_ui(u);
    if (small) {
        text(r,15,51,3,MINT,"SONG");
        text(r,328,51,3,BLUE,"T%d %s",t+1,tool_info[s->source[t].param[SOURCE_TYPE]].name);
    } else {
        text(r,28,46,3,TEXT,"RHYTHM");
        text(r,38,96,3,MINT,"SONG");
        text(r,534,96,3,BLUE,"TRACK %d   %s",t+1,tool_info[s->source[t].param[SOURCE_TYPE]].name);
    }
    const char *label[]={"METER","GROUPS","SWING","SWING GRID","DOWNBEAT","BACKBEAT","OFFBEAT","METRONOME",
                         "SPEED","SWING","TIMING","VELOCITY"};
    const char *hint[]={"A OPENS THE METER LIST","CHANGE GROUPS IN 5/4 AND 7/8","DELAY ALTERNATE NOTES",
                        "SWING PAIRS OF 8THS OR 16THS","FIRST BEAT OF THE BAR","SECONDARY GROUPS OR BEATS 2 AND 4",
                        "EIGHTHS BETWEEN ACCENTS","LIVE CLICK FOLLOWS GROUPS",
                        "RATE RELATIVE TO SONG TEMPO","USE SONG / OFF / OWN DELAY","RANDOM DELAY FROM SONG SEED",
                        "RANDOM LEVEL CHANGE FROM SONG SEED"};
    for (int i=0; i<(loop ? RATE_ROW+1 : RHYTHM_ROWS); i++) {
        bool active=i==u->pick;
        int x=i<RATE_ROW ? 26 : 522, y=138+(i%RATE_ROW)*52;
        char v[24];
        switch (i) {
        case METER_ROW: snprintf(v,sizeof v,"%s >",m->name); break;
        case GROUP_ROW: snprintf(v,sizeof v,"%s",m->group[a->group]); break;
        case GRID_ROW: strcpy(v,a->eighth ? "1/8" : "1/16"); break;
        case CLICK_ROW: strcpy(v,a->click ? "ON >" : "OFF >"); break;
        case RATE_ROW: strcpy(v,speed_names[f->speed]); break;
        case OVERRIDE_ROW:
            if (f->swing<=0) strcpy(v,f->swing ? "USE SONG" : "OFF");
            else snprintf(v,sizeof v,"%d%%",f->swing);
            break;
        case TIMING_ROW: snprintf(v,sizeof v,"%d MS",f->timing); break;
        default: snprintf(v,sizeof v,"%d%%",i==SWING_ROW ? a->swing : i==DOWNBEAT_ROW ? a->down :
                          i==BACKBEAT_ROW ? a->back : i==OFFBEAT_ROW ? a->off : f->velocity);
        }
        if (small) {
            x=i<RATE_ROW ? 12 : 324;
            y=82+i%RATE_ROW*32;
            rect(r,x,y,304,29,active ? MINT : PANEL);
            text(r,x+8,y+8,2,active ? BG : TEXT,"%s",label[i]);
            int size=strlen(v)>7 ? 2 : 3;
            text(r,x+296-6*size*strlen(v),y+(29-size*7)/2,size,active ? BG : MINT,"%s",v);
            continue;
        }
        rect(r,x,y,476,46,active ? MINT : PANEL);
        text(r,x+18,y+12,3,active ? BG : TEXT,"%s",label[i]);
        text(r,x+456-18*(int)strlen(v),y+12,3,active ? BG : MINT,"%s",v);
    }
    if (small) {
        text(r,334,242,2,BLUE,"%s",loop ? "STRETCH / REPITCH" : "HUMANIZE");
        int step=600/bar_steps(s);
        for (int i=0; i<bar_steps(s); i++) {
            int h=6+accent_at(s,i)/4;
            rect(r,17+i*step,380-h,step-3,h,u->playing && i==u->live.bar_step ? TEXT : group_start(s,i) ? MINT : DIM);
        }
        text(r,16,391,2,MUTED,"%s",hint[u->pick]);
        return;
    }
    text(r,540,396,3,BLUE,"%s",loop ? "STRETCH / REPITCH" : "HUMANIZE");
    text(r,540,439,2,TEXT,"%s",loop ? "TRIM AND FREE IGNORE SPEED" : "TIMING AND VELOCITY USE THE SONG SEED");
    text(r,540,474,2,TEXT,"%s",loop ? "NO SWING OR HUMANIZE" : "FREE HITS IGNORE SWING");
    beat_strip(r,s,621,u->playing ? u->live.bar_step : EMPTY);
    text(r,52,646,3,MUTED,"%s",hint[u->pick]);
}

#include "small.h"

static const char *const usb_rows[]={"PRESET","TITLE","BPM","KEY","STEMS"};

static const char *usb_option(const UI *u, int row, int choice, char buf[32]) {
    if (row==USB_BPM) {
        int bpm=u->job.set.plan.effective;
        if (choice==1 || (!choice && !bpm)) return choice ? "OMIT" : "AUTO / OMIT";
        snprintf(buf,32,choice ? "LABEL / %d" : "AUTO / %d",choice ? choice+38 : bpm);
        return buf;
    }
    if (row==USB_KEY) {
        if (!choice) return "OMIT";
        const char *key=usb_keys[choice];
        snprintf(buf,32,"%c%s %s",key[0],key[1]=='b' ? " FLAT" : "",choice>12 ? "MINOR" : "MAJOR");
        return buf;
    }
    if (row==USB_STEMS) return choice ? "ON" : "OFF";
    return choice ? "USB WAV" : "STANDARD";
}

static void portable_page(const UI *u, SDL_Renderer *r) {
    const ExportJob *j=&u->job;
    const UsbSet *set=&j->set;
    bool small=small_ui(u);
    int z=small ? 2 : 3, x=small ? 16 : 28, w=small ? 608 : 968;
    int row=u->cursor[EXPORT];
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker==EXPORT_NAME) {
        if (small) small_name(r,"EXPORT TITLE",j->draft,j->key,USB_TITLE);
        else normal_name(r,"EXPORT TITLE",j->draft,j->key,USB_TITLE);
    } else if (u->picker==EXPORT_PICKER) {
        int n=export_choices(u), first=u->pick-3;
        if (first>n-7) first=n-7;
        if (first<0) first=0;
        text(r,x,16*z,z+1,MINT,"EXPORT / %s",usb_rows[j->usb ? row : USB_PRESET]);
        for (int i=first; i<first+7 && i<n; i++) {
            char buf[32];
            bool sel=u->pick==i;
            int y=(38+21*(i-first))*z;
            rect(r,x,y,w-12,18*z,sel ? MINT : PANEL);
            text(r,x+6*z,y+4*z,z+1,sel ? BG : TEXT,"%s",usb_option(u,row,i,buf));
        }
        scrollbar(r,x+w-5,38*z,144*z,first,7,n);
        if (row==USB_BPM || row==USB_KEY)
            text(r,x,190*z,z,BLUE,"%s",row==USB_KEY ? "CONFIRM SOUNDING KEY OR OMIT" : "FILENAME ONLY / DOES NOT CHANGE PLAYBACK");
    } else {
        int top=small ? 60 : 94, dy=small ? 27 : 45;
        rect(r,x,top,w,6*dy,PANEL);
        const UsbRequest *a=&j->request;
        int choices[]={1,0,a->bpm>0 ? a->bpm-38 : a->bpm+1,a->key,a->stems};
        for (int i=0; i<USB_ROWS; i++) {
            char buf[32];
            int y=top+dy/2+i*dy;
            text(r,x+6*z,y,z,MUTED,"%s",usb_rows[i]);
            const char *value=i==USB_NAME ? a->title : usb_option(u,i,choices[i],buf);
            grid_cell(r,small,x+56*z,y,w/2-57*z,row==i,value);
        }
        int right=x+w/2+5*z;
        text(r,right,top+dy/2,z,MINT,"FULL SONG / ORIGINAL");
        text(r,right,top+dy*3/2,z,TEXT,"STEREO 16 BIT / 44.1 KHZ");
        if (!j->error) {
            text(r,right,top+dy*5/2,z,TEXT,"%.3F S",set->plan.frames/44100.);
            text(r,right,top+dy*7/2,z,TEXT,"%d %s / %.2F MB",set->files,set->files==1 ? "FILE" : "FILES",set->bytes/1e6);
        }
        if (set->plan.frames && !set->plan.effective) text(r,right,top+dy*9/2,z,GOLD,"TEMPO CHANGES");
        if (set->check_key) text(r,x+6*z,top+dy*11/2,z,GOLD,"CHECK KEY / TUNING OR LIFT");
        int y=top+7*dy;
        if (j->error) text(r,x,y,z,GOLD,"%s",j->error);
        else {
            int track=0, left=j->preview;
            for (int i=0; i<TRACKS && left; i++) if (set->mask&(1<<i)) { track=i+1; left--; }
            char leaf[64];
            usb_leaf(leaf,set->leaf,track);
            text(r,x,y,z,BLUE,"EXPORTS / %s   %d OF %d",track ? "DRY TRACK" : "MASTER",j->preview+1,set->files);
            int chunk=w/(6*z);
            text(r,x,y+dy,z,TEXT,"%.*s",chunk,leaf);
            if ((int)strlen(leaf)>chunk) text(r,x,y+2*dy,z,TEXT,"%s",leaf+chunk);
            if (j->pending) {
                int progress=atomic_load(&j->progress);
                text(r,x,y+3*dy,z,GOLD,"RENDERING %d%%",progress);
                rect(r,x,y+4*dy,w,4*z,LINE);
                if (progress>0) rect(r,x,y+4*dy,w*progress/100,4*z,MINT);
            }
        }
    }
    hint_bar(u,r);
}



static void stick_page(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    int x=small ? 16 : 32, w=small ? 608 : 960, z=small ? 2 : 3;
    int top=small ? 62 : 96, dy=small ? 37 : 60;
    const Sticks *s=&u->sticks;
    const char *title=u->picker==STICK_SETUP ? "STICK SETUP" : u->picker==STICK_HELP ? "STICKS / HELP" : "STICKS / MOVES";
    text(r,x,small ? 27 : 46,z,MINT,"%s",title);
    rect(r,x,top-14,w,2,LINE);
    if (u->picker==STICK_SETUP) {
        const char *prompt[]={"LEFT STICK RIGHT","LEFT STICK UP","RIGHT STICK RIGHT","RIGHT STICK UP","CLICK L3","CLICK R3"};
        text(r,x,top+dy,z,MUTED,"STEP %d / 6",s->step+1);
        text(r,x,top+dy*3,z+2,BLUE,"%s",s->waiting ? "RETURN TO CENTRE" : prompt[s->step]);
        text(r,x,top+dy*5,z,TEXT,"RELEASE AFTER EACH MOVE");
        text(r,x,top+dy*6,z,MUTED,"BUTTON BINDINGS TAKE PRIORITY");
    } else if (u->picker==STICK_HELP) {
        int t=u->track;
        StickMap m=stick_map(u,t,true,false);
        const StickAxis *a=m.axis;
        char left[56],right[56];
        snprintf(left,sizeof left,"STEER T%d  LEFT   %s / %s",t+1,a[0].name,a[1].name);
        snprintf(right,sizeof right,"          RIGHT  %s / %s",a[2].name,a[3].name);
        StickMap fx=stick_map(u,t,false,false);
        char filter[56],space[56];
        snprintf(filter,sizeof filter,"FX LEFT    %s / %s",fx.axis[0].name,fx.axis[1].name);
        snprintf(space,sizeof space,"FX RIGHT   %s / %s",fx.axis[2].name,fx.axis[3].name);
        const char *lines[]={"MENU + X   FX / STEER ON PLAY",filter,space,left,right,
                             a[1].flick ? "FLICK ONCE THEN CENTRE TO REARM" :
                             "HOLD TO STEER / RELEASE TO CENTRE",
                             "MENU + L / R THEN D-PAD   MOVE LEFT / RIGHT",
                             "A WHILE HELD OR L3 / R3   LATCH / RELEASE",
                             "X IN MOVES   REPLACE FROM TOP / START STOPS"};
        for (int i=0; i<9; i++) text(r,x,top+dy*i+6,z,i==3 || i==4 ? BLUE : TEXT,"%s",lines[i]);
    } else {
        int t=u->track;
        const PadLane *lane=&u->song.automation.lane[t];
        PadMove m=lane->point[s->point];
        bool steer=lane->count ? !!(m.word&PAD_STEER) : u->prefs.steer;
        StickMap map=stick_map(u,t,steer,lane->count && (u->song.automation.legacy_pads&(1<<t)));
        const char *labels[]={"STICK MODE","MIDI CC 74 / 71","POINT","LEFT X","LEFT Y","RIGHT X","RIGHT Y","MOVE TYPE","LATCH"};
        char axis[4][24];
        for (int i=0; i<4; i++) {
            snprintf(axis[i],24,"%s  %s",labels[ST_X+i],map.axis[i].name);
            labels[ST_X+i]=axis[i];
        }
        const char *hold[]={"OFF","LEFT","RIGHT","BOTH"};
        text(r,x+93*z,small ? 27 : 46,z,BLUE,"T%d %5d MOVES",t+1,lane->count);
        int width=small ? 364 : 564;
        for (int i=0; i<ST_ROWS; i++) {
            char buf[24];
            if (i==ST_MODE) strcpy(buf,u->prefs.steer ? "STEER" : "FX");
            else if (i==ST_CC) strcpy(buf,u->song.pad_cc&(1<<t) ? "ON" : "OFF");
            else if (!lane->count) strcpy(buf,"-");
            else if (i==ST_POINT) snprintf(buf,sizeof buf,"%d",s->point+1);
            else if (i==ST_DEST) strcpy(buf,m.word&PAD_STEER ? "STEER" : "FX");
            else if (i==ST_LATCH) strcpy(buf,hold[(m.word>>28)&3]);
            else snprintf(buf,sizeof buf,"%+d",pad_axis(m.word,i-ST_X));
            bool focus=i==u->pick;
            int y=top+dy*i;
            rect(r,x,y,width,dy-3,focus ? MINT : PANEL);
            text(r,x+10,y+dy/4,z,focus ? BG : TEXT,"%s",labels[i]);
            text(r,x+width-12-6*z*strlen(buf),y+dy/4,z,focus ? BG : MINT,"%s",buf);
        }
        int col=x+width+16;
        text(r,col,top+dy,z,TEXT,"LEFT     RIGHT");
        pad_plot(r,col,top+dy*2,small ? 108 : 178,6,m.word);
        if (lane->count) {
            text(r,col,top+dy*6,z,GOLD,"STEP %d",1+m.tick/TICKS);
            text(r,col,top+dy*7,z,TEXT,"TICK %d / 6",1+m.tick%TICKS);
        } else text(r,col,top+dy*6,z,MUTED,"NO MOVES");
        if (u->writing) text(r,col,top+8*dy,z,GOLD,"RECORDING");
    }
    hint_bar(u,r);
}

static void setup_page(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    int x=small ? 20 : 48, z=small ? 2 : 3, w=small ? 600 : 928;
    int top=small ? 78 : 130, dy=small ? 106 : 168;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    {
        const char *label[]={"BUTTONS","STICKS","BACK"};
        const char *info[]={"REMAP THE D-PAD AND BUTTONS",
            u->sticks.mapped ? "STICKS ALREADY MAPPED BY SDL" : "SET STICK DIRECTIONS AND CLICKS",
            "RETURN TO THE PAGE MENU"};
        text(r,x,small ? 27 : 46,z,MINT,"SETUP");
        for (int i=0; i<3; i++) {
            bool sel=u->pick==i;
            int y=top+dy*i;
            rect(r,x,y,w,dy-12,sel ? MINT : PANEL);
            text(r,x+20,y+8*z,z+2,sel ? BG : TEXT,"%s",label[i]);
            text(r,x+20,y+dy/2+4*z,z,sel ? BG : MUTED,"%s",info[i]);
        }
    }
    hint_bar(u,r);
}

// Category rail with a scrolling bank. Moving the cursor never mutates
// the song, so cancel is safe even when several tracks share a patch.
static void sounds_page(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    int z=small ? 2 : 3, x=small ? 16 : 28, w=small ? 608 : 968;
    int top=small ? 66 : 102, dy=small ? 39 : 62;
    int id=selected_instrument(u);
    const Instrument *a=&u->song.instrument[id];
    const int *p=a->param;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker==SAVE_SOUND || u->picker==RENAME_SOUND) {
        const char *title=u->picker==SAVE_SOUND ? "SAVE AS MY SOUND" : "RENAME MY SOUND";
        text(r,x,small ? 27 : 46,z,MINT,"MY SOUNDS");
        if (small) small_name(r,title,u->sampler.draft,u->sampler.key,NAME_LEN);
        else normal_name(r,title,u->sampler.draft,u->sampler.key,NAME_LEN);
        hint_bar(u,r);
        return;
    }
    const char *title=u->picker==MODEL_PICKER ? "DRUM MODEL" : u->picker==ENGINE_PICKER ? "ENGINE" : u->picker==TONE_EDITOR ? "TONE" : "PRESETS";
    text(r,x,small ? 27 : 46,z,MINT,"%s / T%d",title,u->track+1);
    if (u->picker==ENGINE_PICKER || u->picker==MODEL_PICKER) {
        bool drum=u->picker==MODEL_PICKER;
        for (int i=0; i<(drum ? DRUMS+PLATES-1 : TYPES); i++) {
            bool active=i==u->pick;
            int left=x+i%4*w/4, y=top+i/4*dy*7/4;
            rect(r,left,y,w/4-3*z,dy*7/4-3*z,active ? MINT : PANEL);
            text(r,left+6*z,y+7*z,z,active ? BG : TEXT,"%s",drum ? drums[i] : type_name[i]);
            if ((drum ? drum_choice(a) : p[TYPE])==i) text(r,left+6*z,y+18*z,z,active ? BG : BLUE,"NOW");
        }
    } else if (u->picker==TONE_EDITOR) {
        text(r,x+83*z,small ? 27 : 46,z,TEXT,"%s",type_name[p[TYPE]]);
        int rows=tone_rows(u,p[TYPE]);
        for (int i=0; i<rows; i++) {
            int f=tone_field(p[TYPE],i), y=top+dy*(1+i);
            bool active=i==u->pick;
            char buf[32];
            patch_value(buf,sizeof buf,f,p[f]);
            rect(r,x,y,w,dy-2*z,active ? MINT : PANEL);
            text(r,x+7*z,y+5*z,z,active ? BG : TEXT,"%s",names[f]);
            if (i && param_max[f]>=100) {
                rect(r,x+w/3,y+7*z,w/3,3*z,active ? BG : LINE);
                rect(r,x+w/3,y+7*z,w/3*p[f]/param_max[f],3*z,active ? TEXT : MINT);
            }
            text(r,x+w-64*z,y+5*z,z,active ? BG : BLUE,"%s",buf);
        }
        static const char *const desc[]={"LOW PASS","HIGH PASS","BAND PASS","BAND REJECT","FOUR-POLE LOW PASS"};
        text(r,x,top,z,MUTED,"%s   /   %d HZ",desc[p[FILTER_TYPE]],p[CUTOFF]);
        text(r,x,top+8*dy,z,BLUE,"LEFT / RIGHT ON TONE SETS CUTOFF");
    } else {
        bool mine=u->category==MY_SOUNDS, maps=u->category==CAT_MAPS;
        int list[ALL_PRESETS], n=maps ? u->bank->maps : mine ? u->sounds.count : preset_group(u->bank,u->category,list);
        int current=my_sound_index(u,a);
        if (maps) current=map_find(u->bank,a->folder);
        else if (!mine) current=current==EMPTY ? preset_id(a) : EMPTY;
        int first=u->pick<4 || n<=8 ? 0 : u->pick>n-5 ? n-8 : u->pick-3;
        // Scroll through the same categories as left/right in the picker.
        int col=x+w/4, group[MY_SOUNDS+1], rows=0, selected=0;
        int cat=CAT_BASS;
        do {
            if (cat==u->category) selected=rows;
            group[rows++]=cat;
            cat=next_category(u,cat,1,false);
        } while (cat!=CAT_BASS);
        int start=selected<7 ? 0 : selected-7;
        if (start>rows-14) start=rows-14;
        int line=small ? 20 : 33, heading=small ? 56 : 91;
        bool rock=u->category==CAT_ROCK, baroque=u->category==CAT_BAROQUE;
        bool strings=u->category==CAT_STRINGS;
        bool winds=u->category==CAT_WINDS || u->category==CAT_BRASS;
        int name_width=u->category==CAT_WINDS ? 112 : strings || winds ? 99 : baroque ? 106 : rock ? 86 : 76;
        if (u->category==CAT_PLUCK)
            for (int j=first; j<first+8 && j<n; j++)
                if (list[j]==ALTO_GUITAR || list[j]==CLASSICAL_GUITAR) name_width=99;
        int engine=col+(name_width+(strings || winds || baroque ? 5 : 7))*z, filter=col+159*z;
        top=heading+12*z;
        dy=small ? 36 : 58;
        text_fit(r,x+83*z,small ? 27 : 46,90*z,z,TEXT,ALIGN_LEFT,category_name[u->category]);
        text(r,x,heading,z,MINT,"CATEGORY");
        text(r,col+3*z,heading,z,MINT,"NAME");
        text(r,engine,heading,z,MINT,"%s",maps ? "KEYS X LAYERS" : "ENGINE");
        if (!maps) text(r,filter,heading,z,MINT,"FILTER");
        scrollbar(r,col-4*z,top,14*line-1,start,14,rows);
        if (start) text(r,col-21*z,heading,z,BLUE,"<");
        if (start+14<rows) text(r,col-12*z,heading,z,BLUE,">");
        for (int i=start; i<start+14; i++) {
            int y=top+(i-start)*line, cat=group[i];
            if (cat==u->category) rect(r,x,y,w/4-6*z,line-1,MINT);
            text_fit(r,x+2*z,y+(line-7*z)/2,w/4-9*z,z,cat==u->category ? BG : MUTED,ALIGN_LEFT,category_name[cat]);
        }
        scrollbar(r,x+w+4,top,8*dy-2*z,first,8,n);
        for (int i=first; i<first+8 && i<n; i++) {
            int index=mine || maps ? i : list[i];
            const MySound *sound=mine ? &u->sounds.item[i] : NULL;
            const KeyMap *map=maps ? u->bank->map[i] : NULL;
            const int *v=maps ? default_instrument.param : mine ? sound->patch.param : preset[index].core;
            int f=mine || maps ? v[FILTER_TYPE] : preset[index].filter;
            bool active=i==u->pick;
            int y=top+dy*(i-first);
            rect(r,col,y,3*w/4,dy-2*z,active ? MINT : PANEL);
            y+=5*z;
            text_fit(r,col+3*z,y,name_width*z,z,active ? BG : TEXT,ALIGN_LEFT,maps ? map->name : mine ? sound->name : preset[index].name);
            if (maps) text(r,engine,y,z,active ? BG : MUTED,"%d X %d",map->roots,map->layers);
            else {
                const char *kind=mine && *sound->patch.folder ? "AUTO" : v[SLOT]>=SAMPLES ? "PACK" : type_name[v[TYPE]];
                int model=mine ? sound->patch.orch.model :
                    index>=SOLO_VIOLIN && index<PRESETS ? preset_sound(index).orch.model : 0;
                if (model) kind=(const char *[]){"","BOW","JET","REED","LIP","KETTLE","HAMMER","COURSES","SHAKER","FRICTION","JAWBONE","DRUM"}[model];
                text_fit(r,engine,y,72*z,z,active ? BG : MUTED,ALIGN_LEFT,kind);
                text_fit(r,filter,y,42*z,z,active ? BG : BLUE,ALIGN_LEFT,filter_name[f]);
            }
            if (index==current) text(r,x+w-22*z,y,z,active ? BG : MINT,"NOW");
        }
        text(r,x,top+8*dy+2*z,z,BLUE,"%02d / %02d",u->pick+1,n);
        bool wind_patch=winds && list[u->pick]>=SOPRANINO && list[u->pick]<=TROMBONE;
        const char *info=wind_patch ? "ALL SETTINGS / ATTACK TYPE" : strings ? "ALL SETTINGS / BOW STROKE" : baroque ? "ALL SETTINGS / REGISTER + VEL SENS" : rock ? "HATS CHOKE ON GROUP 1" : !maps && !mine && u->category>=CAT_808 ? "KICK / SNARE / HAT / TOM / ACCENT" : "";
        if (!maps && !mine && list[u->pick]>=TIMPANI && list[u->pick]<=GLOCKENSPIEL) {
            int id=list[u->pick];
            info=id<=TIMPANI_HARD ? "ROLL / X2 OR X3 ON TWO LANES" :
                 id<=GRAND ? "LEVEL / HAMMER TOUCH" : id<=ARCHLUTE ? "ALL SETTINGS / COURSE + SPLIT" :
                 id==HARP ? "LONG GAT / ROTATE LANES" : id<=PLENUM ? "ALL SETTINGS / HARMONICS" :
                 "ALL SETTINGS / HARDNESS + RING";
        }
        if (!maps && !mine && (list[u->pick]==ALTO_GUITAR || list[u->pick]==CLASSICAL_GUITAR))
            info="SINGLE STRINGS / PICK + RING";
        if (!maps && !mine && list[u->pick]>=ARPA && list[u->pick]<=BAJO)
            info=(const char *[]){"LOW COPY / TRIM +4 AND SNAP","A D F# B / PHRASE STRUM","12 STRINGS / D G B E",
                "JALAO / SHORT GAT AND SNAP","60-63 R/L  64-65 HIT  66-67 SWEEP","E1 TO G3 / SHORT GAT"}[list[u->pick]-ARPA];
        if (!maps && !mine && list[u->pick]>=REQUINTO && list[u->pick]<=TAMBORA)
            info=(const char *[]){"BANDOLIN / D4 G4 B4 E4","16 WIRES / F# B E A D G",
                "HOLD STROKE / LEVEL PRESSURE","60 STRIKE / 61 SCRAPE","60 HEAD / 61 ARO"}[list[u->pick]-REQUINTO];
        if (mine && *u->sounds.item[u->pick].patch.folder && map_find(u->bank,u->sounds.item[u->pick].patch.folder)==EMPTY)
            info="INSTRUMENT MISSING / TRIANGLE";
        if (mine && !u->bank->pack && u->sounds.item[u->pick].patch.param[SLOT]>=SAMPLES)
            info="CC0 PACK MISSING / TRIANGLE TONES";
        text_fit(r,col,top+8*dy+2*z,3*w/4,z,MUTED,ALIGN_LEFT,info);
    }
    hint_bar(u,r);
}

static void arpeg_page(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u), editor=u->picker==ARPEG_EDITOR, rates=u->picker==ARPEG_RATE_PICKER;
    int z=small ? 2 : 3, x=small ? 16 : 28, w=small ? 608 : 968;
    int top=small ? 60 : 94, dy=small ? 39 : 62;
    const Arpeggiator *a=u->song.arpeg+u->track;
    const char *title=editor ? "ARPEGGIATOR" : rates ? "ARPEG / RATE" :
                      u->picker==ARPEG_HELP ? "ARPEG / HELP" : "ARPEG / MODE";
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    text(r,x,small ? 27 : 46,z,MINT,"%s / T%d",title,u->track+1);
    if (u->picker==ARPEG_HELP) {
        const char *lines[]={
            "TOOL    A ON ARPEGGIATOR",
            "MODE    OFF RESTORES THE ORIGINAL TRACK",
            "KEYS    HOLD PADS OR MIDI / RECORD ON TRACKER",
            "HARMONY    SONG CHORDS AT ROLE OCTAVE",
            "TOOL    HITS HELD FOR A QUARTER NOTE",
            "RATE    T FOR TRIPLETS / SWING IN RHYTHM",
            "GATE    NOTE LENGTH AS A PERCENT OF THE STEP",
            "LATCH    RELEASE ALL THEN PLAY A NEW CHORD",
            "RETRIGGER    RESTART ORDER WITH A NEW CHORD",
            "ACCENT    EMPHASISE STEP ONE OF EACH FOUR",
            "PLAY    RIGHT STICK OR MENU + R AND D-PAD",
            "RIGHT FOR FASTER    UP FOR LONGER GATES",
            "PHRASE ARP IS A SEPARATE TRACKER EFFECT"
        };
        for (int i=0; i<13; i++)
            text(r,x,top+i*(small ? 27 : 43),z,i==0 || i==10 ? BLUE : TEXT,"%s",lines[i]);
    } else {
        static const char *const label[]={"MODE","INPUT","RATE","OCTAVES","GATE","LATCH","RETRIGGER","ACCENT"};
        static const char *const order[]={"SOUND TRACK AS WRITTEN","LOW TO HIGH","HIGH TO LOW","CLIMB THEN DESCEND",
                                         "DESCEND THEN CLIMB","SONG SEED","IN PRESS ORDER","PLAY TOGETHER"};
        char octaves[12], gate[16];
        snprintf(octaves,sizeof octaves,"%d",a->octaves);
        snprintf(gate,sizeof gate,"%d%%",a->gate);
        const char *values[]={arpeg_modes[a->mode],arpeg_inputs[a->input],arpeg_rates[a->rate],octaves,gate,
                              a->latch ? "ON" : "OFF",a->retrigger ? "NEW CHORD" : "FREE RUN",
                              a->accent ? "1 IN 4" : "OFF"};
        for (int i=0; i<A_ROWS; i++) {
            bool active=i==u->pick;
            int y=top+dy*i, ink=active ? BG : TEXT;
            rect(r,x,y,w,dy-2*z,active ? MINT : PANEL);
            text(r,x+6*z,y+5*z,z,ink,"%s",editor ? label[i] : rates ? arpeg_rates[i] : arpeg_modes[i]);
            if (editor) {
                if (i==A_GATE || i==A_OCTAVES) {
                    int size=w/4;
                    rect(r,x+w/3,y+7*z,size,3*z,active ? LINE : BG);
                    rect(r,x+w/3,y+7*z,size*(i==A_GATE ? a->gate : a->octaves*25)/100,3*z,active ? TEXT : MINT);
                }
                text(r,x+w*2/3,y+5*z,z,active ? BG : BLUE,"%s",values[i]);
            } else {
                text(r,x+w/4,y+5*z,z,ink,"%s",rates ? (i%2 ? "TRIPLET" : "STRAIGHT") : order[i]);
                if (i==(rates ? a->rate : a->mode)) text(r,x+w-30*z,y+5*z,z,active ? BG : BLUE,"NOW");
            }
        }
        const char *tip=editor ? (a->input==ARPEG_KEYS ? "HOLD KEYS OR MIDI / TRACKER NOTES" :
                       a->input==ARPEG_HARMONY ? "SONG CHORDS / ROLE OCTAVE" :
                       "TOOL HITS / ONE BEAT POOL") :
                       rates ? "T = TRIPLET   /   FOLLOWS RHYTHM" : "UP-DOWN AND DOWN-UP TURN WITHOUT REPEATS";
        text(r,x,top+dy*A_ROWS+4*z,z,MUTED,"%s",tip);
    }
    hint_bar(u,r);
}

static void vary_page(const UI *u, SDL_Renderer *r) {
    const VaryPanel *p=&u->vary;
    const Variation *v=&p->edit;
    bool small=small_ui(u);
    int x=small ? 16 : 32, w=small ? 594 : 945, z=small ? 2 : 3;
    int top=small ? 62 : 98, dy=small ? 34 : 55;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    const char *status_label=u->picker==VARY_HELP ? "HELP" :
         !p->preview ? "SONG" : u->live.varying ? "QUEUED" : p->compare ? "ORIGINAL" : "PREVIEW";
    char target[32];
    switch (v->scope) {
    case VS_TRACK: snprintf(target,sizeof target,"TRACK T%d",v->id+1); break;
    case VS_SCENE: snprintf(target,sizeof target,"SCENE %c",'A'+v->id); break;
    case VS_SOUND: snprintf(target,sizeof target,"SOUND %02X / T%d",v->id,v->track+1); break;
    case VS_TOOL: snprintf(target,sizeof target,"TOOL T%d",v->track+1); break;
    case VS_PHRASE: snprintf(target,sizeof target,"PHRASE %02X",v->id); break;
    case VS_CHAIN: snprintf(target,sizeof target,"CHAIN %02X",v->id); break;
    default: snprintf(target,sizeof target,"/ %s",status_label);
    }
    text(r,x,small ? 27 : 46,z,MINT,"VARY %s",target);
    if (u->picker==VARY_HELP) {
        const char *lines[]={
            "A  NEW SEED / PREVIEW AN EDITED SEED",
            "X  NEXT SEED FROM THE SAME BASE",
            "ARRANGE WAITS FOR THE NEXT SCENE",
            "SELECT  COMPARE ON THE NEXT BAR",
            "LEFT/RIGHT  EDIT AMOUNT OR GROUPS",
            "TRACK  AUTO / LOCK / MARK AS DRUMS",
            "GROUP SEEDS  RETURN TO MAIN TO LINK",
            "FROM ORIGINAL  NEEDS MATCHING BASE",
            "KEEP  ONE UNDO / SAVE SONG TO WRITE",
            "B  DISCARD THE PREVIEW"
        };
        if (v->scope) {
            lines[2]="SELECT + Y  VARY THE CURRENT PART";
            lines[5]="ONLY HERE COPIES SHARED LINKS";
            lines[7]="EVERYWHERE CHANGES ALL USES";
        }
        for (int i=0; i<10; i++) text(r,x,top+i*dy,z,i%3 ? TEXT : BLUE,"%s",lines[i]);
    } else if (p->prompt) {
        text(r,x,top+dy,z,GOLD,"SHARED LINKS");
        text(r,x,top+2*dy,z,TEXT,"%s",p->full ? "NO FREE ID ON THIS TRACK" : "CHOOSE BEFORE PREVIEWING");
        for (int i=p->full; i<2; i++) {
            bool focus=v->copy==(i ? V_EVERYWHERE : V_HERE);
            int y=top+(4+i)*dy;
            rect(r,x,y,w,dy-z,focus ? MINT : PANEL);
            text(r,x+5*z,y+4*z,z,focus ? BG : TEXT,"%s",i ? "EVERYWHERE" : "ONLY HERE");
        }
        text(r,x,top+7*dy,z,TEXT,"%s",v->copy==V_EVERYWHERE ? "ALL USES WILL CHANGE" :
             v->scope==VS_TRACK ? "COPY LINKS FOR THIS TRACK" : "COPY LINKS FOR THIS POSITION");
    } else {
        int rows[VAR_ROWS+1], n=vary_rows(p,rows), pos=0;
        while (pos<n && rows[pos]!=u->pick) pos++;
        int first=pos<9 ? 0 : pos-8;
        if (first>n-10) first=n>10 ? n-10 : 0;
        char status[64];
        if (p->preview) snprintf(status,sizeof status,"%s",p->candidate->title);
        else snprintf(status,sizeof status,"%s",*u->song.title ? u->song.title : "KEEP THE STRUCTURE");
        if (v->scope) {
            if (p->preview) snprintf(status,sizeof status,"%s",status_label);
            else if (v->scene) snprintf(status,sizeof status,"SCENE %c",'A'+v->scene-1);
            else snprintf(status,sizeof status,"%s",v->copy==V_HERE ? "ONLY HERE" : v->copy==V_EVERYWHERE ? "EVERYWHERE" : "");
        }
        text_fit(r,x+w/2,small ? 27 : 46,w/2,z,GOLD,ALIGN_RIGHT,status);
        for (int j=first; j<n && j<first+10; j++) {
            int i=rows[j];
            char label[48]="", value[40]="";
            if (i==VAR_TARGET) { strcpy(label,"TARGET"); strcpy(value,target); }
            else if (i==VAR_SEED) { strcpy(label,"SEED"); snprintf(value,sizeof value,"%u",v->seed); }
            else if (i==VAR_AMOUNT) { strcpy(label,"AMOUNT"); strcpy(value,vary_amount[v->amount]); }
            else if (i==VAR_KEEP) {
                strcpy(label,"KEEP");
                if (p->preview) snprintf(value,sizeof value,"V%u",p->candidate->vary.seed);
                else strcpy(value,"PREVIEW FIRST");
            } else if (i==VAR_REBUILD) { strcpy(label,"FROM ORIGINAL + SEED"); strcpy(value,"REBUILD"); }
            else if (i==VAR_EXPAND) { strcpy(label,"GROUP SEEDS"); strcpy(value,p->expanded ? "CLOSE" : "EXPAND"); }
            else if (i>=VAR_SEEDS) {
                int g=i-VAR_SEEDS;
                snprintf(label,sizeof label,"%s SEED",vary_group[g]);
                if (v->overrides&(1u<<g)) snprintf(value,sizeof value,"%u",v->group[g]);
                else snprintf(value,sizeof value,"MAIN %u",v->seed);
            } else if (i>=VAR_TRACK) {
                unsigned bit=1u<<(i-VAR_TRACK);
                snprintf(label,sizeof label,"TRACK %d",i-VAR_TRACK+1);
                strcpy(value,v->locks&bit ? "LOCKED" : v->drums&bit ? "DRUMS" : "AUTO");
            } else {
                int g=i-VAR_GROUP;
                strcpy(label,vary_group[g]);
                strcpy(value,v->groups&(1u<<g) ? "ON" : "LOCKED");
            }
            bool focus=i==u->pick;
            int y=top+(j-first)*dy;
            rect(r,x,y,w,dy-z,focus ? MINT : PANEL);
            text(r,x+5*z,y+4*z,z,focus ? BG : TEXT,"%s",label);
            text_fit(r,x+w*3/5,y+4*z,w*2/5-6*z,z,focus ? BG : MINT,ALIGN_RIGHT,value);
        }
        scrollbar(r,x+w+3*z,top,10*dy-z,first,10,n);
    }
    hint_bar(u,r);
}

static void step_page(const UI *u, SDL_Renderer *r) {
    static const char *const conditions[]={"ALWAYS","PROBABILITY","A:B","FIRST","NOT FIRST","FILL","NOT FILL"};
    static const char *const detail[]={"EVERY PASS","ROLL ONCE PER STEP","PASS A OF EVERY B",
        "FIRST PASS ONLY","SKIP THE FIRST PASS","WHILE MENU + A IS HELD","WHILE FILL IS RELEASED"};
    static const char *const ramp[]={"FLAT","UP","DOWN"};
    bool small=small_ui(u);
    int x=small ? 16 : 32, w=small ? 608 : 960, z=small ? 2 : 3;
    int top=small ? 58 : 90, dy=small ? 39 : 63;
    int p=u->step_phrase, step=u->cursor[PHRASE], k=u->lane;
    StepRule a=u->song.rule[p][step][k];
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker==STRUM_EDITOR || u->picker==STRUM_HELP) {
        text(r,x,small ? 27 : 46,z,MINT,"STRUM  /  T%d   P%02X   STEP %02X",u->track+1,p,step);
        if (u->picker==STRUM_HELP) {
            const char *lines[]={"DOWN   FIRST LANE TO LAST","UP     LAST LANE TO FIRST",
                "SPREAD   FIRST TO LAST IN MS","STOP   PALM 96 / SHORT GAT",
                "CUSTOM   KEEP UP TO SIX LANES","USE ONE SLOT AND OFFSET / GAT ONLY",
                "CONDITIONS CAN SKIP STRINGS","NO RATCHET, ARPEGGIATOR OR HARMONY",
                "SELECT+B ON STRUM KEEPS THE NOTES"};
            for (int i=0; i<9; i++) text(r,x,top+i*dy,z,i%3 ? TEXT : BLUE,"%s",lines[i]);
        } else {
            int notes[VOICES], frets[VOICES], n=strum_notes(u,notes,frets);
            char ms[16];
            snprintf(ms,sizeof ms,"%02d MS",u->gesture&STRUM_MS);
            const char *label[]={"SHAPE","DIRECTION","SPREAD","STOP"};
            const char *value[]={u->strum_shape==STRUM_SHAPES ? "CUSTOM" : shape_name[u->strum_shape],
                u->gesture&STRUM_UP ? "UP" : "DOWN",ms,u->gesture&STRUM_STOP ? "ON" : "OFF"};
            for (int i=0; i<4; i++) {
                int y=top+i*dy, ink=i==u->strum_field ? BG : TEXT;
                rect(r,x,y,w,dy-2*z,i==u->strum_field ? MINT : PANEL);
                text(r,x+5*z,y+5*z,z,ink,"%s",label[i]);
                text(r,x+w/2,y+5*z,z,ink,"%s",value[i]);
            }
            text(r,x,top+4*dy+4*z,z,BLUE,"NOTE");
            if (u->strum_shape!=STRUM_SHAPES) text(r,x,top+5*dy+4*z,z,BLUE,"FRET");
            for (int i=0; i<n; i++) {
                char name[16];
                pitch_name(name,sizeof name,&u->song,notes[i]);
                int left=x+(i+1)*w/7;
                text(r,left,top+4*dy+4*z,z,TEXT,"%s",name);
                if (u->strum_shape!=STRUM_SHAPES) text(r,left,top+5*dy+4*z,z,TEXT,"%d",frets[i]);
            }
            for (int i=0; i<=STRUM_SHAPES; i++) {
                int left=x+(i%5)*w/5, y=top+(6+i/5)*dy;
                if (i==u->strum_shape) rect(r,left,y,w/5-2*z,dy-2*z,BLUE);
                text(r,left+3*z,y+5*z,z,i==u->strum_shape ? BG : MUTED,"%s",i==STRUM_SHAPES ? "CUSTOM" : shape_name[i]);
            }
            if (u->strum_confirm) text(r,x,top+8*dy+3*z,z,GOLD,"REPLACE LANES 1-4?  A YES / B CANCEL");
        }
        hint_bar(u,r);
        return;
    }
    text(r,x,small ? 27 : 46,z,MINT,"%s / T%d",u->picker==STEP_EDITOR ? "STEP" :
         u->picker==STEP_HELP ? "STEP HELP" : "CONDITION",u->track+1);
    if (u->picker==STEP_HELP) {
        const char *lines[]={
            "SOUND X OR PHRASE SELECT + A",
            "L/R STEP    A+B OR SELECT+B RESETS",
            "EDIT ONE LANE / LINKED PHRASES SHARE EDITS",
            "X2 X3 X4   TOTAL HITS INSIDE THE STEP",
            "UP / DOWN   HALF TO FULL LEVEL OR BACK",
            "BLUE BAR   CONDITION ON THIS LANE",
            "PROBABILITY   ONE DRAW FOR THE WHOLE ROLL",
            "A:B   1:4 PLAYS ON PASSES 1, 5, 9 ...",
            "COUNT FROM 1 ON START OR SCENE ENTRY",
            "HOLD MENU + A FOR FILL / RELEASE TO END",
            "NOT FILL   SKIP DURING A FILL",
            "ARPEGGIATOR USES ITS OWN REPEAT RATE"
        };
        for (int i=0; i<12; i++) text(r,x,top+i*(small ? 29 : 47),z,i%3 ? TEXT : BLUE,"%s",lines[i]);
    } else if (u->picker==CONDITION_PICKER) {
        for (int i=0; i<CONDITIONS; i++) {
            int y=top+i*dy, ink=i==u->pick ? BG : TEXT;
            rect(r,x,y,w,dy-2*z,i==u->pick ? MINT : PANEL);
            text(r,x+5*z,y+5*z,z,ink,"%s",conditions[i]);
            text(r,x+w/3,y+5*z,z,ink,"%s",detail[i]);
            if (i==a.condition) text(r,x+w-25*z,y+5*z,z,i==u->pick ? BG : BLUE,"NOW");
        }
        text(r,x,top+dy*7+6*z,z,MUTED,"ONE DECISION FOR ALL HITS ON THE STEP");
    } else {
        const Step *f=&u->song.phrase[p][step][k];
        char note[16], hits[8], pass[12], cycle[8], lane[16], phrase[12];
        pitch_name(note,sizeof note,&u->song,f->note);
        text(r,x+63*z,small ? 27 : 46,z,TEXT,"P%02X L%d %02X %s I%02X",p,k+1,step,note,f->instrument);
        for (int i=0; i<STEPS; i++) {
            StepRule m=u->song.rule[p][i][k];
            int left=x+i*w/STEPS, width=w/STEPS-2*z;
            bool used=(unsigned)u->song.phrase[p][i][k].note<OFF;
            int ink=i==step ? BG : used ? TEXT : DIM;
            rect(r,left,top,width,dy+8*z,i==step ? MINT : used ? LINE : PANEL);
            text(r,left+3*z,top+4*z,z,ink,"%02X",i);
            if (m.hits) text(r,left+3*z,top+14*z,z,i==step ? BG : MINT,"X%d",m.hits);
            else if (used) rect(r,left+4*z,top+16*z,width-8*z,3*z,ink);
            if (m.condition) rect(r,left,top+dy+5*z,width,3*z,BLUE);
        }
        snprintf(hits,sizeof hits,"X%d",a.hits);
        snprintf(pass,sizeof pass,a.condition==CHANCE ? "%d%%" : "%d",a.a);
        snprintf(cycle,sizeof cycle,"%d",a.b);
        snprintf(lane,sizeof lane,"%d / 6",k+1);
        snprintf(phrase,sizeof phrase,"%02X",p);
        int g=u->song.strum[p][step], inst=simple_patch(&u->song,u->track);
        const char *why=strum_conflict(&u->song,u->track,p,step,&inst);
        bool show=u->screen==PHRASE && (g || u->pick==STEP_STRUM || plucked(&u->song.instrument[inst]));
        char stroke[24]="OFF";
        if (g) snprintf(stroke,sizeof stroke,"%c %02d%s",g&STRUM_UP ? 'U' : 'D',g&STRUM_MS,
                        why ? " BYPASS" : g&STRUM_STOP ? " CUT" : "");
        const char *names[]={"RATCHET","VELOCITY RAMP","CONDITION",a.condition==CHANCE ? "PROBABILITY" : "PASS A",
                             "EVERY B","LANE","LINKED PHRASE","STRUM"};
        const char *values[]={a.hits ? hits : "OFF",a.hits ? ramp[a.ramp] : "-",
                              conditions[a.condition],pass,cycle,lane,phrase,stroke};
        int y=top+dy+11*z;
        for (int i=0; i<STEP_ROWS; i++) {
            if ((i==STEP_PATTERN && u->screen==PHRASE) || (i==STEP_STRUM && !show)) continue;
            if ((i==STEP_A && a.condition!=EVERY && a.condition!=CHANCE) ||
                (i==STEP_B && a.condition!=EVERY)) continue;
            bool focus=u->pick==i;
            rect(r,x,y,w,dy-2*z,focus ? MINT : PANEL);
            text(r,x+5*z,y+5*z,z,focus ? BG : TEXT,"%s",names[i]);
            text(r,x+w*3/5,y+5*z,z,focus ? BG : BLUE,"%s",values[i]);
            y+=dy;
        }
        const char *tip=arpeg_enabled(&u->song,u->track) ? "ARPEGGIATOR ON / RATCHETS BYPASSED" :
                        (unsigned)f->note>=OFF ? "NO ATTACK HERE / L OR R TO MOVE" : detail[a.condition];
        if (u->pick==STEP_STRUM) tip=why ? why : "A SHAPES / SELECT+B REMOVE STRUM";
        else if (u->song.instrument[f->instrument].orch.model==ORCH_SHAKER && (unsigned)(f->note-60)<8)
            tip=shaker_name[f->note-60];
        else if ((unsigned)f->note<OFF && u->song.instrument[f->instrument].orch.model>=ORCH_FURRUCO) {
            int m=u->song.instrument[f->instrument].orch.model;
            tip=m==ORCH_FURRUCO ? "STROKE / LEVEL PRESSURE" :
                m==ORCH_CARRACA ? (second_pad(f->note) ? "SCRAPE / LEVEL SPEED" : "STRIKE") :
                second_pad(f->note) ? "ARO" : "HEAD";
        }
        text(r,x,small ? 395 : 630,z,MUTED,"%s",tip);
    }
    hint_bar(u,r);
}

static void transfer_page(const UI *u, SDL_Renderer *r) {
    const Transfer *t=&u->transfer;
    bool small=small_ui(u), on=t->waiting || atomic_load(&t->running);
    int width=small ? 640 : 1024, x=small ? 20 : 40, z=small ? 2 : 3;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    text(r,x,small ? 27 : 46,z,TEXT,"WI-FI TRANSFER");
    text(r,x+91*z,small ? 27 : 46,z,on ? MINT : MUTED,"%s",on ? "ON" : "OFF");
    rect(r,x,small ? 64 : 100,width-2*x,2,LINE);
    if (t->help) {
        const char *lines[]={
            "USE ONLY ON TRUSTED HOME WI-FI.",
            "HTTP IS UNENCRYPTED. KEEP THE PIN PRIVATE.",
            "A STARTS OR STOPS. X / REFRESH ADDRESS",
            "HOLD X / RENEW ADDRESS ON STOCK TRIMUI.",
            "NO ADDRESS? TURN WI-FI OFF AND ON.",
            "SCAN THE CODE OR OPEN THE URL AND ENTER PIN.",
            "NEW ADDRESS? SIGN IN AGAIN WITH THE NEW PIN.",
            "TAP FILES TO DOWNLOAD. DROP OR PICK TO SEND.",
            "SAMPLES / PCM16 WAV UP TO 8 MIB TO PLAY.",
            "SONGS / 01-16.TFLY     MY SOUNDS / TFS",
            "B LEAVES TRANSFER RUNNING IN THE BACKGROUND.",
            "STOPS AFTER 15 MIN IDLE OR ON EXIT."
        };
        for (int i=0; i<(int)SDL_arraysize(lines); i++)
            text(r,x,(small ? 80 : 120)+i*(small ? 29 : 47),z,i<2 ? GOLD : TEXT,"%s",lines[i]);
    } else if (on && !t->waiting) {
        int cell=small ? 6 : 10, left=width-x-37*cell, top=small ? 129 : 205;
        text(r,x,small ? 85 : 135,z+1,MINT,"%s",t->url);
        rect(r,left,top,37*cell,37*cell,0xffffff);
        SDL_Rect dots[QR_SIDE*QR_SIDE];
        int n=0;
        for (int j=0; j<QR_SIDE; j++) for (int i=0; i<QR_SIDE; i++) if (t->qr[j][i])
            dots[n++]=(SDL_Rect){left+(i+4)*cell,top+(j+4)*cell,cell,cell};
        color(r,0);
        SDL_RenderFillRects(r,dots,n);
        text(r,x,top+cell,z,MUTED,"SIX-DIGIT PIN");
        text(r,x,top+6*cell,cell,BLUE,"%s",t->pin);
        text(r,x,top+18*cell,z+1,TEXT,"CLIENTS  %d",atomic_load(&t->clients));
        text(r,x,top+26*cell,z,MUTED,"LAST ACTION");
        text(r,x,top+31*cell,z,TEXT,"%.*s",small ? 29 : 30,t->last);
        text(r,x,small ? 378 : 613,z,GOLD,"TRUSTED WI-FI ONLY  /  UNENCRYPTED HTTP");
    } else {
        if (t->waiting) text(r,x,small ? 105 : 175,z+1,GOLD,"%s",t->last);
        else text(r,x,small ? 105 : 175,z+1,MINT,"A   START SERVER");
        text(r,x,small ? 170 : 271,z,TEXT,"JOIN THE SAME HOME WI-FI ON BOTH DEVICES.");
        text(r,x,small ? 205 : 327,z,TEXT,"%s",t->waiting ?
             "TRANSFER WILL START AUTOMATICALLY." : "SCAN THE CODE OR ENTER THE URL AND PIN.");
        text(r,x,small ? 240 : 383,z,TEXT,"STOPS AFTER 15 MIN IDLE OR ON EXIT.");
        text(r,x,small ? 300 : 480,z,GOLD,"TRUSTED WI-FI ONLY  /  UNENCRYPTED HTTP");
        if (!t->waiting) text(r,x,small ? 362 : 580,z,MUTED,"%.44s",t->last);
    }
    if (u->lead || u->deck.prompt) { hint_bar(u,r); return; }
    status_header(u,r);
    rect(r,0,small ? 419 : 678,width,small ? 61 : 90,0x080e19);
    if (t->help) hint_line(r,small,0,"Y / B","CLOSE HELP",NULL);
    else if (on) hint_line(r,small,0,"A",small ? "STOP" : "STOP SERVER","X","REFRESH ADDRESS",
                           "HOLD X","RENEW ADDRESS","B",small ? "BACK" : "BACKGROUND",NULL);
    else hint_line(r,small,0,"A","START SERVER","X","REFRESH ADDRESS","B","BACK",NULL);
    hint_line(r,small,1,"START",u->playing ? "STOP SONG" : "PLAY SONG","MENU+START",u->writer ? "STOP REC" : "JAM REC",
              t->help ? NULL : "Y","HELP",NULL);
}

typedef struct { const char *key, *action; } HelpRow;
typedef HelpRow HelpPage[10];

static void page_help(const UI *u, SDL_Renderer *r) {
    static const HelpPage controls={
        {"L/R","TAP FOR ADJACENT TAB"}, {"SELECT+LEFT/RIGHT","TAB OR FX GROUP"},
        {"A+B OR SELECT+B","CLEAR OR RESET FIELD"}, {"MENU","PAGES, FILES AND TOOLS"},
        {"MENU+UP","TAP FOR CLICK / HOLD SETTINGS"}, {"MENU+DOWN","TAP BPM"},
        {"MENU+LEFT/RIGHT","UNDO / REDO SONG EDIT"}, {"MENU+A","HOLD FILL"},
        {"MENU+START","START OR STOP JAM WAV"}, {"HOLD MENU","ASK TO QUIT"}
    };
    static const HelpPage keys={
        {"D-PAD","PLAY THE FIRST FOUR PADS"}, {"A B X Y","PLAY THE OTHER FOUR"},
        {"HOLD PAD","SUSTAIN THE NOTE"}, {"START","PLAY OR STOP SONG"},
        {"L/R","OCTAVE OR SLICE BANK"}, {"SELECT","RECORD NOTES OR END TAKE"},
        {"MENU+Y","KEYS HELP"}, {"MENU THEN A","LEAVE KEYS"}
    };
    static const HelpPage pages[SCREENS]={
        [HOME]={
            {"D-PAD","TRACK / CROSS EDGE ON SMALL"}, {"UP AT TOP","LIVE SCENES ON FIRST PAGE"},
            {"A","MUTE, UNMUTE OR ADD TRACK"}, {"HOLD B","TAPE STOP"},
            {"X","PICK TOOL"}, {"START","PLAY FROM TOP OR STOP"},
            {"HOLD L/R + D-PAD","REPEAT / FILTER"}, {"HOLD SELECT","DELAY THROW"},
            {"MENU+X/Y","STICK MODE / EDIT MOVES"}, {"MENU+L/R","D-PAD AS STICK / A TO LATCH"}
        },
        [SOUND]={
            {"D-PAD","UP/DOWN ROW / LEFT/RIGHT EDIT"}, {"A","BROWSE CATEGORY OR PRESET"},
            {"A ON TONE","FILTER AND RESONANCE"}, {"A ON SAVE","NAME A COPY IN MY SOUNDS"},
            {"A ON ENGINE","PICK ENGINE IN ALL SETTINGS"}, {"A+UP/DOWN","LARGE PARAMETER STEPS"},
            {"X","PREVIEW OR TRACKER STEPS"}, {"X ON LOOP","PICK SAMPLE"},
            {"HOLD L/R + UP/DOWN","PAGE OR ALL SETTINGS"}, {"SELECT+A","SAVE SOUND / LOOP TEMPO"}
        },
        [SOURCE]={
            {"D-PAD","UP/DOWN ROW / LEFT/RIGHT TRACK"}, {"A","PICK TOOL OR OPEN LIST"},
            {"A+D-PAD","EDIT / TRACK ON OR OFF"}, {"A ON ARPEG","OPEN ARPEGGIATOR"},
            {"A ON CHORDS","EDIT SONG PROGRESSION"}, {"X ON LOOP","PICK SAMPLE"},
            {"HOLD L/R + UP/DOWN","JUMP PAGE"}, {"SELECT+DOWN","RECORD TOOL TO PHRASES"},
            {"SELECT+A ON LOOP","SET TEMPO"}
        },
        [SAMPLE_PAGE]={
            {"SELECT+UP/DOWN","SWITCH PANELS"}, {"D-PAD","ROW AND VALUE OR ACTION"},
            {"A ON RECORD","START OR STOP RECORDING"}, {"B","STOP PREVIEW OR GO BACK"},
            {"X","RECORD OR PLAY SAMPLE"}, {"HOLD L/R","FINE TRIM IN EDIT"},
            {"SELECT+A","LOOPER / TEMPO IN LIBRARY"}, {"SELECT+X","AUTO-SAMPLE IN RECORD"},
            {"A IN EDIT","APPLY OR UNDO WAV EDIT"}, {"A IN USE","ASSIGN SAMPLE TO TRACK"}
        },
        [SONG]={
            {"D-PAD","UP/DOWN ROW / LEFT/RIGHT EDIT"}, {"A ON SCALE","PICK SCALE / X FOR TUNING"},
            {"A ON CHORDS","EDIT PROGRESSION"}, {"A ON PUMP","ON/OFF / X FOR TRIGGER"},
            {"A ON COMPRESSOR","CHOOSE PRESET"}, {"A ON RHYTHM","METER, SWING AND METRONOME"},
            {"A ON MIDI OUT","ROUTE TRACK TO DEVICE"}, {"X ON TEMPO","TAP BPM"},
            {"HOLD L/R + UP/DOWN","JUMP FOUR ROWS"}, {"HOLD MENU+UP","METRONOME SETTINGS"}
        },
        [ARRANGE]={
            {"LEFT/RIGHT","BLOCK ON TIMELINE / EDIT ROW"}, {"UP/DOWN","SELECT SETTING"},
            {"UP AT TOP","CLEAR ARRANGEMENT ROW"}, {"A ON TIMELINE","RECALL OR QUEUE AT NEXT BAR"},
            {"A","OPEN LIST OR SWITCH VALUE"}, {"X","CAPTURE MIX AS NEW SCENE"},
            {"SELECT+A","REPEAT BLOCK"}, {"SELECT+B","REMOVE BLOCK WHILE STOPPED"},
            {"SELECT+X","CONFIRM UPDATE TO SHARED SCENE"}, {"END","LOOP OR STOP AFTER LAST BLOCK"}
        },
        [SEQUENCE]={
            {"D-PAD","UP/DOWN ROW / LEFT/RIGHT TRACK"}, {"A+RIGHT","LINK A CHAIN"},
            {"A+B","UNLINK CHAIN"}, {"X","PREVIEW / TAP BPM ON TEMPO"},
            {"START","PLAY FROM ROW OR STOP"}, {"SELECT+UP/DOWN","TOOL / FX"},
            {"SELECT+A","ARRANGE"}, {"SELECT+X","MIDI OUT"}
        },
        [CHAIN]={
            {"UP/DOWN","CHAIN STEP"}, {"A+RIGHT","LINK A PHRASE"},
            {"A+UP/DOWN","CHANGE BY 16"}, {"A+B","UNLINK PHRASE"},
            {"X","PREVIEW"}, {"A+START","LOOP PHRASE"}, {"L/R","SEQUENCE / PHRASE"}
        },
        [PHRASE]={
            {"D-PAD","STEP AND FIELD"}, {"A+D-PAD","EDIT NOTE, INSTRUMENT OR FX"},
            {"A+B","CLEAR OR ADD NOTE OFF"}, {"X","PREVIEW"}, {"A+START","LOOP PHRASE"},
            {"SELECT+UP/DOWN","CHANGE LANE"}, {"SELECT+A","STEP HITS AND CONDITIONS"},
            {"SELECT+X","EDIT TRACKER LANE SOUND"}
        },
        [MATRIX]={
            {"D-PAD","CHOOSE ROUTE AND FIELD"}, {"DOWN","SCROLL TO LFO SHAPES AND RATES"},
            {"A+D-PAD","SET SIGNAL, TRACK AND TARGET"}, {"A+LEFT/RIGHT","ADJUST DEPTH ON AMOUNT"},
            {"AMOUNT","ZERO DISABLES / NEGATIVE FLIPS"}, {"X","PREVIEW"},
            {"SELECT+B","RESET FIELD"}
        },
        [BUS]={
            {"D-PAD","UP/DOWN ROW / LEFT/RIGHT TRACK"}, {"A","PICK FROM A LIST"},
            {"A+D-PAD","EDIT VALUE"}, {"HOLD X + D-PAD","REPEAT / STICK FOR FILTER"},
            {"X + A/B/Y","TAPE STOP / CRUSH / THROW"}, {"X + START/SELECT","MUTE / SOLO"},
            {"HOLD L/R + UP/DOWN","JUMP GROUP"}, {"SELECT+LEFT/RIGHT","JUMP GROUP"},
            {"SELECT+UP/DOWN","RESAMPLE / REPLACE FX PASS"}, {"SELECT+X","PLAY LAST TAPE"}
        },
        [VIEW]={
            {"LEFT/RIGHT","EQ / WATERFALL / SCOPE / ORBIT"},
            {"X","TOGGLE FULLSCREEN"}, {"A","SHOW CONTROLS BRIEFLY"},
            {"START","PLAY OR STOP"}, {"STICKS","PERFORM ON SELECTED TRACK"},
            {"MENU + X","SWITCH FX / STEER"}, {"B","RETURN TO PLAY"},
            {"L/R","CHANGE TAB / WRAP AT ENDS"}, {"MENU","OPEN PAGES"},
            {"SAMPLE MONITOR","WATCH INPUT WHEN STOPPED"}
        },
        [EXPORT]={
            {"A ON PRESET","STANDARD OR USB WAV"}, {"A+D-PAD","EDIT LENGTH, RATE OR DEPTH"},
            {"LEFT/RIGHT","MINUTES ON TIME ROW"}, {"SCORE","FIT TIME WITHIN BPM LIMITS"},
            {"STEMS","ALSO WRITE EACH DRY TRACK"}, {"START","WRITE NEW WAV FILES"}, {"B","BACK"}
        }
    };
    static const HelpPage picker={{"D-PAD","MOVE OR CHANGE A SETTING"},{"A","CHOOSE OR OPEN"},{"B","BACK"}};
    static const HelpPage preview={{"D-PAD","CHOOSE"},{"A","APPLY"},{"B","CANCEL"},
        {"X","PREVIEW ON TOOLS AND CHORDS"},{"L/R","TOOL PAGE"},{"X ON SCALE","TUNING"},{"SELECT+A ON SCALE","PREVIEW"}};
    static const HelpPage chords={{"A","PICK CHORD"},{"X","PRESETS"},{"L/R","CHANGE BARS"},
        {"SELECT+A","INSERT"},{"SELECT+B","DELETE"}};
    static const HelpPage preset={{"LEFT/RIGHT","CATEGORY"},{"UP/DOWN","SOUND"},{"A","APPLY"},{"B","CANCEL"},
        {"X","RENAME IN MY SOUNDS"},{"SELECT+X","DELETE IN MY SOUNDS"}};
    static const HelpPage rhythm={{"A","OPEN METER OR METRONOME"},{"LEFT/RIGHT","CHANGE"},
        {"L/R","TRACK"},{"A+B","RESET FIELD"}};
    static const HelpPage click={{"UP/DOWN","ROW"},{"LEFT/RIGHT","CHANGE"},{"A","CYCLE OR ADD TEN TO LEVEL"},
        {"SELECT+B","RESET FIELD"},{"B","BACK"}};
    static const HelpPage tone={{"UP/DOWN","ROW"},{"LEFT/RIGHT","CHANGE FILTER OR RESONANCE"},
        {"A OR B","KEEP CHANGES AND RETURN"},{"ALL SETTINGS","FULL ENGINE LIST ON SOUND"}};
    static const HelpPage settings={
        {"D-PAD","UP/DOWN ROW / LEFT/RIGHT EDIT"}, {"GAIN","SOUND LEVEL IN PERCENT"},
        {"TRIM","-12 TO +24 DB AFTER GAIN"}, {"QUIET SAMPLE","RAISE TRIM FOR PLAYBACK"},
        {"SELECT+B","RESET SELECTED SETTING"}, {"A+UP/DOWN","LARGE PARAMETER STEPS"},
        {"A ON ENGINE","PICK ENGINE"}, {"X","PREVIEW / LOOP SAMPLE"},
        {"HOLD L/R + UP/DOWN","PAGE OR ALL SETTINGS"}, {"SELECT+A","SAVE SOUND / LOOP TEMPO"}
    };
    static const HelpPage engine={{"D-PAD","CHOOSE SYNTH TYPE"},{"A","APPLY"},{"B","CANCEL"},
        {"X","PRESETS"},{"DOWN ON SOUND","SCROLL TO ENGINE PARAMETERS"}};
    static const HelpPage tuning={{"UP/DOWN","TUNING"},{"LEFT/RIGHT","A4"},{"A","APPLY"},
        {"B","BACK TO SCALE"},{"L/R","REFERENCE PRESETS"},{"SELECT+B","440 HZ"},{"X ON WELL","ROTATE REFERENCE NOTE"}};
    static const HelpPage setup={{"A","SET UP BUTTONS OR STICKS"},{"B","BACK TO MENU"},
        {"HOLD OLD MENU / B","ABORT BUTTON SETUP"}};
    static const HelpPage portable={
        {"UP/DOWN","ROW / A TO CHOOSE"},{"TITLE","ONLY NAMES THE WAV FILES"},
        {"BPM","AUTO OMITS CHANGING TEMPO"},{"MANUAL BPM","LABEL ONLY / X FOR SONG BPM"},
        {"KEY","CONFIRM BY EAR OR OMIT"},{"STEMS","ADD DRY TRACKS"},
        {"L/R","PREVIEW EACH FILENAME"},{"START","WRITE FULL SONG AT 44.1 KHZ"},
        {"B","CANCEL EXPORT OR GO BACK"}
    };
    static const HelpPage naming={{"D-PAD","CHOOSE CHARACTER"},{"A","TYPE"},{"B","CANCEL"},{"X","ERASE ONE"},{"START","SAVE"}};
    static const HelpPage live={{"D-PAD","BLOCK"},{"A","RECALL OR QUEUE AT NEXT BAR"},{"B","BACK TO PLAY"},{"X","CAPTURE MIX"}};
    static const HelpPage menu={{"UP/DOWN","ITEM"},{"LEFT/RIGHT","COLUMN"},{"A","OPEN"},{"B","CLOSE"},
        {"FILE","CONFIRM LOAD OR SAVE WITH A"},{"TOOLS","LOOPER, MOVES AND HISTORY"},{"SYSTEM","A ON DISPLAY SIZE TO CYCLE"}};
    bool small=small_ui(u);
    int z=small ? 2 : 3, x=small ? 24 : 54;
    const char *title=tabs[u->screen];
    const HelpRow *lines=pages[u->screen];
    if (u->screen==EXPORT && u->job.usb) lines=portable;
    if (u->screen==SOUND && u->sound_row>engine_row(u)) lines=settings;
    static const HelpPage bows={{"A + D-PAD","EDIT BOW / SELECT+B RESET"},
        {"POSITION","BOARD TO BRIDGE"},{"ROSIN","HAIR NOISE AT ATTACK"},
        {"PLAYERS / SPREAD","1 TO 3 / DETUNE OUTER PAIR"},{"RING","OPEN D AND A STRINGS"},
        {"VIBRATO","LEFT STICK UP IN KEYS"},{"MOD BRIGHT","SEQUENCE PRESSURE"},
        {"LEGATO","PREVIOUS GAT OVERLAPS 1 TICK"},{"TRILLS","OFFSET ON PAIRED LANE"}};
    static const HelpPage keys_stop={{"REGISTER","8 FT / DOUBLE / OCTAVE"},
        {"PICK","FRONT TO BACK COLOUR"},{"PALM MUTE","BUFF THE STRINGS"},
        {"VEL SENS 0","FIXED LEVEL"},{"TANGENT","TOUCH SETS TONE AND LEVEL"},
        {"BEBUNG","PRESSURE VIBRATO"},{"KEYS LEFT STICK UP","ADD PRESSURE"},{"MOD BRIGHT","SEQUENCE PRESSURE"}};
    static const HelpPage articulation={{"PALM MUTE","DAMP THE STRING AFTER THE PICK"},
        {"A ON MODEL","CHOOSE DRUM OR CYMBAL"},{"CHOKE 1-4","STOP SAME GROUP ON THIS TRACK"},
        {"TRIGGER","FIXED ATTACK ON KICK OR SNARE"},{"RIMSHOT","ADD METAL SHELL RING"},
        {"SIZE","LARGER PLATES SOUND LOWER"},{"BRIGHTNESS","ADD HIGH WASH"},{"TUNING","RAISE TOM PITCH"}};
    static const HelpPage amp={{"LEFT/RIGHT","SELECT TRACK"},{"A + D-PAD","EDIT PRESET OR VALUE"},
        {"DRIVE 0","BYPASS AND RESET AMP"},{"TIGHT","LOW CUT BEFORE DRIVE"},
        {"VOICING","SCOOP TO FORWARD MIDS"},{"PRESENCE","HIGH SHELF"},{"CAB","CLOSED 4X12 OR OPEN BACK"},
        {"OUTPUT","ATTENUATE AFTER CAB"},{"SIGNAL","ALL NOTES BEFORE SENDS"}};
    if (u->screen==BUS && u->cursor[BUS]>=AMP_ROW) { title="AMP"; lines=amp; }
    if (u->screen==SOUND && u->sound_row>engine_row(u) &&
        piece_field(&u->song.instrument[selected_instrument(u)],u->sound_row-engine_row(u))>=PARAMS)
        lines=u->song.instrument[selected_instrument(u)].piece.variant>=QUILL ? keys_stop : articulation;
    if (u->screen==SOUND && u->sound_row>engine_row(u)) {
        const Instrument *a=&u->song.instrument[selected_instrument(u)];
        static const HelpPage stops={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"HARMONIC 1","8 FT / PLAYED PITCH"},{"HARMONIC 2","4 FT / OCTAVE"},
            {"HARMONIC 4","2 FT / TWO OCTAVES"},{"3 AND 6","ADD COLOUR TO THE RANKS"},
            {"CLICK / ROTARY","ZERO FOR CHAMBER ORGAN"},{"GAT","SEPARATE THE CHORDS"}};
        static const HelpPage bars={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"MATERIAL","VIBES OR CRYSTAL FOR BARS"},{"HARDNESS","BRIGHTER STRIKE"},
            {"RING","EXTEND THE DECAY"},{"RELEASE","DAMP AFTER GATE"}};
        static const HelpPage harp={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"PICK POSITION","CHANGES THE OVERTONES"},{"DAMPING","SHORTEN THE RING"},
            {"STRETCH","SPREAD HIGH PARTIALS"},{"PALM MUTE","STOP THE STRING"},
            {"HARP SWEEP","ROTATE LANES / LONG GAT"}};
        if (a->param[TYPE]==ORGAN) { title="ORGAN"; lines=stops; }
        if (a->param[TYPE]==MALLET) { title="MALLET"; lines=bars; }
        if (a->param[TYPE]==PLUCK && !a->piece.variant && !a->orch.model &&
            piece_field(a,u->sound_row-engine_row(u))<PARAMS) { title="PLUCK"; lines=harp; }
    }
    if (u->screen==SOUND && u->sound_row>engine_row(u) && u->song.instrument[selected_instrument(u)].orch.model) {
        static const HelpPage winds={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"TONGUE","ATTACK PULSE"},{"SLURRED","PREVIOUS GAT OVERLAPS 1 TICK"},
            {"JET REGISTER","UPPER HARMONIC MIX"},{"REED BREAK","0 DOUBLE / HIGHER FOR SINGLE"},
            {"BELL / BLOOM","COLOUR / RISE TIME"},{"SETTLE / SLIDE","LIP DIP / SLUR GLIDE"},
            {"KEYS LEFT STICK UP","PRESSURE AND VIBRATO"},{"MOD BRIGHT","SEQUENCE PRESSURE"}};
        int model=u->song.instrument[selected_instrument(u)].orch.model;
        static const HelpPage kettle={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"NOTE","TUNES THE KETTLE"},{"STRIKE","MALLET EDGE"},{"DAMPING","SHORTEN THE RING"},
            {"ROLL","X2 OR X3 / ALTERNATE LANES"},{"LEVEL","CRESCENDO OR FADE"},
            {"RELEASE","SHORT FOR A QUICK STOP"}};
        static const HelpPage hammer={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"HAMMER","HARDER STRIKE"},{"UNISON","BEATS ABOVE THE BASS"},
            {"BOARD","ROUND THE ATTACK"},{"DAMPING","SHORTEN THE TAIL"},
            {"LEVEL","LOUDER AND BRIGHTER"},{"GAT","OVERLAP ON SEPARATE LANES"},{"OFF","RELEASE THAT KEY"}};
        static const HelpPage courses={{"A + D-PAD","EDIT / SELECT+B RESET"},
            {"COURSE","DETUNE / ZERO FOR SINGLE"},{"SPLIT","FIRST PAIRED MIDI NOTE"},
            {"PICK","POSITION ON THE STRING"},{"PALM","MUTE THE ATTACK AND TAIL"},
            {"RING","EXTEND THE DECAY"},{"TREMOLO","X2 OR X3 / ALTERNATE PICKS"}};
        title=(const char *[]){"","BOW","AIR JET","REED","LIP","KETTLE","HAMMER","COURSES","SHAKER","FRICTION","JAWBONE","DRUM"}[model];
        lines=model==ORCH_BOW ? bows : model==ORCH_KETTLE ? kettle : model==ORCH_HAMMER ? hammer :
            model==ORCH_COURSES ? courses : winds;
    }
    static const HelpPage percussion[]={
        {{"ALL PADS","HOLD TO RUB THE ROD"},{"GAT","STROKE LENGTH"},{"LEVEL","PRESSURE"}},
        {{"UP / DOWN","60 STRIKE / 61 SCRAPE"},{"LEFT / RIGHT","62 STRIKE / 63 SCRAPE"},
         {"A / B","64 STRIKE / 65 SCRAPE"},{"X / Y","66 STRIKE / 67 SCRAPE"},
         {"GAT","HOLD FOR A LONGER SCRAPE"},{"LEVEL","HIGHER SCRAPES FASTER"}},
        {{"UP / DOWN","60 HEAD / 61 ARO"},{"LEFT / RIGHT","62 HEAD / 63 ARO"},
         {"A / B","64 HEAD / 65 ARO"},{"X / Y","66 HEAD / 67 ARO"},{"LANES","SEPARATE TO LET HEAD RING"}}
    };
    static const HelpPage shaker={{"UP / DOWN","60 / 61 RIGHT DOWN / UP"},{"LEFT / RIGHT","62 / 63 LEFT DOWN / UP"},
        {"A / B","64 / 65 RIGHT / LEFT ACCENT"},{"X / Y","66 / 67 HOLD FOR SWEEP"},
        {"SEEDS","IMPACT DENSITY"},{"SHELL","BRIGHTNESS"},{"DRAG","DECAY AND SWEEP"},{"CONTRAST","HAND DIFFERENCE"}};
    static const HelpPage strum={{"TRACK KEYS","NOTES OR STRUM"},{"MENU / KEYS","OPEN THE PADS"},
        {"D-PAD","PICK SHAPE / L OR R BANK"},{"A / B","DOWN / UP"},{"X / Y","STOP DOWN / UP"},
        {"SELECT","RECORD ONE GROUP"},{"PHRASE SELECT+A","STRUM ON ONE STEP"},{"SNAP","HARD PULL ABOVE LEVEL 45"}};
    if (u->screen==SOUND && u->sound_row>engine_row(u)) {
        const Instrument *a=&u->song.instrument[selected_instrument(u)];
        int f=piece_field(a,u->sound_row-engine_row(u));
        if (f==SNAP_FIELD || f==KEYS_FIELD) { title="STRINGS"; lines=strum; }
        if (a->orch.model>=ORCH_FURRUCO) lines=percussion[a->orch.model-ORCH_FURRUCO];
        if (a->orch.model==ORCH_SHAKER) { title="MARACAS"; lines=shaker; }
    }
    if (u->keys && !u->picker && (!u->menu || u->item==KEYS_MODE)) {
        const Instrument *a=&u->song.instrument[simple_patch(&u->song,u->track)];
        title="KEYS";
        lines=a->orch.model>=ORCH_FURRUCO ? percussion[a->orch.model-ORCH_FURRUCO] :
            a->orch.model==ORCH_SHAKER ? shaker : u->strum_keys[u->track] && plucked(a) ? strum : keys;
    }
    else if (u->menu) { title="MENU"; lines=menu; }
    else if (u->picker) {
        title="EDITOR";
        lines=picker;
        switch (u->picker) {
        case SOURCE_PICKER: case CHORD_PICKER: case SCALE_PICKER: case PROGRESSION_PICKER: title="PICKER"; lines=preview; break;
        case CHORD_EDITOR: title="CHORDS"; lines=chords; break;
        case CLICK_EDITOR: title="METRONOME"; lines=click; break;
        case RHYTHM_EDITOR: title="RHYTHM"; lines=rhythm; break;
        case PRESET_PICKER: title="PRESETS"; lines=preset; break;
        case LIVE_SCENE: title="SCENE"; lines=live; break;
        case MODEL_PICKER: title="DRUM MODEL"; lines=articulation; break;
        case ENGINE_PICKER: title="ENGINE"; lines=engine; break;
        case TONE_EDITOR: title="TONE"; lines=tone; break;
        case TUNING_PICKER: title="TUNING"; lines=tuning; break;
        case SETUP_PICKER: case BUTTON_CONFIRM: case STICK_SETUP: title="SETUP"; lines=setup; break;
        case EXPORT_PICKER: title="EXPORT"; lines=u->job.usb ? portable : pages[EXPORT]; break;
        case EXPORT_NAME: case SAVE_SOUND: case RENAME_SOUND: title="NAME"; lines=naming; break;
        }
    }
    if (!u->picker && !u->menu && u->screen==SAMPLE_PAGE && u->sampler.dialog==RENAME) {
        title="NAME"; lines=naming;
    }
    if (u->controls_help) { title="MORE CONTROLS"; lines=controls; }
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    status_header(u,r);
    char heading[64];
    snprintf(heading,sizeof heading,"%s%s",u->controls_help ? "" : "HELP / ",title);
    text_fit(r,x,14*z,(small ? 370 : 655)-x,z+1,MINT,ALIGN_LEFT,heading);
    const char *tip=tool_info[u->song.source[u->track].param[SOURCE_TYPE]].tip;
    for (int i=0; i<10; i++) {
        HelpRow row=lines[i];
        if (lines==amp && i==9 && amp_count(&u->song)>AMP_BUDGET)
            row=(HelpRow){"CPU RISK","MANY AMPS MAY CAUSE DROPOUTS"};
        if (lines==pages[SOURCE] && i==9 && tip) row=(HelpRow){"X",tip};
        if (lines==pages[ARRANGE] && u->arrange_row==START_ROW && i==0)
            row=(HelpRow){"START ROW","FIRST SEQUENCE ROW / LEFT-RIGHT"};
        if (lines==menu && u->item==HW_COMPRESSOR && i==7)
            row=(HelpRow){"HW COMPRESSOR","A TO SWITCH OFF / DEVICE"};
        if (lines==menu && u->item==HW_COMPRESSOR && i==8)
            row=(HelpRow){"DEVICE","USE FIRMWARE COMPRESSION"};
        if (lines==menu && u->item==CAPTION_SETTING && i==7)
            row=(HelpRow){"CAPTIONS","A TO SHOW OR HIDE SONG TIPS"};
        if (!row.key) break;
        int y=(38+i*17)*z;
        if (!(i%2)) rect(r,x-5*z,y-4*z,(small ? 640 : 1024)-2*x+10*z,15*z,PANEL);
        text(r,x,y,z,BLUE,"%s",row.key);
        text(r,x+114*z,y,z,TEXT,"%s",row.action);
    }
    rect(r,0,small ? 419 : 678,small ? 640 : 1024,90,0x080e19);
    if (u->deck.prompt) return;
    int next=hint_pair(r,small,0,small ? 9 : 22,"LEFT/RIGHT",u->controls_help ? "PAGE HELP" : "MORE");
    hint_pair(r,small,0,next,"B / Y","BACK");
}

#include "view_draw.h"

static void content(const UI *u, SDL_Renderer *r, unsigned pos) {
    if (u->help) { page_help(u,r); return; }
    if (u->transfer.open) { transfer_page(u,r); return; }
    if (u->deck.open) {
        deck_draw(u,r);
        status_header(u,r);
        if (u->lead || u->held[MENU] || u->deck.prompt) hints(u,r);
        return;
    }
    if (u->menu==PAGES) {
        ui_canvas(r,small_ui(u));
        color(r,BG);
        SDL_RenderClear(r);
        page_menu(u,r);
        hint_bar(u,r);
        return;
    }
    if (u->screen==VIEW && !u->picker) {
        view_page(u,r);
        return;
    }
    if (u->picker==EXPORT_PICKER || u->picker==EXPORT_NAME ||
        (!u->picker && u->screen==EXPORT && u->job.usb)) { portable_page(u,r); return; }
    if (u->picker==VARY_PICKER || u->picker==VARY_HELP) { vary_page(u,r); return; }
    if (u->picker>=STEP_EDITOR) {
        step_page(u,r);
        return;
    }
    if (u->picker>=ARPEG_EDITOR) {
        arpeg_page(u,r);
        return;
    }
    if (u->picker>=PRESET_PICKER) {
        sounds_page(u,r);
        return;
    }
    if (u->picker>=SETUP_PICKER) {
        setup_page(u,r);
        return;
    }
    if (u->picker>=STICK_EDITOR) {
        stick_page(u,r);
        return;
    }
    if (small_ui(u)) {
        small_draw(u,r,pos);
        return;
    }
    ui_canvas(r,false);
    if (u->picker) {
        // Cached backdrops cover the canvas only. Clear the letterbox too.
        if (u->letterbox && (u->picker==SOURCE_PICKER || u->picker==SCALE_PICKER || u->picker==KEY_SCALE_PICKER)) {
            color(r,BG);
            SDL_RenderClear(r);
        }
        if (u->picker==TUNING_PICKER) tuning_picker(u,r);
        else if (u->picker>=MIDI_EDITOR && u->picker<=MIDI_HELP) midi_page(u,r);
        else if (u->picker==FX_PICKER) fx_picker(u,r);
        else if (u->picker==KEY_SCALE_PICKER) scale_picker(u,r);
        else if (u->picker>=SCENE_PICKER) arrange_page(u,r);
        else if (u->picker>=RHYTHM_EDITOR) rhythm_page(u,r);
        else if (u->picker>=CHORD_EDITOR) {
            color(r,BG);
            SDL_RenderClear(r);
            if (u->picker==CHORD_EDITOR) chord_editor(u,r);
            else if (u->picker==CHORD_PICKER) chord_picker(u,r);
            else progression_picker(u,r);
        } else if (u->picker>=SAMPLE_PICKER) loop_options(u,r);
        else if (u->picker==SCALE_PICKER) scale_picker(u,r);
        else picker(u,r);
        hint_bar(u,r);
        return;
    }
    color(r,BG);
    SDL_RenderClear(r);
    if (u->screen==SAMPLE_PAGE) input_page(u,r);
    else if (u->screen==HOME || u->screen==SOUND || u->screen==SONG) simple_page(u,r);
    else if (u->screen==ARRANGE) arrange_page(u,r);
    else {
        if (u->screen==MATRIX) matrix(u,r);
        else if (u->screen==SOURCE) source(u,r);
        else if (u->screen==BUS) bus_page(u,r,false);
        else if (u->screen==EXPORT) export_page(u,r);
        else sidebar(u,r,pos);
    }
    if (u->screen==HOME) {
        const char *division[]={"","1/4","1/8","1/16","1/32"};
        Performance p=u->playing ? u->live.fx : (Performance){0};
        if (u->effect[0]) p.repeat=u->division;
        if (u->effect[1]) p.sweep=u->filter ? u->filter : u->sweep;
        bool fx=p.repeat || p.sweep || p.flags || u->effect[1];
        if (u->keys || !fx || u->midi_name[0]) status_line(u,r,fx);
        if (!u->keys && fx && u->midi_name[0]) {
            text(r,515,647,2,GOLD,"REP %s  FILTER %+d  %s %s",p.repeat ? division[p.repeat] : "-",
                 p.sweep,p.flags&TAPE_STOP ? "TAPE" : "",p.flags&THROW ? "THROW" : "");
        } else if (!u->keys && fx) {
            if (p.repeat) text(r,28,642,3,GOLD,"REPEAT %s",division[p.repeat]);
            if (p.sweep || u->effect[1]) text(r,291,642,3,GOLD,"FILTER %+d",p.sweep);
            if (p.flags&TAPE_STOP) text(r,562,642,3,GOLD,"TAPE STOP");
            if (p.flags&THROW) text(r,779,642,3,GOLD,"DELAY THROW");
        }
    }
    hint_bar(u,r);
}

void ui_draw(const UI *u, SDL_Renderer *r, unsigned pos) {
#ifdef UI_BOUNDS
    ui_layer(r,small_ui(u));
#endif
    content(u,r,pos);
    if ((!u->help || u->deck.prompt) && !view_full(u)) {
#ifdef UI_BOUNDS
        bool small=small_ui(u);
        ui_bounds(r,0,small ? 422 : 682,small ? 640 : 1024,small ? 14 : 21,NULL);
#endif
        toast(u,r);
        if (confirming(u) || u->menu==LOAD_SLOT || u->menu==SAVE_SLOT) overlay(u,r);
    }
    SDL_RenderPresent(r);
}
