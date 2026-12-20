/* SPDX-License-Identifier: GPL-3.0-only
 * Copyright (C) 2026 Presethead
 * Modified for LOAF BREAKER's CUSTOM GABBERKIX (19 Dec 2026): GABBERKIX's app/kick/kick.h (github.com/ejtb76/gabberkix, 1.1.0),
 * its names prefixed gk_ / GK so they live beside LOAF BREAKER's own kick; fastmath.h is fm1-base's (gk_fastmath.h) */
/* The kick engine: everything that makes the sound, with no platform in it. The same file runs in the FM-1's audio
 * interrupt, in fm1-base's host simulator, in the browser (the edit site renders a preset's WAV with it) and in
 * tools/gk_render (the offline render and its checks).
 *
 * Float throughout (the FM-1's FPU is single precision; every build uses -ffp-contract=off, so all of them compute
 * the same samples). 1.0 is full scale; inside the engine the signal may go far above it, only the master stops it.
 *
 * The midbody's source is the 909, or (RESAMPLE) a saved preset's whole kick, rendered once into a buffer and played as
 * a sample, so the chain goes over a finished kick again: resample it, add more, repeat.
 * The kick so far, two layers into group A:
 *   midbody: 909 -> EQ (4 peaks) -> DIST 1 -> EQ 2 (4 peaks) -> DIST 2 -> POST (2 peaks) --+
 *   punch:   a kick (this one, or a preset) -> GATE (its attack alone) -> P.EQ -> DRIVE ---+-> GROUP A: A.EQ -> CLIP
 *                                                                                              (PUSH) -> OUT
 *   GROUP A -+-> highpass -----------------------------------+
 *            +-> lowpass -> SUB (its envelope, drive, gain) --+-> TOTAL: T.EQ -> CLIP (PUSH) -> OUT
 * PERF's three peaks sit before TOTAL's EQ (a console's swept mids, there to play live); then ENV (an envelope over the
 * whole kick through four points, gliding from one to the next), then the master: a limiter. The crossover
 * (Linkwitz-Riley, fourth order) sums flat: the sub, made from the kick's own lows, falls exactly into the gap the
 * highpass leaves, and does not go through group A's clipper. Extreme boosts and cuts before a distortion choose what
 * it does; it makes overtones; the next EQ finds the sweet spots among them, and the next distortion presses them
 * together. An EQ alone changes little: EQs in a row are one EQ, so the distortions between them are what make the
 * variety. The 909 is a sine whose pitch falls from a sweep to the root, a click on top, a hold-and-decay envelope. Its
 * two voices (the kick that sounds and the one it cut off, fading) are summed, then the chain runs once on the sum.
 * Every filter is one state-variable filter (the trapezoidal SVF), whose coefficients also give the curves the screen
 * draws. The punch is the hard tick at the start of a finished kick: a second midbody (this kick's, or a preset's, with
 * its own chain) cut to its first few milliseconds, EQ'd and pushed loud; group A presses the two layers together in a
 * brickwall clipper, which does next to nothing at a low push and glues them into one kick at a high one.
 *
 * Use:
 *   gk_init()                          once, before anything else
 *   gk_params_default(p)               a new kick: the EQs flat, a classic gabber kick from the distortions
 *   gk_cook(p, c)                      parameters -> coefficients (main loop; a few exp2s and tans)
 *   gk_trigger(e, c, semis)            a kick at the root + semis (audio side); the old one fades out
 *   gk_render(e, c, out, n)            n mono samples, written (audio side); the chain follows c at once
 *   gk_kit_*                           the whole kick: the midbody, the punch and group A (the app's)
 *   gk_render_one(c, semis, out, max)  one whole kick from silence, offline; returns its length in samples
 *   gk_master(env, buf, n)             the master: a peak limiter at -0.3 dBFS (env: its state, 0 at the start)
 *   gk_curve(c, eq, hz)                an EQ's gain at hz, dB (GKKE_*: the screen)
 *   gk_band_db(c, eq, b, hz)           one of its bands'
 *   gk_dice_begin(j, k, p, seed, src) throw the dice: the 909's sweep, click and decay, extreme curves on both
 *   gk_dice_step(j, max)                 EQs, new distortions, the punch and the sub; POST and TOTAL back to a new
 *                                        kick's; DIST 2's OUT so the midbody drives group A as a new kick's does,
 *                                        TOTAL's OUT so the kick is as loud as a new one (never soft or silent).
 *                                        A slice at a time (main loop): step until it returns 1, j->q the kick
 */
