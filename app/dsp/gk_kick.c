/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Presethead
 * Modified for LOAF BREAKER's CUSTOM GABBERKIX (19 Dec 2026): GABBERKIX's app/kick/kick.c (github.com/ejtb76/gabberkix, 1.1.0),
 * its names prefixed gk_ / GK so they live beside LOAF BREAKER's own kick; fastmath.h is fm1-base's (gk_fastmath.h) */
/* The kick engine (kick.h): the synthesized 909 and the midbody's chain behind it. */
#include "gk_kick.h"
#include "gk_fastmath.h"

#define MS (GK_RATE / 1000.0f)         /* samples a millisecond */
#define FADE_SAMPLES 64.0f               /* a kick cut off by the next one fades out in 1.5 ms: no click */
#define CLICK_TAU_MS 1.2f                /* the click's noise burst */
#define SILENT 1e-5f                     /* -100 dB: a voice below it is done */
#define QUIET_SAMPLES 2048u              /* the chain is done when its output was silent this long (46 ms) */
#define F_MIN 20.0f
#define F_MAX (0.45f * GK_RATE)        /* 19.8 kHz: the SVF's tan stays far from its pole */
#define DC_R 0.99929f                    /* the DC blockers after the distortions: 5 Hz */
#define RND_LOUD -11.0f                  /* the dice: a new kick's loudness, dBFS (one beat at 160 BPM, after the limiter) */
#define RND_TRIES 8                      /* throws at most for a DIST 2 OUT in its range */
#define T_OUT -3                         /* TOTAL's OUT on a new kick: as loud as before the sub (chain_test) */
#define A_OUT -6                         /* group A's OUT on a new kick: as loud as before the punch (chain_test) */
#define D2_OUT -9                        /* DIST 2's OUT on a new kick: as loud as the clean 909 (chain_test) */

/* ------------------------------------------------------------ parameters --- */
static const char *const DIST_T[GKKDT_N] = {"OFF", "TANH", "HARD", "GABBER"};
static const char *const SRC_T[GKKPS_N] = {"OFF", "SELF", "P1", "P2", "P3", "P4", "P5", "P6", "P7", "P8",
                                         "P9", "P10", "P11", "P12", "P13", "P14", "P15", "P16"};
static const char *const CLIP_T[GKKCL_N] = {"OFF", "HARD", "SOFT"};
static const char *const SOURCE_T[17] = {"909", "P1", "P2", "P3", "P4", "P5", "P6", "P7", "P8", "P9", "P10", "P11",
                                         "P12",
                                         "P13", "P14", "P15", "P16"};
static const int16_t *src_buf;          /* RESAMPLE's sample (gk_set_source) */
static uint32_t src_len;

void gk_set_source(const int16_t *buf, uint32_t len)
{
    src_buf = buf;
    src_len = buf ? len : 0u;
}

/* an EQ band, at its first parameter: a gain-0 peak at f (so it does nothing until its GAIN moves), Q 1 */
#define BAND(at, n, f)                                                                                               \
    [(at) + GKKB_FREQ] = {"FREQ" n, 20, 19800, f, GKKU_HZ, 0, 0},                                                        \
    [(at) + GKKB_GAIN] = {"GAIN" n, -30, 30, 0, GKKU_DB, 1, 0},                                                          \
    [(at) + GKKB_Q] = {"Q" n, 10, 3000, 100, GKKU_Q, 0, 0}

/* a distortion, at its first parameter */
#define DIST(at, n, type, drive, out)                                                                                \
    [(at) + GKKD_TYPE] = {"TYPE" n, 0, GKKDT_N - 1, type, GKKU_LIST, 1, DIST_T},                                           \
    [(at) + GKKD_DRIVE] = {"DRIVE" n, 0, 60, drive, GKKU_DB, 1, 0},                                                      \
    [(at) + GKKD_BIAS] = {"BIAS" n, -100, 100, 0, GKKU_PCT, 5, 0},                                                       \
    [(at) + GKKD_OUT] = {"OUT" n, -36, 12, out, GKKU_DB, 1, 0},                                                          \
    [(at) + GKKD_MIX] = {"MIX" n, 0, 100, 100, GKKU_PCT, 5, 0}

