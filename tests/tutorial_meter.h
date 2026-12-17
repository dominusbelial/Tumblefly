// SPDX-License-Identifier: GPL-3.0-or-later
// Shared by the 48 kHz tutorial renders. The caller provides audio, MAX and HOP.
// BS.1770 stereo K weighting at 48 kHz, 400 ms blocks with 75% overlap.
typedef struct { double a,b,c,d; } State;
static double stage(State *s, double x, double a, double b, double c, double d, double f) {
    double y=x*a+s->a*b+s->b*c-s->c*d-s->d*f;
    *s=(State){x,s->a,y,s->c};
    return y;
}

static void weight(int first, int last, double *hop) {
    State shelf[2]={0}, roll[2]={0};
    int length=last-first;
    for (int i=0; i<length; i++) for (int c=0; c<2; c++) {
        double x=stage(shelf+c,audio[2*(first+i)+c],1.53512485958697,-2.69169618940638,
                       1.19839281085285,-1.69065929318241,.73248077421585);
        double y=stage(roll+c,x,1,-2,1,-1.99004745483398,.99007225036621);
        hop[i/HOP]+=y*y;
    }
}

static double lufs(int first, int last) {
    double hop[MAX/HOP+1]={0};
    int length=last-first;
    weight(first,last,hop);
    double gate=pow(10,(-70+.691)/10), mean=0;
    for (int pass=0; pass<2; pass++) {
        double sum=0;
        int n=0;
        for (int j=3; j<length/HOP; j++) {
            double power=(hop[j]+hop[j-1]+hop[j-2]+hop[j-3])/(4*HOP);
            if (power>=gate) { sum+=power; n++; }
        }
        if (!n) return -INFINITY;
        mean=sum/n;
        gate=fmax(gate,mean/10);
    }
    return -.691+10*log10(mean);
}

// Three fractional phases plus the original sample, Blackman-windowed
// sinc. Carry the interpolation window across scene boundaries.
static void measure(const char *name, int first, int last) {
    enum { HALF=16 };
    double h[3][2*HALF], peak=0, tp=0;
    const double pi=acos(-1);
    for (int phase=0; phase<3; phase++) for (int k=0; k<2*HALF; k++) {
        double x=k-HALF+1-.25*(phase+1), w=pi*x/HALF;
        h[phase][k]=sin(pi*x)/(pi*x)*(.42+.5*cos(w)+.08*cos(2*w));
    }
    for (int i=2*first; i<2*last; i++) {
        assert(isfinite(audio[i]));
        peak=fmax(peak,fabs(audio[i]));
        for (int j=0; j<3; j++) {
            double x=0;
            for (int k=0; k<2*HALF; k++) {
                int at=i+2*(k-HALF+1);
                if ((unsigned)at<2u*MAX) x+=h[j][k]*audio[at];
            }
            tp=fmax(tp,fabs(x));
        }
    }
    tp=fmax(tp,peak);
    printf("%s %d %.3fs %.2f LUFS %.2f dBFS %.2f dBTP\n",name,first,first/(double)RATE,lufs(first,last),
           20*log10(peak),20*log10(tp));
    assert(tp<=pow(10,-1./20));
}

static int compare(const void *a, const void *b) {
    double x=*(const double *)a, y=*(const double *)b;
    return (x>y)-(x<y);
}

// Three-second windows, one second stride. Gate in power, then rank.
static double range(int length) {
    double hop[MAX/HOP+1]={0}, power[MAX/RATE], sum=0;
    weight(0,length,hop);
    int n=0;
    for (int i=0; i+30<=length/HOP; i+=10) {
        double p=0;
        for (int j=i; j<i+30; j++) p+=hop[j];
        p/=3*RATE;
        if (p<pow(10,(-70+.691)/10)) continue;
        sum+=p;
        power[n++]=p;
    }
    assert(n);
    double gate=sum/n/100;
    int m=0;
    for (int i=0; i<n; i++) if (power[i]>=gate) power[m++]=power[i];
    assert(m);
    qsort(power,m,sizeof *power,compare);
    double lo=10*log10(power[(m-1)*10/100])-.691, hi=10*log10(power[(m-1)*95/100])-.691;
    printf("LRA %d frames gates -70 %.2f survivors %d %d P10 %.2f P95 %.2f range %.2f\n",
           length,10*log10(gate)-.691,n,m,lo,hi,hi-lo);
    return hi-lo;
}

static void calibration(void) {
    for (int i=0; i<30*RATE; i++) audio[2*i]=.1*sin(2*acos(-1)*1000*i/RATE);
    assert(range(30*RATE)<.01);
    for (int i=0; i<15*RATE; i++) audio[2*i]*=.25f;
    assert(fabs(range(30*RATE)-20*log10(4))<.01);
}
