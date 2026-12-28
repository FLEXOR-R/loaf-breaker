/* SPDX-License-Identifier: MPL-2.0 */
/* ARP's second sixteen on the echo's line (27 Dec 2026; app/lb_custom.h LB_FX2, the CUSTOM BLACK's): dsp/keep.c alone, under a step clock as
 * brk.c's: on the beat whatever the tempo does under the finger, no old sound, no step in the wave at a seam. Each case is a fault that was heard */
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "keep.h"
#define SR 44100
#define MAXN (SR * 12)
#define LINE 24224                       /* (the echo's line, in samples) */
enum { HITS, ONE, SINE, LATEDC, OLD };   /* what plays: a hit a beat, one hit at beat 8, 60 Hz, a level that begins 0.9 of a beat before the press, 400 Hz that ends 2.3 beats before it */
typedef struct {
    float bpm, to;                       /* the tempo; where it is turned to, 1 BPM each 30 ms from a beat and a fifth after the press (0: it stays) */
    uint32_t kind, amt, div, stay;
    float at, hold;                      /* the press, in beats from the 1 of the third bar; for how long */
    uint32_t div2;                       /* K3 turned there under the finger .. (0: no) */
    float at2;                           /* .. so many beats after the press */
    int play;
    uint32_t before;                     /* another effect held just before it: from 2.2 beats before the press .. */
    float gap;                           /* .. to so many beats before it */
    uint32_t takes;                      /* TAKES, as it is from the press on */
    float soon;                          /* the tempo turned from so many beats after the press rather (0: a beat and a fifth) */
} run_t;
static int16_t line[LINE];
static float in[MAXN], out[MAXN];
static int beat[64], beats, n, t0, still, fails;   /* (still: the tempo there, and a beat more) */
static void run(const run_t *r)
{
    float bpm = r->bpm, to_next = 0.0f, spb = (float)SR * 60.0f / bpm;
    uint32_t steps = 0u, cnt = 1u;
    int i, j, t1, t2, hit = 1 << 28, ch = 1;
    memset(line, 0, sizeof line);
    keep_key(0u, 0u, 0u, 0u);
    keep_takes(0u);
    keep_buffer(line, LINE);
    beats = 0;
    t0 = (int)((8.0f + r->at) * spb);
    t1 = t0 + (int)(r->hold * spb);
    t2 = t0 + (int)(r->at2 * spb);
    n = (t1 + (int)(2.0f * spb)) / 256 * 256;
    for (i = 0; i < n; i += 256) {
        float l[256], rr[256];
        uint16_t at[8];
        uint8_t ix[8];
        uint32_t ne = 0u;
        if (r->to > 0.0f && i >= t0 + (int)((r->soon > 0.0f ? r->soon : 1.2f) * spb) + ch * SR * 3 / 100 && bpm != r->to)
            bpm += r->to > bpm ? 1.0f : -1.0f, ch++, still = i + (int)(1.5f * spb);
        if (i >= t1)
            keep_key(0u, 0u, 0u, 0u);
        else if (i >= t0)
            keep_takes(r->takes), keep_key(r->kind, r->amt, (r->div2 && i >= t2 ? r->div2 : r->div) | r->stay, cnt);
        else if (r->before && i >= t0 - (int)(2.2f * spb))
            keep_key(i < t0 - (int)(r->gap * spb) ? r->before : 0u, 50u, KP_1_4 | KP_STAY, cnt + 1u);
        for (j = 0; j < 256; j++, hit++) {
            to_next -= 1.0f;
            if (to_next <= 0.0f) {
                to_next += (float)SR * 15.0f / bpm;
                at[ne] = (uint16_t)j;
                ix[ne++] = (uint8_t)(steps & 63u);
                if (!(steps & 3u)) {
                    beat[beats++] = i + j;
                    if (r->play == HITS || (r->play == ONE && steps == 32u))
                        hit = 0;
                }
                steps++;
            }
            in[i + j] = r->play == SINE ? 0.8f * sinf(6.2831853f * 60.0f * (float)(i + j) / (float)SR) : r->play == LATEDC ? (i + j > t0 - (int)(0.9f * spb) ? 0.5f : 0.0f)
                      : r->play == OLD ? (i + j < t0 - (int)(2.3f * spb) ? 0.5f * sinf(6.2831853f * 400.0f * (float)(i + j) / (float)SR) : 0.0f)
                      : hit < 3000 ? 0.8f * sinf(6.2831853f * 400.0f * (float)hit / (float)SR) * expf(-(float)hit / 700.0f) : 0.0f;
            l[j] = rr[j] = in[i + j];
        }
        keep_block();
        keep_run(l, rr, 256u, at, ix, ne, (float)SR * 60.0f / bpm, 0u);
        memcpy(out + i, l, sizeof l);
    }
}
static void say(const char *what, float is, float most)
{
    printf("  %-58s %8.3f  (%.3f at most)%s\n", what, (double)is, (double)most, is > most ? "  FAIL" : "");
    fails += is > most;
}
/* the hits heard while it is held, the tempo at its new place: how far from the beat the worst is, ms */
static float off_beat(float hold)
{
    float worst = 0.0f;
    int i, k, end = t0 + (int)(hold * (float)SR * 60.0f / 170.0f);
    for (i = still; i < end; i++)
        if (fabsf(out[i]) > 0.12f) {
            int best = 1 << 28;
            for (k = 0; k < beats; k++)
                if (abs(i - beat[k]) < abs(best))
                    best = i - beat[k];
            worst = fabsf((float)best) / 44.1f > worst ? fabsf((float)best) / 44.1f : worst;
            i += 3200;
        }
    return worst;
}
/* the largest step of the wave, from a sample to the next */
static float step_of(int a, int b)
{
    float w = 0.0f;
    for (; a < b; a++)
        w = fabsf(out[a + 1] - out[a]) > w ? fabsf(out[a + 1] - out[a]) : w;
    return w;
}
/* an effect held, 60 Hz going through: the largest step of the wave, the tempo turned to `to` (0: it stays) */
static float held(float bpm, float to, uint32_t kind, uint32_t amt, uint32_t div, float at, float hold)
{
    run(&(run_t){.bpm = bpm, .to = to, .kind = kind, .amt = amt, .div = div, .stay = KP_STAY, .at = at, .hold = hold, .play = SINE});
    return step_of(t0 + 200, t0 + (int)((hold - 0.05f) * (float)SR * 60.0f / bpm));
}
static float most(float a, float b) { return a > b ? a : b; }
int main(void)
{
    uint32_t k;
    printf("keep.c, on the echo's line\n");
    {   /* the tempo turned up under the finger: the loop stays on the beat */
        static const uint32_t K[] = {KP_REPEAT, KP_RUP, KP_ECHO};
        static const char *const NM[] = {"REPEAT held, 170 to 190: off the beat, ms", "ROLL UP held, 170 to 190: off the beat, ms", "ECHO OUT held, 170 to 190: off the beat, ms"};
        for (k = 0u; k < 3u; k++) {
            run(&(run_t){.bpm = 170.0f, .to = 190.0f, .kind = K[k], .amt = 50u, .div = KP_1_4, .stay = KP_STAY, .at = 2.05f, .hold = 9.0f, .play = HITS});
            say(NM[k], off_beat(8.0f), k == 2u ? 4.0f : 1.0f);   /* (ECHO OUT's piece begins on its first sample when that is under 2 ms off) */
        }
    }
    {   /* the tempo turned down: the beat is longer than what was kept, the loop ends in silence, no ghost of the next kick before the beat */
        static const uint32_t K[] = {KP_REPEAT, KP_RUP};
        static const char *const NM[] = {"REPEAT held, down to 160, 169, 140: off the beat, ms", "ROLL UP held, down to 160, 169, 140: off the beat, ms"};
        static const float TO[] = {160.0f, 169.0f, 140.0f};
        for (k = 0u; k < 6u; k++) {
            run(&(run_t){.bpm = 170.0f, .to = TO[k % 3u], .kind = K[k / 3u], .amt = 50u, .div = KP_1_4, .stay = KP_STAY, .at = 2.05f, .hold = 9.0f, .play = HITS});
            say(NM[k / 3u], off_beat(8.0f), 1.0f);
        }
    }
    {   /* ROLL UP at a beat, at 3/16: each repeat ends in its 2 ms fade, and begins through its seam or out of a silence */
        static const uint32_t D[] = {KP_1_4, KP_3_16, KP_1_8}, A[] = {20u, 50u, 100u};
        float w = 0.0f, x;
        for (k = 0u; k < 9u; k++) {
            run(&(run_t){.bpm = 170.0f, .kind = KP_RUP, .amt = A[k % 3u], .div = D[k / 3u], .at = 0.02f, .hold = 3.4f, .play = SINE});
            x = step_of(t0, n - 1);
            w = x > w ? x : w;
        }
        say("ROLL UP at 1/4, 3/16, 1/8: the largest step", w, 0.1f);
    }
    {   /* a loop whose first piece crosses the bar: on the 1 it reads what comes in, never what was in the line before (0 then) */
        static const float at[] = {3.76f, 3.9f, 3.76f, 3.45f};
        static const uint32_t K[] = {KP_REPEAT, KP_REPEAT, KP_RUP, KP_REPEAT}, D[] = {KP_3_16, KP_3_16, KP_3_16, KP_1_8};
        int bad = 0, bpm, i, m;
        for (bpm = 160; bpm <= 230; bpm++)
            for (k = 0u; k < 4u; k++) {
                run(&(run_t){.bpm = (float)bpm, .kind = K[k], .amt = 10u, .div = D[k], .at = at[k], .hold = 2.6f, .play = LATEDC});
                for (i = t0 + 200, m = 0; i < t0 + (int)(1.5f * (float)SR * 60.0f / (float)bpm); i++)
                    m += fabsf(out[i]) < 0.2f;
                bad += m > 200 && k != 2u ? 1 : m > 2000;   /* (ROLL UP leaves a silence of its own) */
            }
        say("REPEAT, ROLL UP over the bar: tempos with old sound", (float)bad, 0.0f);
    }
    {   /* ECHO OUT at 3/16: the hit comes back every 3/16 of a bar (3/4 of a beat), at 1/4 every beat */
        static const uint32_t D[] = {KP_3_16, KP_1_4, KP_1_8};
        static const float T[] = {0.75f, 1.0f, 0.5f};
        const float spb = (float)SR * 60.0f / 170.0f;
        float worst = 0.0f;
        for (k = 0u; k < 6u; k++) {
            int i, h;
            run(&(run_t){.bpm = 170.0f, .kind = KP_ECHO, .amt = 50u, .div = D[k % 3u], .stay = KP_STAY, .at = k < 3u ? 0.55f : 0.9f, .hold = 5.0f, .play = ONE});
            for (h = 2; h <= 5; h++) {
                const int due = beat[8] + (int)((float)h * T[k % 3u] * spb);
                float w = 0.0f, x = (float)(SR / 10);
                for (i = due - SR / 10; i < due + SR / 10; i++)
                    w = fabsf(out[i]) > w ? fabsf(out[i]) : w;
                for (i = due - SR / 10; i < due + SR / 10; i++)
                    if (fabsf(out[i]) > 0.1f * w) {
                        x = fabsf((float)(i - due));
                        break;
                    }
                worst = x > worst ? x : worst;
            }
        }
        say("ECHO OUT at 3/16, 1/4, 1/8: its echoes off their time, ms", worst / 44.1f, 2.5f);
    }
    {   /* ECHO OUT: the wave has no step where its first round ends */
        static const float at[] = {0.2f, 0.3f, 0.4f};
        float w = 0.0f, x;
        for (k = 0u; k < 3u; k++) {
            run(&(run_t){.bpm = 170.0f, .kind = KP_ECHO, .amt = 50u, .div = KP_1_4, .at = at[k], .hold = 2.4f, .play = SINE});
            x = step_of(t0 + 100, n - 1);
            w = x > w ? x : w;
        }
        say("ECHO OUT, after its first round: the largest step", w, 0.1f);
    }
    {   /* K3 turned a place under the finger: the next piece begins with no step, for the two that go backwards */
        static const struct { uint32_t kind, amt, a, b; float at, at2; } T[] = {
            {KP_SCRATCH, 50u, KP_1_12, KP_1_16, 1.18f, 2.41f}, {KP_SCRATCH, 50u, KP_1_16, KP_1_12, 0.96f, 1.23f}, {KP_SCRATCH, 50u, KP_1_4, KP_1_8, 0.3f, 1.7f},
            {KP_MIRROR, 100u, KP_1_8, KP_1_16, 2.19f, 2.16f}, {KP_MIRROR, 100u, KP_1_4, KP_1_8, 0.3f, 1.3f}, {KP_MIRROR, 100u, KP_1_2, KP_1_4, 1.6f, 1.3f}};
        static const char *const NM[] = {"SCRATCH", "REV TAIL"};
        char what[64];
        float w = 0.0f, x;
        for (k = 0u; k < sizeof T / sizeof T[0]; k++) {
            const int from = (int)((8.0f + T[k].at + T[k].at2) * (float)SR * 60.0f / 170.0f);
            run(&(run_t){.bpm = 170.0f, .kind = T[k].kind, .amt = T[k].amt, .div = T[k].a, .stay = KP_STAY, .at = T[k].at, .hold = 4.5f, .div2 = T[k].b, .at2 = T[k].at2, .play = SINE});
            x = step_of(from, from + 22000);
            w = x > w ? x : w;
            if (k % 3u == 2u) {
                snprintf(what, sizeof what, "%s, K3 turned under it: the largest step", NM[k / 3u]);
                say(what, w, 0.12f);
                w = 0.0f;
            }
        }
    }
    {   /* ROLL UP at 1/4, 3/16, at every tempo: the rise out of its silence isn't cut by the pattern's 16th, a sample or two later (28 Dec 2026, #66) */
        float w = 0.0f;
        for (k = 160u; k <= 230u; k++)
            w = most(w, most(held((float)k, 0.0f, KP_RUP, 50u, KP_1_4, 0.02f, 3.4f), held((float)k, 0.0f, KP_RUP, 50u, KP_3_16, 0.02f, 3.4f)));
        say("ROLL UP at 1/4, 3/16, 160 to 230 BPM: the largest step", w, 0.1f);
    }
    {   /* REV TAIL, the tempo turned: the way back never goes past the first sample of the way there (#67) */
        float w = 0.0f;
        for (k = 170u; k <= 220u; k += 5u)
            w = most(w, most(held((float)k, (float)k - 10.0f, KP_MIRROR, 100u, KP_1_4, 2.05f, 6.0f), held((float)k, (float)k - 10.0f, KP_MIRROR, 100u, KP_1_2, 0.6f, 6.0f)));
        say("REV TAIL, 10 BPM down under it: the largest step", w, 0.1f);
    }
    {   /* SCRATCH, the tempo turned: where a stroke ended is not where the next begins (#68) */
        float w = 0.0f;
        for (k = 170u; k <= 220u; k += 5u)
            w = most(w, held((float)k, (float)k - 10.0f, KP_SCRATCH, 50u, KP_1_4, 0.3f, 6.0f));
        say("SCRATCH, 10 BPM down under it: the largest step", w, 0.1f);
    }
    {   /* REV TAIL pressed late, just after another effect: that one's old line isn't what the way back ends on; TAKES turned alone, it begins at once (#69) */
        static const uint32_t B[] = {KP_SCRATCH, KP_THROW};
        float w = 0.0f;
        for (k = 0u; k < 2u; k++) {
            run(&(run_t){.bpm = 170.0f, .kind = KP_MIRROR, .amt = 100u, .div = KP_1_4, .at = 0.12f, .hold = 2.4f, .play = SINE, .before = B[k], .gap = 0.06f});
            w = most(w, step_of(t0 + 200, n - 1));
        }
        say("REV TAIL just after SCRATCH, DUB ALL: the largest step", w, 0.1f);
        run(&(run_t){.bpm = 170.0f, .kind = KP_MIRROR, .amt = 100u, .div = KP_1_4, .at = 0.12f, .hold = 2.4f, .play = SINE, .takes = 1u});
        w = 0.0f;
        for (k = (uint32_t)beat[8] + 8500u; k < (uint32_t)beat[8] + 15000u; k++)
            w = most(w, fabsf(out[k] - in[k]));
        say("REV TAIL, TAKES turned as it is pressed: not begun", w > 0.3f ? 0.0f : 1.0f, 0.0f);
    }
    {   /* ECHO OUT at a short RATE soon after another effect: what goes round is what was heard since, not beats before (#70) */
        static const uint32_t D[] = {KP_1_16, KP_1_12, KP_1_8};
        float w = 0.0f;
        int i;
        for (k = 0u; k < 3u; k++) {
            run(&(run_t){.bpm = 170.0f, .kind = KP_ECHO, .amt = 50u, .div = D[k], .stay = KP_STAY, .at = 0.6f, .hold = 3.0f, .play = OLD, .before = KP_SCRATCH, .gap = 0.1f});
            for (i = t0 + 200; i < n; i++)
                w = most(w, fabsf(out[i]));
        }
        say("ECHO OUT just after SCRATCH: the level of old sound", w, 0.01f);
    }
    {   /* ROLL UP, AMOUNT high: the seam, read up to four times as fast, stays in what was kept (#71) */
        static const uint32_t D[] = {KP_1_16, KP_1_12, KP_1_8};
        float w = 0.0f;
        for (k = 0u; k < 45u; k++)
            w = most(w, held(160.0f + (float)(k / 3u) * 5.0f, 0.0f, KP_RUP, 100u, D[k % 3u], 0.02f, 3.95f));
        say("ROLL UP, AMOUNT 100, a bar held: the largest step", w, 0.1f);
    }
    {   /* a beat gone round, the tempo turned down: it ends in its fade wherever the beat now is (#72) */
        float w = 0.0f;
        for (k = 170u; k <= 220u; k += 5u)
            w = most(w, most(held((float)k, (float)k - 10.0f, KP_REPEAT, 100u, KP_1_4, 0.3f, 6.0f), held((float)k, (float)k - 10.0f, KP_RUP, 50u, KP_1_4, 0.3f, 6.0f)));
        say("REPEAT, ROLL UP at 1/4, 10 BPM down: the largest step", w, 0.12f);
    }
    {   /* ECHO OUT, DUB ALL, the tempo turned down: the same round and silence after it, no scrap of what else the line has (#73) */
        float w = 0.0f;
        for (k = 170u; k <= 220u; k += 5u)
            w = most(w, most(held((float)k, (float)k - 10.0f, KP_ECHO, 50u, KP_1_16, 0.3f, 6.0f), most(held((float)k, (float)k - 10.0f, KP_ECHO, 50u, KP_1_4, 0.3f, 6.0f), held((float)k, (float)k - 10.0f, KP_THROW, 50u, KP_1_8, 0.3f, 6.0f))));
        say("ECHO OUT, DUB ALL, 10 BPM down: the largest step", w, 0.3f);
    }
    {   /* DUB ALL let go: what went in stops in a fade, no click a round later nor at the next ones (28 Dec 2026, #90) */
        float w = 0.0f;
        for (k = 0u; k < 24u; k++) {
            run(&(run_t){.bpm = 170.0f + (float)(k % 3u) * 15.0f, .kind = KP_THROW, .amt = 50u, .div = KP_1_8, .at = 0.1f, .hold = 1.0f + (float)k * 0.043f, .play = SINE});
            w = most(w, step_of(t0 + 200, n - 1));
        }
        say("DUB ALL let go: the largest step", w, 0.04f);
    }
    {   /* REV TAIL over a held REPEAT, a slow tempo: the way back ends on the loop's first sample, nothing written over what is just before it (#91) */
        float w = 0.0f;
        for (k = 0u; k < 16u; k++) {
            run(&(run_t){.bpm = 86.0f + (float)(k / 2u) * 5.0f, .kind = KP_MIRROR, .amt = 100u, .div = KP_1_4, .at = 2.3f + (float)(k & 1u) * 0.4f, .hold = 3.9f, .play = SINE, .before = KP_REPEAT});
            w = most(w, step_of(t0 + 200, t0 + (int)(3.8f * (float)SR * 60.0f / (86.0f + (float)(k / 2u) * 5.0f))));
        }
        say("REV TAIL over REPEAT, 86 to 121 BPM: the largest step", w, 0.05f);
    }
    {   /* REV TAIL let go just as its way back ends, on the beat: it goes no further than the hit's first sample while it fades (#93) */
        static const uint32_t D[] = {KP_1_16, KP_1_12, KP_1_32};
        float w = 0.0f;
        for (k = 0u; k < 120u; k++) {
            run(&(run_t){.bpm = 170.0f, .kind = KP_MIRROR, .amt = 100u, .div = D[k % 3u], .at = 0.12f, .hold = 1.0f + (float)k * 0.0163f, .play = SINE});
            w = most(w, step_of(t0 + 200, n - 1));
        }
        say("REV TAIL let go anywhere: the largest step", w, 0.05f);
    }
    {   /* RUSH, REPEAT, ROLL UP, the tempo turned up inside the first beat: the seam at the next is read to its end, all of it kept (#94) */
        static const uint32_t K[] = {KP_RUSH, KP_REPEAT, KP_RUP}, A[] = {0u, 100u, 0u}, D[] = {KP_1_1, KP_1_4, KP_1_4};
        float w = 0.0f;
        for (k = 0u; k < 36u; k++) {
            const float b = k < 18u ? 170.0f : 100.0f + (float)(k / 6u) * 4.0f;
            run(&(run_t){.bpm = b, .to = b + (float)(k / 3u % 6u) + 5.0f, .kind = K[k % 3u], .amt = A[k % 3u], .div = D[k % 3u], .at = 0.02f, .hold = 2.4f, .play = SINE, .soon = 0.1f});
            w = most(w, step_of(t0 + 200, t0 + (int)(1.4f * (float)SR * 60.0f / b)));
        }
        say("RUSH, REPEAT, ROLL UP, 5 to 10 BPM up: the largest step", w, 0.05f);
    }
    if (fails)
        printf("%d FAIL\n", fails);
    return fails != 0;
}