#ifndef GK_H
#define GK_H
#include <stdint.h>

#define GK_RATE 44100
#define GK_ROOT_HZ 48.999429f          /* G1: the default root (TUNE 0) */

/* the EQs: each a parametric EQ of peaks (at 0 dB a band does nothing) */
enum { GKKE_EQ1, GKKE_EQ2, GKKE_POST, GKKE_PEQ, GKKE_AEQ, GKKE_TEQ, GKKE_N };   /* the midbody's three, the punch's, group A's, */
                                                                  /* TOTAL's */
#define GK_EQ1_BANDS 4
#define GK_EQ2_BANDS 4
#define GK_POST_BANDS 2
#define GK_PEQ_BANDS 4
#define GK_AEQ_BANDS 4
#define GK_TEQ_BANDS 4
/* a band's three parameters, from its first */
enum { GKKB_FREQ, GKKB_GAIN, GKKB_Q, GKKB_N };
/* a distortion's five, from its first */
enum { GKKD_TYPE, GKKD_DRIVE, GKKD_BIAS, GKKD_OUT, GKKD_MIX, GKKD_N };
/* its types */
enum { GKKDT_OFF, GKKDT_TANH, GKKDT_HARD, GKKDT_GABBER, GKKDT_N };
/* the punch's source: none, this kick, or preset 1..16 */
enum { GKKPS_OFF, GKKPS_SELF, GKKPS_P1, GKKPS_N = GKKPS_P1 + 16 };
/* group A's clipper */
enum { GKKCL_OFF, GKKCL_HARD, GKKCL_SOFT, GKKCL_N };

/* the parameters, as the player sets them (whole numbers, in the units shown); a preset is this array. Presets are
 * saved on the FM-1 (app.c), so from now on a parameter is only ever added at the end (before GKKP_COUNT), never moved
 * or taken out: a preset saved earlier then still means the same kick */
enum {
    GKKP_TUNE,                             /* root, semitones from G1 */
    GKKP_SWEEP,                            /* the pitch sweep's start above the root, 1/100 octave */
    GKKP_SWEEP_T,                          /* the sweep's time constant, ms */
    GKKP_HOLD,                             /* amplitude: held at full, ms */
    GKKP_DECAY,                            /* amplitude: then down to -60 dB in, ms */
    GKKP_CLICK,                            /* the click on the attack, % */
    GKKP_LEVEL,                            /* the layer's level, dB */
    GKKP_EQ1,                              /* EQ 1, band b's parameter j: GKKP_EQ1 + GKKB_N * b + j (FREQ Hz, GAIN dB, */
    GKKP_D1 = GKKP_EQ1 + GKKB_N * GK_EQ1_BANDS,   /* Q 1/100); DIST 1's parameter j: GKKP_D1 + j (TYPE GKKDT_*, DRIVE dB */
    GKKP_EQ2 = GKKP_D1 + GKKD_N,               /* in, BIAS % (an offset before the shaper: asymmetry), OUT dB, MIX % wet) */
    GKKP_D2 = GKKP_EQ2 + GKKB_N * GK_EQ2_BANDS,
    GKKP_POST = GKKP_D2 + GKKD_N,
    GKKP_P_SRC = GKKP_POST + GKKB_N * GK_POST_BANDS,   /* the punch (phase 3): its source, GKKPS_* */
    GKKP_P_TUNE,                           /* the source played this far from the kick, semitones */
    GKKP_P_HOLD,                           /* the gate: open, ms */
    GKKP_P_DECAY,                          /* then closed (to -60 dB) in, ms (1..200) */
    GKKP_P_DRIVE,                          /* a hard clip, dB in; 0: none */
    GKKP_P_LEVEL,                          /* the punch's level, dB (GAIN on the screen) */
    GKKP_PEQ,                              /* P.EQ band b: GKKP_PEQ + GKKB_N * b + j */
    GKKP_AEQ = GKKP_PEQ + GKKB_N * GK_PEQ_BANDS,   /* group A's EQ */
    GKKP_A_PUSH = GKKP_AEQ + GKKB_N * GK_AEQ_BANDS,   /* group A: into the clipper, dB */
    GKKP_A_CLIP,                           /* the clipper, GKKCL_* */
    GKKP_A_OUT,                            /* out of it, dB */
    GKKP_X_FREQ,                           /* the sub (phase 4): the crossover, Hz; its lowest value is OFF (no split) */
    GKKP_S_GAIN,                           /* the sub's level, dB */
    GKKP_S_HOLD,                           /* its own envelope over the kick's: open, ms */
    GKKP_S_DECAY,                          /* then down to -60 dB in, ms; its highest value is OPEN (no envelope) */
    GKKP_S_DRIVE,                          /* a soft saturation, dB in; 0: none */
    GKKP_TEQ,                              /* TOTAL's EQ */
    GKKP_T_PUSH = GKKP_TEQ + GKKB_N * GK_TEQ_BANDS,   /* TOTAL: into its clipper, dB */
    GKKP_T_CLIP,                           /* GKKCL_* */
    GKKP_T_OUT,                            /* out of it, dB */
    GKKP_NOISE,                            /* (phase 6) noise in the 909, following its level, %; 0: none */
    GKKP_PF_FREQ,                          /* PERF: three peaks before TOTAL; the first's frequency, Hz */
    GKKP_PF_AMOUNT,                        /* their HEIGHT, dB; 0: none */
    GKKP_PF_DRIVE,                         /* both distortions' drive, moved by dB */
    GKKP_PF_LENGTH,                        /* the 909's DECAY, moved by % */
    GKKP_E_LEVEL,                          /* ENV: the level of part j (attack, body, middle, tail): GKKP_E_LEVEL + j, dB */
    GKKP_E_TIME = GKKP_E_LEVEL + 4,          /* where part j + 1 starts: GKKP_E_TIME + j (j 0..2), ms */
    GKKP_E_END = GKKP_E_TIME + 3,
    GKKP_PF_FREQ2 = GKKP_E_END,              /* PERF's second and third peaks' frequencies, Hz */
    GKKP_PF_FREQ3,
    GKKP_PERF_END,
    GKKP_SRC = GKKP_PERF_END,                /* SRC: the midbody's source: 0 the 909, 1..16 preset 1..16's kick */
    GKKP_SRC_PITCH,                        /* the sample played up or down, semitones (a sampler: up is shorter) */
    GKKP_SRC_START,                        /* from this far in, ms (the resampled kick's old attack left out) */
    GKKP_SRC_LEVEL,                        /* its level, dB */
    GKKP_SRC_END,
    GKKP_COUNT = GKKP_SRC_END
};
#define GK_PARAMS_V1 (GKKP_POST + GKKB_N * GK_POST_BANDS)   /* the parameters of the first presets (no punch) */

