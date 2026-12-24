// SPDX-License-Identifier: GPL-3.0-or-later
// The match falls towards the line where it sounds: across is left to right
// of the listener, colour is the kind, size is strength and closeness.
static const struct { const char *tag; int ink; } fight_kind[BATTLE_KINDS]={
    [SHOT_BURST]={"GUN",0x72dbed}, [MISSILE_LAUNCH]={"LCH",0xc5a4ff}, [MISSILE_HIT]={"HIT",0xff99c7},
    [BLAST_SMALL]={"SML",0xffb27a}, [BLAST_MIDDLE]={"MID",0xff8a4c}, [BLAST_LARGE]={"BIG",0xff6372},
    [STATION_HIT]={"STA",0xb5eb77}, [STATION_LOST]={"END",0xff4a5f}, [GATE_JUMP]={"JMP",0xe9f1ff}
};
// Only for the picker, never part of a song.
static const BattleEvent fight_demo[]={
    {0,SHOT_BURST,60,20,20}, {180,SHOT_BURST,70,34,20}, {400,MISSILE_LAUNCH,80,100,40}, {640,SHOT_BURST,60,52,30},
    {900,BLAST_SMALL,80,78,30}, {1100,SHOT_BURST,80,110,60}, {1300,GATE_JUMP,80,8,60}, {1480,SHOT_BURST,70,88,40},
    {1700,MISSILE_HIT,90,40,30}, {1960,SHOT_BURST,60,66,50}, {2200,BLAST_LARGE,120,64,0}, {2500,STATION_HIT,90,24,20},
    {2720,SHOT_BURST,70,96,30}, {2950,SHOT_BURST,60,112,60}, {3200,BLAST_MIDDLE,90,48,40}, {3500,SHOT_BURST,70,16,40}
};
enum { FIGHT_MARKS=160 };

// The picture is scaled on SMALL, its words are not, so they stay readable.
static void fight_text(const UI *u, SDL_Renderer *r, int x, int y, int w, int align, int size, int ink, const char *label) {
    bool small=u && small_ui(u);
    if (small) {
        ui_canvas(r,true);
        x=x*5/8; y=y*5/8; w=w*5/8;
        if (size>2) size=2;
    }
    text_fit(r,x,y,w,size,ink,align,label);
    if (small) ui_canvas(r,false);
}

// One layer per kind keeps the number of draw calls apart from the number
// of events. A round mark is three stacked bars.
static void fight_fall(SDL_Renderer *r, const BattleEvent *list, int count, int first, int length, bool again,
                       const int *p, double ms, SDL_Rect box, int now, double behind, double ahead) {
    SDL_Rect mark[BATTLE_KINDS][3*24];
    int n[BATTLE_KINDS]={0}, total=0;
    for (int lap=0; lap<(again ? 2 : 1); lap++) {
        for (int i=lap ? 0 : first; i<count && total<FIGHT_MARKS; i++) {
            const BattleEvent *v=list+i;
            double wait=v->time+(double)lap*length-ms;
            if (wait< -behind) continue;
            if (wait>ahead) break;
            if (n[v->kind]>3*23) continue;
            total++;
            bool full=box.w>250;
            int y=wait>=0 ? now-(now-box.y)*wait/ahead : now-(box.y+box.h-now)*wait/behind;
            int x=box.x+8+(box.w-16)*v->side/127;
            int size=(full ? 5 : 3)+v->strength*(full ? 6 : 2)/127+(v->depth<64 ? full ? 2 : 1 : 0);
            if (big_blow(v->kind)) size+=full ? 7 : 3;
            SDL_Rect *m=mark[v->kind]+n[v->kind];
            if (v->kind==SHOT_BURST || v->kind==MISSILE_LAUNCH) {
                int w=v->kind==SHOT_BURST ? size/2+2 : size/2+5;
                *m=(SDL_Rect){x-w/2,y-size,w,2*size+1};
                n[v->kind]++;
            } else if (v->kind==GATE_JUMP) {
                m[0]=(SDL_Rect){x-size,y-1,2*size,3};
                m[1]=(SDL_Rect){x-1,y-size,3,2*size};
                n[v->kind]+=2;
            } else {
                m[0]=(SDL_Rect){x-size/2,y-size,size+1,2*size+1};
                m[1]=(SDL_Rect){x-size,y-size/2,2*size+1,size+1};
                m[2]=(SDL_Rect){x-size*4/5,y-size*4/5,size*8/5+1,size*8/5+1};
                n[v->kind]+=3;
            }
        }
    }
    SDL_RenderSetClipRect(r,&box);
    for (int k=0; k<BATTLE_KINDS; k++) if (n[k]) {
        color(r,p[HEAR_KIND+k] ? fight_kind[k].ink : 0x43536b);
        SDL_RenderFillRects(r,mark[k],n[k]);
    }
    SDL_RenderSetClipRect(r,NULL);
}

