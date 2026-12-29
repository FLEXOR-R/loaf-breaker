/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: page.c: the lines of the screen's rows, their doors, and the one place where they are asked (page.h says how a door is
 * written). Nobody's page is here. (Part of app.c's unity: included last, 24 Dec 2026.) */

/* the row of tabs of each button, left to right: SELECT goes round the lines of one button (EDIT: of one group). lay and ms are their
 * owner's to change, a word each; the rest is the SPEC's section 2 */
static const row_t ROW[ROWS + 1u] = {
    [R_PF] = {T_PERFORM, B_HOME, 0, D_PF, 0, 1, LY_WAVE, 200},   /* (the views that scroll: 33 ms, home.c home_frame) */
    [R_KK] = {T_KICKS, B_HOME, 0, D_KK, 0, 1, LY_WAVE, 200},
#if LB_MYK
    [R_MY] = {T_MYKEYS, B_HOME, 0, D_MY, 0, 3, LY_WAVE, 200},   /* ASSIGN SETTINGS PERFORM */
#endif
    [R_ST] = {T_SPLIT, B_HOME, 0, D_ST, 0, 1, LY_WAVE, 200},
    [R_PL] = {T_BRKSEQ, B_HOME, 0, D_PL, 0, 1, LY_LIST, 50},
    [R_CH] = {T_CHAOS, B_HOME, 0, D_CH, 0, 4, LY_WAVE, 200},   /* HOW MUCH, WHERE, FILL, GENERATOR */
    [R_KP] = {T_PRESET, B_EDIT, 0, D_KP, 0, 4, LY_EDIT, 200},  /* SOUND MAKE LEVEL MORE */
    [R_KP + 1] = {T_ATTACK, B_EDIT, 0, D_KP, 4, 3, LY_EDIT, 200},   /* HIT PUNCH TOK */
    [R_KP + 2] = {T_BODY, B_EDIT, 0, D_KP, 7, 5, LY_EDIT, 200},     /* SUB PITCH SHAPE BASS GRIT */
    [R_KP + 3] = {T_TAIL, B_EDIT, 0, D_KP, 12, 4, LY_EDIT, 200},    /* TAIL END GATE STACK */
    [R_KP + 4] = {T_DIST, B_EDIT, 0, D_KP, 16, 9, LY_EDIT, 200},    /* DRIVE DISTO SCREAM HARM WRECK XSUB LAST WAVE ENV */
    [R_KP + 5] = {T_EQ, B_EDIT, 0, D_KP, 25, LB_KEQ_TY ? 4 : 3, LY_EDIT, 200},   /* PRE EQ, MID EQ (MID TYPE), KICK EQ */
    [R_KFX] = {T_FX, B_EDIT, 0, D_KP, LB_KEQ_TY ? 29 : 28, 2, LY_EDIT, 200},   /* FX1 FX2 */
    [R_SN] = {T_SNARE, B_EDIT, 1, D_DR, 0, DR_PN, LY_EDIT, 200},   /* SOUND, SHAPE */
    [R_HH] = {T_HAT, B_EDIT, 1, D_DR, DR_PN, LAY_NO_LABPG ? 2 : 9 + LB_BHIT, LY_EDIT, 200},
    [R_CP] = {T_CLAP, B_EDIT, 1, D_DR, 2 * DR_PN, LAY_NO_LABPG ? 2 : 9, LY_EDIT, 200},
    [R_BP] = {T_BREAK, B_EDIT, 2, D_BP, 0, 1, LY_WAVE, 200},
    [R_SQ] = {T_PATTERN, B_SEQ, 0, D_SQ, 0, 1, LY_GRID, 200},
    [R_SQ + 1] = {T_KICK, B_SEQ, 0, D_SQ, 1, 1, LY_GRID, 200},   /* (one instrument alone, its bars) */
    [R_SQ + 2] = {T_SNARE, B_SEQ, 0, D_SQ, 2, 1, LY_GRID, 200},
    [R_SQ + 3] = {T_HAT, B_SEQ, 0, D_SQ, 3, 1, LY_GRID, 200},
    [R_SQ + 4] = {T_CLAP, B_SEQ, 0, D_SQ, 4, 1, LY_GRID, 200},
    [R_SQ + 5] = {T_BREAK, B_SEQ, 0, D_SQ, 5, 1, LY_GRID, 200},
    [R_KQ] = {T_KICKKEYS, B_SEQ, 0, D_KQ, 0, 1, LY_GRID, 200},
    [R_DP] = {T_DROP, B_ENV, 0, D_DP, 0, LB_DP2 ? 6 : 3, LY_TALL, 200},   /* BUILD AFTER SOUND (EFFECT BANK VARY) */
    [R_CN] = {T_CHAIN, B_ENV, 0, D_CN, 0, 1, LY_TALL, 200},
    [R_FX] = {0, B_FX, 0, D_FX, 0, 1, LY_WAVE, 66},            /* (the four slots: the name of what is in each, pg_word) */
    [R_FX + 1] = {0, B_FX, 0, D_FX, 1, 1, LY_WAVE, 66},
    [R_FX + 2] = {0, B_FX, 0, D_FX, 2, 1, LY_WAVE, 66},
    [R_FX + 3] = {0, B_FX, 0, D_FX, 3, 1, LY_WAVE, 66},
    [R_SP] = {T_SPACE, B_FX, 0, D_SP, 0, 1, LY_WAVE, 66},
    [R_LV] = {T_LEVELS, B_LFO, 0, D_MIX, 0, 1, LY_WAVE, 50},
    [R_BX] = {T_BRKMIX, B_LFO, 0, D_MIX, 1, 1, LY_FADE, 50},
    [R_DK] = {T_DUCK, B_LFO, 0, D_MIX, 2, 1, LY_WAVE, 50},
    [R_CR] = {T_CROSS, B_LFO, 0, D_MIX, 3, 1, LY_WAVE, 50},
    [R_MA] = {T_MASTER, B_LFO, 0, D_MIX, 4, 1, LY_WAVE, 50},
    [R_OV] = {T_EFFECTS, B_ARP, 0, D_OV, 0, 1, LY_WAVE, 200},
#if LB_FX2
    [R_OV2] = {T_EFFECTS2, B_ARP, 0, D_OV, 1, 1, LY_WAVE, 200},
#endif
    [R_KY] = {T_KEYS, B_ARP, 0, D_KY, 0, 3 + LB_BK4, LY_W20, 200},      /* PLAIN, SEL +, REC +; the BLACK: SEL + REC */
    [R_KN] = {T_KNOBS, B_ARP, 0, D_KN, 0, 3, LY_W20, 200},    /* SEL +, REC +, HOME K4 */
    [R_MO] = {T_MOTION, B_ARP, 0, D_MO, 0, 2, LY_WAVE, 200},   /* MOTION, SETTINGS */
    [R_SY] = {T_SYNC, B_GLO, 0, D_GL, 0, 1, LY_TALL, 50},
    [R_SU] = {T_SETUP, B_GLO, 0, D_GL, 1, 1, LY_TALL, 200},
    [R_SC] = {T_SCREEN, B_GLO, 0, D_GL, 2, 1, LY_TALL, 200},
    [R_RS] = {T_RESET, B_GLO, 0, D_RS, 0, 1, LY_TALL, 200},
    [PG_NONE] = {"", 0xFFu, 3, D_KO, 0, 1, LY_BARE, 200},      /* (no tab, no button) */
};

