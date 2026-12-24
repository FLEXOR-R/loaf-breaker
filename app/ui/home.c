/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: HOME's PERFORM: its door (ui/page.h), and what KICKS' door has of it (ui/kkeys.c): K3 the drums' filter, K4 the player's own
 * function (ARP, KNOBS, HOME K4; at first SUB DECAY). (Part of app.c's unity: included by main.c.) */

static const char *home_name(uint32_t k)
{
    if (k < 3u)
        return k == 2u ? "DRUM FLT" : k ? "BRK FLT" : "GATE";
    if (LB_NOKICK && !sk_brk(home_k4()))   /* (LOAF BREAKER BREAK: none of the kick's) */
        return 0;
    return home_k4() == 10u ? "SUB DECAY" : SK_NAME[home_k4() % SK_N];
}
static void home_value(uint32_t k, char *t)
{
    if (k == 0u && (!set.gate || set.gate >= 100u))
        text_cat(t, "OFF");
    else if (k == 0u) {
        int_text(set.gate, t);
        text_cat(t, "%");
    } else if (k == 1u)
        brk_flt_text(t);
    else if (k == 2u)
        kick_flt_text(t);
    else
        selk_value(home_k4(), 0, t);
}
static float home_norm(uint32_t k)       /* (0.9.82, FLEXOR: a fader where it means something; the two filters': LP left, HP right) */
{
    if (k == 0u)
        return set.gate && set.gate < 100u ? (float)set.gate * 0.01f : 1.0f;   /* (OFF: all of each slice, at the top: 95 % next to it,
                                          * FLEXOR) */
    foot_bip = k < 3u || home_k4() == 18u || home_k4() == SK_BFLT;
    return k < 3u ? 0.5f + 0.5f * brk_clampf(k == 1u ? set.fx.dj : (float)set.kick_dj * 0.01f, -1.0f, 1.0f) : sk_norm(home_k4(), 0);
}
static void home_turn(uint32_t k, int32_t d)
{
    if (k == 0u)                         /* (how much of every slice sounds; the knob function's own code, 4 Dec 2026: back from OFF, its value) */
        selk_turn(SK_GATE, 0, d);
    else if (k == 1u)
        brk_flt_turn(d);
    else if (k == 2u)                    /* (SEQ's K2 the same) */
        kick_flt_turn(d);
    else {
        sk_home = 1u;                    /* (17 Dec 2026, FLEXOR: SUB DECAY there twice as fast, 4 % a detent (18 Dec: 2.5, 5 %, before)) */
        selk_turn(home_k4(), 0, d);
        sk_home = 0u;
    }
    changed();
}
static void home_frame(uint32_t now)     /* (each frame) the views that scroll, PERFORM's WAVEFORM, KICKS' TOP and SCROLL: about 30 times a
                                          * second (0.254, FLEXOR: smoother); the others as they move, and as their line's ms says */
{
    ui.cdj = (uint8_t)(ui.page == PG_HOME && (ui.hkick ? kkv_view() != 0u : !ui.blocks));
    if (ui.cdj && now - ui.panel_drawn >= 33u) {
        ui.redraw |= RG_BLOCKS;
        ui.panel_drawn = now;
    }
}

/* its door: the sixteen slices (or one long wave, SEL + HOME), PRESETS the pattern, ALGORITHM the break, the white keys the slices */
static const char *pf_name(uint32_t p, uint32_t k) { (void)p; return home_name(k); }
static void pf_value(uint32_t p, uint32_t k, char *t) { (void)p; home_value(k, t); }
static float pf_norm(uint32_t p, uint32_t k) { (void)p; return home_norm(k); }
static void pf_turn(uint32_t p, uint32_t k, int32_t d) { (void)p; home_turn(k, d); }
static void pf_load(void) { ui.blocks = (uint8_t)(set.bkeys.bk[BK_VIEW] & 1u); }
static int pf_view(void)
{
    set.bkeys.bk[BK_VIEW] = (uint8_t)!ui.blocks;
    pf_load();
    app_say("PERFORM VIEW", ui.blocks ? "SLICES" : "WAVEFORM");
    set_dirty = 1u;
    return 1;
}
#ifdef PLAT_HOST
static int home_n;                       /* (how many times PERFORM's or KICKS' picture was drawn: the probe hdraw) */
#endif
static void pf_draw(const brk_status_t *st, uint32_t now)
{
    (void)now;
#ifdef PLAT_HOST
    home_n++;
#endif
    if (ui.blocks)
        draw_blocks(st, ui.keys);
    else
        draw_cdj(st);
}
static const page_t PF_DOOR = {.say = PF_SAY, .name = pf_name, .value = pf_value, .norm = pf_norm, .turn = pf_turn, .view = pf_view,
    .load = pf_load, .draw = pf_draw};
