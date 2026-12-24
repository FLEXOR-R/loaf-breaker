/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the controls (knobs, keys, buttons), the lights, the foot and the frame. (Part of app.c's unity:
 * included there in order.) */

/* LOAF BREAKER: KICK FX: the FX page on the kick's slots (4, 5); (TEST) EDIT KICK's FX 1, FX 2 parts */
#define IS_KFX() (ui.page == PG_FX && ui.fx_focus >= BRK_FX_SLOTS)
static void page_say(void);
/* LOAF BREAKER (4 Dec 2026, FLEXOR: the site's Studio "afin de contrôler la machine", as the VST's hands on the core):
 * the Studio's hands (edx_sysex 12 INPUT), held with the panel's (OR), its turns added to the encoders'; let go 2 s
 * after the Studio last asked anything (unplugged, the page closed) */
static uint32_t ex_keys, ex_t;
static uint16_t ex_btn;
static int8_t ex_enc[7];
static uint32_t ex_plat_keys(void)
{
    if ((ex_keys | ex_btn) && plat_ms() - ex_t > 2000u)
        ex_keys = ex_btn = 0u;
    return plat_keys() | ex_keys;
}
static uint32_t ex_plat_buttons(void) { return plat_buttons() | ex_btn; }
static int32_t ex_plat_enc(int k)
{
    int32_t d = plat_enc(k);
    if (k >= 0 && k < 7) {
        d += ex_enc[k];
        ex_enc[k] = 0;
    }
    return d;
}
#define plat_keys ex_plat_keys
#define plat_buttons ex_plat_buttons
#define plat_enc ex_plat_enc
/* LOAF BREAKER (0.9.93, FLEXOR): REC MODE BLACK KEYS: REC as SEL, held (rm_hold) or locked (REC x2, rm_lock: pressed
 * again, free); a black key or a knob with it: its REC function (app.c recb_fn, reck_fn); REC alone nothing */
static uint8_t rm_hold, rm_lock, rm_combo, rm_free, rm_clicks;
static uint32_t rm_t, rm_click_t;
static uint32_t rec_mod(void) { return rec_bk() && (rm_hold || rm_lock); }
static const uint8_t OP_ORD[9] = {0u, 1u, 2u, 7u, 8u, 3u, 4u, 5u, 6u};   /* (ARP's tabs in order: REC BLK and REC ASN
                                          * after SEL BLK, shown in REC MODE BLACK KEYS only) */
#if LB_CUT_MOTION                            /* (CUSTOM: no MOTION, nor M SET: their tabs 5 and 6, the last two) */
#define OP_N(r) ((r) ? 7u : 5u)
#else
#define OP_N(r) ((r) ? 9u : 7u)
#endif
static uint32_t op_n(void) { return OP_N(rec_bk()); }
static uint32_t op_at(uint32_t i) { return rec_bk() ? OP_ORD[i % OP_N(1)] : i % OP_N(0); }   /* (the i-th tab's page) */
static void home_back(void)              /* (LOAF BREAKER, 0.9.2, FLEXOR: a page's button again, where SELECT and
                                          * ALGORITHM move in it: back to HOME, the main page) */
{
    ui.page = PG_HOME;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    page_say();
}
/* LOAF BREAKER (0.9.26, FLEXOR): SEL + ARP in the KICK LAB and on the drums: copy, then on another one paste (as SEL +
 * SEQ the pattern). The kick: all of it from its memory (sound, SYNTH, knobs, FX section, KICK LAB), the volume kept;
 * a drum: its sound and extras, onto another memory of the same drum */
static int8_t clip_kick = -1;
static int8_t clip_pv = -1, clip_ps;
static perc_voice_t clip_pvoice;
static uint8_t clip_px[PX_N];
static void kick_clip(void)
{
    char t[16] = "KICK ";
    uint32_t cur = set.kslot % KICK_MEMS;
    if (clip_kick < 0 || (uint32_t)clip_kick == cur) {
        clip_kick = (int8_t)cur;
        int_text((int32_t)cur + 1, t + 5);
        app_say("COPIED", t);
        return;
    }
    kick_copy_from((uint32_t)clip_kick);
    int_text(clip_kick + 1, t + 5);
    text_cat(t, " > ");
    int_text((int32_t)cur + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_kick = -1;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int8_t clip_kkb = -1;             /* (18 Dec 2026: SEL + ARP on SEQ › KICK KEYS: the bank copied, -1 none) */
static void kk_clip(void)
{
    uint32_t cur;
    kkb_fix();
    cur = kkb_sel();
    if (clip_kkb < 0 || (uint32_t)clip_kkb == cur) {
        clip_kkb = (int8_t)cur;
        app_say("COPIED", KKB_NAME[cur]);
        return;
    }
    if (!cur) {
        app_say("BASE: BUILT IN", "PASTE ON A BANK");
        return;
    }
    if (clip_kkb)
        kx2.kkb[cur - 1u] = kx2.kkb[clip_kkb - 1];
    else
        kkb_base(&kx2.kkb[cur - 1u]);    /* (BASE: as built in, its key 16 HOME › KICKS's) */
    app_say("PASTED", KKB_NAME[cur]);
    clip_kkb = -1;
    set_dirty = 1u;
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static int8_t clip_drop = -1;            /* (0.9.58: SEL + ARP on SONG › DROPS: the drop copied, -1 none) */
static void drop_clip(void)
{
    char t[16] = "DROP ";
    uint32_t cur = drop_sel();
    if (clip_drop < 0 || (uint32_t)clip_drop == cur) {
        clip_drop = (int8_t)cur;
        int_text((int32_t)cur + 1, t + 5);
        app_say("COPIED", t);
        return;
    }
    memcpy(steps.dm[cur], steps.dm[clip_drop % NDROPS], DM_N);   /* (the copied one's memory is its own: not selected) */
    dm_get(steps.dm[cur]);
    int_text(clip_drop + 1, t + 5);
    text_cat(t, " > ");
    int_text((int32_t)cur + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_drop = -1;
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
static void perc_clip(void)
{
    uint32_t v = ui.pvoice % PERC_VOICES, s = *perc_slot(v) % PERC_MEMS;
    char t[20];
    t[0] = 0;
    text_cat(t, PERC_VOICE_NAME[v]);
    text_cat(t, " ");
    if (clip_pv != (int8_t)v || (uint32_t)clip_ps == s) {   /* (nothing copied, the same, or another drum: copy) */
        clip_pv = (int8_t)v;
        clip_ps = (int8_t)s;
        clip_pvoice = *perc_voice(v);
        memcpy(clip_px, perc_x(v), PX_N);
        int_text((int32_t)s + 1, t + text_n(t));
        app_say("COPIED", t);
        return;
    }
    *perc_voice(v) = clip_pvoice;
    memcpy(perc_x(v), clip_px, PX_N);
    int_text(clip_ps + 1, t + text_n(t));
    text_cat(t, " > ");
    int_text((int32_t)s + 1, t + text_n(t));
    app_say("PASTED", t);
    clip_pv = -1;
    changed();
    ui.redraw |= RG_BLOCKS | RG_FOOT;
}
/* LOAF BREAKER (0.9.87): LOAF RAIN's loaves moved, 30 times a second at most (common.c, rain_put): a new one now and then
 * by AMOUNT (AMOUNT / 25 a second), on a kick by ON A KICK's chance, 1 + DROP / 20 at the drop; each falls (700 px/s
 * down), bounces once on the screen's bottom (0.6 of its speed) and then falls through it. Returns the parts of the
 * screen (RG_*) to draw again: where each loaf was and is */
static uint32_t rain_mask(int32_t y)
{
    uint32_t m = 0u;
    if (y < 28)
        m |= RG_HEAD;
    if (y + RAIN_PX > 28 && y < 206)
        m |= RG_WAVE | RG_BLOCKS | (ui.shown != -1 ? RG_FX : 0u);
    if (y + RAIN_PX > 188)
        m |= RG_FOOT;
    return m;
}
static void rain_add(void)
{
    uint32_t i;
    for (i = 0; i < RAIN_N; i++)
        if (!rain[i].on) {
            rain[i].on = 1u;
            rain[i].hop = 0u;
            rain[i].x = (float)(sfx_rand() % (uint32_t)(241 - RAIN_PX));
            rain[i].y = (float)-RAIN_PX;
            rain[i].vx = (float)((int32_t)(sfx_rand() % 81u) - 40);
            rain[i].vy = (float)(sfx_rand() % 80u);
            rain[i].sx = (int16_t)rain[i].x;
            rain[i].sy = (int16_t)-RAIN_PX;
            return;
        }
}
static uint32_t rain_frame(uint32_t now)
{
    static uint32_t last, acc, kseen, dseen;
    uint32_t i, m = 0u, dt = now - last, on = set.sfx_on && SFX_ON(SFX_RAIN);
    float t;
    if (dt < 33u)
        return 0u;
    last = now;
    if (!on) {                           /* (off: the loaves gone, where they were drawn again) */
        for (i = 0; i < RAIN_N; i++)
            if (rain[i].on) {
                rain[i].on = 0u;
                m |= rain_mask(rain[i].sy);
            }
        kseen = sfx_kick_t;
        dseen = sfx_drop_t;
        acc = 0u;
        return m;
    }
    dt = dt > 100u ? 100u : dt;
    acc += dt * (set.scrfx > 100u ? 100u : set.scrfx);
    if (acc >= 25000u) {
        acc -= 25000u;
        rain_add();
    }
    if (sfx_kick_t != kseen) {           /* (sfx_live, earlier in the frame, saw the kick) */
        kseen = sfx_kick_t;
        if (sfx_rand() % 100u < set.sfx_kick)
            rain_add();
    }
    if (sfx_drop_t != dseen) {
        dseen = sfx_drop_t;
        for (i = set.sfx_drop ? 1u + set.sfx_drop / 20u : 0u; i; i--)
            rain_add();
    }
    t = (float)dt * 0.001f;
    for (i = 0; i < RAIN_N; i++) {
        if (!rain[i].on)
            continue;
        m |= rain_mask(rain[i].sy);
        rain[i].vy += 700.0f * t;
        rain[i].y += rain[i].vy * t;
        rain[i].x += rain[i].vx * t;
        if (!rain[i].hop && rain[i].y >= (float)(240 - RAIN_PX)) {   /* (the floor: one bounce) */
            rain[i].y = (float)(240 - RAIN_PX);
            rain[i].vy *= -0.6f;
            rain[i].vx *= 0.7f;
            rain[i].hop = 1u;
        }
        if (rain[i].y >= 240.0f || rain[i].x <= (float)-RAIN_PX || rain[i].x >= 240.0f) {
            rain[i].on = 0u;
            continue;
        }
        rain[i].sx = (int16_t)rain[i].x;
        rain[i].sy = (int16_t)rain[i].y;
        m |= rain_mask(rain[i].sy);
    }
    return m;
}
static uint32_t blk_draws;               /* (0.9.86: the page's strip drawn: the simulator's checks) */
static void kfx_open(int on)             /* to KICK FX (on), or the FX page back on the chain */
{
    if (on && ui.fx_focus < BRK_FX_SLOTS) {
        ui.fx_main = ui.fx_focus;
        ui.fx_focus = (uint8_t)(BRK_FX_SLOTS + (ui.kfx_last % BRK_KFX_SLOTS));
        ui.fx_page = 0u;
    } else if (!on && ui.fx_focus >= BRK_FX_SLOTS) {
        ui.kfx_last = (uint8_t)(ui.fx_focus - BRK_FX_SLOTS);
        ui.fx_focus = (uint8_t)(ui.fx_main % BRK_FX_SLOTS);
        ui.fx_page = 0u;
    }
}
static uint32_t ed_live_t;              /* (LOAF BREAKER 0.9.43: the editor's LIVE view last asked: the scope kept on) */
static uint8_t lvl_fast;                /* LOAF BREAKER: LFO + K1-K4: the levels by 5 % a detent (the MIXER's own
                                          * page: 2 %) */
static float lvl_step(int32_t d) { (void)d; return lvl_fast ? 0.05f : 0.02f; }
static int nk_cut(int i)                 /* (LOAF BREAKER BREAK v2, 19 Dec 2026, FLEXOR: "enlève tout ce qui sert au kick":
                                          * a page's knob that only acts on the kick: blank, turning it nothing) */
{
#if LB_NOKICK
    if (ui.page == PG_MIX)               /* (LEVELS' KICK, ROUTING's DUCKS and ROLL, MASTER's DUCK, DYNAMICS' D RELEASE and D
                                          * SPARE, FILTERS' KICK SW) */
        return (ui.mpage == 0u && i == 1) || ((ui.mpage == 1u || ui.mpage == 2u) && i == 2) ||
               (ui.mpage == 3u && i >= 2) || (ui.mpage == 4u && i == 3) || (ui.mpage == 1u && i == 3);   /* (ROLL's
                                          * THRU: the break's alone) */
    if (ui.page == PG_GLOBAL && ui.gpage == 2u)   /* (SETUP's KICK EQ) */
        return i == 1;
    if (0)
        return i == 2;
#endif
    (void)i;
    return 0;
}
static void knob_turn(int k, int32_t d)
{
    brk_fx_t *f = &set.fx;
#if LB_NOKICK
    if (nk_cut(k - EN_K1))
        return;
#endif
    if (ui.page == PG_OVL) {             /* (LOAF BREAKER, 0.244: the OVERLAY page back on ARP) */
        ovl_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_TRACK || RST_ON) {   /* LOAF BREAKER: ENV's TRACKS, PLAY, DROP, BUILD; GLO's RESET */
        track_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_KICK) {
        kick_knob_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_SEQ) {
        seq_turn(k - EN_K1, d);
        return;
    }
    if (IS_PERC) {
        perc_turn(k - EN_K1, d);
        return;
    }
    if (KEQ_PG) {             /* LOAF BREAKER: HOME's KICK EQ */
        keq_turn(k - EN_K1, d);
        return;
    }
    if (ui.page == PG_MIX) {             /* LEVELS: break, kick, the drums; SENDS: FX, the drums' route (LOAF BREAKER 0.201) */
        char t[16];
        if (0)
            ;
#if MFX_LAY
        else if (ui.mpage == 3u) {       /* DUCK: DUCK, RELEASE, TAKES */
            if (k == EN_K1 || k == EN_K2)
                selk_turn(0u, k == EN_K1 ? 0 : 2, d);
            else if (k == EN_K3) {
                tk_put((uint32_t)clamp((int32_t)tk_at() + (d > 0 ? 1 : -1), 0, (int32_t)TK_N - 1));
                app_say("DUCK TAKES", tk_at() == 0u ? "THE BREAK AND THE DRUMS" : tk_at() == 1u ? "THE BREAK" : tk_at() == 2u ? "ALL BUT ITS SNARES" : tk_name());
            }
        } else if (ui.mpage == 2u) {     /* MASTER: COMP, MAX OUT, FILTERS (both), SPEAKER */
            if (k == EN_K1)
                selk_turn(2u, 0, d);
            else if (k == EN_K2)
                set.max_out = (uint8_t)(clamp((int32_t)max_out_db() - (d > 0 ? 1 : -1), 0, 12) + 1);
            else if (k == EN_K3) {
                set2.bft = (uint8_t)(d > 0 ? BRK_DFT_SMOOTH : BRK_DFT_CLASSIC);
                set.click_gone = (uint8_t)(0x60u | set2.bft);
            }
#if !LB_BIG
            else {
                set2.spk = (uint8_t)clamp((int32_t)(set2.spk % SPK_MODES) + (d > 0 ? 1 : -1), 0, SPK_MODES - 1);
                spk_poll();
            }
#endif
            if (k != EN_K1) {
                mix_value(2u, k - EN_K1, t);
                app_say(k == EN_K2 ? "MAX OUT" : k == EN_K3 ? "FILTERS" : "SPEAKER", t);
            }
            set_dirty = 1u;
        } else if (!ui.mpage && k == EN_K4) {
            f->wet = knob_f(f->wet, d, lvl_step(d), 0.0f, 1.0f);
            say_int("FX", (int32_t)(f->wet * 100.0f + 0.5f), "%");
        }
#endif
#if !(MFX_MIXOFF >> 6 & 1)
        else if (ui.mpage == 6u)
            xb_turn(k - EN_K1, d);
#endif
#if !(MFX_MIXOFF >> 5 & 1)
        else if (ui.mpage == 5u)         /* (5 Dec 2026, FLEXOR) BRK MIX: K1 KICK, K2 SNARE, K3 HAT, K4 ACTIVE */
            bmx_turn(k - EN_K1, d);
#endif
#if !(MFX_MIXOFF >> 4 & 1)
        else if (ui.mpage == 4u) {       /* FILTERS (0.9.97, FLEXOR): K1 the break filter's kind, K2 the drums', K3 RESO,
                                          * K4 KICK SWITCH (K2 and K4 SYSTEM › SCREEN FX's until 0.9.96) */
            if (k == EN_K1) {
                set2.bft = (uint8_t)clamp((int32_t)(set2.bft % BRK_DFTS) + (d > 0 ? 1 : -1), 0, BRK_DFTS - 1);
                app_say("BREAK FILTER", set2.bft == BRK_DFT_SOFT ? "SOFT (6 DB)" : DFT_NAME[set2.bft]);
            } else if (k == EN_K2) {
                set.click_gone = (uint8_t)(0x60u | (uint32_t)clamp((int32_t)dft_kind() + (d > 0 ? 1 : -1), 0, BRK_DFTS - 1));
                app_say("DRUM FILTER", dft_kind() == BRK_DFT_SOFT ? "SOFT (6 DB)" : DFT_NAME[dft_kind()]);
            } else if (k == EN_K3) {
                set2.freso = (uint8_t)clamp((int32_t)set2.freso + d * 2, 0, 100);
                say_int("RESO", set2.freso, "%");
            } else {
                ksw_put((uint32_t)clamp((int32_t)ksw_mode() + (d > 0 ? 1 : -1), 0, KSW_N - 1));
                app_say("KICK SWITCH", ksw_mode() == KSW_SMART ? "SMART: SET IN KIL STAYS"
                        : ksw_mode() == KSW_OFF ? "KICKS BACK: FILTER OFF" : "FILTER ALWAYS KEPT");
            }
            set_dirty = 1u;
        }
#endif
#if !(MFX_MIXOFF >> 3 & 1)
        else if (ui.mpage == 3u) {     /* DYNAMICS: COMP's attack and release, DUCK's release, D SPARE */
            if (k == EN_K1 || k == EN_K2)
                selk_turn(2u, k == EN_K1 ? 2 : 3, d);
            else if (k == EN_K3)
                selk_turn(0u, 2, d);
            else {                       /* (5 Dec 2026, FLEXOR: what the DUCK leaves out of the break, a choice) */
                set2.ptest[5] = (uint8_t)(DS_TAG | (uint32_t)clamp((int32_t)dspare() + (d > 0 ? 1 : -1), 0, DSP_N - 1));
                set_dirty = 1u;
                if (dspare() >= DSP_LOW)  /* (20 Dec 2026: LOW n, the break's lows alone ducked) */
                    say_int("DUCK LOWS UNDER", (int32_t)DSP_HZ[dspare() - DSP_LOW], " HZ");
                else
                    app_say("DUCK SPARE", dspare() == 4u ? "RAISED IN BRK MIX" : dspare() ? DSP_NAME[dspare()] : "OFF: ALL DUCKED");
            }
        }
#endif
#if !(MFX_MIXOFF >> 2 & 1)
        else if (ui.mpage == 2u) {     /* MASTER: COMP, its RATIO, DUCK, MAX OUT */
            if (k == EN_K1 || k == EN_K2)
                selk_turn(2u, k - EN_K1, d);
            else if (k == EN_K3)
                selk_turn(0u, 0, d);
            else {
                set.max_out = (uint8_t)(clamp((int32_t)max_out_db() - (d > 0 ? 1 : -1), 0, 12) + 1);
                mix_value(2u, 3, t);
                app_say("MAX OUT", t);
            }
        }
#endif
#if !(MFX_MIXOFF >> 1 & 1)
        else if (ui.mpage) {           /* LOAF BREAKER: SENDS: K1 FX (the chain against the dry), K2 the drums' route
                                          * (SWING: PATTERN's GROOVE) */
            if (k == EN_K1) {
                f->wet = knob_f(f->wet, d, lvl_step(d), 0.0f, 1.0f);
                say_int("FX", (int32_t)(f->wet * 100.0f + 0.5f), "%");
            } else if (k == EN_K2) {
                set.drums_chain = d > 0 ? 0u : 1u;   /* right: around the chain, left: through it */
                app_say("DRUMS", set.drums_chain ? "THRU FX" : "AROUND FX");
            } else if (k == EN_K3)
                selk_turn(0u, 3, d);     /* (0.9.64, FLEXOR: DUCKS, BREAK / PERC / BOTH, as DYNAMICS' K4; nothing in
                                          * 0.9.51-0.9.63) */
            else
                roll_thru_turn(d);
        }
#endif
        else if (k == EN_K1) {
            set.brk_level = (uint8_t)clamp((int32_t)set.brk_level + d * (int32_t)(lvl_step(d) * 100.0f + 0.5f), 0, 100);
            say_int("BREAK", set.brk_level, "%");
        } else if (k == EN_K2) {
            set.kick.volume = knob_f(set.kick.volume, d, lvl_step(d), 0.0f, 1.0f);
            pct_text(set.kick.volume, t);
            app_say("KICK", t);
        } else if (k == EN_K3) {         /* PERC: the snare and the hat */
            set.perc.volume = knob_f(set.perc.volume, d, lvl_step(d), 0.0f, 1.0f);
            say_int("PERC", (int32_t)(set.perc.volume * 100.0f + 0.5f), "%");
        }
#if !LB_BIG && !MFX_NOSPK && !MFX_LAY
        else {                           /* (0.9.98, a player's ask: K4 SPEAKER, ON / USB OFF / OFF; the MELODY's fader
                                          * 0.200-0.208, the ARP's route 0.9.29-0.9.30, nothing since) */
            set2.spk = (uint8_t)clamp((int32_t)(set2.spk % SPK_MODES) + (d > 0 ? 1 : -1), 0, SPK_MODES - 1);
            app_say("SPEAKER", set2.spk == 1u ? "OFF ON USB" : set2.spk ? "OFF" : "ON");
            set_dirty = 1u;
            spk_poll();
        }
#endif
        ui.redraw |= RG_BLOCKS;
    } else if (ui.page == PG_HOME) {
        if (k == EN_K1 && ui.hkick) {    /* (18 Dec 2026, FLEXOR: KICKS's K1 LATCH, the white keys' rhythms kept) */
            kk_lat = (uint8_t)(d > 0);
            app_say("LATCH", kk_lat ? "ON: A KEY KEEPS PLAYING" : "OFF: WHILE HELD");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (k == EN_K1)           /* the gate: how much of every slice sounds (complexity: GENERATOR); the knob
                                          * function's own code (4 Dec 2026: back from OFF, its value) */
            selk_turn(SK_GATE, 0, d);
        else if (k == EN_K2 && ui.hkick) {   /* (18 Dec 2026, a TEST: KICKS, the keys' kicks on or off) */
            int32_t p = 0;
#if LB_CUSTOM                            /* (19 Dec 2026, FLEXOR: R KILL after REPLACE) */
            uint32_t c = kk_rkil() ? 5u : kk_mode;
            while (p < 5 && KK_ORD6[p] != c)
                p++;
            kx2.kkb_rsv[0] = (uint8_t)(KKM_TAG | KK_ORD6[clamp(p + (d > 0 ? 1 : -1), LB_NOBRK ? 1 : 0, 5)]);
#else
            while (p < 4 && KK_ORD[p] != kk_mode)   /* (FLEXOR: OFF, REPLACE, ADD, KEYS ONLY, CHAIN) */
                p++;
            kx2.kkb_rsv[0] = (uint8_t)(KKM_TAG | KK_ORD[clamp(p + (d > 0 ? 1 : -1), LB_NOBRK ? 1 : 0, 4)]);
#endif
            set_dirty = 1u;
            app_say("KICK KEYS",
#if LB_CUSTOM
                    kk_rkil() ? "R KILL: KIL MUTES KEYS" :
#endif
                    kk_mode == 1u ? "REPLACE WHILE HELD" : kk_mode == 2u ? "KEYS ONLY, NO SEQ" :
                    kk_mode == 3u ? "ADDED TO THE SEQ" : kk_mode == 4u ? "CHAIN: 4 KEYS, BAR EACH" :
                    "OFF: THE SLICES");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (k == EN_K2)           /* the break's DJ filter (LOAF BREAKER: a low-pass alone) */
            brk_flt_turn(d);             /* (LOAF BREAKER: a low-pass alone, pads.c) */
        else if (k == EN_K3)             /* GLOUPI BREAKS: the kick's own DJ filter (CHOPPAH: FX) */
            kick_flt_turn(d);            /* (LOAF BREAKER: SEQ's K2 the same) */
        else                             /* GLOUPI BREAKS: the kick's SUB decay (EDIT's; CHOPPAH: COMPLEXITY, on
                                          * GENERATOR alone now); 0.9.86: the knob function ARP › HOME K4 gives it */
        {
            if (LB_NOKICK && !sk_brk(home_k4()))   /* (LOAF BREAKER BREAK: none of the kick's) */
                return;
            sk_home = 1u;                /* (17 Dec 2026, FLEXOR: SUB DECAY there twice as fast, 4 % a detent (18 Dec: 2.5, 5 %, before)) */
            selk_turn(home_k4(), 0, d);
            sk_home = 0u;
        }
    } else if (ui.page == PG_HSET) {     /* (LOAF BREAKER, 0.9.2: HOME's SETTINGS) */
        hset_turn(k - EN_K1, d);
        return;
    } else if (ui.page == PG_SPLIT) {    /* (0.9.71: HOME's SPLIT; 8 Dec 2026 SPLIT+) */
        split_turn(k - EN_K1, d);
    } else if (ui.page == PG_CHAOS) {    /* (0.9.75: HOME's CHAOS) */
        chaos_turn(k - EN_K1, d);
        return;
    } else if (0) {
        float *p = k == EN_K1 ? &set.gen.complexity : k == EN_K2 ? &set.gen.anchor : k == EN_K3 ? &set.gen.roll
                 : &set.gen.fill;
        static const char *const N[4] = {"COMPLEXITY", "ANCHOR", "ROLL", "FILL"};
        *p = knob_f(*p, d, 0.02f, 0.0f, 1.0f);
        say_int(N[k - EN_K1], (int32_t)(*p * 100.0f), "%");
    } else {                             /* FX: the focused slot's three settings and its mix */
        fx_knob_turn(ui.fx_focus, k - EN_K1, d);
        return;
    }
    changed();
}

/* EDIT: the drum ui.einst's sound (the kick's page, or the snare's or the hat's) */
static void edit_open(void)
{
    if (LB_CUT_DRUMS)                       /* (the CUSTOM: no drums, the kick alone) */
        ui.einst = 0u;
    ui.page = ui.einst ? PG_PERC : PG_KICK;
    ui.redraw |= RG_FOOT | RG_BLOCKS;
    if (ui.einst) {
        ui.pvoice = (uint8_t)(ui.einst - 1u);
        ui.pbig = 1u;                    /* (from SEQ's lane too: the same page as by EDIT) */
    }
    page_say();
}

/* a break change (ALGORITHM): its name at once, the break itself at the next bar. Playing, break_poll waits for
 * the bar's last 16th, mutes the break (it runs on, the clock and the drums too), decodes the new one over pcm_a
 * once the fade is done, and the render swaps it in on the next step: the bar's first. Stopped: at once */
static void break_ask(uint32_t i);
/* a white key pressed with a split playing: its half latched, the loop rounding that bar alone from the next bar line;
 * SEL + a key, both halves again; a key pressed while one of the other half is held layers and keeps the latch */
/* ALGORITHM's break: the next or the one before, in at the next bar (a split's B: HOME › SPLIT K2; 0.9.73, FLEXOR: no
 * half latched any more, so ALGORITHM always A) */
static void break_turn(int32_t d)
{
#if LB_NOBRK                             /* (LOAF KICKER: ALGORITHM the kick memory, where it was the break) */
    kick_mem_turn(d);
    ui.redraw |= RG_HEAD;
    return;
#endif
    if (playing_now()) {                 /* (9 Dec 2026: browsed, the names alone; asked when ALGORITHM rests, break_poll) */
        brk_pick = (int16_t)bord_step(brk_pick >= 0 ? (uint32_t)brk_pick : set.brk, d);
        brk_pick_t = plat_ms();
        app_say("NEXT BREAK?", break_name((uint32_t)brk_pick));
        ui.redraw |= RG_HEAD;
        return;
    }
    break_ask(bord_step(set.brk, d));   /* (1 Dec 2026: in the player's order, the site's BREAKS page's) */
}
#include "scene.c"                       /* (what a pattern and a drop bring; break_ask) */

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
    kx2.rsv[HK4_RSV] = 0u;               /* (0.9.86: HOME's K4 SUB DECAY again) */
    set2_defaults();                     /* (0.9.95: set2's, CHAOS+ too) */
    klab_defaults();                     /* (LOAF BREAKER: the KICK LAB off on every kick) */
    kx2_defaults();                      /* (0.9.45: TOK and the TAIL GATE off on every kick) */
#if LB_KM2
    k2_keys_clear();
#endif
    selk_clear();                        /* (0.9.49: no SEL layer) */
    kx2.rsv[KB_RSV] = kx2.rsv[KB_RSV + 1u] = 0u;   /* (0.9.58: KILL BREAK as it starts) */
    memset(&kx2.rsv[RL_RSV], 0, 16u);    /* (0.9.93: REC MODE CLASSIC, no REC layer) */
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
#if MS_FACT
            if (!g)
                scene_factory();
#endif
            (void)grp_save();
        }
    }
    (void)store_all();
    set_dirty = 0u;
    app_say("ALL CLEARED", "");
    ui.lobo_t = plat_ms() | 1u;          /* the lobotomy screen (app_frame) */
    draw_lobotomy();
}
/* (29 Nov 2026, then 8 Dec 2026, FLEXOR: "que le break soit effectif à la fin du break en cours ... que tous les
 * changements de break soient très fluides"): playing, the next break comes in at the loop's end (the break's own 32
 * steps), written beside the old one (app.c glide_*: no mute, the voices carried over). Otherwise (a split, a one-bar
 * break, after a split): the old way, the old break on until just before the loop's end, muted as late as the decode
 * allows (brk_ld_ms, brk_fr_ms: the frame's gap and the decode measured on the machine); stopped or in the GAP, at once */
static uint16_t brk_ld_ms = 40u, brk_fr_ms = 20u;
#if LB_KM2
static uint8_t hit_new;                  /* MOTEUR 2: hit (another break since its samples were taken) */
#endif
/* (the new break whole: its roles, then the strip's pictures. 9 Dec 2026, FLEXOR: "quand le break change et que je
 * lance un kick ça loupe l'input": done in the frame it came in, on the loop's first beat, they held the keys' reading;
 * now the roles the frame after, the pictures a few ms a frame: post_poll, from break_poll each frame) */
static const brk_break_t *post_b;
static uint8_t post_st;                  /* (1 the roles to do, 2 the pictures under way) */
static void break_after(const brk_break_t *b)
{
    post_b = b;
    post_st = 1u;
    ui.redraw |= RG_HEAD;
}
static void post_poll(void)
{
    uint32_t t0;
    if (post_st == 1u) {
        brk_auto_roles((brk_break_t *)post_b);
#if LB_KM2
        hit_new = 1u;                    /* MOTEUR 2: hit */
#endif
        wave_later(post_b);
        post_st = 2u;
        return;
    }
    if (post_st != 2u)
        return;
    t0 = plat_ms();
    while (!wave_step())
        if (plat_ms() - t0 >= 3u)
            return;
    post_st = 0u;
    ui.redraw |= RG_WAVE | RG_BLOCKS;
}
#if LB_KM2
/* MOTEUR 2: hit */
static void hit_poll(void)               /* (HIT's samples again: another mode, another break) */
{
    const brk_break_t *b = gl.stage || post_st == 1u ? 0 : post_b ? post_b : brk_get_break();
    if (kick_hit_load(b, hit_new)) {
        hit_new = 0u;
        kv_sig = kv_job = 0u;            /* (the kick's picture again, one half made with the former ones too) */
        ui.redraw |= RG_BLOCKS;
    }
}
#endif
static void break_poll(void)
{
    static uint32_t mark, last;
    static uint8_t muting;
    uint32_t now = plat_ms();
#if LB_KM2
    hit_poll();                          /* MOTEUR 2: hit (the roles the frame before: post_poll) */
#endif
    post_poll();
    if (brk_pick >= 0 && (!playing_now() || now - brk_pick_t >= BRK_PICK_MS)) {   /* (the break browsed: asked now) */
        uint32_t i = (uint32_t)brk_pick;
        brk_pick = -1;
        ui.redraw |= RG_HEAD;
        if (i != set.brk)
            break_ask(i);
    }
    {                                    /* (the main loop's frames, how far apart: the slowest lately) */
        uint32_t dt = now - last;
        last = now;
        if (dt < 200u)
            brk_fr_ms = (uint16_t)(dt > brk_fr_ms ? dt : brk_fr_ms - (brk_fr_ms > 8u && (now & 7u) == 0u));
    }
    if (gl.stage) {                      /* (a glide on its way: its second bar once in) */
        brk_status_t st;
        brk_status(&st);
        if (((gl.stage == 1u && brk_swap_waiting() && st.phase > 0.3f) || gl.stage == 3u) && st.step >= 0 &&
            st.step < 16)
            glide_cancel();              /* (the loop passed while its first bar was written: at the next step) */
        if (glide_poll()) {
            set.brk = (uint8_t)gl.brk;
            break_after(gl.d);
            split_push();
        }
        return;                          /* (another asked meanwhile: after it) */
    }
    if (brk_next < 0)
        return;
    if (!muting) {
        brk_status_t st;
        int gap = gap_live != 0u;
        const brk_break_t *cb = brk_get_break();
        int32_t n = cb && cb->bars ? (int32_t)cb->bars * 16 : 32;
        brk_status(&st);
        if (spv_hold) {                  /* (CHANGE BY SPLIT: the loop old + new once round, then the new) */
            if (!st.playing || (st.step >= 0 && st.step < n / 2))
                spv_hold = 0u;
            spv_ps = (uint8_t)(st.step > 0 ? st.step : 0);
            return;
        }
        if (spv_on && spv_l && spv_j + 1u < spv_l) {   /* (20 Dec 2026, CHANGE BLEND: more loops old + new to come:
                                          * the new break's next share as the loop comes round; stopped, the new at once) */
            if (!st.playing)
                spv_l = 0u;
            else if (st.step >= 0) {
                if ((uint32_t)st.step < spv_ps) {
                    spv_j++;
                    split_push();
                }
                spv_ps = (uint8_t)st.step;
                return;
            } else
                return;
        }
        if (st.playing && build_on() && !gap && !build_last_bar())
            return;                      /* (29 Nov 2026: a build on its way: the GAP's silence, or the drop) */
        if (st.playing && !gap && st.step >= 0) {
            float step = 15000.0f / brk_get_tempo() * ((set.bkeys.bk[BK_BHALF] & 1u) ? 2.0f : bt_mode() == 3u ? 0.5f : 1.0f);   /* (the
                                          * break's step, ms) */
            float left = ((float)(n - 1 - st.step) + (1.0f - st.phase)) * step;   /* (to the loop's end) */
            if (glide_ok((uint32_t)brk_next)) {
                float need = (float)(4u + glide_need((uint32_t)brk_next) / GL_CHUNK) * (float)brk_fr_ms +
                             0.5f * (float)brk_ld_ms + 30.0f;   /* (9 Dec 2026: its first bar written GL_CHUNK a frame,
                                          * the frames it takes before the loop's end, and three to spare) */
                int late = left < (float)(1u + glide_need((uint32_t)brk_next) / GL_CHUNK) * (float)brk_fr_ms + 10.0f;
                if (st.step < n / 2 || left > (need > step ? need : step))
                    return;              /* (its second bar playing, and only just enough time left to write) */
                if (glide_begin((uint32_t)brk_next)) {   /* (9 Dec 2026: a split too, CHANGE BY SPLIT's loop too) */
                    if (late)            /* (no time to write it a frame at a time: at once, as before) */
                        glide_now();
                    spv_on = spv_a != 0u;
                    spv_hold = spv_on;
                    spv_begin();
                    if (!spv_a)
                        brk_next = -1;
                    spv_a = 0u;
                    return;
                }
            }
            if (st.step < n / 2 || left > (float)brk_ld_ms + 2.0f * (float)brk_fr_ms + 14.0f)
                return;                  /* playing: the old break on, until just before the loop's end */
        }
        brk_mute(1);
        mark = brk_renders();
        muting = 1u;
        return;
    }
    if (brk_renders() - mark < 2u)       /* the fade out done */
        return;
    {
        const brk_break_t *b;
        uint32_t t0 = plat_ms(), dt;
        brk_post_later = 1u;
        b = break_load((uint32_t)brk_next);
        brk_post_later = 0u;
        if (kx2.chaos[0])                /* (CHAOS on: its roles before the break plays) */
            brk_auto_roles((brk_break_t *)b);
        brk_swap_break(b);
        dt = plat_ms() - t0;
        brk_ld_ms = (uint16_t)(dt + 4u > brk_ld_ms ? dt + 4u : (brk_ld_ms * 7u + dt + 4u) / 8u);   /* (a whole
                                          * decode's time, kept as the next one's guess) */
        spv_on = spv_a != 0u;
        spv_hold = spv_on;
        spv_begin();
        if (!spv_a)                      /* (CHANGE BY SPLIT: the new one asked again, for the loop after) */
            brk_next = -1;
        spv_a = 0u;
        split_push();
        muting = 0u;
        break_after(b);                  /* (the roles and the strip's wave, after: a frame at a time) */
    }
    ui.redraw |= RG_ALL;
}

/* white keys held into a page where they don't play slices: let the engine's loops go */
static void slices_let_go(uint32_t keys)
{
    uint32_t i;
    if (!slices_page())
        return;
    for (i = 0; i < 16u; i++)
        if (keys >> WK[i] & 1u)
            brk_key((int)i, 0);
}

static uint32_t seq_t;                   /* LOAF BREAKER: SEQ pressed: when, and waiting (1, 3: and the next lane)
                                          * for its release */
static uint8_t seq_wait;
static uint32_t fxl_t;                   /* LOAF BREAKER: FX pressed: when (held 0.7 s: the FX fader) */
static uint32_t clr_t;                   /* LOAF BREAKER: SEQ held: the clear asked, waiting for SEQ again (3 s) */
static uint8_t clr_arm;
static uint32_t rec_t;                   /* LOAF BREAKER: REC pressed on SEQ: when, and waiting for its release */
static uint8_t rec_wait;
static void rec_toggle(void)
{
    ui.rec ^= 1u;
    rec_step = 0u;                       /* (stopped: step by step from step 1) */
    app_say("REC", ui.rec ? (playing_now() ? "ON" : "ON  STEP 1") : "OFF");
    ui.redraw |= RG_HEAD | RG_BLOCKS;
}

#include "kkeys.c"                       /* (HOME's KICKS: KICK KEYS) */
static int bk_knobs_held(void)           /* (0.9.57, FLEXOR: a black key held whose effect has knobs: they win over
                                          * SEL + K1-K4, on the foot and on the knobs) */
{
    return ui.pad_focus >= 0 || ui.x2_focus || ui.kil_focus;
}
/* ------------------------------------------------ CONTROLLER (0.9.79, FLEXOR; app.c ctl_on says the protocol) --- */
#define CTL_KEEP 3000u                   /* ms without a word from the VST: the FM-1 again */
#define CTL_NKEY 27u                     /* the keys F3 .. G5 (REC's key is a button here) */
static struct {
    uint32_t seen, keys, btn, n, last;   /* the VST's last word; the keys and buttons sent; messages sent, the last one */
    uint32_t lit_b, mid_b, dim_b, lit_k, mid_k, dim_k;   /* the LEDs as the VST lights them */
    uint16_t msent;                      /* MASTER as sent (0xFFFF: not yet) */
    uint8_t drawn, dirty;
} ctl;
static void ctl_send(uint32_t st, uint32_t a, uint32_t v)
{
    uint32_t pkt = (st >> 4) | st << 8 | (a & 0x7Fu) << 16 | (v & 0x7Fu) << 24;
    plat_midi_send(pkt, TO_USB);
    ctl.n++;
    ctl.last = pkt >> 8;
}
static void ctl_enter(void)
{
    brk_status_t st;
    uint32_t i;
    brk_status(&st);
    if (st.playing)                      /* (stopped: the render will compute nothing) */
        brk_play(0);
    for (i = 0; i < 16u; i++)            /* nothing left held */
        brk_key((int)i, 0);
    for (i = 0; i < BRK_NPADS; i++)
        brk_pad((int)i, 0);
    memset(&ctl, 0, sizeof ctl);
    ctl.msent = 0xFFFFu;                 /* (MASTER sent at once) */
    ctl.seen = plat_ms();
    ctl.dirty = 1u;
    ui.home_hold = ui.fx_hold = ui.tap_pend = ui.env_hold = ui.lfo_hold = 0u;
    ctl_on = 1u;
}
static void ctl_leave(void)
{
    int k;
    ctl_on = 0u;
    ui.keys = plat_keys();               /* (what is held now does nothing until let go) */
    ui.btn = plat_buttons();
    ui.sel_raw = (uint8_t)(ui.btn >> B_SEL & 1u);
    for (k = 0; k < NE; k++)
        (void)plat_enc(k);
    lcd_fill(0, 0, 240, 240, C_BLACK);
    app_redraw();
}
static void ctl_leds(void);
static void ctl_midi(uint32_t pkt)       /* (app_loop: all MIDI in while on; CC 127 on channel 16 while off) */
{
    uint32_t st = pkt >> 8 & 0xFFu, a = pkt >> 16 & 0x7Fu, v = pkt >> 24 & 0x7Fu, bit, lv;
    if ((st & 0x0Fu) != 0x0Fu)           /* (another channel: nothing while on) */
        return;
    if (st == 0xBFu && a == 127u) {
        if (!v) {
            if (ctl_on)
                ctl_leave();
            return;
        }
        if (!ctl_on)
            ctl_enter();
        ctl.seen = plat_ms();
        ctl_send(0xBFu, 127u, 1u);       /* (here, and on) */
        return;
    }
    if (!ctl_on || (st != 0x9Fu && st != 0x8Fu))
        return;
    ctl.seen = plat_ms();
    lv = st == 0x8Fu ? 0u : v & 3u;
    if (a <= (uint32_t)NB) {             /* a button, or (NB) PLAY's green */
        bit = a == (uint32_t)NB ? LED_PLAY_GREEN : 1u << a;
        ctl.lit_b = lv == 3u ? ctl.lit_b | bit : ctl.lit_b & ~bit;
        ctl.mid_b = lv == 2u ? ctl.mid_b | bit : ctl.mid_b & ~bit;
        ctl.dim_b = lv == 1u ? ctl.dim_b | bit : ctl.dim_b & ~bit;
    } else if (a >= 16u && a < 16u + CTL_NKEY) {
        bit = 1u << (a - 16u);
        ctl.lit_k = lv == 3u ? ctl.lit_k | bit : ctl.lit_k & ~bit;
        ctl.mid_k = lv == 2u ? ctl.mid_k | bit : ctl.mid_k & ~bit;
        ctl.dim_k = lv == 1u ? ctl.dim_k | bit : ctl.dim_k & ~bit;
    } else
        return;
    ctl.dirty = 1u;
    ctl_leds();                          /* (0.9.80, FLEXOR: "la latence très minimale": lit as it comes, not at the
                                          * next frame) */
}
static void ctl_input(void)              /* (input(), each pass of the main loop: sent as soon as read) */
{
    uint32_t keys = plat_keys() & ((1u << CTL_NKEY) - 1u), btn = plat_buttons() & ((1u << NB) - 1u), d, i, m;
    int k;
    if (plat_ms() - ctl.seen > CTL_KEEP) {
        ctl_leave();
        return;
    }
    for (d = btn ^ ctl.btn, i = 0; d && i < (uint32_t)NB; i++)
        if (d >> i & 1u) {
            if (plat_midi_out_room(TO_USB) < 2u)   /* (the rest at the next pass) */
                return;
            ctl_send(btn >> i & 1u ? 0x9Fu : 0x8Fu, i, btn >> i & 1u ? 127u : 0u);
            ctl.btn ^= 1u << i;
        }
    for (d = keys ^ ctl.keys, i = 0; d && i < CTL_NKEY; i++)
        if (d >> i & 1u) {
            if (plat_midi_out_room(TO_USB) < 2u)
                return;
            ctl_send(keys >> i & 1u ? 0x9Fu : 0x8Fu, 16u + i, keys >> i & 1u ? 127u : 0u);
            ctl.keys ^= 1u << i;
        }
    if (plat_midi_out_room(TO_USB) < 2u * (uint32_t)NE + 2u)
        return;
    for (k = 0; k < NE; k++) {
        int32_t e = plat_enc(k);
        while (e) {
            int32_t s = e > 63 ? 63 : e < -63 ? -63 : e;
            ctl_send(0xBFu, 16u + (uint32_t)k, (uint32_t)(64 + s));
            e -= s;
        }
    }
    m = plat_master() >> 2;
    m = m > 1023u ? 1023u : m;
    if (ctl.msent == 0xFFFFu || m + 2u <= ctl.msent || m >= ctl.msent + 2u || (m != ctl.msent && (m == 0u || m == 1023u))) {
        ctl_send(0xBFu, 25u, m & 7u);
        ctl_send(0xBFu, 24u, m >> 3);
        ctl.msent = (uint16_t)m;
    }
}
static void ctl_leds(void)
{
    if (!ctl.dirty)
        return;
    ctl.dirty = 0u;
    plat_lights(ctl.lit_b, ctl.lit_k, ctl.dim_b, ctl.dim_k, ctl.dim_b | ctl.dim_k ? 2 : 0);
    plat_lights_mid(ctl.mid_b, ctl.mid_k);
}
/* WHAT'S NEW (18 Dec 2026, FLEXOR: "pour les gens qui utilisaient déjà le firmware avant, comment faire pour qu'ils
 * comprennent les changements ... mettre en avant le fait qu'il y a des choses qui vont changer"): once, in EXPERT,
 * after the update (set2.news under NEWS_V); any button or key lets it go, written at once while stopped (else with the
 * next SAVE / AUTO SAVE); the press does nothing else */
static uint8_t news_drawn;
static uint32_t pb_paged(void);
static uint32_t news_nov(void);
static uint32_t news_up(void)
{
    return !LB_CUSTOM && set2.news < NEWS_V && (pb_paged() || news_nov()) &&
           set.tut != 0xFDu && !ui.intro && !ui.lobo_t && !ctl_on;   /* (the editions: their own pages, not the public's
                                          * news; 23 Dec 2026: BEGINNER too, its KICK pages changed) */
}
static void news_done(void)
{
    set2.news = NEWS_V;
    news_drawn = 0u;
    if (!playing_now() && !wiped)
        (void)klab_save();
    else
        set_dirty = 1u;
    lcd_fill(0, 0, 240, 240, C_BLACK);
    ui.redraw = RG_ALL;
    app_say("THE KICK", "EDIT");
}
static void news_draw(void)              /* (23 Dec 2026: MOTEUR 2, the kick; the second pages' words until 0.9.137). EXPERT's
                                          * words, then BEGINNER's: seven names, a line each, then six lines */
{
    static const char *const X[2][20] = {
        {"SUB", "PUNCH", "HIT", "BASE", "DIRT", "DICE", "KEYS",
         "SAW DEEP REESE GROWL MOTOR", "808 WOOD WHIP STAIRS RIP", "KNOCK SNAP, OR THE BREAK'S", "MAKE: WHAT IT IS MADE OF",
         "MAKE: WHAT IS DONE TO IT", "MAKE: RIGHT, ANOTHER KICK", "ARP, BLACK: MOD AIR CRK RSB",
         "A NEW KICK ENGINE: EDIT, P", "ALGORITHM: ITS SECOND PART, MAKE", "YOUR KICKS SOUND AS THEY DID",
         "ALL LEFT ON P: THE KICK AS IT WAS", "THE MANUAL: THE KICK", "PRESS ANY BUTTON"},
        {"KICK", "BASE", "DIRT", "DICE", "SOUND", "DIST", "MIX",
         "PRESET, THEN:", "WHAT IT IS MADE OF", "WHAT IS DONE TO IT", "RIGHT, ANOTHER KICK", "SUB PUNCH HIT, DARK OR RAW",
         "DRIVE DISTO SCREAM WRECK", "ITS FOUR LAYERS",
         "THE KICK HAS NEW PAGES", "EDIT: KICK SOUND SHAPE DIST EQ MIX", "YOUR KICKS SOUND AS THEY DID",
         "THE REST IS IN EXPERT: SYSTEM, SETUP", "THE MANUAL: THE KICK", "PRESS ANY BUTTON"}};
    static const uint8_t LY[6] = {38, 50, 180, 192, 204, 225};
    const char *const *t = X[NOVICE != 0u];
    uint32_t band, i;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "WHAT'S NEW")) / 2, 4, &FONT_B, "WHAT'S NEW", C_HI);
        cv_rect(20, 64, 200, 1, C_HI);
        for (i = 0; i < 7u; i++) {
            int32_t y = 72 + 15 * (int32_t)i;
            cv_rect(8, y - 2, 44, 13, C_BLOCK);
            text_in(8, y - 2, 44, 13, t[i], C_HI, 0, 0);
            cv_text(58, y - 3, &FONT_XS, t[7u + i], C_WHITE);
        }
        for (i = 0; i < 6u; i++)
            cv_text((240 - text_w(&FONT_XS, t[14u + i])) / 2, LY[i], &FONT_XS, t[14u + i], i < 2u ? C_WHITE : i < 5u ? C_AMB : C_DIM);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}
static void ctl_draw(void)               /* (once: the screen stays still) */
{
    static const char *const L[] = {"THE VST PLAYS, THIS FM-1", "IS ITS KEYS, KNOBS,", "BUTTONS AND MASTER", "",
                                    "UNPLUG OR CLOSE THE VST", "TO COME BACK"};
    uint32_t band, i;
    for (band = 0; band < 4u; band++) {
        int32_t top = (int32_t)band * 60;
        cv_begin(240, 60, C_BLACK);
        cv_oy = -top;
        cv_text2((240 - text2_w(&FONT_B, "CONTROLLER")) / 2, 62, &FONT_B, "CONTROLLER", C_HI);
        cv_rect(40, 92, 160, 2, C_HI);
        for (i = 0; i < 6u; i++)
            cv_text((240 - text_w(&FONT_XS, L[i])) / 2, 112 + 12 * (int32_t)i, &FONT_XS, L[i], i < 3u ? C_WHITE : C_GRAY);
        cv_oy = 0;
        cv_blit(0, (uint32_t)top);
    }
}

#if LB_BIG
static uint8_t lb_hw_sel;               /* (0.9.79: the VST's core: SELECT turned on the FM-1 itself, as its CONTROLLER:
                                          * lbcore's lb_turn_hw) */
#endif
/* HOME's tabs in order: 0 PERFORM, 1 GENERATOR, 2 SPLIT, 3 SPLIT+ (EXPERT; ui.sppg, 8 Dec 2026), 4 CHAOS, 5 CHAOS+, 6
 * SHRED (PG_CHAOS, ui.chpg 0..2), 7 BRK SEQ (chpg 3, EXPERT; 4 Dec 2026, FLEXOR: "remets le séquenceur de break ... dans le menu home ... tout à la fin";
 * after SPLIT 1-2 Dec, PATTERN's tab 3 Dec); HOME and SELECT (the VST) go round them, the TUTORIAL the first three */
#define HOME_N 9u                        /* (18 Dec 2026, a TEST: 8 KICKS, PG_HOME with ui.hkick) */
/* HOME's tabs on the FM-1 (18 Dec 2026): EXPERT, PERFORM and KICKS (0, 8); GENERATOR .. BRK SEQ (1..7) SEQ's second
 * page (pb_*, below). HOME twice (the other page) a TEST of the same day, gone. BEGINNER, the TUTORIAL and the VST one
 * round as before; the host simulator too (home_flat: its scenarios, the host command home_pages 1 the FM-1's way). */
#if LB_BIG
#define HM_BIG 1u
#else
#define HM_BIG 0u
#endif
static uint8_t home_flat;
#define HM_HOLD_MS 400u                  /* (HOME held: the other page, EXPERT on the FM-1) */
static uint32_t home_pg(uint32_t p) { (void)p; return 0u; }   /* (HOME's second page: SPLIT+ CHAOS CHAOS+
                                          * SHRED) */
static uint32_t home_paged(void) { return !HM_BIG && !NOVICE && !tut_on() && !home_flat; }
static uint32_t home_in;                 /* (HOME reached from another page, its ms) */
static uint32_t home_here(void)          /* (HOME's tabs: its pages, and DISPLAY reached from HOME) */
{
    return HOME_PG(ui.page) || (ui.page == PG_HSET && ui.hdisp);
}
static uint32_t home_pos(void)
{
    return ui.page == PG_HSET ? 9u : ui.page == PG_HOME ? (ui.hkick ? 8u : 0u) : 0 ? 1u : ui.page == PG_SPLIT ? 2u + (ui.sppg & 1u) :
           ui.chpg == 3u ? 7u : 4u + ui.chpg % 3u;
}
static void home_go(uint32_t p)
{
    ui.page = (uint8_t)(p == 9u ? PG_HSET : p == 0u || p == 8u ? PG_HOME : p == 1u ? PG_HOME : p <= 3u ? PG_SPLIT : PG_CHAOS);
    ui.hdisp = (uint8_t)(p == 9u);       /* (9, DISPLAY: SYSTEM's page, HOME's last tab of page 1; EXPERT paged only) */
    ui.hkick = (uint8_t)(p == 8u);
    ui.sppg = (uint8_t)(p == 3u);
    ui.chpg = (uint8_t)(p == 7u ? 3u : p >= 4u && p <= 6u ? p - 4u : 0u);   /* (8, KICKS: PG_HOME) */
}
enum { PB_NONE, PB_HOME, PB_SEQ, PB_ENV, PB_LFO, PB_GLO, PB_ARP, PB_N };
static int ed_out(uint32_t dm, uint32_t t);
static uint32_t home_next(uint32_t p, int32_t d)
{
    uint32_t k;
    for (k = 0; k < HOME_N; k++) {
        p = (p + (d > 0 ? 1u : HOME_N - 1u)) % HOME_N;
        if (p != 1u && p != 3u && p != 5u && p != 6u && !(NOVICE && p == 2u) && !(tut_on() && p == 8u))   /* (18 Dec 2026,
                                          * FLEXOR: "le truc pour les kicks ... dans le mode débutant": KICKS too) */   /* (the TUTORIAL: PERFORM,
                                          * GENERATOR, BRK SEQ) */   /* (5 Dec 2026, FLEXOR: BEGINNER PERFORM,
                                          * GENERATOR, BRK SEQ as presets; SPLIT, CHAOS, CHAOS+, SHRED: EXPERT) */
            break;
    }
    return p;
}
/* The page buttons' two pages (18 Dec 2026, FLEXOR: "quand je reclique dessus, ça va pas m'envoyer sur Home, ça va
 * m'envoyer sur le deuxième onglet ... Et quand je réappuierai, ça me renverrait sur le premier ... la deuxième page du
 * séquenceur, ce sera la page avec split plus, chaos"): EXPERT, a page's button pressed again on it opens its other
 * page, on the tab it was left on (pb_last); SELECT goes round the page's own tabs; the tabs drawn by page with 1/2 or
 * 2/2 at the right. HOME (18 Dec 2026, FLEXOR: "dans home en mode expert, laisser le split, Gen et le BRK SEQ après
 * perform et Kick, et ensuite avec un double clic avoir derrière Split+, Chaos+, et SHRED"; GEN .. BRK SEQ were SEQ's
 * second page for a TEST): PERFORM KICKS SPLIT GEN BRK SEQ DISPLAY / SPL+ CHAOS CHS+ SHRED, HOME held HM_HOLD_MS the
 * other page (FLEXOR, the same day: "double-cliquer et aller sur la page d'après sans faire exprès, ça se fait très
 * facilement ... rester appuyé sur Home pour aller sur la deuxième page"; a press alone the page's next tab, at its
 * release; DISPLAY, SYSTEM's, "des paramètres pour les waveforms et l'affichage", the view HOME held flipped before); SEQ one page again (P1+BP1 BAR LANE FULL STEP
 * GROOVE, SEQ again HOME); ENV: DROP BUILD
 * BUILD BRK DROP BANK / TRACKS PLAY CHAIN BRK CHAIN; LFO: LEVELS ROUTING MASTER DYNAMICS / FILTERS BRK MIX CROSS; GLO:
 * MIDI SETUP LIGHTS RESET / DISPLAY SCREEN FX SCREEN SET; ARP: ARP BLACK SEL BLK REC BLK REC K / ASSIGN HOME K4 MOTION
 * M SET. FX and EDIT as before (FX again HOME). BEGINNER, the TUTORIAL, the VST one page as before; the host simulator
 * too (home_flat: its scenarios; home_pages 1 the FM-1's way), its tabs drawn by page all the same. */
static const char *dom_name(void);
static uint8_t pb_last[PB_N][2] = {{0u, 0u}, {0u, 3u}, {0u, 10u}, {2u, 0u}, {0u, 4u}, {0u, GLO_HSET}, {0u, 3u}};
static uint32_t pb_split(void) { return !HM_BIG && !NOVICE && !tut_on(); }   /* (the tabs drawn by page) */
static uint32_t pb_paged(void) { return pb_split() && !home_flat; }   /* (a button again: its other page) */
static uint32_t news_nov(void) { return NOVICE && !HM_BIG && !tut_on() && !home_flat; }   /* (BEGINNER, the FM-1) */
static uint32_t pb_dom(void)
{
    if (ui.page == PG_SEQ || (ui.page == PG_GLOBAL && ui.gpage == GP_FILL))
        return PB_SEQ;
    if (HOME_PG(ui.page) || (ui.page == PG_HSET && ui.hdisp))
        return PB_HOME;
    if (ui.page == PG_TRACK)
        return PB_ENV;
    if (ui.page == PG_MIX)
        return PB_LFO;
    if (ui.page == PG_HSET || (ui.page == PG_GLOBAL))
        return PB_GLO;
    if (ui.page == PG_OVL && !NOVICE)
        return PB_ARP;
    return PB_NONE;
}
static uint32_t pb_tab(uint32_t dm)      /* (the tab shown, as pb_list's codes) */
{
    switch (dm) {
    case PB_HOME: return home_pos();
    case PB_SEQ: return pat_tab_pos();
    case PB_ENV: return ui.tpage;
    case PB_LFO: return ui.mpage;
    case PB_GLO: return ui.page == PG_HSET ? GLO_HSET : ui.gpage;
    case PB_ARP: return ui.opage;
    }
    return 0u;
}
static uint32_t pb_side(uint32_t dm, uint32_t t)   /* (0 the first page, 1 the second) */
{
    switch (dm) {
    case PB_HOME: return home_pg(t);
    case PB_SEQ: return !MS_NEW && t >= 10u;        /* (18 Dec 2026: KICK KEYS, page 2) */
    case PB_ENV: return !MS_NEW && (t <= 1u || t >= 8u);
    case PB_LFO: return !MFX_LAY && t >= 4u;
    case PB_GLO: return t == GLO_HSET || t == 3u || t == 4u;
    case PB_ARP: return t >= 3u && t <= 6u;
    }
    return 0u;
}
static int ed_out(uint32_t dm, uint32_t t)   /* (18 Dec 2026: a tab the edition leaves out) */
{
#if LB_NOBRK                             /* (LOAF KICKER: HOME the KICKS and DISPLAY; no STEP, BUILD BRK, BRK CHAIN, BRK
                                          * MIX, CROSS) */
    return (dm == PB_HOME && t != 8u && t != 9u) || (dm == PB_SEQ && t == 3u) || (dm == PB_ENV && (t == 6u || t == 9u)) ||
           (dm == PB_LFO && t >= 5u);
#elif LB_NOKICK                          /* (LOAF BREAKER BREAK: no KICKS, KICK KEYS, CROSS) */
    return (dm == PB_HOME && t == 8u) || (dm == PB_SEQ && t == 10u) || (dm == PB_LFO && t == 6u);
#else
    (void)dm;
    (void)t;
    return 0;
#endif
}
static uint32_t pb_list(uint32_t dm, uint8_t *o)   /* (the domain's tabs in order, both pages) */
{
    uint32_t n = 0u, i;
    switch (dm) {
    case PB_HOME: {
        static const uint8_t HO[5] = {0u, 8u, 2u, 7u, 4u};   /* (PERFORM KICKS SPLIT GEN BRK SEQ
                                          * DISPLAY / SPL+ CHAOS CHS+ SHRED) */
        for (i = 0; i < 5u; i++)
            o[n++] = HO[i];
        break;
    }
    case PB_SEQ:
        if (MS_SCENE)
            o[n++] = 5u;
        for (i = 0; i < PAT_TABS; i++)
            o[n++] = PT_ORD[i];
        o[n++] = 10u;                    /* (KICK KEYS) */
        break;
    case PB_ENV:
        for (i = 0; i < NTORD; i++)
            o[n++] = TORDER[i];
        break;
#if MFX_LAY
    case PB_LFO:
        for (i = 0; i < MIX_N; i++)
            o[n++] = MIX_ORD[i];
        break;
#else
    case PB_LFO:
        for (i = 0; i < 7u; i++)
            o[n++] = (uint8_t)i;
        break;
#endif
    case PB_GLO:
        for (i = 0; i < NGLO; i++)
            o[n++] = GLO_ORD[i];
        break;
    case PB_ARP:
        for (i = 0; i < op_n(); i++)
            o[n++] = (uint8_t)op_at(i);
        break;
    }
#if LB_NOBRK || LB_NOKICK
    {
        uint32_t m = 0u;
        for (i = 0; i < n; i++)
            if (!ed_out(dm, o[i]))
                o[m++] = o[i];
        n = m;
    }
#endif
    return n;
}
static void pb_go(uint32_t dm, uint32_t t)
{
    switch (dm) {
    case PB_HOME: home_go(t); break;
    case PB_SEQ: pat_tab_go(t); break;
    case PB_ENV: ui.page = PG_TRACK; ui.tpage = (uint8_t)t; break;
    case PB_LFO: ui.page = PG_MIX; ui.mpage = (uint8_t)t; break;
    case PB_GLO: global_part(t); break;
    case PB_ARP: ui.page = PG_OVL; ui.opage = (uint8_t)t; break;
    }
    ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS | RG_WAVE;
    page_say();
}
static void pb_note(void)                /* (each frame: the tab shown, its page's place to come back to) */
{
#if LB_NOBRK                             /* (LOAF KICKER: HOME is KICKS, however it was reached) */
    if (ui.page == PG_HOME && !ui.hkick) {
        ui.hkick = 1u;
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT | RG_WAVE;
    }
#endif
    uint32_t dm = pb_dom(), t;
    if (dm >= PB_HOME && pb_split()) {
        t = pb_tab(dm);
        pb_last[dm][pb_side(dm, t)] = (uint8_t)t;
    }
}
static uint32_t pb_first(uint32_t dm, uint32_t s, uint32_t want)   /* (want if it is a tab of page s, else its first) */
{
    uint8_t o[16];
    uint32_t n = pb_list(dm, o), i;
    for (i = 0; i < n; i++)
        if (o[i] == want && pb_side(dm, want) == s)
            return want;
    for (i = 0; i < n; i++)
        if (pb_side(dm, o[i]) == s)
            return o[i];
    return o[0];
}
static void pb_turn(int32_t d)           /* SELECT: the page's own tabs, round */
{
    uint8_t o[16];
    uint32_t dm = pb_dom(), n = pb_list(dm, o), t = pb_tab(dm), s = pb_side(dm, t), i, k;
    for (i = 0; i < n && o[i] != t; i++)
        ;
    for (k = 0; k < n; k++) {
        i = (i + (d > 0 ? 1u : n - 1u)) % n;
        if (pb_side(dm, o[i]) == s)
            break;
    }
    pb_go(dm, o[i % n]);
}
static uint32_t pb_has(uint32_t dm, uint32_t s)   /* (a tab on page s: an edition may leave one page empty) */
{
    uint8_t o[16];
    uint32_t n = pb_list(dm, o), i;
    for (i = 0; i < n; i++)
        if (pb_side(dm, o[i]) == s)
            return 1u;
    return 0u;
}
static void pb_flip(void)                /* a page's button again: its other page, on the tab it was left on */
{
    uint32_t dm = pb_dom(), s;
    pb_note();
    s = pb_side(dm, pb_tab(dm)) ^ 1u;
    if ((LB_NOBRK || LB_NOKICK) && !pb_has(dm, s))   /* (an edition's page left empty: none to flip to) */
        return;
    pb_go(dm, pb_first(dm, s, pb_last[dm][s]));
    app_say(dom_name(), s ? "PAGE 2/2" : "PAGE 1/2");
}
static void pb_open(uint32_t dm, uint32_t s)   /* (from another domain: page s, on its tab of before) */
{
    pb_go(dm, pb_first(dm, s, pb_last[dm][s]));
}
static void glo_algo(int32_t d)         /* (4 Dec 2026, FLEXOR) ALGORITHM on SYSTEM: the page's element: RESET what (K4),
                                          * SCREEN SET the effect set (SCREEN FX's K1), the others their K1 */
{
    if (ui.page == PG_HSET) {            /* (6 Dec 2026, FLEXOR: "la vue 16/32 de BRK SEQ dans SYSTEM › DISPLAY": its
                                          * ALGORITHM, K1 VIEW's twin until then) */
        kkv_put(pl_v16(), (uint32_t)clamp((int32_t)kkv_view() + (d > 0 ? 1 : -1), 0, (int32_t)KKV_N - 1));   /* (19 Dec
                                          * 2026, FLEXOR: HOME › KICKS's view; BRK SEQ's 16 / 32 SEL + ALGORITHM there) */
        set_dirty = 1u;
        app_say("KICKS VIEW", KKV_NAME[kkv_view()]);
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    } else if (RST_ON)
        track_turn(3, d);
    else if (ui.gpage == 4u) {
        ui.gpage = 3u;
        global_turn(0, d);
        ui.gpage = 4u;
        ui.redraw = RG_ALL;
    } else if (ui.gpage == GP_LIGHTS)
        lights_turn(0, d);
    else if (ui.gpage == 0u)             /* (10 Dec 2026, issue #9: MIDI's ALGORITHM the notes' channel; CLOCK IN K1's
                                          * twin until then) */
        notes_ch_turn(d);
    else
        global_turn(0, d);
}
static void tempo_turn(int32_t d)        /* the tempo, 1 BPM a detent (SELECT on HOME, SEL + SELECT anywhere) */
{
    char t[16];
    if (ext_active()) {
        app_say("TEMPO", "EXT CLOCK");   /* the outside clock has the tempo */
        return;
    }
    set.tempo_x10 = (uint16_t)clamp((int32_t)set.tempo_x10 + d * 10, 400, 3000);
    changed();
    tenths_text(set.tempo_x10, t);
    app_say("BPM", t);
}
/* (24 Dec 2026, judge-builder) LB_BORROW 0: only what LFO always did: held, K1-K4 the four levels on any page, the page of before
 * back as it is let go. For every button and any key (1, fewer's) it isn't ready: a page button pressed while a white or a black
 * key is held gave its page back as it was let go (with a roll or a loop under the other hand no page could be reached), and a
 * knob turned before the button was quite up (120 ms) did the same. It needs a key pressed AFTER the button, and the button
 * down for 350 ms at least before the knob or the key */
