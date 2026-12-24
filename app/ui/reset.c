/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: RESET (GLO's last tab, SPEC 2.8): one thing back as it came, a new FM-1's (factory.c, app.c def_*), and nothing its line
 * doesn't name. K1 or ALGORITHM picks it, K4 five detents to the right, then GLO. WIPE MEMORY, EVERYTHING (reset_all) and its screen here
 * too. (Part of app.c's unity: included by track.c; twenty-one items until 24 Dec 2026.) */

enum { RST_KICK, RST_KICKS, RST_DRUMS, RST_MIX, RST_KEYS, RST_SCENES, RST_WIPE, RST_ALL, NRST };   /* (RS_WHAT's, RS_TELL's places) */
#define RST_ON (pg_row() == R_RS)
static int rst_has(uint32_t w) { return w != RST_SCENES && !(LB_CUT_DRUMS && w == RST_DRUMS); }   /* (READY SCENES is S6's) */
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
static int rst_cool(void) { return ui.rst_done && plat_ms() - ui.rst_done < RST_COOL; }
static int rst_live(void) { return ui.rst_n && plat_ms() - ui.rst_arm < 2000u; }
static int rst_asking(void) { return ui.rst_ask && plat_ms() - ui.rst_ask < RST_ASK_MS; }
static uint32_t rst_lit(void) { return rst_cool() || rst_asking() ? RST_TURNS : rst_live() ? ui.rst_n : 0u; }   /* (the boxes lit) */
static const char *rs_name(uint32_t p, uint32_t k) { (void)p; return !k ? "WHAT" : k == 3u ? "RESET" : 0; }
static void rs_value(uint32_t p, uint32_t k, char *t)
{
    uint32_t n = rst_lit();
    (void)p;
    t[0] = 0;
    text_cat(t, !k ? RS_WHAT[ui.rst_sel] : rst_cool() ? "DONE" : n == RST_TURNS ? "PRESS GLO" : n ? "0 / 5" : "TURN x5");
    if (k && n && n < RST_TURNS)
        t[0] = (char)('0' + n);
}
static float rs_norm(uint32_t p, uint32_t k) { (void)p; return k ? (float)rst_lit() * 0.2f : -1.0f; }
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
    else if (!rst_asking()) {
        ui.rst_n = (uint8_t)(rst_live() ? ui.rst_n + 1u : 1u);
        ui.rst_arm = plat_ms() | 1u;
        if (ui.rst_n >= RST_TURNS)
            ui.rst_n = 0u, ui.rst_ask = ui.rst_arm;
    }
}
static int rs_algo(int32_t d)
{
    rs_turn(0u, 0u, d);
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
    ui.rst_done = plat_ms() | 1u;
    if (w == RST_WIPE)
        wipe_start();
    else {
        if (w == RST_ALL)
            reset_all();                 /* (its own screen says so) */
        else {
            reset_do(w);
            app_say(RS_WHAT[w], "DONE");
        }
        pg_load();                       /* (every page told: the settings are others) */
    }
    ui.redraw |= RG_BLOCKS | RG_FOOT;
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
    uint32_t k, was = set.kslot;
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
    } else if (w == RST_MIX) {           /* FX's slots and SPACE, LFO's five tabs; SWING is SEQ's, SPEAKER SETUP's: kept */
        def_mix();
        set.kick.volume = 0.8f;
        set2.bft = set2.freso = 0u;
        memset(set2.ptest, 0, 6u);       /* (CROSS, DUCK's TAKES) */
        memset(set2.ptest + 8, 0, 9u);   /* (BRK MIX; [6] the views, [7] NOTES IN's channel) */
        xb_tag();
        bmx_tag();
        memset(set2.space, 0, sizeof set2.space);
        fact_mix();
        pats.mem.fx_ok = 0u;             /* (each effect's memory) */
        fx_mute = 0u;
        sp_v[0] = sp_v[2] = 0.0f;        /* (SPACE as heard; S4: SP_DOOR's `load` from set2.space) */
        sp_v[3] = 0.6f;
        sp_takes = 0u;
        brk_fx_sends(0.0f, 0.0f, 0.6f, 0.4f);
        sp_push();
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
    (void)st;
    (void)now;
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
        if (w == RST_KICK) {
            memcpy(t, "KICK ", 6);
            int_text((int32_t)set.kslot + 1, t + 5);
            cv_text(94, y, &FONT_XS, t, C_HI);
            y += 13;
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
        cv_text(96, 127, &FONT_XS, rst_cool() ? "DONE" : n == RST_TURNS ? RS_GLO : RS_TURN, n ? C_HI : C_GRAY);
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
    set2.news = NEWS_V;                  /* (24 Dec 2026: as a new FM-1: no WHAT'S NEW) */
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
static int rs_cmd(const char *cmd, const char *a, const char *b) { (void)cmd, (void)a, (void)b; return 0; }
static int rs_probe(const char *name, int *v)   /* (host.c PROBE[]) rst_ask: the five done, GLO waited for */
{
    if (strcmp(name, "rst_ask"))
        return 0;
    *v = rst_asking();
    return 1;
}
#endif
