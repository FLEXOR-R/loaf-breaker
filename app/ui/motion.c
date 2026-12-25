/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: MOTION and M SET: the knobs' turns recorded and played (app.c motion_t). (Part of app.c's unity: included by track.c, where
 * this code was until 24 Dec 2026.) */

/* ---- MOTION (0.9.85, a TEST, FLEXOR, from issue #5; app.c motion_t): ARP's MOTION tab. REC on and the FM-1 playing,
 * SEL + K1..K4 turned write their function's place into the pattern's motion at the step playing (its lane takes the
 * function: another one there, the lane cleared first); playing, each step that holds one puts the function there
 * (the steps between hold it). Each pattern its motion (K1, M SET's K1 LENGTH the same): OFF, M1-M4 (64 steps), M1+M2,
 * M3+M4 (128), M1>M4 (256: 0.9.86, FLEXOR: "un rec qui rec de M1 à M4 pour que tous les M s'enchaînent ... 256 steps
 * propre et on time"): the place the engine's own count (st.pat_pos, or play_pos: M SET's RESTART), never a count of
 * the frames'. REC (K2) never saved; K3 the lane, ALL; K4 five detents right CLEAR it (the whole chain's). A pattern
 * without one gets the first free motion as REC writes. M SET (0.9.86): K1 LENGTH, K2 RESTART (PATTERN: at PLAY and at
 * each pattern; PLAY: at PLAY alone, on across patterns), K3 REC MODE (TOUCH: the steps turned; LATCH: a lane touched
 * written each step until REC goes off or PLAY stops), K4 COPY (left the pair, five right copy); motion_t rsv[0]:
 * MO_SET_TAG | bit 0 RESTART PLAY, bit 1 LATCH, bit 2 the MOT key's off. ---- */
#define MO_KINDS 15u                     /* (codes, as saved: 0 OFF, 1..4 M1..M4, 5 M1+M2, 6 M3+M4, 7 M1>M4; 0.9.99: 8..11
                                          * M5..M8, 12 M5+M6, 13 M7+M8, 14 M5>M8; turned in MO_ORD's order) */
static const uint8_t MO_ORD[MO_KINDS] = {0u, 1u, 2u, 3u, 4u, 8u, 9u, 10u, 11u, 5u, 6u, 12u, 13u, 7u, 14u};
static uint32_t mo_code(uint32_t m) { return m <= 4u ? m : m + 3u; }   /* (motion m, 1..8: its code alone) */
static int mo_chain(uint32_t k) { return (k >= 5u && k <= 7u) || k >= 12u; }
#define MO_SET_TAG 0x50u
static uint8_t mo_arm, mo_lane;          /* (REC; the lane K3 shows, MO_LANES: ALL) */
static int32_t mo_last = -1;             /* (the place put last) */
static uint32_t mo_hand[MO_LANES];       /* (when the hand last turned each lane: its playing waits 400 ms) */
static uint8_t mo_latched;               /* (LATCH: the lanes touched since REC went on) */
#define MO_CLR_N 5u                      /* (FLEXOR: "un clear avec 5x turn": K4 five detents right, within 2 s of each
                                          * other, clears; left, or a pause, starts the count again) */
