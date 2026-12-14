// SPDX-License-Identifier: GPL-3.0-or-later
#include "ui.h"
#include "../engine/presets.h"
#include "font.h"
#include <ctype.h>
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

enum { BG=0x101622, PANEL=0x1b2638, LINE=0x26354c, TEXT=0xe1eaf5,
       DIM=0x69778b, MUTED=0x95adc7, MINT=0x62ebc1, GOLD=0xffc96a };

static const char *const arpeg_inputs[]={"KEYS / MIDI","HARMONY","GENERATOR"};
static const char *const arpeg_modes[]={"OFF","UP","DOWN","UP-DOWN","DOWN-UP","RANDOM","AS PLAYED","CHORD"};
const char *const arpeg_rates[ARPEG_RATES]={"1/4","1/4T","1/8","1/8T","1/16","1/16T","1/32","1/32T"};
static const char *const fx[]={"---","ARP","PIT","VOL","RTR","CUT","BPM","GAT"};
static const char *const names[]={"TYPE","GAIN %","PAN","ATTACK MS","DECAY MS","SUSTAIN %",
    "RELEASE MS","CUTOFF HZ","RESONANCE","PULSE WIDTH","FM RATIO","FM INDEX","SAMPLE SLOT",
    "ROOT NOTE","KEY TRACK %","LOOP","LOOP START","LOOP END","ZONES",
    "ZONE 2 FROM","ZONE 2 SLOT","ZONE 2 ROOT","ZONE 3 FROM","ZONE 3 SLOT","ZONE 3 ROOT",
    "ZONE 4 FROM","ZONE 4 SLOT","ZONE 4 ROOT","DAMPING","BRIGHTNESS","PICK POSITION","STRETCH",
    "MODEL","PITCH SWEEP","CLICK","DRIVE","BODY","LENGTH","POSITION",
    "SAWS","DETUNE","MIX","STEREO SPREAD","HARMONIC 1","HARMONIC 2","HARMONIC 3",
    "HARMONIC 4","HARMONIC 6","KEY CLICK","ROTARY","MATERIAL","HARDNESS","RING",
    "GRAIN MS","DENSITY","POSITION","SPRAY","SEMITONES",
    "FILTER","SPREAD","CHORUS","BITE","VOWEL","BREATH","SIZE","BREATH","OVERBLOW",
    "TENSION","DAMPING","STRIKE","SUB","GLIDE MS","DRIVE","PITCH DROP","WAVE","DUTY","CRUSH"};
_Static_assert(sizeof names/sizeof *names==PARAMS,"Label every patch field");

static void patch_value(char *s, size_t n, int field, int value) {
    static const char *const wave[]={"Pulse","Triangle","Noise"};
    static const char *const duty[]={"12.5%","25%","50%","75%"};
    if (field==FILTER_TYPE) snprintf(s,n,"%s",filter_name[value]);
    else if (field==CHIP_WAVE) snprintf(s,n,"%s",wave[value]);
    else if (field==CHIP_DUTY) snprintf(s,n,"%s",duty[value]);
    else if (field==VOWEL) {
        int i=value/25;
        if (value%25) snprintf(s,n,"%c-%c %d%%","AEIOU"[i],"AEIOU"[i+1],4*(value%25));
        else snprintf(s,n,"%c","AEIOU"[i]);
    } else snprintf(s,n,"%d",value);
}
static const char *const drums[]={"Kick","Snare","Hat shut","Hat open","Tom","Clap","Rim","Cowbell"};
static const char *const material[]={"Marimba","Vibes","Glass","Bell"};

