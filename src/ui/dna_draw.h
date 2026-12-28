// SPDX-License-Identifier: GPL-3.0-or-later
// One batch per colour, using the same span list as the machines.
static const char *gene_name(const UI *u, int t, int gene) {
    if (gene<DNA_FILE) return dna_name[gene];
    if (!u->dna[t].skipped && *u->dna[t].name &&
        !memcmp(u->song.dna+(gene-DNA_FILE),&u->dna[t].data,sizeof(DnaFile))) return u->dna[t].name;
    return "EMBEDDED DNA";
}

static void dna_value(const UI *u, int field, char *buf, size_t size) {
    const int *p=u->song.source[u->track].param;
    int v=p[field];
    const char *name=field==DNA_GENE ? (v==GFP ? "GLOW / GFP" : v==TELOMERE ? "TELOMERE" :
        gene_name(u,u->track,v)) :
        field==DNA_NEXT ? (v ? "NEXT GENE" : "REPEAT") :
        field==DNA_HBB ? (p[DNA_GENE]!=HBB ? "HBB ONLY" : v ? "GTG" : "GAG") :
        field==DNA_LENGTH && !v ? "WHOLE" :
        field==DNA_SECOND ? (!v ? "OFF" : p[DNA_GENE]==PHIX_D ? "GENE E" : v==1 ? "+1 MUSICAL" : "+2 MUSICAL") : NULL;
    if (name) snprintf(buf,size,"%s",name);
    else if (field==DNA_SPEED) snprintf(buf,size,"%d / BEAT",4*STEP_UNITS/grid_units[v]);
    else if (field==DNA_RANGE) snprintf(buf,size,"%d%s OCT",v/2,v%2 ? ".5" : "");
    else snprintf(buf,size,field==DNA_LEVEL || field==DNA_MUTATION ? "%d%%" : "%d",v);
}

