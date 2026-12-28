/* SPDX-License-Identifier: MPL-2.0 */
/* IMA ADPCM (4 bits a sample): how the break bank keeps breaks in flash (PRD 8.2, 8.3). Low nibble first.
 * tools/prep_breaks.py has the matching encoder. */
#pragma once
#include <stdint.h>
#include "../lb_custom.h"

typedef struct {
    int16_t pred;
    uint8_t index;                       /* 0..88 */
    uint8_t rsv;
} adpcm_state_t;

/* decodes n samples from src (n / 2 bytes, rounded up) into dst, carrying the state */
void adpcm_decode(adpcm_state_t *st, const uint8_t *src, int16_t *dst, uint32_t n);
/* LOAF BREAKER (0.9.45): sample i of src decoded, the state carried (i rising one at a time from 0, the state {0, 0}):
 * the imported drum samples, read from flash as they play */
int16_t adpcm_at(adpcm_state_t *st, const uint8_t *src, uint32_t i);
#if LB_BHIT
void adpcm_put(adpcm_state_t *st, uint8_t *dst, uint32_t i, int32_t x);   /* (sample i coded, the state carried: adpcm_at reads it back) */
#endif
/* LOAF BREAKER (17 Dec 2026; the coded ones' code of 27 Dec 2026): a break's reader. Its samples are read in order, n at a time, from
 * *p on, and written at d on; the reader keeps where it is. Two kinds of data give the same nibbles, so the same samples, bit for bit:
 * plain: IMA ADPCM, two samples a byte (the player's breaks, any bank but the image's);
 * coded: the bank built into the image (tools/prep_breaks.py writes it and tells how). Each nibble's odds follow from a guess of
 * the next move: the last two moves, the level, and four moves of an earlier place that sounds alike, each with a weight that
 * learns as it goes, and from how wide of the mark the last guesses were. The nibbles are then written by a range coder (asymmetric
 * numeral systems, 16 bits at a time).
 * lo, hi: the samples' room. Past hi the writing goes on at lo: a break's second bar, read alone in half the memory, has the first one's
 * samples before it as long as it may look back at them (ADPCM_FAR), whatever the room holds in the end. */
#define ADPCM_FAR 53000u                 /* (the farthest place, samples back: tools/prep_breaks.py FAR; the room at least 8 more) */
typedef struct {
    const uint8_t *p;                    /* plain: the byte holding the next sample; coded: the next word, 16 bits */
    uint32_t x;                          /* plain: 0 its low nibble, 1 its high one; coded: the coder's number, never under 65536 */
    int16_t *d, *lo, *hi;                /* where the next sample goes; the room */
    int32_t s[3];                        /* the last sample; (coded, as all below but index:) the last two moves */
    int32_t w[7];                        /* the weights: the two moves', the level's, the place's four */
    int32_t e1, e2;                      /* how wide of the mark the last guesses were: 32 times their mean, 4 times a shorter one */
    uint16_t lag, left;                  /* the run: its place, that many samples back (0 none: a break's first), and its samples to come */
    int8_t q[2];                         /* the last two moves, in eighths of their steps */
    uint8_t index;                       /* 0..88 */
} adpcm_reader_t;                        /* 76 bytes; all 0 but p, x, d, lo, hi at a break's start */
extern const uint16_t ADPCM_CURVE[129];  /* (adpcm.c; tests/engine writes with it) */
void adpcm_read(adpcm_reader_t *r, uint32_t n);
