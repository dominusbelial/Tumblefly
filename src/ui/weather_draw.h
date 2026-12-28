// SPDX-License-Identifier: GPL-3.0-or-later
// Bamboo tubes, seashore and thunderstorm. One colour is one batch, as in
// nature_draw.h, whose cloud the storm shares.
#define TURN 6.283185307179586

// Slanted drops that fall through a box. More rain is more drops.
static void drops(double left, double top, double w, double h, float rain, double time, bool full) {
    int n=lround(rain*(full ? 60 : 26));
    double size=full ? 11 : 5;
    for (int i=0; i<n; i++) {
        double x=fmod(i*.618034+.07*sin(i*5.),1), y=fmod(i*.414214+time*(1.5+.3*(i%3)),1), px=left+size+(w-size)*fabs(x), py=top+(h-size)*y;
        beam(px,py,px-size*.3,py+size,full ? .8 : .4,full ? .8 : .4);
    }
}

static void bamboo_garden(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full) {
    int n=p[TUBE_COUNT], columns=n<4 ? n : n==4 ? 2 : 3, rows=n>3 ? 2 : 1;
    double w=(full ? 430. : 192.)/columns, h=(full ? 300. : 112.)/rows, size=fmin(w*.42,h*(rows>1 ? .5 : .42)), x[TUBES_MAX], y[TUBES_MAX], a[TUBES_MAX], z[TUBES_MAX];
    float fill_of[TUBES_MAX];
    if (size>(full ? 96 : 44)) size=full ? 96 : 44;
    for (int i=0; i<n; i++) {
        double tilt=s ? s->tube.tilt[i] : 0;
        x[i]=cx+w*(i%columns-(columns-1)*.5)-size*.06;
        y[i]=cy+h*(i/columns-(rows-1)*.5)+size*(full ? .12 : .1);
        z[i]=size*(.68+.32*fmin(1.4,tube_ratio(&u->song,t,i))/1.4);
        fill_of[i]=s ? fminf(1,s->tube.water[i]) : .35f+.13f*(i%4);
        // At rest the open end looks up to the pipe. Tipped, it looks down.
        a[i]=TURN*(.075-.02*fill_of[i]-.17*tilt);
    }
#define ALONG_X(i,k) (x[i]+z[i]*(k)*cos(a[i]))
#define ALONG_Y(i,k) (y[i]-z[i]*(k)*sin(a[i]))
    double thick=size*.135;
    // Posts and the stones that the tubes knock on.
    for (int i=0; i<n; i++) beam(x[i],y[i],x[i],y[i]+size*.72,size*.045,size*.07);
    fill(r,0x6b4a33);
    for (int pass=0; pass<2; pass++) {
        for (int i=0; i<n; i++) {
            float glow=s ? s->glow[i] : 0;
            if ((glow>.05f)!=(pass==1)) continue;
            double sx=x[i]-z[i]*.86, sy=y[i]+size*.6, big=size*(.2+.1*glow);
            round_shape(sx,sy,big); round_shape(sx-big*.7,sy+big*.35,big*.7); round_shape(sx+big*.75,sy+big*.4,big*.65);
        }
        fill(r,pass ? GOLD : 0x718096);
    }
    // The pipe and the water that runs from it into the open end.
    for (int i=0; i<n; i++) beam(x[i]+size*1.12,y[i]-size*.88,x[i]+size*.7,y[i]-size*.8,size*.06,size*.05);
    fill(r,0x6e8a3c);
    double flow=s && s->tube.extra>0 ? 1+1.6*s->tube.extra : 1;
    for (int i=0; i<n; i++) {
        bool down=s && s->tube.tilt[i]>.35f, mine=!s || s->tube.picked==EMPTY || s->tube.picked==i;
        double end=down ? y[i]+size*.72 : y[i]-z[i]*.78*sin(a[i]);
        beam(x[i]+size*.7,y[i]-size*.78,x[i]+size*.69,end,size*.022*(mine ? flow : 1),size*.03*(mine ? flow : 1));
        float pour=s ? s->tube.pour[i] : 0;
        if (pour>.03f) {
            double mx=ALONG_X(i,.98), my=ALONG_Y(i,.98), ground=y[i]+size*.74;
            beam(mx,my,mx+size*.12,ground,size*.1*pour,size*.17*pour);
            round_shape(mx+size*.12,ground,size*.2*pour);
        }
    }
    fill(r,0x6fa8ff);
    for (int pass=0; pass<2; pass++) {
        for (int i=0; i<n; i++) if (((s ? s->glow[i] : 0)>.05f)==(pass==1)) {
            beam(ALONG_X(i,-.95),ALONG_Y(i,-.95),ALONG_X(i,.95),ALONG_Y(i,.95),thick,thick);
            round_shape(ALONG_X(i,-.95),ALONG_Y(i,-.95),thick);
        }
        fill(r,pass ? 0xe3f0a3 : 0x9dbb5a);
    }
    // Half of it is cut open, so that the water shows.
    for (int i=0; i<n; i++) beam(ALONG_X(i,-.6),ALONG_Y(i,-.6),ALONG_X(i,.86),ALONG_Y(i,.86),thick*.6,thick*.6);
    fill(r,0x26354c);
    for (int i=0; i<n; i++) if (fill_of[i]>.02f) {
        double to=-.6+1.46*fill_of[i];
        beam(ALONG_X(i,-.6),ALONG_Y(i,-.6),ALONG_X(i,to),ALONG_Y(i,to),thick*.6,thick*.6);
    }
    fill(r,0x4f86d9);
    for (int i=0; i<n; i++) {
        double dx=sin(a[i])*thick*1.12, dy=cos(a[i])*thick*1.12, px=ALONG_X(i,-.68), py=ALONG_Y(i,-.68);
        beam(px-dx,py-dy,px+dx,py+dy,size*.025,size*.025);
        round_shape(x[i],y[i],size*.055);
    }
    fill(r,0x5a7331);
#undef ALONG_X
#undef ALONG_Y
    if (!full) return;
    char label[48];
    bool small=small_ui(u);
    float most=0;
    int next=0;
    for (int i=0; i<n; i++) if (fill_of[i]>most) { most=fill_of[i]; next=i; }
    snprintf(label,sizeof label,"TUBE %d IS %d%% FULL",next+1,(int)lroundf(100*most));
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    if (p[TUBE_NEXT] && n>1) snprintf(label,sizeof label,"POURS INTO THE NEXT");
    else snprintf(label,sizeof label,"%s",n>1 ? "EACH HAS ITS OWN PACE" : "ONE TUBE");
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    int note[TUBES_MAX], tint[TUBES_MAX];
    for (int i=0; i<n; i++) { note[i]=tube_note(&u->song,t,i); tint[i]=0x9dbb5a; }
    part_notes(u,r,note,s ? s->glow : NULL,tint,n,n<4 ? 4 : n,546);
    bool more=s && fabsf(s->tube.extra)>.1f;
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,more ? GOLD : MUTED,!more ? "X POURS IN WATER" : s->tube.extra>0 ? "MORE WATER RUNS IN" : "THE WATER IS HELD BACK");
}

