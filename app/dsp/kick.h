/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH's kick (PRD K-*): a synthesised kick of four layers for gabber, hardcore and techno over the break.
 *   SUB    the low foundation: a sine dropping to its pitch, a long tail
 *   PUNCH  the hit and the body: a sine swept fast from far above (909 style)
 *   GRIT   the dirty mids: FM through a drive, noise mixed in by its tone
 *   CLICK  the transient: a short burst of noise and a click
 * Each layer has a level, pitch, decay and tone, and an effect of its own (drive, crunch, filter, ring mod) with a
 * wet mix; the layers sum into INTENSITY (a drive into a clipper: the distorted gabber kick). Platform-free like the
 * break engine. Settings from the main loop (kick_set, read once a block); triggers at sample offsets in the render. */
#pragma once
#include <stdint.h>
#include "../lb_custom.h"

enum { KL_SUB, KL_PUNCH, KL_GRIT, KL_CLICK, KICK_LAYERS };
enum { KFX_OFF, KFX_DRIVE, KFX_CRUNCH, KFX_FILTER, KFX_RING, KICK_FX };
extern const char *const KICK_LAYER_NAME[KICK_LAYERS];
extern const char *const KICK_FX_NAME[KICK_FX];
extern const float KICK_EQ_F0[3];          /* (the PRE EQ's three bells, Hz) */

typedef struct {
    float level;                         /* 0..1 */
    float pitch;                         /* 0..1: SUB 30..90 Hz, PUNCH 50..200 Hz, GRIT 40..400 Hz, CLICK 1..12 kHz */
    float decay;                         /* 0..1: to -40 dB in SUB 60..1500 ms, PUNCH 20..400, GRIT 20..800, CLICK
                                          * 1..40 */
    float tone;                          /* 0..1: SUB its saturation, PUNCH its sweep, GRIT FM depth and noise,
                                          * CLICK noise or click */
    uint8_t fx;                          /* KFX_* */
    uint8_t rsv[3];
    float fa, fb, wet;                   /* the effect's two settings and its mix, 0..1 */
} kick_layer_t;                          /* 32 bytes */
/* LOAF BREAKER: TERROR, after INTENSITY: the kick's mids and highs driven hard into a wavefolder and a clip, the sub
 * under them kept clean; 0 off .. 100. In the SUB layer's first spare byte (a kick saved before it: 0, off) */
#define KICK_TERROR(k) ((k)->l[KL_SUB].rsv[0])
/* LOAF BREAKER: TERROR 2, the violent one, after TERROR, 0 off .. 100: the whole kick driven up to ~80x through a
 * sine folder (it folds round and round: a screech), its mids pushed (~1-3 kHz, the scream), clipped hard; the sub
 * under ~110 Hz laid back under it, the folded part following the kick's level. In the PUNCH layer's first spare
 * byte (a kick saved before it: off) */
#define KICK_TERROR2(k) ((k)->l[KL_PUNCH].rsv[0])
/* LOAF BREAKER: their settings (ENV's KNOB), -50 .. +50 (int8; 0, a kick saved before them: as they always were),
 * in the layers' other spare bytes. TERROR: SUB (the split kept clean, ~48..250 Hz), FIZZ (its top, darker ..
 * brighter), SUSTAIN (the fold following the kick down .. a wall). TERROR 2: SUB, SCREAM (the mids pushed, ~150 Hz ..
 * 2.4 kHz), PUSH (how hard) */
#define KICK_T_SUB(k) ((k)->l[KL_SUB].rsv[1])
#define KICK_T_FIZZ(k) ((k)->l[KL_SUB].rsv[2])
#define KICK_T_SUS(k) ((k)->l[KL_GRIT].rsv[1])
#define KICK_T2_SUB(k) ((k)->l[KL_PUNCH].rsv[1])
#define KICK_T2_SCREAM(k) ((k)->l[KL_PUNCH].rsv[2])
#define KICK_T2_PUSH(k) ((k)->l[KL_CLICK].rsv[1])
/* LOAF BREAKER (TEST): TERROR's more: DRIVE (-50 .. +50, int8: the fold's gain apart from AMOUNT's mix), TYPE (0 FOLD,
 * 1 CLIP: squared off, 2 CRUSH: folded then stepped, 3 RECT: rectified, an octave up and hollow, 4 TUBE: uneven,
 * warm and fat), SCREECH (0 off, 1..100: a resonant band after it, ~500 Hz ..
 * 5 kHz: the whistle), TAIL (-50 .. +50: the distortion dying with the kick faster .. hanging on) */
#define KICK_T_DRIVE(k) ((k)->l[KL_GRIT].rsv[0])
#define KICK_T_TYPE(k) ((k)->l[KL_GRIT].rsv[2])
#define KICK_T_TYPES 9u                  /* (LOAF BREAKER: FOLD CLIP CRUSH RECT TUBE, 0.255 HALF SINE WRAP FUZZ) */
#define KICK_T_SCREECH(k) ((k)->l[KL_CLICK].rsv[0])
#define KICK_T_TAIL(k) ((k)->l[KL_CLICK].rsv[2])

typedef struct {
    kick_layer_t l[KICK_LAYERS];
    float intensity;                     /* 0..1: the sum's drive into the clipper (0 clean) */
    float volume;                        /* 0..1 */
} kick_t;                                /* 136 bytes (its steps are the pattern's: the app's) */

