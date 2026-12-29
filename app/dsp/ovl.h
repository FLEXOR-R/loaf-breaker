/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH's overlay effects (ARP, PRD B-52): sixteen effects over the whole mix, one a white key, on while held (or
 * latched). Each fades in and out over ~5 ms, any can sound together; the order is fixed (tone, then dirt, then
 * filters, then movement, then level). Platform-free: the main loop sets which are on and their amounts (ovl_set,
 * words read each block); the render runs ovl_process on the stereo mix after the FX chain. */
#ifndef OVL_H
#define OVL_H
#include <stdint.h>
#include "../lb_custom.h"
#if LB_FX2
#include "ovl2.h"                        /* (the second sixteen's list: numbers 16 to 31) */
#else
#define OVL2_LIST(X)
#endif

#define OV2_ID(id, ...) id,
enum {
    OV_DIVE, OV_RISE, OV_RADIO, OV_CRUSH, OV_LOFI, OV_DIST, OV_RING, OV_CHOP,
    OV_GATE, OV_DUCK, OV_PAN, OV_BOOM, OV_JET, OV_OCT, OV_SMASH, OV_LCUT, OVL2_LIST(OV2_ID) OVL_N
    /* (LOAF BREAKER 0.9.55, FLEXOR: WAH, WOBBLE and REESE gone. 26 Dec 2026, FLEXOR: the last three were the kick's X2, X4, TRI, black keys still:
     * OCTAVE, lower at the same speed; SMASH, all of it as loud; LOW CUT, the lows out at once) */
};
#define OVL_ALL (0xFFFFFFFFu >> (32 - OVL_N))   /* (a bit each) */
#if LB_FX2
_Static_assert(OVL_N <= 32, "dsp/ovl2.h: sixteen lines at most");
#endif
#define OV2_HERE(id, name, lab, amt, takes, k3, made, ...) | (uint32_t)((made) == O2_MIX || (made) == O2_MEM) << id
#define OVL_HERE (0xFFFFu OVL2_LIST(OV2_HERE))  /* (those ovl_process makes: not those of brk.c and kick.c) */
#define OV2_KEEPS(id, name, lab, amt, takes, k3, made, ...) | (uint32_t)((made) == O2_MEM) << id
#define OVL_KEEP (0u OVL2_LIST(OV2_KEEPS))      /* (those with the memory, one at a time) */
#define OV2_LINES(id, name, lab, amt, takes, k3, made, ...) | (uint32_t)((made) == O2_LINE) << id
#define OVL_ECHO (0u OVL2_LIST(OV2_LINES))      /* (keep.c's, on the echo's line, one at a time) */
extern const char *const OVL_NAME[OVL_N];
#define OVL_RATE_NAME BRK_ROLL_DIV_NAME       /* 1/4 1/8 1/16 1/32: brk.h's first four */
extern const char *const OVL_SWEEP_NAME[4];  /* 1/4 BAR .. 2 BARS */

#define OVL_LINE 212u                    /* JET's delay line: samples a side (0.9.58: 1024 until WOBBLE went; JET reads 209 back at most:
                                          * 256 until 2 Dec 2026, 176 B of RAM for the kick's POST stages) */

void ovl_init(int16_t *line);            /* the line: 2 * OVL_LINE (the pool); everything off */
/* main loop: on (bit OV_*), each one's amount (0..100), the rate of the ones on the beat (0..3: 1/4 .. 1/32: CHOP;
 * GATE twice as fast, WAH half, PAN a quarter), the sweeps' length (0..3: 1/4 bar .. 2 bars: DIVE, RISE) */
void ovl_set(uint32_t on, const uint8_t *amount, uint32_t rate, uint32_t sweep);
void ovl_also(uint32_t on, uint32_t n);  /* (29 Dec 2026: held by a build's EFFECT too, for n 16ths: the sweeps that long; the render's) */
/* the render: l and r in place. beat: where the block starts, in beats (playing: the engine's; stopped: a clock of
 * its own); spb: samples a beat */
void ovl_process(float *l, float *r, uint32_t n, float beat, float spb, uint32_t mask);
/* (LOAF BREAKER 0.9.50: mask, the effects (bit OV_*) this pass runs: each effect in one pass a block (the break's, the
 * kick's, the whole mix's: each its own THRU); OVL_ALL, one pass on the whole mix as before) */
uint32_t ovl_sounding(void);             /* bit OV_*: sounding now (fading out too) */
#if LB_VIS
uint32_t ovl_since(uint32_t k);          /* effect k (0-15): the samples since it came on (the sweeps' place, for its picture) */
#endif
#if LB_FX2
/* an effect of the list made in brk.c, kick.c, app.c (its MADE): ovl_live(OV_X, LV_BREAK), ovl_live(OV_X, LV_KICK): 0 when it is off or takes the other
 * alone, else 1 + its AMOUNT, 0..100; ovl_k3(OV_X): its K3, a place 0..15 (ovl2.h). Words read, no call: from any code */
enum { LV_ANY, LV_BREAK, LV_KICK };
extern volatile float ovl_cut;           /* TAIL CUT: how much is left of a tail, 1 all (app.c fx2_hits.h) */
extern volatile uint32_t ovl_on[3];
extern volatile uint8_t ovl_am[OVL_N], ovl_k[OVL_N - 16];
static inline uint32_t ovl_live(uint32_t e, uint32_t who) { return ovl_on[who] >> e & 1u ? 1u + ovl_am[e] : 0u; }
static inline uint32_t ovl_k3(uint32_t e) { return ovl_k[e - 16u]; }
/* DOUBLE (brk.c dt_16th, fx2_hits.h dbl_hits), by its K3: X2, X4: twice, four times as fast, from the pattern's start; FILL: each bar's beats as they are, as they
 * are, its first half in one, all of it in one; PAIRS: every hit twice, a 16th apart. How many steps the pattern's 16th q has, and the 16th they begin from */
uint32_t dbl_n(uint32_t q);
uint32_t dbl_at(uint32_t q);
void ovl_set2(uint32_t brk, uint32_t kick, const uint8_t *k3);   /* (before ovl_set) those on that take the BREAK, the KICK; the second sixteen's K3 */
#endif

#endif