static const page_t *const DOOR[DOORS] = {
    [D_PF] = &PF_DOOR, [D_KK] = &KK_DOOR, [D_PL] = &PL_DOOR, [D_SQ] = &SQ_DOOR, [D_KQ] = &KQ_DOOR, [D_DP] = &DP_DOOR, [D_CN] = &CN_DOOR,
    [D_KP] = &KP_DOOR, [D_DR] = &DR_DOOR, [D_BP] = &BP_DOOR,
    [D_FX] = &FX_DOOR, [D_SP] = &SP_DOOR, [D_MIX] = &MIX_DOOR,
    [D_ST] = &ST_DOOR, [D_CH] = &CH_DOOR, [D_OV] = &OV_DOOR, [D_KY] = &KY_DOOR, [D_KN] = &KN_DOOR, [D_MO] = &MO_DOOR, [D_GL] = &GL_DOOR,
#if LB_MYK
    [D_MY] = &MY_DOOR,
#endif
    [D_RS] = &RS_DOOR, [D_KO] = &KO_DOOR,
};

#ifndef PLAT_HOST
/* (27 Dec 2026, for room) A door's place k on an FM-1, where tools/door_pass.py stores the doors without their empty places (more than half of them):
 * x a word, bit k its place k holds something, then what it holds, in order. The code above and below reads a door as page.h writes it, `x->turn`: the
 * pass puts this call in its place. The same doors always, so `const`: asked twice in a row, it runs once */
static __attribute__((noinline, used, const)) const void *pg_place(const uint32_t *x, uint32_t k)
{
    uint32_t m = *x;
    if (!(m >> k & 1u))
        return 0;
    for (m &= (1u << k) - 1u; m; m &= m - 1u)
        x++;
    return (const void *)x[1];
}
#endif

/* WHERE THE SCREEN IS. One truth, the bytes of `ui.pos` as they always were (ui.page and each page's own), read here as a line and its
 * part, and written back from them: the first entry that fits is the one pg_go writes, the others are pages of before that the line has
 * taken in. The KICK has its own two functions, kick.c kp_where and kp_go */
#define AT_(f) (uint8_t)(__builtin_offsetof(__typeof__(ui), f) - __builtin_offsetof(__typeof__(ui), pos))
#define AT_NO 63u
/* (27 Dec 2026, for room: 4 bytes an entry, 7 before; b2 is one of three bytes, by its place in AT_B2, 0 none. A value too
 * wide for its bits is an error, not a warning) */