#define KICK_PRESETS 12u                /* (0.9.39: the table's; K1's round KICK_PRESET_ORD) */
#define KICK_PRESETS_ON 11u
#define KICK_PRESET_DISTORTO 5u          /* (0.9.39, FLEXOR: out of the round, kept for the kicks saved from it) */
#define KICK_PRESET_ROTTERDAM 3u
#define KICK_PRESET_TERROR 6u            /* (LOAF BREAKER, 0.9.32, FLEXOR: TERROR, his kick made a preset: ROTTERDAM, GRIT
                                          * 0, DISTO 30 FOLD, DRIVE 69, SUB 1279 ms, SUB FX DRIVE 50; with the app's part,
                                          * ui/kick.c kpre_extra: SYNTH DROP +20, TIME 167 ms, SHAPE -50, TAIL + DRIVE 100,
                                          * EQ LOW +6.2 dB) */
#define KICK_PRESET_SPINE 7u            /* (0.9.32, FLEXOR: SPINE, TERROR's variant: DRIVE 50, D+ TYPE RECT, SUB 766 ms) */
#define KICK_PRESETS_MEM 6u              /* (a kick memory whose PRESET was never stored (kick_lab_t.pre 0): a save from
                                          * before TERROR, its memories begun as the first six, round; since, every memory
                                          * begins as the eight in order, its PRESET stored: kmem_extra) */
extern const char *const KICK_PRESET_NAME[KICK_PRESETS];
/* PRESET's round (K1, OUT K4) and the kick memories' first eleven, by table index: 909, 909 DRIVE, TECHNO, EARLY HC,
 * ROTTERDAM, INDUSTRIAL, TERROR, SPINE, GABBER, MILLENNIUM, DOOMCORE (0.9.39, FLEXOR) */
extern const uint8_t KICK_PRESET_ORD[KICK_PRESETS_ON];
void kick_preset(kick_t *k, uint32_t i);   /* the sound of a built-in kick (the volume kept) */
void kick_defaults(kick_t *k);           /* ROTTERDAM, volume 0.8 */
float kick_pitch_hz(uint32_t layer, float pitch);   /* a layer's pitch knob (0..1) in Hz, for the screen */
float kick_decay_ms(uint32_t layer, float decay);   /* its decay knob in ms (to -40 dB) */
/* the effects' settings as the screen shows them: FILTER's cutoff and RING's frequency in Hz, CRUNCH's bits */
float kick_fx_hz(uint32_t fx, float a);
uint32_t kick_fx_bits(float a);

/* LOAF BREAKER: the KICK LAB, each kick's own (all 0: as it always sounded) */
typedef struct {
    uint8_t mode;                        /* TAIL MODE: 0 CLASSIC (as it always was), 1 CLEAN: the distortion before the
                                          * tail's fall (its timbre kept as it fades, the loudness as the clip made it),
                                          * PUNCH and GRIT on the SUB's octave, GRIT's FM harmonic, the RUMBLE's loop a
                                          * whole number of the note's periods; 2 SPLIT (0.9.71, FLEXOR): the body as
                                          * CLASSIC, then the tail a clean sine on the SUB's note (from `amt`); 3 DIRTY:
                                          * the drive low on the hit, rising along the tail (over `amt`) */
    uint8_t note;                        /* NOTE: 0 FREE (the SUB's PITCH), 1..24 the SUB on A#0 .. A2 (MIDI 22 + n) */
    uint8_t curve;                       /* the pitch drop's shape: 0 EXP (as always), 1 LINEAR, 2 SNAP (up, then down
                                          * fast); the last two land on the note at half the drop's TIME, and stay */
    uint8_t end;                         /* END: 0 off, 1..49: the kick cut at 20 + 20 n ms (40 .. 1000 ms; 5 ms fade);
                                          * 50..KICK_END_MAX: 1000 + 50 (n - 49) ms, to 3 s (0.9.70) */
    uint8_t filt;                        /* TAIL FILTER: 0 off, 1..100: the kick low-passed, from open down to ~11 kHz ..
                                          * 190 Hz as it goes (two poles) */
    uint8_t ftime;                       /* how fast it closes, 0..100: 20 .. 600 ms */
    uint8_t drive;                       /* TAIL DRIVE 0..100: after the attack, the kick pushed up to 9x harder into
                                          * the clip */
    uint8_t src;                         /* STACK: 0 off, 1..10: the attack from KICK n, this kick the tail */
    uint8_t cross;                       /* where the attack hands over, 0..100: 10 .. 300 ms */
    uint8_t fade;                        /* the hand-over's length, 0..100: 2 .. 150 ms */
    uint8_t pre;                         /* (the app's, not the engine's: the preset this kick came from, 1 + OUT's
                                          * K4 PRESET's place; 0: the kick memory's own built-in, 0.9.2) */
    uint8_t amt;                         /* (0.9.71, the byte left free before) TAIL MODE's own setting, 0..100: SPLIT
                                          * where the tail turns clean (KLM_SPLIT), DIRTY how long the dirt takes to
                                          * rise (KLM_RISE), CHOP where the tail is chopped (KLM_CHOP); CLASSIC,
                                          * CLEAN: none */
} kick_lab_t;                            /* 12 bytes */
enum { KTM_CLASSIC, KTM_CLEAN, KTM_SPLIT, KTM_DIRTY, KTM_CHOP, KTM_N };   /* (CHOP: 0.9.80) */
#define KICK_END_MAX 89u                 /* (0.9.70, FLEXOR: END to 3 s, "1000 ms ne suffit pas") */
#define KICK_CHOP_MS 35u                 /* (0.9.80) TAIL MODE CHOP: its fall (END's cut is ~10 ms) */
float kick_lab_ms(uint32_t what, uint32_t v);   /* KL_END, KL_CROSS, KL_FADE, KL_FTIME as ms; KL_FILT, KL_NOTE as Hz */
enum { KLM_END, KLM_CROSS, KLM_FADE, KLM_FTIME, KLM_FILT, KLM_NOTE, KLM_SPLIT, KLM_RISE, KLM_CHOP };
void kick_set_lab(const kick_lab_t *l);  /* main loop: the kick playing's */
#if LB_KM2
/* (22 Dec 2026, MOTEUR 2, FLEXOR: "le punch de la 909 ... on peut avoir différents modes de punch ... pouvoir changer
 * comment fonctionne le sub, comment est-ce que c'est généré à la base") MODE: how a layer is made at its source. All 0:
 * as it always was, bit for bit; a mode's settings are its own, so 909 again is the kick as it was.
 * SUB: the tail's wave (from its third wave on: the hit is PUNCH's). SAW leans (its waves long and short: fat), DEEP
 * another wave one time in two (a second SUB an octave under), REESE two SUBs a little apart, turning against each other
 * (these three: src_make), GROWL each wave torn at its start, MOTOR one wave in
 * two or more torn, GRAVEL each wave torn another way. COLOUR (TONE's knob) how far.
 * PUNCH: how the note falls on the hit (909: a sine of its own, as ever, lost in a heavy drive). DEPTH (0: the 909's way,
 * 100: the mode's alone), HEIGHT, TIME, and one of its own: 808 a long slow bend (own HANG: the note held up first),
 * WOOD a short low tone, then let go (FALL: how softly), WHIP from very high at once, nearly a click (BODY: the SUB's own
 * fall kept under it), STAIRS down by equal steps (FLOORS: 2..5), RIP torn by chance (GRAIN), DOUBLE down twice, a flam
 * (BODY too). Good at 100 50 50 50, every one.
 * HIT (CLICK's place): a short sound laid over the dirt, not into it */
