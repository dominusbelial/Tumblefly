// SPDX-License-Identifier: GPL-3.0-or-later
// RV 297 I, Le Cène plate 520, first eight bars, repeated eighths.
// Each pair of numbers is the pitch for beats 1-2 and 3-4. The print
// shares the last line between organ and cello. See CREDITS.
static void winter_opening(void) {
    static const int part[][16]={
        { 0, 0, 0, 0, 0, 0,82,82,82,82,80,80,74,74,75,75}, // principale p14
        { 0, 0, 0, 0, 0, 0,82,82,82,82,80,80,74,74,75,75}, // primo p12
        { 0, 0, 0, 0,74,74,74,74,74,74,72,72,70,70,72,72}, // secondo p12
        { 0, 0,67,67,67,67,67,67,67,67,68,65,65,65,69,69}, // alto p8
        {53,53,53,53,53,53,53,53,52,52,53,53,53,53,53,53}  // basso p9
    };
    grid(6,9,76);
    for (int t=0; t<6; t++) {
        s.instrument[t]=preset_sound((int[]){VIOLIN_BRIDGE,VIOLIN_SECTION,VIOLIN_SECTION,VIOLA,CELLO,HARPSICHORD}[t]);
        s.instrument[t].param[PAN]=(int[]){0,-32,30,-13,9,17}[t];
        s.volume[t]=(int[]){59,43,50,54,56,29}[t];
        s.send[t][1]=16;
        for (int i=0; i<64; i++) {
            int key=part[t==5 ? 4 : t][i/4];
            if (key) cell(t,2*i,0,key,t,(i%2 ? 64 : 77)+i/8,i%2 ? 6 : 8,0);
        }
    }
}
