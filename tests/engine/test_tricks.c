/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER CUSTOM (26 Dec 2026): HOME's TRICKS (dsp/brk.h BRK_TRICK, LB_TRICKS): each begins on its step and not before, is heard, stays in level,
 * ends when let go (ONCE by itself), and leaves the break as if it had never been. test_tricks [WAV: 16 bits mono] measures on that break */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "brk.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); printf(__VA_ARGS__); printf("\n"); } } while (0)
#define BLOCK 256u
#define N16 6200u                        /* (a 16th, whole blocks aside: 106.7 BPM) */
#define LEN (N16 * 96u)
static int16_t pcm[400000];
static uint32_t plen = 72993u, prate = 22050u, pbpm = 14500u;
static brk_break_t bk;
static float a[LEN], b[LEN];
static uint32_t on_at, off_at;           /* (samples: when the engine said it began, was over) */
static uint32_t w2, at2, w3, at3;        /* (two words more, at those samples; 0 none) */
static uint32_t at_end;                  /* (from there on, the word playing then is ended: brk_trick_end; 0 none) */
static uint32_t half;                    /* (brk_half_time's: BREAK TIME) */
static uint32_t own_roles;               /* (mk: the roles given, not heard) */
static uint32_t ev[16], nev;             /* (each time it began, each time it was over) */

static void mk(void)
{
    uint32_t i;
    bk.pcm = pcm; bk.len = plen; bk.rate = prate; bk.bpm_x100 = pbpm; bk.bars = 2u; bk.nslices = 16u;
    for (i = 0; i <= 16u; i++)
        bk.slice[i] = plen * i / 16u;
    brk_auto_roles(&bk);
    for (i = 0; own_roles && i < 16u; i++)   /* (kicks and hats, one snare heard as a kick too, one that is a snare alone) */
        bk.roles[i] = (uint8_t)(i & 1u ? 1u << BRK_ROLE_HAT : 1u << BRK_ROLE_KICK | (i == 4u || i == 14u ? 1u << BRK_ROLE_SNARE : 0u)) & (i == 14u ? (uint8_t)~(1u << BRK_ROLE_KICK) : 255u);
}
static void run(float *o, uint32_t w, uint32_t press, uint32_t rel)   /* six bars, the key down and up at those samples */
{
    static const brk_gen_t G;            /* (the old GENERATOR's fills off: they are random) */
    brk_padset_t ps;
    uint32_t i, nx, down = 0u;
    brk_init();
    mk();
    brk_set_break(&bk);
    brk_tempo((float)BRK_SR * 15.0f / (float)N16);
    brk_swing(0.5f);
    brk_gate(1.0f);
    brk_padset_defaults(&ps);
    brk_padset(&ps);
    brk_gen(&G);
    brk_half_time((int)half);
    brk_play(1);
    on_at = off_at = nev = 0u;
    for (i = 0; i < LEN; i += BLOCK) {
        if (w && i >= press && !down)
            brk_trick(w), down = 1u;
        if (w && i >= rel && down == 1u)
            brk_trick(0u), down = 2u;
        if (w2 && i >= at2 && i < at2 + BLOCK)
            brk_trick(w2);
        if (w3 && i >= at3 && i < at3 + BLOCK)
            brk_trick(w3);
        if (at_end && i >= at_end && i < at_end + BLOCK)
            brk_trick_end(brk_trick_on(&nx));
        brk_render(o + i, LEN - i < BLOCK ? LEN - i : BLOCK);
        if (w && !on_at && brk_trick_on(&nx))
            on_at = i + 1u;
        if (on_at && !off_at && !brk_trick_on(&nx))
            off_at = i;
        if ((brk_trick_on(&nx) != 0u) != (nev & 1u) && nev < 16u)
            ev[nev++] = i;
    }
}
static float rms(const float *x, uint32_t f, uint32_t n)
{
    double s = 0.0;
    uint32_t i;
    for (i = f; i < f + n; i++)
        s += (double)x[i] * x[i];
    return (float)sqrt(s / n);
}
static float jump(const float *x, uint32_t f, uint32_t n)
{
    float m = 0.0f;
    uint32_t i;
    for (i = f + 1u; i < f + n; i++)
        if (fabsf(x[i] - x[i - 1u]) > m)
            m = fabsf(x[i] - x[i - 1u]);
    return m;
}
static uint32_t differs(uint32_t f, uint32_t t)   /* (the first sample that isn't the plain break's, t none) */
{
    while (f < t && fabsf(a[f] - b[f]) < 1e-6f)
        f++;
    return f;
}

