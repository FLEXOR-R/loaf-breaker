/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER (15 Dec 2026, FLEXOR: "des micro coupures en utilisant les touches noires de rolls"): a roll key never cuts the break */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "brk.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (getenv("V")) { printf("  "); printf(__VA_ARGS__); printf("\n"); } if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)
#define BLOCK 256u
static int16_t pcm[2u * 80000u];
static brk_break_t bk[2];
static float buf[44100u * 12u];

/* a break as the bank's (22,050 Hz, 145 BPM, two bars, 16 slices of two steps); kind 0 a steady level (the output then
 * the voices' summed level), 1 a ramp (the output stands still only when the tape does) */
static void mk(brk_break_t *b, int16_t *at, int kind)
{
    uint32_t i, len = 72993u;
    memset(b, 0, sizeof *b);
    for (i = 0; i < len; i++)
        at[i] = kind ? (int16_t)((int32_t)(i % 509u) * 50 - 12700) : (int16_t)16000;
    b->pcm = at;
    b->len = len;
    b->rate = 22050u;
    b->bpm_x100 = 14500u;
    b->bars = 2u;
    b->nslices = 16u;
    for (i = 0; i <= 16u; i++)
        b->slice[i] = len * i / 16u;
    brk_auto_roles(b);
}
static void start(int kind, float tempo, int bt, float gate)
{
    brk_padset_t ps;
    brk_init();
    mk(&bk[0], pcm, kind);
    brk_set_break(&bk[0]);
    brk_tempo(tempo);
    brk_half_time(bt);
    brk_swing(0.5f);
    brk_gate(gate);
    brk_padset_defaults(&ps);
    brk_padset(&ps);
    brk_play(1);
}
static void run(uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i += BLOCK)
        brk_render(buf + i, n - i < BLOCK ? n - i : BLOCK);
}
static float level(uint32_t from, uint32_t n)   /* (the steady break's level: 1 one voice at full) */
{
    float m = 10.0f;
    uint32_t i;
    for (i = from; i < from + n; i++)
        if (buf[i] < m)
            m = buf[i];
    return m * 32768.0f / 16000.0f;
}
static uint32_t longest_quiet(uint32_t from, uint32_t n)   /* (samples in a row under a tenth of the level) */
{
    uint32_t i, r = 0u, best = 0u;
    for (i = from; i < from + n; i++) {
        if (buf[i] * 32768.0f < 1600.0f)
            r++;
        else
            r = 0u;
        if (r > best)
            best = r;
    }
    return best;
}
static uint32_t longest_still(uint32_t from, uint32_t n)
{
    uint32_t i, r = 0u, best = 0u;
    for (i = from + 1u; i < from + n; i++) {
        if (buf[i] == buf[i - 1u])
            r++;
        else
            r = 0u;
        if (r > best)
            best = r;
    }
    return best;
}