#ifndef LB_BORROW
#define LB_BORROW 0
#endif
static uint8_t bw_b, bw_used;            /* (fewer: hold to borrow, below) */
static void enc_one(int k, int32_t d, uint32_t btn)   /* an encoder turned d (input's: SELECT, ALGORITHM, PRESETS a
                                          * detent at a time, 0.9.83) */
{
    bkm_seq++;                           /* (a detent may change a key's function: bkf_mask afresh) */
    ui.touched = 1u;
    if (bw_b && (LB_BORROW ? k != EN_SELECT : k >= EN_K1 && k <= EN_K4))
        bw_used = 1u;
    tut_heard = 0u;                  /* (LOAF BREAKER: a knob turned: heard again only after it) */
    if (k >= EN_K1 && k <= EN_K4) {  /* (LOAF BREAKER: the TUTORIAL's counts: the kick's knobs, SEL + K4) */
        if (btn & 1u << B_SEL)
            tut_sk4 += k == EN_K4 ? (uint32_t)(d < 0 ? -d : d) : 0u;
        else if (ui.page == PG_KICK)
            tut_kturn += (uint32_t)(d < 0 ? -d : d);
    }
    if (btn & 1u << B_SEL)
        ui.tap_combo = 1u;           /* (SEL + a knob is no tap) */
    if (ui.fx_hold)
        ui.fx_turned = 1u;           /* (FX + a knob: not the next part) */
    if (!(btn & 1u << B_SEL))
        ui.help = 0u;                /* (a knob closes the card) */
    if (k == EN_SELECT && btn & 1u << B_SEL) {   /* LOAF BREAKER: SEL + SELECT, on any page: the tempo (4 Dec 2026,
                                      * FLEXOR: "sel + select = bpm n'importe où"; the drums' filter until then, HOME's
                                      * K3 and a knob function still) */
        tempo_turn(d);
        return;
    }
    if (k == EN_SELECT && btn & 1u << B_HOME && home_here()) {   /* (4 Dec 2026, FLEXOR: "home + select pour
                                      * naviguer dans les onglets de home"): HOME held, SELECT HOME's tabs both ways
                                      * (SELECT alone the tempo there); its release then no next tab, no SLICES view */
        if (home_paged())
            pb_turn(d);                  /* (18 Dec 2026: the page's own tabs) */
        else
            home_go(home_next(home_pos(), d));
        ui.home_combo = 1u;
        ui.cdj_skip = 1u;
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
#if !LB_BIG
    if (k == EN_SELECT && home_here() && !rec_mod()) {   /* (19 Dec 2026, FLEXOR, the CUSTOMs: "pour changer le BPM,
                                      * ce soit SEL + Select ... la molette select va être libérée dans Home et va servir
                                      * ... à naviguer dans les différents onglets comme sur les autres"): SELECT on every
                                      * HOME tab (BRK SEQ too: its bar by ALGORITHM) HOME's tabs, as HOME held + SELECT;
                                      * the tempo SEL + SELECT, above; REC + SELECT BREAK TIME, below, as on every page
                                      * (21 Dec 2026, FLEXOR: "sur home dans les custom rec et select me font me déplacer
                                      * dans les onglets mais il faut que ça fasse break time") */
        if (home_paged())
            pb_turn(d);
        else
            home_go(home_next(home_pos(), d));
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
#endif
    if (k >= EN_K1 && k <= EN_K4 && btn & 1u << B_LFO) {   /* LOAF BREAKER: LFO + K1 the break's level, K2 the
                                      * kick's, K3 the drums', K4 (0.9.50, FLEXOR) the FX fader, on any page (the MIXER's LEVELS: the page
                                      * stays), 5 % a detent */
        uint8_t pg = ui.page, mp = ui.mpage;
        ui.page = PG_MIX;
#if MFX_LAY
        ui.mpage = 0u;
        lvl_fast = 1u;
        knob_turn(k, d);
#else
        ui.mpage = k == EN_K4 ? 1u : 0u;   /* (0.9.50, FLEXOR: K4 the FX fader, SENDS' K1) */
        lvl_fast = 1u;
        knob_turn(k == EN_K4 ? EN_K1 : k, d);
#endif
        lvl_fast = 0u;
        ui.page = pg;
        ui.mpage = mp;
        ui.lfo_hold = 2u;
        ui.redraw |= RG_FOOT | RG_BLOCKS | RG_HEAD;
        return;
    }
    if (k == EN_K1 && ui.page == PG_SEQ && btn & 1u << B_SEQ) {   /* LOAF BREAKER: SEQ held + K1: the lane a
                                      * step later or earlier, round */
        seq_rotate(d);
        seq_wait = 0u;
        clr_arm = 0u;
        return;
    }
    if (k >= EN_K1 && k <= EN_K4 && rec_mod() && !(btn & 1u << B_SEL) && !bk_knobs_held()) {
        rm_combo = 1u;                   /* (0.9.93: REC + K1-K4, REC held or locked: its REC function; none, the knob
                                          * as without REC) */
        if (reck_fn((uint32_t)(k - EN_K1))) {
            selk_turn(reck_fn((uint32_t)(k - EN_K1)) - 1u, 0, d);
            ui.redraw |= RG_FOOT;
            return;
        }
    }
    if ((k == EN_SELECT || k == EN_ALGO || k == EN_PRESET) && rec_mod() && !(btn & 1u << B_SEL)) {
        rm_combo = 1u;                   /* (1 Dec 2026: REC + SELECT / ALGORITHM / PRESETS a combo, its release no click) */
        if (k == EN_ALGO) {              /* (1 Dec 2026, FLEXOR: "ok pour rec plus algorithme"; BREAK TIME there on 4 Dec
                                          * only, then back, FLEXOR: "plus de raccourci qui me permet de changer de break
                                          * pattern en live"): REC + ALGORITHM, on any page, BRK SEQ's pattern, BP1-BP16
                                          * then its presets, round, at the bar's end while playing (as BRK SEQ's
                                          * PRESETS; in a build, at the drop) */
            poly_preset_turn(d);
            return;
        }
        if (LB_HANDS && k == EN_PRESET) {   /* (24 Dec 2026, evo/design/hands.md: SEL picks the sound, REC the rhythm: REC +
                                          * PRESETS, on any page, the pattern) */
            pattern_pick(d);
            return;
        }
        if (k == EN_SELECT) {            /* (4 Dec 2026, FLEXOR: REC + SELECT, on any page, BREAK TIME, right HALF then
                                          * HALF FAST, left NORMAL; REC + ALGORITHM's for a day) */
            hset_turn(3, d);
            return;
        }
    }
    if (k >= EN_K1 && k <= EN_K4 && btn & 1u << B_SEL && !bk_knobs_held()) {   /* LOAF BREAKER: SEL + K1 DUCK, K2 TERROR 2, K3 COMP
                                      * (was LIMIT), K4 TERROR, on any page: its amount (its settings: ENV's KNOB) */
        selk_turn(selk_fn((uint32_t)(k - EN_K1)), 0, d);
        if (!LB_CUT_MOTION)
            mo_rec((uint32_t)(k - EN_K1));   /* (0.9.85: MOTION's REC on, playing: written into the pattern's motion) */
        ui.redraw |= RG_FOOT;        /* (the foot shows them: SEL held or locked) */
        return;
    }
    if (k == EN_SELECT && !NOVICE && (ui.page == PG_KICK || KEQ_PG || IS_KFX())) {
        if (!LB_CUT_DRUMS && ((d > 0 && ui.ksect % KSECTS == KSECTS - 1u) || (d < 0 && ui.ksect % KSECTS == 0u))) {
            ui.einst = d > 0 ? DR_SNARE : DR_CLAP;   /* (29 Nov 2026, FLEXOR: "quand je vais tout à droite et que je
                                      * passe du dernier un cran vers la droite, ça aille en fait sur le snare ... ensuite
                                      * le hi-hat et le clap de la même façon": past the KICK's last tab, the SNARE's
                                      * first; before its first, the CLAP's last) */
            ui.pvoice = (uint8_t)(ui.einst - 1u);
            perc_pg_set(PSECT_PG0[d > 0 ? 0u : psects() - 1u]);
            edit_open();
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
            return;
        }
        kick_sect_turn(d);           /* LOAF BREAKER (0.264, FLEXOR): EXPERT's KICK menu, SELECT the tabs at the top
                                      * (its sections), ALGORITHM those at the bottom (its parts); the drums: SEL +
                                      * EDIT */
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && !NOVICE && IS_PERC) {   /* (29 Nov 2026, FLEXOR: EXPERT's drums as the KICK
                                      * menu, SELECT their sections; EDIT the next drum) */
        uint32_t sc = psect_cur();
        if ((d > 0 && sc == psects() - 1u) || (d < 0 && sc == 0u)) {   /* (past a drum's last tab, the next sound's
                                      * first: SNARE HAT CLAP KICK round; before its first, the one before's last) */
            uint32_t e = ui.einst >= DR_SNARE && ui.einst < NDRUMS ? ui.einst : DR_SNARE;
            e = d > 0 ? (e + 1u) % NDRUMS : e - 1u;
            if (!e) {
                ui.einst = 0u;
                ui.ksect = (uint8_t)(d > 0 ? 0u : KSECTS - 1u);
                kick_open();
                page_say();
            } else {
                ui.einst = (uint8_t)e;
                ui.pvoice = (uint8_t)(e - 1u);
                perc_pg_set(PSECT_PG0[d > 0 ? 0u : psects() - 1u]);
                edit_open();
            }
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
            return;
        }
        perc_sect_turn(d);
        return;
    }
    if (k == EN_SELECT && (ui.page == PG_KICK || IS_PERC) &&
        (NOVICE || (ui.page == PG_KICK && !KCLS_R) || (IS_PERC && PBIG_R))) {   /* (BEGINNER:
                                      * either view, 0.230) */
        if (!NOVICE && IS_PERC)   /* (0.264, FLEXOR: EXPERT's drums, SELECT their tabs at the top,
                                      * SNARE, HAT, CLAP round; the KICK: SEL + EDIT) */
            ui.einst = (uint8_t)(1u + (ui.einst + (d > 0 ? 0u : 1u)) % (NDRUMS - 1u));
        else
        ui.einst = (uint8_t)((ui.einst + (d > 0 ? 1u : NDRUMS - 1u)) % NDRUMS);   /* LOAF BREAKER: the big view:
                                      * SELECT goes from drum to drum (the KICK, SNARE, HAT, CLAP), each in
                                      * it (not the tempo here) */
        if (ui.einst)
            edit_open();
        else
            kick_open();
        ui.redraw |= RG_BLOCKS | RG_FOOT;
        return;
    }
    if (!MS_NEW && k == EN_SELECT && ui.page == PG_SEQ && ui.seqv == SV_KK) {   /* (18 Dec 2026: KICK KEYS, page 2's one tab:
                                      * the key edited, as ALGORITHM) */
        kk_key_turn(d);
        return;
    }
    if (k == EN_SELECT && home_paged() && pb_dom() > PB_HOME) {   /* (18 Dec 2026: the page's own tabs, round; HOME's
                                      * SELECT the tempo, BRK SEQ's the bar, as ever) */
        pb_turn(d);
        return;
    }
    if (k == EN_SELECT && ui.page == PG_FX && !IS_KFX()) {   /* LOAF BREAKER (0.9.2, FLEXOR): EFFECTS, SELECT the
                                      * slots (the tabs at the top), ALGORITHM their parts (MAIN, MORE, MOD) */
        if (sp_tab || (d > 0 ? fx_foc() + 1u >= fx_nslots() : !fx_foc())) {   /* (PROTOTYPE: SPACE after the last
                                      * slot, before the first: round) */
            if (sp_tab)
                ui.fx_focus = (uint8_t)(d > 0 ? 0u : fx_nslots() - 1u);
            sp_tab = !sp_tab;
            if (sp_tab)
                app_say("EFFECTS", "SPACE");
            else
                page_say();
            ui.redraw = RG_ALL;
            return;
        }
        fx_algo(d, 0u);
        return;
    }
    if (k == EN_SELECT && ui.page == PG_TRACK) {   /* (0.9.2, FLEXOR: SONG, SELECT its tabs; the tempo: HOME) */
        track_tab_turn(d);
        return;
    }
    if (k == EN_SELECT && ui.page == PG_SEQ) {   /* (0.9.31, FLEXOR: PATTERN, SELECT its views: FULL, DRUMS,
                                      * SETTINGS; ALGORITHM the lanes) */
        seq_view_turn(d);
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && ui.page == PG_GLOBAL && ui.gpage == GP_FILL) {   /* (GROOVE: PATTERN's tabs, 3 Dec 2026) */
        seq_view_turn(d);
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && ui.page == PG_MIX) {   /* (0.9.2, FLEXOR: MIX, SELECT its tabs: LEVELS, SENDS, MASTER,
                                      * DYNAMICS; BEGINNER the first two) */
#if MFX_LAY
        uint32_t n = NOVICE ? 2u : MIX_N;
        ui.mpage = MIX_ORD[(mix_pos() % n + (d > 0 ? 1u : n - 1u)) % n];
#else
        uint32_t n = NOVICE ? 2u : 7u;   /* (0.9.97: FILTERS, the fifth; 5 Dec 2026: BRK MIX, the sixth, CROSS) */
        ui.mpage = (uint8_t)((ui.mpage % n + (d > 0 ? 1u : n - 1u)) % n);
#endif
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
    if (k == EN_SELECT && ((ui.page == PG_GLOBAL && ui.gpage != GP_FILL) ||
                           (ui.page == PG_HSET && !ui.hdisp))) {   /* (HOME's DISPLAY: the tempo, as HOME) */   /* (0.9.2,
                                      * FLEXOR: SYSTEM, SELECT its parts: MIDI, SETUP, EFFECTS, FX SET, RESET) */
        global_part(glo_next(d));
        return;
    }
    if (k == EN_SELECT && ui.page == PG_OVL && !NOVICE) {   /* (0.9.2, FLEXOR: OVERLAY, SELECT its tabs) */
        uint32_t n = op_n(), o;
        for (o = 0; o < n && op_at(o) != ui.opage; o++)
            ;
        ui.opage = (uint8_t)op_at((o + (d > 0 ? 1u : n - 1u)) % n);   /* (0.9.93: REC BLK and REC ASN after SEL BLK, REC MODE
                                          * BLACK KEYS only) */   /* (0.9.86: M SET, the seventh) */   /* (0.9.85: ASSIGN, then MOTION; 0.9.86 HOME K4 between) */   /* (0.9.52, FLEXOR: both ways; 0.9.71 SEL WHITE
                                      * and KITS gone: ARP, BLACK, SEL BLACK) */
        page_say();
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        return;
    }
    if (k == EN_SELECT && PL_PAGE && !NOVICE
#if LB_BIG
        && lb_hw_sel                     /* (the VST: its own SELECT is HOME's tabs; the FM-1's in controller mode the bar) */
#endif
       ) {                               /* (4 Dec 2026, FLEXOR's pick: SELECT on BRK SEQ, the bar, the lane kept; the
                                          * tempo is SEL + SELECT there as on every page) */
        poly_bar_turn(d);
        return;
    }
#if LB_BIG
    if (k == EN_SELECT && lb_hw_sel)   /* (0.9.79, FLEXOR: "SELECT change le tempo en mode contrôleur": the FM-1's
                                      * own SELECT, the VST played from it: as on the FM-1, the tempo; let go by input's
                                      * loop once all its detents are in, 0.9.83) */
        ;
    else {
    if (k == EN_SELECT && HOME_PG(ui.page)) {   /* (the VST, 24 Nov 2026, FLEXOR: "certaines commandes ... montent
                                      * le BPM": its tabs and arrows turn SELECT; HOME's tabs then, never the tempo,
                                      * which has its own control in the VST's header: lb_tempo) */
        home_go(home_next(home_pos(), d));   /* (HOME's tabs in their order, home_pos) */
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS;
        page_say();
        return;
    }
    if (k == EN_SELECT)              /* (anywhere else: nothing; the tempo is the header's) */
        return;
    }
#endif
    if (k == EN_SELECT) {            /* tempo: 1 BPM a detent (SEL + SELECT: the same, any page, above) */
        tempo_turn(d);
    } else if (k == EN_ALGO) {       /* what the page edits; on HOME, ARP, MIXER (and SEL held: anywhere) the break */
        if (ui.page == PG_FX && btn & 1u << B_FX)
            fx_algo(d, 1u);          /* FX held: the slot moves along the chain */
        else if (btn & 1u << B_SEL && ui.page == PG_HSET) {   /* (19 Dec 2026: SYSTEM › DISPLAY, BRK SEQ's 16 / 32,
                                      * its ALGORITHM's until then: ALGORITHM is HOME › KICKS's view) */
            kkv_put(d > 0, kkv_view());
            set_dirty = 1u;
            app_say("BRK SEQ VIEW", pl_v16() ? "16 STEPS" : "32 STEPS");
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (btn & 1u << B_SEL)
            break_turn(d);           /* (4 Dec 2026, FLEXOR: SEL + ALGORITHM the break on every page; BREAK TIME, there
                                      * where ALGORITHM alone was the break since 0.9.26, REC + ALGORITHM's now) */
        else if (ui.page == PG_CHAOS && ui.chpg == 3u && !NOVICE)
            poly_row_turn(d);        /* (30 Nov 2026: POLY, ALGORITHM the row, KICK SNARE HAT MIX) */
        else if (ui.page == PG_OVL && !ui.opage)
            ovl_step(d);             /* (0.9.52, FLEXOR: ARP, ALGORITHM the 16 effects in order; SEL + ALGORITHM
                                      * the break there) */
        else if (ui.page == PG_OVL && ui.opage == 6u)
            ;                        /* (0.9.86: M SET, nothing) */
        else if (!LB_CUT_MOTION && ui.page == PG_OVL && ui.opage == 5u)
            mo_turn(2, d);
        else if (ui.page == PG_OVL && ui.opage == 4u)
            hk_fam_turn(d);          /* (0.9.86: HOME K4, ALGORITHM a family on) */
        else if (ui.page == PG_OVL && (ui.opage == 3u || ui.opage == 8u)) {
            as_rec = ui.opage == 8u;     /* (0.9.93: REC ASN alike) */
            as_fam_turn(d);
        }          /* (0.9.86: ASSIGN, ALGORITHM the knob touched last a family on) */           /* (0.9.85: MOTION, ALGORITHM the lane, as K3) */
        else if (ui.page == PG_OVL && ui.opage >= 1u)
            bk_turn(1, d);           /* (0.9.26, FLEXOR: ARP › BLACK KEYS, ALGORITHM the key, as K2) */
        else if (ui.page == PG_TRACK && ui.tpage == 2u) {   /* PROTOTYPE: DROP's parts */
            static const char *const PN[3] = {"BUILD", "AFTER", "SOUND"};
            dp_part = (uint8_t)((dp_part + (d > 0 ? 1u : 2u)) % 3u);
            app_say("DROP", PN[dp_part]);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (!MS_NOCHAIN && ui.page == PG_TRACK && ui.tpage >= 8u)
            chain_algo(d);           /* (8 Dec 2026: CHAIN, BRK CHAIN, the places in turn) */
        else if (!LB_CUSTOM && !MS_NOTRK && ui.page == PG_TRACK && ui.tpage == 0u)
            track_turn(-1, d);       /* LOAF BREAKER: ENV's TRACKS: the item (the break: SEL + ALGORITHM; K1 the
                                      * item's kick) */
        else if (0)   /* LOAF BREAKER: SOUNDS' BREAK: the break */
            break_turn(d);
        else if (ui.page == PG_GLOBAL && ui.gpage == GP_FILL) {   /* PATTERN's GROOVE: back to SEQ's lanes (left:
                                      * the last) */
            ui.page = PG_SEQ;
            ui.seq_manual = 1u;
            ui.seq_lane = (uint8_t)(d > 0 ? SL_BREAK1 : seq_last_lane());
            ui.seq_brk = 0u;
            if (!lane_ok(ui.seq_lane))
                seq_lane_step(1);
            page_say();
            ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_GLOBAL || ui.page == PG_HSET)   /* SYSTEM (4 Dec 2026, FLEXOR: "l'élément de la page";
                                      * its parts before, as SELECT): RESET what (K4), SCREEN SET the effect set, the
                                      * others their K1 (MIDI the notes' channel since 10 Dec 2026, SETUP SKIN, DISPLAY VIEW, SCREEN FX the effect,
                                      * LIGHTS GLOW) */
            glo_algo(d);
        else if (ui.page == PG_KICK) {    /* LOAF BREAKER: the KICK menu: the next part of its section */
            kick_sect_step(d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_SEQ && ui.seqv == SV_KK)   /* (18 Dec 2026: KICK KEYS, the key edited) */
            kk_key_turn(d);
        else if (ui.page == PG_SEQ && ui.seqv == SV_STEP)   /* (STEP: the step written next) */
            step_turn(0, d);
        else if (ui.page == PG_SEQ) {   /* SEQ: the lane its keys edit */
            ui.seq_manual = 1u;      /* (LOAF BREAKER: picked: not following the bar playing, until stopped) */
            seq_lane_step(d);        /* (0.9.31, FLEXOR: every lane, top to bottom, round) */
            page_say();
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (KEQ_PG) {   /* (the KICK menu's EQ: MORE's next part; FX1, FX2: their own parts, as the
                                      * FX page's, below; 0.9.29, FLEXOR) */
            kick_sect_step(d);
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (IS_PERC) {   /* the snare or the hat: SOUND or SHAPE (LOAF BREAKER: MORE; BEGINNER:
                                      * its one page) */
            perc_algo(d);            /* (every part in turn: PRESET (EXPERT), SOUND, SHAPE, SPACE, the snare's LAB) */
            page_say();
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        } else if (ui.page == PG_FX)
            fx_part_turn(d);         /* (0.9.2: the slot's parts; SELECT the slots) */
        else {                     /* the next or previous break */
            break_turn(d);
        }
    } else if (k == EN_PRESET && (ui.page == PG_KICK || KEQ_PG || IS_KFX())) {
        if (IS_KFX() && !(btn & 1u << B_SEL))   /* (0.9.29, FLEXOR: FX1, FX2, PRESETS the effects alone; SEL +
                                      * PRESETS the kick there) */
            fx_type_turn(d);
        else if (IS_KFX() || (KEQ_PG && btn & 1u << B_SEL))
            kick_mem_turn(d);
        else if (KEQ_PG)
            ;                        /* (0.9.29, FLEXOR: EQ B, EQ S, PRESETS nothing, SEL + PRESETS the kick) */
        else if (ui.page == PG_KICK && (KPQ(KP_KNOBS) || KPQ(KP_STYLE) || KPQ(KP_KSET))) {
            if (btn & 1u << B_SEL)   /* (0.9.66, FLEXOR: "dans KNOBS, PRESETS sert à défiler les presets de knobs":
                                      * KNOBS and ASSIGN, PRESETS the knobs' styles and PRESET 1-4, K1-K4 SET that
                                      * knob's function; SEL + PRESETS the kick there, as FX1 and FX2) */
                kick_mem_turn(d);
            else if (KPQ(KP_KSET))
                selk_assign_k(ui.kks, d);
            else
                kstyle_turn(d);
        } else if (!(btn & 1u << B_SEL))   /* (LOAF BREAKER, 0.9.26, FLEXOR: in the KICK menu, PRESETS the kick on every
                                      * other page) */
            kick_mem_turn(d);
        else
            pattern_pick(d);
        ui.redraw |= RG_FOOT;
    } else if (k == EN_PRESET && btn & 1u << B_SEL) {
        kick_mem_turn(d);            /* (4 Dec 2026, FLEXOR: SEL + PRESETS the kick, KICK 1-20, on every page but the
                                      * KICK menu, where PRESETS alone is the kick and SEL + PRESETS the pattern, above;
                                      * the pattern on the drums, EFFECTS, SONG, SETUP and SCREEN FX until then) */
        ui.redraw |= RG_FOOT;
    }
    else if (k == EN_PRESET && ui.page == PG_CHAOS)   /* (0.9.95: CHAOS's styles; CHAOS+'s PRINT) */
        chaos_preset_turn(d);
    else if (k == EN_PRESET && ui.page == PG_SPLIT)   /* (8 Dec 2026: DISPO or the GRID on the keys) */
        ui.spbar ^= 1u;
    else if (k == EN_PRESET && ui.page == PG_FX)
        fx_type_turn(d);   /* the focused slot's effect (LOAF
                                      * BREAKER: BEGINNER, a whole scene) */
    else if (k == EN_PRESET && ui.page == PG_OVL && ui.opage == 3u) {
        kstyle_turn(d);              /* (0.9.85: ARP › ASSIGN, PRESETS the styles and PRESET 1-4, as KICK › MORE › ASSIGN) */
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    else if (k == EN_PRESET && IS_PERC)   /* LOAF BREAKER: the snare's, hat's or clap's memories */
        perc_kit_turn(d);
    else if (k == EN_PRESET && ui.page == PG_KICK) {   /* LOAF BREAKER: the kick memories; on KNOBS' K1 SET ..
                                      * K4 SET: that knob's function (as ENV KNOB's PRESETS) */
        if (KPQ(KP_KSET))
            selk_assign_k(ui.kks, d);
        else if (KPQ(KP_STYLE))
            kstyle_turn(d);          /* (KNOBS' STYLE: a style, the four knobs at once) */
        else
            kick_mem_turn(d);
    } else if (k == EN_PRESET && ui.page == PG_TRACK && ui.tpage == 2u) {   /* PROTOTYPE: the drop, 1-8 */
        char t[4];
        drop_go((drop_sel() + (d > 0 ? 1u : NDROPS - 1u)) % NDROPS);
        set_dirty = 1u;
        int_text((int32_t)drop_sel() + 1, t);
        app_say("DROP", t);
    } else if (!LB_CUSTOM && !MS_NOTRK && k == EN_PRESET && ui.page == PG_TRACK && ui.tpage < 2u)
        track_pick(d);               /* LOAF BREAKER: ENV: the track */
    else if (k == EN_PRESET && ui.page == PG_HSET)
        strip_turn(d);               /* (0.9.70, FLEXOR: SYSTEM › DISPLAY, the strip's style) */
    else if (k == EN_PRESET && ui.page == PG_GLOBAL && ui.gpage == 2u)
        ;                /* (30 Nov 2026: SETUP PRESETS 2ND CORE; the skin, as K1, until then) */
    else if (k == EN_PRESET && ui.page == PG_GLOBAL && ui.gpage == 0u && !ui.rst_ask)
        notes_in_turn(d);            /* (0.9.64, FLEXOR: SYSTEM › MIDI, NOTES IN) */           /* (SETUP: PRESETS the skin, as K1; 0.9.26, FLEXOR: WAVE ZOOM before) */
    else if (k == EN_PRESET)
        pattern_pick(d);             /* elsewhere: the pattern */
    else if (ui.x2_focus && k == EN_K1) {   /* (0.9.48: X2 held, K1: its LATCH, right on, left off; 0.9.55 X4, TRI) */
        uint8_t lb = (uint8_t)(8u << ((ui.x2_focus - 1u) % 3u));
        set.half_mt_off = (uint8_t)(d > 0 ? set.half_mt_off & ~lb : set.half_mt_off | lb);
        if (d > 0) {
            kick_x2 = (uint8_t)(kick_x2 | 1u << ((ui.x2_focus - 1u) % 3u));
            x2_solo((ui.x2_focus - 1u) % 3u);
        }
        set_dirty = 1u;
        app_say(ui.x2_focus == 1u ? "X2 LATCH" : ui.x2_focus == 2u ? "X4 LATCH" : "TRI LATCH", d > 0 ? "ON" : "OFF");
        ui.redraw |= RG_FOOT;
#if LB_KM2
    } else if (ui.x2_focus && k == EN_K2) {   /* (22 Dec 2026: X2, X4 or TRI held, K2: ROLL SUB) */
        k2_turn(K2_ROLL, d);
#endif
    } else if (ui.kil_focus && k == EN_K1) {   /* LOAF BREAKER: KIL held, K1: its LATCH, right on (held now: it
                                      * stays quiet), left off */
        set.half_mt_off = (uint8_t)(d > 0 ? set.half_mt_off | 4u : set.half_mt_off & ~4u);
        if (d > 0)
            kick_hold = 1u;
        set_dirty = 1u;
        app_say("KIL LATCH", d > 0 ? "ON" : "OFF");
        ui.redraw |= RG_FOOT;
    } else if (ui.kil_focus && k == EN_K2) {   /* (0.9.85: KIL held, K2: what it quiets, KICKS / DRUMS / ALL) */
        if (!MFX_NOKILW) kil_what_turn(d);
    } else if (ui.kil_focus && k == EN_K3) {   /* (5 Dec 2026, FLEXOR: KIL held, K3 LINK FX OFF / ON) */
        if (!MFX_NOKLINK) kil_lfx_turn(d);
    } else if (ui.kil_focus && k == EN_K4) {   /* (3 Dec 2026: KIL held, K4: LINK TO OFF / FX1-FX4; K3 the page's,
                                      * FLEXOR: "garder le filtre dj de k3 sur les touches noires le plus souvent possible") */
        if (!MFX_NOKLINK) kil_link_turn(d);
    } else if (k16_down && k != EN_K3) { /* (18 Dec 2026: HOME › KICKS's key 16 held: TIMING, REPEAT, PITCH) */
        k16_turn((uint32_t)(k - EN_K1), d);
    } else if (key_tuned() >= 0 && !NOVICE) {   /* a white key held: K1-K4 tune its loop (5 Dec 2026: BEGINNER,
                                      * the page's knobs as if no key were held, never a blank) */
        key_knob_turn(key_tuned(), k - EN_K1, d);
    } else if (ui.pad_focus >= 0 && pad_knob_name(ui.pad_focus, k - EN_K1))   /* a pad held: K1-K4 tune it (LOAF
                                      * BREAKER, 0.232: BEGINNER too); (1 Dec 2026, FLEXOR: "plutôt que mettre une case
                                      * vide") a knob it leaves empty stays the page's, below */
        pad_knob_turn(ui.pad_focus, k - EN_K1, d);
    else
        knob_turn(k, d);
}
static void input(void)
{
    uint32_t keys = plat_keys(), btn = plat_buttons(), now = plat_ms(), i, sel_now = btn >> B_SEL & 1u;
    uint32_t raw;                        /* (0.9.50: the keys as pressed; keys without SEL WHITE's held) */
    uint32_t kdn, kup, bdn, lus = 0u;    /* (lus: KICK › MORE › LEVEL's MATCH ALL stopped by this pass, its kick + 1) */
    bkm_seq++;                           /* (9 Dec 2026: the keys' functions afresh this frame: bkf_mask) */
    pb_note();                           /* (18 Dec 2026: the tab shown, its page's place) */
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the keys go to the VST) */
        ctl_input();
        return;
    }
    if (ui.sel_lock) {                   /* LOAF BREAKER: SEL locked (SEL x2): it counts as held, lit, until
                                          * pressed again (that press no click) */
        if (sel_now && !ui.sel_raw) {
            ui.sel_lock = 0u;
            ui.tap_pend = 0u;            /* (LOAF BREAKER, 0.258: locking looked like a press: freed, no click, no
                                          * card) */
            app_say("SEL", "FREE");
        } else
            btn |= 1u << B_SEL;
    }
    {                                    /* (0.9.58, FLEXOR: REC as a black key: its bit among the keys, no REC press;
                                          * 0.9.70, FLEXOR: when it has a function on BLACK, or a SEL function and SEL is
                                          * held or locked as it goes down, or on ARP's BLACK tabs to pick it; else it
                                          * records; decided as it goes down, kept until it is let go) */
        static uint8_t rk_held, rk_mod;
        if (btn >> B_REC & 1u) {
            if (!rk_held) {
                rk_held = 1u;
                rk_mod = (uint8_t)(rec_bk() && !sel_now);   /* (0.9.94: SEL locked, not held: REC still as
                                          * SEL, so REC x2 there locks REC and frees SEL) */   /* (0.9.93: REC MODE BLACK KEYS, REC
                                          * as SEL; SEL + REC as ever: the clear, an effect back to its start) */
                if (rk_mod && rm_lock) {
                    rm_lock = 0u;
                    rm_free = 1u;        /* (that press frees it, no click) */
                    app_say("REC", "FREE");
                } else if (rk_mod) {
                    rm_free = rm_combo = 0u;
                    rm_t = now;
                    if (ui.sel_lock) {   /* (0.9.94, FLEXOR: "les deux ne peuvent pas se croiser": REC pressed frees
                                          * a locked SEL, and is REC from there) */
                        ui.sel_lock = 0u;
                        ui.tap_pend = 0u;
                        btn &= ~(1u << B_SEL);
                        app_say("SEL", "FREE");
                    }
                }
                rm_hold = rk_mod;
            }
            if (rk_mod)
                btn &= ~(1u << B_REC);   /* (it records no more: REC alone nothing, FLEXOR) */
        } else {
            if (rk_mod && !rm_free && !rm_combo && now - rm_t < 400u) {   /* (up alone, a click: two within 400 ms,
                                          * locked) */
                rm_clicks = (uint8_t)(now - rm_click_t < 400u && rm_clicks ? rm_clicks + 1u : 1u);
                rm_click_t = now;
                if (rm_clicks >= 2u) {
                    rm_clicks = 0u;
                    rm_lock = 1u;
                    ui.sel_lock = 0u;    /* (0.9.94: SEL freed, one locked at a time) */
                    app_say("REC", "LOCKED: PRESS TO FREE");
                }
            }
            rk_held = rk_mod = rm_hold = 0u;
        }
        if (!rec_bk())
            rm_lock = 0u;
        else if (sel_now && !ui.sel_raw && (rm_lock || rm_hold)) {   /* (0.9.94, FLEXOR: SEL pressed frees REC,
                                          * locked or held: SEL from there; REC still held does nothing, no click) */
            rm_lock = rm_hold = 0u;
            rm_free = 1u;
            app_say("REC", "FREE");
        }
    }
    {                                    /* (2 Dec 2026, FLEXOR: "pour sel + octaves et rec + octaves": OCT- / OCT+ pressed
                                          * with SEL (held or locked) or REC (REC MODE BLACK KEYS) and a function given
                                          * there (ARP › SEL BLK / REC BLK, left of key 1): a black key, 11 / 12, among the
                                          * keys at OCT_KBIT, held until let go; the pitch untouched. Nothing given: as
                                          * ever) */
        static uint8_t oct_prev, oct_v;
        uint32_t o, raw_o = 0u;
        for (o = 0; o < 2u; o++) {
            uint32_t b = o ? B_OCTUP : B_OCTDN, h = btn >> b & 1u;
            raw_o |= h << o;
            if (ui.page == PG_OVL && BK_SL_PAGE) {   /* (5 Dec 2026, FLEXOR: "que les octaves fonctionnent de la même façon
                                          * sur sel black et rec"): on ARP › SEL BLK / REC BLK, OCT- / OCT+ pick themselves,
                                          * as a black key there does; the pitch and their functions untouched */
                if (h && !(oct_prev >> o & 1u)) {
                    ui.bk_sel = (uint8_t)(11u + o);
                    bk_say();
                    ui.redraw |= RG_BLOCKS | RG_FOOT;
                }
                oct_v &= (uint8_t)~(1u << o);
                btn &= ~(1u << b);
                continue;
            }
            if (h && !(oct_prev >> o & 1u)) {
                bk_sel_dn &= (uint16_t)~(1u << (11u + o));
                bk_rec_dn &= (uint16_t)~(1u << (11u + o));
                if (btn & 1u << B_SEL && selb_fn(11u + o)) {
                    oct_v |= (uint8_t)(1u << o);
                    bk_sel_dn |= (uint16_t)(1u << (11u + o));
                    ui.tap_combo = 1u;   /* (no SEL click) */
                } else if (rec_mod() && recb_fn(11u + o)) {
                    oct_v |= (uint8_t)(1u << o);
                    bk_rec_dn |= (uint16_t)(1u << (11u + o));
                    rm_combo = 1u;
                }
            }
            if (!h)
                oct_v &= (uint8_t)~(1u << o);
            if (oct_v >> o & 1u) {
                keys |= 1u << (OCT_KBIT + o);
                btn &= ~(1u << b);
            }
        }
        oct_prev = (uint8_t)raw_o;
    }
    if (sel_now && !ui.sel_raw)
        ui.sel_t = now;                  /* (LOAF BREAKER: SEL down: held a moment, the foot shows its knobs) */
    ui.sel_raw = (uint8_t)sel_now;
    kdn = keys & ~ui.keys;
    kup = ui.keys & ~keys;
    bdn = btn & ~ui.btn;
#if LB_AG
    if (kdn | bdn)
        ag.t = now;                      /* (23 Dec 2026: LEVEL hears the kicks in silence once nothing is touched) */
#endif
    if (LUALL_R && (kdn || bdn)) {        /* (18 Dec 2026: KICK › MORE › LEVEL's MATCH ALL on a kick of its own: a press
                                          * stops it first, back on the player's kick, which the press then acts on) */
        lus = LUALL_R;
        lu_all_stop();
    }
    for (i = 0; i < 16u; i++)            /* (LOAF BREAKER: the TUTORIAL's counts: white keys, black keys) */
        tut_wk += kdn >> WK[i] & 1u;
    for (i = 0; i < 11u; i++)
        if (kdn >> BK[i] & 1u) {
            tut_pads |= 1u << i;
            tut_padn++;
        }
    int k;
    if (keys != ui.keys || btn != ui.btn)
        ui.touched = 1u;                 /* (read here too between frames: app_input_only) */
    if (ui.lobo_t) {                     /* RESET ALL's screen up: a press only ends it (app_frame) */
        for (i = 0; i < 16u; i++)        /* (but what is let go is let go: no key loop or pad left on) */
            if (kup >> WK[i] & 1u)
                brk_key((int)i, 0);
        for (i = 0; i < BRK_NPADS; i++)
            if ((kup & PAD_BIT(i)))
                brk_pad((int)i, 0);
        for (k = 0; k < NE; k++)
            if (plat_enc(k))
                ui.touched = 1u;
        ui.home_hold = ui.fx_hold = ui.tap_pend = ui.env_hold = ui.lfo_hold = 0u;
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    if (news_up()) {                     /* (18 Dec 2026: WHAT'S NEW, any press lets it go, nothing else) */
        for (k = 0; k < NE; k++)
            (void)plat_enc(k);
        if (bdn || kdn)
            news_done();
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    if (0 && set.tut == TUT_ASK) {            /* LOAF BREAKER (0.229): the mode asked first (tutor.c): nothing else meanwhile */
        int32_t d = 0;
        for (k = 0; k < NE; k++)
            d += plat_enc(k);
        if (!ui.intro)
            ask_input(kdn, bdn, d);
        ui.keys = keys;
        ui.btn = btn;
        return;
    }
    if (tut_on() && (bdn & TUT_NAV & ~tut_btn_ok())) {   /* LOAF BREAKER (0.249): the TUTORIAL, a page button the
                                          * step doesn't ask for: held back (GLO quits) */
        bdn &= ~(TUT_NAV & ~tut_btn_ok());
        if (tut_stray < 255u)
            tut_stray++;
        app_say("FOLLOW THE STEP", tut_stray >= 2u ? "OR GLO: QUIT TUTORIAL" : "TUTORIAL");   /* (18 Dec 2026: the
                                          * second, the way out) */
    }
    raw = keys;
    for (i = 0; i < 16u; i++)            /* (0.9.56, FLEXOR: SEL + a white key: the key as without SEL, and SEL let go
                                          * after it no click, no card; SEL WHITE's shortcuts gone in 0.9.71, FLEXOR) */
        if (kdn & 1u << WK[i] && btn & 1u << B_SEL && !drum_hear_key(i))
            ui.tap_combo = 1u;
    ovl_keys(keys, kdn);                 /* the OVERLAY page's white keys (and the latched ones, any page) */
    for (i = 0; i < 16u; i++) {          /* white keys: slices, or a page's own */
        if (ui.page == PG_OVL)
            continue;
        if (kick_keys_page()) {          /* (18 Dec 2026, issue #10: HOME › KICKS's keys) */
            if (kdn >> WK[i] & 1u) {
                if (sel_now && i < 15u)
                    kk_take(i);
                else if (i == 15u && !(ui.rec && playing_now())) {   /* (key 16: the kick once, on its TIMING, its PITCH;
                                          * REC playing: written into the lane as ever) */
                    k16_n++;
                    app_say("KICK", !playing_now() || !(k16_cfg() & 3u) ? "ONE SHOT" :
                            (k16_cfg() & 3u) == 1u ? "ONE SHOT ON 1/16" : (k16_cfg() & 3u) == 2u ? "ONE SHOT ON 1/8" :
                            "ONE SHOT ON THE BEAT");
                    ui.aud_t = now;
                    ui.aud_d = 0u;
                    ui.redraw |= RG_BLOCKS;
                } else if (kk_mode == 4u && i < 15u) {   /* (18 Dec 2026, CHAIN: the key joins the chain, or leaves it) */
                    uint32_t j, f = KK_CN;
                    for (j = 0; j < kk_cn; j++)
                        if (kk_chn[j] == (int8_t)i)
                            f = j;
                    if (f < KK_CN) {
                        for (j = f; j + 1u < kk_cn; j++)
                            kk_chn[j] = kk_chn[j + 1u];
                        kk_cn--;
                        app_say("CHAIN", kk_cn ? "KEY OUT" : "EMPTY");
                    } else if (kk_cn < KK_CN) {
                        kk_chn[kk_cn++] = (int8_t)i;
                        app_say(kk_cn == 1u ? "CHAIN FROM" : "CHAIN THEN", kr_name_s(i));
                    } else
                        app_say("CHAIN", "FULL: 4 KEYS");
                    ui.redraw |= RG_BLOCKS;
                } else if (i == 15u || !playing_now()) {
                    midi_drum(DR_KICK);
                    app_say("KICK", i == 15u ? "ONE SHOT" : kr_name_s(i));
                    ui.aud_t = now;      /* (its card lit, as the keys stopped) */
                    ui.aud_d = 0u;
                    ui.redraw |= RG_BLOCKS;
                } else if (kk_lat) {     /* (18 Dec 2026, LATCH: the key latches, the same again unlatches) */
                    kr_lat = (int8_t)(kr_lat == (int8_t)i ? -1 : (int8_t)i);
                    app_say(kr_lat < 0 ? "KICKS" : "KICKS LATCHED", kr_lat < 0 ? "UNLATCHED" : kr_name_s(i));
                    ui.redraw |= RG_BLOCKS;
                } else {
                    kr_key = (int8_t)i;
                    app_say("KICKS", kr_name_s(i));
                }
            }
            continue;
        }
        if (drum_hear_key(i)) {          /* LOAF BREAKER: the KICK menu (big or classic, its EQ and FX parts too) and the
                                          * drums' pages (big or classic), stopped: keys 1-5 play the KICK, SNARE, HAT,
                                          * CLAP once each (to hear them); playing, they play slices as ever */
            if (kdn >> WK[i] & 1u) {
                midi_drum(i);
                tut_heard |= (uint8_t)(1u << i);   /* (the TUTORIAL's: heard, stopped) */
                tut_drs |= (uint8_t)(1u << i);
                if (!(ui.page == PG_KICK && KCLS_R))   /* (where no card lights: its name on the strip) */
                    app_say("PLAY", DRUM_NAME[i]);
                ui.aud_t = now;
                ui.aud_d = (uint8_t)i;
                ui.redraw |= RG_BLOCKS;
            }
            continue;
        }
        if (ui.page == PG_SPLIT && set.brk < WK_NB && spd_of(set.brk) == SPD_GRID) {   /* (8 Dec 2026: the split's GRID, a 16th A or B) */
            if (kdn >> WK[i] & 1u)
                split_key(i);
            continue;
        }
        if (ui.page == PG_CHAOS && ui.chpg == 3u && !NOVICE) {   /* (1 Dec 2026: HOME › POLY, the row's steps on /
                                          * off; BEGINNER: the slices) */
            if (kdn >> WK[i] & 1u)
                poly_key(i);
            continue;
        }
        if (!LB_CUT_METRO && ui.page == PG_GLOBAL && !ui.gpage) {   /* (0.9.81, FLEXOR: SYSTEM › MIDI: any white key a
                                          * tap; the CUSTOM: the slices) */
            if (kdn >> WK[i] & 1u)
                tap_tempo();
            continue;
        }
        if (ui.page == PG_GLOBAL && ui.gpage == 3u) {   /* LOAF BREAKER: GLO EFFECTS: keys 1-8 each an effect on or off */
            if (!LB_CUT_SFX && i < SFX_N - 1u && kdn >> WK[i] & 1u)
                sfx_toggle(i + 1u, -1);
            continue;
        }
        if (ui.page == PG_SEQ && ui.seqv == SV_KK) {   /* (18 Dec 2026: KICK KEYS, the key edited's steps) */
            if (kdn >> WK[i] & 1u)
                kk_step(i);
            continue;
        }
        if (ui.page == PG_SEQ && !SEQ_BRK && LB_SEQ_KEYS && ui.seqv != SV_STEP && ui.seqv != SV_SCENE) {   /* the SEQ page: a break step to edit, or a drum lane's steps (LOAF
                                          * BREAKER, 0.234: on its BREAK entry, the slices) */
            if (btn & 1u << B_SEQ) {     /* LOAF BREAKER: SEQ held + white key 1..4: the bar shown copied there */
                if (kdn >> WK[i] & 1u) {
                    if (i < 4u)
                        seq_copy_bar(i);
                    seq_wait = 0u;       /* (no next lane at SEQ's release, no CLEAR armed) */
                    clr_arm = 0u;
                }
                continue;
            }
            if (ui.rec && sl_notes(ui.seq_lane) && playing_now()) {   /* LOAF BREAKER: REC, playing, a drum lane:
                                          * any white key plays its drum and writes it at the nearest 16th */
                if (kdn >> WK[i] & 1u)
                    midi_drum(sl_drum(ui.seq_lane));
                continue;
            }
            if (sl_notes(ui.seq_lane)) { /* LOAF BREAKER: a drum lane's key acts as it comes up, unless a knob
                                          * turned meanwhile (then that step's own: NOTE, HITS, CHANCE, NUDGE; the foot
                                          * names them while it is held) */
                if (kdn >> WK[i] & 1u) {
                    ui.note_key = (uint8_t)(i + 1u);
                    ui.note_turned = 0u;
                    ui.redraw |= RG_FOOT;
                }
                if (kup >> WK[i] & 1u && ui.note_key == i + 1u) {
                    if (!ui.note_turned)
                        seq_key(i);
                    ui.note_key = 0u;
                    ui.redraw |= RG_FOOT;
                }
                continue;
            }
            if (kdn >> WK[i] & 1u)
                seq_key(i);
            continue;
        }
        if (kdn >> WK[i] & 1u) {
            if (step_entry() && i < n_slices())
                step_write(i + 2u, (int)i);   /* (29 Nov 2026: SEQ's STEP, stopped: on the step, then the next) */
            else if (ui.rec)
                rec_slice(i);            /* REC: into the pattern too (stopped: step by step, LOAF BREAKER) */
            brk_key((int)i, 1);
            ui.key_focus = (int8_t)i;    /* the engine loops the key pressed last */
            ui.key_since = now;
            ui.key_turned = 0u;
        }
        if (kup >> WK[i] & 1u)
            brk_key((int)i, 0);
    }
    kick_keys_poll(keys);
    if (ui.key_focus >= 0 && (!slices_page() || !(keys >> WK[ui.key_focus] & 1u))) {
        ui.key_focus = -1;               /* let go: the lowest key still held loops (as in the engine), or none */
        if (slices_page())
            for (i = 16u; i-- > 0u;)
                if (keys >> WK[i] & 1u) {
                    ui.key_focus = (int8_t)i;
                    ui.key_since = now;
                }
    }
    if (kdn >> BK[10] & 1u && step_entry()) {   /* (29 Nov 2026, FLEXOR: SEQ's STEP, stopped: the last black key a
                                          * REST, nothing else) */
        step_write(0u, -1);
        kdn &= ~(1u << BK[10]);
    }
    if (ui.page == PG_OVL && ((ui.opage >= 1u && ui.opage <= 2u) || ui.opage == 7u)) {   /* (0.9.93: REC BLK too) LOAF BREAKER: ARP › BLACK KEYS (0.9.49: and SEL KEYS): a black key
                                          * picks itself (what was held lets go as ever; nothing new starts) */
        for (i = 0; i < 11u; i++)
            if (kdn >> BK[i] & 1u)
                bk_pick(i);
        for (i = 0; i < 11u; i++)
            kdn &= ~(1u << BK[i]);
    }
    for (i = 0; i < 11u; i++)            /* (0.9.49, FLEXOR: a black key pressed with SEL held or locked: its SEL KEYS
                                          * function until it is let go, when it has one) */
        if (kdn >> BK[i] & 1u) {
            if (btn & 1u << B_SEL)
                ui.tap_combo = 1u;       /* (no SEL click; 0.9.56, FLEXOR: nothing assigned, the key as without SEL) */
            if (btn & 1u << B_SEL && selb_fn(i))
                bk_sel_dn |= (uint16_t)(1u << i);
            else
                bk_sel_dn &= (uint16_t)~(1u << i);
            if (rec_mod())               /* (0.9.93: REC held or locked: its REC function, when it has one) */
                rm_combo = 1u;
            if (rec_mod() && !(bk_sel_dn >> i & 1u) && recb_fn(i))
                bk_rec_dn |= (uint16_t)(1u << i);
            else
                bk_rec_dn &= (uint16_t)~(1u << i);
        }
    for (i = 0; i < BRK_NPADS; i++) {    /* black keys: the pads, held; the last one pressed has the screen (LOAF
                                          * BREAKER: on the keys the layout gives them, app.c bk_fn) */
        if (i <= PAD_ROLL32) {           /* LOAF BREAKER: the rolls, through their THRU (the break, the kick, both) */
            if ((kdn & PAD_BIT(i))) {
                roll_key(i, 1, 0);       /* (0.9.56, FLEXOR: SEL + a roll with nothing assigned: the roll as without SEL;
                                          * the kick alone with SEL until 0.9.55) */
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
            }
            if ((kup & PAD_BIT(i)) && !(keys & PAD_BIT(i)))
                roll_key(i, 0, 0);
            continue;
        }
        if (lat_bit(i) >= 0 && bk_lat() >> lat_bit(i) & 1u) {   /* (0.9.26, FLEXOR: REVERSE, FREEZE, GATE, RANDOM's
                                          * K4 LATCH: a press on, a press off) */
            if ((kdn & PAD_BIT(i))) {
                pad_latched ^= (uint16_t)(1u << i);
                brk_pad((int)i, pad_latched >> i & 1u);
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
                app_say(PAD_TITLE[i], pad_latched >> i & 1u ? "LATCHED" : "OFF");
            }
            continue;
        }
        if (pad_latched >> i & 1u && !(keys & PAD_BIT(i))) {   /* (its LATCH turned off, let go: off) */
            pad_latched &= (uint16_t)~(1u << i);
            brk_pad((int)i, 0);
            continue;
        }
        if (i == PAD_HALF && set.half_mt_off & 2u) {   /* LOAF BREAKER: HALF SPEED's LATCH: a press on, a press
                                          * off (its knobs while held, as ever) */
            if ((kdn & PAD_BIT(i))) {
                half_lat ^= 1u;
                brk_pad((int)i, half_lat);
                ui.pad_focus = (int8_t)i;
                ui.pad_since = now;
                app_say("HALF SPEED", half_lat ? "LATCHED" : "OFF");
            }
            continue;
        }
        if (i == PAD_HALF && half_lat && !((keys & PAD_BIT(i)))) {   /* (LATCH turned off, let go: off) */
            half_lat = 0u;
            brk_pad((int)i, 0);
            continue;
        }
        if ((kdn & PAD_BIT(i))) {
            brk_pad((int)i, 1);
            ui.pad_focus = (int8_t)i;
            ui.pad_since = now;
        }
        if ((kup & PAD_BIT(i)) && !(keys & PAD_BIT(i)) && !(i == PAD_HALF && half_lat))
            brk_pad((int)i, 0);
    }
    for (i = 0; i < 11u; i++) {          /* GLOUPI BREAKS: the ARP key, an OVERLAY effect (ovl.c); 0.9.45, FLEXOR:
                                          * each ARP key its own, several at once */
        uint32_t kb = 1u << BK[i];
        if (bk_fn(i) != BKF_ARP)
            continue;
        if (kdn & kb) {
            ovl_pad_key(i, 1);
            ui.pad_focus = (int8_t)BKF_ARP;
            ui.pad_since = now;
        } else if ((kup & kb) && !(keys & kb))
            ovl_pad_key(i, 0);
    }
    for (i = 0; i < 11u; i++) {          /* (8 Dec 2026, FLEXOR) the NTE keys, each its own note, as the ARP keys */
        uint32_t kb = 1u << BK[i];
        if (bk_fn(i) != BKF_NTE)
            continue;
        if (kdn & kb) {
            char t[12];
            int32_t n = ntk_note(i);
            ntk_key(i, 1);
            ui.pad_focus = (int8_t)BKF_NTE;
            ui.pad_since = now;
            ui.redraw |= RG_FOOT;
            t[0] = n > 0 ? '+' : 0;
            int_text(n, t + (n > 0));
            text_cat(t, ntk_latch(i) ? (nte_lat >> i & 1u ? " ST ON" : " ST OFF") : " ST");
            app_say(ntk_tgt(i) == NT_KICK ? "KICK NOTE" : ntk_tgt(i) == NT_BREAK ? "BREAK NOTE" : "NOTE", t);
        } else if ((kup & kb) && !(keys & kb))
            ntk_key(i, 0);
    }
    nte_poll();
    if (kdn & PAD_BIT(BKF_SUB)) {        /* LOAF BREAKER (0.9.43, FLEXOR): SUB, a switch: the kick's SUB FX (the SUB
                                          * layer's effect, whichever EDIT set) used or not, its settings never touched
                                          * (as DST, DRV; GLOUPI BREAKS to 0.9.43: SUB DRIVE itself on and off) */
        set.selk_hi ^= 64u;
        app_say("SUB FX", subfx_off ? "OFF" : set.kick.l[KL_SUB].fx != KFX_OFF ? "ON" : "ON (NONE SET)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_SDR)) {        /* LOAF BREAKER (0.9.57, FLEXOR: "refaire venir le sub drive on / off"): SDR,
                                          * as GLOUPI BREAKS' SUB to 0.9.42: the SUB layer's effect DRIVE (its mix up
                                          * from nothing, the SUB FX switch on so it is heard), the next press OFF */
        kick_layer_t *l = &set.kick.l[KL_SUB];
        if (l->fx == KFX_DRIVE && !subfx_off)
            l->fx = KFX_OFF;
        else {
            l->fx = KFX_DRIVE;
            if (l->wet < 0.05f)
                l->wet = 1.0f;
            set.selk_hi &= (uint8_t)~64u;
        }
        app_say("SUB DRIVE", l->fx == KFX_DRIVE ? "ON" : "OFF");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_CHS)) {        /* LOAF BREAKER (0.9.76, FLEXOR: "une nouvelle assignation de touche noire avec
                                          * un on / off pour le chaos"): CHS, a switch: HOME › CHAOS heard or not, its
                                          * settings kept; on with nothing set, CHAOS 40 to hear it */
        int heard = !chaos_off && kx2.ch_tag == CH_TAG && (kx2.chaos[0] || kx2.chaos[1] || kx2.chaos[2]);
        if (kx2.ch_tag != CH_TAG) {
            kx2.ch_tag = CH_TAG;
            memset(kx2.chaos, 0, sizeof kx2.chaos);
        }
        if (set2.ch[4] & 1u)             /* (0.9.95, FLEXOR: its K1 LATCH OFF: CHAOS while held, a fill by hand) */
            heard = 0;
        kx2.ch_sw = (uint8_t)(CH_SW | (heard ? 1u : 0u));
        if (!heard && !kx2.chaos[0] && !kx2.chaos[1] && !kx2.chaos[2])
            kx2.chaos[0] = 40u;
        chaos_push();
        set_dirty = 1u;
        app_say("CHAOS", set2.ch[4] & 1u ? "WHILE HELD" : heard ? "OFF" : "ON");
        ui.pad_focus = (int8_t)BKF_CHS;  /* (0.9.95: held, K1 LATCH, K2 SEED) */
        ui.pad_since = now;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (set2.ch[4] & 1u && kup & PAD_BIT(BKF_CHS) && !(keys & PAD_BIT(BKF_CHS)) && !chaos_off) {
        kx2.ch_sw = (uint8_t)(CH_SW | 1u);   /* (LATCH OFF: let go, CHAOS off) */
        chaos_push();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_MOT)) {        /* LOAF BREAKER (0.9.86, FLEXOR: "une touche noire motion on off"): MOT, a switch:
                                          * the motions played or not (M SET's bit 2), what they hold kept, REC as ever */
        mo_set_put(mo_set() ^ 4u);
        app_say("MOTION", mo_off() ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_PEQ)) {        /* LOAF BREAKER (0.9.93, FLEXOR: "un setting touche noire on / off pour la totalité
                                          * des eq pré disto (qui ne modifie rien à l'allumage comme ... xsub)"): PEQ, a
                                          * switch: the kick's PRE EQ (PRE L, PRE M, PRE H) flat or back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        x->xoff ^= 2u;
        changed_kick();
        set_dirty = 1u;
        app_say("PRE EQ", x->xoff & 2u ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_MEQ)) {        /* (20 Dec 2026, FLEXOR: "un mid EQ on-off qui va juste tout kill ou tout
                                          * rallumer"): MEQ, as PEQ, the kick's MID EQ flat or back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        x->xoff2 ^= KO2_MEQ;
        changed_kick();
        set_dirty = 1u;
        app_say("MID EQ", x->xoff2 & KO2_MEQ ? "OFF" : "ON");
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
#if LB_KM2
    if (kdn & PAD_BIT(BKF_MOD)) {        /* (22 Dec 2026, FLEXOR: "différents modes de kick"): MOD, a switch: the kick's
                                          * modes of SUB, PUNCH and HIT heard, or its 909 back, nothing changed */
        kick_px_t *x = kpx_at(set.kslot);
        const kick_src_t *s = k2_at(set.kslot);
        if (!(s->sub || s->punch || s->hit)) {
            x->xoff2 &= (uint8_t)~KO2_MOD;
            app_say("NO MODE YET", "HOLD: SUB PUNCH HIT");
        } else {
            x->xoff2 ^= KO2_MOD;
            app_say("KICK MODES", x->xoff2 & KO2_MOD ? "OFF" : "ON");
        }
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    /* (AIR: the kick's tail over before the next one while held; LATCH: a press each. CRACK, FLEXOR: "a voir a
     * l'application et dans l'ergonomie": the kick that falls with a snare of the break takes it into its dirt; a press
     * each, or LATCH OFF while held) */
    k2_hold(kdn, keys, BKF_AIR, &k2_air, k2_air_key(), dx.airl & 1u, "ON");
    k2_hold(kdn, keys, BKF_CRK, &k2_crk, k2_crk_key(), !(dx.airl & 2u), "ON THE BREAK'S SNARES");
    if (kdn & PAD_BIT(BKF_RSB)) {        /* (23 Dec 2026, FLEXOR: "une touche noire roll sub on-off, comme les kills"): RSB,
                                          * a switch for every kick; from the next kick on */
        dx.rs = k2_roll() ? RS_OFF : RS_ON;
        app_say("ROLL SUB", dx.rs == RS_ON ? "ON" : "OFF");
        changed_kick();
        set_dirty = 1u;
        ui.redraw |= RG_FOOT;
    }
#endif
    {                                    /* (4 Dec 2026, FLEXOR: "des touches noires pour les harmoniques ... le scream et
                                          * le screech ... le disto plus ... sculpter le kick en live en rajoutant des
                                          * layers, d'effets"): HRM SCR SCK D+ WRK MBD DEN PNC GRT CLK, switches of the kick
                                          * playing (each kick its own: kx2.px xoff, xoff2), nothing of its settings changed */
        static const uint8_t KO_B[10] = {KO_HRM, KO_SCR, KO_SCK, KO_DPL, KO_WRK, KO_MBD, KO2_DEN, KO2_PNC, KO2_GRT, KO2_CLK};
        uint32_t f;
        for (f = BKF_HRM; f <= BKF_CLK; f++)
            if (f != BKF_MBD && kdn & PAD_BIT(f)) {   /* (MBD: MB DRIVE out on 9 Dec 2026, nothing) */
                kick_px_t *x = kpx_at(set.kslot);
                uint8_t *b = f >= BKF_DEN ? &x->xoff2 : &x->xoff;
                *b ^= KO_B[f - BKF_HRM];
                changed_kick();
                app_say(PAD_TITLE[f], *b & KO_B[f - BKF_HRM] ? "OFF" : "ON");
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
    }
    if (kdn & PAD_BIT(BKF_BRC)) {        /* (29 Nov 2026: BRC, HOME › BRKCORE's MOVE at this bar's end, or the next's) */
        if (set2.bc[2] == BC_EV_OFF)     /* (5 Dec 2026, FLEXOR: EVERY OFF, the key its settings alone, no move) */
            app_say("SHRED", "EVERY OFF");
        else if (set2.bc[1] && set2.bc[1] <= BRK_BC_MOVES) {
            brk_bcore_fire();
            app_say("MOVE", BC_MOVE_NAME[set2.bc[1]]);
        } else
            app_say("NO MOVE", "HOME > SHRED: K2");
        ui.redraw |= RG_FOOT;
    }
    if (kdn & (PAD_BIT(BKF_PLY) | PAD_BIT(BKF_SCH))) {   /* (1 Dec 2026, FLEXOR: "une touche noire pour désactiver POLY
                                          * comme le chaos"): PLY, a switch: HOME › POLY heard or not, its patterns kept;
                                          * SCH (the SHRED scheme's switch) the same since the schemes are POLY's presets */
        char t[12];
        set2.pl_off ^= 1u;
        poly_push();
        set_dirty = 1u;
        pl_name(set2.pl_cur, t);
        app_say(poly_off ? "BRK SEQ OFF" : pl_empty(poly_now, polyx_now) ? "BRK SEQ EMPTY" : "BRK SEQ", t);
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_BMX)) {        /* (5 Dec 2026, FLEXOR: "une touche noire pour régler le FX break mix"): BMX, BREAK
                                          * MIX OFF or back to its ACTIVE before (KICK PLAYS to start); held, its four */
        if (bmx_act())
            bmx_last = (uint8_t)bmx_act();
        bmx_b[3] = (uint8_t)(bmx_act() ? 0u : bmx_last ? bmx_last : 1u);
        set_dirty = 1u;
        changed_fx();
        app_say("BREAK MIX", BMX_ACT_NAME[bmx_act()]);
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_BTM)) {        /* (4 Dec 2026, FLEXOR: "rajoute une touche noire aussi au cas où"): BTM, BREAK
                                          * TIME NORMAL or back to the last other (HALF to start); held, K1 the three */
        static uint8_t bt_last = 1u;
        uint32_t m = bt_mode();
        if (m)
            bt_last = (uint8_t)m;
        set.bkeys.bk[BK_BHALF] = BT_B[m ? 0u : bt_last];
        changed();
        app_say("BREAK TIME", BT_NAME[bt_mode()]);
        ui.redraw |= RG_HEAD | RG_FOOT;
    }
    if (kdn & PAD_BIT(BKF_KDR)) {        /* LOAF BREAKER (0.9.96, FLEXOR: "une touche noire pour kill all drum, kill snare,
                                          * kill clap, kill hh pour pouvoir les activer ou désactiver"): KDR, a switch: the
                                          * snare, the hat and the clap off (any on: all off), the next press all back;
                                          * (1 Dec 2026, FLEXOR: "un latch contextuel") its K1 LATCH OFF: off while held */
        drum_mute = KDR_LAT_OFF(0) ? KDR_ALL : drum_mute == KDR_ALL ? 0u : KDR_ALL;
        app_say("DRUMS", KDR_LAT_OFF(0) ? "OFF WHILE HELD" : drum_mute ? "OFF" : "ON");
        set_dirty = 1u;                  /* (2 Dec 2026: the switches kept with SAVE, set2.sw) */
        ui.pad_focus = (int8_t)BKF_KDR;  /* (held: K1 LATCH) */
        ui.pad_since = now;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (KDR_LAT_OFF(0) && kup & PAD_BIT(BKF_KDR) && !(keys & PAD_BIT(BKF_KDR))) {
        drum_mute = 0u;                  /* (LATCH OFF: let go, the drums back) */
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    {                                    /* (0.9.96: KSN KHH KCP, a drum each, a press off, the next back; their K1 LATCH
                                          * OFF: off while held) */
        static const char *const KN[3] = {"SNARE", "HAT", "CLAP"};
        uint32_t d;
        for (d = 0; d < 3u; d++) {
            if (kdn & PAD_BIT(BKF_KSN + d)) {
                if (KDR_LAT_OFF(d + 1u))
                    drum_mute |= KDR_BIT[d];
                else
                    drum_mute ^= KDR_BIT[d];
                app_say(KN[d], KDR_LAT_OFF(d + 1u) ? "OFF WHILE HELD" : drum_mute & KDR_BIT[d] ? "OFF" : "ON");
                set_dirty = 1u;
                ui.pad_focus = (int8_t)(BKF_KSN + d);
                ui.pad_since = now;
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
            if (KDR_LAT_OFF(d + 1u) && kup & PAD_BIT(BKF_KSN + d) && !(keys & PAD_BIT(BKF_KSN + d))) {
                drum_mute &= ~KDR_BIT[d];
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            }
        }
    }
    if (kdn & PAD_BIT(BKF_XSB)) {        /* LOAF BREAKER (0.9.86, FLEXOR: "une touche noire assignable pour le ON/OFF xsub
                                          * freq afin de jouer en live"): XSB, a switch: the kick's SUB SPLIT muted (its X FREQ
                                          * kept) or on again */
        kick_px_t *x = kpx_at(set.kslot);
        if (!x->xo)                      /* (9 Dec 2026, FLEXOR: "un xsub en off grâce à K1 ne peut être réactivé par la
                                          * touche noire à moins que je sois remonté à au moins 40hz": X FREQ OFF, the
                                          * key switches nothing) */
            app_say("SUB SPLIT", "X FREQ OFF: K1 UP");
        else {
            x->xoff ^= 1u;               /* (FLEXOR: "un on off qui ne remet pas le sub split à 100hz, juste activation
                                          * désactivation, comme un mute": X FREQ never touched) */
            changed_kick();
            set_dirty = 1u;
            app_say("SUB SPLIT", x->xoff & 1u ? "OFF" : "ON");
        }
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_SPL)) {        /* LOAF BREAKER (0.9.78, FLEXOR: "rajoute une touche noire split on / off"): SPL,
                                          * a switch: the break playing's SPLIT (HOME › SPLIT K1) on or off, its B and
                                          * bars kept; the break again at the next bar, as SPLIT's K1 */
        if (set.brk >= WK_NB)
            app_say("SPLIT", "NOT ON THIS BREAK");
        else {
            uint32_t v = sp_get(set.brk);
            if (!(v & SP_BMASK))          /* (B as HOME › SPLIT shows it: the break after A, until one is picked) */
                v |= split_b_of(set.brk) + 1u;
            v ^= SP_ON;
            sp_put(set.brk, v);
            break_ask(set.brk);
            set_dirty = 1u;
            app_say("SPLIT", v & SP_ON ? "ON" : "OFF");
            ui.redraw |= RG_FOOT | RG_BLOCKS;
        }
    }
    {                                    /* LOAF BREAKER (0.9.81, FLEXOR, from a player's request: "map them to the
                                          * Kick, Snare, Hi-Hat, and Clap ... to finger-drum and live-record"): KCK SNR
                                          * HAT CLP, each press its drum hit now, written into its lane with REC playing
                                          * (midi_drum, as MIDI notes 36 38 42 39); any page, SEL BLACK and REC too */
        uint32_t d;
        for (d = 0; d < NDRUMS; d++)
            if (kdn & PAD_BIT(BKF_KCK + d) && d < NDR_UI) {   /* (the CUSTOM: KCK alone, a public save's SNR HAT
                                          * CLP keys silent there, no name said; tested here, not as the loop's
                                          * bound: that one unrolled the loop, 462 B more) */
                midi_drum(d);
                app_say(DRUM_NAME[d], ui.rec && playing_now() ? "REC" : "");
                ui.aud_t = now;
                ui.aud_d = (uint8_t)d;
                ui.redraw |= RG_BLOCKS;
            }
    }
    if (kdn & PAD_BIT(BKF_KBR)) {        /* LOAF BREAKER (0.9.58, FLEXOR): KILL BREAK: the break out (FADE, CUT, or at the
                                          * bar's end into the reverb), back when let go; LATCH: a press out, the next back */
        kbrk_mode = (uint8_t)kb_mode();
        kbrk_t16 = KB_T16[kb_time()];
        kbrk_rev = (uint8_t)kb_rev();
        kbrk_echo = (uint8_t)(kb_mode() == KB_BAR ? kb_echo() : 0u);
        kbrk_hold = kb_latch() ? (uint8_t)!kbrk_hold : 1u;
        if (kb_latch())
            set_dirty = 1u;              /* (2 Dec 2026: kept with SAVE, set2.sw) */
        ui.pad_focus = (int8_t)BKF_KBR;
        ui.pad_since = plat_ms();
        app_say("KILL BREAK", kbrk_hold ? (kb_mode() == KB_BAR ? "AT THE BAR'S END" : kb_mode() == KB_ENDF ? "AT THE LOOP'S END" : "OUT") : "BACK");
        ui.redraw |= RG_FOOT;
    } else if (!(keys & PAD_BIT(BKF_KBR)) && kbrk_hold && !kb_latch()) {
        kbrk_hold = 0u;                  /* (let go, no LATCH: back) */
        app_say("KILL BREAK", "BACK");
        ui.redraw |= RG_FOOT;
    }
    if (kdn & PAD_BIT(BKF_DST)) {        /* LOAF BREAKER: DST, a switch: the kick's DISTO used or not, its amount never
                                          * touched (0.265, FLEXOR: no more 50 % from nothing) */
        set.selk_hi ^= 16u;
        app_say("DISTO", terror_off ? "OFF" : KICK_TERROR(&set.kick) ? "ON" : "ON (AT 0 %)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (kdn & PAD_BIT(BKF_DRV)) {        /* LOAF BREAKER (0.9.43, FLEXOR): DRV, a switch: the kick's DRIVE (INTENSITY)
                                          * used or not, its amount never touched (as DST) */
        set.selk_hi ^= 32u;
        app_say("DRIVE", drive_off ? "OFF" : set.kick.intensity > 0.005f ? "ON" : "ON (AT 0 %)");
        changed_kick();
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    {                                    /* LOAF BREAKER (0.9.48, FLEXOR): X2, the kicks doubled (a kick on every odd step
                                          * of a bar with kicks); 0.9.55, FLEXOR: X4 (every step) and TRI (8th-note
                                          * triplets, the pattern's kicks out meanwhile). Each its LATCH (K1 while held, on
                                          * at first: half_mt_off bit 3, 4, 5 clear) a press on, the next off; without it,
                                          * while held */
        static const uint8_t F[3] = {BKF_X2, BKF_X4, BKF_TRI}, LB[3] = {8u, 16u, 32u};
        static const char *const N[3] = {"KICKS X2", "KICKS X4", "KICK TRIPLETS"};
        uint32_t q;
        for (q = 0; q < 3u; q++) {
            uint8_t b = (uint8_t)(1u << q);
            if (kdn & PAD_BIT(F[q])) {       /* (0.9.67, FLEXOR: TRI as X2 and X4 in every way: on or off whatever KIL
                                          * does, quiet while KIL holds the kicks; 0.9.57-0.9.66 KIL turned it off and
                                          * refused it) */
                ui.x2_focus = (uint8_t)(q + 1u);
                kick_x2 = set.half_mt_off & LB[q] ? (uint8_t)(kick_x2 | b) : (uint8_t)(kick_x2 ^ b);
                if (kick_x2 & b && !(set.half_mt_off & LB[q]))
                    x2_solo(q);          /* (14 Dec 2026: one of the three latched at a time) */
                if (!(set.half_mt_off & LB[q]))
                    set_dirty = 1u;      /* (2 Dec 2026: latched, kept with SAVE, set2.sw) */
                app_say(N[q], kick_x2 & b ? (set.half_mt_off & LB[q] ? "ON (HELD)" : "ON (LATCHED)") : "OFF");
                ui.redraw |= RG_FOOT;
            } else if (!(keys & PAD_BIT(F[q]))) {
                if (ui.x2_focus == q + 1u) {
                    ui.x2_focus = 0u;
                    ui.redraw |= RG_FOOT;
                }
                if (kick_x2 & b && set.half_mt_off & LB[q]) {   /* (let go, no LATCH: off) */
                    kick_x2 = (uint8_t)(kick_x2 & ~b);
                    app_say(N[q], "OFF");
                    ui.redraw |= RG_FOOT;
                }
            }
        }
    }
    if (kdn & PAD_BIT(BKF_KIL)) {        /* LOAF BREAKER: KIL held: the sequencer's kicks quiet; let go: back. Its
                                          * LATCH (K1 while held): a press quiet, the next back */
        ui.kil_focus = 1u;
        kick_hold = set.half_mt_off & 4u ? (uint8_t)!kick_hold : 1u;
        if (set.half_mt_off & 4u)
            set_dirty = 1u;              /* (2 Dec 2026: latched, kept with SAVE, set2.sw) */
        if (!kick_hold)
            kil_back_flt();
        app_say(KIL_NAME[kil_what()], kick_hold ? (set.half_mt_off & 4u ? "QUIET (KIL LATCHED)" : "QUIET (KIL)") : "BACK");
        ui.redraw |= RG_FOOT;
    } else if (!(keys & PAD_BIT(BKF_KIL))) {
        if (ui.kil_focus) {
            ui.kil_focus = 0u;
            ui.redraw |= RG_FOOT;
        }
        if (kick_hold && !(set.half_mt_off & 4u)) {   /* (let go, no LATCH: back) */
            kick_hold = 0u;
            kil_back_flt();
            app_say(KIL_NAME[kil_what()], "BACK");
            ui.redraw |= RG_FOOT;
        }
    }
    {                                    /* (3 Dec 2026, FLEXOR: "quand je maintiens la touche noire ... utiliser le knob
                                          * K1 ... où que je sois ... tous les paramètres où c'est pertinent"): the keys a
                                          * press switches, held: their settings on the knobs (bk_more_*) */
        static const uint8_t HF[21u + 4u * LB_KM2] = {BKF_DST, BKF_DRV, BKF_SDR, BKF_XSB, BKF_PEQ, BKF_SPL, BKF_BRC, BKF_SCH, BKF_PLY,
                                       BKF_BTM, BKF_HRM, BKF_SCR, BKF_SCK, BKF_DPL, BKF_WRK, BKF_DEN, BKF_PNC,
                                       BKF_GRT, BKF_CLK, BKF_BMX, BKF_MEQ
#if LB_KM2
                                       , BKF_MOD, BKF_AIR, BKF_CRK, BKF_RSB
#endif
                                       };
        for (i = 0; i < 21u + 4u * LB_KM2; i++)
            if (kdn & PAD_BIT(HF[i])) {
                ui.pad_focus = (int8_t)HF[i];
                ui.pad_since = now;
                ui.redraw |= RG_FOOT;
            }
    }
    if (ui.pad_focus >= 0 && !((keys & PAD_BIT(ui.pad_focus)))) {   /* let go: another pad still held, or none */
        ui.pad_focus = -1;
        for (i = 0; i < BKF_N; i++)      /* (3 Dec 2026: any key with knobs, not the first twelve alone) */
            if ((keys & PAD_BIT(i)) && (i <= BKF_ARP || pad_knob_name((int)i, 0) || pad_knob_name((int)i, 1)))
                ui.pad_focus = (int8_t)i;
    }
    for (i = 0; i < 13u; i++)            /* (0.9.49: let go: its own function again; 0.9.93 the REC layer's too; 11 / 12
                                          * SEL or REC + OCT- / OCT+) */
        if (!(keys >> (i < 11u ? BK[i] : OCT_KBIT + i - 11u) & 1u)) {
            bk_sel_dn &= (uint16_t)~(1u << i);
            bk_rec_dn &= (uint16_t)~(1u << i);
        }
    if (bdn & 1u << B_PLAY) {
        brk_status_t st;
        brk_status(&st);
        if (btn & 1u << B_HOME) {        /* HOME + PLAY: back to bar 1 */
            transport(st.playing, 1);
            app_say("RESET", "");
            ui.home_combo = 1u;          /* (not HOME's next part) */
            ui.cdj_skip = 1u;            /* (nor its other page) */
        } else if (!LB_CUSTOM && !MS_NOTRK && ui.page == PG_TRACK && ui.tpage == 0u && btn & 1u << B_SEL) {
            track_from_here();           /* LOAF BREAKER: TRACKS, SEL + PLAY: PLAY starts the track there */
            ui.tap_combo = 1u;           /* (no SEL click) */
        } else if (!LB_CUSTOM && !MS_NOTRK && ui.page == PG_TRACK && ui.tpage <= 1u && !(st.playing && ui.trk_on))
            track_play(ui.tpage == 1u);  /* LOAF BREAKER: ENV's TRACKS or PLAY: the track from its first item (PLAY:
                                          * then HOME; TRACKS: it stays) */
        else
            transport(!st.playing, 0);
        muted = 0u;
    }
    if (bdn & 1u << B_HOME)
        ui.home_t = now;                 /* (LOAF BREAKER: held 0.35 s on PERFORM / GENERATOR: the CDJ view) */
    if (bdn & 1u << B_HOME) {            /* HOME: PERFORM; again (let go alone), its next tab (18 Dec 2026: HOME twice,
                                          * the other page, gone with it: GENERATOR .. BRK SEQ SEQ's second page) */
        tut_home++;                      /* (the TUTORIAL's count; its HOME step on PERFORM: it stays) */
        if (home_here()) {   /* (TEST: HOME is PERFORM and GENERATOR; SETTINGS 0.9.2-0.9.55,
                                          * SYSTEM's since; SPLIT, EXPERT, 0.9.71) */
            ui.home_hold = 1u;
            ui.home_combo = (uint8_t)(ui.page == PG_HOME && tut_home_stay());
        } else {
            ui.cdj_skip = 0u;            /* (from another page: PERFORM; held on, the second page) */
            home_in = now;
            ui.page = PG_HOME;
            ui.hkick = 0u;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (ui.home_hold && !(btn & 1u << B_HOME)) {
        ui.home_hold = 0u;
        if (!ui.home_combo && home_here()) {   /* (the next tab, home_next: PERFORM, GENERATOR, SPLIT (EXPERT), BRK
                                          * SEQ, CHAOS, CHAOS+, SHRED, round; the TUTORIAL the first three; EXPERT on
                                          * the FM-1 the page's own, pb_turn) */
            if (!LB_HANDS)
                pb_turn(1);              /* (fewer: a page button again: the next tab, HOME as every other) */
            else if (btn & 1u << B_SEL) {   /* (hands: SEL + HOME, the page's other view) */
                ui.tap_combo = 1u;       /* (no SEL click) */
                if (ui.page == PG_CHAOS && ui.chpg == 3u) {
                    kkv_put(!pl_v16(), kkv_view());
                    app_say("BRK SEQ VIEW", pl_v16() ? "16 STEPS" : "32 STEPS");
                } else if (ui.page == PG_HOME && ui.hkick) {
                    kkv_put(pl_v16(), (kkv_view() + 1u) % KKV_N);
                    app_say("KICKS VIEW", KKV_NAME[kkv_view()]);
                } else if (ui.page == PG_HOME) {
                    ui.blocks ^= 1u;
                    set.bkeys.bk[BK_VIEW] = ui.blocks;
                    app_say("PERFORM VIEW", ui.blocks ? "SLICES" : "WAVEFORM");
                }
                set_dirty = 1u;
            } else if (now - home_in >= 300u || ui.page != PG_HOME || ui.hkick) {   /* (hands: HOME alone, PERFORM; on
                                          * PERFORM the KICKS, but not as part of the press that came here) */
                ui.hkick = ui.page == PG_HOME && !ui.hkick;
                ui.page = PG_HOME;
                page_say();
            }
            ui.panel_drawn = 0u;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
        }
    }
    if (tut_glo && (bdn & ~(1u << B_GLO) || plat_ms() - tut_glo > TUT_GLO_MS || !tut_on()))
        tut_glo = 0u;                    /* (the question let go: another button, or its time) */
    if (bdn & 1u << B_GLO && tut_on()) { /* LOAF BREAKER: the TUTORIAL running: GLO quits it, SEL + GLO skips a step */
        if (btn & 1u << B_SEL)
            tut_skip();
        else if (tut_glo) {              /* (18 Dec 2026, FLEXOR: GLO asks first; again: the plain BEGINNER, PERFORM) */
            home_back();
            tut_quit();                  /* (after: its message over HOME's) */
        } else {
            tut_glo = plat_ms() | 1u;
            app_say("QUIT THE TUTORIAL?", "GLO AGAIN: YES");
            ui.msg_until = plat_ms() + TUT_GLO_MS;
        }
    } else if (bdn & 1u << B_GLO && rst_confirm())
        ;
    else if (bdn & 1u << B_GLO && ui.page == PG_HSET && ui.hdisp)
        global_part(GLO_ORD[0]);         /* (HOME's DISPLAY: GLO, SYSTEM as from any page) */                                /* (LOAF BREAKER, 0.239: RESET's five clicks done: GLO resets) */
    else if (bdn & 1u << B_GLO && ((ui.page == PG_GLOBAL && ui.gpage != GP_FILL) ||
                                   ui.page == PG_HSET)) {
        if (home_paged())
            pb_flip();                   /* (18 Dec 2026: SYSTEM's other page) */
        else
            home_back();                 /* (LOAF BREAKER, 0.9.2, FLEXOR: SYSTEM, GLO again: HOME; SELECT its parts) */
    }
    else if (bdn & 1u << B_GLO)          /* GLOBAL: MIDI clock and Bluetooth; again, the pitch; again, BT audio */
        global_part(glo_next(1));        /* (LOAF BREAKER: SYSTEM's parts: MIDI, SETUP, EFFECTS, FX SET, RESET) */
    if (bdn & 1u << B_EDIT) {            /* LOAF BREAKER: EDIT: SOUNDS, the KICK menu; again, its next section (SOUND
                                          * ...). SEL + EDIT: the next source: KICK, DRUMS, BREAK (0.201; the MELODY
                                          * out in 0.209) */
        int kickp = ui.page == PG_KICK || KEQ_PG || IS_KFX();
        if (btn & 1u << B_SEL) {         /* (LOAF BREAKER BREAK v2: the drums and the BREAK round, kick_open the SNARE) */
            if (kickp && LB_CUT_DRUMS)     /* (the CUSTOM: KICK, BREAK) */
                { ui.einst = 0u; kick_open(); }
            else if (kickp) {
                ui.einst = DR_SNARE;
                edit_open();
            } else if (IS_PERC && LB_NOBRK) {   /* (LOAF KICKER: KICK, DRUMS round, no break) */
                ui.einst = 0u;
                kick_open();
            } else if (IS_PERC)
                { ui.einst = 0u; kick_open(); }
            else if (0) {
                ui.einst = 0u;
                kick_open();
            } else {
                ui.einst = (uint8_t)(ui.einst >= DR_SNARE && ui.einst < NDRUMS ? ui.einst : DR_SNARE);
                edit_open();
            }
        } else if (0)
            app_say("BREAK", "ONE PART");    /* (the break's page: one part; SEL + EDIT the kick) */
        else if (kickp || IS_PERC) {
            ui.edit_hold = 1u;           /* (at its release: the next section, the next drum; held: the other view) */
            ui.edit_t = now;
        } else if (ui.page == PG_SEQ && ui.seq_lane >= SL_KICK && sl_drum(ui.seq_lane) &&
                   !(tut_on() && TUT[set.tut - 1u].cond == TC_EDIT)) {   /* (LOAF BREAKER, 0.252: the TUTORIAL's
                                          * "PRESS EDIT: THE KICK", from SEQ's snare lane: the kick) */
            ui.einst = (uint8_t)sl_drum(ui.seq_lane);   /* (from SEQ, the drum of the lane shown) */
            edit_open();
        } else {
            ui.einst = 0u;
            kick_open();
        }
        ui.redraw |= RG_FOOT | RG_BLOCKS | RG_WAVE;
    }
    if (ui.edit_hold && btn & 1u << B_EDIT && now - ui.edit_t >= 450u && ui.edit_hold == 1u) {   /* LOAF BREAKER: EDIT
                                          * held on the KICK menu: the view as it was (the drums' shapes), or back */
        ui.edit_hold = 2u;
        if (((ui.page == PG_KICK && !KCLS_R) || (IS_PERC && PBIG_R)) && KVIEW_R == 0u) {   /* (LOAF
                                          * BREAKER: the views in turn, the KICK's and the drums' together (0.231,
                                          * FLEXOR): RGB (REKORDBOX's or SERATO's colours: GLO EFFECTS K3), WAVE,
                                          * CLASSIC) */
            ui.kview = 1u;
            kv_sig = 0u;
            pw_sig = 1u;
        } else {
            ui.kclassic ^= 1u;           /* (LOAF BREAKER: on the drums' pages too: one view for them all) */
            if (IS_PERC)
                ui.kclassic = PBIG_R;
            ui.pbig = 1u;
            if (!KCLS_R) {
                ui.kview = 0u;
                kv_sig = 0u;
                pw_sig = 1u;
            }
        }
        app_say(IS_PERC ? PERC_VOICE_NAME[ui.pvoice % PERC_VOICES] : "KICK",
                KCLS_R ? "CLASSIC VIEW" : KVIEW_R ? "WAVE VIEW" :
                ws_style() == WS_SERATO ? "RGB VIEW (SERATO)" : ws_style() == WS_3BAND ? "RGB VIEW (3 BAND)" :
                ws_style() == WS_BLUE ? "RGB VIEW (BLUE)" : "RGB VIEW (RGB)");
        ui.redraw |= RG_BLOCKS | RG_WAVE | RG_FOOT;
        if (!KCLS_R)
            lcd_fill(0, 44, 240, 44, C_BLACK);
    }
    if (ui.edit_hold && !(btn & 1u << B_EDIT)) {
        if (ui.edit_hold == 1u && !NOVICE && ui.einst >= DR_CLAP && IS_PERC)
            kick_open();                 /* (LOAF BREAKER, 0.266, FLEXOR: EXPERT, EDIT goes round the sounds, KICK SNARE
                                          * HAT CLAP; SELECT the KICK's sections. After the CLAP, the KICK) */
        else if (!LB_CUT_DRUMS && ui.edit_hold == 1u && (IS_PERC || !NOVICE)) {   /* (a drum: the next one; EXPERT's
                                          * KICK: the SNARE; BEGINNER, SNARE HAT CLAP round, FLEXOR 0.227) */
            ui.einst = (uint8_t)(NOT_PERC ? DR_SNARE : ui.einst >= DR_CLAP ? DR_SNARE : ui.einst + 1u);
            edit_open();
        } else if (ui.edit_hold == 1u)
            kick_sect_next();            /* (BEGINNER's KICK: KICK, SHAPE, MIX) */
        ui.edit_hold = 0u;
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    }
    if (bdn & 1u << B_LFO)               /* LOAF BREAKER: LFO acts as it comes up, unless K1-K4 turned meanwhile (LFO +
                                          * K1-K4: the four levels, on any page) */
    {
        ui.lfo_hold = 1u;
        if (ui.page != PG_MIX && !(btn & 1u << B_SEL)) {
            ui.lfo_hold = 2u;
            ui.mpage = 0u;
            ui.page = PG_MIX;
            ui.redraw |= RG_FOOT | RG_BLOCKS | RG_WAVE;
            page_say();
        }
    }
    if (ui.lfo_hold && !(btn & 1u << B_LFO)) {   /* LFO: the MIXER (the break, the kick, FX main, FX overlay); again,
                                          * groove */
        if (ui.lfo_hold == 1u && ui.page == PG_MIX && home_paged())
            pb_flip();                   /* (18 Dec 2026: MIX's other page) */
        else if (ui.lfo_hold == 1u && ui.page == PG_MIX)
            home_back();                 /* (0.9.2, FLEXOR: MIX, LFO again: HOME; SELECT its tabs) */
        else if (ui.lfo_hold == 1u) {
            ui.mpage = 0u;               /* (LEVELS, SENDS, MASTER, DYNAMICS; BEGINNER LEVELS and SENDS alone) */
            ui.page = PG_MIX;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
        ui.lfo_hold = 0u;
    }
    if (bdn & 1u << B_ENV && btn & 1u << B_SEL) {   /* LOAF BREAKER: SEL + ENV: the drop (its build from the next
                                          * bar; was SEL x3); the page stays */
        build_click();
        ui.tap_combo = 1u;               /* (no SEL click) */
    } else if (bdn & 1u << B_ENV) {      /* LOAF BREAKER: ENV: TRACKS; again, PLAY, DROP (TAP TEMPO gone). On TRACKS:
                                          * at its release; held 0.45 s, a gap after the item edited */
        if (!LB_CUSTOM && !MS_NOTRK && ui.page == PG_TRACK && ui.tpage == 0u) {
            ui.env_hold = 1u;
            ui.env_t = now;
        } else if (ui.page == PG_TRACK && home_paged())
            pb_flip();                   /* (18 Dec 2026: SONG's other page) */
        else if (ui.page == PG_TRACK)
            home_back();                 /* (0.9.2, FLEXOR: SONG, ENV again: HOME; SELECT its tabs) */
        else if (home_paged()) {
            slices_let_go(keys);
            pb_open(PB_ENV, 0u);         /* (18 Dec 2026: the first page, DROP BUILD BUILD BRK DROP BANK, on its tab of
                                          * before) */
        } else {
            slices_let_go(keys);
            track_open();
        }
    }
    if (ui.env_hold == 1u && btn & 1u << B_ENV && now - ui.env_t >= 450u) {
        ui.env_hold = 2u;
        track_gap();
    }
    if (ui.env_hold && !(btn & 1u << B_ENV)) {
        if (ui.env_hold == 1u && home_paged())
            pb_flip();                   /* (18 Dec 2026: TRACKS, ENV again: SONG's first page) */
        else if (ui.env_hold == 1u)
            home_back();                 /* (0.9.2: TRACKS, ENV again (not held for a gap): HOME) */
        ui.env_hold = 0u;
    }
    if (clr_arm && (now - clr_t >= 3000u || bdn & ~(1u << B_SEQ) || kdn)) {   /* LOAF BREAKER: not confirmed */
        clr_arm = 0u;
        app_say("CLEAR", "CANCELLED");
    }
    if (bdn & 1u << B_SEQ && clr_arm) {  /* LOAF BREAKER: SEQ again: the clear confirmed (SEL + SAVE takes it back) */
        clr_arm = 0u;
        seq_clear(0);
    } else if (bdn & 1u << B_SEQ && btn & 1u << B_SEL) {   /* LOAF BREAKER: SEL + SEQ: copy the pattern; on another:
                                          * paste (29 Nov 2026, FLEXOR: "il faut que SEL soit appuyé et non pas latché
                                          * ... ça évitera les fausses copies": SEL held, not locked) */
        if (sel_now)
            pat_copy_paste();
        else
            app_say("COPY", "HOLD SEL");
    }
    else if (bdn & 1u << B_SEQ) {        /* SEQ: the pattern's steps and lanes; again, the next lane (LOAF BREAKER:
                                          * at its release; held 0.7 s, anywhere: the whole pattern cleared) */
        uint32_t on = pb_dom() == PB_SEQ;   /* (SEQ or GROOVE: its other page at its release, EXPERT; else HOME) */
        seq_t = now;
        seq_wait = (uint8_t)(on ? 3u : 1u);
        if (!on && home_paged()) {
            slices_let_go(keys);
            ui.seq_lane = SL_FIRST;
            ui.seq_brk = 0u;
            pb_open(PB_SEQ, 0u);         /* (the first page, on its tab of before) */
        } else if (!on) {
            slices_let_go(keys);
            ui.seq_lane = SL_FIRST;       /* LOAF BREAKER: back on SEQ from another page, always K1 */
            ui.seq_brk = 0u;
            ui.page = PG_SEQ;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (seq_wait) {
        if (!(btn & 1u << B_SEQ)) {      /* let go: on SEQ already, HOME (0.9.2, FLEXOR: SELECT the lanes) */
            if (seq_wait & 2u && home_paged())
                pb_flip();               /* (18 Dec 2026: SEQ's page 2, KICK KEYS) */
            else if (seq_wait & 2u)
                home_back();
            seq_wait = 0u;
        } else if (now - seq_t >= 700u) {   /* held: the pattern playing, all of it, once SEQ is pressed again */
            char t[12] = "CLEAR P";
            seq_wait = 0u;
            clr_arm = 1u;
            clr_t = now;
            int_text((int32_t)pat_cur() + 1, t + 7);
            text_cat(t, "?");
            app_say(t, "SEQ AGAIN");
        }
    }
    if (bdn & 1u << B_REC && btn & 1u << B_SEQ && ui.page == PG_SEQ) {   /* LOAF BREAKER: SEQ held + REC: every drum
                                          * lane cleared, the break kept */
        seq_clear_drums();
        seq_wait = 0u;
        clr_arm = 0u;
    } else if (bdn & 1u << B_REC && btn & 1u << B_SEL && !sel_now &&
               (ui.page == PG_FX || (ui.page == PG_KICK && KPQ(KP_FX)) || ui.page == PG_SEQ))
        app_say("REC", "HOLD SEL");      /* (29 Nov 2026, FLEXOR: SEL + REC's resets and clear with SEL held only, never
                                          * SEL locked: nothing then, not even REC) */
    else if (bdn & 1u << B_REC && btn & 1u << B_SEL && ui.page == PG_FX)
        fx_reset();                      /* LOAF BREAKER: SEL + REC on FX: the slot's effect reset (again: undone; was
                                          * SEL x2) */
    else if (bdn & 1u << B_REC && btn & 1u << B_SEL && ui.page == PG_KICK && KPQ(KP_FX))
        kfx_reset();                     /* (EDIT KICK's FX: the layer's effect) */
    else if (bdn & 1u << B_REC && btn & 1u << B_SEL) {   /* SEL + REC: on SEQ the lane shown cleared; elsewhere
                                          * nothing (0.9.94, FLEXOR: "sur le séquenceur, pas sur le reste": it wiped the
                                          * pattern from any page) */
        if (ui.page == PG_SEQ)
            seq_clear(1);
    } else if (bdn & 1u << B_REC) {      /* REC: record the keys and MIDI notes into the pattern while playing */
        rec_t = now;                     /* (LOAF BREAKER: on SEQ, at its release: held, it clears the break) */
        rec_wait = ui.page == PG_SEQ;
        if (!rec_wait)
            rec_toggle();
    }
    if (rec_wait) {                      /* LOAF BREAKER: REC on SEQ: let go, REC on or off; held, the break's steps
                                          * cleared (both halves; SEL + SAVE takes it back) */
        if (!(btn & 1u << B_REC)) {
            rec_wait = 0u;
            rec_toggle();
        } else if (now - rec_t >= 700u) {
            rec_wait = 0u;
            seq_clear(2);
        }
    }
    if (bdn & 1u << B_ARP && btn & 1u << B_SEL && !sel_now && (ui.page == PG_KICK || KEQ_PG || IS_KFX() ||
        (ui.page == PG_TRACK && ui.tpage == 2u) || IS_PERC || (ui.page == PG_SEQ && ui.seqv == SV_KK)))
        app_say("COPY", "HOLD SEL");     /* (29 Nov 2026, FLEXOR: the copies with SEL held only, never SEL locked) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL && (ui.page == PG_KICK || KEQ_PG || IS_KFX()))
        kick_clip();                     /* (LOAF BREAKER, 0.9.26, FLEXOR: in the KICK LAB, SEL + ARP copies the kick, on
                                          * another kick pastes it) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL && ui.page == PG_TRACK && ui.tpage == 2u)
        drop_clip();                     /* (0.9.58: DROPS: copy the drop selected, then pick another: paste) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL && IS_PERC)
        perc_clip();
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL && ui.page == PG_SEQ && ui.seqv == SV_KK)
        kk_clip();                       /* (18 Dec 2026: KICK KEYS, a bank copied, then on another pasted) */                     /* (the drums: the drum's sound, onto another memory of it) */
    else if (bdn & 1u << B_ARP && btn & 1u << B_SEL) {
        if (!MS_NOGRV) global_part(GP_FILL);
    } else if (bdn & 1u << B_ARP) {      /* ARP: the OVERLAY page (LOAF BREAKER, 0.244, FLEXOR: back, FILL gone); on it
                                          * again, EXPERT: its next tab (ARP EFFECTS, BLACK KEYS, MORE) */
        if (ui.page == PG_OVL && home_paged())
            pb_flip();                   /* (18 Dec 2026: ARP's other page) */
        else if (ui.page == PG_OVL)
            home_back();                 /* (0.9.2, FLEXOR: OVERLAY, ARP again: HOME; SELECT its tabs) */
        else {
            slices_let_go(keys);
            ui.opage = 0u;
            ui.page = PG_OVL;
            ui.redraw |= RG_HEAD;
            ui.redraw |= RG_FOOT | RG_BLOCKS;
            page_say();
        }
    }
    if (bdn & 1u << B_FX && ui.pad_focus == BKF_ARP) {   /* LOAF BREAKER: FX with the ARP key held: its knobs, MAIN
                                          * <-> MORE */
        ui.pad_more ^= 1u;
        app_say("ARP KEY", ui.pad_more ? "MORE" : "MAIN");
        ui.redraw |= RG_BLOCKS;
        foot_dirty = 1u;
    } else if (bdn & 1u << B_FX && key_tuned() >= 0 && !NOVICE) {   /* FX with a key held: its knobs, loop <->
                                          * slice effect (LOAF BREAKER: EXPERT's) */
        if (!(MFX_NOSLX & 1))
            ui.key_layer_ ^= 1u;
        ui.key_turned = 1u;
        app_say("KEY", KEYL ? "SLICE FX" : "LOOP");
        foot_dirty = 1u;
    } else if (bdn & 1u << B_FX && btn & 1u << B_SEL && ui.page == PG_FX) {   /* SEL + FX: the slot bypassed */
        brk_fxslot_t *sl = fx_sl(fx_foc());
        if (sl->type == FXT_EMPTY)
            app_say("EMPTY", "PRESETS");
        else {
            sl->on ^= 1u;
            app_say(fxt_nm(sl->type), sl->on ? "ON" : "BYPASS");
            changed();
        }
        ui.redraw |= RG_FOOT | RG_BLOCKS;
    } else if (bdn & 1u << B_FX) {       /* FX: the chain's page; again (let go alone): the slot's next part (LOAF BREAKER:
                                          * both at its release; held 0.7 s, the MIXER's FX fader 0 % or 100 %) */
        ui.fx_hold = 1u;
        ui.fx_turned = 0u;
        ui.fx_open = (uint8_t)(ui.page != PG_FX);   /* (KICK FX too: FX again, its next part) */
        fxl_t = now;
    }
    if (ui.fx_hold && !ui.fx_turned && btn & 1u << B_FX && now - fxl_t >= 700u) {   /* LOAF BREAKER: FX held: the
                                          * effects' fader all off, or all on */
        set.fx.wet = set.fx.wet > 0.001f ? 0.0f : 1.0f;
        changed();
        app_say("FX FADER", set.fx.wet > 0.0f ? "100%" : "0%");
        ui.fx_turned = 1u;               /* (no slot, no page at its release) */
        ui.redraw |= RG_BLOCKS | RG_FOOT | RG_HEAD;
    }
    if (ui.fx_hold && !(btn & 1u << B_FX)) {   /* FX let go: alone, the page or the slot's next part; with ALGORITHM turned, a
                                          * move */
        ui.fx_hold = 0u;
        if (!ui.fx_turned) {
            if (ui.fx_open) {
                kfx_open(0);
                ui.page = PG_FX;
                page_say();
                ui.redraw |= RG_FOOT | RG_BLOCKS;
            } else if (ui.page == PG_FX && IS_KFX())
                fx_next_part();          /* (KICK FX: the slot's next part, round: MAIN, MORE, MOD) */
            else if (ui.page == PG_FX)
                home_back();             /* (0.9.2, FLEXOR: EFFECTS, FX again: HOME; SELECT and ALGORITHM move in it) */
        }
    }
    if (bdn & 1u << B_SEL && key_tuned() >= 0) {   /* SEL while a key is held: its loop back to the defaults */
        if (KEYL)
            brk_slicefx_defaults(&set.slx[key_tuned()]);
        else
            brk_keyset_defaults(&set.keys[key_tuned()]);
        ui.key_turned = 1u;
        changed();
        app_say(KEYL ? "SLICE FX" : "KEY", "RESET");
    } else if (bdn & 1u << B_SEL) {      /* a press, if it comes up alone (below) */
        ui.tap_pend = 1u;
        ui.tap_t = now;
        ui.tap_combo = (uint8_t)((btn & ~(1u << B_SEL)) != 0u);   /* (another button already held: a combination) */
    }
    if (ui.tap_pend && (btn & 1u << B_SEL) && (bdn & ~(1u << B_SEL)))
        ui.tap_combo = 1u;               /* another button with SEL held */
    if (ui.help && ((bdn & ~(1u << B_SEL)) || kdn))
        ui.help = 0u;                    /* the card open: any other button or key closes it */
    if (ui.tap_pend && !(btn & 1u << B_SEL)) {   /* SEL up alone: counted (LOAF BREAKER: three or more, nothing;
                                          * the drop is SEL + ENV) */
        ui.tap_pend = 0u;
        if (!ui.tap_combo) {
            ui.sel_clicks = (uint8_t)(now - ui.sel_click_t < 400u && ui.sel_clicks < 9u ? ui.sel_clicks + 1u : 1u);
            ui.sel_click_t = now;
            if (ui.sel_clicks == 2u) {   /* LOAF BREAKER: SEL x2: locked down, lit, until pressed again */
                ui.sel_clicks = 0u;
                ui.sel_lock = 1u;
                rm_lock = 0u;            /* (0.9.94, FLEXOR: one locked at a time, SEL or REC: the other freed) */
                app_say("SEL", "LOCKED: PRESS TO FREE");
            }
        } else
            ui.sel_clicks = 0u;
    }
    if (ui.sel_clicks && now - ui.sel_click_t >= 400u) {   /* one click alone: the combinations card, open or
                                          * closed */
        if (ui.sel_clicks == 1u) {
            ui.help ^= 1u;
            ui.help_t = now;
            if (ui.help)
                app_say("SEL", "COMBINATIONS");
        }                                /* (LOAF BREAKER: two: SEL locked, above) */
        ui.sel_clicks = 0u;
    }
    if (bdn & 1u << B_SAVE && btn & 1u << B_SEL && !sel_now)
        app_say("SAVE", "HOLD SEL");     /* (29 Nov 2026, FLEXOR: SEL + SAVE's undo with SEL held only; SEL locked, SAVE
                                          * neither undoes nor saves: SEL to free it, then SAVE) */
    else if (bdn & 1u << B_SAVE && btn & 1u << B_SEL)   /* SEL + SAVE: undo (again: redo) */
        undo_swap();
    else if (bdn & 1u << B_SAVE) {
        int pre = kpre_store();          /* (LOAF BREAKER: on STYLE, PRESET n picked: the knobs into it first) */
        tut_saves++;
        int ok = store_all();
        if (ok)
            ab_take();                   /* (TOOLS' A/B: B is the kick as now saved) */
        app_say(pre ? KPRE_NAME[kstyle_at - KSTYLES] : "SAVE", ok ? (pre ? "STORED, SAVED" : "DONE")
                : wiped ? "OFF: MEMORY WIPED" : "FAILED");   /* (0.263: wiped, nothing saved until a restart) */
        set_dirty = 0u;
        ui.redraw |= RG_BLOCKS;
    }
    /* OCT- / OCT+: pitch in semitones, repeating faster while held; both: back to 0. LOAF BREAKER: REC stopped (step by
     * step), OCT+ a REST (the step kept, the next one), OCT- a step back */
    if (ui.rec && !playing_now()) {
        if (bdn & 1u << B_OCTUP)
            rec_move(1);
        if (bdn & 1u << B_OCTDN)
            rec_move(-1);
    } else if ((btn & (1u << B_OCTDN | 1u << B_OCTUP)) == (1u << B_OCTDN | 1u << B_OCTUP)) {
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP) && set.pitch) {
            set.pitch = 0;
            changed();
            app_say("PITCH", "0");
        }
    } else if (btn & (1u << B_OCTDN | 1u << B_OCTUP)) {
        int32_t dir = btn & 1u << B_OCTUP ? 1 : -1;
        if (bdn & (1u << B_OCTDN | 1u << B_OCTUP)) {
            ui.oct_t = now + 400u;
            ui.oct_rep = 0u;
        } else if (now >= ui.oct_t) {
            ui.oct_rep++;
            ui.oct_t = now + (ui.oct_rep < 4u ? 150u : 50u);
        } else
            dir = 0;
        if (dir) {
            set.pitch = (int8_t)clamp(set.pitch + dir, -24, 24);
            changed();
            say_int("PITCH", set.pitch, " ST");
        }
    }
    for (k = 0; k < NE; k++) {
        int32_t d = plat_enc(k);
        if (!d)
            continue;
#if LB_AG
        ag.t = now;
#endif
        if (LUALL_R && (LB_AG ||
                       !(k >= EN_K1 && k <= EN_K4 && !btn && !keys && !rec_mod() && ui.page == PG_KICK && lu_page()))) {
            lus = LUALL_R;                /* (18 Dec 2026: MATCH ALL: LEVEL's own K1-K4 alone wait for its end, lu_turn;
                                          * any other turn stops it first, as a press) */
            lu_all_stop();
        }
        {                                /* (0.9.83, FLEXOR: "tous les inputs des potards ne sont pas pris": the tabs,
                                          * parts and every list moved by the turn's sign alone, so the detents come in
                                          * while a page drew were one; now each detent its own step (the FM-1's counts
                                          * are raw detents, no speed in them: an amount turned the same in the end) */
            int32_t s = d > 0 ? 1 : -1, n = d > 0 ? d : -d;
            for (n = n > 16 ? 16 : n; n > 0; n--)
                enc_one(k, s, btn);
        }
#if LB_BIG
        if (k == EN_SELECT)
            lb_hw_sel = 0;               /* (the FM-1's SELECT: every detent the tempo, then the VST's own again) */
#endif
    }
    if (lus && !(ui.page == PG_KICK && lu_page()))
        lu_stop_say(lus - 1u);           /* (MATCH ALL stopped by a press or a turn that left LEVEL: said last, over the
                                          * page's name, as when the page is left otherwise: lu_run) */
    ui.keys = raw;                       /* (0.9.50: as pressed: SEL WHITE's keys not pressed again next pass) */
    ui.btn = btn;
    apply_flush();                       /* (TEST: the pass's changes, applied once) */
}

/* (fewer, a prototype) PRESS TO GO, HOLD TO BORROW: a page button held while a knob is turned (not SELECT: the tabs) or a
 * key is played shows its page only for that: let go, the page of before is back as it was */
#define BW_BTNS (!LB_BORROW ? 1u << B_LFO : 1u << B_HOME | 1u << B_SEQ | 1u << B_EDIT | 1u << B_ENV | 1u << B_LFO | 1u << B_FX | 1u << B_ARP | 1u << B_GLO)
static uint8_t *const BWF[] = {&ui.page, &ui.kpage, &ui.opage, &ui.gpage, &ui.tpage, &ui.fx_page, &ui.chpg, &ui.mpage, &ui.einst,
                               &ui.fx_focus, &ui.sppg, &ui.pbig, &ui.hkick, &ui.seqv, &ui.ppage, &ui.pvoice, &ui.ksect, &ui.hdisp,
                               &ui.seq_lane};
#define BW_N (sizeof BWF / sizeof BWF[0])
static uint8_t bw_was[BW_N];             /* (the page of before; 1 + the button held; a knob or a key since) */
static void bw_before(void)
{
    uint32_t btn = plat_buttons(), dn = btn & ~ui.btn & BW_BTNS, i;
    if (!dn || bw_b || btn & (1u << B_SEL | 1u << B_REC) || ui.sel_lock)
        return;
    while (!(dn >> bw_b & 1u))
        bw_b++;
    bw_b++;
    bw_used = 0u;
    for (i = 0; i < BW_N; i++)
        bw_was[i] = *BWF[i];
}
static void bw_after(void)
{
    uint32_t i, moved = 0u;
    if (!bw_b)
        return;
    if (LB_BORROW)
        bw_used |= (uint8_t)(ui.keys != 0u);
    if (plat_buttons() >> (bw_b - 1u) & 1u)
        return;
    bw_b = 0u;
    for (i = 0; bw_used && i < BW_N; i++) {
        moved |= *BWF[i] != bw_was[i];
        *BWF[i] = bw_was[i];
    }
    if (moved) {
        ui.redraw |= RG_HEAD | RG_FOOT | RG_BLOCKS | RG_WAVE;
        page_say();
    }
}
void app_input_only(void) { bw_before(); input(); bw_after(); }

static void leds(void)
{
    static uint8_t after_intro;
    brk_status_t st;
    uint32_t b = 0u, k = 0u, i;
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the VST's lights) */
        ctl_leds();
        return;
    }
    if (intro_leds(plat_ms())) {         /* the start screen's own (screen.c) */
        after_intro = 1u;
        return;
    }
    if (after_intro) {                   /* (its mid-lit tail let go) */
        after_intro = 0u;
        plat_lights_mid(0u, 0u);
    }
    brk_status(&st);
    if (ui.sel_lock && (plat_ms() / 250u) & 1u)   /* (LOAF BREAKER: SEL locked (SEL x2): blinking, 0.9.46, FLEXOR) */
        b |= 1u << B_SEL;
    if (st.playing && plat_ms() - ui.kick_t >= 70u)   /* (LOAF BREAKER TEST: PLAY blinks off on each kick) */
        b |= 1u << B_PLAY;
    static const uint8_t PAGE_BTN[NPAGES] = {B_HOME, B_HOME, B_FX, B_GLO, B_EDIT, B_LFO, B_SEQ, B_EDIT, B_ENV, B_ARP,
                                             B_EDIT, B_GLO, B_HOME, B_HOME};   /* (TEST: KICK EQ under EDIT; 0.9.56 SETTINGS under GLO) */
    b |= 1u << (IS_KFX() || (0) ? B_EDIT : ui.page == PG_GLOBAL &&
                ui.gpage == GP_FILL ? B_SEQ : ui.page == PG_HSET && ui.hdisp ? B_HOME : PAGE_BTN[ui.page]);   /* (LOAF BREAKER: SOUNDS' BREAK, PATTERN's GROOVE) */
    if (rec_bk() ? (rm_lock ? (plat_ms() / 250u) & 1u : rm_hold) != 0u   /* (0.9.93: REC as SEL: lit held, blinking
                                          * locked) */
        : ui.rec != 0u)
        b |= 1u << B_REC;
    if (set_dirty)
        b |= 1u << B_SAVE;
    uint32_t wk = 0u, bkm = 0u, mb = 0u, mk = 0u, sel = ui.sel_raw || ui.sel_lock, glow = led_cfg(0u);
    for (i = 0; i < 16u; i++)
        wk |= 1u << WK[i];
    for (i = 0; i < 11u; i++)
        bkm |= 1u << BK[i];
    kk_ref = 0u, kk_act = -1, kk_off = 0u;
    if (kick_keys_page()) {              /* (18 Dec 2026, FLEXOR: HOME › KICKS with KICK KEYS on: REPLACE keys 1 3 5 .. 15
                                          * lit as marks to find a key by, 2 4 .. 16 off, glow and all (FLEXOR: "moins
                                          * allumer les touches ... plus allumer les autres ... un effet 1-2, 1-2"); the
                                          * key playing (held or latched) lit in KEYS ONLY and ADD, blinking in REPLACE
                                          * (lit, it would be one more mark) */
        int32_t a = kr_key >= 0 ? kr_key : kr_lat;
        if (kk_mode == 4u) {             /* (CHAIN: its keys lit, the one playing blinking) */
            for (i = 0; i < kk_cn; i++)
                k |= 1u << WK[kk_chn[i]];
            a = kick_rcn ? kk_chn[kick_rci % kick_rcn] : -1;
        }
        if (kk_mode == 1u)
            for (i = 0; i < 16u; i += 2u)
                kk_ref |= 1u << i;
        for (i = 0; i < 16u; i++) {
            if (kk_ref >> i & 1u)
                k |= 1u << WK[i];
            else if (kk_mode == 1u)
                kk_off |= 1u << WK[i];
        }
        if (a >= 0 && a < 16) {
            uint32_t bit = 1u << WK[a];
            kk_act = (int8_t)a;
            k &= ~bit, kk_off &= ~bit;
            if ((kk_mode != 1u && kk_mode != 4u) || (plat_ms() / 125u & 1u))
                k |= bit;
            else
                kk_off |= bit;
        }
    } else if (!slices_page()) {         /* a lane's page: its steps lit, the step playing at the middle level (0.9.57;
                                          * it was turned over) */
        uint32_t m = keys_lit(&st);
        for (i = 0; i < 16u; i++)
            if (m >> i & 1u)
                k |= 1u << WK[i];
        if (lit_head >= 0) {
            k &= ~(1u << WK[lit_head]);
            mk |= 1u << WK[lit_head];
        }
    } else if (st.slice >= 0 && st.slice < 16)
        k |= 1u << WK[st.slice];
    for (i = 0; i < 11u; i++) {          /* (LOAF BREAKER: each key lit as its function is on; 0.9.45 an ARP key as its
                                          * own effect; 0.9.49 SEL held or locked: its SEL KEYS function's) */
        uint32_t f = bk_fn_shown(i);
        if (f == BKF_ARP ? arpk_on(i) : f == BKF_NTE ? ntk_on(i) : bkf_lit(f, &st))
            k |= 1u << BK[i];
        if ((sel && selb_fn(i)) || (rec_mod() && recb_fn(i)))   /* (0.9.57: SEL held or locked: the keys with a SEL
                                          * function, mid; 0.9.93 REC's alike) */
            mk |= 1u << BK[i];
    }
    if (step_entry())                    /* (SEQ's STEP, stopped: key 11 the REST, lit) */
        k |= 1u << BK[10];
    if (sel) {                           /* (0.9.57: the buttons with a SEL combination, mid) */
        mb |= 1u << B_EDIT | 1u << B_SEQ | 1u << B_ENV | 1u << B_ARP | 1u << B_REC | 1u << B_SAVE;
    }
    if (st.playing && led_cfg(1u) != LP_OFF && build_p < 0.0f && !ui.drop_t) {   /* (0.9.57, FLEXOR: the PULSE, on the
                                          * tempo: the lights it takes raised, the lit ones staying lit) */
        static const uint8_t PER[LP_N] = {0u, 0u, 2u, 4u, 8u, 16u};   /* (its period in 16ths) */
        static uint32_t kick_seen, kick_n;
        uint32_t rate = led_cfg(1u), on = led_cfg(2u), sty = led_cfg(3u), idx, lvl = 0u, tb = 0u, tk = 0u;
        float ph;
        if (ui.kick_t != kick_seen) {    /* (a kick: KICK's pulse, its count CHASE's) */
            kick_seen = ui.kick_t;
            kick_n++;
        }
        if (rate == LP_KICK) {
            uint32_t dt = plat_ms() - ui.kick_t;
            ph = dt >= 400u ? 0.99f : (float)dt * (1.0f / 400.0f);
            idx = kick_n;
        } else {
            float p = (float)(st.bar64 < 0 ? 0 : st.bar64) + st.phase16, per = (float)PER[rate];
            idx = (uint32_t)(p / per);
            ph = (p - (float)idx * per) / per;
        }
        if (on == LO_BUTTONS || on == LO_ALL)
            tb = ((1u << NB) - 1u) & ~(1u << B_PLAY);
        if (on == LO_WHITE || on == LO_KEYS || on == LO_ALL)
            tk |= wk;
        if (on == LO_BLACK || on == LO_KEYS || on == LO_ALL)
            tk |= bkm;
        if (sty == LS_CHASE) {           /* (one light running along them, a step a pulse, the one before mid) */
            uint8_t ord[NB + 27u];
            uint32_t n = 0u, a, z;
            if (tb)
                for (i = 0; i < NB; i++)
                    if (PATH[i] != B_PLAY)
                        ord[n++] = (uint8_t)PATH[i];
            if (tk & wk)
                for (i = 0; i < 16u; i++)
                    ord[n++] = (uint8_t)(NB + WK[i]);
            if (tk & bkm)
                for (i = 0; i < 11u; i++)
                    ord[n++] = (uint8_t)(NB + BK[i]);
            if (n) {
                a = ord[idx % n];
                z = ord[(idx + n - 1u) % n];
                if (a < NB)
                    b |= 1u << a;
                else
                    k |= 1u << (a - NB);
                if (z < NB)
                    mb |= 1u << z;
                else
                    mk |= 1u << (z - NB);
            }
        } else {
            if (sty == LS_FLASH)         /* (lit a moment) */
                lvl = ph < 0.18f ? 2u : 0u;
            else if (sty == LS_FADE)     /* (lit, then mid, then at rest) */
                lvl = ph < 0.2f ? 2u : ph < 0.55f ? 1u : 0u;
            else if (sty == LS_BREATHE) { /* (up and down: rest, mid, lit, mid) */
                float t = ph < 0.5f ? ph * 2.0f : (1.0f - ph) * 2.0f;
                lvl = t > 0.7f ? 2u : t > 0.3f ? 1u : 0u;
            } else                       /* BLINK: lit half the time */
                lvl = ph < 0.5f ? 2u : 0u;
            if (lvl == 2u) {
                b |= tb;
                k |= tk;
            } else if (lvl == 1u) {
                mb |= tb;
                mk |= tk;
            }
        }
    }
    if (build_p >= 0.0f) {               /* LOAF BREAKER: the build: the white keys fill up left to right (TEST: the next
                                          * one blinking, faster as it builds) */
        uint32_t n = 1u + (uint32_t)(build_p * 15.0f), per = 220u - (uint32_t)(build_p * 180.0f);
        for (i = 0; i < 16u; i++)
            k = i < n ? k | 1u << WK[i] : k & ~(1u << WK[i]);
        if (n < 16u && (plat_ms() / per) & 1u)
            k |= 1u << WK[n];
        mk &= ~wk;
    } else if (ui.drop_t) {
        if ((plat_ms() / 60u) & 1u) {    /* the drop: every light strobing */
            b = 0x3FFFu;
            k = 0x7FFFFFFu;
        } else
            b = k = 0u;
        mb = mk = 0u;
    }
    tut_leds(&b, &k, st.playing);
    hint_leds(&b, &k, wk, bkm);        /* (LOAF BREAKER: the TUTORIAL's step: its buttons and keys blinking) */
    {                                    /* (0.9.57, FLEXOR: four levels: lit, mid, the GLOW (SYSTEM › LIGHTS K1, any
                                          * strength: plat_dim_ns), off; every button and key glows at rest. PLAY: its
                                          * green LED, as plat_leds lit it) */
        static const uint16_t GLOW_NS[LED_GLOWS] = {0u, 500u, 900u, 1300u, 1800u, 2400u, 3200u, 4000u};
        static uint32_t ns_was = 0xFFFFu;
        uint32_t play = 1u << B_PLAY, all = (1u << NB) - 1u, db, dk, bb;
        if (GLOW_NS[glow % LED_GLOWS] != ns_was) {
            ns_was = GLOW_NS[glow % LED_GLOWS];
            plat_dim_ns(ns_was);
        }
        db = glow ? all & ~b : 0u;
        dk = glow ? (wk | bkm) & ~k & ~kk_off : 0u;
        mb &= all & ~b & ~play;
        mk &= ~k;
        bb = (b & ~play) | (b & play ? LED_PLAY_GREEN : 0u);
        plat_lights(bb, k, (db & ~play) | (db & play ? LED_PLAY_GREEN : 0u), dk, glow ? 2 : 0);
        plat_lights_mid(mb, mk);
        lt_lb = b & all, lt_lk = k, lt_mb = mb, lt_mk = mk, lt_db = db & ~mb, lt_dk = dk & ~mk;
    }
}

/* ------------------------------------------------------------ slicer view --- */
static void knob_value(int i, char *t)  /* the page's knob i (0..3), as shown under its name */
{
    t[0] = 0;
    if (nk_cut(i))
        return;
    if (ui.page == PG_OVL) {             /* (LOAF BREAKER, 0.244: the OVERLAY page) */
        ovl_value(i, t);
        return;
    }
    if (ui.page == PG_TRACK || RST_ON) {
        track_value(i, t);
        return;
    }
    if (ui.page == PG_GLOBAL) {
        global_value(i, t);
        return;
    }
    if (ui.page == PG_KICK) {
        kick_value(i, t);
        return;
    }
    if (ui.page == PG_SEQ) {
        seq_value(i, t);
        return;
    }
    if (IS_PERC) {
        perc_value(i, t);
        return;
    }
    if (ui.page == PG_MIX) {
        mix_value(ui.mpage, i, t);
        return;
    }
    if (ui.page == PG_HOME) {
        if (i == 0 && ui.hkick)          /* (18 Dec 2026: KICKS's K1) */
            text_cat(t, kk_lat ? "ON" : "OFF");
        else if (i == 0) {
            if (!set.gate || set.gate >= 100u)
                text_cat(t, "OFF");
            else {
                int_text(set.gate, t);
                text_cat(t, "%");
            }
        } else if (i == 2)               /* GLOUPI BREAKS: the kick's filter (SEQ's K2 the same) */
            kick_flt_text(t);
        else if (i == 1 && ui.hkick)     /* (18 Dec 2026: KICKS's K2) */
#if LB_CUSTOM
            text_cat(t, kk_rkil() ? "R KILL" : KK_NAME[kk_mode % 5u]);
#else
            text_cat(t, KK_NAME[kk_mode % 5u]);
#endif
        else if (i == 1)                 /* the break's DJ filter (LOAF BREAKER: a low-pass) */
            brk_flt_text(t);
        else if (!LB_NOKICK || sk_brk(home_k4()))   /* GLOUPI BREAKS: the kick's SUB decay; 0.9.86 ARP › HOME K4's function */
            selk_value(home_k4(), 0, t);
    } else if (ui.page == PG_KEQ)
        keq_value(i, t);
    else if (ui.page == PG_HSET)
        hset_value(i, t);
    else if (ui.page == PG_SPLIT)
        split_value(i, t);
    else if (ui.page == PG_CHAOS)
        chaos_value(i, t);
    else if (0) {
        float v = i == 0 ? set.gen.complexity : i == 1 ? set.gen.anchor : i == 2 ? set.gen.roll : set.gen.fill;
        int_text((int32_t)(v * 100.0f), t);
        text_cat(t, "%");
    } else
        fx_value(ui.fx_focus, i, t);
}

/* the tab bar under the header: the button's name, then the page's parts as tabs (the one you are on lit: the
 * button again, or ALGORITHM, goes to the next); EDIT and FX also name the part edited, "< SUB FX >" */
static int8_t build_stut = -1;          /* (a build's break roll: the roll pad it holds, -1 none) */
static const char *const OPAGE_NAME[9] = {"ARP", "BLK", "SEL BLK", "ASSIGN", "K4", "MOTION", "M SET", "REC", "REC K"};   /* (0.9.93: REC BLK, REC ASN: their headers REC BLACK, REC KNOB ASSIGN) */   /* (0.9.86, FLEXOR:
                                          * "raccourcir le nom de certains trucs dans arp pour avoir + d'onglets": BLK, SEL
                                          * BLK, K4 (the header says HOME K4), M SET (MOTION SETTINGS)) */   /* (0.9.85: MOTION, a TEST) */   /* (0.9.53, FLEXOR: BLACK, there is room) */   /* (SETTINGS 0.9.50-0.9.51) */   /* (LOAF BREAKER: ARP's tabs) */
#if LB_BIG
/* (LOAF BREAKER's VST, 24 Nov 2026, FLEXOR: "des contrôles contextuels qui affichent ce qu'ils modifient": the tabs and
 * the part as the screen draws them, noted for the VST's own interface: lbcore.c) */
static void lb_cap_tab(const char *s, int on);
static void lb_cap_part(const char *label, const char *part);
static void lb_cap_card(uint32_t i, const char *name, const char *v, float norm, int bip, int ctx);   /* (4 Dec 2026: the foot's
                                          * cards as drawn, their context: the VST's K1-K4 bar, "la même logique") */
#endif
/* (4 Dec 2026, FLEXOR: the site's Studio "calqué sur la VST": its MODEL, edx_model below, notes the tabs, the part and the
 * foot's cards as they are drawn, as the VST's core does: ex_cap the reply being filled, 0 otherwise) */
static uint8_t *ex_cap;
static uint32_t ed_str(uint8_t *o, const char *t, uint32_t n);
#define EXM_LABEL 11u                    /* (the reply's places: edx_model) */
#define EXM_PART 19u
#define EXM_NT 35u
#define EXM_TABS 37u
#define EXM_TABW 10u
#define EXM_NTMAX 16u
#define EXM_CARDS 197u
#define EXM_CARD 31u
static void cap_tab(const char *s, int on)
{
    uint8_t *o = ex_cap;
#if LB_BIG
    lb_cap_tab(s, on);
#endif
    if (!o || o[EXM_NT] >= EXM_NTMAX)
        return;
    ed_str(o + EXM_TABS + EXM_TABW * o[EXM_NT], s, EXM_TABW);
    if (on)
        o[EXM_NT + 1u] = o[EXM_NT];
    o[EXM_NT]++;
}
static void cap_part(const char *label, const char *part)
{
#if LB_BIG
    lb_cap_part(label, part);
#endif
    if (ex_cap) {
        ed_str(ex_cap + EXM_LABEL, label, 8u);
        ed_str(ex_cap + EXM_PART, part, 16u);
    }
}
static void cap_card(uint32_t i, const char *name, const char *v, float norm, int bip, int ctx)
{
    uint8_t *o;
#if LB_BIG
    lb_cap_card(i, name, v, norm, bip, ctx);
#endif
    if (!ex_cap || i > 3u)
        return;
    o = ex_cap + EXM_CARDS + EXM_CARD * i;
    ed_str(o, name, 12u);
    ed_str(o + 12, v, 16u);
    o[28] = norm < 0.0f ? 255u : (uint8_t)(brk_clampf(norm, 0.0f, 1.0f) * 200.0f + 0.5f);
    o[29] = (uint8_t)(bip != 0);
    o[30] = (uint8_t)ctx;
}
static int32_t tab_pad(int32_t x, const char *s, int on, int32_t pad, int32_t gap)
{
    cap_tab(s, on);
    int32_t w = text_w(&FONT_T, s) + 2 * pad;
    cv_rect(x, 0, w, 13, on ? C_HI : C_BLOCK);
    text_in(x, 0, w, 13, s, on ? C_BLACK : C_GRAY, 0, 0);   /* (15 Dec 2026: on its ink) */
    return x + w + gap;
}
static int32_t tab(int32_t x, const char *s, int on) { return tab_pad(x, s, on, 4, 3); }
/* (29 Nov 2026, FLEXOR: "ajuster les onglets en haut pour qu'ils prennent toute la place de gauche à droite de l'écran
 * (hors edit) et peut-être optimiser certains noms"): a row of n tabs from x to the screen's right edge, the room left
 * shared out as their padding (gap 2, or 1 when tight); the longer names `lng` when they fit with 2 px a side, else
 * `nm`; `on` the one lit (-1 none) */
static int32_t tabs_r = 238;         /* (18 Dec 2026: 238 less the page's mark, 1/2) */
#define TABS_R tabs_r
static void tabs_row(int32_t x, const char *const *nm, const char *const *lng, uint32_t n, int32_t on)
{
    int32_t tw = 0, gap = 2, room, i, x0 = x;
    const char *const *s = nm;
    if (!n)
        return;
    if (lng) {
        for (i = 0; i < (int32_t)n; i++)
            tw += text_w(&FONT_T, lng[i]);
        if (TABS_R - x - ((int32_t)n - 1) - tw >= 4 * (int32_t)n)
            s = lng;
    }
    for (tw = 0, i = 0; i < (int32_t)n; i++)
        tw += text_w(&FONT_T, s[i]);
    room = TABS_R - x - gap * ((int32_t)n - 1) - tw;
    if (room < 4 * (int32_t)n) {         /* (tight: the gaps a pixel) */
        gap = 1;
        room = TABS_R - x - ((int32_t)n - 1) - tw;
    }
    for (i = 0; i < (int32_t)n; i++) {   /* (15 Dec 2026: never past the screen; too many, each its share of the row and
                                          * its letters tightened, text_in) */
        int32_t t = text_w(&FONT_T, s[i]), w;
        if (room >= 0)
            w = t + room * (i + 1) / (int32_t)n - room * i / (int32_t)n;
        else {
            int32_t av = TABS_R - x0 - gap * ((int32_t)n - 1), a0 = 0, a1 = 0, k;
            for (k = 0; k < i; k++)
                a0 += text_w(&FONT_T, s[k]);
            a1 = a0 + t;
            w = av * a1 / tw - av * a0 / tw;   /* (32 bits: no 64-bit division on the FM-1) */
        }
        cap_tab(s[i], i == on);
        cv_rect(x, 0, w, 13, i == on ? C_HI : C_BLOCK);
        text_in(x, 0, w, 13, s[i], i == on ? C_BLACK : C_GRAY, 0, 0);
        x += w + gap;
    }
}
#define PB_MX 216                        /* (the mark's box, to the screen's right) */
static void pb_mark(uint32_t s)          /* (18 Dec 2026: the page shown, 1/2 or 2/2, at the tabs' right) */
{
    cv_rect(PB_MX - 2, 0, 240 - PB_MX + 2, 13, C_BLACK);   /* (18 Dec 2026, FLEXOR: "on ne voit pas bien le 1/2 ou
                                          * 2/2": a white box, black letters, wider) */
    cv_rect(PB_MX, 0, 240 - PB_MX, 13, C_WHITE);
    text_in(PB_MX, 0, 240 - PB_MX, 13, s ? "2/2" : "1/2", C_BLACK, 0, 0);
}
static void pb_tabs(int32_t x, uint32_t dm, const uint8_t *code, const char *const *nm, const char *const *lg,
                    uint32_t n, int32_t on)   /* (a domain's tabs: those of the page shown, its mark) */
{
    const char *a[16], *b[16];
    uint32_t i, m = 0u, s;
    int32_t o = -1;
    if (!pb_split() || on < 0 || n > 16u) {
        tabs_row(x, nm, lg, n, on);
        return;
    }
    s = pb_side(dm, code[on]);
#if LB_NOBRK || LB_NOKICK
    if (!pb_has(dm, s ^ 1u)) {           /* (an edition: one page, no mark) */
        for (i = 0; i < n; i++)
            if (!ed_out(dm, code[i])) {
                if ((int32_t)i == on)
                    o = (int32_t)m;
                a[m] = nm[i];
                b[m++] = lg ? lg[i] : 0;
            }
        tabs_row(x, a, lg ? b : 0, m, o);
        return;
    }
#endif
    for (i = 0; i < n; i++)
        if (pb_side(dm, code[i]) == s && !ed_out(dm, code[i])) {
            if ((int32_t)i == on)
                o = (int32_t)m;
            a[m] = nm[i];
            b[m++] = lg ? lg[i] : 0;
        }
    tabs_r = PB_MX - 3;
    tabs_row(x, a, lg ? b : 0, m, o);
    tabs_r = 238;
    pb_mark(s);
}
static int32_t tab_next(int32_t x, int on)   /* (29 Nov 2026, FLEXOR: "des petits > après le dernier onglet pour inciter a
                                          * passer sur la fenêtre d'après"): a small arrow after a sound's last tab,
                                          * SELECT on to the next sound; lit while on that last tab */
{
    int32_t k;
    for (k = 0; k < 4; k++)
        cv_rect(x + k, 3 + k, 1, 7 - 2 * k, on ? C_HI : C_GRAY);
    return x + 6;
}
static int32_t tab_prev(int32_t x, int on)   /* (FLEXOR, the same day: "des flèches des deux côtés"): before a sound's
                                          * first tab, SELECT back to the sound before; lit on that first tab */
{
    int32_t k;
    for (k = 0; k < 4; k++)
        cv_rect(x + 3 - k, 3 + k, 1, 7 - 2 * k, on ? C_HI : C_GRAY);
    return x + 6;
}
/* the pages' buttons as printed, GLOBAL's parts, SEQ's lanes: for the tabs and the header (page_say) */
static const char *const BTN[NPAGES] = {"HOME", "HOME", "FX", "GLO", "EDIT", "LFO", "SEQ", "EDIT", "ENV", "ARP",
                                        "EDIT", "GLO", "HOME", "HOME"};   /* (0.9.56: SETTINGS, SYSTEM's) */
static const char *const GPART[NGPART] = {"MIDI", "PITCH", "SETUP", "SCREEN FX", "SCREEN SET", "RESET",
                                                   "GROOVE", "LIGHTS"};   /* (6: GP_FILL; 7 GP_LIGHTS, 0.9.57) */
static void glo_tabs(int32_t x, uint32_t lit)   /* (0.9.57: SYSTEM's seven; 0.9.68, FLEXOR's names: SCREEN FX, SCREEN
                                          * SET, DISPLAY; 29 Nov 2026 the row the screen's width) */
{
    const char *nm[NGLO];
    uint32_t i;
    int32_t on = -1;
    for (i = 0; i < NGLO; i++) {
        nm[i] = GLO_ORD[i] == GLO_HSET ? "DISPLAY" : GPART[GLO_ORD[i] % NGPART];
        if (GLO_ORD[i] == lit)
            on = (int32_t)i;
    }
    pb_tabs(x, PB_GLO, GLO_ORD, nm, 0, NGLO, on);
}
/* LOAF BREAKER (0.201): each button a domain, its name on the screen (the button keeps its print): LIVE (HOME), SOUNDS
 * (EDIT: the kick, the drums, the melody, the break), PATTERN (SEQ), SONG (ENV), MIX (LFO), EFFECTS (FX), SYSTEM (GLO) */
static const char *const DOM[NPAGES] = {"LIVE", "LIVE", "EFFECTS", "SYSTEM", "SOUNDS", "MIX", "PATTERN", "SOUNDS", "SONG",
                                        "ARP", "SOUNDS", "SYSTEM", "LIVE", "LIVE"};
static const char *dom_name(void)
{
    if (IS_KFX() || (0))
        return "SOUNDS";
    if (ui.page == PG_GLOBAL && ui.gpage == GP_FILL)
        return "PATTERN";
    if (ui.page == PG_HSET && ui.hdisp)
        return "LIVE";                   /* (HOME's DISPLAY) */
    return DOM[ui.page % NPAGES];
}
static const char *const SEQL[NSEQL] = {"1-16", "17-32", "K1", "K2", "K3", "K4", "S1", "S2", "S3", "S4", "H1", "H2", "H3", "H4", "C1", "C2", "C3", "C4",
};
static void draw_tabs(void)
{
    uint32_t i;
    int32_t x;
    char part[20];
    int sel_hint = 0;                    /* (LOAF BREAKER, 0.230: BEGINNER, "SELECT: ..." at the right) */
    part[0] = 0;
    cv_begin(240, 14, C_BLACK);
    {                                    /* (LOAF BREAKER: the domain; SOUNDS: the source, KICK, DRUMS, BREAK) */
        const char *lab = ui.page == PG_KICK || KEQ_PG || IS_KFX() ? "KICK" : IS_PERC
                          ? "DRUMS" : 0
                          ? "BREAK" : dom_name();
        x = ui.page == PG_TRACK || ui.page == PG_KICK || KEQ_PG || IS_KFX() ||
            (ui.page == PG_OVL && !NOVICE) || ui.page == PG_HSET || (IS_PERC && !NOVICE) ||
            (ui.page == PG_GLOBAL && ui.gpage != GP_FILL) || HOME_PG(ui.page) ||
            ui.page == PG_SEQ || (ui.page == PG_GLOBAL && ui.gpage == GP_FILL) ? 2   /* (3 Dec 2026: PATTERN's
                                          * tabs, no label) */   /* (0.9.50:
                                          * ARP's four tabs want the room too; 30 Nov 2026, FLEXOR: HOME without LIVE,
                                          * its seven tabs) */   /* (LOAF BREAKER: the
                                          * KICK menu's six sections want the room; its picture says KICK n) */
            : cv_text(4, 1, &FONT_T, lab, C_WHITE) + 6;
    }
    if (home_here()) {                   /* HOME: PERFORM, GENERATOR (0.9.56, FLEXOR: SETTINGS in SYSTEM); SPLIT (0.9.71,
                                          * EXPERT) */
        static const char *const HE[5] = {"PERFORM", "KICKS", "SPLIT", "BRK SEQ", "CHAOS"};
        static const char *const HB[4] = {"PERFORM", "KICKS", "BRK SEQ", "CHAOS"};
        uint32_t hp = home_pos();
        int32_t at = hp == 0u ? 0 : hp == 8u ? 1 : hp <= 3u ? 2 : hp == 7u ? 3 : 4;
        tabs_row(x, NOVICE ? HB : HE, 0, NOVICE ? 4u : 5u, NOVICE && at > 1 ? at - 1 : at);
    }
    else if (ui.page == PG_HSET)         /* (0.9.56: SYSTEM's tabs, SETTINGS lit) */
        glo_tabs(x, GLO_HSET);
    else if (ui.page == PG_OVL) {        /* (LOAF BREAKER: EXPERT, its three tabs; BEGINNER, ARP EFFECTS alone: no tab) */
        if (!NOVICE) {               /* (0.259, FLEXOR: MORE gone for now; 0.9.49 SEL KEYS; SEL WHITE and KITS
                                          * 0.9.50-0.9.70; 0.9.93 REC BLK, REC ASN; the names in full when they fit) */
            static const char *const OPAGE_LONG[9] = {"ARP", "BLACK", "SEL BLACK", "ASSIGN", "HOME K4", "MOTION",
                                                      "M SET", "REC BLK", "REC K"};
            const char *nm[9], *lg[9];
            uint8_t cd[9];
            int32_t on = -1;
            for (i = 0; i < op_n(); i++) {
                cd[i] = (uint8_t)op_at(i);
                nm[i] = OPAGE_NAME[op_at(i)];
                lg[i] = OPAGE_LONG[op_at(i)];
                if (op_at(i) == ui.opage)
                    on = (int32_t)i;
            }
            pb_tabs(x, PB_ARP, cd, nm, lg, op_n(), on);
        }
    }
    else if (ui.page == PG_TRACK)        /* LOAF BREAKER: ENV: TRACKS, PLAY, DROP */
    {                                    /* (TRACKS, PLAY, DROP, BUILD: no "ENV" before them, for the room; 0.9.69:
                                          * BUILD BRK and DROP BANK in full) */
        const char *nm[NTORD];
        int32_t on = -1;
        for (i = 0; i < NTORD; i++) {
            nm[i] = TPART[TORDER[i]];
            if (TORDER[i] == ui.tpage)
                on = (int32_t)i;
        }
        pb_tabs(x, PB_ENV, TORDER, nm, 0, NTORD, on);
    }
    else if (0)   /* (SOUNDS' BREAK: the break playing) */
        tab(x, break_name(set.brk), 1);
    else if (ui.page == PG_GLOBAL && ui.gpage != GP_FILL)   /* (SEQ's SETTINGS: SEQ's tabs, below) */
        glo_tabs(x, ui.gpage);
    else if (ui.page == PG_MIX) {
        static const char *const MP[7] = {"LEVELS", "ROUTING", "MASTER", "DYNAMICS", "FILTERS", "BRK MIX", "CROSS"};   /* (DYNAMICS:
                                          * COMP's and DUCK's timing, what DUCK ducks; 0.9.97 FILTERS) */
        static const char *const MS[7] = {"LEVEL", "ROUTE", "MASTER", "DYN", "FILTER", "BRK MIX", "CROSS"};   /* (5 Dec
                                          * 2026: seven, the short names unless the long ones fit) */
        static const uint8_t MC[7] = {0u, 1u, 2u, 3u, 4u, 5u, 6u};
#if MFX_LAY
        static const char *const MIXT[MIX_N] = {"LEVELS", "BRK MIX", "DUCK", "CROSS", "MASTER"};
        (void)MC, (void)MS, (void)MP;
        tabs_row(x, MIXT, MIXT, NOVICE ? 2u : MIX_N, (int32_t)mix_pos());
#else
        pb_tabs(x, PB_LFO, MC, MS, MP, NOVICE ? 2u : 7u, (int32_t)ui.mpage);
#endif
    } else if (ui.page == PG_SEQ || (ui.page == PG_GLOBAL && ui.gpage == GP_FILL)) {
        char pn[24] = "P", ps[16] = "P", bp[24];   /* LOAF BREAKER: the pattern and (3 Dec 2026, FLEXOR: "P0 + BP0") its
                                          * BRK SEQ pattern, then SELECT's tabs (seq.c pat_tab_pos) */
        int_text((int32_t)pat_cur() + 1, pn + 1);
        if (pat_next >= 0)
            text_cat(pn, ">");
        text_cat(ps, pn + 1);
        pl_name(set2.pl_cur % PL_WHEEL, bp);
        if (!NOVICE && !LB_NOBRK) {  /* (BEGINNER: no BRK SEQ, the pattern alone; LOAF KICKER none) */
            text_cat(pn, "+");
            text_cat(pn, bp);
            text_cat(ps, set2.pl_cur % PL_WHEEL < PL_PATS ? "+" : "+PRE");   /* (no room: a preset's name left out) */
            if (set2.pl_cur % PL_WHEEL < PL_PATS)
                text_cat(ps, bp);
        }
        {
            const char *nm[6], *lg[6];
            nm[0] = ps;
            lg[0] = pn;
            nm[1] = lg[1] = "BAR";
            nm[2] = lg[2] = "LANE";
            nm[3] = lg[3] = "FULL";
            nm[4] = lg[4] = "STEP";
            nm[5] = "GRV";
            lg[5] = "GROOVE";
            uint32_t nt = 6u;
            int32_t on = MS_SCENE && pat_tab_pos() == 5u ? 0 : (int32_t)pat_tab_pos() + 1;
            if (MS_NEW) {
                nm[2] = lg[2] = "KICK KEYS";
                nt = NOVICE ? 2u : 3u;
                on = on > 2 ? 2 : on;
            }
#if LB_NOBRK                             /* (LOAF KICKER: no STEP, the break's step entry) */
            nm[4] = nm[5];
            lg[4] = lg[5];
            nt = 5u;
            on = on == 5 ? 4 : on;
#endif
            {                            /* (all in full when they fit; else the pattern's in full, the rest short) */
                int32_t w = 0;
                for (i = 0; i < nt; i++)
                    w += text_w(&FONT_T, i ? lg[i] : pn);
                if (TABS_R - x - 7 - w < 32) {
                    w = text_w(&FONT_T, pn) - text_w(&FONT_T, ps);
                    for (i = 0; i < nt; i++)
                        w += text_w(&FONT_T, nm[i]);
                    if (TABS_R - x - 7 - w >= 16)
                        nm[0] = pn;
                }
            }
            if (!MS_NEW && pb_split() && !LB_NOKICK)   /* (LOAF BREAKER BREAK: no KICK KEYS page, no mark) */
                tabs_r = PB_MX - 3;
            if (!MS_NEW && ui.seqv == SV_KK) {      /* (18 Dec 2026: page 2, KICK KEYS) */
                static const char *const KK1[1] = {"KICK KEYS"};
                tabs_row(x, KK1, KK1, 1u, 0);
            } else
                tabs_row(x, nm, lg, nt, on);   /* (P1+BP1 BAR LANE FULL STEP GROOVE; BEGINNER
                                          * P1 alone first) */
            if (!MS_NEW && pb_split() && !LB_NOKICK) {
                tabs_r = 238;
                pb_mark(ui.seqv == SV_KK);
            }
        }
    } else if (ui.page == PG_FX && !IS_KFX()) {
        for (i = 0; i < fx_nslots(); i++)   /* (LOAF BREAKER: BEGINNER's two) */
            x = tab(x, MFX_LAY ? (set.fx.slot[i].type ? (set.fx.slot[i].type == FXT_MBCOMP ? "COMP" : BRK_FXT_NAME[set.fx.slot[i].type % BRK_NFXT]) : "-") : SLOT_NUM[i], !sp_tab && i == fx_foc());
        x = tab(x, "SPACE", sp_tab);
        if (!MFX_LAY) {                                /* (0.9.50, FLEXOR: the FX fader, MIX › SENDS K1 / LFO + K4, beside the slots) */
            char m[16] = "FX MIX ";
            pct_text(set.fx.wet, m + 7);
            x = cv_text(x + 2, 1, &FONT_T, m, set.fx.wet > 0.005f ? C_WHITE : C_AMB) + 6;
        }
        text_cat(part, fx_name(fx_foc()));
        if (ui.fx_page) {                /* "< MB COMP X-OVER >", "< FILTER MOD >" */
            text_cat(part, " ");
            text_cat(part, fx_part_name());
        }
        if (x + text_w(&FONT_T, part) + 16 > 236)
            part[0] = 0;
    } else if (ui.page == PG_KICK || KEQ_PG || IS_KFX()) {   /* LOAF BREAKER: the KICK menu: its sections,
                                          * the part (if it fits) */
        if (kick_easy()) {               /* (LOAF BREAKER: BEGINNER's KICK: the sounds, SELECT going round them; its
                                          * pages are the foot's tabs, 0.230, FLEXOR) */
            for (i = 0; i < NDRUMS; i++)
                x = tab(x, DRUM_TAG[i], i == 0u);
            sel_hint = 1;
        } else {
            x = tab_prev(x, ui.ksect % KSECTS == 0u);
            for (i = 0; i < KSECTS; i++)
                x = tab_pad(x, KSECT_NAME[i], i == ui.ksect % KSECTS, 3, 2);   /* (the arrow after them: narrower) */
            x = tab_next(x, ui.ksect % KSECTS == KSECTS - 1u);
            kick_part_name(kick_part(), part);
        }
        if (x + text_w(&FONT_T, part) + 16 > 236)
            part[0] = 0;
    } else if (NOVICE) {             /* SOUNDS: the drum (BEGINNER: KICK first, SELECT round them) */
        for (i = 0; i < NDRUMS; i++)
            x = tab(x, DRUM_TAG[i], i == ui.einst);
        sel_hint = 1;
    } else {                             /* (29 Nov 2026, FLEXOR: EXPERT, the drum's sections, as the KICK menu's; the
                                          * part when it fits) */
#if !LB_CUT_DRUMS                        /* (the CUSTOM: no drums' pages) */
        x = tab_prev(x, psect_cur() == 0u);
        for (i = 0; i < psects(); i++)
            x = tab_pad(x, PSECT_NAME[i], i == psect_cur(), 2, 2);   /* (the
                                          * snare's eight narrower, so MAKE fits) */
        x = tab_next(x, psect_cur() == psects() - 1u);
        if (PSECT_NP[psect_cur()] > 1u)
            text_cat(part, ppage_name(ui.pvoice, perc_pg()));
        if (x + text_w(&FONT_T, part) + 16 > 236)
            part[0] = 0;
#endif
    }
    cap_part(ui.page == PG_KICK || KEQ_PG || IS_KFX() ? "KICK" : IS_PERC ? "DRUMS"
             : 0 ? "BREAK" : dom_name(), part);
    if (sel_hint)                        /* (LOAF BREAKER, 0.230: BEGINNER's sounds, SELECT goes round them) */
        cv_text(236 - text_w(&FONT_T, "SELECT: KICK SN HH CP"), 1, &FONT_T, "SELECT: KICK SN HH CP", C_DIM);
    if (part[0]) {                       /* "< PART >": ALGORITHM turns it */
        char t[24] = "< ";
        text_cat(t, part);
        text_cat(t, " >");
        cv_text(236 - text_w(&FONT_T, t), 1, &FONT_T, t, C_HI);
    }
    cv_blit(0, 30);                      /* (right under the header, on every page) */
}

/* the header, when a page opens or turns to another part: the button as printed and the part as its tab shows it
 * ("GLO PITCH", "EDIT KICK SUB FX", "FX SLOT 2 TREMOLO", "SEQ HAT", "ENV TAP TEMPO") */
static void page_say(void)
{
    char t[48];                          /* (0.9.78: "KICK FX 1 MAGIC MBC X-OVER" is 26: 24 overflowed; app_say keeps 23) */
    t[0] = 0;
    switch (ui.page) {
    case PG_HOME: text_cat(t, ui.hkick ? "KICKS" : "PERFORM"); break;
    case PG_SPLIT: text_cat(t, "SPLIT"); break;
    case PG_CHAOS: text_cat(t, ui.chpg == 3u ? "BRK SEQ" : ui.chpg == 2u ? "SHRED" : ui.chpg ? "CHAOS+" : "CHAOS"); break;
    case PG_HSET: text_cat(t, "DISPLAY"); break;
    case PG_KEQ: text_cat(t, ui.keq_part ? "KICK EQ SHAPE" : "KICK EQ BANDS"); break;
    case PG_GLOBAL: text_cat(t, ui.gpage == GP_FILL ? "GROOVE" : ui.gpage == GP_BREAK ? "BREAK" : GPART[ui.gpage % NGPART]); break;
    case PG_MIX: text_cat(t, ui.mpage == 6u ? "CROSS" : ui.mpage == 5u ? "BREAK MIX" : ui.mpage == 4u ? "FILTERS" : ui.mpage == 3u ? (MFX_LAY ? "DUCK" : "DYNAMICS") : ui.mpage == 2u ? "MASTER" : ui.mpage ? "ROUTING" : "LEVELS"); break;
    case PG_SEQ: text_cat(t, ui.seqv == SV_SCENE ? "SCENE" : ui.seqv == SV_KK ? "KICK KEYS" : SEQ_BRK ? "BREAK" : SEQ_LANE_NAME[ui.seq_lane % NSEQL] ? SEQ_LANE_NAME[ui.seq_lane % NSEQL] : ""); break;
    case PG_TRACK: text_cat(t, TPART[ui.tpage % NTPART]); break;
    case PG_OVL: text_cat(t, ui.opage == 8u ? "REC KNOB ASSIGN" : ui.opage == 7u ? "REC BLACK" : ui.opage == 6u ? "MOTION SETTINGS" : ui.opage == 4u ? "HOME K4" : ui.opage == 3u ? "KNOB ASSIGN" : ui.opage == 2u ? "SEL BLACK" : ui.opage == 1u ? "BLACK" : ui.opage % 9u ? OPAGE_NAME[ui.opage % 9u] : "EFFECTS"); break;   /* (LOAF BREAKER: its tabs;
                                          * 0.9.69: its first EFFECTS, not "ARP ARP") */
    case PG_FX:
        text_cat(t, IS_KFX() ? "KICK FX " : "SLOT ");
        int_text((int32_t)(fx_foc() % BRK_FX_SLOTS) + 1, t + (IS_KFX() ? 8 : 5));
        text_cat(t, " ");
        text_cat(t, fx_name(fx_foc()));
        if (ui.fx_page) {
            text_cat(t, " ");
            text_cat(t, fx_part_name());
        }
        break;
    case PG_KICK:
        text_cat(t, "KICK ");
        text_cat(t, KSECT_NAME[ui.ksect % KSECTS]);
        text_cat(t, " ");
        kick_part_name(kick_part(), t);
        break;
#if !LB_CUT_DRUMS
    default:
        text_cat(t, PERC_VOICE_NAME[ui.pvoice % PERC_VOICES]);
        text_cat(t, perc_pg() >= 4u ? " LAB " : " ");
        text_cat(t, ppage_name(ui.pvoice, perc_pg()));
        break;
#endif
    }
    app_say(dom_name(), t);
}

/* SEL held alone: its combinations, on the strip */
static void draw_help(void)
{
    /* LOAF BREAKER TEST: above, SEL's combinations on any page; below, this page's own ("+": with SEL; on HOME and the
     * pages with no shortcuts of their own: SEL + K1..K4, the functions EDIT KICK's KNOBS gave them). (24 Dec 2026: SEL +
     * PRESETS and SEL x2 with the others; GROOVE's, SYSTEM's and the TRACK's lines no longer true out) */
    static const char *const G[10][2] = {{"+EDIT", "NEXT SOURCE"}, {"+SEQ", "COPY / PASTE"}, {"+ENV", "BUILD / DROP"},
                                         {"+ARP", "GROOVE"}, {"+REC", "ON SEQ ONLY"}, {"+SAVE", "UNDO"},
                                         {"+ALGO", "BREAK"}, {"+PRESETS", "KICK"}, {"+SELECT", "TEMPO"},
                                         {"SEL x2", "LOCKED"}};   /* (LOAF BREAKER 0.201: SEL + a button, one
                                          * table: its domain's second function) */
    static const char *const P[7][4][2] = {
        {{"EDIT HELD", "BIG / CLASSIC VIEW"}, {"EDIT", "NEXT SOUND"}, {"PRESETS", "KICK 1-20"},
         {"SELECT", "NEXT SECTION"}},   /* (0.9.2: EDIT round the sounds (0.266), SELECT the sections (0.264); the
                                          * drums' alike since 29 Nov 2026) */
        {{"SEQ + KEY 1-4", "COPY THE BAR THERE"}, {"SEQ + K1", "SHIFT THE LANE"}, {"SEQ + REC", "CLEAR THE DRUMS"},
         {"+ SAVE", "UNDO"}},
        {{"+ FX", "BYPASS SLOT"}, {"FX + ALGO", "MOVE SLOT"}, {"+ REC", "RESET EFFECT"}, {"PRESETS", "EFFECT TYPE"}},
#if LB_CUSTOM                            /* (the CUSTOM: no TRACKS, no PLAY) */
        {{"", ""}, {"", ""}, {"", ""}, {"", ""}},
#else
        {{"+ PLAY", "START ITEM (TRACKS)"}, {"PLAY", "PLAY THE TRACK"}, {"PRESETS", "THE TRACK"},
         {"ENV HELD", "ITEM IN / OUT (TRACKS)"}},
#endif
        {{"LFO + K1", "BREAK LEVEL"}, {"LFO + K2", "KICK LEVEL"}, {"LFO + K3", "DRUMS LEVEL"}, {"LFO + K", "LEVELS ANYWHERE"}},
        {{"ALGO", "THE BREAK"}, {"K1 - K3", "PITCH, GRAIN, SNAP"}, {"K4", "ITS LEVEL"}, {"+ EDIT", "THE KICK"}},
        {{"+ K1", ""}, {"+ K2", ""}, {"+ K3", ""}, {"+ K4", ""}}};
    int kick = ui.page == PG_KICK || KEQ_PG || IS_KFX();
    uint32_t i, w = ui.page == PG_KICK || IS_PERC ? 0u : ui.page == PG_SEQ && ui.seqv < SV_STEP ? 1u : ui.page == PG_FX ? 2u
                    : !LB_CUSTOM && ui.page == PG_TRACK && ui.tpage < 2u ? 3u : ui.page == PG_MIX ? 4u
                    : ui.page == PG_GLOBAL && ui.gpage == GP_BREAK ? 5u : 6u;
    cv_begin(240, 55, C_BLACK);
    for (i = 0; i < 10u; i++) {          /* (SEL + a button: two columns) */
        int32_t x = i < 5u ? 6 : 124, y = (int32_t)(i % 5u) * 11 - 2;   /* (its letters 3 rows under y, 9 high) */
        const char *b = i == 3u && IS_PERC ? "COPY DRUM" : i == 3u && kick ? "COPY KICK"
                      : i == 3u && ui.page == PG_TRACK && ui.tpage == 7u ? "COPY DROP"
                      : i == 3u && ui.page == PG_SEQ && ui.seqv == SV_KK ? "COPY BANK"
                      : i == 4u && ui.page == PG_SEQ ? "CLEAR LANE"
                      : i == 4u && (ui.page == PG_FX || (ui.page == PG_KICK && KPQ(KP_FX))) ? "RESET EFFECT"
                      : i == 6u && ui.page == PG_HSET ? "VIEW 16/32"   /* (DISPLAY: BRK SEQ's) */
                      : i == 7u && ui.page == PG_KICK && !kp_knobs() && ui.kpage != KP_STYLE ? "PATTERN" : G[i][1];
        cv_text(x, y, &FONT_XS, G[i][0], C_HI);
        cv_text(i < 5u ? 46 : 182, y, &FONT_XS, b, C_WHITE);
    }
    cv_blit(0, 88u);
    cv_begin(240, 49, C_BLACK);
    cv_rect(10, 1, 220, 1, C_LINE);      /* (this page's, under a line) */
    for (i = 0; i < 4u; i++) {
        const char *b = P[w][i][1];
        if (w == 6u)                     /* (the knobs: what KNOBS gave them) */
            b = SK_NAME[selk_fn(i)];
        else if (!w && i == 2u && IS_PERC)
            b = "MEMORY 1-10";
        else if (!w && i & 1u && (NOVICE || LB_CUT_DRUMS))   /* (BEGINNER: EDIT the KICK's pages, SELECT the sounds; the
                                          * CUSTOM: one sound) */
            b = i == 1u && NOT_PERC ? "NEXT SECTION" : P[0][LB_CUT_DRUMS ? 3 : 1][1];
        cv_text(10, 3 + (int32_t)i * 11, &FONT_XS, P[w][i][0], C_HI);
        cv_text(104, 3 + (int32_t)i * 11, &FONT_XS, b, C_WHITE);
    }
    cv_blit(0, 143u);
}

/* (the knobs' arc, LOAF BREAKER TEST .. 0.9.81: the foot's cards' faders since, foot_card) */
static uint8_t foot_bip;                 /* (0.9.82: the last foot_norm's setting both ways, its fader from the middle:
                                          * the DJ filters) */
static float foot_norm(int i)            /* the page's knob i, 0..1, or -1 (no gauge) */
{
    foot_bip = 0u;
    if (ui.page == PG_HOME) {            /* (0.9.82, FLEXOR: the foot's cards a fader where it means something) */
        if (i <= 1 && ui.hkick)
            return -1.0f;                /* (KICKS's K1 LATCH, K2: choices) */
        if (i == 0)
            return set.gate && set.gate < 100u ? (float)set.gate * 0.01f : 1.0f;   /* (OFF: all of each slice, at the
                                          * top: 95 % next to it, FLEXOR) */
        if (LB_NOKICK && i == 3 && !sk_brk(home_k4()))   /* (LOAF BREAKER BREAK: blank) */
            return -1.0f;
        if (i == 3) {                    /* (0.9.86: ARP › HOME K4's function) */
            foot_bip = home_k4() == 18u || home_k4() == SK_BFLT;
            return sk_norm(home_k4(), 0);
        }
        foot_bip = 1u;                   /* (the break's and the drums' filters: LP left, HP right) */
        return 0.5f + 0.5f * brk_clampf(i == 1 ? set.fx.dj : (float)set.kick_dj * 0.01f, -1.0f, 1.0f);
    }
    if (0)
        return i == 0 ? set.gen.complexity : i == 1 ? set.gen.anchor : i == 2 ? set.gen.roll : set.gen.fill;
    if (ui.page == PG_CHAOS && ui.chpg == 3u && NOVICE && (i == 1 || i == 2)) {   /* (BEGINNER's BRK SEQ: HOME's
                                          * two filters) */
        foot_bip = 1u;
        return sk_norm(i == 1 ? SK_BFLT : 18u, 0);
    }
    if (ui.page == PG_CHAOS && ui.chpg)  /* (0.9.95: CHAOS+'s four lists, no fader) */
        return -1.0f;
    if (ui.page == PG_CHAOS)
        return i < 2 ? (float)kx2.chaos[i * 2] * 0.01f : -1.0f;
    if (ui.page == PG_OVL && !ui.opage && i == 0)
        return (float)set.ovl_amt[ovl_last & 15u] * 0.01f;
    if (ui.page == PG_MIX && ui.mpage == 1u && i == 0)
        return set.fx.wet;
    if (ui.page == PG_MIX && ui.mpage == 6u)   /* (5 Dec 2026: CROSS) */
        return xb_norm(i);
    if (ui.page == PG_MIX && ui.mpage == 5u) {   /* (5 Dec 2026: BRK MIX's three levels from 0 dB, its ACTIVE) */
        foot_bip = i < 3;
        return bmx_norm(i);
    }
    if (ui.page == PG_MIX && ui.mpage == 4u && i == 2)   /* (0.9.97: FILTERS' RESO) */
        return (float)set2.freso * 0.01f;
    if (ui.page == PG_FX && !mb_detail(fx_foc()) && !x_detail(fx_foc())) {
        const brk_fxslot_t *sl = fx_sl(fx_foc());
#if MFX_LAY
        if (sp_tab && !IS_KFX())
            return i == 1 ? -1.0f : sp_v[i & 3];
        if (sl->type == FXT_DRIVE && (i == 1 || i == 2))
            return i == 1 ? -1.0f : sl->p[1];
#endif
        return sl->type ? (i == 3 ? sl->mix : sl->p[i & 3]) : -1.0f;
    }
    if (ui.page == PG_KICK && !KCLS_R)
        return -1.0f;                    /* (the big view: its cards have their bars) */
    if (ui.page == PG_KICK)
        return kick_knob_f(i);
#if MFX_LAY
    if (ui.page == PG_MIX && ((!ui.mpage && i == 3) || (ui.mpage >= 2u && ui.mpage <= 3u && i == 0)))
        return !ui.mpage ? set.fx.wet : (float)(ui.mpage == 3u ? set.duck : set.comp) * 0.01f;
#endif
    if (ui.page == PG_MIX && !ui.mpage)
        return i == 0 ? (float)set.brk_level * 0.01f : i == 1 ? set.kick.volume : i == 2 ? set.perc.volume
               : -1.0f;
    return -1.0f;
}
/* the page's knob i (0..3) name, as the foot shows it (LOAF BREAKER 0.9.43: the editor's too) */
static const char *knob_name(int i)
{
    static const char *const KN[NPAGES][4] = {{"GATE", "BRK FLT", "DRUM FLT", "SUB DECAY"},
                                              {"CMPLX", "ANCHOR", "ROLL", "FILL"},
                                              {"P1", "P2", "P3", "MIX"},
                                              {"CLOCK IN", "CLOCK OUT", "", LB_CUT_METRO ? "" : "BPM FINE"},   /* (0.9.81: BPM FINE TUNE, the foot too narrow for it) */
                                              {"", "", "", ""},
#if LB_BIG
                                              {"BREAK", "KICK", "PERC", ""},
#else
                                              {"BREAK", "KICK", "PERC", "SPEAKER"},   /* (0.9.98) */
#endif
                                              {"SLICE", "PITCH", "HITS", "REVERSE"},
                                              {"", "", "", ""},
                                              {"KICK", "PUT", "LOOPS", "BREAK"},
                                              {"AMOUNT", "THRU", "", "LATCH"},   /* (0.9.50: K2 the effect's THRU, K3 RATE or SWEEP: below) */
                                              {"LOW", "MID", "HIGH", "MID FREQ"},
                                              {"VIEW", "WAVE TYPE", "WAVE ZOOM", "BREAK TIME"},
                                              {"", "", "", ""},   /* (HOME's SPLIT: SPLIT_NAME, 8 Dec 2026) */
                                              {"CHAOS", "MATH", "ROLLS", "SEED"}};   /* (0.9.75: HOME's CHAOS) */
    static const char *const KN_PITCH[4] = {"PITCH", "GRAIN", "SNAP", "LEVEL"};   /* (SOUNDS' BREAK) */
    static const char *const KN_GROOVE[4][4] = {{"FX", "DRUMS", "DUCKS", "ROLL"}, {"COMP", "RATIO", "DUCK", "MAX OUT"},
                                                {"C ATTACK", "C RELEASE", "D RELEASE", "D SPARE"},
                                                {"BREAK FLT", "DRUM FLT", "RESO", "KICK SW"}};   /* (0.9.97: FILTERS) */
    static const char *const KN_MORE[3][4] = {{"SKIN", "KICK EQ", "MODE", "AUTO SAVE"},   /* SETUP (K2 WAVE ZOOM: HOME's
                                      * SETTINGS, 0.9.2) */
                                              {LB_CUT_SFX ? "" : "EFFECT", LB_CUT_SFX ? "" : "ON / OFF", "ROLL VIEW", ""},   /* (LOAF BREAKER: EFFECTS; K3 DRUM FILTER, K4 KICK
                                          * SWITCH until 0.9.96: MIX › FILTERS since, FLEXOR; */
                                              {"AMOUNT", "KICK", "DROP", "LENGTH"}};   /* FX SET) */
    static const char *const KN_TRK[8][4] = {{"TRACK", "FROM", "END", ""}, {"", "", "", ""},
                                             {"", "", "", ""}, {"", "RESET", "", "WHAT"},
                                             {"", "", "", ""},
                                             {"", "", "", ""},
                                             {"CHAIN", "STEP", "PATTERN", MS_THEN ? "THEN" : ""},   /* (8 Dec 2026: CHAIN) */
                                             {"CHAIN", "STEP", "BRK PAT", ""}};   /* (BRK CHAIN) */   /* (0.9.50: SONG › BREAK) */
    static const char *const KN_FILL[4] = {"SWING", "FOLLOW", "", ""};   /* (3 Dec 2026: BREAK ROWS gone, FOLLOW on K2) */   /* (LOAF BREAKER: GROOVE; 0.244 FILL gone) */
    static const char *const KN_BK[3][4] = {{"PRESET", "KEY", "EFFECT", ""}, {"", "KEY", "SEL +", "REC MODE"},
                                              {"", "KEY", "KIND", "VALUE"}};   /* (ARP's
                                      * BLACK KEYS, MORE) */
    static const char *const KN_LIGHTS[4] = {"GLOW", "PULSE", "PULSE ON", "STYLE"};   /* (0.9.57: SYSTEM › LIGHTS) */
    static const char *const AS_KNOB[2][4] = {{"SEL+K1", "SEL+K2", "SEL+K3", "SEL+K4"}, {"REC+K1", "REC+K2", "REC+K3", "REC+K4"}};
    static const char *const KN_RB[4] = {"", "KEY", "REC +", ""};   /* (0.9.93: REC BLK) */
    static const char *const HK_KNOB[4] = {"HOME K4", "", "", ""};
    const char *name = ui.page == PG_OVL && ui.opage == 6u ? MS_KNOB[i] : ui.page == PG_OVL && ui.opage == 5u ? MO_KNOB[i] : ui.page == PG_OVL && ui.opage == 4u ? HK_KNOB[i] : ui.page == PG_OVL && (ui.opage == 3u || ui.opage == 8u) ? AS_KNOB[ui.opage == 8u][i] : ui.page == PG_OVL && ui.opage == 7u ? KN_RB[i] : ui.page == PG_OVL && ui.opage ? KN_BK[(ui.opage - 1u) % 2u][i] :
                       ui.page == PG_GLOBAL && ui.gpage == GP_FILL ? KN_FILL[i] : ui.page == PG_GLOBAL &&
                       ui.gpage == GP_LIGHTS ? KN_LIGHTS[i] : RST_ON ? KN_TRK[3][i] : ui.page == PG_TRACK &&
                       ui.tpage ? ui.tpage == 2u ? DP_NAME[dp_part % 3u][i] : KN_TRK[ui.tpage == 9u ? 7u : ui.tpage == 8u ? 6u : ui.tpage == 7u ? 5u : ui.tpage == 6u ? 4u : ui.tpage == 4u ? 2u : (ui.tpage - 1u) & 1u][i] : ui.page == PG_GLOBAL &&
                       ui.gpage >= 2u ? KN_MORE[(ui.gpage - 2u) % 3u][i] : ui.page == PG_GLOBAL && ui.gpage
                       ? KN_PITCH[i] : ui.page == PG_MIX && ui.mpage
                       ? (ui.mpage == 6u ? XB_KNOB[i & 3] : ui.mpage == 5u ? BMX_KNOB[i & 3] : KN_GROOVE[ui.mpage >= 4u ? 3u : ui.mpage == 3u ? 2u : ui.mpage == 2u][i])
                       : KN[ui.page][i];
#if MFX_LAY
    if (ui.page == PG_MIX && (!ui.mpage || ui.mpage == 2u || ui.mpage == 3u)) {
        static const char *const LN[3][4] = {{"BREAK", "KICK", "DRUMS", "FX"}, {"COMP", "MAX OUT", "FILTERS", "SPEAKER"}, {"DUCK", "RELEASE", "TAKES", ""}};
        name = LN[ui.mpage ? ui.mpage - 1u : 0u][i & 3];
    }
#endif
    if (ui.page == PG_OVL && !ui.opage && i == 2)
        name = ovl_time_kind(ovl_last) == 1 ? "RATE" : ovl_time_kind(ovl_last) == 2 ? "SWEEP" : "";
    if (ui.page == PG_SPLIT)
        name = SPLIT_NAME[i & 3];  /* (8 Dec 2026: SPLIT, SPLIT+) */
    if (ui.page == PG_CHAOS)
        name = ui.chpg == 3u ? pl_kname(i) : CH_NAME[i & 3];   /* (0.9.95: CHAOS+; BRKCORE) */
    if (ui.page == PG_OVL && !ui.opage && i == 3 && ovl_last == OV_RISE)
        name = "RETURN";                 /* (0.9.95: RISE's sweep back, no LATCH) */
    if (ui.page == PG_HOME && i == 3 && home_k4() != 10u)
        name = SK_NAME[home_k4() % SK_N];
    if (LB_NOKICK && ui.page == PG_HOME && i == 3 && !sk_brk(home_k4()))
        name = "";                       /* (LOAF BREAKER BREAK: HOME K4 blank unless ARP › HOME K4 gives it HOME's) */   /* (0.9.86: ARP › HOME K4's function; SUB DECAY as ever otherwise) */
    if (ui.page == PG_HOME && i <= 1 && ui.hkick)
        name = i ? "KICK KEYS" : "LATCH";   /* (18 Dec 2026, a TEST: HOME › KICKS) */
    if (ui.page == PG_OVL && ui.opage == 1u && i == 3 && bk_fn(ui.bk_sel) == BKF_ARP)
        name = "ARP FX";                 /* (0.9.45: BLACK KEYS, an ARP key's own effect) */
    if (!LB_CUSTOM && !MS_NOTRK && ui.page == PG_TRACK && !ui.tpage && !RST_ON && i >= 2 && trk_now()->it[ui.trk_cur % TRK_ITEMS] == TI_DROP)
        name = i == 2 ? "STUTTER" : "GAP KEEPS";   /* (0.9.26: a DROP item's K3, K4) */
    if (ui.page == PG_FX)            /* the focused slot's effect: its settings, then MIX */
        name = fx_param_name(ui.fx_focus, (int)i);
    else if (ui.page == PG_KICK)
        name = kick_knob_name((int)i);
    else if (IS_PERC)
        name = perc_kname(ui.pvoice, perc_pg(), (int)i);
    else if (ui.page == PG_KEQ)
        name = KEQ_NAME[ui.keq_part & 1u][i];
#if MS_SCENE
    else if (ui.page == PG_SEQ && ui.seqv == SV_SCENE)
        name = SCENE_NAME[i & 3];
#endif
    else if (ui.page == PG_SEQ && ui.seqv == SV_STEP) {
        static const char *const KN_STEP[4] = {"STEP", "SLICE", "ROLL", "CLEAR"};
        name = KN_STEP[i & 3];
    } else if (ui.page == PG_SEQ && ui.seqv == SV_KK) {
        static const char *const KN_KK[2][4] = {{"BANK", "GRID", "SHIFT", "RESET"}, {"BANK", "TIMING", "REPEAT", "PITCH"}};
        name = KN_KK[ui.kk_edit >= 15u][i & 3];
    } else if (ui.page == PG_SEQ && SEQ_BRK)
        name = i == 3 ? "STEPS" : "";   /* (LOAF BREAKER, 0.234: BREAK, K4 its rows shown) */
    else if (ui.page == PG_SEQ && ui.seq_lane >= SL_KICK) {
        static const char *const KN_LANE[2][4] = {{"FILL", "SOUND", "CLR / 4X4", "LENGTH"},
                                                  {"NOTE", "HITS", "COND", "NUDGE"}};   /* (LOAF BREAKER: a
                                      * step held, its own; K2 what the lane plays: KICK, the drum's SOUND) */
        name = KN_LANE[ui.note_key != 0u][i];
        if (ui.note_key && i == 0 && sl_drum(ui.seq_lane) == DR_HAT)
            name = "HH / OH";            /* (0.9.97: the hat's step closed or open) */
        if (!ui.note_key && i == 1)
            name = sl_kick(ui.seq_lane) ? "KICK" : "SOUND";
        if (NOVICE)              /* (LOAF BREAKER: BEGINNER, no step menu) */
            name = KN_LANE[0][i];
        if (NOVICE && i == 1)
            name = sl_kick(ui.seq_lane) ? "KICK" : "SOUND";
    }
    if (ui.page == PG_GLOBAL && !ui.gpage && i == 2 && !NOVICE)
        name = "METER";              /* (LOAF BREAKER, 0.213: SYSTEM › MIDI K3, EXPERT only) */
    return name ? name : "";
}
/* the foot: the pads, then the page and its knobs with their values */
static int edit_page(void)              /* (0.9.82, FLEXOR: the KICK menu and the drums' big view: no black keys' row;
                                          * the foot their cards, unless a key or SEL is held: their knobs then) */
{
    return (ui.page == PG_KICK && !KCLS_R) || (IS_PERC && PBIG_R);
}
/* LOAF BREAKER (0.9.82, FLEXOR: "ces fameux carrés ... sur les autres pages si ils prennent pas plus de place ... un
 * fader sur l'avancée de certains paramètres quand c'est pertinent, et quand ça ne l'est pas, garder le carré sans la
 * barre"): each knob of the foot a card under the black keys' row, its name, its value, and a fader where the setting
 * has a travel (foot_norm, sk_norm >= 0; a list, a mode, a preset: none). The arc beside the value before */
/* (2 Dec 2026, FLEXOR: ROLL VIEW WAVE) a roll key held shows no picture: the page stays, the foot still the roll's
 * knobs (foot_pad: the key whose knobs the foot shows, ui.shown's or then the hidden roll's) */
/* (2 Dec 2026, FLEXOR: "si ça fait doublon superposé comme ça pas besoin de considérer visuellement le drum filter
 * comme un paramètre de contexte car pour l'utilisateur il n'a pas bougé. Fais ça pour tous les cas de figure
 * similaire") a knob's function as a knob function code (SK_*), or -1: the page's (HOME's four), and the context's
 * (SEL + K, REC + K, a held key's BRK FLT / DRUM FLT); the same on both: no frame, the card as the page's */
static int32_t page_sk(uint32_t i)
{
    static const uint8_t HS[3] = {SK_GATE, SK_BFLT, 18u};   /* (HOME: GATE, BRK FLT, DRUM FLT, then HOME K4's) */
    if (ui.page != PG_HOME || !trk_knob_ok((int)i) || !glo_knob_ok((int)i) || (i <= 1u && ui.hkick))
        return -1;
    return i < 3u ? (int32_t)HS[i] : (int32_t)home_k4();
}
static int32_t pad_sk(int32_t pad, uint32_t i)   /* (a held key's knob that is HOME's own: the rolls' K2 BRK FLT and K3
                                          * DRUM FLT; a name alone says no more: a roll's DECAY is not the SUB's) */
{
    return pad < 0 || pad > PAD_ROLL32 ? -1 : i == 2u ? 18 : -1;   /* (K2 START since 6 Dec 2026) */
}
static int foot_pad_hidden(void) { return ui.pad_focus >= 0 && ui.pad_focus <= PAD_ROLL32 && rv_mode() == RV_WAVE; }
static int32_t foot_pad(void) { return ui.shown >= 0 ? ui.shown : foot_pad_hidden() ? ui.pad_focus : -1; }
static uint8_t fc_mask;                  /* (the cards framed at the last draw, a bit each: the probe fctx) */
static uint8_t fc_ctx;                   /* (1 Dec 2026, FLEXOR: "ok pour le cadre") the card's context: 0 the page's, 1 a key
                                          * held (black or white), 2 SEL, 3 REC: its frame in the skin's white, secondary,
                                          * hot colour */
static void foot_card(uint32_t i, const char *name, uint16_t ncol, const char *v, float norm, int bip)
{                                        /* (2 Dec 2026, FLEXOR: "un mix de bandeau et contour", on the Knob Cards Lab:
                                          * the card outlined, its name in a band on top, the value centred under it, the
                                          * fader at its foot; a context's card: a 2 px frame and the band in the
                                          * context's colour, the name black on it) */
    int32_t x = 2 + (int32_t)i * 60, t = fc_ctx ? 2 : 1;
    uint16_t cc = fc_ctx == 2u ? C_AMB : fc_ctx == 3u ? C_HI : C_WHITE, fr = fc_ctx ? cc : C_LINE;
    cap_card(i, name, v, norm, bip, fc_ctx);
    cv_rect(x, 15, 56, 33, fr);          /* (the band 15..25, FONT_T's 8 rows of ink 2 under its y; the body from 26, the
                                          * value's ink (FONT_XS 9 rows 3 under its y) centred above the fader) */
    cv_rect(x + t, 27, 56 - 2 * t, 21 - t, C_BLACK);   /* (the band 12 rows since 15 Dec 2026: a Q's tail clear of it) */
    if (name[0])                         /* (15 Dec 2026: each centred on its own letters in its room, text_in: the
                                          * name in the band, the value above the fader or, none, in the whole body) */
        text_in(x + t, 15, 56 - 2 * t, 12, name, fc_ctx ? C_BLACK : ncol == C_GRAY ? C_WHITE : ncol, 0, 0);
    if (v[0])
        text_in(x + t, 27, 56 - 2 * t, norm >= 0.0f ? 15 : 21 - t, v, C_WHITE, 1, 0);
    if (norm >= 0.0f) {
        int32_t w = (int32_t)(46.0f * brk_clampf(norm, 0.0f, 1.0f) + 0.5f);
        uint16_t on = fc_ctx ? cc : C_HI;
        cv_rect(x + 5, 42, 46, 2, C_BLOCK);
        if (bip) {                       /* (both ways: from the middle, its notch) */
            cv_rect(x + 5 + (w < 23 ? w : 23), 42, w < 23 ? 23 - w : w - 23, 2, on);
            cv_rect(x + 27, 41, 2, 4, C_GRAY);
        } else
            cv_rect(x + 5, 42, w, 2, on);
    }
}
static void draw_foot(const brk_status_t *st)
{
    uint32_t i;
    char t[16];
    int ed = edit_page();
    draw_tabs();
    if (ed && !ui.sel_foot && ui.shown < 0 && foot_pad() < 0 && !ui.x2_focus && !ui.kil_focus) {
        if (ui.page == PG_KICK)          /* (the part's knobs: its cards, as large as they were) */
            kick_cards();
        else if (!LB_CUT_DRUMS)
            perc_cards();
        return;
    }
    {                                    /* (0.9.86, FLEXOR: SEQ, no black keys' row: its cards alone, 34 rows from y 206,
                                          * the grid down to 205) */
        int sq = ui.page == PG_SEQ || TALL_PAGE || BMX_PAGE;   /* (6 Dec 2026: BRK MIX too; 1 Dec 2026, FLEXOR: BRK SEQ as SEQ, "tout voir"; 4 Dec 2026 the
                                          * black keys' pages, their keys drawn above) */
        cv_begin(240, sq ? 34u : 48u, C_BLACK);
        if (TALL_PAGE)
            cv_oy = -14;                 /* (1 Dec 2026, FLEXOR: BRK SEQ's cards down to the screen's bottom, 207..239,
                                          * a black row over them) */
        else if (sq)
            cv_oy = -15;
        else if (ed)
            cv_oy = -8;                  /* (a key or SEL held: its knobs, no keys' row) */
        if (sq)
            ed = 1;                      /* (no keys' row below) */
    }
    for (i = 0; !ed && i < 11u; i++) {   /* (LOAF BREAKER: each key's function, the layout's) */
        uint32_t f = bk_fn_shown(i);
        int on = f == BKF_ARP ? arpk_on(i) : f == BKF_NTE ? ntk_on(i) : bkf_lit(f, st);
        int32_t x = 2 + (int32_t)i * 21;
        cv_rect(x, 0, 20, 14, on ? C_HI : C_BLOCK);
        cv_text(x + (20 - text_w(&FONT_T, BKF_NAME[f])) / 2, 1, &FONT_T, BKF_NAME[f], on ? C_BLACK : C_GRAY);
    }
    for (i = 0; i < 4u; i++) {
        const char *name = knob_name((int)i);
        fc_ctx = (uint8_t)(ui.sel_foot == 2u && reck_fn(i) ? 3u : ui.sel_foot == 1u ? 2u :
                           (ui.shown >= 100 && !NOVICE) || (ui.x2_focus && i <= (LB_KM2 ? 1u : 0u)) || ui.kil_focus ||
                           (k16_down && i != 2u) ||
                           (foot_pad() >= 0 && pad_knob_name(foot_pad(), (int)i)) ? 1u : 0u);
        if (!fc_ctx && ui.page == PG_GLOBAL && ui.gpage == 2u && i == 2u && !ui.sel_foot)
            fc_ctx = 3u;                 /* (3 Dec 2026, FLEXOR: SETUP's K3 MODE stands out, framed in the bright colour) */
        if (fc_ctx && page_sk(i) >= 0) { /* (2 Dec 2026: the context's knob the page's own: not framed) */
            int32_t cs = fc_ctx == 3u ? (int32_t)reck_fn(i) - 1 : fc_ctx == 2u ? (int32_t)selk_fn(i) :
                         ui.shown < 100 ? pad_sk(foot_pad(), i) : -1;
            if (cs == page_sk(i))
                fc_ctx = 0u;
        }
        fc_mask = (uint8_t)(i ? fc_mask : 0u) | (uint8_t)(fc_ctx ? 1u << i : 0u);
        if (ui.sel_foot == 2u && reck_fn(i)) {   /* (0.9.93: REC + K1-K4: those given a function; the others the
                                          * page's, below) */
            selk_value(reck_fn(i) - 1u, 0, t);
            foot_card(i, SK_NAME[(reck_fn(i) - 1u) % SK_N], C_HI, t, sk_norm(reck_fn(i) - 1u, 0), 0);
            continue;
        }
        if (ui.sel_foot == 1u) {         /* LOAF BREAKER (0.258, FLEXOR): SEL held or locked (SEL x2): the knobs are
                                          * SEL + K1-K4's, their functions (EDIT KICK › KNOBS) and their values */
            selk_value(selk_fn(i), 0, t);
            foot_card(i, SK_NAME[selk_fn(i)], C_AMB, t, sk_norm(selk_fn(i), 0), 0);
            continue;
        }
        if (ui.shown >= 100 && !NOVICE) {   /* (5 Dec 2026: BEGINNER, a key held: the page's knobs, not blanks) */           /* a white key held: its loop, or its slice's effect */
            if (KEYL)
                slx_knob_value(ui.shown - 100, (int)i, t);
            else
                key_knob_value(ui.shown - 100, (int)i, t);
            foot_card(i, KEYL ? SLX_KNOB[i] : KEY_KNOB[i], C_HI, t, -1.0f, 0);
            continue;
        }
        if (k16_down && i != 2u) {       /* (18 Dec 2026: HOME › KICKS's key 16 held: its own, K3 the page's) */
            k16_value(i, t);
            foot_card(i, K16_KNOB[i], C_HI, t, -1.0f, 0);
            continue;
        }
        if (ui.x2_focus && i == 0u && ui.shown < 100) {   /* (0.9.48: X2 held: K1 its LATCH) */
            foot_card(0u, "LATCH", C_HI, set.half_mt_off & (8u << ((ui.x2_focus - 1u) % 3u)) ? "OFF" : "ON", -1.0f, 0);
            continue;
        }
#if LB_KM2
        if (ui.x2_focus && i == 1u && ui.shown < 100) {   /* (22 Dec 2026: and K2 ROLL SUB) */
            k2_value(K2_ROLL, t);
            foot_card(1u, "ROLL SUB", C_HI, t, -1.0f, 0);
            continue;
        }
#endif
        if (ui.kil_focus && ui.shown < 100) {   /* LOAF BREAKER: KIL held: K1 its LATCH, K2 MUTES (0.9.85), K4 LINK TO
                                          * (3 Dec 2026), K3 LINK FX (5 Dec 2026) */
            t[0] = 0;
            pad_knob_value(BKF_KIL, (int)i, t);
            foot_card(i, i == 3u ? "LINK TO" : i == 2u ? "LINK FX" : i ? "MUTES" : "LATCH", C_HI, t, -1.0f, 0);
            continue;
        }
        if (foot_pad() >= 0 && pad_knob_name(foot_pad(), (int)i)) {   /* a pad held: its own settings (1 Dec 2026, FLEXOR:
                                          * a knob it leaves empty shows the page's, below, as it turns) */
            name = pad_knob_name(foot_pad(), (int)i);
            t[0] = 0;
            pad_knob_value(foot_pad(), (int)i, t);
            foot_card(i, name, C_HI, t, -1.0f, 0);
            continue;
        }
        if (!trk_knob_ok((int)i) || !glo_knob_ok((int)i) || nk_cut((int)i)) {   /* (LOAF BREAKER: BEGINNER, a knob it leaves out: blank) */
            foot_card(i, "", C_GRAY, "", -1.0f, 0);
            continue;
        }
        knob_value((int)i, t);
        {
            float nv = name[0] ? foot_norm((int)i) : -1.0f;
            foot_card(i, name, ui.page == PG_FX ? (fx_sl(fx_foc())->on || (MFX_LAY && sp_tab && !IS_KFX()) ? C_HI : C_DIM)
                               : C_GRAY, t, nv, foot_bip);
        }
    }
    cv_oy = 0;
    fc_ctx = 0;
    cv_blit(0, ui.page == PG_SEQ || TALL_PAGE || BMX_PAGE ? 206u : 192u);
}

void app_ui_init(void)
{
#if defined(PLAT_HOST) && !defined(PLAT_WEB) && !LB_BIG
    if (!rl_ok())                        /* (0.9.93: the simulator's scenarios, on FLEXOR LAYOUT, written with REC
                                          * recording: REC MODE CLASSIC there unless one sets it) */
        (void)rl_at(0u);
#endif
#if LB_HANDS
    pfull_boot();                        /* (hands: the patterns written) */
#endif
    flexor_lay_fix(0);                   /* (0.9.58: FLEXOR LAYOUT's key 5 RISE, once) */
    lu_reset();                          /* (18 Dec 2026: KICK › MORE › LEVEL: no measure going on, no reading) */
#if LB_KM2
    memset(mk_s, 0, sizeof mk_s);        /* (22 Dec 2026: MAKE: no kick's own kept) */
#endif
    ab_take();                           /* (LOAF BREAKER: TOOLS' A/B: the kick as it was saved) */
    ui.kpreset = (uint8_t)kpre_mem(set.kslot);   /* (0.9.2: the PRESET page names the kick's own) */
    ui.blocks = (uint8_t)(set.bkeys.bk[BK_VIEW] & 1u);   /* (0.9.2: HOME's VIEW as it was left) */
    ui.ksect = 0u;                       /* (LOAF BREAKER, 0.253, FLEXOR: the KICK menu opens on ATTACK's PRESET, the
                                          * built-in kicks first; 0.205-0.252 on BODY, its MIX) */
    ui.ppage = PP_PRESET_PAGE;           /* (29 Nov 2026, FLEXOR: the drums open on their PRESET tab, as the kick on P) */
#if !(defined(PLAT_HOST) && !defined(PLAT_WEB) && !LB_BIG)
    ui.seqv = SV_BAR;                    /* (29 Nov 2026, a TEST: SEQ opens on BAR; the simulator's scenarios on the grid) */
#else
    home_flat = 1u;                      /* (18 Dec 2026: the simulator's scenarios, written on HOME's one round) */
#endif
#if CH_LOGO
    if (splash_t <= 1u)                  /* LOAF BREAKER: the splash stays (no clock when it was drawn: from now) */
        splash_t = plat_ms() | 1u;
#else
    lcd_fill(0, 0, 240, 240, C_BLACK);
#endif
    ui.last_step = ui.last_slice = -2;
    ui.intro = 1u;                       /* the start screen first */
    ui.intro_t0 = plat_ms();
    ui.intro_drawn = 0u;
    ui.touched = 0u;
    ui.pad_focus = ui.key_focus = -1;
    ui.shown = -1;
    ui.redraw = RG_HEAD;
    if (st_alien)                        /* (3 Dec 2026, issue #6: another firmware's saves, CHOPPAH's say, left unread) */
        app_say("ANOTHER FIRMWARE'S SAVE", "NOT READ: A FRESH START");
}

#include "held.c"                        /* (a black key held: its knobs) */
void app_frame(void)
{
    brk_status_t st;
    const brk_break_t *b;
    uint32_t now = plat_ms(), hdr, rain_m;
    spk_poll();                          /* (0.9.98: MIX › LEVELS K4 SPEAKER) */
    if (park.on && !playing_now() && !wiped)   /* (0.9.99: a group left changed while playing, written once stopped) */
        (void)park_save();
    bw_before();
    input();
    bw_after();
    kil_link_poll();
    scene_poll();
    pbp_poll();                          /* (3 Dec 2026: the pattern come in, its BRK SEQ pattern) */
    {                                    /* (7 Dec 2026: the header's BRK SEQ pattern, redrawn when it changes) */
        static uint32_t hsig = 0xFFFFFFFFu;
        uint32_t s = set2.pl_cur | (uint32_t)pl_next << 8 | (uint32_t)poly_heard() << 16 | (uint32_t)NOVICE << 17 |
                     (uint32_t)(ch_run + 1) << 18 | (uint32_t)(ch_pend + 1) << 22 | (uint32_t)(bch_run + 1) << 26 | (uint32_t)(bch_pend + 1) << 29;
        if (s != hsig) {
            hsig = s;
            ui.redraw |= RG_HEAD;
        }
    }
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the lights, the still screen; nothing else) */
        leds();
        if (!ctl.drawn) {
            ctl.drawn = 1u;
            ctl_draw();
        }
        return;
    }
    wipe_step();                         /* (LOAF BREAKER, 0.263: WIPE MEMORY, a sector a frame) */
    {                                    /* LOAF BREAKER TEST: GLO MORE's METER: the audio's load (average and peak, % of
                                          * its block), the strips sent to the screen and the passes, a second's worth */
        static uint32_t m_t, m_frames, m_blits, m_sum, m_n, m_pk;
        uint32_t c = plat_cpu_pct();
        m_frames++;
        m_sum += c;
        m_n++;
        m_pk = c > m_pk ? c : m_pk;
        if (now - m_t >= 1000u) {
            if (0) {
                char a[24] = "CPU ", v[24] = "IMG ", n[8];
                int_text((int32_t)(m_sum / m_n), n);
                text_cat(a, n);
                text_cat(a, "% PK ");
                int_text((int32_t)m_pk, n);
                text_cat(a, n);
                text_cat(a, CPU2_ON && plat_cpu2_on() ? "% 2C" : "% 1C");   /* (30 Nov 2026: the cores at work) */
                int_text((int32_t)(ui_blits - m_blits), n);
                text_cat(v, n);
                text_cat(v, " FR ");
                int_text((int32_t)m_frames, n);
                text_cat(v, n);
                app_say(a, v);
            }
            m_t = now;
            m_frames = m_sum = m_n = m_pk = 0u;
            m_blits = ui_blits;
        }
    }
    break_poll();
    if (splash_t) {                      /* LOAF BREAKER: the splash 1.5 s, then the start screen from its start */
        if (now - splash_t < 1500u) {
            static uint32_t gl_drawn;    /* (the glitch, settling in the first 700 ms, a frame each 40 ms) */
            if (now - splash_t < 760u && now - gl_drawn >= 40u) {
                gl_drawn = now;
                splash_glitch(now - splash_t);
            }
            ui.touched = 0u;
            return;
        }
        splash_t = 0u;
        ui.intro_t0 = now;
        ui.intro_drawn = 0u;
        ui.redraw = RG_ALL;
    }
    leds();
    if (ui.intro) {                      /* any key or button opens the slicer (PLAY also starts the break) */
        if (ui.touched || now - ui.intro_t0 > 16u * INTRO_STEP + INTRO_HOLD)
            intro_end();
        else {
            intro_draw(now);
            return;
        }
    }
    if (0 && set.tut == TUT_ASK && !ui.lobo_t) {   /* LOAF BREAKER (0.229): the mode asked, after the start screen (0.236:
                                          * and after RESET ALL's own screen) */
        ask_draw();
        return;
    }
    if (news_up()) {                     /* (18 Dec 2026: WHAT'S NEW, once) */
        if (!news_drawn) {
            news_drawn = 1u;
            lcd_fill(0, 0, 240, 240, C_BLACK);
            news_draw();
        }
        leds();
        return;
    }
    if ((ui.page == PG_TRACK) != (ui.drawn_page == PG_TRACK)) {   /* into or out of ENV: the whole screen again */
        lcd_fill(0, 44, 240, 148, C_BLACK);
        ui.redraw = RG_ALL;
    }
    ui.drawn_page = ui.page;
    if (build_p >= 0.0f && trk_drop_brk() && !ui.drop_asked) {   /* LOAF BREAKER
                                          * (crossbreed): MORE's DROP BRK asked for in the bar that ends in the drop
                                          * (break_poll swaps it in on the drop's step) */
        brk_status_t bs;
        brk_status(&bs);
        if (bs.bar16 >= 0 && (ui.drop_early || build_p * (float)build_len + (float)(15 - bs.bar16) >= (float)build_len)) {
            ui.drop_asked = 1u;
            if (trk_drop_brk() - 1u != set.brk) {
                brk_by_drop = 1u;
                break_ask(trk_drop_brk() - 1u);
                brk_by_drop = 0u;
            }
        }
    }
    /* (BUILD's TEMPO RISE gone, 29 Nov 2026, FLEXOR: "supprime le tempo rise"; set.drop_accel, as the DROP BANK's
     * bytes keep it, read by nothing now) */
    if (build_p >= 0.0f && now - ui.build_said >= 250u) {   /* LOAF BREAKER: the build, how far */
        char t[8];
        ui.build_said = now;
        int_text((int32_t)(build_p * 100.0f + 0.5f), t);
        text_cat(t, "%");
        if (drop_ppick && (drop_last == 3u || (!drop_kpick && brk_next < 0)))
            drop_ppick_say();            /* (1 Dec 2026: the BRK SEQ pattern for the drop, turned last) */
        else if (drop_kpick && (drop_last == 2u || brk_next < 0))
            drop_kpick_say();            /* (the kick for the drop, turned after the break) */
        else if (brk_next >= 0)          /* (29 Nov 2026, FLEXOR: "priorité à ça sur le bandeau du haut": a break picked
                                          * in the build stays in the header, not the build's %, so the breaks can be
                                          * turned through and read until the drop takes it) */
            app_say("AT THE DROP", break_name((uint32_t)brk_next));
        else
            app_say("BUILD", t);
    }
    {                                    /* LOAF BREAKER: a build begun: its own kick (DROP's PRESETS, a track's DROP
                                          * item's K1), the one before back at the drop (or stopped) */
        static int b_was;
        int b = build_p >= 0.0f;
        if (b && !b_was && drop_kick_want && drop_kick_want <= KICK_MEMS &&
            drop_kick_want - 1u != set.kslot % KICK_MEMS) {
            drop_kick_back = (uint8_t)(set.kslot % KICK_MEMS + 1u);
            kick_mem_go(drop_kick_want - 1u);
        }
        b_was = b;
        if (drop_kick_back && !playing_now()) {   /* (LOAF BREAKER, 0.211: st is filled further down: it was read
                                          * before it, the build's kick sometimes back at once) */
            kick_mem_go(drop_kick_back - 1u);
            drop_kick_back = drop_kick_want = 0u;
        }
        if (drop_ppick && (!playing_now() || (b && (gap_live || (build_last_bar() && loop_last16())))))
            drop_ppick_in();             /* (1 Dec 2026: the BRK SEQ pattern picked: stopped, now; playing, in the GAP or
                                          * the build's last 16th, for the drop's first step) */
        if (drop_kpick && !playing_now()) {   /* (stopped before the drop: the kick picked, now) */
            kick_mem_go(drop_kpick - 1u);
            drop_kpick = drop_last = 0u;
        }
        if (!b)
            drop_kearly = 0u;
        else if (!drop_kearly && playing_now()) {   /* (29 Nov 2026, FLEXOR: "le premier kick du drop, ce sera quand
                                          * même le kick du build ... gagner un peu d'avance ... que ce soit lui qui soit
                                          * prioritaire et qui passe avant, quitte à anticiper": the drop's kick (picked in
                                          * the build, AFTER DROP KICK, or the one from before) in ahead, in the GAP's
                                          * silence or the build's last 16th, so the drop's first kick is it) */
            brk_status_t bs;
            uint32_t k = drop_kick_target();
            brk_status(&bs);
            if (k && (gap_live || (build_last_bar() && loop_last_beat()))) {
                if (k - 1u != set.kslot % KICK_MEMS)
                    kick_mem_go(k - 1u);
                drop_kick_back = 0u;
                drop_kearly = (uint8_t)k;
            }
        }
    }
    if (drop_n != ui.drop_seen) {        /* LOAF BREAKER: a DROP: the screen's flash, 0.9 s; the next pattern (its
                                          * drums already playing: the render took them at the drop) */
        ui.drop_seen = drop_n;
        ui.drop_t = now | 1u;
        if (ui.drop_pat < NPAT_ALL) {    /* (LOAF BREAKER: from another group: in now, from its objects) */
            if (pat_go(ui.drop_pat)) {
                pat_next = -1;
                pat_apply();
                set_dirty = 1u;
                if (!MS_NOLAND && ch_drow >= 0 && ch_drow < 8 && (!MS_NOCHAIN && ch_run >= 0)) {   /* (15 Dec 2026: a chain's drop: the chain on from its place) */
                    if (MS_THEN && ch_dc >= 0) {
                        ch_run = ch_dc;
                        ch_rnd = 0u;
                    }
                    ch_pos = ch_drow;
                    ch_seen = (int32_t)pat_cur();
                    ch_adv = 0u;
                }
            }
            ui.drop_pat = 0xFFu;
        }
        drop_chp = (uint8_t)((!MS_NOCHAIN && ch_run >= 0) ? ch_pos + 1 : (!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0) ? bch_pos + 9 : 0);   /* (the chain's place as the drop came: the scenarios') */
        ch_drow = -1;
        drop_kat = (uint8_t)(set.kslot % KICK_MEMS + 1u);   /* (the kick as the drop came: the scenarios' check) */
        {                                /* (the drop's kick, unless in ahead already: 29 Nov 2026) */
            uint32_t k = drop_kick_target();
            if (k && k - 1u != set.kslot % KICK_MEMS)
                kick_mem_go(k - 1u);
        }
        drop_kick_back = 0u;
        drop_kick_want = 0u;
        track_dropped();                 /* (a track: on from there) */
        if (drop_kpick) {                /* (29 Nov 2026: the kick picked in the build, over the build's own, the one
                                          * before it and a track item's) */
            if (drop_kpick - 1u != set.kslot % KICK_MEMS)
                kick_mem_go(drop_kpick - 1u);
            drop_kpick = 0u;
        }
        if (drop_ppick)                  /* (1 Dec 2026: not in ahead: at the drop) */
            drop_ppick_in();
        if (pbp_drop)                    /* (the drop has come: its pattern's pick by the next pbp_poll, or none) */
            pbp_drop = 2u;
        drop_last = drop_kearly = 0u;
    }
    if (ui.drop_t && now - ui.drop_t > 900u)   /* (LOAF BREAKER: the drop: the lights strobe 0.9 s, the screen as it
                                          * is: no flash screen) */
        ui.drop_t = 0u;
    if (ui.lobo_t) {                     /* RESET ALL's screen: 3 s, or until a key or button (after its own turn) */
        if (now - ui.lobo_t > 3000u || (ui.touched && now - ui.lobo_t > 500u)) {
            ui.lobo_t = 0u;
            lcd_fill(0, 0, 240, 240, C_BLACK);
            ui.redraw = RG_ALL;
            if (0 && set.tut == TUT_ASK) {    /* (LOAF BREAKER, 0.236, FLEXOR: RESET ALL as a first start: the screen state as
                                          * at power-on, the start screen, then the mode asked) */
                memset(&ui, 0, sizeof ui);
                keasy_pg = 0u;
                ask_sel = 1u;
                ask_drawn = 0xFFu;
                app_ui_init();
                return;
            }
        } else {
            ui.touched = 0u;
            return;
        }
    }
    ui.touched = 0u;
    brk_status(&st);
    b = brk_get_break();
    {                                    /* LOAF BREAKER: AUTO SAVE. A change waits a minute, then is saved once PLAY
                                          * has been stopped 20 s (a flash write stalls the sound: never while playing;
                                          * 0.9.26, FLEXOR: 10 s after the sound's end came too soon; touching the FM-1
                                          * meanwhile holds nothing: "aucun problème tant que play est arrêté depuis 20
                                          * sec") */
#define AS_REST 20000u                   /* (AUTO SAVE: stopped this long first) */
        static uint32_t dirty_t, stop_t; /* (stop_t: when the break last played) */
        if (st.playing || !stop_t)
            stop_t = now | 1u;
        out_sound = 0u;
        if (!set_dirty || !set.auto_save || wiped || wipe_at)
            dirty_t = 0u;
        else if (!dirty_t)
            dirty_t = now | 1u;
        else if (now - dirty_t >= 60000u && !st.playing && now - stop_t >= AS_REST && !ui.lobo_t &&
                 !LUALL_R) {              /* (18 Dec 2026: nor during KICK › MORE › LEVEL's MATCH ALL: its end first) */
            int ok = store_all();
            set_dirty = 0u;
            dirty_t = 0u;
            app_say("AUTO SAVE", ok ? "DONE" : "FAILED");
        }
    }
    {                                    /* LOAF BREAKER: the battery's level, looked at every 2 s (the header) */
        static uint32_t bat_t;
        static int bat_seen = -2;
        if (now - bat_t >= 2000u) {
            int bat = plat_battery();
            bat_t = now;
            if (bat != bat_seen) {
                bat_seen = bat;
                ui.redraw |= RG_HEAD;
            }
        }
    }
    if (!LB_CUSTOM && !MS_NOTRK)
        track_poll(&st);                 /* LOAF BREAKER: a track playing: its next item */
    {                                    /* LOAF BREAKER: a STUTTER build: the break rolled, 8ths, 16ths, then 32nds,
                                          * let go at the drop */
        static const float BF[3] = {0.0f, 0.5f, 0.75f};   /* (0.9.50, FLEXOR: SONG › BREAK, ROLL from) */
        uint32_t br = MS_NOBROLL ? 0u : bk_broll();
        float f = br & 1u && b_style != DS_STUTTER && !b_stut ? BF[(br >> 2) % 3u] : 0.0f, q = (build_p - f) / (1.0f - f);
        int want = build_p >= f && build_len && ((!MS_NOSTYLES && b_style == DS_STUTTER) || b_stut || br & 1u)
                   ? (q < 0.5f ? PAD_ROLL8 : q < 0.8f ? PAD_ROLL16 : PAD_ROLL32) : -1;
        if (want != build_stut) {
            if (build_stut >= 0)
                brk_pad(build_stut, 0);
            if (want >= 0)
                brk_pad(want, 1);
            build_stut = (int8_t)want;
        }
    }
    {                                    /* LOAF BREAKER: PERFORM and GENERATOR show the CDJ view (the default);
                                          * HOME held 0.35 s there: the slice blocks instead, held again: the CDJ
                                          * view (HOME's next part not taken); ~30 times a second (0.254) */
        int home = ui.page == PG_HOME || 0;
        if (!(ui.btn & 1u << B_HOME))
            ui.cdj_skip = 0u;
        ui.cdj = (uint8_t)(home && ui.page != PG_HSET && (ui.page == PG_HOME && ui.hkick ? kkv_view() != 0u : !ui.blocks));   /* (19 Dec
                                          * 2026: KICKS's TOP and SCROLL views scroll too) */
        if (ui.cdj && now - ui.panel_drawn >= 33u) {   /* (about 30 times a second: 0.178-0.253 20, FLEXOR 0.254: 30
                                          * again, smoother) */
            ui.redraw |= RG_BLOCKS;
            ui.panel_drawn = now;
        }
    }
    if (!MS_NOCHAIN) chain_stop_poll(st.playing);         /* (stopped mid-chain: back to its first place) */
    if (!MS_NOCHAIN) chain_poll();                        /* (8 Dec 2026: SONG › CHAIN, its next pattern at the end of this one: once a
                                          * step, the pattern just come in still on that last step) */
    if (pat_next < 0 && (!MS_NOCHAIN && ch_next >= 0) && st.playing && st.bar64 >= 0 && CH_STEP(st) != ch_at &&
        ((uint32_t)st.pat_pos + 1u) % pat_full16() == 0u && !grp_blocked((uint32_t)ch_next)) {
        pat_next = (int8_t)ch_next;
        pat_next_full = 1u;
        ch_adv = 2u;                     /* (asked by the chain: its place moves on as it comes in, the same pattern too) */
    }
    if (pat_next >= 0 && (!st.playing || (pat_next_full ? st.bar64 >= 0 &&   /* (2 Dec 2026: picked by hand,
                                          * at the end of the pattern playing's longest lane) */
                                                          ((uint32_t)st.pat_pos + 1u) % pat_full16() == 0u
                                          : st.step >= 0 && (uint32_t)st.step + 1u >= pat_len()))) {
        int chn = ch_adv == 2u && (!MS_NOCHAIN && ch_run >= 0) && pat_next == ch_next;   /* (the chain's own next) */
        int ok = pat_go((uint32_t)pat_next);   /* the pattern picked: in for the loop's next round (its last step
                                          * plays; LOAF BREAKER: another group's, read in now; refused: this one's
                                          * changes not saved, playing) */
        pat_next = -1;
        ch_adv = (uint8_t)(chn && ok);   /* (8 Dec 2026: the chain on to its next place; chain_poll keeps it) */
        if (chn && ok) {
            if (MS_THEN && ch_nrun != ch_run) {
                ch_run = ch_nrun;
                ch_rnd = 0u;
            } else if (MS_THEN && ch_nrow <= ch_pos && ch_rnd < 250u)
                ch_rnd++;
            ch_pos = ch_nrow;
            ch_seen = (int32_t)pat_cur();
            ch_adv = 0u;
        }
        if (ok) {
            if (st.playing) {
                brk_rewind();            /* LOAF BREAKER: from its step 1 and the drums' first bar, whatever the
                                          * lengths were */
                ch_at = CH_STEP(st);     /* (a chain picked too: its next place asked on this same step, its first
                                          * was never heard) */
            }
            pat_apply();
            set_dirty = 1u;
        }
        ui.redraw |= RG_HEAD | RG_BLOCKS | RG_FOOT;
    }
    if (st.step != ui.last_step || st.slice != ui.last_slice) {   /* the playhead moved */
        ui.last_step = st.step;
        ui.last_slice = st.slice;
        ui.redraw |= RG_WAVE | RG_BLOCKS;
    }
    if (ui.keys != ui.last_keys) {
        ui.last_keys = ui.keys;
        ui.redraw |= RG_BLOCKS;
    }
#if LB_NOBRK                             /* (LOAF KICKER: the strip is the scope, every page; drawn as it moves) */
    {
        static uint32_t sw;
        if (scope_w != sw) {
            sw = scope_w;
            ui.redraw |= RG_WAVE;
        }
    }
#endif
    scope_on = (uint8_t)(LB_NOBRK || ui.page == PG_HOME || 0 || ui.page == PG_KICK ||
                         (ed_live_t && plat_ms() - ed_live_t < 1500u));   /* (0.9.43: the editor's LIVE view) */   /* (LOAF BREAKER: the
                                          * scrolling wave's work in the render, only where it shows) */
    if (pl_next < PL_WHEEL || (!MS_NOCHAIN && !MS_NOBCH && bch_run >= 0)) {   /* (POLY: a pattern asked, in at the bar's end; a BRK CHAIN's bars) */
        brk_status_t ps;
        brk_status(&ps);
        poly_frame(&ps);
    }
    if (ui.page == PG_CHAOS && ui.chpg == 3u && now - ui.panel_drawn >= 50u) {   /* (POLY: the lanes' steps playing) */
        ui.redraw |= RG_BLOCKS;
        ui.panel_drawn = now;
        if ((pl_scr_at ^ set2.pl_cur) == 128u && !ui.msg_until && !NOVICE) {   /* (24 Dec 2026: the built-in preset
                                          * playing changed by hand: that isn't saved, said once, the edit's own words
                                          * gone; BEGINNER, the presets alone, has no MIX row) */
            pl_scr_at |= 64u;
            app_say("PRESET EDITS NOT SAVED", "KEEP THEM: MIX, K4 COPY");
            ui.msg_until += 1700u;       /* (3 s) */
        }
    }
    if (ui.page == PG_GLOBAL && (!RST_ON || (!LB_CUT_SFX && set.sfx_on)) &&
        now - ui.panel_drawn >= (ui.gpage == GP_LIGHTS || !ui.gpage ? 50u : 200u))   /* the GLOBAL page's panel: five
                                          * times a second (LIGHTS, MIDI's metronome: twenty, 0.9.83). RESET (draw_track,
                                          * which leaves panel_drawn: every frame) only with a SCREEN FX on, which moves
                                          * as it is drawn again; else its picture changes only as its clicks, GLO asked,
                                          * DONE and the wipe ask for it (18 Dec 2026) */
        ui.redraw |= RG_BLOCKS;
    if (!LB_CUSTOM && !MS_NOTRK && !MS_NOPLAY && ui.page == PG_TRACK && ui.tpage == 1u) {   /* LOAF BREAKER: PLAY's radio: the needle glides, PRESS PLAY blinks */
        float want = (float)(set.trk % NTRACKS), d = want - ui.radio;
        if (d > 0.01f || d < -0.01f || now - ui.panel_drawn >= 100u) {
            ui.radio += d * 0.35f;
            if (d < 0.01f && d > -0.01f)
                ui.radio = want;
            ui.redraw |= RG_BLOCKS;
            ui.panel_drawn = now;
        }
    }
    if (ui.page == PG_MIX && ui.mpage == 2u &&
        set.comp && now - ui.panel_drawn >= 50u) {   /* (COMP's reduction moving) */
        ui.redraw |= RG_BLOCKS;
        ui.panel_drawn = now;
    }
    if (ui.page == PG_MIX && now - ui.mix_drawn >= 50u)   /* the MIXER's meters: about 20 times a second (TEST: was 30) */
        ui.redraw |= RG_BLOCKS;
    brk_fx_watch(ui.page == PG_FX ? fx_foc() : BRK_FX_ALL);   /* (the engine meters that slot alone) */
    {                                    /* the overload guard shed a slot: say so */
        static uint32_t shed_seen;
        uint32_t sh = brk_fx_shed();
        if (sh > shed_seen) {            /* (LOAF BREAKER, 0.226: said as it is: a slot bypassed, or none to) */
            uint32_t k, on = 0u;
            for (k = 0; k < BRK_FX_SLOTS; k++)
                on |= set.fx.slot[k].on;
            app_say("OVERLOAD", brk_fx_shed_kick() ? "KICK FX BYPASSED" : on ? "FX SLOT BYPASSED"
                                : "CPU FULL: FEWER SOUNDS");
        }
        shed_seen = sh;
    }
    if (ui.page == PG_FX && fx_sl(fx_foc())->type != FXT_EMPTY && now - ui.panel_drawn >= 66u)
        ui.redraw |= RG_BLOCKS;          /* an effect focused: its picture and meters, about 15 times a second */
    if (foot_dirty) {
        foot_dirty = 0u;
        ui.redraw |= RG_FOOT;
    }
    {                                    /* the strip: a held key's loop, a held pad's animation, or the blocks */
        int16_t want = -1;
        int kt = key_tuned();
        if (ui.help)                     /* SEL held: its combinations */
            want = -2;
        else if (kt >= 0 && (ui.key_turned || now - ui.key_since >= KEY_SHOW_MS))
            want = (int16_t)(100 + kt);
        else if (ui.pad_focus >= 0 && !foot_pad_hidden())   /* (2 Dec 2026: ROLL VIEW WAVE, a roll's no picture) */
            want = ui.pad_focus;
        if (want != ui.shown) {
            if ((want >= 0) != (ui.shown >= 0) || want < -1 || ui.shown < -1)
                lcd_fill(0, 86, 240, 106, C_BLACK);
            if (ui.shown == PAD_TAPESTOP)
                ui.redraw |= RG_WAVE;    /* (the platter gone: the wave back) */
            ui.shown = want;
            ui.redraw |= RG_FOOT | (want != -1 ? RG_FX : RG_BLOCKS);
        }
    }
    if (ui.shown != -1) {                /* the animation runs at about 30 frames a second (the help card stays) */
        if (ui.shown == PAD_TAPESTOP)
            ui.reel += 0.06f * st.tape;
        if (ui.shown >= 0 && now - ui.fx_drawn >= 33u)
            ui.redraw |= RG_FX;
        ui.redraw &= ~(uint8_t)RG_BLOCKS;
    }
    {                                    /* LOAF BREAKER (0.258): SEL held a moment (not a click) or locked: the foot
                                          * shows SEL + K1-K4; let go, the page's again */
        uint8_t sf = (uint8_t)((ui.sel_lock || (ui.sel_raw && now - ui.sel_t >= 300u)) && !bk_knobs_held());
        if (!sf && (rm_lock || (rm_hold && now - rm_t >= 300u)) && rec_bk() && !bk_knobs_held())
            sf = 2u;                     /* (0.9.93: REC held a moment or locked: the foot shows REC + K1-K4) */   /* (0.9.57,
                                          * FLEXOR: a black key held with SEL: its own knobs shown and turned) */
        if (sf != ui.sel_foot) {
            ui.sel_foot = sf;
            ui.redraw |= RG_FOOT;
        }
    }
    if (st.pads != ui.last_pads) {
        ui.last_pads = st.pads;
        ui.redraw |= RG_FOOT;
    }
    if (ui.msg_until && now >= ui.msg_until) {
        ui.msg_until = 0u;
        ui.redraw |= RG_HEAD;
    }
    /* the header's own state: playing, the tempo, the break */
    if (!st.playing)
        ui.seq_manual = 0u;
    if (ui.page == PG_SEQ && st.playing && !ui.seq_manual && !ui.note_key && !SEQ_BRK && !(bk_seq() & 1u)) {   /* LOAF BREAKER: a lane of 32 or 64
                                          * steps: the keys show the bar playing (ALGORITHM, SEQ again: not, until
                                          * stopped) */
        const pat_t *p = &pats.p[set.pattern % NPAT];
        uint32_t sl = ui.seq_lane % NSEQL, n = lane_len(p, sl) / 16u, bar, want;
        bar = sl < SL_KICK ? (st.step >= 16 ? 1u : 0u) : st.bar64 >= 0 ? (uint32_t)(st.bar64 >> 4) % n : 0u;
        want = sl - SL_BAR[sl] + bar;
        if (n > 1u && want != sl && want < NSEQL && (want >= SL_KICK ? 1 : lane_ok(want))) {   /* (0.234: not onto a
                                          * break row hidden) */
            ui.seq_lane = (uint8_t)want;
            ui.redraw |= RG_BLOCKS | RG_FOOT;
        }
    }
    tut_frame(&st);
    hint_frame(&st);                      /* LOAF BREAKER: the TUTORIAL: its step done, the next */
    if (ui.rst_done && !rst_cool()) {    /* LOAF BREAKER: RESET's 3 s at rest over: its picture as it was */
        ui.rst_done = 0u;
        if (RST_ON)
            ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    if (!LB_CUT_MOTION)
        mo_frame(&st);                   /* (0.9.85: the pattern's MOTION, a step at a time) */
    kv_poll();                           /* (0.9.83: the kick's and the drums' pictures, a slice further a frame) */
    if (!LB_CUT_DRUMS)
        pw_poll();
    if (ui.page == PG_KICK && !KCLS_R && kscope_hit && now - ui.kscope_drawn >= 200u && st.playing) {
        ui.kscope_drawn = now;           /* (TEST: the KICK menu's live kick, redrawn as it sounds) */
        ui.redraw |= RG_BLOCKS;
    }
    if (ui.rst_n && now - ui.rst_arm >= 2000u) {   /* (LOAF BREAKER: RESET's clicks let go: counted from 0 again) */
        ui.rst_n = 0u;
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    if (ui.rst_ask && (now - ui.rst_ask >= RST_ASK_MS || !RST_ON)) {   /* (0.239: GLO not pressed in time, or the page
                                          * left: nothing reset) */
        ui.rst_ask = 0u;
        app_say("RESET", "CANCELLED");
        ui.redraw |= RG_BLOCKS | RG_FOOT;
    }
    {                                    /* (LOAF BREAKER: a screen effect's moment on a kick or the drop: the whole
                                          * screen redrawn as it starts and as it ends) */
        static int sfx_was;
        int l = !LB_CUT_SFX && set.sfx_on ? sfx_live(now) : 0;
        if (l != sfx_was) {
            sfx_was = l;
            ui.redraw = RG_ALL;
        }
    }
    if (ui.aud_t && now - ui.aud_t >= 160u) {   /* (LOAF BREAKER: a drum played on its key: its card lit, then not) */
        ui.aud_t = 0u;
        ui.redraw |= RG_BLOCKS;
    }
    if (kick_hit_n != ui.kick_seen) {    /* (TEST: the kick's flash) */
        ui.kick_seen = kick_hit_n;
        ui.kick_t = now;
    }
    rain_m = LB_CUT_SFX ? 0u : rain_frame(now);   /* (0.9.87: LOAF RAIN moved before the header is drawn, so the header and the
                                          * rest show the loaves in the same place) */
    ui.redraw |= (uint8_t)(rain_m & RG_HEAD);
    hdr = (uint32_t)st.playing | (uint32_t)set.tempo_x10 << 1 | (uint32_t)set.brk << 13 | (b ? 1u : 0u) << 20 |
          (uint32_t)ext_active() << 21 | (uint32_t)set.pattern << 22 | (uint32_t)ui.rec << 26 |
          (uint32_t)(pat_next >= 0) << 27 | (uint32_t)(now - ui.kick_t < 90u) << 28 |
          (uint32_t)(st.bar16 >= 0 ? (st.bar16 >> 2) & 3 : 0) << 29 | (uint32_t)(st.bar16 >= 0 && !(st.bar16 & 3)) << 31;
    if (hdr != ui.last_hdr) {
        ui.last_hdr = hdr;
        ui.redraw |= RG_HEAD;
    }
    if (ui.redraw & RG_HEAD)
        draw_head(&st, b, now);
    if (ui.meter_x > 0 && now - ui.meter_drawn >= 33u) {   /* the level meter, about 30 times a second */
        draw_meter();
        ui.meter_drawn = now;
    }
    {                                    /* LOAF BREAKER: SEQ left, its grid's top goes: the waveform back */
        static uint8_t last_page;
        if (ui.page != last_page && (last_page == PG_SEQ || last_page == PG_KICK || last_page == PG_PERC ||
                                     last_page == PG_GLOBAL))   /* (and the KICK menu's picture, the drums' (24 Dec
                                          * 2026: theirs stayed on the next page until PLAY), GLOBAL's top) */
            ui.redraw |= RG_WAVE;
        last_page = ui.page;
    }
    {                                    /* (1 Dec 2026: BRK SEQ's short wave, its grid and its foot in or out: all again) */
        static uint8_t last_pl;
        uint8_t tp = (uint8_t)(PL_PAGE ? 1u : BK_PAGE ? 2u : 0u);
        if (tp != last_pl)
            ui.redraw |= RG_WAVE | RG_BLOCKS | RG_FOOT;
        last_pl = tp;
    }
    {                                    /* LOAF BREAKER: the screen's rows known (rows_send) forgotten on a whole redraw
                                          * and every 2 s, whatever else drew on it then shown right again */
        static uint32_t forget_t;
        if ((ui.redraw & RG_ALL) == RG_ALL || now - forget_t >= 2000u) {
            rows_forget(0u, 240u);
            forget_t = now;
        }
    }
    ui.redraw |= (uint8_t)rain_m;        /* (0.9.87: LOAF RAIN: where the loaves were and are drawn again; after the
                                          * forgetting above, so the rows they leave alone are not sent again) */
    if (ui.shown != -1)                  /* (0.9.86, FLEXOR: "utiliser des touches noires par dessus la waveform, les eq,
                                          * ou le xsub fait un flickering bizarre": a black key's picture (or a key's, the
                                          * help) holds the strip; the page's own, asked for since (the kick's picture a
                                          * slice at a time, its live scope every 200 ms), waits until it is let go, not
                                          * drawn over it a frame in two) */
        ui.redraw &= ~(uint8_t)RG_BLOCKS;
    if (!ui.redraw)
        return;
    if (ui.redraw & RG_WAVE && ui.page != PG_TRACK && ui.page != PG_SEQ && ui.page != PG_GLOBAL &&
        ui.shown != PAD_TAPESTOP &&      /* (0.9.30: VINYL BREAK's platter over it) */
        (ui.page != PG_KICK || KCLS_R) &&
        (NOT_PERC || !PBIG_R))   /* (LOAF BREAKER: SEQ is a grid there) */
        draw_wave(&st, b);
    if (ui.redraw & RG_FX) {
        if (ui.shown >= 100)
            draw_key(ui.shown - 100, &st, now);
        else if (ui.shown >= 0)
            draw_fx(ui.shown, &st, now);
        else
            draw_help();
        ui.fx_drawn = now;
    }
    if (ui.redraw & RG_BLOCKS) {
        blk_draws++;
        if (ui.page == PG_OVL)
            draw_ovl();
        else if (ui.page == PG_TRACK || RST_ON)
            draw_track();
        else if (ui.page == PG_SEQ)
            draw_seq(&st);
        else if (IS_PERC)
            draw_perc(&st);
#if LB_BIG
        else if (ui.page == PG_KEQ)
            draw_keq();                  /* (the FM-1 never shows it: kick.c) */
#endif
        else if (ui.page == PG_GLOBAL) {
            draw_global(&st);
            ui.panel_drawn = now;
        } else if (ui.page == PG_FX) {
            draw_chain();
            ui.panel_drawn = now;
        } else if (ui.page == PG_KICK)
            draw_kick(&st);
        else if (ui.page == PG_MIX) {
            draw_mixer();
            ui.mix_drawn = now;
        } else if (ui.page == PG_HSET)
            draw_hset();                 /* (LOAF BREAKER, 0.9.2: HOME's SETTINGS) */
        else if (ui.page == PG_SPLIT)
            draw_split();                /* (0.9.71: HOME's SPLIT) */
        else if (ui.page == PG_CHAOS)
            draw_chaos();                /* (0.9.75: HOME's CHAOS) */
        else if (ui.page == PG_HOME && ui.hkick && kkv_view())
            draw_kkscroll(&st, ui.keys);   /* (19 Dec 2026: KICKS's TOP and SCROLL views, the scrolling wave) */
        else if (ui.page == PG_HOME && ui.hkick)
            draw_kkeys(&st, ui.keys);    /* (18 Dec 2026, a TEST: HOME › KICKS) */
        else if (ui.cdj)
            draw_cdj(&st);
        else
            draw_blocks(&st, ui.keys);
    }
    if (ui.redraw & RG_FOOT)
        draw_foot(&st);
    ui.redraw = 0u;
}

#include "studio.c"                      /* (the site's breaks, Studio, samples: SysEx) */

#include "host.c"                        /* (a scenario's commands, its probes) */
