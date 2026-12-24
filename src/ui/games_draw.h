// SPDX-License-Identifier: GPL-3.0-or-later
// Marble run, billiard table and drum skin, made of the same filled shapes as
// the machines: one colour is one batch.
static const char *const mark_layout[]={"LINE","RING","SPIRAL","SCATTERED"};
static const int ball_ink[CUE_MAX]={0xf4f1e6,0xffd166,0x6fa8ff,0xff6b6b,0xc5a4ff,0xffa14a,0x5fd38d,0xd98ca6,0x9fb3c8,0x7defd0};

// Notes of the parts in one or two lines under the picture.
static void part_notes(const UI *u, SDL_Renderer *r, const int *note, const float *glow, const int *ink, int n, int columns, int y) {
    int w=430/columns;
    for (int i=0; i<n; i++) {
        char label[12];
        pitch_name(label,sizeof label,&u->song,note[i]);
        int x=52+i%columns*w, line=y+i/columns*42;
        bool lit=glow && glow[i]>.1f;
        rect(r,x,line,w-8,lit ? 10 : 5,lit ? GOLD : ink[i]);
        fight_text(u,r,x,line+16,w-6,ALIGN_LEFT,2,lit ? GOLD : TEXT,label);
    }
}

static void marble_run(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    int rows=p[RUN_ROWS], w=full ? 400 : 180, h=full ? 190 : 72, deep=full ? 74 : 26;
    double dx=w/(double)(rows+1), dy=h/(double)rows, top=cy-(full ? 128 : 48), size=fmin(dx*.34,dy*.42);
    double chute=p[RUN_CHUTE] ? deep/(double)(p[RUN_CHUTE]*rows) : 0;
    uint32_t set=s ? s->run.set : marble_ways(&u->song,t);
#define SPOT_X(row,col) (cx+(2*(col)-(row))*dx*.5)
#define SPOT_Y(row) (top+(row)*dy)
    // The paths, then the chutes: each exit to the right has a longer one.
    double thin=full ? .8 : .4;
    for (int i=0; i<rows; i++) for (int j=0; j<=i; j++) for (int side=0; side<2; side++)
        beam(SPOT_X(i,j),SPOT_Y(i),SPOT_X(i+1,j+side),SPOT_Y(i+1),thin,thin);
    for (int j=0; j<=rows; j++) for (int side=-1; side<2; side+=2) {
        double x=SPOT_X(rows,j)+side*dx*.2;
        beam(x,SPOT_Y(rows),x,SPOT_Y(rows)+chute*p[RUN_CHUTE]*j+(full ? 8 : 4),thin,thin);
    }
    fill(r,0x45678c);
    // A switch is a paddle that sends the marble to its lower end.
    for (int pass=0; pass<2; pass++) {
        for (int i=0; i<rows; i++) for (int j=0; j<=i; j++) {
            int k=i*(i+1)/2+j, way=set>>k&1 ? 1 : -1;
            bool lit=s && s->run.light[k]>.05f;
            if (lit!=(pass==1)) continue;
            double x=SPOT_X(i,j), y=SPOT_Y(i), thick=full ? 3.5 : 1.5;
            beam(x-way*size,y-size*.6,x+way*size,y+size*.6,thick*.6,thick);
            round_shape(x,y,thick+(full ? 1.5 : .8));
        }
        fill(r,pass ? GOLD : MINT);
    }
    for (int pass=0; pass<2; pass++) {
        for (int j=0; j<=rows; j++) {
            bool lit=s && s->glow[j]>.05f;
            if (lit!=(pass==1)) continue;
            double y=SPOT_Y(rows)+chute*p[RUN_CHUTE]*j+(full ? 9 : 4), wide=dx*(lit ? .34 : .25);
            for (int k=0; k<(full ? 6 : 3)+(lit ? 3 : 0); k++) run(SPOT_X(rows,j)-wide,SPOT_X(rows,j)+wide,lround(y)+k);
        }
        fill(r,pass ? GOLD : 0xc5a4ff);
    }
    for (int i=0; s && i<s->run.number; i++) {
        Marble a=s->run.marble[i];
        double x=SPOT_X(rows,a.col), y=SPOT_Y(rows)+(a.row-rows+s->run.part)*chute;
        if (a.row<rows) {
            double from=SPOT_X(a.row,a.col-a.side), f=s->run.part;
            x=from+(SPOT_X(a.row+1,a.col)-from)*f;
            y=SPOT_Y(a.row)+dy*f*(.6+.4*f);
        }
        round_shape(x,y-(full ? 5 : 2),full ? 7 : 3.2);
    }
    fill(r,TEXT);
#undef SPOT_X
#undef SPOT_Y
    if (!full) return;
    char label[48], bars[16];
    int period=marble_period(p), note[RUN_ROWS_MAX+1], ink[RUN_ROWS_MAX+1];
    bool small=small_ui(u);
    snprintf(bars,sizeof bars,"%.2f",marble_bars(&u->song,t));
    for (char *c=bars+strlen(bars)-1; *c=='0' || *c=='.'; c--) { bool dot=*c=='.'; *c=0; if (dot) break; }
    snprintf(label,sizeof label,"BACK IN %s BAR%s",bars,strcmp(bars,"1") ? "S" : "");
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    if (s) snprintf(label,sizeof label,"MARBLE %d OF %d",s->run.count ? s->run.count : period,period);
    else snprintf(label,sizeof label,"AFTER %d MARBLES",period);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    for (int i=0; i<=rows; i++) { note[i]=marble_note(&u->song,t,i); ink[i]=0xc5a4ff; }
    if (p[RUN_NOTES]==RUN_DRUMS) fight_text(u,r,52,546,430,ALIGN_LEFT,2,TEXT,"EVERY EXIT IS A DRUM");
    else part_notes(u,r,note,s ? s->glow : NULL,ink,rows+1,rows+1,530);
    bool drop=s && s->run.drop>.05f;
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,drop ? GOLD : MUTED,drop ? "ONE MORE MARBLE" : "UP DROPS / OTHERS FLIP");
}

