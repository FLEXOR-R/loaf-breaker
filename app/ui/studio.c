/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: the site's pages over USB SysEx: the breaks (cu_*), the Studio (ed_*, edx_*), the drum samples; app_sysex. (Part of app.c's
 * unity: included by main.c, where this code was until 24 Dec 2026.) */

/* the break manager (the site's breaks/ page; LOAF BREAKER 0.9.32, CHOPPAH 1.4's, PRD A-54h): the player's breaks over
 * USB SysEx, F0 7D 43 48 CMD DATA F7 (7D: non-commercial; "CH"), DATA 7-bit packed (each 7 bytes after a byte of their
 * top bits); CMD's bits 4-6 the zone (app.c CU_ZB: 0, 1), bits 0-3 the command. Answers: F0 7D 43 48 0x40|CMD CODE DATA
 * F7, CODE 0 done, 1 playing (stop first), 2 too big or out of place, 3 flash, 4 the bank as written doesn't check.
 * Commands: 1 INFO -> {version 2 u8, playing u8, the player's breaks u8, zones u8, then each zone {its breaks u8,
 * sectors u8, 0 u16, capacity u32, size u32}}; 2 BEGIN {size u32}: the zone's sectors erased, its breaks gone; 3 DATA
 * {offset u32 (16 on: the header comes last), bytes}; 4 COMMIT {the 16-byte header}: written last, the bank checked;
 * 5 READ {offset u32, count u32 (256 at most)} -> {offset u32, bytes}; 6 DELETE. Writes only while stopped (they stall
 * the sound). The scratch is the canvas (LOAF BREAKER: no demo) */
static uint32_t cu_size, cu_z = 0xFFu;   /* the bytes BEGIN made room for, in which zone */
static uint32_t pack7(const uint8_t *s, uint32_t n, uint8_t *d)
{
    uint32_t i, k = 0, j;
    for (i = 0; i < n; i += 7u) {
        uint32_t hi = k++;
        d[hi] = 0;
        for (j = 0; j < 7u && i + j < n; j++) {
            d[hi] |= (uint8_t)((s[i + j] >> 7) << j);
            d[k++] = s[i + j] & 0x7Fu;
        }
    }
    return k;
}
static uint32_t unpack7(const uint8_t *s, uint32_t n, uint8_t *d)
{
    uint32_t i, k = 0, j;
    for (i = 0; i < n; i += 8u)
        for (j = 1; j < 8u && i + j < n; j++)
            d[k++] = (uint8_t)(s[i + j] | ((s[i] >> (j - 1u)) & 1u) << 7);
    return k;
}
static void cu_reply_in(uint8_t *f, uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n)
{
    uint32_t k;
    f[0] = 0xF0;
    f[1] = 0x7D;
    f[2] = 0x43;
    f[3] = 0x48;
    f[4] = (uint8_t)(0x40u | cmd);
    f[5] = (uint8_t)code;
    k = 6u + pack7(d, n, f + 6);
    f[k++] = 0xF7;
    (void)plat_sysex_send(f, k);
}
static void cu_reply(uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n)
{
    lcd_sync();                          /* (LOAF BREAKER: no demo: the canvas, a frame drawn again after) */
    cu_reply_in((uint8_t *)(void *)cv_px, cmd, code, d, n);
}
/* (LOAF BREAKER 0.9.43, the Studio on a real FM-1: its requests in a buffer on the stack, never the canvas, so a read
 * redraws nothing; the screen drawn again only after a change, ed_turned) */
static int pg_row_has(uint32_t r, uint32_t p);   /* (ui/page.c: that part is in the row now) */
static uint8_t *ed_o, ed_turned, ed_mr;   /* (.. MORE's setting in hand, while another is asked) */
/* (23 Dec 2026, the stack: the packed reply and another group's patterns, 2.3 KB, in the canvas: nothing in it lasts from
 * a frame to the next, MODEL's own draw_foot writes there too; its last blit waited for) */
#ifdef PLAT_HOST
static uint32_t ed_code;                 /* (the last answer's: ed_cmd) */
#endif
static void ed_reply(uint32_t cmd, uint32_t code, const uint8_t *d, uint32_t n)
{
#ifdef PLAT_HOST
    ed_code = code;
#endif
    lcd_sync();
    cu_reply_in((uint8_t *)(void *)cv_px, cmd, code, d, n);
}
static uint32_t lb_rd32(const uint8_t *p) { return p[0] | p[1] << 8 | p[2] << 16 | (uint32_t)p[3] << 24; }
void app_redraw(void)                    /* (LOAF BREAKER 0.9.43: the mirror lost a part: every row sent again) */
{
    rows_forget(0, 240u);
    ui.redraw |= RG_ALL;
}
/* LOAF BREAKER (0.9.43, FLEXOR: "une interface efficace et complète, beaucoup plus de paramètres en même temps"): the
 * sound editor (the site's editor/ page) over the same SysEx: every part of the KICK menu (but FX1, FX2: the FX page's)
 * and of the drums' pages, knob by knob, headless: the screen's place kept, EXPERT's knobs, the FM-1's own names, texts
 * and turns (kick_knob_turn, perc_turn, keq_turn: the same clamps and steps). Commands (zone 0): 7 ED_INFO -> {1, kick
 * slot, playing, sections, each {name 8, parts, each {part, name 12, 1 editable}}}; 8 ED_KNOB {sound 0 kick / 1..3
 * SN HH CP, part (the drums: 0..3 as on 0.9.138, 11 SOUND, 12 SHAPE), knob, delta int8 (0: read), FX1/FX2's part (MAIN MORE MOD, an MB
 * COMP's)} -> {sound, part, 4 x {name 12, text 16, bar 0..200}; FX1/FX2: then its effect 12, on, part, parts, each
 * name 8} (FX1/FX2's knob 4: PRESETS, the effect; 5: on (delta > 0) / off); 9 ED_ACT {1 KICK n, 2 hit (sound),
 * 3 SAVE, 4 PLAY / STOP} -> ED_INFO's head; 10 ED_WAVE {ms u16} ->
 * 240 columns of the kick's hit, -60..60 */
static uint8_t ed_fxpage;               /* (FX1, FX2: the part asked, MAIN MORE MOD or an MB COMP's) */
/* THE NUMBERS GIVEN OUTSIDE (24 Dec 2026). The Studio and the VST know a page by its number PG_* (a) and its part's (b), as 0.9.137 gave
 * them; the pages have moved since. A line a number: the line of ROW[] (ui/page.c) and the part that have the function now. A number
 * that isn't here answers nothing and says so (code 2). None is ever moved nor given again: a step that moves a function changes its
 * line, a new page takes a new one.
 * The KICK's parts apart: kick.c KP_NUM, KP_LIST. Held by scenario edxall: tests/edxall.lst.
 * Out: TRACKS and PLAY (8: 0, 1), SCREEN SET (3: 4), SWING and FOLLOW (3: 6; SWING back with PATTERN's row P, S1c). The drums (7) by
 * their own command: ed_enter; their labs' (4 to 10 of each) out.
 * THE KICK AS THE FM-1 SHOWS IT (25 Dec 2026): beside those old parts, which answer as ever, a number for each page of today: ED_PG + the
 * door's part (KD_*: SOUND 64 .. FX2 93), ED_MR + MORE's setting (MR_*: GRIT 96 ..; its first knob is MORE's own wheel: nobody turns it
 * from here). ED_INFO lists them under the seven tabs, then MORE; FX1 and FX2 by their old numbers, 13 and 14, which say their effect too */
#define ED_PG 64u
#define ED_MR 96u
static const struct { uint8_t a, b, row, part; } EDX_DOOR[] = {
    {PG_HOME, 0, R_PF, 0}, {PG_HSET, 0, R_SC, 2}, {PG_GEN, 0, R_CH, 3},
    {PG_FX, 0, R_FX, 0}, {PG_FX, 1, R_FX + 1, 1}, {PG_FX, 2, R_FX + 2, 2}, {PG_FX, 3, R_FX + 3, 3}, {PG_FX, 4, R_KFX, 28}, {PG_FX, 5, R_KFX, 29},
    {PG_FX, 6, R_SP, 0},
    {PG_GLOBAL, 0, R_SY, 0}, {PG_GLOBAL, GP_BREAK, R_BP, 0}, {PG_GLOBAL, 2, R_SU, 1}, {PG_GLOBAL, 3, R_SC, 2}, {PG_GLOBAL, GP_LIGHTS, R_SU, 1},
    {PG_MIX, 0, R_LV, 0}, {PG_MIX, 1, R_LV, 0}, {PG_MIX, 2, R_MA, 4}, {PG_MIX, 3, R_DK, 2}, {PG_MIX, 4, R_MA, 4},
    {PG_MIX, 5, R_BX, 1}, {PG_MIX, 6, R_CR, 3},   /* (ROUTING's FX in LEVELS, FILTERS in MASTER) */
    {PG_TRACK, 2, R_DP, 1}, {PG_TRACK, 4, R_DP, 0}, {PG_TRACK, 6, R_DP, 2},   /* (DROP is AFTER, BUILD BRK SOUND) */
    {PG_OVL, 0, R_OV, 0}, {PG_OVL, 1, R_KY, 0}, {PG_OVL, 2, R_KY, 1},
#if LB_FX2
    {PG_OVL, 9, R_OV2, 1},               /* (the CUSTOM BLACK's EFFECTS 2: asked as any page, by its opage) */
#endif
    {PG_SPLIT, 1, R_ST, 0}, {PG_SPLIT, 2, R_ST, 0}, {PG_CHAOS, 1, R_CH, 0}, {PG_CHAOS, 2, R_CH, 1},
    {PG_CHAOS, 3, R_CH, 2},
};
static uint32_t edx_at(uint32_t a, uint32_t b)   /* that number's line, + 1; 0: nobody has it */
{
    uint32_t i = sizeof EDX_DOOR / sizeof EDX_DOOR[0];
    while (i && (EDX_DOOR[i - 1u].a != a || EDX_DOOR[i - 1u].b != b))
        i--;
    return i;
}
static int ed_enter(pos_t *c, uint32_t snd, uint32_t part)   /* the page shown moves there unseen; ed_leave puts it back */
{
    pos_get(c);
    ed_mr = mr_at;
    if (snd) {
#if LB_CUT_DRUMS                         /* (the CUSTOM: no drums, the Studio's asks for them refused) */
        return 0;
#else
        snd = (snd - 1u) % 3u;
        if (part - DR_NUM < 2u)          /* (SOUND, SHAPE: numbers of their own) */
            part -= DR_NUM;
        else if (part < 4u) {            /* (0.9.138's SOUND, SHAPE, SPACE, PRESET: its knobs, perc.c dr_f) */
            dr_old = (uint8_t)(part + 1u);
            part = 0u;
        } else if (!LAY_NO_LABPG && part > 3u && part < 4u + lab_np(snd))
            part--;                      /* (its LAB's pages, where they are in: perclab.c) */
        else
            return 0;
#if LB_BHIT
        part += part && snd < 2u;        /* (BREAK, the snare's and the hat's second part: no number of the Studio's) */
#endif
        pg_put(R_SN + snd, snd * DR_PN + part);
        return 1;
#endif
    }
    if (part >= ED_PG && !LB_NOKICK) {   /* (today's pages: ED_INFO's) */
        uint32_t s = 0u, p = part - ED_PG;
        if (part >= ED_MR + MR_N || p - KD_N < ED_MR - ED_PG - KD_N)
            return 0;
        if (part >= ED_MR)
            mr_at = (uint8_t)(part - ED_MR), p = KD_MORE;
        while (p >= (uint32_t)ROW[R_KP + s].first + ROW[R_KP + s].n)
            s++;
        pg_put(R_KP + s, p);
        return 1;
    }
    if (!kp_by_number(part))
        return 0;
    if (IS_KFX() && ed_fxpage < fx_npages(fx_sl(fx_foc())->type))
        ui.fx_page = ed_fxpage;
    return 1;
}
static void ed_leave(const pos_t *c)
{
    pos_put(c);
    mr_at = ed_mr;
    dr_old = 0u;
    if (ed_turned)
        ui.redraw |= RG_ALL;
}
static uint32_t ed_str(uint8_t *o, const char *t, uint32_t n)   /* t in n bytes, 0-padded (no libc on the FM-1) */
{
    uint32_t j, e = 0;
    for (j = 0; j < n; j++) {
        if (!e && (!t || !t[j])) e = 1;
        o[j] = e ? 0u : (uint8_t)t[j];
    }
    return n;
}

