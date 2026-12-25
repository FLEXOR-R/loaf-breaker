/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: brkpage.c: EDIT's BREAK, how the break stretches and changes (SPEC 2.2, 24 Dec 2026; THE EXAMPLE OF A DOOR, ui/page.h; part of
 * app.c's unity). STRETCH: at its left end SPEED (a pitch makes a slice shorter or longer), then KEEP, its length kept by grains of 10 to 80 ms;
 * CHANGE: how the next break comes in, one for all (global.c split_turn); SNAP: where a white key lands while playing; BREAK TIME, REC + SELECT's.
 * PRESETS the pattern, ALGORITHM the break, the white keys its slices: page.c's, for a line of one part. Its LEVEL is LFO's */
static int32_t bp_grain(void) { return set.grain_ms ? set.grain_ms : 30; }
static const char *bp_name(uint32_t p, uint32_t k)
{
    static const char *const N[4] = {"STRETCH", "CHANGE", "SNAP", "BREAK TIME"};
    (void)p;
    return N[k];
}
static void bp_value(uint32_t p, uint32_t k, char *t)
{
    (void)p;
    t[0] = 0;
    if (k == 1u)
        split_value(SPT_CHANGE, t);
    else if (k == 3u)
        hset_value(3, t);
    else if (k || !pitch_keeps())
        text_cat(t, k ? SNAP_NAME[snap_index()] : "SPEED");
    else {
        text_cat(t, "KEEP ");
        num_cat(bp_grain(), t);
        text_cat(t, "MS");
    }
}
static float bp_norm(uint32_t p, uint32_t k)
{
    (void)p;
    return k ? -1.0f : pitch_keeps() ? (float)(bp_grain() - 5) * (1.0f / 75.0f) : 0.0f;
}
static void bp_turn(uint32_t p, uint32_t k, int32_t d)
{
    char t[16];
    if (k == 1u)
        split_turn(SPT_CHANGE, d);
    else if (k == 3u)
        hset_turn(3, d);
    else {
        if (k)
            set.snap = (uint8_t)(clamp((int32_t)snap_index() + d, 0, SNAPS - 1) + 1);
        else if (!pitch_keeps() || (d < 0 && bp_grain() <= 10))   /* (SPEED's own detent, either way: the grain a save holds stays) */
            set.pitch_keep = d > 0 ? 1u : 2u;
        else
            set.grain_ms = (uint8_t)clamp(bp_grain() + d * 5, 10, 80);
        bp_value(p, k, t);
        app_say(bp_name(p, k), t);
        changed();
    }
}
static void bp_draw(const brk_status_t *st, uint32_t now)   /* (over it the break's own wave, its sixteen marks: LY_WAVE's) */
{
    char t[40], v[16];
    (void)st, (void)now;
    cv_begin(240, 60, C_BLACK);          /* its pitch, OCT- and OCT+'s on every page, 0 at every start */
    t[0] = set.pitch > 0 ? '+' : 0;
    t[1] = 0;
    num_cat(set.pitch, t);
    cv_text(cv_text2(6, 16, &FONT_B, t, set.pitch ? C_HI : C_WHITE) + 6, 32, &FONT_T, BP_PITCH, C_GRAY);
    cv_blit(0, 88);
    cv_begin(240, 44, C_BLACK);
    cv_text(6, 4, &FONT_XS, BP_LEN[pitch_keeps()], C_GRAY);
    t[0] = 0;
    text_cat(t, snap_index() ? BP_LAND : BP_ONCE);
    if (snap_index()) {                  /* (in the tempo's time, as the engine has it: HALF twice, DOUBLE half) */
        uint32_t m = bt_mode();
        sixteenths_text(SNAP_SL[snap_index()] * key_sps(brk_get_break()) * (m == 3u ? 0.5f : m ? 2.0f : 1.0f), v);
        text_cat(t, v);
    }
    cv_text(6, 22, &FONT_XS, t, C_GRAY);
    cv_blit(0, 148);
}
static const page_t BP_DOOR = {.say = BP_SAY, .name = bp_name, .value = bp_value, .norm = bp_norm, .turn = bp_turn, .draw = bp_draw};
#ifdef PLAT_HOST
static int bp_cmd(const char *cmd, const char *a, const char *b)   /* (host.c CMD[]) bpsave KEEP GRAIN: STRETCH's two bytes as a save holds
                                          * them; bpoct N: the break's pitch at once */
{
    if (!strcmp(cmd, "bpsave")) {
        set.pitch_keep = (uint8_t)atoi(a);
        set.grain_ms = (uint8_t)atoi(b);
    } else if (!strcmp(cmd, "bpoct"))
        set.pitch = (int8_t)atoi(a);
    else
        return 0;
    changed();
    return 1;
}
static int bp_probe(const char *name, int *v)   /* (host.c PROBE[]) bread: how far into its slice the white key held reads, % of how far it has played it,
                                          * by tens: 100 its length kept, 200 an octave up in SPEED; 0 none held */
{
    brk_status_t s;
    if (strcmp(name, "bread"))
        return 0;
    brk_status(&s);
    *v = s.key >= 0 && s.key_phase > 0.0f ? (int)((s.pos - s.key_lo) / (s.key_w * s.key_phase) * 10.0f + 0.5f) * 10 : 0;
    return 1;
}
#endif