/* (24 Dec 2026, FLEXOR: "trouver vraiment les meilleurs types de subs possibles et qu'on fasse évoluer ça") five more, after
 * the dirt too. In the tempo, from the hit: PITCHDN the note falls again at each step, a lump of dirt with it; PITCHUP it climbs
 * over each step, the dirt opening; MOTORUP strokes that close in on the next kick (tp_seg). CRACKLE a loose part the SUB
 * throws, knocking; GRIND two dirts by turns, half a step each, in the tempo (kv_wave) */
enum { KSM_909, KSM_SAW, KSM_DEEP, KSM_REESE, KSM_GROWL, KSM_MOTOR, KSM_GRAVEL, KSM_PITCHDN, KSM_PITCHUP, KSM_MOTORUP, KSM_CRACKLE,
       KSM_GRIND, KSM_N };
enum { KPM_909, KPM_808, KPM_WOOD, KPM_WHIP, KPM_STAIRS, KPM_RIP, KPM_DOUBLE, KPM_N };
enum { KHM_CLICK, KHM_KNOCK, KHM_CRACK, KHM_BKICK, KHM_BSNARE, KHM_N };
typedef struct {
    uint8_t sub, punch, hit;             /* KSM_*, KPM_*, KHM_* */
    uint8_t col;                         /* the SUB mode's COLOUR, 0..100 */
    uint8_t p[4];                        /* the PUNCH mode's DEPTH, HEIGHT, TIME, own, 0..100 */
    uint8_t h[4];                        /* the HIT mode's LEVEL, PITCH, LENGTH, own, 0..100 */
    uint8_t sc[3];                       /* SCREAM's HIT, FADE, TAME, 0..100 (all 0: SCREAM as ever) */
    uint8_t last;                        /* GLUE's LAST, 0..100 (0 off) */
    uint8_t roll;                        /* ROLL SUB, 0..100 (0 off) */
    uint8_t air;                         /* AIR, 0..100 (0 off): the tail's end before the next kick */
    int8_t dark;                         /* DARK / RAW, -100..100 (0 the kick as it is) */
    uint8_t fix;                         /* KICK_FIX_*: a bit a repaired knob this kick uses (0 as ever) */
#if LB_KM3
#define KICK_TMP_N 6u
    /* (27 Dec 2026, the second round; the four bytes left free, 0 in every save: each at 0 is nothing, bit for bit) */
    uint8_t evo;                         /* LAST's EVOLVE, an int8_t: 1..100 it comes along the kick, -1..-100 it leaves (kick.c la_out_of) */
    uint8_t lch;                         /* LAST's TYPE, KLC_* */
    uint8_t tmp;                         /* REESE, GRAVEL on the tempo: 1 .. KICK_TMP_N, COLOUR's places left of its 0 % (0 and any other: none) */
    uint8_t mov;                         /* MOVE, what the dirt does up to the next kick: KICK_MV + KMV_* (kick.c mv_over; LB_KM4);
                                          * -100..100 was the second round's SWELL and KNOCKS: kept, not heard */
#define KICK_MV 100u
#else
    uint8_t rsv[4];
#endif
} kick_src_t;                            /* 24 bytes; all 0: the kick as it sounded, bit for bit */
_Static_assert(sizeof(kick_src_t) == 24u, "the kicks' MOTEUR 2 settings in the save, 24 bytes each (app.c dx_t)");
void kick_set_src(const kick_src_t *s);  /* main loop: the kick playing's */
/* a PUNCH mode's knob k at v, for the screen: 1 HEIGHT in Hz (the 808's: times the note, over it), 2 TIME in ms, 3 its own
 * (HANG, FALL, GRAIN in ms, STAIRS' FLOORS, BODY 0..100) */
