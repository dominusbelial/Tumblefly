// SPDX-License-Identifier: GPL-3.0-or-later
// Wheels, table and plant are filled shapes. Every shape becomes horizontal
// runs, and one colour is one batch, however many teeth or stems there are.
typedef struct { SDL_Rect run[4096]; int n; } Shapes;
static Shapes shapes; // Only the screen thread draws

static void fill(SDL_Renderer *r, int tint) {
    color(r,tint);
    if (shapes.n) SDL_RenderFillRects(r,shapes.run,shapes.n);
    shapes.n=0;
}

static void run(double a, double b, int y) {
    int left=lround(a), right=lround(b);
    if (shapes.n<(int)SDL_arraysize(shapes.run)) shapes.run[shapes.n++]=(SDL_Rect){left,y,right-left+1,1};
}

static void round_shape(double x, double y, double radius) {
    for (int i=ceil(y-radius); i<=y+radius; i++) {
        double w=sqrt(radius*radius-(i-y)*(i-y));
        run(x-w,x+w,i);
    }
}

// A convex shape with four corners.
static void four(const double c[4][2]) {
    double top=c[0][1], end=top;
    for (int i=1; i<4; i++) { top=fmin(top,c[i][1]); end=fmax(end,c[i][1]); }
    if (end-top<1) {
        run(fmin(fmin(c[0][0],c[1][0]),fmin(c[2][0],c[3][0])),fmax(fmax(c[0][0],c[1][0]),fmax(c[2][0],c[3][0])),lround(top));
        return;
    }
    for (int y=ceil(top); y<=end; y++) {
        double left=1e9, right=-1e9;
        for (int i=0; i<4; i++) {
            const double *a=c[i], *b=c[(i+1)&3];
            if ((y<a[1] && y<b[1]) || (y>a[1] && y>b[1])) continue;
            double x=a[1]==b[1] ? a[0] : a[0]+(b[0]-a[0])*(y-a[1])/(b[1]-a[1]);
            left=fmin(left,x); right=fmax(right,x);
            if (a[1]==b[1]) { left=fmin(left,b[0]); right=fmax(right,b[0]); }
        }
        if (right>=left) run(left,right,y);
    }
}

static void beam(double x, double y, double x2, double y2, double from, double to) {
    double dx=x2-x, dy=y2-y, d=sqrt(dx*dx+dy*dy);
    if (d<1e-6) return;
    dx/=d; dy/=d;
    four((double[4][2]){{x-dy*from,y+dx*from},{x2-dy*to,y2+dx*to},{x2+dy*to,y2-dx*to},{x+dy*from,y-dx*from}});
}

#define TURN 6.283185307179586
static const int machine_ink[]={0x7defd0,0x91bcff,0xc5a4ff,0xffb27a};

static double gear_radius(const int *p, int i) { return p[GEAR_TEETH+i]*.5; }

// Two wheels mesh when a tooth of one meets a gap of the other. With both
// marks at the top that leaves a few directions for the next wheel. Take the
// one nearest to a gentle zigzag that also keeps clear of the earlier wheels.
static void gear_places(const int *p, double x[WHEELS], double y[WHEELS]) {
    x[0]=y[0]=0;
    for (int i=1; i<p[GEAR_WHEELS]; i++) {
        int a=p[GEAR_TEETH+i-1], b=p[GEAR_TEETH+i];
        double best=1e9, aim=i&1 ? -.45 : .45, r=gear_radius(p,i-1)+gear_radius(p,i);
        for (int k=-(a+b)/2; k<=(a+b)/2; k++) {
            double angle=remainder(TURN/(a+b)*(.5+k+(a-b)*.25),TURN), px=x[i-1]+r*cos(angle), py=y[i-1]-r*sin(angle);
            double score=fabs(angle-aim);
            for (int j=0; j<i-1; j++) {
                double dx=px-x[j], dy=py-y[j], clear=gear_radius(p,j)+gear_radius(p,i)+1.2;
                if (dx*dx+dy*dy<clear*clear) score+=10;
            }
            if (score<best) { best=score; x[i]=px; y[i]=py; }
        }
    }
}

