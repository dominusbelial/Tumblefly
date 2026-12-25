// SPDX-License-Identifier: GPL-3.0-or-later
// Foragers walk between spots of food on a small grid, one cell a line. They
// leave a trail and like the paths that are used most, so a few paths win and
// the others fade. Every arrival is the note of that spot. The rhythm is the
// distance between the spots. Work is bounded: 160 cells, 16 foragers and 8
// spots a line.
#include "tools.h"
#include <math.h>
#include <string.h>

enum { W=SLIME_W, H=SLIME_H };
// A trail and a path cannot grow beyond these.
#define FULL 8.f
#define BUSY 64.f
#define FAINT 1e-6f

static double chance(uint32_t *seed) { return (random_word(seed)>>8&0xffff)/65536.; }
static int far(int x, int y) { x=x<0 ? -x : x; y=y<0 ? -y : y; return x>y ? x : y; }

int slime_note(const Song *s, int t, int spot) {
    const int *p=s->source[t].param;
    return snap_note(s,wrap_note(s,scale_note(s,spot*p[SLIME_SPREAD])+p[SLIME_OCTAVE]*s->tuning.n));
}

// The best of a few places keeps its distance from the other spots.
static void put_food(uint32_t *seed, int spot, int n, int8_t x[SLIME_SPOTS_MAX], int8_t y[SLIME_SPOTS_MAX]) {
    int best=-1, bx=0, by=0;
    for (int k=0; k<12; k++) {
        int a=1+(int)(chance(seed)*(W-2)), b=1+(int)(chance(seed)*(H-2)), near=99;
        for (int i=0; i<n; i++) if (i!=spot) {
            int d=far(a-x[i],b-y[i]);
            if (d<near) near=d;
        }
        // Not where it is now, or nothing would change.
        if (near>best && !(a==x[spot] && b==y[spot])) { best=near; bx=a; by=b; }
    }
    x[spot]=bx; y[spot]=by;
}

// All eight places, so that one more spot leaves the others where they are.
void slime_spots(const Song *s, int t, int8_t x[SLIME_SPOTS_MAX], int8_t y[SLIME_SPOTS_MAX]) {
    uint32_t seed=((uint32_t)s->seed*0x9e3779b9u)^((t+1)*0x85ebca6bu)^((s->source[t].param[SLIME_PLACES]+1)*0xc2b2ae35u);
    if (!seed) seed=1;
    random_word(&seed);
    for (int i=0; i<SLIME_SPOTS_MAX; i++) {
        x[i]=y[i]=-1;
        put_food(&seed,i,i,x,y);
    }
}

// How busy a path is against the busiest one, 0 to 1.
static float busiest(const Generator *g, int n, int *a, int *b) {
    float most=0;
    *a=0; *b=1;
    for (int i=0; i<n; i++) for (int j=i+1; j<n; j++) if (g->slime.path[i][j]>most) { most=g->slime.path[i][j]; *a=i; *b=j; }
    return most;
}

// Choose where to go next. A forager does not turn straight back: it skips
// the last one or two spots, so what settles is a round and not a trill.
static void choose(Engine *e, int t, int i) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param;
    int n=p[SLIME_SPOTS], here=g->slime.forager[i].spot, a, b;
    float most=busiest(g,n,&a,&b), weight[SLIME_SPOTS_MAX], sum=0, taste=.06f*p[SLIME_FOLLOW];
    for (int k=0; k<n; k++) {
        weight[k]=0;
        if (k==here || k==g->slime.forager[i].past[0] || (n>4 && k==g->slime.forager[i].past[1])) continue;
        float busy=most>FAINT ? g->slime.path[here][k]/most : 0;
        int d=far(g->slime.x[k]-g->slime.x[here],g->slime.y[k]-g->slime.y[here]);
        sum+=weight[k]=powf(.1f+.9f*busy,taste)/(1+d);
    }
    float luck=chance(&g->rng)*sum;
    int to=EMPTY;
    for (int k=0; k<n; k++) if (weight[k]>0) {
        to=k;
        luck-=weight[k];
        if (luck<0) break;
    }
    if (to==EMPTY) to=(here+1)%n;
    g->slime.forager[i].to=to;
}

static void settle_in(Engine *e, int t, int i) {
    Generator *g=e->generator+t;
    int spot=i%e->song.source[t].param[SLIME_SPOTS];
    g->slime.forager[i].spot=spot;
    g->slime.forager[i].past[0]=g->slime.forager[i].past[1]=EMPTY;
    g->slime.forager[i].x=g->slime.forager[i].from_x=g->slime.x[spot];
    g->slime.forager[i].y=g->slime.forager[i].from_y=g->slime.y[spot];
    choose(e,t,i);
}