float kick_punch_unit(uint32_t m, uint32_t k, uint32_t v);
uint32_t kick_motor_rate(uint32_t col);  /* MOTOR's COLOUR: 0 1/32, 1/16T, 1/16, 1/8T, 1/8, 5 STALL */
float kick_knocks(uint32_t col);         /* (24 Dec 2026) CRACKLE's COLOUR: its knocks a second */
/* MOTEUR 2: hit */
#include "brk.h"
enum { KMV_SLAM = 1, KMV_STROKES = 3, KMV_SWELL = 5, KMV_332, KMV_N };   /* (SLAM 1/2, 3/4; STROKES 3, 4) */
#if LB_KM3
enum { KLC_ROUND, KLC_PULSE, KLC_TORN, KLC_RIPS, KLC_N };   /* LAST's characters (lch); .. those that are there */
#define KLC_HAS(c) ((c) < KLC_N && !((!LB_K4_TORN << KLC_TORN | !LB_K4_RIPS << KLC_RIPS) >> (c) & 1))
#define KICK_LAST_ST (LB_K4_TEAR ? 13u : 9u)                  /* (what kick_last_on keeps: floats) */
#else
#define KICK_LAST_ST 3u
#endif
/* HIT's samples, one place for the four modes: KNOCK's and CRACK's worked out, BKICK's and BSNARE's the first
 * milliseconds of the loudest kick or snare (one alone, if there is) of b, the break playing, by its Slice Map (no roles: CRACK's). Main loop, each
 * frame (b 0: not now, its samples being written): made again when the kick playing asks for another mode, or again
 * (another break), never under a hit that sounds; 1: made */
int kick_hit_load(const brk_break_t *b, int again);
/* MOTEUR 2: dirt. fix's bits: D+ TAIL under 0 (the highs of DISTO and SCREAM leave the tail, as FADE), CLEAN SUB (it adds
 * lows, never takes them), SUB SPLIT's SUB LEVEL (-50 none, 0 as it was, +50 +12 dB), SCREAM over 12 with HIT, FADE and
 * TAME at 0 (its spread-out travel all the same), HARMONICS (any bit: the offset they leave falls at the kick's end, no
 * step), TAIL MODE SPLIT (24 Dec 2026: the clean sine where the dirt has turned the SUB to, so no hole while they cross,
 * with the SUB mode's own wave; the mode's growl after it) */
enum { KICK_FIX_TAIL = 1, KICK_FIX_CSUB = 2, KICK_FIX_SUBLVL = 4, KICK_FIX_SCREAM = 8, KICK_FIX_HARM = 16,
       KICK_FIX_SPLIT = 32 };
void kick_last(float *x, uint32_t n, float eq, const uint16_t *at, uint32_t nat);
void kick_last_on(float *x, uint32_t n, float *st, float vol, const uint16_t *at, uint32_t nat);
#endif
/* LOAF BREAKER (0.9.45, FLEXOR's Kick Lab 2: chosen by ear, HARD 909's dry attack and ROLL's chopped tail): TOK, a short
 * pitched attack in front of the layers, into the clip with them (the dirt takes it too); the TAIL GATE, the kick
 * chopped in time from its second 16th on. Each kick its own (the app keeps them apart from kick_lab_t); all 0: as the
 * kick always sounded */
typedef struct {
    uint8_t tok;                         /* TOK: 0 off, 1..100 its level */
    uint8_t tok_type;                    /* 0 SQUARE (the hard tok), 1 NOISE (a burst in a band), 2 SINE (rounder) */
    uint8_t tok_pitch;                   /* 0..100: where it starts, 400 .. 4000 Hz (it falls to a third in ~4 ms); NOISE
                                          * its band */
    uint8_t tok_len;                     /* 0..100: 2 .. 30 ms */
    uint8_t gate;                        /* TAIL GATE: 0 off, 1 1/8, 2 1/12, 3 1/16, 4 1/24, 5 1/32 */
    uint8_t gate_len;                    /* the part of each chop that sounds, 0..100: 10 .. 90 % */
    uint8_t gate_fade;                   /* 0: chopped at once; 1..100: the chop coming in over 20 .. 1000 ms */
    uint8_t rsv;
} kick_x2_t;
#define KICK_TOK_TYPES 3u
#define KICK_GATES 6u
void kick_set_x2(const kick_x2_t *x);    /* main loop: the kick playing's */
/* LOAF BREAKER (0.9.82, FLEXOR: "l'eq avant la disto (fonction très importante pour la variété des kicks) et le sub
 * séparé", heard on his Kick Lab 3): the PRE EQ, three bells on the layers' sum before INTENSITY and the DISTOs (what
 * they bite into), and the SUB SPLIT, the kick's lows (below X FREQ) taken out before the drive and the DISTOs and put
 * back after them, clean or driven on their own, with their own fall. Each kick its own (kx2.px); all 0: as the kick
 * always sounded, bit for bit */
