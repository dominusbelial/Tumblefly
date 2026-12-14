// SPDX-License-Identifier: GPL-3.0-or-later
// Shared geometry for both PLAY layouts, SOURCE and picker thumbnails.
static void springs(SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full, double time) {
    int n=p[MASSES], half=full ? 199 : 95, h=full ? 145 : 43;
    int radius=full ? 7 : n>16 ? 2 : 4;
    int pluck=1+((n-1)*p[PLUCK_POS]+50)/100, probe=1+((n-1)*p[PROBE_POS]+50)/100;
    SDL_Point wire[1+6*(MAX_MASSES+1)]={{x-half,y}};
    Discs dots={0}, hits={0};
    int count=1;
    rect(r,x-half,y,2*half,2,0x425677);
    for (int i=1; i<=n+1; i++) {
        double a=i*3.14159265/(n+1);
        double v=s ? s->mass[i] : .64*sin(a)*cos(3*a-4*time);
        int px=x-half+i*2*half/(n+1), py=y-(int)(h*fmax(-1,fmin(1,1.6*v)));
        SDL_Point prev=wire[count-1];
        for (int j=1; j<=6; j++) {
            int coil=j==6 ? 0 : (j%2 ? -1 : 1)*(full ? 4 : 2);
            wire[count++]=(SDL_Point){prev.x+(px-prev.x)*j/6,prev.y+(py-prev.y)*j/6+coil};
        }
        if (i>n) break;
        disc(&dots,px,py,radius);
        if (s && s->glow[i-1]>.04f) disc(&hits,px,py,radius+(int)(radius*s->glow[i-1]));
        if (full && i==pluck) rect(r,px-4,y-h-25,9,14,0xff99c7);
        if (full && i==probe) rect(r,px-4,y+h+12,9,14,MINT);
    }
    color(r,0x91bcff);
    SDL_RenderDrawLines(r,wire,count);
    rect(r,x-half-3,y-10,6,21,TEXT);
    rect(r,x+half-3,y-10,6,21,TEXT);
    paint(r,&dots,MINT);
    paint(r,&hits,GOLD);
    if (full) {
        text(r,52,560,2,0xff99c7,"PLUCK %d",pluck);
        text(r,236,560,2,MINT,"PROBE %d",probe);
        text(r,52,595,2,MUTED,"AIM LEFT / RIGHT THEN PLUCK UP / DOWN");
    }
}

static void magnets(SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full, double time) {
    int n=p[MAGNETS], scale=full ? 153 : 39, radius=full ? 27 : 8;
    Discs poles={0}, holes={0}, hits={0};
    for (int i=0; i<n; i++) {
        double a=i*6.283185307179586/n;
        int px=x+lround(scale*.56*sin(a)), py=y-lround(scale*.56*cos(a));
        disc(&poles,px,py,radius);
        disc(&holes,px,py,2*radius/3);
        if (s && s->glow[i]>.04f) disc(&hits,px,py,radius+(int)(radius*.4*s->glow[i]));
    }
    paint(r,&poles,0x91bcff);
    paint(r,&hits,GOLD);
    paint(r,&holes,BG);
    if (full) for (int i=0; i<n; i++) {
        double a=i*6.283185307179586/n;
        text(r,x-7+lround(scale*.56*sin(a)),y-10-lround(scale*.56*cos(a)),3,TEXT,"%d",i+1);
    }
    int count=s ? s->magnet.count : BOB_TRAIL;
    SDL_Point path[BOB_TRAIL+1];
    for (int i=0; i<=count; i++) {
        int k=((s ? s->magnet.head : 0)+BOB_TRAIL-count+i)%BOB_TRAIL;
        double a=time*3+(i-count)*.075;
        double u=s ? (i==count ? s->magnet.bob.x : s->magnet.trail[k][0]) : .85*cos(a);
        double v=s ? (i==count ? s->magnet.bob.y : s->magnet.trail[k][1]) : .84*sin(1.6*a);
        path[i]=(SDL_Point){x+lround(u*scale),y-lround(v*scale)};
    }
    const int ink[]={0x354867,0x49718c,0x55a6b2,MINT};
    for (int i=0; i<4; i++) {
        int start=i*count/4, end=(i+1)*count/4;
        if (start==end) continue;
        color(r,ink[i]);
        SDL_RenderDrawLines(r,path+start,end-start+1);
    }
    disc(&poles,path[count].x,path[count].y,full ? 12 : 5);
    paint(r,&poles,s && s->magnet.settled ? GOLD : MINT);
    if (full) {
        if (s) text(r,52,564,2,s->magnet.settled ? GOLD : TEXT,"%s MAGNET %d",
                    s->magnet.settled ? "SETTLED ON" : "NEAREST",1+s->magnet.nearest);
        text(r,52,595,2,MUTED,"STEER TO NUDGE / RELEASE TO REARM");
    }
}

static void sandpile(SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full, double time) {
    int n=p[GRID_SIZE], d=(full ? 350 : 104)/n, gap=full ? 3 : 1;
    int left=x-n*d/2, top=y-n*d/2;
    const int ink[]={0x26354c,0x405d88,0x649ed2,MINT,0xff99c7,GOLD};
    SDL_Rect cells[6][GRID_CELLS];
    int count[6]={0};
    int drop=s ? s->pile.drop : (n*n/2+n/2+(int)(time*5))%(n*n);
    for (int i=0; i<n*n; i++) {
        int v=s ? s->pile.sand[i] : (i*17+i/n+i*i/5+(int)(time*2))%4;
        int flash=s ? s->pile.flash[i] : i==drop ? 16 : 0;
        int c=flash ? (flash>8 ? 5 : 4) : v;
        cells[c][count[c]++]=(SDL_Rect){left+i%n*d,top+i/n*d,d-gap,d-gap};
    }
    for (int i=0; i<6; i++) if (count[i]) {
        color(r,ink[i]);
        SDL_RenderFillRects(r,cells[i],count[i]);
    }
    int size=d/3;
    rect(r,left+drop%n*d+size,top+drop/n*d+size,size,size,TEXT);
    if (full) {
        for (int i=0; i<4; i++) {
            rect(r,52+i*48,562,18,18,ink[i]);
            text(r,74+i*48,564,2,TEXT,"%d",i);
        }
        if (s) text(r,270,564,2,GOLD,"%d TOPPLES",s->pile.topples);
        text(r,52,595,2,MUTED,"STEER TO DROP FOUR GRAINS");
    }
}

static void force_scene(SDL_Renderer *r, int type, const int *p, const Scene *s, int x, int y, bool full, double time) {
    if (type==SPRING_CHAIN) springs(r,p,s,x,y,full,time);
    else if (type==MAGNET_PENDULUM) magnets(r,p,s,x,y,full,time);
    else sandpile(r,p,s,x,y,full,time);
}