#pragma GCC diagnostic push
#pragma GCC diagnostic error "-Woverflow"
static const uint8_t AT_B2[4] = {AT_NO, AT_(ppage), AT_(dp_part), AT_(fx_focus)};
enum { AT2_NO, AT2_ppage, AT2_dp_part, AT2_fx_focus };
static const struct { uint32_t row : 6, part : 6, page : 4, b1 : 6, v1 : 4, b2 : 2, v2 : 4; } AT[] = {
    {R_PF, 0, PG_HOME, AT_(hkick), 0, AT2_NO, 0},
    {R_KK, 0, PG_HOME, AT_(hkick), 1, AT2_NO, 0},
#if LB_MYK
    {R_MY, 0, PG_HOME, AT_(hkick), 3, AT2_NO, 0},
    {R_MY, 1, PG_HOME, AT_(hkick), 4, AT2_NO, 0},
    {R_MY, 2, PG_HOME, AT_(hkick), 5, AT2_NO, 0},
#endif
    {R_ST, 0, PG_SPLIT, AT_NO, 0, AT2_NO, 0},
    {R_PL, 0, PG_CHAOS, AT_(chpg), 3, AT2_NO, 0},
    {R_CH, 1, PG_CHAOS, AT_(chpg), 1, AT2_NO, 0},
    {R_CH, 2, PG_CHAOS, AT_(chpg), 2, AT2_NO, 0},
    {R_CH, 0, PG_CHAOS, AT_(chpg), 0, AT2_NO, 0},
    {R_CH, 3, PG_GEN, AT_NO, 0, AT2_NO, 0},
    {R_SN, 0, PG_PERC, AT_(einst), DR_SNARE, AT2_ppage, 0},
    {R_SN, 1, PG_PERC, AT_(einst), DR_SNARE, AT2_ppage, 1},
    {R_HH, DR_PN, PG_PERC, AT_(einst), DR_HAT, AT2_ppage, 0},
    {R_HH, DR_PN + 1, PG_PERC, AT_(einst), DR_HAT, AT2_ppage, 1},
    {R_CP, 2 * DR_PN, PG_PERC, AT_(einst), DR_CLAP, AT2_ppage, 0},
    {R_CP, 2 * DR_PN + 1, PG_PERC, AT_(einst), DR_CLAP, AT2_ppage, 1},
#if !LAY_NO_LABPG
#define DR_AT(n) {R_SN, n, PG_PERC, AT_(einst), DR_SNARE, AT2_ppage, n}, {R_HH, DR_PN + n, PG_PERC, AT_(einst), DR_HAT, AT2_ppage, n}, \
                 {R_CP, 2 * DR_PN + n, PG_PERC, AT_(einst), DR_CLAP, AT2_ppage, n}
    DR_AT(2), DR_AT(3), DR_AT(4), DR_AT(5), DR_AT(6), DR_AT(7), DR_AT(8), {R_SN, 9, PG_PERC, AT_(einst), DR_SNARE, AT2_ppage, 9},
#if LB_BHIT
    {R_SN, 10, PG_PERC, AT_(einst), DR_SNARE, AT2_ppage, 10}, {R_HH, DR_PN + 9, PG_PERC, AT_(einst), DR_HAT, AT2_ppage, 9},
#endif
#endif
    {R_BP, 0, PG_GLOBAL, AT_(gpage), GP_BREAK, AT2_NO, 0},
    {R_KQ, 0, PG_SEQ, AT_(seqv), 4, AT2_NO, 0},           /* (SV_KK) */
    {R_SQ, 0, PG_SEQ, AT_(seqv), SV_BAR, AT2_NO, 0},
    {R_SQ + 1, 1, PG_SEQ, AT_(seqv), SV_ONE, AT2_NO, 0},
    {R_SQ + 2, 2, PG_SEQ, AT_(seqv), SV_ONE + 1, AT2_NO, 0},
    {R_SQ + 3, 3, PG_SEQ, AT_(seqv), SV_ONE + 2, AT2_NO, 0},
    {R_SQ + 4, 4, PG_SEQ, AT_(seqv), SV_ONE + 3, AT2_NO, 0},
    {R_SQ + 5, 5, PG_SEQ, AT_(seqv), SV_ONE + 4, AT2_NO, 0},
    {R_SQ, 0, PG_SEQ, AT_NO, 0, AT2_NO, 0},               /* (SCENE, LANE, FULL, STEP) */
    {R_DP, 0, PG_TRACK, AT_(tpage), 2, AT2_dp_part, 0},
    {R_DP, 1, PG_TRACK, AT_(tpage), 2, AT2_dp_part, 1},
    {R_DP, 2, PG_TRACK, AT_(tpage), 2, AT2_dp_part, 2},
#if LB_DP2
    {R_DP, 3, PG_TRACK, AT_(tpage), 2, AT2_dp_part, 3},
    {R_DP, 4, PG_TRACK, AT_(tpage), 2, AT2_dp_part, 4},
    {R_DP, 5, PG_TRACK, AT_(tpage), 2, AT2_dp_part, 5},
#endif
    {R_DP, 0, PG_TRACK, AT_(tpage), 4, AT2_NO, 0},        /* (BUILD, BUILD BRK, DROP BANK) */
    {R_DP, 0, PG_TRACK, AT_(tpage), 6, AT2_NO, 0},
    {R_DP, 0, PG_TRACK, AT_(tpage), 7, AT2_NO, 0},
    {R_CN, 0, PG_TRACK, AT_(tpage), 8, AT2_NO, 0},
    {R_CN, 0, PG_TRACK, AT_(tpage), 9, AT2_NO, 0},        /* (BRK CHAIN: B1-B8 after C1-C8) */
    {R_SP, 0, PG_FX, AT_(sp_tab), 1, AT2_NO, 0},
    {R_FX, 0, PG_FX, AT_(sp_tab), 0, AT2_fx_focus, 0},
    {R_FX + 1, 1, PG_FX, AT_(sp_tab), 0, AT2_fx_focus, 1},
    {R_FX + 2, 2, PG_FX, AT_(sp_tab), 0, AT2_fx_focus, 2},
    {R_FX + 3, 3, PG_FX, AT_(sp_tab), 0, AT2_fx_focus, 3},
    {R_LV, 0, PG_MIX, AT_(mpage), 0, AT2_NO, 0},
    {R_BX, 1, PG_MIX, AT_(mpage), 5, AT2_NO, 0},
    {R_DK, 2, PG_MIX, AT_(mpage), 3, AT2_NO, 0},
    {R_CR, 3, PG_MIX, AT_(mpage), 6, AT2_NO, 0},
    {R_MA, 4, PG_MIX, AT_(mpage), 2, AT2_NO, 0},
    {R_MA, 4, PG_MIX, AT_(mpage), 4, AT2_NO, 0},          /* (FILTERS; ROUTING with LEVELS) */
    {R_LV, 0, PG_MIX, AT_(mpage), 1, AT2_NO, 0},
    {R_OV, 0, PG_OVL, AT_(opage), 0, AT2_NO, 0},
#if LB_FX2
    {R_OV2, 1, PG_OVL, AT_(opage), 9, AT2_NO, 0},
#endif
    {R_KY, 0, PG_OVL, AT_(opage), 1, AT2_NO, 0},
    {R_KY, 1, PG_OVL, AT_(opage), 2, AT2_NO, 0},
    {R_KY, 2, PG_OVL, AT_(opage), 7, AT2_NO, 0},
#if LB_BK4
    {R_KY, 3, PG_OVL, AT_(opage), 10, AT2_NO, 0},
#endif
    {R_KN, 0, PG_OVL, AT_(opage), 3, AT2_NO, 0},
    {R_KN, 1, PG_OVL, AT_(opage), 8, AT2_NO, 0},
    {R_KN, 2, PG_OVL, AT_(opage), 4, AT2_NO, 0},
    {R_MO, 0, PG_OVL, AT_(opage), 5, AT2_NO, 0},
    {R_MO, 1, PG_OVL, AT_(opage), 6, AT2_NO, 0},
    {R_SY, 0, PG_GLOBAL, AT_(gpage), 0, AT2_NO, 0},
    {R_SU, 1, PG_GLOBAL, AT_(gpage), 2, AT2_NO, 0},
    {R_SC, 2, PG_GLOBAL, AT_(gpage), 3, AT2_NO, 0},
    {R_RS, 0, PG_GLOBAL, AT_(gpage), 5, AT2_NO, 0},
};
#pragma GCC diagnostic pop
#define AT_N (sizeof AT / sizeof AT[0])
static uint32_t pg_at(uint32_t *part)
{
    uint32_t i;
    if (ui.page == PG_KICK || KEQ_PG || IS_KFX()) {
        i = R_KP + kp_where(part);
        if (i > R_KFX) {                 /* (an old part, by its number: no tab) */
            *part = 0u;
            return PG_NONE;
        }
        *part += ROW[i].first;
        return i;
    }
    for (i = 0; i < AT_N; i++)
        if (AT[i].page == ui.page && (AT[i].b1 == AT_NO || ui.pos[AT[i].b1] == AT[i].v1) &&
            (!AT[i].b2 || ui.pos[AT_B2[AT[i].b2]] == AT[i].v2)) {
            *part = AT[i].part;
            return AT[i].row;
        }
    *part = 0u;
    return PG_NONE;
}
static const char *pg_word(uint32_t r) { return ROW[r].tab ? ROW[r].tab : fx_tab(r - R_FX); }
static uint32_t pg_row(void) { uint32_t p; return pg_at(&p); }
static uint32_t pg_part(void) { uint32_t p; (void)pg_at(&p); return p; }

#ifdef PLAT_HOST
static const page_t *pg_trial;           /* (`trial 1`: every door filled with a stand-in, below) */
#endif
static const page_t *pg_door(uint32_t r)
{
#ifdef PLAT_HOST
    if (pg_trial)
        return pg_trial;
#endif
    return DOOR[ROW[r].door];
}
static const page_t *pg_on(void) { return pg_door(pg_row()); }
static int pg_here(uint32_t r, uint32_t p)
{
    const page_t *x = pg_door(r);
    if (LB_CUT_DRUMS && ROW[r].door == D_DR)   /* (the CUSTOMs without drums: EDIT is KICK, BREAK) */
        return 0;
    if (LB_NOKICK && (ROW[r].door == D_KP || r == R_KK || r == R_KQ || r == R_CR))   /* (the editions: BREAK without a kick .. */
        return 0;
    if (LB_NOBRK && (ROW[r].door == D_PF || r == R_ST || r == R_PL || r == R_CH || r == R_BP || r == R_BX || r == R_CR))   /* .. KICKER
                                          * without breaks) */
        return 0;
    return !x->here || x->here(p);
}
static uint32_t pg_next(uint32_t r, uint32_t p, int32_t d)   /* the part after p on its line, round, of those in the row; none other: p */
{
    uint32_t f = ROW[r].first, n = ROW[r].n, i;
    for (i = 0; i < n; i++) {
        p = f + (p - f + (d > 0 ? 1u : n - 1u)) % n;
        if (pg_here(r, p))
            break;
    }
    return p;
}
static int pg_there(uint32_t r)          /* (a line with a part in the row) */
{
    return pg_here(r, pg_next(r, ROW[r].first, 1));
}
/* THE LOWER ROW (SPEC 1.2, rule 8; FLEXOR, 24 Dec 2026: "Select pour les onglets du haut, Algorithme pour les onglets du bas"): the parts
 * of the line shown, a chip each, one drawing for every page, in the rows where the kick's have always been: 174..188, over the black
 * keys' names. A line with one part in the row has none */