typedef struct {
    int8_t eq_g[3];                      /* LOW, MID, HIGH: -18 .. +18 dB (0: the band off) */
    int8_t eq_f[3];                      /* their frequency, semitones from 80, 600, 3000 Hz (LOW -24..24, MID -24..30,
                                          * HIGH -18..18) */
    int8_t eq_q;                         /* MID Q: 2^(q / 4), -8 .. 12 (0.25 .. 8; 0: 1) */
    uint8_t xo;                          /* X FREQ: 0 OFF, 1..KICK_XO_N 40 .. 300 Hz by 5 */
    int8_t sg;                           /* SUB LEVEL: 100 + 2 sg %, -50 .. 50 */
    uint8_t sdrv;                        /* SUB DIRT: 0 clean .. 100 */
    uint8_t sdec;                        /* SUB DECAY: 0 OPEN (as the kick), 1..100 30 .. 2000 ms */
    uint8_t xoff;                        /* (0.9.86, the XSB key: 1 the SUB SPLIT switched off, X FREQ kept; the app's
                                          * alone: kick_set_px is handed xo 0 then; 0.9.93, the PEQ key: 2 the PRE EQ
                                          * switched off, its bands kept: handed eq_g 0) */
    int8_t eq_qe[2];                     /* (0.9.87, FLEXOR: "PRL PRM PRH ... DB, FREQ, et Q ... faire des pics comme je
                                          * veux") LOW's and HIGH's Q: 0.8 x 2^(q / 4), -8 .. 12 (0: 0.8, as always; the
                                          * old rsv[0..1], 0 in every save) */
    uint8_t xoff2;                       /* (4 Dec 2026, the app's alone: the DEN key 1 DRIVE ENV off, PNC 2, GRT 4, CLK 8
                                          * the layers muted, their settings kept; the old rsv[0], 0 in every save) */
    uint8_t rsv[1];
} kick_px_t;
#define KICK_XO_N 53u
#define KICK_PX_DB (LB_KEQ_GAIN ? 30 : 18)
#define KICK_ME_DB 24
#if LB_KEQ
/* (27 Dec 2026, FLEXOR: "améliorer les EQ de l'onglet eq du kick pour me permettre d'aller plus loin en terme de sonorités") THE BANDS of
 * the PRE EQ and of the MID EQ, further: the PRE EQ's GAIN to +-30 dB (18 before; the MID EQ's stays 24: past it two bells of today do the
 * same, measured), and under the widest bell their Q's steps go on, from
 * KICK_EQ_SH down to KICK_EQ_QLO: the band is a SHELF, all that is under its FREQ up or down by its GAIN, its own Q 0.5 x 2^(n / 4), 0.5
 * up to 4 (a hump at its edge). An older firmware plays a GAIN past its end at that end, a SHELF as its widest bell, and keeps both */
#if LB_KEQ_SHELF
#define KICK_EQ_SH (-9)
#define KICK_EQ_QLO (-21)
#else
#define KICK_EQ_SH (-99)
#define KICK_EQ_QLO (-8)
#endif
float kick_eq_q(float q0, int32_t qs);   /* (a band's Q at its step qs, a bell's from q0; the shelf's: the screen too) */
float kick_eq_db(float gd, float q, int sh, float w);   /* (the screen: a band's gain, dB, at w times its FREQ; sh: a low shelf) */
#else
#define KICK_EQ_QLO (-8)
#endif
void kick_set_px(const kick_px_t *x);    /* main loop: the kick playing's */
/* LOAF BREAKER (2 Dec 2026, FLEXOR: "ok pour les distos ... n'y a il pas d'autres types de drive"; the D+ TYPEs of 0.9.108
 * changed nothing at his levels, D+ DRIVE at its bottom): WRECK, a stage of its own after the DISTOs (before the SUB
 * SPLIT's lows come back), its AMOUNT its own, heard whatever the drive: TYPE, AMOUNT, TONE (each type's colour), MIX.
 * type 0: off, the kick bit for bit as before */
typedef struct {
    uint8_t type, amt, tone, mix;        /* type KICK_WR_*; amt, tone, mix 0..100 */
} kick_wr_t;
enum { KICK_WR_OFF, KICK_WR_DECIM, KICK_WR_BITS, KICK_WR_SUBOCT, KICK_WR_RING, KICK_WR_STAGES, KICK_WR_BIAS,
       KICK_WR_TAPE, KICK_WR_DIODE, KICK_WR_GABBER, KICK_WR_TYPES };   /* (19 Dec 2026: GABBER, after GABBERKIX's idea: a
                                          * soft stage 12 dB hotter, an even buzz on it (TONE), into a hard clip) */
#if LB_KM2
/* MOTEUR 2: dirt. Two more: GABBER done again (a kick saved with KICK_WR_GABBER keeps its sound), DESK, a mixing desk pushed
 * too far, into its cabinet */