typedef struct { int16_t v[GKKP_COUNT]; } gk_params_t;

typedef struct {
    const char *name;                    /* on the screen; unique (gk_render takes it) */
    int16_t min, max, def;
    uint8_t unit;                        /* GKKU_*: how gk_param_text writes it */
    uint8_t step;                        /* a detent: 0 = about 3 % of the value (times, Hz, Q), else this many units */
    const char *const *list;             /* GKKU_LIST: a name for each value from min */
} gk_param_info_t;
enum { GKKU_ST, GKKU_OCT, GKKU_MS, GKKU_PCT, GKKU_DB, GKKU_HZ, GKKU_Q, GKKU_LIST, GKKU_HZ_OFF, GKKU_MS_OPEN };
/* GKKU_HZ_OFF: Hz, its min shown OFF; GKKU_MS_OPEN: ms, its max shown OPEN */

const gk_param_info_t *gk_param_info(int i);
void gk_param_text(int i, int v, char *buf);   /* the value with its unit, up to 8 characters */
int gk_param_step(int i, int v, int detents);  /* v moved by detents, clamped */
void gk_params_default(gk_params_t *p);
void gk_params_upgrade(gk_params_t *p, int from);   /* a preset with only parameters 0 .. from - 1: the rest so
                                                         * it sounds as it did (no punch, no clipper) */
int gk_eq_bands(int eq);               /* GKKE_*: how many bands */
int gk_eq_param(int eq);               /* its first band's first parameter */

/* coefficients: what the render needs, cooked from the parameters */
typedef struct {                         /* one state-variable filter: out = m0 * in + m1 * band + m2 * low */
    float g, k;                          /* tan(pi f / rate), 1 / Q */
    float a1, a2, a3;                    /* the update's, from g and k */
    float m0, m1, m2;
    uint8_t on;                          /* 0: it passes the signal unchanged, and is skipped */
} gk_svf_t;