#define CHIP_Y 174u
static int pg_row_has(uint32_t r, uint32_t p)   /* (in the row; the one shown stays there until it is left, though it has gone) */
{
    uint32_t q;
    return pg_here(r, p) || (pg_at(&q) == r && q == p);
}
static uint32_t pg_parts(uint32_t r)     /* (how many of a line's parts are in the row) */
{
    uint32_t i, n = 0u;
    for (i = 0; i < ROW[r].n; i++)
        n += pg_row_has(r, ROW[r].first + i) != 0;
    return n;
}
static int pg_low(void)
{
    return pg_parts(pg_row()) > 1u;
}

static uint32_t pg_lay(void) { return ROW[pg_row()].lay; }
#if LB_CUT_DRUMS || LB_CUT_MOTION
static const char *no_name(uint32_t p, uint32_t k) { (void)p, (void)k; return 0; }
static void no_draw(const brk_status_t *st, uint32_t now) { (void)st, (void)now; scr_fill(0, 44, 240, 148, C_BLACK); }
#endif
static uint32_t pg_top(void) { uint32_t l = pg_lay(); return l & LY_W44 ? 88u : l & LY_W20 ? 64u : 44u; }
static uint32_t pg_end(void) { return pg_low() ? CHIP_Y : pg_lay() & LY_CARDS ? 206u : 192u; }

/* a part's sentence and its chip: its door's */
static const char *pg_sent(uint32_t r, uint32_t p)
{
    const page_t *x = DOOR[ROW[r].door];
    if (ROW[r].btn == B_FX && fx_why())  /* (no effect can be heard: why, first) */
        return fx_why();
#if LB_MYK
    if (r == R_PF && my_over())
        return MY_OVER;
#endif
    if (r == R_PL && poly_heard())       /* (26 Dec 2026: it plays: how to put it off) */
        return PL_ONSAY;
    if (r == R_KP && !p && kp_new())     /* (SOUND on a kick of before MOTEUR 2) */
        return KP_NEW;
    return x->say ? x->say[p] : ROW[r].door == D_FX ? FX_SAY[fx_ty(p)] : "";   /* (a slot: what is in it says it) */
}
static const char *pg_chip(uint32_t r, uint32_t p)
{
    const char *const *w = DOOR[ROW[r].door]->part;
    return r == R_KP + 4u && p == ROW[r].first + 7u && pg_row_has(r, p + 1u) ? KP_WT : w ? w[p] : "";   /* (DIST with WAVE and DRIVE ENV: nine
                                          * names, WAVE's reads WT) */
}
/* (20 Dec 2026, FLEXOR of DIST's ten: "c'est pas très lisible": the biggest letters that fit with none squeezed: the small ones (XS) with
 * room, a pixel between the chips, then the tabs' (T); only past all that the margins taken in) */
#ifdef PLAT_HOST
static int pg_lit = -1, pg_litn;         /* (the scenarios' `chip`, `chips`: the one drawn lit, how many were drawn) */
#endif
static void pg_chips(void)
{
    static const uint8_t TRY[7][3] = {{1u, 8u, 2u}, {1u, 4u, 2u}, {1u, 4u, 1u}, {1u, 3u, 1u}, {0u, 4u, 2u}, {0u, 3u, 1u}, {0u, 0u, 1u}};
    uint32_t p, r = pg_at(&p), n = pg_parts(r), t, i, w, q, k = 0u;
    const felucca_font_t *f;
    int32_t x = 4;
    for (t = 0;; t++) {
        f = TRY[t][0] ? &FONT_XS : &FONT_T;
        for (w = TRY[t][2] * (n - 1u), i = 0; i < ROW[r].n; i++)
            if (pg_row_has(r, ROW[r].first + i))
                w += (uint32_t)text_w(f, pg_chip(r, ROW[r].first + i)) + TRY[t][1];
        if (w <= 232u || t == 6u)
            break;
    }
#if !LAY_NO_LABPG                        /* (26 Dec 2026: a drum's nine or ten with its LAB's never fit, their letters ran into each other: the half the
                                          * page is in, > or < where the other one is) */
    q = t == 6u && ROW[r].door == D_DR ? (n + 1u) / 2u : 0u;
    if (q) {
        const uint32_t two = p - ROW[r].first >= q, i0 = two ? q : 0u, i1 = two ? n : q;
        cv_new(18);
        f = &FONT_XS;
        for (w = 14u, i = i0; i < i1; i++)
            w += (uint32_t)text_w(f, pg_chip(r, ROW[r].first + i)) + 2u;
        w = w < 232u ? 232u - w : 0u;
        n = i1 - i0;
        if (two) {
            text_fit(&FONT_XS, x, 0, 12, 15, "<", C_GRAY, 0);
            x += 14;
        }
        for (i = i0; i < i1; i++) {
            const char *c = pg_chip(r, ROW[r].first + i);
            const int on = ROW[r].first + i == p;
            q = (uint32_t)text_w(f, c) + w / n + (k++ < w % n);
            cv_rect(x, 0, (int32_t)q, 15, on ? C_HI : C_BLOCK);
            text_fit(f, x, 0, (int32_t)q, 15, c, on ? C_BLACK : C_GRAY, 0);
            x += (int32_t)(q + 2u);
#ifdef PLAT_HOST
            pg_lit = on ? (int)i : pg_lit;
            pg_litn = (int)k;
#endif
        }
        if (!two)
            text_fit(&FONT_XS, x, 0, 12, 15, ">", C_GRAY, 0);
        cv_put(CHIP_Y);
        return;
    }
#endif
    w = w < 232u ? 232u - w : 0u;        /* (the room left, shared) */
    cv_new(18);
    for (i = 0; i < ROW[r].n; i++) {
        const char *c = pg_chip(r, ROW[r].first + i);
        int on = ROW[r].first + i == p;
        if (!pg_row_has(r, ROW[r].first + i))
            continue;
        q = (uint32_t)text_w(f, c) + TRY[t][1] + w / n + (k++ < w % n);
        cv_rect(x, 0, (int32_t)q, 15, on ? C_HI : C_BLOCK);
        text_fit(f, x, 0, (int32_t)q, 15, c, on ? C_BLACK : C_GRAY, 0);
        x += (int32_t)(q + TRY[t][2]);
#ifdef PLAT_HOST
        pg_lit = on ? (int)i : pg_lit;
        pg_litn = (int)k;
#endif
    }
    cv_put(CHIP_Y);
}