static uint8_t mo_clr_n, mo_cp;          /* (and COPY's: its count, the pair, 0..55) */
static uint32_t mo_clr_t;
static uint32_t mo_set(void) { return (mo.rsv[0] & 0xF8u) == MO_SET_TAG ? mo.rsv[0] & 7u : 0u; }
static void mo_set_put(uint32_t v) { mo.rsv[0] = (uint8_t)(MO_SET_TAG | (v & 7u)); set_dirty = 1u; }
static int mo_off(void) { return (mo_set() & 4u) != 0u; }   /* (the MOT key: the motions not played) */
static uint32_t mo_of(void)              /* the pattern's kind: 0 OFF, 1..7 */
{
    uint32_t k = mo.pat[pat_cur() % NPAT_ALL];
    return k < MO_KINDS ? k : 0u;
}
static uint32_t mo_base(uint32_t k)
{
    static const uint8_t B[MO_KINDS] = {0u, 0u, 1u, 2u, 3u, 0u, 2u, 0u, 4u, 5u, 6u, 7u, 4u, 6u, 4u};
    return B[k % MO_KINDS];
}
static uint32_t mo_len(uint32_t k) { return k == 5u || k == 6u || k == 12u || k == 13u ? 128u : k == 7u || k == 14u ? 256u : 64u; }
static int32_t mo_pos(const brk_status_t *st)   /* the place in the pattern's motion, -1 none */
{
    uint32_t p = mo_set() & 1u ? st->play_pos : st->pat_pos;
    if (!st->playing || p == 0xFFFFu || !mo_of())
        return -1;
    return (int32_t)(p % mo_len(mo_of()));
}
static uint32_t mo_cur(void)             /* the motion (1..8) the page shows and REC writes: the one playing, 0 none */
{
    brk_status_t st;
    int32_t p;
    if (!mo_of())
        return 0u;
    brk_status(&st);
    p = mo_pos(&st);
    return mo_base(mo_of()) + (p < 0 ? 0u : (uint32_t)p / MO_STEPS) + 1u;
}
static int mo_used(uint32_t m)
{
    uint32_t k;
    for (k = 0; k < MO_LANES; k++)
        if (mo.fn[m][k])
            return 1;
    return 0;
}
#ifdef PLAT_HOST
static uint8_t mo_show;                  /* (the simulator's motab 1: the tabs there with none recorded, to record a first one) */
#else
#define mo_show 0u
#endif
static int mo_here(void)                 /* (24 Dec 2026, LAY_MO_TAB) MOTION's tab is in ARP's row while a motion holds a lane or REC is on:
                                          * whoever has recorded one has its page, nobody else a page that does nothing for them */
{
    uint32_t m;
    if (LB_CUT_MOTION)
        return 0;
    if (!LAY_MO_TAB || mo_show || mo_arm)
        return 1;
    for (m = 0; m < MO_N; m++)
        if (mo_used(m))
            return 1;
    return 0;
}
static void mo_clear(uint32_t m, uint32_t k)   /* (a lane, or MO_LANES: all four) */
{
    uint32_t j;
    for (j = 0; j < MO_LANES; j++)
        if (k >= MO_LANES || j == k) {
            mo.fn[m][j] = 0u;
            memset(mo.v[m][j], MO_NONE, MO_STEPS);
        }
}
static void mo_put(uint32_t f, float want)   /* a function to a place (0..1), quietly */
{
    if (f == 18u) {                      /* (DRUM FLT and BRK FLT: straight there, nothing said) */
        set.kick_dj = (int8_t)clamp((int32_t)(want * 200.0f + 0.5f) - 100, -100, 100);
        changed();
    } else if (f == SK_BFLT) {
        set.fx.dj = want * 2.0f - 1.0f;
        changed();
    } else
        sk_set_norm(f, want);
}
static void mo_write(uint32_t m, uint32_t kn, uint32_t step)   /* lane kn of motion m (0..3) at a step: SEL + K's now */
{
    uint32_t f = selk_fn(kn & 3u);
    if (mo.fn[m][kn] != f + 1u) {        /* (another function there: the lane cleared, this one's) */
        mo_clear(m, kn);
        mo.fn[m][kn] = (uint8_t)(f + 1u);
    }
    mo.v[m][kn][step % MO_STEPS] = (uint8_t)(sk_norm(f, 0) * 254.0f + 0.5f);
    set_dirty = 1u;
}
static void mo_rec(uint32_t kn)          /* SEL + K(kn + 1) turned: written, REC on and playing */
{
    brk_status_t st;
    uint32_t m, j;
    int32_t p;
    brk_status(&st);
    if (!mo_arm || !st.playing || st.bar64 < 0)
        return;
    if (!mo_of()) {                      /* (none yet: the first motion no pattern uses and empty, or M1) */
        for (m = 1u; m <= MO_N; m++) {
            for (j = 0; j < NPAT_ALL && mo.pat[j] != mo_code(m); j++)
                ;
            if (j == NPAT_ALL && !mo_used(m - 1u))
                break;
        }
        mo.pat[pat_cur() % NPAT_ALL] = (uint8_t)mo_code(m > MO_N ? 1u : m);
    }
    p = mo_pos(&st);
    if (p < 0)
        return;
    kn &= 3u;
    m = mo_base(mo_of()) + (uint32_t)p / MO_STEPS;
    mo_write(m, kn, (uint32_t)p);
    mo_hand[kn] = plat_ms() | 1u;
    mo_latched |= (uint8_t)(1u << kn);
    if (ui.page == PG_OVL && ui.opage >= 5u)
        ui.redraw |= RG_BLOCKS;
}
static void mo_frame(const brk_status_t *st)   /* each frame: a new step, the pattern's motion played there */
{
    uint32_t k, now = plat_ms() | 1u, m, s;   /* (odd, as mo_hand: main.c app_frame) */
    int32_t p = mo_pos(st);
    if (!mo_arm || !st->playing)
        mo_latched = 0u;                 /* (LATCH: until REC goes off or PLAY stops) */
    if (p == mo_last)
        return;
    mo_last = p;
    if (ui.page == PG_OVL && ui.opage >= 5u)
        ui.redraw |= RG_BLOCKS;          /* (its playhead) */
    if (p < 0)
        return;
    m = mo_base(mo_of()) + (uint32_t)p / MO_STEPS;
    s = (uint32_t)p % MO_STEPS;
    for (k = 0; k < MO_LANES; k++) {
        uint32_t f = mo.fn[m][k], v = mo.v[m][k][s];
        if (mo_arm && mo_set() & 2u && mo_latched >> k & 1u) {   /* (LATCH: written each step, not played) */
            mo_write(m, k, s);
            continue;
        }
        if (mo_off() || !f || f > SK_N || v == MO_NONE || (mo_hand[k] && now - mo_hand[k] < 400u))
            continue;
        mo_put(f - 1u, (float)v * (1.0f / 254.0f));
    }
}
static const char *const MO_KIND_NAME[MO_KINDS] = {"OFF", "M1", "M2", "M3", "M4", "M1+M2", "M3+M4", "M1>M4",
                                                   "M5", "M6", "M7", "M8", "M5+M6", "M7+M8", "M5>M8"};
