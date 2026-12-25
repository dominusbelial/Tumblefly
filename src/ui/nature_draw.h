// SPDX-License-Identifier: GPL-3.0-or-later
// Bolt, tide and slime paths. One colour is one batch, as in games_draw.h.
#define TURN 6.283185307179586

static void block(double x, double y, double w, double h) {
    if (shapes.n<(int)SDL_arraysize(shapes.run)) shapes.run[shapes.n++]=(SDL_Rect){lround(x),lround(y),lround(w),lround(h)};
}

// The part of a cloud below a height, so that it can fill up.
static void cloud(double x, double y, double z, double from) {
    static const double puff[][3]={{-1.5,.15,.62},{-.75,-.25,.85},{.2,-.45,1},{1.05,-.1,.8},{1.7,.2,.55},{0,.25,.7}};
    for (int k=0; k<(int)SDL_arraysize(puff); k++) {
        double px=x+z*puff[k][0], py=y+z*puff[k][1], radius=z*puff[k][2];
        for (int i=ceil(fmax(py-radius,from)); i<=py+radius && i<=y+.75*z; i++) {
            double w=sqrt(radius*radius-(i-py)*(i-py));
            run(px-w,px+w,i);
        }
    }
}

static void storm(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    static const int ink[]={0x4a5f94,0x91bcff,TEXT};
    double w=full ? 190 : 84, top=cy-(full ? 74 : 26), ground=cy+(full ? 136 : 48), z=full ? 41 : 17, sky=top-z*.35;
    float charge=s ? s->bolt.charge : .7f, flash=s ? s->bolt.flash : 0;
    Bolt b;
    bolt_build(&u->song,t,s ? s->bolt.number : 0,&b);
    cloud(cx,sky,z,-1e9);
    fill(r,0x34425c);
    if (charge>.01f) {
        cloud(cx,sky,z,sky+.75*z-2.2*z*charge);
        fill(r,flash>.3f ? TEXT : charge>.99f ? 0xb9c9ff : 0x7b8fc4);
    }
    // A step is bright for a moment after the leader has passed, and faint
    // until the bolt is over, so that it hangs on its cloud.
    for (int pass=0; pass<3; pass++) {
        double thick=(full ? 1.2 : .6)*(1+.7*pass);
        for (int i=0; i<b.count; i++) {
            const BoltNode *a=b.node+i, *from=a->parent>=0 ? b.node+a->parent : a;
            float light=s ? fmaxf(s->bolt.light[i],i<b.steps ? flash : .7f*flash) : i<b.steps ? .9f : .4f;
            if (s && s->bolt.at!=EMPTY && a->line<s->bolt.at) light=fmaxf(light,i<b.steps ? .3f : .1f);
            int shade=light>.55f ? 2 : light>.2f ? 1 : 0;
            if (light<.03f || shade!=pass) continue;
            double main=i<b.steps ? 1 : .6;
            if (a!=from) beam(cx+w*from->x,top+(ground-top)*from->y,cx+w*a->x,top+(ground-top)*a->y,thick*main,thick*main);
            round_shape(cx+w*a->x,top+(ground-top)*a->y,(full ? 4 : 1.8)*main*(.7+.5*light));
        }
        float light=s ? flash : .9f;
        if (light>.03f && (light>.55f ? 2 : light>.2f ? 1 : 0)==pass) {
            const BoltNode *a=b.node+b.steps-1;
            beam(cx+w*a->x,top+(ground-top)*a->y,cx+w*b.ground,ground,thick*1.3,thick*1.3);
        }
        fill(r,ink[pass]);
    }
    double wide=(full ? 205 : 90), glow=flash*(full ? 60 : 26);
    block(cx-wide,ground,2*wide,full ? 5 : 3);
    fill(r,0x5f7a4a);
    if (flash>.03f) {
        double x=cx+w*b.ground;
        block(fmax(cx-wide,x-glow),ground,fmin(cx+wide,x+glow)-fmax(cx-wide,x-glow),full ? 9 : 4);
        fill(r,GOLD);
    }
    if (!full) return;
    char label[40];
    bool small=small_ui(u);
    if (s && s->bolt.at!=EMPTY && s->bolt.at<b.steps) snprintf(label,sizeof label,s->bolt.called ? "CALLED BY THE STICK" : "THE BOLT RUNS DOWN");
    else snprintf(label,sizeof label,"CHARGE %d%%",(int)lroundf(100*charge));
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    snprintf(label,sizeof label,"BOLT %d / %d STEPS",1+(s ? s->bolt.number%10000 : 0),p[BOLT_STEPS]);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    int note[3], tint[3], n=p[BOLT_RETURN]==RETURN_CHORD ? 3 : p[BOLT_RETURN];
    float lit[3];
    for (int i=0; i<n; i++) {
        note[i]=bolt_note(&u->song,t,p[BOLT_RETURN]==RETURN_CHORD ? 2*i : i*scale_size(&u->song));
        tint[i]=0x91bcff;
        lit[i]=flash;
    }
    if (n) part_notes(u,r,note,lit,tint,n,3,530);
    else fight_text(u,r,52,546,430,ALIGN_LEFT,2,MUTED,"NO RETURN STROKE");
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,MUTED,"FLICK TO CALL THE BOLT");
}