static void ed_knob(uint32_t door, int i, uint8_t *o)   /* {name 12, text 16, bar 0..200}; door: a drum's, or a number of today's: its door's */
{
    char t[24];
    const char *nm;
    float f;
    uint32_t j;
    t[0] = 0;
    if (door) {                          /* (ui/page.h) */
        nm = knob_name(i);
        knob_value(i, t);
        f = foot_norm(i);
    } else if (ui.page == PG_KEQ) {
        nm = KEQ_NAME[ui.keq_part & 1u][i & 3];
        keq_value(i, t);
        f = set.keq[(ui.keq_part & 1u) * 4u + (uint32_t)(i & 3)];
    } else if (ui.page == PG_FX) {      /* (the KICK's FX1, FX2, by their old numbers) */
        nm = fxd_name(fx_foc(), (uint32_t)i);
        fx_value(fx_foc(), i, t);
        f = fxd_norm(fx_foc(), (uint32_t)i);
    } else {
        nm = kick_knob_name(i);
        kick_value(i, t);
        f = kick_knob_f(i);
    }
    for (j = 0; j < 12u && nm && nm[j]; j++)
        o[j] = (uint8_t)nm[j];
    for (; j < 12u; j++)
        o[j] = 0u;
    for (j = 0; j < 16u && t[j]; j++)
        o[12u + j] = (uint8_t)t[j];
    for (; j < 16u; j++)
        o[12u + j] = 0u;
    o[28] = (uint8_t)(brk_clampf(f, 0.0f, 1.0f) * 200.0f + 0.5f);
}
/* an effect, the slot in hand's or SPACE (a ready one its ROOM): its knobs, 4 PRESETS, 5 on or off, 6 one place along the chain; then what is said of it after its four cards
 * {name 12, on, part, parts, each name 8} */
static void ed_fx_turn(uint32_t kn, int32_t d, int sp)
{
    if (kn < 4u)
        fx_knob_turn(fx_foc(), (int)kn, d);   /* (the KICK's two: the others by their door) */
    else if (kn == 4u)
        sp ? (void)spd_presets(d) : fx_type_turn(d);
    else if (kn == 5u && !sp)
        fx_switch(d > 0);
    else if (kn == 6u && !sp)
        fx_move(d);
    else if (kn == 5u && spc_lit() != (d > 0))
        (void)spd_onoff();
}
static uint32_t ed_fx(uint8_t *o, int sp)
{
    uint32_t t = fx_sl(fx_foc())->type, n = sp ? 1u : fx_npages(t), k = ed_str(o, sp ? SP_NAME[spc_room()] : fx_name(fx_foc()), 12u), m;
    o[k++] = (uint8_t)(sp ? spc_lit() : fx_on(fx_foc()));
    o[k++] = ui.fx_page;
    o[k++] = (uint8_t)n;
    for (m = 0; m < n; m++)
        k += ed_str(o + k, !sp && t == FXT_MBCOMP ? MBP_NAME[m % NMBP] : XP_NAME[m % NXP], 8u);
    return k;
}
static int ed_sysex(uint32_t cmd, const uint8_t *u, uint32_t len)
{
    uint8_t *o = ed_o;
    uint32_t k = 0u, s, j, p, n = 0u;
    if (cmd == 9u && len >= 2u) {        /* ED_ACT */
        if (u[0] == 1u) {
            lu_all_stop();               /* (18 Dec 2026: LEVEL's MATCH ALL going on: stopped first, then this kick) */
            kick_mem_go(u[1] % KICK_MEMS);
        } else if (u[0] == 2u) {
#if LB_CUT_DRUMS
            if (!u[1])
                kick_hit();
#else
            u[1] ? perc_hit((u[1] - 1u) % 3u) : kick_hit();
#endif
        }
        else if (u[0] == 3u) {
            int ok = save_now();
            app_say("SAVE", ok ? "DONE" : "FAILED");
        } else if (u[0] == 4u) {
            transport(!playing_now(), 0);   /* (as PLAY) */
            muted = 0u;
        }
        cmd = 7u;
    }
    if (cmd == 7u) {                     /* ED_INFO */
        o[k++] = 1u;
        o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
        o[k++] = (uint8_t)playing_now();
        n = LB_NOKICK ? 0u : 8u;         /* the KICK's seven tabs, then MORE's settings: their numbers ED_PG, ED_MR; 1, + 2 in use now */
        o[k++] = (uint8_t)n;
        for (s = 0; s < n; s++) {
            const row_t *r = &ROW[R_KP + s];
            uint32_t mr = s == 7u, to = mr ? MR_N : r->first + r->n;
            k += ed_str(o + k, mr ? KP_PART[KD_MORE] : r->tab, 8u);
            o[k++] = (uint8_t)(mr ? MR_N : s ? r->n : r->n - 1u);
            for (p = mr ? 0u : r->first; p < to; p++) {
                if (!mr && p == KD_MORE)
                    continue;
                o[k++] = (uint8_t)(mr ? ED_MR + p : p >= KD_FX1 ? KP_BASE + 2u + p - KD_FX1 : ED_PG + p);
                k += ed_str(o + k, mr ? MR_NAME[p] : KP_PART[p], 12u);
                o[k++] = (uint8_t)(1u | (mr ? mr_on(p) : pg_row_has(R_KP + s, p)) << 1);
            }
        }
        /* (19 Dec 2026: what this one leaves out, after the sections, {0xC5, 1 the drums, 2 DISTO's FAT FOLD DIGITAL, 4 MOTION, 8 TRACKS
         * and PLAY, 16 SCREEN FX, 32 the metronome and TAP, 64 BEGINNER and the TUTORIAL, 128 not a CUSTOM: 25 Dec 2026, everybody's
         * says it too}: the Studio hides them. 0.9.138 and before, everybody's: no such bytes, nothing left out) */
        o[k++] = 0xC5u;
        o[k++] = (uint8_t)((LB_CUT_DRUMS ? 1u : 0u) | (LB_CUT_WT ? 2u : 0u) | (LB_CUT_MOTION ? 4u : 0u) | 8u |
                           (LB_CUT_SFX ? 16u : 0u) | (LB_CUT_METRO ? 32u : 0u) | 64u | (LB_CUSTOM ? 0u : 128u));
        ed_reply(7u, 0u, o, k);
        return 1;
    }
    if (cmd == 8u && len >= 4u) {        /* ED_KNOB */
        pos_t x;
        uint32_t snd = u[0] % 4u, door = snd || u[1] >= ED_PG;
        int ok, fx = !snd && (u[1] == KP_BASE + 2u || u[1] == KP_BASE + 3u);   /* (FX1, FX2) */
        ed_fxpage = len >= 5u ? u[4] : 0u;
        ok = ed_enter(&x, snd, u[1]);
        if (ok && u[3]) {
            int32_t d = (int8_t)u[3];
            if (door)
                page_turn(u[2] & 3u, d);   /* (its door's) */
            else if (fx)
                ed_fx_turn(u[2], d, 0);
            else if (ui.page == PG_KEQ)
                keq_turn(u[2] & 3, d);
            else
                kick_knob_turn(u[2] & 3, d);
        }
        o[k++] = (uint8_t)snd;
        o[k++] = u[1];
        for (j = 0; j < 4u; j++, k += 29u)
            if (ok)
                ed_knob(door, (int)j, o + k);
            else
                memset(o + k, 0, 29u);
        if (ok && fx)
            k += ed_fx(o + k, 0);
        ed_leave(&x);
        ed_reply(8u, ok ? 0u : 2u, o, k);
        return 1;
    }
    if (cmd == 10u && len >= 2u) {       /* ED_WAVE */
        uint32_t ms = (uint32_t)u[0] | (uint32_t)u[1] << 8;
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: no kick: a flat line) */
        (void)ms;
        memset(o, 0, 240u);
#else
        kick_wave(&set.kick, (int8_t *)o, 240u, ms < 50u ? 50u : ms > 2000u ? 2000u : ms, 60u);
#endif
        ed_reply(10u, 0u, o, 240u);
        return 1;
    }
    return 0;
}
/* LOAF BREAKER (0.9.43, FLEXOR: "un séquenceur plus digeste"): the editor's sequencer, the pattern in RAM whole, edited
 * through SEQ's own code (lane_toggle, lane_knob, seq_turn: the same steps, clamps and undo). 11 ED_SEQ {} -> {1,
 * pattern 0..63, playing, bar64 (0xFF none), break step (0xFF none), slices, break steps, bars of KICK SN HH CP, the
 * kick's memory, the drums', novice, group changed, the next pattern (0xFF none), the bars' masks [4][4] u16, stepb (kick 64, the others 32 each:
 * HITS bits 0-1, COND 2-4, NUDGE 5-7), the kick's notes 64 int8, the break's steps 32 x {slice, pitch, flags}};
 * 12 ED_STEP {op, a, b, c, delta int8}: 1 a drum's step on / off (a drum, b its step 0..63), 2 a step's knob (c: K1
 * NOTE, K2 HITS, K3 COND, K4 NUDGE), 3 a lane's knob (b its bar; c: FILL, SOUND, CLR / 4X4, LENGTH), 4 a break step's
 * knob (b 0..31; c: SLICE, PITCH, REPEAT, REVERSE), 5 the pattern a (0..63), 6 SEL + SAVE's undo -> ED_SEQ (code 2:
 * refused) */
static void ed_seq(uint32_t code)
{
    uint8_t *o = ed_o;
    const pat_t *p = pat_now();
    brk_status_t st;
    uint32_t k = 0u, d, b, i;
    brk_status(&st);
    o[k++] = 1u;
    o[k++] = (uint8_t)pat_cur();
    o[k++] = (uint8_t)playing_now();
    o[k++] = (uint8_t)(st.playing && st.bar64 >= 0 ? st.bar64 : 0xFF);
    o[k++] = (uint8_t)(st.playing && st.step >= 0 ? st.step % (int32_t)PAT_STEPS : 0xFF);
    o[k++] = (uint8_t)n_slices();
    o[k++] = (uint8_t)pat_len();
    for (d = 0; d < NDRUMS; d++)
        o[k++] = (uint8_t)drum_bars(p, d);
    o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
    for (d = 0; d < 3u; d++)
        o[k++] = LB_CUT_DRUMS ? 0u : (uint8_t)*perc_slot(d);
    o[k++] = (uint8_t)NOVICE;
    o[k++] = (uint8_t)grp_changed();
    o[k++] = (uint8_t)(pat_next >= 0 ? pat_next : 0xFF);
    for (d = 0; d < NDRUMS; d++)
        for (b = 0; b < 4u; b++) {
            uint32_t m = drum_bar(p, d, b);
            o[k++] = (uint8_t)m;
            o[k++] = (uint8_t)(m >> 8);
        }
    for (d = 0; d < NDRUMS; d++)
        for (i = 0; i < (d == DR_KICK ? 64u : 32u); i++)
            o[k++] = *stepb(set.pattern, d, i);
    for (i = 0; i < 64u; i++)
        o[k++] = (uint8_t)kick_note(p, i);
    for (i = 0; i < PAT_STEPS; i++) {
        o[k++] = p->st[i][0];
        o[k++] = p->st[i][1];
        o[k++] = p->st[i][2];
    }
    ed_reply(11u, code, o, k);
}
static int ed_step(const uint8_t *u)
{
    uint8_t lane = ui.seq_lane, step = ui.seq_step, nk = ui.note_key, nt = ui.note_turned, sb = ui.seq_brk;
    uint32_t op = u[0], dr = u[1] % NDRUMS, at = u[2], kn = u[3] & 3u;
    int32_t d = (int8_t)u[4];
    int ok = 1;
    ui.seq_brk = 0u;
    ui.note_key = 0u;
#if LB_CUT_DRUMS                         /* (the CUSTOM: the kick's lanes alone) */
    if (dr && op <= 3u)
        ok = 0;
    else
#endif
    if (op == 1u || op == 2u) {          /* a drum's step: its lane (its drum's bar), its place in it */
        ui.seq_lane = (uint8_t)(SL_KICK + dr * 4u + (at & 63u) / 16u);
        if (op == 1u)
            lane_toggle(ui.seq_lane, at & 15u);
        else if (d) {
            ui.note_key = (uint8_t)((at & 15u) + 1u);
            lane_knob((int)kn, d);
        }
    } else if (op == 3u && d) {
        ui.seq_lane = (uint8_t)(SL_KICK + dr * 4u + (at & 3u));
        lane_knob((int)kn, d);
    } else if (op == 4u && d) {
        ui.seq_lane = (uint8_t)((at % PAT_STEPS) / 16u);
        ui.seq_step = (uint8_t)(at % PAT_STEPS);
        seq_turn((int)kn, d);
    } else if (op == 5u) {                 /* (as PRESETS: playing, at the loop's end) */
        uint32_t want = u[1] % NPAT_ALL;
        if (grp_blocked(want))
            ok = 0;
        else if (playing_now())
            pat_next = (int8_t)want, pat_next_full = 1u;
        else if ((ok = pat_go(want)) != 0) {
            pat_apply();
            set_dirty = 1u;
        }
        if (ok)
            pat_said(want);
    } else if (op == 6u) {
        ok = undo_idx < NPAT;
        undo_pattern();                  /* (the pattern's, whatever page the FM-1 shows) */
    }
    ui.seq_lane = lane;
    ui.seq_step = step;
    ui.note_key = nk;
    ui.note_turned = nt;
    ui.seq_brk = sb;
    seq_lane_fix();
    ui.redraw |= RG_ALL;                 /* (a step: always a change) */
    return ok;
}
/* LOAF BREAKER (0.9.43, FLEXOR: "gérer séquenceur, banque de patterns et tracks ... comme si j'utilisais un DAW"): the
 * editor's rest, cmd 13 (ED_X), its first byte what: 1 STATUS {1, scope wanted, since u32} -> {1, 1, playing, tempo x10
 * u16, ext clock, break, breaks, break step, bar64, pattern, next, track, track on, its item, bars done u16, of u16,
 * drop in int8, kick, novice, unsaved (bit 0 settings, bit 1 patterns), BREAK TIME half, WAVE TYPE, scope_w u32, bar
 * u16, columns, each {lows, mids, highs, peak}} (no canvas: the screen left alone, so it may come often); 2 PAGE {2,
 * page, a, b, knob, delta} any page's knobs as the foot shows them (MIX a its part; SONG a its part, b the item; SYSTEM a
 * its part, never RESET; ARP a its tab, b the black key; FX a the slot, b its part; HOME, GENERATOR, SETTINGS), turned
 * by knob_turn (FX: knob 4 the effect, 5 on / off) -> {2, page, a, b, 4 x {name 12, text 16, bar 0..200 or 255}, FX: its
 * effect 12, on, part, parts, each 8}; 3 TRACK {3, track} -> {3, track, the track picked, on, its item, end, from, it
 * 32, rep 32, break 32, kick 32}; 4 TRACK WRITE {4, track, end, from, it, rep, break, kick} -> as 3; 5 TRACK PLAY {5, 1
 * play / 2 stop / 3 pick, track}; 6 BANK {6, group} -> {6, group, 16 x {bars 4, masks 4 x 4 u16, break steps u32}};
 * 7 RGB {7, what (0 the kick, 1..3 SN HH CP, 4 the break), ms u16} -> {7, what, 240 x {lows, mids, highs, peak}; the
 * break: bars, slices, each its column, name 12}; 8 TRANSPORT {8, op, value u16}: 1 tempo (x10), 2 the break, 3 PLAY
 * / STOP, 4 the breaks' names -> STATUS, the names {8, n, each 12} */