static const gk_param_info_t INFO[GKKP_COUNT] = {
    [GKKP_TUNE] = {"TUNE", -12, 12, 0, GKKU_ST, 1, 0},
    [GKKP_SWEEP] = {"SWEEP", 0, 600, 200, GKKU_OCT, 5, 0},
    [GKKP_SWEEP_T] = {"SW.T", 1, 500, 30, GKKU_MS, 0, 0},
    [GKKP_HOLD] = {"HOLD", 0, 1000, 20, GKKU_MS, 0, 0},
    [GKKP_DECAY] = {"DECAY", 10, 4000, 450, GKKU_MS, 0, 0},
    [GKKP_CLICK] = {"CLICK", 0, 100, 25, GKKU_PCT, 2, 0},
    [GKKP_LEVEL] = {"LEVEL", -36, 12, 0, GKKU_DB, 1, 0},
    BAND(GKKP_EQ1 + 0 * GKKB_N, "1", 50),          /* low: before the first distortion the lows matter most */
    BAND(GKKP_EQ1 + 1 * GKKB_N, "2", 100),
    BAND(GKKP_EQ1 + 2 * GKKB_N, "3", 200),
    BAND(GKKP_EQ1 + 3 * GKKB_N, "4", 500),
    DIST(GKKP_D1, "1", GKKDT_TANH, 12, 0),       /* a new kick: a soft drive, then a gabber clip */
    BAND(GKKP_EQ2 + 0 * GKKB_N, "2.1", 100),
    BAND(GKKP_EQ2 + 1 * GKKB_N, "2.2", 300),
    BAND(GKKP_EQ2 + 2 * GKKB_N, "2.3", 1000),
    BAND(GKKP_EQ2 + 3 * GKKB_N, "2.4", 3000),
    DIST(GKKP_D2, "2", GKKDT_GABBER, 6, D2_OUT),
    BAND(GKKP_POST + 0 * GKKB_N, "A", 60),
    BAND(GKKP_POST + 1 * GKKB_N, "B", 3000),
    /* the punch: on a new kick this kick's own attack, the first 8 ms, 6 dB up */
    [GKKP_P_SRC] = {"SRC", 0, GKKPS_N - 1, GKKPS_SELF, GKKU_LIST, 1, SRC_T},
    [GKKP_P_TUNE] = {"P.TUNE", -24, 24, 0, GKKU_ST, 1, 0},
    [GKKP_P_HOLD] = {"P.HOLD", 0, 20, 0, GKKU_MS, 1, 0},
    [GKKP_P_DECAY] = {"P.DECAY", 1, 200, 8, GKKU_MS, 0, 0},   /* 1 ms a detent at first, longer by 3 % on */
    [GKKP_P_DRIVE] = {"P.DRV", 0, 36, 0, GKKU_DB, 1, 0},
    [GKKP_P_LEVEL] = {"P.GAIN", -36, 24, 6, GKKU_DB, 1, 0},
    BAND(GKKP_PEQ + 0 * GKKB_N, "P.1", 200),
    BAND(GKKP_PEQ + 1 * GKKB_N, "P.2", 800),
    BAND(GKKP_PEQ + 2 * GKKB_N, "P.3", 2500),
    BAND(GKKP_PEQ + 3 * GKKB_N, "P.4", 6000),
    /* group A: a light push into a hard clip */
    BAND(GKKP_AEQ + 0 * GKKB_N, "A.1", 60),
    BAND(GKKP_AEQ + 1 * GKKB_N, "A.2", 250),
    BAND(GKKP_AEQ + 2 * GKKB_N, "A.3", 1000),
    BAND(GKKP_AEQ + 3 * GKKB_N, "A.4", 4000),
    [GKKP_A_PUSH] = {"PUSH", 0, 36, 6, GKKU_DB, 1, 0},
    [GKKP_A_CLIP] = {"CLIP", 0, GKKCL_N - 1, GKKCL_HARD, GKKU_LIST, 1, CLIP_T},
    [GKKP_A_OUT] = {"A.OUT", -36, 12, A_OUT, GKKU_DB, 1, 0},
    /* the sub: split at 120 Hz on a new kick, as loud as it was (the two halves sum flat), its envelope open */
    [GKKP_X_FREQ] = {"X.FREQ", 39, 250, 120, GKKU_HZ_OFF, 0, 0},
    [GKKP_S_GAIN] = {"S.GAIN", -24, 12, 0, GKKU_DB, 1, 0},
    [GKKP_S_HOLD] = {"S.HOLD", 0, 500, 0, GKKU_MS, 0, 0},
    [GKKP_S_DECAY] = {"S.DECAY", 20, 2000, 2000, GKKU_MS_OPEN, 0, 0},
    [GKKP_S_DRIVE] = {"S.DRV", 0, 36, 0, GKKU_DB, 1, 0},
    /* TOTAL: a light push into a hard clip */
    BAND(GKKP_TEQ + 0 * GKKB_N, "T.1", 50),
    BAND(GKKP_TEQ + 1 * GKKB_N, "T.2", 150),
    BAND(GKKP_TEQ + 2 * GKKB_N, "T.3", 1000),
    BAND(GKKP_TEQ + 3 * GKKB_N, "T.4", 4000),
    [GKKP_T_PUSH] = {"T.PUSH", 0, 36, 3, GKKU_DB, 1, 0},
    [GKKP_T_CLIP] = {"T.CLIP", 0, GKKCL_N - 1, GKKCL_HARD, GKKU_LIST, 1, CLIP_T},
    [GKKP_T_OUT] = {"T.OUT", -36, 12, T_OUT, GKKU_DB, 1, 0},
    /* phase 6: noise in the 909 (none on a new kick), PERF (neutral), ENV (flat) */
    [GKKP_NOISE] = {"NOISE", 0, 100, 0, GKKU_PCT, 2, 0},
    [GKKP_PF_FREQ] = {"PEAK1", 60, 10000, 300, GKKU_HZ, 0, 0},
    [GKKP_PF_AMOUNT] = {"HEIGHT", 0, 24, 0, GKKU_DB, 1, 0},
    [GKKP_PF_DRIVE] = {"DRIVE", -12, 12, 0, GKKU_DB, 1, 0},
    [GKKP_PF_LENGTH] = {"LENGTH", -50, 50, 0, GKKU_PCT, 5, 0},
    [GKKP_E_LEVEL + 0] = {"ATTACK", -24, 12, 0, GKKU_DB, 1, 0},
    [GKKP_E_LEVEL + 1] = {"BODY", -24, 12, 0, GKKU_DB, 1, 0},
    [GKKP_E_LEVEL + 2] = {"MIDDLE", -24, 12, 0, GKKU_DB, 1, 0},
    [GKKP_E_LEVEL + 3] = {"TAIL", -24, 12, 0, GKKU_DB, 1, 0},
    [GKKP_E_TIME + 0] = {">BODY", 1, 100, 10, GKKU_MS, 0, 0},
    [GKKP_E_TIME + 1] = {">MID", 10, 500, 100, GKKU_MS, 0, 0},
    [GKKP_E_TIME + 2] = {">TAIL", 20, 2000, 300, GKKU_MS, 0, 0},
    [GKKP_PF_FREQ2] = {"PEAK2", 60, 10000, 1000, GKKU_HZ, 0, 0},
    [GKKP_PF_FREQ3] = {"PEAK3", 60, 10000, 3000, GKKU_HZ, 0, 0},
    /* RESAMPLE: the 909 on a new kick */
    [GKKP_SRC] = {"SOURCE", 0, 16, 0, GKKU_LIST, 1, SOURCE_T},
    [GKKP_SRC_PITCH] = {"PITCH", -24, 24, 0, GKKU_ST, 1, 0},
    [GKKP_SRC_START] = {"START", 0, 100, 0, GKKU_MS, 1, 0},
    [GKKP_SRC_LEVEL] = {"S.LEVEL", -24, 12, 0, GKKU_DB, 1, 0},
};

int gk_eq_bands(int eq)
{
    static const uint8_t N[GKKE_N] = {GK_EQ1_BANDS, GK_EQ2_BANDS, GK_POST_BANDS, GK_PEQ_BANDS, GK_AEQ_BANDS,
                                    GK_TEQ_BANDS};
    return N[eq];
}
int gk_eq_param(int eq)
{
    static const uint8_t P[GKKE_N] = {GKKP_EQ1, GKKP_EQ2, GKKP_POST, GKKP_PEQ, GKKP_AEQ, GKKP_TEQ};
    return P[eq];
}


const gk_param_info_t *gk_param_info(int i) { return i >= 0 && i < GKKP_COUNT ? &INFO[i] : 0; }

/* ------------------------------------------------------------------ text --- */
static char *put_uint(char *b, unsigned u)
{
    char t[10];
    int n = 0;
    do
        t[n++] = (char)('0' + u % 10u);
    while ((u /= 10u) && n < 10);
    while (n)
        *b++ = t[--n];
    return b;
}
static char *put_str(char *b, const char *s)
{
    while (*s)
        *b++ = *s++;
    return b;
}

void gk_param_text(int i, int v, char *b)
{
    const gk_param_info_t *p = gk_param_info(i);
    unsigned u = (unsigned)(v < 0 ? -v : v);
    if (!p) {
        *b = 0;
        return;
    }
    if (p->unit == GKKU_LIST) {
        int k = v - p->min;
        put_str(b, k >= 0 && k <= p->max - p->min ? p->list[k] : "?")[0] = 0;
        return;
    }
    if (v < 0)
        *b++ = '-';
    else if (p->unit == GKKU_ST || p->unit == GKKU_DB)
        *b++ = v ? '+' : ' ';
    switch (p->unit) {
    case GKKU_OCT:                         /* 1/100 octave: "2.00" */
        b = put_uint(b, u / 100u);
        *b++ = '.';
        *b++ = (char)('0' + u / 10u % 10u);
        *b++ = (char)('0' + u % 10u);
        b = put_str(b, "oc");
        break;
    case GKKU_MS:
        if (u >= 1000u) {                /* "1.25s" */
            b = put_uint(b, u / 1000u);
            *b++ = '.';
            *b++ = (char)('0' + u / 100u % 10u);
            *b++ = (char)('0' + u / 10u % 10u);
            *b++ = 's';
        } else {
            b = put_uint(b, u);
            b = put_str(b, "ms");
        }
        break;
    case GKKU_PCT:
        b = put_uint(b, u);
        *b++ = '%';
        break;
    case GKKU_DB:
        b = put_uint(b, u);
        b = put_str(b, "dB");
        break;
    case GKKU_HZ:                          /* "49Hz", "1.25k", "12.5k" */
        if (u >= 10000u) {
            b = put_uint(b, u / 1000u);
            *b++ = '.';
            *b++ = (char)('0' + u / 100u % 10u);
            *b++ = 'k';
        } else if (u >= 1000u) {
            b = put_uint(b, u / 1000u);
            *b++ = '.';
            *b++ = (char)('0' + u / 100u % 10u);
            *b++ = (char)('0' + u / 10u % 10u);
            *b++ = 'k';
        } else {
            b = put_uint(b, u);
            b = put_str(b, "Hz");
        }
        break;
    case GKKU_HZ_OFF:                      /* Hz, or OFF at its lowest */
        if (v == p->min) {
            put_str(b, "OFF")[0] = 0;
            return;
        }
        b = put_uint(b, u);
        b = put_str(b, "Hz");
        break;
    case GKKU_MS_OPEN:                     /* ms, or OPEN at its highest */
        if (v == p->max) {
            put_str(b, "OPEN")[0] = 0;
            return;
        }
        if (u >= 1000u) {
            b = put_uint(b, u / 1000u);
            *b++ = '.';
            *b++ = (char)('0' + u / 100u % 10u);
            *b++ = (char)('0' + u / 10u % 10u);
            *b++ = 's';
        } else {
            b = put_uint(b, u);
            b = put_str(b, "ms");
        }
        break;
    case GKKU_Q:                           /* 1/100: "0.71", "30.0" */
        b = put_uint(b, u / 100u);
        *b++ = '.';
        *b++ = (char)('0' + u / 10u % 10u);
        if (u < 1000u)
            *b++ = (char)('0' + u % 10u);
        break;
    default:                             /* GKKU_ST */
        b = put_uint(b, u);
        b = put_str(b, "st");
        break;
    }
    *b = 0;
}