static void billiard_table(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    double z=full ? 200 : 92, left=cx-z, top=cy-z/2-(full ? 12 : -3), rail=full ? 11 : 5;
    double x[CUE_MAX], y[CUE_MAX], aim, power;
    int n=s ? s->cue.count : p[CUE_BALLS];
    if (s) {
        for (int i=0; i<n; i++) { x[i]=s->cue.x[i]; y[i]=s->cue.y[i]; }
        aim=s->cue.aim; power=s->cue.power;
    } else {
        aim=cue_rack(&u->song,t,0,x,y)+p[CUE_AIM]*TURN/360;
        power=p[CUE_POWER]*.01;
    }
    rect(r,left-rail,top-rail,2*z+2*rail,z+2*rail,0x6b4a33);
    rect(r,left,top,2*z,z,0x1c4b44);
    // The next break: a line from the cue ball, longer with more power, and
    // the cue behind it.
    if (!s || s->cue.racked) {
        double c=cos(aim), d=sin(aim), bx=left+z*x[0], by=top+z*y[0], from=z*.07, length=z*(.1+.45*power);
        for (int i=0; i<8; i+=2) beam(bx+c*(from+length*i/8),by+d*(from+length*i/8),bx+c*(from+length*(i+1)/8),by+d*(from+length*(i+1)/8),
                                      full ? 1 : .5,full ? 1 : .5);
        fill(r,s && s->cue.armed ? GOLD : TEXT);
        double back=z*(.07+.09*power), end=back+z*.3;
        // Not past the edge of the table.
        if (c>0) end=fmin(end,(bx-left+rail)/c);
        if (fabs(d)>.01) end=fmin(end,(d>0 ? by-top+rail : top+z+rail-by)/fabs(d));
        if (end>back) beam(bx-c*back,by-d*back,bx-c*end,by-d*end,full ? 1.6 : .8,full ? 3 : 1.4);
        fill(r,0xffb27a);
    }
    if (s) {
        for (int i=0; i<n; i++) {
            double v=hypot(s->cue.vx[i],s->cue.vy[i]);
            if (v>.05) beam(left+z*x[i],top+z*y[i],left+z*fmin(2,fmax(0,x[i]-.05*s->cue.vx[i])),top+z*fmin(1,fmax(0,y[i]-.05*s->cue.vy[i])),z*.03,z*.006);
        }
        fill(r,0x3f8577);
        for (int i=0; i<n; i++) if (s->glow[i]>.05f) round_shape(left+z*x[i],top+z*y[i],z*CUE_RADIUS*(1.25+.55*s->glow[i]));
        fill(r,GOLD);
    }
    for (int i=0; i<n; i++) {
        round_shape(left+z*x[i],top+z*y[i],z*CUE_RADIUS);
        fill(r,ball_ink[i]);
    }
    if (!full) return;
    char label[40];
    bool small=small_ui(u);
    snprintf(label,sizeof label,"BREAK %d",s ? s->cue.number%10000 : p[CUE_SHOT]);
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    if (s && s->cue.rolling) snprintf(label,sizeof label,"%d OF %d BALLS ROLL",s->cue.moving,n);
    else if (s) snprintf(label,sizeof label,"WAITING FOR THE BAR");
    else snprintf(label,sizeof label,"%d BALLS",n);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    int note[CUE_MAX];
    for (int i=0; i<n; i++) note[i]=cue_note(&u->song,t,i,n);
    part_notes(u,r,note,s ? s->glow : NULL,ball_ink,n,5,506);
    snprintf(label,sizeof label,"NEXT BREAK %d%%",(int)lround(100*power));
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,s && s->cue.armed ? GOLD : MUTED,s && s->cue.armed ? label : "STICK AIMS NEXT BREAK");
}

