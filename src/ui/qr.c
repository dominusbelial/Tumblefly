// SPDX-License-Identifier: GPL-3.0-or-later
// One small QR Model 2 symbol for the local URL. Version 3-L, byte mode,
// one Reed-Solomon block, checkerboard mask 0.
#include "transfer.h"
#include <stdlib.h>
#include <string.h>

static unsigned multiply(unsigned a, unsigned b) {
    unsigned p=0;
    while (b) {
        if (b&1) p^=a;
        a=(a<<1)^((a&128) ? 0x11d : 0);
        b>>=1;
    }
    return p;
}

static void encode(uint8_t bytes[71], const char *text, int n) {
    bytes[0]=0x40|(n>>4);
    bytes[1]=n<<4;
    for (int i=0; i<n; i++) {
        bytes[i+1]|=(unsigned char)text[i]>>4;
        bytes[i+2]=text[i]<<4;
    }
    for (int i=n+2; i<55; i++) bytes[i]=(i-n)%2 ? 0x11 : 0xec;
    // Generator roots alpha^0 ... alpha^14 in GF(256).
    uint8_t g[16]={1};
    for (int i=1, root=1; i<=15; i++,root=multiply(root,2))
        for (int j=i; j; j--) g[j]^=multiply(root,g[j-1]);
    uint8_t *ecc=bytes+55;
    for (int i=0; i<55; i++) {
        int lead=bytes[i]^ecc[0];
        for (int j=0; j<15; j++) ecc[j]=ecc[j+1]^multiply(lead,g[j+1]);
    }
}

void transfer_qr(uint8_t qr[QR_SIDE][QR_SIDE], const char *text) {
    enum { N=QR_SIDE };
    uint8_t bytes[71]={0};
    size_t n=strlen(text);
    if (n>53) return;
    encode(bytes,text,n);
    memset(qr,2,N*N);
    for (int i=0; i<N; i++) qr[6][i]=qr[i][6]=!(i&1);
    for (int i=0; i<4; i++) {
        int cx=i==3 ? 22 : i==1 ? N-4 : 3, cy=i==3 ? 22 : i==2 ? N-4 : 3;
        for (int y=0; y<N; y++) for (int x=0; x<N; x++) {
            int dx=abs(x-cx), dy=abs(y-cy), d=dx>dy ? dx : dy;
            if (i==3 && d<=2) qr[y][x]=d!=1;
            if (i!=3 && d<=4) qr[y][x]=d<=1 || d==3;
        }
    }
    // BCH protected format bits for L/0, repeated by the other finders.
    for (int i=0; i<15; i++) {
        int bit=(0x77c4>>i)&1;
        if (i<8) qr[i<6 ? i : i+1][8]=qr[8][N-1-i]=bit;
        else qr[8][i==8 ? 7 : 14-i]=qr[N-15+i][8]=bit;
    }
    qr[N-8][8]=1;
    int k=0, up=1;
    for (int right=N-1; right>0; right-=2,up=!up) {
        if (right==6) right--;
        for (int row=0; row<N; row++) for (int x=right; x>=right-1; x--) {
            int y=up ? N-1-row : row;
            if (qr[y][x]!=2) continue;
            qr[y][x]=((bytes[k/8]>>(7-k%8))&1)^!((x+y)&1);
            k++;
        }
    }
}