int gk_param_step(int i, int v, int detents)
{
    const gk_param_info_t *p = gk_param_info(i);
    int k;
    if (!p)
        return v;
    for (k = 0; k < (detents < 0 ? -detents : detents); k++) {
        int d = p->step ? p->step : (v * 3 / 100 > 1 ? v * 3 / 100 : 1);   /* times: about 3 % a detent */
        v += detents < 0 ? -d : d;
        if (v <= p->min || v >= p->max)
            break;
    }
    return v < p->min ? p->min : v > p->max ? p->max : v;
}

void gk_params_default(gk_params_t *p)
{
    int i;
    for (i = 0; i < GKKP_COUNT; i++)
        p->v[i] = INFO[i].def;
}

/* ------------------------------------------------------------- the cook --- */
static float click_k;                   /* the click's decay per sample (gk_init) */

void gk_init(void) { click_k = fm_expf(-1.0f / (CLICK_TAU_MS * MS)); }

static float decay_per_sample(float ms, float db)   /* down by db over ms */
{
    return fm_expf(-db * 0.115129255f / (ms * MS));  /* ln(10) / 20 */
}

static float clamp_f(float hz) { return hz < F_MIN ? F_MIN : hz > F_MAX ? F_MAX : hz; }

static void svf_update(gk_svf_t *s)    /* a1..a3 from g and k */
{
    s->a1 = 1.0f / (1.0f + s->g * (s->g + s->k));
    s->a2 = s->g * s->a1;
    s->a3 = s->g * s->a2;
}

/* an EQ band: a peak, +-db at f, its width Q (Andrew Simper, "Linear trapezoidal integrated SVF", 2013). At 0 dB it
 * passes the signal unchanged and is skipped. */
static void cook_band(gk_svf_t *s, const int16_t *b)
{
    float q = (float)b[GKKB_Q] * 0.01f;
    float a = fm_db2lin((float)b[GKKB_GAIN] * 0.5f);   /* sqrt of the gain */
    s->on = b[GKKB_GAIN] != 0;
    s->g = fm_tanf(FM_PI * clamp_f((float)b[GKKB_FREQ]) / (float)GK_RATE);
    s->k = 1.0f / (q * a);
    s->m0 = 1.0f;
    s->m1 = s->k * (a * a - 1.0f);
    s->m2 = 0.0f;
    svf_update(s);
}

static float shape(int type, float u)    /* the distortion's transfer: 1 is where it starts to bite */
{
    switch (type) {
    case GKKDT_TANH:
        return fm_tanhf(u);
    case GKKDT_HARD:
        return u > 1.0f ? 1.0f : u < -1.0f ? -1.0f : u;
    case GKKDT_GABBER: {                   /* a soft stage 12 dB hotter, a square on top (even harmonics, the buzz), */
        float s = fm_tanhf(4.0f * u);    /* then a hard clip */
        s = (s + 0.3f * s * s) * 1.4f;
        return s > 1.0f ? 1.0f : s < -1.0f ? -1.0f : s;
    }
    default:
        return u;
    }
}

static void cook_dist(gk_dist_t *d, const int16_t *v)
{
    d->type = (uint8_t)v[GKKD_TYPE];
    d->in = fm_db2lin((float)v[GKKD_DRIVE]);
    d->bias = (float)v[GKKD_BIAS] * 0.005f;   /* 100 %: half way to where the shaper bites */
    d->zero = shape(d->type, d->bias);
    d->dc = v[GKKD_BIAS] != 0 || d->type == GKKDT_GABBER;   /* the shapers that leave a DC offset */
    d->out = fm_db2lin((float)v[GKKD_OUT]);
    d->mix = (float)v[GKKD_MIX] * 0.01f;
}

void gk_cook(const gk_params_t *p, gk_coefs_t *c)
{
    const int16_t *v = p->v;
    int b;
    float f = GK_ROOT_HZ * fm_exp2f((float)v[GKKP_TUNE] / 12.0f);
    c->inc0 = f / (float)GK_RATE;
    c->sweep_ratio = fm_exp2f((float)v[GKKP_SWEEP] / 100.0f) - 1.0f;
    c->sweep_k = fm_expf(-1.0f / ((float)v[GKKP_SWEEP_T] * MS));
    c->hold = (uint32_t)((float)v[GKKP_HOLD] * MS);
    c->decay_k = decay_per_sample((float)v[GKKP_DECAY] * (1.0f + (float)v[GKKP_PF_LENGTH] * 0.01f), 60.0f);   /* PERF */
    c->click = (float)v[GKKP_CLICK] * 0.006f;   /* 100 % is a burst at 0.6 */
    c->level = fm_db2lin((float)v[GKKP_LEVEL]);
    c->smp = v[GKKP_SRC] && src_buf && src_len > 1u ? src_buf : 0;   /* RESAMPLE: a sample, or the 909 */
    c->smp_len = src_len;
    c->smp_start = (uint32_t)((float)v[GKKP_SRC_START] * MS);
    c->smp_ratio = fm_exp2f((float)(v[GKKP_SRC_PITCH] + v[GKKP_TUNE]) / 12.0f);
    c->smp_level = fm_db2lin((float)v[GKKP_SRC_LEVEL]) / GK_SRC_SCALE;
    for (b = 0; b < GK_EQ1_BANDS; b++)
        cook_band(&c->eq1[b], &v[GKKP_EQ1 + GKKB_N * b]);
    cook_dist(&c->d1, &v[GKKP_D1]);
    for (b = 0; b < GK_EQ2_BANDS; b++)
        cook_band(&c->eq2[b], &v[GKKP_EQ2 + GKKB_N * b]);
    cook_dist(&c->d2, &v[GKKP_D2]);
    if (v[GKKP_PF_DRIVE]) {                /* PERF's DRIVE: both distortions pushed or eased */
        float g = fm_db2lin((float)v[GKKP_PF_DRIVE]);
        c->d1.in *= g;
        c->d2.in *= g;
    }
    {                                    /* PERF: three peaks (Q 2), one height, before TOTAL */
        static const uint8_t F[3] = {GKKP_PF_FREQ, GKKP_PF_FREQ2, GKKP_PF_FREQ3};
        int16_t b[GKKB_N];
        uint32_t j;
        for (j = 0; j < 3u; j++) {
            b[GKKB_FREQ] = v[F[j]];
            b[GKKB_GAIN] = v[GKKP_PF_AMOUNT];
            b[GKKB_Q] = 200;
            cook_band(&c->perf[j], b);
        }
    }
    c->noise = (float)v[GKKP_NOISE] * 0.003f;   /* 100 %: noise at 0.3 of the 909's sine */
    for (b = 0; b < GK_POST_BANDS; b++)
        cook_band(&c->post[b], &v[GKKP_POST + GKKB_N * b]);
    c->p_src = 0;                        /* this kick (the app points it at a preset's) */
    c->p_on = v[GKKP_P_SRC] != GKKPS_OFF;
    c->p_tune = v[GKKP_P_TUNE];
    c->p_hold = (uint32_t)((float)v[GKKP_P_HOLD] * MS);
    c->p_decay_k = decay_per_sample((float)v[GKKP_P_DECAY], 60.0f);
    c->p_drive = v[GKKP_P_DRIVE] ? fm_db2lin((float)v[GKKP_P_DRIVE]) : 0.0f;
    c->p_level = fm_db2lin((float)v[GKKP_P_LEVEL]);
    for (b = 0; b < GK_PEQ_BANDS; b++)
        cook_band(&c->peq[b], &v[GKKP_PEQ + GKKB_N * b]);
    for (b = 0; b < GK_AEQ_BANDS; b++)
        cook_band(&c->aeq[b], &v[GKKP_AEQ + GKKB_N * b]);
    c->a_clip = (uint8_t)v[GKKP_A_CLIP];
    c->a_push = fm_db2lin((float)v[GKKP_A_PUSH]);
    c->a_out = fm_db2lin((float)v[GKKP_A_OUT]);
    c->x_on = v[GKKP_X_FREQ] > INFO[GKKP_X_FREQ].min;
    c->x_lp.g = c->x_hp.g = fm_tanf(FM_PI * (float)(c->x_on ? v[GKKP_X_FREQ] : 100) / (float)GK_RATE);
    c->x_lp.k = c->x_hp.k = 1.4142136f;  /* Butterworth: two in a row are a Linkwitz-Riley, which sum flat */
    c->x_lp.m0 = c->x_lp.m1 = 0.0f, c->x_lp.m2 = 1.0f;
    c->x_hp.m0 = 1.0f, c->x_hp.m1 = -1.4142136f, c->x_hp.m2 = -1.0f;
    svf_update(&c->x_lp);
    svf_update(&c->x_hp);
    c->x_lp.on = c->x_hp.on = c->x_on;
    c->s_gain = fm_db2lin((float)v[GKKP_S_GAIN]);
    c->s_drive = v[GKKP_S_DRIVE] ? fm_db2lin((float)v[GKKP_S_DRIVE]) : 0.0f;
    c->s_hold = (uint32_t)((float)v[GKKP_S_HOLD] * MS);
    c->s_decay_k = v[GKKP_S_DECAY] >= INFO[GKKP_S_DECAY].max ? 1.0f : decay_per_sample((float)v[GKKP_S_DECAY], 60.0f);
    for (b = 0; b < GK_TEQ_BANDS; b++)
        cook_band(&c->teq[b], &v[GKKP_TEQ + GKKB_N * b]);
    c->t_clip = (uint8_t)v[GKKP_T_CLIP];
    c->t_push = fm_db2lin((float)v[GKKP_T_PUSH]);
    c->t_out = fm_db2lin((float)v[GKKP_T_OUT]);
    {                                    /* ENV: four parts, each from where the one before ends */
        uint32_t j, at = 0;
        c->e_on = 0;
        for (j = 0; j < 4u; j++) {
            c->e_db[j] = (float)v[GKKP_E_LEVEL + j];
            c->e_on |= v[GKKP_E_LEVEL + j] != 0;
        }
        for (j = 0; j < 3u; j++) {
            uint32_t a = (uint32_t)((float)v[GKKP_E_TIME + j] * MS);
            at = a > at ? a : at + 1u;
            c->e_at[j] = at;
        }
    }
}

