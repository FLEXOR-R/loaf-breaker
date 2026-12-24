/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH: the MIXER (LFO): the break, the kick, the snare and hat, FX; swing and the drums' route. (Part of
 * app.c's unity: included there in order.) */

/* the MIXER's knob i on half h, as the foot and the strip show it */
static void selk_value(uint32_t f, int i, char *t);
static void selk_turn(uint32_t f, int i, int32_t d);
#if MFX_LAY
/* MIX laid out again: LEVELS (K4 the FX fader), BRK MIX, DUCK, CROSS, MASTER */
#define MIX_N 5u
static const uint8_t MIX_ORD[MIX_N] = {0u, 5u, 3u, 6u, 2u};
static uint32_t mix_pos(void)
{
    uint32_t i;
    for (i = 0; i < MIX_N; i++)
        if (MIX_ORD[i] == ui.mpage)
            return i;
    return 0u;
}
/* DUCK's TAKES: what each kick pushes down, less and less: ALL (the break and the drums), BREAK, NO SNARE, then the
 * break's lows alone, under 400 .. 63 Hz (set.duck_what and D SPARE's codes, as saved) */
#define TK_N (3u + DSP_N - DSP_LOW)
static uint32_t tk_at(void)
{
    uint32_t s = dspare();
    return s >= DSP_LOW ? 3u + (DSP_N - 1u - s) : s ? 2u : set.duck_what == 1u ? 0u : 1u;
}
static void tk_put(uint32_t n)
{
    set.duck_what = (uint8_t)(n == 0u);
    set2.ptest[5] = (uint8_t)(DS_TAG | (n < 2u ? 0u : n == 2u ? 1u : DSP_N - 1u - (n - 3u)));
    set_dirty = 1u;
}
static const char *tk_name(void) { uint32_t n = tk_at(); return n == 0u ? "ALL" : n == 1u ? "BREAK" : n == 2u ? "NO SNARE" : DSP_NAME[dspare()]; }
static int flt_smooth(void) { return set2.bft == BRK_DFT_SMOOTH || set2.bft == BRK_DFT_SOFT; }
#endif
static void mix_value(uint32_t h, int i, char *t)
{
    t[0] = 0;
#if MFX_LAY
    if (h == 3u) {                       /* DUCK: DUCK, RELEASE, TAKES */
        if (i < 2)
            selk_value(0u, i ? 2 : 0, t);
        else if (i == 2)
            text_cat(t, tk_name());
        return;
    }
    if (h == 2u) {                       /* MASTER: COMP, MAX OUT, FILTERS, SPEAKER */
        uint32_t db = max_out_db();
        if (i == 0)
            selk_value(2u, 0, t);
        else if (i == 1) {
            if (db)
                text_cat(t, "-");
            int_text((int32_t)db, t + (db ? 1 : 0));
            text_cat(t, " DB");
        } else if (i == 2)
            text_cat(t, DFT_NAME[flt_smooth()]);
#if !LB_BIG
        else
            text_cat(t, SPK_NAME[set2.spk % SPK_MODES]);
#endif
        return;
    }
    if (h == 0u && i == 3) {
        if (fx_mute)
            text_cat(t, FX_MUTED);
        else
            pct_text(set.fx.wet, t);
        return;
    }
#endif
#if !(MFX_MIXOFF >> 6 & 1)
    if (h == 6u) {                       /* (5 Dec 2026, FLEXOR: crossbreed) CROSS: AMOUNT, LENGTH, RETURN, ON */
        xb_value(0u, i, t);
        return;
    }
#endif
#if !(MFX_MIXOFF >> 5 & 1)
    if (h == 5u) {                       /* (5 Dec 2026, FLEXOR) BRK MIX: KICK, SNARE, HAT, ACTIVE */
        bmx_value(i, t);
        return;
    }
#endif
#if !(MFX_MIXOFF >> 4 & 1)
    if (h == 4u) {                       /* LOAF BREAKER (0.9.97, FLEXOR): FILTERS: BREAK FLT, DRUM FLT, RESO, KICK SWITCH */
        if (i == 0 || i == 1)
            text_cat(t, DFT_NAME[i ? dft_kind() : set2.bft % BRK_DFTS]);
        else if (i == 2) {
            int_text(set2.freso, t);
            text_cat(t, "%");
        } else
            text_cat(t, KSW_NAME[ksw_mode()]);
        return;
    }
#endif
#if !(MFX_MIXOFF >> 3 & 1)
    if (h == 3u) {                       /* LOAF BREAKER: DYNAMICS: COMP's attack, release; DUCK's release, D SPARE */
        if (i == 3) {
            text_cat(t, DSP_NAME[dspare()]);
            return;
        }
        selk_value(i < 2 ? 2u : 0u, i == 0 ? 2 : i == 1 ? 3 : 2, t);
        return;
    }
#endif
#if !(MFX_MIXOFF >> 2 & 1)
    if (h == 2u) {                       /* LOAF BREAKER: MASTER: COMP, its RATIO, DUCK, MAX OUT */
        if (i < 3)
            selk_value(i == 2 ? 0u : 2u, i == 2 ? 0 : i, t);
        else {
            uint32_t db = max_out_db();
            if (db)
                text_cat(t, "-");
            int_text((int32_t)db, t + (db ? 1 : 0));
            text_cat(t, " DB");
        }
        return;
    }
#endif
#if !(MFX_MIXOFF >> 1 & 1)
    if (h) {                             /* LOAF BREAKER: SENDS: FX, the drums' route (SWING: PATTERN's GROOVE) */
        if (i == 0)
            pct_text(set.fx.wet, t);
        else if (i == 1)
            text_cat(t, set.drums_chain ? "THRU FX" : "AROUND FX");
        else if (i == 2)
            selk_value(0u, 3, t);        /* (0.9.64, FLEXOR: DUCKS, BREAK / PERC / BOTH; nothing in 0.9.51-0.9.63) */
        else
            text_cat(t, ROLL_THRU_NAME[set.pads.rsv[0] % 3u]);   /* (0.9.40: the rolls' THRU) */
        return;
    }
#endif
    if (i == 0) {
        int_text(set.brk_level, t);
        text_cat(t, "%");
    } else if (i < 3)                    /* (K4: the MELODY's, 0.200-0.208; the ARP's route in 0.9.29-0.9.30, SENDS'
                                          * alone since, FLEXOR) */
        pct_text(i == 1 ? set.kick.volume : set.perc.volume, t);
#if !LB_BIG && !MFX_NOSPK
    else
        text_cat(t, SPK_NAME[set2.spk % SPK_MODES]);   /* (0.9.98: SPEAKER) */
#endif
}
static uint8_t lvl_fast;                /* LOAF BREAKER: LFO + K1-K4: the levels by 5 % a detent (the MIXER's own
                                          * page: 2 %) */
