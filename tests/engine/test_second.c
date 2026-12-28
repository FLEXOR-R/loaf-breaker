/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER, the CUSTOM BLACK's kick, second round (app/lb_custom.h LB_KM3; 27 Dec 2026). LAST's EVOLVE (kick_src_t's evo, dsp/kick.c
 * la_out_of): at 0, and past its travel, LAST as without it, sample for sample; right the hit is the kick as it is and the tail LAST's, left the
 * other way; no hit differs from another, no tick when it is turned. LAST's characters when the KICK's volume passes by 0; REESE in a tempo that
 * moves; MOVE (LB_KM4): each of its sounds heard, every hit the same, a number nobody knows the kick as it is, no tick when it is turned, nothing
 * left where the kick ends. Built with -DLB_KM3=1 -DLB_KM4=1 */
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
#define SEC (44100u * 3u)
static float out[SEC + BLOCK], b[SEC];
typedef struct { kick_t k; int8_t syn[KS_N]; kick_src_t src; } kit_t;
static void layer(kick_layer_t *l, float level, float pitch, float decay)
{
    memset(l, 0, sizeof *l);
    l->level = level;
    l->pitch = pitch;
    l->decay = decay;
    l->tone = 1.0f;
}
/* a round SUB that lasts to the next kick, a PUNCH, a drive that makes a square of them */
static void kit(kit_t *z, float drive, int ch, int last, int evo)
{
    memset(z, 0, sizeof *z);
    layer(&z->k.l[KL_SUB], 1.0f, 0.25f, 0.9f);
    layer(&z->k.l[KL_PUNCH], 0.9f, 0.45f, 0.45f);
    layer(&z->k.l[KL_GRIT], 0.0f, 0.3f, 0.5f);
    layer(&z->k.l[KL_CLICK], 0.0f, 0.6f, 0.2f);
    z->k.intensity = drive;
    z->k.volume = 0.8f;
    z->syn[KS_DROP] = 29;
    z->syn[KS_TIME] = -16;
    z->src.lch = (uint8_t)ch;
    z->src.last = (uint8_t)last;
    z->src.evo = (uint8_t)evo;
}
static void put(const kit_t *z)
{
    kick_set(&z->k);
    kick_set_synth(z->syn);
    kick_set_src(&z->src);
}
#define LEAD (BLOCK * 64u + 50u)
/* a kick every spb samples to o[]; from block kb (0: never) on it is to */
static void run(const kit_t *z, float spb, uint32_t kb, const kit_t *to, float *o)
{
    uint32_t p, n = 0u, h = LEAD;
    kick_init();
    put(z);
    for (p = 0; p < SEC; p += BLOCK) {
        uint16_t at[1];
        uint32_t nat = 0u;
        if (kb && p == kb * BLOCK)
            put(to);
        if (h < p + BLOCK) {
            kick_beat(h - p);
            at[nat++] = (uint16_t)(h - p);
            h = LEAD + (uint32_t)((float)++n * spb);
        }
        kick_set_beat(spb);
        kick_pitches(0);
        kick_render(out + p, BLOCK, at, nat);
        kick_last(out + p, BLOCK, 1.0f, at, nat);   /* (what fades a jump, as in the firmware) */
    }
    memcpy(o, out, SEC * sizeof *o);
}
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
static double jump(const float *x, uint32_t n)   /* (its largest step) */
{
    double m = 0.0;
    uint32_t i;
    for (i = 1; i < n; i++)
        m = fmax(m, fabs((double)x[i] - x[i - 1u]));
    return m;
}
/* one long kick, b blocks: the KICK's volume at v0 from block 128, for three; or the tempo moving by m of itself */
static int once;                        /* (one hit) */
static void odd(kit_t *z, uint32_t n, float spb0, float v0, float m)
{
    uint32_t b, h = 300u;
    float vol = z->k.volume;
    kick_init();
    put(z);
    for (b = 0; b < n; b++) {
        uint16_t at[1];
        uint32_t nat = 0u;
        if (v0 >= 0.0f && (b == 128u || b == 131u)) {   /* (put each time, a change of the tempo would fade) */
            z->k.volume = b == 128u ? v0 : vol;
            put(z);
        }
        if (h < (b + 1u) * BLOCK && !(once && b > 1u)) {
            at[nat++] = (uint16_t)(h - b * BLOCK);
            h += (uint32_t)spb0;
        }
        kick_set_beat(spb0 * (b / 20u & 1u ? 1.0f + m : 1.0f));
        kick_pitches(0);
        kick_render(out + b * BLOCK, BLOCK, at, nat);
        kick_last(out + b * BLOCK, BLOCK, 1.0f, at, nat);
    }
    z->k.volume = vol;
}
static double fizz(const float *x, uint32_t n)   /* (its loudest over some 5 kHz) */
{
    double l = x[0], k = 0.0, m = 0.0, y;
    uint32_t i;
    for (i = 0; i < n; i++) {
        l += (x[i] - l) * 0.5;
        y = x[i] - l;
        k += (y - k) * 0.5;
        if (i > 20u)
            m = fmax(m, fabs(y - k));
    }
    return m;
}
int main(void)
{
    static const float BPM[] = {160.0f, 230.0f};
    static const int BAD[] = {101, 127, -101, -128};
    static float dry[SEC], all[SEC];
    kit_t z, w;
    uint32_t i, j, d;
    double u;
    for (d = 0; d < 2u * KLC_N; d++) {
        int ch = (int)(d >> 1);
        float spb = 44100.0f * 60.0f / BPM[d & 1u];
        uint32_t L = (uint32_t)spb, h = LEAD + L, e = L / 10u, f = L * 6u / 10u;   /* (the second hit; where EVOLVE begins to move, has ended) */
        kit(&z, 0.4f, ch, 0, 0);
        run(&z, spb, 0u, 0, dry);
        kit(&w, 0.4f, ch, 0, 70);
        run(&w, spb, 0u, 0, b);
        CHECK(!memcmp(dry, b, sizeof b), "TYPE %d: LAST off, EVOLVE is nothing", ch);
        kit(&z, 0.4f, ch, 70, 0);
        run(&z, spb, 0u, 0, all);
        u = unlike(dry + h, all + h, L);
        CHECK(u > (ch > KLC_PULSE ? -26.0 : -12.0), "TYPE %d is heard, %.1f dB", ch, u);   /* (TORN and RIPS are laid on the kick, ROUND and PULSE in
                                          * its place) */
        for (i = 0; i < 4u; i++) {
            kit(&w, 0.4f, ch, 70, BAD[i]);
            run(&w, spb, 0u, 0, b);
            CHECK(!memcmp(all, b, sizeof b), "TYPE %d: %d is LAST as it is", ch, BAD[i]);
        }
        for (i = 0; i < 2u; i++) {
            kit(&w, 0.4f, ch, 70, i ? -100 : 100);
            run(&w, spb, 0u, 0, b);
            j = ch > KLC_PULSE ? 300u : 100u;   /* (what the last tear left fades in 7 ms) */
            u = unlike((i ? all : dry) + h + j, b + h + j, e - j);
            CHECK(u < -60.0, "TYPE %d %s: the hit, %.1f dB", ch, i ? "HIT" : "TAIL", u);
            u = unlike((i ? dry : all) + h + f, b + h + f, L - f);
            CHECK(u < -60.0, "TYPE %d %s: the tail, %.1f dB", ch, i ? "HIT" : "TAIL", u);
            u = unlike(b + h + 400u, b + LEAD + (uint32_t)(4.0f * spb) + 400u, L - 410u);
            CHECK(u < -40.0, "TYPE %d %s: hit 5 is hit 2, %.1f dB", ch, i ? "HIT" : "TAIL", u);
            for (j = 0; j < 8u; j++) {   /* (turned in a tail) */
                uint32_t kb = (h + L / 5u + j * L / 11u) / BLOCK;
                double m = fmax(jump(dry, SEC), jump(all, SEC));
                run(j & 1u ? &w : &z, spb, kb, j & 1u ? &z : &w, out);
                u = jump(out + kb * BLOCK - 4u, 600u);
                CHECK(u < m * 1.05 + 0.02, "TYPE %d %d: no tick at %u, %.3f of %.3f", ch, i ? -100 : 100, j, u, m);
            }
        }
        for (i = 0; i < 6u; i++) {       /* (the volume to 0 for 17 ms at six places of the wave, then back) */
            kit(&w, 0.4f, ch, 45, 0);
            odd(&w, 330u, 16000.0f + 211.0f * (float)i, 0.0f, 0.0f);
            for (u = 0.0, j = 130u * BLOCK; j < 330u * BLOCK; j++)
                u = fmax(u, fabs((double)out[j]));
            CHECK(u < 1.6, "TYPE %d: the volume past 0, a peak of %.2f", ch, u);
        }
    }
    for (i = 1; i <= KICK_TMP_N; i++) {  /* (a tempo that moves by 1 %) */
        double s;
        kit(&w, 0.35f, 0, 0, 0);
        w.src.sub = KSM_REESE;
        w.src.tmp = (uint8_t)i;
        odd(&w, 330u, 16537.0f, -1.0f, 0.0f);
        s = fizz(out + 300u + 16537u + 4000u, 12000u);
        odd(&w, 330u, 16537.0f, -1.0f, 0.01f);
        u = fizz(out + 300u + 16537u + 4000u, 12000u);
        CHECK(u < s * 1.2 + 0.0005, "REESE in the tempo, place %u: %.4f of %.4f over 5 kHz", i, u, s);
    }
    for (d = 0; d < 2u * (KMV_N - 1u); d++) {   /* (MOVE) */
        static const uint8_t NO[] = {1, 40, KICK_MV, KICK_MV + KMV_N, 120, 156, 216, 255};
        uint32_t m = 1u + (d >> 1), L = (uint32_t)(44100.0f * 60.0f / BPM[d & 1u]), h = LEAD + L;
        float spb = 44100.0f * 60.0f / BPM[d & 1u];
        double top = 0.0, was = 0.0;
        kit(&z, 0.4f, 0, 0, 0);
        run(&z, spb, 0u, 0, dry);
        w = z;
        w.src.mov = NO[d % sizeof NO];
        run(&w, spb, 0u, 0, b);
        CHECK(!memcmp(dry, b, sizeof b), "MOVE: %u is the kick as it is", w.src.mov);
        w.src.mov = (uint8_t)(KICK_MV + m);
        run(&w, spb, 0u, 0, all);
        u = unlike(dry + h, all + h, L);
        CHECK(u > -20.0, "MOVE %u is heard, %.1f dB", m, u);
        u = unlike(dry + h + 100u, all + h + 100u, L / 10u);
        CHECK(u < -14.0, "MOVE %u: the hit as it was, %.1f dB", m, u);
        u = unlike(all + h + 400u, all + LEAD + (uint32_t)(4.0f * spb) + 400u, L - 410u);
        CHECK(u < -30.0, "MOVE %u: hit 5 is hit 2, %.1f dB", m, u);
        for (i = 0; i < SEC; i++) {
            top = fmax(top, fabs((double)all[i]));
            was = fmax(was, fabs((double)dry[i]));
        }
        CHECK(top < was * 1.5, "MOVE %u: a peak of %.2f, of %.2f without it", m, top, was);
        for (j = 0; j < 8u; j++) {       /* (turned in a tail) */
            uint32_t kb = (h + L / 5u + j * L / 11u) / BLOCK;
            double g = fmax(jump(dry, SEC), jump(all, SEC));
            run(j & 1u ? &w : &z, spb, kb, j & 1u ? &z : &w, out);
            u = jump(out + kb * BLOCK - 4u, 600u);
            CHECK(u < g * 1.05 + 0.02, "MOVE %u: no tick at %u, %.3f of %.3f", m, j, u, g);
        }
        run(&w, spb, (h + L / 2u) / BLOCK, &z, b);
        i = LEAD + (uint32_t)(3.0f * spb) + 400u;
        u = unlike(dry + i, b + i, L - 410u);
        CHECK(u < -40.0, "MOVE %u: off, the kick back, %.1f dB", m, u);
    }
    for (i = 0; i < 20u; i++) {          /* (END stops it: no step) */
        kick_lab_t l;
        memset(&l, 0, sizeof l);
        l.end = (uint8_t)(2u + i);
        kick_set_lab(&l);
        kit(&w, 0.5f, 0, 0, 0);
        w.src.mov = (uint8_t)(KICK_MV + 1u + i % (KMV_N - 1u));
        w.k.l[KL_SUB].pitch = i & 2u ? 0.45f : 0.05f;
        once = 1;
        odd(&w, 160u, 11504.0f, -1.0f, 0.0f);
        once = 0;
        for (j = 8u * BLOCK; j < 158u * BLOCK && (out[j - 1u] == 0.0f || out[j] != 0.0f || out[j + 1u] != 0.0f); j++)
            ;
        CHECK(fabs((double)out[j - 1u]) < 0.0008, "END %u, MOVE: %.4f before the silence", 2u + i, (double)out[j - 1u]);
        memset(&l, 0, sizeof l);
        kick_set_lab(&l);
    }
    for (i = 0; i < 4u; i++) {           /* (28 Dec 2026: a tear stops with its kick, and is the same at every hit) */
        kick_lab_t l;
        memset(&l, 0, sizeof l);
        l.end = 14u;
        kick_set_lab(&l);
        kit(&w, 0.5f, KLC_PULSE + 1 + (int)(i & 1u), 0, 0);
        once = 1;
        odd(&w, 160u, 11504.0f, -1.0f, 0.0f);
        for (j = 159u * BLOCK; j && out[j] == 0.0f; j--)
            ;
        w.src.last = i & 2u ? 60 : 100;
        odd(&w, 160u, 11504.0f, -1.0f, 0.0f);
        once = 0;
        for (u = 0.0, j += 3528u; j < 160u * BLOCK; j++)
            u = fmax(u, fabs((double)out[j]));
        CHECK(u < 0.02, "TYPE %u: 80 ms after the kick has stopped, %.3f", KLC_PULSE + 1u + (i & 1u), u);
        l.end = 0u;
        kick_set_lab(&l);
        run(&w, 44100.0f * 0.3f, 0u, 0, b);
        u = unlike(b + LEAD + 13230u + 400u, b + LEAD + 4u * 13230u + 400u, 12000u);
        CHECK(u < -30.0, "TYPE %u: hit 5 is hit 2, %.1f dB", KLC_PULSE + 1u + (i & 1u), u);
    }
    printf("test_second: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