typedef struct {
    uint8_t type;                        /* GKKDT_* */
    uint8_t dc;                          /* the DC blocker after it (a bias, or GABBER's even harmonics) */
    float in, bias, zero, out, mix;      /* zero: the shaper at the bias (taken off) */
} gk_dist_t;

typedef struct {
    float inc0;                          /* the root's phase step (turns a sample) */
    float sweep_ratio;                   /* start frequency / root - 1 */
    float sweep_k;                       /* the sweep's decay per sample */
    uint32_t hold;                       /* samples */
    float decay_k;                       /* the amplitude's decay per sample after the hold */
    float click;                         /* the click's level */
    float level;                         /* linear */
    gk_svf_t eq1[GK_EQ1_BANDS], eq2[GK_EQ2_BANDS], post[GK_POST_BANDS];
    gk_dist_t d1, d2;
    /* the punch: its source's midbody (this kick's coefficients, or a preset's: the app sets it) */
    const void *p_src;                   /* a gk_coefs_t; gk_cook: this one */
    uint8_t p_on;
    int p_tune;
    uint32_t p_hold;                     /* samples */
    float p_decay_k;                     /* the gate's fall per sample */
    float p_drive, p_level;              /* p_drive 0: no clip */
    gk_svf_t peq[GK_PEQ_BANDS];
    /* group A */
    gk_svf_t aeq[GK_AEQ_BANDS];
    uint8_t a_clip;
    float a_push, a_out;
    /* the sub */
    uint8_t x_on;
    gk_svf_t x_lp, x_hp;               /* one second-order stage each; run twice: Linkwitz-Riley */
    float s_gain, s_drive;               /* s_drive 0: none */
    uint32_t s_hold;
    float s_decay_k;                     /* 1: open */
    /* TOTAL */
    gk_svf_t teq[GK_TEQ_BANDS];
    uint8_t t_clip;
    float t_push, t_out;
    /* phase 6 */
    float noise;                         /* the 909's noise, linear; 0: none */
    gk_svf_t perf[3];                  /* PERF's peaks */
    uint8_t e_on;                        /* ENV: not all at 0 dB */
    float e_db[4];                       /* its four points' levels, dB */
    uint32_t e_at[3];                    /* where points 1..3 are, samples (point 0 at the start) */
    /* RESAMPLE: the midbody's source a sample (gk_set_source), or none: the 909 */
    const int16_t *smp;
    uint32_t smp_len, smp_start;         /* samples */
    float smp_ratio, smp_level;          /* its speed at the root (PITCH, TUNE); its level, with the int16 scale */
} gk_coefs_t;

void gk_init(void);
void gk_cook(const gk_params_t *p, gk_coefs_t *c);

typedef struct {
    uint8_t on;
    float inc0, inc_sweep;               /* phase step: inc0 + inc_sweep * sweep */
    float phase, sweep, amp, click_env;
    uint32_t hold;
    float decay_k, sweep_k, click, level, body_noise;
    uint32_t noise, noise2;
    const int16_t *smp;                  /* RESAMPLE: the sample it plays, or 0: the sine */
    uint32_t smp_len;
    float pos, smp_level;                /* where, in samples */
    float fade;                          /* 1, or falling to 0 when a new kick took over */
} gk_voice_t;

typedef struct {                         /* the chain's state: it rings on after the voices stop */
    float eq1[GK_EQ1_BANDS][2], eq2[GK_EQ2_BANDS][2], post[GK_POST_BANDS][2];
    float dc[2][2];                      /* the DC blockers after the distortions: x1, y1 */
    uint32_t quiet;                      /* samples the chain's output has been silent */
} gk_chain_t;

/* where the output is taken (the screen's pictures): all of it; the midbody after a distortion, or whole; the punch */
enum { GKKT_ALL, GKKT_D1, GKKT_D2, GKKT_MID, GKKT_PUNCH, GKKT_A, GKKT_SUB };   /* GKKT_A: group A's output; GKKT_SUB: the sub */

typedef struct {
    gk_voice_t v[2];                   /* the kick that sounds, and the one before it while it fades */
    uint8_t cur;
    uint8_t tap;                         /* GKKT_*: GKKT_ALL after gk_engine_reset */
    gk_chain_t ch;
} gk_engine_t;

