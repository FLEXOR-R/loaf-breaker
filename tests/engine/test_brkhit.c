/* SPDX-License-Identifier: MPL-2.0 */
/* A drum on the break's own hit while the break's second bar is written over (28 Dec 2026; the CUSTOM BLACK's, app/lb_custom.h LB_BHIT: ui/perchit.c reads
 * another break's hit there): dsp/perc.c alone. What still sounds plays the break as it was, sample for sample, then lets go in time: never the other
 * break, no step. A break whole, or a hit that ends before the part written over: as it was. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "perc.h"
#include "brk.h"
#include "brk_math.h"
#define N 256u
#define LEN 65536u
#define MID (LEN / 2u)
#define BLOCKS 400u
static int16_t pcm[LEN];
float brk_pic_mem[BRK_PIC_WORDS];                 /* (brk.c's: the drums' picture's work) */
static brk_break_t brk;
const brk_break_t *brk_get_break(void) { return &brk; }

static void sines(void)
{
    uint32_t i;
    for (i = 0; i < LEN; i++) {          /* (a sine of 256 samples, a parabola's halves) */
        int32_t p = (int32_t)(i & 255u), h = p & 127, y = h * (128 - h) * 2;
        pcm[i] = (int16_t)(p < 128 ? y : -y);
    }
}
/* one hit of the snare's slice, the second bar written over from block `at` on (0 never), wr said two blocks before */
static void run(float *o, uint32_t at)
{
    uint32_t b, i;
    sines();
    brk.wr = 0u;
    perc_init();
    for (b = 0; b < BLOCKS; b++) {
        if (at && b + 2u == at)
            brk.wr = (uint16_t)(MID >> BRK_WR_SH);
        if (at && b == at)
            for (i = MID; i < LEN; i++)
                pcm[i] = 30000;
        if (!b)
            perc_hit(PV_SNARE);
        perc_render(o + b * N, N, 0, 0, 0u);
    }
}
int main(void)
{
    static float a[BLOCKS * N], w[BLOCKS * N];
    static const uint32_t AT[] = {3u, 20u, 60u, 61u, 90u, 120u, 200u};
    uint8_t x[PX_N] = {0};
    perc_t p;
    uint32_t s, k, i, bad = 0u;
    perc_defaults(&p);
    p.volume = 1.0f;
    p.v[PV_SNARE] = (perc_voice_t){1.0f, 0.5f, 1.0f, 0.5f, 0.5f, 0.0f};   /* (DECAY whole: to the break's end) */
    perc_set(&p);
    x[PX_PRE] = PP_BRK;
    x[PX_RSV] = PX_BREAK;
    perc_set_x(PV_SNARE, x);
    brk.pcm = pcm;
    brk.len = LEN;
    brk.rate = 44100u;
    brk.bars = 2u;
    brk.nslices = 4u;
    for (s = 0; s < 5u; s++)
        brk.slice[s] = s * LEN / 4u;
    for (s = 0; s < 4u; s++) {           /* (the hit in each quarter; the last two are being written over) */
        for (i = 0; i < 4u; i++)
            brk.roles[i] = i == s ? 1u << BRK_ROLE_SNARE : 0u;
        run(a, 0u);
        for (k = 0; k < sizeof AT / sizeof AT[0]; k++) {
            float st = 0.0f, sa = 0.0f, top = 0.0f;
            uint32_t to = 0u, place = AT[k] * N + s * LEN / 4u, end = place < MID ? MID - s * LEN / 4u : (AT[k] - 2u) * N;
            run(w, AT[k]);
            while (to < BLOCKS * N && w[to] == a[to])
                to++;
            for (i = 1; i < BLOCKS * N; i++) {
                float d = w[i] - w[i - 1u], e = a[i] - a[i - 1u];
                st = d > st ? d : -d > st ? -d : st;
                sa = e > sa ? e : -e > sa ? -e : sa;
                if (i > to + 2u * N && (w[i] > top || -w[i] > top))
                    top = w[i] > 0.0f ? w[i] : -w[i];
            }
            if (to < BLOCKS * N && (to + 2u * N < end || to > end + 2u || st > sa * 1.5f || top > 1e-3f)) {
                printf("  FAIL hit in quarter %u, written over from block %u: the same %u samples (%u at most), step %.4f of %.4f, then %.4f\n", s + 1u, AT[k],
                       to, end, (double)st, (double)sa, (double)top);
                bad++;
            }
        }
    }
    printf("%s a drum's hit of the break while its second bar is written over\n", bad ? "FAIL" : "  ok");
    return bad != 0u;
}