static const char *const weather_name[WEATHERS]={"CALM","BREEZE","SWELL","RAIN","STORM","FOG"};

static void beach(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full, double time) {
    static const int sky[WEATHERS]={0x24405c,0x27466a,0x2a4468,0x2b394d,0x222a3a,0x3a4654}, sea[WEATHERS]={0x2f78a8,0x2a6fa8,0x24609b,0x35647f,0x2b4c68,0x49687a};
    int w=full ? 420 : 188, h=full ? 268 : 106, left=cx-w/2, top=cy-h/2+(full ? 8 : 1), step=full ? 4 : 2, columns=w/step;
    int from=s ? s->sea.from : p[SEA_WEATHER], to=s ? s->sea.to : from, now=s && s->sea.mix>=.5f ? to : from;
    float mix=s ? s->sea.mix : 0, storm=now==SEA_STORM ? 1 : 0, fog=(from==SEA_FOG ? 1-mix : 0)+(to==SEA_FOG && s ? mix : 0);
    if (!s) fog=from==SEA_FOG;
    block(left,top,w,h);
    fill(r,sky[now]);
    // Sun, cloud or both, by the weather.
    double z=full ? 26 : 11;
    if (now<=SEA_SWELL) { round_shape(left+w*.2,top+h*.2,z*.75); fill(r,now==SEA_CALM ? 0xffe29a : 0xffd166); }
    if (now!=SEA_CALM && now!=SEA_FOG) { cloud(left+w*.68,top+h*(storm ? .16 : .15),z*(now==SEA_BREEZE ? .6 : now==SEA_SWELL ? .7 : 1.2),-1e9); fill(r,storm ? 0x4a5264 : now==SEA_RAIN ? 0x6b7688 : 0x9db0c8); }
    float rain=s ? s->sea.rain : now==SEA_RAIN ? .34f : storm*.14f;
    if (rain>.01f) { drops(left,top+h*.16,w*.98,h*.5,fminf(1,2.6f*rain),time,full); fill(r,0x8fb4d8); }
    // The beach rises to the right. The sea comes from the left.
    double level=top+h*.68, shore=.7, lift=h*.36, edge=0;
#define SAND(v) (top+h*(.98-.4*fmax(0,(v)-.42)/.58))
    static double surface[256], foam[256];
    for (int i=0; i<columns; i++) {
        double v=(i+.5)/columns;
        surface[i]=level+h*.008*(1+2*storm)*sin(TURN*(v*5-time*.35));
        foam[i]=0;
    }
    for (int k=0; k<SEA_WAVES; k++) {
        double at=s ? s->sea.wave[k].at : k ? -2 : -.3, size=s ? s->sea.wave[k].size : k ? 0 : .7;
        if (size<=0) continue;
        double place, tall, wide=.075+.05*size;
        if (at<0) { place=-.06+(shore+.02)*(1+at); tall=lift*size*(.3+.7*(1+at)*(1+at)); }
        else { place=shore-.04+.27*size*sin(3.14159*fmin(1,.25+at*.75)); tall=lift*size*.75*fmax(0,1-5*at); edge=fmax(edge,place); }
        for (int i=0; i<columns; i++) {
            // Steep in front, a long back.
            double v=(i+.5)/columns-place, d=v/(v>0 ? wide*(at<0 ? .75+.5*fabs(at) : .5) : wide*1.5);
            surface[i]-=tall*exp(-d*d);
            if (at>=0 && v<0 && v>-.05-.3*size*(1-.5*at)) foam[i]=fmax(foam[i],(1-at)*size);
            if (at>-.22 && at<0 && fabs(v-wide*.1)<wide*.55) foam[i]=fmax(foam[i],size*(1+at/.22));
        }
    }
    if (edge<shore-.02) edge=shore-.02;
    for (int i=0; i<columns; i++) {
        double v=(i+.5)/columns, sand=SAND(v), y=v>edge ? sand : fmin(surface[i],top+h);
        if (v>shore-.04 && v<=edge) y=fmax(top,fmin(sand-h*.02,surface[i]>sand ? sand-h*.02 : surface[i]));
        // The water runs out thin over the sand.
        if (v<=edge && y<sand && v>edge-.2) y=sand-(sand-y)*fmax(.06,(edge-v)/.2);
        surface[i]=y;
        if (y<top+h && v<=edge) block(left+i*step,y,step+2,fmin(sand,top+h)-y>0 ? fmin(sand,top+h)-y : 1);
    }
    fill(r,sea[now]);
    for (int i=0; i<columns; i++) {
        double sand=SAND((i+.5)/columns);
        if (sand<top+h) block(left+i*step,sand,i+1<columns ? step+2 : step,top+h-sand);
    }
    fill(r,0xb59a6a);
    for (int k=0; k<(full ? 26 : 12); k++) {
        double v=.74+.25*fmod(k*.618034,1), y=SAND(v);
        round_shape(left+w*v,y+(top+h-y)*(.12+.8*fmod(k*.414214,1)),(full ? 3 : 1.4)*(1+.3*(k%3)));
    }
    fill(r,0x7d7466);
    for (int i=0; i<columns; i++) if ((i+.5)/columns<=edge) block(left+i*step,surface[i],step+2,full ? 3 : 1);
    fill(r,0x8fd0ee);
    for (int i=0; i<columns; i++) if (foam[i]>.04 && (i+.5)/columns<=edge) {
        double much=fmin(1,1.5*foam[i]);
        round_shape(left+i*step,surface[i]+(full ? 2 : 1),(full ? 5.5 : 2.4)*much*(.6+.4*fabs(sin(i*2.4))));
    }
    bool lit=s && s->sea.foam>.35f;
    fill(r,lit ? 0xffffff : 0xd5e8f2);
    if (lit) {
        for (int k=0; k<(full ? 14 : 8); k++) {
            double a=TURN*(.05+.4*fmod(k*.618034,1)), far=h*.34*s->sea.foam*(1.3-s->sea.foam)*(.5+.5*fmod(k*.414214,1));
            round_shape(left+w*(shore-.03)+far*cos(a),level-h*.1-far*sin(a),full ? 3.4 : 1.6);
        }
        fill(r,GOLD);
    }
    if (fog>.02f) {
        for (int k=0; k<5; k++) {
            double y=top+h*(.12+.15*k), wide=w*fog*(.62+.3*(k&1)), x=left+fmax(0,(w-wide)*(.5+.5*sin(time*.25+k*1.9)));
            block(x,y,wide,h*.055);
        }
        fill(r,0x8a97a5);
        if (s && s->sea.horn) { round_shape(left+w*.88,top+h*.3,full ? 11 : 5); fill(r,GOLD); }
    }
#undef SAND
    // The mask of the frame: round shapes may stand over its edge.
    if (!full) return;
    char label[48];
    bool small=small_ui(u);
    if (from==to) snprintf(label,sizeof label,"%s",weather_name[from]);
    else snprintf(label,sizeof label,"%s TO %s  %d%%",weather_name[from],weather_name[to],(int)lroundf(100*mix));
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    snprintf(label,sizeof label,"WAVE %d OF %d IN A SET",1+(s ? s->sea.set : 0),p[SEA_SET]);
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    // The water line, the middle and the crest of a large wave.
    int note[4], tint[4]={0x4f86d9,0x6fa8ff,0x8fd0ee,0xd5e8f2};
    float light[4]={0};
    for (int i=0; i<4; i++) {
        note[i]=sea_note(&u->song,t,p[SEA_RANGE]*i/3);
        if (s) light[i]=i==3 ? s->sea.foam*(s->sea.foam>.7f) : fmaxf(0,1-3*fabsf(s->sea.height-.33f*i));
    }
    part_notes(u,r,note,light,tint,4,4,546);
    bool called=s && s->sea.called;
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,called ? GOLD : MUTED,called ? "A BIG WAVE IS COMING" : "FLICK FOR A BIG WAVE");
}

