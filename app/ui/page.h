/* SPDX-License-Identifier: MPL-2.0 */
/* page.h (24 Dec 2026): THE DOORS. The screen shows a line of ROW[] (ui/page.c: its button, its tab, its heights) and one part of it. The
 * line's DOOR is the table of functions below, written in the file of whoever owns the page; ui/page.c alone asks it, for the knobs, the
 * cards, the tabs, the keys, the lights, the picture, the Studio: no other file answers for a page by its name (tests/doors_grep.sh). SELECT,
 * PRESETS, ALGORITHM, the sixteen, SEL's four are the door's too, by the lines below.
 * A DOOR OWES name, draw, value, turn, and norm where a card has a fader. What it leaves out is on the member's line, below. p is the part as
 *   the door counts its own (KICK 0..29 over its seven lines, FX its four slots), k the knob 0..3, d one detent, +1 or -1. `turn` writes and
 *   no more: page_turn draws again, and has EDIT's sound heard (LY_HEAR). A KNOB TURNS, whatever else is off or at 0 (FLEXOR, 25 Dec 2026):
 *   `wait` says why nothing of it is heard through nh() (common.c), and the header repeats it while it turns, NOT HEARD: DISTO IS OFF; a turn
 *   never switches anything on or off by itself. A text returned without nh() is a refusal, the card grey, `turn` not called: only where
 *   nothing can move, another setting or the mode deciding in its place (808 SETS IT), or nothing there to hold the value; refusals are
 *   asked before hints. A text returned or said is a constant's or static: it is read again later.
 *   A part whose `here` goes to 0 stays while it is shown, whatever is pressed: it leaves the row with the hand (SELECT, ALGORITHM, a page's button).
 * IT MAY CALL whatever owns the settings (kick_knob_turn, drop_go, seq_rotate ..), changed() once what it wrote is saved, app_say, head_say,
 *   foot_say, nh, wheel_step, the tables of ui/words.c, pg_part(). NEVER page_turn, pg_go nor another door: that is a recursion, and the FM-1's
 *   build stops on it; nor hand a function with a door's types to another as a parameter: it is taken for one (tools/stack_loops.py).
 * The Studio asks name, value, norm and turn of any part, on the screen or not, by its old number, without `in`: a function that moves
 *   changes its line in ui/studio.c's EDX_DOOR[], and the lines of tests/edxall.lst that say what it answers.
 * AN EXAMPLE, whole: ui/brkpage.c, EDIT's BREAK. The least there is:
 *     static const char *xx_name(uint32_t p, uint32_t k) { (void)p; return XX_KNOB[k]; }
 *     static const page_t XX_DOOR = {.say = XX_SAY, .name = xx_name, .value = xx_value, .turn = xx_turn};
 * TO TRY IT, in a scenario: `pg LINE [PART]` shows a line whatever its door, `trial 1` fills every door with a stand-in (scenario doors).
 *   A file's own commands and probes: one function each, in CMD[] and PROBE[] (ui/host.c), never in the older table. */