int main(void)
{
    uint32_t k, worst_k = 0u;
    float worst = 10.0f;
    /* 1. a tap (let go before its step): its roll over at the next step, the break back: never a voice cut while loud
     * (the roll's repeat lands a sample before that step: it was overwritten at full, a click and 1 ms of nothing) */
    {
        static const float T[4] = {145.0f, 230.0f, 170.0f, 160.0f};
        static const int BT[4] = {0, 1, 1, 0};
        uint32_t t;
        for (t = 0; t < 4u; t++) {
            uint32_t sl16 = (uint32_t)(44100.0f * 15.0f / T[t]);
            start(0, T[t], BT[t], 1.0f);
            run(sl16 * 4u);
            for (k = 0; k < 48u; k++) {  /* (taps at every place in a step, R16 and R32, one block held) */
                uint32_t at = (sl16 * 4u + (k * 997u) % (sl16 * 2u)) / BLOCK * BLOCK, p = k & 1u ? PAD_ROLL32 : PAD_ROLL16;
                float m;
                run(at - (at / BLOCK * BLOCK) + (k * 4099u) % (sl16 * 3u) / BLOCK * BLOCK + BLOCK);
                brk_pad((int)p, 1);
                run(BLOCK);
                brk_pad((int)p, 0);
                run(sl16 * 6u);
                m = level(0u, sl16 * 6u);
                if (m < worst)
                    worst = m, worst_k = k + 100u * t;
            }
        }
        CHECK(worst > 0.5f, "a roll tapped never cuts the break: its level at least half (%.3f, tap %u)", worst, worst_k);
    }
    /* 2. GATE under 100 %: a roll owns its voice, the gate never silences it until its first repeat (R8 at the break's
     * own tempo: up to 2.2 steps of nothing) */
    {
        uint32_t sl16 = (uint32_t)(44100.0f * 15.0f / 145.0f), q = 0u, d;
        start(0, 145.0f, 0, 0.9f);
        run(sl16 * 4u);
        for (k = 0; k < 16u; k++) {
            run(sl16 + (k * 1531u) % sl16 / BLOCK * BLOCK);
            brk_pad(PAD_ROLL8, 1);
            run((sl16 + sl16 * (k % 8u) / 10u) / BLOCK * BLOCK + sl16 / 2u / BLOCK * BLOCK);   /* (1.1-1.8 steps held) */
            brk_pad(PAD_ROLL8, 0);
            run(sl16 * 4u);
            d = longest_quiet(0u, sl16 * 4u);
            if (d > q)
                q = d;
        }
        CHECK(q < sl16 / 3u, "GATE 90 %%: a roll never leaves the break quiet longer than the gate does (%u samples)", q);
    }
    /* 3. BRK SEQ's STOP (a tape stop to the next hit): a roll begun on it is not frozen with it */
    {
        uint32_t sl16 = (uint32_t)(44100.0f * 15.0f / 145.0f), s = 0u, w, j;
        start(1, 145.0f, 0, 1.0f);
        for (j = 0; j < 4u; j++)
            brk_poly(j, 16u);
        brk_poly_steps(3u, 0u, 0xFFFFu);  /* (the LOOP lane on every 16th) */
        brk_poly(4u, 16u);
        for (w = 0; w < 16u; w++)          /* (the FX row: a STOP on the 16th 12) */
            brk_poly_fx(w, w == 3u ? 7u : 0u);
        brk_poly_mix(1u);
        run(sl16 * 4u);
        for (k = 0; k < 12u; k++) {
            brk_status_t st;
            do {                          /* (pressed in the 16th before the STOP: the roll begins on it) */
                run(BLOCK);
                brk_status(&st);
            } while ((st.step & 15) != 11 || st.phase < 0.3f + 0.05f * (float)(k % 8u));
            brk_pad(k & 1u ? PAD_ROLL16 : PAD_ROLL8, 1);
            run(sl16 * 4u / BLOCK * BLOCK);
            brk_pad(k & 1u ? PAD_ROLL16 : PAD_ROLL8, 0);
            w = longest_still(0u, sl16 * 4u / BLOCK * BLOCK);
            if (w > s)
                s = w;
            run(sl16 * 3u);
        }
        CHECK(s < 200u, "STOP: a roll begun on it plays on, never frozen (%u samples standing still)", s);
        for (k = 0, s = 0u; k < 12u; k++) {   /* (28 Dec 2026: FREEZE, HALF SPEED pressed while the tape slows down: they hold back the steps that would have ended it) */
            brk_status_t st;
            do {
                run(BLOCK);
                brk_status(&st);
            } while ((st.step & 15) != 12 || st.phase < 0.3f + 0.05f * (float)(k % 8u));
            brk_pad(k & 1u ? PAD_FREEZE : PAD_HALF, 1);
            run(sl16 * 8u / BLOCK * BLOCK);
            w = longest_still(0u, sl16 * 8u / BLOCK * BLOCK);
            if (w > s)
                s = w;
            brk_pad(k & 1u ? PAD_FREEZE : PAD_HALF, 0);
            run(sl16 * 3u);
        }
        CHECK(s < 200u, "STOP: FREEZE or HALF SPEED pressed under it plays, never silent till it is let go (%u samples standing still)", s);
    }
    /* 4. the break changed at the loop (the app's gapless change: brk_swap_at_loop, its second bar silent while written,
     * brk_guard) with a roll held across: the roll goes on, on the new break */
    {
        uint32_t sl16 = (uint32_t)(44100.0f * 15.0f / 145.0f), q = 0u, d;
        brk_status_t st;
        start(0, 145.0f, 0, 1.0f);
        mk(&bk[1], pcm + 80000u, 0);
        for (k = 0; k < 6u; k++) {
            brk_break_t *nb = &bk[(k + 1u) & 1u];
            do {
                run(BLOCK);
                brk_status(&st);
            } while (st.step != 29);
            brk_swap_at_loop(nb);
            brk_pad(k & 1u ? PAD_ROLL16 : PAD_ROLL8, 1);
            do {
                run(BLOCK);
                brk_status(&st);
            } while (brk_swap_waiting());
            brk_guard(0, (int32_t)(nb->len / 2u));   /* (its second bar being written: silent meanwhile) */
            run(sl16 * 3u / BLOCK * BLOCK);
            d = longest_quiet(0u, sl16 * 3u / BLOCK * BLOCK);
            if (d > q)
                q = d;
            brk_guard(0, 0x7FFFFFFF);
            brk_pad(k & 1u ? PAD_ROLL16 : PAD_ROLL8, 0);
            run(sl16 * 4u);
        }
        CHECK(q < 64u, "a roll held across the break's change at the loop goes on (quiet %u samples)", q);
    }
    /* 5. (28 Dec 2026) PLAY with FREEZE or HALF SPEED on, pressed while it played before the STOP, or stopped: the break is heard at once, and goes on when it is let go */
    for (k = 0; k < 4u; k++) {
        uint32_t sl16 = (uint32_t)(44100.0f * 15.0f / 145.0f), n = sl16 * 32u / BLOCK * BLOCK, held, after;
        int pad = k & 1u ? PAD_HALF : PAD_FREEZE;
        start(0, 145.0f, 0, 1.0f);
        if (k < 2u)
            run(sl16 * 9u);
        else
            brk_play(0);
        brk_pad(pad, 1);
        run(sl16 * 5u);
        brk_play(0);
        run(sl16 * 5u);
        brk_play(1);
        run(n);
        held = longest_quiet(0u, n);
        brk_pad(pad, 0);
        run(n);
        after = longest_quiet(0u, n);
        CHECK(held < 700u && after < 700u, "PLAY with %s on, pressed %s: heard (quiet %u samples), and let go (%u)", k & 1u ? "HALF SPEED" : "FREEZE",
              k < 2u ? "before the STOP" : "stopped", held, after);
    }
    /* 6. (29 Dec 2026, FLEXOR: "j'ai pas l'impression de roll le pattern de break mais bien le pattern du break original") BRK SEQ playing, a roll key
     * plays BRK SEQ: its last hit from its start, on its empty steps too, GAPS HOLD or BREAK, START NEXT GRID or NOW; a reversed or pitched hit as it is.
     * Each 16th of this break has a level of its own: what is heard says which one plays */
    {
        static const uint32_t KIT[2] = {0x04050C05u, 0x42909290u};   /* (AMEN's kicks and snares: half the steps are empty) */
        static const int32_t FIRST[2] = {0, 5};   /* (the break's first kick, its first snare: slices of two steps) */
        uint32_t c, q, i, nb = 0u, bad = 0u, nr = 0u, wr = 0u, np = 0u, wp = 0u, sl16 = (uint32_t)(44100.0f * 15.0f / 145.0f);
        for (c = 0; c < 24u; c++)        /* gaps, START, the key, the hit: plain, reversed, an octave up */
            for (q = 0; q < 32u; q += c < 8u ? 1u : 3u) {
                uint32_t gaps = c & 1u, now = c >> 1 & 1u, pad = c >> 2 & 1u ? PAD_ROLL32 : PAD_ROLL16, fx = c >> 3, z = q, n = 0u, off = 0u, at, hit;
                brk_padset_t ps;
                brk_status_t st;
                start(0, 145.0f, 0, 1.0f);
                brk_play(0);
                for (i = 0; i < bk[0].len; i++)
                    pcm[i] = (int16_t)(600u * (i * 32u / bk[0].len + 1u));
                for (i = 0; i < 16u; i++)
                    bk[0].roles[i] = (uint8_t)(1u << (i == 5u || i == 13u ? BRK_ROLE_SNARE : i == 0u || i == 8u ? BRK_ROLE_KICK : BRK_ROLE_HAT));
                brk_padset_defaults(&ps);
                ps.rsv[1] = (uint8_t)(BRK_RS_TAG | (now ? BRK_RS_NOW * 21u : BRK_RS_GRID * 21u));
                brk_padset(&ps);
                for (i = 0; i < 5u; i++) {
                    brk_poly(i, 32u);
                    if (i < 4u)
                        brk_poly_steps(i, 0u, i < 2u ? KIT[i] : 0u);
                }
                for (i = 0; i < 16u; i++) {   /* (the FX row's byte on the hits' steps) */
                    uint32_t j, w = 0u;
                    for (j = 0; j < 4u; j++)
                        if ((KIT[0] | KIT[1]) >> ((i * 4u + j) & 31u) & 1u)
                            w |= (fx == 1u ? 0x80u : fx == 2u ? 14u << 3 : 0u) << (8u * j);
                    brk_poly_fx(i, i < 8u ? w : 0u);
                }
                brk_poly_mix(1u | gaps << 1);
                brk_play(1);
                do {                     /* (the loop once round; pressed in the step before for the grid, in the step for NOW) */
                    brk_render(buf, 32u);
                    brk_status(&st);
                    n += 32u;
                } while (n < sl16 * 33u || (uint32_t)st.step % 32u != (now ? q : (q + 31u) % 32u) || st.phase < 0.6f);
                brk_pad((int)pad, 1);
                do {
                    brk_render(buf, 32u);
                    brk_status(&st);
                } while (st.roll_slice < 0);
                while (!((KIT[0] | KIT[1]) >> z & 1u))
                    z = (z + 31u) & 31u;
                hit = (uint32_t)FIRST[KIT[1] >> z & 1u] * 2u;
                at = pad == PAD_ROLL16 ? sl16 : sl16 / 2u;
                n = at * 3u;
                brk_render(buf, at);
                for (i = at; i < n; i += 64u)   /* (from the first repeat on) */
                    brk_render(buf + i, n - i < 64u ? n - i : 64u);
                for (i = at; i < n; i++) {
                    float lv = buf[i] * 32768.0f / 600.0f - 1.0f;   /* (the 16th that plays) */
                    int32_t p = (int32_t)(lv + 0.5f);
                    if (fx == 0u ? p != (int32_t)hit : fx == 1u ? p != (int32_t)hit + 1 : p != (int32_t)hit && p != (int32_t)hit + 1)
                        off++;
                    if (fx == 2u && p == (int32_t)hit + 1)
                        nb++;
                }
                if (fx == 0u)
                    nr++, bad += off > (n - at) / 8u || st.roll_slice != (int8_t)(hit / 2u);
                else if (fx == 1u)
                    np++, wr += off > (n - at) / 8u;
                else
                    wp += off > (n - at) / 8u || (pad == PAD_ROLL16 && nb < at / 2u);
                nb = 0u;
                brk_pad((int)pad, 0);
            }
        CHECK(!bad, "BRK SEQ on, a roll plays BRK SEQ's last hit from its start, on every step (%u of %u not)", bad, nr);
        CHECK(!wr, "a roll on a reversed hit keeps it reversed (%u of %u not)", wr, np);
        CHECK(!wp, "a roll on a hit an octave up keeps it there (%u not)", wp);
    }
    printf("%d of %d checks passed\n", checks - fails, checks);
    return fails ? 1 : 0;
}