static uint32_t edx_status(uint8_t *o, const uint8_t *u, uint32_t len)
{
    brk_status_t st;
    uint32_t k = 0u, w = scope_w, from, done = 0u, total = 0u, c;
    int32_t din = -1;
    brk_status(&st);
    o[k++] = 1u;
    o[k++] = 1u;
    o[k++] = (uint8_t)playing_now();
    o[k++] = (uint8_t)set.tempo_x10;
    o[k++] = (uint8_t)(set.tempo_x10 >> 8);
    o[k++] = (uint8_t)ext_active();
    o[k++] = set.brk;
    o[k++] = (uint8_t)n_breaks;
    o[k++] = (uint8_t)(st.playing && st.step >= 0 ? st.step % (int32_t)PAT_STEPS : 0xFF);
    o[k++] = (uint8_t)(st.playing && st.bar64 >= 0 ? st.bar64 : 0xFF);
    o[k++] = (uint8_t)pat_cur();
    o[k++] = (uint8_t)(pat_next >= 0 ? pat_next : 0xFF);
    o[k++] = set.trk;
#if !LB_CUSTOM && !MS_NOTRK
    (void)trk_where(&st, &done, &total, &din);
#endif
    o[k++] = ui.trk_on;
    o[k++] = ui.trk_pos;
    o[k++] = (uint8_t)done;
    o[k++] = (uint8_t)(done >> 8);
    o[k++] = (uint8_t)total;
    o[k++] = (uint8_t)(total >> 8);
    o[k++] = (uint8_t)(int8_t)(din > 127 ? 127 : din);
    o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
    o[k++] = NOVICE;
    o[k++] = (uint8_t)((set_dirty ? 1u : 0u) | (grp_changed() ? 2u : 0u));
    o[k++] = (uint8_t)(set.bkeys.bk[BK_BHALF] & 1u);
    o[k++] = set.wstyle;
    o[k++] = (uint8_t)w;
    o[k++] = (uint8_t)(w >> 8);
    o[k++] = (uint8_t)(w >> 16);
    o[k++] = (uint8_t)(w >> 24);
    o[k++] = (uint8_t)st.bar;
    o[k++] = (uint8_t)(st.bar >> 8);
    from = w;
    if (len >= 6u && u[1]) {             /* (the LIVE view: the columns since the last asked, 240 at most: a second and
                                          * more, the page's hiccups bridged) */
        uint32_t since = lb_rd32(u + 2);
        ed_live_t = plat_ms() | 1u;
        from = w - since <= 240u ? since : w - 240u;
    }
    o[k++] = (uint8_t)(w - from);
    for (c = from; c != w; c++) {
        const uint8_t *v = scope[c % SCOPE_N];
        o[k++] = v[0];
        o[k++] = v[1];
        o[k++] = v[2];
        o[k++] = v[3];
    }
    return k;
}
static int edx_page(const uint8_t *u, uint32_t len, uint8_t *o, uint32_t *n)
{
    pos_t c;
    uint32_t pg = u[1], a = u[2], b = u[3], k = 0u, i, e;
    int32_t d = len >= 6u ? (int8_t)u[5] : 0;
    int sp = pg == PG_FX && a == 6u;     /* (SPACE) */
    if (!a && (pg == PG_SPLIT || pg == PG_CHAOS))
        a = 1u;                          /* (9 Dec 2026, the Studio X: 1 + the part; 0: the first) */
    e = pg == PG_PERC ? 0u : edx_at(pg, a);   /* (the drums, the kick, SEQ: their own commands) */
    pos_get(&c);
    if (pg == PG_OVL)
        ui.bk_sel = (uint8_t)(b = b % 11u);
    if (e)
        pg_put(EDX_DOOR[e - 1u].row, EDX_DOOR[e - 1u].part);
    if (pg == PG_FX && e) {
        if (!sp)
            ui.fx_focus = (uint8_t)a;    /* (the kick's two: its door has its own bytes) */
        b = ui.fx_page = (uint8_t)(!sp && b < fx_npages(fx_sl(fx_foc())->type) ? b : 0u);
    }
    if (e && d) {
        if (u[4] < 4u)
            page_turn(u[4], d);
        else if (pg == PG_FX)
            ed_fx_turn(u[4], d, sp);
    }
    o[k++] = 2u;
    o[k++] = (uint8_t)pg;
    o[k++] = (uint8_t)a;
    o[k++] = (uint8_t)b;
    for (i = 0; i < 4u; i++, k += 29u) {
        char t[24];
        float f;
        const char *nm = e ? knob_name((int)i) : 0;
        if (!nm || !nm[0]) {             /* (no such page, no such knob: no text of another's) */
            memset(o + k, 0, 29u);
            continue;
        }
        t[0] = 0;
        knob_value((int)i, t);
        ed_str(o + k, nm, 12u);
        ed_str(o + k + 12u, t, 16u);
        f = foot_norm((int)i);
        o[k + 28u] = f < 0.0f ? 255u : (uint8_t)(brk_clampf(f, 0.0f, 1.0f) * 200.0f + 0.5f);
    }
    if (e && pg == PG_FX)
        k += ed_fx(o + k, sp);
    pos_put(&c);
    if (ed_turned)
        ui.redraw |= RG_ALL;
    *n = k;
    return e != 0u;
}
#if !LB_CUSTOM && !MS_NOTRK
static uint32_t edx_track(uint32_t tn, uint8_t *o)
{
    const track_t *t = &pats.trk[tn % NTRACKS];
    uint32_t k = 0u, i;
    o[k++] = 3u;
    o[k++] = (uint8_t)(tn % NTRACKS);
    o[k++] = set.trk;
    o[k++] = ui.trk_on;
    o[k++] = ui.trk_pos;
    o[k++] = t->end;
    o[k++] = t->rsv[0];
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = t->it[i];
    k += TRK_ITEMS;
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = t->rep[i];
    k += TRK_ITEMS;
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = steps.tb[tn % NTRACKS][i];
    k += TRK_ITEMS;
    for (i = 0; i < TRK_ITEMS; i++)
        o[k + i] = steps.tk[tn % NTRACKS][i];
    k += TRK_ITEMS;
    o[k++] = (uint8_t)(pat_len() / 16u);      /* (a pattern's loop, in bars; a drop's build: DROP's BUILD) */
    o[k++] = DROP_BARS[set.drop_bars % 5u];
    return k;
}
static void edx_track_write(const uint8_t *u, uint32_t len)   /* (the page's whole track, each item checked) */
{
    track_t *t = &pats.trk[u[1] % NTRACKS];
    uint32_t i, n = 0u, tn = u[1] % NTRACKS;
    const uint8_t *it = u + 4, *rp = it + TRK_ITEMS, *tb = rp + TRK_ITEMS, *tk = tb + TRK_ITEMS;
    if (len < 4u + 4u * TRK_ITEMS)
        return;
    for (i = 0; i < TRK_ITEMS; i++) {
        uint8_t v = it[i];
        int pat = v >= 1u && v <= NPAT_ALL;
        if (n < i || !(pat || v == TI_DROP || v == TI_GAP))
            v = TI_END;                  /* (nothing after an END) */
        else
            n = i + 1u;
        t->it[i] = v;
        t->rep[i] = (uint8_t)(rp[i] >= 1u && rp[i] <= 16u ? rp[i] : 1u);
        steps.tb[tn][i] = v == TI_DROP ? (uint8_t)(tb[i] & ((tb[i] >> 3 & 15u) <= NDROPS ? 0x7Fu : 7u)) :   /* (0.9.58: its drop too) */ pat && tb[i] <= n_breaks ? tb[i] : 0u;
        steps.tk[tn][i] = pat || v == TI_DROP ? (uint8_t)(tk[i] <= KICK_MEMS ? tk[i] : 0u) : 0u;
    }
    t->end = (uint8_t)(u[2] <= 2u ? u[2] : 0u);
    t->rsv[0] = (uint8_t)(u[3] < n ? u[3] : 0u);
    if (ui.trk_on && tn == set.trk % NTRACKS && ui.trk_pos >= n)
        track_stop("CHANGED");
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
#endif
static uint32_t edx_bank(uint32_t g, uint8_t *o)   /* (16 patterns' pictures: the group in RAM, or another read in) */
{
    pat_t *ps = pats.p;
    uint32_t k = 0u, i, d, b, j;
    g %= NGRP;
    if (g != set.pgrp % NGRP) {
        lcd_sync();                      /* (the canvas: ed_reply) */
        ps = (pat_t *)(void *)cv_px;
        if (grp_parked(g))               /* (0.9.99: a parked group: from RAM) */
            memcpy(ps, grp_parked(g), sizeof pats.p);
        else if (!grp_has(g) || lbs_load(OBJ_PG0 + g, ps, sizeof pats.p) != (int)sizeof pats.p) {
            o[k++] = 6u;
            o[k++] = (uint8_t)g;
            memset(o + k, 0, 16u * 40u);   /* (none saved: empty) */
            return k + 16u * 40u;
        }
    }
    o[k++] = 6u;
    o[k++] = (uint8_t)g;
    for (i = 0; i < NPAT; i++) {
        const pat_t *p = &ps[i];
        uint32_t bm = 0u;
        if (ps != pats.p) {              /* (another group's: its drums' bars 3, 4 found as a drop's) */
            dx_tp = p;
            dx_tg = (uint8_t)g;
            dx_ts = (uint8_t)i;
        }
        for (d = 0; d < NDRUMS; d++)
            o[k++] = (uint8_t)drum_bars(p, d);
        for (d = 0; d < NDRUMS; d++)
            for (b = 0; b < 4u; b++) {
                uint32_t m = drum_bar(p, d, b);
                o[k++] = (uint8_t)m;
                o[k++] = (uint8_t)(m >> 8);
            }
        for (j = 0; j < PAT_STEPS; j++)
            if (p->st[j][0])
                bm |= 1u << j;
        o[k++] = (uint8_t)bm;
        o[k++] = (uint8_t)(bm >> 8);
        o[k++] = (uint8_t)(bm >> 16);
        o[k++] = (uint8_t)(bm >> 24);
    }
    dx_tp = 0;
    return k;
}
static uint32_t edx_rgb(const uint8_t *u, uint8_t *o)
{
    uint32_t what = u[1], ms = (uint32_t)u[2] | (uint32_t)u[3] << 8, k = 0u, i;
    uint8_t (*col)[4] = (uint8_t (*)[4])(void *)(o + 2);
    ms = ms < 50u ? 50u : ms > 2000u ? 2000u : ms;
    o[k++] = 7u;
    o[k++] = (uint8_t)what;
    if (what == 0u && LB_NOKICK)         /* (LOAF BREAKER BREAK: no kick: dark) */
        memset(col, 0, 240u * 4u);
    else if (what <= (LB_CUT_DRUMS ? 0u : 3u)) {   /* (the pictures of the screen's pages, whole: their words lent, so theirs begin again) */
        lu_cancel();
        kv_job = pw_job = 0u;
        ui.redraw |= RG_BLOCKS;
        if (what == 0u) {
            kick_pic_start(&set.kick, col, 240u, ms);
            while (!kick_pic_step(4096u))
                ;
        }
#if !LB_CUT_DRUMS
        else {
            perc_pic_start(what - 1u, perc_voice(what - 1u), col, 240u, ms);
            while (!perc_pic_step(4096u))
                ;
        }
#endif
    }
    else {                               /* the break playing, whole, its bands as the CDJ view's (app.c's scope) */
        const brk_break_t *bb = brk_get_break();
        memset(col, 0, 240u * 4u);
        if (bb && bb->len) {
            float l1 = 0.0f, l2 = 0.0f, a1 = 0.0285f * 44100.0f / (float)bb->rate,
                  a2 = brk_clampf(0.356f * 44100.0f / (float)bb->rate, 0.0f, 1.0f), pk[4] = {0};
            static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};
            uint32_t c = 0u, j;
            for (i = 0; i < bb->len; i++) {
                float x = (float)bb->pcm[i] * (1.0f / 32768.0f), v[4];
                l1 += (x - l1) * a1;
                l2 += (x - l2) * a2;
                v[0] = brk_absf(l1);
                v[1] = brk_absf(l2 - l1);
                v[2] = brk_absf(x - l2);
                v[3] = brk_absf(x);
                for (j = 0; j < 4u; j++)
                    if (v[j] > pk[j])
                        pk[j] = v[j];
                if ((i + 1u) * 240u / bb->len != c || i + 1u == bb->len) {
                    for (j = 0; j < 4u; j++) {
                        col[c % 240u][j] = (uint8_t)brk_clampf(pk[j] * G[j], 0.0f, 255.0f);
                        pk[j] = 0.0f;
                    }
                    c = (i + 1u) * 240u / bb->len;
                }
            }
        }
        k += 240u * 4u;
        o[k++] = (uint8_t)(bb ? bb->bars : 0u);
        o[k++] = (uint8_t)(bb ? bb->nslices : 0u);
        for (i = 0; bb && i < bb->nslices && i < BRK_MAX_SLICES; i++)
            o[k++] = (uint8_t)(bb->slice[i] * 240u / bb->len);
        k += ed_str(o + k, bb ? break_name(set.brk) : "", 12u);
        return k;
    }
    return k + 240u * 4u;
}
/* LOAF BREAKER (4 Dec 2026, FLEXOR: "mettre à jour le studio ... afin de contrôler la machine avec plus de visuel ... le
 * calquer sur la VST le plus possible ... les patterns de break et tout"): what the VST's core reads (lbcore.c lb_model,
 * lb_view, lb_bseq), for the site's Studio, whose hands are the mirror's remote (fm1-base mirror.c cmd 0x54).
 * 9 MODEL {9} -> the page as the FM-1 shows it: {9, page, novice, domain 8, label 8, part 16, tabs n, the lit one (255
 * none), tabs 16 x 10, the foot's four cards {name 12, text 16, bar 0..200 / 255, from the middle, context 0 the page's
 * 1 a key held 2 SEL 3 REC} at 197, locks (1 SEL locked, 2 REC held, 4 REC locked, 8 REC MODE BLACK KEYS, 16 SEL held),
 * the message 2 x 16 and its time u16, the black keys' functions 11, lit u16 (bit 11 REC), then where the hands are: SEQ's
 * lane, its view, BRK SEQ's row, MOTION's lane, chpg, opage, bk_sel, tpage, mpage, gpage, einst, kick, STEP's step,
 * BRK SEQ's bar shown, playing};
 * 10 VIEW {10, kind, op, a, b, c (int8)}: op a change first (edx_vedit), then the view {10, kind, ...} (edx_view);
 * 11 NAMES {11, table} -> {11, table, n, each 16}: the FM-1's own names (EX_TBL) */