void gk_params_upgrade(gk_params_t *p, int from)
{
    gk_params_t d;
    int i;
    gk_params_default(&d);
    for (i = from < 0 ? 0 : from; i < GKKP_COUNT; i++)
        p->v[i] = d.v[i];
    if (from <= GKKP_P_SRC)                /* a preset from before the punch: none, and no clipper */
        p->v[GKKP_P_SRC] = GKKPS_OFF;
    if (from <= GKKP_X_FREQ)               /* a preset from before the sub: no split, and no TOTAL clipper */
        p->v[GKKP_X_FREQ] = INFO[GKKP_X_FREQ].min;
    if (from <= GKKP_T_CLIP) {
        p->v[GKKP_T_CLIP] = GKKCL_OFF;
        p->v[GKKP_T_PUSH] = 0;
        p->v[GKKP_T_OUT] = 0;
    }
    if (from <= GKKP_A_CLIP) {
        p->v[GKKP_A_CLIP] = GKKCL_OFF;
        p->v[GKKP_A_PUSH] = 0;
        p->v[GKKP_A_OUT] = 0;
    }
}

/* the gain of one filter at hz: its digital response, exactly (the bilinear map: s = j tan(pi f / rate) / g) */
static float svf_db(const gk_svf_t *s, float t)   /* t = tan(pi hz / rate) */
{
    float x = t / s->g, x2 = x * x;
    float nr = s->m0 * (1.0f - x2) + s->m2, ni = x * (s->m0 * s->k + s->m1);
    float dr = 1.0f - x2, di = s->k * x;
    float num = nr * nr + ni * ni, den = dr * dr + di * di;
    if (num < 1e-12f * den)
        return -120.0f;
    return 3.01029996f * fm_log2f(num / den);      /* 10 log10 = 3.01 log2 */
}

static const gk_svf_t *eq_bands(const gk_coefs_t *c, int eq)
{
    return eq == GKKE_EQ1 ? c->eq1 : eq == GKKE_EQ2 ? c->eq2 : eq == GKKE_POST ? c->post : eq == GKKE_PEQ ? c->peq
           : eq == GKKE_AEQ ? c->aeq : c->teq;
}

float gk_band_db(const gk_coefs_t *c, int eq, int band, float hz)
{
    const gk_svf_t *s = &eq_bands(c, eq)[band];
    return s->on ? svf_db(s, fm_tanf(FM_PI * clamp_f(hz) / (float)GK_RATE)) : 0.0f;
}

float gk_xover_db(const gk_coefs_t *c, int low, float hz)
{
    float t = fm_tanf(FM_PI * clamp_f(hz) / (float)GK_RATE);
    if (!c->x_on)
        return low ? -120.0f : 0.0f;
    return low ? 2.0f * svf_db(&c->x_lp, t) + 20.0f * 0.30103f * fm_log2f(c->s_gain)
               : 2.0f * svf_db(&c->x_hp, t);
}

float gk_perf_db(const gk_coefs_t *c, float hz)
{
    float t = fm_tanf(FM_PI * clamp_f(hz) / (float)GK_RATE), db = 0.0f;
    uint32_t j;
    for (j = 0; j < 3u; j++)
        if (c->perf[j].on)
            db += svf_db(&c->perf[j], t);
    return db;
}

float gk_env_db(const gk_coefs_t *c, uint32_t t)   /* a line through (0, attack), (at0, body), (at1, middle), */
{                                                      /* (at2, tail), then the tail */
    uint32_t t0 = 0;
    int j;
    for (j = 0; j < 3; j++) {
        uint32_t t1 = c->e_at[j];
        if (t < t1)
            return c->e_db[j] + (c->e_db[j + 1] - c->e_db[j]) * (float)(t - t0) / (float)(t1 - t0);
        t0 = t1;
    }
    return c->e_db[3];
}

float gk_curve(const gk_coefs_t *c, int eq, float hz)
{
    const gk_svf_t *s = eq_bands(c, eq);
    float t = fm_tanf(FM_PI * clamp_f(hz) / (float)GK_RATE), db = 0.0f;
    int b;
    for (b = 0; b < gk_eq_bands(eq); b++)
        if (s[b].on)
            db += svf_db(&s[b], t);
    return db;
}

/* ----------------------------------------------------------- the voices --- */
static void chain_reset(gk_chain_t *ch)
{
    float *z = &ch->eq1[0][0];
    uint32_t i;
    for (i = 0; i < (uint32_t)(sizeof ch->eq1 + sizeof ch->eq2 + sizeof ch->post + sizeof ch->dc) / sizeof(float); i++)
        z[i] = 0.0f;                     /* (eq1, eq2, post and dc: floats, one after the other) */
    ch->quiet = QUIET_SAMPLES;           /* nothing to ring */
}