/* the whole kick: the midbody and the punch, each an engine, and group A */
typedef struct {
    gk_engine_t mid, punch;
    float gate;                          /* the punch's gate: 1 open, falling; 0 shut (the punch engine stopped) */
    uint32_t gate_hold;
    float peq[GK_PEQ_BANDS][2], aeq[GK_AEQ_BANDS][2];
    float xlp[2][2], xhp[2][2], teq[GK_TEQ_BANDS][2];   /* the crossover's two stages a side, TOTAL's EQ */
    float s_env;                         /* the sub's envelope */
    uint32_t s_hold;
    float perf[3][2];                    /* PERF's peaks */
    uint32_t t;                          /* samples since the kick (ENV) */
    uint32_t p_quiet, quiet;             /* samples P.EQ's and group A's output has been silent */
    uint8_t tap;                         /* GKKT_* */
    float pbuf[256];                     /* the punch's block */
} gk_kit_t;

void gk_kit_reset(gk_kit_t *k);
void gk_kit_trigger(gk_kit_t *k, const gk_coefs_t *c, int semis);
void gk_kit_render(gk_kit_t *k, const gk_coefs_t *c, float *out, uint32_t n);
int gk_kit_sounding(const gk_kit_t *k);

void gk_engine_reset(gk_engine_t *e);
void gk_trigger(gk_engine_t *e, const gk_coefs_t *c, int semis);
void gk_render(gk_engine_t *e, const gk_coefs_t *c, float *out, uint32_t n);
uint32_t gk_render_one(const gk_coefs_t *c, int semis, float *out, uint32_t max);
int gk_sounding(const gk_engine_t *e);
void gk_master(float *env, float *buf, uint32_t n);
void gk_chain(gk_engine_t *e, const gk_coefs_t *c, float *buf, uint32_t n);   /* the chain alone, in place
                                                                                       (the tests' sines) */
float gk_curve(const gk_coefs_t *c, int eq, float hz);
float gk_band_db(const gk_coefs_t *c, int eq, int band, float hz);
float gk_xover_db(const gk_coefs_t *c, int low, float hz);   /* the crossover's lowpass (with the sub's gain) or
                                                                   * highpass at hz, dB */
float gk_perf_db(const gk_coefs_t *c, float hz);   /* PERF's three peaks at hz, dB (the screen) */
float gk_env_db(const gk_coefs_t *c, uint32_t t);  /* ENV at t samples from the kick, dB (the screen) */
/* RESAMPLE: the sample a kick with SRC != 0 plays (main loop; 0: none, the 909 then). One sample for all: one level of
 * resampling. A kick is at most GK_SRC_MAX samples, GK_SRC_SCALE full scale in an int16 */
#define GK_SRC_MAX GK_RATE
#define GK_SRC_SCALE 8192.0f                   /* +-4 full scale: the kick before the limiter may go over 1 */
void gk_set_source(const int16_t *buf, uint32_t len);
uint32_t gk_resample(const gk_params_t *p, int16_t *buf, uint32_t max);   /* a kick (its own source the 909: one
                                                                             * level) into buf; its length */
void gk_params_fresh(gk_params_t *p);   /* the chain blank over a resampled source: the EQs flat, no distortion, no
                                             * punch, the groups and the sub wires, the 909 a straight window on the
                                             * sample: it sounds as the preset did */
/* the dice, a slice at a time (20 Dec 2026, the CUSTOM GABBERKIX, FLEXOR: "le générateur aléatoire de kick ne
 * fonctionne pas très bien"): GABBERKIX's gk_randomize rendered a beat of the whole kick up to four times a throw to
 * set DIST 2's OUT (4.1 beats a dice on average, up to 16: seconds of the FM-1's main loop, the watchdog), and the
 * kick's level hardly followed it, the clippers after it holding it. Now one beat of the midbody alone sets DIST 2's
 * OUT (the midbody after DIST 2 is linear in it), one beat of the whole kick TOTAL's OUT (after the last clipper:
 * linear too), each rendered max samples a step */
typedef struct {
    gk_params_t q;                       /* the throw; the new kick once gk_dice_step returned 1 */
    gk_coefs_t c;
    gk_kit_t *k;                         /* a kit to hear it (the caller's, not used by anything else meanwhile) */
    float blk[64];
    const void *src;                     /* the punch's source a preset's coefficients (gk_coefs_t), or 0 */
    float sum, env;
    uint32_t n, seed;
    uint8_t stage, tries;
} gk_dice_t;
void gk_dice_begin(gk_dice_t *j, gk_kit_t *k, const gk_params_t *p, uint32_t seed, const void *src);
int gk_dice_step(gk_dice_t *j, uint32_t max);   /* max samples rendered at most; 1: done, j->q the new kick */

#endif
