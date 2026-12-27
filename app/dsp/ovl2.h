/* SPDX-License-Identifier: MPL-2.0 */
/* ARP's second sixteen (26 Dec 2026, LB_FX2: the CUSTOM BLACK's alone): THE LIST, a line an effect, in the order of EFFECTS 2's white keys.
 * Its number, 16 to 31, is its line's: it is saved (a black key's effect, its AMOUNT, its TAKES, its K3): once an FM-1 has had it, a line never moves;
 * an effect taken out leaves its place, X(OV_FREE20, 0, "", 0, 0, 0, 0, 0, 0): its white key does nothing, no wheel stops on it. Never the first line:
 * 16 is the one in hand when the page is first opened.
 *
 * X(number, NAME, LABEL, AMOUNT, TAKES, K3, MADE, PLACE, RUN)
 *   NAME    the tile's, the header's, the cards': 51 px in FONT_XS at most, about 8 letters (tools/words_check.py reads this list)
 *   LABEL   on a black key: three letters, none another key's (ui/common.c BKF_NAME, ui/words.c TK_LAB, ui/ovl.c bk_nm: tools/words_check.py)
 *   AMOUNT  K1, 0 to 100, even (a detent is 2), LENGTH for those of OVL_LEN; TAKES K2, 0 ALL 1 BREAK 2 KICK; K3 0 none, or FOUR(RATE, 2): a list below and which of its four, the
 *           effect's own. Where they start; then the player's, saved. All the places its knob has: OVL2_PLACES
 *   MADE    O2_MIX in ovl.c, over what plays; O2_MEM too, with the memory: one of these at a time. O2_BREAK in brk.c, as the break is read;
 *           O2_KICK in kick.c or app.c, as the kick is made: TAKES is that one, always; O2_BOTH in both. These three ask ovl_live(OV_X, ..), ovl_k3(OV_X).
 *           O2_LINE by keep.c, on the echo's line: one of these at a time, the one pressed last (ui/ovl2.c o2_line); PLACE: which, KP_*
 *   PLACE   (ovl.c's) its place among those that sound together, by ovl.c OV_RANK: 1 before them all (what takes the sound and plays it back),
 *           62 to 69 after DIST, 200 after them all
 *   RUN     (ovl.c's) its function, ov_x(o): ovl.c ov2_t. The two 0 when it is made elsewhere */
#ifndef OVL2_H
#define OVL2_H
/* (TRICK, the seventeenth, is no line here: a black key's own function, app.c BKF_TRK, ui/tricks.c. A line added: its picture, held, is a line of
 * ui/pads.c fx_bar_of too. 27 Dec 2026: FOLLOW has MUTE ALL's number, 25, and DOUBLE is another effect under its own: a save's key plays them) */
#include "keep.h"                        /* (KP_*: what each of the echo's line does) */
#define OVL2_LIST(X) \
    X(OV_REPEAT, "REPEAT", "RPT", 100, 0, FOUR(RATE, 1), O2_LINE, KP_REPEAT, 0) \
    X(OV_RUSH, "RUSH", "RUS", 50, 0, FOUR(BARS, 0), O2_LINE, KP_RUSH, 0) \
    X(OV_RUP, "ROLL UP", "RLU", 50, 0, FOUR(RATE, 2), O2_LINE, KP_RUP, 0) \
    X(OV_DOUBLE, "DOUBLE", "DBL", 100, 0, FOUR(TIMES, 0), O2_BOTH, 0, 0) \
    X(OV_HALF, "HALF ALL", "HAL", 100, 0, FOUR(HALVES, 0), O2_LINE, KP_HALF, 0) \
    X(OV_STRETCH, "STRETCH", "STR", 100, 0, FOUR(FINE, 2), O2_LINE, KP_STRETCH, 0) \
    X(OV_SCRATCH, "SCRATCH", "SKR", 50, 0, FOUR(RATE, 0), O2_LINE, KP_SCRATCH, 0) \
    X(OV_SPIN, "BACKSPIN", "SPN", 100, 0, FOUR(TIME, 0), O2_LINE, KP_SPIN, 0) \
    X(OV_ECHO, "ECHO OUT", "ECH", 50, 0, FOUR(RATE, 0), O2_LINE, KP_ECHO, 0) \
    X(OV_FOLLOW, "FOLLOW", "FOL", 100, 2, FOUR(ONTO, 1), O2_KICK, 0, 0) \
    X(OV_SWAP, "SWAP", "SWP", 100, 0, FOUR(HALVES, 1), O2_BOTH, 0, 0) \
    X(OV_THROW, "DUB ALL", "DBA", 50, 0, FOUR(DUBS, 1), O2_LINE, KP_THROW, 0) \
    X(OV_MIRROR, "REV TAIL", "RVT", 100, 2, FOUR(HALVES, 1), O2_LINE, KP_MIRROR, 0) \
    X(OV_TCUT, "TAIL CUT", "TCT", 40, 2, FOUR(OVER, 0), O2_BOTH, 0, 0) \
    X(OV_CLIMB, "CLIMB", "CLM", 100, 2, FOUR(STEP, 1), O2_KICK, 0, 0) \
    X(OV_SDROP, "SUB DROP", "SBD", 100, 2, FOUR(WAY, 0), O2_KICK, 0, 0) \
    /* (the next ones here, a line each, \ at its end) */
