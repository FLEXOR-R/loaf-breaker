/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: brkpage.c: EDIT's BREAK, how the break stretches and where a key lands. (24 Dec 2026: evo/b0's GP_BREAK, its four values
 * and its picture as they were; S3's page from here, SPEC 2.2. THE EXAMPLE OF A DOOR, ui/page.h. Part of app.c's unity.) */
static const char *bp_name(uint32_t p, uint32_t k)
{
    static const char *const N[4] = {"PITCH", "GRAIN", "SNAP", "LEVEL"};
    (void)p;
    return N[k];
}
static void bp_value(uint32_t p, uint32_t k, char *t)
{
    (void)p;
    if (k == 0u)
        text_cat(t, pitch_keeps() ? "KEEP LEN" : "SPEED");
    else if (k == 2u)
        text_cat(t, SNAP_SHORT[snap_index()]);
    else {
        int_text(k == 3u ? set.brk_level : set.grain_ms ? set.grain_ms : 30, t);
        text_cat(t, k == 3u ? "%" : " MS");
    }
}
static float bp_norm(uint32_t p, uint32_t k)
{
    (void)p;
    return k == 1u ? (float)((set.grain_ms ? set.grain_ms : 30) - 10) * (1.0f / 70.0f) : k == 3u ? (float)set.brk_level * 0.01f : -1.0f;
}
static const char *bp_wait(uint32_t p, uint32_t k)   /* (the grain: only while the length is kept) */
{
    (void)p;
    return k == 1u && !pitch_keeps() ? BP_KEEP : 0;
}
static void bp_turn(uint32_t p, uint32_t k, int32_t d)
{
    char t[16];
    if (k == 0u)
        set.pitch_keep = d > 0 ? 1u : 2u;   /* (right KEEP LENGTH, left SPEED) */
    else if (k == 1u)
        set.grain_ms = (uint8_t)clamp((int32_t)(set.grain_ms ? set.grain_ms : 30u) + d * 5, 10, 80);
    else if (k == 2u)
        set.snap = (uint8_t)(clamp((int32_t)snap_index() + d, 0, SNAPS - 1) + 1);
    else
        set.brk_level = (uint8_t)clamp((int32_t)set.brk_level + d * 2, 0, 100);
    t[0] = 0;
    bp_value(p, k, t);
    app_say(k == 3u ? "BREAK LEVEL" : bp_name(p, k), k == 0u && pitch_keeps() ? "KEEP LENGTH" : k == 2u ? SNAP_NAME[snap_index()] : t);
    changed();
}
static void bp_draw(const brk_status_t *st, uint32_t now)
{
    char t[32], v[16];
    (void)st, (void)now;
    cv_begin(240, 44, C_BLACK);
    cv_blit(0, 44);
    cv_begin(240, 52, C_BLACK);          /* what the mode does, the pitch now */
    cv_text(6, 2, &FONT_T, "PITCH", C_GRAY);
    cv_text(96, 2, &FONT_T, pitch_keeps() ? "KEEP LENGTH" : "SPEED", C_HI);
    cv_text(96, 16, &FONT_XS, pitch_keeps() ? "SLICES KEEP LENGTH" : "PITCH CHANGES LENGTH", C_DIM);
    cv_text(6, 30, &FONT_T, "NOW", C_GRAY);
    t[0] = set.pitch > 0 ? '+' : 0;
    t[1] = 0;
    int_text(set.pitch, t + (set.pitch > 0));
    text_cat(t, " ST  (OCT- / OCT+)");
    cv_text(96, 30, &FONT_T, t, C_WHITE);
    cv_blit(0, 88);
    cv_begin(240, 52, C_BLACK);
    cv_text(6, 2, &FONT_T, "GRAIN", C_GRAY);
    t[0] = 0;
    bp_value(0u, 1u, t);
    cv_text(96, 2, &FONT_T, t, pitch_keeps() ? C_WHITE : C_DIM);
    cv_text(96, 14, &FONT_XS, "LOWER: TIGHTER HITS", C_DIM);
    cv_text(6, 30, &FONT_T, "SNAP", C_GRAY);   /* where a key lands, and what that is in this break */
    t[0] = 0;
    text_cat(t, SNAP_NAME[snap_index()]);
    if (snap_index()) {
        text_cat(t, " = ");
        sixteenths_text(SNAP_SL[snap_index()] * key_sps(brk_get_break()), v);
        text_cat(t, v);
    }
    cv_text(96, 30, &FONT_T, t, C_HI);
    cv_blit(0, 140);
}
static const page_t BP_DOOR = {.say = BP_SAY, .name = bp_name, .value = bp_value, .norm = bp_norm, .wait = bp_wait, .turn = bp_turn,
    .draw = bp_draw};