static void wheel(double x, double y, double size, int teeth, double angle, int only) {
    double root=size*(teeth*.5-.55), pitch=size*teeth*.5, top=size*(teeth*.5+.45);
    if (only==EMPTY) round_shape(x,y,root);
    for (int k=0; k<teeth; k++) if (only==EMPTY || k==only) {
        double a=angle+TURN*k/teeth, wide[]={.36/teeth*TURN,.24/teeth*TURN,.13/teeth*TURN};
        double at[]={root*.93,pitch,top}, c[3][2][2];
        for (int j=0; j<3; j++) for (int side=0; side<2; side++) {
            double b=a+(side ? wide[j] : -wide[j]);
            c[j][side][0]=x+at[j]*cos(b); c[j][side][1]=y-at[j]*sin(b);
        }
        for (int j=0; j<2; j++) four((double[4][2]){{c[j][0][0],c[j][0][1]},{c[j][1][0],c[j][1][1]},
                                                   {c[j+1][1][0],c[j+1][1][1]},{c[j+1][0][0],c[j+1][0][1]}});
    }
}

static void gear_train(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    double x[WHEELS], y[WHEELS], lo[2]={1e9,1e9}, hi[2]={-1e9,-1e9};
    int n=p[GEAR_WHEELS];
    gear_places(p,x,y);
    for (int i=0; i<n; i++) {
        double top=gear_radius(p,i)+.5;
        lo[0]=fmin(lo[0],x[i]-top); hi[0]=fmax(hi[0],x[i]+top);
        lo[1]=fmin(lo[1],y[i]-top); hi[1]=fmax(hi[1],y[i]+top);
    }
    int w=full ? 420 : 200, h=full ? 270 : 104;
    double size=fmin(w/(hi[0]-lo[0]),h/(hi[1]-lo[1]+(full ? 1 : .5)));
    for (int i=0; i<n; i++) {
        x[i]=cx+size*(x[i]-(lo[0]+hi[0])/2);
        y[i]=cy+(full ? -8 : 3)+size*(y[i]-(lo[1]+hi[1])/2);
    }
    for (int i=0; i<n; i++) {
        double turn=s ? s->gears.turn[i] : 0, angle=TURN/4+(i&1 ? 1 : -1)*TURN*turn;
        int teeth=p[GEAR_TEETH+i];
        float glow=s ? s->glow[i] : 0;
        bool held=s && s->gears.held==i;
        wheel(x[i],y[i],size,teeth,angle,EMPTY);
        fill(r,held ? 0x5b6472 : glow>.1f ? TEXT : machine_ink[i]);
        round_shape(x[i],y[i],size*teeth*(full ? .27 : .22));
        fill(r,PANEL);
        // The marked tooth, and the pointer it plays at.
        wheel(x[i],y[i],size,teeth,angle,0);
        double root=size*(teeth*.5-.6);
        beam(x[i]+root*.45*cos(angle),y[i]-root*.45*sin(angle),x[i]+root*cos(angle),y[i]-root*sin(angle),size*.12,size*.3);
        fill(r,GOLD);
        double tip=y[i]-size*(teeth*.5+.55), wide=(full ? 7 : 3)+glow*(full ? 5 : 2);
        for (int j=0; j<=wide; j++) run(x[i]-j,x[i]+j,lround(tip)-j);
        fill(r,glow>.1f ? GOLD : MUTED);
        if (full && size*teeth>44) {
            char label[8];
            snprintf(label,sizeof label,"%d",teeth);
            int small=u && small_ui(u);
            fight_text(u,r,x[i]-30,y[i]-(small ? 11 : 7),60,ALIGN_CENTRE,2,held ? MUTED : TEXT,label);
        }
    }
    if (!full) return;
    char label[40], bars[16];
    int teeth=gear_cycle(p);
    double all=gear_bars(&u->song,t,teeth);
    snprintf(bars,sizeof bars,"%.2f",all<1000 ? all : round(all));
    for (char *c=bars+strlen(bars)-1; *c=='0' || *c=='.'; c--) { bool dot=*c=='.'; *c=0; if (dot) break; }
    snprintf(label,sizeof label,"MEET EVERY %s BAR%s",bars,strcmp(bars,"1") ? "S" : "");
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    int left=s ? gear_meeting(p,s->gears.tooth) : teeth;
    if (s && !left) snprintf(label,sizeof label,"NEVER ALL TOGETHER");
    else if (s) snprintf(label,sizeof label,"NEXT IN %.1f BARS",gear_bars(&u->song,t,left));
    else snprintf(label,sizeof label,"%d TEETH",teeth);
    bool small=small_ui(u);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,s && !left ? MUTED : TEXT,label);
    for (int i=0; i<n; i++) {
        char note[12];
        const Song *song=&u->song;
        pitch_name(note,sizeof note,song,snap_note(song,wrap_note(song,scale_note(song,p[GEAR_NOTE+i])+p[GEAR_OCTAVE]*song->tuning.n)));
        snprintf(label,sizeof label,"%d %s",p[GEAR_TEETH+i],p[GEAR_DRUMS] ? "" : note);
        bool lit=s && s->glow[i]>.1f;
        rect(r,52+108*i,530,98,lit ? 12 : 6,lit ? GOLD : machine_ink[i]);
        fight_text(u,r,52+108*i,552,98,ALIGN_LEFT,2,lit ? GOLD : TEXT,label);
    }
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,s && s->gears.push ? GOLD : MUTED,
               s && s->gears.push ? s->gears.push>0 ? "TWICE THE SPEED" : "RUNNING BACK" : "HOLD / PUSH / REVERSE");
}