static void tide_chart(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    static const double still[2]={0,0};
    const double *offset=s ? s->tide.offset : still;
    double bars=s ? s->tide.bars : .35*p[TIDE_MOON1];
    int w=full ? 410 : 184, h=full ? 236 : 96, left=cx-w/2, top=cy-h/2+(full ? 4 : 2), step=full ? 5 : 4, chart=full ? 276 : 124;
    double pole=left+chart*.24, span=2.2*p[TIDE_MOON1], half=h*.46, middle=top+h*.5;
    // The past is left of the pole, what comes is right of it.
    int columns=chart/step;
    double surface[64];
    for (int i=0; i<columns; i++) {
        double at=bars+(left+(i+.5)*step-pole)/chart*span;
        surface[i]=middle-half*tide_height(&u->song,t,at,offset);
        block(left+i*step,surface[i],step+2,top+h-surface[i]); // Overlap: the small layout rounds
    }
    fill(r,0x1d4468);
    for (int i=0; i<columns; i++) block(left+i*step,surface[i],step+2,full ? 4 : 2);
    fill(r,0x6fa8ff);
    double water=middle-half*(s ? s->tide.height : tide_height(&u->song,t,bars,offset)), thick=full ? 3 : 1.5;
    block(pole-thick,top-(full ? 6 : 2),2*thick,h+(full ? 6 : 2));
    fill(r,0xb08a62);
    for (int pass=0; pass<2; pass++) {
        for (int i=0; i<p[TIDE_MARKS]; i++) {
            float glow=s ? s->glow[i] : 0;
            if ((glow>.05f)!=(pass==1)) continue;
            double y=middle-half*tide_mark(p,i), arm=(full ? 11 : 5)*(1+1.4*glow);
            block(pole-arm,y-(full ? 2 : 1),2*arm,full ? 4 : 2);
        }
        fill(r,pass ? GOLD : 0xffb27a);
    }
    round_shape(pole,water,full ? 7 : 3.4);
    fill(r,TEXT);
    // Straight up a moon lifts the water most.
    double ex=left+chart+(w-chart)*.54, ey=middle, orbit[]={full ? 32 : 14,full ? 54 : 24};
    for (int k=0; k<2; k++) for (int i=0; i<32; i++) block(ex+orbit[k]*cos(TURN*i/32),ey+orbit[k]*sin(TURN*i/32),full ? 2 : 1,full ? 2 : 1);
    fill(r,0x45678c);
    round_shape(ex,ey,full ? 13 : 6);
    fill(r,0x4f9d8a);
    for (int k=0; k<2; k++) {
        double turn=TURN*(bars/p[TIDE_MOON1+k]+(k ? p[TIDE_PHASE]/16. : 0)+offset[k]), size=k ? sqrt(p[TIDE_PULL]*.01) : 1;
        round_shape(ex+orbit[k]*cos(turn),ey-orbit[k]*sin(turn),(full ? 3.5 : 1.8)+size*(full ? 5.5 : 2.4));
        fill(r,k ? 0xc5a4ff : 0xf4f1e6);
    }
    if (!full) return;
    char label[48];
    bool small=small_ui(u);
    int a=p[TIDE_MOON1], b=p[TIDE_MOON2];
    if (a==b || !p[TIDE_PULL]) snprintf(label,sizeof label,"EVERY TIDE IS THE SAME");
    else {
        snprintf(label,sizeof label,"SPRING EVERY %.3g BARS",(double)a*b/abs(a-b));
    }
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    snprintf(label,sizeof label,"WATER %d%% AND %s",(int)lround(50+50*(s ? s->tide.height : tide_height(&u->song,t,bars,offset))),
             s && s->tide.flow<0 ? "FALLING" : "RISING");
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    int note[TIDE_MARKS_MAX], tint[TIDE_MARKS_MAX];
    for (int i=0; i<p[TIDE_MARKS]; i++) { note[i]=tide_note(&u->song,t,i); tint[i]=0xffb27a; }
    int row=p[TIDE_MARKS]<6 ? p[TIDE_MARKS] : 6;
    part_notes(u,r,note,s ? s->glow : NULL,tint,row,6,row<p[TIDE_MARKS] ? 498 : 520);
    part_notes(u,r,note+row,s ? s->glow+row : NULL,tint,p[TIDE_MARKS]-row,6,550);
    bool held=s && s->tide.held;
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,held ? GOLD : MUTED,held ? "THE MOONS ARE MOVING" : "STICK MOVES THE MOONS");
}

