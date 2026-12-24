/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: ARP › ASSIGN, REC ASN and HOME K4: a function given to a knob, in a list. (Part of app.c's unity: included by track.c, where
 * this code was until 24 Dec 2026.) */

/* ---- ARP › ASSIGN (0.9.85, FLEXOR: "dans ARP un nouvel onglet Knob assign ... avant motion"; KICK › MORE's kept as
 * it is; 0.9.86, FLEXOR: "une liste déroulante ... voir beaucoup plus facilement les options ... pas de menu diving"):
 * the four knobs on the left, the one touched last lit; on the right every function in a list by family, the knob's
 * own lit, the ones the other knobs have tagged with their number. K1-K4 move that knob a function on through the list
 * (this page's order, by family: KICK › MORE keeps SK_CODE's, the saved codes untouched), ALGORITHM the focused knob a
 * family on, PRESETS the styles and PRESET 1-4 ---- */
#if LB_NOKICK                             /* (LOAF BREAKER BREAK v2: HOME's three alone) */
#define AS_FAM 1u
static const char *const AS_FAM_NAME[AS_FAM] = {"HOME"};
static const uint8_t AS_ORD[] = {30u, 28u, 18u};
static const uint8_t AS_FAM_AT[AS_FAM] = {0u};
#define AS_N (sizeof AS_ORD / sizeof AS_ORD[0])
#else
#if LB_KM2                                /* (22 Dec 2026: MAKE: DARK / RAW, COLOUR, AIR, ROLL SUB) */
#define AS_FAM 6u
static const char *const AS_FAM_NAME[AS_FAM] = {"DIST", "SHAPE", "PRE EQ", "XSUB", "HOME", "MAKE"};
#else
#define AS_FAM 5u
static const char *const AS_FAM_NAME[AS_FAM] = {"DIST", "SHAPE", "PRE EQ", "XSUB", "HOME"};
#endif
static const uint8_t AS_ORD[] = {3u, 1u, 5u, 21u, 4u, 6u, 7u, 8u,            /* (DIST: DISTO, SCREAM, DRIVE, SUB DRIVE, D+ ..) */
                                 17u, 10u, 15u, 16u, 19u, 13u, 11u, 12u, 14u, 20u,   /* (SHAPE) */
                                 22u, 25u, 31u, 23u, 26u, 32u, 24u, 27u, 33u,   /* (PRE EQ: each band's gain, frequency, Q) */
                                 29u,                                        /* (XSUB) */
                                 30u, 28u, 18u                             /* (HOME, its K1-K3: GATE, BRK FLT, DRUM FLT) */
#if LB_KM2
                                 , 34u, 35u, 36u, 37u
#endif
                                 };
#define AS_N (sizeof AS_ORD / sizeof AS_ORD[0])
static const uint8_t AS_FAM_AT[AS_FAM] = {0u, 8u, 18u, 27u, 28u
#if LB_KM2
                                          , 31u
#endif
                                          };   /* (each family's first place in AS_ORD) */
