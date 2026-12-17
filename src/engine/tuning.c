// SPDX-License-Identifier: GPL-3.0-or-later
#include "tuning.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

const char *const tuning_name[TUNINGS]={
    "12-TET","JUST MAJOR","JUST MINOR","PYTHAGOREAN","1/4 MEANTONE",
    "RAST","BAYATI","HIJAZ","SLENDRO","PELOG","19-EDO","24-EDO","BOHLEN-PIERCE","SCALA",
    "WERCKMEISTER III","KIRNBERGER III","VALLOTTI","YOUNG 1799"
};

Tuning tuning_builtin(int id, int hz) {
    // The minor variant has a pure 10:12:15 tonic triad and a 16:9 minor seventh.
    static const double major[]={16./15,9./8,6./5,5./4,4./3,45./32,3./2,8./5,5./3,9./5,15./8};
    static const double minor[]={16./15,9./8,6./5,5./4,4./3,64./45,3./2,8./5,5./3,16./9,15./8};
    // Illustrative, unequal just-ratio sets. Gamelan pitches vary by ensemble.
    static const double slendro[]={8./7,21./16,3./2,12./7};
    static const double pelog[]={16./15,6./5,4./3,45./32,8./5,9./5};
    static const int maqam[][6]={{200,350,500,700,900,1050},{150,300,500,700,800,1000},
                                 {100,400,500,700,850,1000}};
    static const int fifths[]={0,7,2,-3,4,-1,6,1,-4,3,-2,5}; // Ab through D#
    Tuning a={.id=id,.hz=hz,.n=12};
    if (id>=WERCKMEISTER && id<=YOUNG) {
        // Walk C G D A E B F# C# G# Eb Bb F. Close the circle
        // with the schisma on F#-C# in Kirnberger III.
        double pure=1200*log2(1.5), comma=12*pure-8400, syntonic=1200*log2(81./80);
        double c=0;
        for (int i=0; i<11; i++) {
            double loss=id==WERCKMEISTER ? (i<3 || i==5 ? comma/4 : 0) :
                        id==KIRNBERGER ? (i<4 ? syntonic/4 : i==6 ? comma-syntonic : 0) :
                        i<(id==VALLOTTI ? 5 : 6) ? comma/6 : 0;
            c=fmod(c+pure-loss,1200);
            a.cents[7*(i+1)%12]=c;
        }
        a.cents[12]=1200;
        return a;
    }
    double period=1200;
    if (id==SLENDRO) a.n=5;
    if (id==TUNE_PELOG || (id>=RAST && id<=HIJAZ)) a.n=7;
    if (id==EDO19) a.n=19;
    if (id==EDO24) a.n=24;
    if (id==BOHLEN_PIERCE) { a.n=13; period=1200*log2(3); }
    const double *ratio=id==JUST_MAJOR ? major : id==JUST_MINOR ? minor :
                        id==SLENDRO ? slendro : id==TUNE_PELOG ? pelog : NULL;
    for (int i=1; i<a.n; i++) {
        if (ratio) a.cents[i]=1200*log2(ratio[i-1]);
        else if (id>=RAST && id<=HIJAZ) a.cents[i]=maqam[id-RAST][i-1];
        else if (id==PYTHAGOREAN || id==MEANTONE) {
            double fifth=id==PYTHAGOREAN ? 1200*log2(1.5) : 300*log2(5);
            a.cents[i]=fmod(6000+fifths[i]*fifth,1200);
        } else a.cents[i]=i*period/a.n;
    }
    a.cents[a.n]=period;
    return a;
}

double degree_cents(const Tuning *a, int degree) {
    int i=degree%a->n;
    if (i<0) i+=a->n;
    return (degree-i)/a->n*a->cents[a->n]+a->cents[i];
}

// Used for mapping the existing chromatic chord vocabulary to a new grid.
// A midpoint goes to the lower degree.
int nearest_degree(const Tuning *a, double cents) {
    double period=a->cents[a->n];
    int p=floor(cents/period);
    cents-=p*period;
    int i=0;
    while (i<a->n && 2*cents>a->cents[i]+a->cents[i+1]) i++;
    return p*a->n+i;
}

bool tuning_custom(Tuning *out, int hz, const int *milli, int n) {
    if (n<1 || n>DEGREES || hz<A4_MIN || hz>A4_MAX ||
        milli[n-1]<100000 || milli[n-1]>2160000) return false;
    Tuning a={.id=SCALA,.hz=hz,.n=n};
    for (int i=0; i<n; i++) {
        if (milli[i]<=(i ? milli[i-1] : 0)) return false;
        a.cents[i+1]=milli[i]/1000.;
    }
    *out=a;
    return true;
}

static int positive(const char **p) {
    int n=0;
    while (**p>='0' && **p<='9') {
        int d=*(*p)++-'0';
        if (n>(INT32_MAX-d)/10) return 0;
        n=n*10+d;
    }
    return n;
}

static bool interval(const char *s, int *milli) {
    double cents;
    if (strchr(s,'.')) {
        const char *dot=strchr(s,'.');
        if (strspn(s,"0123456789")!=(size_t)(dot-s) ||
            dot[1+strspn(dot+1,"0123456789")] || (dot==s && !dot[1])) return false;
        cents=strtod(s,NULL);
    } else {
        int num=positive(&s), den=1;
        if (*s=='/') { s++; den=positive(&s); }
        if (*s || !num || !den) return false;
        cents=1200*log2((double)num/den);
    }
    if (!(cents>0 && cents<=2160)) return false;
    *milli=lround(1000*cents);
    return true;
}

// Strict ascending Scala subset. Ignore the description and text after
// pitch tokens. No string from the file is retained or used as a path.
bool scala_parse(Tuning *out, const char *data, size_t len, int hz) {
    if (len>SCL_BYTES || memchr(data,0,len)) return false;
    int n=0, row=-2, milli[DEGREES];
    while (len) {
        const char *line=data, *end=memchr(data,'\n',len);
        size_t bytes=end ? (size_t)(end-data)+1 : len;
        data+=bytes;
        len-=bytes;
        if (!end) end=data;
        while (line<end && (*line==' ' || *line=='\t')) line++;
        if (line<end && *line=='!') continue;
        if (row==-2) { row++; continue; }
        const char *p=line;
        while (p<end && *p!=' ' && *p!='\t' && *p!='\r') p++;
        if (line==p) continue;
        char token[64];
        if (p-line>=(int)sizeof token) return false;
        memcpy(token,line,p-line);
        token[p-line]=0;
        if (row==-1) {
            const char *value=token;
            n=positive(&value);
            while (p<end && (*p==' ' || *p=='\t' || *p=='\r')) p++;
            if (*value || p!=end || !n || n>DEGREES) return false;
        } else if (row>=n || !interval(token,&milli[row])) return false;
        row++;
    }
    return row==n && tuning_custom(out,hz,milli,n);
}
