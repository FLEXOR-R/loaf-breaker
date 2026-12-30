/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH's overlay effects (ovl.h). */
#include "ovl.h"
#include "../lb_custom.h"
#include "brk.h"
#include "brk_math.h"

#define OV2_NAME(id, name, ...) , name
const char *const OVL_NAME[OVL_N] = {"DIVE", "RISE", "RADIO", "CRUSH", "LO-FI", "DIST", "RING", "CHOP",
                                     "GATE", "DUCK", "PAN", "BOOM", "JET", "OCTAVE", "SMASH", "LOW CUT" OVL2_LIST(OV2_NAME)};
const char *const OVL_SWEEP_NAME[4] = {"1/4 BAR", "1/2 BAR", "1 BAR", "2 BARS"};

#define SR ((float)BRK_SR)
#define RAMP (1.0f / 220.0f)             /* on / off: 5 ms */

#if LB_FX2                                /* (these read by brk.c, kick.c and app.c too: ovl.h ovl_live, ovl_k3) */
volatile float ovl_cut = 1.0f;
volatile uint32_t ovl_on[3];
volatile uint8_t ovl_am[OVL_N], ovl_k[OVL_N - 16];
#define p_on ovl_on[LV_ANY]
#define p_amt ovl_am
#else
static volatile uint32_t p_on;
static volatile uint8_t p_amt[OVL_N];
#endif
static volatile uint32_t p_rate, p_sweep, p_ret;
static uint8_t pan_b;
static uint32_t p_also, p_also_n;        /* (a build's EFFECT, the render's own: ovl_also) */
static float rise_tr;                    /* (0.9.95: RISE's place in its sweep, 0..1: RETURN takes it back down) */
static float env[OVL_N];                 /* each one's fade, 0..1 */
static uint32_t held[OVL_N];             /* samples since it came on (the sweeps) */
static int16_t *line, *line_buf;          /* (line: this pass's, the buffer or none; 0.9.50) */
static uint32_t wpos;
typedef struct { float ic1, ic2; } svf_t;   /* a state-variable filter's state (TPT) */
static svf_t sv[4][2];                   /* DIVE, RISE, RADIO, LOW CUT; left, right */
static float boom_lp[2], hold_v[2], chop_g = 1.0f, gate_g = 1.0f;
static uint32_t hold_n;
static float ring_ph, jet_ph;
static uint32_t sounding;
/* OCTAVE (26 Dec 2026): each 16th of the beat is taken as it comes and read slower, so it sounds lower and stays in time: a hit is on its 16th, not a
 * mix of two windows. oc_d: how far behind the two readings are (the one heard, the one before it fading out over OC_X samples); a 16th longer than
 * the line starts again before it is out of it. One side (left and right together), in the line's own OC_N samples */
#define OC_N 2048u
#define OC_X 64.0f
static int16_t oc_line[OC_N];
static uint32_t oc_w;
static float oc_d[2], oc_f, oc_at;       /* (oc_f: the old reading's fade, 1 to 0; oc_at: the 16th it is in) */
static float sm_env;                     /* SMASH's level, both sides' */

typedef struct { float a1, a2, a3, k; } svc_t;
static void svc(svc_t *c, float hz, float q)
{
    float g = brk_tan_pi_c(brk_clampf(hz, 20.0f, 18000.0f) / SR);
    c->k = 1.0f / q;
    c->a1 = 1.0f / (1.0f + g * (g + c->k));
    c->a2 = g * c->a1;
    c->a3 = g * c->a2;
}
static inline void svf(svf_t *s, const svc_t *c, float x, float *lp, float *bp, float *hp)
{
    float v3 = x - s->ic2, v1 = c->a1 * s->ic1 + c->a2 * v3, v2 = s->ic2 + c->a2 * s->ic1 + c->a3 * v3;
    s->ic1 = 2.0f * v1 - s->ic1;
    s->ic2 = 2.0f * v2 - s->ic2;
    *lp = v2;
    *bp = v1;
    *hp = x - c->k * v1 - v2;
}
static inline float soft(float x) { return x / (1.0f + brk_absf(x)); }
static inline float frac(float x) { return x - (float)(int32_t)x; }