static float lvl_step(int32_t d) { (void)d; return lvl_fast ? 0.05f : 0.02f; }
static void mix_turn(int i, int32_t d)   /* the page's knob i turned: LEVELS: break, kick, the drums; SENDS: FX, the
                                          * drums' route (LOAF BREAKER 0.201) (knob_turn's in main.c until 24 Dec 2026) */
{
    int k = EN_K1 + i;
    brk_fx_t *f = &set.fx;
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
        fx_mute = 0u;                    /* (SEL + FX's silence ends, at the fader's end too) */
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
    changed();
}

/* the MIXER's strip: four channels side by side (a fader, its value; BREAK and KICK with their level meters, FX with
 * the chain's slots; their values are in the foot), drawn as one 240 x 104 picture in two 52-row strips. GROOVE:
 * swing, the drums' route */
#define MX_Y 18                          /* the faders and meters: from row 18, 80 rows (the values are in the foot) */
#define MX_H 80
static int32_t meter_px(float lv, int32_t h)   /* a level's height on an h-pixel meter: -48..0 dBFS */
{
    float db = lv > 0.0039f ? 6.0206f * brk_log2f(lv) : -48.0f;
    return (int32_t)(brk_clampf((db + 48.0f) * (1.0f / 48.0f), 0.0f, 1.0f) * (float)h + 0.5f);
}
static void mix_meter(int32_t x, float lv)
{
    int32_t h = meter_px(lv, MX_H);
    cv_rect(x, MX_Y, 5, MX_H, C_BLOCK);
    if (h)
        cv_rect(x, MX_Y + MX_H - h, 5, h, h >= MX_H - 2 ? C_WHITE : h >= MX_H * 5 / 6 ? C_AMB : C_HI);
}
static void mix_fader(int32_t x, float v, int on)   /* 0..1 from the bottom */
{
    int32_t h = (int32_t)(brk_clampf(v, 0.0f, 1.0f) * (float)MX_H + 0.5f);
    cv_rect(x, MX_Y, 14, MX_H, C_BLOCK);
    if (h)
        cv_rect(x + 2, MX_Y + MX_H - h, 10, h, on ? C_HI : C_DIM);
    cv_rect(x - 1, MX_Y + MX_H - h - 1, 16, 2, C_WHITE);   /* the cap */
}
#if MFX_LAY
static void bmx_faders(int32_t FY, int32_t FH, uint32_t on)   /* BREAK MIX's three, from 0 dB: MIX's page, the BMX key held */
{
    uint32_t c;
    for (c = 0; c < 3u; c++) {
        int32_t x = (int32_t)c * 60 + 20, m = FY + FH / 2, v = (int32_t)bmx_lv(c);
        int32_t y = FY + FH - v * FH / 100;
        cv_rect(x, FY, 20, FH, C_BLOCK);
        cv_rect(x + 2, y < m ? y : m, 16, y < m ? m - y : y - m ? y - m : 1, on ? DR_COL[c] : C_DIM);
        cv_rect(x - 2, m, 24, 1, C_WHITE);
        if (!v)
            cv_text(x + (20 - text_w(&FONT_XS, "OFF")) / 2, FY + FH - 11, &FONT_XS, "OFF", C_GRAY);
    }
}
#endif
static void mix_picture(int32_t top)
{
#if LB_BIG
#define MX_K4 ""
#else
#define MX_K4 (MFX_LAY ? "FX" : "SPEAKER")   /* (0.9.98) */
#endif
#if LB_NOKICK                             /* (LOAF BREAKER BREAK v2: no kick, nothing to duck with: main.c nk_cut's) */
    static const char *const NAME[7][4] = {{"BREAK", "", "PERC", MX_K4}, {"FX", "DRUMS", "", ""},
                                           {"COMP", "RATIO", "", "MAX OUT"},
                                           {"C ATTACK", "C RELEASE", "", ""},
                                           {"BREAK FLT", "DRUM FLT", "RESO", ""},
#else
    static const char *const NAME[7][4] = {{"BREAK", "KICK", "PERC", MX_K4}, {"FX", "DRUMS", "DUCKS", "ROLL"},
                                           {"COMP", "RATIO", "DUCK", "MAX OUT"},
                                           {"C ATTACK", "C RELEASE", "D RELEASE", "D SPARE"},
                                           {"BREAK FLT", "DRUM FLT", "RESO", "KICK SW"},
#endif
                                           {"KICK", "SNARE", "HAT", "ACTIVE"},
                                           {"AMOUNT", "LENGTH", "RETURN", "ON"}};
    uint32_t c;
    cv_oy = -top;                        /* (this strip's rows of the picture) */
    for (c = 0; c < 4u; c++) {
        int32_t x = (int32_t)c * 60;
        if (c)
            cv_rect(x, 4, 1, ui.mpage == 5u ? 114 : 96, C_LINE);
#if MFX_LAY
        {
            static const char *const KD[4] = {"DUCK", "RELEASE", "TAKES", ""}, *const KM[4] = {"COMP", "MAX OUT", "FILTERS", "SPEAKER"};
            const char *nm = ui.mpage == 5u && c == 3u ? "WHEN" : ui.mpage == 3u ? KD[c] : ui.mpage == 2u ? KM[c] : NAME[ui.mpage % 7u][c];
            if (nm[0] && ui.mpage != 3u)
                cv_text(x + 6, 1, &FONT_XS, nm, C_GRAY);
        }
#else
        if (NAME[ui.mpage % 7u][c][0])
            cv_text(x + 6, 1, &FONT_XS, NAME[ui.mpage % 7u][c], C_GRAY);
#endif
    }
#if MFX_LAY
    if (ui.mpage == 3u) {                /* DUCK: a beat from a kick on: the drums, the break's highs, its lows, each
                                          * as loud as what's left of it, what the kick takes in the kick's colour */
        static const char *const BN[3] = {"DRUMS", "BREAK", "BREAK LOWS"};
        uint32_t n = tk_at();
        float ms = 60000.0f / ((float)set.tempo_x10 * 0.1f) / 232.0f, t = 1.0f, e = 0.0f, a, r, dep = (float)(set.duck > 100u ? 100u : set.duck) * 0.01f;
        int32_t x;
        a = 1.0f - brk_exp2f_c(-1.4427f * ms / (0.3f + att_ms(set.duck_att)));
        r = brk_exp2f_c(-1.4427f * ms / rel_ms(set.duck_rel));
        cv_rect(0, 0, 240, 104, C_BLACK);
        for (x = 0; x < 232; x++) {
            int32_t w;
            e += (t - e) * a;
            t *= r;
            w = (int32_t)(dep * e * 24.0f + 0.5f);
            for (c = 0; c < 3u; c++) {
                int32_t y = 14 + (int32_t)c * 34, tk = c == 0u ? n == 0u : c == 1u ? n < 3u : 1;
                int32_t sn = c == 1u && n == 2u && x >= 104 && x < 128;   /* (NO SNARE: the snare stands) */
                int32_t k = tk && !sn ? w : 0;
                cv_rect(4 + x, y + k, 1, 24 - k, sn ? DR_COL[1] : c ? C_BLOCK_HI : C_GRAY);
                if (k)
                    cv_rect(4 + x, y, 1, k, DR_COL[0]);
            }
        }
        for (c = 0; c < 3u; c++)
            cv_text(4, 3 + (int32_t)c * 34, &FONT_T, BN[c], C_GRAY);
        return;
    }
    if (ui.mpage == 2u) {                /* MASTER: COMP and its reduction, MAX OUT, both filters' kind, SPEAKER */
        uint32_t j;
        mix_fader(10, (float)set.comp * 0.01f, set.comp > 0u);
        mix_meter(30, set.comp ? brk_exp2f(-comp_gr * 0.16610f) : 0.0f);
        mix_fader(70, (float)(12u - max_out_db()) * (1.0f / 12.0f), 1);
        for (j = 0; j < 2u; j++) {
            int on = (uint32_t)flt_smooth() == j;
            cv_rect(126, 22 + (int32_t)j * 26, 48, 22, on ? C_BLOCK_HI : C_BLOCK);
            text_in(126, 22 + (int32_t)j * 26, 48, 22, DFT_NAME[j], on ? C_BLACK : C_GRAY, 1, 0);
        }
#if !LB_BIG
        for (j = 0; j < SPK_MODES; j++) {
            int on = set2.spk % SPK_MODES == j;
            cv_rect(186, 22 + (int32_t)j * 26, 48, 22, on ? (j && app_spk_cut ? C_WHITE : C_BLOCK_HI) : C_BLOCK);
            text_in(186, 22 + (int32_t)j * 26, 48, 22, SPK_NAME[j], on ? C_BLACK : C_GRAY, 1, 0);
        }
#endif
        return;
    }
#endif
#if !(MFX_MIXOFF >> 6 & 1)
    if (ui.mpage == 6u) {                /* CROSS (5 Dec 2026): a kick over 300 ms, what is kept in the kick's colour,
                                          * what the snare takes in the snare's; the kick's gain a white line */
        int32_t x, L = XB_MS[xb_len()], R = XB_MS[xb_ret()], amt = (int32_t)xb_amt(), y0 = MX_Y + MX_H;
        cv_rect(0, MX_Y, 240, MX_H, C_BLOCK);
        for (x = 0; x < 232; x++) {
            float t = (float)x * (300.0f / 232.0f), e = brk_exp2f_c(-t * (1.0f / 90.0f)), g = 1.0f, a = (float)amt * 0.05f;
            int32_t he, hk;
            if (t < 1.0f)
                g = 1.0f - a * t;
            else if (t < (float)L)
                g = 1.0f - a;
            else if (t < (float)(L + R)) {
                float q = (t - (float)L) / (float)R;
                g = 1.0f - a * (1.0f - q * q * (3.0f - 2.0f * q));
            }
            he = (int32_t)(e * (float)(MX_H - 6));
            hk = (int32_t)(e * g * (float)(MX_H - 6));
            if (he > hk)
                cv_rect(4 + x, y0 - he, 1, he - hk, DR_COL[1]);   /* (the attack the snare takes) */
            if (hk)
                cv_rect(4 + x, y0 - hk, 1, hk, DR_COL[0]);
            cv_rect(4 + x, y0 - 1 - (int32_t)(g * (float)(MX_H - 6)), 1, 1, C_WHITE);
        }
        return;
    }
#endif
#if !(MFX_MIXOFF >> 5 & 1)
    if (ui.mpage == 5u) {                /* BRK MIX (5 Dec 2026): each role's level from 0 dB (the middle), in its drum's
                                          * colour while heard; ACTIVE's four, the one taken lit */
        uint32_t j, on = (uint32_t)bmx_heard();
        const int32_t FY = 15, FH = 100; /* (6 Dec 2026: the picture 118 rows, no black keys' row: BMX_PAGE) */
#if MFX_LAY
        bmx_faders(FY, FH, on);
#else
        for (c = 0; c < 3u; c++) {
            int32_t x = (int32_t)c * 60 + 20, m = FY + FH / 2, v = (int32_t)bmx_lv(c);
            int32_t y = FY + FH - v * FH / 100;
            cv_rect(x, FY, 20, FH, C_BLOCK);
            cv_rect(x + 2, y < m ? y : m, 16, y < m ? m - y : y - m ? y - m : 1, on ? DR_COL[c] : C_DIM);
            cv_rect(x - 2, m, 24, 1, C_WHITE);
            if (!v)
                cv_text(x + (20 - text_w(&FONT_XS, "OFF")) / 2, FY + FH - 11, &FONT_XS, "OFF", C_GRAY);
        }
#endif
        for (j = 0; j < 6u; j++) {       /* (ON KICK the fifth, 5 Dec 2026; ON 5+13 the sixth, 6 Dec 2026; each its box,
                                          * 6 Dec 2026, FLEXOR: "que tout soit parfaitement cadré": 52 x 16, the name
                                          * centred in it, the six down to the cards) */
            int sel = bmx_act() == j;
            int32_t by = 15 + (int32_t)j * 17;
            cv_rect(183, by, 55, 16, sel ? C_BLOCK_HI : C_BLOCK);
            text_in(183, by, 55, 16, BMX_ACT_NAME[j], sel ? C_BLACK : C_GRAY, 1, 0);   /* (15 Dec 2026: on its ink) */
        }
        return;
    }
#endif
#if !(MFX_MIXOFF >> 4 & 1)
    if (ui.mpage == 4u) {                /* FILTERS (0.9.97): each kind a box, the one taken lit; RESO a fader */
        uint32_t j;
        for (c = 0; c < 2u; c++)
            for (j = 0; j < BRK_DFTS; j++) {
                int on = (c ? dft_kind() : set2.bft % BRK_DFTS) == j;
                cv_rect((int32_t)c * 60 + 6, 16 + (int32_t)j * 21, 48, 18, on ? C_BLOCK_HI : C_BLOCK);
                text_in((int32_t)c * 60 + 6, 16 + (int32_t)j * 21, 48, 18, DFT_NAME[j], on ? C_BLACK : C_GRAY, 1, 0);
            }
        mix_fader(150, (float)set2.freso * 0.01f, set2.freso > 0u);
        for (j = 0; j < KSW_N && !LB_NOKICK; j++) {
            int on = ksw_mode() == j;
            cv_rect(186, 22 + (int32_t)j * 26, 48, 22, on ? C_BLOCK_HI : C_BLOCK);
            text_in(186, 22 + (int32_t)j * 26, 48, 22, KSW_NAME[j], on ? C_BLACK : C_GRAY, 1, 0);
        }
        return;
    }
#endif
#if !(MFX_MIXOFF >> 3 & 1)
    if (ui.mpage == 3u) {                /* DYNAMICS: the four values, large */
        char t[12];
        for (c = 0; c < (LB_NOKICK ? 2u : 4u); c++) {
            mix_value(3u, (int)c, t);
            cv_text((int32_t)c * 60 + 6, 40, text_w(&FONT_B, t) <= 52 ? &FONT_B : &FONT_XS, t, C_WHITE);
        }
        return;
    }
#endif
#if !(MFX_MIXOFF >> 2 & 1)
    if (ui.mpage == 2u) {                /* MASTER: COMP and its reduction, its ratio, DUCK, MAX OUT */
        char t[8];
        mix_fader(10, (float)set.comp * 0.01f, set.comp > 0u);
        mix_meter(30, set.comp ? brk_exp2f(-comp_gr * 0.16610f) : 0.0f);   /* (the gain it leaves: 0 dB full) */
        mix_value(2u, 1, t);
        cv_text(72, 50, &FONT_B, t, set.comp ? C_WHITE : C_DIM);
        if (!LB_NOKICK)
            mix_fader(130, (float)set.duck * 0.01f, set.duck > 0u);
        mix_fader(190, (float)(12u - max_out_db()) * (1.0f / 12.0f), 1);
        return;
    }
#endif
#if !(MFX_MIXOFF >> 1 & 1)
    if (ui.mpage) {                      /* LOAF BREAKER: SENDS: FX, the chain's slots beside it; the drums' route */
        mix_fader(10, set.fx.wet, set.fx.wet > 0.005f);
        for (c = 0; c < fx_nslots(); c++) {   /* (LOAF BREAKER: BEGINNER's two) */
            const brk_fxslot_t *sl = &set.fx.slot[c];
            int on = sl->on && sl->type != FXT_EMPTY;
            cv_rect(30, MX_Y + (int32_t)c * 21, 6, 17, on ? C_BLOCK_HI : sl->type == FXT_EMPTY ? C_BLACK : C_BLOCK);
            if (sl->type == FXT_EMPTY)
                cv_rect(30, MX_Y + (int32_t)c * 21 + 8, 6, 1, C_LINE);
        }
        {                                /* the drums' route: two boxes, the one taken lit */
            int thru = set.drums_chain;
            cv_rect(66, 26, 48, 26, thru ? C_BLOCK_HI : C_BLOCK);
            text_in(66, 26, 48, 26, "THRU FX", thru ? C_BLACK : C_GRAY, 1, 0);
            cv_rect(66, 62, 48, 26, thru ? C_BLOCK : C_BLOCK_HI);
            text_in(66, 62, 48, 26, "AROUND", thru ? C_GRAY : C_BLACK, 1, 0);
        }
        {                                /* (0.9.64, FLEXOR: what DUCK ducks, the one taken lit; DUCK itself off: dim) */
            static const char *const DN[3] = {"BREAK", "PERC", "BOTH"};
            static const uint8_t DC[3] = {0u, 2u, 1u};
            uint32_t j;
            for (j = 0; j < (LB_NOKICK ? 0u : 3u); j++) {
                int on = set.duck_what % 3u == DC[j];
                cv_rect(126, 22 + (int32_t)j * 26, 48, 22, on ? (set.duck ? C_BLOCK_HI : C_LINE) : C_BLOCK);
                text_in(126, 22 + (int32_t)j * 26, 48, 22, DN[j], on ? C_BLACK : C_GRAY, 1, 0);
            }
        }
        {                                /* (0.9.40, FLEXOR: the three rolls' THRU, the one taken lit) */
            uint32_t j;
            for (j = 0; j < (LB_NOKICK ? 0u : 3u); j++) {
                int on = set.pads.rsv[0] % 3u == j;
                cv_rect(186, 22 + (int32_t)j * 26, 48, 22, on ? C_BLOCK_HI : C_BLOCK);
                text_in(186, 22 + (int32_t)j * 26, 48, 22, ROLL_THRU_NAME[j], on ? C_BLACK : C_GRAY, 1, 0);
            }
        }
        return;
    }
#endif
    mix_fader(10, (float)set.brk_level * 0.01f, set.brk_level > 0u);
    mix_meter(30, meter_brk);
    if (!LB_NOKICK) {
        mix_fader(70, set.kick.volume, set.kick.volume > 0.0f);
        mix_meter(90, meter_kick);
    }
    mix_fader(130, set.perc.volume, set.perc.volume > 0.0f);
    mix_meter(150, meter_perc);
#if MFX_LAY
    mix_fader(190, set.fx.wet, set.fx.wet > 0.005f && !fx_mute);
    for (c = 0; c < fx_nslots(); c++) {
        const brk_fxslot_t *sl = &set.fx.slot[c];
        cv_rect(210, MX_Y + (int32_t)c * 21, 6, 17, sl->on && sl->type != FXT_EMPTY ? C_BLOCK_HI : C_BLOCK);
    }
#endif
#if !LB_BIG && !MFX_NOSPK && !MFX_LAY
    {                                    /* (0.9.98: SPEAKER, the one taken lit; the speaker cut now: its box white) */
        uint32_t j;
        for (j = 0; j < SPK_MODES; j++) {
            int on = set2.spk % SPK_MODES == j;
            cv_rect(186, 22 + (int32_t)j * 26, 48, 22, on ? (j && app_spk_cut ? C_WHITE : C_BLOCK_HI) : C_BLOCK);
            text_in(186, 22 + (int32_t)j * 26, 48, 22, SPK_NAME[j], on ? C_BLACK : C_GRAY, 1, 0);
        }
    }
#endif
}
static void draw_mixer(void)
{
    int32_t top, h = BMX_PAGE ? 118 : 104;   /* (BRK MIX: down to 205, its cards from 206) */
    for (top = 0; top < h; top += 52) {
        uint32_t n = top + 52 > h ? (uint32_t)(h - top) : 52u;
        cv_begin(240, n, C_BLACK);
        mix_picture(top);
        cv_oy = 0;
        cv_blit(0, 88u + (uint32_t)top);
    }
}

/* its door (ui/page.h), empty: today's code answers. S4's to fill */
static const page_t MIX_DOOR = {0};
