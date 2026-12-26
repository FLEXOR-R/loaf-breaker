/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: ARP's KNOBS: what SEL + K1-K4, REC + K1-K4 and HOME's K4 turn. (Part of app.c's unity: included by track.c, where this code
 * was until 24 Dec 2026.) */

/* (0.9.85, FLEXOR: "dans ARP un nouvel onglet Knob assign"; 0.9.86: "voir beaucoup plus facilement les options ... pas de menu diving"; 24 Dec
 * 2026, one tab for ASSIGN, REC ASN and HOME K4, its parts.) SEL's four are each kick's own (set.selk_*, set2.skx), REC's (app.c rl_at) and
 * HOME's K4 one for the twenty. K1-K4: that knob's function, the next in AS_ORD, stopping at its ends; HOME K4: K1 */
#if LB_NOKICK                             /* (LOAF BREAKER BREAK v2: HOME's three alone) */
static const uint8_t AS_ORD[] = {30u, 28u, 18u};
#else
static const uint8_t AS_ORD[] = {3u, 1u, 5u, 21u, 4u, 6u, 7u, 8u,            /* (DIST: DISTO, SCREAM, DRIVE, SUB DRIVE, DISTO's four) */
                                 17u, 10u, 15u, 16u, 19u, 13u, 11u, 12u, 14u, 20u,   /* (SHAPE) */
                                 22u, 25u, 31u, 23u, 26u, 32u, 24u, 27u, 33u,   /* (PRE EQ: each band's gain, frequency, Q) */
                                 29u,                                        /* (XSUB's X FREQ) */
                                 30u, 28u, 18u                             /* (HOME, its K1-K3: GATE, BRK FLT, DRUM FLT) */
#if LB_KM2                                /* (22 Dec 2026: MAKE: TONE, COLOUR, AIR, ROLL SUB) */
                                 , 34u, 35u, 36u, 37u
#endif
                                 };
#endif
#define AS_N (sizeof AS_ORD / sizeof AS_ORD[0])
static uint8_t as_foc;                   /* (the knob touched last) */
static uint32_t kn_does(uint32_t p, uint32_t k)   /* what knob k turns on part p, 1 + SK_*; 0 (SEL +, REC +): what it turns without */
{
    return p == 2u ? 1u + home_k4() : p ? reck_fn(k) : sk_none(k) ? 0u : 1u + selk_fn(k);
}
static const char *kn_word(uint32_t f) { return f ? sk_short(f - 1u) : KY_ITS; }
static const char *kn_name(uint32_t p, uint32_t k)
{
    static const char *const N[9] = {"SEL + K1", "SEL + K2", "SEL + K3", "SEL + K4", "REC + K1", "REC + K2", "REC + K3", "REC + K4", "HOME K4"};
    return p < 2u ? N[p * 4u + k] : k ? 0 : N[8];
}
static void kn_value(uint32_t p, uint32_t k, char *t) { text_cat(t, kn_word(kn_does(p, k))); }
static void kn_put(uint32_t p, uint32_t k, uint32_t f)
{
    if (p == 1u)                         /* (0.9.93: REC + K's own bytes, app.c rl_at) */
        *rl_at(11u + k) = (uint8_t)f;
    else if (p)
        home_k4_set(f - 1u);
    else if (f)
        sk_give(k, f - 1u);
    else
        sk_code_set(k, SK_NO);
    changed();
}
/* (0.9.86, FLEXOR: "bouger un cran de knob pour faire bouger le knob surligné sur un autre ne fait pas bouger
 * l'assignation ... et se débloque au bout d'un temps pertinent"): a detent of a knob not lit only lights it; its
 * detents change its function AS_LOCK_MS after that, the rest of the same turn lost */
#define AS_LOCK_MS 400u
static uint32_t as_lock_t;
static void kn_turn(uint32_t p, uint32_t k, int32_t d)
{
    uint32_t now = plat_ms() | 1u, at = 0u, f = kn_does(p, k);
    if (p < 2u && k != as_foc) {         /* (another knob: lit, nothing changed) */
        as_foc = (uint8_t)k;
        as_lock_t = now;                 /* (never 0: | 1) */
    } else if (!as_lock_t || now - as_lock_t >= AS_LOCK_MS) {
        as_lock_t = 0u;
        while (f && at < AS_N && AS_ORD[at++] != f - 1u)
            ;                            /* (its place, 1 on; 0 none) */
        at = (uint32_t)clamp((int32_t)at + (d > 0 ? 1 : -1), p > 1u, (int32_t)AS_N);
        f = at ? 1u + AS_ORD[at - 1u] : 0u;
        kn_put(p, k, f);
    } else
        return;                          /* (just lit: the turn that lit it changes nothing) */
    app_say(kn_name(p, k), kn_word(f));
}
/* the picture: a tile a function, a family a row or more, its name on the left; those the knobs have lit and tagged with the knob's number, the
 * knob touched last's in full; and whose they are: this kick's, or the twenty's */