static void fight(const UI *u, SDL_Renderer *r, const int *p, const Scene *s, int x, int y, bool full, double time) {
    const Battle *b=u ? &u->song.battle : NULL;
    int w=full ? 396 : 172;
    SDL_Rect box={x-w/2,full ? 180 : y-44,w,full ? 300 : 78};
    int now=box.y+(full ? 250 : 64);
    if (b && !b->count) {
        rect(r,box.x,now,w,full ? 3 : 2,LINE);
        fight_text(u,r,x-(full ? 230 : 90),y-(full ? 40 : 14),full ? 460 : 180,ALIGN_CENTRE,full ? 3 : 2,GOLD,
                   full ? "NO BATTLE IN THIS SONG" : "NO BATTLE");
        return;
    }
    double ms=b ? s ? s->fight.ms : 0 : fmod(time*1000,4000);
    float hit=0;
    for (int k=0; s && k<BATTLE_KINDS; k++) hit=fmaxf(hit,s->fight.flash[k]);
    double behind=full ? 700 : 400, ahead=full ? 3500 : 2400;
    if (b) fight_fall(r,b->event,b->count,battle_find(b,ms-behind),b->length,p[FIGHT_END]==FIGHT_REPEAT,p,ms,box,now,behind,ahead);
    else fight_fall(r,fight_demo,SDL_arraysize(fight_demo),0,4000,true,p,ms,box,now,behind,ahead);
    int thick=(full ? 3 : 2)+(int)(hit*(full ? 5 : 3));
    rect(r,box.x,now-thick/2,w,thick,hit>.1f ? GOLD : DIM);
    float heat=s ? s->fight.heat : b ? 0 : .5f+.3f*sinf(time*2), blow=s ? s->fight.blow : 0;
    if (!full) {
        rect(r,box.x,y+40,w,4,LINE);
        rect(r,box.x,y+40,w*heat,4,blow>.1f ? fight_kind[BLAST_LARGE].ink : MINT);
        return;
    }
    char label[32];
    int at=ms/1000, end=(b->length+500)/1000;
    snprintf(label,sizeof label,"%d:%02d / %d:%02d",at/60%100,at%60,end/60%100,end%60);
    fight_text(u,r,box.x,148,220,ALIGN_LEFT,2,TEXT,label);
    bool over=s && s->fight.over;
    snprintf(label,sizeof label,"%d NOTES",s ? s->fight.sent%10000 : 0);
    fight_text(u,r,box.x+w-176,148,176,ALIGN_RIGHT,2,over ? GOLD : MUTED,over ? "OVER" : label);
    bool small=small_ui(u);
    for (int k=0; k<BATTLE_KINDS; k++) {
        bool lit=s && s->fight.flash[k]>.1f, on=p[HEAR_KIND+k];
        rect(r,box.x+44*k,496,40,lit ? 14 : 8,lit ? GOLD : on ? fight_kind[k].ink : LINE);
        fight_text(u,r,box.x+44*k,516,40,ALIGN_CENTRE,small ? 1 : 2,lit ? GOLD : on ? TEXT : DIM,fight_kind[k].tag);
    }
    int wide=small ? 110 : 76;
    for (int i=0; i<2; i++) {
        float v=i ? blow : heat;
        int top=(small ? 545 : 552)+(small ? 34 : 28)*i;
        fight_text(u,r,box.x,top,wide,ALIGN_LEFT,2,MUTED,i ? "BLOW" : "FIGHT");
        rect(r,box.x+wide,top+(small ? 7 : 3),w-wide,8,LINE);
        rect(r,box.x+wide,top+(small ? 7 : 3),(w-wide)*v,8,i ? fight_kind[BLAST_LARGE].ink : MINT);
    }
}