void gk_engine_reset(gk_engine_t *e)
{
    e->v[0].on = e->v[1].on = 0;
    e->cur = 0;
    e->tap = GKKT_ALL;
    chain_reset(&e->ch);
}

static void voice_start(gk_voice_t *v, const gk_coefs_t *c, int semis)
{
    float r, top;
    r = fm_exp2f((float)semis / 12.0f);
    v->inc0 = c->inc0 * r;
    v->inc_sweep = v->inc0 * c->sweep_ratio;
    top = 0.2f - v->inc0;                /* the sweep starts at 8.8 kHz at most */
    if (v->inc_sweep > top)
        v->inc_sweep = top;
    v->phase = 0.0f;                     /* from a zero crossing, rising: no click at the start */
    v->sweep = 1.0f;
    v->amp = 1.0f;
    v->hold = c->hold;
    v->decay_k = c->decay_k;
    v->sweep_k = c->sweep_k;
    v->click_env = 1.0f;
    v->click = c->click;
    v->level = c->level;
    v->noise = 0x12345678u;              /* the same click every time: a kick is a kick */
    v->noise2 = 0x9E3779B9u;             /* (and the same body noise) */
    v->body_noise = c->noise;
    v->smp = c->smp;                     /* RESAMPLE: the sample from START, at its speed (the sweep on top) */
    if (v->smp) {
        v->smp_len = c->smp_len;
        v->pos = (float)c->smp_start;
        v->smp_level = c->smp_level;
        v->inc0 = c->smp_ratio * r;      /* (samples a sample, now) */
        v->inc_sweep = v->inc0 * c->sweep_ratio;
        if (v->inc_sweep > 8.0f * v->inc0)
            v->inc_sweep = 8.0f * v->inc0;
    }
    v->fade = 1.0f;
    v->on = 1;
}

void gk_trigger(gk_engine_t *e, const gk_coefs_t *c, int semis)
{
    gk_voice_t *old = &e->v[e->cur];
    if (semis < -24)
        semis = -24;
    else if (semis > 24)
        semis = 24;
    if (old->on && old->fade >= 1.0f)    /* the sounding kick fades out under the new one */
        old->fade = 0.999f;
    e->cur ^= 1u;
    voice_start(&e->v[e->cur], c, semis);
    e->ch.quiet = 0;                     /* (the filters keep ringing under the new kick) */
}

static void voice_render(gk_voice_t *v, float *out, uint32_t n)
{
    uint32_t i;
    float fade_step = 1.0f / FADE_SAMPLES;
    for (i = 0; i < n; i++) {
        float s, nz;
        float inc = v->inc0 + v->inc_sweep * v->sweep;
        v->sweep *= v->sweep_k;
        if (v->smp) {                    /* RESAMPLE: the sample, read between its samples */
            uint32_t k = (uint32_t)v->pos;
            float f = v->pos - (float)k, a, b;
            if (k + 1u >= v->smp_len) {
                v->on = 0;
                return;
            }
            a = (float)v->smp[k];
            b = (float)v->smp[k + 1u];
            s = (a + (b - a) * f) * v->smp_level * v->amp;
            v->pos += inc;
        } else {
            v->phase += inc;
            if (v->phase >= 1.0f)
                v->phase -= 1.0f;
            s = fm_sin_turns(v->phase) * v->amp;
        }
        if (v->hold)
            v->hold--;
        else
            v->amp *= v->decay_k;
        v->noise = v->noise * 1664525u + 1013904223u;
        nz = (float)(int32_t)v->noise * (1.0f / 2147483648.0f);
        s += nz * v->click_env * v->click;
        if (v->body_noise > 0.0f) {      /* noise in the body, at its level: grit for the distortions */
            v->noise2 = v->noise2 * 22695477u + 1u;
            s += (float)(int32_t)v->noise2 * (1.0f / 2147483648.0f) * v->amp * v->body_noise;
        }
        v->click_env *= click_k;
        if (v->fade < 1.0f) {
            v->fade -= fade_step;
            if (v->fade <= 0.0f) {
                v->on = 0;
                return;
            }
            s *= v->fade;
        }
        out[i] += s * v->level;
    }
    if (v->sweep < 1e-9f)
        v->sweep = 0.0f;
    if (v->click_env < 1e-9f)
        v->click_env = 0.0f;
    if (!v->hold && v->amp < SILENT && v->click_env < SILENT)
        v->on = 0;
}

/* ------------------------------------------------------------ the chain --- */
static void svf_run(const gk_svf_t *s, float *z, float *buf, uint32_t n)
{
    uint32_t i;
    float z0 = z[0], z1 = z[1];
    for (i = 0; i < n; i++) {
        float v0 = buf[i], v3 = v0 - z1;
        float v1 = s->a1 * z0 + s->a2 * v3;
        float v2 = z1 + s->a2 * z0 + s->a3 * v3;
        z0 = 2.0f * v1 - z0;
        z1 = 2.0f * v2 - z1;
        buf[i] = s->m0 * v0 + s->m1 * v1 + s->m2 * v2;
    }
    z[0] = fm_flush(z0);
    z[1] = fm_flush(z1);
}

static void dist_run(const gk_dist_t *d, float *dc, float *buf, uint32_t n)
{
    uint32_t i;
    int type = d->type;
    float x1 = dc[0], y1 = dc[1];
    for (i = 0; i < n; i++) {
        float x = buf[i];
        float w = (shape(type, x * d->in + d->bias) - d->zero) * d->out;
        float y = x + d->mix * (w - x);
        if (d->dc) {                     /* the bias leaves a DC offset while the kick sounds: off it goes */
            float o = y - x1 + DC_R * y1;
            x1 = y;
            y1 = o;
            y = o;
        }
        buf[i] = y;
    }
    dc[0] = fm_flush(x1);
    dc[1] = fm_flush(y1);
}

static void eq_run(const gk_svf_t *s, float (*z)[2], int nb, float *buf, uint32_t n)
{
    int b;
    for (b = 0; b < nb; b++)
        if (s[b].on)
            svf_run(&s[b], z[b], buf, n);
}

void gk_chain(gk_engine_t *e, const gk_coefs_t *c, float *buf, uint32_t n)
{
    gk_chain_t *ch = &e->ch;
    eq_run(c->eq1, ch->eq1, GK_EQ1_BANDS, buf, n);
    if (c->d1.type != GKKDT_OFF)
        dist_run(&c->d1, ch->dc[0], buf, n);
    if (e->tap == GKKT_D1)
        return;
    eq_run(c->eq2, ch->eq2, GK_EQ2_BANDS, buf, n);
    if (c->d2.type != GKKDT_OFF)
        dist_run(&c->d2, ch->dc[1], buf, n);
    if (e->tap == GKKT_D2)
        return;
    eq_run(c->post, ch->post, GK_POST_BANDS, buf, n);
}

void gk_render(gk_engine_t *e, const gk_coefs_t *c, float *out, uint32_t n)
{
    uint32_t i;
    float peak = 0.0f;
    int voices;
    for (i = 0; i < n; i++)
        out[i] = 0.0f;
    for (i = 0; i < 2u; i++)
        if (e->v[i].on)
            voice_render(&e->v[i], out, n);
    voices = e->v[0].on || e->v[1].on;
    if (!voices && e->ch.quiet >= QUIET_SAMPLES)
        return;                          /* silence in, nothing ringing: the chain sleeps */
    gk_chain(e, c, out, n);
    for (i = 0; i < n; i++) {
        float a = fm_fabsf(out[i]);
        if (a > peak)
            peak = a;
    }
    if (voices || peak >= SILENT)
        e->ch.quiet = 0;
    else if ((e->ch.quiet += n) >= QUIET_SAMPLES)
        chain_reset(&e->ch);             /* rung out: from zero next time (no denormals, no old state) */
}

