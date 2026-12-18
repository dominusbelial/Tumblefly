// SPDX-License-Identifier: GPL-3.0-or-later
#define STUDY_DIR "build/m67a"
#include "study.h"
#include "llanos.h"

// Listening-only trial. Add one seeded, differentiated 6 ms burst at
// the first stopped attack. The production model uses Palm alone.
static bool trial;
static int left;
static uint32_t seed;
static float last;
int __real_sound_frame(const Engine *,Voice *,float *);
int __wrap_sound_frame(const Engine *engine, Voice *v, float *dst) {
    int n=__real_sound_frame(engine,v,dst);
    if (trial && (v->gesture&STRUM_STOP) && v->string_index==((v->gesture&STRUM_UP) ? 3 : 0)) {
        if (v->stage==RISE && v->age==1) { left=288; seed=v->serial; last=0; }
        if (left) {
            seed=seed*1664525u+1013904223u;
            float x=(seed>>16)/32768.f-1;
            dst[0]+=.45f*(x-last)*(left--/288.f);
            last=x;
        }
    }
    return n;
}

int main(void) {
    puts("take\tseconds\tdBFS\tfull\tHP150\tstarts\tlanes");
    for (int id=ARPA; id<=BANDOLA; id+=BANDOLA-ARPA) for (int level=40; level<=100; level+=30)
        for (int snap=0; snap<100; snap+=snap ? 40 : 50) {
            char name[64];
            grid(1,3,120); s.tuning=tuning_builtin(TET,440);
            s.instrument[0]=preset_sound(id); s.instrument[0].snap=snap;
            if (id==ARPA) s.instrument[0].param[TRIM]=4;
            for (int i=0; i<3; i++) cell(0,i*8,id==ARPA ? 0 : 1,(int[]){36,40,33}[i],0,level,id==ARPA ? 30 : 8,0);
            snprintf(name,sizeof name,"%s-L%d-S%d",id==ARPA ? "arpa" : "jalao",level,snap);
            write_take(name,4,true);
        }
    const char *names[]={"block","short","nine","wide","gate","contact","tiple","down"};
    for (int m=0; m<8; m++) {
        llanos_grid(&s,1);
        s.volume[0]=44;
        s.instrument[0]=preset_sound(m==6 ? TIPLE : CUATRO);
        for (int i=0; i<24; i++) strings(&s,0,2*i,0,(int[]){0,1,2,0}[i/6],
            (int[]){0,4,9,24,9,9,9,9}[m],m!=7 && (i&1),!(i%3),m!=4);
        trial=m==5;
        write_take(names[m],5,!trial);
    }
    for (int i=0; i<2; i++) {
        llanos_study(&s,i);
        write_take(i ? "derecho" : "corrido",8,true);
    }
    for (int i=0; i<2; i++) {
        llanos_study(&s,false);
        for (int j=0; j<24; j++) {
            int note=(int[]){62,66,69,66,64,62,59,62,67,71,69,67}[j%12];
            llanos_cell(&s,5,2*j,j%2,note,5,j%2 ? 98 : 68,j%2 ? 5 : 9);
        }
        s.enabled=14|(i ? 32 : 1);
        write_take(i ? "answer" : "lead",4,true);
        llanos_study(&s,false);
        for (int j=0; j<3; j++) for (int k=0; k<4; k++)
            llanos_cell(&s,4,j*12+k*3,k%2,(int[]){38,43,33}[j]+(int[]){0,7,12,0}[k],4,k%2 ? 76 : 100,12);
        s.enabled=16|i*8;
        write_take(i ? "with-bajo" : "bordon",4,true);
    }
    for (int snap=0; snap<=90; snap+=90) {
        llanos_grid(&s,1);
        s.instrument[0]=preset_sound(BANDOLA);
        s.instrument[1]=s.instrument[0];
        s.instrument[1].snap=snap;
        for (int i=0; i<24; i++) {
            int k=i%2;
            cell(0,2*i,k,(int[]){45,64,50,66,57,69,55,67}[i%8],k,k ? 100 : 70,k ? 4 : 10,0);
        }
        write_take(snap ? "reply90" : "reply0",5,true);
    }
    for (int m=0; m<3; m++) {
        llanos_grid(&s,1);
        s.instrument[0]=preset_sound(MARACAS);
        for (int i=0; i<8; i++) cell(0,3*i,0,60+i,0,90,16,0);
        for (int i=0; i<4; i++) cell(0,24+i*6,1,m==2 ? 64 : 65,0,91,6,0);
        for (int i=0; i<(m==1 ? 6 : 1); i++) cell(0,24+i*4,0,m==2 ? 67 : 66,0,74,m==1 ? 12 : 132,0);
        write_take((const char *[]){"sweep","lateral","swap"}[m],5,true);
    }
    return 0;
}
