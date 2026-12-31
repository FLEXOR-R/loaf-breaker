/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: what the screen says in sentences: hints, messages, the pages' own lines, by a name each. Tables only, before every other
 * page file. (Part of app.c's unity.) */

/* ---- the buttons as printed, and every tab (ui/page.c ROW[]): a word changes here and nowhere else */
static const char *const BTN_NAME[8] = {"HOME", "EDIT", "SEQ", "ENV", "FX", "LFO", "ARP", "GLO"};
#define T_PERFORM "PERFORM"
#define T_KICKS "KICKS"
#define T_MYKEYS "MY KEYS"
#define T_KICK "KICK"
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
#define T_EFFECTS2 "EFFECTS 2"
#define T_KEYS "KEYS"
#define T_KNOBS "KNOBS"
#define T_MOTION "MOTION"
#define T_SYNC "SYNC"
#define T_SETUP "SETUP"
#define T_SCREEN "SCREEN"
#define T_RESET "RESET"

/* ---- THE PAGES: a door's two tables, one line a part (ui/page.h: .say the header's second line, .part the chip under the tabs).
 * Widths, checked by tools/words_check.py: a sentence 212 px in FONT_XS; a chip, a card's name and its value, 50 px in FONT_T; a line
 * in the cards' place 228 px in FONT_T, 212 where it can be; a message of the header 212 a line. Each group is its step's (SPEC 11.5);
 * a table nobody reads yet costs no flash. */

/* HOME, SEQ, ENV: S1b, S1c, S1d */
static const char *const PF_SAY[1] = {"WHITE KEYS SLICES, BLACK KEYS EFFECTS"};
#if LB_MYK
static const char *const MY_SAY[3] = {"EACH WHITE KEY WHAT YOU WANT", "THE KEY IN HAND, ALL IT HAS", "YOUR KEYS, PERFORM'S KNOBS"},
    *const MY_PART[3] = {"ASSIGN", "SETTINGS", "PERFORM"}, *const MY_LK[2] = {"PERFORM", "HOME: OUT"};
#define MY_OVER "WHITE KEYS MY KEYS, BLACK KEYS EFFECTS"
#if LB_MYOPT
#define GL_MYO "PRESETS: MY KEYS"
static const char *const MY_OPTB[3] = {"OFF", "TAB", "ALL"}, *const MY_OPTS[3] = {"OFF", "A TAB OF HOME", "ALL WHITE KEYS"};
#else
#define GL_WHK "PRESETS: WHITE KEYS"
#endif
static const char *const WHK_NAME[2] = {"SLICES", "MY KEYS"};
#endif
static const char *const KK_SAY[1] = {"HOLD A KEY: KICKS IN A RHYTHM"};
#define KK_KEEPS "CHAIN KEEPS ITS KEYS"   /* (LATCH, KICK KEYS on CHAIN) */
static const char *const PL_SAY[1] = {"WRITE THE BREAK'S KICK, SNARE, HAT"};
static const char *const SQ_SAY[6] = {"WRITE THE PATTERN, A BAR AT A TIME", "THE KICK ALONE, ALL ITS BARS", "THE SNARE ALONE, ALL ITS BARS",
    "THE HAT ALONE, ALL ITS BARS", "THE CLAP ALONE, ALL ITS BARS", "THE BREAK'S SLICES, STEP BY STEP"};
static const char *const KQ_SAY[1] = {"WRITE THE RHYTHMS OF HOME, KICKS"};
#define DP_LINE "SEL + ENV: A BUILD, THEN THE DROP"
static const char *const DP_SAY[5] = {DP_LINE, "WHAT THE DROP BRINGS", "THE BUILD'S NOISE, THE KICKS", "HOW IT ENDS, HOW IT LANDS", "WHAT IS LIT MAY COME"};
static const char *const DP_PART[5] = {"BUILD", "AFTER", "SOUND", "EFFECT", "ROTATION"};
#define DP_EMPTY "EMPTY PATTERN"         /* (ROTATION's K3, refused: a pattern nobody wrote) */
#define DP_LAST "ONE STAYS IN"
static const char *const CN_SAY[1] = {"PATTERNS ONE AFTER ANOTHER"};

/* EDIT, KICK (S2): the door kp's thirty parts, in ROW[]'s order. The five a stage has while it is in use, at its row's end: no sentence of
 * the SPEC's, S1a's words */
static const char *const KP_SAY[LB_KEQ_TY ? 31 : 30] = {
    "THREE CHOICES MAKE THE KICK", "A BASE PUSHED THROUGH A DIRT", "EVEN THE TWENTY, OR JUST THIS ONE", "THE REST OF WHAT A KICK CAN USE",
    "THE FIRST MOMENT, LAID ON TOP", "THE THUMP ON TOP OF THE SUB", "A SHORT KNOCK BESIDE THE HIT",
    "THE LOW WAVE THAT CARRIES IT", "FROM HOW HIGH IT FALLS, AND WHERE TO", "ROUND OR SQUARE, HELD, UNEVEN", "A BASS BETWEEN THE KICKS",
    "A DIRTY LAYER OVER THE SUB",
    "WHAT RINGS AFTER THE HIT", "WHERE THE KICK STOPS", "CHOPPED, AND THE ROLLS' SUB", "ANOTHER KICK'S ATTACK ON THIS ONE",
    "THE WHOLE KICK PUSHED HARD", "THE SHAPE, FINER", "A SECOND ONE, FOR THE HIGHS", "OVERTONES ADDED BEFORE THE DIRT",
    "AN AMP WITH ITS OWN CHARACTER", "THE LOWS KEPT OUT OF THE DIRT",
#if LB_KM3
    "THE VERY END. CLIP'S PUSH: IN MORE",
#else
    "THE FINAL CLIP",
#endif
    "THE DIRT'S OWN WAVE, AND WHERE IN IT",
    "THE DRIVE MOVES WHILE IT RINGS",
    "BEFORE THE DIRT: IT SHAPES IT", "BETWEEN DRIVE AND DISTO",
#if LB_KEQ_TY
    "WHAT EACH BAND OF THE MID EQ DOES",
#endif
    "AFTER THE DIRT",
    "AN EFFECT ON THIS KICK ALONE", "A SECOND ONE, AFTER FX1"};
static const char *const KP_PART[LB_KEQ_TY ? 31 : 30] = {
    "SOUND", "MAKE", "LEVEL", "MORE", "HIT", "PUNCH", "TOK", "SUB", "PITCH", "SHAPE", "BASS", "GRIT", "TAIL", "END", "GATE", "STACK",
    "DRIVE", "DISTO", "SCREAM", "HARM", "WRECK", "XSUB", "LAST", "WAVE", "ENV", "PRE EQ", "MID EQ",
#if LB_KEQ_TY
    "MID TYPE",
#endif
    "KICK EQ", "FX1", "FX2"};
#if LB_KEQ_TY
/* (27 Dec 2026) MID TYPE's four cards; what a band of the MID EQ is (dsp/kick.h KICK_ME_*), and what the header says of each */
static const char *const MT_BAND[4] = {"BAND 1", "BAND 2", "BAND 3", "BAND 4"};
static const char *const MT_KIND[2][KICK_ME_N] = {{"EQ", "CLIP", "PHASE"},
    {"LIFTS OR CUTS, NO MORE", "CLIPS WHAT IT LIFTS", "TURNS THE WAVE ROUND"}};
#endif
#define KP_WT "WT"                       /* (WAVE's chip while DRIVE ENV is there too: nine names; ENV, DRIVE ENV's, as 0.9.138's row says it) */
#define KP_NEW "K2 K3 K4: NEW SUBS, PUNCHES, HITS"   /* (SOUND's sentence on a 909, 909, CLICK) */
/* MORE's settings (ui/kickpage.c MR_*); the sentence of those with no page of their own, from SUB FX on: a page's is KP_SAY's */
static const char *const MR_NAME[] = {"GRIT", "STACK", "DRIVE ENV", "TOK", "WAVE", "SUB FX", "GRIT FX", "HIT FX", "PUNCH FX", "SUSTAIN", "PITCH",
    "REV BASS", "PUNCH", "CLEAN",
#if LB_KM3
    "CLIP",
#endif
    "SCREAM", "SUB",
#if LAY_CPU
    "SYSTEM", "METER",
#endif
};
static const char *const MR_SAY[] = {
    "AN EFFECT ON THE SUB ALONE", "AN EFFECT ON THE GRIT ALONE", "AN EFFECT ON THE HIT ALONE", "AN EFFECT ON THE PUNCH ALONE",
    "THE DIRT HELD UP AS IT RINGS", "HOW IT FALLS, HOW NOTES SLIDE", "HOW THE REVERSE BASS RISES", "THE 909 PUNCH, DARK TO BRIGHT",
    "A CLEAN SUB, A KICK BLENDED IN",
#if LB_KM3
    "A CLIP BEFORE THE KICK EQ",
#endif
    "WHAT IT LEAVES, WHAT IT PUSHES", "THE SUB, ROUND TO GROWLING",
#if LAY_CPU
    "WHAT EACH STAGE COSTS THE CPU", "THE CPU IN THE HEADER, 2ND CORE",
#endif
};

/* EDIT, the drums and the break (S3) */
#define DR_LINE "THE SNARE, THE HAT, THE CLAP"
static const char *const DR_SAY[6] = {DR_LINE, DR_LINE, DR_LINE, DR_LINE, DR_LINE, DR_LINE};
static const char *const DR_PART[6] = {"SOUND", "SHAPE", "SOUND", "SHAPE", "SOUND", "SHAPE"};
static const char *const BP_SAY[1] = {"HOW THE BREAK STRETCHES AND CHANGES"};
#define BP_PITCH "SEMITONES: OCT- OCT+"    /* (after the pitch and its sign, large) */
static const char *const BP_LEN[2] = {"PITCHED, A SLICE CHANGES LENGTH TOO", "PITCHED, A SLICE KEEPS ITS LENGTH"};
#define BP_LAND "A KEY LANDS ON THE NEXT "   /* (SNAP, in this break's own time) */
#define BP_ONCE "A KEY PLAYS AT ONCE"

/* FX, LFO (S4) */
#define FX_NONE "PRESETS PUTS AN EFFECT HERE"
static const char *const FX_SAY[BRK_NFXT] = {   /* (by what is in the slot: the door's own .say follows its four) */
    [FXT_DRIVE] = "PUSHED AND CLIPPED", [FXT_CRUNCH] = "FEWER BITS, A LOWER RATE", [FXT_EQ] = "LOW, MID, HIGH",
    [FXT_MBCOMP] = "THREE BANDS HELD TIGHT", [FXT_EMPTY] = FX_NONE, [FXT_FILTER] = "LOW, BAND OR HIGH PASS",
    [FXT_PUNCH] = "THE HITS HELD TIGHT, LOUDER", [FXT_FLANGER] = "A COMB SWEEPING UP AND DOWN", [FXT_RING] = "MULTIPLIED BY A TONE, METALLIC",
    [FXT_TREMOLO] = "THE LEVEL CUT ON THE TEMPO", [FXT_REVERB] = "A ROOM AROUND IT ALL", [FXT_DELAY] = "ECHOES ON THE TEMPO",
    [FXT_TAPE] = "WARM, A LITTLE WOW", [FXT_CLIP] = "THE PEAKS CUT, LOUDER"};
static const char *const SP_SAY[1] = {"ECHO AND REVERB ON THE BREAK"};
static const char *const MIX_SAY[5] = {"HOW LOUD EACH SOUND IS", "THE BREAK'S KICK, SNARE, HAT", "THE BREAK STEPS BACK FOR THE KICK",
    "THE SNARE TAKES THE KICK'S ATTACK", "THE LAST THING BEFORE THE OUTPUT"};

/* HOME's SPLIT and CHAOS, ARP, GLO (S5). MOTION's sentence is S1a's: the SPEC has none */
static const char *const ST_SAY[1] = {"TWO BREAKS TAKE TURNS IN THE LOOP"};
#define CH_LINE "ODD SLICES, THE SAME EVERY LOOP"
static const char *const CH_SAY[4] = {CH_LINE, CH_LINE, CH_LINE, CH_LINE};
static const char *const CH_PART[4] = {"HOW MUCH", "WHERE", "FILL", "GENERATOR"};
static const char *const OV_SAY[] = {"HOLD A WHITE KEY: AN EFFECT ON TOP",
#if LB_FX2
    "HOLD A WHITE KEY: MORE EFFECTS",
#endif
    };
#if LB_FX2
static const char *const OV_ONLY[2] = {"THIS ONE IS ON THE BREAK ALONE", "THIS ONE IS ON THE KICK ALONE"};   /* (its TAKES, grey) */
#endif
#define KY_LINE "WHAT EACH BLACK KEY DOES"
#if LB_BK4                               /* (27 Dec 2026: the black keys' fourth row; the clear, three presses of the two buttons) */
static const char *const KY_SAY[4] = {KY_LINE, KY_LINE, KY_LINE, "SEL AND REC HELD TOGETHER"};
static const char *const KY_PART[4] = {"PLAIN", "SEL +", "REC +", "SEL + REC"};
#define CLR_BTN "SEL + REC X3"
#define CARD_CLR "REC X3: CLEAR THIS"
#define CLR_MORE "ONCE MORE"
#else
static const char *const KY_SAY[3] = {KY_LINE, KY_LINE, KY_LINE};
static const char *const KY_PART[3] = {"PLAIN", "SEL +", "REC +"};
#define CLR_BTN "SEL + REC"
#define CARD_CLR "REC: CLEAR THIS"
#endif
#define KN_LINE "WHAT K1-K4 TURN WITH SEL OR REC"
static const char *const KN_SAY[3] = {KN_LINE, KN_LINE, KN_LINE};
static const char *const KN_PART[3] = {"SEL +", "REC +", "HOME K4"};
static const char *const MO_SAY[2] = {"KNOB TURNS RECORDED IN THE PATTERN", "HOW LONG IT RUNS, HOW IT RECORDS"};
static const char *const MO_PART[2] = {"MOTION", "SETTINGS"};
static const char *const GL_SAY[3] = {"IN TIME WITH OTHER MACHINES", "THE MACHINE ITSELF", "HOW IT LOOKS"};
static const char *const RS_SAY[1] = {"ONE THING BACK AS IT CAME"};

/* ---- A KNOB WHOSE WORK ISN'T HEARD (25 Dec 2026, FLEXOR): it turns all the same, and the header says which and its value, then NOT HEARD:
 * and why, 1.5 s (common.c nh, nh_say). DISTO IS OFF, LEVEL IS AT 0 are made of the card in question's name and of what it reads. The
 * others: the NH_* below, and the lines with (NH), a picture's or a message's too. Measured behind NOT HEARD: by tools/words_check.py */
#define NOT_HEARD "NOT HEARD: "
#define NH_IS_OFF " IS OFF"
#define NH_IS_0 " IS AT 0"
#define NH_NOTE "NO NOTE IN SEQ"          /* (GLIDE: from a step's note to the next one's) */
#define NH_RBTAIL "TAIL IS CLEAN"         /* (REV BASS: TAIL, MODE) */
#define NH_MORPH "MORPH PLAYS "          /* (KICK 12: MORE, CLEAN) */
#define NH_WHEN "WHEN IS OFF"
#define NH_DUCK "DUCK IS OFF"
#define NH_AMOUNT "AMOUNT IS OFF"        /* (CROSS) */
#define NH_ECHO "ECHO IS OFF"
#define NH_REVERB "REVERB IS OFF"
#define NH_FLT "HOME FILTERS ARE OFF"    /* (MASTER's FILTERS and RESO) */
#define NH_SPLIT "SPLIT IS OFF"
#define NH_CHAOS "CHAOS IS OFF: HOW MUCH, K1"
#define NH_FILL "FILL IS OFF: K1"
#define NH_BP "THIS BP IS EMPTY"
#define NH_KK "KICK KEYS IS OFF"         /* (LATCH) */
#define NH_BARS "NO BARS: BUILD, K1"     /* (DROP: what only a build plays) */
#define NH_GAP "NO GAP: BUILD, K4"
#define NH_DFX "NO EFFECT: K1"
#define NH_ROOM "GAP TOO LONG: BUILD, K4"
#define NH_NOK "NO KICK ROLLS: BUILD, K2"   /* (BUILD KICK) */
#define NH_ONE "NOTHING IN ROTATION"     /* (ORDER) */

#define KEY_NEW "AS NEW"                 /* (KEY 3, held, SEL pressed) */

/* ---- THE FOOT: one line in the cards' place, 1.5 s (common.c foot_say), or under a picture (LOWER CASE of a number: the page adds it) */

/* SEL's and REC's cards, PLAY without a sound (S1d) */
static const char *const CARD_TOP[2] = {"HOLD SEL AND:", "HOLD REC AND:"};
static const char *const CARD_ROW[3][3] = {{"SELECT", "TEMPO", "BREAK TIME"}, {"ALGORITHM", "BREAK", "BRK SEQ"},
    {"PRESETS", "KICK", "PATTERN"}};     /* (the encoder, SEL's, REC's; on EDIT's KICK SEL's PRESETS is the pattern) */
static const char *const CARD_KEYS[2] = {"KEYS: THE BREAK", "KEYS: THE KICK"};   /* (the two words only on LOAF's own keys) */
static const char *const CARD_OCT[2] = {"OCT-", "OCT+"};   /* (then each one's function there, when it has one) */
static const char *const CARD_OWN[3] = {"ARP: COPY THIS", CARD_CLR, "ARP: PASTE ON THIS"};   /* (SEL's: what its page copies, clears, a word) */
enum { CT_KICK = 1, CT_DRUM, CT_DROP, CT_BAR, CT_BP, CT_BANK, CT_ROW, CT_KEY, CT_EFFECT, CT_BAND, CT_OTHERS };
static const char *const CARD_THIS[] = {0, "KICK", "DRUM", "DROP", "BAR", "PATTERN", "BANK", "ROW", "KEY", "EFFECT", "BAND", "ALL BUT THIS"};
#define CARD_RULE "SEL PICKS THE SOUND, REC PICKS THE RHYTHM"
#define CARD_REC "TO RECORD: SEQ, THEN REC"
#define MU_SPK "SPEAKER IS OFF: GLO, SETUP"
#define MU_MASTER "MASTER IS AT ZERO"
#define MU_MIX "BREAK AND KICK ARE AT 0: LFO"

/* what a page's picture says when a black key, or nobody, holds something off (every page). (NH) */
#define OFF_BY "OFF BY THE "             /* (the KICK's stages: then the key's name, OFF_KEY) */
#define OFF_KEY " KEY"
#define OFF_CHS "OFF BY THE CHS KEY"
#define OFF_BSQ "OFF BY THE BSQ KEY"
#define FX_MUTED "MUTED"                 /* (LEVELS' FX card while SEL + FX has it silent) */

/* HOME, BRK SEQ (S1b); KICK KEYS, PATTERN (S1c); CHAIN, DROP (S1d) */
#define PL_NAME0 "THE BREAK"             /* (its wheel's first: no BRK SEQ in this pattern) */
#define PL_HOWOFF "OFF: PRESETS, LEFT"
#define PL_CHIP "BSQ"                    /* (the header, while BRK SEQ plays: its black key's name) */
#define PL_ONSAY "ON. OFF: PRESETS TO THE BREAK"
#define PL_KEPT "KEPT AS BP"             /* (then its number) */
#define PL_LOADNO "PICK A BP FIRST"      /* (REC + PRESETS on THE BREAK or a ready one) */
#define PL_LOADNO2 "BP1 TO BP16"
#define PL_LOADED0 "AS IT WAS"           /* (its left end) */
#define PL_FULL "NOT KEPT"
#define PL_FULL2 "CLEAR A BP FIRST"
#define PL_BACK "PRESET BACK"
#define PL_FREE "FREE"                   /* (MIX, LINK: PATTERN or FREE) */
#define PL_STAYS "BRK SEQ STAYS"
#define PL_STAYS2 "WHATEVER PATTERN PLAYS"
#define PL_FOLLOWS "BRK SEQ FOLLOWS"
#define PL_FOLLOWS2 "EACH PATTERN'S OWN"
#define NH_FREE "BRK SEQ'S LINK IS FREE"
#define PL_STEP "WRITE A STEP FIRST"      /* (nothing there to turn: on THE BREAK every knob, ROTATE on a row with no step) */
#define PL_RAW "AS RECORDED"             /* (the picture's line: THE BREAK; a BP with nothing in it) */
#define PL_EMPTY "EMPTY"
#define PL_UNDO CLR_BTN ": BACK"       /* (a row emptied: the same press puts it back) */
#define SQ_SAME "SAME: THE SOUND YOU HAVE STAYS"
#define SQ_BRINGS "WHAT IT BRINGS WITH IT"
#define SQ_CLEAR "KICK BREAK BRK SEQ SAME"
#define SQ_COPY "SEL + SEQ COPIES A PATTERN"
#define SQ_REST "LAST BLACK KEY: A REST"
#define SQ_STOP "STOP TO WRITE STEP BY STEP"
#define SQ_STEP "REC: STEP BY STEP"      /* (the CUSTOMs) */
#define KQ_BASE "BASE STAYS: K1, A BANK"
#define KQ_TRI "1/8T: A ROLL, NO STEPS"
#define CN_PLAYS "PLAYS WITH 4 OR 8"     /* (NH) */
#define CN_READY "PRESETS PLAYS IT"      /* (25 Dec 2026: READY TO PLAY didn't say how) */

/* the kick (S2) */
#define K_CLEAN "CLEAN SETS IT: TAIL"
#define K_808 "808 SETS IT: ATTACK, PUNCH"
#define K_OFF "SWITCHED OFF: TURN A KNOB"   /* (by 0.9.138's CPU page, or by a key the layout no longer has: a turn alone puts it back) */
#define K_WHOLE "A WHOLE KICK: GLO, RESET"
#if LAY_CPU
#define K_VOICE "THE VOICE ALWAYS PLAYS: K4"
#endif

/* the drums, the break (S3) */
#if LAY_NO_LAB
#define DR_LAB "MADE IN THE LAB: ITS BASE SOUND"
#else
#define DR_LAB "MADE IN THE LAB: PLAYS AS BEFORE"
#endif
#define DR_WHOLE "ALL THE DRUMS: GLO, RESET"
#define DR_INP " IN P"                   /* (NO SNARE IN P1: SEQ, a drum's page while the pattern in hand has no step of it; WY_KICK2) */

/* FX, SPACE, DUCK (S4) */
#define FX_OFF "OFF: SEL + FX"           /* (an effect gets ready in silence, then is switched on. (NH), and the six below) */
#define FX_KILON "ON WHILE KIL IS ON"    /* (KIL's LINK TO: this slot is that key's) */
#define FX_KILOFF "OFF WHILE KIL IS ON"
static const char *const SP_NAME[9] = {"OFF", "ROOM", "HALL", "DUB", "SNARE ROOM", "SNARE DUB", "KICK HALL", "HAT DUB", "YOURS"};
static const char *const SP_TAKE[4] = {"ON THE WHOLE BREAK", "ON ITS SNARES", "ON ITS KICKS", "ON ITS HATS"};
#define SP_OFF "OFF: TURN PRESETS, ECHO OR REVERB"
#define SP_NOFX "NO EFFECT ON"
#define SP_FADER "THE FX FADER IS AT 0: LFO"
#define SP_MUTED "EFFECTS MUTED: SEL + FX"
#define DK_DRUMS "DRUMS ONLY"

/* SPLIT, CHAOS, KNOBS, GLO, RESET (S5) */
#define ST_OFF "K1: ON, B PLAYS TOO"
#define CH_KEY "COMES: THE SHR KEY"
#define CH_COMES "COMES: EVERY "         /* (then 4 BARS) */
#define CH_NEVER "NEVER: K2"
#define CH_SHUF "SHUFFLE: ALWAYS A WHOLE BAR"
#define CH_GENL "ONE LOOP IN FOUR BREAKS THE RULES"
#define KN_OWN "'S OWN"                  /* (after KICK 7: SEL's four are each kick's) */
#define KN_ALL "ALL KICKS"
#define KY_LOAF "LOAF"                   /* (LAYOUT: a new FM-1's keys) */
#define KY_ITS "ITS OWN"                 /* (a key with SEL or REC: what it does without) */
#define KY_FIRST "YOURS FIRST: K1"       /* (FUNCTION on LOAF's or FLEXOR's keys, while YOURS holds the player's: it would be written over) */
#define GL_NOTES "NOTES IN: K3"
#define GL_KNOBS "K1 TO K4"
#define GL_ROLLV "ALGORITHM: ROLL VIEW"
#define GL_RECM "ALGORITHM: REC MODE"
static const char *const RM_NAME[2] = {"RECORD", "BLACK KEYS"};
#define GL_EXT "THE CLOCK COMING IN SETS IT"
#define GL_TAP "WHITE KEYS: TAP THE TEMPO"
#define GL_NOCLK "ON, NO CLOCK YET"
#define GL_VER "VERSION "
static const char *const RS_WHAT[7] = {"THIS KICK", "ALL KICKS", "THE DRUMS", "FX AND MIX", "KEYS AND KNOBS", "WIPE MEMORY",
    "EVERYTHING"};
/* what each puts back, a / where a line ends, 144 px a line (RESET's picture, reset.c) */
static const char *const RS_TELL[7] = {"AS IT CAME, WITH ITS FX/AND SEL + K1 TO K4. ITS/STEPS AND THE LEVEL STAY.",
    "KICK 1 TO 20 AS THEY/CAME. WHAT YOU MADE OF/THEM IS LOST.",
    "KIT 1 TO 10: EVERY SNARE,/HAT AND CLAP AS IT CAME.",
    "FX, FOUR EFFECTS AND/SPACE, AND LFO'S PAGES:/LEVELS, BRK MIX, DUCK,/CROSS, MASTER.",
    "THE BLACK KEYS AND THEIR/LAYERS, THE WHITE KEYS,/SEL'S, REC'S AND HOME'S/KNOBS, ARP'S EFFECTS,/THE SCREEN, THE LIGHTS.",
    "EVERY SETTING, KICK,/PATTERN AND SAMPLE./YOUR BREAKS STAY./SWITCH IT OFF AND ON/AFTER: A NEW FM-1.",
    "SETTINGS, KICKS, PATTERNS/AND CHAINS OF A NEW FM-1,/SAVED AT ONCE. YOUR/BREAKS AND SAMPLES STAY."};
#define SAVE_WIPED "SWITCH OFF, ON FIRST"    /* (SAVE after WIPE MEMORY: nothing is written until then) */
#define RS_WIPED "DONE. SWITCH IT OFF AND/ON FOR A NEW FM-1, OR PUT/ANOTHER FIRMWARE IN NOW."
#define RS_TURN "K4: 5 CLICKS, THEN GLO"
#define RS_GLO "NOW PRESS GLO"
#define RS_NEW "A NEW FM-1"
#define RS_CAME "EVERYTHING AS IT CAME"

/* A BLACK KEY THAT DOES NOTHING (S5, SPEC 3.4): held.c's `why`, said once a press */
#define WY_DRV "DRIVE IS OFF: EDIT, DIST"
#define WY_DST "DISTO IS OFF: EDIT, DIST"
#define WY_SDR "SUB DRIVE IS OFF: EDIT, DIST"
#define WY_SCR "SCREAM IS OFF: EDIT, DIST"
#define WY_WRK "WRECK IS OFF: EDIT, DIST"
#define WY_XSB "X FREQ IS OFF: EDIT, DIST"
#define WY_PEQ "PRE EQ IS FLAT: EDIT, EQ"
#define WY_MEQ "MID EQ IS FLAT: EDIT, EQ"
#define WY_MOD "A 909: NOTHING TO SWITCH"
#define WY_KICK "NO KICK IN P"           /* (then its number and WY_KICK2) */
#define WY_KICK2 ": SEQ"
#define WY_BSQ "THIS BP IS EMPTY: HOME, BRK SEQ"
#define WY_CHS "CHAOS IS AT 0: K3"
#define WY_SHR "NO FILL PICKED: K1"
#define WY_SHR2 "EVERY IS OFF: K2"
#define WY_BMX "BRK MIX IS FLAT: LFO"
#define WY_DRUMS "DRUMS ARE AT 0: LFO"
#define WY_ARP "THIS KEY IS OFF: TURN K1"
#define WY_ARP2 "AMOUNT IS AT 0: K2"     /* (an ARP key's, held) */
#if LB_FX2
static const char WY_ARP0[] = "ITS AMOUNT IS AT 0";   /* (a white key's: AMOUNT is K1, or MY KEYS' K3) */
#endif
#define WY_KIL "THE KICKS ARE KILLED: KIL"
#define WY_KBR "THE BREAK IS KILLED: KBR"
#define OV_OVER "OVER"                 /* (an effect's picture: it has ended on the 1, the finger still down) */
#define WY_MOT "NO MOTION RECORDED HERE"

/* ---- THE HEADER'S MESSAGES of two lines (common.c head_say: a pair, texts that stay in the flash) */
#define HD_SEL "HOLD SEL"                /* (what copies, pastes, clears, takes back: never locked) */
#define HD_DROP "AT THE DROP"            /* (S1d: the build's own line) */
#define HD_NEXT "NEXT: P"                /* (S1d: AFTER's card; then its number) */
#define HD_ALIEN "ANOTHER VERSION'S SAVE", "ITS BREAKS HAVE OTHER NUMBERS"   /* (S1d: once a power-on) */
#define HD_TRACKS "YOUR TRACKS WERE SONGS", "CHAIN PLAYS PATTERNS IN ORDER"  /* (S1d: once, at CHAIN's first opening) */

/* ---- WHAT'S NEW (SPEC 8.1; ui/screen.c news_draw): a button's box and its line; "" a line alone */
#define NEWS_L 13u
static const char *const NEWS[NEWS_L][2] = {
#if !LB_CUSTOM
    {"", "ONE LOAF BREAKER, NO MODES"}, {"", "EDIT HOLDS A NEW KICK ENGINE"}, {"SELECT", "HOME: THE TEMPO. ELSEWHERE: TABS"},
     {"HOME", "AGAIN: ITS NEXT TAB"}, {"EDIT", "THE KICK, THE DRUMS, THE BREAK"}, {"SEQ", "A TAB FOR EACH INSTRUMENT"},
     {"BSQ", "LIT UP THERE: BRK SEQ PLAYS"}, {"ENV", "DROP. CHAIN: PATTERNS IN ORDER"}, {"GONE", "LABS, ROOM, TRACKS"},
     {"", "YOUR KICKS AND PATTERNS: AS THEY WERE"}, {"", 0}, {"", "WHAT MOVED WHERE: THE SITE"}, {"", "PRESS ANY BUTTON"}
#else
    {"", "ONE ROW OF TABS A BUTTON"}, {"", "EDIT: THE KICK IN SEVEN TABS"}, {"SELECT", "THE TABS. SEL HELD: THE TEMPO"},
     {"HOME", "AGAIN: ITS NEXT TAB"}, {"SEQ", "A PATTERN'S KICK AND BREAK"}, {"ENV", "DROP. CHAIN: THEN ANOTHER CHAIN"},
     {"FX", "SPACE: ECHO, REVERB, THE BREAK"}, {"GLO", "RESET: SIX THINGS"}, {"GONE", "SECOND PAGES, HOME HELD"},
     {"", "YOUR KICKS AND PATTERNS: AS THEY WERE"}, {"", 0}, {"", "WHAT MOVED WHERE: THE SITE"}, {"", "PRESS ANY BUTTON"}
#endif
};   /* (0: the line this save needs) */
static const char *const NEWS_SAVE[5] = {"YOUR TRACKS NO LONGER PLAY: SEE CHAIN",
    LAY_NO_LAB ? "A LAB DRUM PLAYS ITS BASE SOUND" : "", LAY_NO_ROOM ? "DRUMS WITH ROOM ARE DRY NOW" : "",
    "SCREAM, D+ TAIL: REPAIRED, ONCE TURNED", "A TUTORIAL: GLO, SETUP, K4"};   /* (the first that is true: news_save) */
static const char *const NEWS_BEG[2] = {"HOME", "GENERATOR: NOW IN CHAOS, LAST"};   /* (a BEGINNER's save: in GONE's place) */

/* ---- the TUTORIAL (ui/screen.c hint_frame): a step a line: the page it is on (TN_*, or a line of ROW[]), what does it (TA_*: how many, which wheel),
 * whether it takes the sound, how long there is to hear or read it once done (tenths); what blinks; the header's two lines, then what to remember */
#define HK_WHITE 1u
#define HK_BLACK 2u                      /* (the first) */
#define HK_KIL 4u                        /* (the last) */
enum { TA_PLAY, TA_KEYS, TA_BLACK, TA_KIL, TA_TURN, TA_SAVE };
#define TN_ANY 0xFFu
#define TN_KICK 0xFEu                    /* (the KICK's seven tabs) */
#define TN_FX 0xFDu                      /* (the four slots) */
#define TW_KS 0xFFu                      /* (K1 to K4, any) */
/* (26 Dec 2026, FLEXOR, on a new machine: "aller jusqu'au séquenceur de break, c'est pas nécessaire"; the kick's switch "bien dans le tutoriel"; no
 * SEL + nor REC + black keys, "les gens vont faire ce qu'ils veulent avec": twelve steps, it was eighteen) */
static const char TUT_OK[] = "OK", TUT_END[] = "THAT IS ALL. ENJOY";
static const struct { uint8_t at, act, n, wheel, play, wait, keys; uint16_t btn; const char *a, *b, *ok; } TUT[] = {
    {TN_ANY, TA_PLAY, 0, 0, 0, 40, 0, 1u << B_PLAY, "PRESS PLAY", "THE BREAK STARTS", "PLAY AGAIN STOPS IT"},
    {R_PF, TA_KEYS, 4, 0, 1, 25, HK_WHITE, 0, "PLAY THE WHITE KEYS", "THEY CHOP THE BREAK", "HELD, A KEY LOOPS"},
    {TN_ANY, TA_BLACK, 0, 0, 1, 25, HK_BLACK, 0, "HOLD THE FIRST BLACK KEY", "THE BREAK ROLLS", "EACH ONE: ANOTHER EFFECT"},
    {R_PF, TA_TURN, 1, EN_ALGO, 1, 55, 0, 0, "TURN ALGORITHM", "ANOTHER BREAK", "IT COMES AS THE LOOP ENDS"},
#if LB_CUSTOM                            /* (SELECT alone: HOME's tabs, main.c SEL_BPM) */
    {R_PF, TA_TURN, 3, EN_SELECT, 1, 25, 0, 1u << B_SEL, "HOLD SEL, TURN SELECT", "THE TEMPO", "SELECT ALONE: THE TABS"},
#else
    {R_PF, TA_TURN, 3, EN_SELECT, 1, 25, 0, 0, "TURN SELECT", "THE TEMPO", "ON OTHER PAGES: THE TABS"},
#endif
    {LB_CUT_DRUMS ? R_SQ : R_SQ + 1, TA_TURN, 4, EN_K1, 1, 50, 0, 0, "TURN K1 UP TO 4", "A KICK ON EACH BEAT", "P1: YOUR FIRST PATTERN"},
    {LB_CUT_DRUMS ? R_SQ : R_SQ + 1, TA_KEYS, 2, 0, 1, 40, HK_WHITE, 0, "TAP TWO WHITE KEYS", "KICKS IN, KICKS OUT", "SIXTEEN STEPS: A BAR"},
    {TN_ANY, TA_KIL, 2, 0, 1, 25, HK_KIL, 0, "PRESS THE LAST BLACK KEY", "KICK OFF. AGAIN: KICK ON", "THE KICK'S SWITCH: KIL"},
    {TN_KICK, TA_TURN, 1, EN_PRESET, 0, 30, 0, 0, "TURN PRESETS", "ANOTHER KICK", "TWENTY, YOURS TO CHANGE"},
    {TN_KICK, TA_TURN, 3, TW_KS, 0, 30, 0, 0, "TURN A KNOB, K1 TO K4", "THE FOUR BOXES BELOW", "THE PICTURE IS ITS SOUND"},
    {TN_FX, TA_TURN, 1, EN_PRESET, 1, 50, 0, 0, "TURN PRESETS", "AN EFFECT, READY MADE", "FOUR AT ONCE, A TAB EACH"},
    {TN_ANY, TA_SAVE, 0, 0, 0, 60, 0, 1u << B_SAVE, "PRESS SAVE", "KEPT WHEN SWITCHED OFF", "AGAIN: GLO, SETUP, K4"},
};
#define TUT_N ((uint32_t)(sizeof TUT / sizeof TUT[0]))
_Static_assert(sizeof TUT / sizeof TUT[0] == 12u, "ASK says how many steps");
/* the window of a new FM-1's first start (FLEXOR, 25 Dec 2026: "à l'allumage, avoir une fenêtre comme c'était le cas avant, à choisir entre un
 * tutoriel ou juste démarrer") */
static const char *const ASK[2][2] = {{"TUTORIAL", "12 STEPS, WHILE IT PLAYS"}, {"JUST PLAY", "NO TUTORIAL, STRAIGHT TO HOME"}};
#define ASK_HOW "TURN A KNOB, PRESS PLAY"
#define ASK_LATER "LATER: GLO, SETUP, K4"
