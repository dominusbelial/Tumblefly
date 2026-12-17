// SPDX-License-Identifier: GPL-3.0-or-later
// Print the factory catalogue in the same order as SOUND and FX → AMP.
#include <stdio.h>
#include "../src/engine/presets.h"

static void names(const int *ids, int count) {
    for (int i=0; i<count; i++) printf("%s%s",i ? ", " : "",preset[ids[i]].name);
}

int main(void) {
    static const Bank full={.pack=true};
    printf("**%d built-in presets** in %d categories. The [optional sound pack](#sound-pack) adds %d presets.\n",
           PRESETS,categories(NULL),ALL_PRESETS-PRESETS);
    puts("\n| SOUND category | Built-in | Presets |\n| --- | ---: | --- |");
    int total=0;
    for (int cat=0; cat<categories(&full); cat++) {
        int ids[ALL_PRESETS];
        int n=preset_group(NULL,cat,ids);
        int all=preset_group(&full,cat,ids);
        printf("| %s | %d | ",category_name[cat],n);
        names(ids,n);
        if (all>n) {
            printf("%s**PACK (%d)** ",n ? "<br>" : "",all-n);
            names(ids+n,all-n);
        }
        puts(" |");
        total+=all;
    }
    printf("\n**FX → AMP (%d presets)** ",AMP_PRESETS);
    names(amp_sound,AMP_PRESETS);
    puts(".");
    return total!=ALL_PRESETS;
}
