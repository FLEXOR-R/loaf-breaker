/* SPDX-License-Identifier: MPL-2.0 */
/* A LITTLE OF WHAT PLAYS KEPT (LB_FX2, 26 Dec 2026): one line of memory, the echo's, hears what goes by while the echo sleeps; a key held plays
 * it another way: the same piece again, faster and faster, forwards then backwards, half as fast, going on once the rest is cut ... One at a
 * time, the newest wins. Everything is anchored on the pattern's own grid: the finger says when it is heard, never where its pieces begin (a press
 * up to 40 ms early or late gives the same sound), and let go, the pattern is back where it has got to, on a 16th */
#ifndef KEEP_H
#define KEEP_H
#include <stdint.h>
enum { KP_OFF, KP_REPEAT, KP_RUSH, KP_MIRROR, KP_HALF, KP_REVERSE, KP_ECHO, KP_FALL, KP_STRETCH, KP_SPIN = 10, KP_SCRATCH, KP_THROW, KP_HOLD,
       KP_RUP, KP_N };                   /* (AMOUNT: RUSH the lows taken away on the way, MIRROR the hole in its middle, ECHO and THROW how long they last,
                                          * FALL how low, SCRATCH how far; the others how much of it) */
/* the times, longest first; KP_48 how long each is, in 48ths of a beat. Saved (ui/ovl2.c): a place never moves */
enum { KP_8B, KP_4B, KP_2B, KP_1_1, KP_1_2, KP_1_4, KP_3_16, KP_1_8, KP_1_12, KP_1_16, KP_1_24, KP_1_32, KP_1_48, KP_1_64, KP_1_96, KP_NOW, KP_DIVS, KP_STAY = 128 };
extern const uint16_t KP_48[KP_DIVS];
/* the line lent (n samples), or taken back (0): it hears from there on */
void keep_buffer(int16_t *p, uint32_t n);
/* the main loop: the key held (kind, amount 0..100, KP_1_*), 0 let go; another press: another count. The time or the amount turned under the finger, or
 * another key of the same kind over it: taken at the next piece, with what is kept (an amount that is only how much of it: at once). Over a REPEAT, RUSH, MIRROR, HALF, REVERSE and ECHO play its loop
 * that way, at once; the others begin again from what comes in */
void keep_key(uint32_t kind, uint32_t amt, uint32_t div, uint32_t count);   /* div | KP_STAY: latched, it does not land on the 1 */
void keep_takes(uint32_t t);             /* 0 the whole mix, 1 the kick, 2 the break, 3 the break and the drums: heard from there on */
uint32_t keep_block(void);               /* the render, first thing in a block: what it takes */
/* the render, l and r in place (one side: the same twice): at[] where the pattern's 16ths begin in this block, idx[] their places (0 the pattern's first); spb samples a beat;
 * busy: 1 the line is another's in this block (it neither hears nor begins, its clock goes on) | 2 the transport is stopped (all but ECHO ends) */
void keep_run(float *l, float *r, uint32_t n, const uint16_t *at, const uint8_t *idx, uint32_t ne, float spb, uint32_t busy);
uint32_t keep_over(void);                /* (the main loop) the key held has ended by itself, on its 1: heard no more till it is pressed again */
float keep_share(void);                  /* how much of it is heard now, 0 .. 1 */
uint32_t keep_on(void);                  /* (it plays, or is about to: the line is its) */
#endif