static uint32_t edx_model(uint8_t *o)
{
    brk_status_t st;
    uint32_t i, k, lit = 0u;
    char t[24];
    memset(o, 0, 400u);
    brk_status(&st);
    o[0] = 9u;
    o[1] = ui.page;
    o[2] = NOVICE;
    ed_str(o + 3, dom_name(), 8u);
    o[EXM_NT + 1u] = 255u;
    for (i = 0; i < 4u; i++) {           /* (the KICK and drums' own cards: the page's knobs) */
        uint8_t *c = o + EXM_CARDS + EXM_CARD * i;
        float f = foot_norm((int)i);
        t[0] = 0;
        knob_value((int)i, t);
        ed_str(c, knob_name((int)i), 12u);
        ed_str(c + 12, t, 16u);
        c[28] = f < 0.0f ? 255u : (uint8_t)(brk_clampf(f, 0.0f, 1.0f) * 200.0f + 0.5f);
    }
    ex_cap = o;
    draw_foot(&st);                      /* (its tabs, part and cards noted; the same pixels) */
    ex_cap = 0;
    k = EXM_CARDS + 4u * EXM_CARD;
    o[k++] = (uint8_t)((ui.sel_lock ? 1u : 0u) | (rm_hold ? 2u : 0u) | (rm_lock ? 4u : 0u) | (rec_bk() ? 8u : 0u) |
                       (ui.sel_raw ? 16u : 0u));
    if (plat_ms() < ui.msg_until) {
        ed_str(o + k, ui.msg[0], 16u);
        ed_str(o + k + 16, ui.msg[1], 16u);
    }
    k += 32u;
    o[k++] = (uint8_t)ui.msg_until;
    o[k++] = (uint8_t)(ui.msg_until >> 8);
    for (i = 0; i < 11u; i++) {
        uint32_t f = bk_fn_shown(i);
        o[k++] = (uint8_t)f;
        lit |= (uint32_t)(f == BKF_ARP ? arpk_lit(i) : f == BKF_NTE ? ntk_on(i) : BK_LIT(f, i, &st)) << i;
    }
    lit |= (uint32_t)(ui.rec || (rec_bk() && rec_mod())) << 11;   /* (its light: recording, or its layer) */
    o[k++] = (uint8_t)lit;
    o[k++] = (uint8_t)(lit >> 8);
    o[k++] = ui.seq_lane;
    o[k++] = ui.seqv;
    o[k++] = (uint8_t)pl_row();
    o[k++] = mo_lane;
    o[k++] = ui.chpg;
    o[k++] = ui.opage;
    o[k++] = ui.bk_sel;
    o[k++] = ui.tpage;
    o[k++] = ui.mpage;
    o[k++] = ui.gpage;
    o[k++] = ui.einst;
    o[k++] = (uint8_t)(set.kslot % KICK_MEMS);
    o[k++] = rec_step;
    o[k++] = pl_dbar;
    o[k++] = (uint8_t)playing_now();
    return k;
}
/* (9 Dec 2026, the Studio X; the VST's lb_clip, FLEXOR: "quand il y a un bouton copier coller il faut un bouton copier et
 * un bouton coller") SEL + ARP's copy / paste (kick_clip, perc_clip, drop_clip) as two: 1 copies, 2 pastes only what was
 * copied onto another place. what 0 the kick, 1..3 SN HH CP, 4 SONG's drop */
