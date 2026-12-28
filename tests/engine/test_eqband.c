/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER, the CUSTOM BLACK's kick: the bands of the PRE EQ and of the MID EQ, further (app/lb_custom.h LB_KEQ; 27 Dec 2026). Built twice, with
 * -DLB_KEQ=0 and 1: `rest` writes a sum of 200 random kicks, their bands anywhere in the ranges of before, some turned as they sound, and run.sh
 * compares the two: sample for sample the same. Alone (LB_KEQ 1): GAIN goes on past the old ends and stops at the new ones; a SHELF
 * takes or gives its GAIN under its FREQ and nothing over it, in the engine as on the picture; past its Q's end nothing more; any of them at its
 * end, the kick is finite, heard and in its bounds */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "brk.h"
#include "kick.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (getenv("V")) { printf("  "); printf(__VA_ARGS__); printf("\n"); } if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)
#define BLOCK 256u
#define LEN (BLOCK * 172u)               /* (a second: a kick at 200 BPM, three and a bit) */
static float out[LEN];
static uint32_t rs = 1u;
static uint32_t rnd(void) { rs ^= rs << 13; rs ^= rs >> 17; rs ^= rs << 5; return rs; }
static int ri(int lo, int hi) { return lo + (int)(rnd() % (uint32_t)(hi - lo + 1)); }
static float rf(float lo, float hi) { return lo + (hi - lo) * (float)(rnd() & 0xFFFFFFu) / 16777215.0f; }
typedef struct { kick_t k; int8_t syn[KS_N]; kick_src_t src; kick_px_t px; kick_me_t me; } kit_t;
static void put(const kit_t *z)
{
    kick_set(&z->k);
    kick_set_synth(z->syn);
    kick_set_src(&z->src);
    kick_set_px(&z->px);
    kick_set_me(&z->me);
}
static void run(const kit_t *z, const kit_t *to)   /* (to, 0 or what it is from the middle of the second kick on) */
{
    uint32_t p, h = 50u;
    kick_init();
    put(z);
    for (p = 0; p < LEN; p += BLOCK) {
        uint16_t at[1];
        uint32_t nat = 0u;
        if (to && p == 70u * BLOCK)
            put(to);
        if (h < p + BLOCK) {
            kick_beat(h - p);
            at[nat++] = (uint16_t)(h - p);
            h += 13230u;
        }
        kick_set_beat(13230.0f);
        kick_pitches(0);
        kick_render(out + p, BLOCK, at, nat);
        kick_last(out + p, BLOCK, 1.0f, at, nat);
    }
}
static void layers(kit_t *z, float drive)
{
    uint32_t i;
    memset(z, 0, sizeof *z);
    for (i = 0; i < KICK_LAYERS; i++) {
        kick_layer_t *l = &z->k.l[i];
        l->level = rf(0.0f, 1.0f);
        l->pitch = rf(0.1f, 0.9f);
        l->decay = rf(0.1f, 1.0f);
        l->tone = rf(0.0f, 1.0f);
        l->fx = (uint8_t)ri(0, 2);
        l->wet = rf(0.0f, 1.0f);
    }
    z->k.intensity = drive;
    z->k.volume = 0.8f;
    for (i = 0; i < KS_N; i++)
        z->syn[i] = (int8_t)(ri(0, 2) ? 0 : ri(-50, 50));
}
static void bands(kit_t *z, int gp, int gm, int lo)
{
    static const int FL[3] = {-24, -59, -87}, FH[3] = {86, 51, 24};
    uint32_t i;
    for (i = 0; i < 3u; i++) {
        z->px.eq_g[i] = (int8_t)(ri(0, 3) ? ri(-gp, gp) : 0);
        z->px.eq_f[i] = (int8_t)ri(FL[i], FH[i]);
    }
    z->px.eq_q = (int8_t)ri(lo, 12);
    z->px.eq_qe[0] = (int8_t)ri(lo, 12);
    z->px.eq_qe[1] = (int8_t)ri(lo, 12);
    for (i = 0; i < 4u; i++) {
        z->me.g[i] = (int8_t)(ri(0, 3) ? ri(-gm, gm) : 0);
        z->me.f[i] = (int8_t)ri(-36, 36);
        z->me.q[i] = (int8_t)ri(lo, 16);
    }
}
#if LB_KEQ
static double level(void)
{
    double e = 0.0;
    uint32_t i;
    for (i = LEN / 2u; i < LEN; i++)
        e += (double)out[i] * out[i];
    return 10.0 * log10(e / (LEN / 2u) + 1e-20);
}
/* one kick by itself, a narrow band ringing on after its layers: where it ends, the largest step into silence (28 Dec 2026: it was cut there, half of
 * full scale at PRE LOW 40 Hz +36 dB, Q 6.4) */