/* K3 (27 Dec 2026, FLEXOR: "plus de réglages de temps ... que certains aillent plus loin, plus loin dans les deux sens, quand c'est pertinent"): its lists.
 * Its name, where its words begin in OVL2_WORDS (0 the times: a place is then one of keep.h's KP_*), its four first places, as VERSION 27 saved them (0 to 3):
 * these never change. A place, 0 to 15, is what the engine is given (ovl_k3) and what is saved (ui/ovl2.c): it never moves */
#define OVL2_FOURS(Y) \
    Y(RATE, 0, KP_1_4, KP_1_8, KP_1_16, KP_1_32) \
    Y(BARS, 0, KP_1_1, KP_1_2, KP_1_4, KP_1_8) \
    Y(HALVES, 0, KP_1_2, KP_1_4, KP_1_8, KP_1_16) \
    Y(FINE, 0, KP_1_8, KP_1_16, KP_1_32, KP_1_64) \
    Y(OVER, 0, KP_NOW, KP_1_1, KP_2B, KP_4B) \
    Y(DUBS, 0, KP_3_16, KP_1_8, KP_1_12, KP_1_16) \
    Y(TIME, 0, KP_1_2, KP_1_2, KP_1_2, KP_1_2) \
    Y(STEP, 16, 0, 1, 2, 3) \
    Y(WAY, 20, 2, 1, 5, 6) \
    Y(TIMES, 28, 0, 1, 2, 3) \
    Y(ONTO, 32, 0, 1, 1, 1) \
    /* (the next ones here: one word, its words' first, its four) */
#define OVL2_WORDS "8 BARS", "4 BARS", "2 BARS", "1 BAR", "1/2 BAR", "1/4", "3/16", "1/8", "1/12", "1/16", "1/24", "1/32", "1/48", "1/64", "1/96", "NOW", \
    "+1", "+2", "-1", "-2", "DOWN 4", "DOWN 2", "DOWN 1", "DOWN 1/2", "UP 1/2", "UP 1", "UP 2", "UP 4", "X2", "X4", "FILL", "PAIRS", "KICKS", "+ CUT"
/* the places each one's knob stops on, a bit each, left to right (OVER from its other end: NOW first). The longest are what the line holds (dsp/keep.c: 0.55 s) */
#define PL(x) (1u << KP_##x)
#define PL_FAST (PL(1_4) | PL(3_16) | PL(1_8) | PL(1_12) | PL(1_16) | PL(1_24) | PL(1_32))
#define PL_CUTS (PL(1_2) | PL(1_4) | PL(1_8) | PL(1_12) | PL(1_16) | PL(1_32))
#define OVL2_PLACES(Z) \
    Z(OV_REPEAT, PL_FAST | PL(1_64) | PL(1_96)) \
    Z(OV_RUSH, PL(4B) | PL(2B) | PL(1_1) | PL(1_2) | PL(1_4) | PL(1_8)) \
    Z(OV_RUP, PL_FAST | PL(1_64)) \
    Z(OV_DOUBLE, 15u) \
    Z(OV_HALF, PL_CUTS) \
    Z(OV_STRETCH, PL(1_8) | PL(1_12) | PL(1_16) | PL(1_24) | PL(1_32) | PL(1_64) | PL(1_96)) \
    Z(OV_SCRATCH, PL(1_1) | PL_CUTS) \
    Z(OV_SPIN, PL(1_1) | PL(1_2) | PL(1_4)) \
    Z(OV_ECHO, PL_FAST) \
    Z(OV_FOLLOW, 3u) \
    Z(OV_SWAP, PL(2B) | PL(1_1) | PL_CUTS) \
    Z(OV_THROW, PL_FAST) \
    Z(OV_MIRROR, PL_CUTS) \
    Z(OV_TCUT, PL(8B) | PL(4B) | PL(2B) | PL(1_1) | PL(1_2) | PL(NOW)) \
    Z(OV_CLIMB, 15u) \
    Z(OV_SDROP, 255u) \
    /* (a line added above: its line here) */
#define OV2_F4(n, ...) F4_##n,
enum { F4_NONE, OVL2_FOURS(OV2_F4) F4_N };
/* by number: those that end by themselves whatever LATCH says (latched, a press plays them once); those still heard with AMOUNT at 0 */
#define OVL_ONCE (1u << OV_RUSH | 1u << OV_SPIN)
#define OVL_AT0 (1u << OV_RUSH | 1u << OV_RUP | 1u << OV_SCRATCH | 1u << OV_ECHO | 1u << OV_THROW | 1u << OV_MIRROR | 1u << OV_TCUT | 1u << OV_SDROP | 1u << OV_DOUBLE | 1u << OV_FOLLOW)
#define OVL_LEN (1u << OV_DOUBLE | 1u << OV_FOLLOW)   /* (their K1 is LENGTH: how much is left of each hit, all of it at 100) */
#define FOUR(list, start) (F4_##list << 2 | (start))
enum { O2_MIX, O2_BREAK, O2_KICK, O2_BOTH, O2_MEM, O2_LINE };
#endif
