// SPDX-License-Identifier: GPL-3.0-or-later
// Shared by PLAY, SOURCE and the illustrative source picker.
static void bouncing_balls(SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full) {
    int half=full ? 198 : 86, h=full ? 153 : 39, radius=full ? 13 : 6;
    int tilt=h*p[FLOOR_TILT]/500, n=p[FLOOR_TILT] ? p[FLOOR_ZONES] : 1;
    Discs balls={0}, hits={0};
    SDL_Point centre[4];
    for (int j=0; j<n; j++) {
        int a=2*half*j/n-half, b=2*half*(j+1)/n-half;
        int floor=y+h;
        color(r,j%2 ? 0x91bcff : MINT);
        for (int k=0; k<3; k++)
            SDL_RenderDrawLine(r,x+a+2,floor+k+tilt*a/half,x+b-2,floor+k+tilt*b/half);
        if (full && n>1) text(r,x+(a+b)/2-12,floor+tilt*(a+b)/(2*half)+16,2,MUTED,"+%d",j);
    }
    for (int i=0; i<p[BALL_COUNT]; i++) {
        double u=s ? s->x[i] : (i+.5)/p[BALL_COUNT], v=s ? s->y[i] : 1-i*.17;
        int dx=(2*u-1)*(half-radius), floor=y+h+tilt*dx/half;
        int cy=floor-radius-(int)(1.64*h*fmin(1,v));
        centre[i]=(SDL_Point){x+dx,cy};
        disc(&balls,x+dx,cy,radius);
        if (s && s->glow[i]>0) {
            disc(&hits,x+dx,floor,(int)(radius*s->glow[i])+2);
            disc(&hits,x+dx,cy,radius-1);
        }
    }
    paint(r,&balls,0x91bcff);
    paint(r,&hits,GOLD);
    if (full) {
        for (int i=0; i<p[BALL_COUNT]; i++) {
            text(r,centre[i].x-5,centre[i].y-7,2,BG,"%d",i+1);
            text(r,52+104*i,582,2,i%2 ? TEXT : MINT,"%d / +%d",i+1,p[BALL_1+i]);
        }
        text(r,52,608,2,MUTED,"STEER DOWN TO THROW / SIDE TO AIM");
    }
}

static void map_plot(SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full) {
    // Precompute attractor samples once. Deduplicate fixed points and
    // periodic windows at each resolution before submitting a single batch.
    enum { COLS=96, SAMPLES_PER_COL=20 };
    static float branches[COLS][SAMPLES_PER_COL];
    static bool ready;
    if (!ready) {
        for (int i=0; i<COLS; i++) {
            double a=.213, b=2.8+1.2*i/(COLS-1);
            for (int j=-128; j<SAMPLES_PER_COL; j++) {
                a=b*a*(1-a);
                if (j>=0) branches[i][j]=a;
            }
        }
        ready=true;
    }
    double b=s ? s->map.r : p[MAP_R]*.001;
    int size=full ? 198 : 86, left=x-size-8, right=x+8, base=y+size/2;
    int ink=s && s->glow[0]>.3f ? GOLD : MINT;
    SDL_Rect dots[COLS*SAMPLES_PER_COL];
    int n=0;
    for (int i=0; i<COLS; i++) {
        bool seen[200]={0};
        for (int j=0; j<SAMPLES_PER_COL; j++) {
            int v=branches[i][j]*size;
            if (seen[v]) continue;
            seen[v]=true;
            dots[n++]=(SDL_Rect){left+i*size/(COLS-1),base-v,full ? 2 : 1,full ? 2 : 1};
        }
    }
    rect(r,left,base-size,size,size,BG);
    rect(r,right,base-size,size,size,BG);
    color(r,0x91bcff);
    SDL_RenderFillRects(r,dots,n);
    rect(r,left+(int)((b-2.8)*size/1.2),base-size,2,size,ink);
    SDL_Point curve[65];
    for (int i=0; i<=64; i++) {
        double u=i/64.;
        curve[i]=(SDL_Point){right+u*size,base-b*u*(1-u)*size};
    }
    color(r,0x667b97);
    SDL_RenderDrawLine(r,right,base,right+size,base-size);
    color(r,0x91bcff);
    SDL_RenderDrawLines(r,curve,65);
    if (s && s->map.n>1) {
        SDL_Point web[2*MAP_HISTORY];
        int count=0;
        for (int i=s->map.n-1; i>=0; i--) {
            int v=s->map.x[i]*size;
            if (i<s->map.n-1) web[count++]=(SDL_Point){right+(int)(s->map.x[i+1]*size),base-v};
            web[count++]=(SDL_Point){right+v,base-v};
        }
        color(r,ink);
        SDL_RenderDrawLines(r,web,count);
        dot(r,web[count-1].x,web[count-1].y,full ? 5 : 3,GOLD);
    }
    if (full) {
        text(r,left,214,2,MUTED,"BIFURCATION");
        text(r,right,214,2,MUTED,"COBWEB");
        text(r,left,478,2,TEXT,"2.8         4.0");
        text(r,left,543,3,ink,"R %.3f",b);
        if (s && s->map.period) text(r,right,543,3,TEXT,"PERIOD %d",s->map.period);
        else text(r,right,543,2,TEXT,"NO CYCLE YET");
        text(r,52,588,2,MUTED,"STEER LEFT / RIGHT TO SWEEP R");
    }
}