static void slime_paths(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    static const int ink[]={0x26433a,0x3b6b47,0x74a647,0xd9e05a};
    double cw=full ? 26 : 11, ch=full ? 25 : 9.6, left=cx-cw*SLIME_W/2, top=cy-ch*SLIME_H/2+(full ? 2 : 3);
    int8_t x[SLIME_SPOTS_MAX], y[SLIME_SPOTS_MAX];
    if (s) { memcpy(x,s->slime.x,sizeof x); memcpy(y,s->slime.y,sizeof y); }
    else slime_spots(&u->song,t,x,y);
#define CELL_X(a) (left+((a)+.5)*cw)
#define CELL_Y(a) (top+((a)+.5)*ch)
    // The dish. Its holes are the grid.
    for (int j=0; j<SLIME_H; j++) for (int i=0; i<SLIME_W; i++) block(CELL_X(i),CELL_Y(j),full ? 2 : 1,full ? 2 : 1);
    fill(r,0x33415a);
    for (int k=0; s && k<4; k++) {
        for (int i=0; i<SLIME_CELLS; i++) {
            int v=s->slime.trail[i];
            if (v<14 || (v>200 ? 3 : v>130 ? 2 : v>65 ? 1 : 0)!=k) continue;
            // Three bars make a soft square that grows with the trail.
            double a=CELL_X(i%SLIME_W), b=CELL_Y(i/SLIME_W), size=.24+.34*v/255, px=cw*size, py=ch*size;
            block(a-px*.65,b-py,1.3*px,2*py);
            block(a-px,b-py*.6,2*px,1.2*py);
        }
        fill(r,ink[k]);
    }
    double size=full ? 10 : 4.6;
    int n=p[SLIME_SPOTS];
    for (int i=0; i<n; i++) {
        float light=s ? fmaxf(s->glow[i],s->slime.held==i ? 1 : 0) : 0;
        if (light>.05f) round_shape(CELL_X(x[i]),CELL_Y(y[i]),size*(1.2+.6*light));
    }
    fill(r,GOLD);
    for (int i=0; s && i<n; i++) if (s->slime.moved[i]>.05f && s->slime.held!=i) round_shape(CELL_X(x[i]),CELL_Y(y[i]),size*(1.1+.8*s->slime.moved[i]));
    fill(r,0xff99c7);
    for (int i=0; i<n; i++) {
        round_shape(CELL_X(x[i]),CELL_Y(y[i]),size);
        fill(r,ball_ink[i+1]);
    }
    for (int i=0; s && i<s->slime.count; i++) {
        double part=fmin(1,fmax(0,s->slime.part)), a=s->slime.forager[i].from_x, b=s->slime.forager[i].from_y;
        // Side by side, so that a group looks like one.
        double off=(i%3-1)*(full ? 4 : 1.6), up=(i/3%3-1)*(full ? 4 : 1.6);
        round_shape(CELL_X(a+(s->slime.forager[i].x-a)*part)+off,CELL_Y(b+(s->slime.forager[i].y-b)*part)+up,full ? 4 : 1.7);
    }
    fill(r,TEXT);
#undef CELL_X
#undef CELL_Y
    if (!full) return;
    char label[48], from[12], to[12];
    bool small=small_ui(u);
    int note[SLIME_SPOTS_MAX], tint[SLIME_SPOTS_MAX];
    for (int i=0; i<n; i++) { note[i]=slime_note(&u->song,t,i); tint[i]=ball_ink[i+1]; }
    if (s && s->slime.settled>0 && s->slime.a<n && s->slime.b<n) {
        pitch_name(from,sizeof from,&u->song,note[s->slime.a]);
        pitch_name(to,sizeof to,&u->song,note[s->slime.b]);
        snprintf(label,sizeof label,"BUSIEST %s TO %s",from,to);
    } else snprintf(label,sizeof label,"NO PATHS YET");
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    snprintf(label,sizeof label,"SETTLED %d%%",s ? (int)lroundf(100*s->slime.settled) : 0);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    if (p[SLIME_NOTES]) fight_text(u,r,52,546,430,ALIGN_LEFT,2,TEXT,"EVERY SPOT IS A DRUM");
    else part_notes(u,r,note,s ? s->glow : NULL,tint,n,n,530);
    bool held=s && s->slime.held!=EMPTY;
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,held ? GOLD : MUTED,held ? "STICK HOLDS THE FOOD" : "STICK MOVES THE FOOD");
}