static void far_storm(const UI *u, SDL_Renderer *r, int t, const int *p, const Scene *s, int cx, int cy, bool full, double time) {
    double w=full ? 420 : 188, left=cx-w/2, ground=cy+(full ? 122 : 40), high=full ? 226 : 82;
    double km=s ? s->storm.km : storm_km(&u->song,t,0), near=1-km/STORM_FARTHEST;
    double x=left+w*(.24+.62*km/STORM_FARTHEST), z=(full ? 40 : 17)*(.5+.5*near), base=ground-high*(.7+.2*near);
    float charge=s ? s->storm.charge : .6f, flash=s ? s->storm.flash : 0, rain=s ? s->storm.rain : .3f;
    int steps=s ? s->storm.steps : storm_steps(p,km), number=s ? s->storm.number : 0;
    if (flash>.05f) { block(left,ground-high,w,high); fill(r,flash>.6f ? 0x3c4a70 : flash>.3f ? 0x2d3957 : 0x223049); }
    // Hills, so that far away looks far away.
    for (int k=0; k<5; k++) {
        double hx=left+w*(.12+.19*k), hy=ground+w*.115, radius=w*(.135+.012*(k%2));
        for (int i=ceil(hy-radius); i<ground; i++) {
            double half=sqrt(radius*radius-(i-hy)*(i-hy));
            run(fmax(left,hx-half),fmin(left+w-1,hx+half),i);
        }
    }
    fill(r,flash>.3f ? 0x44506e : 0x26334a);
    cloud(x,base,z,-1e9);
    fill(r,flash>.3f ? 0x8d9cc4 : 0x3f4d69);
    if (charge>.02f || flash>.05f) {
        cloud(x,base,z,base+.75*z-2.2*z*fmaxf(charge,flash));
        fill(r,flash>.3f ? TEXT : charge>.97f ? 0xb9c9ff : 0x7b8fc4);
    }
    Bolt b;
    storm_bolt(&u->song,t,number,steps ? steps : 5,&b);
    double top=base+z*.7, wide=(full ? 120 : 52)*(.35+.65*near), thick=(full ? 2.2 : 1)*(.5+.5*near);
    if (s || steps) for (int pass=0; pass<2; pass++) {
        for (int i=0; i<b.count; i++) {
            const BoltNode *a=b.node+i, *from=a->parent>=0 ? b.node+a->parent : a;
            // A distant bolt is there at once, with the flash.
            float light=!s ? .5f : steps ? fmaxf(s->storm.light[i],flash) : .8f*flash;
            if (s && s->storm.at!=EMPTY && a->line<s->storm.at) light=fmaxf(light,.25f);
            if (light<.06f || (light>.5f)!=(pass==1) || a==from) continue;
            double main=i<b.steps ? 1 : .55;
            beam(x+wide*from->x,top+(ground-top)*from->y,x+wide*a->x,top+(ground-top)*a->y,thick*main,thick*main);
            if (i==b.steps-1 && flash>.06f) beam(x+wide*a->x,top+(ground-top)*a->y,x+wide*b.ground,ground,thick,thick);
        }
        fill(r,pass ? TEXT : 0x6d86c9);
    }
    if (rain>.01f) { drops(left,ground-high*.72,w*.98,high*.7,rain,time,full); fill(r,0x7fa3cc); }
    // Thunder on its way: a ring that shrinks towards the house.
    double house=left+w*.1, line=full ? 1.6 : .8;
    for (int i=0; s && i<STORM_ROLLS; i++) if (s->storm.way[i]>0) {
        double at=x+(house-x)*s->storm.way[i], big=(full ? 34 : 15);
        for (int k=-4; k<4; k++) {
            double a=TURN*(.5+k*.028), c=TURN*(.5+(k+1)*.028);
            beam(at+big*(1+cos(a)),ground-big*.7-big*sin(a),at+big*(1+cos(c)),ground-big*.7-big*sin(c),line,line);
        }
    }
    fill(r,0xffb27a);
    block(left,ground,w,full ? 5 : 3);
    fill(r,0x5f7a4a);
    float roll=s ? s->storm.roll : 0;
    double hz=full ? 17 : 8, shake=roll>.1f ? roll*(full ? 2 : 1)*sin(time*90) : 0;
    block(house-hz+shake,ground-hz*1.2,2*hz,hz*1.2);
    fill(r,0x8b6f5c);
    four((double[4][2]){{house-hz*1.35+shake,ground-hz*1.2},{house+shake,ground-hz*2.2},{house+shake,ground-hz*2.2},{house+hz*1.35+shake,ground-hz*1.2}});
    fill(r,roll>.1f ? 0xffb27a : 0xa14f45);
    block(house-hz*.35+shake,ground-hz*.8,hz*.7,hz*.55);
    fill(r,GOLD);
    if (!full) return;
    char label[48];
    bool small=small_ui(u);
    if (km<.95) snprintf(label,sizeof label,"RIGHT HERE");
    else snprintf(label,sizeof label,"%.1f KM AWAY",km);
    fight_text(u,r,52,146,430,ALIGN_LEFT,2,GOLD,label);
    if (s && s->storm.hush && s->storm.at==EMPTY) snprintf(label,sizeof label,"THE RAIN HOLDS BACK");
    else snprintf(label,sizeof label,"CHARGE %d%%",(int)lroundf(100*charge));
    fight_text(u,r,52,small ? 178 : 172,430,ALIGN_LEFT,2,TEXT,label);
    int size=scale_size(&u->song), note[]={storm_note(&u->song,t,-size),storm_note(&u->song,t,2-size),storm_note(&u->song,t,p[STORM_RANGE])}, tint[]={0xffb27a,0xffb27a,0x91bcff};
    part_notes(u,r,note,(float[]){roll>.35f ? roll : 0,roll>.35f ? roll : 0,flash},tint,3,3,546);
    bool called=s && s->storm.called;
    fight_text(u,r,52,604,430,ALIGN_LEFT,2,called ? GOLD : MUTED,called ? "THIS ONE WAS CALLED" : "FLICK TO CALL A STRIKE");
}