BRK_COLD void ovl_init(int16_t *buf)
{
    uint32_t i;
    line = line_buf = buf;
    for (i = 0; line && i < 2u * OVL_LINE; i++)
        line[i] = 0;
    for (i = 0; i < OVL_N; i++) {
        env[i] = 0.0f;
        held[i] = 0u;
        p_amt[i] = 100u;
    }
    p_on = 0u;
}

BRK_COLD void ovl_set(uint32_t on, const uint8_t *amount, uint32_t rate, uint32_t sweep)
{
    uint32_t i;
    for (i = 0; i < OVL_N; i++)
        p_amt[i] = amount[i] > 100u ? 100u : amount[i];
    p_rate = rate & 3u;
    p_sweep = sweep & 3u;
    p_ret = sweep >> 4 & 7u;             /* (0.9.95: RISE's RETURN: 0 CUT, 1..4 1/4 bar .. 2 bars; 1 Dec 2026 5 1/16, 6 1/8) */
    p_on = on;
}

BRK_COLD void ovl_also(uint32_t on, uint32_t n)
{
    if ((p_also & ~on & ~p_on) >> OV_RISE & 1u)
        rise_tr = 0.0f;                  /* (the drop: RISE cut, whatever its RETURN) */
    p_also = on;
    p_also_n = n;
}

#if LB_FX2
BRK_COLD void ovl_set2(uint32_t brk, uint32_t kick, const uint8_t *k3)
{
    uint32_t i;
    for (i = 0; i < OVL_N - 16u; i++)
        ovl_k[i] = k3[i] & 15u;
    ovl_on[LV_BREAK] = brk;
    ovl_on[LV_KICK] = kick;
}
#endif
#if LB_FX2
BRK_COLD uint32_t dbl_n(uint32_t q)
{
    uint32_t k = ovl_k3(OV_DOUBLE), b = q >> 2 & 3u;
    return k < 2u ? 2u << k : k == 2u && b > 1u ? 2u * b - 2u : 1u;
}
BRK_COLD uint32_t dbl_at(uint32_t q)
{
    uint32_t k = ovl_k3(OV_DOUBLE), n = dbl_n(q);
    return k < 2u ? n * q : n > 1u ? (q & ~15u) + n * (q & 3u) : k == 3u ? q & ~1u : q;
}
#endif
uint32_t ovl_sounding(void) { return sounding; }
#if LB_VIS
uint32_t ovl_since(uint32_t k) { return held[k & 15u]; }
#endif

static float tap(uint32_t ch, float d)   /* the delay line, d samples back (linear between two) */
{
    uint32_t a = (uint32_t)d, at = (wpos + 2u * OVL_LINE - a) % OVL_LINE;
    float f = d - (float)a;
    float x0 = (float)line[ch * OVL_LINE + at], x1 = (float)line[ch * OVL_LINE + (at + OVL_LINE - 1u) % OVL_LINE];
    return (x0 + (x1 - x0) * f) * (1.0f / 16384.0f);
}

#define OVL_CH 32u                       /* (JET heard: the samples taken at a time, their input kept for its line) */

/* DIVE (k OV_DIVE: the low-pass), RISE (the high-pass) or RADIO (the band, soft-clipped) over samples [i0, i1) of l and
 * r, ev its fade: the filters' states s[2] in locals (its own function: their registers its own); the fade where it
 * ends */
__attribute__((noinline)) static float ov_flt(uint32_t k, svf_t *s, const svc_t *cc, float *l, float *r, uint32_t i0,
                                              uint32_t i1, float ev, float dr, float a)
{
    svf_t s0 = s[0], s1 = s[1];
    svc_t q = *cc;
    uint32_t i;
    for (i = i0; i < i1; i++) {
        float e = ev = brk_clampf(ev + dr, 0.0f, 1.0f), w = e * a, f = k <= OV_RISE ? e : w, lp, bp, hp, y, x;
        /* (f: the sweeps' AMOUNT is how far, RADIO's how much) */
        if (e <= 0.0f)
            continue;
        x = l[i];
        svf(&s0, &q, x, &lp, &bp, &hp);
        y = !(MFX_OVOFF & 1u) && k == OV_DIVE ? lp : !(MFX_OVOFF & 2u) && k == OV_RISE ? hp : MFX_OVOFF & 4u ? x : soft(bp * q.k * 3.0f);
        l[i] = x + (y - x) * f;
        x = r[i];
        svf(&s1, &q, x, &lp, &bp, &hp);
        y = !(MFX_OVOFF & 1u) && k == OV_DIVE ? lp : !(MFX_OVOFF & 2u) && k == OV_RISE ? hp : MFX_OVOFF & 4u ? x : soft(bp * q.k * 3.0f);
        r[i] = x + (y - x) * f;
    }
    s[0] = s0;
    s[1] = s1;
    return ev;
}