static void pin_play(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    int h=full ? 432 : 112;
    double z=h/PIN_LENGTH, x=cx-z/2+(full ? 60 : 0), y=cy-h/2.+(full ? 14 : 5);
    PinTable a;
    pin_table(&u->song,t,&a);
    // One line around the table, open at the drain.
    const double corner[8][2]={{.28,1.25},{0,1.08},{0,.2},{.2,0},{.8,0},{1,.2},{1,1.08},{.72,1.25}};
    for (int i=0; i<7; i++) {
        double thick=full ? 1.6 : 1;
        beam(x+z*corner[i][0],y+z*corner[i][1],x+z*corner[i+1][0],y+z*corner[i+1][1],thick,thick);
    }
    fill(r,0x91bcff);
    for (int i=0; s && i<s->pin.count; i++) {
        int k=(s->pin.head+24-s->pin.count+i)%24;
        round_shape(x+z*s->pin.trail[k][0],y+z*s->pin.trail[k][1],z*.006+z*.012*i/24);
    }
    fill(r,0x45678c);
    for (int k=0; k<2; k++) {
        for (int i=0; i<a.count; i++) {
            bool lit=s && s->pin.flash[i]>.05f;
            if (lit==(k==1)) round_shape(x+z*a.x[i],y+z*a.y[i],z*PIN_BUMPER*(lit ? 1+.35*s->pin.flash[i] : 1));
        }
        fill(r,k ? GOLD : MINT);
    }
    for (int i=0; i<a.count; i++) round_shape(x+z*a.x[i],y+z*a.y[i],z*PIN_BUMPER*.55);
    fill(r,PANEL);
    for (int i=0; i<a.count; i++) round_shape(x+z*a.x[i],y+z*a.y[i],z*PIN_BUMPER*.25);
    fill(r,TEXT);
    for (int i=0; i<2; i++) {
        const double *w=pin_wall[PIN_SLINGS+i];
        double back=i ? .87 : .13;
        four((double[4][2]){{x+z*w[0],y+z*w[1]},{x+z*w[2],y+z*w[3]},{x+z*w[2],y+z*w[3]},{x+z*back,y+z*.99}});
        fill(r,s && s->pin.sling[i]>.05f ? GOLD : 0xff99c7);
    }
    for (int i=0; i<2; i++) {
        double lift=s ? s->pin.flip[i] : 0, w[4];
        pin_flipper(i,lift,w);
        beam(x+z*w[0],y+z*w[1],x+z*w[2],y+z*w[3],z*.026,z*.014);
        round_shape(x+z*w[0],y+z*w[1],z*.026);
        round_shape(x+z*w[2],y+z*w[3],z*.014);
        fill(r,lift>.2 ? GOLD : 0xffb27a);
    }
    if (s && s->pin.live) {
        round_shape(x+z*s->pin.x,y+z*s->pin.y,fmax(z*PIN_BALL,full ? 0 : 3));
        fill(r,TEXT);
    }
    if (!full) return;
    char label[32];
    bool small=small_ui(u);
    int line=small ? 36 : 28;
    fight_text(u,r,52,170,100,ALIGN_LEFT,2,MUTED,"BALL");
    snprintf(label,sizeof label,"%d",s ? s->pin.ball%10000 : 0);
    fight_text(u,r,52,170+line,100,ALIGN_LEFT,small ? 2 : 3,TEXT,label);
    fight_text(u,r,52,260,100,ALIGN_LEFT,2,MUTED,"HITS");
    snprintf(label,sizeof label,"%d",s ? s->pin.hits%100000 : 0);
    fight_text(u,r,52,260+line,100,ALIGN_LEFT,small ? 2 : 3,TEXT,label);
    fight_text(u,r,52,350,100,ALIGN_LEFT,2,MUTED,"PLAYS");
    fight_text(u,r,52,350+line,100,ALIGN_LEFT,2,s && s->pin.played ? GOLD : MINT,s && s->pin.played ? "YOU" : "ROBOT");
    fight_text(u,r,52,440,100,ALIGN_LEFT,2,s && s->pin.tilt ? GOLD : MUTED,s && s->pin.tilt ? "TILT" : "TABLE");
    snprintf(label,sizeof label,"%02d",p[PIN_TABLE]);
    fight_text(u,r,52,440+line,100,ALIGN_LEFT,2,TEXT,label);
    fight_text(u,r,52,608,430,ALIGN_LEFT,2,MUTED,"STICKS UP ARE FLIPPERS");
}

