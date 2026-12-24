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
#define SEC (44100u * 6u)
static float out[SEC + BLOCK];
/* a whole kick: every setting that the main loop hands to the engine */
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

int main(void)
{
    brk_fx_init();
    kick_init();
    kick_rumble_buf(kick_rum_line, KICK_RUM_LEN);
    test_screech();
    test_leftovers();
    test_split_key();
    test_tremolo();
    printf("test_hits: %d checks, %d failed\n", checks, fails);
    return fails != 0;
}