__attribute__((noinline)) static float ov_oct(float *l, float *r, uint32_t i0, uint32_t i1, float ev, float dr, float a, float beat, float inv)
{
    float slow = 1.0f - brk_exp2f_c(-a), d0 = oc_d[0], d1 = oc_d[1], f = oc_f;   /* (a sample back more each sample: an octave, half) */
    uint32_t i;
    for (i = i0; i < i1; i++) {
        float at = (float)(int32_t)((beat + (float)i * inv) * 4.0f), y = 0.0f, w = 1.0f - f;
        uint32_t t;
        oc_line[oc_w] = (int16_t)(brk_clampf((l[i] + r[i]) * 0.5f, -1.99f, 1.99f) * 16384.0f);
        if (f <= 0.0f && (at != oc_at || d0 > (float)OC_N - 2.0f - OC_X)) {   /* (a new 16th: from its first sample) */
            d1 = d0;
            d0 = 0.0f;
            f = 1.0f;
            w = 0.0f;
            oc_at = at;
        }
        for (t = 0; t < (f > 0.0f ? 2u : 1u); t++) {
            float d = t ? d1 : d0, g = t ? f : w, u;
            uint32_t b = (uint32_t)d, p = (oc_w - b) & (OC_N - 1u);
            u = d - (float)b;
            y += g * ((float)oc_line[p] * (1.0f - u) + (float)oc_line[(p - 1u) & (OC_N - 1u)] * u);
        }
        y *= 1.0f / 16384.0f;
        oc_w = (oc_w + 1u) & (OC_N - 1u);
        d0 += slow;
        d1 += slow;
        f = f > 1.0f / OC_X ? f - 1.0f / OC_X : 0.0f;
        ev = brk_clampf(ev + dr, 0.0f, 1.0f);
        l[i] += (y - l[i]) * ev;
        r[i] += (y - r[i]) * ev;
    }
    oc_d[0] = d0;
    oc_d[1] = d1;
    oc_f = f;
    return ev;
}
__attribute__((noinline)) static float ov_smash(float *l, float *r, uint32_t i0, uint32_t i1, float ev, float dr, float a)
{
    float e = sm_env;                    /* (the louder side's level: up in 1 ms, down in 40) */
    uint32_t i;
    for (i = i0; i < i1; i++) {
        float x = brk_absf(l[i]), y = brk_absf(r[i]), g;
        x = x > y ? x : y;
        e += (x - e) * (x > e ? 0.02f : 0.0006f);
        g = 0.45f / (e + 0.03f);         /* (what is quiet comes up to 24 dB) */
        g = 1.0f + (g - 1.0f) * a;
        ev = brk_clampf(ev + dr, 0.0f, 1.0f);
        l[i] += (soft(l[i] * g * 1.5f) * 0.95f - l[i]) * ev;
        r[i] += (soft(r[i] * g * 1.5f) * 0.95f - r[i]) * ev;
    }
    sm_env = e;
    return ev;
}

#if LB_FX2
/* ---- THE SECOND SIXTEEN's, those made here (ovl2.h: O2_MIX, O2_MEM). Each a function of its own, never inlined (its registers its own), over samples
 * [i0, i1) of l and r in place: the block, or 32 samples at a time while JET is heard. It returns its fade where it ends. Its state is static, near it,
 * and starts again when t is 0. One effect runs in one pass a block, the break's, the kick's or the whole mix's (its TAKES) */
typedef struct {
    float *l, *r;
    uint32_t i0, i1, t;                  /* t: samples since it came on, at i0 (0: just now); it goes on while it fades out */
    float ev, dr, a;                     /* its fade at i0, dr by a sample (5 ms, in or out); AMOUNT 0..1 */
    float beat, inv, spb;                /* sample i's place, in beats (0 to 256): beat + i * inv, on the engine's steps to the sample (the first
                                          * sixteen's grid is a block ahead of them: ovl_process); samples a beat */
    uint32_t k3;                         /* its K3, 0 to 3: RATE, 1 << k3 of them a beat; SWEEP, 1 << k3 beats */
    int16_t *mem;                        /* O2_MEM: the memory, its alone while it sounds, as the one before left it */
} ov2_t;