static const char *const plant_name[PLANT_RULES]={"FERN","BUSH","VINE","REED","WILLOW"};

static void growing(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    static const int ink[]={0x9c7a4e,0x7f9e55,0x6cc27a,0x7defd0,0xb5eb77};
    Plant a;
    plant_build(&u->song,t,s ? s->plant.crop : 0,&a);
    double x[PLANT_STEMS][2], y[PLANT_STEMS][2], heading[PLANT_STEMS], bend=s ? s->plant.bend : 0;
    double lo[2]={0,0}, hi[2]={0,1}, grown=s ? s->plant.grown : 1;
    bool leaf[PLANT_STEMS];
    // Fit the straight plant, so bending it does not change its size.
    for (int pass=0; pass<2; pass++) for (int i=0; i<a.count; i++) {
        const Stem *b=a.stem+i;
        double lean=pass ? bend*.12 : 0, length=pow(.8,b->depth);
        int from=b->parent;
        leaf[i]=true;
        if (from!=EMPTY) leaf[from]=false;
        double base=TURN/4+b->turn*.42;
        heading[i]=base-(from==EMPTY ? lean : lean+(TURN/4+a.stem[from].turn*.42-heading[from]));
        x[i][0]=from==EMPTY ? 0 : x[from][1]; y[i][0]=from==EMPTY ? 0 : y[from][1];
        x[i][1]=x[i][0]+length*cos(heading[i]);
        y[i][1]=y[i][0]+length*sin(heading[i]);
        if (pass) continue;
        lo[0]=fmin(lo[0],x[i][1]); hi[0]=fmax(hi[0],x[i][1]);
        lo[1]=fmin(lo[1],y[i][1]); hi[1]=fmax(hi[1],y[i][1]);
    }
    int w=full ? 380 : 170, h=full ? 256 : 98;
    double z=fmin(w/fmax(1,hi[0]-lo[0]),h/(hi[1]-lo[1]));
    double ox=cx-z*(lo[0]+hi[0])/2, oy=(full ? cy+108 : cy+54)+z*lo[1];
    double thick=full ? 5 : 2;
    // Outlines of what is still to come, then one batch for each depth.
    for (int pass=0; pass<7; pass++) {
        for (int i=0; i<a.count; i++) {
            const Stem *b=a.stem+i;
            bool alive=b->rank<=grown*(a.count-1)+1e-6, lit=alive && s && s->plant.flash[i]>.1f;
            int layer=lit ? 6 : !alive ? 0 : 1+(b->depth>4 ? 4 : b->depth);
            if (layer!=pass || (!alive && !full)) continue;
            double from=alive ? thick*pow(.78,b->depth) : .5, to=alive ? from*.8 : .5;
            if (lit) { from+=full ? 3 : 1; to+=full ? 3 : 1; }
            if (alive && b->silent) from=to=.5;
            beam(ox+z*x[i][0],oy-z*y[i][0],ox+z*x[i][1],oy-z*y[i][1],from,to);
            if (alive && leaf[i]) round_shape(ox+z*x[i][1],oy-z*y[i][1],(full ? 6 : 2.5)+(lit ? full ? 4 : 1.5 : 0));
        }
        fill(r,pass==6 ? GOLD : pass ? ink[pass-1] : 0x34455e);
    }
    int ground=lround(oy)+1;
    rect(r,cx-(full ? 200 : 88),ground,full ? 400 : 176,full ? 3 : 2,s && s->plant.cut>.05f ? GOLD : 0x926442);
    if (!full) return;
    char label[48];
    bool small=small_ui(u);
    static const char *const then[]={"HOLD","PRUNE","AGAIN"};
    snprintf(label,sizeof label,"%s  %d%% GROWN",plant_name[p[PLANT_RULE]],(int)(100*grown));
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,MINT,label);
    snprintf(label,sizeof label,"%d BAR%s THEN %s",p[PLANT_GROW],p[PLANT_GROW]==1 ? "" : "S",then[p[PLANT_THEN]]);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,MUTED,label);
    // The phrase in time: one box for each stem, a line for a rest.
    int lines=plant_lines(&u->song,t,a.count), step=412/lines;
    if (step<1) step=1;
    SDL_Rect box[3][4*PLANT_STEMS];
    int n[3]={0}, now=s ? s->plant.now : EMPTY;
    for (int i=0; i<lines && i<4*PLANT_STEMS; i++) {
        bool stem=i<a.count && !a.stem[i].silent, alive=stem && a.stem[i].rank<=grown*(a.count-1)+1e-6;
        int k=i==now && alive && s->plant.flash[i]>.05f ? 2 : alive, tall=alive ? 26-4*a.stem[i].depth : stem ? 6 : 2;
        box[k][n[k]++]=(SDL_Rect){52+i*step,540-tall,step>2 ? step-2 : 1,tall};
    }
    const int tint[]={0x43536b,MINT,GOLD};
    for (int k=0; k<3; k++) if (n[k]) { color(r,tint[k]); SDL_RenderFillRects(r,box[k],n[k]); }
    snprintf(label,sizeof label,"%d STEMS IN %d STEPS",a.count,lines);
    fight_text(u,r,52,560,430,ALIGN_LEFT,2,TEXT,label);
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,s && s->plant.cut>.05f ? GOLD : MUTED,
               s && s->plant.cut>.05f ? "PRUNED" : "SIDE BENDS / UP PRUNES");
}