static const char *const MO_KNOB[4] = {"MOTION", "REC", "LANE", "CLEAR"};
static void mo_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, MO_KIND_NAME[mo_of()]);
    else if (i == 1)
        text_cat(t, mo_arm ? "ON" : "OFF");
    else if (i == 2) {
        if (mo_lane >= MO_LANES)
            text_cat(t, "ALL");
        else {
            text_cat(t, "K");
            int_text((int32_t)mo_lane + 1, t + 1);
        }
    } else {
        if (mo_clr_n && plat_ms() - mo_clr_t < 2000u) {
            int_text((int32_t)(MO_CLR_N - mo_clr_n), t);
            text_cat(t, " MORE >");
        } else
            text_cat(t, "TURN 5X >");
    }
}
static void mo_turn(int i, int32_t d)
{
    char t[16];
    if (i == 0) {
        uint32_t o;
        for (o = 0; o < MO_KINDS && MO_ORD[o] != mo_of(); o++)
            ;
        o = (uint32_t)clamp((int32_t)(o % MO_KINDS) + (d > 0 ? 1 : -1), 0, (int32_t)MO_KINDS - 1);
        mo.pat[pat_cur() % NPAT_ALL] = MO_ORD[o];
        set_dirty = 1u;
    } else if (i == 1)
        mo_arm = d > 0;
    else if (i == 2)
        mo_lane = (uint8_t)clamp((int32_t)mo_lane + (d > 0 ? 1 : -1), 0, (int32_t)MO_LANES);
    else {
        uint32_t now = plat_ms();
        if (d < 0 || !mo_of() || now - mo_clr_t >= 2000u)
            mo_clr_n = 0u;
        mo_clr_t = now;
        if (d < 0 || !mo_of()) {
            ui.redraw |= RG_FOOT;
            return;
        }
        if (++mo_clr_n < MO_CLR_N) {     /* (not yet: how many more) */
            mo_value(3, t);
            app_say(mo_lane >= MO_LANES ? "CLEAR MOTION" : "CLEAR LANE", t);
            ui.redraw |= RG_FOOT;
            return;
        }
        mo_clr_n = 0u;
        {                                /* (the lane, or all, through the whole chain) */
            uint32_t m;
            for (m = 0; m < mo_len(mo_of()) / MO_STEPS; m++)
                mo_clear(mo_base(mo_of()) + m, mo_lane);
        }
        set_dirty = 1u;
        app_say(mo_lane >= MO_LANES ? "MOTION" : "LANE", "CLEARED");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    mo_value(i, t);
    app_say(i == 0 ? "PATTERN'S MOTION" : i == 1 ? "MOTION REC" : "LANE", t);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* the page: its four lanes, 21 rows each (the foot says the motion and REC): each lane's knob and function on the
 * left (the lane K3 picks lit), its 64 steps (a bar where one is written, the value held faint after it), the step
 * playing */
static void draw_motion(const brk_status_t *st)
{
    uint32_t band, k, s, m = mo_cur();
    int32_t p = mo_pos(st);
    char t[8];
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 43, C_BLACK);
        for (k = band * 2u; k < band * 2u + 2u; k++) {
            int32_t y = (int32_t)(k % 2u) * 21, h = 20;
            uint32_t f = m ? mo.fn[m - 1u][k] : 0u, held = MO_NONE;
            int on = mo_lane >= MO_LANES || mo_lane == k;
            cv_rect(0, y, 240, h, C_BLOCK);
            cv_rect(0, y, 43, h, on ? C_BLOCK_HI : C_BLOCK);
            t[0] = 0;
            text_cat(t, "K");
            int_text((int32_t)k + 1, t + 1);
            cv_text(3, y - 1, &FONT_T, t, on ? C_BLACK : C_DIM);
            if (k == 0u && m && mo_chain(mo_of())) {   /* (a chain: which of it) */
                t[0] = 'M';
                t[1] = (char)('0' + m);
                t[2] = 0;
                cv_text(24, y - 1, &FONT_T, t, on ? C_BLACK : C_HI);
            }
            text_in(1, y + 9, 42, 10, SK_NAME[(f ? f - 1u : selk_fn(k)) % SK_N], on ? C_BLACK : f ? C_HI : C_DIM, 0, 1);
            for (s = 0; s < MO_STEPS; s++) {
                uint32_t v = f ? mo.v[m - 1u][k][s] : MO_NONE;
                int32_t x = 46 + (int32_t)s * 3, bh;
                if (v != MO_NONE)
                    held = v;
                if (held == MO_NONE) {
                    cv_rect(x, y + h - 2, 2, 1, C_LINE);
                    continue;
                }
                bh = 1 + (int32_t)held * (h - 3) / 254;
                cv_rect(x, y + h - 1 - bh, 2, bh, v != MO_NONE ? (on ? (mo_off() ? C_GRAY : C_HI) : C_GRAY) : C_LINE);
            }
            if (p >= 0)
                cv_rect(46 + p % (int32_t)MO_STEPS * 3, y, 1, h, C_WHITE);
        }
        cv_blit(0, 88u + band * 43u);
    }
}
/* ---- ARP › M SET, MOTION SETTINGS (0.9.86, FLEXOR, on the mock-up shown: "implémente"): above, the length and the
 * chain, M1-M4 blocks (the pattern's lit, the one playing white) and the place over the whole; below RESTART, REC MODE
 * and COPY ---- */