enum { KICK_WR_GAB2 = KICK_WR_TYPES, KICK_WR_DESK, KICK_WR_N };
#else
enum { KICK_WR_N = KICK_WR_TYPES };
#endif
/* (19 Dec 2026, FLEXOR: "mélanger un petit peu les bonnes idées des deux ... le moteur de kick ultime"; GABBERKIX's
 * ideas, our own code) MID EQ: four bells between the drive's clip and DISTO (the EQ between two distortions: what the
 * next one bites on), each GAIN -24 .. 24 dB, FREQ semitones from 100 / 300 / 1000 / 3000 Hz (20 Hz .. 16 kHz), Q 0.8 x
 * 2^(q / 4) (-8 .. 16: 0.2 .. 12.7); GLUE: the whole kick (its SUB SPLIT's lows back in) pushed into a clip, HARD or
 * SOFT, PUSH 0 .. 36 dB, OUT -24 .. 12 dB: its layers pressed into one kick. All 0: the kick bit for bit as before */
typedef struct {
    int8_t g[4], f[4], q[4];             /* MID EQ: each band's GAIN dB, FREQ semitones from its own, Q step */
    uint8_t push, clip;                  /* GLUE: PUSH dB 0..36, CLIP KICK_GL_* */
    int8_t out;                          /* GLUE: OUT dB -24..12 */
    uint8_t ty;                          /* (27 Dec 2026, LB_KEQ) what each band is, KICK_ME_*, two bits a band, band 1's the lowest; 0 (every
                                          * save of before): four bells. Without LB_KEQ kept and not read */
} kick_me_t;
/* CLIP: what comes out of the band is clipped, then goes to the next one: up to four stages of EQ and clip, its DB the drive. PHASE: the
 * band's own curve, its wave turned round: the same colour, the dirt after it bites elsewhere. Both at 0 DB too (a CLIP's then is what the
 * bands before it lifted). 3 is nobody's: a BELL, as one whose line is 0 in lb_custom.h */
enum { KICK_ME_BELL, KICK_ME_CLIP, KICK_ME_PHASE, KICK_ME_N };
#if LB_KEQ_TY
uint32_t kick_me_ty(const kick_me_t *m, uint32_t b);
#endif
enum { KICK_GL_OFF, KICK_GL_HARD, KICK_GL_SOFT, KICK_GL_N };
void kick_set_me(const kick_me_t *m);    /* main loop: the kick playing's */
#if !LB_KEQ
float kick_me_db(const kick_me_t *m, int band, float hz);   /* (the screen: the MID EQ at hz, its band b or all (-1), dB) */
#endif
void kick_set_wr(const kick_wr_t *w);    /* main loop: the kick playing's */
/* (9 Dec 2026, FLEXOR: "une wavetable de distorsion"; "dans la Wavetable ... tous les types de disto qu'il y a déjà
 * dans Disto Plus ... remplacer complètement cet endroit"; "plusieurs [tables] sélectionnables qui soient pertinentes")
 * DISTO's shaper is a wavetable: four tables (kick_wt.h: CLASSIC, FAT, FOLD, DIGITAL) of nine curves, POSITION ten
 * steps a curve, read between two; CLASSIC is D+'s nine TYPEs in their order. Untagged (an older kick, a built-in
 * PRESET): CLASSIC at D+ TYPE x 10, as it always sounded, no SCAN */
typedef struct {
    uint8_t pos;                         /* POSITION 0..KICK_WV_POS in the table: ten steps a curve */
    uint8_t tag;                         /* KICK_WV_TAG | the table (0..3); anything else: untagged */
    int8_t scan;                         /* SCAN -80..80: the position on the hit, back as the drop goes */
    uint8_t rsv;
} kick_wv_t;
#define KICK_WV_POS 80u
#define KICK_WV_TAG 0xD0u
#define KICK_WV_ON(w) (((w)->tag & 0xF0u) == KICK_WV_TAG && ((w)->tag & 15u) < 4u)
void kick_set_wv(const kick_wv_t *w);    /* main loop: the kick playing's */
void kick_set_hq(uint32_t on);           /* (20 Dec 2026, the CUSTOMs' alone: LB_HQ) main loop: the kick playing's HQ, DISTO and
                                          * SCREAM at twice the rate */
float kick_wt_at(uint32_t table, float pos, float h);   /* table's curves at a position (0..8) for a drive's input h:
                                          * the screen's */
/* LOAF BREAKER (2 Dec 2026, FLEXOR: "let's go pour les 4"; the PRE EQ "game changer": shaping what goes into and out of
 * the distortion): MB DRIVE, the kick split in three (at SPLIT and 5 x it),
 * each band driven on its own (0: clean); HARMONICS, the 2nd to the 5th harmonic of what goes into the drive (after the
 * PRE EQ, before the SUB SPLIT), each -100 .. 100 %; DRIVE ENV, the drive following time: ATTACK (dirtier on the hit,
 * cleaner after), TAIL (the other way), its DEPTH, TIME, and what it moves (ALL, the DRIVE, the DISTOs). All 0: the kick
 * bit for bit as before. (A POST EQ, three bells after it all, was in the first TEST only: the KICK EQ after the
 * distortion already, FLEXOR: "si ils eq tous les deux après la disto c'est la même chose non ?") */