static void drum_skin(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    enum { SHADES=9, MESH=2*SKIN_SIZE };
    static const int ink[SHADES]={0x2f63b8,0x2a5088,0x263f64,0x233349,0x202c3f,0x2c4d55,0x3f7f78,0x63bfa9,0xb9f7e6};
    static SDL_Rect cell[SHADES][MESH*MESH]; // Only the screen thread draws
    int n[SHADES]={0}, sub=full ? 2 : 1, side=sub*SKIN_SIZE, step=full ? 8 : 6;
    double radius=side*step*.5;
    cy+=full ? -4 : 5;
    int left=cx-side*step/2, top=cy-side*step/2;
    round_shape(cx,cy,radius+(full ? 7 : 3));
    fill(r,0x926442);
    round_shape(cx,cy,radius+(full ? 1 : 0));
    fill(r,ink[4]);
    for (int j=0; j<side; j++) for (int i=0; i<side; i++) {
        double a=(i+.5)*step-radius, b=(j+.5)*step-radius;
        if (a*a+b*b>radius*radius) continue;
        float height=0;
        if (s && full) {
            // Between the cells the picture is a straight slope.
            float fx=(i-.5f)*.5f, fy=(j-.5f)*.5f;
            int x=(int)floorf(fx), y=(int)floorf(fy);
            fx-=x; fy-=y;
            for (int k=0; k<4; k++) {
                int px=x+(k&1), py=y+(k>>1);
                if (px<0 || py<0 || px>=SKIN_SIZE || py>=SKIN_SIZE) continue;
                height+=s->skin.height[py*SKIN_SIZE+px]*(k&1 ? fx : 1-fx)*(k&2 ? fy : 1-fy);
            }
        } else if (s) height=s->skin.height[j*SKIN_SIZE+i];
        // Small waves matter, so the shades follow the root of the height.
        int shade=4+(int)lroundf((height<0 ? -4 : 4)*sqrtf(fminf(1,fabsf(height)/70)));
        if (shade!=4) cell[shade][n[shade]++]=(SDL_Rect){left+i*step,top+j*step,step,step};
    }
    for (int k=0; k<SHADES; k++) if (n[k]) { color(r,ink[k]); SDL_RenderFillRects(r,cell[k],n[k]); }
    float mark[MARKS][2];
    skin_marks(&u->song,t,mark);
    double z=(SKIN_SIZE/2)*sub*step, dot=full ? 8 : 3.6;
    if (s && s->skin.light>.02f) {
        // Where the stick came down.
        double x=cx+z*s->skin.x, y=cy+z*s->skin.y, arm=dot*(1.2+1.2*s->skin.light);
        beam(x-arm,y-arm,x+arm,y+arm,full ? 2 : 1,full ? 2 : 1);
        beam(x-arm,y+arm,x+arm,y-arm,full ? 2 : 1,full ? 2 : 1);
        fill(r,0xff99c7);
    }
    for (int pass=0; pass<2; pass++) {
        for (int i=0; i<p[SKIN_MARKS]; i++) {
            float glow=s ? s->glow[i] : 0;
            if ((glow>.05f)==(pass==1)) round_shape(cx+z*mark[i][0],cy+z*mark[i][1],dot*(1+.6*glow));
        }
        fill(r,pass ? GOLD : 0xffb27a);
    }
    if (!full) return;
    for (int i=0; i<p[SKIN_MARKS]; i++) round_shape(cx+z*mark[i][0],cy+z*mark[i][1],3);
    fill(r,PANEL);
    char label[40];
    bool small=small_ui(u);
    int from=p[SKIN_FROM]==t+1 ? SKIN_CLOCK : p[SKIN_FROM];
    if (s && s->skin.held) snprintf(label,sizeof label,"STICK SETS THE PLACE");
    else if (from) snprintf(label,sizeof label,"T%d STRIKES THE SKIN",from);
    else snprintf(label,sizeof label,"STRUCK EVERY %d/16",p[SKIN_EVERY]);
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    snprintf(label,sizeof label,"RIM TO RIM IN %d/16",p[SKIN_CROSS]);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    int note[MARKS], tint[MARKS];
    for (int i=0; i<p[SKIN_MARKS]; i++) { note[i]=skin_note(&u->song,t,i); tint[i]=0xffb27a; }
    part_notes(u,r,note,s ? s->glow : NULL,tint,p[SKIN_MARKS],MARKS,530);
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,s && s->skin.held ? GOLD : MUTED,"PUSH STICK TO STRIKE");
}