static const char *const MS_KNOB[4] = {"LENGTH", "RESTART", "REC MODE", "COPY"};
static void ms_cp_text(char *t)          /* COPY's pair: from, to */
{
    uint32_t a = mo_cp / (MO_N - 1u), b = mo_cp % (MO_N - 1u);
    b += b >= a;
    t[0] = 'M';
    t[1] = (char)('1' + a);
    t[2] = 0;
    text_cat(t, " > M");
    int_text((int32_t)b + 1, t + 6);
}
static void ms_value(int i, char *t)
{
    t[0] = 0;
    if (i == 0)
        text_cat(t, MO_KIND_NAME[mo_of()]);
    else if (i == 1)
        text_cat(t, mo_set() & 1u ? "PLAY" : "PATTERN");
    else if (i == 2)
        text_cat(t, mo_set() & 2u ? "LATCH" : "TOUCH");
    else
        ms_cp_text(t);
}
static void ms_turn(int i, int32_t d)
{
    char t[20];
    if (i == 0) {
        mo_turn(0, d);
        return;
    }
    if (i == 1 || i == 2) {
        uint32_t b = i == 1 ? 1u : 2u;
        mo_set_put(d > 0 ? mo_set() | b : mo_set() & ~b);
        ms_value(i, t);
        app_say(MS_KNOB[i], t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    {                                    /* COPY: left the pair (round), five right within 2 s of each other copy */
        uint32_t now = plat_ms();
        if (d < 0) {
            mo_cp = (uint8_t)((mo_cp + 1u) % (MO_N * (MO_N - 1u)));
            mo_clr_n = 0u;
            ms_cp_text(t);
            app_say("COPY", t);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
            return;
        }
        if (now - mo_clr_t >= 2000u)
            mo_clr_n = 0u;
        mo_clr_t = now;
        if (++mo_clr_n < MO_CLR_N) {
            ms_cp_text(t);
            {
                char n[4];
                int_text((int32_t)(MO_CLR_N - mo_clr_n), n);
                text_cat(t, ": ");
                text_cat(t, n);
                text_cat(t, " MORE");
            }
            app_say("COPY", t);
            return;
        }
        mo_clr_n = 0u;
        {
            uint32_t a = mo_cp / (MO_N - 1u), b = mo_cp % (MO_N - 1u);
            b += b >= a;
            memcpy(mo.fn[b], mo.fn[a], sizeof mo.fn[a]);
            memcpy(mo.v[b], mo.v[a], sizeof mo.v[a]);
        }
        set_dirty = 1u;
        ms_cp_text(t);
        app_say("COPIED", t);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
}
static void draw_mset(const brk_status_t *st)
{
    uint32_t band, m, k = mo_of(), lo = mo_base(k), n = k ? mo_len(k) / MO_STEPS : 0u;
    int32_t p = mo_pos(st);
    char t[40];                          /* (3 Dec 2026: 24 overflowed, "NO MOTION ON THIS PATTERN", found by ASan) */
    for (band = 0; band < 2u; band++) {
        cv_begin(240, 43, C_BLACK);
        if (band == 0u) {
            t[0] = 0;
            if (!k)
                text_cat(t, "NO MOTION ON THIS PATTERN");
            else {
                text_cat(t, "LENGTH ");
                int_text((int32_t)mo_len(k), t + 7);
                text_cat(t, " STEPS");
            }
            cv_text(2, 1, &FONT_T, t, C_WHITE);
            if (k) {
                t[0] = 0;
                int_text((int32_t)(mo_len(k) / 16u), t);
                text_cat(t, " BARS");
                cv_text(238 - text_w(&FONT_T, t), 1, &FONT_T, t, C_DIM);
            }
            if (mo_off())
                cv_text(110, 1, &FONT_T, "MOT OFF", C_AMB);
            for (m = 0; m < MO_N; m++) {     /* (0.9.99: eight, 29 px each; a recorded one its bar under the name) */
                int32_t x = 2 + (int32_t)m * 29;
                int in = k && m >= lo && m < lo + n, now = in && p >= 0 && m == lo + (uint32_t)p / MO_STEPS;
                cv_rect(x, 12, 27, 20, now ? C_WHITE : in ? C_BLOCK_HI : C_BLOCK);
                t[0] = 'M';
                t[1] = (char)('1' + m);
                t[2] = 0;
                cv_text(x + 4, 11, &FONT_XS, t, in ? C_BLACK : C_DIM);
                if (mo_used(m))
                    cv_rect(x + 4, 26, 19, 3, in ? C_BLACK : C_HI);
                else
                    cv_rect(x + 4, 27, 19, 1, in ? C_BLACK : C_LINE);
            }
            cv_rect(2, 35, 236, 4, C_BLOCK);
            if (p >= 0)
                cv_rect(2, 35, (int32_t)((uint32_t)(p + 1) * 236u / mo_len(k)), 4, C_WHITE);
        } else {
            static const char *const N[3] = {"RESTART", "REC MODE", "COPY"};
            for (m = 0; m < 3u; m++) {
                int32_t x = 1 + (int32_t)m * 80;
                cv_rect(x, 1, 78, 40, C_BLOCK);
                cv_text(x + 4, 1, &FONT_T, N[m], C_GRAY);
                ms_value((int)m + 1, t);
                cv_text(x + 4, 11, &FONT_XS, t, C_HI);
                cv_text(x + 4, 28, &FONT_T, m == 0u ? (mo_set() & 1u ? "AT PLAY ONLY" : "PLAY + PATTERN") :
                                            m == 1u ? (mo_set() & 2u ? "EVERY STEP" : "STEPS TURNED") : "< PICK  5X >", C_DIM);
            }
        }
        cv_blit(0, 88u + band * 43u);
    }
}
#ifdef PLAT_HOST                         /* (a scenario's: motab 1: MOTION's tabs in ARP's row with none recorded, 0: as they are; expect
                                          * motab: they are there) */
static int mo_cmd(const char *cmd, const char *a, const char *b)
{
    (void)b;
    if (strcmp(cmd, "motab"))
        return 0;
    mo_show = (uint8_t)(atoi(a) != 0);
    ui.redraw |= RG_HEAD;
    return 1;
}
static int mo_probe(const char *name, int *v)
{
    if (strcmp(name, "motab"))
        return 0;
    *v = mo_here();
    return 1;
}
#endif

/* its door (24 Dec 2026): one tab, today's two pages its parts, MOTION and SETTINGS; the tab there while a motion holds a lane or REC is on */
static int md_here(uint32_t p) { (void)p; return mo_here(); }
#if LB_CUT_MOTION                        /* (the CUSTOMs: never there; the Studio's number for it: blanks) */
static const char *md_name(uint32_t p, uint32_t k) { (void)p; (void)k; return 0; }
static const page_t MO_DOOR = {.here = md_here, .name = md_name};
#else
static const char *md_name(uint32_t p, uint32_t k) { return (p ? MS_KNOB : MO_KNOB)[k]; }
static void md_value(uint32_t p, uint32_t k, char *t)
{
    if (p)
        ms_value((int)k, t);
    else
        mo_value((int)k, t);
}
static void md_turn(uint32_t p, uint32_t k, int32_t d)
{
    if (p)
        ms_turn((int)k, d);
    else
        mo_turn((int)k, d);
}
static void md_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
    if (pg_part())
        draw_mset(st);
    else
        draw_motion(st);
}
static const page_t MO_DOOR = {.say = MO_SAY, .part = MO_PART, .here = md_here, .name = md_name, .value = md_value, .turn = md_turn, .draw = md_draw};
#endif