typedef struct {
    uint8_t co_tag, co[2];               /* (10 Dec 2026) KICK › MORE › CPU: the stages switched off there (the app's, not
                                          * the engine's: kick_send hands it the kick without them), a bit each from
                                          * KICK_CO_DISTO (bit 0); untagged (co_tag not the app's CO_TAG): none */
    uint8_t old[6];                      /* (the first TEST's POST EQ: unread) */
    uint8_t mb[4];                       /* (MB DRIVE's LOW, MID, HIGH, SPLIT: out on 9 Dec 2026, FLEXOR; unread) */
    int8_t hm[4];                        /* HARMONICS: 2ND 3RD 4TH 5TH, -100 .. 100 */
    uint8_t de[4];                       /* DRIVE ENV: MODE (KICK_DE_*), DEPTH 0..100, TIME 0..100 (10 ms .. 1 s), TARGET
                                          * (0 ALL, 1 DRIVE, 2 DISTO) */
    int8_t keq_q[2];                     /* the KICK EQ's (brk_fx.c, after it all) LOW and HIGH shelves' Q, -8 .. 12: 0.71 x
                                          * 2^(q / 4) (0: 0.71, as ever); its MID's in the KICK EQ's own settings */
} kick_ps_t;
enum { KICK_DE_OFF, KICK_DE_ATTACK, KICK_DE_TAIL, KICK_DE_MODES };
void kick_set_ps(const kick_ps_t *s);    /* main loop: the kick playing's */
/* main loop: STACK's attack, its kick, SYNTH and LAB (its own STACK not heard); k 0: off */
void kick_set_stack(const kick_t *k, const int8_t *syn, const kick_lab_t *l);
void kick_set_solo(uint32_t s);          /* STACK's SOLO: 0 both, 1 the attack alone, 2 the tail alone */
/* (10 Dec 2026, FLEXOR: "une page pour avoir des données sur le pourcentage et sur ce qui pèse vraiment sur le CPU")
 * KICK › MORE › CPU: the kick as the engine has it now, each stage's cost a sample (0: off), in host instructions as
 * measured on 10 Dec 2026 (callgrind, the kick's voice with every stage on, each taken out in turn): their weights
 * against one another, not the FM-1's microseconds. KICK_CO_VOICE the voice itself (its four layers, the drive's
 * clip, the envelopes: always); KICK_CO_STACK STACK's second voice, its own stages in it. Returns the sum. Main loop */
enum { KICK_CO_VOICE, KICK_CO_DISTO, KICK_CO_SCREAM, KICK_CO_SCREECH, KICK_CO_PREEQ, KICK_CO_XSUB, KICK_CO_HARM,
       KICK_CO_WRECK, KICK_CO_DENV, KICK_CO_RUMBLE, KICK_CO_CSUB, KICK_CO_SPLIT, KICK_CO_LFX, KICK_CO_TFILT,
       KICK_CO_ASYM, KICK_CO_STACK, KICK_CO_N };
uint32_t kick_cost(uint16_t *w);
#if !LB_AG
/* (17 Dec 2026) KICK › MORE › LEVEL: the kick as the engine has it (its RUMBLE too; not STACK's attack voice), at
 * VOLUME 1, heard a slice at a time by the main loop (18 Dec 2026). kick_hear_make: the kick as it is now into the
 * caller's room (a kick_hc_t on its stack, made again for each slice: the same bytes while the kick and spb, the beat
 * in samples (the REVERSE BASS's, TAIL GATE's), stay); returns what it is made of, hashed (its volume left out); *rlen
 * its RUMBLE's line in samples | KICK_HEAR_RUM, 0 no RUMBLE. kick_hear_start(that *rlen): one hit begun, the voice in
 * the pictures' words (brk_pic_mem: none worked out meanwhile), at the line's start (its samples cleared by the
 * caller). kick_hear: n samples more of it, its RUMBLE's line in the caller's pieces (memory idle meanwhile; less in
 * all than the line: no RUMBLE heard). kick_hear_hit: the next hit (1: a RUMBLE, whose echoes the hits before feed).
 * kick_hear_room: brk_pic_mem past the voice, the caller's while it hears. Main loop */
#define KICK_HEAR_RUM 0x80000000u
#if LB_KM2
#define KICK_HC_BYTES 960u
#else
#define KICK_HC_BYTES 720u
#endif
typedef union {
    void *p;
    float f;
    uint32_t w[KICK_HC_BYTES / 4u];
} kick_hc_t;
#define KICK_LN_N 8u
typedef struct {
    int16_t *p[KICK_LN_N];               /* the line's pieces, in order */
    uint16_t n[KICK_LN_N];               /* their samples */
    uint32_t np;
} kick_line_t;
uint32_t kick_hear_make(kick_hc_t *hc, float spb, uint32_t *rlen);
void kick_hear_start(uint32_t rlen);
void kick_hear(kick_hc_t *hc, float *out, uint32_t n, const kick_line_t *ln);
int kick_hear_hit(void);
void *kick_hear_room(uint32_t *bytes);
#endif

void kick_init(void);
void kick_gone(void);                    /* (in the render, before kick_render: the next kick as the first of all) */
void kick_set(const kick_t *k);          /* main loop: read at the next render */
/* LOAF BREAKER: the kick's SYNTH settings (EDIT KICK's SYNTH and SYNTH +), -50 .. +50 each (0: as it always sounded):
 * KS_DROP the SUB's pitch drop (how far above it starts: x0.25 .. x4 of its octave and a half), KS_TIME how long the
 * drop takes (30 .. 480 ms), KS_SHAPE the SUB's wave (a clean sine .. squared off), KS_HOLD the SUB held at full before
 * it decays (to 250 ms; below 0: a faster decay), KS_RUMBLE a rumble under it (the kick low-passed into a feedback
 * delay: the hardcore rumble; 0 or below: none), KS_RTIME the rumble's length, KS_ASYM an uneven drive (even
 * harmonics, warmer and harder; 0 or below: none), KS_TUNE the whole kick, in semitones (-12 .. +12) */