static double cut(int g, int f, int q, float decay)
{
    static float o[BLOCK * 1034u];       /* (6 s) */
    kit_t z;
    uint32_t p, i, n = sizeof o / sizeof o[0];
    double s = 0.0;
    memset(&z, 0, sizeof z);
    kick_init();
    kick_preset(&z.k, 0u);
    z.k.l[KL_SUB].decay = decay;
    z.k.intensity = 0.6f;
    z.k.volume = 0.8f;
    KICK_TERROR(&z.k) = 40u;
    z.px.eq_g[0] = (int8_t)g;
    z.px.eq_f[0] = (int8_t)f;
    z.px.eq_qe[0] = (int8_t)q;
    put(&z);
    kick_set_beat(16537.0f);
    for (p = 0; p < n; p += BLOCK) {
        uint16_t at[1] = {50u};
        kick_pitches(0);
        kick_render(o + p, BLOCK, at, p == 0u);
        kick_last(o + p, BLOCK, 1.0f, at, p == 0u);
    }
    for (i = 4000u; i + 64u < n; i++)
        if (o[i] == 0.0f && o[i + 63u] == 0.0f && fabs((double)o[i - 1u]) > s)
            s = fabs((double)o[i - 1u]);
    return o[n - 1u] == 0.0f ? s : 9.0;  /* (9: it never ends) */
}
/* a round SUB alone, low, nothing that bites: the filter as it is */
static void round_kit(kit_t *z, float level0)
{
    memset(z, 0, sizeof *z);
    z->k.l[KL_SUB].level = level0;
    z->k.l[KL_SUB].pitch = 0.25f;
    z->k.l[KL_SUB].decay = 1.0f;
    z->k.l[KL_SUB].tone = 1.0f;
    z->k.volume = 0.8f;
    z->syn[KS_DROP] = -50;
}
#endif
int main(int argc, char **argv)
{
    kit_t z, y;
    uint32_t i, j;
    if (argc > 1 && !strcmp(argv[1], "rest")) {
        for (i = 0; i < 200u; i++) {
            uint32_t sum = 2166136261u, w;
            layers(&z, rf(0.0f, 1.0f));
            bands(&z, 18, 24, -8);
            if (i & 1u)
                KICK_TERROR(&z.k) = (uint8_t)ri(0, 100);
            y = z;
            bands(&y, 18, 24, -8);
            run(&z, i & 2u ? &y : 0);
            for (j = 0; j < LEN; j++) {
                memcpy(&w, &out[j], 4u);
                sum = (sum ^ w) * 16777619u;
            }
            printf("%u %08x\n", (unsigned)i, (unsigned)sum);
        }
        return 0;
    }
#if LB_KEQ
    {                                    /* a SHELF in the engine: its GAIN far under its FREQ, nothing far over it */
        double d0, a, b;
        int e, g;
        round_kit(&z, 0.05f);
        run(&z, 0);
        d0 = level();
        for (e = 0; e < 2; e++)
            for (g = -12; g <= 12; g += 24) {
                y = z;
                if (e) {
                    y.me.g[3] = (int8_t)g;   /* (3 kHz) */
                    y.me.q[3] = KICK_EQ_SH - 2;
                } else {
                    y.px.eq_g[2] = (int8_t)g;
                    y.px.eq_qe[1] = KICK_EQ_SH - 2;
                }
                run(&y, 0);
                a = level() - d0;
                y = z;
                if (e) {
                    y.me.g[0] = (int8_t)g;
                    y.me.f[0] = -36;     /* (12.5 Hz, held at 20) */
                    y.me.q[0] = KICK_EQ_SH;
                } else {
                    y.px.eq_g[0] = (int8_t)g;
                    y.px.eq_f[0] = -24;
                    y.px.eq_qe[0] = KICK_EQ_SH;
                }
                run(&y, 0);
                b = level() - d0;
                CHECK(fabs(a - g) < 0.4, "%s, a SHELF at 3 kHz of %+d dB: the SUB %+.2f dB", e ? "MID EQ" : "PRE EQ", g, a);
                CHECK(fabs(b) < 0.75 * 12.0 && fabs(b) < fabs(a) - 3.0, "%s, one at 20 Hz: %+.2f dB", e ? "MID EQ" : "PRE EQ", b);
            }
        round_kit(&z, 0.004f);           /* past the old end: +30 dB is 30 */
        run(&z, 0);
        d0 = level();
        y = z;
        y.px.eq_g[2] = 30;
        y.px.eq_qe[1] = KICK_EQ_SH - 2;
        run(&y, 0);
        CHECK(fabs(level() - d0 - 30.0) < 0.8, "PRE EQ, +30 dB: %+.2f dB", level() - d0);
    }
    for (i = 0; i < 24u; i++) {          /* and no click where it ends */
        static const float D[4] = {0.15f, 0.2f, 0.3f, 0.5f};
        int f = i / 4u % 3u == 2u ? 7 : i / 4u % 3u ? 0 : -12;
        double s = cut(KICK_PX_DB, f, i < 12u ? 12 : KICK_EQ_QLO, D[i & 3u]);
        CHECK(s < 0.01, "PRE LOW %+d semitones, %+d dB, %s, decay %.2f: ends on a step of %.3f", f, KICK_PX_DB, i < 12u ? "Q 6.4" : "SHELF 4.00", (double)D[i & 3u], s);
    }
    for (i = 0; i < 6u; i++) {           /* the ends: past them nothing more */
        static float keep[LEN];
        uint32_t bad = 0u;
        rs = 77u + i;
        layers(&z, 0.4f);
        y = z;
        z.px.eq_g[i % 3u] = (int8_t)(i & 1u ? -KICK_PX_DB : KICK_PX_DB);
        y.px.eq_g[i % 3u] = (int8_t)(i & 1u ? -128 : 127);
        z.px.eq_qe[0] = z.px.eq_q = z.px.eq_qe[1] = KICK_EQ_QLO;
        y.px.eq_qe[0] = y.px.eq_q = y.px.eq_qe[1] = -128;
        z.me.g[i & 3u] = (int8_t)(i & 1u ? KICK_ME_DB : -KICK_ME_DB);
        y.me.g[i & 3u] = (int8_t)(i & 1u ? 127 : -128);
        memset(z.me.q, i & 2u ? KICK_EQ_QLO : 16, 4u);
        memset(y.me.q, i & 2u ? -128 : 127, 4u);
        run(&z, 0);
        memcpy(keep, out, sizeof keep);
        run(&y, 0);
        for (j = 0; j < LEN; j++)
            bad += keep[j] != out[j];
        CHECK(!bad, "kick %u, past the ends: %u samples of another", (unsigned)i, (unsigned)bad);
    }
    {                                    /* the picture's curve */
        float q;
        CHECK(kick_eq_q(0.8f, 0) == 0.8f && fabsf(kick_eq_q(1.0f, -8) - 0.25f) < 1e-5f, "a bell's Q as before");
        CHECK(fabsf(kick_eq_q(0.8f, KICK_EQ_SH) - 0.5f) < 1e-5f && fabsf(kick_eq_q(1.0f, KICK_EQ_QLO) - 4.0f) < 1e-3f, "a SHELF's Q, 0.5 to 4");
        for (q = 0.5f; q < 5.0f; q *= 2.0f)
            CHECK(fabsf(kick_eq_db(-24.0f, q, 1, 0.01f) + 24.0f) < 0.1f && fabsf(kick_eq_db(-24.0f, q, 1, 100.0f)) < 0.1f &&
                  fabsf(kick_eq_db(24.0f, q, 1, 1.0f) - 12.0f) < 0.1f && fabsf(kick_eq_db(24.0f, q, 0, 1.0f) - 24.0f) < 0.1f,
                  "Q %.1f: a SHELF its GAIN under, half at FREQ, 0 over; a bell its GAIN at FREQ", (double)q);
    }
    for (i = 0; i < 300u; i++) {         /* anything at all of the new ranges, turned as it sounds: finite, heard, bounded */
        double m = 0.0, off = 0.0;
        rs = 1000u + i;
        layers(&z, rf(0.0f, 1.0f));
        z.k.l[KL_SUB].level = 0.8f;
        z.k.l[KL_SUB].decay = 0.9f;
        bands(&z, KICK_PX_DB, KICK_ME_DB, KICK_EQ_QLO);
        y = z;
        bands(&y, KICK_PX_DB, KICK_ME_DB, KICK_EQ_QLO);
        run(&z, i & 1u ? &y : 0);
        for (j = 0; j < LEN; j++) {
            m = isfinite(out[j]) ? fmax(m, fabs((double)out[j])) : 1e9;
            off += out[j];
        }
        CHECK(m < 16.0 && m > 1e-4, "kick %u: its peak %.4g", (unsigned)i, m);
        CHECK(fabs(off / LEN) < 0.35 * m, "kick %u: its middle %.3f of a peak of %.3f", (unsigned)i, off / LEN, m);
    }
#endif
    printf("eqband: %d checks, %d fails\n", checks, fails);
    return fails != 0;
}