static int ed_clip(uint32_t op, uint32_t what)
{
    if (what == 0u) {
        const int cur = (int)(set.kslot % KICK_MEMS);
        if (op == 1u) { clip_kick = -1; kick_clip(); return 1; }
        if (clip_kick >= 0 && clip_kick != cur) { kick_clip(); return 1; }
        app_say("PASTE", clip_kick < 0 ? "COPY A KICK FIRST" : "PICK ANOTHER KICK");
        return 0;
    }
#if LB_CUT_DRUMS
    if (what <= 3u)
        return 0;
#else
    if (what <= 3u) {
        const uint8_t was = ui.pvoice;
        const uint32_t v = what - 1u, sl = *perc_slot(v) % PERC_MEMS;
        int r = 0;
        ui.pvoice = (uint8_t)v;
        if (op == 1u) { clip_pv = -1; perc_clip(); r = 1; }
        else if (clip_pv == (int8_t)v && (uint32_t)clip_ps != sl) { perc_clip(); r = 1; }
        else app_say("PASTE", clip_pv != (int8_t)v ? "COPY THIS DRUM FIRST" : "PICK ANOTHER MEMORY");
        ui.pvoice = was;
        return r;
    }
#endif
    {
        const int cur = (int)drop_sel();
        if (op == 1u) { clip_drop = -1; drop_clip(); return 1; }
        if (clip_drop >= 0 && clip_drop != cur) { drop_clip(); return 1; }
        app_say("PASTE", clip_drop < 0 ? "COPY A DROP FIRST" : "PICK ANOTHER DROP");
    }
    return 0;
}
static int edx_vedit(uint32_t kind, uint32_t op, uint32_t a, uint32_t b, int32_t c)
{
    uint8_t pg = ui.page, tp = ui.tpage, ch = ui.chpg;
    if (kind == 9u)                      /* (9 Dec 2026: COPY 1 / PASTE 2 of a: 0 the kick, 1..3 a drum, 4 the drop) */
        return (op == 1u || op == 2u) && a <= 4u ? ed_clip(op, a) : 0;
    if (kind == 8u) {                    /* BRK SEQ: 1 a step (lane a, step b), 2 PRESETS c, 3 the FX row's effect a,
                                          * 4 row a's knob b turned c, 5 on / off, 6 the bar c (SELECT's), 7 the row a */
        if (op == 1u)
            pl_toggle(a, b);
        else if (op == 2u)
            poly_preset_turn(c);
        else if (op == 3u && a < PL_FXN)
            pl_fxsel = (uint8_t)a;
        else if (op == 4u && a <= PL_MIX && b < 4u) {
            (void)on_page((uint32_t)R_PL << 16 | a << 8 | b, c);
        } else if (op == 5u)
            pl_key();
        else if (op == 6u)
            poly_bar_turn(c);
        else if (op == 7u && a <= PL_MIX)
            ui.plane = (uint8_t)a;
        else
            return 0;
        if (op == 1u)
            pl_changed(0);
    } else if (kind == 1u) {             /* the black keys: 1 the key a, 2 key a of layer b given c (-2 its own, -1 none),
                                          * 3 the layout turned c */
        if (op == 1u && a < 13u) {
            ui.bk_sel = (uint8_t)a;
        } else if (op == 2u && a < 13u && b < 3u && c >= -2 && c < (int32_t)BKF_N && !(b == 0u && (a >= 11u || c < 0))) {
            if (ky_keep(b, a)) {         /* (as K3 there) */
                foot_say(KY_FIRST);
                return 0;
            }
            ky_put(b, a, c < 0 ? 0u : (uint32_t)c + 1u);
            ui.bk_sel = (uint8_t)a;
            changed_kick();
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (op == 3u)
            ky_turn(0u, 0u, c > 0 ? 1 : -1);
        else
            return 0;
    }
#if !LB_CUT_MOTION
    else if (kind == 3u && op == 1u && a < 4u)   /* MOTION: knob a turned c (MOTION, REC, LANE, CLEAR) */
        mo_turn((int)a, c);
#endif
    else if (kind == 4u && op == 1u && a < 4u && b < 3u) {   /* CHAOS: part b's knob a turned c */
        ui.page = PG_CHAOS;
        ui.chpg = (uint8_t)b;
        (void)page_turn(a, c);
    } else if (kind == 5u && op == 1u && a < SPT_CHANGE)   /* SPLIT: SPT_* a turned c */
        split_turn((int)a, c);
    else if (kind == 6u && op == 1u && a < 3u && b < 4u) {   /* DROP / BUILD / BUILD BRK: knob b of a turned c */
        uint8_t was = ui.dp_part;
        ui.page = PG_TRACK;
        ui.tpage = 2u;
        ui.dp_part = (uint8_t)(a % 3u);
        knob_turn(EN_K1 + (int)b, c);
        ui.dp_part = was;
    } else if (kind == 6u && op == 2u)
        build_click();
    else if (kind == 7u) {               /* STEP: 1 the step a, 2 step a written b (0 REST, 1 LOOP, 2 + a slice; stopped),
                                          * 3 its ROLL turned c */
        if (op == 1u && a < pat_len())
            rec_step = (uint8_t)a;
        else if (op == 2u && a < pat_len()) {
            if (playing_now()) {
                app_say("STEP", "STOP TO WRITE");
                return 0;
            }
            rec_step = (uint8_t)a;
            step_write(b, -1);
        } else if (op == 3u)
            step_turn(2, c);
        else
            return 0;
    } else
        return 0;
    ui.page = pg;
    ui.tpage = tp;
    ui.chpg = ch;
    ui.redraw |= RG_ALL;
    return 1;
}
static uint32_t edx_view(uint32_t kind, uint8_t *o)
{
    brk_status_t st;
    const brk_break_t *bb = brk_get_break();
    uint32_t k = 2u, i, j, m;
    char t[24];
    brk_status(&st);
    o[0] = 10u;
    o[1] = (uint8_t)kind;
    if (kind == 8u) {                    /* BRK SEQ: off, pattern, row, name 12, the FX row's effect, effects, each lane
                                          * {steps, playing}, the K S H L lanes' 64 bits, the FX row's 64, their letters,
                                          * MIX's four {name 8, text 12}, the bar shown */
        o[k++] = (uint8_t)(poly_off || pl_in() == PL_THEBREAK);
        o[k++] = (uint8_t)pl_in();
        o[k++] = (uint8_t)pl_row();
        pl_name(pl_in(), t);
        k += ed_str(o + k, t, 12u);
        o[k++] = (uint8_t)(pl_fxsel % PL_FXN);
        o[k++] = (uint8_t)PL_FXN;
        for (i = 0; i < 5u; i++) {
            int32_t h = pl_step_now(&st, i);
            o[k++] = (uint8_t)pl_n(i);
            o[k++] = (uint8_t)(h < 0 ? 255 : h);
        }
        for (i = 0; i < 4u; i++)
            for (j = 0; j < 64u; j += 8u) {
                for (m = 0; m < 8u; m++)
                    o[k] = (uint8_t)(o[k] >> 1 | (j + m < pl_n(i) && pl_get(i, j + m) ? 0x80u : 0u));
                k++;
            }
        for (i = 0; i < 64u; i++) {
            uint8_t f = polyx_now->fx[i];
            o[k] = f;
            o[k + 64u] = f ? (uint8_t)pl_fx_mark(f)[0] : 0u;
            k++;
        }
        k += 64u;
        m = ui.plane;
        ui.plane = PL_MIX;
        for (i = 0; i < 4u; i++) {
            t[0] = 0;
            if (i < 3u)
                poly_value((int)i, t);
            else if (pl_next != PL_SAME)
                pl_name(pl_next, t);
            k += ed_str(o + k, i < 3u ? pl_kname((int)i) : "NEXT", 8u);
            k += ed_str(o + k, t, 12u);
        }
        ui.plane = (uint8_t)m;
        o[k++] = pl_dbar;
    } else if (kind == 1u) {             /* the black keys: layer, key, layout, REC MODE, functions, each layer's 13 (255
                                          * none), lit u16, the grid 50 (254 its own, 255 none), the ARP keys' effects 11 */
        o[k++] = (uint8_t)(ui.opage == 2u ? 1u : ui.opage == 7u ? 2u : 0u);
        o[k++] = ui.bk_sel;
        o[k++] = (uint8_t)bk_preset();
        o[k++] = (uint8_t)rec_bk();
        o[k++] = (uint8_t)BKF_N;
        for (j = 0; j < 13u; j++) {
            uint32_t sf = selb_fn(j), rf = recb_fn(j);
            o[k + j] = j < 11u ? (uint8_t)bk_fn(j) : 255u;
            o[k + 13u + j] = sf ? (uint8_t)(sf - 1u) : 255u;
            o[k + 26u + j] = rf ? (uint8_t)(rf - 1u) : 255u;
        }
        k += 39u;
        for (m = 0, j = 0; j < 11u; j++)
            m |= (uint32_t)(bk_fn(j) == BKF_ARP ? arpk_lit(j) : bk_fn(j) == BKF_NTE ? ntk_on(j) : BK_LIT(bk_fn(j), j, &st)) << j;
        o[k++] = (uint8_t)m;
        o[k++] = (uint8_t)(m >> 8);
        memset(o + k, 255, KY_R * 10u);  /* (its rows: as many as the families' names, table 6) */
        for (j = 0; j < KY_N; j++)
            o[k + ky_cell(j)] = j ? (uint8_t)(KY_FN[j] - 1u) : 254u;
        k += KY_R * 10u;
        for (j = 0; j < 11u; j++)
            o[k++] = (uint8_t)arpk_fx(j);
    } else if (kind == 2u) {             /* ARP: on u16, latched u16, the last, LATCH, the amounts 16, the routes 16 */
        m = ovl_sounding() | ovl_held | ovl_latched | ovl_pad_bits();
        o[k++] = (uint8_t)m;
        o[k++] = (uint8_t)(m >> 8);
        o[k++] = (uint8_t)ovl_latched;
        o[k++] = (uint8_t)(ovl_latched >> 8);
        o[k++] = (uint8_t)ov_e(0u);
        o[k++] = (uint8_t)(set.ovl_latch != 0u);
        for (i = 0; i < 16u; i++) {
            o[k + i] = set.ovl_amt[i];
            o[k + 16u + i] = (uint8_t)arp_route(i);
        }
        k += 32u;
#if !LB_CUT_MOTION
    } else if (kind == 3u) {             /* MOTION: kind, the one playing, REC, place i16, length u16, MOT off, lane, the
                                          * kind's name 8, the lanes' functions 4 x 12, their values 4 x 64 (255 none) */
        uint32_t mc = mo_cur(), kd = mo_of();
        int32_t p = mo_pos(&st);
        o[k++] = (uint8_t)kd;
        o[k++] = (uint8_t)mc;
        o[k++] = mo_arm;
        o[k++] = (uint8_t)p;
        o[k++] = (uint8_t)((uint32_t)p >> 8);
        o[k++] = (uint8_t)(kd ? mo_len(kd) : 0u);
        o[k++] = (uint8_t)((kd ? mo_len(kd) : 0u) >> 8);
        o[k++] = (uint8_t)mo_off();
        o[k++] = mo_lane;
        k += ed_str(o + k, MO_KIND_NAME[kd % MO_KINDS], 8u);
        if (!mc && kd)
            mc = mo_base(kd) + 1u;
        for (i = 0; i < MO_LANES; i++) {
            uint32_t f = mc ? mo.fn[mc - 1u][i] : 0u;
            ed_str(o + k + 12u * i, f && f <= SK_N ? SK_NAME[f - 1u] : "", 12u);
            for (j = 0; j < MO_STEPS; j++)
                o[k + 48u + 64u * i + j] = f ? mo.v[mc - 1u][i][j] : MO_NONE;
        }
        k += 48u + 64u * MO_LANES;
#endif
    } else if (kind == 4u) {             /* CHAOS: part, on, slices, the step, the loop's slices 32 as written and as heard
                                          * (255 none), reversed u32, ratchets 32, the part's knobs 4 x {8, 12}, roles */
        uint32_t ns = bb ? (bb->nslices < 64u ? bb->nslices : 64u) : 0u, rv = 0u;
        o[k++] = ui.page == PG_CHAOS && ui.chpg < 3u ? ui.chpg : 0u;
        o[k++] = (uint8_t)(!chaos_off && kx2.ch_tag == CH_TAG && (kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2]));
        o[k++] = (uint8_t)ns;
        o[k++] = (uint8_t)(st.playing ? st.step % 32 : 255);
        for (i = 0; i < 32u; i++) {
            brk_step_t s;
            uint8_t pl0 = 255u;
            brk_step_get(i, &s);
            if (s.on && s.slice >= 0)
                pl0 = (uint8_t)s.slice;
            else if (s.on && bb && bb->len) {   /* (the loop's own: the slice starting within this step, as heard) */
                uint32_t a = bb->len / 32u * i, z = a + bb->len / 32u;
                for (j = 0; j < ns; j++)
                    if (bb->slice[j] >= a && bb->slice[j] < z) {
                        pl0 = (uint8_t)j;
                        break;
                    }
            }
            o[k + i] = pl0;
            brk_chaos_peek(i, &s);
            o[k + 32u + i] = s.on && s.slice >= 0 ? (uint8_t)s.slice : 255u;
            rv |= (uint32_t)((s.flags & STEP_REVERSE) != 0) << i;
            o[k + 68u + i] = s.ratchet;
        }
        o[k + 64u] = (uint8_t)rv;
        o[k + 65u] = (uint8_t)(rv >> 8);
        o[k + 66u] = (uint8_t)(rv >> 16);
        o[k + 67u] = (uint8_t)(rv >> 24);
        k += 100u;
        for (i = o[2] * 4u, m = i + 4u; i < m; i++) {
            chaos_value((int)i, t);
            k += ed_str(o + k, CH_NAME[i] ? CH_NAME[i] : "", 8u);
            k += ed_str(o + k, t, 12u);
        }
        for (i = 0; i < ns; i++)
            o[k++] = bb->roles[i];
    } else if (kind == 5u) {             /* SPLIT: on this break, on, A's bar, B's bar, A 12, B 12, B LEVEL 12 */
        o[k++] = (uint8_t)(set.brk < WK_NB);
        o[k++] = (uint8_t)split_on();
        o[k++] = (uint8_t)(split_bars_of(set.brk) & 1u);
        o[k++] = (uint8_t)(split_bars_of(set.brk) >> 1 & 1u);
        k += ed_str(o + k, break_name(set.brk), 12u);
        k += ed_str(o + k, break_name(split_b_of(set.brk)), 12u);
        split_value(SPT_LEVEL, t);       /* (25 Dec 2026: B LEVEL, no page's any more: op 1's SPT_LEVEL turns it) */
        k += ed_str(o + k, t, 12u);
    } else if (kind == 6u) {             /* DROP, BUILD, BUILD BRK: each knob {12, 12}; CRASH 8, BUILD KICK 12, state (2 a
                                          * build, 1 waiting), its progress 0..200, playing */
        uint8_t pg = ui.page, tp = ui.tpage, was = ui.dp_part;
        for (i = 0; i < 3u; i++) {
            ui.page = PG_TRACK;
            ui.tpage = 2u;
            ui.dp_part = (uint8_t)i;
            for (j = 0; j < 4u; j++) {
                t[0] = 0;
                knob_value((int)j, t);
                k += ed_str(o + k, knob_name((int)j), 12u);
                k += ed_str(o + k, t, 12u);
            }
        }
        ui.page = pg;
        ui.tpage = tp;
        ui.dp_part = was;
        t[0] = 0;
        if (set.drop_crash) {
            int_text(set.drop_crash, t);
            text_cat(t, "%");
        } else
            text_cat(t, "OFF");
        k += ed_str(o + k, t, 8u);
        t[0] = 0;
        drop_kick_text(t);
        k += ed_str(o + k, t, 12u);
        o[k++] = (uint8_t)(build_p >= 0.0f ? 2u : build_wait ? 1u : 0u);
        o[k++] = (uint8_t)(build_p >= 0.0f ? brk_clampf(build_p, 0.0f, 1.0f) * 200.0f : 0.0f);
        o[k++] = (uint8_t)(st.playing != 0);
    } else if (kind == 7u) {             /* STEP: steps, the one written next, playing, the step playing (255), slices,
                                          * each step's st[k][0] 64, ROLL 64, the slices' roles 64 */
        uint32_t n = pat_len(), ns = bb ? (bb->nslices < 64u ? bb->nslices : 64u) : 0u;
        n = n < 64u ? n : 64u;
        o[k++] = (uint8_t)n;
        o[k++] = (uint8_t)(rec_step % pat_len());
        o[k++] = (uint8_t)(st.playing != 0);
        o[k++] = (uint8_t)(st.playing ? (uint32_t)st.step % pat_len() : 255u);
        o[k++] = (uint8_t)ns;
        for (i = 0; i < 64u; i++) {
            o[k + i] = i < n ? pat_now()->st[i][0] : 0u;
            o[k + 64u + i] = i < n ? (uint8_t)sroll_of(set.pattern, i) : 0u;
            o[k + 128u + i] = i < ns ? bb->roles[i] : 0u;
        }
        k += 192u;
    }
    return k;
}
/* WHAT NO PAGE OF THE FM-1 TURNS ANY MORE (25 Dec 2026): an effect's MORE and MOD, COMP's three bands, MASTER's COMP: its ratio and times,
 * DUCK's, the drums THRU the chain, SWING (SEQ, its row P), the filters' KICK SWITCH. Read and written as numbers, a save's own; their names, units and steps are the
 * Studio's (editor.js REST). 14 {14, what, i, v u16}: what 0..5 a slot's MORE and MOD (brk_fxx_t: 8; 4, 5 the KICK's two), 8..13 its COMP's
 * bands (brk_mbc_t: 19, then SOLO), 16 the mix's (RB); i past the last: read alone; else the i-th set to v (a setting 0..1: 0..4800)
 * -> {14, what, the slot's effect, how many, each u16} */