enum { KS_DROP, KS_TIME, KS_SHAPE, KS_HOLD, KS_RUMBLE, KS_RTIME, KS_ASYM, KS_TUNE, KS_N };
void kick_set_synth(const int8_t *s);    /* main loop, KS_N of them */
/* LOAF BREAKER: a hit of k drawn as its wave (the screen's KICK menu): n columns over ms, each the column's sample
 * furthest from 0 (signed, -height .. +height) */
void kick_wave(const kick_t *k, int8_t *px, uint32_t n, uint32_t ms, uint32_t height);
void kick_rumble_buf(int16_t *buf, uint32_t len);   /* boot: the rumble's line, cleared by the caller */
#define KICK_RUM_LEN 4096u
extern int16_t kick_rum_line[KICK_RUM_LEN];   /* (23 Dec 2026: BRK_SPARE, the SRAM's top) */
void kick_hit(void);                     /* main loop (a MIDI note): a kick at the next render */
#if LB_AG
uint32_t kick_hits(void);                /* (23 Dec 2026) how many of those were asked so far */
#endif
/* LOAF BREAKER TEST: GLIDE, the kick's pitch sliding from the last hit's note to the next's over glide_ms (0: a jump);
 * the REVERSE BASS, the kick's sub at its note swelling up between two kicks (rawstyle): its level 0..1, where in the
 * beat it starts (0..1: 1/8 .. 5/8 of a beat), its curve (0 slow .. 1 sharp, at the end); it goes through the kick's
 * drive and TERROR. Main loop */
void kick_set_bass(float glide_ms, float rb_level, float rb_start, float rb_curve);
void kick_set_beat(float spb);           /* render, each block: samples a beat (the REVERSE BASS's beat) */
#if LB_KM2
void kick_beat(uint32_t at);             /* (MOTEUR 2: live) render: a beat falls on the next render's sample at */
#endif
/* LOAF BREAKER: CLEAN SUB, 0..1: a pure sine at the SUB's note (its drop, its envelope) laid after all the
 * distortion, the distorted kick's own lows (under ~90 Hz) taken out as much: round bass under the dirt. Main loop */
void kick_set_clean_sub(float amount);
/* render: n samples into out (overwritten); hits at the sample offsets at[0..nat-1] (rising) */
void kick_render(float *out, uint32_t n, const uint16_t *at, uint32_t nat);
/* LOAF BREAKER: the next render's speed, a sample each (0..1: the VINYL BREAK slowing the kick like a record), or 0
 * (as it is). Set from the render, before kick_render */
void kick_speed(const float *sp);
/* LOAF BREAKER (crossbreed): the next render's hits' pitches, a factor each (pm[k] for at[k]; 0: as set). Set from the
 * render, before kick_render */
void kick_pitches(const float *pm);
/* LOAF BREAKER: a hit of k in rekordbox's RGB (the screen's KICK menu, RGB view): n columns over ms, each its lows
 * (under ~200 Hz), mids and highs (over ~2.5 kHz) and its peak, 0..255 each (the CDJ view's bands and weights) */
void kick_rgb(const kick_t *k, uint8_t (*col)[4], uint32_t n, uint32_t ms);
/* the kick's shape, for the screen: n peaks (0..1) of the first ms milliseconds, rendered offline (main loop) */
void kick_shape(const kick_t *k, uint8_t *px, uint32_t n, uint32_t ms, uint32_t height);
/* LOAF BREAKER (0.9.83): the same pictures a slice at a time (the main loop's frames short): begun with the kick's
 * settings now, kick_rgb's columns into col, then so many ticks a call; 1 when done (or none begun). (The level and the
 * wave went with the WAVE view, 24 Dec 2026) */
void kick_pic_start(const kick_t *k, uint8_t (*col)[4], uint32_t n, uint32_t ms);
int kick_pic_step(uint32_t ticks);
#if LB_KM2
/* (22 Dec 2026, MOTEUR 2) CRACK: a kick that falls with a snare of the break takes that snare into its drive: the snare's
 * ring, held at one level, is distorted with the kick and becomes its tail. AMOUNT 0 (off) .. 100, TIME 0..100, 40 .. 400 ms
 * (the ring's fall). kick_crack, in the render just before kick_render: brk the break's block, out the block kick_render
 * will write (the snare waits in it, no buffer of its own), mask a bit a hit of at[] that cracks, heard 0 the break
 * silent; 1 while one still rings (called again, AMOUNT 0 or not) */
void kick_set_ck(uint32_t amt, uint32_t time);   /* main loop */
uint32_t kick_crack(const float *brk, float *out, uint32_t n, const uint16_t *at, uint32_t nat, uint32_t mask, uint32_t heard);
/* (22 Dec 2026, MOTEUR 2) and the SUB's note as it really falls, PUNCH's modes in it: n bytes, a column each, 30 Hz 0 ..
 * KICK_PIC_OCT octaves over it 255. After kick_pic_start */
#define KICK_PIC_OCT 7.0f
void kick_pic_note(uint8_t *hz);
#endif

#if LB_FX2
void kick_held(float cut, float bend);   /* (dsp/fx2_kick.h) */
void kick_choke(uint32_t at);
void kick_bend(float f);
uint32_t kick_rings(void);
#endif
