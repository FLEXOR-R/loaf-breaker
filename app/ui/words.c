/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what the screen says in sentences: hints, messages, the pages' own lines, by a name each. Tables only, before every other
 * page file. (Part of app.c's unity.) */

/* ---- the first steps: a new FM-1's six hints (ui/screen.c hint_frame): the button that blinks, or whose keys; the header's two lines */
#define HK_WHITE 1u
#define HK_BLACK 2u
#define HINT_N 6u
static const struct { uint16_t btn; uint8_t keys; const char *a, *b; } HINT[HINT_N] = {
    {0u, HK_BLACK, "HOLD A BLACK KEY", "THE LAST ONE KILLS THE KICK"},
    {0u, HK_WHITE, "PLAY THE WHITE KEYS", "THEY CHOP THE BREAK"},
    {1u << B_HOME, 0u, "PRESS HOME AGAIN", "KICKS: A BEAT UNDER EACH KEY"},
    {0u, 0u, "TURN PRESETS", "ANOTHER TRACK, KICK AND BREAK"},
    {1u << B_EDIT, 0u, "PRESS EDIT", "YOUR KICK: TURN IT, HEAR IT"},
    {1u << B_SEL | 1u << B_ENV, 0u, "SEL + ENV", "A BUILD, THEN THE DROP"},
};
