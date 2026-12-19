/* SPDX-License-Identifier: GPL-3.0-only */
/* The CUSTOM GABBERKIX's twenty kicks as they begin (19 Dec 2026): KICK 1 GABBERKIX's new kick, the others thrown by its
 * dice, each from its own seed, worked out here once (gk_randomize renders kicks to set their loudness: too long for
 * the FM-1's start-up) into app/dsp/gk_presets.h.
 *   cc -O2 -ffp-contract=off -Iapp/dsp tools/gk_presets.c app/dsp/gk_kick.c -o /tmp/gkp && /tmp/gkp > app/dsp/gk_presets.h */
#include <stdio.h>
#include "gk_kick.h"
int main(void)
{
    unsigned n, j;
    gk_init();
    printf("/* SPDX-License-Identifier: GPL-3.0-only */\n/* made by tools/gk_presets.c: never edit it */\n");
    printf("static const int16_t GK_PRE[20][%d] = {\n", (int)GKKP_SRC);
    for (n = 0; n < 20u; n++) {
        gk_params_t p;
        uint32_t seed = 0x9E3779B9u * (n + 7u);
        float db;
        gk_params_default(&p);
        if (n)
            (void)gk_randomize(&p, &seed, &db);
        printf("    {");
        for (j = 0; j < (unsigned)GKKP_SRC; j++)
            printf("%s%d", j ? ", " : "", p.v[j]);
        printf("},\n");
    }
    printf("};\n");
    return 0;
}