/* the master: a peak limiter (instant attack, so nothing passes the ceiling; 80 ms release) */
#define LIM_CEIL 0.966f                  /* -0.3 dBFS */
void gk_master(float *env, float *buf, uint32_t n)
{
    static float rel;
    float e = *env;
    uint32_t i;
    if (rel == 0.0f)
        rel = fm_expf(-1.0f / (80.0f * MS));
    for (i = 0; i < n; i++) {
        float a = fm_fabsf(buf[i]);
        e *= rel;                        /* falls, but never under the signal */
        if (a > e)
            e = a;
        if (e > LIM_CEIL)
            buf[i] *= LIM_CEIL / e;
    }
    *env = fm_flush(e);
}

int gk_sounding(const gk_engine_t *e) { return e->v[0].on || e->v[1].on || e->ch.quiet < QUIET_SAMPLES; }

/* ------------------------------------------------------- the whole kick --- */
static void group_reset(gk_kit_t *k)   /* group A's EQ, the crossover, TOTAL's EQ: rung out */
{
    float *z;
    uint32_t i;
    for (i = 0; i < GK_AEQ_BANDS; i++)
        k->aeq[i][0] = k->aeq[i][1] = 0.0f;
    for (z = &k->xlp[0][0], i = 0; i < 4u; i++)
        z[i] = 0.0f;
    for (z = &k->xhp[0][0], i = 0; i < 4u; i++)
        z[i] = 0.0f;
    for (i = 0; i < GK_TEQ_BANDS; i++)
        k->teq[i][0] = k->teq[i][1] = 0.0f;
    for (i = 0; i < 3u; i++)
        k->perf[i][0] = k->perf[i][1] = 0.0f;
}

void gk_kit_reset(gk_kit_t *k)
{
    uint32_t i;
    gk_engine_reset(&k->mid);
    gk_engine_reset(&k->punch);
    k->gate = 0.0f;
    k->gate_hold = 0;
    for (i = 0; i < GK_PEQ_BANDS; i++)
        k->peq[i][0] = k->peq[i][1] = 0.0f;
    for (i = 0; i < GK_AEQ_BANDS; i++)
        k->aeq[i][0] = k->aeq[i][1] = 0.0f;
    group_reset(k);
    k->s_env = 1.0f;
    k->s_hold = 0;
    k->p_quiet = k->quiet = QUIET_SAMPLES;
    k->tap = GKKT_ALL;
}

void gk_kit_trigger(gk_kit_t *k, const gk_coefs_t *c, int semis)
{
    gk_trigger(&k->mid, c, semis);
    if (c->p_on) {                       /* the punch: its source from the start, the gate open */
        const gk_coefs_t *src = c->p_src ? (const gk_coefs_t *)c->p_src : c;
        gk_engine_reset(&k->punch);
        gk_trigger(&k->punch, src, semis + c->p_tune);
        k->gate = 1.0f;
        k->gate_hold = c->p_hold;
        k->p_quiet = 0;
    }
    k->s_env = 1.0f;                     /* the sub's envelope from the top */
    k->t = 0;                            /* ENV from the top */
    k->s_hold = c->s_hold;
    k->quiet = 0;
}

int gk_kit_sounding(const gk_kit_t *k)
{
    return gk_sounding(&k->mid) || k->gate > 0.0f || k->p_quiet < QUIET_SAMPLES || k->quiet < QUIET_SAMPLES;
}

static float peak_of(const float *b, uint32_t n)
{
    float pk = 0.0f;
    uint32_t i;
    for (i = 0; i < n; i++)
        if (fm_fabsf(b[i]) > pk)
            pk = fm_fabsf(b[i]);
    return pk;
}

/* the punch's block into k->pbuf: its source through the gate, P.EQ, the drive and its level; 0: silent */
static int punch_run(gk_kit_t *k, const gk_coefs_t *c, uint32_t n)
{
    float *pb = k->pbuf;
    uint32_t i;
    if (k->gate <= 0.0f && k->p_quiet >= QUIET_SAMPLES)
        return 0;
    if (k->gate > 0.0f) {
        const gk_coefs_t *src = c->p_src ? (const gk_coefs_t *)c->p_src : c;
        float g = k->gate;
        uint32_t hold = k->gate_hold;
        gk_render(&k->punch, src, pb, n);
        for (i = 0; i < n; i++) {
            pb[i] *= g;
            if (hold)
                hold--;
            else
                g *= c->p_decay_k;
        }
        k->gate_hold = hold;
        k->gate = g;
        if (g < SILENT) {                /* shut: the source stops, P.EQ rings out */
            k->gate = 0.0f;
            gk_engine_reset(&k->punch);
        }
    } else
        for (i = 0; i < n; i++)
            pb[i] = 0.0f;
    eq_run(c->peq, k->peq, GK_PEQ_BANDS, pb, n);
    for (i = 0; i < n; i++) {
        float x = pb[i];
        if (c->p_drive > 0.0f) {         /* clipping the punch is allowed, and meant */
            x *= c->p_drive;
            x = x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x;
        }
        pb[i] = x * c->p_level;
    }
    if (k->gate > 0.0f || peak_of(pb, n) >= SILENT)
        k->p_quiet = 0;
    else if ((k->p_quiet += n) >= QUIET_SAMPLES) {
        for (i = 0; i < GK_PEQ_BANDS; i++)
            k->peq[i][0] = k->peq[i][1] = 0.0f;
    }
    return 1;
}

static float soft_clip(float x)          /* linear to 0.5, then bent smoothly towards 1 */
{
    float a = fm_fabsf(x), y;
    if (a <= 0.5f)
        return x;
    y = 0.5f + 0.5f * fm_tanhf((a - 0.5f) * 2.0f);
    return x < 0.0f ? -y : y;
}

static void kit_block(gk_kit_t *k, const gk_coefs_t *c, float *out, uint32_t n)
{
    uint32_t i;
    int awake = gk_kit_sounding(k);
    k->mid.tap = k->tap == GKKT_D1 || k->tap == GKKT_D2 ? k->tap : GKKT_ALL;
    gk_render(&k->mid, c, out, n);
    if (k->tap == GKKT_PUNCH ? k->gate <= 0.0f && k->p_quiet >= QUIET_SAMPLES   /* a tap: done when what it */
        : (k->tap == GKKT_D1 || k->tap == GKKT_D2 || k->tap == GKKT_MID) && !gk_sounding(&k->mid)) {   /* hears is */
        k->quiet = QUIET_SAMPLES;                                              /* the midbody) */
        k->gate = 0.0f;
        k->p_quiet = QUIET_SAMPLES;
    }
    if (k->tap == GKKT_D1 || k->tap == GKKT_D2 || k->tap == GKKT_MID)
        return;
    if (punch_run(k, c, n)) {
        if (k->tap == GKKT_PUNCH) {
            for (i = 0; i < n; i++)
                out[i] = k->pbuf[i];
            return;
        }
        for (i = 0; i < n; i++)
            out[i] += k->pbuf[i];
    } else if (k->tap == GKKT_PUNCH) {
        for (i = 0; i < n; i++)
            out[i] = 0.0f;
        return;
    }
    if (!awake)
        return;
    /* group A: its EQ, the clipper, out */
    eq_run(c->aeq, k->aeq, GK_AEQ_BANDS, out, n);
    for (i = 0; i < n; i++) {
        float x = out[i] * c->a_push;
        if (c->a_clip == GKKCL_HARD)
            x = x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x;
        else if (c->a_clip == GKKCL_SOFT)
            x = soft_clip(x);
        out[i] = x * c->a_out;
    }
    if (k->tap != GKKT_A) {
        /* the sub: group A's lows, split off (the punch's buffer is free now) */
        if (c->x_on) {
            float *sb = k->pbuf, e = k->s_env;
            uint32_t hold = k->s_hold;
            for (i = 0; i < n; i++)
                sb[i] = out[i];
            svf_run(&c->x_lp, k->xlp[0], sb, n);
            svf_run(&c->x_lp, k->xlp[1], sb, n);
            svf_run(&c->x_hp, k->xhp[0], out, n);
            svf_run(&c->x_hp, k->xhp[1], out, n);
            for (i = 0; i < n; i++) {
                float x = sb[i];
                if (c->s_drive > 0.0f)
                    x = fm_tanhf(x * c->s_drive);
                sb[i] = x * c->s_gain * e;
                if (hold)
                    hold--;
                else
                    e *= c->s_decay_k;
            }
            k->s_env = fm_flush(e);
            k->s_hold = hold;
            if (k->tap == GKKT_SUB)
                for (i = 0; i < n; i++)
                    out[i] = sb[i];
            else
                for (i = 0; i < n; i++)
                    out[i] += sb[i];
        } else if (k->tap == GKKT_SUB)
            for (i = 0; i < n; i++)
                out[i] = 0.0f;
        /* PERF's peaks, then TOTAL: its EQ, the clipper, out */
        if (k->tap != GKKT_SUB) {
            eq_run(c->perf, k->perf, 3, out, n);
            eq_run(c->teq, k->teq, GK_TEQ_BANDS, out, n);
            for (i = 0; i < n; i++) {
                float x = out[i] * c->t_push;
                if (c->t_clip == GKKCL_HARD)
                    x = x > 1.0f ? 1.0f : x < -1.0f ? -1.0f : x;
                else if (c->t_clip == GKKCL_SOFT)
                    x = soft_clip(x);
                out[i] = x * c->t_out;
            }
            /* ENV: a line through its four points, in dB, a gain each 8 samples (smooth, and cheap) */
            if (c->e_on)
                for (i = 0; i < n; i += 8u) {
                    uint32_t j, m = n - i < 8u ? n - i : 8u;
                    float g = fm_db2lin(gk_env_db(c, k->t + i));
                    for (j = 0; j < m; j++)
                        out[i + j] *= g;
                }
        }
    }
    k->t += n;
    if (gk_sounding(&k->mid) || k->gate > 0.0f || k->p_quiet < QUIET_SAMPLES || peak_of(out, n) >= SILENT)
        k->quiet = 0;
    else if ((k->quiet += n) >= QUIET_SAMPLES)
        group_reset(k);
}