static void weather_scene(const UI *u, SDL_Renderer *r, int t, const Scene *s, int x, int y, bool full) {
    const int *p=u->song.source[t].param;
    double time=s ? u->live.frame/(double)RATE : 0;
    if (p[SOURCE_TYPE]==BAMBOO) bamboo_garden(u,r,t,p,s,x,y,full);
    else if (p[SOURCE_TYPE]==SEASHORE) beach(u,r,t,p,s,x,y,full,time);
    else far_storm(u,r,t,p,s,x,y,full,time);
}

// The picker shows a short loop that needs no engine.
static void weather_miniature(const UI *u, SDL_Renderer *r, int type, int t, const Scene *live, int x, int y, double time) {
    const int *p=u->song.source[t].param;
    static Scene demo;
    memset(&demo,0,sizeof demo);
    if (type==BAMBOO) {
        demo.tube.picked=EMPTY;
        for (int i=0; i<p[TUBE_COUNT]; i++) {
            double cycle=1.8*tube_ratio(&u->song,t,i), at=fmod(time+.4*cycle+.31*i,cycle)/cycle;
            demo.tube.water[i]=at<.78 ? at/.78 : fmax(0,1-(at-.78)*12);
            demo.tube.tilt[i]=at<.78 ? 0 : sin(3.14159*(at-.78)/.22);
            demo.tube.pour[i]=at<.8 ? 0 : fmax(0,1-(at-.8)*6);
            if (time) demo.glow[i]=fmax(0,1-7*at);
        }
        bamboo_garden(u,r,t,p,live ? live : &demo,x,y,false);
    } else if (type==SEASHORE) {
        demo.sea.from=demo.sea.to=p[SEA_WEATHER];
        demo.sea.rain=p[SEA_WEATHER]==SEA_RAIN ? .34f : p[SEA_WEATHER]==SEA_STORM ? .14f : 0;
        for (int i=0; i<2; i++) {
            double way=fmod(time*.42+.62+.5*i,1)*2-1;
            demo.sea.wave[i].at=way;
            demo.sea.wave[i].size=i ? .55 : .9;
            if (time && way>=0) demo.sea.foam=fmax(demo.sea.foam,(1-3*way)*(i ? .6 : 1));
        }
        beach(u,r,t,p,live ? live : &demo,x,y,false,time);
    } else {
        double cycle=fmod(time,3.2);
        demo.storm.km=storm_km(&u->song,t,0);
        demo.storm.number=(int)(time/3.2)%8;
        demo.storm.at=EMPTY;
        demo.storm.charge=time ? fmin(1,cycle/2) : .6;
        demo.storm.rain=.35f;
        if (cycle>2) { demo.storm.flash=fmax(0,1-1.6*(cycle-2)); demo.storm.charge=0; demo.storm.way[0]=fmin(1,(cycle-2)/.9); }
        if (cycle>2.9) { demo.storm.roll=1; demo.storm.way[0]=0; }
        far_storm(u,r,t,p,live ? live : &demo,x,y,false,time);
    }
}
#undef TURN
