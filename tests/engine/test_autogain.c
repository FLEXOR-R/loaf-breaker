/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: AUTO GAIN's part of the engine (23 Dec 2026, KICK › MORE › LEVEL; app/lb_custom.h LB_AG), built with
 * -DLB_AG=1 whatever the edition: brk_ear (how loud a kick is to an ear) and brk_fx_even_out (the limiter, then the kick's
 * gain and the rest's). OFF is today's sound sample for sample; on, a kick is itself but for how loud; the break and the
 * drums by the rest's gain alone; nothing over what it was; no step in it. (tests/engine/run.sh) */
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "brk.h"
#include "brk_fx.h"
#include "kick.h"

#define BLK 256u
#define N (BLK * 344u)                   /* (2 s) */
static float kick[N], brk[N], perc[N], drums[N], ol[N], or_[N], nl[N], nr[N];
static int16_t rumble[4096];
static int fails;
static void ok(int c, const char *what, float a, float b)
{
    if (!c)
        fails++;
    printf("%s %s (%.4f, %.4f)\n", c ? "  ok" : "FAIL", what, (double)a, (double)b);
}
static float dbf(float x) { return 20.0f * log10f(x); }
/* a kick every beat at 230 BPM: the plain 909 (preset 0) or a built-in one, its volume 0.8 */
static void make_kick(uint32_t preset, float *out)
{
    kick_t k;
    uint32_t i, beat = (uint32_t)(44100.0f * 60.0f / 230.0f), next = 0u;
    kick_init();
    memset(rumble, 0, sizeof rumble);
    kick_rumble_buf(rumble, 4096u);
    kick_defaults(&k);
    kick_preset(&k, preset);
    k.volume = 0.8f;
    kick_set(&k);
    for (i = 0; i < N; i += BLK) {
        uint16_t at = (uint16_t)(next - i);
        uint32_t n = next < i + BLK;
        memset(out + i, 0, BLK * sizeof(float));
        kick_render(out + i, BLK, &at, n);
        if (n)
            next += beat;
    }
}
/* the chain and the end of the mix as app_render has them: late 0 the limiter in the chain (no AUTO GAIN), 1 after it */
static void mix(const float *k, const float *b, const float *p, float gk, float gr, int late, float *l, float *r)
{
    uint32_t i, j, on;
    brk_fx_t f;
    brk_fx_init();
    brk_fx_defaults(&f);
    for (i = 0; i < BRK_FX_SLOTS; i++)
        f.slot[i].on = 0u;
    brk_fx_set(&f);
    on = brk_fx_even(gk, gr, (uint32_t)late);   /* (1: the chain leaves its limiter by itself) */
    brk_fx_late_limit(1u);
    for (i = 0; i < 700u; i++) {         /* (as each time: the limiter pushed, then 4 s of nothing; the gains there) */
        static float z[BLK], zl[BLK], zr[BLK];
        for (j = 0; j < BLK; j++)
            z[j] = i < 4u ? 2.0f : 0.0f;
        brk_fx_process(z, 0, 0, 0, z, zl, zr, BLK, 0u);
        brk_fx_even_out(zl, zr, z, z, 0, BLK);
    }
    for (i = 0; i < N; i += BLK) {
        for (j = 0; j < BLK; j++)
            drums[i + j] = k[i + j] + (p ? p[i + j] : 0.0f);
        brk_fx_late_limit((uint32_t)late && !on);   /* (gains of 1 and 1: left out by hand, to compare) */
        brk_fx_process(b + i, 0, 0, 0, drums + i, l + i, r + i, BLK, 0u);
        if (late)
            brk_fx_even_out(l + i, r + i, drums + i, drums + i, p ? p + i : 0, BLK);   /* (what joined, the snare in it) */
    }
    brk_fx_late_limit(0u);
}
static float ear(const float *x, float g)   /* (dB over the last second) */
{
    uint32_t i;
    float y = 0.0f, n = 0.0f;
    for (i = 0; i < N; i += BLK) {
        float e = brk_ear(x + i, BLK, g);
        if (i >= N / 2u) {
            y += e;
            n += (float)BLK;
        }
    }
    return 3.0103f * log2f(y / n + 1e-9f);
}
int main(void)
{
    static float quiet[N], loud[N];
    uint32_t i, m;
    float a, b, w, pk, px;
    make_kick(0u, quiet);                /* the plain 909 */
    make_kick(KICK_PRESET_TERROR, loud);
    for (i = 0; i < N; i++) {            /* (a break: noise and a tone in 16ths; the snare: noise on 2 and 4) */
        static uint32_t s = 1u;
        float n;
        s = s * 1664525u + 1013904223u;
        n = (float)(int32_t)s * (1.0f / 2147483648.0f);
        brk[i] = 0.45f * n * expf(-(float)(i % 5752u) / 1500.0f) + 0.2f * sinf((float)i * 0.031f);
        perc[i] = 0.5f * n * expf(-(float)(i % 23008u) / 3000.0f);
    }
    /* 1: off, and 1 and 1 through the limiter after the chain: the same samples */
    for (m = 0; m < 2u; m++) {
        const float *k = m ? loud : quiet;
        mix(k, brk, perc, 1.0f, 1.0f, 0, ol, or_);
        ok(!brk_fx_even_on(), "OFF: nothing on", 0.0f, 0.0f);
        mix(k, brk, perc, 1.0f, 1.0f, 1, nl, nr);
        ok(!memcmp(ol, nl, sizeof ol) && !memcmp(or_, nr, sizeof or_), "1 and 1: the same samples", (float)m, 0.0f);
    }
    /* 2: a loud kick alone, 6 dB off it: itself, 6 dB down, once there (~2 ms) */
    memset(brk, 0, sizeof brk);
    mix(loud, brk, 0, 1.0f, 1.0f, 0, ol, or_);
    mix(loud, brk, 0, 0.5f, 0.63f, 1, nl, nr);
    ok(brk_fx_even_on() != 0u, "on", 0.0f, 0.0f);
    for (w = 0.0f, i = BLK * 4u; i < N; i++)
        w = fmaxf(w, fabsf(nl[i] - 0.5f * ol[i]));
    ok(w < 1e-4f, "a kick at half: the same sound, 6 dB down", w, 1e-4f);
    /* 3: with a break and a snare: what isn't the kick by the rest's gain, the kick by its own; nothing over what it was */
    for (i = 0; i < N; i++) {
        static uint32_t s = 7u;
        s = s * 1664525u + 1013904223u;
        brk[i] = 0.05f * (float)(int32_t)s * (1.0f / 2147483648.0f);
        perc[i] = 0.05f * sinf((float)i * 0.4f);
        kick[i] = quiet[i] * 0.3f;       /* (under the limiter: all of it plain sums) */
    }
    mix(kick, brk, perc, 1.0f, 1.0f, 0, ol, or_);
    mix(kick, brk, perc, 0.6f, 0.4f, 1, nl, nr);
    for (w = 0.0f, i = N / 2u; i < N; i++)
        w = fmaxf(w, fabsf(nl[i] - (0.6f * kick[i] + 0.4f * (ol[i] - kick[i]))));
    ok(w < 2e-4f, "the kick by its gain, the break and the snare by the rest's", w, 2e-4f);
    for (i = 0; i < N; i++)
        brk[i] *= 12.0f, perc[i] *= 8.0f;
    mix(loud, brk, perc, 1.0f, 1.0f, 0, ol, or_);
    mix(loud, brk, perc, 0.5f, 0.63f, 1, nl, nr);
    for (pk = px = 0.0f, i = N / 2u; i < N; i++) {
        pk = fmaxf(pk, fabsf(ol[i]));
        px = fmaxf(px, fabsf(nl[i]));
    }
    ok(px <= 0.95f && px < pk, "never over what it was", dbf(px), dbf(pk));
    /* 4: the gains turned in a beat: no step in it: the kick's there in 2 ms, the rest's slower */
    for (i = 0; i < N; i++)
        brk[i] = 0.2f, kick[i] = 0.2f;
    mix(kick, brk, 0, 1.0f, 1.0f, 1, nl, nr);
    ok(brk_fx_even(0.5f, 0.63f, 1u) == 1u && !brk_fx_even(0.5f, 0.63f, 0u) && brk_fx_even(0.5f, 0.63f, 1u) == 1u,
       "at work, the kick around the chain alone", 1.0f, 1.0f);
    for (w = 0.0f, a = 0.0f, m = 0; m < 40u; m++) {
        brk_fx_process(brk, 0, 0, 0, kick, nl, nr, BLK, 0u);
        brk_fx_even_out(nl, nr, kick, kick, 0, BLK);
        for (i = 0; i < BLK; i++) {
            if (a != 0.0f)
                w = fmaxf(w, fabsf(nl[i] - a));
            a = nl[i];
        }
    }
    ok(w < 0.0045f, "no step as the gains turn", w, 0.0045f);
    ok(fabsf(a - (0.2f * 0.5f + 0.2f * 0.63f)) < 1e-4f, "both there in the end", a, 0.226f);
    /* 5: the ear: a plain 909 (without the app's SYNTH and KICK EQ), a twisted kick far over it, gain read as gain (under
     * its limiter), finite with silence and with anything */
    a = ear(quiet, 1.0f);
    ok(fabsf(a + 7.3f) < 0.5f, "a plain 909", a, -7.3f);
    b = ear(loud, 1.0f);
    ok(b - a > 6.0f && b - a < 12.0f, "TERROR over it", b - a, 9.0f);
    b = ear(quiet, 0.25f) - ear(quiet, 0.125f);
    ok(fabsf(b - 6.0206f) < 0.05f, "6 dB of gain are 6 dB", b, 6.0206f);
    memset(kick, 0, sizeof kick);
    b = ear(kick, 1.0f);
    ok(b < -40.0f && b > -200.0f, "silence", b, 0.0f);
    for (i = 0; i < N; i++)
        kick[i] = (i & 1u ? 60.0f : -60.0f) * (float)(i % 777u);
    b = ear(kick, 1.0f);
    ok(isfinite(b), "anything: finite", b, 0.0f);
    printf(fails ? "AUTO GAIN: %d FAILED\n" : "AUTO GAIN: all good\n", fails);
    return fails != 0;
}
