// SPDX-License-Identifier: GPL-3.0-or-later
// Included by draw.c to share the font, palette and SDL batching helpers.
static int tint_between(int a, int b, float t) {
    int c=0;
    for (int shift=0; shift<=16; shift+=8) {
        int x=(a>>shift)&255, y=(b>>shift)&255;
        c|=(int)(x+(y-x)*t+.5f)<<shift;
    }
    return c;
}

// Keep stops in track order even when a part rests. Brightness follows
// its existing peak meter, frequency and height always follow the master.
static int view_colour(const UI *u, float position) {
    int stops[TRACKS], n=0;
    for (int t=0; t<TRACKS; t++) if (track_enabled(&u->song,t)) {
        float glow=fminf(1,sqrtf(u->meter[t]));
        stops[n++]=tint_between(accents[t],TEXT,.28f*glow);
    }
    if (!n) stops[n++]=MINT;
    if (n==1) stops[n++]=BLUE;
    float x=position*(n-1);
    int i=x;
    return i>=n-1 ? stops[n-1] : tint_between(stops[i],stops[i+1],x-i);
}

static void frequencies(SDL_Renderer *r, SDL_Rect box) {
    const char *label[]={"31","63","125","250","500","1K","2K","4K","8K","16K"};
    for (int i=0; i<10; i++) {
        int x=box.x+(6*i+1)*box.w/(2*VIEW_BANDS);
        text_fit(r,x-21,box.y+box.h+6,42,2,MUTED,ALIGN_CENTRE,label[i]);
    }
}

// The app renderer owns a streaming texture for its lifetime. Offscreen
// renderers (e.g. screenshots) need an independent one.
static SDL_Texture *view_texture(SDL_Renderer *r) {
    if (r==picker_owner && view_grid) return view_grid;
    return SDL_CreateTexture(r,SDL_PIXELFORMAT_ARGB8888,SDL_TEXTUREACCESS_STREAMING,FREQS,HISTORY_ROWS);
}

static void equaliser(const UI *u, SDL_Renderer *r, SDL_Rect b) {
    const Analysis *a=&u->view.analysis;
    int gap=small_ui(u) ? 3 : 5, step=small_ui(u) ? 8 : 12;
    int total=(b.h-6)/step, rows=total*4/5, base=b.y+rows*step+5;
    SDL_Rect src={0,0,VIEW_BANDS,total}, dst={b.x,b.y+5,b.w,total*step};
    SDL_Rect gaps[HISTORY_ROWS+VIEW_BANDS+1], caps[VIEW_BANDS];
    int n=0;
    SDL_Texture *tex=view_texture(r);
    void *pixels;
    int pitch;
    // Each LED is one texel. Batch the dark grid and the peak caps
    // separately to keep costs independent of the number of lit segments.
    if (tex && !SDL_LockTexture(tex,&src,&pixels,&pitch)) {
        for (int i=0; i<VIEW_BANDS; i++) {
            int ink=view_colour(u,i/(VIEW_BANDS-1.f));
            int lit=lroundf(a->level[i]*rows), cap=lroundf(a->cap[i]*rows);
            for (int j=0; j<total; j++) {
                int y=rows-j-1;
                int c;
                if (y<0) {
                    float depth=(-y-1.f)/(total-rows);
                    c=tint_between(BG,ink,depth*rows<lit ? .35f*(1-depth) : 0);
                } else if (y>=lit) c=tint_between(BG,ink,.065f);
                else if (y==lit-1) c=tint_between(ink,TEXT,.42f);
                else c=tint_between(BG,ink,.65f+.2f*y/rows+.15f*u->view.pulse);
                Uint32 *line=(Uint32 *)((Uint8 *)pixels+pitch*j);
                line[i]=0xff000000u|c;
            }
            int x=b.x+i*b.w/VIEW_BANDS;
            if (cap) caps[n++]=(SDL_Rect){x+gap/2,base-cap*step-5,b.w/VIEW_BANDS-gap,3};
        }
        SDL_UnlockTexture(tex);
        SDL_RenderCopy(r,tex,&src,&dst);
        for (int i=0; i<total; i++)
            gaps[i]=(SDL_Rect){b.x,dst.y+(i+1)*step-2,b.w,i<rows ? 2 : 4};
        for (int i=0; i<=VIEW_BANDS; i++)
            gaps[total+i]=(SDL_Rect){b.x+i*b.w/VIEW_BANDS-gap/2,dst.y,gap,dst.h};
        color(r,BG);
        SDL_RenderFillRects(r,gaps,total+VIEW_BANDS+1);
        color(r,TEXT);
        if (n) SDL_RenderFillRects(r,caps,n);
    }
    if (tex && tex!=view_grid) SDL_DestroyTexture(tex);
    frequencies(r,b);
}