/* the line each button was left on (EDIT's three groups apart), the part each line was left on */
static uint32_t pg_slot(uint32_t btn, uint32_t grp)
{
    static const uint8_t B[8] = {B_HOME, B_EDIT, B_SEQ, B_ENV, B_FX, B_LFO, B_ARP, B_GLO};
    uint32_t i;
    for (i = 0; i < 7u && B[i] != btn; i++)
        ;
    return grp ? 7u + grp : i;
}
static const char *pg_btn(uint32_t r) { return BTN_NAME[pg_slot(ROW[r].btn, 0u)]; }
static uint32_t pg_left(uint32_t btn, uint32_t grp)
{
    uint32_t r = ui.pgb[pg_slot(btn, grp)], i;
    if (r && pg_there(r - 1u))
        return r - 1u;
    for (i = 0, r = ROWS; i < ROWS; i++)   /* (the first one there; none there: the first) */
        if (ROW[i].btn == btn && ROW[i].grp == grp) {
            if (pg_there(i))
                return i;
            r = r == ROWS ? i : r;
        }
    return r;
}
static void pg_seen(void)
{
    uint32_t p, r = pg_at(&p);
    const page_t *x;
    if (r == PG_NONE || (ui.pgr == r + 1u && ui.pgp == p))
        return;
    ui.pgp = (uint8_t)p;
    ui.pgl[r] = (uint8_t)(p - ROW[r].first);
    ui.pgb[pg_slot(ROW[r].btn, ROW[r].grp)] = (uint8_t)(r + 1u);
    x = pg_on();
    if (x->in)
        x->in(p);                        /* (ui.pgr still the line shown before, + 1) */
    ui.pgr = (uint8_t)(r + 1u);
}
static void pg_back(void)                /* the line on the screen again as if it had never been left (LFO held, let go): not asked in, or SEQ would open on
                                          * its first row and a drum forget its OWN */
{
    uint32_t p;
    ui.pgr = (uint8_t)(pg_at(&p) + 1u);
    ui.pgp = (uint8_t)p;
}
static void pg_put(uint32_t r, uint32_t p)
{
    uint32_t i;
    if (ROW[r].door == D_KP)
        kp_go(r - R_KP, p - ROW[r].first);
    else
        for (i = 0; i < AT_N; i++)
            if (AT[i].row == r && AT[i].part == p) {
                ui.page = AT[i].page;
                if (AT[i].b1 != AT_NO)
                    ui.pos[AT[i].b1] = AT[i].v1;
                if (AT[i].b2)
                    ui.pos[AT_B2[AT[i].b2]] = AT[i].v2;
                break;
            }
    if (IS_PERC)
        ui.pvoice = (uint8_t)(ui.einst - 1u);
}
static void pg_go(uint32_t r, uint32_t p)
{
    if (p == PG_LEFT)
        p = ROW[r].first + ui.pgl[r];
    if (!pg_here(r, p))
        p = pg_next(r, p, 1);
    ui.hdisp = 0u;
    pg_put(r, p);
    ui.redraw |= RG_ALL;
    pg_seen();
    page_say();
}
static void pg_tab(int32_t d)
{
    uint32_t r = pg_row(), i = r;
    if (r == PG_NONE)
        return;
    do
        i = (i + (d > 0 ? 1u : ROWS - 1u)) % ROWS;
    while (i != r && (ROW[i].btn != ROW[r].btn || ROW[i].grp != ROW[r].grp || !pg_there(i)));
    if (i != r)
        pg_go(i, PG_LEFT);
}
static void pg_button(uint32_t b)        /* a page's button: its line where it was left; pressed again on it, the next tab */
{
    uint32_t r = pg_row();
    if (ROW[r].btn == b)
        pg_tab(1);
    else
        pg_go(pg_left(b, 0u), PG_LEFT);
}