int main(int argc, char **argv)
{
    static const char *const NAME[BRK_TK_N] = {"-", "SNARE RUSH", "KICK RUSH", "DRILL BURST", "SLICE LOOP", "PITCH RISE", "PITCH DIVE", "OCTAVES", "TAPE STOP",
        "GATE CHOP", "STABS", "REV SNARE", "7/8 BAR", "SHUFFLE", "REVERSE", "FREEZE", "HALF SPEED", "RANDOM", "DUB"};
    static const uint32_t L[5] = {0u, 2u, 4u, 8u, 16u};
    uint32_t e, i, bar = N16 * 16u, press = bar + N16 * 5u + 1000u, beat = bar + N16 * 8u, rel = bar * 3u + 700u;
    if (argc > 1) {
        FILE *f = fopen(argv[1], "rb");
        uint8_t h[44];
        if (!f || fread(h, 1, 44, f) != 44)
            return 2;
        prate = h[24] | h[25] << 8 | h[26] << 16;
        plen = (uint32_t)fread(pcm, 2, sizeof pcm / 2, f);
        fclose(f);
        pbpm = (uint32_t)(48000.0f * (float)prate / (float)plen);
    } else
        for (i = 0; i < plen; i++) {     /* (kick, hat, snare, hat ..: a thump, noise, both, decaying) */
            uint32_t s = i * 16u / plen, q = i - plen * s / 16u;
            float g = expf(-(float)q / (s & 1u ? 400.0f : 1500.0f)), n = (float)(int32_t)((i * 1103515245u + 12345u) >> 16 & 0x7FFFu) / 16384.0f - 1.0f;
            pcm[i] = (int16_t)(12000.0f * g * (s & 1u ? n : s & 2u ? 0.6f * n + 0.4f * sinf((float)q * 0.05f) : sinf((float)q * 0.02f)));
        }
    uint32_t gaps = 0u;
    run(a, 0u, 0u, 0u);
    for (e = 1; e < BRK_TK_N; e++) {
        uint32_t d, end;
        float p, l, j;
        run(b, BRK_TRICK(e, 0u, 4u, 0u, 1u), press, rel);
        d = differs(0u, LEN);
        for (end = LEN; end > 0u && fabsf(a[end - 1u] - b[end - 1u]) < 1e-6f; end--)
            ;
        p = 0.0f;
        for (i = 0; i < LEN; i++)
            p = fabsf(b[i]) > p ? fabsf(b[i]) : p;
        l = 20.0f * log10f(rms(b, beat, bar) / rms(a, beat, bar) + 1e-9f);
        j = jump(b, beat, rel - beat) / jump(a, 0u, LEN);
        if (argc > 1 || getenv("V"))
            printf("%-11s from %+6d, over %+7d, level %+6.1f dB, peak %.2f, largest step x%.2f\n", NAME[e], (int)d - (int)beat, (int)end - (int)rel, (double)l,
                   (double)p, (double)j);
        if (e == BRK_TK_DUB)             /* (the echo is the FX chain's: here its pad alone) */
            continue;
        CHECK(d >= beat - 256u && d < beat + 9u * N16, "%s begins on the beat after the press (%d samples from it)", NAME[e], (int)d - (int)beat);
        CHECK(end < rel + 2u * bar, "%s let go: the break as if it had never been (%d samples after)", NAME[e], (int)end - (int)rel);
        CHECK(p < 1.6f && p == p, "%s stays in level (peak %.2f)", NAME[e], (double)p);
        CHECK(j < 2.5f, "%s: no click (the largest step x%.2f the break's own)", NAME[e], (double)j);
    }
    for (e = 1; e < BRK_TK_DUB; e++) {   /* ONCE: a short press, one length, a black key's effect to the bar's end */
        uint32_t len = e < BRK_TK_REV ? 4u : 8u;
        run(b, BRK_TRICK(e, e < BRK_TK_REV ? 4u : 0u, 4u, 1u, 1u), press, press + 2000u);
        CHECK(on_at && off_at && (int)(off_at - on_at) - (int)(len * N16) < 600 && (int)(off_at - on_at) - (int)(len * N16) > -600,
              "%s ONCE: %u 16ths by itself (%d samples)", NAME[e], len, (int)(off_at - on_at));
    }
    for (e = 1; e < BRK_TK_DUB; e++)     /* START's ends: ONCE, or HELD and let go while it waits: over with the bar, or with the break's two bars */
        for (i = 0; i < 4u; i++) {
            static const uint8_t O[BRK_TK_SHUF + 1] = {0, 4, 4, 8, 8, 8, 8, 4, 8, 8, 4, 4, 14, 16};
            uint32_t loop = i & 1u, len = e < BRK_TK_REV ? O[e] : 4u, p = loop ? N16 * 33u : N16 * 15u + 1000u, stop = loop ? bar * 4u : bar * 2u;
            run(b, BRK_TRICK(e, 0u, loop ? BRK_TK_LOOPEND : BRK_TK_BAREND, i < 2u, 1u), p, p + 2000u);
            CHECK(on_at && (int)on_at - (int)(stop - len * N16) < 600 && (int)on_at - (int)(stop - len * N16) > -600, "%s, %s END: begins %u 16ths before (%d samples)",
                  NAME[e], loop ? "BREAK" : "BAR", len, (int)on_at - (int)(stop - len * N16));
            CHECK((int)off_at - (int)stop < 600 && (int)off_at - (int)stop > -600, "%s, %s END: over with it (%d samples)", NAME[e], loop ? "BREAK" : "BAR",
                  (int)off_at - (int)stop);
            CHECK(jump(b, 0u, LEN) < 2.5f * jump(a, 0u, LEN), "%s, %s END: no click", NAME[e], loop ? "BREAK" : "BAR");
        }
    for (e = 1; e < BRK_TK_DUB; e++) {   /* HELD, a tap shorter than the wait: its one step */
        run(b, BRK_TRICK(e, 0u, 4u, 0u, 1u), press, press + 2000u);
        CHECK(on_at && off_at && off_at - on_at < N16 + 600u, "%s tapped: one step (%d samples)", NAME[e], (int)(off_at - on_at));
    }
    for (i = 0; i < 5u; i++) {           /* every LENGTH of a RUSH, a RISE, a DIVE, a STOP */
        static const uint8_t T[4] = {BRK_TK_SRUSH, BRK_TK_RISE, BRK_TK_DIVE, BRK_TK_STOP};
        for (e = 0; e < 4u; e++) {
            run(b, BRK_TRICK(T[e], L[i], 16u, 0u, 1u), press, rel);
            CHECK(differs(0u, LEN) >= bar * 2u - 256u, "%s on the BAR", NAME[T[e]]);
            CHECK(rms(b, bar * 2u, bar / 4u) > 1e-4f && jump(b, 0u, LEN) < 2.5f * jump(a, 0u, LEN), "%s, LENGTH %u: heard, no click", NAME[T[e]], L[i]);
        }
    }
    for (i = 0; i < 6u; i++) {           /* (27 Dec 2026) BREAK END pressed inside its place (PITCH RISE: 8 16ths, 24 to 31): what is left of it, over on the same 1; less than
                                          * 1/8 left: at the next end. Before it: as ever */
        static const uint8_t AT[6] = {20, 23, 24, 27, 29, 30}, ON[6] = {24, 24, 25, 28, 30, 56};
        run(b, BRK_TRICK(BRK_TK_RISE, 0u, BRK_TK_LOOPEND, 1u, 1u), N16 * AT[i] + 1000u, N16 * AT[i] + 3000u);
        CHECK(on_at && (int)on_at - (int)(N16 * ON[i]) < 600 && (int)on_at - (int)(N16 * ON[i]) > -600, "BREAK END pressed in the 16th %u: from the 16th %u (%d samples)", AT[i],
              ON[i], (int)on_at - (int)(N16 * ON[i]));
        CHECK(nev == 2u && (int)ev[1] - (int)(N16 * (ON[i] < 32u ? 32u : 64u)) < 600 && (int)ev[1] - (int)(N16 * (ON[i] < 32u ? 32u : 64u)) > -600,
              "BREAK END pressed in the 16th %u: over on the 1, once (%u)", AT[i], nev);
        CHECK(jump(b, 0u, LEN) < 2.5f * jump(a, 0u, LEN), "BREAK END pressed in the 16th %u: no click", AT[i]);
    }
    for (i = 0; i < 2u; i++) {           /* HELD (LATCH the same) with an end: at each end, the break plain between two; let go while it waits: nothing more */
        uint32_t g = i ? BRK_TK_LOOPEND : BRK_TK_BAREND, len = i ? 32u : 16u, j;
        run(b, BRK_TRICK(BRK_TK_RISE, 0u, g, 0u, 1u), N16 * 3u, N16 * 66u);
        CHECK(nev == 2u * (66u / len), "HELD, %s END: %u times (%u)", i ? "BREAK" : "BAR", 66u / len, nev / 2u);
        for (j = 0; j < nev; j++) {
            int at = (int)(N16 * (len * (j / 2u + 1u) - (j & 1u ? 0u : 8u)));
            CHECK((int)ev[j] - at < 600 && (int)ev[j] - at > -600, "HELD, %s END: event %u (%d samples)", i ? "BREAK" : "BAR", j, (int)ev[j] - at);
        }
        CHECK(jump(b, 0u, LEN) < 2.5f * jump(a, 0u, LEN), "HELD, %s END: no click", i ? "BREAK" : "BAR");
    }
    for (i = 0; i < 2u; i++) {           /* (28 Dec 2026) TAPE STOP, LENGTH the whole BAR, HELD: each bar stops as the first one did (the second was silent, and all after) */
        uint32_t g = i ? 1u : BRK_TK_BAREND, j;
        run(b, BRK_TRICK(BRK_TK_STOP, 16u, g, 0u, 1u), N16 * 3u, N16 * 90u);
        for (j = 1u; j < 5u; j++) {
            uint32_t from = on_at + j * bar;
            CHECK(rms(b, from, N16 * 4u) > 0.5f * rms(b, on_at, N16 * 4u), "TAPE STOP, 1 BAR, HELD, %s: bar %u heard (%.1f dB)", i ? "1/16" : "BAR END", j + 1u,
                  20.0 * log10((double)(rms(b, from, N16 * 4u) / rms(b, on_at, N16 * 4u)) + 1e-9));
        }
        CHECK(jump(b, 0u, LEN) < 2.5f * jump(a, 0u, LEN), "TAPE STOP, 1 BAR, HELD: no click");
    }
    for (e = 1; e < BRK_TK_RND; e++) {   /* (RANDOM rolls its dice on from run to run) one held, another that waits taken back (its bit 19 alone, ui/tricks.c ts_back): the first as if nothing had been */
        static float k[LEN];
        run(k, BRK_TRICK(e, 0u, 1u, 0u, 1u), press, rel);
        w2 = BRK_TRICK(BRK_TK_DIVE, 0u, BRK_TK_LOOPEND, 1u, 2u), at2 = bar * 2u + N16, w3 = 3u << 24 | 1u << 19, at3 = bar * 2u + N16 * 4u;
        run(b, BRK_TRICK(e, 0u, 1u, 0u, 1u), press, rel);
        w2 = w3 = 0u;
        CHECK(!memcmp(k, b, sizeof k), "%s held, another taken back: on as it was", NAME[e]);
    }
    for (e = 0; e < 2u; e++) {           /* (28 Dec 2026) LATCH at the BAR's or the BREAK's END, heard as another is asked and taken back: it comes again at each end, as if nothing had been (its word was
                                          * lost, a trick without an effect began in its place) */
        static float k[LEN];
        uint32_t g = e ? BRK_TK_LOOPEND : BRK_TK_BAREND, w = BRK_TRICK(BRK_TK_RISE, 0u, g, 0u, 1u);
        run(k, w, N16 * 3u, LEN + 1u);
        w2 = BRK_TRICK(BRK_TK_SRUSH, 0u, 16u, 0u, 2u), at2 = N16 * 26u, w3 = 3u << 24 | 1u << 19, at3 = N16 * 28u;
        run(b, w, N16 * 3u, LEN + 1u);
        w2 = w3 = 0u;
        CHECK(nev >= (e ? 5u : 11u), "LATCH, %s END, another taken back as it was heard: begins and ends %u times in six bars", e ? "BREAK" : "BAR", nev);
        CHECK(!memcmp(k, b, sizeof k), "LATCH, %s END, another taken back as it was heard: again at each end, as it was", e ? "BREAK" : "BAR");
    }
    for (e = 1; e < BRK_TK_RND; e++) {   /* (28 Dec 2026) HELD, let go (brk_trick_end) while a ONCE waits for the BREAK's END: over as if nothing waited, then the ONCE as if nothing had been before */
        static float k[LEN];
        uint32_t w = BRK_TRICK(e, 0u, 1u, 0u, 1u), q = BRK_TRICK(BRK_TK_DIVE, 0u, BRK_TK_LOOPEND, 1u, 2u);
        run(k, w, N16 * 33u, N16 * 40u);
        w2 = q, at2 = N16 * 36u, at_end = N16 * 40u;
        run(b, w, N16 * 33u, LEN + 1u);
        at_end = 0u;
        CHECK(!memcmp(k, b, N16 * 56u * sizeof *k), "%s held, let go while another waits: over at once", NAME[e]);
        CHECK(nev == 4u && ev[2] + BLOCK > N16 * 56u && ev[2] < N16 * 56u + BLOCK, "%s: the one that waits comes at its end (%u, %u)", NAME[e], nev, ev[2] / N16);
        run(k, q, N16 * 36u, N16 * 36u + 2000u);
        w2 = 0u;
        CHECK(!memcmp(k + N16 * 57u, b + N16 * 57u, (LEN - N16 * 57u) * sizeof *k), "%s: the one that waits, as if nothing had been before", NAME[e]);
    }
    for (half = 1u; half < 4u; half++)   /* BREAK TIME: HALF, DOUBLE, HALF FAST: START counts the break's own 16ths, the ends are the break's: over on the 1 */
        for (i = 0; i < 6u; i++) {
            static const uint32_t G[6] = {1u, 2u, 4u, 16u, BRK_TK_BAREND, BRK_TK_LOOPEND}, ON[6] = {6, 6, 8, 16, 8, 24};
            uint32_t n = half == 2u ? N16 / 2u : N16 * 2u, p = n * 5u + 600u;
            run(a, 0u, 0u, 0u);
            run(b, BRK_TRICK(BRK_TK_RISE, 0u, G[i], 1u, 1u), p, p + 600u);
            CHECK((int)on_at - (int)(n * ON[i]) < 600 && (int)on_at - (int)(n * ON[i]) > -600, "BREAK TIME %u, START %u: begins on the break's 16th %u (%d samples)", half, i,
                  ON[i], (int)on_at - (int)(n * ON[i]));
            CHECK((int)off_at - (int)(n * (ON[i] + 8u)) < 600 && (int)off_at - (int)(n * (ON[i] + 8u)) > -600, "BREAK TIME %u, START %u: 8 of them (%d samples)", half, i,
                  (int)off_at - (int)(n * (ON[i] + 8u)));
        }
    half = 0u;
    run(a, 0u, 0u, 0u);
    for (i = 0; i < 8u; i++) {           /* HALF SPEED in and out in the middle of a slice, on a break with no corner in it: no step but its own */
        uint32_t p = bar + N16 * (3u + i) + 1500u;
        static int16_t was[400000];
        uint32_t q;
        memcpy(was, pcm, sizeof pcm);
        for (q = 0; q < plen; q++) {
            uint32_t s = q * 16u / plen, t = q - plen * s / 16u;
            pcm[q] = (int16_t)(12000.0f * expf(-(float)t / 2500.0f) * (t < 60u ? (float)t / 60.0f : 1.0f) * sinf((float)t * (s & 1u ? 0.12f : 0.05f)));
        }
        run(a, 0u, 0u, 0u);
        run(b, BRK_TRICK(BRK_TK_HALF, 0u, 1u, 0u, 1u), p, p + bar);
        CHECK(jump(b, 0u, LEN) < 2.5f * jump(a, 0u, LEN), "HALF SPEED, pressed in the 16th %u: no click (x%.1f)", 3u + i, (double)(jump(b, 0u, LEN) / jump(a, 0u, LEN)));
        memcpy(pcm, was, sizeof pcm);
    }
    run(a, 0u, 0u, 0u);
    run(b, BRK_TRICK(BRK_TK_CHOP, 0u, BRK_TK_LOOPEND, 1u, 1u), N16 * 3u, N16 * 3u + 2000u);   /* GATE CHOP, AUTO, at the BREAK's END: cut a 16th in two (it was the break itself) */
    for (i = 24; i < 32u; i += 2u) {
        float was = rms(a, i * N16 + N16 / 2u, N16 * 3u / 2u), is = rms(b, i * N16 + N16 / 2u, N16 * 3u / 2u);
        gaps += is < 0.7f * was;
    }
    CHECK(gaps >= 3u, "GATE CHOP at the BREAK's END: heard as cuts (%u 8ths of 4 plainly lower)", gaps);
    own_roles = 1u;                      /* SNARE RUSH: the break's snare, not the slice that is a kick too */
    {
        static float k[LEN];
        run(k, BRK_TRICK(BRK_TK_KRUSH, 0u, 4u, 1u, 1u), press, press + 2000u);
        run(b, BRK_TRICK(BRK_TK_SRUSH, 0u, 4u, 1u, 1u), press, press + 2000u);
        for (i = 0; i < LEN; i++)
            k[i] -= b[i];
        CHECK(rms(k, beat, N16 * 4u) > 0.3f * rms(b, beat, N16 * 4u), "SNARE RUSH isn't KICK RUSH");
    }
    own_roles = 0u;
    for (i = 0; i < plen; i++)           /* OCTAVES: a hit an octave down, the next one up: on a break that is one note, counted */
        pcm[i] = (int16_t)(12000.0f * sinf((float)i * 6000.0f / (float)plen));
    run(a, 0u, 0u, 0u);
    run(b, BRK_TRICK(BRK_TK_OCT, 0u, 4u, 1u, 1u), press, press + 2000u);
    for (i = 0; i < 2u; i++) {
        uint32_t f0 = beat + i * 2u * N16 + 1000u, j, dry = 0u, wet = 0u;
        for (j = f0; j < f0 + N16; j++)
            dry += (a[j] < 0.0f) != (a[j - 1u] < 0.0f), wet += (b[j] < 0.0f) != (b[j - 1u] < 0.0f);
        CHECK(i ? wet * 10u > dry * 17u && wet * 10u < dry * 23u : wet * 10u > dry * 4u && wet * 10u < dry * 6u, "OCTAVES, 8th %u: %u crossings against %u, wanted %s", i, wet, dry,
              i ? "twice" : "half");
    }
    printf("test_tricks: %d of %d\n", checks - fails, checks);
    return fails != 0;
}