static void waterfall(const UI *u, SDL_Renderer *r, SDL_Rect b) {
    const Analysis *a=&u->view.analysis;
    const int ramp[]={BG,0x1b2850,0x414ba0,BLUE,MINT,GOLD,0xff9985,TEXT};
    Uint32 lut[256];
    for (int i=0; i<256; i++) {
        float f=i*7.f/256;
        int j=f;
        lut[i]=0xff000000u|tint_between(ramp[j],ramp[j+1],f-j);
    }
    // One low-resolution image instead of a draw call per time/frequency
    // cell. Oldest at top. A narrow cursor marks the newest spectrum.
    SDL_Texture *tex=view_texture(r);
    // Align the first and last bins with the octave labels.
    SDL_Rect plot=b;
    plot.x+=b.w/(2*VIEW_BANDS);
    plot.w-=2*(plot.x-b.x);
    void *pixels;
    int pitch;
    if (tex && !SDL_LockTexture(tex,NULL,&pixels,&pitch)) {
        for (int y=0; y<HISTORY_ROWS; y++) {
            Uint32 *line=(Uint32 *)((Uint8 *)pixels+pitch*y);
            const unsigned char *src=a->waterfall[(y+a->row)%HISTORY_ROWS];
            for (int i=0; i<FREQS; i++) line[i]=lut[src[i]];
        }
        SDL_UnlockTexture(tex);
        SDL_RenderCopy(r,tex,NULL,&plot);
    }
    if (tex && tex!=view_grid) SDL_DestroyTexture(tex);
    rect(r,plot.x,plot.y+plot.h-2,plot.w,2,tint_between(LINE,MINT,.3f+.7f*u->view.pulse));
    frequencies(r,b);
}

static void scope(const UI *u, SDL_Renderer *r, SDL_Rect b) {
    const Analysis *a=&u->view.analysis;
    int radius=(b.h<b.w/2 ? b.h : b.w/2)/2-6;
    int cx=b.x+3*b.w/4, cy=b.y+b.h/2, mid=b.x+b.w/4, half=b.w/4-12;
    int grid=tint_between(LINE,BLUE,.22f*u->view.pulse);
    SDL_Point arc[129];
    for (int i=0; i<=128; i++) arc[i]=ellipse(cx,cy,radius,1,i/128.);
    color(r,grid);
    SDL_RenderDrawLines(r,arc,129);
    for (int i=-4; i<=4; i++) {
        int x=mid+i*half/4, y=cy+i*radius/4;
        color(r,i ? PANEL : grid);
        SDL_RenderDrawLine(r,x,cy-radius,x,cy+radius);
        SDL_RenderDrawLine(r,mid-half,y,mid+half,y);
    }
    color(r,grid);
    SDL_RenderDrawLine(r,cx-radius,cy,cx+radius,cy);
    SDL_RenderDrawLine(r,cx,cy-radius,cx,cy+radius);
    int d=radius*.707f;
    for (int i=-1; i<=1; i+=2) SDL_RenderDrawLine(r,cx-d,cy+i*d,cx+d,cy-i*d);
    for (int age=TRAILS-1; age>=0; age--) {
        const float (*trace)[2]=a->trace[(a->trace_at+TRAILS-1-age)%TRAILS];
        SDL_Point points[3][TRACE_LEN];
        float peak=.2f;
        for (int i=0; i<TRACE_LEN; i++)
            peak=fmaxf(peak,fabsf(trace[i][0])+fabsf(trace[i][1]));
        float gain=.95f*radius/peak;
        for (int i=0; i<TRACE_LEN; i++) {
            float x=gain*trace[i][0], y=gain*trace[i][1];
            int time=mid-half+i*2*half/(TRACE_LEN-1);
            points[0][i]=(SDL_Point){time,cy-lroundf(y-x)};
            points[1][i]=(SDL_Point){time,cy-lroundf(y+x)};
            points[2][i]=(SDL_Point){cx+lroundf(x),cy-lroundf(y)};
        }
        const int ink[]={MINT,0xff99c7,MINT};
        const float fade[]={1,.42f,.25f,.15f,.08f};
        for (int j=0; j<3; j++) {
            color(r,tint_between(BG,ink[j],fade[age]));
            SDL_RenderDrawLines(r,points[j],TRACE_LEN);
            if (!age) {
                for (int i=0; i<TRACE_LEN; i++) points[j][i].y++;
                SDL_RenderDrawLines(r,points[j],TRACE_LEN);
            }
        }
    }
    int y=b.y+b.h+6;
    text(r,mid-68,y,2,MINT,"LEFT");
    text(r,mid+10,y,2,0xff99c7,"RIGHT");
    text(r,cx-59,y,2,BLUE,"SIDE / MID");
}

