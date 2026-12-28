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
/* LOAF BREAKER (17 Dec 2026; the coded ones' code of 26 Dec 2026): a break's reader. Its samples are read in order, n at a time, from
 * *p on; the reader keeps where it is. Two kinds of data give the same nibbles, so the same samples, bit for bit:
 * plain: IMA ADPCM, two samples a byte (the player's breaks, any bank but the image's);
 * coded: the bank built into the image (tools/prep_breaks.py writes it and tells how). Each nibble's odds follow from a guess of
 * the next move: the last two moves, the level, and three moves of a place of the same bar that sounds alike, each with a weight that
 * learns as it goes. The nibbles are then written by a range coder (asymmetric numeral systems, 16 bits at a time). tab: the bank's odds */
typedef struct {
    const uint8_t *p;                    /* plain: the byte holding the next sample; coded: the next word, 16 bits */
    uint32_t x;                          /* plain: 0 its low nibble, 1 its high one; coded: the coder's number, never under 65536 */
    int16_t w[6];                        /* (coded, as all but s[0] and index:) the weights: the two moves', the level's, the place's three */
    int16_t s[3];                        /* the last samples, the latest first */
    int16_t err;                         /* how wide of the mark the last guesses were */
    uint16_t lag, left;                  /* the run: its place, that many samples back (0 none: a bar's first), and its samples to come */
    int8_t q[2];                         /* the last two moves, in eighths of their steps */
    uint8_t index;                       /* 0..88 */
} adpcm_reader_t;                        /* 36 bytes */
/* dst 0 (plain only): decoded and let go. A coded one reads back what it wrote: dst goes on from the last call's, its bar's samples there */
void adpcm_read(adpcm_reader_t *r, const uint8_t *tab, int16_t *dst, uint32_t n);