void slime_reset(Engine *e, int t) {
    Generator *g=e->generator+t;
    grid_seek(e,t,grid_units[e->song.source[t].param[SLIME_RATE]]);
    slime_spots(&e->song,t,g->slime.x,g->slime.y);
    for (int i=0; i<SLIME_MAX; i++) settle_in(e,t,i);
    g->slime.held=g->scene.slime.held=EMPTY;
}

void slime_edit(Engine *e, int t, const Source *old, bool reseed) {
    Generator *g=e->generator+t;
    const int *p=e->song.source[t].param, *q=old->param;
    if (reseed || p[SLIME_PLACES]!=q[SLIME_PLACES]) { generator_reset(e,t); return; }
    if (grid_moved(e,t,grid_units[p[SLIME_RATE]])) grid_seek(e,t,grid_units[p[SLIME_RATE]]);
    if (p[SLIME_SPOTS]!=q[SLIME_SPOTS]) {
        // Foragers of a lost spot start again elsewhere.
        for (int i=0; i<SLIME_MAX; i++) if (g->slime.forager[i].spot>=p[SLIME_SPOTS] || g->slime.forager[i].to>=p[SLIME_SPOTS]) settle_in(e,t,i);
        if (g->slime.held>=p[SLIME_SPOTS]) g->slime.held=EMPTY;
    }
}

// The old paths to a spot lead nowhere once it has moved.
static void forget(Generator *g, int spot) {
    for (int i=0; i<SLIME_SPOTS_MAX; i++) g->slime.path[i][spot]=g->slime.path[spot][i]*=.2f;
    g->scene.slime.moved[spot]=1;
}

static void walk(Engine *e, int t, int i, bool *arrived, float *loud) {
    Generator *g=e->generator+t;
    int to=g->slime.forager[i].to, x=g->slime.forager[i].x, y=g->slime.forager[i].y;
    int gx=g->slime.x[to], gy=g->slime.y[to], d=far(gx-x,gy-y), bx=x, by=y;
    // Every step comes one cell nearer. Among those the best trail wins, then
    // the straight way.
    float best=-1;
    if (d) for (int a=-1; a<2; a++) for (int b=-1; b<2; b++) {
        int nx=x+a, ny=y+b;
        if (nx<0 || ny<0 || nx>=W || ny>=H || far(gx-nx,gy-ny)!=d-1) continue;
        float w=g->slime.trail[ny*W+nx]+.02f/(1+(gx-nx)*(gx-nx)+(gy-ny)*(gy-ny));
        if (w>best) { best=w; bx=nx; by=ny; }
    }
    g->slime.forager[i].from_x=x; g->slime.forager[i].from_y=y;
    g->slime.forager[i].x=bx; g->slime.forager[i].y=by;
    float *cell=g->slime.trail+by*W+bx;
    *cell=fminf(FULL,*cell+1);
    if (bx!=gx || by!=gy) return;
    int from=g->slime.forager[i].spot;
    float *path=g->slime.path[from]+to;
    *path=fminf(BUSY,*path+1);
    g->slime.path[to][from]=*path;
    arrived[to]=true;
    loud[to]=fmaxf(loud[to],*path);
    g->slime.forager[i].past[1]=g->slime.forager[i].past[0];
    g->slime.forager[i].past[0]=from;
    g->slime.forager[i].spot=to;
    choose(e,t,i);
}