/* the dispatch: the line shown and its door, asked in one place */
static const char *page_why(uint32_t k)  /* what the door says of that knob: a refusal, or only a hint (common.c nh) */
{
    const page_t *x = pg_on();
    return x->wait ? x->wait(pg_part(), k) : 0;
}
static const char *page_wait(uint32_t k)
{
    const char *w = page_why(k);
    return nh_is(w) ? 0 : w;
}
static void page_turn(uint32_t k, int32_t d)
{
    const page_t *x = pg_on();
    const char *w = 0, *n;
    uint32_t p = pg_part();
    char t[24];
    if (!x->name(p, k))
        return;                          /* (no card: nothing) */
    for (; d && !(w = page_wait(k)); d -= d > 0 ? 1 : -1)
        x->turn(p, k, d > 0 ? 1 : -1);   /* (one detent each: the Studio sends several at once) */
    if (w) {
        foot_say(w);
        return;
    }
    if (nh_is(w = page_why(k)) && (n = x->name(p, k)) != 0) {   /* (asked after it: what the turn itself put back on is heard) */
        t[0] = 0;
        x->value(p, k, t);
        nh_say(n, t, w);
    } else if (ROW[pg_row()].lay & LY_HEAR)
        hear_ask();                      /* (EDIT: heard once the hand rests; what changes nothing to the ear isn't played) */
    ui.redraw |= RG_FOOT | RG_BLOCKS;
}
static void pg_algo(int32_t d)
{
    uint32_t p, r = pg_at(&p);
    const page_t *x = pg_on();
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    if (x->algo && x->algo(d))
        return;
    if (pg_parts(r) > 1u)
        pg_go(r, pg_next(r, p, d));
    else
        break_turn(d);
}
static void pg_presets(int32_t d)
{
    const page_t *x = pg_on();
    uint32_t r = pg_row();
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    if (!(x->presets && x->presets(d)))
        pattern_pick(d);
    else if (ROW[r].lay & LY_HEAR)
        hear_ask();
}
static void pg_recpre(int32_t d)
{
    const page_t *x = pg_on();
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    if (!(x->recpre && x->recpre(d)))
        pattern_pick(d);
}
static int pg_white(uint32_t i, uint32_t down)   /* (what a door took as it went down, its release is that door's, wherever the screen is) */
{
    const page_t *x;
    uint32_t r;
    if (!down) {
        r = ui.pgw[i];
        ui.pgw[i] = 0u;
        if (r && pg_door(r - 1u)->white)
            (void)pg_door(r - 1u)->white(i, 0u);
        return r != 0u;
    }
    x = pg_on();
    if (!x->white || !x->white(i, 1u)) {
#if LB_MYK
        if (my_over()) {                 /* (GLO, SETUP: MY KEYS' in place of the slices, the release its door's too) */
            (void)my_white(i, 1u);
            ui.pgw[i] = R_MY + 1u;
            return 1;
        }
#endif
        return 0;
    }
    ui.pgw[i] = (uint8_t)(pg_row() + 1u);
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    return 1;
}
static int pg_black(uint32_t i)
{
    const page_t *x = pg_on();
    if (!x->black)
        return 0;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    return x->black(i);
}
#if LB_MYK
static int my_over(void)                 /* (27 Dec 2026, FLEXOR: "remplacer carrément les White keys qui slicent par my keys, absolument partout") the white
                                          * keys here would be the slices, and are MY KEYS': any page with no white keys of its own; a break written step by
                                          * step (SEQ, REC, stopped) keeps its slices */
{
    const page_t *x = pg_on();
    return my_all() && !step_entry() && !(x->white && x->white(PG_ASK, 0u));
}
#endif
static int pg_slices(void)
{
    const page_t *x = pg_on();
#if LB_MYK
    if (my_over())
        return 0;
#endif
    return !(x->white && x->white(PG_ASK, 0u));
}
static uint32_t pg_sel(uint32_t bdn, int held)
{
    static const uint8_t B[4] = {B_REC, B_ARP, B_FX, B_HOME};
    const page_t *x = pg_on();
    uint32_t i, m = 0u;
    for (i = 0; i < 4u; i++) {
        int (*f)(void) = i == 0u ? x->clear : i == 1u ? x->copy : i == 2u ? x->onoff : x->view;
        if (!(bdn >> B[i] & 1u))
            continue;
        if (i < 2u && !held)
            app_say(i ? "COPY" : "REC", HD_SEL);   /* (FLEXOR, 29 Nov 2026: SEL under a finger, never locked) */
        else if (i == 2u && !held)
            continue;                    /* (SEL locked: FX is its page's button) */
        else if (!(f && f())) {
            if (i >= 2u)
                continue;                /* (no such thing here: FX and HOME do what they do elsewhere) */
            if (!f)
                app_say(i ? "COPY" : "CLEAR", "NOTHING HERE");   /* (25 Dec 2026: it was silent) */
        }
        m |= 1u << B[i];
    }
    if (m) {
        ui.tap_combo = 1u;               /* (a press with SEL: no click of its own, the card of combinations closed, a click's just before it too) */
        ui.help = ui.sel_clicks = 0u;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    return m;
}
static void pg_load(void)
{
    uint32_t i;
    for (i = 0; i < D_KO; i++) {
        const page_t *x = DOOR[i];
#ifdef PLAT_HOST
        if (!x->name || !x->draw)        /* (both are asked for without a look: page.h) */
            printf("FAIL the door %u has no name or no picture\n", (unsigned)i), host_fails++;
        x = pg_trial ? pg_trial : x;
#endif
        if (x->load)
            x->load();
    }
}
static void page_say(void)               /* the header, 3.5 s or until a key, a button or a knob: the button and the tab, the part's sentence */
{
    static char t[24];                   /* (head_say keeps its address) */
    uint32_t p, r = pg_at(&p);
    if (r == PG_NONE)
        return;
    t[0] = 0;
    if (ROW[r].tab || fx_ty(r - R_FX)) {   /* (an empty slot is FX1, not FX  FX1) */
        cat_two(t, pg_btn(r), "  ");
    }
    text_cat(t, pg_word(r));
    ui.msg_until = 0u;                   /* (what the page before was saying: over) */
    head_say(t, pg_sent(r, p), 3500u);
    head_ttl = 1u;
}

#ifdef PLAT_HOST
/* a scenario's: `pg LINE [PART]` shows a line whatever its door, `at LINE [PART]` checks which is shown; the lines by their words, a space
 * as _ (BRK_SEQ), the kick's FX KICK_FX, the slots FX1 .. FX4. `trial 1`: every door filled with a stand-in that counts what it is asked
 * (its K1 and K2 turn, K3 waits, K4 has no card); `trial 2`: it takes PRESETS, ALGORITHM and the keys too; `trial 0`: the real ones;
 * `gone P`: the stand-in's part P is out of the row (99: none). `whset W V`, `whturn W D`: two short lists on a knob, 1 3 5 and 2 4, for
 * wheel_step (common.c); wh0, wh1 what they hold. A line by its number too, 0 .. `prows` - 1 */
static struct { uint8_t mode, gone; int v[14]; } tr;
static uint32_t tr_wh[2] = {1u, 2u};
enum { TR_N, TR_AT, TR_D, TR_IN, TR_LOAD, TR_DRAW, TR_WD, TR_WU, TR_BLACK, TR_CLEAR, TR_COPY, TR_ONOFF, TR_VIEW, TR_PA };
static int tr_here(uint32_t p) { return p != tr.gone; }
static void tr_in(uint32_t p) { tr.v[TR_IN] = tr.v[TR_IN] / 100 * 100 + 100 + (int)p; }   /* (how many times, then the part) */
static const char *tr_name(uint32_t p, uint32_t k) { static const char *const N[4] = {"ONE", "TWO", "WAITS", 0}; (void)p; return N[k]; }
static void tr_value(uint32_t p, uint32_t k, char *t) { int_text((int32_t)(p * 10u + k), t); }
static float tr_norm(uint32_t p, uint32_t k) { (void)p; return k ? -1.0f : 0.5f; }
static const char *tr_wait(uint32_t p, uint32_t k) { (void)p; return k == 2u ? "TRIAL FIRST" : nh(k == 1u ? "TRIAL IS OFF" : 0); }   /* (K3 refused, K2 not heard) */
static void tr_turn(uint32_t p, uint32_t k, int32_t d) { tr.v[TR_N]++; tr.v[TR_AT] = (int)(p * 10u + k); tr.v[TR_D] += d; }
static int tr_presets(int32_t d) { tr.v[TR_PA] += d; return tr.mode == 2u; }
static int tr_algo(int32_t d) { tr.v[TR_PA] += 100 * d; return tr.mode == 2u; }
static int tr_white(uint32_t i, uint32_t down)
{
    if (tr.mode != 2u || i == PG_ASK)
        return tr.mode == 2u;
    tr.v[down ? TR_WD : TR_WU] |= 1 << i;
    return 1;
}
static uint32_t tr_lit(const brk_status_t *st) { (void)st; return 1u | 2u << 16 | 4u | 4u << 16; }
static int tr_black(uint32_t i) { tr.v[TR_BLACK] = (int)i + 1; return tr.mode == 2u; }
static int tr_clear(void) { return ++tr.v[TR_CLEAR]; }
static int tr_copy(void) { return ++tr.v[TR_COPY]; }
static int tr_onoff(void) { return ++tr.v[TR_ONOFF]; }
static int tr_view(void) { return ++tr.v[TR_VIEW]; }
static void tr_load(void) { tr.v[TR_LOAD]++; }
static void tr_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t y, n;
    (void)st, (void)now;
    for (y = pg_top(); y < pg_end(); y += n) {
        n = pg_end() - y < 60u ? pg_end() - y : 60u;
        cv_begin(240, n, C_BLOCK);
        cv_put(y);
    }
    tr.v[TR_DRAW]++;
}
static const page_t TR_DOOR = {.here = tr_here, .in = tr_in, .name = tr_name, .value = tr_value, .norm = tr_norm, .wait = tr_wait,
    .turn = tr_turn, .presets = tr_presets, .algo = tr_algo, .white = tr_white, .lit = tr_lit, .black = tr_black, .clear = tr_clear,
    .copy = tr_copy, .onoff = tr_onoff, .view = tr_view, .load = tr_load, .draw = tr_draw};