/* THE MEMORY of those that keep the sound (O2_MEM): one of them at a time, the one pressed last; another still held comes back, from its start, once that
 * one is let go. Each waits for the one before to have faded out (5 ms) */
#define OV2_MEM 5512u                    /* (values: half a beat at 22 kHz from 120 BPM up. 11 KB of SRAM; none without such an effect) */
static int16_t ov2_mem[OVL_KEEP ? OV2_MEM : 1u];
static uint32_t ov2_one(uint32_t on)     /* (on: every effect's; back: without those of these that wait) */
{
    static uint32_t was, who;
    uint32_t k, m = on & OVL_KEEP, p = m & ~was;
    was = m;
    if (!p && !(m >> who & 1u))          /* (none pressed now, the one heard let go: another still held) */
        p = m;
    for (k = 16u; k < OVL_N; k++)
        who = p >> k & 1u ? k : who;
    for (k = 16u; k < OVL_N; k++)
        if (OVL_KEEP >> k & 1u && k != who && env[k] > 0.0f)
            m = 0u;
    return (on & ~OVL_KEEP) | (m & 1u << who);
}

#define OV2_CASE(id, name, lab, amt, takes, k3, made, place, run) case id: return run;
static float ov2_run(uint32_t k, const ov2_t *o)
{
    (void)o;
    switch (k) {
    OVL2_LIST(OV2_CASE)
    default: return 0.0f;
    }
}
/* the order those that sound together go in, PLACE by number: OCTAVE before them all, SMASH after DIST and before what cuts the level, the first
 * sixteen by number else */
#define OV2_RANK(id, name, lab, amt, takes, k3, made, place, run) , place
static const uint8_t OV_RANK[OVL_N] = {10, 20, 30, 40, 50, 60, 70, 80, 90, 100, 110, 120, 130, 5, 65, 150 OVL2_LIST(OV2_RANK)};
#endif