static void dna_scene(const UI *u, SDL_Renderer *r, int t, const Scene *s, int cx, int cy, bool full, double time) {
    const int *p=u->song.source[t].param;
    DnaView preview;
    if (!s || !s->dna.count) {
        dna_preview(&u->song,t,&preview,time ? (int)(time*4) : p[DNA_START]-1);
        preview.part=fmod(time*4,1);
        s=NULL;
    }
    const DnaView *v=s ? &s->dna : &preview;
    const int ink[]={0xffa572,0x78bcff,0xf2dc77,0x66e7c9}; // T C A G
    const char *letters="TCAG";
    bool musical=p[DNA_SECOND] && p[DNA_GENE]!=PHIX_D && v->gene!=PHIX_D;
    double dx=full ? 18 : 9, h=full ? 67 : 27, rad=full ? 5 : 2.7;
    double y=cy-(full ? 15 : 6), x[DNA_WINDOW], dy[DNA_WINDOW], depth[DNA_WINDOW];
    int first=3+(int)(3*v->part), end=first+21;
    for (int i=first; i<end; i++) {
        double phase=.5984*(i-13-3*v->part)+.65*(v->at+v->part);
        x[i]=cx+dx*(i-13-3*v->part+.5);
        dy[i]=h*sin(phase);
        depth[i]=cos(phase);
        beam(x[i],y-dy[i],x[i],y+dy[i],rad*.28,rad*.28);
    }
    fill(r,0x435977);
    for (int side=-1; side<=1; side+=2) {
        for (int i=first+1; i<end; i++)
            beam(x[i-1],y+side*dy[i-1],x[i],y+side*dy[i],
                rad*(.48+.23*side*depth[i-1]),rad*(.48+.23*side*depth[i]));
        fill(r,v->gene==GFP ? (side<0 ? 0x47ff88 : 0x14c778) : side<0 ? 0x95b1dc : 0x59779b);
    }
    for (int j=0; j<2; j++) {
        if (j && !v->offset) break;
        int i=12+(j ? v->offset : 0), sign=j ? 1 : -1;
        double hot=s ? s->glow[j] : 0, bar=y+sign*(h+rad*2);
        int tint=j ? 0xc7a4ff : GOLD;
        block(x[i]-.45*dx,bar-1,2.9*dx,2+hot*rad);
        for (int k=i; k<i+3; k++) {
            round_shape(x[k],y-sign*dy[k],rad*(1.35+.48*hot));
            if (!j) round_shape(x[k],y-dy[k],rad*1.2);
        }
        fill(r,hot>.6 ? TEXT : tint);
    }
    for (int b=0; b<4; b++) {
        for (int i=first; i<end; i++) {
            int side=v->base[i]==b ? 1 : (v->base[i]^2)==b ? -1 : 0;
            if (side) round_shape(x[i],y+side*dy[i],rad*(1+.22*side*depth[i]));
        }
        fill(r,ink[b]);
    }
    for (int mark=1; mark<=2; mark++) {
        for (int i=first; i<end; i++) if (v->mark[i]==mark) {
            if (mark==1) block(x[i]-rad,y+h+rad*3,rad*2,rad*2);
            else round_shape(x[i],y+h+rad*4,rad);
        }
        fill(r,mark==1 ? 0xff729d : MINT);
    }
    char label[96];
    if (!full) {
        snprintf(label,sizeof label,"%c %s",v->amino[0],dna_amino(v->amino[0]));
        fight_text(u,r,cx-102,cy+41,204,ALIGN_CENTRE,small_ui(u) && strlen(label)>10 ? 1 : 2,s && s->glow[0]>.4f ? TEXT : MUTED,label);
        return;
    }
    fight_text(u,r,48,156,436,ALIGN_LEFT,3,TEXT,gene_name(u,t,v->gene));
    fight_text(u,r,48,195,436,ALIGN_LEFT,2,MUTED,dna_about[v->gene<DNA_FILE ? v->gene : DNA_FILE]);
    snprintf(label,sizeof label,"%d / %d",v->at+1,v->count);
    fight_text(u,r,48,236,436,ALIGN_RIGHT,2,MUTED,label);
    for (int k=0; k<4; k++) {
        char key[]={letters[k],0};
        fight_text(u,r,48+39*k,236,28,ALIGN_LEFT,2,ink[k],key);
    }
    for (int j=0; j<2; j++) {
        int row=474+35*j, k=12+(j ? v->offset : 0);
        char a=v->amino[j], note[16]="";
        if (!a) {
            const char *msg=v->gene==PHIX_D && p[DNA_SECOND] ? "E / BASES 568-843" :
                v->gene==HBB ? "CODON 7 / GAG OR GTG" : musical ? "MUSICAL FRAME" : "SECOND VOICE OFF";
            fight_text(u,r,48,row,436,ALIGN_LEFT,2,MUTED,msg);
            continue;
        }
        if (s && s->glow[j]>0) pitch_name(note,sizeof note,&u->song,v->note[j]);
        snprintf(label,sizeof label,"%c%c%c %c %s",letters[v->base[k]],letters[v->base[k+1]],
            letters[v->base[k+2]],a,dna_amino(a));
        fight_text(u,r,48,row,370,ALIGN_LEFT,strlen(label)>18 ? 2 : 3,j ? 0xc7a4ff : GOLD,label);
        fight_text(u,r,393,row,90,ALIGN_RIGHT,3,TEXT,a=='P' ? "REST" : note);
    }
    fight_text(u,r,48,554,205,ALIGN_LEFT,2,0xff729d,"# CHANGED");
    fight_text(u,r,260,554,220,ALIGN_RIGHT,2,MINT,"O SILENT");
    if (musical)
        fight_text(u,r,48,586,436,ALIGN_LEFT,2,MUTED,"FRAME FOR MUSIC ONLY");
    else if (v->gene==PHIX_D && p[DNA_SECOND])
        fight_text(u,r,48,586,436,ALIGN_LEFT,2,MUTED,"E / ONE BASE LATER");
}