static void nature_scene(const UI *u, SDL_Renderer *r, int t, const Scene *s, int x, int y, bool full) {
    const int *p=u->song.source[t].param;
    if (p[SOURCE_TYPE]==LIGHTNING) storm(u,r,t,p,s,x,y,full);
    else if (p[SOURCE_TYPE]==TIDES) tide_chart(u,r,t,p,s,x,y,full);
    else slime_paths(u,r,t,p,s,x,y,full);
}

// The picker shows a short loop that needs no engine.
static void nature_miniature(const UI *u, SDL_Renderer *r, int type, int t, const Scene *live, int x, int y, double time) {
    const int *p=u->song.source[t].param;
    static Scene demo;
    memset(&demo,0,sizeof demo);
    if (type==LIGHTNING) {
        Bolt b;
        double cycle=fmod(time,2.4), at=(cycle-1.2)*14;
        demo.bolt.number=(int)(time/2.4)%8;
        demo.bolt.charge=at<0 ? cycle/1.2 : fmax(0,1-at/p[BOLT_STEPS]);
        bolt_build(&u->song,t,demo.bolt.number,&b);
        for (int i=0; i<b.count; i++) if (at>=b.node[i].line) demo.bolt.light[i]=fmax(0,1-.14*(at-b.node[i].line));
        if (at>=b.steps) demo.bolt.flash=fmax(0,1-.2*(at-b.steps));
        storm(u,r,t,p,live ? live : time ? &demo : NULL,x,y,false);
    } else if (type==TIDES) {
        demo.tide.bars=time*p[TIDE_MOON1]*.16+.35*p[TIDE_MOON1];
        demo.tide.height=tide_height(&u->song,t,demo.tide.bars,demo.tide.offset);
        for (int i=0; i<p[TIDE_MARKS]; i++) demo.glow[i]=time ? fmax(0,1-9*fabs(tide_mark(p,i)-demo.tide.height)) : 0;
        tide_chart(u,r,t,p,live ? live : &demo,x,y,false);
    } else {
        int n=p[SLIME_SPOTS], count=n<4 ? n : 4;
        slime_spots(&u->song,t,demo.slime.x,demo.slime.y);
        demo.slime.held=EMPTY;
        demo.slime.count=4;
        // Four foragers go round the first spots on a finished trail.
        for (int i=0; i<count; i++) for (int k=0; k<=24; k++) {
            int to=(i+1)%count;
            double a=demo.slime.x[i]+(demo.slime.x[to]-demo.slime.x[i])*k/24., b=demo.slime.y[i]+(demo.slime.y[to]-demo.slime.y[i])*k/24.;
            demo.slime.trail[(int)lround(b)*SLIME_W+(int)lround(a)]=i ? 170 : 240;
        }
        for (int i=0; i<4; i++) {
            double way=fmod(time*.9+i*.31*count,count);
            int from=(int)way%count, to=(from+1)%count;
            double part=way-(int)way, a=demo.slime.x[from]+(demo.slime.x[to]-demo.slime.x[from])*part, b=demo.slime.y[from]+(demo.slime.y[to]-demo.slime.y[from])*part;
            demo.slime.forager[i].x=demo.slime.forager[i].from_x=lround(a);
            demo.slime.forager[i].y=demo.slime.forager[i].from_y=lround(b);
            if (time) demo.glow[from]=fmaxf(demo.glow[from],1-5*part);
        }
        slime_paths(u,r,t,p,live ? live : &demo,x,y,false);
    }
}
#undef TURN