static void orbit(const UI *u, SDL_Renderer *r, SDL_Rect b) {
    const View *v=&u->view;
    const Analysis *a=&v->analysis;
    int x=b.x+b.w/2, y=b.y+b.h/2, size=b.h/2-3;
    float pulse=v->pulse, time=v->now*.001f;
    // Mirror the log spectrum about the vertical axis. Keep the centre
    // open for the orbits and let the bass push out the lower edge.
    for (int i=0; i<VIEW_BANDS; i++) {
        int ink=view_colour(u,i/(VIEW_BANDS-1.f));
        float inner=.63f+pulse*.025f, outer=inner+.025f+.30f*a->level[i];
        SDL_Rect points[8];
        int n=0;
        for (int side=-1; side<=1; side+=2) for (int j=0; j<4; j++) {
            double phase=.75+side*(i+(j+.5)/4)/(2*VIEW_BANDS);
            SDL_Point p=ellipse(x,y,inner*size,1,phase);
            SDL_Point q=ellipse(x,y,outer*size,1,phase);
            color(r,tint_between(BG,ink,j==0 ? .32f : .92f));
            SDL_RenderDrawLine(r,p.x,p.y,q.x,q.y);
            if (a->cap[i]>0) {
                SDL_Point cap=ellipse(x,y,(inner+.025f+.30f*a->cap[i])*size,1,phase);
                points[n++]=(SDL_Rect){cap.x-1,cap.y-1,3,3};
            }
        }
        color(r,ink);
        if (n) SDL_RenderFillRects(r,points,n);
    }
    int tracks=0;
    for (int i=0; i<TRACKS; i++) tracks+=track_enabled(&u->song,i);
    int ring=0;
    for (int t=0; t<TRACKS; t++) if (track_enabled(&u->song,t)) {
        float level=fminf(1,sqrtf(u->meter[t]));
        float radius=size*(.12f+.47f*(ring++ + .55f+.4f*level)/tracks);
        float phase=t*.382f+time*(t%2 ? -.08f : .10f)/(1+.15f*t);
        SDL_Point path[129];
        for (int j=0; j<=128; j++) path[j]=ellipse(x,y,radius,1,phase+j/128.);
        int ink=accents[t];
        color(r,tint_between(BG,ink,.21f+.38f*level));
        SDL_RenderDrawLines(r,path,129);
        for (int j=0; j<6; j++) {
            color(r,tint_between(BG,ink,.35f+.13f*j));
            SDL_RenderDrawLines(r,path+104+j*4,5);
        }
        int rad=size*(.016f+.019f*level);
        dot(r,path[0].x,path[0].y,rad+3,tint_between(BG,ink,.3f));
        dot(r,path[0].x,path[0].y,rad,ink);
        dot(r,path[0].x,path[0].y,rad/2,TEXT);
    }
    for (int i=5; i>0; i--)
        dot(r,x,y,size*(.027f+.016f*i+.036f*pulse),tint_between(BG,GOLD,1.f/(i*i)));
}

static void view_idle(const UI *u, SDL_Renderer *r, SDL_Rect b) {
    int z=small_ui(u) ? 3 : 4, mid=b.y+b.h/2;
    float t=u->view.now*.001f;
    for (int i=0; i<VIEW_BANDS; i++) {
        int x=b.x+(2*i+1)*b.w/(2*VIEW_BANDS);
        int ink=view_colour(u,i/(VIEW_BANDS-1.f));
        rect(r,x-b.w/(2*VIEW_BANDS)+3,b.y+b.h-z,b.w/VIEW_BANDS-6,z,tint_between(BG,ink,.35f));
        float drift=sinf(t*.84f+i*.35f);
        dot(r,x,mid+z*(12+drift*3),z-1,tint_between(BG,ink,.55f+.25f*drift));
    }
    text_fit(r,b.x,mid-6*z,b.w,z,tint_between(BLUE,MINT,.5f+.5f*sinf(t)),ALIGN_CENTRE,"PRESS START");
}