void gk_kit_render(gk_kit_t *k, const gk_coefs_t *c, float *out, uint32_t n)
{
    while (n) {                          /* in blocks of the punch's buffer */
        uint32_t m = n < 256u ? n : 256u;
        kit_block(k, c, out, m);
        out += m;
        n -= m;
    }
}

uint32_t gk_render_one(const gk_coefs_t *c, int semis, float *out, uint32_t max)
{
    static gk_kit_t k;
    uint32_t done = 0;
    gk_kit_reset(&k);
    gk_kit_trigger(&k, c, semis);
    while (done < max && gk_kit_sounding(&k)) {
        uint32_t n = max - done < 256u ? max - done : 256u;
        gk_kit_render(&k, c, out + done, n);
        done += n;
    }
    return done;
}

/* ------------------------------------------------------------- the dice --- */
static uint32_t dice(uint32_t *s)        /* 24 random bits */
{
    *s = *s * 1664525u + 1013904223u;
    return *s >> 8;
}
static int dice_in(uint32_t *s, int lo, int hi) { return lo + (int)(dice(s) % (uint32_t)(hi - lo + 1)); }
static int dice_log(uint32_t *s, int lo, int hi)   /* spread evenly over octaves */
{
    float u = (float)(dice(s) & 0xFFFFu) * (1.0f / 65535.0f);
    return (int)((float)lo * fm_exp2f(u * fm_log2f((float)hi / (float)lo)) + 0.5f);
}

/* an EQ: every band an extreme peak or dip, as an EQ plugin is drawn for a kick: cuts deep and narrow, boosts wide.
 * No cut in [keep_lo, keep_hi] (the root's body: cut away, the kick is a tick); no boost above boost_hi; above
 * mild_hi a boost of 12 dB at most (shrill overtones the next distortion would bring out) */
static void dice_eq(gk_params_t *p, int eq, int flo, int fhi, int keep_lo, int keep_hi, int boost_hi, int mild_hi,
                    uint32_t *s)
{
    int b, base = gk_eq_param(eq);
    for (b = 0; b < gk_eq_bands(eq); b++) {
        int16_t *v = &p->v[base + GKKB_N * b];
        int cut = dice_in(s, 0, 1), f, k;
        for (k = 0; k < 16; k++) {       /* a frequency the band may have */
            f = dice_log(s, flo, fhi);
            if (cut ? f < keep_lo || f > keep_hi : f <= boost_hi)
                break;
        }
        if (k == 16)                     /* (never, in practice): the band's place is safe for a boost */
            cut = 0, f = flo;
        v[GKKB_FREQ] = (int16_t)f;
        v[GKKB_GAIN] = (int16_t)(cut ? -dice_in(s, 15, 30) : dice_in(s, 9, f > mild_hi ? 12 : 24));
        v[GKKB_Q] = (int16_t)(cut ? dice_log(s, 200, 2500) : dice_log(s, 50, 400));
    }
}

static void dice_dist(gk_params_t *p, int d, int drive_lo, int drive_hi, uint32_t *s)
{
    p->v[d + GKKD_TYPE] = (int16_t)dice_in(s, GKKDT_TANH, GKKDT_N - 1);
    p->v[d + GKKD_DRIVE] = (int16_t)dice_in(s, drive_lo, drive_hi);
    p->v[d + GKKD_BIAS] = (int16_t)(dice_in(s, 0, 2) ? 0 : dice_in(s, -10, 10) * 5);   /* a bias one time in three */
    p->v[d + GKKD_OUT] = 0;
    p->v[d + GKKD_MIX] = 100;
}

static void dice_throw(gk_params_t *q, uint32_t *seed)   /* GABBERKIX's throw (its ranges as they were) */
{
    q->v[GKKP_SWEEP] = (int16_t)(dice_in(seed, 20, 100) * 5);   /* the 909's attack: a sweep of 1..5 octaves, */
    q->v[GKKP_CLICK] = (int16_t)(dice_in(seed, 0, 40) * 2);     /* a click of 0..80 %, */
    q->v[GKKP_DECAY] = (int16_t)(dice_in(seed, 40, 180) * 5);   /* a kick's length, 200..900 ms, each as likely */
    dice_eq(q, GKKE_EQ1, 30, 1000, 35, 90, 1000, 1000, seed);   /* the lows steer the first distortion; the root's */
                                                                 /* body stays */
    dice_dist(q, GKKP_D1, 6, 30, seed);
    dice_eq(q, GKKE_EQ2, 100, 8000, 0, 0, 5000, 2000, seed);    /* the overtones it made, not too shrill */
    dice_dist(q, GKKP_D2, 0, 15, seed);  /* milder: a heavy last clip would flatten what the EQs did */
    if (dice_in(seed, 0, 1) == 0)        /* the punch: none, one time in two; else another tick (from the preset it */
        q->v[GKKP_P_SRC] = GKKPS_OFF;    /* was from, or this kick; DRIVE and group A stay) */
    else if (q->v[GKKP_P_SRC] == GKKPS_OFF)
        q->v[GKKP_P_SRC] = GKKPS_SELF;
    q->v[GKKP_P_TUNE] = (int16_t)dice_in(seed, -12, 12);
    q->v[GKKP_P_HOLD] = (int16_t)dice_in(seed, 0, 10);
    q->v[GKKP_P_DECAY] = (int16_t)dice_in(seed, 1, 200);   /* its whole range, each length as likely */
    q->v[GKKP_P_LEVEL] = (int16_t)dice_in(seed, -12, 6);   /* GAIN: from a hint to on top, not over it */
    q->v[GKKP_X_FREQ] = (int16_t)dice_log(seed, 60, 200);  /* the sub: its split, level and envelope */
    q->v[GKKP_S_GAIN] = (int16_t)dice_in(seed, -3, 6);
    q->v[GKKP_S_HOLD] = (int16_t)dice_in(seed, 0, 100);
    q->v[GKKP_S_DECAY] = (int16_t)(dice_in(seed, 0, 2) ? dice_in(seed, 15, 150) * 10 : INFO[GKKP_S_DECAY].max);
    q->v[GKKP_NOISE] = (int16_t)(dice_in(seed, 0, 1) ? 0 : dice_in(seed, 1, 20));   /* noise: none one time in two */
    dice_eq(q, GKKE_PEQ, 300, 10000, 0, 0, 10000, 10000, seed);
}

