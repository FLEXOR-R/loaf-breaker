/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: RESET (GLO's tab, drawn and turned by track.c): what each line puts back (reset_do), WIPE MEMORY, RESET ALL (reset_all) and
 * its screen. (Part of app.c's unity: included by track.c, where most of it was until 24 Dec 2026.) */

/* RESET (ENV's last part): K1 what (a list: more to come), K4 turned right twice within 3 s: back to the start */
enum { RST_DROP, RST_BUILD, RST_KNOB, RST_KICK, RST_KTONE, RST_KICKS, RST_DRUMS, RST_MIX, RST_FX, RST_STEPS, RST_PADS,
       RST_ARP, RST_KEYS, RST_WLEN, RST_SPLITS, RST_BPAT, RST_SELK, RST_TRACK, RST_SCREEN, RST_WIPE, RST_ALL, NRST };   /* (0.9.52, FLEXOR: PADS BLACK
                                          * KEYS, KEYS WHITE KEYS; ARP and SEL KEYS their own) */   /* (RST_WIPE: 0.263, FLEXOR; EVERYTHING last) */   /* (LOAF BREAKER: ALL, RESET ALL, was the PITCH part's K4) */
static const char *const RST_NAME[NRST] = {"DROP", "BUILD", "KNOB", "KICK", "KICK TONE", "ALL KICKS", "DRUMS", "MIX",
                                           "FX CHAIN", "STEPS", "BLACK KEYS", "ARP", "WHITE KEYS", "WHITE LENGTH",
                                           "SPLITS", "BREAK PATTERNS", "SEL KEYS", "TRACK", "SCREEN", "WIPE MEMORY", "EVERYTHING"};
static const char *const RST_WHAT[NRST] = {"BUILD 4 BARS, NEXT PATTERN, SAME BREAK, CRASH 100%",
                                          "SNARE ROLL, HIGH-PASS, RISER 100%, NO GAP, THE BREAK STILL, THE GAP KEEPS NOTHING",
                                          "THIS KICK'S: K1 DRIVE, K2 SCREAM, K3 D+ SCREECH, K4 DISTO",
                                          "THE KICK SELECTED (ITS MEMORY): ROTTERDAM, SYNTH, BASS, C SUB, MORPH AT 0, VOLUME KEPT",
                                          "PRE EQ, MID EQ, KICK EQ FLAT, TWO FX SLOTS EMPTY",
                                          "KICK 1-20 AS THEY CAME (909 .. SPINE), SYNTH AT 0, THEIR KNOBS AS THEY START",
#if LB_CUT_DRUMS                         /* (the CUSTOM: not in its list, reset_pick) */
                                          "",
#else
                                          "SNARE, HAT, CLAP: THE MEMORY PLAYING AS IT CAME",
#endif
                                          "THE MIXER: LEVELS, FX FADER, SWING, COMP AND DUCK OFF, MAX OUT -3 DB",
                                          "THE FOUR SLOTS AS THEY CAME, EACH EFFECT'S MEMORY FORGOTTEN",
                                          "THIS PATTERN'S DRUM STEPS: 1 HIT, ALWAYS, ON TIME",
                                          "ROLLS, THRU, FILTER, GATE, VINYL, THEIR LATCHES (KIL AND X2 TOO); THE LAYOUT KEPT",
                                          "THE 16 EFFECTS: AMOUNT, THRU, RATE, SWEEP, LATCH OFF; EACH ARP KEY ONE EFFECT",
                                          "EACH: ONE SLICE, PITCH 0, LOOP, NO DECAY, ITS SLICE EFFECT OFF",
                                          "THIS BREAK'S 16 WHITE KEYS: ONE SLICE EACH (PITCH, MODE, DECAY KEPT)",
                                          "EVERY BREAK'S SPLIT OFF (ITS BREAK B AND BARS KEPT)",
                                          "BRK SEQ: BP1-BP16 EMPTY, 32 STEPS (ITS PRESETS AND SCHEMES KEPT)",
                                          "SEL + A BLACK KEY OR REC: ITS OWN",
#if LB_CUSTOM || MS_NOTRK
                                          "",
#else
                                          "THIS TRACK: FROM ITEM 1, EVERY ITEM'S BREAK SAME",
#endif
                                          "SKIN RED, SCREEN FX OFF AND 50%, WAVE ZOOM 1 BAR, DRUM ZOOM AUTO, LIGHTS",
                                          "ALL LOAF BREAKER SAVES ERASED, FOR ANOTHER FIRMWARE: INSTALL IT NEXT",
                                          "EVERYTHING AS IT CAME, ALL 64 PATTERNS, SAVED AT ONCE"};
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
    app_say("MEMORY WIPED", "NOW THE OTHER FIRMWARE");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
#define RST_TURNS 5u                     /* LOAF BREAKER: the clicks that reset (K2, K3 or K4), each within 2 s of the last */
#define RST_COOL 3000u                   /* LOAF BREAKER: after a reset, the RESET page's knobs at rest this long */
static int rst_cool(void) { return ui.rst_done && plat_ms() - ui.rst_done < RST_COOL; }
static int rst_live(void)
{
    return ui.rst_n && ui.rst_arm && plat_ms() - ui.rst_arm < 2000u;
}
#define RST_ASK_MS 5000u                 /* (LOAF BREAKER, 0.239: the clicks done, GLO pressed within this: the reset) */
static int rst_asking(void) { return ui.rst_ask && plat_ms() - ui.rst_ask < RST_ASK_MS; }
static void reset_pick(int32_t d)        /* RESET: the part (K4, 0.239; K1 or ALGORITHM before); the clicks start again */
{
    if (rst_cool())                      /* (LOAF BREAKER: just reset: nothing for 3 s) */
        return;
    ui.rst_sel = (uint8_t)clamp((int32_t)ui.rst_sel + (d > 0 ? 1 : -1), 0, NRST - 1);
    if ((LB_CUSTOM || MS_NOTRK) && (ui.rst_sel == RST_TRACK || (LB_CUT_DRUMS && ui.rst_sel == RST_DRUMS)))
        ui.rst_sel = (uint8_t)(ui.rst_sel + (d > 0 ? 1 : -1));   /* (19 Dec 2026: the CUSTOM, no TRACKS, no drums: their
                                          * parts passed over) */
    ui.rst_arm = 0u;
    ui.rst_n = 0u;
    ui.rst_ask = 0u;
    app_say("RESET", RST_NAME[ui.rst_sel % NRST]);
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void reset_do(uint32_t w);
static int rst_confirm(void)             /* (LOAF BREAKER, 0.239: GLO on RESET after the five clicks: the reset; 1 done) */
{
    if (!RST_ON || !rst_asking())
        return 0;
    ui.rst_ask = 0u;
    ui.rst_done = plat_ms() | 1u;
    if (ui.rst_sel % NRST == RST_ALL) {  /* (RESET ALL: its own screen says so) */
        reset_all();
        pg_load();                       /* (every page told: the settings are others) */
        return 1;
    }
    if (ui.rst_sel % NRST == RST_WIPE) { /* (0.263: WIPE MEMORY, a sector a frame) */
        wipe_start();
        ui.redraw |= RG_BLOCKS;          /* (DONE: main.c no longer redraws RESET every frame; its foot as before, at the
                                          * wipe's end) */
        return 1;
    }
    reset_do(ui.rst_sel % NRST);
    pg_load();
    app_say(RST_NAME[ui.rst_sel % NRST], "RESET: DONE");
    ui.redraw |= RG_BLOCKS | RG_FOOT;
    return 1;
}
static void reset_do(uint32_t w)
{
    if (w == RST_DROP) {
        set.drop_bars = 3u;
        set.drop_after = 0u;
        set.drop_brk = 0u;
        set.drop_crash = 100u;
        set.drop_kick = 0u;
        set.drop_accel = 0u;             /* (AFTER DROP KICK SAME; TEMPO RISE's byte) */
        steps.dm[drop_sel()][11] |= DM_NEXT;   /* (24 Dec 2026: NEXT sure to land on something, as a new FM-1's) */
    } else if (w == RST_BUILD) {
        set.drop_style = DS_SNARE;
        set.drop_sweep = 0u;
        set.drop_riser = 50u;
        set.drop_gap = 0u;
        set.bkeys.bk[BK_BROLL] = 0xE0u;  /* (0.9.50: the break STILL) */
        steps.dm[drop_sel()][11] &= DM_NEXT;   /* (0.9.58: its GAP keeping nothing) */
    } else if (w == RST_KNOB) {          /* KNOB: the knobs' functions */
        set.selk_asg = set.selk_asg2 = 0u;
        memset(set2.skx, 0, 4u);
        set.selk_hi &= 112u;             /* (the knobs alone: TER's, DRV's and SUB's state kept) */
    } else if (w == RST_KTONE) {           /* KICK TONE: its EQs flat, its FX slots empty, their memory forgotten (24 Dec
                                          * 2026: the PRE EQ's and the MID EQ's GAINs too, on the same page as the KICK EQ;
                                          * where their bands sit, the SUB SPLIT and GLUE kept) */
        uint32_t k;
        memset(kpx_at(set.kslot)->eq_g, 0, 3u);
        memset(kme_at(set.kslot)->g, 0, 4u);
        for (k = 0; k < 8u; k++)
            set.keq[k] = 0.5f;
        for (k = 0; k < BRK_KFX_SLOTS; k++) {
            brk_fx_slot_defaults(&set.kfx[k], FXT_EMPTY);
            set.kfx[k].on = 0u;
            brk_fxx_defaults(&set.kfxx[k], FXT_EMPTY);
            brk_mbc_defaults(&set.kmbc[k]);
        }
        pats.kfm_ok = 0u;
    } else if (w == RST_KICKS) {         /* ALL KICKS: KICK 1-10 as they came, the one selected with them */
        float vol = set.kick.volume;
        uint32_t k, j;
        for (k = 0; k < KICK_MEMS; k++) {
            kick_preset(kmem_at(k), kmem_pre(k));
            (*kmem_at(k)).volume = vol;
        }
        set.kick = (*kmem_at(set.kslot % KICK_MEMS));
        for (j = 0; j < KS_N; j++)
            set.ksyn[j] = 0;
        set.selk_asg = set.selk_asg2 = set.selk_hi = set.csub = set.kmorph = set.kmorph_to = 0u;   /* (their knobs as they start) */
        memset(set2.skx, 0, 4u);
        set.kbass[0] = set.kbass[1] = 0u;
        set.kbass[2] = set.kbass[3] = 50u;
        kx_all();
        klab_defaults();                 /* (LOAF BREAKER: their KICK LAB off) */
        kx2_defaults();                  /* (0.9.45: their TOK and TAIL GATE off) */
#if LB_AG
        ag_came = 1u;                    /* (23 Dec 2026: none heard yet) */
#endif
        kmem_extras();                   /* (0.9.33: KICK 7 TERROR, KICK 8 SPINE, whole; the one selected's EQ too) */
        kfx_get(set.kslot);
        changed_fx();
    } else if (w == RST_DRUMS) {         /* DRUMS: each drum's memory playing as it came (its preset) */
        uint32_t v;
        for (v = 0; v < PV_STAB; v++) {  /* (0.9.57: not the STAB's empty place, whose memory is the drums' extras) */
            uint32_t m = *perc_slot(v) % PERC_MEMS;
            pp_put(perc_mem(v, m), perc_xm(v, m), v, KITS[m][v]);   /* (its place in the KIT of that number) */
            *perc_voice(v) = *perc_mem(v, m);
        }
    } else if (w == RST_MIX) {           /* MIX: the MIXER's four parts as they start */
        brk_fx_t f;
        perc_t d;
        brk_fx_defaults(&f);
        perc_defaults(&d);
        set.brk_level = 100u;
        set.kick.volume = 0.8f;
        set.perc.volume = d.volume;
        set.fx.wet = f.wet;
        set.swing = 50u;
        set.drums_chain = 0u;            /* (0.9.2: AROUND, FLEXOR) */
        set.comp = set.duck = set.duck_what = set.max_out = 0u;
        set2.ptest[5] = 0u;              /* (D SPARE OFF) */
        set.comp_ratio = 3u;
        set.comp_att = 59u;
        set.comp_rel = 55u;
        set.duck_att = 19u;
        set.duck_rel = 36u;
    } else if (w == RST_FX) {            /* FX CHAIN: its slots as they came, a new FM-1's (the MIXER's FX level kept) */
        float wet = set.fx.wet;
        brk_fx_defaults(&set.fx);
        set.fx.wet = wet;
        fact_mix();
        pats.mem.fx_ok = 0u;
    } else if (w == RST_STEPS) {         /* STEPS: this pattern's drum steps plain (the steps themselves kept) */
        uint32_t k;
        for (k = 0; k < STEPB_N; k++)
            steps.b[set.pattern % NPAT][k] = 0u;
        for (k = 0; k < NDRUMS; k++)
            pats.hits[set.pattern % NPAT][k] = 0u;
    } else if (w == RST_PADS) {          /* BLACK KEYS: their settings as they came (their layout kept; 0.9.52: the ARP
                                          * and the SEL layer their own) */
        brk_padset_defaults(&set.pads);
        set.half_mt_off = 0u;
        set.vinyl = 0u;                  /* (VINYL BREAK's THRU BOTH) */
        bk_lat_put(0u);                  /* (REVERSE, FREEZE, GATE, RANDOM, VINYL BREAK: held, no LATCH) */
        set.bkeys.bk[BK_FTHRU] = 0xC0u;  /* (FILTER: THRU BREAK) */
        kx2.rsv[KB_RSV] = kx2.rsv[KB_RSV + 1u] = 0u;   /* (0.9.58: KILL BREAK: FADE 1/4, no LATCH, REVERB 60 %) */
        set.rsv6[0] = 0u;                /* (0.9.60: its ECHO 3/16) */
        kbrk_hold = 0u;
#if LB_KM2
        k2_keys_clear();                 /* (22 Dec 2026: AIR 60 %, CRACK 50 %, their LATCH as it was) */
#endif
    } else if (w == RST_ARP) {           /* (0.9.52, FLEXOR) ARP: the 16 effects' amounts, each one's THRU, RATE, SWEEP,
                                          * LATCH off, every ARP key one effect again */
        uint32_t k;
        set.ovl_pad = 0u;
        set.rsv2[0] = 0u;                /* (0.9.45: every ARP key back to one effect, ovl_pad's) */
        for (k = 19u; k < 23u; k++)
            set.bkeys.bk[k] = 0u;        /* (0.9.51: every effect THRU) */
        set.bkeys.bk[BK_ARPR_TAG] = ARPR_TAG;
        arp_held = arp_lat = 0u;
        ovl_latched = 0u;
        for (k = 0; k < 16u; k++)
            set.ovl_amt[k] = k == OV_DIVE || k == OV_RISE || k == OV_CRUSH || k == OV_DIST || k == OV_BOOM ? 70u : 100u;
        set.ovl_rate = 2u;
        set.ovl_sweep = 2u | 1u << 4;
        set.ovl_latch = 0u;
        ovl_push();
    } else if (w == RST_SELK) {          /* (0.9.52, FLEXOR) SEL KEYS: SEL BLACK's, none (SEL WHITE's until 0.9.70) */
        selk_clear();
        set_dirty = 1u;
    } else if (w == RST_KEYS) {          /* WHITE KEYS: each one's loop (LENGTH, PITCH, MODE, DECAY) and slice effect as
                                          * they came */
        uint32_t k;
        for (k = 0; k < BRK_KEYS; k++) {
            brk_keyset_defaults(&set.keys[k]);
            brk_slicefx_defaults(&set.slx[k]);
        }
        wk_fill();                       /* (0.9.71: every break's, not only this one's) */
    } else if (w == RST_BPAT) {          /* (2 Dec 2026, FLEXOR: "rajoute une option reset break patterns dans le menu
                                          * reset") BREAK PATTERNS: BRK SEQ's BP1-BP16 blank (32 steps, as new; their
                                          * PICK FIRST); the presets and schemes are the firmware's, nothing to reset */
        uint32_t a;
        for (a = 0; a < PL_PATS; a++)
            pl_blank(&set2.pl[a], &set2.plx[a]);
        poly_push();
        set_dirty = 1u;
    } else if (w == RST_SPLITS) {        /* (0.9.73, FLEXOR: "un reset split pour mettre off sur tous les splits") SPLITS:
                                          * every break's split off, its B and bars kept for K1 ON; the break playing
                                          * one break again at the next bar */
        uint32_t a, was = split_on();
        for (a = 0; a < WK_NB; a++)
            if (sp_get(a) & SP_ON)
                sp_put(a, sp_get(a) & ~SP_ON);
        if (was)
            break_ask(set.brk);
        set_dirty = 1u;
    } else if (w == RST_WLEN) {          /* (0.9.71, FLEXOR: "un RESET WHITE LENGTH") WHITE LENGTH: the break playing's
                                          * white keys one slice each again; their PITCH, MODE, DECAY and the other
                                          * breaks' keys kept */
        brk_keyset_t d;
        uint32_t k;
        brk_keyset_defaults(&d);
        for (k = 0; k < BRK_KEYS; k++) {
            set.keys[k].len = d.len;
            brk_keyset(k, &set.keys[k]);
        }
        wk_store();
    } else if (w == RST_TRACK) {         /* TRACK: this track from its first item, each item's break SAME (its items
                                          * kept) */
        uint32_t k;
        pats.trk[set.trk % NTRACKS].rsv[0] = 0u;   /* (TRK_FROM, below) */
        for (k = 0; k < TRK_ITEMS; k++)
            steps.tb[set.trk % NTRACKS][k] = steps.tk[set.trk % NTRACKS][k] = 0u;
    } else if (w == RST_SCREEN) {        /* SCREEN: the skin, the screen effects and their settings, WAVE ZOOM as they
                                          * start (GLO MORE, EFFECTS, FX SET) */
        set.skin = SKIN_NEW | SKIN_DEFAULT;   /* (LOAF BREAKER, 0.240: RED) */
        set.sfx_on = 0u;
        set2.ptest[6] = 0u;              /* (6 Dec 2026: BRK SEQ's view 32; 19 Dec 2026: KICKS's TILES) */
        set.scrfx = set.sfx_kick = set.sfx_drop = set.sfx_len = 50u;
        set.wzoom = 3u;
        set.ezoom = 0u;                  /* (LOAF BREAKER: EDIT ZOOM AUTO) */
        set.bta_codec = 0u;              /* (0.9.70: the strip RGB) */
        led_defaults();                  /* (0.9.57: SYSTEM › LIGHTS) */
        ui.redraw = RG_ALL;
    } else {                               /* LOAF BREAKER: KICK: the kick selected (KICK 1-10) as it starts: ROTTERDAM,
                                          * its TERRORs and effects with it, its SYNTH at 0, its BASS, CLEAN SUB
                                          * and MORPH off; its volume
                                          * kept; its memory with it */
        float vol = set.kick.volume;
        uint32_t j;
#if LB_KM2
        mk_home();                       /* (22 Dec 2026: MAKE: from its own, its KICK EQ kept) */
#endif
        kick_defaults(&set.kick);
        set.kick.volume = vol;
        for (j = 0; j < KS_N; j++)
            set.ksyn[j] = 0;
        set.kbass[0] = set.kbass[1] = 0u;
        set.kbass[2] = set.kbass[3] = 50u;
        set.csub = set.kmorph = set.kmorph_to = 0u;   /* (CLEAN SUB and MORPH off; ENV KNOB's choices: RESET KNOB) */
        set.selk_hi &= (uint8_t)~112u;   /* (its TERROR, its DRIVE and its SUB FX on again, TER, DRV, SUB) */
        (*kmem_at(set.kslot % KICK_MEMS)) = set.kick;
        for (j = 0; j < KS_N; j++)
            ksmem_at(set.kslot % KICK_MEMS)[j] = 0;
        memset(&klab.cur, 0, sizeof klab.cur);   /* (LOAF BREAKER: its KICK LAB off) */
        memset(kx2_at(set.kslot), 0, sizeof(kick_x2_t));   /* (0.9.45: its TOK and TAIL GATE off) */
        memset(kpx_at(set.kslot), 0, sizeof(kick_px_t));   /* (0.9.82: its PRE EQ and SUB SPLIT off) */
        memset(&set2.kwr[set.kslot % KICK_MEMS], 0, sizeof(kick_wr_t));   /* (2 Dec 2026: its WRECK off) */
        memset(kwv_at(set.kslot), 0, sizeof(kick_wv_t));   /* (9 Dec 2026: its WAVE off) */
        memset(kme_at(set.kslot), 0, sizeof(kick_me_t));   /* (19 Dec 2026: its MID EQ, GLUE off) */
#if LB_KM2
        memset(k2_at(set.kslot), 0, sizeof(kick_src_t));   /* (22 Dec 2026: its modes off, MOTEUR 2) */
#endif
        memset(&set2.kps[set.kslot % KICK_MEMS], 0, sizeof(kick_ps_t));   /* (its POST stages too) */
#if LB_AG
        ag_made(0u);
#endif
        (*klmem_at(set.kslot % KICK_MEMS)) = klab.cur;
    }
    changed();
}
static void kick_fresh(void)
{
    reset_do(RST_KTONE);
    reset_do(RST_KICK);
}
/* RESET ALL's screen: plain words, in four strips of 60 rows (a brain and an ice pick, LOBOTOMIZED, until 4 Dec 2026:
 * FLEXOR, "quelque chose de plus simple, comme du texte") */
static void draw_lobotomy(void)
{
    uint32_t band;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "RESET ALL")) / 2, 96, &FONT_B, "RESET ALL", C_HI);
        cv_text((240 - text_w(&FONT_XS, "ALL SETTINGS CLEARED")) / 2, 132, &FONT_XS, "ALL SETTINGS CLEARED", C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
/* GLOBAL's RESET ALL: every setting and pattern to the start, saved (the Bluetooth pairings stay: OBJ_BLE) */
static void reset_all(void)
{
    uint8_t ble_was_off = set.ble_off;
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

/* its door (ui/page.h), empty: today's code answers. S5's to fill */
static const page_t RS_DOOR = {0};