static uint32_t edx_rest(const uint8_t *u, uint8_t *o)
{
    static uint8_t *const RB[] = {&set.comp_ratio, &set.comp_att, &set.comp_rel, &set.duck_att, &set.duck_rel, &set.drums_chain, &set.swing, &set.rsv};
    static const uint8_t RT[] = {7u, 100u, 100u, 100u, 100u, 1u, 75u, KSW_N - 1u};
    uint32_t w = u[1], s = w & 7u, i = u[2], v = (uint32_t)u[3] | (uint32_t)u[4] << 8, k = 4u, n = 0u;
    float *f = 0;
    brk_mbc_t *m = mbc_at(s);
    if (w == 16u)
        n = sizeof RT;
    else if (s < BRK_FX_ALL && w < 16u)
        f = w < 8u ? fxx_of(s)->x : m->thr, n = w < 8u ? 8u : 20u;
    if (i < n) {
        if (!f) {
            v = v < RT[i] ? v : RT[i];
            *RB[i] = (uint8_t)(i == 7u ? 0x50u | v : i == 6u && v < 50u ? 50u : v);
            changed();
        } else if (i == 19u)
            m->solo = (uint8_t)(v < MB_BANDS ? v : MB_BANDS);
        else
            f[i] = v < 4800u ? (float)v * (1.0f / 4800.0f) : 1.0f;
        if (f)
            fx_wake(s);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    o[0] = 14u;
    o[1] = (uint8_t)w;
    o[2] = (uint8_t)(f ? fx_ty(s) : 0u);
    o[3] = (uint8_t)n;
    for (i = 0; i < n; i++) {
        v = !f ? i == 7u ? ksw_mode() : *RB[i] : i == 19u ? m->solo : (uint32_t)(f[i] * 4800.0f + 0.5f);
        o[k++] = (uint8_t)v;
        o[k++] = (uint8_t)(v >> 8);
    }
    return k;
}
static uint32_t edx_names(uint32_t tb, uint8_t *o)
{
    static const struct { const char *const *t; uint8_t n; } EX_TBL[9] = {
        {BKF_NAME, BKF_N}, {BKF_LONG, BKF_N}, {OVL_NAME, OVL_N}, {SK_NAME, SK_N}, {PL_FX_NAME, PL_FXN},
        {SROLL_NAME, BRK_SROLL_N}, {KY_FAM, KY_R}, {BKP_NAME, BKP_N}, {MO_KIND_NAME, MO_KINDS}};
    uint32_t k = 0u, i, n = tb < 9u ? EX_TBL[tb].n : 0u;
    o[k++] = 11u;
    o[k++] = (uint8_t)tb;
    o[k++] = (uint8_t)n;
    for (i = 0; i < n && i < 64u; i++)
        k += ed_str(o + k, EX_TBL[tb].t[i], 16u);
    return k;
}
static int edx_sysex(const uint8_t *u, uint32_t len)
{
    uint8_t *o = ed_o;
    uint32_t n = 0u;
    int ok = 1;
    if (len < 2u)
        return 0;
    ex_t = plat_ms();
#if LB_CUSTOM || MS_NOTRK                /* (19 Dec 2026, the CUSTOM's Studio: what it leaves out refused, code 2: a track
                                          * read, written or played, a drum's RGB, the MOTION view) */
    if ((u[0] >= 3u && u[0] <= 5u) || (LB_CUT_DRUMS && u[0] == 7u && u[1] >= 1u && u[1] <= 3u) ||
        (LB_CUT_MOTION && u[0] == 10u && u[1] == 3u)) {
        o[n++] = u[0];
        ed_reply(13u, 2u, o, n);
        return 1;
    }
#endif
    if (u[0] == 2u && len >= 5u)
        ok = edx_page(u, len, o, &n);
#if !LB_CUSTOM && !MS_NOTRK
    else if (u[0] == 3u)
        n = edx_track(u[1], o);
    else if (u[0] == 4u) {
        edx_track_write(u, len);
        n = edx_track(u[1], o);
    } else if (u[0] == 5u) {             /* (16 Dec 2026: PLAY and PICK carry the track: without it, nothing; u[2] was
                                          * the stack's leftover, another message's byte) */
        if (u[1] == 1u && len >= 3u) {
            set.trk = (uint8_t)(u[2] % NTRACKS);
            track_play(0);
        } else if (u[1] == 2u && ui.trk_on)
            track_stop("STOPPED");
        else if (u[1] == 3u && len >= 3u) {
            set.trk = (uint8_t)(u[2] % NTRACKS);
            ui.trk_cur = 0u;
            changed();
        }
        n = edx_track(set.trk, o);
    }
#endif
    else if (u[0] == 6u)
        n = edx_bank(u[1], o);
    else if (u[0] == 9u)
        n = edx_model(o);
    else if (u[0] == 10u && len >= 6u) {
        if (u[2])
            ok = edx_vedit(u[1], u[2], u[3], u[4], (int8_t)u[5]);
        n = edx_view(u[1], o);
    } else if (u[0] == 11u)
        n = edx_names(u[1], o);
    else if (u[0] == 14u && len >= 5u)
        n = edx_rest(u, o);
    else if (u[0] == 12u && len >= 4u) { /* INPUT {12, op, a, b}: 1 button a (B_*) down b, 2 key a (0..26) down b, 3
                                          * encoder a (EN_*) turned b (int8), 0 everything let go -> {12, op} */
        if (u[1] == 1u && u[2] < 16u)
            ex_btn = (uint16_t)(u[3] ? ex_btn | 1u << u[2] : ex_btn & ~(1u << u[2]));
        else if (u[1] == 2u && u[2] < 27u)
            ex_keys = u[3] ? ex_keys | 1u << u[2] : ex_keys & ~(1u << u[2]);
        else if (u[1] == 3u && u[2] < 7u)
            ex_enc[u[2]] = (int8_t)clamp(ex_enc[u[2]] + (int8_t)u[3], -100, 100);
        else if (u[1] == 0u)
            ex_keys = ex_btn = 0u;
        else
            ok = 0;
        o[n++] = 12u;
        o[n++] = u[1];
    }
    else if (u[0] == 7u && len >= 4u)
        n = edx_rgb(u, o);
    else if (u[0] == 8u && len >= 4u) {
        uint32_t v = (uint32_t)u[2] | (uint32_t)u[3] << 8;
        if (u[1] == 4u) {                /* the breaks' names */
            uint32_t i;
            o[n++] = 8u;
            o[n++] = (uint8_t)n_breaks;
            for (i = 0; i < n_breaks && i < 40u; i++)
                n += ed_str(o + n, break_name(i), 12u);
        } else {
            if (u[1] == 1u && !ext_active()) {
                set.tempo_x10 = (uint16_t)clamp((int32_t)v, 400, 3000);
                changed();
            } else if (u[1] == 2u && v < n_breaks)
                break_ask(v);
            else if (u[1] == 3u) {       /* (as PLAY) */
                transport(!playing_now(), 0);
                muted = 0u;
            }
            n = edx_status(o, u, 0u);
        }
    } else
        return 0;
    ed_reply(13u, ok ? 0u : 2u, o, n);
    return 1;
}
#ifdef PLAT_HOST
/* a scenario's: `edxall FILE`: every number the Studio and the VST can ask, asked as they ask it: what each knob of a page (its PG_*, a, b),
 * of a KICK's part and of a drum's is called and says, the KICK's parts listed, the names' tables; a line an answer, held against FILE's
 * (tests/edxall.lst), and what was asked has left everything as it was. `edxall` alone prints them: the list to look at, line by line,
 * then to keep, once a function has moved */
static int host_fails;                   /* (host.c's) */
static struct { FILE *f; uint32_t n, bad; } ea;
static void ea_line(const char *t)
{
    char l[2048];
    ea.n++;
    if (!ea.f) {
        puts(t);
        return;
    }
    do
        if (!fgets(l, sizeof l, ea.f))
            strcpy(l, "(no more)");
    while (l[0] == '#');
    l[strcspn(l, "\n")] = 0;
    if (strcmp(l, t) && ++ea.bad <= 8u)
        printf("FAIL edxall, now   %s\n             the list %s\n", t, l);
}
static char *ea_cards(char *t, const uint8_t *c)   /* four cards {name 12, text 16, bar}: NAME=TEXT~BAR */
{
    uint32_t i;
    if (ed_code == 2u)
        return t + sprintf(t, " nothing");
    for (i = 0; i < 4u; i++, c += 29u)
        t += !c[0] ? sprintf(t, " %s-", i ? "| " : "") : c[28] == 255u ? sprintf(t, " %s%.12s=%.16s", i ? "| " : "", c, c + 12)
             : sprintf(t, " %s%.12s=%.16s~%u", i ? "| " : "", c, c + 12, c[28]);
    return t;
}
/* a scenario's: `edxscan`: every value every setting can take, for the Studio's lists (tools/studio_opts.py --sim): each asked as the Studio asks
 * it, turned down to its end, then up, a line a setting {"a": its address, "n": its name, "k": the first knob's value then, "w": 1 it goes
 * round, "v": [..]}; again for each value of the first knob where that one is a choice. Each in a copy of the machine (fork): nothing moves */
extern int fork(void), waitpid(int, int *, int);   /* (by hand: base's plat_host.c defines __attribute__ away, so a system header read here for */
extern void _exit(int);                            /* the first time gives its inline functions out whole, each calling itself: read, confstr ..) */
typedef struct { char a[20]; uint8_t cmd, b[5], at; } es_t;   /* (at: where its four cards start in the answer) */
static uint8_t es_buf[1400];
static const char *es_ask(const es_t *e, uint32_t kn, int32_t d)   /* its answer's card kn, the text; 0: no such card */
{
    uint8_t u[8];
    memcpy(u, e->b, 5u);
    off_gk = 0xFFFFu;                    /* (OFF's safety detent: not here) */
    off_gt = 0u;
    ed_o = es_buf;
    memset(es_buf, 0, sizeof es_buf);
    if (e->cmd == 8u) {
        u[2] = (uint8_t)kn, u[3] = (uint8_t)(int8_t)d;
        (void)ed_sysex(8u, u, 5u);
    } else {
        u[4] = (uint8_t)kn, u[5] = (uint8_t)(int8_t)d;
        (void)edx_sysex(u, 6u);
    }
    return ed_code == 2u || (kn < 4u && !es_buf[e->at + 29u * kn]) ? 0 : (const char *)es_buf + (kn < 4u ? e->at + 29u * kn + 12u : e->at + 116u);
}
static uint32_t es_walk(const es_t *e, uint32_t kn, char (*v)[17], uint32_t max, int *round)
{
    char was[17] = "", now[17];
    uint32_t i, same = 0u, n = 0u;
    const char *t = es_ask(e, kn, 0);
    *round = 0;
    if (!t)
        return 0u;
    snprintf(was, sizeof was, "%.16s", t);
    for (i = 0; i < 700u && same < 8u; i++) {
        snprintf(now, sizeof now, "%.16s", es_ask(e, kn, -1));
        same = strcmp(now, was) ? 0u : same + 1u;
        strcpy(was, now);
    }
    *round = same < 8u;
    strcpy(v[n++], was);
    for (same = i = 0u; i < 1400u && same < 8u && n < max; i++) {
        snprintf(now, sizeof now, "%.16s", es_ask(e, kn, 1));
        same = strcmp(now, v[n - 1u]) ? 0u : same + 1u;
        if (same)
            continue;
        if (*round && !strcmp(now, v[0]))
            break;
        strcpy(v[n++], now);
    }
    return n;
}
static void es_print(const es_t *e, uint32_t kn, char (*v)[17], uint32_t n, int round, const char *first)
{
    uint32_t i;
    (void)es_ask(e, kn, 0);
    printf("SCAN {\"a\":\"%s\",\"n\":\"%.12s\",\"k\":\"%s\",\"w\":%d,\"v\":[", e->a, kn < 4u ? (const char *)es_buf + e->at + 29u * kn : "*", first, round);
    for (i = 0; i < n; i++)
        printf("%s\"%s\"", i ? "," : "", v[i]);
    printf("]}\n");
}
static void es_one(const es_t *e)
{
    static char v[256][17], w[256][17];
    uint32_t i, j, n, m;
    int r, st;
    char first[17];
    int p;
    for (j = 0; j < 4u; j++) {
        fflush(stdout);
        if ((p = fork()) == 0) {
            snprintf(first, sizeof first, "%.16s", es_ask(e, 0u, 0) ? es_ask(e, 0u, 0) : "");
            n = es_walk(e, j, v, 256u, &r);
            if (n > 1u)
                es_print(e, j, v, n, r, first);
            for (i = 0; !j && i < n; i++) {   /* (the first one's a choice: the others under each; an amount: at its middle) */
                if (n > 34u && i != n / 2u)
                    continue;
                fflush(stdout);
                if ((p = fork()) == 0) {
                    for (m = 0; m < 80u && strcmp(es_ask(e, 0u, 0), v[i]); m++)
                        (void)es_ask(e, 0u, -1);
                    for (m = 1u; m < 4u; m++) {
                        fflush(stdout);
                        if ((p = fork()) == 0) {
                            uint32_t q = es_walk(e, m, w, 256u, &r);
                            if (q > 1u)
                                es_print(e, m, w, q, r, v[i]);
                            fflush(stdout);
                            _exit(0);
                        }
                        (void)waitpid(p, &st, 0);
                    }
                    _exit(0);
                }
                (void)waitpid(p, &st, 0);
            }
            fflush(stdout);
            _exit(0);
        }
        (void)waitpid(p, &st, 0);
    }
}
static void es_all(int on)               /* (on: once more with what others wait for turned up: DISTO, CHAOS, COMP .. ) */
{
    static const uint8_t ON[][4] = {{0, 80, 3, 20}, {0, 70, 0, 10}, {0, 74, 0, 10}, {0, 74, 2, 10}, {0, 79, 0, 2}, {0, 82, 0, 10}, {0, 83, 0, 10},
        {0, 84, 0, 1}, {0, 85, 0, 10}, {0, 86, 0, 10}, {0, 86, 1, 1}, {0, 87, 3, 1}, {0, 88, 0, 1}, {0, 78, 0, 2}, {0, 90, 0, 6}, {0, 89, 0, 6}, {0, 91, 0, 6},
        {PG_CHAOS, 1, 0, 20}, {PG_CHAOS, 3, 0, 1}, {PG_CHAOS, 2, 0, 1}, {PG_MIX, 3, 0, 20}, {PG_MIX, 2, 0, 20}, {PG_MIX, 6, 0, 6}, {PG_MIX, 5, 3, 3}, {PG_FX, 6, 0, 20}, {PG_FX, 6, 2, 20},
        {PG_SPLIT, 1, 0, 1}};
    static const uint8_t PG[][2] = {{PG_HOME, 0}, {PG_GEN, 0}, {PG_SPLIT, 1}, {PG_CHAOS, 1}, {PG_CHAOS, 2}, {PG_CHAOS, 3}, {PG_GLOBAL, 0},
        {PG_GLOBAL, GP_BREAK}, {PG_GLOBAL, 2}, {PG_GLOBAL, 3}, {PG_MIX, 0}, {PG_MIX, 5}, {PG_MIX, 3}, {PG_MIX, 6}, {PG_MIX, 2}, {PG_TRACK, 2},
        {PG_TRACK, 4}, {PG_TRACK, 6}, {PG_FX, 6}, {PG_OVL, 0}, {PG_OVL, 1}, {PG_OVL, 2}};
    static const uint8_t OLD[] = {0, 2, 4, 6, 8, 32, 33, 35, 36, 38, 40, 41, 42};
    static char v[64][17];
    uint32_t i, j, n;
    int st;
    int p;
    es_t e;
    for (i = 0; on && i < sizeof ON / sizeof ON[0]; i++) {
        e = ON[i][0] ? (es_t){.cmd = 13u, .b = {2u, ON[i][0], ON[i][1], 0u, 0u}, .at = 4u} : (es_t){.cmd = 8u, .b = {0u, ON[i][1], 0u, 0u, 0u}, .at = 2u};
        for (j = 0; j < ON[i][3]; j++)
            (void)es_ask(&e, ON[i][2], 1);
    }
    for (i = 0; i < sizeof PG / sizeof PG[0]; i++) {
        e = (es_t){.cmd = 13u, .b = {2u, PG[i][0], PG[i][1], 0u, 0u}, .at = 4u};
        snprintf(e.a, sizeof e.a, "p%u.%u", PG[i][0], PG[i][1]);
        es_one(&e);
    }
    for (i = 0; i < ED_MR + MR_N + sizeof OLD; i++) {
        uint32_t q = i < ED_MR + MR_N ? i : OLD[i - ED_MR - MR_N];
        if (i < ED_PG || q == ED_PG + KD_MORE || q == ED_PG + KD_FX1 || q == ED_PG + KD_FX2)
            continue;
        e = (es_t){.cmd = 8u, .b = {0u, (uint8_t)q, 0u, 0u, 0u}, .at = 2u};
        snprintf(e.a, sizeof e.a, "k%u", q);
        es_one(&e);
    }
    for (i = 0; i < 3u; i++)
        for (j = 0; j < 3u; j++) {
            e = (es_t){.cmd = 8u, .b = {(uint8_t)(i + 1u), (uint8_t)(j < 2u ? DR_NUM + j : 2u), 0u, 0u, 0u}, .at = 2u};
            snprintf(e.a, sizeof e.a, "d%u.%u", i + 1u, e.b[1]);
            es_one(&e);
        }
    for (i = 1; i < BRK_NFXT; i++) {     /* the effects, each put in the first slot */
        fflush(stdout);
        if ((p = fork()) == 0) {
            fx_new(0u, i, 0);
            e = (es_t){.cmd = 13u, .b = {2u, PG_FX, 0u, 0u, 0u}, .at = 4u};
            snprintf(e.a, sizeof e.a, "f%.12s", fx_name(0u));
            es_one(&e);
            fflush(stdout);
            _exit(0);
        }
        (void)waitpid(p, &st, 0);
    }
    for (i = 0; i < 3u; i++) {           /* PRESETS' wheels: a slot of the chain, the KICK's, SPACE's rooms */
        fflush(stdout);
        if ((p = fork()) == 0) {
            e = i == 1u ? (es_t){.cmd = 8u, .b = {0u, KP_BASE + 2u, 0u, 0u, 0u}, .at = 2u}
                        : (es_t){.cmd = 13u, .b = {2u, PG_FX, i ? 6u : 0u, 0u, 0u}, .at = 4u};
            if (i < 2u)
                fx_new(i ? BRK_FX_SLOTS : 0u, FXT_EMPTY, 0);
            snprintf(e.a, sizeof e.a, "%s", i == 2u ? "ROOMS" : i ? "FXK" : "FXL");
            n = es_walk(&e, 4u, v, 64u, &st);
            es_print(&e, 4u, v, n, st, "");
            fflush(stdout);
            _exit(0);
        }
        (void)waitpid(p, &st, 0);
    }
}
static int ed_cmd(const char *cmd, const char *a, const char *b)
{
    static uint8_t buf[1400];
    static __typeof__(set) set_;
    static __typeof__(set2) set2_;
    static __typeof__(pats) pats_;
    pos_t at, now;
    char t[2048], *e;
    uint32_t p, i, j, k;
    (void)b;
    if (!strcmp(cmd, "edxscan")) {
        for (p = 0; p < 2u; p++) {
            int q;
            int st;
            fflush(stdout);
            if ((q = fork()) == 0) {
                es_all((int)p);
                fflush(stdout);
                _exit(0);
            }
            (void)waitpid(q, &st, 0);
        }
        return 1;
    }
    if (strcmp(cmd, "edxall"))
        return 0;
    pos_get(&at);
    memcpy(&set_, &set, sizeof set);
    memcpy(&set2_, &set2, sizeof set2);
    memcpy(&pats_, &pats, sizeof pats);
    memset(&ea, 0, sizeof ea);
    if (a[0] && !(ea.f = fopen(a, "r"))) {
        printf("FAIL edxall: no file %s\n", a);
        host_fails++;
        return 1;
    }
    ed_o = buf;
    for (p = 0; p < 16u; p++)
        for (i = 0; i < 10u; i++)
            for (j = 0; j < (p == PG_FX && i < BRK_FX_SLOTS + 2u ? 3u : p == PG_OVL && i && i < 3u ? 11u : 1u); j++) {
                uint8_t u[6] = {2u, (uint8_t)p, (uint8_t)i, (uint8_t)j, 0u, 0u};
                memset(buf, 0, sizeof buf);
                (void)edx_sysex(u, 6u);
                e = t + sprintf(t, "page %u %u %u:", p, i, j);
                e = ea_cards(e, buf + 4);
                if (p == PG_FX && ed_code != 2u)
                    sprintf(e, " + %.12s, part %u of %u", buf + 120, buf[133] + 1u, buf[134]);
                ea_line(t);
            }
    for (i = 0; i < 4u; i++)             /* the KICK's parts, the drums' */
        for (p = 0; p < (i ? DR_NUM + 2u : ED_MR + MR_N); p++)
            for (j = 0; j < (!i && (p == 13u || p == 14u) ? 3u : 1u); j++) {
                uint8_t u[5] = {(uint8_t)i, (uint8_t)p, 0u, 0u, (uint8_t)j};
                memset(buf, 0, sizeof buf);
                (void)ed_sysex(8u, u, 5u);
                e = t + sprintf(t, "%s %u%s:", i ? DRUM_NAME[i] : "kick", p, j ? j == 1u ? " more" : " mod" : "");
                e = ea_cards(e, buf + 2);
                ea_line(t);
            }
    memset(buf, 0, sizeof buf);
    (void)ed_sysex(7u, buf + 1390, 0u);
    for (i = 0, k = 4u; i < buf[3]; i++) {
        uint32_t n = buf[k + 8u];
        e = t + sprintf(t, "list %.8s:", buf + k);
        for (k += 9u; n; n--, k += 14u)
            e += sprintf(e, " %u %.12s,", buf[k], buf + k + 1);
        ea_line(t);
    }
    for (i = 0; i <= 16u; i++) {         /* what no page turns any more */
        uint8_t u[5] = {14u, (uint8_t)i, 255u, 0u, 0u};
        memset(buf, 0, sizeof buf);
        (void)edx_sysex(u, 5u);
        e = t + sprintf(t, "rest %u: effect %u:", i, buf[2]);
        for (j = 0; j < buf[3]; j++)
            e += sprintf(e, " %u", buf[4 + 2u * j] | buf[5 + 2u * j] << 8);
        if (buf[3])
            ea_line(t);
    }
    for (i = 0; i < 9u; i++) {
        uint8_t u[2] = {11u, (uint8_t)i};
        memset(buf, 0, sizeof buf);
        (void)edx_sysex(u, 2u);
        e = t + sprintf(t, "names %u, %u:", i, buf[2]);
        for (j = 0; j < buf[2]; j++)
            e += sprintf(e, " %.16s,", buf + 3 + 16u * j);
        ea_line(t);
    }
    pos_get(&now);
    if (memcmp(&at, &now, sizeof at) || memcmp(&set_, &set, sizeof set) || memcmp(&set2_, &set2, sizeof set2) || memcmp(&pats_, &pats, sizeof pats)) {
        printf("FAIL edxall: something asked has moved the screen or a setting\n");
        host_fails++;
    }
    if (ea.f) {
        host_fails += ea.bad;
        printf("%s edxall: %u answers, %u not the list's\n", ea.bad ? "FAIL" : "  ok", ea.n, ea.bad);
        fclose(ea.f);
    }
    return 1;
}
#endif
/* LOAF BREAKER (0.9.45, FLEXOR: the site's IMPORT page): the drum kit (app.c KIT_AT), zone 2 of the break manager's
 * commands: 1 INFO -> {capacity u32, size u32 (0: none), then each drum {samples u32, rate u32, name 12}}; 2 BEGIN
 * {size u32}: its sectors erased, the samples silent; 3 DATA {offset u32 (16 on), bytes}; 4 COMMIT {the 16-byte
 * header}: written last, the kit checked; 5 READ {offset u32, count u32 (256 at most)} -> {offset u32, bytes}; 6 DELETE.
 * The same answers (CODE 1 playing, 2 size, 3 flash, 4 doesn't
 * check); writes only while stopped */
static uint32_t kit_size;
static int kit_sysex(uint32_t cmd, const uint8_t *u, uint32_t len)
{
    uint32_t code = 0u, i;
    if (cmd == 1u) {
        uint8_t r[8u + 3u * 20u];
        const uint32_t *h = (const uint32_t *)(const void *)plat_data(KIT_AT);
        uint32_t v, w[2];
        w[0] = KIT_CAP;
        w[1] = kit_has ? 16u + h[2] : 0u;
        memcpy(r, w, 8u);
        for (v = 0; v < 3u; v++) {
            const kit_ent_t *e = kit_ent(v);
            uint32_t q[2];
            char t[13];
            q[0] = e ? e->len : 0u;
            q[1] = e ? e->rate : 0u;
            kit_name(v, t);
            memcpy(r + 8u + v * 20u, q, 8u);
            memcpy(r + 16u + v * 20u, t, 12u);
        }
        cu_reply(0x21u, 0u, r, sizeof r);
        return 1;
    }
    if (cmd == 5u) {                     /* READ {offset u32, count u32 (256 at most)} -> {offset u32, bytes}: any time */
        uint8_t r[4u + 256u];
        uint32_t off = lb_rd32(u), k = lb_rd32(u + 4);
        if (len < 8u || k > 256u || off > KIT_CAP || k > KIT_CAP - off) {
            cu_reply(0x25u, 2u, 0, 0u);
            return 1;
        }
        memcpy(r, u, 4u);
        memcpy(r + 4, plat_data(KIT_AT + off), k);
        cu_reply(0x25u, 0u, r, 4u + k);
        return 1;
    }
    if (playing_now()) {
        app_say("STOP FIRST", "TO LOAD SAMPLES");
        cu_reply(0x20u | cmd, 1u, 0, 0u);
        return 1;
    }
    if (cmd == 2u || cmd == 6u) {        /* BEGIN, DELETE: the samples silent first (the render reads them) */
        for (i = 0; i < 3u; i++)
            perc_set_sample(i, 0, 0u, 0u);
        kit_has = 0u;
        kit_size = cmd == 2u ? lb_rd32(u) : 1u;
        if (cmd == 2u && (kit_size < KIT_HEAD || kit_size > KIT_CAP))
            code = 2u;
        for (i = 0; !code && i < (kit_size + 4095u) / 4096u; i++)
            if (plat_data_erase(KIT_AT + i * 4096u))
                code = 3u;
        if (cmd == 6u)
            kit_scan();
        if (cmd == 2u && !code)
            app_say("RECEIVING", "DRUM SAMPLES");
        if (code)
            kit_size = 0u;
    } else if (cmd == 3u) {              /* DATA: after the header, into what BEGIN erased */
        uint32_t off = lb_rd32(u), at, k;
        len -= 4u;
        if (!kit_size || len > 600u || off < 16u || off > kit_size || len > kit_size - off)
            code = 2u;
        for (i = 0; !code && i < len; i += k) {
            at = KIT_AT + off + i;
            k = 4096u - (at & 0xFFFu);
            k = k < len - i ? k : len - i;
            if (plat_data_write(at, u + 4 + i, k))
                code = 3u;
        }
        if (code)
            kit_size = 0u;
    } else if (cmd == 4u) {              /* COMMIT: the header last, then the whole checked */
        if (!kit_size || len < 16u || plat_data_write(KIT_AT, u, 16u))
            code = 3u;
        kit_size = 0u;
        kit_scan();
        if (!code && !kit_has)
            code = 4u;
        if (!code)
            app_say("DRUM SAMPLES", "LOADED: PRESETS");
        changed();
    } else
        return 0;
    if (code > 1u)
        app_say("SAMPLES NOT LOADED", code == 4u ? "THEY DON'T CHECK" : "FLASH OR SIZE");
    cu_reply(0x20u | cmd, code, 0, 0u);
    return 1;
}
/* (23 Dec 2026, the stack: app_sysex's frame held all of these at once, 6.6 KB of the main loop's, under the Studio's deepest calls;
 * each its own frame now, the Studio's request and answer 4 KB, the rest never beside them) */
#if !LB_CUT_STUDIO
static __attribute__((noinline)) int ed_status(const uint8_t *p, uint32_t n)   /* (the editor's STATUS: small, often; the
                                          * canvas left alone) */
{
    uint8_t q[16], o[32u + 240u * 4u], f[8u + (32u + 240u * 4u) * 8u / 7u + 8u];
    uint32_t m = unpack7(p + 4, n - 4u, q);
    if (q[0] != 1u)
        return 0;
    ex_t = plat_ms();
    cu_reply_in(f, 13u, 0u, o, edx_status(o, q, m));
    return 1;
}
static __attribute__((noinline)) void ed_studio(uint32_t cmd, const uint8_t *p, uint32_t n)   /* (LOAF BREAKER 0.9.43: the
                                          * Studio, any time; its bytes on the stack: the request 600, the answer 1120) */
{
    uint32_t buf[430], len;
    uint8_t *b = (uint8_t *)buf, *e = b;
    ed_o = b + 600;
    len = unpack7(p + 4, n - 4u > 600u ? 600u : n - 4u, e);
    ed_turned = (uint8_t)(cmd == 9u || cmd == 12u || (cmd == 8u && len >= 4u && e[3]) ||
                          (cmd == 13u && len >= 2u && (e[0] == 4u || e[0] == 5u || (e[0] == 8u && e[1] != 4u) ||
                                                      (e[0] == 2u && len >= 6u && e[5]) || (e[0] == 10u && len >= 3u && e[2]))));
    if (ed_turned && lu_all && !(cmd == 8u && !(e[0] & 3u) && e[1] == KP_PART_LOUD))
        lu_all_stop();                   /* (18 Dec 2026: MATCH ALL: an edit stops it first, as a press on the FM-1, back
                                          * on the player's kick; LEVEL's own knobs wait for its end) */
    if (cmd <= 10u)
        (void)ed_sysex(cmd, e, len);
    else if (cmd == 13u)                 /* (the rest: pages, tracks, the patterns, RGB, transport) */
        (void)edx_sysex(e, len);
    else if (cmd == 11u)                 /* (its sequencer) */
        ed_seq(0u);
    else if (len >= 5u)
        ed_seq(ed_step(e) ? 0u : 2u);
}
#endif
static __attribute__((noinline)) void cu_order(uint32_t cmd)   /* (1 Dec 2026) ORDER: the breaks as ALGORITHM plays them -> {1, n,
                                          * the break playing, 1 the player's order (0 the FM-1's own), the order (n break
                                          * numbers), every break's name (12 bytes each, by number)}; more than BORD_N: code 2 */
{
    uint8_t o[4u + BORD_N + 12u * BORD_N];
    const uint8_t *bk;
    uint32_t nb = n_breaks, i;
    if (nb > BORD_N) {
        cu_reply(cmd, 2u, 0, 0u);
        return;
    }
    o[0] = 1u;
    o[1] = (uint8_t)nb;
    o[2] = (uint8_t)set.brk;
    o[3] = (uint8_t)(set2.bord_tag == BORD_TAG);
    (void)bord_list(o + 4);
    for (i = 0; i < nb; i++) {
        const bank_slot_t *sl = slot_of(i, &bk);
        uint32_t k;
        for (k = 0; k < 12u; k++)
            o[4u + nb + 12u * i + k] = sl ? (uint8_t)sl->name[k] : (uint8_t)(k < 4u ? "AMEN"[k] : 0);
    }
    cu_reply(cmd, 0u, o, 4u + nb + 12u * nb);
}
static __attribute__((noinline)) int bord_save(uint8_t *o)   /* (28 Dec 2026: the order alone into the object as it is saved, o its scratch: written from the RAM, the
                                          * kicks' LABs, SYNTHs and trims not saved went with it, and a power-off gave the kick saved under them. None saved
                                          * yet, or one from before the orders: a whole SAVE. 0 done) */
{
    const uint32_t at = sizeof klab + (uint32_t)offsetof(set2_t, bord_tag), m = (uint32_t)(offsetof(set2_t, rollv) - offsetof(set2_t, bord_tag));
    int n = lbs_load(OBJ_KLAB, o, sizeof kls);
    if (n < (int)(at + m))
        return !save_now();
    memcpy(o + at, &set2.bord_tag, m);
    return plat_store_save(OBJ_KLAB, o, (uint32_t)n);
}
int app_sysex(const uint8_t *p, uint32_t n)
{
    uint8_t *u = (uint8_t *)(void *)cv_px, a[16];   /* (the canvas, its last blit done: lcd_sync) */
    uint32_t cmd, len, off, i, z, code = 0u;
    if (n < 4u || p[0] != 0x7Du || p[1] != 0x43u || p[2] != 0x48u)
        return 0;
    cmd = p[3] & 15u;
    z = p[3] >> 4 & 7u;
    if (z == 2u && cmd <= 6u) {          /* (0.9.45: the drum kit, IMPORT) */
        lcd_sync();
        ui.redraw |= RG_ALL;
        len = unpack7(p + 4, n - 4u > 700u ? 700u : n - 4u, u);
        return LB_CUT_DRUMS ? 0 : kit_sysex(cmd, u, len);   /* (the CUSTOM: no drums, no kit) */
    }
    if (z >= CU_NZ)
        return 0;
#if !LB_CUT_STUDIO                       /* (CUSTOM without STUDIO: its commands 7-13 answered by nothing) */
    if (!z && cmd == 13u && n >= 6u && n <= 20u && ed_status(p, n))
        return 1;
    if (!z && cmd >= 7u && cmd <= 13u) {
        ed_studio(cmd, p, n);
        return 1;
    }
#endif
    lcd_sync();
    ui.redraw |= RG_ALL;                 /* (the canvas taken: the screen drawn again) */
    len = unpack7(p + 4, n - 4u > 600u ? 600u : n - 4u, u);
    if (cmd == 14u && !z) {
        cu_order(p[3]);
        return 1;
    }
    if (cmd == 1u || cmd == 5u) {        /* INFO, READ: any time */
        if (cmd == 1u) {
            uint32_t v[1u + 3u * CU_NZ], y;
            v[0] = 2u | (uint32_t)playing_now() << 8 | n_user << 16 | CU_NZ << 24;
            for (y = 0; y < CU_NZ; y++) {
                const bank_header_t *h = (const bank_header_t *)plat_data(cu_at[y]);
                v[1u + 3u * y] = n_uz[y] | CU_ZS[y] << 8;
                v[2u + 3u * y] = CU_CAP(y);
                v[3u + 3u * y] = n_uz[y] ? 16u + h->data_size : 0u;
            }
            cu_reply(p[3], 0u, (const uint8_t *)v, sizeof v);
            return 1;
        }
        off = len >= 8u ? lb_rd32(u) : 0xFFFFFFFFu;   /* (16 Dec 2026: a body too short for both: refused, not the
                                          * canvas's leftovers read as the count; the drum kit's READ the same) */
        len = lb_rd32(u + 4);
        if (len > 256u || off > cu_cap[z] || len > cu_cap[z] - off) {
            cu_reply(p[3], 2u, 0, 0u);
            return 1;
        }
        for (i = 0; i < 4u; i++)
            a[i] = u[i];
        {                                /* {offset, bytes}: packed straight from the flash (a, then the bytes) */
            const uint8_t *src = plat_data(cu_at[z] + off);
            uint8_t *f = u;
            uint32_t k;
            f[0] = 0xF0; f[1] = 0x7D; f[2] = 0x43; f[3] = 0x48; f[4] = (uint8_t)(0x40u | p[3]); f[5] = 0u;
            k = 6u;
            for (i = 0; i < 4u + len; i += 7u) {   /* (the groups of 7 cross from the offset into the bytes) */
                uint8_t g[7];
                uint32_t j;
                for (j = 0; j < 7u; j++)
                    g[j] = i + j < 4u ? a[i + j] : i + j < 4u + len ? src[i + j - 4u] : 0u;
                k += pack7(g, 4u + len - i < 7u ? 4u + len - i : 7u, f + k);
            }
            f[k++] = 0xF7;
            (void)plat_sysex_send(f, k);
        }
        return 1;
    }
    if (playing_now()) {                 /* the writes stall the sound: stopped only */
        app_say("STOP FIRST", "TO LOAD A BREAK");
        cu_reply(p[3], 1u, 0, 0u);
        return 1;
    }
    if (cmd == 15u && !z) {              /* (1 Dec 2026) ORDER written: {n, n break numbers} (n 0: the FM-1's own order
                                          * again), kept by name in set2, saved at once */
        uint32_t nb = len ? u[0] : 0u, seen = 0u;
        if (nb && (nb != n_breaks || nb > BORD_N || len < 1u + nb))
            code = 2u;
        for (i = 0; !code && i < nb; i++)
            if (u[1u + i] >= n_breaks || seen >> u[1u + i] & 1u)
                code = 2u;
            else
                seen |= 1u << u[1u + i];
        if (!code) {
            memset(set2.bord, 0, sizeof set2.bord);
            for (i = 0; i < nb; i++) {
                const uint8_t *bk;
                const bank_slot_t *sl = slot_of(u[1u + i], &bk);
                uint32_t k;
                for (k = 0; k < 12u; k++)
                    set2.bord[i][k] = sl ? sl->name[k] : 0;
            }
            set2.bord_n = (uint8_t)nb;
            set2.bord_tag = nb ? (uint8_t)BORD_TAG : 0u;
            if (bord_save(u))
                code = 3u;
            else
                app_say("BREAK ORDER", nb ? "SAVED" : "AS BUILT");
        }
        cu_reply(p[3], code, 0, 0u);
        return 1;
    }
    if (cmd == 2u || cmd == 6u) {        /* BEGIN, DELETE: room made, the zone's breaks gone */
        uint32_t first = own_at() + (z ? n_uz[0] : 0u);   /* (the zone's first break, and those after it) */
        cu_size = cmd == 2u ? (len >= 4u ? lb_rd32(u) : 0u) : 1u;
        cu_z = z;
        if (cmd == 2u && (cu_size < 16u + 168u || cu_size > CU_CAP(z)))   /* (refused before a sector is erased: past
                                          * the zone, the size rounded up wrapped round 2^32, nothing erased, and DATA
                                          * then wrote anywhere in the data area, the saved objects too) */
            code = 2u;
        for (i = 0; !code && i < (cu_size + 4095u) / 4096u; i++)
            if (i >= CU_ZS[z] || plat_data_erase(CU_ZB[z] + i * 4096u))
                code = i >= CU_ZS[z] ? 2u : 3u;
        if (!code && !z && cu_at[0] == CU_OLD && plat_data_erase(CU_OLD))   /* (a 0.9.32 TEST's gone too) */
            code = 3u;
        if (code)
            cu_z = 0xFFu;
        if (set.brk >= first && set.brk < n_breaks)   /* (it was one of them, or after: the bank's first) */
            break_ask(n_synth);
        breaks_count();
        if (cmd == 6u)
            un_fix();                    /* (24 Dec 2026: the sixth break's number, after the player's own; BEGIN: at COMMIT) */
        if (cmd == 2u && !code)
            app_say("RECEIVING", "A BREAK");
    } else if (cmd == 3u) {              /* DATA: after the header, into what BEGIN erased, a sector at a time (a
                                          * write stays in one window) */
        uint32_t at, k;
        off = lb_rd32(u);
        len -= 4u;
        if (z != cu_z || len > 600u || off < 16u || off > cu_size || len > cu_size - off)
            code = 2u;
        for (i = 0; !code && i < len; i += k) {
            at = CU_ZB[z] + off + i;
            k = 4096u - (at & 0xFFFu);
            k = k < len - i ? k : len - i;
            if (plat_data_write(at, u + 4 + i, k))
                code = 3u;
        }
        if (!code && !cu_at_ok(CU_ZB[z] + off, len)) {   /* (an update record's mark: undone, refused) */
            plat_data_erase((CU_ZB[z] + off) & ~0xFFFu);
            plat_data_erase((CU_ZB[z] + off + len - 1u) & ~0xFFFu);
            code = 2u;
        }
        if (code)
            cu_z = 0xFFu;
    } else if (cmd == 4u) {              /* COMMIT: the header last, then the whole checked */
        if (z != cu_z || len < 16u || plat_data_write(CU_ZB[z], u, 16u))
            code = 3u;
        cu_z = 0xFFu;
        breaks_count();
        un_fix();
        if (!code && !n_uz[z])
            code = 4u;
        break_ask(n_uz[z] ? own_at() + (z ? n_uz[0] : 0u) : n_synth);   /* (LOAF BREAKER: the zone's first; or
                                          * the bank's first) */
    } else
        return 0;
    if (code > 1u)
        app_say("BREAK NOT LOADED", code == 4u ? "IT DOESN'T CHECK" : "FLASH OR SIZE");
    cu_reply(p[3], code, 0, 0u);
    return 1;
}