static void machine_scene(const UI *u, SDL_Renderer *r, int t, const Scene *s, int x, int y, bool full) {
    const int *p=u->song.source[t].param;
    if (p[SOURCE_TYPE]==GEARS) gear_train(u,r,t,p,s,x,y,full);
    else if (p[SOURCE_TYPE]==PINBALL) pin_play(u,r,t,p,s,x,y,full);
    else growing(u,r,t,p,s,x,y,full);
}

// The picker shows a short loop that needs no engine.
static void machine_miniature(const UI *u, SDL_Renderer *r, int type, int t, const Scene *live, int x, int y, double time) {
    const int *p=u->song.source[t].param;
    static Scene demo;
    memset(&demo,0,sizeof demo);
    if (type==GEARS) {
        demo.gears.held=EMPTY;
        for (int i=0; i<p[GEAR_WHEELS]; i++) {
            double turn=time*4/p[GEAR_TEETH+i];
            demo.gears.turn[i]=turn-floor(turn);
            demo.glow[i]=time && demo.gears.turn[i]*p[GEAR_TEETH+i]<.8;
        }
        gear_train(u,r,t,p,live ? live : &demo,x,y,false);
    } else if (type==PINBALL) {
        PinTable a;
        pin_table(&u->song,t,&a);
        double way=time*2.2;
        int k=(int)way%a.count, next=(k+3)%a.count;
        way-=floor(way);
        demo.pin.live=true;
        demo.pin.x=a.x[k]+(a.x[next]-a.x[k])*way;
        demo.pin.y=a.y[k]+(a.y[next]-a.y[k])*way-.5*way*(1-way);
        if (demo.pin.y<PIN_BALL) demo.pin.y=PIN_BALL;
        demo.pin.flash[k]=time && way<.3 ? 1-3*way : 0;
        pin_play(u,r,t,p,live ? live : &demo,x,y,false);
    } else {
        demo.plant.grown=time ? fmin(1,fmod(time*.22,1.25)) : 1;
        demo.plant.bend=.5*sin(time*1.4);
        growing(u,r,t,p,live ? live : &demo,x,y,false);
    }
}
#undef TURN