static void game_scene(const UI *u, SDL_Renderer *r, int t, const Scene *s, int x, int y, bool full) {
    const int *p=u->song.source[t].param;
    if (p[SOURCE_TYPE]==MARBLES) marble_run(u,r,t,p,s,x,y,full);
    else if (p[SOURCE_TYPE]==BILLIARDS) billiard_table(u,r,t,p,s,x,y,full);
    else drum_skin(u,r,t,p,s,x,y,full);
}

// The picker shows a short loop that needs no engine.
static void game_miniature(const UI *u, SDL_Renderer *r, int type, int t, const Scene *live, int x, int y, double time) {
    const int *p=u->song.source[t].param;
    static Scene demo;
    memset(&demo,0,sizeof demo);
    if (type==MARBLES) {
        int rows=p[RUN_ROWS], line=(int)(time*5)+4;
        demo.run.part=time*5-floor(time*5);
        for (int i=0; i<=line/2; i++) {
            // Bits of the count stand in for the switches.
            int row=line-2*i, col=0;
            for (int j=0; j<rows; j++) if (row>=j && j==row) demo.run.light[j*(j+1)/2+col]=time ? 1-demo.run.part : 0;
                else if (j<row) col+=i>>j&1;
            if (row<rows) demo.run.marble[demo.run.number++]=(Marble){row,col+(i>>row&1),i>>row&1};
            else if (row==rows && time) demo.glow[col]=1-demo.run.part;
        }
        for (int i=0; i<SWITCHES; i++) if ((line/2)>>(i%5)&1) demo.run.set|=1u<<i;
        marble_run(u,r,t,p,live ? live : &demo,x,y,false);
    } else if (type==BILLIARDS) {
        if (!live && !time) { billiard_table(u,r,t,p,NULL,x,y,false); return; }
        demo.cue.count=6;
        for (int i=0; i<6; i++) {
            double a=fmod(time*(.5+.13*i)+i*.7,2), b=fmod(time*(.33+.11*i)+i*.45,2);
            demo.cue.x[i]=.05+1.9*(a<1 ? a : 2-a);
            demo.cue.y[i]=.05+.9*(b<1 ? b : 2-b);
            demo.glow[i]=fmax(0,1-6*fmin(fabs(a-1),fmin(a,2-a)));
        }
        billiard_table(u,r,t,p,live ? live : &demo,x,y,false);
    } else {
        double wave=time ? fmod(time*9,16) : 5;
        for (int j=0; j<SKIN_SIZE; j++) for (int i=0; i<SKIN_SIZE; i++) {
            double d=hypot(i-8,j-11), a=d-wave;
            demo.skin.height[j*SKIN_SIZE+i]=(80*exp(-a*a*.4)-45*exp(-(a+2.6)*(a+2.6)*.3))/(1+.12*wave);
        }
        demo.skin.y=3/8.f;
        demo.skin.light=time ? fmax(0,1-wave/6) : .6;
        float mark[MARKS][2];
        skin_marks(&u->song,t,mark);
        for (int i=0; i<p[SKIN_MARKS]; i++)
            demo.glow[i]=fmax(0,1-.6*fabs(hypot(8*mark[i][0],8*mark[i][1]-3)-wave))*(time>0);
        drum_skin(u,r,t,p,live ? live : &demo,x,y,false);
    }
}
#undef TURN