static uint32_t pg_find(const char *w)   /* (the line a scenario names, PG_NONE: none) */
{
    uint32_t r;
    char t[16];
    if (w[0] >= '0' && w[0] <= '9')
        return (uint32_t)atoi(w) < ROWS ? (uint32_t)atoi(w) : PG_NONE;
    for (r = 0; r < ROWS; r++) {
        uint32_t i;
        t[0] = 0;
        if (r >= R_FX && r < R_FX + 4u)
            snprintf(t, sizeof t, "FX%u", r - R_FX + 1u);
        else
            snprintf(t, sizeof t, "%s%s", r > R_SQ && r < R_SQ + 6u ? "SQ_" : "", r == R_KFX ? "KICK_FX" : ROW[r].tab);
        for (i = 0; t[i]; i++)
            t[i] = t[i] == ' ' ? '_' : t[i];
        if (!strcmp(t, w))
            return r;
    }
    return PG_NONE;
}
/* `sum keep`, then `sum same WHAT`: not a byte of what is saved has moved since (the settings, the patterns, their steps, the kicks, the
 * drops, the MOTIONs, the kicks' FX); the first that has, printed. The kicks' loudness as AUTO GAIN hears it by itself, in silence
 * (kps old[3..5]), left out. tests/doors_alone.sh's */
