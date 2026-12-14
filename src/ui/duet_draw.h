// SPDX-License-Identifier: GPL-3.0-or-later
// Time traces and phase portrait share the exact same samples.
static void populations(SDL_Renderer *r, const Scene *s, int x, int y, bool full, double time) {
    int n=s ? s->chase.count : PLOT_POINTS;
    int w=full ? 408 : 112, h=full ? 144 : 92;
    // Keep low-amplitude cycles legible on SMALL. Both curves and both
    // axes use the same zoom around unit population.
    double span=.23;
    if (s) for (int k=0; k<2; k++) for (int i=0; i<n; i++)
        span=fmax(span,fabs(s->chase.plot[k][i]-.5));
    else span=.28;
    double zoom=.44/span;
    int left=x-(full ? 204 : 100), mid=y-(full ? 100 : 0);
    int side=full ? 186 : 82, cx=x+(full ? 0 : 61), cy=y+(full ? 90 : 0);
    SDL_Rect axes[]={{left,mid,w,1},{cx-side/2,cy,side,1},{cx,cy-side/2,1,side}};
    color(r,LINE);
    SDL_RenderFillRects(r,axes,3);
    SDL_Point trace[3][PLOT_POINTS];
    int ink[]={MINT,0xff99c7,0x91bcff};
    for (int i=0; i<n; i++) {
        int j=(PLOT_POINTS+(s ? s->chase.head : 0)-n+i)%PLOT_POINTS;
        double a=i*.08-time*2;
        double prey=s ? s->chase.plot[0][j] : .48+.25*sin(a);
        double hunters=s ? s->chase.plot[1][j] : .48-.25*cos(a);
        int px=left+w*i/(n>1 ? n-1 : 1);
        trace[0][i]=(SDL_Point){px,mid+(.5-prey)*h*zoom};
        trace[1][i]=(SDL_Point){px,mid+(.5-hunters)*h*zoom};
        trace[2][i]=(SDL_Point){cx+(prey-.5)*side*zoom,cy+(.5-hunters)*side*zoom};
    }
    for (int k=0; k<3 && n; k++) {
        color(r,ink[k]);
        if (n>1) SDL_RenderDrawLines(r,trace[k],n);
        float glow=s ? (k==2 ? fmaxf(s->glow[0],s->glow[1]) : s->glow[k]) : 0;
        SDL_Point last=trace[k][n-1];
        dot(r,last.x,last.y,(full ? 5 : 3)+glow*(full ? 7 : 3),glow>.1 ? GOLD : ink[k]);
    }
    if (full) {
        text(r,52,162,2,MINT,"PREY / HIGH");
        text(r,286,162,2,ink[1],"PREDATORS / LOW");
        text(r,52,358,2,ink[2],"PHASE");
        text(r,52,389,2,MINT,"X  PREY");
        text(r,52,414,2,ink[1],"Y  HUNTERS");
        text(r,52,564,2,MINT,"RIGHT  + PREY");
        text(r,286,564,2,ink[1],"LEFT  + PREDATORS");
        text(r,52,595,2,MUTED,"STEER THEN RELEASE TO REARM");
    }
}

static const char *const learn_modes[]={"LEARN","PLAY","LEARN+PLAY"};

static const char *markov_status(const int *p) {
    return p[LEARN_MODE]==RESPOND ? "BOTH" : learn_modes[p[LEARN_MODE]];
}

static void piano_roll(SDL_Renderer *r, const Source *src, const Scene *s, int x, int y, bool full, double time) {
    Prediction stopped={0};
    const Prediction *v=s ? &s->prediction : &stopped;
    if (!s && src) markov_view(src,&stopped);
    if (!src && !s) {
        // Illustrative thumbnail only, never installed in a song.
        stopped.count=ROLL_NOTES;
        for (int i=0; i<ROLL_NOTES; i++) stopped.roll[i]=0x9000+127+(3*i+(int)(time*5))%13;
        stopped.next[0]=134;
        stopped.next[1]=139;
        stopped.choices=2;
    }
    int w=full ? 348 : 166, h=full ? 250 : 84;
    int left=x-(full ? 204 : 98), top=y-h/2;
    int low=255, high=0, span=0;
    for (int i=0; i<v->count+v->choices; i++) {
        int key=i<v->count ? v->roll[i]&255 : v->next[i-v->count];
        if (key<low) low=key;
        if (key>high) high=key;
        if (i<v->count) span+=1+((v->roll[i]>>8)&15);
    }
    if (v->count && high-low<12) { low-=(12-high+low)/2; high=low+12; }
    SDL_Rect grid[10], notes[ROLL_NOTES], next[3];
    for (int k=0; k<=4; k++) {
        grid[2*k]=(SDL_Rect){left,top+h*k/4,w,1};
        grid[2*k+1]=(SDL_Rect){left+w*k/4,top,1,h};
    }
    color(r,LINE);
    SDL_RenderFillRects(r,grid,10);
    if (!v->count) {
        bool play=src && src->param[LEARN_MODE]==IMPROVISE;
        text(r,x-(full ? 150 : 72),y-7,full ? 3 : 2,MINT,"%s",play ? (full ? "USE LEARN FIRST" : "LEARN FIRST") :
             full ? "PLAY KEYS OR MIDI" : "KEYS OR MIDI");
    } else {
        int elapsed=0;
        for (int i=0; i<v->count; i++) {
            int word=v->roll[i], thick=(full ? 6 : 3)+(word>>12)/(full ? 2 : 5);
            elapsed+=1+((word>>8)&15);
            int py=top+(high-(word&255))*h/(high-low);
            int width=full ? 15 : 7;
            notes[i]=(SDL_Rect){left+(w-width)*elapsed/span,py-thick/2,width,thick};
        }
        color(r,MINT);
        SDL_RenderFillRects(r,notes,v->count);
        if (s && s->glow[0]>.05f) {
            SDL_Rect a=notes[v->count-1];
            int d=1+s->glow[0]*(full ? 6 : 3);
            rect(r,a.x-d,a.y-d,a.w+2*d,a.h+2*d,GOLD);
        }
        for (int i=0; i<v->choices; i++) {
            int py=top+(high-v->next[i])*h/(high-low);
            next[i]=(SDL_Rect){left+w+(full ? 14 : 6),py-(full ? 5 : 3),(full ? 38 : 22)-i*(full ? 10 : 6),full ? 11 : 6};
        }
        color(r,GOLD);
        if (v->choices) SDL_RenderFillRects(r,next,v->choices);
    }
    if (full) {
        text(r,52,170,2,MINT,"LAST NOTES");
        text(r,416,170,2,GOLD,"NEXT");
        text(r,52,535,3,TEXT,"%s",learn_modes[src->param[LEARN_MODE]]);
        text(r,288,537,2,MINT,"%d / %d NOTES",src->memory.count,src->param[LEARN_WINDOW]);
        text(r,52,590,2,v->surprise ? GOLD : MUTED,"X CLEAR   /   STEER FOR SURPRISE");
    }
}