enum { DJ_REF, DJ_THROW, DJ_MID, DJ_ALL, DJ_DONE };
#define DJ_BEAT (GK_RATE * 60u / 160u)   /* one beat at 160 BPM: what is measured */
static float dj_ref = 1.0f;              /* a new kick's midbody after DIST 2 at its OUT 0, dB (1: not measured yet) */

static void dj_cook(gk_dice_t *j)
{
    gk_cook(&j->q, &j->c);
    if (j->src && j->q.v[GKKP_P_SRC] >= GKKPS_P1)
        j->c.p_src = j->src;
}
static void dj_start(gk_dice_t *j, int tap)   /* a beat of the kick (tap: GKKT_D2 the midbody alone) from silence */
{
    gk_kit_reset(j->k);
    j->k->tap = (uint8_t)tap;
    gk_kit_trigger(j->k, &j->c, 0);
    j->sum = j->env = 0.0f;
    j->n = 0u;
}
static int dj_clamp(int v, int i) { return v < INFO[i].min ? INFO[i].min : v > INFO[i].max ? INFO[i].max : v; }
static int dj_round(float x) { return (int)(x + (x < 0.0f ? -0.5f : 0.5f)); }

void gk_dice_begin(gk_dice_t *j, gk_kit_t *k, const gk_params_t *p, uint32_t seed, const void *src)
{
    gk_params_t d;
    int i;
    j->q = *p;
    gk_params_default(&d);             /* POST and TOTAL as on a new kick: a colour that suits one throw may not suit */
    for (i = GKKP_POST; i < GKKP_POST + GKKB_N * GK_POST_BANDS; i++)   /* the next */
        j->q.v[i] = d.v[i];
    for (i = GKKP_TEQ; i <= GKKP_T_OUT; i++)
        j->q.v[i] = d.v[i];
    for (i = GKKP_PF_FREQ; i <= GKKP_PF_LENGTH; i++)   /* and PERF: each throw played from the middle */
        j->q.v[i] = d.v[i];
    j->q.v[GKKP_PF_FREQ2] = d.v[GKKP_PF_FREQ2];
    j->q.v[GKKP_PF_FREQ3] = d.v[GKKP_PF_FREQ3];
    j->k = k;
    j->seed = seed;
    j->src = src;
    j->tries = 0u;
    j->stage = DJ_THROW;
    if (dj_ref > 0.0f) {                 /* (the first dice: a new kick's midbody measured first) */
        j->c.p_src = 0;
        gk_cook(&d, &j->c);
        dj_start(j, GKKT_D2);
        j->stage = DJ_REF;
    }
}

int gk_dice_step(gk_dice_t *j, uint32_t max)
{
    while (max && j->stage != DJ_DONE) {
        uint32_t m, i;
        float db;
        if (j->stage == DJ_THROW) {
            dice_throw(&j->q, &j->seed);
            j->q.v[GKKP_D2 + GKKD_OUT] = 0;
            dj_cook(j);
            dj_start(j, GKKT_D2);
            j->tries++;
            j->stage = DJ_MID;
            continue;
        }
        m = DJ_BEAT - j->n < 64u ? DJ_BEAT - j->n : 64u;
        m = m < max ? m : max;
        gk_kit_render(j->k, &j->c, j->blk, m);
        if (j->stage == DJ_ALL)
            gk_master(&j->env, j->blk, m);
        for (i = 0; i < m; i++)
            j->sum += j->blk[i] * j->blk[i];
        j->n += m;
        max -= m;
        if (j->n < DJ_BEAT && gk_kit_sounding(j->k))
            continue;
        db = j->sum > 1e-12f * (float)DJ_BEAT ? 3.0103f * fm_log2f(j->sum / (float)DJ_BEAT) : -120.0f;
        if (j->stage == DJ_REF) {        /* (a new kick's DIST 2 OUT taken off: its level at OUT 0) */
            gk_params_t d;
            gk_params_default(&d);
            dj_ref = db - (float)d.v[GKKP_D2 + GKKD_OUT];
            dj_ref = dj_ref > 0.0f ? 0.0f : dj_ref;
            j->stage = DJ_THROW;
        } else if (j->stage == DJ_MID) { /* DIST 2's OUT: the midbody as loud as a new kick's */
            int want = db > -100.0f ? dj_round(dj_ref - db) : INFO[GKKP_D2 + GKKD_OUT].max + 1;
            int out = dj_clamp(want, GKKP_D2 + GKKD_OUT);
            if (out != want && j->tries < RND_TRIES) {   /* (out of its range: silent or wild; another throw) */
                j->stage = DJ_THROW;
                continue;
            }
            j->q.v[GKKP_D2 + GKKD_OUT] = (int16_t)out;
            dj_cook(j);
            dj_start(j, GKKT_ALL);
            j->stage = DJ_ALL;
        } else {                         /* TOTAL's OUT: the kick as loud as a new one (after the last clipper) */
            int t = j->q.v[GKKP_T_OUT] + (db > -100.0f ? dj_round(RND_LOUD - db) : 0);
            j->q.v[GKKP_T_OUT] = (int16_t)dj_clamp(t, GKKP_T_OUT);
            j->stage = DJ_DONE;
        }
    }
    return j->stage == DJ_DONE;
}

/* ------------------------------------------------------------- RESAMPLE --- */
uint32_t gk_resample(const gk_params_t *p, int16_t *buf, uint32_t max)
{
    static gk_kit_t k;
    static float blk[256];
    gk_params_t q = *p;
    gk_coefs_t c;
    uint32_t n = 0, i;
    q.v[GKKP_SRC] = 0;                     /* one level: the preset's own source is the 909 */
    gk_cook(&q, &c);
    gk_kit_reset(&k);
    gk_kit_trigger(&k, &c, 0);
    while (n < max && gk_kit_sounding(&k)) {
        uint32_t m = max - n < 256u ? max - n : 256u;
        gk_kit_render(&k, &c, blk, m);
        for (i = 0; i < m; i++) {
            float x = blk[i] * GK_SRC_SCALE;
            buf[n + i] = (int16_t)(x > 32767.0f ? 32767.0f : x < -32768.0f ? -32768.0f : x);
        }
        n += m;
    }
    if (n >= max && gk_kit_sounding(&k)) {   /* longer than the buffer: the last 10 ms faded */
        uint32_t f = GK_RATE / 100u;
        for (i = 0; i < f; i++)
            buf[n - f + i] = (int16_t)((float)buf[n - f + i] * (float)(f - i) / (float)f);
    }
    return n;
}

void gk_params_fresh(gk_params_t *p)
{
    gk_params_t d;
    int src = p->v[GKKP_SRC], i;
    gk_params_default(&d);
    gk_params_upgrade(&d, GK_PARAMS_V1);   /* no punch, group A, the sub and TOTAL wires */
    for (i = 0; i < GKKP_COUNT; i++)
        p->v[i] = d.v[i];
    p->v[GKKP_D1 + GKKD_TYPE] = GKKDT_OFF;
    p->v[GKKP_D2 + GKKD_TYPE] = GKKDT_OFF;
    p->v[GKKP_SWEEP] = 0;                  /* the 909's envelope wide open over the sample, no dive, no click */
    p->v[GKKP_CLICK] = 0;
    p->v[GKKP_HOLD] = INFO[GKKP_HOLD].max;
    p->v[GKKP_DECAY] = INFO[GKKP_DECAY].max;
    p->v[GKKP_SRC] = (int16_t)src;
}
