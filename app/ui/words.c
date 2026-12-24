/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what the screen says in sentences: hints, messages, the pages' own lines, by a name each. Tables only, before every other
 * page file. (Part of app.c's unity.) */

/* ---- the buttons as printed, and every tab (ui/page.c ROW[]): a word changes here and nowhere else */
static const char *const BTN_NAME[8] = {"HOME", "EDIT", "SEQ", "ENV", "FX", "LFO", "ARP", "GLO"};
#define T_PERFORM "PERFORM"
#define T_KICKS "KICKS"
#define T_SPLIT "SPLIT"
#define T_BRKSEQ "BRK SEQ"
#define T_CHAOS "CHAOS"
#define T_PRESET "PRESET"
#define T_ATTACK "ATTACK"
#define T_BODY "BODY"
#define T_TAIL "TAIL"
#define T_DIST "DIST"
#define T_EQ "EQ"
#define T_FX "FX"
#define T_SNARE "SNARE"
#define T_HAT "HAT"
#define T_CLAP "CLAP"
#define T_BREAK "BREAK"
#define T_PATTERN "PATTERN"
#define T_KICKKEYS "KICK KEYS"
#define T_DROP "DROP"
#define T_CHAIN "CHAIN"
#define T_SPACE "SPACE"
#define T_LEVELS "LEVELS"
#define T_BRKMIX "BRK MIX"
#define T_DUCK "DUCK"
#define T_CROSS "CROSS"
#define T_MASTER "MASTER"
#define T_EFFECTS "EFFECTS"
#define T_KEYS "KEYS"
#define T_KNOBS "KNOBS"
#define T_MOTION "MOTION"
#define T_SYNC "SYNC"
#define T_SETUP "SETUP"
#define T_SCREEN "SCREEN"
#define T_RESET "RESET"

/* ---- the pages' sentences (the header's second line, 3.5 s), a part each, and the words of their messages */
static const char *const BP_SAY[1] = {"HOW THE BREAK STRETCHES AND CHANGES"};
#define BP_KEEP "KEEP LENGTH FIRST"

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