#endif
static uint8_t as_foc;                   /* (the knob touched last) */
static uint8_t as_rec;                   /* (0.9.93: ARP › REC ASN, the same page for REC + K1-K4: ovl.c sets it) */
#define AS_NONE 0xFFu                    /* (REC + K with no function: the knob as without REC) */
static uint32_t as_kf(uint32_t k)        /* (the knob's function on this page; REC's none: AS_NONE) */
{
    return as_rec ? (reck_fn(k) ? reck_fn(k) - 1u : AS_NONE) : selk_fn(k & 3u);
}
static const char *as_kname(uint32_t k) { return as_rec ? "REC + K" : "SEL + K"; }
static uint32_t as_at(uint32_t f)        /* a function's place in the list (one not there: 0) */
{
    uint32_t i;
    for (i = 0; i < AS_N; i++)
        if (AS_ORD[i] == f)
            return i;
    return 0u;
}
static uint32_t as_fam(uint32_t at)
{
    uint32_t g = AS_FAM - 1u;
    while (g && at < AS_FAM_AT[g])
        g--;
    return g;
}
static int32_t as_cur(uint32_t k)        /* (its place in the list; REC's none: -1) */
{
    uint32_t f = as_kf(k);
    return f == AS_NONE ? -1 : (int32_t)as_at(f);
}
static void as_set(uint32_t kn, int32_t at)   /* knob kn to the list's place at (REC's: -1 none) */
{
    uint32_t c, f = AS_ORD[(uint32_t)(at < 0 ? 0 : at) % AS_N];
    char n[12];
    n[0] = 0;
    text_cat(n, as_kname(kn));
    if (as_rec)                          /* (0.9.93: REC + K's own bytes, app.c rl_at) */
        *rl_at(11u + (kn & 3u)) = (uint8_t)(at < 0 ? 0u : 1u + f);
    else {
        for (c = 0; c < SK_CODES && SK_CODE[c] != f; c++)
            ;
        sk_code_set(kn & 3u, c + 1u);
    }
    n[7] = (char)('1' + (kn & 3u));
    n[8] = 0;
    app_say(n, at < 0 ? "NONE" : SK_NAME[f % SK_N]);
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void as_value(int i, char *t)
{
    uint32_t f = as_kf((uint32_t)i & 3u);
    t[0] = 0;
    text_cat(t, f == AS_NONE ? "-" : sk_short(f));
}
/* (0.9.86, FLEXOR: "bouger un cran de knob pour faire bouger le knob surligné sur un autre ne fait pas bouger
 * l'assignation ... et se débloque au bout d'un temps pertinent"): a detent of a knob not lit only lights it; its
 * detents change its function AS_LOCK_MS after that, the rest of the same turn lost */
#define AS_LOCK_MS 400u
static uint32_t as_lock_t;
static void as_turn(int i, int32_t d)    /* K1-K4: that knob a function on (or back) through the list, stopping at its ends */
{
    uint32_t now = plat_ms() | 1u;       /* (odd, as as_lock_t: main.c app_frame) */
    if ((uint32_t)(i & 3) != as_foc) {   /* (another knob: lit, nothing changed) */
        char n[12];
        n[0] = 0;
        text_cat(n, as_kname(0u));
        as_foc = (uint8_t)(i & 3);
        as_lock_t = now | 1u;
        n[7] = (char)('1' + as_foc);
        n[8] = 0;
        app_say(n, as_kf(as_foc) == AS_NONE ? "NONE" : SK_NAME[as_kf(as_foc) % SK_N]);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (as_lock_t && now - as_lock_t < AS_LOCK_MS)
        return;                          /* (just lit: the turn that lit it changes nothing) */
    as_lock_t = 0u;
    as_set(as_foc, clamp(as_cur(as_foc) + (d > 0 ? 1 : -1), as_rec ? -1 : 0, (int32_t)AS_N - 1));
}
static void as_fam_turn(int32_t d)       /* ALGORITHM: the focused knob to the next family's first (or the one before) */
{
    int32_t c = as_cur(as_foc), g = (c < 0 ? -1 : (int32_t)as_fam((uint32_t)c)) + (d > 0 ? 1 : -1);
    as_set(as_foc, g < 0 && as_rec ? -1 : (int32_t)AS_FAM_AT[clamp(g, 0, (int32_t)AS_FAM - 1)]);
}
static void draw_list(int hk);
static void draw_assign(void) { draw_list(0); }
/* ---- ARP › HOME K4 (0.9.86, FLEXOR: "un onglet K4 dans arp pour assigner au K4 sur la page HOME un Knob assign en
 * particulier"): the same list, HOME's K4 its function (home_k4); K1-K4 a place on, ALGORITHM a family on ---- */
static void hk_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, LB_NOKICK && !sk_brk(home_k4()) ? "-" : home_k4() == 10u ? "SUB DECAY" : sk_short(home_k4()));
}
static void hk_turn(int i, int32_t d)
{
    (void)i;
    home_k4_set(AS_ORD[clamp((int32_t)as_at(home_k4()) + (d > 0 ? 1 : -1), 0, (int32_t)AS_N - 1)]);
    app_say("HOME K4", home_k4() == 10u ? "SUB DECAY" : SK_NAME[home_k4() % SK_N]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void hk_fam_turn(int32_t d)
{
    int32_t g = (int32_t)as_fam(as_at(home_k4())) + (d > 0 ? 1 : -1);
    home_k4_set(AS_ORD[AS_FAM_AT[clamp(g, 0, (int32_t)AS_FAM - 1)]]);
    app_say("HOME K4", SK_NAME[home_k4() % SK_N]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void draw_hk4(void) { draw_list(1); }
static void draw_list(int hk)
{
    int32_t cur = hk ? (int32_t)as_at(home_k4()) : as_cur(as_foc);
    uint32_t band, k, r, top;
    char t[16];
    top = cur < 2 ? 0u : (uint32_t)cur - 2u;   /* (the list's six rows, the knob's own the third when it can: over the lower row) */
    if (top > AS_N - 6u)
        top = AS_N - 6u;
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 43, C_BLACK);
        if (hk) {                        /* (left: HOME's K4, one card the height of the list) */
            uint32_t f = home_k4();
            int32_t y = -(int32_t)band * 43;
            cv_rect(0, y, 92, 84, C_BLOCK_HI);
            cv_text(3, y + 3, &FONT_T, "HOME", C_BLACK);
            cv_text(3, y + 14, &FONT_XS, "K4", C_BLACK);
            cv_text(3, y + 32, &FONT_XS, f == 10u ? "SUB DECAY" : sk_short(f), C_BLACK);
            selk_value(f, 0, t);
            cv_text(3, y + 50, &FONT_XS, t, C_WHITE);
            cv_rect(3, y + 74, 86, 4, C_BLACK);
            cv_rect(3, y + 74, (int32_t)(sk_norm(f, 0) * 86.0f + 0.5f), 4, C_WHITE);
        }
        for (k = band * 2u; !hk && k < band * 2u + 2u; k++) {   /* (left: the four knobs) */
            int32_t y = (int32_t)(k % 2u) * 21;
            int on = k == as_foc;
            uint32_t f = as_kf(k);
            cv_rect(0, y, 92, 20, on ? C_BLOCK_HI : C_BLOCK);
            t[0] = 0;
            text_cat(t, as_kname(k));
            int_text((int32_t)k + 1, t + 7);
            text_in(1, y, 58, 9, t, on ? C_BLACK : C_DIM, 0, 1);   /* (15 Dec 2026: each line in its band, on its ink) */
            text_in(1, y + 9, 88, 11, f == AS_NONE ? "-" : sk_short(f), on ? C_BLACK : C_WHITE, 1, 1);
            cv_rect(60, y + 4, 29, 2, on ? C_BLACK : C_LINE);   /* (its value's bar) */
            if (f != AS_NONE)
                cv_rect(60, y + 4, (int32_t)(sk_norm(f, 0) * 29.0f + 0.5f), 2, on ? C_WHITE : C_HI);
        }
        for (r = band * 3u; r < band * 3u + 3u; r++) {   /* (right: the list, 14 rows each) */
            uint32_t at = top + r, f = AS_ORD[at], g = as_fam(at), j;
            int32_t y = (int32_t)(r % 3u) * 14;
            int on = (int32_t)at == cur;
            uint16_t fc = (g & 1u) ? C_WHITE : C_AMB;   /* (0.9.86, FLEXOR: "des délimitations pleines pour toutes les
                                          * tuiles", the families' names alternating in colour: every row a full tile,
                                          * a stripe of its family's colour on its left) */
            cv_rect(95, y, 145, 13, on ? C_HI : C_BLOCK);
            cv_rect(95, y, 2, 13, on ? C_BLACK : fc);
            if (at == AS_FAM_AT[g] || r == 0u)   /* (a family's first, and the list's top row: its name) */
                text_in(97, y, 36, 13, AS_FAM_NAME[g], on ? C_BLACK : fc, 0, 1);
            text_in(132, y, 88, 13, SK_NAME[f % SK_N], on ? C_BLACK : C_WHITE, 1, 1);
            for (j = 0; j < 4u; j++)     /* (the other knobs that have it) */
                if ((hk || j != as_foc) && as_kf(j) == f) {
                    t[0] = 'K';
                    t[1] = (char)('1' + j);
                    t[2] = 0;
                    text_in(222, y, 16, 13, t, on ? C_BLACK : C_HI, 0, 0);
                }
        }
        cv_blit(0, 88u + band * 43u);
    }
}

/* its door (ui/page.h), empty: today's code answers. S5's to fill */
static const page_t KN_DOOR = {0};