#define OV_LAST (OVL_HERE >> 16 ? OVL_N : 16u)   /* (none past the first sixteen made here: their loops as before) */
void ovl_process(float *l, float *r, uint32_t n, float beat, float spb, uint32_t mask)
{
#if LB_FX2
    const uint32_t p_live = OVL_KEEP ? ov2_one(p_on) : p_on;
    mask &= OVL_HERE;
#else
#define p_live p_on
#endif
    uint32_t on = (p_live | p_also) & mask & ~(uint32_t)MFX_OVOFF, i, k, act = 0u, rate = p_rate, own, na = 0u, j, jet, i0, i1;
    uint8_t ak[OV_LAST];
    float amt[OV_LAST], div = (float)(1u << rate), sweep_d = (float)(1u << p_sweep) * spb, sweep_n = sweep_d, inv = spb > 1.0f ? 1.0f / spb : 0.0f;
    svc_t c_dive, c_rise, c_radio, c_lcut;
    float org[2][OVL_CH];                /* (JET heard: the input of the samples taken, for its line) */
    i = p_also & ~p_live;                /* (a build's own DIVE, RISE: as long as its EFFECT; a finger's keeps its SWEEP) */
    if (i >> OV_DIVE & 1u)
        sweep_d = (float)p_also_n * 0.25f * spb;
    if (i >> OV_RISE & 1u)
        sweep_n = (float)p_also_n * 0.25f * spb;
    if (i >> OV_PAN & 1u)                /* (a build's own PAN: never louder than the sound, or the limiter holds the drop's first kick down) */
        pan_b = 1u;
    else if (env[OV_PAN] <= 0.0f || p_live >> OV_PAN & 1u)
        pan_b = 0u;
    own = !(MFX_OVOFF >> 12 & 1) && (mask >> OV_JET & 1u) != 0u;   /* (the line JET's pass's; 0.9.55: WOBBLE gone, JET its only reader) */
    {                                    /* (0.9.95, FLEXOR: RISE let go sweeps back down over RETURN, then fades) */
        uint32_t ret = p_ret > 6u ? 4u : p_ret;
        if (!(MFX_OVOFF & 2u) && mask >> OV_RISE & 1u && !(on >> OV_RISE & 1u) && ret && env[OV_RISE] > 0.0f && rise_tr > 0.0f) {
            float rn = (ret > 4u ? (ret == 5u ? 0.25f : 0.5f) : (float)(1u << (ret - 1u))) * spb;   /* (1 Dec 2026,
                                          * FLEXOR: "un cut possible plus bas, style 1/8 ou 1/16") */
            rise_tr -= (float)n / (rn > 1.0f ? rn : 1.0f);
            if (rise_tr > 0.0f) {
                on |= 1u << OV_RISE;     /* (still sounding: its level kept while it comes down) */
                held[OV_RISE] = (uint32_t)(rise_tr * (sweep_n > 1.0f ? sweep_n : 1.0f));
            } else
                rise_tr = 0.0f;
        }
    }
    for (k = 0; k < OV_LAST; k++) {
        amt[k] = (float)p_amt[k] * 0.01f;
        if (!(mask >> k & 1u))
            continue;
        if ((on >> k) & 1u || env[k] > 0.0f)
            act |= 1u << k;
        if (!((on >> k) & 1u) && env[k] <= 0.0f)
            held[k] = 0u;
    }
    sounding = (sounding & ~mask) | act;
    line = own ? line_buf : 0;           /* (another pass has it: this one leaves it alone) */
    for (k = 0; k < OV_LAST; k++)          /* (16 Dec 2026: the effects on, in their order: the sample's loop over
                                          * these alone, not over the sixteen; the same sums in the same order) */
        if ((act >> k) & 1u) {
#if LB_FX2
            for (j = na++; j && OV_RANK[ak[j - 1u]] > OV_RANK[k]; j--)
                ak[j] = ak[j - 1u];
            ak[j] = (uint8_t)k;
#else
            if (k == OV_OCT || k == OV_SMASH) {   /* (OCTAVE before all of them, SMASH after DIST and before what cuts the level: below) */
                j = k == OV_OCT ? 0u : na;
                while (k == OV_SMASH && j && ak[j - 1u] > OV_DIST && ak[j - 1u] != OV_OCT)
                    j--;
                for (i = na++; i > j; i--)
                    ak[i] = ak[i - 1u];
                ak[j] = (uint8_t)k;
            } else
                ak[na++] = (uint8_t)k;
#endif
            if (k == OV_OCT && !held[k]) {   /* (just on: it starts from what comes in now) */
                oc_d[0] = oc_d[1] = oc_f = 0.0f;
                oc_at = -1.0f;
            }
            if (k == OV_SMASH && !held[k])
                sm_env = 0.0f;
        }
    jet = line && (act >> OV_JET & 1u);   /* (JET heard: it reads the line as it is written, sample by sample) */
    if (line && !jet) {                  /* the line: what comes in (JET off: a clean start for it; read by none here) */
        i = n > OVL_LINE ? n - OVL_LINE : 0u;   /* (18 Dec 2026: the block's last OVL_LINE alone: those before would be
                                          * written over within it; the line and wpos end the same) */
        wpos = (wpos + i) % OVL_LINE;
        for (; i < n; i++) {
            line[wpos] = (int16_t)(brk_clampf(l[i], -1.99f, 1.99f) * 16384.0f);
            line[OVL_LINE + wpos] = (int16_t)(brk_clampf(r[i], -1.99f, 1.99f) * 16384.0f);
            if (++wpos >= OVL_LINE)      /* (round the line: a compare, not a division a sample) */
                wpos = 0u;
        }
    }
    if (!na)                             /* nothing heard on */
        return;
    {                                    /* the filters' coefficients, for this block */
        float td = brk_clampf((float)held[OV_DIVE] / (sweep_d > 1.0f ? sweep_d : 1.0f), 0.0f, 1.0f);
        float tr = brk_clampf((float)held[OV_RISE] / (sweep_n > 1.0f ? sweep_n : 1.0f), 0.0f, 1.0f);
        if (on >> OV_RISE & 1u && mask >> OV_RISE & 1u)
            rise_tr = tr;                /* (where RETURN starts from) */
        if (!(MFX_OVOFF & 1u))
        svc(&c_dive, 18000.0f * brk_exp2f_c(-td * (2.0f + 5.5f * amt[OV_DIVE])), 0.8f + 0.9f * amt[OV_DIVE]);
        if (!(MFX_OVOFF & 2u))
        svc(&c_rise, 20.0f * brk_exp2f_c(tr * (3.0f + 5.5f * amt[OV_RISE])), 0.8f + 0.9f * amt[OV_RISE]);
        if (!(MFX_OVOFF & 4u))
        svc(&c_radio, 1300.0f, 1.2f + 3.0f * amt[OV_RADIO]);
        if (act >> OV_LCUT & 1u)         /* (AMOUNT: how high, 60 to 380 Hz) */
            svc(&c_lcut, 60.0f * brk_exp2f_c(2.66f * amt[OV_LCUT]), 0.8f);
    }
    /* (18 Dec 2026) an effect at a time over the block: each sample still goes through the effects in their order and
     * each effect's state moves as it did, the same sums in the same order (bit for bit). The loop over the effects
     * within each sample before had JET's sine and its line's places (two divisions) worked out every sample, JET heard
     * or not (the optimiser took them out of that loop), and no filter's state in registers. JET heard: OVL_CH samples
     * at a time, their input kept for its line (written as JET reads it) */
    for (i0 = 0; i0 < n; i0 = i1) {
        i1 = jet && n - i0 > OVL_CH ? i0 + OVL_CH : n;
        if (jet)
            for (i = i0; i < i1; i++) {
                org[0][i - i0] = l[i];
                org[1][i - i0] = r[i];
            }
        for (j = 0; j < na; j++) {
            float ev, dr, a, e, w;
            k = ak[j];
            ev = env[k];
            dr = (on >> k) & 1u ? RAMP : -RAMP;
            a = amt[k];
            held[k] += i1 - i0;
            if (MFX_OVOFF >> k & 1u)
                continue;
#if LB_FX2
            if (OVL_HERE >> 16 && k > OV_LCUT) {
                const float b0 = beat - (float)n * inv;   /* (app_render's beat is where the block ends; stopped, a clock of its own) */
                ov2_t o = {l, r, i0, i1, held[k] - (i1 - i0), ev, dr, a, b0 < 0.0f ? b0 + 256.0f : b0, inv, spb, ovl_k3(k), ov2_mem};
                ev = ov2_run(k, &o);
            } else
#endif
            if (k <= OV_RADIO && (MFX_OVOFF & 7u) != 7u)           /* (the filters: their states in locals, a function of their own) */
                ev = ov_flt(k, sv[k], k == OV_DIVE ? &c_dive : k == OV_RISE ? &c_rise : &c_radio, l, r, i0, i1, ev, dr, a);
            else if (k == OV_LCUT)
                ev = ov_flt(OV_RISE, sv[3], &c_lcut, l, r, i0, i1, ev, dr, 1.0f);   /* (RISE's filter, still) */
            else if (k == OV_OCT)
                ev = ov_oct(l, r, i0, i1, ev, dr, a, beat, inv);
            else if (k == OV_SMASH)
                ev = ov_smash(l, r, i0, i1, ev, dr, a);
            else {
                /* (27 Dec 2026, for room: CRUSH's, DIST's and RING's numbers once a run, not a sample; the two sides' mix once, after the switch:
                 * the same sums) */
                float c0 = k == OV_CRUSH ? brk_exp2f_c(-(15.0f - 12.0f * a)) : k == OV_RING ? (90.0f * brk_exp2f_c(3.7f * a)) / SR : 1.0f + 30.0f * a;
                float c1 = 0.9f * (1.0f + c0) / c0;
                for (i = i0; i < i1; i++) {
                    float bp_ = beat + (float)i * inv, ph;
                    uint32_t c;
                    e = ev = brk_clampf(ev + dr, 0.0f, 1.0f);
                    w = e * a;
                    if (k == OV_JET && jet) {   /* (JET heard: the line written as it reads it) */
                        line[wpos] = (int16_t)(brk_clampf(org[0][i - i0], -1.99f, 1.99f) * 16384.0f);
                        line[OVL_LINE + wpos] = (int16_t)(brk_clampf(org[1][i - i0], -1.99f, 1.99f) * 16384.0f);
                    }
                    if (e > 0.0f) {
                        float xs[2], y[2], m = 1.0f;
                        xs[0] = l[i];
                        xs[1] = r[i];
                        switch (k) {
#if !(MFX_OVOFF >> 3 & 1)   /* CRUSH */
                        case OV_CRUSH:           /* 16 bits down to 3 */
                            for (c = 0; c < 2u; c++)
                                y[c] = (float)(int32_t)(xs[c] / c0 + (xs[c] < 0.0f ? -0.5f : 0.5f)) * c0;
                            goto mix;
#endif
#if !(MFX_OVOFF >> 4 & 1)   /* LOFI */
                        case OV_LOFI:            /* each sample held 2 .. 24 times */
                            if (hold_n == 0u) {
                                hold_v[0] = xs[0];
                                hold_v[1] = xs[1];
                            }
                            hold_n = (hold_n + 1u) % (2u + (uint32_t)(22.0f * a));
                            y[0] = hold_v[0];
                            y[1] = hold_v[1];
                            goto mix;
#endif
#if !(MFX_OVOFF >> 5 & 1)   /* DIST */
                        case OV_DIST:
                            for (c = 0; c < 2u; c++)
                                y[c] = soft(xs[c] * c0) * c1 * 0.5f;
                            goto mix;
#endif
#if !(MFX_OVOFF >> 6 & 1)   /* RING */
                        case OV_RING:            /* 90 .. 1200 Hz */
                            m = brk_sin_turns(ring_ph);
                            ring_ph = frac(ring_ph + c0);
                            break;
#endif
#if (MFX_OVOFF >> 7 & 3) != 3   /* CHOP, GATE */
                        case OV_CHOP: case OV_GATE: {   /* the level cut on the beat's grid: on the first half of each */
                            float d = k == OV_CHOP ? div : div * 2.0f, *g = k == OV_CHOP ? &chop_g : &gate_g;
                            float want = frac(bp_ * d) < 0.5f ? 1.0f : 1.0f - a;
                            *g += (want - *g) * 0.05f;   /* (~0.5 ms: no clicks) */
                            m = *g;
                            break;
                        }
#endif
#if !(MFX_OVOFF >> 9 & 1)   /* DUCK */
                        case OV_DUCK: {          /* a pump: down on each beat, back up over it */
                            float p = 1.0f - frac(bp_);
                            m = 1.0f - a * p * p * p;
                            break;
                        }
#endif
#if !(MFX_OVOFF >> 10 & 1)   /* PAN */
                        case OV_PAN: {           /* left, right, a cycle every four of the rate */
                            float p = w * brk_sin_turns(bp_ * div * 0.25f), g = pan_b ? 1.0f / (1.0f + brk_absf(p)) : 1.0f;
                            l[i] = xs[0] * (1.0f - p) * g;
                            r[i] = xs[1] * (1.0f + p) * g;
                            continue;
                        }
#endif
#if !(MFX_OVOFF >> 11 & 1)   /* BOOM */
                        case OV_BOOM:            /* the low end up: + its 110 Hz low-pass, soft-clipped */
                            for (c = 0; c < 2u; c++) {
                                boom_lp[c] += (xs[c] - boom_lp[c]) * 0.0156f;
                                y[c] = soft((xs[c] + boom_lp[c] * 3.0f * a) * 1.2f);
                            }
                            goto mix;
#endif
                        default:                 /* JET, a flanger sweeping once a bar (the last: none after it) */
                            if ((MFX_OVOFF >> 12 & 1) || !line)
                                continue;
                            ph = 0.5f + 0.5f * brk_sin_turns(bp_ * 0.25f + jet_ph);
                            for (c = 0; c < 2u; c++)
                                y[c] = (xs[c] + tap(c, 8.0f + 200.0f * ph)) * 0.6f;
                            e = w;
                            goto mix;
                        }
                        y[0] = xs[0] * m;
                        y[1] = xs[1] * m;
mix:
                        l[i] = xs[0] + (y[0] - xs[0]) * e;
                        r[i] = xs[1] + (y[1] - xs[1]) * e;
                    }
                    if (k == OV_JET && jet && ++wpos >= OVL_LINE)
                        wpos = 0u;
                }
            }
            env[k] = ev;
        }
    }
}