static void cell_plot(SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full) {
    int w=p[CELL_WIDTH], dx=(full ? 416 : 192)/w, dy=full ? 15 : 4;
    SDL_Rect cells[ROW_HISTORY*32];
    int n=0;
    uint32_t row=1u<<(w/2);
    x-=w*dx/2;
    y+=dy*ROW_HISTORY/2;
    for (int j=ROW_HISTORY-1; j>=0; j--) {
        if (s) row=s->ca.row[j];
        for (int i=0; i<w; i++) if (row&(1u<<i))
            cells[n++]=(SDL_Rect){x+dx*i,y-(j+1)*dy,dx-1,dy-1};
        if (!s) row=cell_next(row,w,p[CELL_RULE],p[CELL_WRAP]);
    }
    color(r,0x6986bb);
    SDL_RenderFillRects(r,cells,n);
    if (s) {
        n=0;
        for (int i=0; i<w; i++) if (s->ca.hits&(1u<<i))
            cells[n++]=(SDL_Rect){x+dx*i,y-dy,dx-1,dy};
        color(r,s->glow[0]>.15f ? GOLD : MINT);
        SDL_RenderFillRects(r,cells,n);
    }
    rect(r,x,y+2,w*dx-1,2,MINT);
    if (full) {
        text(r,52,562,2,TEXT,"RULE %d   %d CELLS   %d%% LIVE",p[CELL_RULE],w,s ? (int)(100*s->ca.density) : 0);
        text(r,52,592,2,MUTED,"X ON SEED KEEPS THE CURRENT ROW");
    }
}

static void model_scene(SDL_Renderer *r, int type, const int *p, const Scene *s, int x, int y, bool full) {
    if (type>=SPRING_CHAIN) { force_scene(r,type,p,s,x,y,full,0); return; }
    if (type==BOUNCING_BALL) bouncing_balls(r,p,s,x,y,full);
    else if (type==LOGISTIC) map_plot(r,p,s,x,y,full);
    else cell_plot(r,p,s,x,y,full);
}

static void model_miniature(SDL_Renderer *r, int type, const int *p, int x, int y, double time) {
    if (type>=SPRING_CHAIN) { force_scene(r,type,p,NULL,x,y,false,time); return; }
    Scene demo={0};
    if (type==BOUNCING_BALL) {
        for (int i=0; i<p[BALL_COUNT]; i++) {
            double u=fmod(time*.85+i*.31,1.);
            demo.x[i]=(i+.5)/p[BALL_COUNT];
            demo.y[i]=4*u*(1-u);
            demo.glow[i]=u<.13;
        }
    } else if (type==LOGISTIC) {
        demo.map.r=3.6+.36*sin(time);
        demo.map.n=MAP_HISTORY;
        demo.map.x[MAP_HISTORY-1]=.23;
        for (int i=MAP_HISTORY-2; i>=0; i--) {
            double a=demo.map.x[i+1];
            demo.map.x[i]=demo.map.r*a*(1-a);
        }
    } else {
        int w=p[CELL_WIDTH];
        uint32_t row=1u<<(w/2);
        for (int j=ROW_HISTORY-1+(int)(time*6)%24; j>=0; j--) {
            if (j<ROW_HISTORY) demo.ca.row[j]=row;
            row=cell_next(row,w,p[CELL_RULE],p[CELL_WRAP]);
        }
        demo.ca.hits=demo.ca.row[0];
    }
    model_scene(r,type,p,&demo,x,y,false);
}
