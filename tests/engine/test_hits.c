/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER (24 Dec 2026, the faults that the kicks' makers found): the kick from hit to hit. Every hit is the first one after a
 * silence: what the kick before left in a filter, a follower, never changes the next */
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "brk.h"
#include "brk_fx.h"
#include "kick.h"

static int fails, checks;
#define CHECK(c, ...) do { checks++; if (getenv("V")) { printf("  "); printf(__VA_ARGS__); printf("\n"); } if (!(c)) { fails++; printf("FAIL %s:%d: ", __FILE__, __LINE__); \
    printf(__VA_ARGS__); printf("\n"); } } while (0)
#define BLOCK 256u
#ifdef HITS_OLD                          /* (against an engine before TREMOLO was told of the hits) */
#define FXKICK(x, n, h) brk_fx_kick(x, n)
#else
#define FXKICK brk_fx_kick
#endif
#define SEC (44100u * 8u)
static float out[SEC + BLOCK];
/* a whole kick: every setting that the main loop hands to the engine */
typedef struct {
    int stack;                           /* (STACK: its attack this same kick with a 909) */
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
static void layer(kit_t *z, uint32_t i, float level, float pitch, float decay, float tone, uint32_t fx, float fa, float wet)
{
    kick_layer_t *l = &z->k.l[i];
    l->level = level;
    l->pitch = pitch;
    l->decay = decay;
    l->tone = tone;
    l->fx = (uint8_t)fx;
    l->fa = fa;
    l->fb = 0.5f;
    l->wet = wet;
}
/* a round SUB that lasts to the next kick, a PUNCH, a drive: what the others are made from */
static void plain(kit_t *z)
{
    memset(z, 0, sizeof *z);
    layer(z, KL_SUB, 1.0f, 0.25f, 0.9f, 1.0f, KFX_DRIVE, 0.4f, 1.0f);
    layer(z, KL_PUNCH, 0.9f, 0.45f, 0.45f, 1.0f, KFX_OFF, 0.0f, 0.0f);
    layer(z, KL_GRIT, 0.0f, 0.3f, 0.5f, 0.7f, KFX_OFF, 0.0f, 0.0f);
    layer(z, KL_CLICK, 0.0f, 0.6f, 0.2f, 0.5f, KFX_OFF, 0.0f, 0.0f);
    z->k.intensity = 0.3f;
    z->k.volume = 0.8f;
    z->syn[KS_DROP] = 29;
    z->syn[KS_TIME] = -16;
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
    if (z->stack)
        kick_set_stack(&z->k, z->syn, &z->lab);
    else
        kick_set_stack(0, 0, 0);
    kick_set_solo(0);
}
/* n samples of the kick alone, struck at hit[] (samples from here, in order), the beat spb samples; at block kb (0: never) the kick
 * becomes to; fx: its KICK FX after it */
static void run(uint32_t n, const uint32_t *hit, uint32_t nh, float spb, uint32_t kb, const kit_t *to, int fx)
{
    uint32_t p, h = 0u, b = 0u;
    for (p = 0; p < n; p += BLOCK, b++) {
        uint16_t at[8];
        uint32_t nat = 0u;
        if (kb && b == kb)
            put(to);
        for (; h < nh && hit[h] < p + BLOCK; h++) {
            kick_beat(hit[h] - p);
            at[nat++] = (uint16_t)(hit[h] - p);
        }
        kick_set_beat(spb);
        kick_pitches(0);
        kick_render(out + p, BLOCK, at, nat);
        if (fx)
            FXKICK(out + p, BLOCK, nat ? at[nat - 1u] + 1u : 0u);
    }
}
static double rms(const float *x, uint32_t n)
{
    double s = 0.0;
    uint32_t i;
    for (i = 0; i < n; i++)
        s += (double)x[i] * x[i];
    return sqrt(s / n) + 1e-12;
}
#define LEAD (BLOCK * 64u + 50u)         /* (a silence first: a hit less than 9000 samples after another is a roll's) */
static uint32_t beats(uint32_t *hit, uint32_t n, float spb)
{
    uint32_t i;
    for (i = 0; i < n; i++)
        hit[i] = LEAD + (uint32_t)((float)i * spb);
    return n;
}
/* the most that one of nine hits differs from the first, from 9 ms on (the old kick has faded out under it), dB of the kick */
static double unlike(const kit_t *z, float bpm, int fx)
{
    uint32_t hit[10], i, j, L;
    float spb = 44100.0f * 60.0f / bpm;
    double w = 0.0, r;
    static float d[44100];
    kick_init();
    put(z);
    beats(hit, 10u, spb);
    L = (uint32_t)spb - 401u;
    run(hit[9] + (uint32_t)spb, hit, 10u, spb, 0u, 0, fx);
    r = rms(out + hit[0] + 400u, L);
    for (i = 1; i < 10u; i++) {
        double e;
        for (j = 0; j < L; j++)
            d[j] = out[hit[i] + 400u + j] - out[hit[0] + 400u + j];
        e = rms(d, L);
        w = e > w ? e : w;
    }
    return 20.0 * log10(w / r + 1e-12);
}
static const float BPM[] = {130, 140, 150, 155, 160, 165, 170, 175, 180, 190, 200, 215, 230, 240};

/* SCREECH (its resonant band) with WRECK's SUB OCT (a flip-flop on the wave's rising zeros): its last ringing, kept, turned the octave
 * over at some hits, two kicks in turn */
static void test_screech(void)
{
    kit_t z;
    uint32_t i, s;
    plain(&z);
    z.k.l[KL_SUB].rsv[0] = 35u;          /* (DISTO) */
    z.src.sc[1] = 60u;                   /* (SCREAM's FADE: the DISTO's own followers from nothing already) */
    z.wr.type = KICK_WR_SUBOCT;
    z.wr.amt = 62u;
    z.wr.tone = 36u;
    z.wr.mix = 100u;
    for (s = 30u; s <= 100u; s += 35u)
        for (i = 0; i < sizeof BPM / sizeof *BPM; i++) {
            double u;
            z.k.l[KL_CLICK].rsv[0] = (uint8_t)s;
            u = unlike(&z, BPM[i], 0);
            CHECK(u < -60.0, "SCREECH %u, WRECK SUB OCT, %g BPM: a hit is %.0f dB from the first one", (unsigned)s, (double)BPM[i], u);
        }
}

/* What the tail before leaves in what is followed: the offsets (an uneven DISTO's, ASYM's), the subs that DISTO, SCREAM and CLEAN
 * SUB keep. At 160 BPM a beat is 16537 samples and a half: the tail is cut (AIR here) a sample sooner or later against its
 * wave, so one hit in five was another in its first 50 ms, whatever the SUB, 909 too */
static void test_leftovers(void)
{
    static const uint8_t SUB[] = {KSM_909, KSM_DEEP, KSM_GROWL, KSM_MOTOR, KSM_PITCHDN, KSM_GRIND};
    static const uint8_t DIRT[][3] = {{35, 0, 0}, {0, 40, 0}, {35, 0, 59}, {28, 0, 34}, {20, 30, 72}};   /* (DISTO, SCREAM, POSITION) */
    kit_t z;
    uint32_t i, m, d;
    for (d = 0; d < sizeof DIRT / sizeof *DIRT; d++)
        for (m = 0; m < sizeof SUB; m++)
            for (i = 0; i < 4u; i++) {
                static const float B[4] = {160.0f, 175.0f, 200.0f, 230.0f};
                double u;
                plain(&z);
                z.k.l[KL_SUB].rsv[0] = DIRT[d][0];
                z.k.l[KL_PUNCH].rsv[0] = DIRT[d][1];
                z.wv.pos = DIRT[d][2];
                z.wv.tag = KICK_WV_TAG;
                z.syn[KS_ASYM] = m & 1u ? 50 : 0;
                z.csub = m & 2u ? 0.2f : 0.0f;
                z.src.sub = SUB[m];
                z.src.col = 54u;
                z.src.air = i & 1u ? 0u : 7u;
                u = unlike(&z, B[i], 0);
                CHECK(u < -60.0, "SUB %u, DISTO %u SCREAM %u POSITION %u, ASYM %d, AIR %u, %g BPM: a hit is %.0f dB from the first one", (unsigned)SUB[m],
                      (unsigned)DIRT[d][0], (unsigned)DIRT[d][1], (unsigned)DIRT[d][2], z.syn[KS_ASYM], (unsigned)z.src.air, (double)B[i], u);
            }
}

/* what is over 3 kHz (12 dB an octave), its peak every millisecond, from the first hit on */
#define MSS 700u
static float hi_a[MSS], hi_b[MSS], hi_x[MSS];
static void highs(float *pk, uint32_t from)
{
    float z[2] = {0.0f, 0.0f}, k = 0.35f;
    uint32_t i, m;
    for (m = 0; m < MSS; m++)
        for (pk[m] = 0.003f, i = 0; i < 44u; i++) {
            float x = out[from + m * 44u + i];
            z[0] += (x - z[0]) * k;
            x -= z[0];
            z[1] += (x - z[1]) * k;
            x = fabsf(x - z[1]);
            pk[m] = x > pk[m] ? x : pk[m];
        }
}
/* a key pressed as the kick sounds (a becomes b, w blocks after its hit): the highest burst it makes, to the end of the next kick, over
 * what the two kicks have there within 6 ms, dB; *next: how far the next kick is from b's own, dB */
static double burst(const kit_t *a, const kit_t *b, uint32_t w, double *next)
{
    static float want[12000];
    uint32_t hit[2], m, j;
    double r = -99.0, e = 0.0;
    beats(hit, 2u, 16537.5f);
    kick_init();
    put(b);
    run(hit[1] + 16384u, hit, 2u, 16537.5f, 0u, 0, 0);
    highs(hi_b, hit[0]);
    memcpy(want, out + hit[1] + 2000u, sizeof want);
    kick_init();
    put(a);
    run(hit[1] + 16384u, hit, 2u, 16537.5f, 64u + w, b, 0);
    highs(hi_x, hit[0]);
    for (j = 0; j < 12000u; j++)
        e += (double)(out[hit[1] + 2000u + j] - want[j]) * (out[hit[1] + 2000u + j] - want[j]);
    *next = 20.0 * log10(sqrt(e / 12000.0) / rms(want, 12000u) + 1e-12);
    kick_init();
    put(a);
    run(hit[1] + 16384u, hit, 2u, 16537.5f, 0u, 0, 0);
    highs(hi_a, hit[0]);
    for (m = (w * BLOCK - 50u) / 44u; m < MSS; m++) {
        float t = 0.0f;
        for (j = m > 6u ? m - 6u : 0u; j < MSS && j <= m + 6u; j++) {
            t = hi_a[j] > t ? hi_a[j] : t;
            t = hi_b[j] > t ? hi_b[j] : t;
        }
        r = 20.0 * log10(hi_x[m] / t) > r ? 20.0 * log10(hi_x[m] / t) : r;
    }
    return r;
}
/* the SUB SPLIT off (X FREQ, the XSB key) and on as a kick sounds: its two sides summed are the kick turned round X FREQ (over, at 40
 * Hz for this SUB), so what came or went at once in the wave was a tick (FLEXOR's KICK 12) */
static void test_split_key(void)
{
    static const uint8_t SUB[] = {KSM_909, KSM_DEEP, KSM_GRIND};
    uint32_t m, w, d, st;
    for (st = 0; st < 2u; st++)
        for (m = 0; m < sizeof SUB; m++)
            for (d = 0; d < 2u; d++)
                for (w = 6u; w < 60u; w += 9u) {
                    kit_t a, b;
                    double t, n;
                    plain(&a);
                    a.k.l[KL_SUB].fx = KFX_OFF;
                    a.k.intensity = 0.0f;
                    a.src.sub = SUB[m];
                    a.src.col = 54u;
                    a.src.air = st ? 6u : 0u;
                    b = a;
                    a.px.xo = d ? 0u : 1u;
                    b.px.xo = d ? 1u : 0u;
                    t = burst(&a, &b, w, &n);
                    CHECK(t < 6.0, "SUB %u, AIR %u, the SPLIT %s %u ms after the hit: %.1f dB of tick", (unsigned)SUB[m], (unsigned)a.src.air, d ? "on" : "off",
                          (unsigned)(w * 256u / 44u), t);
                    CHECK(n < -100.0, "SUB %u, AIR %u, the SPLIT %s: the next kick is %.0f dB from its own", (unsigned)SUB[m], (unsigned)a.src.air, d ? "on" : "off", n);
                }
}

/* the kick's own FX: TREMOLO starts again at the hit, from its open side: each kick the same and its attack whole. Its cycle ran on
 * whatever the kick did: two kicks in turn at 1/2 a bar, others at a rate that isn't a whole number of them, another at each PLAY */
static void test_tremolo(void)
{
    static float bare[2000];
    uint32_t i, r, sh, sm;
    kit_t z;
    brk_fxslot_t f = {FXT_TREMOLO, 1, {0, 0}, {0.0f, 1.0f, 0.0f}, 1.0f}, off = {FXT_EMPTY, 0, {0, 0}, {0.0f, 0.0f, 0.0f}, 0.0f};
    plain(&z);
    brk_fx_tempo(160.0f);
    unlike(&z, 160.0f, 0);
    memcpy(bare, out + LEAD, sizeof bare);
    for (sh = 0; sh < 4u; sh++)
        for (sm = 0; sm < 2u; sm++)
            for (r = 0; r < BRK_TREM_DIVS; r++) {
                brk_fxx_t xx;
                double u, e = 0.0;
                brk_fxx_defaults(&xx, FXT_TREMOLO);
                xx.x[0] = (float)sh / 3.0f;
                xx.x[1] = sm ? 0.5f : 0.0f;
                f.p[0] = (float)r / (float)(BRK_TREM_DIVS - 1u);
                brk_fx_set_kick_slot(0, &off);   /* (its cycle from the start again) */
                FXKICK(bare + 1000, BLOCK, 0u);
                brk_fx_set_fxx(BRK_FX_SLOTS, &xx);
                brk_fx_set_kick_slot(0, &f);
                u = unlike(&z, 160.0f, 1);
                CHECK(u < -60.0, "TREMOLO %s, shape %u, smooth %g: a hit is %.0f dB from the first one", BRK_TREM_DIV_NAME[r], (unsigned)sh, (double)xx.x[1], u);
                for (i = 0; i < 180u; i++)
                    e += fabs((double)(out[LEAD + i] - bare[i]));
                CHECK(e < 0.25 * 180.0 * rms(bare, 180u), "TREMOLO %s, shape %u, smooth %g: the attack isn't whole (%.2f)", BRK_TREM_DIV_NAME[r], (unsigned)sh,
                      (double)xx.x[1], e / 180.0 / rms(bare, 180u));
            }
    brk_fx_set_kick_slot(0, &off);
}

/* the lows' level (under ~300 Hz), 30 ms at a time every 10 */
#define WINS 480u
static float lv_a[WINS], lv_b[WINS];
static void levels(float *lv, uint32_t from)
{
    static float q[(WINS + 4u) * 441u];
    float z0 = 0.0f, z1 = 0.0f;
    uint32_t i, w;
    for (i = 0; i < sizeof q / sizeof *q; i++) {
        z0 += (out[from + i] - z0) * 0.042f;
        z1 += (z0 - z1) * 0.042f;
        q[i] = z1;
    }
    for (w = 0; w < WINS; w++)
        lv[w] = (float)rms(q + w * 441u, 1323u);
}
/* the five SUBs of 24 Dec 2026 where nobody had tried them: from a low note to a high one, at 100 to 280 BPM and on a clock that
 * follows, two hits a 32nd apart, X4 and TRI, with STACK, on a clean kick and a driven one, at every COLOUR. Beside a 909 in their
 * place: the SUB is never gone (STACK: the note moving off the attack's took 15 dB of it), no peak for the limiter to turn the kick
 * down for (PITCH UP's: twice a 909's), no tick, and it dies when the 909 does */
enum { BEATS, PAIRS, X4, TRI, CLOCK, WAYS };
static const char *const WAY[WAYS] = {"beats", "32nds", "X4", "TRI", "a clock"}, *const KIT[] = {"clean", "driven", "STACK"};
static const uint8_t COL[] = {0, 14, 35, 64, 85, 100};
static const float TB[] = {100.0f, 160.0f, 280.0f};
static const int8_t NOTE[] = {-6, 1, 8};
static void new_sub(uint32_t d, uint32_t w, uint32_t b, uint32_t n, uint32_t t, uint32_t c, float low)
{
    static uint32_t was = 99999u, end_a;
    static float ref;
    uint32_t hit[20], nh = 0u, i, h, x, p, k, j, len, end = 0u, now = d * 1000u + w * 100u + b * 10u + n;
    uint32_t m = w == X4 ? 4u : w == TRI ? 3u : w == PAIRS ? 2u : 1u;
    float spb = 44100.0f * 60.0f / TB[b], worst = 1.0f, pk = 0.0f, tick = 0.0f;
    kit_t z;
    plain(&z);
    if (!d) {
        z.k.l[KL_SUB].fx = KFX_OFF;
        z.k.intensity = 0.0f;
    }
    z.stack = d == 2u;
    z.lab.src = 1u;
    z.lab.cross = 60u;
    z.lab.fade = 100u;
    z.syn[KS_TUNE] = NOTE[n];
    z.src.col = COL[c];
    for (i = 0; i < 4u; i++)
        for (h = 0; h < m; h++)
            hit[nh++] = LEAD + (uint32_t)(((float)i + (float)h / (w == PAIRS ? 8.0f : (float)m)) * spb);
    len = hit[nh - 1u] + 44100u * 3u;
    for (i = now == was ? 1u : 0u; i < 2u; i++) {   /* (the 909 first, once for all that stand in its place) */
        z.src.sub = i ? (uint8_t)t : KSM_909;
        kick_init();
        put(&z);
        for (p = k = j = 0; p < len; p += BLOCK, j++) {   /* (the clock: the beat's length another at every block, as one that follows gives it) */
            uint16_t at[4];
            uint32_t nat = 0u;
            for (; k < nh && hit[k] < p + BLOCK; k++) {
                if (k % m == 0u)
                    kick_beat(hit[k] - p);
                at[nat++] = (uint16_t)(hit[k] - p);
            }
            kick_set_beat(w == CLOCK ? spb * (1.0f + 0.004f * sinf((float)j * 1.7f) + 0.03f * sinf((float)j * 0.02f)) : spb);
            kick_pitches(0);
            kick_render(out + p, BLOCK, at, nat);
        }
        levels(i ? lv_b : lv_a, LEAD);
        for (pk = 0.0f, x = LEAD; x < len - BLOCK; x++) {
            pk = fabsf(out[x]) > pk ? fabsf(out[x]) : pk;
            end = fabsf(out[x]) > 1e-4f ? x : end;
        }
        if (!i) {
            was = now;
            ref = pk;
            end_a = end;
        }
    }
    for (i = 0; i < nh; i++) {           /* (from 60 ms after a hit to the next) */
        uint32_t a = hit[i] - LEAD + 2646u, e = (i + 1u < nh ? hit[i + 1u] : hit[i] + (uint32_t)spb) - LEAD;
        for (x = a / 441u + 1u; x * 441u + 1764u < e && x < WINS; x++)
            if (lv_a[x] > 0.02f * ref && lv_b[x] / lv_a[x] < worst)
                worst = lv_b[x] / lv_a[x];
        for (x = a; x + 3u < e; x++) {   /* (a step from one sample to the next that the ones beside it do not share: a driven wave has its own) */
            const float *q = out + LEAD + x;
            float s0 = fabsf(q[1] - q[0]), s1 = fabsf(q[2] - q[1]), s2 = fabsf(q[3] - q[2]);
            s1 -= s0 > s2 ? s0 : s2;
            tick = s1 > tick ? s1 : tick;
        }
    }
#define CASE "SUB %u, COLOUR %u, %s at %g BPM, note %+d, %s: "
#define CASE_A (unsigned)t, (unsigned)COL[c], WAY[w], (double)TB[b], (int)NOTE[n], KIT[d]
    CHECK(worst > low, CASE "the lows fall %.1f dB under a 909's", CASE_A, 20.0 * log10((double)worst));
    CHECK(pk < ref * (d ? 1.75f : 1.4f), CASE "a peak %.1f dB over a 909's", CASE_A, 20.0 * log10((double)(pk / ref)));
    CHECK(d || tick < 0.03f * ref, CASE "a tick, %.0f dB", CASE_A, 20.0 * log10((double)(tick / ref) + 1e-9));
    CHECK(end < end_a + 13230u, CASE "still sounding %.2f s after a 909 has died", CASE_A, (double)((float)end - (float)end_a) / 44100.0);
}
static void test_new_subs(int all)       /* (all: 4050 cases, two minutes; else 90 that go round them) */
{
    uint32_t d, i, t, c;
    for (d = 0; d < 3u; d++)             /* (MOTOR's STALL too: its long last step was said to lose the SUB; it holds it) */
        for (i = 0; i < 3u; i++)
            new_sub(d, i == 1u ? CLOCK : BEATS, (d + i) % 3u, i, KSM_MOTOR, sizeof COL - 1u, 0.7f);
    for (d = 0; d < 3u; d++)
        for (i = 0; i < (all ? WAYS * 9u : 1u); i++)
            for (t = KSM_PITCHDN; t < KSM_N; t++)
                for (c = 0; c < sizeof COL; c++) {
                    uint32_t k = all ? i : d * 17u + (t - KSM_PITCHDN) * 7u + c * 11u;
                    new_sub(d, k % WAYS, k / WAYS % 3u, k / (WAYS * 3u) % 3u, t, c, 0.32f);
                }
}

/* LEVEL listens to the twenty in silence, and PLAY comes: kick_gone, in the block of its first hit. That one is a first one to the sample, its
 * attack and what GLUE's LAST does too (it faded out of a sample nobody had heard; sooner than 200 ms after one, it was a roll's) */
static void test_gone(void)
{
    static const uint8_t SUB[] = {KSM_909, KSM_GROWL, KSM_DEEP, KSM_GRIND};
    static float a[BLOCK * 24u], x[BLOCK * 24u];
    const uint16_t at = 100u;
    kit_t y, z;
    uint32_t w, g, i, b, m;
    plain(&y);
    y.k.l[KL_SUB].rsv[0] = 45u;
    y.src.sub = KSM_GRAVEL;
    y.src.col = 60u;
    y.src.last = 50u;
    for (w = 0; w < 4u; w++)
        for (g = 0; g < 60u; g += 7u) {  /* (the silent one, g blocks old) */
            double r = 0.0, d = 0.0, was = 0.0;
            plain(&z);
            z.src.sub = SUB[w];
            z.src.col = 54u;
            z.src.last = w & 1u ? 40u : 0u;
#if LB_KM3
            y.src.lch = (KLC_N - 1);        /* (LAST's characters, its EVOLVE: what the silent one's leaves) */
            y.src.evo = 90u;
            z.src.lch = w > 1u ? KLC_ROUND : g & 1u ? (KLC_N - 1) : KLC_PULSE;
#endif
            z.stack = w > 1u;
            for (m = 0; m < 3u; m++) {   /* (nothing before it; one silent, over; one silent, still there: what was heard) */
                float *o = m ? x : a;
                kick_init();
                kick_gone();
                put(&y);
                for (b = 0; m && b <= g; b++) {
                    kick_set_beat(16537.5f);
                    kick_render(x, BLOCK, &at, !b);
                    kick_last(x, BLOCK, 1.0f, &at, !b);
                }
                put(&z);
                if (m < 2u)
                    kick_gone();
                for (b = 0; b < 24u; b++) {
                    kick_set_beat(16537.5f);
                    kick_render(o + b * BLOCK, BLOCK, &at, !b);
                    kick_last(o + b * BLOCK, BLOCK, 1.0f, &at, !b);
                }
                for (i = 0; m && i < sizeof a / sizeof *a; i++) {
                    double e = fabs((double)x[i] - (double)a[i]);
                    r = fabs((double)a[i]) > r ? fabs((double)a[i]) : r;
                    if (m == 1u)
                        d = e > d ? e : d;
                    else
                        was = e > was ? e : was;
                }
            }
            CHECK(d < 1e-6 && was > 0.01 * r, "SUB %u, a silent kick %u blocks before: %.0f dB from the first one (left there: %.0f dB)", (unsigned)SUB[w], (unsigned)g,
                  20.0 * log10(d / r + 1e-12), 20.0 * log10(was / r + 1e-12));
        }
}

/* (28 Dec 2026) a short kick, REV BASS up, and no kick on the next beat: the swell stops at the beat, where the DISTO still makes a wave of what
 * is left of it: down to nothing, not cut there, wherever the beat falls in the block */
static uint32_t over(uint32_t n)         /* (its last sample that isn't 0) */
{
    while (n > 1u && out[n - 1u] == 0.0f)
        n--;
    return n - 1u;
}
static void test_revbass_end(void)
{
    uint32_t i, hit = LEAD;
    for (i = 0; i < 96u; i++) {
        float spb = 2646000.0f / (160.0f + 0.7f * (float)i), a, b;
        kit_t z;
        uint32_t e;
        memset(&z, 0, sizeof z);
        kick_preset(&z.k, i % 12u);
        z.k.volume = 0.8f;
        z.k.l[KL_SUB].decay = z.k.l[KL_GRIT].decay = 0.1f;
        z.px.xo = i / 12u & 1u ? 17u : 0u;   /* (the SUB SPLIT) */
        z.px.sdrv = 50u;
        kick_init();
        kick_gone();
        put(&z);
        kick_set_bass(0.0f, 0.8f, 0.37f, 0.5f);
        run(LEAD + 40000u, &hit, 1u, spb, 0u, 0, 0);
        e = over(LEAD + 40000u);
        a = fabsf(out[e]), b = fabsf(out[e - 22u]);
        CHECK(e > LEAD + (uint32_t)spb - 300u && a < 0.01f && b < 0.05f, "REV BASS on %s%s, %.1f BPM, no kick on the beat: it ends at %.3f, %.3f half a ms before",
              KICK_PRESET_NAME[i % 12u], z.px.xo ? ", SPLIT" : "", (double)(2646000.0f / spb), (double)a, (double)b);
    }
    kick_set_bass(0.0f, 0.0f, 0.37f, 0.5f);
}

/* STACK, the attack longer than the kick itself (TAIL's END before CROSS): it goes on to the end of its FADE (it was cut with the kick, at its height) */
static void test_stack_end(void)
{
    static const uint8_t END[] = {3, 5, 8}, CROSS[] = {60, 70, 100};
    uint32_t i, hit[4];
    for (i = 0; i < 36u; i++) {
        kit_t a, t;
        uint32_t e, x;
        plain(&a);
        memset(&t, 0, sizeof t);
        kick_preset(&t.k, i / 9u * 3u);
        t.k.volume = 0.8f;
        a.lab.end = END[i % 3u];
        a.lab.src = 4u;
        a.lab.cross = CROSS[i / 3u % 3u];
        a.lab.fade = 50u;
        x = (uint32_t)(kick_lab_ms(KLM_CROSS, a.lab.cross) * 44.1f);
        kick_init();
        kick_gone();
        put(&a);
        kick_set_stack(&t.k, t.syn, &t.lab);
        beats(hit, 4u, 15562.0f);
        run(hit[3] + 30000u, hit, 4u, 15562.0f, 0u, 0, 0);
        e = over(hit[3] + 30000u);
        CHECK(fabsf(out[e]) < 0.004f && (e > hit[3] + x || kick_lab_ms(KLM_END, a.lab.end) > kick_lab_ms(KLM_CROSS, a.lab.cross)),
              "STACK, %s, END %.0f ms, CROSS %.0f: it ends at %.3f, %.0f ms after the hit", KICK_PRESET_NAME[i / 9u * 3u], (double)kick_lab_ms(KLM_END, a.lab.end),
              (double)kick_lab_ms(KLM_CROSS, a.lab.cross), (double)fabsf(out[e]), (double)(e - hit[3]) / 44.1);
    }
    kick_set_stack(0, 0, 0);
}

/* STACK on a kick whose tail reaches the next one: what was heard as it was hit fades out under it, as without STACK (it stopped in one sample).
 * The steps' hits and a key's (kick_hit), a roll whose hits come before the hand-over, SOLO, STACK taken off as the fade runs. The attack begins at 0:
 * a step there is the tail's */
static void test_stack_hit(void)
{
    uint32_t i, j;
    for (i = 0; i < 96u; i++) {
        uint32_t way = i / 12u, h = LEAD, n = 0u, b, hit[40];   /* (way: 0, 1 CROSS short, long; 2, 3 the same on a key's hits; 4 a roll; 5, 6 SOLO; 7 STACK off) */
        float w = 0.0f, was = 0.0f, gap = way == 4u ? 2600.0f : 15562.0f;
        kit_t a, t;
        memset(&a, 0, sizeof a);
        kick_preset(&a.k, i % 12u);
        a.k.volume = 0.8f;
        a.k.l[KL_SUB].decay = 0.8f;
        a.lab.src = 1u;
        a.lab.cross = way & 1u ? 70u : 35u;
        a.lab.fade = 50u;
        t = a;
        memset(&t.lab, 0, sizeof t.lab);
        kick_preset(&t.k, 0u);
        t.k.volume = 0.8f;
        t.k.l[KL_CLICK].level = 0.0f;
        kick_init();
        kick_gone();
        put(&a);
        kick_set_stack(&t.k, t.syn, &t.lab);
        kick_set_solo(way == 5u ? 1u : way == 6u ? 2u : 0u);
        for (b = 0; b < 500u; b++) {
            uint16_t at = 0u;
            uint32_t nat = 0u;
            if (n < 40u && h < (b + 1u) * BLOCK) {
                hit[n++] = way / 2u == 1u ? b * BLOCK : h;
                if (way / 2u == 1u)
                    kick_hit();
                else
                    at = (uint16_t)(h - b * BLOCK), nat = 1u;
                h += (uint32_t)gap + n * 137u % 400u;
            }
            if (way == 7u) {             /* (off a block after each hit, on again later) */
                if (n && b == hit[n - 1u] / BLOCK + 1u)
                    kick_set_stack(0, 0, 0);
                else if (n && b == hit[n - 1u] / BLOCK + 40u)
                    kick_set_stack(&t.k, t.syn, &t.lab);
            }
            kick_set_beat(15562.0f);
            kick_pitches(0);
            kick_render(out + b * BLOCK, BLOCK, &at, nat);
        }
        for (j = 1u; j < n; j++) {
            float s = fabsf(out[hit[j]] - out[hit[j] - 1u]);
            if (s > w)
                w = s, was = out[hit[j] - 1u];
        }
        CHECK(w < 0.08f, "STACK on %s, way %u: a step of %.3f at a hit, from %.3f", KICK_PRESET_NAME[i % 12u], way, (double)w, (double)was);
    }
    kick_set_stack(0, 0, 0);
    kick_set_solo(0u);
}

int main(int argc, char **argv)
{
    brk_fx_init();
    kick_init();
    kick_rumble_buf(kick_rum_line, KICK_RUM_LEN);
    test_screech();
    test_leftovers();
    test_split_key();
    test_tremolo();
    test_gone();
    test_revbass_end();
    test_stack_end();
    test_stack_hit();
    test_new_subs(argc > 1 && !strcmp(argv[1], "all"));
    printf("test_hits: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
