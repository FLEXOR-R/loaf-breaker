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
 *           effect's own. Where they start; then the player's, saved
 *           (in ui/pads.c fx_bar_of K3's four are read as one, its half, its quarter, its eighth: RATE, BARS, HALVES, FINE keep that order). A list of
 *           less than four: 0 for the last ones, no knob stops there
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
    X(OV_SPIN, "BACKSPIN", "SPN", 100, 0, 0, O2_LINE, KP_SPIN, 0) \
    X(OV_ECHO, "ECHO OUT", "ECH", 50, 0, FOUR(RATE, 0), O2_LINE, KP_ECHO, 0) \
    X(OV_FOLLOW, "FOLLOW", "FOL", 100, 2, FOUR(ONTO, 1), O2_KICK, 0, 0) \
    X(OV_SWAP, "SWAP", "SWP", 100, 0, FOUR(HALVES, 1), O2_BOTH, 0, 0) \
    X(OV_THROW, "DUB ALL", "DBA", 50, 0, FOUR(DUBS, 1), O2_LINE, KP_THROW, 0) \
    X(OV_MIRROR, "REV TAIL", "RVT", 100, 2, FOUR(HALVES, 1), O2_LINE, KP_MIRROR, 0) \
    X(OV_TCUT, "TAIL CUT", "TCT", 40, 2, FOUR(OVER, 0), O2_BOTH, 0, 0) \
    X(OV_CLIMB, "CLIMB", "CLM", 100, 2, FOUR(STEP, 1), O2_KICK, 0, 0) \
    X(OV_SDROP, "SUB DROP", "SBD", 100, 2, FOUR(WAY, 0), O2_KICK, 0, 0) \
    /* (the next ones here, a line each, \ at its end) */
/* K3's lists: its name, its four (0 to 3) */
#define OVL2_FOURS(Y) \
    Y(RATE, "1/4", "1/8", "1/16", "1/32") \
    Y(BARS, "1 BAR", "1/2 BAR", "1/4 BAR", "1/8") \
    Y(HALVES, "1/2 BAR", "1/4 BAR", "1/8", "1/16") \
    Y(FINE, "1/8", "1/16", "1/32", "1/64") \
    Y(OVER, "NOW", "1 BAR", "2 BARS", "4 BARS") \
    Y(STEP, "+1", "+2", "-1", "-2") \
    Y(WAY, "DOWN 1", "DOWN 2", "UP 1", "UP 2") \
    Y(TIMES, "X2", "X4", "FILL", "GALLOP") \
    Y(DUBS, "3/16", "1/8", "1/12", "1/16") \
    Y(ONTO, "KICKS", "+ CUT", 0, 0) \
    /* (the next ones here: one word, its four) */
#define OV2_F4(n, ...) F4_##n,
enum { F4_NONE, OVL2_FOURS(OV2_F4) F4_N };
/* by number: those that end by themselves whatever LATCH says (latched, a press plays them once); those still heard with AMOUNT at 0 */
#define OVL_ONCE (1u << OV_RUSH | 1u << OV_SPIN)
#define OVL_AT0 (1u << OV_RUSH | 1u << OV_RUP | 1u << OV_SCRATCH | 1u << OV_ECHO | 1u << OV_THROW | 1u << OV_MIRROR | 1u << OV_TCUT | 1u << OV_SDROP | 1u << OV_DOUBLE | 1u << OV_FOLLOW)
#define OVL_LEN (1u << OV_DOUBLE | 1u << OV_FOLLOW)   /* (their K1 is LENGTH: how much is left of each hit, all of it at 100) */
#define FOUR(list, start) (F4_##list << 2 | (start))
enum { O2_MIX, O2_BREAK, O2_KICK, O2_BOTH, O2_MEM, O2_LINE };
#endif