/* the lines of ROW[], in the buttons' order: 42 tabs and MOTION's */
#if LB_MYK
enum { R_PF, R_KK, R_MY, R_ST,
#elif LB_TRICKS && !LB_FX2
enum { R_PF, R_KK, R_TS, R_ST,
#else
enum { R_PF, R_KK, R_ST,
#endif
       R_PL, R_CH,                                               /* HOME: PERFORM KICKS (the BLACK: MY KEYS) SPLIT BRK SEQ CHAOS */
       R_KP, R_KFX = R_KP + 6, R_SN, R_HH, R_CP, R_BP,           /* EDIT: PRESET ATTACK BODY TAIL DIST EQ FX; SNARE HAT CLAP; BREAK */
       R_SQ, R_KQ = R_SQ + 6, R_DP, R_CN,                        /* SEQ: PATTERN, KICK SNARE HAT CLAP BREAK alone, KICK KEYS; ENV: DROP CHAIN */
       R_FX, R_SP = R_FX + 4,                                    /* FX: the four slots, SPACE */
       R_LV, R_BX, R_DK, R_CR, R_MA,                             /* LFO: LEVELS BRK MIX DUCK CROSS MASTER */
       R_OV,
#if LB_FX2
       R_OV2,                                                    /* (the CUSTOM BLACK: EFFECTS 2, the same door's second part) */
#if LB_TRICKS
       R_TS,                                                     /* (there since 27 Dec 2026, FLEXOR: "range tricks dans ARP après effect 2") */
#endif
#endif
       R_KY, R_KN, R_MO,                                         /* ARP: EFFECTS KEYS KNOBS MOTION */
       R_SY, R_SU, R_SC, R_RS, ROWS };                           /* GLO: SYNC SETUP SCREEN RESET */
/* the twenty-one doors, by who fills them (SPEC 11.4) */
enum { D_PF, D_KK, D_PL, D_SQ, D_KQ, D_DP, D_CN,                 /* S1: PERFORM, KICKS, BRK SEQ, PATTERN, KICK KEYS, DROP, CHAIN */
       D_KP, D_DR, D_BP,                                         /* S2 the KICK; S3 SNARE HAT CLAP, BREAK */
       D_FX, D_SP, D_MIX,                                        /* S4: the four slots, SPACE, LFO's five */
       D_ST, D_CH, D_OV, D_KY, D_KN, D_MO, D_GL, D_RS,           /* S5: SPLIT, CHAOS, ARP's four, SYNC SETUP SCREEN, RESET */
#if LB_TRICKS
       D_TS,
#endif
#if LB_MYK
       D_MY,
#endif
       D_KO, DOORS };                                            /* (an old part of the KICK's by its number: PG_NONE) */

/* a line's heights: the header 0..29, the tabs 30..43, then the break's wave (or none), the picture, the four cards. The picture is
 * the door's to draw: from pg_top() to pg_end(), in strips of 60 rows at most */
#define LY_W44 1u                        /* the wave's strip, 44 rows, 44..87: the picture from 88 */
#define LY_W20 2u                        /* the wave in 20 rows, 44..63: the picture from 64 */
#define LY_CARDS 4u                      /* the cards alone from 206, no names of the black keys: the picture to 205 (else to 191) */
#define LY_BARE 8u                       /* the cards in the 48 rows from 192, no names of the black keys over them (EDIT) */
#define LY_HEAR 16u                      /* a knob or PRESETS turned while stopped: the sound plays once it rests (hear_ask) */
#define LY_WAVE LY_W44                   /* PERFORM, FX .. : the wave, a picture of 104 rows */
#define LY_TALL 0u                       /* DROP, GLO .. : a picture of 148 rows */
#define LY_GRID LY_CARDS                 /* PATTERN: 162 rows */
#define LY_LIST (LY_W20 | LY_CARDS)      /* BRK SEQ, KEYS: the short wave, 142 rows */
#define LY_FADE (LY_W44 | LY_CARDS)      /* BRK MIX: the wave, 118 rows */
#define LY_EDIT (LY_BARE | LY_HEAR)      /* the KICK, the drums: 148 rows */

typedef struct {                         /* a line of ROW[] */
    const char *tab;                     /* its word (ui/words.c T_*); 0: FX's slots, what is in them (pg_word) */
    uint8_t btn, grp;                    /* its button B_*; EDIT's three groups, 0 KICK 1 DRUMS 2 BREAK: SELECT goes round the lines of
                                          * one button and one group */
    uint8_t door, first, n;              /* its door D_*, its first part there, how many */
    uint8_t lay, ms;                     /* LY_*; its picture drawn again every so many ms (and as the playhead moves, a key plays) */
} row_t;

typedef struct page {
    const char *const *say, *const *part;        /* a part's sentence (the header, 3.5 s), its chip under the tabs: by p; 0: none */
    int (*here)(uint32_t p);                     /* 0: always in the row (else: a stage in use, MOTION, GENERATOR) */
    void (*in)(uint32_t p);                      /* it comes on the screen, or this part does: before it is drawn */
    const char *(*name)(uint32_t p, uint32_t k); /* a card's word; 0 returned: no card, the knob does nothing */
    void (*value)(uint32_t p, uint32_t k, char *t);   /* 15 letters at most: a card holds 50 px */
    float (*norm)(uint32_t p, uint32_t k);       /* the card's fader 0..1 (foot_bip = 1: from its middle, both ways); -1: none */
    const char *(*wait)(uint32_t p, uint32_t k); /* 0: it works; nh(why): it turns, and isn't heard; else who decides in its place, the
                                                  * card grey, the knob still */
    void (*turn)(uint32_t p, uint32_t k, int32_t d);
    int (*presets)(int32_t d);                   /* PRESETS. 0, or 0 returned: the pattern */
    int (*recpre)(int32_t d);                    /* REC + PRESETS. 0, or 0 returned: the pattern */
    int (*algo)(int32_t d);                      /* ALGORITHM. 0, or 0 returned: the next part; a line of one part: the break */
    int (*white)(uint32_t i, uint32_t down);     /* a white key 0..15, down or up. 0, or 0 returned: the break's slice. i = PG_ASK, nothing
                                                  * played: are the sixteen the page's (1), or slices but for those it takes (0)? */
    uint32_t (*lit)(const brk_status_t *st);     /* their lights: bit i lit, bit 16 + i half, both: dark, GLOW or not. 0: the slice playing */
    int (*black)(uint32_t i);                    /* a black key 0..10, OCT- 11, OCT+ 12, pressed. 0 returned: it goes on to its job */
    int (*clear)(void), (*copy)(void), (*onoff)(void), (*view)(void);   /* SEL + REC, ARP, FX, HOME, SEL under a finger: 1 done. 0:
                                                  * nothing for the first two; the whole chain; HOME alone */
    void (*load)(void);                          /* power-on, a restore, RESET, on the screen or not: no saved value changes there */
    void (*draw)(const brk_status_t *st, uint32_t now);   /* its picture */
} page_t;

#define PG_NONE ROWS                     /* pg_row(): no tab: an old part of the KICK's by its number, asked unseen (the Studio, a card's
                                          * address) or shown (a scenario, the VST): ROW[]'s last line, kickpage.c KO_DOOR */
#ifdef PLAT_HOST
#define KO_ON (pg_row() == PG_NONE)      /* (on the screen: never the FM-1's) */
#else
#define KO_ON 0
#endif
#define PG_LEFT 0xFFu                    /* pg_go's part: the one that line was left on */
#define PG_ASK 16u                       /* white(PG_ASK, 0) */

/* ui/page.c's, for the files before it */
static const row_t ROW[ROWS + 1u];
static uint32_t pg_row(void);            /* the line on the screen, or PG_NONE */
static uint32_t pg_part(void);           /* its part, as its door counts */
static const char *pg_word(uint32_t r);  /* that line's tab, in words; its button's */
static const char *pg_btn(uint32_t r);
static const page_t *pg_on(void);        /* its door */
static const page_t *pg_door(uint32_t r);
static int pg_here(uint32_t r, uint32_t p);         /* this part of that line is in the row now; the line has one that is */
static int pg_there(uint32_t r);
static uint32_t pg_lay(void);            /* the heights of the page shown, whatever its door */
static void pg_go(uint32_t r, uint32_t p);          /* that line on the screen, on that part (PG_LEFT) */
static void pg_put(uint32_t r, uint32_t p);         /* its bytes alone (ui.pos): asked unseen, the place put back after (the Studio) */
static uint32_t pg_left(uint32_t btn, uint32_t grp);   /* the line that button was left on */
static void pg_tab(int32_t d);           /* SELECT: the next line of the same button and group, round */
static void pg_algo(int32_t d);          /* ALGORITHM, PRESETS alone, any page */
static void pg_presets(int32_t d);
static void pg_recpre(int32_t d);
static void page_turn(uint32_t k, int32_t d);       /* K1-K4 */
static const char *page_wait(uint32_t k);           /* 0: it turns, heard or not; else why nothing can move there */
static int pg_white(uint32_t i, uint32_t down);     /* 1: the door has it, 0: a slice */
static int pg_black(uint32_t i);         /* 1: the door has it, 0: it does its job */
static int pg_slices(void);              /* a door's white keys are the break's slices */
static uint32_t pg_sel(uint32_t bdn, int held);   /* SEL + REC, ARP, FX, HOME among the buttons pressed: those a door took */
static void pg_button(uint32_t b);       /* a page's button pressed: its line where it was left, or, on it, the next tab */
static uint32_t pg_parts(uint32_t r);    /* how many of a line's parts are in the row now; the line shown has a lower row, two or more: */
static int pg_low(void);                 /* its chips drawn by pg_chips, never by a page, the picture ending over them (pg_end) */
static void pg_chips(void);
static const char *pg_chip(uint32_t r, uint32_t p);   /* that part's chip, in words */
static void pg_seen(void);               /* once a pass, after the input: `in` */
static void pg_back(void);               /* the line on the screen as if never left: its `in` isn't asked (LFO held, let go) */
static void pg_load(void);               /* every door's `load` */
static uint32_t pg_top(void), pg_end(void);         /* the picture's first row, the one after its last */
#if LB_CUT_DRUMS || LB_CUT_MOTION        /* (the door of a page an edition leaves out: no card, a black picture; no hand gets there) */
static const char *no_name(uint32_t p, uint32_t k);
static void no_draw(const brk_status_t *st, uint32_t now);
#endif
#if LB_MYK                               /* (ui/mykeys.c's, for the files before it) */
static uint32_t my_fxbits(uint32_t lat);
static void my_once(uint32_t m), my_clear(void);
static int32_t my_rhythm(void);
static int my_rhy(void), my_k16(void), my_wave(void), my_free(void), my_all(void), my_over(void);
static void my_all_put(int on);
static uint32_t my_bkm(uint32_t f);
#define MY_K16 || my_k16()
#define MY_WAVE || my_wave()
#define MY_LIT || my_over()
#else
#define MY_LIT
#define MY_K16
#define MY_WAVE
#endif
#ifdef PLAT_HOST                         /* (pg, at, trial, gone: page.c's end) */
static int pg_cmd(const char *cmd, const char *a, const char *b);
static int pg_probe(const char *name, int *v);
#endif

static const page_t PF_DOOR, KK_DOOR, PL_DOOR, SQ_DOOR, KQ_DOOR, DP_DOOR, CN_DOOR, KP_DOOR, DR_DOOR, BP_DOOR, FX_DOOR, SP_DOOR, MIX_DOOR,
    ST_DOOR, CH_DOOR, OV_DOOR, KY_DOOR, KN_DOOR, MO_DOOR, GL_DOOR, RS_DOOR, KO_DOOR;   /* (each written where its page is: grep _DOOR) */
#if LB_TRICKS
static const page_t TS_DOOR;
#if LB_MYK
static const page_t MY_DOOR;
#endif
#define ON_HKICK (ui.hkick == 1u)        /* (ui.hkick: KICKS 1, TRICKS 2, MY KEYS 3, its SETTINGS 4, its PERFORM 5) */
#else
#define ON_HKICK (ui.hkick)
#endif