static int sum_same(int keep, const char *what)
{
    static __typeof__(kls) k;
    static const struct { const char *n; const void *p; uint32_t len; } S[8] = {
        {"set", &set, sizeof set}, {"kls", &k, sizeof k}, {"kx2", &kx2, sizeof kx2}, {"pats", &pats, sizeof pats},
        {"steps", &steps, sizeof steps}, {"kmo", &kmo, sizeof kmo}, {"dx", &dx, sizeof dx}, {"kfxm", &kfxm, sizeof kfxm}};
    static uint8_t was[8][32768];
    uint32_t i, j;
    int bad = 0;
    k = kls;
    for (i = 0; i < KICK_MEMS; i++)
        memset(k.s.kps[i].old + 3, 0, 3u);
    for (i = 0; i < 8u; i++) {
        const uint8_t *v = S[i].p;
        uint32_t n = S[i].len < sizeof was[0] ? S[i].len : sizeof was[0];
        for (j = 0; !keep && j < n && v[j] == was[i][j]; j++)
            ;
        if (!keep && j < n) {
            printf("FAIL sum same %s: %s byte %u, %u then %u\n", what, S[i].n, j, was[i][j], v[j]);
            bad = 1;
        }
        memcpy(was[i], v, n);
    }
    if (!keep && !bad)
        printf("  ok sum same %s\n", what);
    return bad;
}
static int pg_cmd(const char *cmd, const char *a, const char *b)
{
    uint32_t r, p;
    if (!strcmp(cmd, "trial")) {
        memset(&tr, 0, sizeof tr);
        tr.mode = (uint8_t)atoi(a);
        tr.gone = 99u;
        pg_trial = tr.mode ? &TR_DOOR : 0;
#if !defined(PLAT_WEB) && !LB_BIG       /* (common.c's framing check: neither in the browser's build) */
        lc_trial = tr.mode;              /* (the framing check: a page of its own is still to be looked at) */
#endif
        ui.pgr = 0u;
        ui.redraw = RG_ALL;
        return 1;
    }
    if (!strcmp(cmd, "whset") || !strcmp(cmd, "whturn")) {
        static const uint8_t WL[2][3] = {{1, 3, 5}, {2, 4}};
        uint32_t w = (uint32_t)atoi(a) & 1u;
        tr_wh[w] = cmd[2] == 's' ? (uint32_t)atoi(b) : wheel_step(tr_wh[w], atoi(b), WL[w], 3u - w);
        return 1;
    }
    if (!strcmp(cmd, "sum")) {
        host_fails += sum_same(!strcmp(a, "keep"), b);
        return 1;
    }
    if (!strcmp(cmd, "cards")) {         /* cards: the four of the page shown (rule 1): a name, drawn with its value since `texts`; or none,
                                          * and the knob turned moves nothing that is saved */
        uint32_t k, bad = 0u;
        printf("     cards");
        for (k = 0; k < 4u; k++) {
            const char *n = knob_name((int)k);
            char v[32] = "";
            if (n[0])
                knob_value((int)k, v);
            printf(" | %s %s", n[0] ? n : "-", v);
#if !defined(PLAT_WEB) && !LB_BIG       /* (as above) */
            bad |= n[0] && (!strstr(lc_txt, n) || !v[0] || !strstr(lc_txt, v)) ? 1u << k : 0u;
#endif
        }
        printf("\n");
        sum_same(1, "");
        for (k = 0; k < 4u; k++)
            if (!knob_name((int)k)[0]) {
                enc_one(EN_K1 + (int)k, 1, 0u);
                if (sum_same(0, "CARD"))
                    bad |= 16u << k;
            }
        host_fails += bad != 0u;
        printf("%s cards (%u)\n", bad ? "FAIL" : "  ok", bad);
        return 1;
    }
    if (!strcmp(cmd, "turnall")) {       /* turnall [LINE|* [N|EARS]]: A KNOB TURNS (25 Dec 2026): every card of every page (of that line), the FM-1 as it is, each
                                          * turned both ways from there: what is saved moves, or what the cards show; or its door's words refuse it, printed,
                                          * and nothing moves; not heard, the header says it, in its two lines' width, and
                                          * a KICK's is the same to the ear, sample for sample (kp_ear); N: so many refused, no more; EARS: a KICK's that change nothing to it and say
                                          * nothing are printed. Every setting is put back */
        static __typeof__(ui) u;
        const uint8_t solo = klab_solo;
        uint32_t q, k, m, n = 0u, nh_n = 0u, no = 0u, bad = 0u, at = mr_at, one = a[0] && a[0] != '*', many = b[0] >= '0' && b[0] <= '9';
        u = ui;
        kp_keep();
        for (r = one ? pg_find(a) : 0u; r < ROWS; r = one ? ROWS : r + 1u)
            for (q = m = 0u; pg_door(r) && q < ROW[r].n; m = ROW[r].door == D_KP && ROW[r].first + q == KD_MORE && m + 1u < MR_N ? m + 1u : 0u, q += !m)
                for (k = 0; k < 4u; k++) {
                    const page_t *x = pg_door(r);
                    const char *w, *c;
                    char v[2][4][32];
                    uint32_t ok = 0u, j, ear = 0u, deaf = 0u;
                    int d, hint;
                    p = ROW[r].first + q;
                    if ((x->here && !x->here(p)) || !x->name || !x->turn)
                        continue;
                    pg_go(r, p);
                    if (ROW[r].door == D_KP && p == KD_MORE)
                        mr_at = (uint8_t)m;
                    if (!(c = x->name(p, k)) || !c[0])
                        continue;
                    n++;
                    w = page_why(k);
                    hint = nh_is(w);
                    if ((hint || (b[0] && !many)) && ROW[r].door == D_KP)
                        deaf = 1u, ear = kp_ear();
                    as_foc = (uint8_t)k;
                    as_lock_t = 0u;          /* (KNOBS' first detent lights the knob) */
                    for (j = 0; j < 4u; j++)
                        v[0][j][0] = 0, knob_value((int)j, v[0][j]);
                    for (d = 1; d >= -1; d -= 2) {
                        uint32_t f;
                        for (f = 0; f < 6u && !ok; f++) {   /* (a list may ask for a few detents) */
                            enc_one(EN_K1 + (int)k, d, 0u);
                            for (j = 0; j < 4u; j++)
                                v[1][j][0] = 0, knob_value((int)j, v[1][j]);
                            ok |= kp_moved() || pg_part() != p ? 1u : 0u;
                            if (nh_is(page_why(k)) && !as_lock_t && (strncmp(head_l[1], NOT_HEARD, sizeof NOT_HEARD - 1u) ||
                                w_xs(head_l[0]) > 212 || w_xs(head_l[1]) > 212)) {
                                bad++;
                                printf("  turnall: the header: %s / %s\n", head_l[0], head_l[1]);
                            }
                            if (deaf && kp_ear() != ear)
                                deaf = 0u;
                            if (hint && ROW[r].door == D_KP && nh_is(page_why(k)) && !deaf) {
                                bad++;
                                printf("  turnall %s %u%s%s K%u %s=%s: IT IS HEARD, %s\n", ROW[r].tab, q, p == KD_MORE ? " " : "", p == KD_MORE ? MR_NAME[m] : "", k + 1u, c, v[1][k], w);
                            }
                            for (j = 0; j < 4u; j++)
                                ok |= strcmp(v[0][j], v[1][j]) != 0;
                        }
                        kp_back();
                        klab_solo = solo;    /* (STACK's SOLO isn't saved) */
                        pg_go(r, p);
                        if (ROW[r].door == D_KP && p == KD_MORE)
                            mr_at = (uint8_t)m;
                    }
                    if (deaf && !hint && ok)
                        printf("  silent %s %u%s%s K%u %s=%s (%u.%u)\n", ROW[r].tab, q, p == KD_MORE ? " " : "", p == KD_MORE ? MR_NAME[m] : "", k + 1u, c, v[0][k],
                               kp_addr(p, k) >> 2, (kp_addr(p, k) & 3u) + 1u);
                    nh_n += hint != 0;
                    no += w && !hint && !(ROW[r].door == D_KP && kp_addr(p, k) == K_(47, 2));   /* (SYSTEM's, the CUSTOMs' own: N is for both) */
                    if ((w && !hint) == ok) {
                        bad++;
                        printf("  turnall %s %u%s%s K%u %s=%s: %s%s\n", ROW[r].tab ? ROW[r].tab : "FX", q, p == KD_MORE && ROW[r].door == D_KP ? " " : "",
                               p == KD_MORE && ROW[r].door == D_KP ? MR_NAME[m] : "", k + 1u, c, v[0][k], ok ? "moves, though refused: " : "nothing moves", ok ? w : "");
                    } else if (w && !hint)
                        printf("  .. %s %u K%u %s=%s refused: %s\n", ROW[r].tab ? ROW[r].tab : "FX", q, k + 1u, c, v[0][k], w);
                }
        kp_back();
        ui = u;
        mr_at = (uint8_t)at;
        changed();
        kick_send();
        bad += many && no != (uint32_t)atoi(b);
        host_fails += bad != 0u || !n;
        printf("%s turnall %s: %u cards, %u not heard, %u refused%s%s, %u wrong\n", bad || !n ? "FAIL" : "  ok", a, n, nh_n, no, many ? " of " : "", many ? b : "", bad);
        return 1;
    }
    if (!strcmp(cmd, "gone")) {
        tr.gone = (uint8_t)atoi(a);
        return 1;
    }
    if (strcmp(cmd, "pg") && strcmp(cmd, "at"))
        return 0;
    r = pg_find(a);
    if (r == PG_NONE) {
        printf("FAIL %s: no line %s\n", cmd, a);
        host_fails++;
        return 1;
    }
    p = !strcmp(b, "LAST") ? (uint32_t)ROW[r].first + ROW[r].n - 1u : b[0] ? ROW[r].first + (uint32_t)atoi(b) : PG_LEFT;
    if (cmd[0] == 'p')
        pg_go(r, p);
    else {
        uint32_t q, s = pg_at(&q);
        int bad = s != r || (p != PG_LEFT && q != p);
        host_fails += bad;
        printf("%s at %s %s: line %u, part %u\n", bad ? "FAIL" : "  ok", a, b, s, s < ROWS ? q - ROW[s].first : 0u);
    }
    return 1;
}
static int pg_probe(const char *name, int *v)
{
    static const char *const N[14] = {"tn", "tat", "td", "tin", "tload", "tdraw", "twd", "twu", "tblack", "tclear", "tcopy", "tonoff",
                                      "tview", "tpa"};
    uint32_t i;
    for (i = 0; i < 14u; i++)
        if (!strcmp(name, N[i]))
            return *v = tr.v[i], 1;
    if (!strcmp(name, "wh0") || !strcmp(name, "wh1"))
        return *v = (int)tr_wh[name[2] - '0'], 1;
    if (!strcmp(name, "chip") || !strcmp(name, "chips"))   /* (the lower row as it was last drawn, looked at once) */
        return *v = name[4] ? pg_litn : pg_lit, name[4] ? (pg_litn = 0) : (pg_lit = -1), 1;
    if (!strcmp(name, "heard"))
        return *v = hear_n, hear_n = 0, 1;
    {                                    /* (a line in the cards' place, a title in the header; the line shown and its part there; the
                                          * picture's first row, the one after its last; a drop's strobe on the lights) */
        static const char *const M[8] = {"footsay", "title", "prow", "ppart", "ptop", "pend", "strobe", "prows"};
        uint32_t p, r = pg_at(&p);
        const int a[8] = {foot_l != 0, head_ttl && plat_ms() < head_until, (int)r, (int)(r < ROWS ? p - ROW[r].first : 0u), (int)pg_top(),
                          (int)pg_end(), ui.drop_t != 0u, (int)ROWS};
        for (i = 0; i < 8u; i++)
            if (!strcmp(name, M[i]))
                return *v = a[i], 1;
    }
    return 0;
}
#endif