static void color(SDL_Renderer *r, int c) {
    SDL_SetRenderDrawColor(r,c>>16,c>>8,c,255);
}
static void rect(SDL_Renderer *r, int x, int y, int w, int h, int c) {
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

static void cell(SDL_Renderer *r, int x, int y, int w, bool active, const char *s) {
    if (active) rect(r,x-10,y-4,w,28,MINT);
    text(r,x,y,3,active ? BG : TEXT,"%s",s);
}
static void link_cell(SDL_Renderer *r, int x, int y, bool active, int v, bool enabled) {
    char label[16]="--";
    if (v>=0) snprintf(label,sizeof label,"%02X",v);
    if (!enabled && !active) text(r,x,y,3,DIM,"%s",label);
    else cell(r,x,y,58,active,label);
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

static const char *file_label(int file, char *buf, size_t size) {
    if (file==0) return "DEMO";
    if (file==DIALOGUE_FILE) return "DIALOGUE";
    if (file==FORCES_FILE) return "FORCES";
    if (file==MODELS_FILE) return "MODELS";
    if (file==MOTION_FILE) return "MOTION";
    if (file==TOOLS_FILE) return "TOOLS";
    if (file==SOUNDS_FILE) return "SOUNDS";
    if (file==NEW_FILE) return "NEW";
    snprintf(buf,size,"%02d",file);
    return buf;
}

static const char *const speed_names[]={"1X","1/4X","1/2X","3/2X","2X","4X"};

static void grid(const UI *u, SDL_Renderer *r, unsigned pos) {
    int screen=u->screen, cursor=u->cursor[screen];
    int chain=selected_chain(u), phrase=selected_phrase(u);
    char s[32];
    if ((screen==CHAIN && chain==EMPTY) || (screen==PHRASE && phrase==EMPTY)) {
        text(r,40,240,4,GOLD,"NO %s SELECTED",screen==CHAIN ? "CHAIN" : "PHRASE");
        text(r,40,310,3,TEXT,"ON %s CHOOSE A ROW",chain==EMPTY ? "SONG" : "CHAIN");
        text(r,40,358,3,TEXT,"A + RIGHT ADDS A LINK");
        return;
    }
    if (screen==SONG) {
        text(r,38,95,2,MUTED,"FILE");
        cell(r,120,92,130,cursor==0,file_label(u->file,s,sizeof s));
        text(r,300,95,2,MUTED,"BPM");
        snprintf(s,sizeof s,"%d",u->song.bpm);
        cell(r,390,92,88,cursor==1,s);
        text(r,38,145,2,GOLD,"MIX");
        for (int t=0; t<TRACKS; t++) {
            int x=113+t*66;
            static const char *const short_name[]={"PHR","TMB","BFL","ORR","FLY","LIF","PEN","DBL","RAN",
                "SWM","RNG","LOP","BNC","LOG","AUT","SPR","MAG","SND","LV","MRK"};
            _Static_assert(SDL_arraysize(short_name)==SOURCES,"Label every source on SONG");
            bool enabled=track_enabled(&u->song,t);
            text(r,x,120,2,u->track==t ? MINT : enabled ? MUTED : DIM,"%d %s",t+1,
                 enabled ? short_name[u->song.source[t].param[SOURCE_TYPE]] : "OFF");
            snprintf(s,sizeof s,"%03d",u->song.volume[t]);
            if (!enabled && !(cursor==2 && u->track==t)) text(r,x,141,3,DIM,"%s",s);
            else cell(r,x,141,65,cursor==2 && u->track==t,s);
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
        text(r,132,145,2,MUTED,"%s   INST   VOL    FX     VALUE  TICK",degree_mode(&u->song.tuning) ? "DEG " : "NOTE");
    } else {
        text(r,40,105,3,MINT,"INSTRUMENT %02X",selected_instrument(u));
    }
    int first=screen==SONG && cursor>=3 ? (cursor-3)/STEPS*STEPS : 0;
    int phase=0, bar=bar_steps(&u->song);
    if (screen==PHRASE || screen==CHAIN) {
        int slot=screen==PHRASE ? u->cursor[CHAIN] : 0;
        for (int i=0; i<u->cursor[SONG]-3; i++) slot+=row_bars(&u->song,i);
        phase=slot*STEPS%bar;
        if (u->playing) {
            pos=u->live.local[u->track];
            phase=(u->live.phase[u->track]+2*bar-(pos&15))%bar;
            if (screen==CHAIN) phase=(phase+STEPS*STEPS*bar-((pos>>4)&15)*STEPS)%bar;
        }
    }
    int rows=STEPS;
    if (screen==PATCH) {
        rows=patch_rows(u->song.instrument[selected_instrument(u)].param[TYPE]);
        if (rows>STEPS) {
            text(r,486,111,2,MUTED,"%02d / %02d",cursor+1,rows);
            first=cursor>STEPS-1 ? cursor-STEPS+1 : 0;
            rows=STEPS;
        }
    }
    for (int i=first; i<first+rows; i++) {
        int y=176+31*(i-first);
        bool selected=cursor==i+(screen==SONG ? 3 : 0);
        int beat=(phase+i*(screen==CHAIN ? STEPS : 1))%bar;
        bool stripe=screen==PHRASE ? group_start(&u->song,beat) : screen==CHAIN ? !beat : !(i%4);
        if (stripe || selected) rect(r,26,y-5,614,30,selected ? LINE : PANEL);
        int play=screen==SONG ? (pos>>8)&255 : screen==CHAIN ? (pos>>4)&15 : pos&15;
        if (u->playing && screen!=PATCH && play==i) text(r,34,y,3,GOLD,">");
        if (screen==PHRASE && !beat) rect(r,99,y-3,6,26,MINT);
        text(r,64,y+3,2,stripe ? GOLD : MUTED,"%02X",i);
        if (screen==SONG)
            for (int t=0; t<TRACKS; t++)
                link_cell(r,122+t*66,y,selected && t==u->track,u->song.order[i][t],track_enabled(&u->song,t));
        else if (screen==CHAIN) link_cell(r,160,y,selected,u->song.chain[chain][i],true);
        else if (screen==PHRASE) {
            StepRule rule=u->song.rule[phrase][i][u->lane];
            if (rule.hits) text(r,611,y+3,2,MINT,"X%d",rule.hits);
            if (rule.condition) rect(r,611,y+20,23,4,GOLD);
            const int *v=u->song.phrase[phrase][i][u->lane].field;
            for (int j=0; j<FIELDS; j++) {
                if (j==NOTE && u->song.instrument[v[INSTRUMENT]].slices.count) note_name(s,sizeof s,v[j]);
                else if (j==NOTE) pitch_name(s,sizeof s,&u->song,v[j]);
                else if (j==FX) snprintf(s,sizeof s,"%s",fx[v[j]]);
                else snprintf(s,sizeof s,j==INSTRUMENT || (j==VALUE && v[FX]!=TEMPO)
                              ? "%02X" : "%03d",v[j]);
                cell(r,132+84*j,y,j==OFFSET ? 66 : 81,selected && u->column==j,s);
            }
        } else {
            const int *p=u->song.instrument[selected_instrument(u)].param;
            int f=patch_field(p[TYPE],i), v=p[f];
            text(r,130,y,3,TEXT,"%s",names[f]);
            if (*u->song.instrument[selected_instrument(u)].folder && f>=SLOT && f<=ROOT4 && f!=TRACKING)
                snprintf(s,sizeof s,"AUTO");
            else if (f==TYPE) snprintf(s,sizeof s,"%s",type_name[v]);
            else if (f>=FILTER_TYPE) patch_value(s,sizeof s,f,v);
            else if (f==DRUM_MODEL) snprintf(s,sizeof s,"%s",drums[v]);
            else if (f==MATERIAL) snprintf(s,sizeof s,"%s",material[v]);
            else if (f==LOOP_ON) snprintf(s,sizeof s,"%s",v ? "ON" : "OFF");
            else if (f==LOOP_START || f==LOOP_END) snprintf(s,sizeof s,"%d.%d%%",v/10,v%10);
            else if (f==ROOT_NOTE || f==ROOT2 || f==ROOT3 || f==ROOT4 ||
                     f==SPLIT2 || f==SPLIT3 || f==SPLIT4) note_name(s,sizeof s,v);
            else if ((f==SLOT || f==SLOT2 || f==SLOT3 || f==SLOT4) && v>=SAMPLES)
                snprintf(s,sizeof s,"PACK %02X",v-SAMPLES);
            else snprintf(s,sizeof s,f==SLOT || f==SLOT2 || f==SLOT3 || f==SLOT4 ? "%02X" : "%d",v);
            cell(r,435,y,192,selected,s);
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
        dot(r,line[0].x,line[0].y,size/40+2,b ? GOLD : MINT);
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
    disc(&layer,cx,cy,full ? 13 : 4); paint(r,&layer,GOLD);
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
    for (int i=0; i<STEPS; i+=4) text(r,x+pitch*i+4,y-28,2,GOLD,"%d",i+1);
    if (u->drawing) {
        int a=x+pitch*u->cell_x-3, b=y+pitch*(LIFE_ROWS-1-u->cell_y)-3;
        SDL_Rect cursor[]={{a,b,28,4},{a,b+24,28,4},{a,b,4,28},{a+24,b,4,28}};
        color(r,0xff7594);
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
            color(r,0xff7594);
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
        color(r,selected ? 0x669ab0 : 0x3e5570);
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
            paint(r,&b,k==2 ? GOLD : k ? (selected ? MINT : 0x73b1bf) : 0x516984);
        }
        if (s && s->glow[i]>0) {
            disc(&b,cx,cy-size,full ? 5+7*s->glow[i] : 4);
            paint(r,&b,TEXT);
        }
    }
    rect(r,cx-1,cy-radius-(full ? 22 : 7),3,radius+(full ? 22 : 7),GOLD);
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
        text(r,x-78,y-8,2,GOLD,"X PICK SAMPLE");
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
        text(r,54,581,2,GOLD,"%s",label);
        text(r,54,613,2,MUTED,"X SAMPLE   SELECT + A TEMPO");
    }
}

#include "duet_draw.h"
#include "forces_draw.h"
#include "models_draw.h"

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
    const char *drop[]={"CENTRE","RANDOM","STICK"}, *mapping[]={"ROWS","COLUMNS","DRUM LANES"};
    const char *name=field==LEARN_MODE ? learn_modes[value] : field==PLUCK_RATE ? pluck[value] : field==GRAIN_RATE ? division[value] :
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
    else if (field==PAUSE_BEATS) snprintf(buf,size,"%d BEAT%s",value,value==1 ? "" : "S");
    else if (field==RELEASE_BARS || field==CHASE_BARS) snprintf(buf,size,"%d BAR%s",value,value==1 ? "" : "S");
    else if (field==MAP_R) snprintf(buf,size,"%.3f",value*.001);
    else if (field==RESTITUTION) snprintf(buf,size,"%.2f",value*.01);
    else if (field==CYCLE) snprintf(buf,size,"%d BARS",8<<value);
    else if (field==ARM_RATIO || field==MASS_RATIO || field==RIPPLE_SPEED) snprintf(buf,size,"%.2f",0.01*value);
    else if (field==SPIN || field==SPEED || field==DROP_RATE) snprintf(buf,size,"%.1f",0.1*value);
    else if (field==DENSITY || field==FILL || field==FREQ_SPREAD || field==COUPLING ||
             field==SWING || field==ECCENTRICITY || field==AMPLITUDE || field==WAVE_DAMP ||
             field==SPRING_TENSION || field==SPRING_DAMP || field==PLUCK_POS || field==PROBE_POS ||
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
    text(r,25,25,5,TEXT,"CHORDS");
    rect(r,24,91,235,53,u->chord<0 ? MINT : LINE);
    text(r,55,107,3,u->chord<0 ? BG : MINT,"X  PRESETS");
    if (bars) text(r,304,107,3,MUTED,"%d / 16     %d BAR LOOP",p->count,bars);
    else text(r,304,107,3,MUTED,"OFF   /   A TO ADD A CHORD");
    text(r,842,107,3,GOLD,"KEY %s",chord_pitch[u->song.root%12]);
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
    if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) text(r,28,626,3,GOLD,"%.52s",u->message);
    else text(r,28,626,3,MUTED,"SET %s / FOLLOW TO CHORD TO HEAR THE CHANGES",u->simple ? "SOUND" : "SOURCE");
}

static const char *const quality_name[]={"MAJOR","MINOR","DIMINISHED","DOMINANT 7","MAJOR 7","MINOR 7","SUS 2","SUS 4"};

static void chord_picker(const UI *u, SDL_Renderer *r) {
    int degree=u->pick%12, q=u->pick/12, root=u->song.root;
    text(r,25,25,5,TEXT,"CHORD %02d",u->chord+1);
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
            text(r,x+156,y+24,2,active ? BG : GOLD,"NOW");
        chord_pair(r,x+215,y+21,246,root,(Chord){degree,j,1},active);
    }
    const Scale *s=&chord_tones[q];
    for (int i=0; i<s->n; i++)
        text(r,491-68*(s->n-1)+136*i,597,6,GOLD,"%s",chord_pitch[(root+degree+s->semitone[i])%12]);
}

static const char *const progression_name[]={"POP","MINOR START","TURNAROUND","MINOR LOOP","12-BAR BLUES","MINOR CADENCE","ANDALUSIAN","I ONLY"};

static void progression_picker(const UI *u, SDL_Renderer *r) {
    text(r,25,25,5,TEXT,"PRESETS");
    for (int j=0; j<PROGRESSIONS; j++) {
        int x=26+492*(j%2), y=94+139*(j/2);
        const Progression *p=&progressions[j];
        bool active=u->pick==j;
        rect(r,x,y,478,128,active ? MINT : PANEL);
        text(r,x+18,y+16,2,active ? BG : GOLD,"%s",progression_name[j]);
        if (!memcmp(p,&u->song.progression,sizeof *p))
            text(r,x+414,y+16,2,active ? BG : GOLD,"NOW");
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

static void source(const UI *u, SDL_Renderer *r) {
    const char *labels[]={"SOURCE","INSTRUMENT","PHRASE LOCK","SIDES","SPIN RAD/S","GRAVITY",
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
        [LEARN_MODE]="MODE","ORDER","TEMPERATURE","LEARN WINDOW","DENSITY","PAUSE"};
    const char *global[]={"SONG ROOT","SONG SCALE","SONG SEED","REC STEPS"};
    const char *kind[]={"PHRASES","TUMBLER","BUTTERFLY","ORRERY","FIREFLIES","LIFE","PENDULUMS","DOUBLE","RAIN","SWARM","RINGS","LOOP","BOUNCE","LOGISTIC","AUTOMATON","SPRING","MAGNET","SANDPILE","PRED-PREY","MARKOV"};
    const char *timing[]={"FREE","1/16","1/32"}, *rate[]={"1/4","1/8","1/16"};
    const int *p=u->song.source[u->track].param;
    int type=p[SOURCE_TYPE], height=source_rows(type);
    const Scene *s=&u->live.scene[u->track];
    rect(r,26,86,480,570,PANEL);
    text(r,52,106,3,MINT,"T%d  %s",u->track+1,type==DOUBLE_PENDULUM ? "DOUBLE PENDULUM" :
         type==SPRING_CHAIN ? "SPRING CHAIN" : type==MAGNET_PENDULUM ? "MAGNET PENDULUM" :
         type==PREDATOR_PREY ? "PREDATOR-PREY" : type==MARKOV ? "MARKOV LEARNER" : kind[type]);
    text(r,410,110,2,GOLD,"%d BPM",u->playing ? (int)(u->live.position>>16) : u->song.bpm);
    if (!track_enabled(&u->song,u->track)) {
        text(r,63,315,3,MUTED,"TRACK OFF");
        text(r,63,360,2,TEXT,"TRACK ROW   A + RIGHT TO ENABLE");
    } else if (!type && arpeg_enabled(&u->song,u->track)) {
        const Arpeggiator *a=u->song.arpeg+u->track;
        text(r,63,315,3,TEXT,"ARPEG / %s",arpeg_inputs[a->input]);
        text(r,63,360,3,MINT,"%s  %s  %d%%",arpeg_modes[a->mode],arpeg_rates[a->rate],a->gate);
    } else if (!type) {
        int role=u->song.harmony[u->track].role;
        text(r,63,315,3,TEXT,"%s",role ? role_name[role] : "PLAYS SONG LINKS");
    } else if (type>=ORRERY) tool_scene(u,r,u->track,264,362,true);
    else if (s->type!=type || (!s->sides && type==TUMBLER) || (type==BUTTERFLY && !u->count[u->track]))
        text(r,63,347,3,MUTED,"START TO PLAY");
    else if (type==TUMBLER) polygon(r,s,264,362,208);
    else orbits(u,r,u->track,264,362,216,u->live.frame*0.15/RATE);

    if (u->recording) text(r,52,623,2,GOLD,"REC T%d   %d / %d STEPS",u->rec_track+1,u->live.recorded,u->length);

    int total=height+source_extra(type)+2;
    int top=u->cursor[SOURCE]>16 ? u->cursor[SOURCE]-16 : 0;
    if (total>17) rect(r,1008,98+top*555/total,5,17*555/total,MINT);
    for (int row=top; row<total && row<top+17; row++) {
        int y=100+(total>16 ? 33 : 35)*(row-top), field=source_field(u,row);
        bool active=!u->drawing && row==u->cursor[SOURCE];
        if (row==total-1) {
            text(r,538,y+3,2,active ? MINT : MUTED,"RHYTHM");
            cell(r,763,y,235,active,meters[u->song.rhythm.meter].name);
            continue;
        }
        if (arpeg_row(type,row,false)) {
            text(r,538,y+3,2,active ? MINT : MUTED,"ARPEGGIATOR");
            cell(r,763,y,235,active,arpeg_modes[u->song.arpeg[u->track].mode]);
            continue;
        }
        if (row>=height) {
            char value[32];
            int h=row==total-2 ? HARMONY_ROWS : row-height;
            harmony_value(u,h,value);
            text(r,538,y+3,2,active ? MINT : MUTED,"%s",harmony_label[h]);
            cell(r,763,y,235,active,value);
            continue;
        }
        if (row==TRACK_ROW) {
            text(r,538,y+3,2,active ? MINT : MUTED,"TRACK ON/OFF");
            cell(r,763,y,235,active,track_enabled(&u->song,u->track) ? "ON" : "OFF");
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
            text(r,538,y+3,2,active ? MINT : MUTED,"%s",sample ? "SAMPLE" : loop_label[field-L_LENGTH]);
            cell(r,763,y,235,active,buf);
            continue;
        }
        if (i==3) note_name(buf,sizeof buf,u->song.root);
        else if (i==4) snprintf(buf,sizeof buf,"%s",degree_mode(&u->song.tuning) ? tuning_name[u->song.tuning.id] : scale_info[u->song.scale].name);
        else if (i==5 || i==6) snprintf(buf,sizeof buf,"%d",i==5 ? u->song.seed : u->length);
        else if (field==SOURCE_TYPE) snprintf(buf,sizeof buf,"%s",kind[v]);
        else if (field==PATCH_ID) snprintf(buf,sizeof buf,"%02X %s",v,type_name[u->song.instrument[v].param[TYPE]]);
        else if (field==LOCK || field==BASS || field==TWIN || field==AUTO_SEED) snprintf(buf,sizeof buf,"%s",v ? "ON" : "OFF");
        else if (field==TIMING) snprintf(buf,sizeof buf,"%s",timing[v]);
        else if (field==DIVISION) snprintf(buf,sizeof buf,"%s",rate[v]);
        else if (field==PATTERN && p[DRAWN]) snprintf(buf,sizeof buf,"DRAWN");
        else if (ring_field(field)==DEGREE || (field>=BALL_1 && field<=BALL_4)) {
            char note[12];
            pitch_name(note,sizeof note,&u->song,scale_note(&u->song,v));
            snprintf(buf,sizeof buf,"%d  %s",v,note);
        } else if (field==LAYOUT) {
            Source tmp=u->song.source[u->track];
            pond_layout(&tmp);
            if (memcmp(tmp.stone,u->song.source[u->track].stone,STONES)) snprintf(buf,sizeof buf,"CUSTOM");
            else source_value(buf,sizeof buf,field,v);
        } else source_value(buf,sizeof buf,field,v);
        text(r,538,y+3,2,active ? MINT : MUTED,"%s",field<0 ? global[i-3] : labels[ring_field(field)]);
        cell(r,763,y,235,active,buf);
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
    text(r,42,103,2,MUTED,"SLOT   SOURCE            TRACK     DESTINATION       AMOUNT       SIGNAL");
    for (int i=0; i<MODS; i++) {
        int y=143+i*43;
        const int *m=u->song.mod[i];
        int src=m[FROM], axis=src-LFOS;
        if (row==i || !(i%2)) rect(r,26,y-8,972,37,row==i ? LINE : PANEL);
        text(r,50,y,3,m[AMOUNT] ? GOLD : MUTED,"%d",i+1);
        if (src<LFOS) snprintf(buf,sizeof buf,"LFO %d",src+1);
        else if (src>=DUET_BASE) {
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
        cell(r,126,y,190,row==i && col==FROM,buf);
        if (bus_dest(m[DEST])) snprintf(buf,sizeof buf,"BUS");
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
            "SONG  MIDI OUT A / ADVANCED SELECT + X",
            "L / R               CHOOSE TRACK",
            "DEVICE              SELECT THE USB PORT",
            "BOTH                LOCAL AND EXTERNAL",
            "MIDI                EXTERNAL ONLY",
            "CHANNEL             ONE PER TRACK",
            "GM PROGRAM          KEEP OR SEND 1-128",
            "CC7 / CC10          VOLUME / PATCH PAN",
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
                text(r,24,58+23*i,2,i>=11 ? GOLD : TEXT,"%s",lines[i]);
            return;
        }
        text(r,36,26,5,TEXT,"MIDI HELP");
        rect(r,44,102,936,538,PANEL);
        for (unsigned i=0; i<SDL_arraysize(lines); i++)
            text(r,84,131+33*i,3,i>=11 ? GOLD : TEXT,"%s",lines[i]);
        return;
    }
    if (u->picker!=MIDI_EDITOR) {
        bool port=u->picker==PORT_PICKER, channel=u->picker==CHANNEL_PICKER;
        text(r,36,26,5,TEXT,"%s",port ? "DEVICE" : channel ? "CHANNEL" : "GM PROGRAM");
        text(r,48,99,3,MUTED,"%s",port ? u->ports.count ? "ALSA CARD.PORT       RAW MIDI NODE" : "NO PORT FOUND / SCANNING" :
             channel ? "USE A SEPARATE CHANNEL FOR EACH TRACK" : "GENERAL MIDI / DEVICE SOUNDS MAY DIFFER");
        int n=port ? 1+u->ports.count : channel ? 16 : 129;
        int first=u->pick>4 ? u->pick-4 : 0;
        if (first+10>n) first=n>10 ? n-10 : 0;
        for (int i=first; i<n && i<first+10; i++) {
            int y=150+51*(i-first), ink=i==u->pick ? BG : TEXT;
            rect(r,42,y,940,45,u->pick==i ? MINT : PANEL);
            bool current;
            if (port) {
                const MidiPort *p=i ? u->ports.port+i-1 : NULL;
                text(r,67,y+12,3,ink,"%.21s",p ? p->id : "NONE");
                if (p) text(r,479,y+12,3,ink,"%.20s",p->node);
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
            if (current) text(r,879,y+12,3,i==u->pick ? BG : GOLD,"NOW");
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
        text(r,36,26,5,TEXT,"MIDI OUT");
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
    if (port && !small) text(r,704,111,2,MUTED,"%.22s",port->node);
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
        text(r,389,y+16,3,ink,"%.31s",v);
        if (i>=MIDI_DELAY_ROW) text(r,810,y+19,2,i==row ? BG : MUTED,"%s",
            i==MIDI_DELAY_ROW ? "DEVICE" : i==MIDI_CLOCK_ROW ? "SONG" : "SESSION");
    }
    text(r,small ? 15 : 46,small ? 390 : 624,small ? 2 : 3,MUTED,"%s",loop && row<=MIDI_PROGRAM_ROW ? "LOOP TRACKS HAVE NO MIDI NOTES" : hint[row]);
}

static void fx_picker(const UI *u, SDL_Renderer *r) {
    int row=fx_picker_row(u);
    bool comp=row==FX_BASE+COMP_ON, pump=row==FX_BASE+PUMP_KEY;
    int current=comp ? compressor_preset(&u->song) : fx_choice(&u->song,row);
    bool time=row==DELAY_TIME, verb=row==FX_BASE+REVERB;
    int n=time ? SDL_arraysize(division_name) : verb ? 2 : comp ? COMP_PRESETS : pump ? TRACKS+1 : PULSE_KEY+1;
    const char *const *name=time ? division_name : verb ? verb_name : comp ? comp_name : key_name;
    int bpm=u->playing && (u->live.position>>16) ? (int)(u->live.position>>16) : u->song.bpm;
    color(r,BG);
    SDL_RenderClear(r);
    text(r,32,25,5,TEXT,"%s",time ? "DELAY TIME" : verb ? "REVERB" : comp ? "COMPRESSOR" : pump ? "PUMP TRIGGER" : "DUCK TRIGGER");
    text(r,48,97,3,MUTED,"%s",time ? "T = TRIPLET    DOT = DOTTED" :
         comp ? "STEREO MIX / AUTO MAKEUP" : pump ? "THE TRIGGER KEEPS ITS LEVEL" :
         verb ? "USE REVERB SEND AND DECAY ON MIX" : "SET AMOUNT AND TURN ON DUCK FOR EACH TARGET");
    for (int i=0; i<n; i++) {
        int y=150+51*i, ink=u->pick==i ? BG : TEXT;
        rect(r,42,y,940,45,u->pick==i ? MINT : PANEL);
        text(r,67,y+12,3,ink,"%s",name[i]);
        if (time) {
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
        if (i==current) text(r,879,y+12,3,u->pick==i ? BG : GOLD,"NOW");
    }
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
    const int first[]={0,SPACE_ROW,DYNAMICS_ROW,FX_BASE+COMP_ON,FX_BASE+PUMP_ON,BUS_ROWS};
    const char *title[]={"MIX","SPACE","DYNAMICS","COMP","PUMP"};
    int page=0;
    while (row>=first[page+1]) page++;
    if (!compact) rect(r,26,86,468,574,PANEL);
    for (int i=0,x=compact ? 20 : 52; i<5; i++) {
        int w=strlen(title[i])*12;
        text(r,x,compact ? 53 : 116,2,i==page ? MINT : MUTED,"%s",title[i]);
        if (i==page) rect(r,x,compact ? 71 : 141,w,3,MINT);
        x+=w+(compact ? 45 : 30);
    }
    for (int i=first[page]; i<first[page+1]; i++) {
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
            compact_row(r,80+36*(i-first[page]),33,3,row==i,labels[i],buf);
            continue;
        }
        if (i==SEND_DELAY) text(r,52,y-47,3,MINT,"TRACK %d",u->track+1);
        if (i==FX_BASE+GLUE) rect(r,52,y-23,415,2,LINE);
        text(r,52,y,3,TEXT,"%s",labels[i]);
        cell(r,310,y,160,row==i,buf);
    }
    if (page==1) {
        text(r,52,455,3,MINT,"DELAY %s",division_name[fx_choice(s,DELAY_TIME)]);
        text(r,52,500,2,MUTED,"SELECT FREE MS ON MIX FOR FREE TIME");
        text(r,52,553,3,MINT,"DECAY %d%%",s->bus[ROOM_DECAY]);
        text(r,52,598,2,MUTED,"SIZE PRE-DELAY AND DAMPING USE HALL");
    }
    if (page==3) {
        float db=u->live.reduction>0 ? -20*log10f(fmaxf(0.001f,1-u->live.reduction)) : 0;
        int x=compact ? 20 : 52, y=compact ? 378 : 524, w=compact ? 600 : 412;
        text(r,x,compact ? 343 : 480,3,MINT,"REDUCTION  %4.1F DB",db);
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
            int ink=t+1==s->fx[PUMP_KEY] ? GOLD : s->fx[PUMP_MASK]&(1<<t) ? MINT : DIM;
            text(r,compact ? 180+t*56 : 52+t*52,compact ? 380 : 553,3,ink,"T%d",t+1);
        }
        if (!compact) text(r,52,595,2,TEXT,"%s",!s->fx[PUMP_KEY] ? "A ON TRIGGER TO CHOOSE A TRACK" :
             s->fx[PUMP_MODE] ? "GOLD KEY / FOLLOW AUDIO PEAKS" : "GOLD KEY / FOLLOW NOTE ONS");
    }
    if (compact) return;
    text(r,52,628,2,GOLD,"UP / DOWN   %d / %d   %d BPM",row+1,BUS_ROWS,
         u->playing ? (int)(u->live.position>>16) : s->bpm);
    rect(r,512,86,486,327,PANEL);
    text(r,546,111,3,u->layer ? GOLD : MINT,"%s",u->layer ? "LIVE" : "PERFORMANCE");
    performance(u,r,546,166);
    text(r,538,463,3,u->writing ? GOLD : MINT,"%s   %d MOVES",u->writing ? "REC FX" : "FX PASS",u->song.automation.count);
    if (u->capture) text(r,538,524,3,GOLD,"TAPE %5.1F SEC",u->live.captured/(double)RATE);
    else text(r,538,524,3,MUTED,"TAPE READY");
    if (u->last_patch>=0) text(r,538,585,3,GOLD,"PATCH %02X / %02X.WAV",u->last_patch,u->last_slot);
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

    Plan p;
    if (!export_plan(&u->song,0,&p)) { text(r,543,126,3,GOLD,"TOO LONG FOR WAV"); return; }
    text(r,542,111,3,MINT,"RENDER PLAN");
    text(r,542,169,4,TEXT,"%.3F S",p.frames/(double)p.rate);
    text(r,542,224,3,MUTED,"%u FRAMES",p.frames);
    if (!p.arranged && u->song.output[LENGTH_MODE]==WHOLE_SONG && song_bars(&u->song)*STEPS%bar_steps(&u->song))
        text(r,542,277,3,TEXT,"%d STEPS",song_bars(&u->song)*STEPS);
    else if (p.bars) text(r,542,277,3,TEXT,"%d BARS",p.bars);
    if (p.arranged) text(r,542,330,3,GOLD,"+ %d S TAIL",TAIL_SECONDS);
    if (p.score) {
        text(r,542,330,3,GOLD,"%d BPM",p.bpm);
        text(r,542,383,3,GOLD,"%.3F S TAIL",p.frames/(double)p.rate-p.music/(double)RATE);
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

static void help(SDL_Renderer *r, bool second, int type, bool bus, bool small) {
    bool loop=type==LOOP, model=type>=BOUNCING_BALL;
    static const char *const duet[]={
        "A ON SOURCE    PICKER / L AND R FOR PAGES",
        "D-PAD          ROW / TRACK",
        "A + D-PAD      FINE / COARSE EDIT",
        "B              RESET FIELD",
        "MENU + X       STEER ON PLAY",
        "MENU + R       STEER WITH D-PAD",
        "PREDATOR-PREY  HIGH PREY / LOW PREDATORS",
        "RIGHT / LEFT   ADD PREY / PREDATORS",
        "CENTRE STICK   REARM",
        "MARKOV LEARN   PLAY KEYS OR MIDI",
        "PLAY           IMPROVISE FROM MEMORY",
        "LEARN+PLAY     PAUSE FOR A ONE-BAR REPLY",
        "GOLD BARS      LIKELY NEXT NOTES",
        "STEER          SURPRISE / CENTRE TO REARM",
        "X              CLEAR MARKOV MEMORY",
        "SELECT + DOWN  RECORD NEXT N STEPS",
        "MENU + LEFT / RIGHT   UNDO / REDO",
        "LEFT / RIGHT HERE     PERFORMANCE HELP"
    };
    static const char *const forces[]={
        "A ON SOURCE    OPEN PICKER",
        "L/R IN PICKER  PAGE / Y PREVIEW",
        "D-PAD          ROW / TRACK",
        "A + D-PAD      FINE / COARSE EDIT",
        "B              RESET FIELD",
        "MENU + X       STEER ON PLAY",
        "MENU + R       STEER WITH D-PAD",
        "SPRING         PLUCK UP/DOWN / CENTRE TO REARM",
        "PLUCK RATE     MANUAL OR TEMPO SYNC",
        "PROBE          MASS FOR DISPLACEMENT MOD",
        "MAGNET         NUDGE / CENTRE TO REARM",
        "SETTLE         ACCENT AND RELEASE",
        "SANDPILE       STEER TO ADD FOUR GRAINS",
        "STICK MODE     ONLY DROP WHILE STEERING",
        "MAX NOTES      CAP EACH STEP",
        "SELECT + DOWN  RECORD NEXT N STEPS",
        "MENU + LEFT / RIGHT   UNDO / REDO",
        "LEFT / RIGHT HERE     PERFORMANCE HELP"
    };
    static const char *const models[]={
        "A ON SOURCE    OPEN PICKER",
        "L/R IN PICKER  PAGE / Y PREVIEW",
        "D-PAD          ROW / TRACK",
        "A + LEFT RIGHT FINE EDIT",
        "A + UP DOWN    COARSE EDIT",
        "B              RESET FIELD",
        "MENU + X       STEER ON PLAY",
        "MENU + R       STEER WITH D-PAD",
        "BOUNCE         DOWN TO THROW / CENTRE TO REARM",
        "HEIGHT         1/16 OR 100 MS PER UNIT",
        "LOGISTIC       LEFT / RIGHT SWEEPS R",
        "RHYTHM / BOTH  RISING CROSSINGS ONLY",
        "PERIOD         QUANTISE TO CYCLE LEVELS",
        "AUTOMATON      STEER TO FLIP CELLS",
        "X              NEXT RULE PRESET",
        "X ON SEED      KEEP ROW FOR NEXT TAKE",
        "SELECT + DOWN  RECORD NEXT N STEPS",
        "MENU + LEFT / RIGHT   UNDO / REDO",
        "LEFT / RIGHT HERE     PERFORMANCE HELP"
    };
    static const char *const master[]={
        "UP / DOWN           MOVE THROUGH FX",
        "LEFT / RIGHT        CHANGE TRACK",
        "A + D-PAD           EDIT / UP DOWN COARSE",
        "B                   RESET FIELD",
        "MIX                 SET TRACK SENDS",
        "A ON DELAY TIME     NOTE OR FREE MS",
        "SPACE               FREE TIME / PING-PONG",
        "A ON REVERB         ROOM OR HALL",
        "DYNAMICS            DUCK / EQ / LIMITER",
        "COMP AMOUNT         LOWER THRESHOLD",
        "RATIO               2:1 / 4:1 / 8:1",
        "AUTO                SET MAKEUP FOR ME",
        "PUMP TRIGGER        A TO PICK A TRACK",
        "NOTE                INCLUDES MIDI ONLY",
        "AUDIO               FOLLOW TRACK PEAKS",
        "DUCK TRACK          A + RIGHT TO OPT IN",
        "RELEASE             BEAT LENGTH OR FREE MS",
        "HOLD X              LIVE PERFORMANCE",
        "LEFT / RIGHT HERE   PERFORMANCE HELP"
    };
    static const char *const clips[]={
        "X                   OPEN SAMPLE LIBRARY",
        "SELECT + A          SET TEMPO FROM LOOP",
        "X IN LIBRARY        LISTEN",
        "A / B               USE SAMPLE / CANCEL",
        "A ON LENGTH         BARS / AUTO / DETECT",
        "A ON START          PICK A SLICE",
        "A + LEFT RIGHT      FINE START / END",
        "A + UP DOWN         LARGE CHANGE",
        "TRIM                CUT OR PAD WITH REST",
        "STRETCH             KEEP ORIGINAL PITCH",
        "REPITCH             TAPE SPEED",
        "EVERY N             RESET AFTER N BARS",
        "ONCE                ONE PASS THEN STOP",
        "FREE / TRIM         IGNORE TRACK SPEED",
        "LAST ROW A          RHYTHM / TRACK SPEED",
        "CHANCE / SKIP       VARY EACH PASS",
        "FOLLOW KEY          USE PATCH ROOT NOTE",
        "JOIN                NEXT BAR OR IN PHASE",
        "MENU + START        RECORD JAM WAV"
    };
    static const char *const live[]={
        "SONG SELECT+DOWN    MASTER FX",
        "FX SELECT+RIGHT     EXPORT / START WAV",
        "FX LEFT / RIGHT     CHANGE TRACK",
        "FX SELECT+DOWN      REPLACE FX FROM TOP",
        "FX SELECT+UP        TAPE NEXT N BARS",
        "FX SELECT+X         PREVIEW NEW SAMPLE",
        "HOLD X ON FX        PERFORMANCE LAYER",
        "LEFT UP RIGHT DOWN  1/4 1/8 1/16 1/32",
        "A                   TAPE STOP",
        "B                   BIT + RATE CRUSH",
        "Y                   DELAY THROW",
        "STICK X             LP LEFT / HP RIGHT",
        "START / SELECT      MUTE / SOLO TRACK",
        "MENU+A              HOLD FOR FILL",
        "PHRASE SELECT+A     RATCHET / CONDITION",
        "SCENE EDITS         SAVED TO CURRENT LETTER",
        "SONG SELECT+A       ARRANGE / X CAPTURE",
        "MENU+LEFT UNDO      MENU+RIGHT REDO",
        "MENU+UP METRONOME   MENU+DOWN TAP TEMPO"
    };
    static const char *const lines[]={
        "MENU                PAGES / SONGS / MODE",
        "L / R               PREVIOUS / NEXT PAGE",
        "D-PAD               MOVE CURSOR",
        "A + LEFT RIGHT      EDIT BY ONE",
        "A + UP DOWN         LARGE CHANGE",
        "B                   CLEAR / RESET / OFF",
        "X PREVIEW   SONG SELECT+X MIDI OUT",
        "START               PLAY FROM ROW / STOP",
        "A + START           LOOP SELECTED PHRASE",
        "SELECT + LEFT RIGHT PAGE SHORTCUTS",
        "SELECT + Y / B      SAVE / LOAD FILE SLOT",
        "PLAY X / SOURCE A   PICK A SOURCE",
        "A ON SCALE / CHORDS OPEN PICKER / EDITOR",
        "SOUND / SOURCE      FOLLOW HARMONY ROLE",
        "CHORDS L/R LENGTH   Y ADD   SELECT+Y CUT",
        "X IN SCALE PICKER   TUNING / A4 / SCALA",
        "SOURCE SELECT+DOWN  RECORD NEXT N STEPS",
        "PHRASE SELECT+UP    NEXT LANE / DOWN BACK",
        "SOURCE LAST ROW A   RHYTHM / METER"
    };
    const char *const *page=second ? live : bus ? master : loop ? clips : type>=PREDATOR_PREY ? duet : type>=SPRING_CHAIN ? forces : model ? models : lines;
    int count=second ? SDL_arraysize(live) : bus ? SDL_arraysize(master) : loop ? SDL_arraysize(clips) : type>=PREDATOR_PREY ? SDL_arraysize(duet) : type>=SPRING_CHAIN ? SDL_arraysize(forces) : model ? SDL_arraysize(models) : SDL_arraysize(lines);
    if (small) {
        for (int i=0; i<count; i++) text(r,24,49+i*19,2,i ? TEXT : MINT,"%s",
            !i && page==lines ? "MENU / MODE         X CHANGES UI SCALE" :
            i==1 && page==lines ? "PLAY L/R            PAGE OF FOUR / HOLD FX" : page[i]);
        return;
    }
    rect(r,0,63,1024,655,BG);
    rect(r,64,65,896,602,MINT);
    rect(r,68,69,888,594,BG);
    text(r,112,104,4,MINT,"%s",second ? "PERFORMANCE" : bus ? "MASTER FX" : loop ? "LOOP" : type>=PREDATOR_PREY ? "DIALOGUE" : type>=SPRING_CHAIN ? "FORCES" : model ? "MODELS" : "CONTROLS");
    for (int i=0; i<count; i++) text(r,112,150+27*i,3,TEXT,"%s",page[i]);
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
        if (id!=EMPTY && u->screen==PATCH)
            text(r,685,366,2,MINT,"%d KEYS   %d LAYERS",u->bank->map[id]->roots,u->bank->map[id]->layers);
    } else if (uses_sample(p[TYPE])) {
        int f=u->screen==PATCH ? patch_field(p[TYPE],u->cursor[PATCH]) : SLOT;
        int z=f>=SPLIT2 && f<=ROOT4 ? 1+(f-SPLIT2)/3 : 0;
        int slot=p[zone_slot(z)];
        if (slot>=SAMPLES) text(r,685,322,2,GOLD,"PACK %02X.WAV %s",slot-SAMPLES,u->bank->pack ? "READY" : "MISSING");
        else text(r,685,322,2,GOLD,"%02X.WAV %s",slot,u->bank->slot[slot].pcm ? "READY" : "MISSING");
        if (p[TYPE]==SAMPLE && u->screen==PATCH)
            text(r,685,366,2,z<p[ZONES] ? MINT : MUTED,"ZONE %d   %s",z+1,z<p[ZONES] ? "ACTIVE" : "OFF");
    }
    if (u->screen==PHRASE) {
        text(r,685,370,2,MUTED,"ARP XY    PIT / VOL +/-");
        text(r,685,402,2,MUTED,"RTR 1-5   CUT 0-5");
        text(r,685,434,2,MUTED,"BPM 40-300   GAT TICKS");
    } else {
        char label[16];
        text(r,685,434,2,GOLD,"FILE %s",file_label(u->file,label,sizeof label));
    }
    text(r,685,477,2,MINT,"%s   %s    T%d %s",meters[u->song.rhythm.meter].name,
         meters[u->song.rhythm.meter].group[u->song.rhythm.group],u->track+1,speed_names[u->song.feel[u->track].speed]);
    if (u->screen==PHRASE && degree_mode(&u->song.tuning)) {
        char root[12];
        note_name(root,sizeof root,u->song.root);
        text(r,685,592,2,GOLD,"%s   %d HZ",tuning_name[u->song.tuning.id],u->song.tuning.hz);
        text(r,685,625,2,TEXT,"+0 = %s   PERIOD %d",root,u->song.tuning.n);
    }
    if (u->screen==PATCH) {
        text(r,685,588,3,MINT,"SELECT + A");
        text(r,685,625,3,TEXT,"SAVE AS MY SOUND");
    }
    if (u->button>=0 || u->hat>=0) text(r,685,534,2,MUTED,"BUTTON %d   HAT %d",u->button,u->hat);
    if (u->unmapped) text(r,685,570,2,GOLD,"UNMAPPED");
}

static const char *const tabs[]={"SONG","CHAIN","PHRASE","PATCH","MODS","SOURCE","FX","EXPORT"};
static const char *const simple_tabs[]={"PLAY","SOUND","SONG","SAMPLE","RANDOMISE","REMOVE TRACK"};
static const char *const sources[]={"TRACKER","TUMBLER","BUTTERFLY","ORRERY","FIREFLIES","LIFE","PENDULUMS","DOUBLE","RAIN","SWARM","RINGS","LOOP","BOUNCE","LOGISTIC","AUTOMATON","SPRING","MAGNET","SANDPILE","PRED-PREY","MARKOV"};
static const int accents[]={MINT,0x91bcff,GOLD,0xe0a6ff,0xff9985,0x71dafa,0xb5eb77,0xffa9d3};

static void pattern(const UI *u, SDL_Renderer *r, int t, int x, int y, int accent, int step) {
    int c=u->song.order[u->playing && step>=0 ? (u->live.local[t]>>8)&255 : 0][t];
    int p=c==EMPTY ? EMPTY : u->song.chain[c][u->playing && step>=0 ? (u->live.local[t]>>4)&15 : 0];
    for (int i=0; i<STEPS; i++) {
        int height=6;
        for (int k=0; p!=EMPTY && k<VOICES; k++) {
            const int *f=u->song.phrase[p][i][k].field;
            if ((unsigned)f[NOTE]<OFF) height+=8+f[LEVEL]/5;
        }
        if (height>94) height=94;
        bool now=i==step;
        rect(r,x+i*9,y-height/2,6,height,now ? TEXT : height>6 ? accent : LINE);
        if (now) rect(r,x+i*9,y+54,6,5,TEXT);
    }
    if (p==EMPTY) text(r,x,y-36,3,MUTED,"NO NOTES");
}

static const char *const page_groups[]={"WRITE / CHAOS / PHYSICS","TEXTURE / RHYTHM","PHYSICS / WRITE"};
_Static_assert(SDL_arraysize(page_groups)==PICK_PAGES,"Name each source page");

static const char *const description[SOURCES+1]={
    "Notes you write or record", "Wandering melodies that never repeat",
    "Wild, jerky phrases", "Bouncy, playful hits", "Slow phasing patterns",
    "One knob from steady loops to chaos", "Falling notes accelerate into a roll",
    "Plays a recording in time with the beat",
    "Gentle ambient ripples", "Flowing, organic movement", "Evolving cellular patterns",
    "Rows of cells grow into chords or drums",
    "Interlocking polyrhythms", "Precise world and techno beats",
    "A groove that forms by itself", "Grains spill into bursts of notes",
    "Pluck a wave of rising and falling notes", "A wandering bob finds its final note",
    "Two populations chase across octaves", "Learns your notes and plays an answer",
    "Keep the notes and sound for later"
};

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
    case EMPTY: {
        SDL_Point arc[49];
        for (int i=0; i<=48; i++) arc[i]=ellipse(x,y,32,1,i/48.);
        color(r,0xff889b);
        SDL_RenderDrawLines(r,arc,49);
        rect(r,x-18,y-3,36,6,0xff889b);
        break;
    }
    }
}

static void pick_tile(const UI *u, SDL_Renderer *r, int i, bool active) {
    static const char *const group[]={"WRITE","CHAOS","PHYSICS","RHYTHM","TEXTURE",""};
    static const int tint[]={MINT,0xff99c7,0x91bcff,GOLD,0xc5a4ff,0xff889b};
    static const int category[]={0,1,1,2,2,1,2,0,4,4,4,3,3,3,3,3,2,2,2,0,5};
    int type=pick_order[i], g=category[i], accent=tint[g];
    if (type==EMPTY && !picker_remove(u)) return;
    int x=22+i%4*248,y=100+i%PICK_PAGE/4*250;
    rect(r,x,y,236,234,active ? accent : LINE);
    int edge=active ? 4 : 2;
    rect(r,x+edge,y+edge,236-2*edge,234-2*edge,active ? 0x263951 : PANEL);
    text(r,x+13,y+15,2,accent,"%s",group[g]);
    miniature(u,r,type,x+118,y+110,active ? SDL_GetTicks()*0.001 : 0,active);
    const char *name=type==EMPTY ? "REMOVE TRACK" : type==DOUBLE_PENDULUM ? "DOUBLE PENDULUM" :
        type==BOUNCING_BALL ? "BOUNCING BALL" : type==LOGISTIC ? "LOGISTIC MAP" :
        type==AUTOMATON ? "1D AUTOMATON" : type==SPRING_CHAIN ? "SPRING CHAIN" :
        type==MAGNET_PENDULUM ? "MAGNET PENDULUM" : type==PREDATOR_PREY ? "PREDATOR-PREY" :
        type==MARKOV ? "MARKOV LEARNER" : sources[type];
    int scale=strlen(name)>12 ? 2 : 3;
    if (active) rect(r,x+4,y+189,228,41,accent);
    text(r,x+118-(3*strlen(name)-1)*scale,y+209-7*scale/2,scale,active ? BG : type==EMPTY ? accent : TEXT,"%s",name);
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
static const int scale_tint[]={MINT,0x91bcff,0xff99c7,GOLD,0xc5a4ff,0x72dbed};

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
                rect(r,x,y+20,w,46,active ? tint : PANEL);
                if (!active) rect(r,x,y+20,3,46,tint);
                text(r,x+w/2-9*(int)strlen(name)+1,y+33,3,active ? BG : TEXT,"%s",name);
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
static SDL_Texture *picker_grid[PICK_PAGES], *scale_grid;
static SDL_Renderer *picker_owner;

void ui_prepare_picker(SDL_Renderer *r) {
    UI demo={.picker=SOURCE_PICKER};
    demo.song.source[0]=default_source;
    demo.song.source[0].param[N_BALLS]=5;
    demo.song.enabled=3;
    for (int i=0; i<STEPS; i++) {
        for (int k=0; k<VOICES; k++) demo.song.phrase[0][i][k]=empty_step;
        if (i%3) demo.song.phrase[0][i][0]=(Step){{60,0,40+i*4}};
    }
    SDL_Surface *surface=SDL_CreateRGBSurfaceWithFormat(0,1024,768,32,SDL_PIXELFORMAT_ARGB8888);
    if (!surface) return;
    SDL_Renderer *canvas=SDL_CreateSoftwareRenderer(surface);
    if (canvas) {
        SDL_SetSurfaceBlendMode(surface,SDL_BLENDMODE_NONE);
        for (int page=0; page<PICK_PAGES; page++) {
            pick_background(&demo,canvas,page*PICK_PAGE);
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
        picker_owner=r;
    }
    SDL_FreeSurface(surface);
}

static const char *const tuning_info[]={
        "12 EQUAL STEPS / STANDARD","5-LIMIT / PURE MAJOR TRIAD","5-LIMIT / 16/9 SEVENTH",
        "CHAIN OF PURE FIFTHS","NARROW FIFTHS / PURE THIRDS",
        "7 STEPS / NEUTRAL THIRD","7 STEPS / NEUTRAL SECOND","7 STEPS / RAST ABOVE FOURTH",
        "5 STEPS / GAMELAN RATIOS","7 STEPS / GAMELAN RATIOS","19 EQUAL STEPS PER OCTAVE",
        "24 STEPS / QUARTER TONES","13 EQUAL STEPS TO 3/1","SAVED IN SONG"
    };

static void tuning_picker(const UI *u, SDL_Renderer *r) {
    const TuningList *list=&u->tunings;
    int first=first_file(list), count=first+list->files;
    int top=u->pick-4;
    if (top>count-9) top=count-9;
    if (top<0) top=0;
    color(r,BG);
    SDL_RenderClear(r);
    text(r,32,25,5,TEXT,"TUNING");
    text(r,263,34,3,MUTED,"%s",list->scene ? "SCENE" : "SONG");
    text(r,44,97,4,GOLD,"A4   %d HZ",list->hz);
    text(r,420,104,2,MUTED,"L/R   415 BAROQUE   432   440   442");
    for (int j=0; j<9; j++) {
        int i=top+j, y=156+49*j;
        bool focus=i==u->pick;
        rect(r,42,y,940,43,focus ? MINT : PANEL);
        int ink=focus ? BG : TEXT;
        text(r,60,y+12,3,ink,"%s",i<first ? tuning_name[i] : "SCALA FILE");
        text(r,333,y+12,3,focus ? BG : MUTED,"%.29s",i<first ? tuning_info[i] : list->file[i-first]);
        if (i==list->current.id) text(r,896,y+12,3,focus ? BG : GOLD,"NOW");
    }
    if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) text(r,46,624,3,GOLD,"%.40s",u->message);
    else text(r,46,624,3,MUTED,"%s",u->pick>=first ? "A IMPORTS FROM SONGS / SAVED WITH SONG" :
              (u->pick==SCALA ? degree_mode(&list->current) : u->pick>=RAST) ? "TABLE DEGREES REPLACE THE SCALE" : "USES THE SELECTED SONG SCALE");
    text(r,855,625,3,TEXT,"%2d/%d",u->pick+1,count);
}

static void scale_picker(const UI *u, SDL_Renderer *r) {
    rect(r,0,0,1024,SCALE_TOP,BG);
    rect(r,0,SCALE_TOP+GRID_HEIGHT,1024,678-SCALE_TOP-GRID_HEIGHT,BG);
    SDL_Rect area={0,SCALE_TOP,1024,GRID_HEIGHT};
    bool cached=picker_owner==r && scale_grid && !SDL_RenderCopy(r,scale_grid,NULL,&area);
    if (!cached) rect(r,0,SCALE_TOP,1024,GRID_HEIGHT,BG);
    scale_tiles(r,SCALE_TOP,u,cached);
    text(r,25,25,5,TEXT,"SCALE");
    text(r,205,36,2,MUTED,"%s",scale_scene(u) ? "SCENE" : u->simple ? "SIMPLE" : "ADVANCED");
    const Tuning *a=scale_scene(u) ? &scale_scene(u)->tuning : &u->song.tuning;
    text(r,330,36,2,GOLD,"%s  %d HZ",tuning_name[a->id],a->hz);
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
    if (page==SOURCES/PICK_PAGE && u->pick!=SOURCES) pick_tile(u,r,SOURCES,false);
    pick_tile(u,r,u->pick,true);
    int current=u->song.source[u->track].param[SOURCE_TYPE];
    for (int i=first; i<first+PICK_PAGE && i<SOURCES; i++) if (pick_order[i]==current) {
        int x=22+i%4*248,y=100+i%PICK_PAGE/4*250;
        rect(r,x+177,y+10,49,24,TEXT);
        text(r,x+185,y+15,2,BG,"NOW");
    }
    text(r,25,19,5,TEXT,"T%d SOURCE",u->track+1);
    text(r,25,68,2,MINT,"%d/%d   %s",page+1,picker_pages(u),page_groups[page]);
    const char *label=description[u->pick];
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
    if (u->keys || u->menu) return;
    bool steer=stick_steer(u,t);
    StickMap m=stick_map(u,t,steer,false);
    rect(r,x,y,12*strlen(m.mode)+10,22,steer ? GOLD : 0x8cbaff);
    text(r,x+6,y+4,2,BG,"%s",m.mode);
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
        rect(r,x,y,236,258,selected ? 0xbfc5cf : 0x414650);
        rect(r,x+4,y+4,228,250,selected ? 0x2d313a : 0x20242b);
        text(r,x+12,y+20,3,0xabb0ba,"T%d %s",t+1,sources[type]);
        const char *label=sound_label(u,&u->song.instrument[simple_patch(&u->song,t)]);
        text(r,x+16,y+61,strlen(label)>11 ? 2 : 3,0x939aa6,"%s",label);
        text(r,x+60,y+142,4,0xbfc5cf,"MUTED");
        stick_badge(u,r,t,x+150,y+219);
        return;
    }
    if (type==PHRASE_SOURCE && !arpeg_enabled(&u->song,t) && !u->song.harmony[t].role && !track_has_notes(&u->song,t)) {
        // Idle: no animation, no meter, nothing that changes from frame to frame.
        rect(r,x,y,236,258,selected ? accent : LINE);
        rect(r,x+4,y+4,228,250,selected ? 0x1a2740 : BG);
        rect(r,x+13,y+13,45,35,LINE);
        text(r,x+19,y+20,3,MUTED,"T%d",t+1);
        text(r,x+65,y+20,3,MUTED,"EMPTY");
        if (!pad_display(u,t) && !(t==u->track && u->sticks.combo)) {
            text(r,x+16,y+110,2,MUTED,"X  CHOOSE SOURCE");
            text(r,x+16,y+140,2,MUTED,"OR RECORD NOTES");
        }
        text(r,x+16,y+222,3,MUTED,"IDLE");
        stick_badge(u,r,t,x+150,y+219);
        return;
    }
    rect(r,x,y,236,258,selected ? accent : LINE);
    rect(r,x+4,y+4,228,250,selected ? 0x203149 : PANEL);
    rect(r,x+13,y+13,45,35,accent);
    text(r,x+19,y+20,3,BG,"T%d",t+1);
    text(r,x+65,y+20,3,accent,"%s",sources[type]);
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
    const char *state=live.solo&bit ? "SOLO" : arpeg_enabled(&u->song,t) ? "ARPEG" : role ? role_name[role] : type==MARKOV ? markov_status(p) : "ON";
    text(r,x+16,y+222,strlen(state)>4 ? 2 : 3,TEXT,"%s",state);
    int badge=strlen(state)>2 ? 96 : 56;
    stick_badge(u,r,t,x+badge,y+219);
    int start=u->keys || u->menu ? 96 : badge+(stick_steer(u,t) ? 76 : 40);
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
    text(r,23,y+(h-7*left)/2,left,focus ? BG : TEXT,"%s",name);
    text(r,618-6*right*m,y+(h-7*right)/2,right,focus ? BG : MINT,"%s",value);
}

static void simple_row(SDL_Renderer *r, bool small, int row, int y, bool focus, const char *name, const char *value) {
    if (small) {
        compact_row(r,82+row*34,32,4,focus,name,value);
        return;
    }
    rect(r,26,y,972,49,focus ? MINT : PANEL);
    text(r,54,y+13,4,focus ? BG : TEXT,"%s",name);
    if (focus && (!strcmp(name,"MIDI OUT") || !strcmp(name,"ARRANGE") || !strcmp(name,"RHYTHM") ||
                  !strcmp(name,"CHORDS") || !strcmp(name,"SAMPLE") || !strcmp(name,"SAVE AS MY SOUND"))) text(r,947,y+13,4,BG,">");
    else if (focus) {
        text(r,561,y+13,4,BG,"<");
        text(r,947,y+13,4,BG,">");
    }
    int scale=strlen(value)>13 ? 3 : 4;
    text(r,778-3*scale*(int)strlen(value),y+13,scale,focus ? BG : MINT,"%s",value);
}

static void simple_header(const UI *u, SDL_Renderer *r) {
    int page=u->input_page ? SAMPLE_PAGE : u->page;
    text(r,28,32,3,TEXT,"TUMBLEFLY");
    const int positions[]={214,308,420,514};
    for (int i=0; i<SIMPLE_PAGES; i++) {
        int x=positions[i];
        text(r,x,32,3,i==page ? MINT : MUTED,"%s",simple_tabs[i]);
        if (i==page) rect(r,x,64,18*strlen(simple_tabs[i]),4,MINT);
    }
    dot(r,641,42,8,u->playing ? MINT : MUTED);
    char readout[32]="";
    if (page==HOME && !u->keys && !u->menu && !u->add_tile) {
        stick_readout(u,readout);
        StickMap m=stick_map(u,u->track,stick_steer(u,u->track),false);
        text(r,661,62,2,MINT,"T%d %s  %s",u->track+1,m.mode,u->writing ? "REC MOVES" : "MENU+X");
    }
    if (*readout) {
        text(r,661,30,2,GOLD,"%s",readout);
    } else if (page==HOME && u->song.progression.count) {
        int i=u->playing && (unsigned)u->live.chord<(unsigned)u->song.progression.count ? u->live.chord : 0;
        char name[32];
        chord_label(name,u->song.root,u->song.progression.chord[i],false);
        text(r,661,32,3,GOLD,"%s",name);
        text(r,798,36,2,TEXT,"%d BPM",u->playing && (u->live.position>>16) ? (int)(u->live.position>>16) : u->song.bpm);
    } else text(r,660,32,3,TEXT,"%s %d BPM",u->playing ? "PLAY" : "STOP",u->song.bpm);
}

static void simple_page(const UI *u, SDL_Renderer *r) {
    const Song *s=&u->song;
    const int *p=s->source[u->track].param;
    int type=p[SOURCE_TYPE];
    bool small=small_ui(u);
    if (!small) simple_header(u,r);
    char buf[32];
    if (u->page==HOME) {
        int tiles[TRACKS], n=simple_tiles(s,tiles);
        for (int i=0; i<n; i++) {
            tile(u,r,i,tiles[i]);
            tile_pads(u,r,tiles[i],34+248*(i%4),183+274*(i/4),54);
        }
    } else if (u->page==SOUND) {
        const char *label[]={"CATEGORY","PRESET","VOLUME","TONE","SPACE","ECHO","BALLS","SPIN","GRAVITY",
                             "CHAOS","SPEED","DENSITY","PLANETS","RATIO SET","SPREAD",
                             "COUNT","COUPLING","SPREAD","RULE","DENSITY","GENERATION",
                             "COUNT","CYCLE","SPREAD","START DEGREES","ARM RATIO","NOTES / SEC",
                             "DROPS / SEC","RIPPLE SPEED","STONES","BOIDS","COHESION","SPEED",
                             "EDIT RING","HITS","PROBABILITY",
                             [EXTRA+3*(BOUNCING_BALL-1)]="BALLS","RESTITUTION","DROP HEIGHT",
                             "R","RATE","OCTAVES","RULE","RATE","MAX NOTES",
                             "MASSES","TENSION","PLUCK RATE","MAGNETS","STRENGTH","FRICTION",
                             "GRID","DROP RATE","MAX NOTES","BIRTH RATE","CYCLE","PREY BALANCE",
                             "MODE","TEMPERATURE","DENSITY"};
        const Instrument *a=&s->instrument[simple_patch(s,u->track)];
        if (small) {
            text(r,16,51,3,accents[u->track],"T%d / %s",u->track+1,sources[type]);
            text(r,620-18*(int)strlen(type_name[a->param[TYPE]]),51,3,MUTED,"%s",type_name[a->param[TYPE]]);
        } else {
            text(r,36,103,4,accents[u->track],"TRACK %d   /   %s",u->track+1,sources[type]);
            text(r,968-18*(int)strlen(type_name[a->param[TYPE]]),109,3,MUTED,"%s",type_name[a->param[TYPE]]);
        }
        if (type==LOOP) {
            char label[64];
            tempo_label(u,a->param[SLOT],label);
            rect(r,small ? 191 : 470,small ? 48 : 100,small ? 445 : 544,small ? 29 : 36,BG);
            text(r,small ? 198 : 490,small ? 55 : 110,2,GOLD,"%s",label);
        }
        int base=sound_controls(type), rows=sound_rows(type);
        int top=type==LOOP && u->sound_row>=9 ? u->sound_row-8 : u->sound_row>=9 ? rows-9 : 0;
        // The three actions share the last stop of the two-page scrollbar.
        int stops=rows-2*(type!=LOOP), pos=top && type!=LOOP ? stops-9 : top;
        if (small) rect(r,632,82+pos*304/stops,4,9*304/stops,MINT);
        else rect(r,1007,155+pos*496/stops,5,9*496/stops,MINT);
        for (int i=top; i<top+9; i++) {
            if (i==rows-1) {
                simple_row(r,small,i-top,155+(i-top)*56,u->sound_row==i,"RHYTHM",speed_names[s->feel[u->track].speed]);
                continue;
            }
            if (i==save_sound_row(type)) {
                simple_row(r,small,i-top,155+(i-top)*56,u->sound_row==i,"SAVE AS MY SOUND","A");
                continue;
            }
            if (type==LOOP && (i<=PRESET || i>=EXTRA)) {
                int field=L_LENGTH+i-EXTRA;
                if (i==CATEGORY) snprintf(buf,sizeof buf,"%s",uses_sample(a->param[TYPE]) ?
                    u->sampler.entry[a->param[SLOT]].name : "PICK");
                else if (i==PRESET) note_name(buf,sizeof buf,a->param[ROOT_NOTE]);
                else loop_value(u,field,p[field],buf);
                simple_row(r,small,i-top,155+(i-top)*56,u->sound_row==i,i==CATEGORY ? "SAMPLE" : i==PRESET ? "ROOT NOTE" : loop_label[i-EXTRA],buf);
                continue;
            }
            if (arpeg_row(type,i,true)) {
                simple_row(r,small,i-top,155+(i-top)*56,u->sound_row==i,"ARPEGGIATOR",arpeg_modes[s->arpeg[u->track].mode]);
                continue;
            }
            if (i>=base) {
                harmony_value(u,i-base,buf);
                simple_row(r,small,i-top,155+(i-top)*56,u->sound_row==i,harmony_label[i-base],buf);
                continue;
            }
            if (i==CATEGORY) snprintf(buf,sizeof buf,"%s",category_name[my_sound_index(u,a)!=EMPTY ? MY_SOUNDS : preset_category(a)]);
            else if (i==PRESET) snprintf(buf,sizeof buf,"%s",sound_label(u,a));
            else if (i==TONE_ROW && (a->param[FILTER_TYPE] || u->sound_row==i))
                snprintf(buf,sizeof buf,"%s %d HZ",filter_name[a->param[FILTER_TYPE]],a->param[CUTOFF]);
            else if (i==TONE_ROW) snprintf(buf,sizeof buf,"%d HZ",a->param[CUTOFF]);
            else if (i<EXTRA) snprintf(buf,sizeof buf,"%d%%",i==LEVEL_ROW ? s->volume[u->track] :
                                      s->send[u->track][i==SPACE]);
            else {
                int field=sound_field(type,i);
                if (field>=R_STEPS && field<L_LENGTH) field+=ring_offset(p);
                if (ring_field(field)==R_HITS)
                    snprintf(buf,sizeof buf,"%d IN %d",p[field],p[R_STEPS+ring_offset(p)]);
                else source_value(buf,sizeof buf,field,p[field]);
            }
            simple_row(r,small,i-top,155+(i-top)*56,u->sound_row==i,label[i+(i>=EXTRA ? 3*(type-1) : 0)],buf);
        }
    } else {
        const char *label[]={"TEMPO","KEY","SCALE","CHORDS","CHOOSE SONG","SAVE SONG",s->arrangement.length ? "EXPORT SONG" : "EXPORT TIME","PUMP","COMPRESSOR","ARRANGE","RHYTHM","MIDI OUT"};
        const char *units[]={"SECONDS","HUNDREDTHS","MINUTES"};
        if (small) text(r,16,51,3,MINT,"SONG SETTINGS");
        else text(r,36,103,4,MINT,"SONG SETTINGS");
        bool exporting=u->song_row==TARGET_TIME || u->job.pending;
        int top=u->song_row>9 ? u->song_row-9 : 0;
        for (int i=top, line=0; i<SONG_ROWS && line<10; i++) {
            // Keep the original export summary and leave its bottom line free.
            if (exporting && (i==PUMP_ROW || i==COMP_ROW || i==MIDI_OUT_ROW)) continue;
            int v=s->output[CENTISECONDS];
            switch (i) {
            case PUMP_ROW:
                snprintf(buf,sizeof buf,"%s %s %d%%",s->fx[PUMP_ON] ? "ON" : "OFF",
                         s->fx[PUMP_KEY] ? key_name[s->fx[PUMP_KEY]] : "--",s->fx[PUMP_DEPTH]);
                break;
            case COMP_ROW: strcpy(buf,comp_name[compressor_preset(s)]); break;
            case MIDI_OUT_ROW: snprintf(buf,sizeof buf,"TRACK %d",u->track+1); break;
            case TEMPO_ROW: snprintf(buf,sizeof buf,"%d BPM",s->bpm); break;
            case KEY_ROW: note_name(buf,sizeof buf,s->root); break;
            case SCALE_ROW: snprintf(buf,sizeof buf,"%s",degree_mode(&s->tuning) ? tuning_name[s->tuning.id] : scale_info[s->scale].name); break;
            case ARRANGE_ROW: {
                const Arrangement *a=&s->arrangement;
                if (!a->length) snprintf(buf,sizeof buf,"%s",u->song_row==i ? "OFF" : "0 SCENES");
                else snprintf(buf,sizeof buf,"%d SCENE%s / %s",a->count,a->count==1 ? "" : "S",a->loop ? "LOOP" : "STOP");
                break;
            }
            case RHYTHM_ROW: snprintf(buf,sizeof buf,"%s   %d%%",meters[s->rhythm.meter].name,s->rhythm.swing); break;
            case CHORDS_ROW: harmony_value(u,HARMONY_ROWS,buf); break;
            case CHOOSE:
                if (!u->choice || u->choice>=DIALOGUE_FILE) snprintf(buf,sizeof buf,"%s",file_label(u->choice,NULL,0));
                else snprintf(buf,sizeof buf,"SLOT %02d",u->choice);
                break;
            case SAVE_ROW: snprintf(buf,sizeof buf,"SLOT %02d",u->save_slot); break;
            case TARGET_TIME:
                if (s->arrangement.length) snprintf(buf,sizeof buf,"WHOLE SONG");
                else snprintf(buf,sizeof buf,"%d:%02d.%02d",v/6000,v/100%60,v%100);
                break;
            }
            if (small && line==9) compact_row(r,388,29,3,u->song_row==i,label[i],buf);
            else simple_row(r,small,line,149+50*line,u->song_row==i,label[i],buf);
            line++;
        }
        if (small) {
            if (u->job.pending) text(r,16,395,2,GOLD,"EXPORTING  %d%%",atomic_load(&u->job.progress));
            else if (u->song_row==TARGET_TIME) {
                if (s->arrangement.length) text(r,16,395,2,GOLD,"EXPORT ORDER AND %d SECOND TAIL",TAIL_SECONDS);
                else text(r,16,395,2,GOLD,"CHANGE %s / FIT TO LENGTH AND FADE",units[u->time_unit]);
            }
        } else if (u->job.pending) {
            int n=atomic_load(&u->job.progress);
            text(r,46,608,4,GOLD,"EXPORTING  %d%%",n);
            rect(r,46,648,930,16,LINE);
            if (n>0) rect(r,46,648,n*930/100,16,MINT);
        } else if (u->song_row==TARGET_TIME && s->arrangement.length) {
            text(r,46,622,3,GOLD,"START EXPORTS THE ORDER AND A %d SECOND TAIL",TAIL_SECONDS);
        } else if (u->song_row==TARGET_TIME) {
            text(r,46,610,3,GOLD,"CHANGE %s",units[u->time_unit]);
            text(r,46,641,3,TEXT,"FIT THE MUSIC TO THIS LENGTH AND FADE OUT");
        }
    }
}
static const char *const grids[]={"OFF","1/16","1/8"};

static void small_record(const UI *u, SDL_Renderer *r, bool armed, int mode);

// Compare full SDL names before shortening them for the handheld.
bool input_label(const UI *u, char label[52]) {
    const char *saved=u->prefs.device;
    const char *active=u->sampler.builtin ? "BUILT-IN MIC" : u->sampler.name;
    bool fallback=*saved && strcmp(saved,u->sampler.name);
    if (fallback) snprintf(label,52,"%.13s - NOT CONNECTED, USING %.13s",
        capture_builtin(saved) ? "BUILT-IN MIC" : saved,active);
    else snprintf(label,52,"%s  %.30s",*saved ? "REMEMBERED" : "USING",active);
    return fallback;
}

static void record_panel(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const Capture *c=&u->queue->input;
    const Preferences *p=&u->prefs;
    bool tape=a->resample, armed=tape ? u->capture!=NULL : atomic_load(&c->state)!=CAP_IDLE;
    int red=0xff6372, mode=tape ? INPUT_STEREO : capture_mode(c);
    bool mono=mode!=INPUT_STEREO;
    int tint=armed ? red : a->row==RECORD_KEY ? MINT : PANEL;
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
    const char *label[]={"","SOURCE","MONITOR","MONITOR GAIN","CHANNEL MODE","INPUT GAIN","AUTO LEVEL",
                         "DUCK SONG ON MIC","START MODE","START LEVEL","COUNT IN","MAX LENGTH","MIDI CHANNEL","NOTE GRID","NOTE TAKE","AUTO-SAMPLE"};
    bool show_input=a->device && !tape;
    if (show_input) {
        char status[52];
        bool fallback=input_label(u,status);
        text(r,small ? 16 : 32,small ? 149 : 278,small ? 2 : 3,fallback ? GOLD : MINT,"%s",status);
    }
    int first=a->row<=8 ? 1 : INPUT_ROWS-8;
    for (int k=0; k<8; k++) {
        int i=k+first;
        if (tape && i>2) break;
        char v[48];
        switch (i) {
        case DEVICE:
            if (tape) strcpy(v,"RESAMPLE TUMBLEFLY");
            else if (!a->device && (small || a->devices)) strcpy(v,"NO INPUT");
            else if (a->devices>0) snprintf(v,sizeof v,"%d/%d %.22s",a->index+1,a->devices,a->builtin ? "BUILT-IN MIC" : a->name);
            else strcpy(v,"A TO SCAN");
            break;
        case MONITOR:
            if (tape) snprintf(v,sizeof v,"%d BARS",u->bars);
            else strcpy(v,a->monitor ? "ON" : "OFF");
            break;
        case MON_GAIN: snprintf(v,sizeof v,"%d%%",p->gain); break;
        case CHANNEL_MODE: strcpy(v,modes[p->mode]); break;
        case INPUT_GAIN: snprintf(v,sizeof v,"%+d DB",p->db); break;
        case AUTO_LEVEL: strcpy(v,a->leveling ? "LISTENING" : "A   /   3 S"); break;
        case MIC_DUCK: strcpy(v,p->duck ? "ON   /   -12 DB" : "OFF"); break;
        case START_MODE: strcpy(v,p->beats ? p->threshold ? "COUNT + SOUND" : "COUNT IN" :
                               p->threshold ? "ON SOUND" : "IMMEDIATE"); break;
        case START_LEVEL: snprintf(v,sizeof v,"%d%%",p->threshold); break;
        case COUNT_IN: snprintf(v,sizeof v,"%d %s",p->beats,meters[u->song.rhythm.meter].unit==2 ?
                                "EIGHTHS" : "QUARTERS"); break;
        case LIMIT: snprintf(v,sizeof v,"%d S",p->seconds); break;
        case CHANNEL: if (p->channel) snprintf(v,sizeof v,"%d",p->channel); else strcpy(v,"OMNI"); break;
        case QUANTISE: strcpy(v,grids[p->grid]); break;
        case AUTO_SAMPLE_ROW: strcpy(v,"A   /   MIDI + AUDIO"); break;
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
        text(r,969-18*(int)strlen(v),y+9,3,sel ? BG : MINT,"%s",v);
    }
    if (small) {
        if (!tape) rect(r,632,(show_input ? 169 : 148)+(first-1)*17,4,136,MUTED);
        else text(r,18,261,3,MUTED,"STEREO MASTER / 48 KHZ");
        return;
    }
    if (!tape) rect(r,1001,show_input ? 308+(first-1)*21 : 279+(first-1)*23,5,show_input ? 168 : 185,MUTED);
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
    text(r,433,158,2,GOLD,"%s",label);
    int first=pos>4 ? pos-4 : 0;
    for (int k=first; k<a->total && k<first+5; k++) {
        int id=a->order[k], y=198+70*(k-first);
        const Entry *e=&a->entry[id];
        const Sample *s=&u->bank->slot[id];
        bool sel=id==a->slot;
        int ink=sel ? BG : TEXT;
        rect(r,28,y,968,64,sel ? MINT : PANEL);
        text(r,44,y+11,3,ink,"%s%s",id>=SAMPLES ? "CC0 " : id<2 ? "" : "REC ",e->name);
        text(r,44,y+41,2,sel ? BG : id<2 ? GOLD : MUTED,"%02X   %s",id,id>=SAMPLES ? "PACK / READ ONLY" : id<2 ? "FACTORY / READ ONLY" : "USER");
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
        text(r,32,586,3,GOLD,"%s",a->total ? "A  USE ON THIS TRACK" : "RECORD A SAMPLE ON THE SAMPLE PAGE");
        if (atomic_load(&u->queue->listening)) text(r,635,586,3,MINT,"PLAYING");
        return;
    }
    const char *actions[]={"PLAY","RENAME","DUPLICATE","DELETE"};
    for (int i=0; i<LIB_ACTIONS; i++) {
        int x=28+244*i;
        bool focus=i==a->action;
        rect(r,x,566,236,56,focus ? GOLD : LINE);
        text(r,x+118-9*strlen(actions[i]),584,3,focus ? BG : TEXT,"%s",actions[i]);
    }
    if (atomic_load(&u->queue->listening)) text(r,34,644,3,MINT,"PLAYING   /   B TO STOP");
}

static void loop_options(const UI *u, SDL_Renderer *r) {
    color(r,BG);
    SDL_RenderClear(r);
    bool length=u->picker==LENGTH_PICKER;
    text(r,25,25,5,TEXT,"T%d LOOP / %s",u->track+1,length ? "LENGTH" : u->picker==SAMPLE_PICKER ? "SAMPLE" : "START");
    if (u->picker==SAMPLE_PICKER) { library_panel(u,r); return; }
    const int *p=u->song.source[u->track].param;
    const Instrument *a=&u->song.instrument[p[PATCH_ID]];
    int n=length ? 8 : a->slices.count+1;
    int top=u->pick>7 ? u->pick-7 : 0;
    for (int i=top; i<n && i<top+8; i++) {
        char buf[32];
        if (length) loop_value(u,L_LENGTH,(i+7)%8,buf);
        else if (!i) strcpy(buf,"FROM START");
        else snprintf(buf,sizeof buf,"SLICE %d   /   FRAME %d",i,a->slices.frame[i-1]);
        int y=110+(i-top)*62;
        bool sel=i==u->pick;
        rect(r,72,y,880,54,sel ? MINT : PANEL);
        text(r,108,y+14,4,sel ? BG : TEXT,"%s",buf);
        if ((length ? (p[L_LENGTH]+1)%8 : -p[L_START])==i) text(r,853,y+18,3,sel ? BG : GOLD,"NOW");
    }
    text(r,72,635,2,MUTED,"%s",length ? "DETECT USES FILE TEMPO. AUTO USES SONG TEMPO." :
         "FOR A PERCENTAGE USE LEFT / RIGHT ON THE START ROW");
}

static void normal_name(const Sampler *a, SDL_Renderer *r, const char *title) {
    text(r,48,171,4,TEXT,"%s",title);
    text(r,788,181,3,MUTED,"%d / %d",(int)strlen(a->draft),NAME_LEN);
    rect(r,48,225,928,76,PANEL);
    text(r,70,246,5,MINT,"%s",a->draft);
    rect(r,70+30*strlen(a->draft),285,25,4,GOLD);
    for (int i=0; i<40; i++) {
        int x=48+94*(i%10), y=333+74*(i/10);
        bool sel=a->key==i;
        rect(r,x,y,82,62,sel ? MINT : LINE);
        int ink=sel ? BG : i>=36 ? GOLD : TEXT;
        if (i==36 || i>=38) text(r,x+41-(i==36 ? 30 : i==38 ? 18 : 12),y+24,2,ink,"%s",
                                  i==36 ? "SPACE" : i==38 ? "DEL" : "OK");
        else text(r,x+30,y+17,4,ink,"%c",keyboard[i]);
    }
}

static void sample_dialog(const Sampler *a, SDL_Renderer *r) {
    if (a->dialog==DELETE_SAMPLE) {
        rect(r,58,206,908,334,0xff6372);
        rect(r,62,210,900,326,PANEL);
        text(r,100,260,5,TEXT,"DELETE REC %s?",a->entry[a->slot].name);
        text(r,100,353,3,GOLD,"THIS REMOVES THE WAV FROM THE BANK.");
        text(r,100,406,3,TEXT,"OTHER SAVED SONGS MAY USE THIS FILE.");
        text(r,100,475,3,MUTED,"B TO KEEP IT");
        return;
    }
    normal_name(a,r,"RENAME");
}

static void waveform(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const Sample *s=&u->bank->slot[a->slot];
    const SampleView *v=&a->view;
    int span=v->last-v->first;
    text(r,32,150,3,TEXT,"%s%s",a->slot<2 ? "" : "REC ",a->entry[a->slot].name);
    text(r,397,150,3,MUTED,"%.3F S",s->frames/(double)s->rate);
    text(r,752,150,3,GOLD,"%d SLICES",v->count);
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
        } else rect(r,x,191,2,118,GOLD);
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
        default: strcpy(v,a->undo==EMPTY ? "-" : "Y");
        }
        bool sel=a->edit_row==i;
        if (small_ui(u)) {
            int first=a->edit_row<7 ? 0 : 7;
            if (i>=first && i<first+7) compact_row(r,190+(i-first)*32,30,3,sel,names[i],v);
            continue;
        }
        rect(r,x,y,478,38,sel ? MINT : PANEL);
        text(r,x+16,y+9,3,sel ? BG : TEXT,"%s",names[i]);
        text(r,x+460-18*strlen(v),y+9,3,sel ? BG : i>=SLICE_MODE ? GOLD : MINT,"%s",v);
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
        rect(r,x,337,188,54,sel ? a->use_row==USE_TYPE ? MINT : GOLD : LINE);
        text(r,x+94-9*strlen(modes[i]),354,3,sel ? BG : TEXT,"%s",modes[i]);
    }
    text(r,34,413,3,MUTED,"%s",help[a->mode]);
    bool track=a->use_row==USE_TRACK;
    rect(r,28,462,968,68,track ? MINT : PANEL);
    text(r,52,482,4,track ? BG : TEXT,"USE ON TRACK %d",u->track+1);
    text(r,638,486,3,track ? BG : GOLD,"%s",sources[u->song.source[u->track].param[SOURCE_TYPE]]);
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
        text(r,x+w/2,y,z,GOLD,"%s  %d/%d",labels[a->row],a->pick+1,a->count);
        int first=a->count<=8 || a->pick<4 ? 0 : a->pick+4>=a->count ? a->count-8 : a->pick-3;
        for (int i=first; i<a->count && i<first+8; i++) {
            int top=y+(1+i-first)*dy;
            char value[64];
            if (a->row<=AS_INPUT) snprintf(value,sizeof value,"%.46s",a->list[i]);
            else if (a->row==AS_CHANNEL) snprintf(value,sizeof value,"CHANNEL %d",i+1);
            else {
                char note[12];
                note_name(note,sizeof note,i);
                snprintf(value,sizeof value,"%s    MIDI %d",note,i);
            }
            rect(r,x,top,w,dy-2,i==a->pick ? MINT : PANEL);
            text(r,x+5*z,top+4*z,z,i==a->pick ? BG : TEXT,"%s",value);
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
    text(r,x,y,z,auto_bytes(p)>MAP_BYTES-u->bank->bytes ? 0xff6372 : GOLD,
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
        text(r,x,y+6*dy,z,TEXT,"%.18s  /  CH %d",a->port,a->channel);
        text(r,x,y+7*dy,z,MUTED,"%.47s",s->name);
        return;
    }
    int first=a->row<6 ? 0 : 6;
    for (int row=first; row<first+6; row++) {
        char value[64];
        switch (row) {
        case AS_PORT: snprintf(value,sizeof value,"%.32s",*a->port ? a->port : "A TO CHOOSE"); break;
        case AS_INPUT: snprintf(value,sizeof value,"%.34s",s->device ? s->name : "A TO CHOOSE"); break;
        case AS_CHANNEL: snprintf(value,sizeof value,"%d",a->channel); break;
        case AS_LOW: case AS_HIGH: note_name(value,sizeof value,row==AS_LOW ? p->low : p->high); break;
        case AS_STEP: snprintf(value,sizeof value,"%d SEMITONES",p->step); break;
        case AS_LAYERS: strcpy(value,p->layers==1 ? "1   /   90" : p->layers==2 ? "2   /   55 115" : "3   /   40 80 120"); break;
        case AS_HOLD: case AS_TAIL: snprintf(value,sizeof value,"%.1F S",(row==AS_HOLD ? p->hold : p->tail)*.1); break;
        case AS_LOOP: strcpy(value,p->loop ? "ON" : "OFF"); break;
        case AS_NAME: strcpy(value,p->name); break;
        default: strcpy(value,"A TO BEGIN");
        }
        bool sel=row==a->row;
        rect(r,x,y,w,dy-2,sel ? MINT : PANEL);
        text(r,x+4*z,y+4*z,z,sel ? BG : TEXT,"%s",labels[row]);
        text(r,x+w-(4+6*(int)strlen(value))*z,y+4*z,z,sel ? BG : MINT,"%s",value);
        y+=dy;
    }
    text(r,x,y+4*z,z,MUTED,"%d / 2    %s",first ? 2 : 1,first ? "UP FOR DEVICE AND KEYS" : "DOWN FOR LAYERS AND TIME");
}

static void input_page(const UI *u, SDL_Renderer *r) {
    const Sampler *a=&u->sampler;
    const char *panels[]={"RECORD","LIBRARY","EDIT","USE"};
    simple_header(u,r);
    for (int i=0; i<PANELS; i++) {
        int x=28+244*i;
        rect(r,x,82,236,47,i==a->panel ? MINT : LINE);
        text(r,x+118-9*strlen(panels[i]),95,3,i==a->panel ? BG : MUTED,"%s",panels[i]);
    }
    if (a->dialog==AUTO_NAME) normal_name(a,r,"INSTRUMENT NAME");
    else if (a->dialog>=AUTO_SETUP) auto_panel(u,r);
    else if (a->dialog) sample_dialog(a,r);
    else if (a->panel==REC_PANEL) record_panel(u,r);
    else if (a->slot==EMPTY) text(r,65,284,4,MUTED,"EMPTY BANK   /   RECORD A TAKE");
    else if (a->panel==LIB_PANEL) library_panel(u,r);
    else {
        waveform(u,r);
        if (a->panel==EDIT_PANEL) edit_panel(u,r);
        else use_panel(u,r);
    }
    if (a->work.thread) {
        int n=atomic_load(&a->work.progress);
        rect(r,28,630,968,43,BG);
        text(r,32,644,3,GOLD,"WORKING  %d%%",n);
        rect(r,320,647,670,14,LINE);
        if (n>0) rect(r,320,647,670*n/100,14,MINT);
    }
}
static void status_line(const UI *u, SDL_Renderer *r, bool effects) {
    int n=atomic_load(&u->queue->last_note);
    char name[12];
    pitch_name(name,sizeof name,&u->song,n-1);
    text(r,28,642,3,u->midi_name[0] ? MINT : MUTED,"MIDI  %.14s  %s",u->midi_name[0] ? u->midi_name : "OFF",name);
    if (u->keys) {
        int pads=u->song.pad_count[u->track];
        int slices=u->song.instrument[simple_patch(&u->song,u->track)].slices.count;
        if (slices>1) text(r,510,642,3,GOLD,"%d SLICES   BANK %d",slices,1+(u->octave>0));
        else if (pads) text(r,520,642,3,GOLD,"%d PADS   C4 UP",pads);
        else text(r,520,642,3,GOLD,"KEYS  T%d  OCT %+d  %s",u->track+1,u->octave,grids[u->prefs.grid]);
    } else if (!effects) text(r,548,642,3,MUTED,"MENU + START   /   REC");
}

static void indicators(const UI *u, SDL_Renderer *r) {
    const Jam *j=&u->queue->jam;
    if (!u->input_page) {
        int cpu=(int)fminf(u->live.cpu+0.5f,999);
        int tint=cpu>=100 ? 0xff525e : cpu>=75 ? GOLD : MINT;
        text(r,903,24,2,tint,"CPU %3d%%",cpu);
        rect(r,903,49,100,8,LINE);
        rect(r,903,49,cpu>100 ? 100 : cpu,8,tint);
        if (u->p95>0) text(r,903,62,2,MUTED,"P95 %.1fMS",fminf(u->p95,99.9f));
    }
    bool armed=u->notes || (!u->input_page && atomic_load(&u->queue->input.state));
    if (u->picker) {
        if (u->writer) {
            rect(r,417,18,194,43,0xb42740);
            unsigned sec=atomic_load(&j->elapsed)/RATE;
            text(r,432,29,3,TEXT,"REC %02u:%02u",sec/60,sec%60);
        } else if (armed) text(r,438,32,2,GOLD,"SAMPLE ARM");
        return;
    }
    if ((u->writer || armed) && !u->input_page && !u->simple && !u->keys) {
        // The recording banners replace the page tabs as a unit.
        rect(r,12,9,882,68,BG);
        if (!u->writer) text(r,28,28,4,MINT,"%s",tabs[u->screen]);
        else if (!armed) text(r,647,31,3,MINT,"%s",tabs[u->screen]);
    }
    if (u->writer) {
        unsigned seconds=atomic_load(&j->elapsed)/RATE;
        rect(r,15,11,586,63,0xb42740);
        dot(r,44,42,12,TEXT);
        text(r,71,31,3,TEXT,"REC %02u:%02u  %s",seconds/60,seconds%60,j->path+8);
        if (atomic_load(&j->drops)) text(r,505,35,2,TEXT,"D%u",atomic_load(&j->drops));
    }
    if (armed) {
        int x=u->input_page ? 731 : 618;
        rect(r,x-8,9,284,68,BG);
        rect(r,x,15,267,53,0xb42740);
        if (u->notes) text(r,x+22,31,3,TEXT,"NOTES REC T%d",u->armed_track+1);
        else text(r,x+22,31,3,TEXT,"%s",u->sampler.leveling ? "AUTO LEVEL" : "SAMPLE ARM");
    }
}

static void small_overlay(const UI *u, SDL_Renderer *r, const char **items);

static const char *menu_label(const UI *u, int i, const char **items, char buf[32]) {
    int pages=menu_pages(u);
    if (i>=pages) return items[i-pages];
    if (u->history.count && i>=pages-2) {
        bool redo=i==pages-1;
        const Edit *e=history_next(&u->history,redo);
        snprintf(buf,32,"%s %s",redo ? "REDO" : "UNDO",e ? e->label : "-");
        return buf;
    }
    return u->simple ? simple_tabs[i] : i==EXPORT ? "SAMPLE" : tabs[i];
}

static void overlay(const UI *u, SDL_Renderer *r) {
    const char *items[]={u->writer ? "STOP REC WAV" : "REC JAM WAV","INPUT",
                         u->keys ? "LEAVE KEYS" : "KEYS",u->notes ? "END NOTES" : "RECORD NOTES",
                         "UNDO NOTE TAKE","LOAD SONG","SAVE SONG","NEW SONG","EXPORT",
                         u->simple ? "MODE: SIMPLE" : "MODE: ADVANCED","BUTTON SETUP","TRANSFER","QUIT"};
    if (small_ui(u)) { small_overlay(u,r,items); return; }
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(r,3,8,17,194);
    SDL_RenderFillRect(r,NULL);
    SDL_SetRenderDrawBlendMode(r,SDL_BLENDMODE_NONE);
    if (u->menu==PAGES) {
        int pages=menu_pages(u), n=pages+MENU_ITEMS;
        rect(r,84,90,856,558,LINE);
        rect(r,87,93,850,552,BG);
        text(r,125,117,4,MINT,"PAGE MENU");
        for (int i=0; i<n; i++) {
            int rows=menu_rows(u);
            int x=120+406*(i/rows), y=182+(rows==12 ? 37 : rows==11 ? 41 : 44)*(i%rows);
            char buf[32];
            const char *name=menu_label(u,i,items,buf);
            if (i==u->item) rect(r,x-8,y-8,390,37,MINT);
            int tint=i<pages ? TEXT : i<pages+LOAD_SONG ? GOLD : MUTED;
            bool compact=strlen(name)>18;
            text(r,x+10,y+4*compact,compact ? 2 : 3,i==u->item ? BG : tint,"%s",name);
            if (i==u->item) text(r,x+350,y,3,BG,">");
        }
    } else if (u->menu==CONFIRM_CLEAR) {
        rect(r,124,218,776,244,GOLD);
        rect(r,128,222,768,236,BG);
        text(r,182,260,5,TEXT,"CLEAR ARRANGEMENT?");
        text(r,182,339,3,GOLD,"REMOVE ALL SCENES AND BLOCKS.");
        text(r,182,390,3,TEXT,"KEEP THIS MIX AS A NORMAL LOOP.");
    } else if (u->menu==CONFIRM_REMOVE) {
        rect(r,124,218,776,244,MINT);
        rect(r,128,222,768,236,BG);
        text(r,182,267,5,TEXT,"REMOVE TRACK %d?",u->track+1);
        text(r,182,365,3,GOLD,"KEEPS NOTES. ADD TRACK BRINGS IT BACK");
    } else {
        bool save=u->menu==SAVE_SLOT || u->menu==CONFIRM_SAVE;
        bool confirm=u->menu>=CONFIRM_NEW;
        char buf[24];
        int file=u->menu==CONFIRM_NEW ? NEW_FILE : save ? u->save_slot : u->choice;
        rect(r,150,200,724,266,MINT);
        rect(r,154,204,716,258,BG);
        text(r,199,238,4,TEXT,"%s",file==NEW_FILE ? "NEW SONG" : save ? "SAVE SONG" : "LOAD SONG");
        if (file>=DIALOGUE_FILE && file<NEW_FILE) snprintf(buf,sizeof buf,"%s",file_label(file,NULL,0));
        else if (file && file!=NEW_FILE) snprintf(buf,sizeof buf,"SLOT %02d",file);
        else snprintf(buf,sizeof buf,"%s",file ? u->simple ? "STARTER SONG" : "BLANK SONG" : "DEMO");
        text(r,199,308,5,MINT,"%s",buf);
        if (confirm) text(r,199,392,3,GOLD,"%s",save ? "WRITE SONG TO THIS SLOT?" : "REPLACE CURRENT SONG AND EDITS?");
    }
}

// Each row is a series of button/action pairs. Keep the two lines visible
// during notifications, including on top of modal screens.
static const char *short_hint(const char *s) {
    static const char *const names[][2]={
        {"LEFT / RIGHT","LFT/RGT"},{"LEFT/RIGHT","LFT/RGT"},{"UP / DOWN","UP/DN"},{"UP/DOWN","UP/DN"},
        {"B / MENU","B"},{"SELECT + LEFT/RIGHT","SELECT+DIR"},{"SELECT + Y","SELECT+Y"},
        {"SELECT + X","SELECT+X"},{"D-PAD","PAD"},{"UP AT TOP","UP"},
        {"A + LEFT / RIGHT","A+DIR"},{"A + LEFT","A+LEFT"},{"A + RIGHT","A+RIGHT"},
        {"PAGES / HOLD QUIT","PAGES"},{"ROW / CHANGE","EDIT"},{"ROW / TRACK","ROW/TRK"},
        {"SHORTCUTS","MORE"},{"HOLD TO QUIT","QUIT"},{"PLAY PAGE","BACK"},{"RELEASE TO EDIT","EDIT"},
        {"EDIT RHYTHM","RHYTHM"},{"PICK SOURCE","SOURCE"},{"LEFT / RIGHT FOR PERFORMANCE","NEXT HELP"},
        {"INSERT","ADD"},{"DELETE","DEL"},{"PLAY TRIM","PLAY"},
        {"STOP / BACK","BACK"},{"RECORD GENERATOR","REC GEN"},{"RECORD FX","REC FX"},
        {"RE-SEED","SEED"},{"PARAMETERS","EDIT"},{"HOLD EDIT","EDIT"},{"PREVIEW","HEAR"}
    };
    for (unsigned i=0; i<SDL_arraysize(names); i++) if (!strcmp(s,names[i][0])) return names[i][1];
    return s;
}

static void hint_line(SDL_Renderer *r, bool small, int line, const char *key, ...) {
    int x=22, y=698+40*line;
    if (small) { x=9; y=429+29*line; }
    va_list args;
    va_start(args,key);
    while (key) {
        const char *label=va_arg(args,const char *);
        if (small) {
            key=short_hint(key);
            label=short_hint(label);
            int width=12*strlen(key)+6;
            // Keep each hint intact on narrow displays.
            if (x+width+4+12*(int)strlen(label)>640) break;
            rect(r,x,y-4,width,22,line ? GOLD : MINT);
            text(r,x+4,y,2,BG,"%s",key);
            text(r,x+width+4,y,2,TEXT,"%s",label);
            x+=width+12*strlen(label)+13;
            key=va_arg(args,const char *);
            continue;
        }
        int width=12*strlen(key)+12;
        rect(r,x,y-6,width,26,line ? GOLD : MINT);
        text(r,x+7,y,2,BG,"%s",key);
        text(r,x+width+9,y,2,TEXT,"%s",label);
        x+=width+12*strlen(label)+32;
        key=va_arg(args,const char *);
    }
    va_end(args);
}

static void hints(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    rect(r,0,small ? 419 : 678,small ? 640 : 1024,small ? 61 : 90,0x080e19);
    rect(r,0,small ? 419 : 678,small ? 640 : 1024,2,LINE);
    const char *start=u->playing ? "STOP" : "PLAY";
    int screen=u->screen;
    const char *move="MOVE", *clear="RESET";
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
    const StickAxis action=stick_map(u,u->track,true,false).axis[1];
    const char *steer=source_type==SANDPILE ? "DROP" : action.name;
    const char *x_action=screen==BUS ? "HOLD FX" : "PREVIEW";
    if (screen==SOURCE || u->simple) {
        if (source_type==DOUBLE_PENDULUM) x_action="KICK";
        if (source_type==RINGS) x_action="PATTERN";
        if (source_type==AUTOMATON) x_action=!u->simple && source_field(u,u->cursor[SOURCE])==CELL_SEED ?
            "KEEP ROW" : "RULE PRESET";
        if (source_type==MARKOV) x_action="CLEAR";
        if (source_type==LOOP) x_action="SAMPLE";
        if (source_type==RAIN) x_action="STONES";
        if (source_type==LIFE) x_action="DRAW";
        if (source_type==FIREFLIES) x_action="SCATTER";
    }
    if (screen==SONG && u->cursor[SONG]==1) x_action="TAP BPM";
    if (screen==SONG || screen==BUS || screen==SOURCE) move="ROW / TRACK";
    if (screen==EXPORT && u->cursor[screen]==CENTISECONDS) move="ROW / MINUTES";
    if (screen==CHAIN || (screen==SONG && u->cursor[screen]>=3)) clear="UNLINK";
    if (screen==PHRASE && u->column==NOTE) clear=selected_step(u)->field[NOTE]==EMPTY ? "ADD OFF" : "CLEAR";
    if (u->lead) {
        hint_line(r,small,0,"B / START","CANCEL COUNT-IN",NULL);
        hint_line(r,small,1,"BEAT 1",u->lead==LEAD_PLAY ? "PLAYBACK STARTS" : "RECORDING STARTS",NULL);
    } else if (atomic_load(&u->queue->fill)) {
        hint_line(r,small,0,"MENU + A","RELEASE TO END FILL",NULL);
    } else if (u->held[MENU] && !u->consumed[MENU] && !u->job.pending) {
        hint_line(r,small,0,"LEFT","UNDO","RIGHT","REDO","UP","CLICK","DOWN","TAP BPM",NULL);
        if (stick_home(u) && !u->add_tile)
            hint_line(r,small,1,"A","HOLD FILL","L/R","XY","X","MODE","Y","MOVES",NULL);
        else if (u->picker || u->menu || u->sampler.dialog)
            hint_line(r,small,1,"MENU","RELEASE TO GO BACK",NULL);
        else hint_line(r,small,1,"A","HOLD FILL","HOLD MENU","QUIT","START","REC WAV",NULL);
    } else if (u->picker==STEP_EDITOR) {
        hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","EDIT","L/R","STEP","B","BACK",NULL);
        hint_line(r,small,1,"A",u->pick==STEP_CONDITION ? "LIST" : "CHANGE","X","RESET","Y","HELP","START",start,"MENU+A","FILL",NULL);
    } else if (u->picker==CONDITION_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","APPLY","B","CANCEL","START",start,NULL);
    } else if (u->picker==STEP_HELP) {
        hint_line(r,small,0,"Y / B","BACK","START",start,"MENU+A","HOLD FILL",NULL);
    } else if (u->picker==SAVE_SOUND || u->picker==RENAME_SOUND) {
        hint_line(r,small,0,"D-PAD","MOVE","A","TYPE","X","ERASE",NULL);
        hint_line(r,small,1,"START","SAVE","B","CANCEL",NULL);
    } else if (u->picker==DELETE_SOUND) {
        hint_line(r,small,0,"A","DELETE SOUND","B","CANCEL",NULL);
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
        if (u->category==MY_SOUNDS) hint_line(r,small,1,"X","RENAME","Y","DELETE","START",start,NULL);
        else if (u->bank->pack) hint_line(r,small,1,"START",start,"MENU","CANCEL","PACK","CC0 SAMPLES",NULL);
        else hint_line(r,small,1,"START",start,"MENU","CANCEL",NULL);
    } else if (u->picker==ENGINE_PICKER) {
        hint_line(r,small,0,"D-PAD","ENGINE","A","PICK","X","PRESETS","B","CANCEL",NULL);
        hint_line(r,small,1,"START",start,"MENU","CANCEL",NULL);
    } else if (u->picker==TONE_EDITOR) {
        hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","CHANGE","A / B","DONE",NULL);
        hint_line(r,small,1,"START",start,"MENU","BACK",NULL);
    } else if (u->picker==PAGE_HELP) {
        hint_line(r,small,0,"LEFT / RIGHT","HELP PAGE","Y / B","BACK",NULL);
        hint_line(r,small,1,"MENU","PAGE MENU",NULL);
    } else if (u->picker==SETUP_PICKER) {
        hint_line(r,small,0,"D-PAD","MOVE","A","CHOOSE","B","BACK",NULL);
        hint_line(r,small,1,"SETUP","BUTTONS / STICKS",NULL);
    } else if (u->picker==BUTTON_CONFIRM) {
        hint_line(r,small,0,"A","START","B","CANCEL",NULL);
        hint_line(r,small,1,"HOLD","OLD MENU OR B FOR 2 S TO ABORT SETUP",NULL);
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
               (u->held[MENU] || u->sticks.word[u->track] || pad_display(u,u->track) || u->prefs.steer)) {
        if (u->held[MENU]) hint_line(r,small,0,"MENU+UP","METRONOME","MENU+DOWN","TAP TEMPO",NULL);
        else if (map.axis[1].flick)
            hint_line(r,small,0,"FLICK",map.axis[1].name,"RELEASE","CENTRE TO REARM",
                      "RIGHT",arpeg_enabled(&u->song,u->track) ? "ARP" : "SAME",NULL);
        else hint_line(r,small,0,"LEFT",axis[0],"RIGHT",axis[1],"L3/R3","LATCH",NULL);
        hint_line(r,small,1,"MENU+L/R","XY","MENU+X","MODE","MENU+Y","MOVES",NULL);
    } else if (u->sticks.available && u->sticks.knob.tracking && !u->layer && !u->keys && !u->menu && !u->help) {
        hint_line(r,small,0,"LEFT STICK","MOVE","TURN RIGHT STICK","EDIT",NULL);
        hint_line(r,small,1,"D-PAD","MOVE",u->simple || u->picker ? "LEFT/RIGHT" : "A + LEFT/RIGHT","EDIT",NULL);
    } else if (small && u->simple && u->page==HOME && !u->picker && !u->menu && !u->input_page &&
        !u->keys && (u->held[CLEAR] || u->held[NAV])) {
        hint_line(r,true,0,"B","TAPE STOP","SELECT","DELAY THROW",NULL);
        hint_line(r,true,1,"START",start,"MENU","PAGES",NULL);
    } else if (small && u->layer) {
        hint_line(r,true,0,"PAD","REPEAT","A","STOP","B","CRUSH","Y","THROW",NULL);
        hint_line(r,true,1,"STICK","FILTER","START","MUTE","SELECT","SOLO","X","EDIT",NULL);
    } else if (small && !u->menu && !u->picker && !u->input_page && !u->keys && u->simple && u->page==HOME &&
        !u->held[L] && !u->held[R] && !u->held[MENU]) {
        int tiles[TRACKS];
        if (u->add_tile) hint_line(r,true,0,"D-PAD","TRACK","A","ADD","START",start,NULL);
        else hint_line(r,true,0,"D-PAD","TRACK","A",
            (u->playing ? u->live.fx.mute : u->mute)&(1<<u->track) ? "UNMUTE" : "MUTE",
            "X","SOURCE","Y","SOUND","START",start,NULL);
        if (source_type>=SPRING_CHAIN && !u->add_tile)
            hint_line(r,true,1,"MENU+X","STEER","PAD",steer,"L/R",simple_tiles(&u->song,tiles)>4 ? "TRACK PAGE" : "TAB","MENU","PAGES",NULL);
        else hint_line(r,true,1,"L/R",simple_tiles(&u->song,tiles)>4 ? "TRACK PAGE" : "TAB",
            "MENU+X","MODE","UP","SCENE","MENU","PAGES",NULL);
    } else if (u->picker==TUNING_PICKER) {
        hint_line(r,small,0,"UP/DOWN","TUNING","LEFT/RIGHT","1 HZ","L/R","PRESETS","X","RESET",NULL);
        hint_line(r,small,1,"A","APPLY","B / MENU","BACK","START",start,NULL);
    } else if (u->picker==KEY_SCALE_PICKER || u->picker==SCALE_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B","CANCEL","X","TUNING",NULL);
        if (u->picker==KEY_SCALE_PICKER) hint_line(r,small,1,"START",start,"MENU","BACK",NULL);
        else hint_line(r,small,1,"START",start,"Y",u->prefs.preview ? "PREVIEW ON" : "PREVIEW OFF","MENU","BACK",NULL);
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
    } else if (u->picker>=ARRANGE_EDITOR && !u->song.arrangement.length) {
        hint_line(r,small,0,"X","CAPTURE","B / MENU","BACK",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==ARRANGE_EDITOR) {
        int row=u->arrange_row;
        const char *verb=!row ? (u->playing ? "QUEUE" : "RECALL") :
            row==SOUNDS_ROW || row==END_ROW ? "SWITCH" :
            row==PART_ROW || row==EXIT_ROW || row==MODE_ROW ? "PICK" : NULL;
        if (row==CLEAR_ROW) hint_line(r,small,0,"A","CLEAR ARRANGEMENT","B","BACK",NULL);
        else if (verb) hint_line(r,small,0,"PAD","ROW / EDIT","A",verb,"X","CAPTURE","Y","REPEAT","B","BACK",NULL);
        else hint_line(r,small,0,"PAD","ROW / EDIT","X","CAPTURE","Y","REPEAT","B","BACK",NULL);
        hint_line(r,small,1,"SELECT + Y","REMOVE","SELECT + X","UPDATE","L/R","BLOCK","START",start,NULL);
    } else if (u->picker==LIVE_SCENE) {
        hint_line(r,small,0,"D-PAD","BLOCK","A",u->playing ? "QUEUE" : "RECALL","X","CAPTURE","B","BACK",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker>=ARRANGE_EDITOR) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker==CLICK_EDITOR) {
        hint_line(r,small,0,"D-PAD","EDIT","A",u->pick==CLICK_LEVEL ? "ADD 10" : "CHANGE","X","RESET","B","BACK",NULL);
        hint_line(r,small,1,"MENU+UP","CLICK","MENU+DOWN","TAP BPM","START",start,NULL);
    } else if (u->picker==RHYTHM_EDITOR) {
        if (u->pick==CLICK_ROW) hint_line(r,small,0,"LEFT/RIGHT","ON/OFF","A","CLICK SETTINGS","X","RESET",NULL);
        else if (u->pick==METER_ROW) hint_line(r,small,0,"D-PAD","ROW / CHANGE","A","METER LIST","X","RESET","L/R","TRACK",NULL);
        else hint_line(r,small,0,"D-PAD","ROW / CHANGE","X","RESET","L/R","TRACK",NULL);
        hint_line(r,small,1,"START",start,"B / MENU","BACK",NULL);
    } else if (u->picker==METER_PICKER) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        hint_line(r,small,1,"START",start,NULL);
    } else if (u->picker>=SAMPLE_PICKER && u->picker<=SLICE_PICKER) {
        hint_line(r,small,0,"UP / DOWN","CHOOSE","A","PICK","B / MENU","CANCEL",NULL);
        if (u->picker==SAMPLE_PICKER) hint_line(r,small,1,"X","LISTEN","START",start,NULL);
        else hint_line(r,small,1,"START",start,NULL);
        if (!small && !SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) text(r,420,738,2,GOLD,"%.47s",u->message);
    } else if (u->picker==CHORD_EDITOR) {
        hint_line(r,small,0,"D-PAD","MOVE","A","PICK","L/R","BARS","Y","INSERT","SELECT + Y","DELETE",NULL);
        hint_line(r,small,1,"X","PRESETS","START",start,"B / MENU","BACK",NULL);
    } else if (u->picker && !u->menu) {
        hint_line(r,small,0,"D-PAD","CHOOSE","A","PICK","B","CANCEL","Y",u->prefs.preview ? "PREVIEW ON" : "PREVIEW OFF",NULL);
        if (u->picker==SOURCE_PICKER) hint_line(r,small,1,"L/R","PAGE","START",start,"MENU","CANCEL",NULL);
        else hint_line(r,small,1,"START",start,"MENU","CANCEL",NULL);
        if (small) return;
        if (u->writer) {
            unsigned drops=atomic_load(&u->queue->jam.drops);
            if (drops) text(r,525,738,2,0xff889b,"REC   %u DROPS",drops);
            else text(r,525,738,2,0xff889b,"REC   AUDITIONS GO TO JAM WAV");
        } else if (u->picker==SOURCE_PICKER && !track_enabled(&u->song,u->track)) text(r,672,738,2,GOLD,"TRACK OFF");
        else if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) text(r,435,738,2,GOLD,"%.47s",u->message);
    } else if (u->picker) {
        hint_line(r,small,0,"A","CONFIRM","B","CANCEL",NULL);
        hint_line(r,small,1,"MENU","BACK TO SOURCES",NULL);
    } else if (u->held[MENU] && !u->consumed[MENU]) {
        hint_line(r,small,0,"MENU","HOLD 1 SECOND TO QUIT","START","TOGGLE REC WAV",NULL);
        if (!u->job.pending) hint_line(r,small,1,"MENU+UP","METRONOME","MENU+DOWN","TAP TEMPO",NULL);
    } else if (u->job.pending) {
        hint_line(r,small,0,"EXPORT","WRITING WAV",NULL);
        hint_line(r,small,1,"MENU","HOLD TO QUIT AFTER EXPORT",NULL);
    } else if (u->menu) {
        if (u->menu>=CONFIRM_NEW) hint_line(r,small,0,"A","CONFIRM","B","CANCEL",NULL);
        else hint_line(r,small,0,"D-PAD",u->menu==PAGES ? "MOVE" : "SLOT","A","CHOOSE","B","CLOSE",NULL);
        if (u->menu==PAGES && u->history.count && u->item>=menu_pages(u)-2 && u->item<menu_pages(u))
            hint_line(r,small,1,"MENU+LEFT","UNDO","MENU+RIGHT","REDO",NULL);
        else if (u->menu==PAGES && u->item==menu_pages(u)+TRANSFER)
            hint_line(r,small,1,"A","WI-FI FILE TRANSFER","Y","HELP",NULL);
        else if (u->menu==PAGES && u->item==menu_pages(u)+SETUP)
            hint_line(r,small,1,"A","BUTTONS / STICKS","Y","HELP",NULL);
        else if (u->menu==PAGES && (u->item==HOME || (u->simple && (u->item==SIMPLE_SONG || u->item==SAMPLE_PAGE))))
            hint_line(r,small,1,"Y","HELP","HOLD MENU","QUIT",NULL);
        else if (u->menu==PAGES && u->item==menu_pages(u)+MODE)
            hint_line(r,small,1,"A",u->simple ? "SWITCH TO ADVANCED" : "SWITCH TO SIMPLE","X","UI SCALE",scale_label[u->prefs.ui_scale],"",NULL);
        else if (u->menu==PAGES && u->item>=menu_pages(u) && u->item<menu_pages(u)+LOAD_SONG) {
            const char *help[]={"MASTER WAV / QUICK REC WITH MENU + START","SAMPLE / MONITOR / MIDI / NOTE GRID",
                "PLAY PADS ON TRACKER / SELECT RECORDS NOTES",u->prefs.click.bars ? "COUNT IN AND RECORD ON TRACKER" :
                "START SONG ON TRACKER FIRST","RESTORE LAST NOTE TAKE"};
            hint_line(r,small,1,"A",help[u->item-menu_pages(u)],NULL);
        } else hint_line(r,small,1,"MENU","CLOSE OR HOLD 1 SECOND TO QUIT",NULL);
    } else if (u->input_page) {
        const Sampler *a=&u->sampler;
        const char *warning=monitor_warning(a);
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
        } else if (a->dialog==DELETE_SAMPLE) {
            hint_line(r,small,0,"A","DELETE WAV","B","CANCEL",NULL);
        } else {
            if (small && a->panel==LIB_PANEL)
                hint_line(r,true,0,"PAD","PICK","A","RUN","X","PLAY","B","STOP / BACK",NULL);
            else if (a->panel==REC_PANEL) {
                bool armed=atomic_load(&u->queue->input.state) || u->capture;
                const char *verb=a->leveling || u->capture ? "CANCEL" : armed ? "STOP" :
                    a->row==AUTO_SAMPLE_ROW ? "OPEN" : a->row==RECORD_KEY ? "RECORD" : a->row==DEVICE ? "SCAN" : a->row==AUTO_LEVEL ? "LISTEN" : "NEXT";
                if (armed) hint_line(r,small,0,"A / X",verb,"START",start,"B","BACK",NULL);
                else if (a->device || a->resample)
                    hint_line(r,small,0,"PAD","ROW / EDIT","A",verb,"X","RECORD","B","BACK","START",start,NULL);
                else hint_line(r,small,0,"D-PAD","ROW / CHANGE","A",verb,"X","RECORD","START",start,NULL);
            } else if (a->panel==LIB_PANEL)
                hint_line(r,small,0,"UP/DOWN","SAMPLE","LEFT/RIGHT","ACTION","A","CHOOSE","X","PLAY","B","STOP / BACK",NULL);
            else if (a->panel==EDIT_PANEL)
                hint_line(r,small,0,"D-PAD","EDIT","HOLD L/R","FINE","A",a->edit_row==EDIT_UNDO ? "UNDO" : "APPLY","Y","UNDO","X","PLAY TRIM",NULL);
            else hint_line(r,small,0,"D-PAD","ROW / CHANGE","A","USE","X","PLAY WAV","B","STOP / BACK",NULL);
            if (warning && small) hint_line(r,true,1,"MIC",warning,NULL);
            else if (warning) hint_line(r,small,1,"SELECT + LEFT/RIGHT","PANEL","MIC",warning,NULL);
            else if (a->panel==LIB_PANEL)
                hint_line(r,small,1,"SELECT + A","SET TEMPO","SELECT + LEFT/RIGHT","PANEL",NULL);
            else if (small && a->panel==EDIT_PANEL)
                hint_line(r,true,1,"SELECT + LEFT/RIGHT","PANEL","B",a->hearing ? "STOP" : "LIBRARY","MENU","PAGES",NULL);
            else if (a->panel==REC_PANEL && a->device && !u->capture && !atomic_load(&u->queue->input.state))
                hint_line(r,small,1,"SELECT + A","LOOPER","SELECT + X","AUTO-SAMPLE","SELECT + LEFT/RIGHT","PANEL",NULL);
            else if (a->panel==REC_PANEL && a->slot>=0 && !u->capture && !atomic_load(&u->queue->input.state))
                hint_line(r,small,1,"SELECT + LEFT/RIGHT","PANEL","Y","EDIT","L/R",u->simple ? "PAGE" : "RETURN","MENU","PAGES",NULL);
            else hint_line(r,small,1,"SELECT + LEFT/RIGHT","PANEL","L/R",u->simple ? "PAGE" : "RETURN","MENU","PAGES",NULL);
        }
    } else if (u->keys) {
        char n[8][16];
        bool slices=u->song.instrument[simple_patch(&u->song,u->track)].slices.count>1;
        for (int i=0; i<8; i++) {
            if (i<u->song.pad_count[u->track]) snprintf(n[i],sizeof n[i],"P%d",i+1);
            else if (slices) note_name(n[i],sizeof n[i],SLICE_C3+i+(u->octave>0 ? PADS : 0));
            else pitch_name(n[i],sizeof n[i],&u->song,pad_note(&u->song,i,u->octave));
        }
        if (small) {
            hint_line(r,true,0,"UP",n[0],"DOWN",n[1],"LEFT",n[2],"RIGHT",n[3],"L/R",slices ? "BANK" : "OCT",NULL);
            hint_line(r,true,1,"A",n[4],"B",n[5],"X",n[6],"Y",n[7],"SELECT",u->notes ? "END" : "REC",NULL);
            return;
        }
        hint_line(r,small,0,"UP",n[0],"DOWN",n[1],"LEFT",n[2],"RIGHT",n[3],"A",n[4],"B",n[5],"X",n[6],"Y",n[7],NULL);
        hint_line(r,small,1,"L/R",slices ? "BANK" : "OCTAVE","START",start,"SELECT",u->notes ? "END TAKE" : "REC NOTES","MENU","EXIT KEYS / INPUT",NULL);
    } else if (u->help) {
        hint_line(r,small,0,"D-PAD",u->help_fx ? "LEFT / RIGHT FOR EDITING" : "LEFT / RIGHT FOR PERFORMANCE","Y / B","CLOSE",NULL);
        hint_line(r,small,1,"MENU","PAGES OR HOLD TO QUIT",NULL);
    } else if (u->simple && u->page==HOME) {
        bool l=u->held[L] && !u->consumed[L], right=u->held[R] && !u->consumed[R];
        if (l) hint_line(r,small,0,"L","REPEAT","LEFT","1/4","UP","1/8","RIGHT","1/16","DOWN","1/32",NULL);
        else if (right) hint_line(r,small,0,"R","FILTER","STICK","SWEEP","LEFT / RIGHT","LOW / HIGH","UP / DOWN","CENTER",NULL);
        else if (u->add_tile) hint_line(r,small,0,"D-PAD","TRACK","A","ADD TRACK","START",start,"MENU","PAGES",NULL);
        else hint_line(r,small,0,"D-PAD","TRACK","A",(u->playing ? u->live.fx.mute : u->mute)&(1<<u->track) ? "UNMUTE" : "MUTE",
                   "X","SOURCE","Y","SOUND","START",start,"MENU","PAGES",NULL);
        if (l || right) hint_line(r,small,1,"B","TAPE STOP","SELECT","DELAY THROW","START",start,"MENU","PAGES",NULL);
        else if (source_type>=SPRING_CHAIN && !u->add_tile)
            hint_line(r,small,1,"MENU + X","STEER","PAD",steer,"L","REPEAT","R","FILTER",NULL);
        else hint_line(r,small,1,"UP AT TOP","SCENE","L","REPEAT","R","FILTER","B","TAPE STOP","SELECT","THROW",NULL);
    } else if (u->simple) {
        const char *label=u->page!=SOUND || u->sound_row>PRESET ? "CHANGE" : u->sound_row==CATEGORY ? "CATEGORY" : "PRESET";
        if (u->page==SIMPLE_SONG && u->song_row==TEMPO_ROW)
            hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","BPM","X","TAP TEMPO","B","BACK",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row==PUMP_ROW)
            hint_line(r,small,0,"A","PUMP ON/OFF","LEFT/RIGHT","DEPTH","X","TRIGGER",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row==COMP_ROW)
            hint_line(r,small,0,"A","COMP PRESETS","LEFT/RIGHT","CHANGE","B","BACK",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row==MIDI_OUT_ROW)
            hint_line(r,small,0,"UP / DOWN","ROW","A","MIDI OUT","B","PLAY PAGE",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row==ARRANGE_ROW && u->song.arrangement.length)
            hint_line(r,small,0,"A","ARRANGE","X","CLEAR ARRANGEMENT","B","BACK",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row==ARRANGE_ROW)
            hint_line(r,small,0,"UP / DOWN","ROW","A","ARRANGE","B","PLAY PAGE",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row==TARGET_TIME && u->song.arrangement.length)
            hint_line(r,small,0,"UP / DOWN","ROW","B","PLAY PAGE",NULL);
        else if ((u->page==SOUND && u->sound_row==sound_rows(source_type)-1) ||
            (u->page==SIMPLE_SONG && u->song_row==RHYTHM_ROW))
            hint_line(r,small,0,"UP / DOWN","ROW","A","EDIT RHYTHM","B","PLAY PAGE",NULL);
        else if (u->page==SOUND && u->sound_row==save_sound_row(source_type))
            hint_line(r,small,0,"UP/DOWN","ROW","A","SAVE AS MY SOUND","B","BACK",NULL);
        else if (u->page==SOUND && arpeg_row(source_type,u->sound_row,true))
            hint_line(r,small,0,"UP/DOWN","ROW","A","ARPEGGIATOR","B","BACK",NULL);
        else if (u->page==SOUND && u->sound_row==TONE_ROW)
            hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","CUTOFF","A","FILTER / SOUND","B","BACK",NULL);
        else if (u->page==SOUND && u->sound_row==CATEGORY && source_type!=LOOP)
            hint_line(r,small,0,"UP/DOWN","ROW","LEFT/RIGHT","CATEGORY","A","PRESETS","B","BACK",NULL);
        else if (u->page==SOUND && source_type==LOOP) {
            if (u->sound_row==CATEGORY) hint_line(r,small,0,"UP / DOWN","ROW","A / X","PICK SAMPLE","B","BACK",NULL);
            else if (u->sound_row==EXTRA || u->sound_row==EXTRA+L_START-L_LENGTH)
                hint_line(r,small,0,"UP / DOWN","ROW","LEFT / RIGHT","CHANGE","A",
                      u->sound_row==EXTRA ? "LENGTH" : "SLICE","X","SAMPLE","B","BACK",NULL);
            else hint_line(r,small,0,"UP / DOWN","ROW","LEFT / RIGHT","CHANGE","X","SAMPLE","B","BACK",NULL);
        } else if (u->page==SIMPLE_SONG && u->song_row==CHORDS_ROW)
            hint_line(r,small,0,"UP / DOWN","ROW","A","EDIT CHORDS","B","PLAY PAGE",NULL);
        else if (u->page==SIMPLE_SONG && u->song_row>=SCALE_ROW) {
            const char *edit=u->song_row==SCALE_ROW ? "PICK SCALE" : u->song_row==CHOOSE ? "CHOOSE" : u->song_row==SAVE_ROW ? "SAVE" : "TIME UNIT";
            hint_line(r,small,0,"UP / DOWN","ROW","LEFT / RIGHT",label,"A",edit,"B","PLAY PAGE",NULL);
        } else if (u->page==SOUND && (source_type==FIREFLIES || source_type==DOUBLE_PENDULUM || source_type==RINGS || source_type==AUTOMATON || source_type==MARKOV))
            hint_line(r,small,0,"UP / DOWN","ROW","LEFT / RIGHT",label,"X",x_action,"B","PLAY PAGE",NULL);
        else hint_line(r,small,0,"UP / DOWN","ROW","LEFT / RIGHT",label,"B","PLAY PAGE",NULL);
        if (u->page==SOUND && source_type==PHRASE_SOURCE)
            hint_line(r,small,1,"X","STEPS","Y","SAVE SOUND","L/R","PAGE","START",start,NULL);
        else if (u->page==SOUND && source_type==LOOP)
            hint_line(r,small,1,"SELECT + A","SET TEMPO","L/R","PAGE","START",start,NULL);
        else if (u->page==SOUND && u->sound_row!=save_sound_row(source_type) &&
            (u->sound_row!=PRESET || u->sounds.count))
            hint_line(r,small,1,"Y","SAVE AS MY SOUND","L/R","PAGE","START",start,NULL);
        else hint_line(r,small,1,"L/R","PAGE","START",u->page==SIMPLE_SONG && u->song_row==TARGET_TIME ? "EXPORT WAV" : start,"MENU","PAGES",NULL);
    } else if (u->layer) {
        hint_line(r,small,0,"X","LIVE","D-PAD","REPEAT","A","TAPE STOP","B","CRUSH","Y","THROW",NULL);
        hint_line(r,small,1,"STICK","FILTER","START","MUTE","SELECT","SOLO","X","RELEASE TO EDIT","MENU","PAGES",NULL);
    } else if (u->held[NAV] && !u->consumed[NAV]) {
        if (u->screen==BUS) hint_line(r,small,0,"LEFT","SONG","RIGHT","EXPORT","UP","TAPE","DOWN","RECORD FX","X","TAPE PLAY",NULL);
        else if (u->screen==PATCH) hint_line(r,small,0,"A","SAVE AS MY SOUND","LEFT / RIGHT","PAGE",NULL);
        else if (u->screen==PHRASE) hint_line(r,small,0,"A","STEP OPTIONS","LEFT / RIGHT","PAGE","UP / DOWN","LANE",NULL);
        else if (u->screen==SOURCE && source_type==LOOP) hint_line(r,small,0,"LEFT","MODS","RIGHT","SONG","A","SET TEMPO",NULL);
        else if (u->screen==SOURCE) hint_line(r,small,0,"LEFT","MODS","RIGHT","SONG","DOWN","RECORD GENERATOR",NULL);
        else if (u->screen==SONG) hint_line(r,small,0,"LEFT","SOURCE","RIGHT","CHAIN","UP","SOURCE","DOWN","FX","A","ARRANGE","X","MIDI",NULL);
        else hint_line(r,small,0,"LEFT / RIGHT","PAGE","UP","SOURCE",NULL);
        hint_line(r,small,1,"Y","SAVE","B","LOAD","START","HOLD TO QUIT","MENU","PAGES",NULL);
    } else if ((screen==CHAIN && selected_chain(u)==EMPTY) ||
               (screen==PHRASE && selected_phrase(u)==EMPTY)) {
        hint_line(r,small,0,"L/R","PAGE","SELECT","SHORTCUTS","START",start,"MENU","PAGES","Y","HELP",NULL);
        hint_line(r,small,1,"MENU",selected_chain(u)==EMPTY ? "GO TO SONG TO LINK A CHAIN" : "GO TO CHAIN TO LINK A PHRASE",NULL);
    } else if (screen==SOURCE && u->drawing) {
        if (source_type==RAIN) hint_line(r,small,0,"D-PAD","MOVE","A","PLACE / REMOVE","X / B","PARAMETERS",NULL);
        else hint_line(r,small,0,"D-PAD","MOVE","A","TOGGLE","B","CLEAR ALL","Y","RE-SEED","X","PARAMETERS",NULL);
        hint_line(r,small,1,"L/R","PAGE","SELECT","SHORTCUTS","START",start,"MENU","PAGES",NULL);
    } else if (screen==PATCH && !u->cursor[PATCH] && !u->held[EDIT]) {
        hint_line(r,small,0,"A","ENGINES","A + LEFT/RIGHT","CHANGE","X","PREVIEW","Y","HELP",NULL);
        hint_line(r,small,1,"UP/DOWN","ROW","B","RESET","SELECT","SHORTCUTS","START",start,NULL);
    } else if (screen==BUS && fx_list(u->cursor[BUS])) {
        hint_line(r,small,0,"A","PICK","A + LEFT / RIGHT","CHANGE","D-PAD","ROW / TRACK","X","HOLD FX",NULL);
        hint_line(r,small,1,"L/R","PAGE","B","RESET","SELECT","SHORTCUTS","START",start,"Y","HELP",NULL);
    } else if (screen==BUS && (u->cursor[BUS]==FX_BASE+DUCK_MASK || u->cursor[BUS]==FX_BASE+PUMP_MASK)) {
        hint_line(r,small,0,"LEFT / RIGHT","TRACK","A + LEFT","DUCK OFF","A + RIGHT","DUCK ON",NULL);
        hint_line(r,small,1,"UP / DOWN","ROW","X","HOLD FX","START",start,"Y","HELP",NULL);
    } else if (screen==BUS && u->cursor[BUS]>=FX_BASE+COMP_ON) {
        int k=u->cursor[BUS]-FX_BASE;
        const char *what=k==COMP_AMOUNT ? "THRESHOLD" : k==PUMP_TIME ? "BEAT OR MS" :
            k==COMP_AUTO ? "AUTO MAKEUP" : k==PUMP_MODE ? "NOTE / AUDIO" : "CHANGE";
        hint_line(r,small,0,"UP/DOWN","ROW","A + D-PAD",what,"B","RESET",NULL);
        hint_line(r,small,1,"LEFT/RIGHT","TRACK","X","HOLD FX","START",start,"Y","HELP",NULL);
    } else if (screen==SOURCE && arpeg_row(source_type,u->cursor[SOURCE],false)) {
        hint_line(r,small,0,"A","ARPEGGIATOR","D-PAD","ROW / TRACK","Y","HELP",NULL);
        hint_line(r,small,1,"START",start,"MENU","PAGES",NULL);
    } else if (screen==SOURCE && !u->cursor[SOURCE]) {
        hint_line(r,small,0,"A","PICK SOURCE","A + LEFT / RIGHT","CYCLE","D-PAD","ROW / TRACK","X",x_action,NULL);
        hint_line(r,small,1,"L/R","PAGE","SELECT","SHORTCUTS","START",start,"Y","HELP","MENU","PAGES",NULL);
    } else if (screen==SOURCE && u->cursor[SOURCE]==SOURCE_SCALE_ROW) {
        hint_line(r,small,0,"A","PICK SCALE","LEFT / RIGHT","CYCLE","UP / DOWN","ROW","B","RESET",NULL);
        hint_line(r,small,1,"L/R","PAGE","SELECT","SHORTCUTS","START",start,"Y","HELP","MENU","PAGES",NULL);
    } else if (screen==SOURCE && source_type==LOOP && (u->cursor[SOURCE]==LOOP_SAMPLE_ROW ||
               source_field(u,u->cursor[SOURCE])==L_LENGTH || source_field(u,u->cursor[SOURCE])==L_START)) {
        hint_line(r,small,0,"A",u->cursor[SOURCE]==LOOP_SAMPLE_ROW ? "PICK SAMPLE" :
              source_field(u,u->cursor[SOURCE])==L_LENGTH ? "PICK LENGTH" : "PICK SLICE","A + D-PAD","EDIT","X","SAMPLE",NULL);
        hint_line(r,small,1,"L/R","PAGE","START",start,"Y","HELP","MENU","PAGES",NULL);
    } else if (screen==SOURCE && u->cursor[SOURCE]==source_rows(source_type)+source_extra(source_type)) {
        hint_line(r,small,0,"A","EDIT CHORDS","D-PAD","ROW / TRACK","Y","HELP",NULL);
        hint_line(r,small,1,"L/R","PAGE","START",start,"MENU","PAGES",NULL);
    } else if (screen==SOURCE && u->cursor[SOURCE]==source_rows(source_type)+source_extra(source_type)+1) {
        hint_line(r,small,0,"A","EDIT RHYTHM","D-PAD","ROW / TRACK","Y","HELP",NULL);
        hint_line(r,small,1,"L/R","PAGE","START",start,"MENU","PAGES",NULL);
    } else if (screen==SOURCE && u->cursor[SOURCE]==TRACK_ROW) {
        hint_line(r,small,0,"A + LEFT","TRACK OFF","A + RIGHT","TRACK ON","UP / DOWN","ROW",NULL);
        hint_line(r,small,1,"L/R","PAGE","SELECT","SHORTCUTS","START",start,"MENU","PAGES",NULL);
    } else if (u->held[EDIT] && !u->consumed[EDIT]) {
        bool time=u->screen==EXPORT && u->cursor[EXPORT]==CENTISECONDS;
        hint_line(r,small,0,"LEFT / RIGHT",time ? "HUNDREDTHS" : "FINE","UP / DOWN",time ? "SECONDS" : "COARSE",
              "START",u->screen==EXPORT ? "EXPORT" : u->playing ? "STOP" : "LOOP PHRASE",NULL);
        hint_line(r,small,1,"B",clear,"X",x_action,"Y","HELP","L/R","PAGE","MENU","PAGES",NULL);
    } else {
        hint_line(r,small,0,"D-PAD",move,"A","HOLD EDIT","B",clear,"X",x_action,"Y","HELP",NULL);
        if (screen==PHRASE) hint_line(r,small,1,"SELECT+A","STEPS","MENU+A","FILL","L/R","PAGE","START",start,NULL);
        else hint_line(r,small,1,"L/R","PAGE","SELECT","SHORTCUTS","START",screen==EXPORT ? "EXPORT" : start,"MENU","PAGES / HOLD QUIT",NULL);
    }
}

// Both layouts use the same bar and end logic, including modal editors.
// Keep Hold and a queued escape from the final bar out of the countdown.
static void scene_header(const UI *u, SDL_Renderer *r) {
    const Arrangement *a=&u->song.arrangement;
    if (!a->length) return;
    bool small=small_ui(u);
    bool running=u->playing && !u->looping && u->live.transport==u->queue->requested &&
                 (unsigned)u->live.slot<(unsigned)a->length;
    int id=u->letter, bars=a->scene[id].bars;
    int bar=running ? u->live.bar+1 : 1;
    if (bars && bar>bars) bar=bars;
    bool cue=running && (unsigned)u->live.queued<(unsigned)a->length;
    bool ending=running && !cue && !a->loop && bars && u->live.slot==a->length-1 && bar>=bars-1;
    char label[32], status[32];
    if (!running) snprintf(label,sizeof label,"SCENE %c  %s",'A'+id,u->looping ? "PHR" : u->playing ? "CUE" : "EDIT");
    else if (!bars) snprintf(label,sizeof label,"SCENE %c HOLD",'A'+id);
    else snprintf(label,sizeof label,"SCENE %c %d/%d",'A'+id,bar,bars);
    if (cue) snprintf(status,sizeof status,"NEXT %c",'A'+a->order[u->live.queued]);
    else if (ending) snprintf(status,sizeof status,"%s",bar==bars ? "ENDS THIS BAR" : "ENDS NEXT BAR");
    else snprintf(status,sizeof status,"%s",a->loop ? "LOOP" : "END STOP");
    int ink=ending ? GOLD : MINT;
    bool rec=u->writer || u->notes || (!u->input_page && atomic_load(&u->queue->input.state));
    if (u->picker>=STICK_EDITOR || (!small && rec)) {
        // Full-screen pickers and recording banners have their own titles.
        int x=(small ? 628 : 998)-12*(int)(strlen(label)+strlen(status)+2);
        if (!small && rec) rect(r,x,0,998-x,16,BG);
        text(r,x,small ? 1 : 2,2,ink,"%s  %s",label,status);
    } else if (small && rec) {
        // The recording time and drop counter occupy the centre.
        text(r,14,21,2,ink,"%s %s",label+6,ending ? (bar==bars ? "ENDS NOW" : "ENDS NEXT") : status);
    } else if (small) {
        rect(r,262,1,225,36,BG);
        text(r,266,3,2,ink,"%s",label);
        text(r,266,21,2,ending ? GOLD : TEXT,"%s",status);
        if (!ending) text(r,376,21,2,MUTED,"%d BPM",running ? (int)(u->live.position>>16) : u->song.bpm);
    } else {
        int x=u->picker ? 645 : 24;
        rect(r,x-5,14,u->picker ? 247 : 190,50,BG);
        text(r,x,18,2,ink,"%s",label);
        text(r,x,45,2,ending ? GOLD : TEXT,"%s",status);
        if (u->picker && !ending)
            text(r,x+119,45,2,MUTED,"%d BPM",running ? (int)(u->live.position>>16) : u->song.bpm);
    }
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
    rect(r,x+6*z,y+2*z,3*z,2*z,GOLD);
}

#include "looper_draw.h"

static void wifi_badge(const UI *u, SDL_Renderer *r) {
    if (!atomic_load(&u->transfer.running) || u->transfer.open) return;
    int x=small_ui(u) ? 509 : 950;
    rect(r,x,0,60,18,MINT);
    text(r,x+6,2,2,BG,"WIFI");
}

static void hint_bar(const UI *u, SDL_Renderer *r) {
    scene_header(u,r);
    bool small=small_ui(u);
    const LoopView *loop=&u->live.loop;
    if (loop->state && !u->deck.open && !u->picker && !u->menu) {
        int x=small ? 10 : 18;
        rect(r,x,1,small ? 239 : 189,small ? 37 : 70,BG);
        text(r,x+5,small ? 3 : 12,2,GOLD,"%s  L%d",loop_state[loop->state],loop->layers);
        text(r,x+5,small ? 21 : 38,2,MINT,"BAR %d/%d",loop->frames ? 1+(int)((int64_t)loop->pos*loop->bars/loop->frames) : 0,loop->bars);
    }
    if (u->lead) {
        int z=small ? 2 : 3;
        rect(r,0,0,small ? 640 : 1024,small ? 40 : 78,BG);
        click_icon(r,8*z,small ? 10 : 24,z);
        text(r,23*z,small ? 6 : 17,z*2,GOLD,"IN %d",u->remaining);
        text(r,100*z,small ? 13 : 28,z,TEXT,"%s",u->lead==LEAD_NOTES ? "NOTES" :
             u->lead==LEAD_PLAY ? "PLAY" : u->lead==LEAD_LOOP ? "LOOPER" : "JAM REC");
        text(r,190*z,small ? 13 : 28,z,MINT,"%s    %d BPM",meters[u->song.rhythm.meter].name,
             u->live.transport==u->queue->requested && u->playing ? (int)(u->live.position>>16) : u->song.bpm);
    } else if (u->song.rhythm.click) {
        if (small) click_icon(r,493,u->picker>=STICK_EDITOR ? 17 : u->p95>0 ? 1 : 10,2);
        else if (u->input_page && !u->picker) click_icon(r,905,28,3);
        else if (!u->picker && (u->writer || u->notes || atomic_load(&u->queue->input.state)))
            click_icon(r,602,33,2);
        else if (!u->simple && !u->picker && !u->input_page && !u->keys) click_icon(r,521,2,3);
        else if (u->picker>=STICK_EDITOR) click_icon(r,974,22,3);
        else if (u->picker) click_icon(r,618,32,2);
        else click_icon(r,878,33,2);
    }
    if (atomic_load(&u->queue->fill)) {
        int x=small ? 517 : 902, y=small ? 18 : 22;
        rect(r,x,y,small ? 111 : 104,small ? 21 : 37,GOLD);
        text(r,x+(small ? 32 : 15),y+(small ? 4 : 7),small ? 2 : 3,BG,"FILL");
    }
    wifi_badge(u,r);
    if (u->menu==CONFIRM_CLEAR || u->song_end) {
        rect(r,0,small ? 419 : 678,small ? 640 : 1024,small ? 61 : 90,0x080e19);
        if (u->menu==CONFIRM_CLEAR) {
            hint_line(r,small,0,"A","CLEAR ARRANGEMENT","B","CANCEL",NULL);
            text(r,small ? 12 : 24,small ? 458 : 735,2,GOLD,"CURRENT SOUNDS AND PATTERNS STAY");
        } else {
            text(r,small ? 12 : 24,small ? 428 : 692,small ? 2 : 3,GOLD,"SONG END  /  PRESS START ON PLAY TO REPLAY");
            text(r,small ? 12 : 24,small ? 457 : 735,2,TEXT,"SONG > ARRANGE  /  X TO CLEAR ARRANGEMENT");
        }
        return;
    }
    hints(u,r);
    if (u->lead) return;
    if (u->tap_until && !SDL_TICKS_PASSED(SDL_GetTicks(),u->tap_until)) {
        rect(r,0,small ? 450 : 725,small ? 640 : 1024,small ? 30 : 43,0x080e19);
        if (u->taps<2) hint_line(r,small,1,"TEMPO","TAP AGAIN",NULL);
        else text(r,small ? 12 : 24,small ? 458 : 733,small ? 2 : 3,GOLD,"TAP TEMPO   %d BPM",u->song.bpm);
    } else if (!u->menu && u->saved_until && !SDL_TICKS_PASSED(SDL_GetTicks(),u->saved_until)) {
        rect(r,0,small ? 450 : 725,small ? 640 : 1024,small ? 30 : 43,0x080e19);
        text(r,small ? 12 : 24,small ? 458 : 733,small ? 2 : 3,GOLD,"SAVED TO SCENE %c",'A'+u->saved_letter);
    }
}

// Show the actual group boundaries and one full bar of velocity emphasis.
static void beat_strip(SDL_Renderer *r, const Song *s, int y, int play) {
    int n=bar_steps(s), width=920/n;
    for (int i=0; i<n; i++) {
        int x=52+i*width, h=10+accent_at(s,i)/3;
        if (group_start(s,i)) h+=13;
        rect(r,x,y-h,width-5,h,i==play ? TEXT : !i ? MINT : group_start(s,i) ? GOLD : i%2 ? LINE : DIM);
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
        text(r,26,25,5,TEXT,"TRANSITION");
        for (int i=0; i<TRANSITIONS; i++) {
            int y=128+164*i;
            bool active=u->pick==i;
            rect(r,28,y,968,147,active ? MINT : PANEL);
            text(r,58,y+27,5,active ? BG : GOLD,"%s",transition_name[i]);
            text(r,58,y+94,3,active ? BG : TEXT,"%s",hint[i]);
            for (int j=0; j<20; j++) {
                int height=i==SCENE_CUT ? 46 : i==SCENE_FILL ? 46-j*j/9 : 46-2*j;
                rect(r,700+j*13,y+70-height,10,height,active ? BG : MINT);
                if (i==SCENE_FADE) rect(r,700+j*13,y+19,10,2*j,active ? PANEL : GOLD);
            }
        }
        return;
    }
    if (u->picker==SCENE_PICKER) {
        text(r,26,25,5,TEXT,"PICK SCENE");
        for (int i=0; i<SCENES; i++) {
            int x=26+(i%4)*245, y=98+i/4*139;
            bool active=u->pick==i;
            rect(r,x,y,235,129,active ? MINT : PANEL);
            text(r,x+16,y+17,5,active ? BG : i<a->count ? MINT : DIM,"%c",'A'+i);
            if (i>=a->count) continue;
            const SongScene *c=&a->scene[i];
            text(r,x+77,y+26,3,active ? BG : TEXT,"%d BPM",c->state.bpm);
            text(r,x+16,y+84,3,active ? BG : GOLD,"%s",meters[c->state.rhythm.meter].name);
            text(r,x+110,y+87,2,active ? BG : TEXT,!c->bars ? "HOLD" : c->bars==1 ? "1 BAR" : "%d BARS",c->bars);
        }
        return;
    }
    text(r,26,25,5,TEXT,"%s",live ? "SCENE" : "ARRANGE");
    if (!a->length) {
        rect(r,26,122,972,405,PANEL);
        text(r,66,176,5,MINT,"CAPTURE YOUR FIRST SCENE");
        text(r,66,273,3,TEXT,"SET TRACKS, KEY, TEMPO AND RHYTHM.");
        text(r,66,325,3,TEXT,"PRESS X TO ADD THIS MIX TO THE TIMELINE.");
        text(r,66,410,3,GOLD,"CHOOSE CAPTURED TO RECALL SOUNDS TOO.");
        return;
    }
    int pos=u->block, id=a->order[pos], top=pos/8*8;
    const SongScene *c=&a->scene[id];
    text(r,28,88,2,MUTED,"ORDER  %02d / %02d",pos+1,a->length);
    if (u->playing && u->live.slot>=0) text(r,338,88,2,MINT,"PLAYING  %02d   BAR %d",u->live.slot+1,u->live.bar+1);
    if (u->playing && u->live.queued>=0) text(r,763,88,2,GOLD,"QUEUED  %02d",u->live.queued+1);
    for (int i=top; i<top+8 && i<a->length; i++) {
        int x=26+123*(i-top), letter=a->order[i];
        const SongScene *b=&a->scene[letter];
        bool focus=pos==i && (live || u->arrange_row==TIMELINE);
        int tint=scale_tint[letter%SCALE_GROUPS];
        rect(r,x,116,111,111,focus ? tint : PANEL);
        text(r,x+40,128,6,focus ? BG : tint,"%c",'A'+letter);
        text(r,x+12,193,2,focus ? BG : TEXT,!b->bars ? "  HOLD" : b->bars==1 ? " 1 BAR" : "%02d BARS",b->bars);
        if (i==pos) rect(r,x,219,111,8,focus ? TEXT : tint);
        if (u->playing && (i==u->live.slot || i==u->live.queued))
            rect(r,x,107,111,6,i==u->live.slot ? MINT : GOLD);
    }
    const SceneState *s=&c->state;
    char root[12];
    note_name(root,sizeof root,s->root);
    if (live) {
        text(r,32,289,5,MINT,"SCENE %c",'A'+id);
        text(r,397,300,3,TEXT,"%s   %s   %+d",root,degree_mode(&s->tuning) ? tuning_name[s->tuning.id] : scale_info[s->scale].name,c->transpose);
        text(r,32,370,4,TEXT,"%d BPM   %s   SWING %d%%",s->bpm,meters[s->rhythm.meter].name,s->rhythm.swing);
        for (int t=0; t<TRACKS; t++) {
            int x=26+123*t, bit=1<<t;
            bool on=s->enabled&bit;
            rect(r,x,455,111,111,PANEL);
            text(r,x+35,474,3,on ? TEXT : DIM,"T%d",t+1);
            text(r,x+25,522,2,on ? GOLD : DIM,!on ? " OFF" : c->mute&bit ? "MUTE" : " ON");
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
        for (int i=1; i<CLEAR_ROW; i++) {
            int x=26+(i>5)*493, y=253+(i-1)%5*61;
            bool active=u->arrange_row==i;
            rect(r,x,y,480,53,active ? MINT : PANEL);
            text(r,x+17,y+17,3,active ? BG : TEXT,"%s",label[i]);
            int size=strlen(value[i])>14 ? 2 : 3;
            text(r,x+459-6*size*strlen(value[i]),y+17,size,active ? BG : MINT,"%s",value[i]);
        }
        bool clear=u->arrange_row==CLEAR_ROW;
        rect(r,519,558,480,53,clear ? GOLD : PANEL);
        text(r,536,575,3,clear ? BG : GOLD,"CLEAR ARRANGEMENT      >");
        text(r,28,579,3,GOLD,"%c   %d BPM   %s   %d%%",'A'+id,s->bpm,
             meters[s->rhythm.meter].name,s->rhythm.swing);
    }
    const char *tip[]={"EDITING A SCENE CHANGES ALL ITS BLOCKS","A PICKS A SCENE FOR THIS BLOCK",
        "HOLD WAITS FOR A LIVE CUE. EXPORT PLAYS ONE BAR.","A PICKS HOW THIS SCENE ENDS",
        "FADE LENGTH USES THE NEXT SCENE METER","RAMP FROM THE LAST TEMPO TO THIS SCENE",
        "TRANSPOSE IN SEMITONES","SET THE SCENE ROOT BEFORE LIFT","A PICKS THE SCALE",
        "CAPTURED RESTORES SOURCES, PATCHES AND SEED","LOOP REPEATS THE ENTIRE ORDER",
        "KEEP THIS MIX AND RETURN TO A NORMAL LOOP"};
    const char *line=live ? u->playing ? "A QUEUES THIS BLOCK FOR THE NEXT BAR" : "A RECALLS ALL CAPTURED SETTINGS" : tip[u->arrange_row];
    if (u->arrange_row!=CLEAR_ROW && !SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) line=u->message;
    text(r,28,634,3,MUTED,"%.53s",line);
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
    if (!small) text(r,28,25,5,TEXT,"METRONOME");
    for (int i=0; i<CLICK_ROWS; i++) {
        bool active=u->pick==i;
        int y=top+i*23*z+(i ? 5*z : 0);
        rect(r,x,y,w,21*z,active ? MINT : PANEL);
        text(r,x+6*z,y+7*z,z,active ? BG : TEXT,"%s",label[i]);
        text(r,x+w-6*z-6*(z+1)*(int)strlen(value[i]),y+5*z,z+1,active ? BG : MINT,"%s",value[i]);
    }
    text(r,x,top+148*z,z,GOLD,"%s",tip[u->pick]);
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
        text(r,28,25,5,TEXT,"METER");
        for (int i=0; i<METERS; i++) {
            int y=98+92*i;
            bool active=u->pick==i;
            const Meter *v=&meters[i];
            rect(r,26,y,972,82,active ? MINT : PANEL);
            text(r,52,y+23,5,active ? BG : TEXT,"%s",v->name);
            text(r,238,y+30,3,active ? BG : GOLD,"%s",v->group[i==a->meter ? a->group : 0]);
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
        text(r,328,51,3,GOLD,"T%d %s",t+1,sources[s->source[t].param[SOURCE_TYPE]]);
    } else {
        text(r,28,25,5,TEXT,"RHYTHM");
        text(r,38,96,3,MINT,"SONG");
        text(r,534,96,3,GOLD,"TRACK %d   %s",t+1,sources[s->source[t].param[SOURCE_TYPE]]);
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
        text(r,334,242,2,GOLD,"%s",loop ? "STRETCH / REPITCH" : "HUMANIZE");
        int step=600/bar_steps(s);
        for (int i=0; i<bar_steps(s); i++) {
            int h=6+accent_at(s,i)/4;
            rect(r,17+i*step,380-h,step-3,h,u->playing && i==u->live.bar_step ? TEXT : group_start(s,i) ? MINT : DIM);
        }
        text(r,16,391,2,MUTED,"%s",hint[u->pick]);
        return;
    }
    text(r,540,396,3,GOLD,"%s",loop ? "STRETCH / REPITCH" : "HUMANIZE");
    text(r,540,439,2,TEXT,"%s",loop ? "TRIM AND FREE IGNORE SPEED" : "TIMING AND VELOCITY USE THE SONG SEED");
    text(r,540,474,2,TEXT,"%s",loop ? "NO SWING OR HUMANIZE" : "FREE HITS IGNORE SWING");
    beat_strip(r,s,621,u->playing ? u->live.bar_step : EMPTY);
    text(r,52,646,3,MUTED,"%s",hint[u->pick]);
}

#include "small.h"

static void stick_page(const UI *u, SDL_Renderer *r) {
    bool small=small_ui(u);
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    int x=small ? 16 : 32, w=small ? 608 : 960, z=small ? 2 : 3;
    int top=small ? 62 : 96, dy=small ? 37 : 60;
    const Sticks *s=&u->sticks;
    const char *title=u->picker==STICK_SETUP ? "STICK SETUP" : u->picker==STICK_HELP ? "STICKS / HELP" : "STICKS / MOVES";
    text(r,x,x,z+1,MINT,"%s",title);
    rect(r,x,top-14,w,2,LINE);
    if (u->picker==STICK_SETUP) {
        const char *prompt[]={"LEFT STICK RIGHT","LEFT STICK UP","RIGHT STICK RIGHT","RIGHT STICK UP","CLICK L3","CLICK R3"};
        text(r,x,top+dy,z,MUTED,"STEP %d / 6",s->step+1);
        text(r,x,top+dy*3,z+2,GOLD,"%s",s->waiting ? "RETURN TO CENTRE" : prompt[s->step]);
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
        for (int i=0; i<9; i++) text(r,x,top+dy*i+6,z,i==3 || i==4 ? GOLD : TEXT,"%s",lines[i]);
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
        text(r,x+w-14*6*z,x,z,GOLD,"T%d %5d MOVES",t+1,lane->count);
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
    if (u->picker==PAGE_HELP) {
        static const char *const music[]={
            "PLAY X SOURCE   L/R PAGE / Y PREVIEW",
            "TOP ROW UP     LIVE SCENES / SEE HELP 4",
            "HOLD L / R     REPEAT / FILTER WITH D-PAD",
            "HOLD B / SELECT    TAPE STOP / DELAY THROW",
            "MENU + L / R   D-PAD FOR FILTER / SPACE",
            "MENU + A       HOLD FOR FILL",
            "MENU + X / Y   STEER OR FX / EDIT MOVES",
            "LOOP           X SAMPLE / A LENGTH OR START",
            "TRACKER SOUND X   RATCHETS / CONDITIONS",
            "RHYTHM         A ON METRONOME FOR COUNT-IN",
            "SCALE          A FOR LIST / THEN X TUNING",
            "MIDI OUT       SONG A / ADVANCED SELECT+X",
            "MENU+LEFT UNDO      MENU+RIGHT REDO",
            "SONG   A COMP PRESETS / A PUMP / X TRIGGER",
            "MENU+UP METRONOME   MENU+DOWN TAP TEMPO"
        };
        static const char *const tools[]={
            "SAMPLE     SELECT + LEFT / RIGHT FOR PANELS",
            "REC   SELECT + X AUTO-SAMPLE / A SCAN INPUT",
            "REC   SELECT + A LOOPER / Y THERE FOR HELP",
            "X RECORD / STOP     MONITOR WITH HEADPHONES",
            "LIBRARY OR LOOP   SELECT + A SET TEMPO",
            "EDIT       A APPLY COPY / Y UNDO / X PLAY",
            "USE        CHOOSE MODE AND TRACK / A ASSIGN",
            "MENU       KEYS / RECORD NOTES / UNDO TAKE",
            "MENU + START    RECORD OR STOP JAM WAV",
            "MODE       A SWITCH MODE / X DISPLAY SIZE",
            "SETUP      BUTTONS OR STICKS / B BACK",
            "STICKS     MOVE THEN CENTRE / A SKIP CLICK",
            "BUTTONS    HOLD OLD MENU OR B 2 S TO CANCEL",
            "REVIEW     NEW A SAVE / NEW B REDO",
            "CANCEL     WAIT 15 S OR HOLD ANY INPUT 3 S"
        };
        static const char *const sounds[]={
            "SOUND    A ON CATEGORY OR PRESET TO BROWSE",
            "LEFT / RIGHT GROUP     UP / DOWN SOUND",
            "A LOADS ONE SOUND      B CANCELS",
            "PACK     OPTIONAL CC0 SAMPLES / LIVE KIT",
            "ORDER    KICK, SNARE, HAT, TOM, ACCENT",
            "TONE     LEFT / RIGHT CUTOFF IN HZ",
            "TONE     A FOR FILTER, RES AND CONTROLS",
            "LP LOW PASS   HP HIGH PASS   BP BAND PASS",
            "NOTCH CUTS A BAND    LADDER WARM LOW PASS",
            "PATCH    A ON TYPE FOR ENGINES / X PRESETS",
            "SAVE AS MY SOUND   SOUND Y / PATCH SELECT+A",
            "A TYPE    X ERASE    START SAVE   B CANCEL",
            "MY SOUNDS   X RENAME   Y DELETE   A CONFIRM",
            "ARPEGGIATOR    Y HELP / USES OWN RATE",
            "KEEP SAMPLE WAV FILES AND SLOT NUMBERS"
        };
        static const char *const arrangement[]={
            "SONG / ARRANGE    A OPEN     X CLEAR ALL",
            "ADVANCED SONG     SELECT + A TO ARRANGE",
            "X CAPTURE   Y REPEAT   SELECT + Y REMOVE",
            "LEFT / RIGHT ON TIMELINE OR L/R   BLOCK",
            "A STOPPED   RECALL ALL CAPTURED SETTINGS",
            "A PLAYING   CUE A BLOCK FOR THE NEXT BAR",
            "EDITS SAVE TO THE PLAYING SCENE LETTER",
            "STOPPED     EDIT THE SELECTED BLOCK",
            "SOUND EDITS SWITCH PREVIOUS TO CAPTURED",
            "ALL USES OF A LETTER SHARE ITS EDITS",
            "NEW ORDERS LOOP   END STOP PLAYS ONCE",
            "ENDS THIS BAR    START TO REPLAY AT END",
            "UP FROM TIMELINE   CLEAR ARRANGEMENT",
            "A CONFIRMS AND KEEPS THE MIX   B CANCELS",
            "SAVE THE SONG TO KEEP CHANGES ON DISK"
        };
        const char *const *lines=u->pick==3 ? arrangement : u->pick==2 ? sounds : u->pick ? tools : music;
        text(r,x,x,z+1,MINT,"%s",u->pick==3 ? "HELP  4/4   ARRANGEMENT" : u->pick==2 ? "HELP  3/4   SOUNDS" :
             u->pick ? "HELP  2/4   SAMPLE AND SETUP" : "HELP  1/4   PLAY AND SONG");
        for (int i=0; i<15; i++)
            text(r,x,top-4+i*(small ? 22 : 36),z,i==0 || i==10 ? GOLD : TEXT,"%s",lines[i]);
    } else if (u->picker==BUTTON_CONFIRM) {
        text(r,x,x,z+1,MINT,"SETUP / BUTTONS");
        text(r,x,top,z+3,TEXT,"REDO ALL BUTTONS?");
        text(r,x,top+dy,z,MUTED,"USE YOUR CURRENT BUTTONS TO CHOOSE.");
        text(r,x,top+dy+12*z,z,MUTED,"REVIEW THE NEW MAP BEFORE SAVING.");
        text(r,x,top+2*dy,z+1,GOLD,"A = START     B = CANCEL");
    } else {
        const char *label[]={"BUTTONS","STICKS","BACK"};
        const char *info[]={"REMAP THE D-PAD AND BUTTONS",
            u->sticks.mapped ? "STICKS ALREADY MAPPED BY SDL" : "SET STICK DIRECTIONS AND CLICKS",
            "RETURN TO THE PAGE MENU"};
        text(r,x,x,z+1,MINT,"SETUP");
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
    int id=u->simple ? simple_patch(&u->song,u->track) : selected_instrument(u);
    const Instrument *a=&u->song.instrument[id];
    const int *p=a->param;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    if (u->picker>=SAVE_SOUND) {
        const char *title=u->picker==SAVE_SOUND ? "SAVE AS MY SOUND" : "RENAME MY SOUND";
        text(r,x,x,z+1,MINT,"MY SOUNDS");
        if (u->picker==DELETE_SOUND) {
            text(r,x,top+dy,z+2,TEXT,"DELETE %s?",u->sampler.draft);
            text(r,x,top+3*dy,z+1,GOLD,"A  DELETE SOUND    B  CANCEL");
            text(r,x,top+5*dy,z,MUTED,"SONGS AND SAMPLE FILES WILL STAY.");
        } else if (small) small_name(&u->sampler,r,title);
        else normal_name(&u->sampler,r,title);
        if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until))
            text(r,x,small ? 56 : 101,z,GOLD,"%.48s",u->message);
        hint_bar(u,r);
        return;
    }
    const char *title=u->picker==ENGINE_PICKER ? "ENGINE" : u->picker==PRESET_PICKER ? "PRESETS" : "TONE";
    text(r,x,x,z+1,MINT,"%s / T%d",title,u->track+1);
    if (u->picker==ENGINE_PICKER) {
        for (int i=0; i<TYPES; i++) {
            bool active=i==u->pick;
            int left=x+i%4*w/4, y=top+i/4*dy*7/4;
            rect(r,left,y,w/4-3*z,dy*7/4-3*z,active ? MINT : PANEL);
            text(r,left+6*z,y+7*z,z,active ? BG : TEXT,"%s",type_name[i]);
            if (p[TYPE]==i) text(r,left+6*z,y+18*z,z,active ? BG : GOLD,"NOW");
        }
    } else if (u->picker==TONE_EDITOR) {
        text(r,x+w-68*z,x,z+1,TEXT,"%s",type_name[p[TYPE]]);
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
            text(r,x+w-64*z,y+5*z,z,active ? BG : GOLD,"%s",buf);
        }
        static const char *const desc[]={"LOW PASS","HIGH PASS","BAND PASS","BAND REJECT","FOUR-POLE LOW PASS"};
        text(r,x,top,z,MUTED,"%s   /   %d HZ",desc[p[FILTER_TYPE]],p[CUTOFF]);
        text(r,x,top+8*dy,z,GOLD,"LEFT / RIGHT ON TONE SETS CUTOFF");
    } else {
        bool mine=u->category==MY_SOUNDS, maps=u->category==CAT_MAPS;
        int list[ALL_PRESETS], n=maps ? u->bank->maps : mine ? u->sounds.count : preset_group(u->bank,u->category,list);
        int current=my_sound_index(u,a);
        if (maps) current=map_find(u->bank,a->folder);
        else if (!mine) current=current==EMPTY ? preset_id(a) : EMPTY;
        int first=u->pick<4 || n<=8 ? 0 : u->pick>n-5 ? n-8 : u->pick-3;
        int col=x+w/4, groups=categories(u->bank);
        text(r,x+w*40/100,x,z+1,TEXT,"%s",category_name[u->category]);
        text(r,x+w-(n>=100 ? 54 : 42)*z,x+z,z,GOLD,"%02d / %02d",u->pick+1,n);
        int rows=groups+(u->bank->maps>0)+(u->sounds.count>0);
        int height=dy/2-(rows>18);
        for (int i=0; i<rows; i++) {
            int y=top+i*height, cat=i<groups ? i : i==groups && u->bank->maps ? CAT_MAPS : MY_SOUNDS;
            if (cat==u->category) rect(r,x,y,w/4-4*z,height-1,GOLD);
            text(r,x+3*z,y+z,z,cat==u->category ? BG : MUTED,"%s",category_name[cat]);
        }
        for (int i=first; i<first+8 && i<n; i++) {
            int index=mine || maps ? i : list[i];
            const MySound *sound=mine ? &u->sounds.item[i] : NULL;
            const KeyMap *map=maps ? u->bank->map[i] : NULL;
            const int *v=maps ? default_instrument.param : mine ? sound->patch.param : preset[index].core;
            int filter=mine || maps ? v[FILTER_TYPE] : preset[index].filter;
            bool active=i==u->pick;
            int y=top+dy*(i-first);
            rect(r,col,y,3*w/4,dy-2*z,active ? MINT : PANEL);
            text(r,col+4*z,y+5*z,z,active ? BG : TEXT,"%s",maps ? map->name : mine ? sound->name : preset[index].name);
            if (maps) text(r,col+w*29/100,y+5*z,z,active ? BG : MUTED,"%d X %d",map->roots,map->layers);
            else text(r,col+w*29/100,y+5*z,z,active ? BG : MUTED,"%s",type_name[v[TYPE]]);
            if (mine && *sound->patch.folder) text(r,col+w*42/100,y+5*z,z,active ? BG : MINT,"AUTO");
            if (v[SLOT]>=SAMPLES) text(r,col+w*42/100,y+5*z,z,active ? BG : MINT,"PACK");
            text(r,col+w*52/100,y+5*z,z,active ? BG : GOLD,"%s",filter_name[filter]);
            if (index==current) text(r,x+w-22*z,y+5*z,z,active ? BG : MINT,"NOW");
        }
        const char *info=maps ? "NAME          KEYS X LAYERS" : !mine && u->category>=CAT_808 ? "KICK / SNARE / HAT / TOM / ACCENT" : "NAME          ENGINE     FILTER";
        if (mine && *u->sounds.item[u->pick].patch.folder && map_find(u->bank,u->sounds.item[u->pick].patch.folder)==EMPTY)
            info="INSTRUMENT MISSING / TRIANGLE";
        if (mine && !u->bank->pack && u->sounds.item[u->pick].patch.param[SLOT]>=SAMPLES)
            info="CC0 PACK MISSING / TRIANGLE TONES";
        if (!SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) info=u->message;
        text(r,col,top+8*dy+2*z,z,MUTED,"%.36s",info);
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
    text(r,x,x,z+1,MINT,"%s / T%d",title,u->track+1);
    if (u->picker==ARPEG_HELP) {
        const char *lines[]={
            "SOUND OR SOURCE    A ON ARPEGGIATOR",
            "MODE    OFF RESTORES THE ORIGINAL TRACK",
            "KEYS    HOLD PADS OR MIDI / RECORD ON TRACKER",
            "HARMONY    SONG CHORDS AT ROLE OCTAVE",
            "GENERATOR    HITS HELD FOR A QUARTER NOTE",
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
            text(r,x,top+i*(small ? 27 : 43),z,i==0 || i==10 ? GOLD : TEXT,"%s",lines[i]);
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
                text(r,x+w*2/3,y+5*z,z,active ? BG : GOLD,"%s",values[i]);
            } else {
                text(r,x+w/4,y+5*z,z,ink,"%s",rates ? (i%2 ? "TRIPLET" : "STRAIGHT") : order[i]);
                if (i==(rates ? a->rate : a->mode)) text(r,x+w-30*z,y+5*z,z,active ? BG : GOLD,"NOW");
            }
        }
        const char *tip=editor ? (a->input==ARPEG_KEYS ? "HOLD KEYS OR MIDI / TRACKER NOTES" :
                       a->input==ARPEG_HARMONY ? "SONG CHORDS / ROLE OCTAVE" :
                       "GENERATOR HITS / ONE BEAT POOL") :
                       rates ? "T = TRIPLET   /   FOLLOWS RHYTHM" : "UP-DOWN AND DOWN-UP TURN WITHOUT REPEATS";
        text(r,x,top+dy*A_ROWS+4*z,z,MUTED,"%s",tip);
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
    text(r,x,small ? 20 : 30,z+1,MINT,"%s / T%d",u->picker==STEP_EDITOR ? "STEP" :
         u->picker==STEP_HELP ? "STEP HELP" : "CONDITION",u->track+1);
    if (u->picker==STEP_HELP) {
        const char *lines[]={
            "SOUND X OR PHRASE SELECT + A",
            "L/R SELECT STEP    X RESETS THE FIELD",
            "EDIT ONE LANE / LINKED PHRASES SHARE EDITS",
            "X2 X3 X4   TOTAL HITS INSIDE THE STEP",
            "UP / DOWN   HALF TO FULL LEVEL OR BACK",
            "GOLD BAR   CONDITION ON THIS LANE",
            "PROBABILITY   ONE DRAW FOR THE WHOLE ROLL",
            "A:B   1:4 PLAYS ON PASSES 1, 5, 9 ...",
            "COUNT FROM 1 ON START OR SCENE ENTRY",
            "HOLD MENU + A FOR FILL / RELEASE TO END",
            "NOT FILL   SKIP DURING A FILL",
            "ARPEGGIATOR USES ITS OWN REPEAT RATE"
        };
        for (int i=0; i<12; i++) text(r,x,top+i*(small ? 29 : 47),z,i%3 ? TEXT : GOLD,"%s",lines[i]);
    } else if (u->picker==CONDITION_PICKER) {
        for (int i=0; i<CONDITIONS; i++) {
            int y=top+i*dy, ink=i==u->pick ? BG : TEXT;
            rect(r,x,y,w,dy-2*z,i==u->pick ? MINT : PANEL);
            text(r,x+5*z,y+5*z,z,ink,"%s",conditions[i]);
            text(r,x+w/3,y+5*z,z,ink,"%s",detail[i]);
            if (i==a.condition) text(r,x+w-25*z,y+5*z,z,i==u->pick ? BG : GOLD,"NOW");
        }
        text(r,x,top+dy*7+6*z,z,MUTED,"ONE DECISION FOR ALL HITS ON THE STEP");
    } else {
        const int *f=u->song.phrase[p][step][k].field;
        char note[16], hits[8], pass[12], cycle[8], lane[16], phrase[12];
        pitch_name(note,sizeof note,&u->song,f[NOTE]);
        text(r,x+w/3,small ? 24 : 36,z,TEXT,"P%02X L%d STEP %02X %s I%02X",p,k+1,step,note,f[INSTRUMENT]);
        for (int i=0; i<STEPS; i++) {
            StepRule m=u->song.rule[p][i][k];
            int left=x+i*w/STEPS, width=w/STEPS-2*z;
            bool used=(unsigned)u->song.phrase[p][i][k].field[NOTE]<OFF;
            int ink=i==step ? BG : used ? TEXT : DIM;
            rect(r,left,top,width,dy+8*z,i==step ? MINT : used ? LINE : PANEL);
            text(r,left+3*z,top+4*z,z,ink,"%02X",i);
            if (m.hits) text(r,left+3*z,top+14*z,z,i==step ? BG : MINT,"X%d",m.hits);
            else if (used) rect(r,left+4*z,top+16*z,width-8*z,3*z,ink);
            if (m.condition) rect(r,left,top+dy+5*z,width,3*z,GOLD);
        }
        snprintf(hits,sizeof hits,"X%d",a.hits);
        snprintf(pass,sizeof pass,a.condition==CHANCE ? "%d%%" : "%d",a.a);
        snprintf(cycle,sizeof cycle,"%d",a.b);
        snprintf(lane,sizeof lane,"%d / 6",k+1);
        snprintf(phrase,sizeof phrase,"%02X",p);
        const char *names[]={"RATCHET","VELOCITY RAMP","CONDITION",a.condition==CHANCE ? "PROBABILITY" : "PASS A",
                             "EVERY B","LANE","LINKED PHRASE"};
        const char *values[]={a.hits ? hits : "OFF",a.hits ? ramp[a.ramp] : "-",
                              conditions[a.condition],pass,cycle,lane,phrase};
        int y=top+dy+11*z;
        for (int i=0; i<(u->simple ? STEP_ROWS : STEP_PATTERN); i++) {
            if ((i==STEP_A && a.condition!=EVERY && a.condition!=CHANCE) ||
                (i==STEP_B && a.condition!=EVERY)) continue;
            bool focus=u->pick==i;
            rect(r,x,y,w,dy-2*z,focus ? MINT : PANEL);
            text(r,x+5*z,y+5*z,z,focus ? BG : TEXT,"%s",names[i]);
            text(r,x+w*3/5,y+5*z,z,focus ? BG : GOLD,"%s",values[i]);
            y+=dy;
        }
        const char *tip=arpeg_enabled(&u->song,u->track) ? "ARPEGGIATOR ON / RATCHETS BYPASSED" :
                        (unsigned)f[NOTE]>=OFF ? "NO ATTACK HERE / L OR R TO MOVE" : detail[a.condition];
        text(r,x,small ? 395 : 630,z,MUTED,"%s",tip);
    }
    hint_bar(u,r);
}

static void transfer_page(const UI *u, SDL_Renderer *r) {
    const Transfer *t=&u->transfer;
    bool small=small_ui(u), on=atomic_load(&t->running);
    int width=small ? 640 : 1024, x=small ? 20 : 40, z=small ? 2 : 3;
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    text(r,x,small ? 18 : 30,z+2,TEXT,"WI-FI TRANSFER");
    text(r,width-28*z,small ? 24 : 40,z,on ? MINT : MUTED,"%s",on ? "ON" : "OFF");
    rect(r,x,small ? 64 : 100,width-2*x,2,LINE);
    if (t->help) {
        const char *lines[]={
            "USE ONLY ON TRUSTED HOME WI-FI.",
            "HTTP IS UNENCRYPTED. KEEP THE PIN PRIVATE.",
            "A STARTS OR STOPS THE SERVER.",
            "SCAN THE CODE OR OPEN THE URL AND ENTER PIN.",
            "TAP FILES TO DOWNLOAD. DROP OR PICK TO SEND.",
            "SAMPLES / PCM16 WAV UP TO 8 MIB TO PLAY.",
            "SONGS / 01-16.TFLY     MY SOUNDS / TFS",
            "B LEAVES TRANSFER RUNNING IN THE BACKGROUND.",
            "STOPS AFTER 15 MIN IDLE OR ON EXIT."
        };
        for (int i=0; i<9; i++) text(r,x,(small ? 91 : 148)+i*(small ? 34 : 54),z,i<2 ? GOLD : TEXT,"%s",lines[i]);
    } else if (on) {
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
        text(r,x,top+6*cell,cell,GOLD,"%s",t->pin);
        text(r,x,top+18*cell,z+1,TEXT,"CLIENTS  %d",atomic_load(&t->clients));
        text(r,x,top+26*cell,z,MUTED,"LAST ACTION");
        text(r,x,top+31*cell,z,TEXT,"%.*s",small ? 29 : 30,t->last);
        text(r,x,small ? 378 : 613,z,GOLD,"TRUSTED WI-FI ONLY  /  UNENCRYPTED HTTP");
    } else {
        text(r,x,small ? 105 : 175,z+1,MINT,"A   START SERVER");
        text(r,x,small ? 170 : 271,z,TEXT,"JOIN THE SAME HOME WI-FI ON BOTH DEVICES.");
        text(r,x,small ? 205 : 327,z,TEXT,"SCAN THE CODE OR ENTER THE URL AND PIN.");
        text(r,x,small ? 240 : 383,z,TEXT,"STOPS AFTER 15 MIN IDLE OR ON EXIT.");
        text(r,x,small ? 300 : 480,z,GOLD,"TRUSTED WI-FI ONLY  /  UNENCRYPTED HTTP");
        text(r,x,small ? 362 : 580,z,MUTED,"%.44s",t->last);
    }
    if (u->lead) { hint_bar(u,r); return; }
    rect(r,0,small ? 419 : 678,width,small ? 61 : 90,0x080e19);
    if (t->help) hint_line(r,small,0,"Y / B","CLOSE HELP",NULL);
    else hint_line(r,small,0,"A",on ? "STOP SERVER" : "START SERVER","B",on ? "BACKGROUND" : "BACK","Y","HELP",NULL);
    hint_line(r,small,1,"START",u->playing ? "STOP SONG" : "PLAY SONG","MENU+START",u->writer ? "STOP REC" : "JAM REC",NULL);
}

void ui_draw(const UI *u, SDL_Renderer *r, unsigned pos) {
    if (u->transfer.open && !u->deck.prompt) {
        transfer_page(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (u->deck.open || u->deck.prompt) {
        deck_draw(u,r);
        wifi_badge(u,r);
        if ((u->lead || u->held[MENU]) && !u->deck.prompt) hint_bar(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (u->picker>=STEP_EDITOR) {
        step_page(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (u->picker>=ARPEG_EDITOR) {
        arpeg_page(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (u->picker>=PRESET_PICKER) {
        sounds_page(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (u->picker>=SETUP_PICKER) {
        setup_page(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (u->picker>=STICK_EDITOR) {
        stick_page(u,r);
        SDL_RenderPresent(r);
        return;
    }
    if (small_ui(u)) {
        small_draw(u,r,pos);
        SDL_RenderPresent(r);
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
        else if (u->picker>=ARRANGE_EDITOR) arrange_page(u,r);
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
        int bpm=u->playing && (u->live.position>>16) ? (int)(u->live.position>>16) : u->song.bpm;
        text(r,645,32,3,u->playing ? MINT : MUTED,"%s %d BPM",u->playing ? "PLAY" : "STOP",bpm);
        if (u->menu) overlay(u,r);
        indicators(u,r);
        hint_bar(u,r);
        SDL_RenderPresent(r);
        return;
    }
    color(r,BG);
    SDL_RenderClear(r);
    if (u->input_page) input_page(u,r);
    else if (u->simple || u->keys) simple_page(u,r);
    else {
        Performance p=u->live.fx;
        if (u->playing && (p.repeat || p.flags || p.sweep || p.mute || p.solo)) {
            text(r,28,16,2,GOLD,"%s%s%s",p.repeat ? "REPEAT " : "",
                 p.flags&TAPE_STOP ? "STOP " : "",p.flags&CRUSH ? "CRUSH" : "");
            text(r,28,44,2,GOLD,"%s%s%s",p.flags&THROW ? "THROW " : "",
                 p.sweep ? "FILTER " : "",(p.mute || p.solo) ? "MIX" : "");
        } else text(r,24,30,3,TEXT,"TUMBLEFLY");
        for (int i=0; i<SCREENS; i++) {
            int x=220+i*85;
            text(r,x,34,2,u->screen==i ? MINT : MUTED,"%s",tabs[i]);
            if (u->screen==i) rect(r,x,60,74,4,MINT);
        }
        if (u->screen==MATRIX) matrix(u,r);
        else if (u->screen==SOURCE) source(u,r);
        else if (u->screen==BUS) bus_page(u,r,false);
        else if (u->screen==EXPORT) export_page(u,r);
        else sidebar(u,r,pos);
    }
    if (u->help) help(r,u->help_fx,u->screen==SOURCE ? u->song.source[u->track].param[SOURCE_TYPE] : 0,u->screen==BUS,false);
    else if (u->menu) overlay(u,r);
    else if ((!u->input_page || !u->sampler.work.thread) && !SDL_TICKS_PASSED(SDL_GetTicks(),u->message_until)) {
        int y=u->simple || u->keys || u->input_page || u->writer || u->notes || u->song.arrangement.length ? 642 : 28;
        rect(r,16,y-7,992,42,BG);
        text(r,32,y,3,GOLD,"%.*s",y==28 ? 47 : 53,u->message);
    } else if (u->keys || (!u->input_page && u->simple && u->page==HOME)) {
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
    indicators(u,r);
    hint_bar(u,r);
    SDL_RenderPresent(r);
}
