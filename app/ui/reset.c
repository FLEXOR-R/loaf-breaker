/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: RESET (GLO's last tab, SPEC 2.8): one thing back as it came, a new FM-1's (factory.c, app.c def_*), and nothing its line
 * doesn't name. K1 or ALGORITHM picks it, K4 five detents to the right, then GLO. WIPE MEMORY, EVERYTHING (reset_all) and its screen here
 * too. (Part of app.c's unity: included by track.c; twenty-one items until 24 Dec 2026.) */

enum { RST_KICK, RST_KICKS, RST_DRUMS, RST_MIX, RST_KEYS, RST_SCENES, RST_WIPE, RST_ALL, NRST };   /* (RS_WHAT's, RS_TELL's places) */
#define RST_ON (pg_row() == R_RS)
static int rst_has(uint32_t w) { return (MS_FACT || w != RST_SCENES) && !(LB_CUT_DRUMS && w == RST_DRUMS); }
/* LOAF BREAKER (0.263, FLEXOR): WIPE MEMORY, before installing another firmware: every sector LOAF BREAKER saves in
 * (its objects: 0xB6000..0xDBFFF, 0xDE000..0xDFFFF; the panel's calibration, 0xDC000, every fm1-base firmware's, kept)
 * erased, one a frame (wipe_step, main.c each frame), the settings left unreadable (a first start's, if it comes back); then no
 * more saving until the FM-1 restarts. The next firmware finds that memory blank */
#define WIPE_LO 0xB6000u
#define WIPE_HI 0xE0000u
static uint32_t wipe_at;                 /* (the next sector; 0 idle) */
static void wipe_start(void)
{
    if (playing_now())
        transport(0, 0);                 /* (stopped first: an erase stops the sound) */
    wipe_at = WIPE_LO;
    set_dirty = 0u;
}
static void wipe_step(void)              /* (main.c, each frame: a sector) */
{
    if (!wipe_at)
        return;
    if (wipe_at == 0xDC000u)
        wipe_at = 0xDE000u;              /* (the panel's pair kept) */
    if (wipe_at < WIPE_HI) {
        char t[20] = "", n[8];
        plat_data_erase(wipe_at);
        int_text((int32_t)((wipe_at - WIPE_LO) / 0x1000u + 1u), n);
        text_cat(t, n);
        text_cat(t, " / 40");
        app_say("WIPING", t);
        wipe_at += 0x1000u;
        return;
    }
    {
        uint32_t z = 0u;                 /* (the settings: too short to read, a first start's next time) */
        plat_store_save(OBJ_SETTINGS, &z, sizeof z);
    }
    wipe_at = 0u;
    wiped = 1u;
    app_say(RS_WHAT[RST_WIPE], "DONE");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
#define RST_TURNS 5u                     /* the detents of K4 that ask, each within 2 s of the last */
#define RST_COOL 3000u                   /* after a reset the page's knobs do nothing this long, DONE left to read */
#define RST_ASK_MS 5000u                 /* the five done: GLO within this, or nothing */
static uint32_t rst_age(uint32_t t) { return (plat_ms() | 1u) - t; }   /* (ms since a stamp, odd as the stamps are: else one of this very
                                          * millisecond, an even one, is "long ago" and the detent lost: rstclick, tools/san_sc.sh) */
static int rst_cool(void) { return ui.rst_done && rst_age(ui.rst_done) < RST_COOL; }
static int rst_live(void) { return ui.rst_n && rst_age(ui.rst_arm) < 2000u; }
static int rst_asking(void) { return ui.rst_ask && rst_age(ui.rst_ask) < RST_ASK_MS; }
static uint32_t rst_lit(void) { return rst_cool() || rst_asking() ? RST_TURNS : rst_live() ? ui.rst_n : 0u; }   /* (the boxes lit) */
static const char *rs_name(uint32_t p, uint32_t k) { (void)p; return !k ? "WHAT" : k == 3u ? "RESET" : 0; }
static void rs_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t n = rst_lit();
    (void)p;
    t[0] = 0;
    text_cat(t, !k ? RS_WHAT[ui.rst_sel] : rst_cool() ? "DONE" : n == RST_TURNS ? "PRESS GLO" : n ? "0 / 5" :
             ui.rst_sel == RST_SCENES && playing_now() ? RS_STOP : "TURN x5");
    if (k && n && n < RST_TURNS)
        t[0] = (char)('0' + n);
}
static float rs_norm(uint32_t p, uint32_t k) { (void)p; return k ? (float)rst_lit() * 0.2f : -1.0f; }
static char rs_to[20];                   /* READY SCENES: where they would go, or have just gone; empty: no room */
static int rst_cant(void)                /* (it plays, or there is no room: said, nothing counted) */
{
    if (ui.rst_sel != RST_SCENES)
        return 0;
    rdy_text(rs_to);
    if (playing_now())
        app_say(RS_WHAT[RST_SCENES], RS_STOP);
    else if (!rs_to[0])
        app_say(RS_NO1, RS_NO2);
    else
        return 0;
    return 1;
}
static void rs_turn(uint32_t p, uint32_t k, int32_t d)
{
    (void)p;
    if (rst_cool())
        return;
    if (!k) {                            /* (WHAT, an end each side, over what this FM-1 hasn't; the detents start again) */
        uint32_t w = ui.rst_sel;
        do
            w += d > 0 ? 1u : ~0u;
        while (w < NRST && !rst_has(w));
        if (w < NRST)
            ui.rst_sel = (uint8_t)w;
        d = -1;
    }
    if (d < 0)                           /* (back a detent: never mind) */
        ui.rst_n = 0u, ui.rst_ask = 0u;
    else if (!rst_asking() && !rst_cant()) {
        ui.rst_n = (uint8_t)(rst_live() ? ui.rst_n + 1u : 1u);
        ui.rst_arm = plat_ms() | 1u;
        if (ui.rst_n >= RST_TURNS)
            ui.rst_n = 0u, ui.rst_ask = ui.rst_arm;
    }
}
static int rs_algo(int32_t d)            /* (the lines, round, as every page's: K1 alone has an end each side) */
{
    uint32_t w = ui.rst_sel;
    rs_turn(0u, 0u, d);
    if (w == ui.rst_sel && !rst_cool())
        ui.rst_sel = d > 0 ? RST_KICK : RST_ALL;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return 1;
}
static int rs_presets(int32_t d) { (void)d; foot_say(GL_KNOBS); return 1; }
static void rst_poll(void)               /* (app_frame: what has had its time; GLO not pressed, or the page left: nothing reset) */
{
    uint32_t n = ui.rst_n | ui.rst_ask | ui.rst_done;
    wipe_step();
    if (ui.rst_done && !rst_cool())
        ui.rst_done = 0u;
    if (ui.rst_n && !rst_live())
        ui.rst_n = 0u;
    if (ui.rst_ask && !(rst_asking() && RST_ON)) {
        ui.rst_ask = 0u;
        app_say("RESET", "CANCELLED");
    }
    if (n != (ui.rst_n | ui.rst_ask | ui.rst_done) && RST_ON)
        ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void reset_do(uint32_t w);
static int rst_confirm(void)             /* (GLO: the five done, the reset; 1 done, 0 GLO's own) */
{
    uint32_t w = ui.rst_sel;
    if (!RST_ON || !rst_asking())
        return 0;
    ui.rst_ask = 0u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    if (rst_cant())                      /* (PLAY pressed since) */
        return 1;
    ui.rst_done = plat_ms() | 1u;
    if (w == RST_WIPE)
        wipe_start();
    else {
        if (w == RST_ALL)
            reset_all();                 /* (its own screen says so) */
        else if (w == RST_SCENES) {
            if (fact_ready())
                app_say(RS_WHAT[w], rs_to);
            else                         /* (the group left not saved: said) */
                ui.rst_done = 0u;
        }
        else {
            reset_do(w);
            app_say(RS_WHAT[w], "DONE");
        }
        pg_load();                       /* (every page told: the settings are others) */
    }
    return 1;
}
static void kick_rest(void)              /* the kick in hand: what fact_kick keeps, for a kick put on another's place (its level but) */
{
    def_kfx();
    fact_knobs();
    changed_fx();
}
#if !(LB_KM2 && LB_AG)                   /* (the editions without MOTEUR 2: that number's built-in one) */
static void fact_kick(uint32_t k) { kick_mem_go(k); kick_preset(&set.kick, kmem_pre(k)); }
#endif
static void reset_do(uint32_t w)
{
    uint32_t k, was = set.kslot % KICK_MEMS;
    if (w == RST_KICK) {                 /* the kick playing, its number's own; its steps and the KICK level kept */
        fact_kick(was);
        kick_rest();
        pats.kfm_ok = 0u;                /* (what each effect was on the kicks' FX: forgotten) */
    } else if (w == RST_KICKS) {         /* the twenty, the one playing still in hand */
        fact_kicks();
        for (k = 0; k < KICK_MEMS; k++) {
            kick_mem_go(k);
            kick_rest();
        }
        kick_mem_go(was);
        pats.kfm_ok = 0u;
    } else if (!LB_CUT_DRUMS && w == RST_DRUMS) {   /* the three drums' ten memories, the ones playing with them: their level kept */
        fact_drums();
        for (k = 0; k < PV_STAB; k++)
            *perc_voice(k) = *perc_mem(k, *perc_slot(k));
        set2.ohd = set2.ohl = 0u;        /* (OPEN DECAY, OPEN LEVEL) */
        memset(set2.slab, 0, (size_t)(set2.bc - set2.slab[0]));   /* (the LABs of 0.9.138, whose sounds these were) */
    } else if (w == RST_MIX) {           /* FX's slots and SPACE, LFO's five tabs; SWING is SEQ's, SPEAKER SETUP's, HOME's filters HOME's: kept */
        float dj = set.fx.dj;
        def_mix();
        set.kick.volume = 0.8f;
        set2.bft = set2.freso = 0u;
        memset(set2.ptest, 0, 6u);       /* (CROSS, DUCK's TAKES) */
        memset(set2.ptest + 8, 0, 9u);   /* (BRK MIX; [6] the views, [7] NOTES IN's channel) */
        xb_tag();
        bmx_tag();
        memset(set2.space, 0, sizeof set2.space);
        fact_mix();
        set.fx.dj = dj;
        pats.mem.fx_ok = 0u;             /* (each effect's memory) */
        fx_mute = 0u;
        changed_fx();                    /* (what SEL + FX, SEL + REC and PRESETS keep beside them: rst_confirm, pg_load) */
    } else if (w == RST_KEYS) {          /* ARP's pages, the white keys, HOME K4, the screen and the lights */
        uint8_t *b = set.bkeys.bk, h = b[BK_BHALF], q = b[BK_BROLL];
        bk_release_all();                /* (what a key had latched lets go: it may have no key any more) */
        drum_mute = kbrk_hold = 0u;
        ovl_latched = 0u;
        def_keys();
        b[BK_BHALF] = h;                 /* (BREAK TIME, a drop's break: among the keys' bytes, not theirs) */
        b[BK_BROLL] = q;
        b[BK_SEQ] &= 0xFEu;              /* (FOLLOW) */
        set.rsv6[2] &= 0xFBu;            /* (VNL's LATCH, beside NOTES IN) */
        selk_clear();
        memset(kx2.rsv + RL_RSV, 0, sizeof kx2.rsv - RL_RSV);   /* (the REC layer, KBR, FLEXOR LAYOUT's mark) */
        memset(set2.nte, 0, sizeof set2.nte);
        set2.hk4 = set2.kil_link = set2.rollv = set2.ptest[6] = set2.cpu1 = 0u;   /* (HOME K4, KIL's LINK, the views, 2ND CORE) */
#if LB_KM2
        k2_keys_clear();                 /* (AIR 60 %, CRACK 50 %) */
#endif
        wk_fill();                       /* (every break's white keys, not only this one's) */
        fact_keys();
        flexor_lay_fix(0);
        fact_look();
        ovl_push();
        ui.redraw = RG_ALL;
    }
    changed();
}
/* the list, the one in hand lit; what it puts back, in words; the five detents, then what to press */
static void rs_draw(const brk_status_t *st, uint32_t now)
{
    uint32_t w = ui.rst_sel, n = rst_lit(), s, i;
    (void)now;
    if (w == RST_SCENES && !rst_cool())
        rdy_text(rs_to);
    for (s = 0; s < 3u; s++) {
        const char *p = w == RST_WIPE && wiped ? RS_WIPED : RS_TELL[w];
        int32_t y = 6;
        char t[32];
        cv_begin(240, s < 2u ? 60u : 28u, C_BLACK);
        cv_oy = -(int32_t)s * 60;
        for (i = 0; i < NRST; i++)
            if (rst_has(i)) {
                cv_rect(2, y, 84, 13, i == w ? C_HI : C_BLOCK);
                text_in(2, y, 84, 13, RS_WHAT[i], i == w ? C_BLACK : C_GRAY, 0, 0);
                y += 14;
            }
        y = 5;
        if (w == RST_KICK || w == RST_SCENES) {
            memcpy(t, "KICK ", 6);
            int_text((int32_t)set.kslot + 1, t + 5);
            cv_text(94, y, &FONT_XS, w == RST_KICK ? t : rs_to[0] ? rs_to : RS_NO1, C_HI);
            y += 13;
            if (w != RST_KICK && !rs_to[0]) {
                cv_text(94, y, &FONT_XS, RS_NO2, C_HI);
                y += 13;
            }
        }
        for (; *p; y += 13) {            /* (a line, up to its /) */
            for (i = 0; *p && *p != '/'; p++)
                t[i++] = *p;
            t[i] = 0;
            p += *p != 0;
            cv_text(94, y, &FONT_XS, t, C_WHITE);
        }
        for (i = 0; i < RST_TURNS; i++)
            cv_rect(2 + (int32_t)i * 18, 124, 15, 18, i < n ? C_HI : C_BLOCK);
        cv_text(96, 127, &FONT_XS, rst_cool() ? "DONE" : n == RST_TURNS ? RS_GLO :
                w == RST_SCENES && st->playing ? RS_STOP : RS_TURN, n ? C_HI : C_GRAY);
        cv_oy = 0;
        cv_blit(0, 44u + s * 60u);
    }
}
static const page_t RS_DOOR = {.say = RS_SAY, .name = rs_name, .value = rs_value, .norm = rs_norm, .turn = rs_turn, .presets = rs_presets,
    .algo = rs_algo, .draw = rs_draw};
/* EVERYTHING's screen: plain words, in four strips of 60 rows (a brain and an ice pick, LOBOTOMIZED, until 4 Dec 2026:
 * FLEXOR, "quelque chose de plus simple, comme du texte") */
static void draw_lobotomy(void)
{
    uint32_t band;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, RS_NEW)) / 2, 96, &FONT_B, RS_NEW, C_HI);
        cv_text((240 - text_w(&FONT_XS, RS_CAME)) / 2, 132, &FONT_XS, RS_CAME, C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
/* EVERYTHING: every setting and pattern to the start, saved (the Bluetooth pairings stay: OBJ_BLE) */
static void reset_all(void)
{
    uint8_t ble_was_off = set.ble_off;
    if (playing_now())
        transport(0, 0);                 /* (stopped first: a save stops the sound) */
    bk_release_all();                    /* (22 Dec 2026: whatever a black key had latched lets go: X2, X4 or TRI left on, its
                                          * key gone with the layout, kept the kicks doubled, and the save made here keeps
                                          * it over a power-off) */
    drum_mute = 0u;                      /* (KDR KSN KHH KCP: the drums back) */
    settings_defaults();
    wk_fill();                           /* (0.9.71: every break's white keys as they start) */
    memset(kx2.sp, 0, sizeof kx2.sp);   /* (0.9.71: no split on any break) */
    memset(kx2.chaos, 0, sizeof kx2.chaos);   /* (0.9.75: CHAOS off) */
    memset(kfxm.bchn, 0, sizeof kfxm.bchn);   /* (8 Dec 2026: no BRK CHAIN; CHAIN's in set2, set2_defaults) */
    memset(kfxm.spg, 0, KFXM_WV - KFXM_SPL);   /* (15 Dec 2026: every break's DISPO, GRID, B LEVEL and CHANGE CUT, as
                                          * an older kfxm reads; they outlived RESET ALL with the split off) */
    ch_run = ch_pend = bch_run = bch_pend = -1;
    kx2.ch_sw = CH_SW;                   /* (0.9.76: the CHS key's switch on) */
    kx2.ch_tag = CH_TAG;
    chaos_push();
    kx2.sp_tag = SP_TAG2;
    drops_init();                        /* (0.9.58: DROP 1-8 all as the defaults, DROP 1 selected) */
    mo_defaults();                       /* (0.9.85: no motion) */
    set2_defaults();                     /* (0.9.95: set2's, CHAOS+ too) */
    set2.news = NEWS_SAID;               /* (24 Dec 2026: as a new FM-1: no WHAT'S NEW) */
    klab_defaults();                     /* (LOAF BREAKER: the KICK LAB off on every kick) */
    kx2_defaults();                      /* (0.9.45: TOK and the TAIL GATE off on every kick) */
#if LB_KM2
    k2_keys_clear();
#endif
    selk_clear();                        /* (0.9.49: no SEL layer) */
    memset(kx2.rsv, 0, sizeof kx2.rsv);  /* (HOME's K4 SUB DECAY, KILL BREAK as it starts, no REC layer, KICK KEYS' key 16 plain; 24 Dec
                                          * 2026: whole, FLEXOR LAYOUT's mark with them: its own again below) */
    kx2.kkb_tag = kx2.kkb_sel = kx2.kkb_rsv[0] = 0u;   /* (24 Dec 2026: KICK KEYS REPLACE, on BASE, its four banks BASE again: kkb_fix) */
    kk_lat = kk_cn = 0u;                 /* (its LATCH off, no key in its CHAIN) */
    kbrk_hold = 0u;
    kfx_all();                           /* (0.9.26: every kick's FX section as the defaults left it) */
    kmem_extras();                       /* (0.9.33: KICK 7 TERROR, KICK 8 SPINE, whole) */
    kx_all();                            /* (every kick's knobs as they start) */
    if (n_bank)
        set.brk = (uint8_t)n_synth;      /* the bank's first break */
    pat_defaults();
    memset(dx.b, 0, sizeof dx.b);       /* (15 Dec 2026: every group's drums' bars 3-4, not the group in RAM's alone:
                                          * the loop below saves dx with each group) */
    memset(steps.b, 0, sizeof steps.b); /* (the steps' own settings: HITS, COND, NUDGE, NOTE, HH / OH, a break step's
                                          * ROLL; the loop below saves them into every group) */
    memset(steps.tb, 0, sizeof steps.tb);   /* (each track item's break and kick: SAME, as trk_defaults' items) */
    memset(steps.tk, 0, sizeof steps.tk);
    if (ble_was_off)
        plat_ble_enable(1);              /* (Bluetooth MIDI on again, as at the start) */
    break_ask(set.brk);
    settings_apply();
    pat_apply();
    pat_next = -1;
    {                                    /* (LOAF BREAKER: the four groups of patterns empty, P1-16 in) */
        uint32_t g;
        park.on = 0u;                    /* (0.9.99: a parked group forgotten: cleared with the rest) */
        grp_unsaved = 0u;
        for (g = NGRP; g-- > 0u;) {
            set.pgrp = (uint8_t)g;
            (void)grp_save();
        }
    }
    fact_all();                          /* (a new FM-1's, over all of it: factory.c; P1-16 are the ones in RAM now) */
    flexor_lay_fix(0);                   /* (24 Dec 2026: FLEXOR LAYOUT's keys 5 and 9 RISE and CHOP, its REC layer, as a first start) */
    settings_apply();
    pat_apply();
    split_push();
    break_ask(set.brk);
    (void)store_all();
    set_dirty = 0u;
    app_say("ALL CLEARED", "");
    ui.lobo_t = plat_ms() | 1u;          /* the lobotomy screen (app_frame) */
    draw_lobotomy();
}

#ifdef PLAT_HOST
/* a scenario's (host.c CMD[], PROBE[]; resetwhat): RESET byte by byte, on the eight saved structures (page.c sum_same's), the kick in hand put
 * away in its memory first. rsw new: as they are now, a new FM-1's; rsw play: every setting an item names another value, and most of the
 * others; rsw keep: as they are now, a much played FM-1's; rsw back N: since the keep, item N (RST_*) has put back all it names, as the new
 * FM-1 has it, and moved not a byte of the rest; rsw back 8: nothing has moved. AUTO GAIN's own readings (kps old[3], old[5]) left out */
static struct { const char *n; void *p; uint32_t len; } RW[8] = {{"set", &set, sizeof set}, {"kls", &kls, sizeof kls},
    {"kx2", &kx2, sizeof kx2}, {"pats", &pats, sizeof pats}, {"steps", &steps, sizeof steps}, {"kmo", &kmo, sizeof kmo},
    {"dx", &dx, sizeof dx}, {"kfxm", &kfxm, sizeof kfxm}};
static uint8_t rw_new[8][32768], rw_was[8][32768];
static uint16_t rw_own[8][32768];        /* (a byte's bits that are the item's; RW_NOT: not looked at) */
#define RW_NOT 256u
static uint32_t rw_n, rw_dull;           /* (the item's regions; those a new FM-1 and the played one have the same) */
static void sk_code_set(uint32_t kn, uint32_t code);   /* (selk.c) */
static void rw_mark(const void *p, uint32_t n, uint32_t bits)   /* (0: among an item's bytes, not its own) */
{
    uint32_t i, j, dif = 0u, own = bits && bits != RW_NOT;
    for (i = 0; i < 8u; i++) {
        uint32_t at = (uint32_t)((const uint8_t *)p - (const uint8_t *)RW[i].p);
        if ((const uint8_t *)p < (const uint8_t *)RW[i].p || at + n > RW[i].len)
            continue;
        for (j = at; j < at + n; j++) {
            rw_own[i][j] = (uint16_t)bits;
            dif |= (uint32_t)(rw_new[i][j] ^ rw_was[i][j]) & bits;
        }
        rw_n += own;
        if (own && !dif) {
            rw_dull++;
            printf("     %s %u, %u B: the same on both\n", RW[i].n, at, n);
        }
        return;
    }
    host_fails++;
    printf("FAIL rsw: a region that is not saved\n");
}
#define RWM(x) rw_mark(&(x), sizeof(x), 255u)
#define RWM_NOT(x) rw_mark(&(x), sizeof(x), RW_NOT)
static void rw_item(uint32_t w)
{
    uint8_t *b = set.bkeys.bk;
    uint32_t k, i;
    for (k = 0; k < KICK_MEMS; k++) {
        const void *at[] = {ksmem_at(k), klmem_at(k), kx_at(k), kxh_at(k), &kfxm.k[k], kx2_at(k), kpx_at(k), &set2.kwr[k], &set2.kps[k],
                            kwv_at(k), kme_at(k), k2_at(k), set2.skxm[k]};
        const uint32_t n[] = {KS_N, sizeof(kick_lab_t), 9u, 1u, sizeof kfxm.k[0], sizeof(kick_x2_t), sizeof(kick_px_t), sizeof(kick_wr_t),
                              sizeof(kick_ps_t), sizeof(kick_wv_t), sizeof(kick_me_t), sizeof(kick_src_t), 4u};
        if (w == RST_KICKS || (w == RST_KICK && k == set.kslot)) {
            rw_mark(kmem_at(k), sizeof(kick_t) - 4u, 255u);
            for (i = 0; i < sizeof n / sizeof n[0]; i++)
                rw_mark(at[i], n[i], 255u);
        }
        if (w == RST_KEYS) {
            rw_mark(kx_at(k), 2u, 255u);
            rw_mark(kxh_at(k), 1u, 143u);
            RWM(set2.skxm[k]);
        }
        rw_mark(&kmem_at(k)->volume, 4u, RW_NOT);   /* (every kick's one: set.kick.volume) */
        rw_mark(&set2.kps[k].old[3], 1u, RW_NOT);
        rw_mark(&set2.kps[k].old[5], 1u, RW_NOT);
    }
    if (w == RST_KICK || w == RST_KICKS || w == RST_KEYS) {   /* (the kick in hand: its memory's, just put away) */
        rw_mark(&set.selk_asg, 2u, RW_NOT);
        rw_mark(&set.selk_hi, 1u, RW_NOT);
        rw_mark(set2.skx, 4u, RW_NOT);
    }
    if (w == RST_KICK || w == RST_KICKS) {
        rw_mark(&set.kick, sizeof(kick_t) - 4u, RW_NOT);
        rw_mark(set.ksyn, sizeof set.ksyn, RW_NOT);
        rw_mark(&klab.cur, sizeof klab.cur, RW_NOT);
        rw_mark(set.kbass, sizeof set.kbass, RW_NOT);
        rw_mark(&set.csub, 3u, RW_NOT);      /* (kmorph, kmorph_to) */
        rw_mark(set.keq, sizeof set.keq, RW_NOT);
        rw_mark(set.kfx, sizeof set.kfx, RW_NOT);
        rw_mark(set.kfxx, sizeof set.kfxx, RW_NOT);
        rw_mark(set.kmbc, sizeof set.kmbc, RW_NOT);
        RWM(pats.kfm_ok);
    }
    if (w == RST_DRUMS) {
        RWM(set.pmem);
        RWM(set.smem);
        rw_mark(set.perc.v, sizeof set.perc.v, RW_NOT);   /* (the drums in hand: their memories', looked at in rs_cmd) */
        rw_mark(set.pmore, sizeof set.pmore, RW_NOT);
        RWM(set2.ohd);
        RWM(set2.ohl);
        RWM(set2.slab);
        RWM(set2.sl_style);
        RWM(set2.hlab);
        RWM(set2.clab);
        RWM(set2.hl_style);
        RWM(set2.cl_style);
    }
    if (w == RST_MIX) {
        RWM(set.fx);
        rw_mark(&set.fx.dj, sizeof set.fx.dj, 0u);   /* (HOME's BRK FLT) */
        RWM(set.mbc);
        RWM(set.fxx);
        RWM(set.brk_level);
        RWM(set.kick.volume);
        RWM(set.perc.volume);
        RWM(set.drums_chain);
        RWM(set.comp);
        RWM(set.comp_ratio);
        RWM(set.comp_att);
        RWM(set.comp_rel);
        RWM(set.duck);
        RWM(set.duck_what);
        RWM(set.duck_att);
        RWM(set.duck_rel);
        RWM(set.max_out);
        RWM(set.click_gone);
        RWM(set.rsv);
        RWM(set2.bft);
        RWM(set2.freso);
        rw_mark(set2.ptest + 1, 5u, 255u);
        rw_mark(set2.ptest + 8, 4u, 255u);
        rw_mark(set2.ptest + 13, 4u, 255u);
        RWM(set2.space);
        RWM(pats.mem.fx_ok);
    }
    if (w == RST_KEYS) {
        rw_mark(b + 1, 12u, 255u);
        rw_mark(b + BK_PLAT, 1u, 255u);
        rw_mark(b + BK_FTHRU, 1u, 255u);
        rw_mark(b + 19, 4u, 255u);
        rw_mark(b + BK_SEQ, 1u, 1u);     /* (FOLLOW) */
        rw_mark(&set.rsv6[2], 1u, 4u);   /* (VNL's LATCH) */
        RWM(set.pads);
        RWM(set.keys);
        RWM(set.slx);
        RWM(set.half_mt_off);
        RWM(set.vinyl);
        RWM(set.ovl_pad);
        RWM(set.rsv2);
        RWM(set.ovl_amt);
        RWM(set.ovl_rate);
        RWM(set.ovl_sweep);
        RWM(set.ovl_latch);
        RWM(set.rsv6[0]);
        RWM(set.skin);
        RWM(set.wstyle);
        RWM(set.bta_codec);
        RWM(set.wzoom);
        RWM(set.ezoom);
        RWM(set.kfocus);
        RWM(set.scrfx);
        rw_mark(&set.sfx_kick, 4u, 255u);  /* (sfx_drop, sfx_len, sfx_on) */
        RWM(set.leds);
        RWM(kx2.selk);
        rw_mark(kx2.rsv, K16_RSV, 255u);
        rw_mark(kx2.rsv + RL_RSV, sizeof kx2.rsv - RL_RSV, 255u);
        rw_mark(kx2.px_rsv, 2u, 255u);   /* (YOURS's two effects, LAYOUT on FLEXOR: ui/ovl.c ky_layout) */
        RWM(kx2.wk);
        RWM(kx2.wks);
        RWM(set2.oct);
        RWM(set2.nte);
        RWM(set2.hk4);
        RWM(set2.kil_link);
        RWM(set2.rollv);
        RWM(set2.ptest[6]);
        RWM(set2.cpu1);
        RWM(dx.air);
        RWM(dx.crk);
        RWM(dx.crkt);
    }
    if (w == RST_SCENES) {               /* (eight patterns, by the first chain that names four of them as C1 does, that chain and the next; the
                                          * pattern of before in hand again: its group's sixteen are looked at) */
        for (k = 0; k < 8u && !(set2.chn[k][1] == set2.chn[k][0] + 2u && set2.chn[k][2] == set2.chn[k][0] && set2.chn[k][3] == set2.chn[k][0] + 3u); k++)
            ;
        for (i = 0; k < 8u && i < 2u; i++) {
            RWM_NOT(set2.chn[k + i]);
            RWM_NOT(kfxm.cth[k + i]);
        }
        k = k < 8u ? (uint32_t)set2.chn[k][0] - 1u : 0u;
        for (i = k; i < k + 8u; i++) {
            RWM_NOT(kfxm.sck[i]);
            RWM_NOT(kfxm.scb[i]);
            RWM_NOT(set2.pbp[i]);
            RWM_NOT(dx.b[i / NPAT][i % NPAT]);
        }
        RWM_NOT(set.brk);                /* (what is in hand: GABBER's, then what the way back brought) */
        RWM_NOT(set2.pl_cur);
    }
}
static void rw_play(void)                /* a much played FM-1: legal values all, as its pages leave them */
{
    static const uint8_t FX[BRK_FX_SLOTS] = {FXT_RING, FXT_DELAY, FXT_TAPE, FXT_PUNCH};
    uint8_t *b = set.bkeys.bk;
    uint32_t k, j, v;
    for (k = 0; k < KICK_MEMS; k++) {    /* each kick: another's sound, two effects, SEL + K1-K4 on others */
        kick_mem_go(k);
        kick_copy_from((k + 7u) % KICK_MEMS);
        set2.kps[k].old[4] = 11u;        /* (THIS KICK: two of the twenty may start alike) */
        for (j = 0; j < BRK_KFX_SLOTS; j++) {
            brk_fx_slot_defaults(&set.kfx[j], j ? FXT_PUNCH : FXT_FLANGER);
            set.kfx[j].on = 1u;
            brk_fxx_defaults(&set.kfxx[j], set.kfx[j].type);
            set.kmbc[j].thr[0] = 0.25f;
        }
        for (j = 0; j < 4u; j++)
            sk_code_set(j, 8u + 11u * j + k % 3u);
        kx2_at(k)->tok = 41u, kx2_at(k)->gate_len = 42u, kpx_at(k)->eq_g[0] = 43, kwv_at(k)->rsv = 1u, kme_at(k)->push = 44u;
        set2.kwr[k].amt = 45u, k2_at(k)->roll = 46u, set.ksyn[2] = 47;
    }
    kick_mem_go(5u);
    pats.kfm_ok = 2u;
    for (v = 0; v < 3u; v++) {           /* the drums' memories one place along, a later one in hand */
        perc_voice_t t = *perc_mem(v, 0u);
        uint8_t x[PX_N];
        memcpy(x, perc_xm(v, 0u), PX_N);
        for (k = 0; k + 1u < PERC_MEMS; k++) {
            *perc_mem(v, k) = *perc_mem(v, k + 1u);
            memcpy(perc_xm(v, k), perc_xm(v, k + 1u), PX_N);
        }
        *perc_mem(v, k) = t;
        memcpy(perc_xm(v, k), x, PX_N);
        set.pslot[v] = (uint8_t)(3u + v);
        *perc_voice(v) = *perc_mem(v, set.pslot[v]);
    }
    set2.ohd = 31u, set2.ohl = 41u;
    memset(set2.slab, 20, sizeof set2.slab);
    memset(set2.hlab, 20, sizeof set2.hlab);
    memset(set2.clab, 20, sizeof set2.clab);
    set2.sl_style = set2.hl_style = set2.cl_style = 1u;
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_fx_slot_defaults(&set.fx.slot[k], FX[k]);
        set.fx.slot[k].on = 1u;
        brk_fxx_defaults(&set.fxx[k], FX[k]);
        set.mbc[k].thr[0] = 0.25f;
    }
    set.brk_level = 70u, set.kick.volume = 0.5f, set.perc.volume = 0.45f, set.drums_chain = 1u;
    set.comp = 30u, set.comp_ratio = 5u, set.comp_att = 20u, set.comp_rel = 30u;
    set.duck = 40u, set.duck_what = 1u, set.duck_att = 40u, set.duck_rel = 50u;
    set.max_out = 7u, set.click_gone = 0x62u, set.rsv = 0x51u;
    set2.bft = 2u, set2.freso = 30u;
    set2.ptest[0] = XB_TAG, set2.ptest[1] = 5u, set2.ptest[2] = 2u, set2.ptest[3] = 1u, set2.ptest[4] = 1u, set2.ptest[5] = 1u;
    set2.ptest[8] = set2.ptest[9] = set2.ptest[10] = 2u;
    set2.ptest[11] = 1u, set2.ptest[12] = BMX_TAG, set2.ptest[13] = 41u, set2.ptest[14] = 61u, set2.ptest[15] = 71u, set2.ptest[16] = 3u;
    memset(set2.space, 21, 3u);
    set2.space[3] = 2u;
    pats.mem.fx_ok = 2u;
    b[1] = BKP_CUSTOM;                   /* the black keys CUSTOM, turned round; their settings, the layers */
    for (j = 0; j < 11u; j++) {
        b[2u + j] = BK_LAY[0][10u - j];
        kx2.selk[j] = (uint8_t)(1u + BK_LAY[0][j]);
    }
    b[BK_BHALF] = 1u, b[14] = (uint8_t)(b[14] ^ 1u), b[BK_PLAT] = 0xA1u, b[BK_FTHRU] = 0xC1u, b[BK_SEQ] = 0xD1u, b[BK_BROLL] = 0xE1u;
    memset(b + 19, 0x55, 4u);
    set.half_mt_off = 1u, set.vinyl = 1u, set.ovl_pad = 3u, set.ovl_rate = 1u, set.ovl_sweep = 1u, set.ovl_latch = 1u, set.rsv6[0] = 1u;
    memset(set.rsv2, 0x21, sizeof set.rsv2);
    memset(set.ovl_amt, 33, sizeof set.ovl_amt);
    set.pads.roll_level = 60u, set.pads.rnd_amount = 0.3f, set.pads.half_speed = 0.6f;
    for (k = 0; k < BRK_KEYS; k++) {
        set.keys[k].len = (uint8_t)(set.keys[k].len + 1u);
        set.slx[k].level = 60u;
    }
    wk_fill();
    set.skin = 0x83u, set.wstyle = 1u, set.bta_codec = 1u, set.wzoom = 2u, set.ezoom = 2u, set.kfocus = 1u;
    set.scrfx = 30u, set.sfx_kick = 31u, set.sfx_drop = 32u, set.sfx_len = 33u, set.sfx_on = 2u;
    set.leds[0] = 0xD3u, set.leds[1] = 2u, set.leds[2] = 1u, set.leds[3] = 2u;
    kx2.rsv[HK4_RSV] = HK4_TAG | 2u;
    set2.hk4 = 5u, set2.kil_link = 2u, set2.rollv = 1u, set2.ptest[6] = 1u, set2.cpu1 = 1u;
    kx2.rsv[RL_RSV] = 0xA1u, kx2.px_rsv[0] = 0x9Bu, kx2.px_rsv[1] = 0x74u;
    for (j = 1; j < 16u; j++)
        kx2.rsv[RL_RSV + j] = (uint8_t)(1u + j % 11u);
    set2.oct[0] = 3u, set2.oct[1] = 4u, set2.oct[2] = 5u, set2.oct[3] = 6u;
    set2.nte[0] = NTE_TAG, set2.nte[1] = 24u + 7u, set2.nte[12] = 1u;
    dx.air = 41u, dx.crk = 42u, dx.crkt = 43u;
    /* what no item but EVERYTHING names: the tempo, the break, the patterns, the drops, CHAOS, SPLIT, BRK SEQ, KICK KEYS, SETUP */
    set.tempo_x10 = 1500u, set.swing = 58u, set.gen.complexity = 0.3f, set.gen.anchor = 0.4f;
    set.clk_out = 1u, set.pitch_keep = 2u, set.grain_ms = 33u, set.gate = 77u, set.snap = 2u, set.auto_save = 0u, set.kick_dj = 12, set.fx.dj = 0.3f;
    set.drop_brk = 2u, set.drop_bars = 1u, set.drop_after = 3u, set.drop_crash = 44u, set.drop_style = 1u, set.drop_sweep = 1u;
    set.drop_riser = 20u, set.drop_gap = 2u, set.drop_kick = 4u, set.brkv = BRKV_TAG | 1u, set.tut = 0xFEu, set.novice = 0u;
    set.rsv6[2] = 5u;
    set2.ch[0] = 2u, set2.ch[1] = 1u, set2.ch[2] = 1u, set2.ch[3] = 1u, set2.ch[4] = 2u, set2.ch[5] = 3u, set2.spk = 1u;
    set2.bc[0] = 2u, set2.bc[1] = 3u, set2.bc[2] = 2u;
    set2.pl[1] = set2.pl[0], set2.pl[1].st[0][0] = 0x11u, set2.pl_cur = 1u, set2.plpk = 1u;
    set2.ptest[7] = 3u, set2.pbp[4] = 3u, set2.chn[0][0] = 2u, set2.chn[0][1] = 4u, set2.agm = AG_SET | 2u;
    kx2.ch_tag = CH_TAG, kx2.chaos[0] = 30u, kx2.chaos[1] = 5u, kx2.chaos[2] = 20u, kx2.chaos[3] = 7u, kx2.ch_sw = CH_SW | 1u;
    kx2.kkb[1].m[2] ^= 0x0101u, kx2.kkb_sel = 2u;
    kx2.rsv[K16_RSV] = K16_TAG, kx2.rsv[K16_RSV + 1u] = 1u, kx2.rsv[K16_RSV + 2u] = 14u;
    kfxm.spg[1] = 0x5555u, kfxm.spd[0] = 2u, kfxm.spl[0] = 71u, kfxm.spc = 1u, kfxm.bchn[0][0] = 2u;
    for (k = 1; k < NPAT; k++) {
        pats.p[k].lane[LANE_KICK] = (uint16_t)(0x1111u << (k & 3u));
        pats.p[k].lane[LANE_SNARE] = 0x1010u;
    }
    steps.b[1][0] = 2u, steps.b[1][70] = 5u, steps.dm[1][0] = 2u;
    dx.b[2][3][0] = 0x8001u;
    fx_apply();
}
static int rs_cmd(const char *cmd, const char *a, const char *b)
{
    uint32_t w = (uint32_t)atoi(b), i, j, v, bad = 0u, seen = 0u, own = 0u;
    if (strcmp(cmd, "rsw"))
        return 0;
    if (!strcmp(a, "play")) {
        rw_play();
        changed();
        return 1;
    }
    kick_mem_go(set.kslot);              /* (put away) */
    for (i = 0; i < 8u; i++) {
        if (RW[i].len > sizeof rw_new[0])
            host_fails++;
        if (strcmp(a, "back"))
            memcpy(!strcmp(a, "new") ? rw_new[i] : rw_was[i], RW[i].p, RW[i].len);
    }
    if (strcmp(a, "back"))
        return 1;
    for (i = 0; i < 8u; i++)
        for (j = 0; j < 32768u; j++)
            rw_own[i][j] = w == RST_ALL ? 255u : 0u;
    rw_n = rw_dull = 0u;
    rw_item(w);
    for (v = 0; v < 3u && w == RST_DRUMS; v++)
        bad += memcmp(perc_voice(v), perc_mem(v, *perc_slot(v)), sizeof(perc_voice_t)) != 0;
    for (i = 0; i < 8u; i++)
        for (j = 0; j < RW[i].len; j++) {
            uint32_t o = rw_own[i][j], x = (rw_was[i][j] & ~o) | (rw_new[i][j] & o), z = ((const uint8_t *)RW[i].p)[j];
            seen += o != RW_NOT;
            own += o && o != RW_NOT;
            if (o != RW_NOT && x != z && bad++ < 12u)
                printf("FAIL rsw back %u: %s byte %u %s: %u, not %u\n", w, RW[i].n, j, o ? "not put back" : "moved", z, x);
        }
    bad += rw_dull;
    host_fails += (int)bad;
    printf("%s rsw back %u: %u regions, %u bytes put back, %u not moved, %u wrong\n", bad ? "FAIL" : "  ok", w, rw_n, own, seen - own, bad);
    return 1;
}
static int rs_probe(const char *name, int *v)   /* (host.c PROBE[]) rst_ask: the five done, GLO waited for */
{
    if (strcmp(name, "rst_ask"))
        return 0;
    *v = rst_asking();
    return 1;
}
#endif