static uint32_t kn_cell(uint32_t at)     /* (AS_ORD's place, 1 on; 0 REC +'s ITS OWN: row * 4 + column) */
{
#if LB_NOKICK
    return at ? at - 1u : 3u;
#else
    return !at ? 35u : at <= 18u ? at - 1u : at <= 27u ? 20u + (at - 19u) / 3u * 4u + (at - 19u) % 3u : at == 28u ? 31u : at <= 31u ? at + 3u : at + 4u;
#endif
}
static void kn_draw(const brk_status_t *st, uint32_t now)
{
#if LB_NOKICK
    static const struct { const char *s; uint8_t r; } F[] = {{"HOME", 0u}};
#else
    static const struct { const char *s; uint8_t r; } F[] = {{"DIST", 0u}, {"SHAPE", 2u}, {"PRE EQ", 5u}, {"HOME", 8u}
#if LB_KM2
                                                             , {"MAKE", 9u}
#endif
                                                             };
#endif
    uint32_t p = pg_part(), band, i, k, n;
    char t[16];
    (void)st, (void)now;
    for (band = 0; band < 2u; band++) {  /* (64..118, 119..173) */
        cv_begin(240, 55, C_BLACK);
        cv_oy = -(int32_t)band * 55;
        for (i = 0; i < sizeof F / sizeof F[0]; i++)
            text_in(0, F[i].r * 11, 32, 10, F[i].s, i > 3u ? C_DUB : DR_COL[i], 0, 1);
        for (i = p > 1u; i <= AS_N; i++) {
            uint32_t c = kn_cell(i), f = i ? 1u + AS_ORD[i - 1u] : 0u, r = c >> 2;
            int32_t x = 32 + (int32_t)(c & 3u) * 52, y = (int32_t)r * 11, w = 51, m = 2;
            int on = 0;
            t[0] = 'K';
            for (n = 1u, k = 0; k < (p < 2u ? 4u : 1u); k++)
                if (kn_does(p, k) == f) {
                    t[n++] = (char)(p < 2u ? '1' + k : '4');
                    on |= p > 1u || k == as_foc ? 3 : 1;
                }
            t[n] = 0;
            for (k = 0; k < sizeof F / sizeof F[0] && F[k].r <= r; k++)
                ;
            cv_rect(on > 1 ? x - 1 : x, y, on > 1 ? w + 1 : w, 10, on > 1 ? C_HI : C_BLOCK);
            if (on && f)                 /* (its knob, or knobs: K1, K23) */
                m = 5 * (int32_t)n + 1;
            cv_rect(x, y, m, 10, on > 1 ? C_BLACK : on && f ? C_HI : !f ? C_GRAY : c == 31u ? DR_COL[0] : k > 4u ? C_DUB : DR_COL[k - 1u]);
            if (on && f)
                text_in(x - 1, y, m + 2, 10, t, on > 1 ? C_HI : C_BLACK, 0, 0);
            LC_LOOSE(r - 5u < 3u);       /* (a Q's tail is on its tile's last line) */
            text_in(x + m - 1, y, w - m + 2, 10, kn_word(f) + (r - 5u < 3u && !(c & 3u) ? 4 : 0), on > 1 ? C_BLACK : on ? C_WHITE : C_GRAY, 0, 0);   /* (PRE
                                          * EQ's nine without their PRE) */
            LC_LOOSE(0);
        }
        t[0] = 0;
        if (!p) {
            text_cat(t, "KICK ");
            int_text((int32_t)(set.kslot % KICK_MEMS) + 1, t + 5);
        }
        text_cat(t, p ? KN_ALL : KN_OWN);
        text_in(136, 44, 104, 10, t, C_WHITE, 0, 0);
        cv_oy = 0;
        cv_blit(0, 64u + band * 55u);
    }
}
static int kn_here(uint32_t p) { return p != 1u || rec_bk(); }   /* (REC + : while REC MODE gives it a layer) */
static const page_t KN_DOOR = {.say = KN_SAY, .part = KN_PART, .here = kn_here, .name = kn_name, .value = kn_value, .turn = kn_turn, .draw = kn_draw};
