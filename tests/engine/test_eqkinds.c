/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER, the CUSTOM BLACK's MID EQ (app/lb_custom.h LB_KEQ; 27 Dec 2026): what each of its bands is, BELL, CLIP, PHASE (dsp/kick.h
 * kick_me_t's ty). BELLs alone: the kick as without the switch, sample for sample: `rest` says one number for kicks at random, run.sh builds it
 * with the switch and without, one number. CLIP is the bell until it reaches its ceiling;
 * PHASE has the bell's size at every frequency. All of them bounded, a hit like the one before, no tick when one is turned under a kick */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "brk.h"
#include "kick.h"

#if LB_KEQ
static int fails, checks;
#endif
#define CHECK(c, ...) do { checks++; if (getenv("V")) { printf("  "); printf(__VA_ARGS__); printf("\n"); } if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)
#define BLOCK 256u
#define SEC (44100u * 3u)
#define LEAD (BLOCK * 64u + 50u)
static float out[SEC + BLOCK];
typedef struct {
    kick_t k;
    int8_t syn[KS_N];
    kick_lab_t lab;
    kick_x2_t x2;
    kick_px_t px;
    kick_wr_t wr;
    kick_ps_t ps;
    kick_wv_t wv;
    kick_me_t me;
    kick_src_t src;
    float csub;
} kit_t;
static uint32_t seed = 1u;
static uint32_t rnd(uint32_t n)          /* (0 .. n - 1) */
{
    seed = seed * 1664525u + 1013904223u;
    return (seed >> 8) % n;
}
static void put(const kit_t *z)
{
    kick_set(&z->k);
    kick_set_synth(z->syn);
    kick_set_clean_sub(z->csub);
    kick_set_lab(&z->lab);
    kick_set_x2(&z->x2);
    kick_set_px(&z->px);
    kick_set_wr(&z->wr);
    kick_set_ps(&z->ps);
    kick_set_wv(&z->wv);
    kick_set_me(&z->me);
    kick_set_src(&z->src);
    kick_set_stack(0, 0, 0);
    kick_set_solo(0);
}
/* a round SUB that lasts to the next kick, a PUNCH, a drive */
static void plain(kit_t *z)
{
    static const float L[4][4] = {{1.0f, 0.25f, 0.9f, 1.0f}, {0.9f, 0.45f, 0.45f, 1.0f}, {0.0f, 0.3f, 0.5f, 0.7f}, {0.0f, 0.6f, 0.2f, 0.5f}};
    uint32_t i;
    memset(z, 0, sizeof *z);
    for (i = 0; i < 4u; i++) {
        z->k.l[i].level = L[i][0];
        z->k.l[i].pitch = L[i][1];
        z->k.l[i].decay = L[i][2];
        z->k.l[i].tone = L[i][3];
    }
    z->k.intensity = 0.3f;
    z->k.volume = 0.8f;
    z->syn[KS_DROP] = 29;
    z->syn[KS_TIME] = -16;
}
/* a kick at random, whatever is after the drive in one of two */
static void any(kit_t *z)
{
    uint32_t i;
    plain(z);
    for (i = 0; i < 4u; i++) {
        kick_layer_t *l = &z->k.l[i];
        l->level = i ? (float)rnd(101u) * 0.01f : 1.0f;
        l->pitch = (float)rnd(101u) * 0.01f;
        l->decay = (float)rnd(101u) * 0.01f;
        l->tone = (float)rnd(101u) * 0.01f;
        l->fx = (uint8_t)(rnd(2u) ? rnd(KICK_FX) : 0u);
        l->fa = (float)rnd(101u) * 0.01f;
        l->fb = (float)rnd(101u) * 0.01f;
        l->wet = (float)rnd(101u) * 0.01f;
    }
    z->k.intensity = (float)rnd(101u) * 0.01f;
    z->syn[KS_DROP] = (int8_t)(rnd(81u) - 40u);
    z->syn[KS_TIME] = (int8_t)(rnd(81u) - 40u);
    if (rnd(2u)) {
        KICK_TERROR(&z->k) = (uint8_t)rnd(101u);
        KICK_T_DRIVE(&z->k) = (uint8_t)rnd(101u);
        KICK_T_TYPE(&z->k) = (uint8_t)rnd(KICK_T_TYPES);
        KICK_T_SUB(&z->k) = (uint8_t)rnd(101u);
    }
    if (!rnd(3u))
        KICK_TERROR2(&z->k) = (uint8_t)rnd(101u);
    if (!rnd(3u)) {
        z->px.xo = (uint8_t)rnd(KICK_XO_N + 1u);
        z->px.sdrv = (uint8_t)rnd(101u);
    }
    if (rnd(2u))
        for (i = 0; i < 3u; i++)
            z->px.eq_g[i] = (int8_t)(rnd(37u) - 18u);
    if (!rnd(3u)) {
        z->wr.type = (uint8_t)rnd(KICK_WR_N);
        z->wr.amt = (uint8_t)rnd(101u);
        z->wr.tone = (uint8_t)rnd(101u);
        z->wr.mix = (uint8_t)rnd(101u);
    }
    if (!rnd(3u)) {
        z->me.clip = (uint8_t)rnd(KICK_GL_N);
        z->me.push = (uint8_t)rnd(37u);
        z->me.out = (int8_t)(rnd(37u) - 24u);
    }
    if (!rnd(3u))
        z->csub = (float)rnd(101u) * 0.01f;
    z->src.sub = (uint8_t)(rnd(2u) ? rnd(KSM_N) : 0u);
    z->src.col = (uint8_t)rnd(101u);
    z->src.punch = (uint8_t)(rnd(2u) ? rnd(KPM_N) : 0u);
    for (i = 0; i < 4u; i++) {
        z->src.p[i] = (uint8_t)rnd(101u);
        z->me.g[i] = (int8_t)(rnd(4u) ? rnd(49u) - 24u : 0u);
        z->me.f[i] = (int8_t)(rnd(41u) - 20u);
        z->me.q[i] = (int8_t)(rnd(25u) - 8u);
    }
}
/* a kick every spb samples; from block kb (0: never) on it is to; bands to kinds, a word */
static void run(const kit_t *z, float spb, uint32_t kb, const kit_t *to, uint32_t n)
{
    uint32_t p, k = 0u, h = LEAD;
    kick_init();
    put(z);
    for (p = 0; p < n; p += BLOCK) {
        uint16_t at[1];
        uint32_t nat = 0u;
        if (kb && p == kb * BLOCK)
            put(to);
        if (h < p + BLOCK) {
            kick_beat(h - p);
            at[nat++] = (uint16_t)(h - p);
            h = LEAD + (uint32_t)((float)++k * spb);
        }
        kick_set_beat(spb);
        kick_pitches(0);
        kick_render(out + p, BLOCK, at, nat);
        kick_last(out + p, BLOCK, 1.0f, at, nat);
    }
}
#if LB_KEQ
static double unlike(const float *x, const float *y, uint32_t n)   /* (dB of x) */
{
    double e = 0.0, s = 1e-12;
    uint32_t i;
    for (i = 0; i < n; i++) {
        e += (double)(y[i] - x[i]) * (y[i] - x[i]);
        s += (double)x[i] * x[i];
    }
    return 10.0 * log10(e / s + 1e-12);
}
static double peak(const float *x, uint32_t n)
{
    double m = 0.0;
    uint32_t i;
    for (i = 0; i < n; i++)
        m = x[i] == x[i] ? fmax(m, fabs((double)x[i])) : 1e9;
    return m;
}
static double jump(const float *x, uint32_t n)   /* (its largest step) */
{
    double m = 0.0;
    uint32_t i;
    for (i = 1; i < n; i++)
        m = fmax(m, fabs((double)x[i] - x[i - 1u]));
    return m;
}
static double at_hz(const float *x, uint32_t n, double hz)   /* (one line of its spectrum, dB) */
{
    double c = 2.0 * cos(6.283185307179586 * hz / 44100.0), a = 0.0, b = 0.0, t;
    uint32_t i;
    for (i = 0; i < n; i++) {
        t = x[i] + c * a - b;
        b = a;
        a = t;
    }
    return 10.0 * log10(a * a + b * b - c * a * b + 1e-9);
}
#endif
static int rest(void)
{
    uint32_t i, j, h = 2166136261u, w;
    kit_t z;
    for (i = 0; i < 60u; i++) {
        any(&z);
        run(&z, 44100.0f * 60.0f / (120.0f + (float)rnd(130u)), 0u, 0, 44100u);
        for (j = 0; j < 44100u; j++) {
            memcpy(&w, &out[j], 4u);
            h = (h ^ w) * 16777619u;
        }
    }
    printf("%08x\n", h);
    return 0;
}
#if LB_KEQ
static void bands(kit_t *z, uint32_t ty, int g, int q)   /* (all four the same) */
{
    uint32_t b;
    for (b = 0; b < 4u; b++) {
        z->me.g[b] = (int8_t)g;
        z->me.q[b] = (int8_t)q;
    }
    z->me.ty = (uint8_t)(ty * 0x55u);
}
int main(int argc, char **argv)
{
    static float b[SEC], c[SEC];
    static const char *const NM[KICK_ME_N] = {"BELL", "CLIP", "PHASE"};
    float spb = 44100.0f * 60.0f / 160.0f;
    uint32_t L = (uint32_t)spb, i, j, t;
    kit_t z, w;
    double u, v, m;
    if (argc > 1 && !strcmp(argv[1], "rest"))
        return rest();
    plain(&z);
    /* a PHASE has the size of its bell (from 8 on: of its SHELF) at every frequency (one hit; nothing after it), and another wave */
    for (i = 0; i < 16u; i++) {
        uint32_t n = 40000u;
        z.k.l[KL_SUB].decay = 0.5f;
        w = z;
        w.me.g[i & 3u] = (int8_t)(i & 4u ? -9 : 9);
        w.me.q[i & 3u] = (int8_t)(i & 8u ? KICK_EQ_SH - 2 : 2);
        run(&w, 1e6f, 0u, 0, LEAD + n);
        memcpy(b, out, sizeof b);
        w.me.ty = (uint8_t)(KICK_ME_PHASE << 2u * (i & 3u));
        run(&w, 1e6f, 0u, 0, LEAD + n);
        for (m = 0.0, j = 0; j < 24u; j++) {
            double hz = 40.0 * pow(2.0, j / 3.5), p = at_hz(b + LEAD, n, hz), q = at_hz(out + LEAD, n, hz);
            m = fmax(m, fabs(p - q));
        }
        CHECK(m < 0.5, "band %u%s PHASE at %+d DB: its curve as an EQ, %.2f dB away", (i & 3u) + 1u, i & 8u ? " SHELF" : "", w.me.g[i & 3u], m);
        u = unlike(b + LEAD, out + LEAD, n);
        CHECK((i & 3u) > 1u || u > -20.0, "band %u PHASE: another wave, %.1f dB", (i & 3u) + 1u, u);
    }
    /* a CLIP is the bell until it reaches the ceiling, and lets nothing past it */
    plain(&z);
    for (i = 0; i < 2u; i++) {
        w = z;
        w.k.intensity = 0.0f;
        for (j = 0; j < 4u; j++)
            w.k.l[j].level *= i ? 1.0f : 0.05f;
        bands(&w, KICK_ME_BELL, i ? 9 : 6, 0);
        run(&w, spb, 0u, 0, SEC);
        memcpy(b, out, sizeof b);
        w.me.ty = 0x55u;
        run(&w, spb, 0u, 0, SEC);
        if (!i)
            CHECK(!memcmp(b, out, sizeof b), "CLIP under its ceiling: the bell, sample for sample (peak %.2f)", peak(b, SEC));
        else {
            v = peak(b, SEC);
            u = peak(out, SEC);
            CHECK(u < 0.8 * 1.05 && v > u * 1.5, "CLIP: a peak of %.2f, its bell's %.2f", u, v);
        }
    }
    /* every kind at random on kicks at random: bounded, the third hit the second again */
    for (i = 0; i < 90u; i++) {
        float s = 44100.0f * 60.0f / (float)(120u + rnd(120u));
        any(&z);
        z.src.sub = 0u;                  /* (the SUBs by chance, in the tempo: no hit the one before; no part of this) */
        z.src.punch = 0u;
        z.me.ty = (uint8_t)rnd(256u);
        for (j = 0; i >= 40u && j < 4u; j++) {   /* (the GAINs and the SHELVES of the new ranges with them) */
            z.me.g[j] = (int8_t)(rnd(2u * KICK_ME_DB + 1u) - KICK_ME_DB);
            z.me.q[j] = (int8_t)(KICK_EQ_QLO + (int32_t)rnd(17u - (uint32_t)KICK_EQ_QLO));
        }
        if (i < 8u)
            bands(&z, 1u + i % 2u, i & 2u ? 24 : -24, i < 4u ? -8 : 16);
        run(&z, s, 0u, 0, SEC);
        u = peak(out, SEC);
        CHECK(u < 8.0, "kinds %02x at random: a peak of %.2f", z.me.ty, u);
    }
    plain(&z);
    KICK_TERROR(&z.k) = 50u;
    for (t = 0; t < KICK_ME_N; t++) {    /* (four BELLs turned from -24 to 6 DB there: 1.33 of the kicks' own largest step) */
        w = z;
        bands(&w, t, 6, 4);
        run(&w, spb, 0u, 0, SEC);
        u = unlike(out + LEAD + L + 400u, out + LEAD + (uint32_t)(4.0f * spb) + 400u, L - 410u);
        CHECK(u < -40.0, "four %s: hit 5 is hit 2, %.1f dB", NM[t], u);
        memcpy(c, out, sizeof c);
        for (i = 0; i < KICK_ME_N; i++) {   /* (one kind to another under a kick, at eight places) */
            kit_t y = z;
            if (i == t)
                continue;
            bands(&y, i, 6, 4);
            run(&y, spb, 0u, 0, SEC);
            m = fmax(jump(c, SEC), jump(out, SEC));
            for (j = 0; j < 8u; j++) {
                uint32_t kb = (LEAD + L + L / 5u + j * L / 11u) / BLOCK;
                run(&w, spb, kb, &y, SEC);
                u = jump(out + kb * BLOCK - 4u, 600u);
                CHECK(u < m * 1.35, "%s to %s: no tick at %u, %.3f of %.3f", NM[t], NM[i], j, u, m);
            }
        }
    }
    /* a 3, nobody's: a BELL */
    any(&z);
    z.me.ty = 0xFFu;
    run(&z, spb, 0u, 0, SEC);
    memcpy(c, out, sizeof c);
    z.me.ty = 0u;
    run(&z, spb, 0u, 0, SEC);
    CHECK(!memcmp(c, out, sizeof c), "a kind it doesn't know: the bells");
    printf("test_eqkinds: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
#else
int main(void) { return rest(); }
#endif