void slime_hits(Engine *e, int t) {
    Generator *g=e->generator+t;
    const Song *s=&e->song;
    const int *p=s->source[t].param;
    int n=p[SLIME_SPOTS];
    for (int k=0; k<4 && e->tempo_clock>=g->grid.due; k++) {
        int64_t bar=bar_units(s), at=g->grid.line*g->grid.unit, every=p[SLIME_MOVE]*bar;
        // On the bar one spot of food runs out and a new one turns up.
        if (every && at && at%every<g->grid.unit) {
            int spot=(int)(chance(&g->rng)*n);
            put_food(&g->rng,spot,n,g->slime.x,g->slime.y);
            forget(g,spot);
        }
        float keep=expf(-g->grid.unit/(float)(p[SLIME_FADE]*bar)*2);
        for (int i=0; i<SLIME_CELLS; i++) {
            float *a=g->slime.trail+i;
            *a=*a<FAINT ? 0 : *a*keep;
        }
        for (int i=0; i<n; i++) for (int j=0; j<n; j++) {
            float *a=g->slime.path[i]+j;
            *a=*a<FAINT ? 0 : *a*keep;
        }
        bool arrived[SLIME_SPOTS_MAX]={false};
        float loud[SLIME_SPOTS_MAX]={0};
        for (int i=0; i<p[SLIME_COUNT]; i++) walk(e,t,i,arrived,loud);
        int a, b;
        float most=busiest(g,n,&a,&b);
        // The busiest arrivals first, no more than four at once and 32 lines a second.
        bool quiet=e->frame<g->ready[0];
        for (int count=0; count<SLIME_AT_ONCE && !quiet; count++) {
            int spot=EMPTY;
            for (int i=0; i<n; i++) if (arrived[i] && (spot==EMPTY || loud[i]>loud[spot])) spot=i;
            if (spot==EMPTY) break;
            arrived[spot]=false;
            g->ready[0]=e->frame+RATE/32;
            int patch=p[PATCH_ID], level=lroundf(100-.75f*p[SLIME_ACCENT]*(1-loud[spot]/fmaxf(most,loud[spot])));
            if (p[SLIME_NOTES] && s->pad_count[t]) patch=s->pads[t][spot%s->pad_count[t]];
            generate_note(e,t,make_step(slime_note(s,t,spot),patch,level,GATE,p[SLIME_HOLD]*TICKS,0),EMPTY);
            g->scene.glow[spot]=1;
            g->slime.last=g->slime.x[spot]/(float)(W-1);
        }
        grid_next(e,t);
    }
    if (g->grid.due<e->next_orbit) e->next_orbit=g->grid.due;
}

// A push takes the busiest spot and carries it to where the stick points. On
// its way back to the middle the stick has let go already.
static void carry(Engine *e, int t) {
    Generator *g=e->generator+t;
    float x, y;
    if (!stick_target(e,t,&x,&y)) { g->slime.held=EMPTY; g->slime.reach=0; return; }
    float reach=fmaxf(fabsf(x),fabsf(y));
    if (reach<.15f || reach<.75f*g->slime.reach) return;
    g->slime.reach=reach;
    if (g->slime.held==EMPTY) {
        int a, b, n=e->song.source[t].param[SLIME_SPOTS];
        busiest(g,n,&a,&b);
        // Of the two ends, the one with more traffic.
        float use[2]={0};
        for (int i=0; i<n; i++) { use[0]+=g->slime.path[a][i]; use[1]+=g->slime.path[b][i]; }
        g->slime.held=use[1]>use[0] ? b : a;
    }
    int cx=lroundf((.5f+.5f*x)*(W-1)), cy=lroundf((.5f-.5f*y)*(H-1)), spot=g->slime.held;
    if (cx==g->slime.x[spot] && cy==g->slime.y[spot]) return;
    g->slime.x[spot]=cx; g->slime.y[spot]=cy;
    forget(g,spot);
}

void slime_control(Engine *e, int t) {
    Generator *g=e->generator+t;
    Scene *s=&g->scene;
    const int *p=e->song.source[t].param;
    carry(e,t);
    int n=p[SLIME_SPOTS];
    for (int i=0; i<n; i++) {
        dim_light(s->glow+i,5);
        dim_light(s->slime.moved+i,1.5f);
        s->slime.x[i]=g->slime.x[i]; s->slime.y[i]=g->slime.y[i];
    }
    s->slime.held=g->slime.held;
    s->slime.count=p[SLIME_COUNT];
    s->slime.part=(e->tempo_clock-g->grid.last)/(float)(g->grid.due-g->grid.last+1);
    float *out=e->input+nature_base(t);
    if (!(g->steps++%8)) {
        for (int i=0; i<SLIME_CELLS; i++) s->slime.trail[i]=255*sqrtf(g->slime.trail[i]/FULL);
        for (int i=0; i<p[SLIME_COUNT]; i++) {
            s->slime.forager[i].x=g->slime.forager[i].x; s->slime.forager[i].y=g->slime.forager[i].y;
            s->slime.forager[i].from_x=g->slime.forager[i].from_x; s->slime.forager[i].from_y=g->slime.forager[i].from_y;
        }
        // The share of the traffic on as many paths as a round has.
        float sum=0, best[4]={0};
        for (int i=0; i<n; i++) for (int j=i+1; j<n; j++) {
            float a=g->slime.path[i][j];
            sum+=a;
            for (int k=0; k<4; k++) if (a>best[k]) { float old=best[k]; best[k]=a; a=old; }
        }
        g->slime.settled=sum>FAINT ? fminf(1,(best[0]+best[1]+best[2]+(n>4 ? best[3] : 0))/sum) : 0;
        s->slime.settled=g->slime.settled;
        busiest(g,n,&s->slime.a,&s->slime.b);
    }
    out[SLIME_SETTLED]=g->slime.settled;
    out[SLIME_PLACE]=g->slime.last;
}