static bool view_full(const UI *u) {
    return u->screen==VIEW && stick_home(u) && u->view.fullscreen &&
           SDL_TICKS_PASSED(u->view.now,u->view.reveal);
}

static void view_page(const UI *u, SDL_Renderer *r) {
    const View *v=&u->view;
    bool small=small_ui(u), full=view_full(u);
    int w=small ? 640 : 1024, pad=small ? 16 : 26;
    int top=full ? pad : small ? 73 : 101;
    int bottom=full ? (small ? 435 : 705) : (small ? 412 : 664);
    ui_canvas(r,small);
    color(r,BG);
    SDL_RenderClear(r);
    const char *names[]={"EQ","WATERFALL","SCOPE","ORBIT"};
    int mode=u->prefs.view_mode;
    char file[20], label[64], key[64];
    const char *song=*u->song.title ? u->song.title : u->active_file==EMPTY ? "AUTOSAVE" : file_label(u->active_file,file,sizeof file);
    bool tight=mode==VIEW_WATERFALL && !*u->song.title && (u->active_file==CALLS_FILE || u->active_file==RONDO_FILE || u->active_file==GOLDBERG_FILE ||
                  (u->active_file>=ZUMBA_FILE && u->active_file<=ZUMBA_START_FILE) || u->active_file==TUTORIAL2_FILE || u->active_file==TUTORIAL3_FILE ||
                  u->active_file==TUTORIAL4_FILE);
    snprintf(label,sizeof label,tight ? "%s/%s" : "%s / %s",names[mode],song);
    text_fit(r,pad,top,246,2,MINT,ALIGN_LEFT,label);
    const Song *s=&u->song;
    snprintf(key,sizeof key,"%s %s",chord_pitch[s->root%12],
             degree_mode(&s->tuning) ? tuning_name[s->tuning.id] : scale_info[s->scale].name);
    char chord[32]="-";
    if (s->progression.count) {
        int i=u->playing && (unsigned)u->live.chord<(unsigned)s->progression.count ? u->live.chord : 0;
        chord_label(chord,s->root,s->progression.chord[i],false);
    }
    if (full) {
        int bpm=u->playing && u->live.position>>16 ? (int)(u->live.position>>16) : s->bpm;
        snprintf(label,sizeof label,"%s  %d BPM",u->playing ? "PLAY" : "STOP",bpm);
        text_fit(r,260,top,w-410,2,TEXT,ALIGN_CENTRE,label);
        text_fit(r,pad,bottom+14,w/2-pad,2,BLUE,ALIGN_LEFT,key);
        snprintf(label,sizeof label,"CHORD %s   SCENE %c",chord,s->arrangement.length ? 'A'+u->letter : '-');
        text_fit(r,w/2,bottom+14,w/2-pad,2,GOLD,ALIGN_RIGHT,label);
    } else text_fit(r,266,top,w-416,2,BLUE,ALIGN_CENTRE,key);
    // NEXT borrows the header chord slot while a scene is queued.
    bool cue=!full && u->playing && s->progression.count &&
             (unsigned)u->live.queued<(unsigned)s->arrangement.length;
    snprintf(label,sizeof label,"%d.%d%s%s",v->bar ? v->bar : 1,v->beat ? v->beat : 1,
             cue ? " " : "",cue ? chord : "");
    text_fit(r,w-146,top,146-pad,2,GOLD,ALIGN_RIGHT,label);
    int y=top+(small ? 34 : 42);
    const Caption *tip=playing_caption(u);
    if (tip && !v->fullscreen) {
        for (int i=0; i<2; i++) caption_line(r,pad,y+18*i,2,tip->line[i]);
        y+=40;
    }
    SDL_Rect b={pad+8,y,w-2*pad-16,bottom-y-24};
    if (!v->active) view_idle(u,r,b);
    else if (mode==VIEW_EQ) equaliser(u,r,b);
    else if (mode==VIEW_WATERFALL) waterfall(u,r,b);
    else if (mode==VIEW_SCOPE) scope(u,r,b);
    else { b.h+=24; orbit(u,r,b); }
    if (!full) hint_bar(u,r);
}
