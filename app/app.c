/* SPDX-License-Identifier: MPL-2.0 */
/* CHOPPAH on fm1-base: the app's unity build (compiled into fm1-base's device/unity.c after the platform, so gfx.c's
 * cv_* drawing and the plat_* calls are in scope) and the glue between the contract (app.h) and the engine
 * (dsp/brk.c, dsp/brk_fx.c: their own -O2 units).
 *
 * M1 scope (PRD 13): the built-in break, 16 slices on the white keys, the 11 pads on the black keys, play / reset,
 * tempo and tap tempo, pitch on OCT-/OCT+, the generator, the four FX and the DJ filter, settings kept by SAVE.
 * Breaks: the bank built into the image (app/bank_data.h, which ./build.sh generates from breaks/breaks.txt), chosen
 * on ALGORITHM; a build with no bank falls back to one synthesised break. */
#include <stddef.h>
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
#include <stdlib.h>                  /* (getenv: LOAF_FRESH, the factory's contents in the simulator) */
#endif
#include "adpcm.h"
#include "brk_bank.h"
#include "brk_math.h"
#include "brk_synth.h"
#include "kick.h"
#define KICK_WT_NAMES_ONLY                /* (its names and counts: the curves are the engine's) */
#include "kick_wt.h"
#include "ovl.h"
#if LB_FX2
#include "keep.h"
#endif
#include "perc.h"
#if defined(__has_include)
#if __has_include("bank_data.h")
#include "bank_data.h"
#define CH_HAVE_BANK 1
#endif
#endif
#ifndef CH_HAVE_BANK
#define CH_HAVE_BANK 0
#endif
#if LB_BIG
/* LOAF BREAKER's VST (24 Nov 2026, FLEXOR: "casser tout ce qui limite techniquement la version fm1"): the bank is a file
 * the plugin loads (lb_bank_ptr: every break of breaks.txt, 44.1 kHz 16-bit PCM, tools/prep_breaks.py --all --pcm16),
 * up to BANK_NSLOTS of them; the built-in one when there is none. The FM-1 never has LB_BIG */
extern const uint8_t *lb_bank_ptr;
extern uint32_t lb_bank_len;
#define BANK_PTR (lb_bank_ptr ? lb_bank_ptr : CH_BANK)
#define BANK_LEN (lb_bank_ptr ? lb_bank_len : CH_BANK_SIZE)
#define BANK_NSLOTS 192u                 /* (128 until 15 Dec 2026) */
#define BANK_PCM16(s) (((s)->rsv & 1u) != 0u)   /* (a slot of 16-bit PCM, not IMA ADPCM) */
#else
#define BANK_PTR CH_BANK
#define BANK_LEN CH_BANK_SIZE
#define BANK_NSLOTS BANK_SLOTS
#define BANK_PCM16(s) 0
#endif
#if CH_HAVE_BANK && !defined(CH_BANK_ODDS_N)
#error "app/bank_data.h is an older one: ./build.sh bank makes it again"
#endif
#if CH_HAVE_BANK
#define CH_ODDS CH_BANK_ODDS             /* (26 Dec 2026: the nibbles' odds, for the bank's coded slots: adpcm_read) */
#else
#define CH_ODDS ((const uint8_t *)0)
#endif
#if CH_LOGO && LB_KICKER
#include "splash_kicker.h"          /* LOAF KICKER: its own splash, LOAF KICKER under the face (tools/make_edition_splash.py) */
#elif CH_LOGO && LB_BREAK
#include "splash_break.h"           /* LOAF BREAKER BREAK: its own, LOAF BREAKER and BREAK under the face */
#elif CH_LOGO
#include "splash_data.h"            /* LOAF BREAKER: the splash and the title (tools/make_egg.py) */
#endif
#include "face_data.h"              /* LOAF BREAKER (0.9.30): the face on VINYL BREAK's record (tools/make_face.py) */

/* ------------------------------------------------------------------ settings --- */
#define SET_MAGIC 0x37504843u            /* "CHP7" (the soundboard gone, the drums and patterns in): another magic
                                          * loads defaults */
/* From CHP7 on the settings only grow at the end: a shorter save (an older firmware's) loads into the front and the
 * fields after it keep their defaults (SET_SIZE_MIN: CHP7's size; an append keeps it). A change that isn't an append
 * needs a new magic (and loses the saves). */
typedef struct { perc_voice_t v[2]; float volume; } perc2_t;   /* LOAF BREAKER: the snare's and the hat's, as saves
                                          * have them (perc_t has every drum now) */
typedef struct {
    uint32_t magic;
    uint16_t tempo_x10;                  /* 400..3000 */
    int8_t pitch;                        /* semitones */
    uint8_t swing;                       /* 50..75 % */
    brk_gen_t gen;
    brk_fx_t fx;
    uint8_t brk;                         /* the break: 0 the synthesised one, 1.. the bank's slots */
    uint8_t clk_in;                      /* MIDI clock in: 0 off, 1 follow (the tempo, start / stop); 2 FOLLOW X2, 3
                                          * FOLLOW /2 (3 Dec 2026, issue #7: clk_mul; an older firmware follows them as 1) */
    uint8_t clk_out;                     /* MIDI clock out: 0 off, 1 on (24 a beat while playing, start / stop) */
    uint8_t ble_off;                     /* Bluetooth MIDI: 0 on (the default), 1 off */
    uint8_t midi_to;                     /* where MIDI goes: 0 USB and Bluetooth, 1 USB, 2 Bluetooth */
    uint8_t pitch_keep;                  /* pitch: 1 KEEP LENGTH (granular; the default), 2 SPEED (repitch) */
    uint8_t grain_ms;                    /* its grains, 10..80 ms */
    uint8_t gate;                        /* how much of each slice sounds, 5..100 % (100: off) */
    uint8_t snap;                        /* where a key lands while playing: SNAP_SL index + 1 */
    uint8_t brk_level;                   /* the MIXER's BREAK fader, 0..100 % */
    uint8_t drums_chain;                 /* the drums (kick, snare, hat): 1 through the FX chain, 0 around it */
    uint8_t pattern;                     /* the pattern playing, 0..NPAT-1 (patterns: their own store object) */
    uint8_t bta_on;                      /* Bluetooth audio out (GLOBAL, third part): on at power-on, the last device
                                          * connected again */
    uint8_t bta_codec;                   /* its SBC coding: 0 joint stereo (fm1-base's), 1 plain stereo */
    uint8_t click_gone;                  /* (the metronome's click, gone with TAP TEMPO: its byte kept; 0.9.67: the
                                          * drums' filter's kind, 0x60 | BRK_DFT_*, untagged CLASSIC: `dft_kind`) */
    uint8_t rsv;                         /* (0.9.64: KICK SWITCH, 0x50 | KS_*; untagged SMART: `ksw_mode`) */
    brk_padset_t pads;                   /* the pads' own settings (K1-K4 while a pad is held) */
    brk_keyset_t keys[BRK_KEYS];         /* each white key's loop: length, pitch, start, mode (K1-K4 while held) */
    brk_slicefx_t slx[BRK_KEYS];         /* each slice's own effect and level (a key held, FX: its other layer) */
    kick_t kick;                         /* the kick (PRD K-*): its sound and level */
    perc2_t perc;                        /* the snare and the hat (PRD K-10): their sounds and level (LOAF BREAKER:
                                          * the others in pmore) */
    uint8_t rsv2[8];                     /* (v0.52's fills, gone; their bytes kept: older saves still load) */
    /* (appended 3 Nov 2026: the overlay effects, ARP's page, PRD B-52) */
    uint8_t ovl_amt[16];                 /* each white key's effect's amount, 0..100 (OV_*) */
    uint8_t ovl_rate;                    /* CHOP's rate (GATE, WAH, PAN follow it): 0 1/4 .. 3 1/32 */
    uint8_t ovl_sweep;                   /* DIVE's and RISE's sweep: 0 1/4 bar .. 3 2 bars; bits 4-6 RISE's RETURN (0.9.95) */
    uint8_t ovl_latch;                   /* 1: a white key switches its effect on and off (0: on while held) */
    uint8_t ovl_rsv;
    /* (appended 4 Nov 2026: MB COMP's detail per FX slot, PRD A-49a; it moves with its slot) */
    brk_mbc_t mbc[BRK_FX_SLOTS];
    /* (appended 4 Nov 2026: every slot's extras, its MORE and MOD pages, PRD A-49b; they move with their slot) */
    brk_fxx_t fxx[BRK_FX_SLOTS];
    /* (appended: GLOUPI BREAKS' skin, GLOBAL's MORE page; 0 RED, an older save's too) */
    uint8_t skin;
    int8_t kick_dj;                      /* GLOUPI BREAKS: HOME's KICK FLT (SEQ's K2 too), LOAF BREAKER: 0 off .. 100
                                          * high-pass (an older save's low-pass, below 0: off) */
    uint8_t half_mt_off;                 /* GLOUPI BREAKS: HALF SPEED's K2, bit 0 MASTER TEMPO off (0, older saves: on);
                                          * LOAF BREAKER: bit 1 its K3 LATCH (a press on, a press off); bit 2 KIL's
                                          * LATCH (KIL held, K1); bit 3 X2's LATCH OFF (0.9.48: clear, as in older
                                          * saves, its LATCH on) */
    uint8_t ovl_pad;                     /* GLOUPI BREAKS: the ARP black key, bits 0-3 its OVERLAY effect (OV_*),
                                          * bit 4 its LATCH (gone), bit 5 OFF (K3: the effects browsed silent),
                                          * bits 6-7 THRU (K2): 0 BOTH, 1 BREAK (the kick around the chain and
                                          * the overlays), 2 KICK (the overlays on the kick alone) */
    /* (appended: LOAF BREAKER's MORE page; 0, older saves: off) */
    uint8_t auto_save;                   /* K2 AUTO SAVE: 1, a minute after a change, saved once stopped */
    uint8_t vinyl;                       /* the VINYL BREAK key's THRU (K3): 0 BOTH (older saves too), 1 BREAK, 2 KICK
                                          * (the kick, the snare and the hat) */
    uint8_t kslot;                       /* the kick memory playing, 0..19 (KICK 1..20, 0.9.2): set.kick is it */
    uint8_t duck;                        /* LOAF BREAKER (crossbreed): DUCK, the break down under each kick, 0 off .. 100
                                          * (SEL + K1) */
    /* (appended: LOAF BREAKER's kick memories; an older save's: the built-in kicks, its own kick KICK 1; one of six
     * kept them, KICK 7..10 begin anew) */
#define KICK_MEMS 20u                    /* KICK 1..20 (0.9.2, FLEXOR: ten more): 1..10 in the settings, the steps and
                                          * the KICK LAB's objects as before, 11..20 in their own (km2, OBJ_KMEM2); reach
                                          * them through kmem_at, ksmem_at, kx_at, kxh_at, klmem_at */
#define KMEM_A 10u                       /* (the first ten's arrays: their saves' layout kept) */
#define KX_N 9u                          /* (each kick memory's own knobs: steps.kx) */
    kick_t kmem[KMEM_A];                 /* KICK 1..10, each as left (PRESETS on KICK, SELECT on SEQ: nothing lost) */
    /* (appended: LOAF BREAKER's drums; an older save's: their first presets) */
    perc_voice_t pmore[1];               /* the CLAP's sound (PV_CLAP; the STAB's: pstab) */
    /* (appended: LOAF BREAKER's snare, hat and clap memories, as the kick's; an older save's: their presets, its own
     * sound each one's first) */
#define PERC_MEMS 10u
    uint8_t pslot[3];                    /* the memory playing, PV_SNARE..PV_CLAP 0..9 (SNARE 1..10...): perc_voice() is
                                          * it (the stab's: sslot) */
    uint8_t drop_brk;                    /* LOAF BREAKER (crossbreed): the break a drop brings in, 1.. (0: the same one;
                                          * MORE's K4; DBRK_NEXT, 0.9.71: the next one) */
    perc_voice_t pmem[3][PERC_MEMS];     /* each as left (PRESETS on EDIT; the stab's: smem) */
    /* (appended: LOAF BREAKER's LIMIT; an older save's: off) */
    uint8_t comp;                        /* SEL + K3: COMP, the whole mix compressed, 0 off .. 100 (its threshold 0 ..
                                          * -36 dB; was LIMIT's drive) */
    uint8_t rsv6[3];
    /* (appended: LOAF BREAKER's KICK EQ; an older save's: flat) */
    float keq[8];                        /* HOME's third part: LOW, MID, HIGH, FREQ, LO FREQ, MID Q, HI FREQ, LEVEL */
    /* (appended: LOAF BREAKER's RAVE STAB; an older save's: its first preset) */
    union {                              /* (LOAF BREAKER, 11 Nov 2026: the STAB's sound, unused since 0.209, holds the
                                          * black keys' layout: bk[0] BK_TAG, bk[1] the preset BKP_*, bk[2..12] the
                                          * CUSTOM layout, a function BKF_* each key; an older save's: CHOPPAH) */
        perc_voice_t pstab_was;
        uint8_t bk[24];
    } bkeys;
    uint8_t leds[4];                     /* (the STAB's sslot, its memory 0..9, and 3 spare bytes until 0.9.56) LOAF
                                          * BREAKER (0.9.57, FLEXOR): SYSTEM › LIGHTS: [0] LED_TAG | GLOW (0 off .. 7),
                                          * [1] PULSE (LP_*), [2] PULSE ON (LO_*), [3] STYLE (LS_*); untagged (an older
                                          * save): the defaults, the lights as they were (led_cfg) */
    perc_voice_t smem[PERC_MEMS];        /* its memories */
    /* (appended: LOAF BREAKER's DROP and TRACK, ENV's parts; an older save's: a 4-bar build into the next pattern) */
    uint8_t drop_bars;                   /* the build: DROP_BARS's index (0: none, the drop at the bar's end) */
    uint8_t drop_after;                  /* the pattern the drop brings in: 0 the next one, 1.. that one, DROP_SAME (0.9.55) the one playing */
    uint8_t drop_crash;                  /* the drop's crash, 0 off .. 100 */
    uint8_t trk;                         /* the track TRACKS edits and PLAY plays, 0..NTRACKS-1 */
    /* (appended: LOAF BREAKER's KICK FX, HOME's fourth part; an older save's: both empty) */
    brk_fxslot_t kfx[BRK_KFX_SLOTS];     /* the kick's own effects (FX's library but REVERB and DELAY) */
    brk_fxx_t kfxx[BRK_KFX_SLOTS];       /* their extras (MORE, MOD) */
    brk_mbc_t kmbc[BRK_KFX_SLOTS];       /* an MB COMP's detail */
    /* (appended: LOAF BREAKER's KNOB part of ENV, the SEL + knob functions' settings; an older save's: as they were) */
    uint8_t duck_att, duck_rel;          /* DUCK: its attack 0.1 .. 30 ms, its release 20 .. 800 ms (0..100) */
    uint8_t duck_what;                   /* 0 the break, 1 the break and the drums (not the kick); 2 the drums alone
                                          * (0.9.64, FLEXOR: PERC; the knob's order BREAK, PERC, BOTH: `duck_pos`) */
    uint8_t comp_ratio;                  /* COMP: COMP_RATIO's index */
    uint8_t comp_att, comp_rel;          /* its attack 0.1 .. 30 ms, its release 20 .. 800 ms (0..100) */
    uint8_t max_out;                     /* LOAF BREAKER: GLOBAL MORE's MAX OUT, the output's most at MASTER full: 0
                                          * the default (-3 dB), else 1 + its dB under full scale (0..12) */
    uint8_t selk_asg;                    /* SEL + K2's function (bits 0-3), SEL + K4's (4-7): 0 their own (TERROR 2,
                                          * TERROR), else ENV KNOB's choice (selk.c's SK_CODE) */
    /* (appended: LOAF BREAKER's SEL + K1 and K3 assignable too; an older save's: DUCK, COMP) */
    uint8_t selk_asg2;                   /* SEL + K1's (bits 0-3), SEL + K3's (4-7), as selk_asg */
    /* (appended: LOAF BREAKER's BUILD part of ENV, drops unlike each other; an older save's: as they were) */
    uint8_t drop_style;                  /* the build: DS_* (0 the snare roll) */
    uint8_t drop_sweep;                  /* its filter: 0 HIGH-PASS, 1 LOW-PASS, 2 none, 3 either, by chance */
    uint8_t drop_riser;                  /* its rising noise, 0 none .. 100 (50: as it always was) */
    uint8_t drop_gap;                    /* silence before the drop: DROP_GAP's index (0 none) */
    /* (appended: LOAF BREAKER's kick SYNTH, EDIT KICK's SYNTH and SYNTH +; an older save's: as it always sounded) */
    int8_t ksyn[KS_N];                   /* the kick playing's (kick.h KS_*: -50 .. +50, TUNE -12 .. +12) */
    int8_t ksmem[KMEM_A][KS_N];          /* each kick memory's, as set.kmem */
    uint8_t kbass[4];                    /* LOAF BREAKER TEST: the kick's BASS part: GLIDE, REV BASS, its START, its
                                          * CURVE (0..100 each) */
    uint8_t drop_accel;                  /* (TEST) BUILD's tempo rise to the drop: 0 .. 30 %; since 29 Nov 2026 (TEMPO RISE
                                          * gone) DROP's K3 AFTER DROP KICK, AKICK_TAG | 0 SAME .. 20 KICK 20 (track.c
                                          * drop_akick; an older byte, untagged: SAME) */
    uint8_t crt;                         /* GLO MORE K3 EFFECTS: the screen's effect, SFX_* (0 off, 1 CRT: an older
                                          * save's ON) */
    uint8_t scrfx;                       /* (appended: GLO MORE K1, the effect's AMOUNT, 0..100; an older save: 50) */
    uint8_t wzoom;                       /* (appended: GLO MORE PRESETS, WAVE ZOOM: CDJ_Z's index, 3 one bar) */
    uint8_t sfx_kick, sfx_drop, sfx_len; /* (appended: GLO FX SET K2-K4, the screen effects on a kick, at the drop, how
                                          * long; 0..100, 50 as it was) */
    uint8_t sfx_on;                      /* (appended: GLO EFFECTS, the screen effects on, several at once: bit e - 1 for
                                          * SFX_* e; none to start. crt, the one MORE picked before, is left) */
    uint8_t csub;                        /* (appended: the kick's CLEAN SUB, 0..100; an older save: 0, off) */
    uint8_t kmorph, kmorph_to;           /* (appended: KICK MORPH, 0..100 towards kick memory kmorph_to (0..9); 0: off) */
    uint8_t novice;                      /* (appended, LOAF BREAKER TEST: GLO MORE K1 MODE: 1 BEGINNER, the KICK menu's
                                          * advanced parts passed over (kept as they are); 0 EXPERT. A new FM-1 or RESET
                                          * ALL: BEGINNER; an older save: EXPERT, as it was) */
    uint8_t drop_kick;                   /* (appended) ENV DROP's PRESETS: the kick a SEL + ENV drop's build plays, 0 the
                                          * one playing, n KICK n (a track's DROP item: its own, TRACKS K1); back at the drop */
    uint8_t selk_hi;                     /* (appended) each SEL + knob's function code's fifth bit (bit 0 K1 .. bit 3 K4:
                                          * selk_asg2, selk_asg hold the four below; codes past 15); bit 4 the kick's
                                          * TERROR off (TER); bit 5 its DRIVE off (DRV, 0.9.43) */
    uint8_t pgrp;                        /* (appended) LOAF BREAKER: the patterns' group in RAM, 0..3 (P1-16 .. P49-64);
                                          * pattern its slot there */
    uint8_t fill_cfg;                    /* (appended) LOAF BREAKER: FILL (ARP; SEL + ARP its page): bit 0 LATCH, bits
                                          * 1-2 the drum it rolls, 3-4 how long, 5 in 8ths; 0: the snare, 16ths, the
                                          * bar's last beat, while held (as before) */
    uint8_t mel_vol;                     /* (appended) LOAF BREAKER: the MELODY's fader, 0.200-0.208 (unused since) */
    uint8_t brkv;                        /* (appended) the MELODY's mel_ver until 0.208; LOAF BREAKER (0.234, FLEXOR):
                                          * EXPERT's SEQ grid, the break's rows shown, BRKV_TAG | 0 HIDDEN, 1 the first 16
                                          * steps, 2 all 32 (it always plays 32): brk_view(); else (an older save) 32.
                                          * SEQ's BREAK, K4 (the settings at their 3840 bytes: no byte appended) */
    uint8_t wstyle;                      /* (appended) LOAF BREAKER: the waves' colours (the KICK menu's picture, HOME's
                                          * CDJ view): 0 REKORDBOX (the bands mixed: RGB, white where all are), 1 SERATO
                                          * (the bands as one hue, red to blue, never white); GLO EFFECTS K3 */
    uint8_t kfocus;                      /* (appended) LOAF BREAKER: the KICK menu's picture: 0 the WHOLE kick, 1 the PART
                                          * edited (a layer alone, the attack close, the tail whole); GLO EFFECTS K4 */
    uint8_t tut;                         /* (appended) LOAF BREAKER: a new FM-1's six hints (ui/screen.c hint_frame): 0x80 | a bit
                                          * each done, 0xFE all, or HINTS OFF; 0 none asked; 1-18 a TUTORIAL (0.211-0.9.138) left
                                          * half way: none */
    uint8_t ezoom;                       /* (appended) LOAF BREAKER: EDIT's pictures (the kick, the drums), the time they
                                          * show: 0 AUTO (as each part wants), 1.. EZ_MS[]; SYSTEM › EFFECTS, PRESETS */
    uint8_t pxv;                         /* (appended) LOAF BREAKER: PX_OK: smem (the MELODY's memories, unused since
                                          * 0.209) holds the drums' extras, perc_x(); else cleared at the load */
} settings_t;
#define PX_OK 0xA5u
#define BRKV_TAG 0xB0u
static uint32_t brk_view(void);          /* (below: set is declared after) */
/* (LOAF BREAKER, 0.244: FILL gone, set.fill_cfg unused) */
#define DROP_SAME 0xFFu                  /* (0.9.55, FLEXOR: AFTER DROP SAME, the pattern playing again) */
#define DBRK_NEXT 0xFFu                  /* (0.9.71, FLEXOR: DROP BREAK NEXT, the break after the one playing, round) */
enum { DS_SNARE, DS_KICK, DS_BOTH, DS_STUTTER, DS_SWEEP, DS_RANDOM, DS_CLIMB, DS_N };   /* (DS_CLIMB, 31 Dec 2026: a KICK ROLL that climbs an octave; an older firmware reads RANDOM) */
static const uint8_t DROP_GAP[6] = {0u, 1u, 2u, 4u, 8u, 16u};   /* its steps: none, a 16th, an 8th, a beat, half a bar, a
                                          * bar (29 Nov 2026, FLEXOR: "1/2 bar, c'est pas assez") */
#define COMP_RATIO BRK_PUNCH_RATIO        /* (the same eight: 1.5:1 .. 20:1) */
static float att_ms(uint32_t v) { return 0.1f * brk_exp2f_c((float)(v > 100u ? 100u : v) * 0.0825f); }
static float rel_ms(uint32_t v) { return 20.0f * brk_exp2f_c((float)(v > 100u ? 100u : v) * 0.0532f); }
#define SET_SIZE_MIN offsetof(settings_t, rsv2)   /* the shortest save that loads: CHP7's first size */
_Static_assert(sizeof(settings_t) <= 3840u, "a store object holds 3840 bytes");
static settings_t set;
/* (27 Dec 2026, for room: 70 places worked it out, a load and a division each) the kick memory playing, 0 .. 19; below, its lines in the stores */
static __attribute__((noinline)) uint32_t ks_now(void) { return set.kslot % KICK_MEMS; }
static volatile float nte_kf = 1.0f;     /* (8 Dec 2026) the NTE key sounding: the kick's hits' factor (the render's) */
static int8_t nte_bs;                    /* and the semitones it adds to the breaks' PITCH (brk_pitch) */
/* LOAF BREAKER (11 Nov 2026, FLEXOR): the black keys' functions, BKF_*: the eleven pads (brk.h PAD_*: FREEZE and DUB
 * back), then ARP (an OVERLAY effect), KIL (the sequencer's kicks quiet), DST (the kick's DISTO), SUB (its SUB FX on / off: 0.9.43, FLEXOR).
 * A layout: the function of each key, left to right. Presets: CHOPPAH (CHOPPAH's keys; BEGINNER's only), FLEXOR LAYOUT
 * (LOAF BREAKER's until 0.244), CUSTOM (each key its own: ARP › BLACK KEYS) */
enum { BKF_ARP = BRK_NPADS, BKF_KIL, BKF_DST, BKF_SUB, BKF_DRV, BKF_X2, BKF_X4, BKF_TRI, BKF_SDR, BKF_KBR, BKF_CHS, BKF_SPL,
       BKF_KCK, BKF_SNR, BKF_HAT, BKF_CLP, BKF_XSB, BKF_MOT, BKF_PEQ, BKF_KDR, BKF_KSN, BKF_KHH, BKF_KCP, BKF_BRC, BKF_SCH, BKF_PLY, BKF_BTM,
       BKF_HRM, BKF_SCR, BKF_SCK, BKF_DPL, BKF_WRK, BKF_MBD, BKF_DEN, BKF_PNC, BKF_GRT, BKF_CLK, BKF_BMX, BKF_NTE, BKF_MEQ,
#if LB_KM2
       BKF_MOD, BKF_AIR, BKF_CRK, BKF_RSB,   /* (22 Dec 2026, MOTEUR 2: the kick's modes, its 909 back or them; AIR, held; CRACK; 23 Dec
                                          * 2026, FLEXOR: "une touche pour activer ou désactiver le roll sub") */
#endif
#if LB_MYK
       BKF_GONE,                         /* (TRICK, the CUSTOM BLACK's of 27 Dec 2026, out for good the next day: its number stays its own, a key saved with it
                                          * has none: BK_THERE) */
       BKF_MYK,                          /* (27 Dec 2026, the CUSTOM BLACK's, FLEXOR: "une black key qui s'appelle my keys, qui sert a changer les White
                                          * keys en slice ou my keys en on off": GLO, SETUP's WHITE KEYS) */
#endif
       BKF_N };   /* (20 Dec 2026,
                                          * FLEXOR: "un mid EQ on-off qui va juste tout kill ou tout rallumer ... ce que
                                          * j'ai mis sur le mid EQ": MEQ, as PEQ, the kick's MID EQ flat or back, its four
                                          * bands kept: kx2.px xoff2 bit 4) */   /* (4 Dec 2026,
                                          * FLEXOR: "des touches noires pour les harmoniques ... le scream et le screech ...
                                          * le disto plus ... pour sculpter le kick en live en rajoutant des layers,
                                          * d'effets": switches of the kick playing, its settings kept, each kick its own
                                          * (kx2.px xoff bits 2-7, xoff2): HARMONICS, SCREAM, SCREECH, DISTO + (D+ DRIVE,
                                          * TYPE, SCREECH, TAIL as plain), WRECK, MB DRIVE, DRIVE ENV, the PUNCH, GRIT and
                                          * CLICK layers) */   /* (4 Dec 2026, FLEXOR:
                                          * "rajoute une touche noire aussi au cas où": BTM, BREAK TIME NORMAL / the last
                                          * other; held, K1 NORMAL / HALF / HALF FAST) */   /* (1 Dec 2026, FLEXOR: "une touche noire pour désactiver POLY comme le
                                          * chaos": PLY, HOME › POLY on / off, set2.pl_off) */   /* (29 Nov 2026:
                                          * BRC, HOME › BRKCORE's MOVE fired at the bar's end; SCH, FLEXOR: "une black key
                                          * pour on / off le scheme paramétré": its SCHEME heard or not, set2.bc[3] bit 0) */   /* (0.9.96, FLEXOR: "une touche
                                          * noire pour kill all drum, kill snare, kill clap, kill hh pour pouvoir les
                                          * activer ou désactiver": KDR KSN KHH KCP, switches, drum_mute) */   /* (0.9.93, FLEXOR: "un setting touche noire on / off pour
                                          * la totalité des eq pré disto": PEQ, the kick's PRE EQ, its three bands kept: kx2.px
                                          * xoff bit 1) */   /* (0.9.86, FLEXOR: "une touche noire motion on off":
                                          * MOT, the motions played or not, their recording kept) */   /* (0.9.86, FLEXOR: "une touche noire assignable pour le
                                          * ON/OFF xsub freq afin de jouer en live": XSB, the kick's SUB SPLIT on or off,
                                          * its X FREQ kept: kx2.px xoff) */   /* (0.9.81, FLEXOR: a key per drum, in DR_* order: KCK the
                                          * kick, SNR the snare, HAT, CLP; a hit each press, written with REC) */   /* (0.9.55: X4, TRI; 0.9.57 SDR, SUB DRIVE on / off again;
                                          * 0.9.58 KBR, KILL BREAK; 0.9.76 CHS, CHAOS on / off; 0.9.78 SPL, the
                                          * break's SPLIT on / off) */   /* (BKF_DRV: the kick's DRIVE, 0.9.43;
                                          * BKF_X2: the kicks doubled, 0.9.48) */
enum { BKP_CHOPPAH, BKP_FLEXOR, BKP_CUSTOM, BKP_LOAF, BKP_FLEX2, BKP_N };   /* (LOAF, 26 Dec 2026, FLEXOR: "tu peux enlever le layout Chopa ... À la place, on met le
                                          * layout l'autre": CHOPPAH's with KIL on the last. CHOPPAH is off the wheel, a save on it plays it) */
#define BK_TAG 0xB4u
#define BK_VIEW 14u                      /* (bk[14]: HOME's VIEW, 0 the waveform, 1 the slices, 0.9.2) */
#define BK_BHALF 13u                     /* (bk[13]: BREAK TIME, 0 NORMAL, 1 HALF: the break at half the tempo, 0.256; 3
                                          * HALF FAST, 2 Dec 2026: HALF with BRK SEQ in the tempo's 16ths, as before
                                          * 0.9.110; bit 0 the half time itself, so an older firmware reads it as HALF; 2
                                          * DOUBLE, 13 Dec 2026, read as NORMAL there) */
#if LB_NOBRK                             /* (18 Dec 2026, FLEXOR: LOAF KICKER, "profiter de toutes les touches noires et
                                          * blanches": the kick's live switches alone, both presets; its SEL layer the
                                          * sculpt, its REC the drums) */
static const uint8_t BK_LAY[LB_NOBRK || LB_NOKICK ? 2 : 4][11] = {{BKF_KIL, BKF_X2, BKF_X4, BKF_TRI, BKF_DRV, BKF_DST, BKF_SDR, BKF_XSB, BKF_PEQ,
                                       BKF_NTE, BKF_ARP},
                                      {BKF_KIL, BKF_X2, BKF_X4, BKF_TRI, BKF_DRV, BKF_DST, BKF_SDR, BKF_XSB, BKF_PEQ,
                                       BKF_NTE, BKF_ARP}};
#elif LB_NOKICK                          /* (LOAF BREAKER BREAK: the break's alone; SEL its pages' switches, REC the
                                          * drums: v2, 19 Dec 2026) */
static const uint8_t BK_LAY[LB_NOBRK || LB_NOKICK ? 2 : 4][11] = {{PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_DUB, BKF_ARP, PAD_REVERSE, PAD_FREEZE,
                                       PAD_HALF, BKF_ARP, BKF_CHS, BKF_KBR},
                                      {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_DUB, BKF_ARP, PAD_REVERSE, PAD_FREEZE,
                                       PAD_HALF, BKF_ARP, BKF_CHS, BKF_KBR}};
#else
static const uint8_t BK_LAY[LB_NOBRK || LB_NOKICK ? 2 : 4][11] = {{PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_REVERSE, PAD_FREEZE, PAD_HALF,
                                       PAD_TAPESTOP, PAD_GATE, PAD_RANDOM, PAD_FILTER, PAD_DUB},
                                      {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_DUB, BKF_ARP, BKF_TRI,
                                       BKF_X4, BKF_X2, BKF_ARP, BKF_CHS, BKF_KIL},   /* (FLEXOR LAYOUT, 0.9.78, FLEXOR, on
                                          * https://claude.ai/artifact/DVMkj5gTUY7xE9uHSZwkiV (store layout/flexor): R8
                                          * R16 R32 DUB ARP(RISE) TRI X4 X2 ARP(CHOP) CHS KIL, REC VNL; with SEL: key 4
                                          * ARP, 5 GAT, 6 FLT, 7 RND, 8 FRZ, 9 SUB, 10 DST, REC KBR (ovl.c
                                          * flexor_lay_fix). Before, 0.9.58, FLEXOR (0.9.61:
                                          * SUB key 9, KIL key 11, swapped):
                                          * key 4 ARP, 5 ARP RISE (its own effect, flexor_lay_fix), 6 KICK TRIPLETS, 7
                                          * KICKS X4, 8 KICKS X2; REC KILL BREAK; 0.9.53-0.9.57: VNL GAT FLT ARP ARP from key
                                          * 4; 0.9.26-0.9.52: RND HLF FLT ARP VNL) */
                                      {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, PAD_REVERSE, PAD_DUB, PAD_HALF,
                                       PAD_GATE, PAD_RANDOM, BKF_ARP, PAD_TAPESTOP, BKF_KIL},   /* (LOAF, 26 Dec 2026, FLEXOR, on
                                          * https://claude.ai/artifact/PvQscfWx19ZaEs16vt5PNK: its ARP DIVE) */
                                      {PAD_ROLL8, PAD_ROLL16, PAD_ROLL32, BKF_ARP, BKF_ARP, BKF_TRI,
                                       BKF_X4, BKF_X2, PAD_GATE, PAD_DUB, BKF_KIL}};   /* (FLEXOR, there too: ARP DIVE and RISE; the plain keys
                                          * alone, "juste ... les touches seules": nothing with SEL nor REC. The row above it in this list, BKP_FLEXOR,
                                          * is the one of before, three layers: a save on it plays on, LAYOUT's wheel has it no more) */
#endif
static const uint8_t *bk_lay(uint32_t p) /* (a ready layout's eleven) */
{
#if LB_NOBRK || LB_NOKICK
    return BK_LAY[p & 1u];
#else
    return BK_LAY[p < BKP_CUSTOM ? p : p - 1u];
#endif
}
/* (0.9.78, FLEXOR) FLEXOR LAYOUT's SEL layer (1 + BKF_*, 0 the key's own) and its REC key, part of the preset: read
 * while it is in use (selb_fn, recb_fn), the player's own SEL BLACK and REC kept for the other layouts;
 * edited on FLEXOR LAYOUT, they become a CUSTOM's (ovl.c bk_custom_of). Keys 1-11 */
#if LB_NOBRK
static const uint8_t FLX_SEL[11] = {1u + BKF_HRM, 1u + BKF_SCR, 1u + BKF_SCK, 1u + BKF_DPL, 1u + BKF_WRK, 1u + BKF_DEN,
                                    1u + BKF_PNC, 1u + BKF_GRT, 1u + BKF_CLK, 1u + BKF_SUB, 1u + BKF_MOT};
static const uint8_t FLX_RL[11] = {1u + BKF_KCK, 1u + BKF_SNR, 1u + BKF_HAT, 1u + BKF_CLP, 1u + BKF_KDR, 1u + BKF_KSN,
                                   1u + BKF_KHH, 1u + BKF_KCP, 0u, 0u, 0u};
#elif LB_NOKICK                          /* (LOAF BREAKER BREAK v2, 19 Dec 2026: REC the drums, played and switched) */
static const uint8_t FLX_SEL[11] = {1u + PAD_GATE, 1u + PAD_FILTER, 1u + PAD_RANDOM, 1u + PAD_TAPESTOP, 1u + BKF_SPL,
                                    1u + BKF_BRC, 1u + BKF_PLY, 1u + BKF_BTM, 1u + BKF_BMX, 0u, 0u};
static const uint8_t FLX_RL[11] = {1u + BKF_SNR, 1u + BKF_HAT, 1u + BKF_CLP, 1u + BKF_KDR, 1u + BKF_KSN, 1u + BKF_KHH,
                                   1u + BKF_KCP, 0u, 0u, 0u, 0u};
#else
static const uint8_t FLX_SEL[11] = {0u, 0u, 0u, 1u + BKF_ARP, 1u + PAD_REVERSE, 1u + PAD_FILTER, 1u + PAD_FILTER,
                                    1u + PAD_RANDOM, 1u + PAD_GATE, 1u + PAD_TAPESTOP, 0u};   /* (0.9.93, FLEXOR, on
                                          * https://claude.ai/artifact/DXWx8YDeebqUcxRAc3PwRG, store preset/flexor: alone
                                          * the live, with SEL chopping the break as CHOPPAH, with REC the kick's switches
                                          * while shaping it) */
static const uint8_t FLX_RL[11] = {0u, 0u, 0u, 1u + BKF_SPL, 1u + BKF_CHS, 1u + BKF_PEQ, 1u + BKF_XSB, 1u + BKF_DRV,
                                   1u + BKF_DST, 1u + BKF_KBR, 0u};   /* (0.9.93: its REC layer; REC + K1-K4 the player's
                                          * own, none set: FLEXOR, "tout à assigner soi-même") */
#endif
#define BK_PLAT 15u                      /* (bk[15]: 0xA0 | the LATCH bits of REVERSE, FREEZE, GATE, RANDOM (their K4),
                                          * 0.9.26, FLEXOR; tagged: an older save's byte there the STAB's leftover) */
#define BK_FTHRU 16u                     /* (bk[16]: 0xC0 | the FILTER key's THRU, its K4: 0 BREAK, 1 DRUMS, 2 BRK+DRUMS, its BOTH; 28 Dec 2026: 3 ALL, the kick too) */
#define BK_SEQ 17u                       /* (bk[17]: 0xD0 | SEQ's SETTINGS, 0.9.31, FLEXOR: bit 0 FOLLOW off, bit 1 the
                                          * break's rows 16 (else 32) in the FULL view) */
#define BK_BROLL 18u                     /* (bk[18]: 0xE0 | the break in a build, 0.9.50, FLEXOR: bit 0 ROLL (0 STILL),
                                          * bits 2-3 the roll's start: 0 the build's, 1 its half, 2 its last quarter) */
static uint32_t bk_broll(void) { return (set.bkeys.bk[BK_BROLL] & 0xF0u) == 0xE0u ? set.bkeys.bk[BK_BROLL] & 15u : 0u; }
#define BK_ARPR_TAG 23u                  /* (0.9.50, FLEXOR: each ARP effect its own THRU, 2 bits an effect in bk[19..22]
                                          * (effect k: bk[19 + k / 4], bits 2 * (k % 4)): 0 THRU (the whole mix), 1 the
                                          * BREAK, 2 the KICK; bk[23] ARPR_TAG; untagged (an older save): every effect the
                                          * ARP's THRU of before, ovl_pad bits 6-7) */
/* (28 Dec 2026, FLEXOR: "une option break + drums (sur tous les trucs ou c'est pertinent, les rolls, les effets etc)") what one takes, said the same everywhere:
 * TK_*. In a save the BREAK of the first sixteen (and of DOUBLE, SWAP) has always taken the snare, the hat and the clap with it: its 1 is BRK+DRUMS, its 3, new,
 * the break alone: nothing saved sounds another way (TK_SAVED, there and back) */
enum { TK_ALL, TK_BRK, TK_KICK, TK_BD };
#define TK_SAVED(v) ((v) & 1u ? (v) ^ 2u : (v))
#define ARPR_TAG 0x7Eu                   /* (26 Dec 2026: OCTAVE, SMASH, LOW CUT where KICK X2, X4, TRI were, 0x7D; 0x7C the order before 0.9.55: read once by
                                          * ovl_order_fix) */
#if LB_FX2
static uint32_t o2_route(uint32_t e);    /* (26 Dec 2026: the second sixteen's, saved apart: ui/ovl2.c) */
static void o2_route_set(uint32_t e, uint32_t r);
#endif
static uint32_t arp_route(uint32_t k)
{
#if LB_FX2
    if (k > 15u)
        return o2_route(k);
#endif
    if (set.bkeys.bk[BK_ARPR_TAG] != ARPR_TAG)
        return TK_SAVED(((set.ovl_pad >> 6) & 3u) % 3u);
    return TK_SAVED(set.bkeys.bk[19u + (k & 15u) / 4u] >> (2u * (k & 3u)) & 3u);
}
static void arp_route_set(uint32_t k, uint32_t r)
{
    uint32_t j;
#if LB_FX2
    if (k > 15u) {
        o2_route_set(k, r);
        return;
    }
#endif
    if (set.bkeys.bk[BK_ARPR_TAG] != ARPR_TAG) {   /* (first set: every effect as the THRU of before) */
        uint32_t o = TK_SAVED(arp_route(0u));
        for (j = 0; j < 4u; j++)
            set.bkeys.bk[19u + j] = (uint8_t)(o * 0x55u);
        set.bkeys.bk[BK_ARPR_TAG] = ARPR_TAG;
    }
    j = 19u + (k & 15u) / 4u;
    set.bkeys.bk[j] = (uint8_t)((set.bkeys.bk[j] & ~(3u << (2u * (k & 3u)))) | TK_SAVED(r & 3u) << (2u * (k & 3u)));
}
static uint32_t arp_mask(uint32_t r)     /* (the effects THRU r: bit OV_*) */
{
    uint32_t k, m = 0u;
#if LB_FX2
    const uint32_t h = 0xFFFFu | (OVL_HERE & (ovl_on[LV_ANY] | ovl_sounding()));   /* (the second sixteen's while heard alone: at rest, one that TAKES
                                          * the BREAK or the KICK would put the kick after the chain, app_render's kick_dry) */
#endif
    for (k = 0; k < OVL_N; k++)
#if LB_FX2
        if (h >> k & 1u)
#endif
        if (arp_route(k) == r)
            m |= 1u << k;
    return m;
}
static uint32_t bk_seq(void) { return (set.bkeys.bk[BK_SEQ] & 0xF0u) == 0xD0u ? set.bkeys.bk[BK_SEQ] & 15u : 0u; }
static uint32_t notes_in(void);
static uint32_t vnl_lat(void);
static uint32_t bk_lat(void)             /* (bit 4 VINYL BREAK's, 0.9.64, FLEXOR: in set.rsv6[2] bit 2) */
{
    return ((set.bkeys.bk[BK_PLAT] & 0xF0u) == 0xA0u ? set.bkeys.bk[BK_PLAT] & 15u : 0u) | vnl_lat() << 4;
}
static void bk_lat_put(uint32_t m)
{
    set.bkeys.bk[BK_PLAT] = (uint8_t)(0xA0u | (m & 15u));
    set.rsv6[2] = (uint8_t)(0xA0u | notes_in() | (m >> 4 & 1u) << 2);
}
static uint32_t bk_fthru(void)
{
    uint32_t v = set.bkeys.bk[BK_FTHRU];
    return (v & 0xF0u) == 0xC0u && (v & 15u) <= 3u ? v & 15u : 0u;
}
static int lat_bit(uint32_t pad)         /* (a pad's place in bk_lat, -1: none) */
{
    return pad == PAD_REVERSE ? 0 : pad == PAD_FREEZE ? 1 : pad == PAD_GATE ? 2 : pad == PAD_RANDOM ? 3
           : pad == PAD_TAPESTOP ? 4 : -1;
}
static uint32_t bk_preset(void)          /* the preset in use (0.9.23, FLEXOR: BEGINNER keeps the one EXPERT left; a new
                                          * FM-1 and RESET ALL: CHOPPAH) */
{
    if (set.bkeys.bk[0] != BK_TAG || set.bkeys.bk[1] >= BKP_N)
        return BKP_CHOPPAH;
    return set.bkeys.bk[1];
}
#if LB_MYK
#define BK_THERE(f) ((f) < BKF_N && (f) != BKF_GONE)
#define BK_THERE1(f) ((f) <= BKF_N && (f) != 1u + BKF_GONE)   /* (1 + BKF_*, 0 none) */
#else
#define BK_THERE(f) ((f) < BKF_N)
#define BK_THERE1(f) ((f) <= BKF_N)
#endif
static uint32_t bk_plain(uint32_t j)     /* key j's own in the layout in use, no layer (0..10) */
{
    uint32_t p = bk_preset(), f = set.bkeys.bk[2u + j];
    return p != BKP_CUSTOM ? bk_lay(p)[j] : BK_THERE(f) ? f : BK_LAY[0][j];
}
static uint32_t selb_fn(uint32_t j);     /* (0.9.49: its SEL layer's, below) */
static uint16_t bk_sel_dn;               /* (0.9.49: the black keys pressed with SEL, their SEL function: bit j) */
static uint32_t recb_fn(uint32_t j);     /* (0.9.93: its REC layer's, below) */
static uint16_t bk_rec_dn;               /* (0.9.93: the black keys pressed with REC (REC MODE BLACK KEYS), their REC
                                          * function: bit j) */
#if LB_BK4
static uint32_t b4_fn(uint32_t j);       /* (27 Dec 2026, FLEXOR: "un 4ème row de touches noires en appuyant sur SEL + REC": black key j's there, 1 + BKF_*, 0
                                          * none; 11, 12 OCT-, OCT+) */
static uint16_t bk_b4_dn, bkm_b4;        /* (the black keys pressed with the two, their function there: bit j; bkm_b4: common.c bkf_mask's) */
#define B4_MOVED || bkm_b4 != bk_b4_dn
#define B4_NOT(j, f) && b4_fn(j) != (f) + 1u
#define B4_HAS(j) || (b4_two && b4_fn(j))
#define B4_ON(s, j) || (bk_layer(3u, s) && b4_fn(j))
#ifdef PLAT_HOST                         /* (LB_CLEAR1=1, tests/ci_custom.txt: a scenario the public has too, whose clear is one press) */
#define B4_CLEAR (getenv("LB_CLEAR1") ? 1u : 3u)
#else
#define B4_CLEAR 3u
#endif
#else
#define B4_MOVED
#define B4_NOT(j, f)
#define B4_HAS(j)
#define B4_ON(s, j)
#endif
static uint32_t bk_fn(uint32_t j)        /* black key j's (0..10) function (0.9.49: pressed with SEL, its SEL KEYS
                                          * function, when it has one; 2 Dec 2026: 11 OCT-, 12 OCT+ with SEL or REC, BKF_N
                                          * none) */
{
#if LB_BK4
    if (j < 13u && bk_b4_dn >> j & 1u && b4_fn(j))
        return b4_fn(j) - 1u;
#endif
    if (j == 11u || j == 12u) {
        if (bk_sel_dn >> j & 1u && selb_fn(j))
            return selb_fn(j) - 1u;
        if (bk_rec_dn >> j & 1u && recb_fn(j))
            return recb_fn(j) - 1u;
        return BKF_N;
    }
    j %= 11u;
    if (bk_sel_dn >> j & 1u && selb_fn(j))
        return selb_fn(j) - 1u;
    if (bk_rec_dn >> j & 1u && recb_fn(j))
        return recb_fn(j) - 1u;
    return bk_plain(j);
}
static void bk_defaults(void)
{
    uint32_t j;
    set.bkeys.bk[0] = BK_TAG;
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    set.bkeys.bk[1] = BKP_FLEXOR;        /* (TEST: the simulator's scenarios, EXPERT, as written for it) */
#else
    set.bkeys.bk[1] = BKP_CHOPPAH;       /* (a new FM-1, RESET ALL: CHOPPAH) */
#endif
    for (j = 0; j < 11u; j++)
        set.bkeys.bk[2u + j] = BK_LAY[0][j];   /* (CUSTOM begins as CHOPPAH) */
    set.bkeys.bk[BK_BHALF] = 0u;
    set.bkeys.bk[BK_PLAT] = 0xA0u;
    set.bkeys.bk[BK_FTHRU] = 0xC0u;
    set.bkeys.bk[BK_BROLL] = 0xE0u;
    for (j = 19u; j < 23u; j++)
        set.bkeys.bk[j] = 0u;            /* (0.9.50: every ARP effect THRU) */
    set.bkeys.bk[22] = 1u << 2;          /* (OCTAVE TAKES BREAK) */
    set.bkeys.bk[BK_ARPR_TAG] = ARPR_TAG;
}
static uint32_t brk_view(void) { return (set.brkv & 0xF0u) == BRKV_TAG && (set.brkv & 15u) <= 2u ? set.brkv & 15u : 2u; }
/* LOAF BREAKER (0.9.57, FLEXOR): SYSTEM › LIGHTS, in set.leds. GLOW: how bright the lights at rest are (the unlit
 * buttons, as ever, and the keys), OFF, 1 .. 7 (6: the glow as it was); the lit ones are at full, the FM-1 has no other
 * strength for them. PULSE: the lights at rest raised on the tempo while PLAY runs: its rate (LP_*), the lights it takes
 * (LO_*), its style (LS_*) */
#define LED_TAG 0xD0u
enum { LP_OFF, LP_KICK, LP_8, LP_4, LP_2, LP_BAR, LP_N };
enum { LO_BUTTONS, LO_WHITE, LO_BLACK, LO_KEYS, LO_ALL, LO_N };
enum { LS_FLASH, LS_FADE, LS_BREATHE, LS_BLINK, LS_CHASE, LS_N };
#define LED_GLOWS 8u
static const uint8_t LED_DEF[4] = {6u, LP_OFF, LO_KEYS, LS_FLASH};
static uint32_t led_cfg(uint32_t i)      /* 0 GLOW, 1 PULSE, 2 PULSE ON, 3 STYLE; an older save: the defaults */
{
    static const uint8_t N[4] = {LED_GLOWS, LP_N, LO_N, LS_N};
    uint32_t v;
    i &= 3u;
    if ((set.leds[0] & 0xF0u) != LED_TAG)
        return LED_DEF[i];
    v = i ? set.leds[i] : set.leds[0] & 15u;
    return v < N[i] ? v : LED_DEF[i];
}
static void led_put(uint32_t i, uint32_t v)
{
    uint32_t j, c[4];
    for (j = 0; j < 4u; j++)
        c[j] = led_cfg(j);
    c[i & 3u] = v;
    set.leds[0] = (uint8_t)(LED_TAG | (c[0] & 15u));
    for (j = 1; j < 4u; j++)
        set.leds[j] = (uint8_t)c[j];
}
static void led_defaults(void)
{
    uint32_t j;
    for (j = 0; j < 4u; j++)
        led_put(j, LED_DEF[j]);
}
static uint32_t max_out_db(void) { return set.max_out ? (set.max_out - 1u > 12u ? 12u : set.max_out - 1u) : 3u; }
static perc_voice_t *perc_voice(uint32_t v)   /* LOAF BREAKER: a drum's sound, PV_* (the snare and the hat in perc,
                                          * the rest in pmore) */
{
    v %= PERC_VOICES;
    static perc_voice_t none;            /* (PV_STAB: an empty place, silent; its bytes the black keys') */
    return v < 2u ? &set.perc.v[v] : v == PV_CLAP ? &set.pmore[0] : &none;
}
/* LOAF BREAKER (11 Nov 2026): a drum's extras (PX_*: its drop, its saturation, LIFT, ROOM, BEGINNER's FX, its preset),
 * the memory playing's, in the MELODY's old place: smem, 240 bytes, three drums of ten memories of PX_N */
_Static_assert(sizeof(((settings_t *)0)->smem) == 3u * PERC_MEMS * PX_N, "smem holds the drums' extras");
static uint8_t *perc_xm(uint32_t v, uint32_t i) { return (uint8_t *)(void *)set.smem + ((v % 3u) * PERC_MEMS + i % PERC_MEMS) * PX_N; }
static uint8_t *perc_x(uint32_t v) { return perc_xm(v, set.pslot[v % 3u]); }
static uint8_t *perc_slot(uint32_t v)    /* its memory playing */
{
    v %= PERC_VOICES;
    static uint8_t none;                 /* (PV_STAB: an empty place; its byte SYSTEM › LIGHTS' since 0.9.57) */
    return v == PV_STAB ? &none : &set.pslot[v];
}
static perc_voice_t *perc_mem(uint32_t v, uint32_t i)   /* its memory i */
{
    v %= PERC_VOICES;
    i %= PERC_MEMS;
    return v == PV_STAB ? &set.smem[i] : &set.pmem[v][i];
}
static uint8_t set_dirty;
static __attribute__((noinline)) void dirty(void) { set_dirty = 1u; }   /* (27 Dec 2026, for room: a call is 4 B, the store 10; at 100 places) */
static uint8_t foot_dirty;               /* a setting changed: the slicer's foot shows the new value */

/* LOAF BREAKER: the KICK LAB (EDIT KICK's LAB section: TAIL, TAIL +, STACK, TOOLS), the kick playing's and each kick
 * memory's, as set.kick and set.kmem; their own store object (OBJ_KLAB). All 0: as the kicks always sounded */
#define KLAB_MAGIC 0x31424C4Bu           /* "KLB1" */
typedef struct {
    uint32_t magic;
    kick_lab_t cur;                      /* the kick playing's */
    kick_lab_t mem[KMEM_A];              /* each kick memory's (KICK 1..10; 11..20: km2's) */
} klab_obj_t;
/* LOAF BREAKER (0.9.95, FLEXOR: "le nouvel objet de réglages"): the settings past settings_t's 3840 bytes, saved after
 * the KICK LAB in its object (OBJ_KLAB: 136 B of its 3840 used before; an older firmware reads klab alone, the store
 * cutting the rest). Grows at its end, each field's default 0: a shorter (older) one keeps its own and 0 after it */
#define S2_MAGIC 0x3253424Cu             /* "LBS2" */
#define PL_PATS 16u                      /* (1 Dec 2026, FLEXOR: "un system de 16 patterns indépendants des patterns de SEQ") */
typedef struct {                         /* a POLY pattern: KICK, SNARE, HAT lanes of the break's own slices */
    uint8_t st[3][8];                    /* each lane's steps 1-64, a bit a step (steps 1-32 in bytes 0-3) */
    uint8_t len[3];                      /* each lane's LENGTH: 0 16, 1 32, 2 64 */
    uint8_t rate[3];                     /* its RATE, 0..BRK_PL_RATES - 1 */
    uint8_t vary;                        /* MIX: VARY 0..20 (x 5 %) */
    uint8_t gaps;                        /* GAPS: bit 0 0 HOLD, 1 BREAK; bits 1-2 (2 Dec 2026) PICK, brk.h BRK_PL_PICKS */
} pl_pat_t;
#define PLX_TAG 0x5Au
typedef struct {                         /* (1 Dec 2026, FLEXOR: SHRED's schemes into POLY) a POLY pattern's LOOP lane and
                                          * FX row, apart from pl_pat_t (saved after it, an older save's none) */
    uint8_t l[8];                        /* LOOP's steps 1-64: the break's own slice at that 16th */
    uint8_t fx[64];                      /* each step's effect (brk.h brk_poly_fx: BRKCORE's codes), 0 none */
    uint8_t len[2];                      /* LOOP's, FX's LENGTH: 0 16, 1 32, 2 64 */
    uint8_t rate;                        /* LOOP's RATE */
    uint8_t tag;                         /* PLX_TAG: written (none: set as the pattern's at load, pl_norm) */
} plx_t;
typedef struct {
    uint32_t magic;
    uint8_t skx[4];                      /* SEL + K1..K4's function codes' bits 5-7 (code >> 5), the kick playing's: codes
                                          * past 31 (selk_asg / selk_asg2 / selk_hi hold the five below) */
    uint8_t skxm[20][4];                 /* each kick memory's (KICK 1-20: kx_put / kx_get) */
    uint8_t hk4;                         /* HOME K4's function: 0 kx2.rsv's (older), else 1 + SK_* */
    uint8_t ch[8];                       /* CHAOS+ (0.9.95): EVOLVE, TARGET, WHERE, COLOR, flags (bit 0 CHS held only,
                                          * bit 1 MATH SHIFT), the CHAOS style picked last, 2 spare */
    uint8_t bft, freso;                  /* MIX › FILTERS (0.9.97): the break filter's kind (BRK_DFT_*), RESO 0..100 */
    uint8_t ohd, ohl;                    /* the hat open (0.9.97): OH DECAY, OH LEVEL (% of the hat's), 1 + 0..100 (0: the
                                          * starting 68, 92) */
    uint8_t spk;                         /* MIX › LEVELS K4 SPEAKER (0.9.98): 0 ON, 1 USB OFF (off while a computer is
                                          * connected), 2 OFF; the headphones always play (spk_poll) */
    uint8_t slab[10][SNL_N];             /* the SNARE LAB (28 Nov 2026, FLEXOR): each snare memory's (SNARE 1-10), perc.h
                                          * SNL_*, 0 none of it (snl_of) */
    uint8_t sl_style;                    /* its MAKE's STYLE (SNL_STYLE_N) */
    uint8_t hlab[10][PL_N], clab[10][PL_N];   /* (29 Nov 2026) the HAT LAB, the CLAP LAB: each memory's (HAT 1-10, CLAP
                                          * 1-10), perc.h HHL_* / CPL_* (lab_of) */
    uint8_t hl_style, cl_style;          /* their MAKE's STYLE */
    uint8_t bc[4];                       /* HOME › BRKCORE (29 Nov 2026): SCHEME 0..BRK_BC_SCHEMES, MOVE 0..BRK_BC_MOVES,
                                          * EVERY 0..6, [3] BC_TAG | bit 0 the SCHEME switched off (the SCH key) */
    uint8_t cpu1;                        /* (30 Nov 2026) SYSTEM › SETUP PRESETS 2ND CORE: 0 ON (the start), 1 OFF; read at
                                          * power-on only */
    uint8_t ptest[17];                   /* (30 Nov 2026's TEST of POLY, its euclidean lanes: unread; 5 Dec 2026, its last
                                          * six BREAK MIX's: [11] the BMX key's ACTIVE back, [12] BMX_TAG, [13..16] bmx_b:
                                          * KICK SNARE HAT 1 + 0..100 (50 0 dB, 0 OFF, 100 +12 dB; 0: 0 dB), ACTIVE 0 OFF,
                                          * 1 WITH KICK, 2 NO KICK, 3 ALWAYS; untagged: all 0, bmx_tag) */
    pl_pat_t pl[PL_PATS];                /* (1 Dec 2026) HOME › POLY's sixteen patterns, their own (not SEQ's) */
    uint8_t pl_cur;                      /* the one playing, 0..15 */
    uint8_t pl_off;                      /* bit 0: POLY switched off (the PLY key), the patterns kept; bit 1 (24 Dec 2026): THE
                                          * BREAK was in as SAVE was pressed (sw_put), for the power-on on a pattern that says SAME; bit 2
                                          * (27 Dec 2026): LINK FREE, no pattern brings its own */
    plx_t plx[PL_PATS];                  /* (1 Dec 2026) their LOOP lanes and FX rows */
    uint8_t bord_tag, bord_n;            /* (1 Dec 2026, FLEXOR: "un système d'ordre afin de pouvoir les ranger comme on le
                                          * souhaite") the breaks' order, the site's BREAKS page's: BORD_TAG, how many */
    char bord[24][12];                   /* their names in that order (names, not numbers: a break sent again keeps its
                                          * place); those not named come after, in the FM-1's own order (bord_list) */
    uint8_t rollv;                       /* (2 Dec 2026, FLEXOR) SYSTEM › SCREEN FX K3 ROLL VIEW: 0 ROLL (1, COLOR until 25 Dec
                                          * 2026, reads as it), 2 PAGE, WAVE until then (rv_*, common.c) */
    uint8_t plpk;                        /* (2 Dec 2026) BRK SEQ's PICK on its built-in presets (one for all of them; BP1-BP16
                                          * each their own, in gaps bits 1-2): brk.h BRK_PL_PICKS, 0 FIRST */
    uint8_t sw[2];                       /* (2 Dec 2026, FLEXOR: "quand je sauvegarde et que je rallume la machine le kick ou
                                          * les drums se sont unmute") the latched switches as saved: [0] SW_TAG | bit 0 KIL,
                                          * bit 1 KBR, bits 2-4 X2 X4 TRI; [1] the drums off (KDR KSN KHH KCP, drum_mute's
                                          * bits); untagged (older saves): all on */
    uint8_t oct[4];                      /* (2 Dec 2026, FLEXOR: "pour sel + octaves et rec + octaves tu peux les rajouter a
                                          * gauche dans SEL black et SEL rec") SEL + OCT-, SEL + OCT+, REC + OCT-, REC +
                                          * OCT+: a black-key function each, 1 + BKF_*, 0 none (OCT- / OCT+ as ever) */
    kick_wr_t kwr[20];                   /* (2 Dec 2026, FLEXOR) each kick memory's WRECK (KICK 1-20; kick.h kick_wr_t,
                                          * type 0 off) */
    kick_ps_t kps[20];                   /* (2 Dec 2026, FLEXOR: "let's go pour les 4") each kick memory's POST EQ, MB
                                          * DRIVE, HARMONICS, DRIVE ENV, the KICK EQ shelves' Q (kick.h kick_ps_t, all 0 off) */
    uint8_t ltok[2];                     /* (3 Dec 2026, issue #6: CHOPPAH shares the settings' magic and places) LOAF
                                          * BREAKER's own mark, also in settings_t's bta_on and mel_vol (unused), written
                                          * at a SAVE: the settings read with another mark are another firmware's (st_alien).
                                          * 0 none yet (older saves); [0] 0x10..0xFF, never CHOPPAH's bta_on 0 / 1 */
    uint8_t lgrp;                        /* (3 Dec 2026) the groups whose objects may be another firmware's (bits 0-3): not
                                          * read until LOAF BREAKER saves them */
    uint8_t kil_link;                    /* (3 Dec 2026, FLEXOR: "quand je coupe le kick ... ça coupe l'égaliseur qui était
                                          * sur le break") KIL's K3 LINK TO: 0 OFF, 1..4 the chain's FX1-FX4, bypassed while
                                          * KIL holds the kicks out (fx_apply, kil_link_poll) */
    uint8_t pbp[64];                     /* (3 Dec 2026, FLEXOR: "un systeme de break patterns assignables a chaque pattern
                                          * classique") each pattern's BRK SEQ pattern, 1 + its code (BP1-BP16, a preset, a
                                          * scheme); 0 none: the BRK SEQ pattern playing stays. Set as one is picked on it
                                          * (pl_assign), put back as the pattern comes in (scene.c pbp_poll) */
    uint8_t un_tag, un_base, un_n;       /* (4 Dec 2026, FLEXOR: "utiliser le fichier back de ma FM1 pour transférer
                                          * absolument tous mes paramètres") the player's own breaks named in the save, so a
                                          * backup read elsewhere (the VST) finds them by name: UN_TAG, the number of the
                                          * first (own_at()), how many; written at each SAVE (un_put) */
    char uname[8][12];                   /* their names, in the FM-1's order (zone 0's, then zone 1's) */
    uint8_t nte[14];                     /* (8 Dec 2026, FLEXOR: "une touche noire qui me permette de changer la hauteur
                                          * des notes ... plusieurs black keys avec ... plusieurs notes différentes. Tout
                                          * comme je peux mettre plusieurs harpes") the NTE keys: [0] NTE_TAG; [1 + j] key
                                          * j's (0..10): bits 0-5 its NOTE + 24 (-24..+24 semitones), bits 6-7 its TARGET
                                          * (NT_KICK, NT_BREAK, NT_BOTH); [12..13] the LATCH, a bit a key. Untagged: +12,
                                          * KICK, no LATCH (ntk_*) */
    uint8_t chn[8][8];                   /* (8 Dec 2026, FLEXOR: "un système pour chaîner des patterns ... quand je joue le
                                          * premier, les autres s'enchaînent ... jusqu'à 256 steps") SONG › CHAIN: 8
                                          * chains of 8 places, each 1 + a pattern (0..63), 0 none */
    uint8_t chn_off;                     /* (unread: K4 CHAINS of the first TEST; a chain plays when picked on the wheel).
                                          * (3,799 of the object's 3,840 bytes with the KICK LAB: BRK CHAIN's went to
                                          * kfxm) */
    uint8_t news;                        /* (18 Dec 2026: the WHAT'S NEW screen seen, NEWS_V; 0 an older save's or a new
                                          * set2: shown once in EXPERT, unless the first start's question set it) */
    uint8_t agm;                         /* (23 Dec 2026) KICK › MORE › LEVEL's AUTO GAIN (LB_AG; unread without): AG_SET
                                          * | 0 OFF, 1 A BIT, 2 HALF, 3 MOST; no AG_SET an older save's, kps' old[3..5]
                                          * not ours yet (ag_fix) */
    uint8_t space[4];                    /* (24 Dec 2026, the new layout) FX › SPACE as saved: ECHO, REVERB, SIZE, TAKES, each 1 +
                                          * its value; 0 an older save's: OFF, its start (S4 writes and reads them) */
    uint8_t chp;                         /* (24 Dec 2026) bits 0-3 the chain picked on PRESETS' wheel, 1 + C (0..7), so that it is there
                                          * after a power-on, 0 none: the pattern; bit 6 (UN_SIX) saved by a firmware whose sixth
                                          * break stands after the player's own (un_fix); bit 7 who had a TRACK has been told of
                                          * CHAIN (ui/track.c) */
} set2_t;                                /* (3,804 of the object's 3,840 bytes with the KICK LAB: the next new setting goes into an
                                          * object of its own, set3) */
#define NEWS_V 5u                        /* (5, 25 Dec 2026: one LOAF BREAKER, a row of tabs a button; 4, 23 Dec 2026: MOTEUR 2; 3 the page buttons' second
                                          * pages, 18 Dec 2026; 2 the same day: HOME's two pages, SEQ one again; 3: HOME held, SEQ's KICK KEYS) */
#define NEWS_SAID 8u                     /* (6, 7, 8: SELECT turned on HOME once, twice, three times since, ui/screen.c tabs_say; a new FM-1's from its
                                          * start. The next news begin at 9) */
#define UN_TAG 0xD5u
#define UN_SIX 0x40u                     /* (in chp) */
#define AG_SET 0x80u
#if LB_AG
static uint8_t ag_came;                  /* (AUTO GAIN: the kick playing made another now: a PRESET, a copy, a RESET, a save read) */
#endif
_Static_assert(sizeof(((set2_t *)0)->kwr) / sizeof(kick_wr_t) == KICK_MEMS, "a WRECK a kick memory");
_Static_assert(sizeof(((set2_t *)0)->kps) / sizeof(kick_ps_t) == KICK_MEMS, "a POST stage a kick memory");
static struct {                         /* (5 Dec 2026, FLEXOR: the RAM "grapillée"; the KICK LAB and set2 one after the
                                          * other in RAM as in their object: klab_save writes them as they are, no copy) */
    klab_obj_t k;
    set2_t s;
} kls;
#define klab kls.k
#define set2 kls.s
_Static_assert(offsetof(__typeof__(kls), s) == sizeof(klab_obj_t), "set2 right after the KICK LAB, as saved");
/* (3 Dec 2026, issue #6) CHOPPAH and LOAF BREAKER, one family, share the settings' magic ("CHP7") and the store's places:
 * after CHOPPAH, its saves read as LOAF BREAKER's left the kicks and drums silent. The settings and set2 carry LOAF
 * BREAKER's mark (set2.ltok); settings read with another are another firmware's: st_alien, nothing of the store read
 * this session (a new FM-1's start; the panel and the drum samples kept), the store itself untouched until a SAVE.
 * Every read of the app's objects goes through lbs_size / lbs_load */
static uint8_t st_alien;
static int st_skip(uint32_t obj)
{
    if (obj == OBJ_PANEL || obj == OBJ_BLE)
        return 0;
    if (obj >= OBJ_PG0 && obj < OBJ_SG0 + 4u)   /* (15 Dec 2026: a group by set2.lgrp alone, 0x0F in another firmware's
                                          * session: one saved meanwhile (grp_save clears its bit) is read back, not
                                          * an empty group in its place, saved over it at the next SAVE) */
        return set2.lgrp >> ((obj - OBJ_PG0) % 4u) & 1u;
    return st_alien;
}
static int lbs_size(uint32_t obj) { return st_skip(obj) ? -1 : plat_store_size(obj); }
static int lbs_load(uint32_t obj, void *dst, uint32_t max) { return st_skip(obj) ? -1 : plat_store_load(obj, dst, max); }
/* (8 Dec 2026, FLEXOR) the NTE keys, each its own NOTE, TARGET and LATCH (set2.nte), as the ARP keys their effect */
#define NTE_TAG 0xE7u
enum { NT_KICK, NT_BREAK, NT_BOTH, NT_N };
static int32_t ntk_note(uint32_t j)      /* (-24..+24 semitones) */
{
    j %= 11u;
    return set2.nte[0] == NTE_TAG ? (int32_t)(set2.nte[1u + j] & 63u) - 24 : 12;
}
static uint32_t ntk_tgt(uint32_t j)
{
    j %= 11u;
    return set2.nte[0] == NTE_TAG ? (uint32_t)(set2.nte[1u + j] >> 6) % NT_N : NT_KICK;
}
static uint32_t ntk_latch(uint32_t j)
{
    j %= 11u;
    return set2.nte[0] == NTE_TAG ? (uint32_t)(set2.nte[12u + j / 8u] >> (j % 8u)) & 1u : 0u;
}
static void ntk_own(void)                /* (untagged: every key +12, KICK, no LATCH, then its own) */
{
    uint32_t j;
    if (set2.nte[0] == NTE_TAG)
        return;
    memset(set2.nte, 0, sizeof set2.nte);
    set2.nte[0] = NTE_TAG;
    for (j = 0; j < 11u; j++)
        set2.nte[1u + j] = (uint8_t)(12 + 24);
}
static void ntk_set(uint32_t j, int32_t note, uint32_t tgt)
{
    j %= 11u;
    ntk_own();
    note = note < -24 ? -24 : note > 24 ? 24 : note;
    set2.nte[1u + j] = (uint8_t)((uint32_t)(note + 24) | (tgt % NT_N) << 6);
}
static void ntk_set_latch(uint32_t j, uint32_t on)
{
    uint8_t m;
    j %= 11u;
    ntk_own();
    m = (uint8_t)(1u << (j % 8u));
    set2.nte[12u + j / 8u] = (uint8_t)(on ? set2.nte[12u + j / 8u] | m : set2.nte[12u + j / 8u] & ~m);
}
_Static_assert(sizeof(set2.slab) / sizeof(set2.slab[0]) == PERC_MEMS, "a SNARE LAB a snare memory");
static uint8_t *lab_of(uint32_t v, uint32_t m)   /* (a drum's lab, its memory m: the SNARE's, the HAT's, the CLAP's) */
{
    return v == PV_HAT ? set2.hlab[m % PERC_MEMS] : v == PV_CLAP ? set2.clab[m % PERC_MEMS] : set2.slab[m % PERC_MEMS];
}
static uint8_t *lab_cur(uint32_t v) { return lab_of(v, set.pslot[v % 3u]); }
#define BC_TAG 0x80u                     /* (set2.bc[3]: the six schemes' numbers; untagged: a TEST's ten, bc_fix; bit 1:
                                          * the scheme made POLY's preset, 1 Dec 2026, pl_norm) */
#define bc_off (set2.bc[3] & 1u)
/* (1 Dec 2026, FLEXOR: "la taille par défaut de tous les patterns et presets de poly sera 32 steps pour faire
 * l'équivalent d'un break entier"): a POLY pattern never written (no step in any lane, every lane 16: a TEST's
 * zeros, or new) gets its lanes 32 long; one with steps keeps its lengths. Its LOOP and FX (plx) never written: as
 * long as its longest lane */
/* (2 Dec 2026, FLEXOR: "d'autres nombres de step que 16, 32 et 64, mais seulement en dessous de 16"): a lane's LENGTH
 * code: 0 16, 1 32, 2 64 (as saved before), 0x80 | n 1-15 steps */
static uint32_t pl_steps(uint32_t c) { return c & 0x80u ? ((c & 15u) ? c & 15u : 1u) : 16u << (c > 2u ? 2u : c); }
static uint8_t pl_code(uint32_t n) { return (uint8_t)(n >= 64u ? 2u : n >= 32u ? 1u : n >= 16u ? 0u : 0x80u | (n ? n : 1u)); }
static void pl_blank(pl_pat_t *p, plx_t *x)
{
    memset(p, 0, sizeof *p);
    memset(x, 0, sizeof *x);
    p->len[0] = p->len[1] = p->len[2] = 1u;
    p->gaps = 1u << 1;                   /* (PICK FOLLOW to start, 2 Dec 2026, FLEXOR: "j'aime bien le pick follow") */
    x->len[0] = x->len[1] = 1u;
    x->tag = PLX_TAG;
}
static void pl_norm(void)
{
    uint32_t i, l, j, any;
    for (i = 0; i < PL_PATS; i++) {
        pl_pat_t *p = &set2.pl[i];
        plx_t *x = &set2.plx[i];
        for (any = 0u, l = 0; l < 3u; l++)
            for (j = 0; j < 8u; j++)
                any |= p->st[l][j];
        if (!any && !p->len[0] && !p->len[1] && !p->len[2]) {
            p->len[0] = p->len[1] = p->len[2] = 1u;
            p->gaps |= 1u << 1;          /* (a new pattern: PICK FOLLOW) */
        }
        if (x->tag != PLX_TAG) {
            uint32_t m = pl_steps(p->len[0]) > pl_steps(p->len[1]) ? pl_steps(p->len[0]) : pl_steps(p->len[1]);
            memset(x, 0, sizeof *x);
            m = m > pl_steps(p->len[2]) ? m : pl_steps(p->len[2]);
            x->len[0] = x->len[1] = pl_code(m);
            x->tag = PLX_TAG;
        }
    }
}
#define BMX_TAG 0xB7u                    /* (5 Dec 2026, FLEXOR: "break mix tu peux mettre dans LFO ... tu peux enlever le
                                          * break mix des FX"): MIX › BRK MIX, the BMX key, in ptest's last six (bmx_*) */
#define bmx_b (set2.ptest + 13)
static void bmx_tag(void)
{
    if (set2.ptest[12] != BMX_TAG) {
        memset(set2.ptest + 11, 0, 6u);
        set2.ptest[12] = BMX_TAG;
    }
}
/* (5 Dec 2026, FLEXOR: "une fonction qui remplace ou invisibilise plus ou moins l'attaque du kick par un snare quand
 * c'en est un, pour faire comme du crossbreed et garder bien la tail du kick") MIX › CROSS: a kick that falls with a
 * snare slice of the break has its attack lowered by AMOUNT over LENGTH, back over RETURN, its tail as it was. In
 * ptest's first bytes (the 30 Nov TEST's, unread): [0] XB_TAG, [1] AMOUNT 0..20 (x 5 %, 0 OFF), [2] LENGTH, [3] RETURN
 * (XB_MS's places), [4] ON 0 SNARE, 1 SNARE + GHOST (the PERC role too), 2 ANY HIT (any slice the sequencer begins),
 * 3 BRK MIX (a snare slice while BREAK MIX is heard and its SNARE above 0 dB: ON KICK's snares on the kick's steps),
 * (28 Dec 2026, FLEXOR: "il faudrait aussi que les snares des drums puissent passer par le cross comme les snares du
 * break") 4 DRUM SN, the drums' snare, 5 BOTH SN, it and the break's */
#define XB_TAG 0xC8u
#define XB_N 15u
static const uint8_t XB_MS[XB_N] = {2u, 5u, 10u, 15u, 20u, 25u, 30u, 40u, 50u, 60u, 80u, 100u, 120u, 150u, 200u};
#define XB_ONS (LB_CUT_DRUMS ? 4u : 6u)  /* (5 Dec 2026, FLEXOR: "que le cross fonctionne avec le break mix ... sur les
                                          * snares concernés par le break mix"): 3 BRK MIX, a snare slice BREAK MIX raises */
static void xb_tag(void)
{
    if (set2.ptest[0] != XB_TAG) {
        set2.ptest[0] = XB_TAG;
        set2.ptest[1] = 0u;              /* (OFF) */
        set2.ptest[2] = 6u;              /* (30 ms) */
        set2.ptest[3] = 4u;              /* (20 ms) */
        set2.ptest[4] = 0u;              /* (SNARE) */
    }
}
static uint32_t xb_amt(void) { return MFX_NOCROSS ? 0u : set2.ptest[0] == XB_TAG && set2.ptest[1] <= 20u ? set2.ptest[1] : 0u; }
static uint32_t xb_len(void) { return set2.ptest[0] == XB_TAG && set2.ptest[2] < XB_N ? set2.ptest[2] : 6u; }
static uint32_t xb_ret(void) { return set2.ptest[0] == XB_TAG && set2.ptest[3] < XB_N ? set2.ptest[3] : 4u; }
static uint32_t xb_on(void) { return set2.ptest[0] == XB_TAG && set2.ptest[4] < XB_ONS ? set2.ptest[4] : 0u; }
#define DS_TAG 0xD0u                     /* (5 Dec 2026, FLEXOR: "que le snare soit affecté ou non par le duck par un
                                          * paramètre ... par une sélection plutôt que d'office"): MIX › DYNAMICS K4 D SPARE,
                                          * what the DUCK leaves out of the break: set2.ptest[5] DS_TAG | it; untagged OFF */
#define DSP_N 14u                        /* (20 Dec 2026, FLEXOR: "DUCK sur les basses seulement ... oui si c'est
                                          * paramètrable": past RAISED, LOW 63 .. LOW 400: only the break's lows under that
                                          * frequency ducked, its snares and hats whole; an older firmware reads them OFF) */
#define DSP_LOW 5u                       /* (the first LOW) */
static const char *const DSP_NAME[DSP_N] = {"OFF", "SNARE", "HAT", "SN+HAT", "RAISED", "LOW 63", "LOW 80", "LOW 100",
                                            "LOW 125", "LOW 160", "LOW 200", "LOW 250", "LOW 315", "LOW 400"};
static const uint16_t DSP_HZ[DSP_N - DSP_LOW] = {63u, 80u, 100u, 125u, 160u, 200u, 250u, 315u, 400u};
static const float DSP_LG[DSP_N - DSP_LOW] = {0.004488020f, 0.005699096f, 0.007123913f, 0.008904976f, 0.011398562f,
                                              0.014248550f, 0.017811365f, 0.022443715f, 0.028502886f};   /* (tan(pi f /
                                          * 44100): the split's low-pass, a TPT state-variable filter) */
#define PLV_TAG 0xE0u                    /* (6 Dec 2026, FLEXOR: "la vue 16/32 de BRK SEQ dans SYSTEM › DISPLAY"): set2.ptest[6]
                                          * PLV_TAG | 1 BRK SEQ's grid one bar of 16 across the screen; else (untagged) two
                                          * bars side by side, 32 */
static int pl_v16(void) { return (set2.ptest[6] & 0xE1u) == (PLV_TAG | 1u); }
#define KKV_N 3u                         /* (19 Dec 2026, FLEXOR: "sur l'onglet Kicks ... la waveform défilante ... un mode
                                          * où ... en haut, la waveform statique devient la waveform défilante. Et ... un mode
                                          * où j'ai juste la waveform défilante"): HOME › KICKS's view, SYSTEM › DISPLAY's
                                          * ALGORITHM: 0 TILES (the keys' tiles under the break's wave, as before), 1 TOP
                                          * (the scrolling wave on top, larger, the tiles smaller under it), 2 SCROLL (the
                                          * scrolling wave alone, the key playing's tile over it); set2.ptest[6] bits 1-2
                                          * beside BRK SEQ's 16 (bit 0), PLV_TAG; untagged TILES. An older firmware reads
                                          * its BRK SEQ view 32 while a KICKS view is set */
static const char *const KKV_NAME[KKV_N] = {"TILES", "TOP", "SCROLL"};
static uint32_t kkv_view(void)
{
    uint32_t v = (uint32_t)set2.ptest[6] >> 1 & 3u;
    return (set2.ptest[6] & 0xE0u) == PLV_TAG && v < KKV_N ? v : 0u;
}
static void kkv_put(uint32_t v16, uint32_t v)   /* (BRK SEQ's 16 and the KICKS view, both kept) */
{
    set2.ptest[6] = (uint8_t)(PLV_TAG | (v16 ? 1u : 0u) | v << 1);
}
static uint32_t dspare(void) { return (set2.ptest[5] & 0xF0u) == DS_TAG && (set2.ptest[5] & 15u) < DSP_N ? set2.ptest[5] & 15u : 0u; }
static void set2_defaults(void)
{
    uint8_t t0 = set2.ltok[0], t1 = set2.ltok[1];   /* (the mark kept: RESET ALL is still LOAF BREAKER's) */
    memset(&set2, 0, sizeof set2);
    set2.ltok[0] = t0;
    set2.ltok[1] = t1;
    set2.magic = S2_MAGIC;
    set2.bc[3] = BC_TAG | 2u;
    set2.plpk = 1u;                      /* (the presets' PICK: FOLLOW to start) */
    bmx_tag();
    xb_tag();
    pl_norm();
#if LB_AG
    set2.agm = AG_SET;
    ag_came = 1u;
#endif
}
static void bc_fix(void)                 /* (29 Nov 2026: DRILL, VENETIAN 7, TAPE STOP, EVENT 128 gone, FLEXOR) */
{
    static const uint8_t R[11] = {0u, 1u, 2u, 0u, 0u, 3u, 4u, 0u, 5u, 6u, 0u};
    if (set2.bc[3] & BC_TAG)
        return;
    set2.bc[0] = set2.bc[0] <= 10u ? R[set2.bc[0]] : 0u;
    set2.bc[3] = BC_TAG;
}
volatile unsigned char app_spk_cut;     /* the speaker cut now (APP_GAIN 0, USB audio full): spk_poll */
#define SPK_MODES 3u
static const char *const SPK_NAME[SPK_MODES] = {"ON", "USB OFF", "OFF"};
static int usb_pc(void)                  /* a computer connected and awake */
{
#if defined(PLAT_HOST)
    return plat_usb_session() != 0u;     /* (the simulator's "usb unplug" / "usb plug") */
#else
    return plat_battery() == 4;          /* (the bus configured and not suspended: unplugged, it is suspended) */
#endif
}
/* the speaker (0.9.98, a player's ask: recording on a computer over USB, the FM-1's speaker played too): cut by
 * MASTER's gain at 0 for the FM-1's own output, the USB audio taken at full level before it (plat_usb_audio_full),
 * app_render putting MASTER on the USB itself, so the recording's level never moves. The headphones plugged in: never
 * cut (the speaker mutes itself then). The order keeps every block's USB level right: cut before full, full off
 * before the cut ends. Main loop */
static void spk_poll(void)
{
#if MFX_NOSPK
    return;
#endif
    uint32_t m = set2.spk % SPK_MODES;
    int want = m && plat_headphones() != 1 && (m == 2u || usb_pc());
#if LB_BIG
    want = 0;                            /* (the VST: no speaker) */
#endif
    if (want == (int)app_spk_cut)
        return;
    if (want) {
        app_spk_cut = 1u;
        plat_usb_audio_full(1);
    } else {
        plat_usb_audio_full(0);
        app_spk_cut = 0u;
    }
}
static uint32_t oh_dec(void) { return set2.ohd ? (set2.ohd - 1u > 100u ? 100u : set2.ohd - 1u) : 68u; }
static uint32_t oh_lvl(void) { return set2.ohl ? (set2.ohl - 1u > 100u ? 100u : set2.ohl - 1u) : 92u; }
static kick_t *kmem_at(uint32_t n);     /* (the kick memory n, 0..19, wherever it is kept: below) */
static int8_t *ksmem_at(uint32_t n);
static kick_lab_t *klmem_at(uint32_t n);
static void km2_lab_clear(void);
static uint8_t klab_solo;                /* STACK's SOLO (not saved): 0 both, 1 the attack, 2 the tail */
/* LOAF BREAKER (0.9.45, FLEXOR's Kick Lab 2): each kick's TOK and TAIL GATE (kick.h kick_x2_t), KICK 1..20, their own
 * store object (OBJ_KX2: the KICK LAB's object kept as it was, so no save is lost); the kick playing's is its memory's
 * (kx2_now()). A save before them: all 0, every kick as it sounded */
#define KX2_MAGIC 0x3258324Bu            /* "K2X2" */
#if LB_BIG                               /* (LOAF BREAKER's VST: every break of the library its white keys and split; a
                                          * split's break B in 8 bits: sp 16-bit, bit 15 on, bits 8-9 the bars) */
#define WK_NB 192u                       /* (15 Dec 2026: 128 until then, the library past it; the saves of 128 read
                                          * through kx2_load / kfxm_load's old layout) */
#define WK_OLD 128u
typedef uint16_t sp_t;
#define SP_ON 0x8000u
#define SP_BMASK 255u
#define SP_BARS 8u
#else
#define WK_NB 24u
typedef uint8_t sp_t;
#define SP_ON 0x80u
#define SP_BMASK 31u                     /* (break B + 1) */
#define SP_BARS 5u                       /* (bit SP_BARS A's second bar, the next B's) */
#endif
typedef struct {                         /* (18 Dec 2026) a KICK KEYS bank: keys 1-15's rhythms, a bit a 16th of the bar;
                                          * tri a bit a key, its 8th-note triplets (TRI's roll) instead; key 16's TIMING |
                                          * REPEAT << 2 and PITCH + 12, as kx2.rsv[K16_RSV + 1, + 2] */
    uint16_t m[15];
    uint16_t tri;
    uint8_t k16[2];
} kk_bank_t;
typedef struct {
    uint32_t magic;
    kick_x2_t m[KICK_MEMS];
    /* (appended, 0.9.49, FLEXOR: the SEL layer, in this object for the room the settings no longer have; a 0.9.45-48
     * save, shorter: none. selk: each black key's function pressed with SEL held or locked, 1 + BKF_*, 0 its own;
     * rsv: the room kept for SEL + the white keys, later) */
    uint8_t selk[11];
    uint8_t rsv[53];
    /* (appended, 0.9.54, FLEXOR: the 16 KITS, ARP › KITS, SEL + a white key KIT n: each a kick, a break, a tempo and a
     * pattern to go to at once; 0 in a field: KEEP, as it is. A shorter save: all KEEP. Their tempo in rsv[32 + n], a
     * whole BPM - 49 (50..300), for the pool's margin) */
    uint8_t sp_tag, split, split_b, split_bars;   /* (0.9.71, FLEXOR, from CHOPPAH 1.5: the split, HOME › SPLIT;
                                          * valid with SP_TAG, KITS' bytes before: split on, break B + 1 (0: the one
                                          * after A), bit 0 A's second bar, bit 1 B's) */
    sp_t sp[WK_NB];                      /* (0.9.71, FLEXOR: "chaque break a un split indépendant en mémoire": break A's
                                          * own split, A 0..23 (WK_NB), valid with SP_TAG2: bit 7 on, bits 0-4 break B + 1
                                          * (0: the one after A), bit 5 A's second bar, bit 6 B's; 0 never set. sp_tag
                                          * SP_TAG (0x5B) and split / split_b / split_bars: the one split for all of
                                          * 0.9.71's release, read once into the break it was saved on) */
    uint8_t ch_tag, chaos[4];            /* (0.9.75, FLEXOR: HOME › CHAOS, valid with CH_TAG: AMOUNT 0..100, MATH 0 or
                                          * 3 5 7 11 13, ROLLS 0..100, SEED 0..99; untagged: all 0, the break as it is) */
    uint8_t ch_sw;                       /* (0.9.76, FLEXOR: the CHS black key's switch, CH_SW | 1 off; anything else
                                          * on: a KITS byte before) */
    uint8_t rsv4[14];                    /* (the rest of the KITS' bytes, 0.9.54-0.9.70: unused) */
    uint8_t selrec;                      /* (appended, 0.9.70-0.9.92: the REC key's SEL function, unread since; 0
                                          * none; a shorter save: none) */
    uint8_t rsv3;
    uint16_t wk[WK_NB + 1u][BRK_KEYS];           /* (appended, 0.9.71, FLEXOR: "que les réglages des white keys restent sur les
                                          * breaks": each break's white keys, LENGTH, PITCH, MODE, DECAY (wk_pack), break
                                          * 0..23 (WK_NB); a shorter save: every break as the keys were saved) */
    uint16_t wks[WK_NB][BRK_KEYS];          /* (appended, 0.9.71, FLEXOR: each break's split its own white keys, as wk; wk's
                                          * row 24, the one split's of 0.9.71's release, unused since; a shorter save:
                                          * every split's as that row) */
    uint8_t px_tag, px_rsv[3];           /* (appended, 0.9.82, FLEXOR: PX_TAG, each kick's PRE EQ and SUB SPLIT valid; px_rsv[0..1],
                                          * 25 Dec 2026: YOURS's two effects while LAYOUT is FLEXOR's, ui/ovl.c FLAY_PTAG; [2] free) */
    kick_px_t px[KICK_MEMS];             /* (each kick's PRE EQ and SUB SPLIT, kick.h; a shorter save or untagged: all 0,
                                          * every kick as it sounded) */
    uint8_t kkb_tag, kkb_sel, kkb_rsv[2];   /* (appended, 18 Dec 2026, FLEXOR: "créer les patterns des kick white keys
                                          * ... les patterns des 15 white keys + le play kick et choisir parmi 4 banques
                                          * modifiables + celle de base"): HOME › KICKS's banks, valid with KKB_TAG;
                                          * kkb_sel the one played, 0 BASE (app.c KR_MASK, key 16 its rsv[K16_RSV]), 1..4
                                          * kkb[]; a shorter save or untagged: BASE, the banks made from it (kkb_fix) */
    kk_bank_t kkb[4];
} kx2_t;
#define PX_TAG 0x82u
#define KIT_BPM0 32u                     /* (rsv[32..47]: the kits' tempo; rsv[0..31] SEL WHITE's) */
#define HK4_RSV 0u                       /* (rsv[0]: HOME's K4, HK4_TAG | its function: ui/selk.c home_k4) */
#define HK4_TAG 0xA0u
#define K16_RSV 29u                      /* (rsv[29..31]: HOME › KICKS's key 16, 18 Dec 2026; below its comment) */
#define K16_TAG 0xB6u
static kx2_t kx2 PLAT_POOL;
#if LB_BIG
/* (the VST: kx2 over several store objects, PLAT_STORE_MAX bytes each, the last one shorter) */
static const int KX2_OBJ[] = {OBJ_KX2, OBJ_KX2B, OBJ_KX2C, OBJ_KX2D};
_Static_assert(sizeof(kx2_t) <= sizeof KX2_OBJ / sizeof KX2_OBJ[0] * PLAT_STORE_MAX, "kx2 fits its objects");
static int kx2_save(void)
{
    uint32_t o = 0, i;
    for (i = 0; o < sizeof kx2; i++, o += PLAT_STORE_MAX) {
        uint32_t m = sizeof kx2 - o < PLAT_STORE_MAX ? (uint32_t)(sizeof kx2 - o) : PLAT_STORE_MAX;
        if (plat_store_save(KX2_OBJ[i], (const uint8_t *)&kx2 + o, m) != 0)
            return -1;
    }
    return 0;
}
static int kx2_size(void)
{
    int n = 0, z;
    uint32_t i;
    for (i = 0; i < sizeof KX2_OBJ / sizeof KX2_OBJ[0]; i++) {
        z = lbs_size(KX2_OBJ[i]);
        if (z <= 0)
            break;
        n += z;
        if (z < (int)PLAT_STORE_MAX)
            break;
    }
    return n;
}
/* (15 Dec 2026: the library past 128 breaks, WK_NB 192. A save of the VST's before then, WK_OLD breaks, has every
 * field after sp[] lower: read into lb_old, then each part to its place now; returns the length it stands for in the
 * new layout, so the checks after it read it as they did. The breaks past WK_OLD: their keys as wk_fill's, no split) */
static uint16_t wk_pack(const brk_keyset_t *k);
typedef struct { uint32_t o, n, len; } lb_seg_t;   /* (old offset, new offset, bytes) */
static uint8_t lb_old[16u * 3840u];
static uint32_t lb_remap(uint8_t *dst, const lb_seg_t *g, uint32_t ng, uint32_t n)
{
    uint32_t i, r = 0;
    for (i = 0; i < ng; i++) {
        uint32_t m = n > g[i].o ? n - g[i].o : 0u;
        if (m > g[i].len)
            m = g[i].len;
        if (!m)
            break;
        memcpy(dst + g[i].n, lb_old + g[i].o, m);
        r = g[i].n + m;
    }
    return r;
}
#define KX2_ROW ((uint32_t)sizeof kx2.wk[0])
#define KX2_GROW ((WK_NB - WK_OLD) * ((uint32_t)sizeof(sp_t) + 2u * KX2_ROW))
static int kx2_load(uint32_t n)
{
    uint32_t o = 0, i, r, b, k;
    for (i = 0; o < n; i++, o += PLAT_STORE_MAX) {
        uint32_t m = n - o < PLAT_STORE_MAX ? n - o : PLAT_STORE_MAX;
        if (lbs_load(KX2_OBJ[i], (n == sizeof kx2 ? (uint8_t *)&kx2 : lb_old) + o, m) != (int)m)
            return -1;
    }
    if (n == sizeof kx2)
        return (int)n;
    {
        const uint32_t SP = (uint32_t)offsetof(kx2_t, sp), CH = (uint32_t)offsetof(kx2_t, ch_tag),
                       WK = (uint32_t)offsetof(kx2_t, wk), WS = (uint32_t)offsetof(kx2_t, wks),
                       PX = (uint32_t)offsetof(kx2_t, px_tag), MID = WK - CH, OW = SP + WK_OLD * (uint32_t)sizeof(sp_t) + MID;
        const lb_seg_t g[] = {
            {0, 0, SP}, {SP, SP, WK_OLD * (uint32_t)sizeof(sp_t)}, {SP + WK_OLD * (uint32_t)sizeof(sp_t), CH, MID},
            {OW, WK, WK_OLD * KX2_ROW}, {OW + WK_OLD * KX2_ROW, WK + WK_NB * KX2_ROW, KX2_ROW},
            {OW + (WK_OLD + 1u) * KX2_ROW, WS, WK_OLD * KX2_ROW},
            {OW + (2u * WK_OLD + 1u) * KX2_ROW, PX, (uint32_t)sizeof kx2 - PX}};
        _Static_assert(sizeof(kx2_t) <= sizeof lb_old, "an old kx2 fits lb_old");
        if (n > sizeof kx2)
            return -1;
        if (n > sizeof kx2 - KX2_GROW) { /* (25 Dec 2026: a save of the VST 0.9.134 .. 0.9.136, WK_NB breaks already, from before KICK KEYS' banks:
                                          * its fields in their places, only shorter; it was refused, every break's keys and kick's LAB lost) */
            memcpy(&kx2, lb_old, n);
            return (int)n;
        }
        memset(kx2.sp + WK_OLD, 0, (WK_NB - WK_OLD) * sizeof(sp_t));
        r = lb_remap((uint8_t *)&kx2, g, sizeof g / sizeof g[0], n);
        for (b = WK_OLD; b < WK_NB; b++)
            for (k = 0; k < BRK_KEYS; k++)
                kx2.wk[b][k] = kx2.wks[b][k] = wk_pack(&set.keys[k]);
        return (int)r;
    }
}
#else
#define kx2_save() plat_store_save(OBJ_KX2, &kx2, sizeof kx2)
#define kx2_size() lbs_size(OBJ_KX2)
#define kx2_load(n) lbs_load(OBJ_KX2, &kx2, (n))
#endif
static kick_x2_t *kx2_at(uint32_t k) { return &kx2.m[k % KICK_MEMS]; }
static __attribute__((noinline)) kick_x2_t *kx2_now(void) { return kx2_at(ks_now()); }
static kick_px_t *kpx_at(uint32_t k) { return &kx2.px[k % KICK_MEMS]; }   /* (0.9.82: its PRE EQ, SUB SPLIT) */
static __attribute__((noinline)) kick_px_t *kpx_now(void) { return kpx_at(ks_now()); }
/* LOAF BREAKER (0.9.71, FLEXOR: each break its own white keys, "afin de mieux chopper"): set.keys holds the break
 * playing's (wk_brk), the others in kx2.wk, packed: LENGTH bits 0-3, DECAY 4-7, MODE 8-9, PITCH + 12 10-14, bit 15 set.
 * A break change stores the keys into their break and reads the next one's (wk_follow); SAVE keeps them all (OBJ_KX2) */
#define WK_SPLIT WK_NB                   /* (wk's last row: the one split's keys of 0.9.71's release; then wks) */
#define WK_ROWS (WK_SPLIT + 1u + WK_NB)  /* (a row: 0..23 a break's keys, 25..48 its split's; 24 not a break's: since 26 Dec 2026 the CUSTOM
                                          * BLACK keeps ARP's second sixteen there, ui/ovl2.c, in words without WK_SET) */
#define WK_SET 0x8000u
#define CH_TAG 0xC4u                     /* (0.9.75: CHAOS's bytes set) */
#define CH_SW 0xE0u                      /* (0.9.76: the CHS key's switch, bit 0 off) */
#define chaos_off (kx2.ch_sw == (CH_SW | 1u))
static int pl_empty(const pl_pat_t *p, const plx_t *x)   /* (a POLY pattern with no step in what its lanes play; 18 Dec
                                          * 2026: a lane's steps a byte at a time, the last byte's within its length, as
                                          * they were a bit at a time: the header asks every frame) */
{
    uint32_t l, i, n;
    for (l = 0; l < 4u; l++) {
        const uint8_t *b = l < 3u ? p->st[l] : x->l;
        n = pl_steps(l < 3u ? p->len[l] : x->len[0]);
        for (i = 0; i < n >> 3; i++)
            if (b[i])
                return 0;
        if (n & 7u && b[i] & ((1u << (n & 7u)) - 1u))
            return 0;
    }
    n = pl_steps(x->len[1]);
    for (i = 0; i < n; i++)
        if (x->fx[i])
            return 0;
    return 1;
}
#define poly_off (set2.pl_off & 1u)
#define pl_free (set2.pl_off & 4u)       /* (BRK SEQ, MIX, LINK: what plays stays, whatever pattern comes, and a pick is no pattern's own) */
/* (1 Dec 2026, FLEXOR: "garder une forme de presets dans le poly, c'est vachement important d'avoir des presets fournis
 * ... après avoir scrollé dans les 16 patterns ... comme une roue, ça revient à son point de départ"): POLY's built-in
 * patterns, after P1-P16 on PRESETS' wheel (set2.pl_cur 16 ..). Each lane 32 steps, a bit a step, bars 1 and 2; played from a
 * RAM copy (pl_scr: edits heard, kept by MIX's COPY into a pattern of one's own, CLEAR puts the preset back). Then
 * (FLEXOR: "que la fonction schemes soit retirée et adaptée au séquenceur plutôt qu'il y ait deux schemes") SHRED's
 * fourteen schemes, read from the engine's own tables (brk_bcore_scheme): 64 steps, their G a SNARE step cut short */
#define PL_NPRE 12u
#define PL_NSCH 14u                      /* (BRK_BC_SCHEMES) */
static const struct {                    /* (28 Dec 2026, for room: 12 B a preset) */
    const char *name;
    uint16_t m[3], r;                    /* KICK, SNARE, HAT (step 1 bit 0); r: SNARE's rate, HAT's << 3, vary << 6, bar 2 << 10: 0 bar 1 again, or
                                          * PL_PRE2's line, from 1 */
} PL_PRE[PL_NPRE] = {
    {"AMEN", {0x0C05u, 0x9290u, 0x5555u}, 1u << 10},
    {"TWO STEP", {0x0401u, 0x1010u, 0x5555u}, 0u},
    {"JUNGLE", {0x0401u, 0x1010u, 0xFFFFu}, 4u << 6 | 2u << 10},
    {"BREAKBEAT", {0x0509u, 0x1010u, 0x5555u}, 0u},
    {"HALFTIME", {0x0809u, 0x0100u, 0x1111u}, 0u},
    {"GABBER", {0x1111u, 0x1010u, 0x4444u}, 0u},
    {"3:3:2", {0x4949u, 0x1010u, 0x4444u}, 0u},
    {"STUTTER", {0x0101u, 0xF010u, 0x5555u}, 3u},
    {"TRIPLETS", {0x0401u, 0x4444u, 0x5555u}, 7u},
    {"BROKEN", {0x0441u, 0x9010u, 0x4884u}, 6u << 6},
    {"DRILL", {0x0401u, 0x1010u, 0xFFFFu}, 3u << 3 | 3u << 6},
    {"ROLLER", {0x0401u, 0x1010u, 0xFFFFu}, 8u << 6},
};
static const uint16_t PL_PRE2[2][3] = {{0x0405u, 0x4290u, 0u}, {0x0409u, 0x5090u, 0u}};   /* (AMEN, JUNGLE; 0: bar 1 again) */
static const char *const PL_SCH_NAME[PL_NSCH] = {"AMEN CUT", "RUSH", "ODD 5/8", "REVERSE", "HALF DOUBLE",
                                                 "STUTTER 2", "HARD CUT", "SKIPPY", "FLIP", "STABS", "DOUBLE",
                                                 "PITCH JUMP", "KICK PUSH", "SNARE SPRAY"};
_Static_assert(PL_NSCH == BRK_BC_SCHEMES, "a POLY preset a scheme");
/* (3 Dec 2026, FLEXOR: "rajoute des presets de sequence de break et de schemes ... des choses simples et efficaces, des
 * classiques"): more presets, saved after the schemes (set2.pl_cur 42 ..: the codes before never move) but met on the
 * wheel right after the first twelve (PL_ORD). Six grooves, then eight with an FX row (a fill, a roll, a tape stop on the
 * break's last beats); each bar written out (0 an empty bar), 32 steps, their FX row 32 steps: `fx` up to three runs
 * {from step, to step (1-32), every, token}: brk.h brk_poly_fx's bytes */
#define PL_NNEW 14u
static const struct {
    const char *name;
    uint16_t m[3][2];                    /* KICK, SNARE, HAT: bar 1, bar 2 (step 1 bit 0) */
    uint8_t vary;
    uint8_t fx[3][4];
} PL_NEW[PL_NNEW] = {
    {"BOOM BAP", {{0x0481u, 0x0481u}, {0x1010u, 0x1010u}, {0x5555u, 0x5555u}}, 0u, {{0}}},
    {"FOUR FLOOR", {{0x1111u, 0x1111u}, {0x1010u, 0x1010u}, {0x4444u, 0x4444u}}, 0u, {{0}}},
    {"DEMBOW", {{0x1111u, 0x1111u}, {0x4848u, 0x4848u}, {0x5555u, 0x5555u}}, 0u, {{0}}},
    {"FOOTWORK", {{0x1249u, 0x1249u}, {0x0100u, 0x1100u}, {0x4444u, 0x4444u}}, 0u, {{0}}},
    {"SPEEDCORE", {{0x5555u, 0x5555u}, {0x1010u, 0x1010u}, {0xFFFFu, 0xFFFFu}}, 0u, {{0}}},
    {"BREAKCORE", {{0x0549u, 0x0105u}, {0xD010u, 0xF090u}, {0xFFFFu, 0xFFFFu}}, 6u, {{0}}},
    {"END ROLL", {{0x0C05u, 0x0405u}, {0x9290u, 0x4290u}, {0x5555u, 0x5555u}}, 0u, {{29, 32, 1, 8u << 3}}},
    {"REV END", {{0x0401u, 0x0401u}, {0x1010u, 0x1010u}, {0x5555u, 0x5555u}}, 0u, {{29, 32, 1, 0x80u}}},
    {"TAPE END", {{0x0509u, 0x0509u}, {0x1010u, 0x1010u}, {0x5555u, 0x5555u}}, 0u, {{29, 29, 1, 7u}}},
    {"SNARE BUILD", {{0x0401u, 0x0001u}, {0x1010u, 0xFFFFu}, {0x5555u, 0u}}, 0u, {{17, 32, 1, 10u << 3}}},
    {"CHOPPED", {{0x0C05u, 0x0405u}, {0x9290u, 0x4290u}, {0x5555u, 0x5555u}}, 0u, {{18, 32, 2, 6u}}},
    {"OCT JUMP", {{0x0509u, 0x0509u}, {0x1010u, 0x1010u}, {0x5555u, 0x5555u}}, 0u,
     {{13, 16, 1, 14u << 3}, {29, 32, 1, 13u << 3}}},
    {"DIVE OUT", {{0x0401u, 0x0409u}, {0x1010u, 0x5090u}, {0xFFFFu, 0xFFFFu}}, 0u, {{25, 32, 1, 12u << 3}}},
    {"STUTTER END", {{0x0C05u, 0x0405u}, {0x9290u, 0x4290u}, {0x5555u, 0x5555u}}, 0u,
     {{25, 28, 1, 6u << 3}, {29, 32, 1, 9u << 3}}},
};
#define PL_WHEEL (PL_PATS + PL_NPRE + PL_NSCH + PL_NNEW)   /* (every code: P1-P16, the presets, the schemes, the new) */
/* (24 Dec 2026) THE BREAK, first on that wheel: the break as it was recorded, no BRK SEQ, while the pattern that has it is in. A code of its own:
 * PL_THEBREAK in RAM, 0xFF in a pattern's byte (pl_own_put). pl_bare: 1 it is in; 3 it is, and the BSQ key has the BRK SEQ pattern of before it
 * heard over it, until pressed again (pl_key); 0 set2.pl_cur plays. Never the BSQ key's switch, pl_off's bit 0; SAVE notes it in bit 1 */
#define PL_THEBREAK 0xFEu
#define PL_SAME 0xFFu                    /* (none: what plays goes on; none asked, in pl_next and drop_ppick) */
static uint8_t pl_bare;
static uint32_t pl_in(void) { return pl_bare == 1u ? PL_THEBREAK : set2.pl_cur % PL_WHEEL; }   /* (the one in now) */
/* the wheel's place p (PRESETS' round) as a code, and back. The ready ones first, the player's own after them (26 Dec 2026, FLEXOR: "qu'on arrive
 * d'abord sur les patterns déjà préétablis ... et ensuite ... sur les patterns en eux-mêmes"): the first presets, the new ones, the schemes, then
 * BP1-BP16. A save holds codes: no pattern changes */
static uint32_t pl_ord(uint32_t p)
{
    p = p % PL_WHEEL + PL_PATS;
    if (p >= PL_WHEEL)
        return p - PL_WHEEL;
    return p < PL_PATS + PL_NPRE ? p : p < PL_PATS + PL_NPRE + PL_NNEW ? p + PL_NSCH : p - PL_NNEW;
}
static uint32_t pl_pos(uint32_t c)
{
    c %= PL_WHEEL;
    if (c < PL_PATS)
        return c + PL_WHEEL - PL_PATS;
    return (c < PL_PATS + PL_NPRE ? c : c < PL_PATS + PL_NPRE + PL_NSCH ? c + PL_NNEW : c - PL_NSCH) - PL_PATS;
}
/* (8 Dec 2026, FLEXOR: "dans les patterns sélectionnables, ça va aller de 1 jusqu'à 64 ... et après, il y aura les C1,
 * C2 jusqu'à C8 ... une grande roue ... des chains de break pattern ... B1 jusqu'à B8"): the chains SONG › CHAIN and BRK
 * CHAIN write (set2.chn, kfxm.bchn: 8 chains of 8 places, 1 + a pattern or a BRK SEQ code), played when picked on their
 * wheel: PRESETS' patterns P1-P64 then C1-C8, BRK SEQ's patterns and presets then B1-B8. ch_* the patterns' chain
 * (seq.c chain_pick, track.c chain_poll, main.c's pattern switch), bch_* BRK SEQ's (global.c bchain_pick, poly_frame);
 * _run the chain playing (-1 none), _pend the one picked waiting for its first to come in, _pos its place */
static int8_t ch_run = -1, ch_pend = -1, ch_pos, ch_nrow = -1;
static int32_t ch_seen = -1, ch_next = -1;
static uint8_t ch_rnd, ch_home, ch_end; /* PROTOTYPE (THEN): the chain's rounds done, the chain picked, its last step seen */
static int8_t ch_nrun = -1, ch_dc = -1;  /* (the next place's chain; the drop's) */
static uint8_t ch_adv;                   /* (the pattern switch brought the chain's own next) */
static uint32_t ch_at = 0xFFFFFFFFu;     /* (the last step of a pattern, on which the one after it came in: one change
                                          * a pattern's end) */
#define CH_STEP(s) ((s).play_pos | (uint32_t)(s).resets << 16)   /* (24 Dec 2026: a step and its run, a PLAY, HOME + PLAY
                                          * or a MIDI Start since the last: a chain left on its place 2 then played
                                          * its first place twice, the change asked on the same step the run before) */
static int8_t bch_run = -1, bch_pend = -1, bch_pos, bch_nrow = -1;
static uint8_t bch_bars, bch_arm;
static uint16_t bch_at = 0xFFFFu;
static int32_t chain_after(const uint8_t (*t)[8], uint32_t c, uint32_t r)   /* chain c's next place with something after
                                          * r, round (r 7: its first); -1 none */
{
    uint32_t k;
    for (k = 1u; k <= 8u; k++)
        if (t[c & 7u][(r + k) & 7u])
            return (int32_t)((r + k) & 7u);
    return -1;
}
static void chain_name(char *t, int brk, uint32_t c) { t[0] = brk ? 'B' : 'C'; t[1] = (char)('1' + (c & 7u)); t[2] = 0; }
static pl_pat_t pl_scr;                  /* (the preset playing, as edited) */
static plx_t plx_scr;
static uint8_t pl_scr_at = 0xFFu;        /* (the preset it is, 0xFF none: loaded again) */
static void pl_bit(uint8_t *b, uint32_t s) { b[s >> 3 & 7u] |= (uint8_t)(1u << (s & 7u)); }
static void pl_pre_load(pl_pat_t *p, plx_t *x, uint32_t i)
{
    uint32_t l, s, r;
    pl_blank(p, x);
    if (i >= PL_NPRE + PL_NSCH) {        /* (3 Dec 2026: the new ones, each bar as written, an FX row's runs) */
        i -= PL_NPRE + PL_NSCH;
        if (i >= PL_NNEW)
            return;
        for (l = 0; l < 3u; l++)
            for (s = 0; s < 32u; s++)
                if (PL_NEW[i].m[l][s >> 4] >> (s & 15u) & 1u)
                    pl_bit(p->st[l], s);
        p->vary = PL_NEW[i].vary;
        for (r = 0; r < 3u; r++)
            for (s = PL_NEW[i].fx[r][0]; s && s <= PL_NEW[i].fx[r][1] && s <= 32u; s += PL_NEW[i].fx[r][2] ? PL_NEW[i].fx[r][2] : 1u)
                x->fx[s - 1u] = PL_NEW[i].fx[r][3];
        return;
    }
    if (i >= PL_NPRE) {                  /* (a scheme: its 64 16ths, each a token, brk.h) */
        for (l = 0; l < 3u; l++)
            p->len[l] = 2u;
        x->len[0] = x->len[1] = 2u;
        for (s = 0; s < 64u; s++) {
            uint32_t t = brk_bcore_scheme(i - PL_NPRE, s), k = t & 7u, f = t & 0xF8u;
            if (k >= 1u && k <= 3u)
                pl_bit(p->st[k - 1u], s);
            else if (k == 4u) {          /* (G, the ghost: a SNARE step cut short) */
                pl_bit(p->st[1], s);
                f = f ? f : 15u << 3;
            } else if (k == 5u)
                pl_bit(x->l, s);
            else if (k >= 6u)
                f |= k;                  /* (REST, STOP) */
            x->fx[s] = (uint8_t)f;
        }
        return;
    }
    r = PL_PRE[i].r;
    for (l = 0; l < 3u; l++) {
        uint32_t w = PL_PRE[i].m[l], v = r >> 10 ? PL_PRE2[(r >> 10) - 1u][l] : 0u;
        w |= (v ? v : w) << 16;
        p->st[l][0] = (uint8_t)w;
        p->st[l][1] = (uint8_t)(w >> 8);
        p->st[l][2] = (uint8_t)(w >> 16);
        p->st[l][3] = (uint8_t)(w >> 24);
        p->rate[l] = l ? (uint8_t)(r >> (l * 3u - 3u) & 7u) : 0u;   /* (32 steps, a whole break: pl_blank's) */
    }
    p->vary = (uint8_t)(r >> 6 & 15u);
    p->gaps = 0u;
}
static pl_pat_t *pl_now(void)            /* (what is in; THE BREAK: past the last preset, an empty one, on FOLLOW) */
{
    uint32_t c = pl_in();
    if (c < PL_PATS)
        return &set2.pl[c];
    if (pl_scr_at != c) {
        pl_pre_load(&pl_scr, &plx_scr, c - PL_PATS);
        pl_scr_at = (uint8_t)c;
    }
    return &pl_scr;
}
static plx_t *plx_now(void)
{
    uint32_t c = pl_in();
    if (c < PL_PATS)
        return &set2.plx[c];
    pl_now();
    return &plx_scr;
}
#define poly_now (pl_now())
#define polyx_now (plx_now())
#define pl_is_pre (pl_in() - PL_PATS < PL_WHEEL - PL_PATS)   /* (a ready one: THE BREAK isn't) */
static int poly_heard(void) { return !poly_off && !pl_empty(poly_now, polyx_now); }
static uint32_t pl_pick(void)            /* (2 Dec 2026) BRK SEQ's PICK: a preset's the presets' one, BP1-BP16 each its own */
{
    uint32_t v = pl_is_pre ? set2.plpk : (uint32_t)(poly_now->gaps >> 1 & 3u);
    return v < BRK_PL_PICKS ? v : 0u;
}
static void pl_pick_put(uint32_t v)
{
    v %= BRK_PL_PICKS;
    if (pl_is_pre)
        set2.plpk = (uint8_t)v;
    else
        poly_now->gaps = (uint8_t)((poly_now->gaps & ~6u) | v << 1);
}
static void poly_push(void)             /* (1 Dec 2026: HOME › POLY's pattern playing to the engine, brk.h brk_poly) */
{
    const pl_pat_t *p = poly_now;
    const plx_t *x = polyx_now;
    uint32_t l;
    for (l = 0; l < 4u; l++) {
        const uint8_t *b = l < 3u ? p->st[l] : x->l;
        uint32_t n = pl_steps(l < 3u ? p->len[l] : x->len[0]), r = l < 3u ? p->rate[l] : x->rate;
        brk_poly(l, n | (r % BRK_PL_RATES) << 8);
        brk_poly_steps(l, 0u, (uint32_t)b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24);
        brk_poly_steps(l, 1u, (uint32_t)b[4] | (uint32_t)b[5] << 8 | (uint32_t)b[6] << 16 | (uint32_t)b[7] << 24);
    }
    brk_poly(4u, pl_steps(x->len[1]));
    for (l = 0; l < 16u; l++)
        brk_poly_fx(l, (uint32_t)x->fx[4u * l] | (uint32_t)x->fx[4u * l + 1u] << 8 | (uint32_t)x->fx[4u * l + 2u] << 16 |
                       (uint32_t)x->fx[4u * l + 3u] << 24);
    brk_poly_mix((uint32_t)!poly_off | (uint32_t)(p->gaps & 1u) << 1 | pl_pick() << 2 |
                 (uint32_t)(p->vary > 20u ? 100u : p->vary * 5u) << 8);
}
static void pl_set(uint32_t c)           /* (BRK SEQ's pattern c in, a code of the wheel, or THE BREAK) */
{
    static uint8_t heard;                /* (28 Dec 2026: 1 + the last one in with a step in it: what the BSQ key has over THE BREAK, never an empty BP
                                          * the wheel went by on its way there) */
    pl_bare = c == PL_THEBREAK;
    if (!pl_bare)
        set2.pl_cur = (uint8_t)c;
    if (!pl_empty(poly_now, polyx_now))
        heard = (uint8_t)(set2.pl_cur + 1u);
    else if (pl_bare && heard)
        set2.pl_cur = (uint8_t)(heard - 1u);
    poly_push();
}
static void bc_to_poly(void)             /* (1 Dec 2026: a SHRED scheme saved on, playing: POLY's preset of it, once) */
{
    if (set2.bc[3] & 2u)
        return;
    if (set2.bc[0] && set2.bc[0] <= PL_NSCH && !bc_off) {
        set2.pl_cur = (uint8_t)(PL_PATS + PL_NPRE + set2.bc[0] - 1u);
        set2.pl_off &= (uint8_t)~1u;
    }
    set2.bc[3] |= 2u;
}
static void chaos_push(void)             /* (HOME › CHAOS to the engine: brk.h brk_chaos; off by the CHS key: none) */
{
    if (kx2.ch_tag != CH_TAG || chaos_off)
        brk_chaos(0u);
    else
        brk_chaos((uint32_t)kx2.chaos[0] | (uint32_t)kx2.chaos[1] << 8 | (uint32_t)kx2.chaos[2] << 16 |
                  (uint32_t)kx2.chaos[3] << 24);
    brk_chaos2((uint32_t)(set2.ch[0] & 7u) | (uint32_t)(set2.ch[1] & 3u) << 3 | (uint32_t)(set2.ch[2] & 3u) << 5 |
               (uint32_t)(set2.ch[3] & 3u) << 7 | (uint32_t)(set2.ch[4] >> 1 & 1u) << 9);   /* (0.9.95: CHAOS+) */
    poly_push();                         /* (HOME › POLY) */
    brk_bcore((set2.bc[1] <= BRK_BC_MOVES + 1u ? set2.bc[1] : 0u) << 8 | (set2.bc[2] <= 6u ? set2.bc[2] : 0u) << 16 |
              (uint32_t)(set2.bc[3] >> 2 & 15u) << 24);   /* (5 Dec 2026: LENGTH, WHERE: bc[3] bits 2-3, 4-5) */   /* (29 Nov
                                          * 2026: HOME › BRKCORE, SHRED; its schemes POLY's presets since 1 Dec 2026) */
}
#define SP_TAG 0x5Bu                     /* (0.9.71's release: one split for all) */
#define SP_TAG2 0x5Cu                    /* (each break its own: kx2.sp) */
static uint32_t sp_get(uint32_t a) { return a < WK_NB && kx2.sp_tag == SP_TAG2 ? kx2.sp[a] : 0u; }
static void sp_put(uint32_t a, uint32_t v)
{
    if (a < WK_NB) {
        kx2.sp_tag = SP_TAG2;
        kx2.sp[a] = (sp_t)v;
    }
}
static uint32_t split_on_of(uint32_t a) { return (sp_get(a) & SP_ON) != 0u; }
static uint32_t split_on(void) { return split_on_of(set.brk); }
static uint32_t split_bars_of(uint32_t a) { return sp_get(a) >> SP_BARS & 3u; }
static uint32_t wk_idx(void) { return split_on() ? WK_SPLIT + 1u + set.brk : set.brk; }
static uint16_t *wk_row(uint32_t r) { return r < WK_SPLIT + 1u ? kx2.wk[r] : kx2.wks[(r - WK_SPLIT - 1u) % WK_NB]; }
#if LB_BIG
typedef uint16_t wkrow_t;                /* (the VST: 257 rows, past a byte) */
#else
typedef uint8_t wkrow_t;
#endif
static wkrow_t wk_brk = (wkrow_t)~0u;    /* (the break whose keys set.keys holds; all ones: none yet) */
static uint16_t wk_pack(const brk_keyset_t *k)
{
    uint32_t p = (uint32_t)clamp(k->pitch, -12, 12) + 12u;
    return (uint16_t)(WK_SET | (k->len & 15u) | (uint32_t)(k->start >> 4 & 15u) << 4 | (uint32_t)(k->mode & 3u) << 8 |
                      p << 10);
}
static void wk_unpack(uint32_t v, brk_keyset_t *k)
{
    k->len = (uint8_t)((v & 15u) < BRK_KEY_LENS ? v & 15u : 3u);
    k->start = (uint8_t)((v >> 4 & 15u) << 4);
    k->mode = (uint8_t)(v >> 8 & 3u);
    k->pitch = (int8_t)((int32_t)(v >> 10 & 31u) - 12);
}
static void wk_fill(void)                /* (every break's keys as set.keys: an older save, RESET) */
{
    uint32_t b, k;
    for (b = 0; b < WK_ROWS; b++)
        for (k = 0; k < BRK_KEYS; k++)
            wk_row(b)[k] = wk_pack(&set.keys[k]);
}
static void wk_store(void)               /* (the keys into their break: before a change, before SAVE) */
{
    uint32_t k;
    if (wk_brk < WK_ROWS && wk_brk != WK_SPLIT)
        for (k = 0; k < BRK_KEYS; k++)
            wk_row(wk_brk)[k] = wk_pack(&set.keys[k]);
}
static int wk_take(void)                 /* (the keys in hand put away, set.brk's taken: 1 they are others) */
{
    uint32_t k;
    if (wk_idx() == wk_brk)
        return 0;
    wk_store();
    wk_brk = (wkrow_t)wk_idx();
    if (wk_brk >= WK_ROWS || wk_brk == WK_SPLIT)
        return 0;
    for (k = 0; k < BRK_KEYS; k++)
        if (wk_row(wk_brk)[k] & WK_SET)
            wk_unpack(wk_row(wk_brk)[k], &set.keys[k]);
        else
            brk_keyset_defaults(&set.keys[k]);
    return 1;
}
static void wk_follow(void)              /* (the keys to the break chosen, set.brk: its own, to the engine at once) */
{
    uint32_t k;
    if (wk_take()) {
        for (k = 0; k < BRK_KEYS; k++)
            brk_keyset(k, &set.keys[k]);
        foot_dirty = 1u;                 /* (28 Dec 2026: a white key held: its cards stayed the break before's) */
    }
}
static kick_wv_t *kwv_at(uint32_t k);   /* (9 Dec 2026: a kick memory's WAVE, in kfxm) */
static __attribute__((noinline)) kick_wv_t *kwv_now(void) { return kwv_at(ks_now()); }
static kick_me_t *kme_at(uint32_t k);   /* (19 Dec 2026: its MID EQ and GLUE) */
static __attribute__((noinline)) kick_me_t *kme_now(void) { return kme_at(ks_now()); }
#if LB_KM2
static kick_src_t *k2_at(uint32_t k);   /* (22 Dec 2026: its MOTEUR 2 modes and settings, after dx) */
static __attribute__((noinline)) kick_src_t *k2_now(void) { return k2_at(ks_now()); }
static uint32_t k2_crk_time(void);
#endif
#if LB_KM2
static void mk_forget(uint32_t k);       /* (MAKE, ui/make2.c: kick k replaced whole, a PRESET, a copy, a reset: its OWN) */
#endif
static void kx2_defaults(void)           /* (the kicks' TOK and TAIL GATE; the SEL layer kept) */
{
    {                                    /* (9 Dec 2026: their WAVE off too) */
        uint32_t k;
        for (k = 0; k < KICK_MEMS; k++)
            memset(kwv_at(k), 0, sizeof(kick_wv_t));
        for (k = 0; k < KICK_MEMS; k++)
            memset(kme_at(k), 0, sizeof(kick_me_t));
#if LB_KM2
        for (k = 0; k < KICK_MEMS; k++)
            memset(k2_at(k), 0, sizeof(kick_src_t));
        for (k = 0; k < KICK_MEMS; k++)
            mk_forget(k);                /* (MAKE: no kick's own kept) */
#endif
    }
    memset(set2.kwr, 0, sizeof set2.kwr);   /* (2 Dec 2026: their WRECK off too) */
    memset(set2.kps, 0, sizeof set2.kps);   /* (and their POST EQ, MB DRIVE, HARMONICS, DRIVE ENV) */
    memset(&kx2.m, 0, sizeof kx2.m);
    memset(kx2.px, 0, sizeof kx2.px);    /* (0.9.82: the PRE EQ and SUB SPLIT off too) */
    kx2.px_tag = PX_TAG;
    kx2.magic = KX2_MAGIC;
}
/* LOAF BREAKER (0.9.58, FLEXOR): KILL BREAK, a black key: the break out, as K1 MODE says: FADE (over K2 TIME), CUT (at
 * once), BAR END (at the bar's end, its last 8th thrown into the reverb, K3 REVERB: the chain's REVERB, or the plate
 * alone); back when let go, or (K4 LATCH) at the next press. kx2.rsv[48]: KB_TAG | MODE (bits 0-1) | LATCH (bit 2) |
 * TIME (bits 3-5: 1/16, 1/8, 1/4, 1/2, 1 BAR, 2 BARS); rsv[49] REVERB 0..100. Untagged (a shorter save): FADE, 1/4,
 * no LATCH, 60 % */
#define KB_RSV 48u
#define KB_TAG 0xC0u
enum { KB_FADE, KB_CUT, KB_BAR, KB_ENDF, KB_N };   /* (0.9.60, FLEXOR: END FADE, the fade once the break's
                                          * loop has ended) */
#define KB_TIMES 6u
static const uint8_t KB_T16[KB_TIMES] = {1u, 2u, 4u, 8u, 16u, 32u};
static uint32_t kb_cfg(void) { return (kx2.rsv[KB_RSV] & 0xC0u) == KB_TAG ? kx2.rsv[KB_RSV] & 0x3Fu : 2u << 3; }
static uint32_t kb_mode(void) { return kb_cfg() & 3u ? (kb_cfg() & 3u) % KB_N : KB_FADE; }
static uint32_t kb_latch(void) { return kb_cfg() >> 2 & 1u; }
static uint32_t kb_time(void) { return (kb_cfg() >> 3 & 7u) % KB_TIMES; }
#define KB_ECHOS 5u                      /* (0.9.60, FLEXOR: BAR END's ECHO, K2: OFF, 1/8, 3/16, 1/4, 3/8; set.rsv6[0] 0xE5,
                                          * rsv6[1] it; untagged 3/16) */
static uint32_t kb_echo(void) { return set.rsv6[0] == 0xE5u && set.rsv6[1] < KB_ECHOS ? set.rsv6[1] : 2u; }
static void kb_echo_put(uint32_t e) { set.rsv6[0] = 0xE5u; set.rsv6[1] = (uint8_t)(e % KB_ECHOS); }
/* (0.9.64, FLEXOR, a TR-8S's notes cutting the break: SYSTEM › MIDI's PRESETS, NOTES IN: ALL as before, DRUMS (36-46
 * the drums, not the slices), OFF (none: the clock, start and stop alone); set.rsv6[2] 0xA0 | it, untagged ALL) */
/* (0.9.64, FLEXOR) KICK SWITCH, SYSTEM › EFFECTS K4: the drums' filter when the kicks come back (KIL): SMART (it goes
 * OFF, unless it was turned while the kicks were quiet: then they come back through it), FLT OFF (always OFF, as
 * 0.9.50-0.9.63), FLT KEEP (never touched); set.rsv 0x50 | it, untagged SMART */
static const char *const DFT_NAME[BRK_DFTS] = {"CLASSIC", "SMOOTH", "SOFT", "RESO"};
static uint32_t dft_kind(void) { return (set.click_gone & 0xF0u) == 0x60u && (set.click_gone & 15u) < BRK_DFTS ? set.click_gone & 15u : BRK_DFT_CLASSIC; }
enum { KSW_SMART, KSW_OFF, KSW_KEEP, KSW_N };
static const char *const KSW_NAME[KSW_N] = {"SMART", "FLT OFF", "FLT KEEP"};
static uint32_t ksw_mode(void) { return MFX_NOKSW ? KSW_SMART : (set.rsv & 0xF0u) == 0x50u && (set.rsv & 15u) < KSW_N ? set.rsv & 15u : KSW_SMART; }
static void ksw_put(uint32_t m) { set.rsv = (uint8_t)(0x50u | m % KSW_N); }
enum { NI_ALL, NI_DRUMS, NI_OFF, NI_N };
static const char *const NI_NAME[NI_N] = {"ALL", "DRUMS", "OFF"};
static uint32_t notes_in(void) { return (set.rsv6[2] & 0xF0u) == 0xA0u && (set.rsv6[2] & 3u) < NI_N ? set.rsv6[2] & 3u : NI_ALL; }
static uint32_t vnl_lat(void) { return (set.rsv6[2] & 0xF0u) == 0xA0u ? set.rsv6[2] >> 2 & 1u : 0u; }   /* (0.9.64: bit 2,
                                          * VINYL BREAK's LATCH, its K2) */
static void notes_in_put(uint32_t m) { set.rsv6[2] = (uint8_t)(0xA0u | m % NI_N | vnl_lat() << 2); }
/* (10 Dec 2026, issue #9, a player: "a midi channel selection (1-16) ... to control samples from an external keyboard")
 * SYSTEM › MIDI's ALGORITHM: the notes' channel, ANY (as before) or 1-16; the clock, Start and Stop on any channel as
 * ever, a slice's note-off whatever the channel. set2.ptest[7] NCH_TAG | 1..16, else ANY (RESET ALL: ANY). The FM-1's
 * own: the VST's core (LB_BIG) takes the DAW's notes on any channel */
#define NCH_TAG 0xA0u
static uint32_t notes_ch(void) { return (set2.ptest[7] & 0xE0u) == NCH_TAG && (set2.ptest[7] & 0x1Fu) <= 16u ? set2.ptest[7] & 0x1Fu : 0u; }
/* (0.9.70, FLEXOR: "pour activer SEL WHITE, une option dans GLO"; off for every mode, on only in EXPERT) SYSTEM › SETUP's
 * PRESETS: the SEL WHITE shortcuts (SEL + a white key) on or off, set.rsv6[2] bit 3; untagged (a new FM-1, RESET ALL,
 * a save from before): OFF */
static uint32_t kb_rev(void) { return (kx2.rsv[KB_RSV] & 0xC0u) == KB_TAG && kx2.rsv[KB_RSV + 1u] <= 100u ? kx2.rsv[KB_RSV + 1u] : 60u; }
static void kb_put(uint32_t mode, uint32_t latch, uint32_t time, uint32_t rev)
{
    kx2.rsv[KB_RSV] = (uint8_t)(KB_TAG | (mode % KB_N) | (latch & 1u) << 2 | (time % KB_TIMES) << 3);
    kx2.rsv[KB_RSV + 1u] = (uint8_t)(rev > 100u ? 100u : rev);
}
/* (0.9.58-0.9.92: the REC button a twelfth black key, kx2.rsv[50..51] its function: unread since 0.9.93, FLEXOR: "enlever
 * la touche REC qui fonctionne comme une touche noire ... rec sera utilisé comme SEL") */
/* LOAF BREAKER (0.9.93, FLEXOR: "une toute nouvelle section de touches noires grâce à la touche REC qui fonctionnera
 * comme SEL ... si je reste appuyé sur rec, et il se bloquera lui aussi si je double clique ... rec + K1 jusqu'à K4 avec
 * une page d'assignation"): REC MODE (ARP › SEL BLK K4) CLASSIC, REC as ever, or BLACK KEYS: REC a second SEL, held or
 * locked (REC x2), each black key its REC function (ARP › REC BLK), K1-K4 theirs (ARP › REC ASN); REC alone nothing
 * (FLEXOR). kx2.rsv[32]: RL_TAG | bit 0 BLACK KEYS (untagged: CLASSIC; the KITS' tempos of 0.9.54-0.9.70 there before,
 * cleared when tagged), rsv[33..43] the eleven keys' (1 + BKF_*, 0 their own), rsv[44..47] REC + K1-K4's (1 + SK_*, 0
 * the knob as without REC) */
#define RL_RSV 32u
#define RL_TAG 0xB0u
static uint32_t rl_ok(void) { return (kx2.rsv[RL_RSV] & 0xF0u) == RL_TAG; }
#if LAY_REC1
/* REC MODE is back (26 Dec 2026, FLEXOR: "Qu'en est-il du fait que rec soit un mode qui est allumable mais pas de base? ... il faut que j'ai un endroit où
 * régler ça"): GLO, SETUP's ALGORITHM. RECORD, a new FM-1's: REC records, on any page, and has no layer; BLACK KEYS: tapped on SEQ it records,
 * held or twice it is the layer (main.c input). The bit 0.9.137 saves; the VST's core as it was */
#if LB_BIG
static uint32_t rec_bk(void) { return 1u; }
#else
static uint32_t rec_bk(void) { return rl_ok() && (kx2.rsv[RL_RSV] & 1u); }
#endif
#else
static uint32_t rec_bk(void) { return !NOVICE && rl_ok() && (kx2.rsv[RL_RSV] & 1u); }
#endif
static uint32_t kd_opt(void) { return LB_KD && rl_ok() && kx2.rsv[RL_RSV] >> 1 & 1u; }   /* (29 Dec 2026: its bit 1: the break's black keys take the drums too, dsp/drum_keys.h) */
static uint8_t *rl_at(uint32_t i)        /* (i 0..14: the keys', then the knobs'; tagged first) */
{
    if (!rl_ok()) {
        memset(&kx2.rsv[RL_RSV], 0, 16u);
        kx2.rsv[RL_RSV] = RL_TAG;
    }
    return &kx2.rsv[RL_RSV + 1u + i % 15u];
}
#if LAY_REC1
static void rec_bk_put(uint32_t on)
{
    (void)rl_at(0u);
    kx2.rsv[RL_RSV] = (uint8_t)((kx2.rsv[RL_RSV] & ~1u) | (on != 0u));
}
#endif
static uint32_t recb_fn(uint32_t j)      /* (black key j's REC function, 1 + BKF_*; 0: none; 11 / 12 REC + OCT- / OCT+) */
{
    uint32_t f = j < 11u && rl_ok() ? kx2.rsv[RL_RSV + 1u + j] : 0u;
    if (j == 11u || j == 12u)
        return BK_THERE1(set2.oct[2u + j - 11u]) ? set2.oct[2u + j - 11u] : 0u;
    if (bk_preset() == BKP_FLEXOR)       /* (0.9.93: FLEXOR LAYOUT's own REC layer) */
        f = j < 11u ? FLX_RL[j] : 0u;
    if (bk_preset() == BKP_FLEX2 && j < 11u)   /* (FLEXOR: the plain keys alone) */
        f = 0u;
    return BK_THERE1(f) ? f : 0u;
}
static uint32_t reck_fn(uint32_t k)      /* (REC + K(k + 1)'s function, 1 + SK_*; 0: none) */
{
    uint32_t f = rl_ok() ? kx2.rsv[RL_RSV + 12u + (k & 3u)] : 0u;
    if (LB_NOKICK && f != 31u && f != 29u && f != 19u)   /* (LOAF BREAKER BREAK: HOME's GATE, BRK FLT, DRUM FLT alone) */
        return 0u;
    return f <= (LB_KM2 ? 38u : 34u) ? f : 0u;            /* (1 + SK_*: SK_N 34 since 0.9.94; MOTEUR 2's four more) */
}
static void selk_clear(void)             /* (0.9.49: the SEL layer, none: RESET ALL, RESET's PADS) */
{
    memset(kx2.selk, 0, sizeof kx2.selk);
    memset(set2.oct, 0, sizeof set2.oct);   /* (2 Dec 2026: SEL / REC + OCT- / OCT+) */
    memset(kx2.rsv, 0, K16_RSV);         /* (SEL WHITE's 32 bytes, unused since 0.9.71; 29..31 HOME › KICKS's key 16) */
    if (rl_ok())                         /* (0.9.93: the REC layer's keys and knobs too, REC MODE kept) */
        memset(&kx2.rsv[RL_RSV + 1u], 0, 15u);
}
/* LOAF BREAKER (0.9.55, FLEXOR): the ARP's 16 effects in a new order, WAH, WOBBLE and REESE gone, KICK X2, X4, TRI last.
 * A save from before (bk[23] untagged or 0x7C): each effect's AMOUNT and THRU, the ARP keys' effects and SEL WHITE's
 * EFFECT keys read into the new places (the gone ones: WAH as RADIO, WOBBLE as JET, REESE as BOOM), once a boot until
 * SAVE writes them so */
static void ovl_kick_out(void);
static void ovl_order_fix(void)
{
    static const uint8_t MAP[16] = {0u, 1u, 2u, 2u, 3u, 4u, 5u, 6u, 7u, 8u, 9u, 10u, 11u, 12u, 12u, 11u};
    const uint32_t GONE = 1u << 3 | 1u << 13 | 1u << 15;
    uint8_t amt[16], rt[16], nrt[16];
    uint32_t k, j;
    if (set.bkeys.bk[BK_ARPR_TAG] == ARPR_TAG)
        return;
    if (set.bkeys.bk[BK_ARPR_TAG] == 0x7Du) {
        ovl_kick_out();
        return;
    }
    for (k = 0; k < 16u; k++) {
        amt[k] = set.ovl_amt[k];
        rt[k] = (uint8_t)(set.bkeys.bk[BK_ARPR_TAG] == 0x7Cu ? (set.bkeys.bk[19u + k / 4u] >> (2u * (k & 3u)) & 3u) % 3u
                          : ((set.ovl_pad >> 6) & 3u) % 3u);
        set.ovl_amt[k] = 100u;
        nrt[k] = 0u;
    }
    for (k = 0; k < 16u; k++)
        if (!(GONE >> k & 1u)) {
            set.ovl_amt[MAP[k]] = amt[k];
            nrt[MAP[k]] = rt[k];
        }
    for (j = 0; j < 4u; j++)
        set.bkeys.bk[19u + j] = (uint8_t)(nrt[4u * j] | nrt[4u * j + 1u] << 2 | nrt[4u * j + 2u] << 4 | nrt[4u * j + 3u] << 6);
    set.bkeys.bk[BK_ARPR_TAG] = ARPR_TAG;
    set.ovl_pad = (uint8_t)((set.ovl_pad & ~15u) | MAP[set.ovl_pad & 15u]);
    if (set.rsv2[0] == 0xA7u) {          /* (the ARP keys' effects, a nibble each: pads.c ARPK_TAG; rsv2[6]'s high
                                          * nibble the LATCH bits of keys 8-10) */
        for (j = 1u; j < 6u; j++)
            set.rsv2[j] = (uint8_t)(MAP[set.rsv2[j] & 15u] | MAP[set.rsv2[j] >> 4] << 4);
        set.rsv2[6] = (uint8_t)((set.rsv2[6] & 0xF0u) | MAP[set.rsv2[6] & 15u]);
    }
    ovl_kick_out();                      /* (none of them has a KICK one: the last three as a new FM-1's) */
}
static uint32_t selb_fn(uint32_t j)      /* (black key j's SEL function, 1 + BKF_*; 0: none; 11 / 12 SEL + OCT- / OCT+, 2 Dec
                                          * 2026, the player's own on every layout) */
{
    uint32_t f = j < 11u ? kx2.selk[j] : 0u;   /* (the REC key's, 11, 0.9.70-0.9.92: gone, 0.9.93) */
    if (j == 11u || j == 12u)
        return BK_THERE1(set2.oct[j - 11u]) ? set2.oct[j - 11u] : 0u;
    if (bk_preset() == BKP_FLEXOR)       /* (0.9.78: FLEXOR LAYOUT's own SEL layer) */
        f = j < 11u ? FLX_SEL[j] : 0u;
    if (bk_preset() == BKP_FLEX2)
        return 0u;
    return BK_THERE1(f) ? f : 0u;
}
static void klab_defaults(void)
{
    memset(&klab, 0, sizeof klab);
    km2_lab_clear();                     /* (KICK 11..20's too) */
    klab.magic = KLAB_MAGIC;
}
/* (4 Dec 2026) the sculpting keys' switches (kick_send's kick_sw) */
#define KO_HRM 4u
#define KO_SCR 8u
#define KO_SCK 16u
#define KO_DPL 32u
#define KO_WRK 64u
#define KO_MBD 128u
#define KO2_DEN 1u
#define KO2_PNC 2u
#define KO2_GRT 4u
#define KO2_CLK 8u
#define KO2_MEQ 16u                      /* (20 Dec 2026: the MEQ key, the MID EQ's four bands flat) */
#define KO2_MOD 32u                      /* (22 Dec 2026: the MOD key, the kick's modes out, its 909 back) */
#if LB_KM2
static uint8_t k2_air;                   /* (the AIR key held or latched: 0 no, else the AIR it gives; RAM) */
static uint8_t k2_crk;                   /* (the CRACK key, the same: its AMOUNT) */
static uint32_t k2_roll(void);           /* (below dx: the ROLL SUB heard, the RSB key's word in it) */
static void k2_keys_clear(void);         /* (below dx: both let go, their settings as they come) */
#endif
static int ko_off(uint32_t bit, uint32_t f);
static int ko2_off(uint32_t bit, uint32_t f);
static volatile uint32_t kick_t24, kick_pk24, kick_nb;   /* (10 Dec 2026) the kick's render: its plat_ticks24 summed, its
                                          * longest block, the blocks; the CPU page reads and clears them */
static int co_off(uint32_t s);
#if LB_HQ
/* (20 Dec 2026, FLEXOR after the HQ listening page: "pousse dans les customs pour l'instant avec un interrupteur") each
 * kick's HQ, DISTO and SCREAM worked out at twice the rate (KICK › MORE › CPU K4, the CUSTOMs' alone): set2.kps' unread
 * old[2] HQ_TAG, anything else off (an older save, a built-in PRESET, RESET KICK: kps cleared); COPY copies it */
#define HQ_TAG 0xB5u
static int hq_on(void) { return set2.kps[ks_now()].old[2] == HQ_TAG; }
static void hq_put(int on) { set2.kps[ks_now()].old[2] = (uint8_t)(on ? HQ_TAG : 0u); }
#endif
static void klab_send(void)              /* the LAB to the engine, STACK's attack with it (its kick memory's) */
{
    uint32_t n = klab.cur.src && !co_off(KICK_CO_STACK) ? (uint32_t)(klab.cur.src - 1u) % KICK_MEMS : 0u;
    {                                    /* (10 Dec 2026: the CPU page's TAIL SPLIT and TAIL FILTER off) */
        kick_lab_t l = klab.cur;
        if (co_off(KICK_CO_SPLIT) && l.mode == KTM_SPLIT)
            l.mode = 0u;
        if (co_off(KICK_CO_TFILT))
            l.filt = 0u;
        kick_set_lab(&l);
    }
    kick_set_x2(kx2_now());      /* (0.9.45: its TOK and TAIL GATE) */
    {                                    /* (0.9.82: its PRE EQ and SUB SPLIT; 0.9.86 XSB off: no split, X FREQ kept) */
        kick_px_t x = *kpx_now();
        if (x.xoff & 1u)
            x.xo = 0u;
        if ((x.xoff & 2u) || co_off(KICK_CO_PREEQ))   /* (0.9.93 PEQ off: the bells flat, their settings kept; the CPU
                                          * page's too) */
            x.eq_g[0] = x.eq_g[1] = x.eq_g[2] = 0;
        if (co_off(KICK_CO_XSUB))
            x.xo = 0u;
        kick_set_px(&x);
    }
    {                                    /* (2 Dec 2026: its WRECK, MB DRIVE, HARMONICS, DRIVE ENV; 4 Dec 2026, the WRK
                                          * MBD HRM DEN keys: each off, its settings kept) */
        kick_wr_t w = set2.kwr[ks_now()];
        kick_ps_t p = set2.kps[ks_now()];
        if (ko_off(KO_WRK, BKF_WRK) || co_off(KICK_CO_WRECK))
            w.type = 0u;
        if (ko_off(KO_HRM, BKF_HRM) || co_off(KICK_CO_HARM))
            memset(p.hm, 0, sizeof p.hm);
        if (ko2_off(KO2_DEN, BKF_DEN) || co_off(KICK_CO_DENV))
            p.de[0] = 0u;
        kick_set_wr(&w);
        kick_set_ps(&p);
        {                                /* (9 Dec 2026: DISTO's wavetable; the DPL key off: CLASSIC FOLD, as D+ off) */
            kick_wv_t v = *kwv_now();
            if (ko_off(KO_DPL, BKF_DPL))
                memset(&v, 0, sizeof v);
            kick_set_wv(&v);
        }
        {                                /* (19 Dec 2026: MID EQ, GLUE; 20 Dec 2026, the MEQ key off: the bands flat, their
                                          * settings and GLUE kept) */
            kick_me_t m = *kme_now();
            if (ko2_off(KO2_MEQ, BKF_MEQ)) {
                memset(m.g, 0, sizeof m.g);
#if LB_KEQ_TY
                m.ty = 0u;
#endif
            }
            kick_set_me(&m);
        }
    }
#if LB_HQ
    kick_set_hq((uint32_t)hq_on());      /* (20 Dec 2026: its HQ) */
#endif
#if LB_KM2
    {                                    /* (22 Dec 2026, MOTEUR 2: its modes; the MOD key off: its 909 back, their
                                          * settings kept; a layer's or SCREAM's key off: what they add off with it) */
        kick_src_t s = *k2_now();
        if (ko2_off(KO2_MOD, BKF_MOD))
            s.sub = s.punch = s.hit = 0u;
        if (ko2_off(KO2_PNC, BKF_PNC))
            s.punch = 0u;
        if (ko2_off(KO2_CLK, BKF_CLK))
            s.hit = 0u;
        if (ko_off(KO_SCR, BKF_SCR) || co_off(KICK_CO_SCREAM))
            memset(s.sc, 0, sizeof s.sc);
        if (k2_air)
            s.air = k2_air;
        s.roll = (uint8_t)k2_roll();
        kick_set_src(&s);
        kick_set_ck(k2_crk, k2_crk_time());
    }
#endif
    if (!klab.cur.src || co_off(KICK_CO_STACK))
        kick_set_stack(0, 0, 0);
    else if (n == ks_now())   /* (its own: the kick playing, as it is) */
        kick_set_stack(&set.kick, set.ksyn, &klab.cur);
    else
        kick_set_stack(kmem_at(n), ksmem_at(n), klmem_at(n));
    kick_set_solo(klab_solo);
}
/* LOAF BREAKER: the kick to the engine: the one playing (set.kick, its SYNTH set.ksyn), or with KICK MORPH up that
 * far towards kick memory kmorph_to: every level, pitch, decay, tone, effect setting, TERROR and SYNTH setting in
 * between; the layers' effects and TERROR + 's TYPE the nearer one's. CLEAN SUB with it */
static int32_t morph_i(int32_t a, int32_t b, uint32_t m) { return a + (b - a) * (int32_t)m / 100; }
/* LOAF BREAKER: TER (the tenth black key), as SUB's DRIVE: the kick's TERROR off, whatever its amount (kept as it is),
 * or on again; the kick's own (selk_hi bit 4, with its memory: kx_put), saved */
#if LB_MYK
static int my_has(uint32_t f);           /* (a white key of MY KEYS does it) */
#endif
static int bk_does(uint32_t j, uint32_t f)   /* (key j, 11 OCT-, 12 OCT+, does f alone or on a layer in use: what it latched there can be undone) */
{
    return (j < 11u && bk_plain(j) == f) || selb_fn(j) == f + 1u || (rec_bk() && recb_fn(j) == f + 1u)
#if LB_BK4
        || b4_fn(j) == f + 1u
#endif
        ;
}
static int bk_has(uint32_t f)            /* (a black key of the layout in use does f; 0.9.71, FLEXOR: or a key's SEL
                                          * function (SEL BLACK, the REC key's too), or the REC key's own: DST, DRV, SUB
                                          * switch there as well, their lights following) */
{
    uint32_t j;
    for (j = 0; j < 13u; j++)            /* (28 Dec 2026: OCT- and OCT+ too, with SEL or REC: a DST there alone switched nothing) */
        if (bk_does(j, f))
            return 1;
#if LB_MYK
    if (my_has(f))
        return 1;
#endif
    return 0;
}
#define terror_off ((set.selk_hi & 16u) && bk_has(BKF_DST))   /* (the kick's own DST switch, each kick its own (kx_put);
                                          * 0.9.24: in either mode, where the layout has a DST key (BEGINNER keeps
                                          * EXPERT's layout since 0.9.23); with none, the DISTO always heard) */
#define drive_off ((set.selk_hi & 32u) && bk_has(BKF_DRV))   /* (LOAF BREAKER 0.9.43, FLEXOR: DRV, the kick's DRIVE
                                          * (INTENSITY) off, its amount kept; each kick its own, as DST) */
#define subfx_off ((set.selk_hi & 64u) && bk_has(BKF_SUB))   /* (LOAF BREAKER 0.9.43, FLEXOR: SUB, the kick's SUB FX (the
                                          * SUB layer's effect, whichever) off, its settings kept; each kick its own) */
/* (4 Dec 2026) the sculpting keys' switches (kx2.px xoff bits 2-7, xoff2 bits 0-3), heard only where a key of the
 * layout (or SEL / REC layer) does it, as DST's */
static int ko_off(uint32_t bit, uint32_t f) { return (kpx_now()->xoff & bit) && bk_has(f); }
static int ko2_off(uint32_t bit, uint32_t f) { return (kpx_now()->xoff2 & bit) && bk_has(f); }
/* (10 Dec 2026, FLEXOR: "pour pouvoir en fait en éteindre un ou deux si jamais ils changent pas grand chose au son,
 * mais que ils prennent de la place sur le CPU") KICK › MORE › CPU's switches: each kick's (set2.kps[].co, saved with
 * it, copied with COPY, cleared with its PRESET / RESET KICK), a bit a stage from KICK_CO_DISTO, the stage off and its
 * settings kept; heard whatever the layout (no key needed: the page shows them); its own page turned: on again
 * (ui/kick.c co_touch) */
#define CO_TAG 0xC9u
static uint32_t co_mask(void)
{
    const kick_ps_t *p = &set2.kps[ks_now()];
    return p->co_tag == CO_TAG ? (uint32_t)p->co[0] | (uint32_t)p->co[1] << 8 : 0u;
}
static int co_off(uint32_t s) { return (int)(co_mask() >> (s - 1u) & 1u); }   /* (s a KICK_CO_*, from DISTO) */
static void co_put(uint32_t m)
{
    kick_ps_t *p = &set2.kps[ks_now()];
    p->co_tag = (uint8_t)(m ? CO_TAG : 0u);
    p->co[0] = (uint8_t)m;
    p->co[1] = (uint8_t)(m >> 8);
}
/* (17 Dec 2026, FLEXOR: "les kicks souvent sonnent avec des volumes différents ... il me faudrait un procédé fiable pour
 * avoir un volume similaire sur mes kicks"; two FM-1s alike but their breaks, "il faudrait vraiment que le kick soit
 * l'élément principal") KICK › MORE › LEVEL: each kick's LEVEL TRIM, half a dB a step, -24 .. +12 dB (set2.kps' unread
 * old[0..1]: LU_TAG, the steps; untagged 0 dB), on the kick handed to the engine (kick_sw: VOLUME x it; VOLUME stays
 * every kick's, as ever); copied with COPY, cleared with a PRESET / RESET KICK as kps. MATCH sets it so the kick is
 * heard at the TARGET, every FM-1's own (set2.chn_off, unread until then: LU_TTAG | its place, LUFS = -4 - place / 2;
 * untagged LU_TDEF) */
#define LU_TAG 0xD8u
#define LU_TTAG 0x80u
#define LU_TDEF (-90)                    /* (tenths of LUFS: the breaks' -12 and the kick 3 LU over them) */
#define LU_TMIN (-300)
#define LU_TMAX (-40)
static int32_t lu_trim_of(uint32_t k)    /* (half dBs) */
{
    const kick_ps_t *p = &set2.kps[k % KICK_MEMS];
    return p->old[0] == LU_TAG ? (int32_t)(int8_t)p->old[1] : 0;
}
static int32_t lu_trim(void) { return lu_trim_of(set.kslot); }
static void lu_trim_put(int32_t s)
{
    kick_ps_t *p = &set2.kps[ks_now()];
    s = s < -48 ? -48 : s > 24 ? 24 : s;
    p->old[0] = (uint8_t)(s ? LU_TAG : 0u);
    p->old[1] = (uint8_t)(int8_t)s;
}
#if !LB_AG
static int32_t lu_target(void)           /* (tenths of LUFS) */
{
    uint32_t b = set2.chn_off;
    return (b & 0xC0u) == LU_TTAG && (int32_t)(b & 0x3Fu) <= (LU_TMAX - LU_TMIN) / 5 ? LU_TMAX - (int32_t)(b & 0x3Fu) * 5
                                                                                      : LU_TDEF;
}
static void lu_target_put(int32_t t)
{
    t = t < LU_TMIN ? LU_TMIN : t > LU_TMAX ? LU_TMAX : t;
    set2.chn_off = (uint8_t)(LU_TTAG | (uint32_t)((LU_TMAX - t) / 5));
}
#else
/* (23 Dec 2026, FLEXOR: "il y a des kicks que je tords beaucoup et donc qui ont des différences de volume qui sont assez
 * élevées. J'ai eu du mal ... à utiliser le système de LUF"; "si je passe d'un kick de 909 basique ... à un kick sur lequel
 * j'ai mis des EQ de fou ... je veux garder les sonorités de l'un et de l'autre ... un système pour que les niveaux soient
 * automatiquement un peu plus égaux ... pas quelque chose qui au final me dessert plus qu'autre chose") AUTO GAIN, LEVEL's
 * (its TARGET and MATCH in LUFS out; set2.chn_off, the TARGET, left as saved, unread; the TRIM above kept: it does what it
 * did). How loud each kick is to an ear, heard where it leaves its FX1 / FX2 while it plays (ag_hear, dsp brk_ear), and a
 * part of what it has over the plain 909, a third, half, two thirds, taken off it: a gain alone, after the limiter (dsp
 * brk_fx_even_out), its sound untouched. The rest of the mix comes down by as much as a twisted kick does (AG_REST), the
 * same whatever the kick: the kicks keep their place in front of the break. A kick's gain comes in with it and is held
 * while it stays: no knob and no black key moves it, nothing pumps; taken again as another kick comes in, or stopped. A
 * kick not heard yet: the rest's gain, its place over the break as it always was. Each kick's in kps.old[3], bits 0-6 its
 * reading (1 + half dBs from -40, 0 none), bit 7 to be heard as it plays; old[5] 1 heard in silence since it changed (its
 * echoes another kick's then: up to 2 dB off); old[4] THIS KICK, the player's own say, dBs, whatever AUTO GAIN is on; COPY
 * copies them, a PRESET takes the built-in's, RESET KICK clears them; saved with SAVE, a reading alone never a change to
 * save */
#define AG_REF (-8.4f)                   /* (dB: the plain 909 as brk_ear hears it, 230 BPM: the line) */
#define AG_REST (-8.0f)                  /* (dB: what the twisted kicks have over it, about) */
static struct {
    uint32_t t, ht, zt, seen, tried;     /* the last press or turn; the last silent hit; THIS KICK's last detent; ag_rep as
                                          * last read; the kicks with nothing to read, a bit each */
    uint8_t k, ask, need;                /* the kick whose gain is in, + 1; AUTO GAIN just turned: its gain once it is known;
                                          * to be heard */
    uint8_t roll, back, hits, moved, dirty;   /* heard in silence: the kick on it + 1, 0 none; the one to come back to; its
                                          * hits so far; other kicks than that one; set_dirty before */
    int8_t z;                            /* (THIS KICK: which way it came to 0) */
    uint16_t tx;                         /* (ui/kick.c kv_tx: the KICK's picture's tempo; here, where a hole was) */
} ag;
static volatile uint8_t ag_gen, ag_want, ag_hush, ag_at;   /* the kick's state, one on at each change; hear it; its bus
                                          * silent (1 the kicks heard in silence, 2 until the next hit); the kick's gain at
                                          * its next hit, not now */
static volatile uint32_t ag_rep;         /* (the render's) a reading: its state << 24 | a count << 16 | old[3]'s */
static volatile float ag_kick = 1.0f, ag_rest = 1.0f;   /* the two gains */
static uint32_t ag_mode(void) { return set2.agm & 3u; }
static kick_ps_t *ag_ps(uint32_t k) { return &set2.kps[k % KICK_MEMS]; }
static int32_t ag_code(uint32_t k) { return ag_ps(k)->old[3] & 127; }
static float ag_db(uint32_t k)           /* (kick k's gain, dB) */
{
    int32_t c = ag_code(k);
    float o = (float)c * 0.5f - 40.5f - AG_REF;   /* (over the line) */
    o = !c ? -AG_REST : o > 0.0f ? o : 0.0f;
    o = (float)(int8_t)ag_ps(k)->old[4] - (ag_mode() ? o * (float)(ag_mode() + 1u) * (1.0f / 6.0f) : 0.0f);
    return brk_clampf(o, -24.0f, 12.0f);
}
static void ag_post(void)                /* (the kick playing's gain, and the rest's) */
{
    uint32_t m = ag_mode();
    ag_kick = brk_exp2f_c(ag_db(set.kslot) * 0.16610f);
    ag_rest = m ? brk_exp2f_c(AG_REST * (1.0f / 6.0f) * 0.16610f * (float)(m + 1u)) : 1.0f;
}
static void ag_sent(void)                /* (kick_send: the kick handed to the engine) */
{
    uint32_t k = ks_now();
    uint8_t *v = &ag_ps(k)->old[3];
    ag_gen++;
    if (ag.k != k + 1u || ag_came) {     /* (another kick) */
        ag.k = (uint8_t)(k + 1u);
        ag_came = ag.ask = ag_at = 0u;
        ag_post();
    } else if (*v) {
        *v |= 128u;                      /* (the same one, changed maybe: heard again, its gain held) */
        v[2] = 0u;
    }
    ag.need = !*v || *v & 128u;
}
static void ag_fix(void)                 /* (set2 read: from before AUTO GAIN, its bytes in kps not ours) */
{
    uint32_t k;
    if (set2.agm & AG_SET)
        return;
    set2.agm = AG_SET;
    for (k = 0; k < KICK_MEMS; k++)
        memset(&ag_ps(k)->old[3], 0, 3u);
}
#define AG_BEATS 4u
/* (23 Dec 2026) AUTO GAIN's ear on the kick's bus, x, after its FX1 / FX2: a beat from each hit; the first since the kick
 * changed or came back from a silence let go (what rang before it, the filters settling: up to 5 dB off), the next AG_BEATS
 * averaged and told (ag_rep), then no more work until it changes. A beat cut short by the next hit (a roll, X2 ..) or bad
 * (not the kick as it is: the vinyl's, another note, CROSS or CRACK on it, its FX shed) isn't counted. Then ag_hush */
static void ag_hear(float *x, uint32_t m, uint32_t hit, uint32_t bad)
{
    static float y, ty;                  /* this beat's sum, the beats' */
    static uint32_t n, tn, idle;         /* its samples, theirs; since the last hit */
    static uint8_t gen, k, on, skip, cl, was;
    uint32_t beat = BRK_SR * 600u / (set.tempo_x10 > 1500u ? set.tempo_x10 : 1500u);   /* (400 ms at most) */
    float v = set.kick.volume;
    if (hit && ag_hush == 2u) {
        ag_hush = 0u;
        idle = 1u << 30;                 /* (kick_gone, app_render: a first one, let go below) */
    }
    if (!ag_want || gen != ag_gen) {
        gen = ag_gen;
        on = k = 0u;
        tn = 0u;
        ty = 0.0f;
        skip = 1u;
    }
    if (on && (hit || n >= beat)) {      /* (a beat, or three quarters of one: as good) */
        on = 0u;
        if (n * 4u >= beat * 3u) {
            if (!skip) {
                ty += y;
                tn += n;
                k++;
                ag_rep = (uint32_t)gen << 24 | (uint32_t)++cl << 16 |
                         (uint32_t)brk_clampf(6.0206f * brk_log2f_c(ty / (float)tn + 1e-9f) + 81.5f, 1.0f, 127.0f);
            }
            skip = 0u;
        }
    }
    idle += m;
    if (hit) {
        skip |= idle > 4u * beat;
        idle = n = 0u;
        y = 0.0f;
        on = ag_want && k < AG_BEATS;
    }
    if (bad || v < 0.01f)
        on = 0u;
    if (on) {
        y += brk_ear(x, m, 0.8f / v);
        n += m;
    }
    if (ag_hush) {                       /* (a tail still ringing as it begins: a block's fade) */
        float g = 1.0f, d = 1.0f / (float)m;
        uint32_t i;
        for (i = 0; i < m; i++)
            x[i] *= was ? 0.0f : (g -= d);
    }
    was = ag_hush;
}
#endif
static void kick_sw(kick_t *k)           /* (the switches on the kick handed to the engine, set.kick untouched) */
{
    uint32_t i;
    if (lu_trim())                       /* (17 Dec 2026: its LEVEL TRIM) */
        k->volume *= brk_exp2f_c((float)lu_trim() * 0.5f * 0.16610f);
    if (co_off(KICK_CO_DISTO))           /* (10 Dec 2026: the CPU page's) */
        KICK_TERROR(k) = 0u;
    if (co_off(KICK_CO_SCREAM))
        KICK_TERROR2(k) = 0u;
    if (co_off(KICK_CO_SCREECH))
        KICK_T_SCREECH(k) = 0u;
    if (co_off(KICK_CO_LFX))
        for (i = 0; i < KICK_LAYERS; i++)
            k->l[i].fx = KFX_OFF;
    if (terror_off)
        KICK_TERROR(k) = 0u;
    if (drive_off)
        k->intensity = 0.0f;
    if (subfx_off)
        k->l[KL_SUB].fx = KFX_OFF;
    if (ko_off(KO_SCR, BKF_SCR))
        KICK_TERROR2(k) = 0u;
    if (ko_off(KO_SCK, BKF_SCK))
        KICK_T_SCREECH(k) = 0u;
    if (ko_off(KO_DPL, BKF_DPL)) {
        KICK_T_DRIVE(k) = 0u;
        KICK_T_TYPE(k) = 0u;
        KICK_T_SCREECH(k) = 0u;
        KICK_T_TAIL(k) = 0u;
    }
    if (ko2_off(KO2_PNC, BKF_PNC))
        k->l[KL_PUNCH].level = 0.0f;
    if (ko2_off(KO2_GRT, BKF_GRT))
        k->l[KL_GRIT].level = 0.0f;
    if (ko2_off(KO2_CLK, BKF_CLK))
        k->l[KL_CLICK].level = 0.0f;
}
static void kick_syn_sw(int8_t *sy)      /* (10 Dec 2026: the CPU page's RUMBLE and ASYM off: 0 or below is none) */
{
    if (co_off(KICK_CO_RUMBLE))
        sy[KS_RUMBLE] = 0;
    if (co_off(KICK_CO_ASYM))
        sy[KS_ASYM] = 0;
}
/* (29 Dec 2026, FLEXOR: "je veux pouvoir régler des paramètres aléatoires ... pour avoir des kicks nouveaux mais choisis a chaque drop")
 * DROP's VARY: what chance gave this drop, -100 .. 100 each, laid over the kick it brought as it is sent, its memory untouched: PITCH
 * (its hits' note, dv_pm, the render's), LENGTH, DRIVE, TONE */
static int8_t dv[4];
static uint8_t dv_k;                     /* (that kick, + 1: another one comes whole; 0 none) */
static volatile float dv_pm = 1.0f;
static uint8_t dv_u8(uint32_t v, float d, int32_t lo, int32_t hi, int sign)
{
    int32_t n = (sign ? (int32_t)(int8_t)v : (int32_t)v) + (int32_t)d;
    return (uint8_t)(n < lo ? lo : n > hi ? hi : n);
}
static void kick_vary(kick_t *k)
{
    uint32_t i;
    for (i = 0; i < KL_CLICK; i++) {
        k->l[i].decay = brk_c01(k->l[i].decay + (float)dv[1] * 0.0030f);
        k->l[i].tone = brk_c01(k->l[i].tone + (float)dv[3] * 0.0035f);
    }
    k->intensity = brk_c01(k->intensity + (float)dv[2] * 0.0035f);
    if (KICK_TERROR(k))                  /* (DISTO, SCREAM: only where there is some) */
        KICK_TERROR(k) = dv_u8(KICK_TERROR(k), (float)dv[2] * 0.35f, 1, 100, 0);
    if (KICK_TERROR2(k))
        KICK_TERROR2(k) = dv_u8(KICK_TERROR2(k), (float)dv[2] * 0.35f, 1, 100, 0);
    KICK_T_FIZZ(k) = dv_u8(KICK_T_FIZZ(k), (float)dv[3] * 0.4f, -50, 50, 1);
    KICK_T2_SCREAM(k) = dv_u8(KICK_T2_SCREAM(k), (float)dv[3] * 0.4f, -50, 50, 1);
}
static void kick_now(kick_t *k, int8_t *sy)   /* (24 Dec 2026) the kick as the engine gets it: MORPH's, less what is switched off. Its
                                          * picture (ui/kick.c) draws this one */
{
    uint32_t m = set.kmorph > 100u ? 100u : set.kmorph, i, j;
    *k = set.kick;
    memcpy(sy, set.ksyn, KS_N);
    if (m) {
        const kick_t *b = kmem_at(set.kmorph_to % KICK_MEMS);
        float t = (float)m * 0.01f;
        for (i = 0; i < KICK_LAYERS; i++) {
            kick_layer_t *l = &k->l[i];
            const kick_layer_t *o = &b->l[i];
            l->level += (o->level - l->level) * t;
            l->pitch += (o->pitch - l->pitch) * t;
            l->decay += (o->decay - l->decay) * t;
            l->tone += (o->tone - l->tone) * t;
            if (l->fx == o->fx) {
                l->fa += (o->fa - l->fa) * t;
                l->fb += (o->fb - l->fb) * t;
                l->wet += (o->wet - l->wet) * t;
            } else if (m >= 50u) {
                l->fx = o->fx;
                l->fa = o->fa;
                l->fb = o->fb;
                l->wet = o->wet;
            }
            for (j = 0; j < 3u; j++) {   /* (the TERRORs' bytes: the amounts 0..100, TYPE the nearer, the rest int8) */
                int unsign = j == 0u && i != KL_GRIT, type = i == KL_GRIT && j == 2u;
                if (type)
                    l->rsv[j] = m >= 50u ? o->rsv[j] : l->rsv[j];
                else if (unsign)
                    l->rsv[j] = (uint8_t)morph_i(l->rsv[j], o->rsv[j], m);
                else
                    l->rsv[j] = (uint8_t)(int8_t)morph_i((int8_t)l->rsv[j], (int8_t)o->rsv[j], m);
            }
        }
        k->intensity += (b->intensity - k->intensity) * t;
        for (j = 0; j < KS_N; j++)
            sy[j] = (int8_t)morph_i(set.ksyn[j], ksmem_at(set.kmorph_to % KICK_MEMS)[j], m);
    }
    if (dv_k == ks_now() + 1u)
        kick_vary(k);
    kick_sw(k);
    kick_syn_sw(sy);
}
#if LB_AG
#define DP2_AG(x) x
#else
#define DP2_AG(x)
#endif
static void kick_send(void)
{
    kick_t k;
    int8_t sy[KS_N];
    if (dv_k != ks_now() + 1u DP2_AG(|| ag_came)) {   /* (another kick, or another one put there, a PRESET, a paste: as it is) */
        dv_k = 0u;
        dv_pm = 1.0f;
    }
    kick_now(&k, sy);
    kick_set(&k);
    kick_set_synth(sy);
    kick_set_clean_sub(co_off(KICK_CO_CSUB) ? 0.0f : (float)(set.csub > 100u ? 100u : set.csub) * 0.01f);
    klab_send();
#if LB_AG
    ag_sent();                           /* (23 Dec 2026: its AUTO GAIN with it) */
#endif
}
/* (0.9.39: the kick memories' first eleven, KICK 1-11, then again: PRESET's round with ROTTERDAM kept KICK 4, the start,
 * EARLY HC KICK 5; KICK 7 TERROR, KICK 8 SPINE as FLEXOR wanted them, 0.9.33) */
static const uint8_t KMEM_ORD[KICK_PRESETS_ON] = {0u, 8u, 1u, 3u, 2u, 4u, 6u, 7u, 9u, 10u, 11u};
static uint32_t kmem_pre(uint32_t k) { return KMEM_ORD[k % KICK_PRESETS_ON]; }
/* (24 Dec 2026) 0.9.138's, never changed: what a shorter, older save is completed with, and what the simulator starts from. What a new
 * FM-1 has instead is the factory's (ui/factory.c), over it; the same for bk_defaults, set2_defaults, kx2_defaults */
/* settings_defaults' parts that RESET puts back by themselves (24 Dec 2026, ui/reset.c): one place, 0.9.138's values */
static void def_look(void)               /* the screen and the lights */
{
    set.skin = 0x8Au;                    /* (LOAF BREAKER, 0.240: RED, common.c's SKIN_NEW | SKIN_DEFAULT) */
    set.sfx_on = 0u;                     /* (the screen effects: none at the start and after RESET ALL; the site's
                                          * screenshots clean) */
    set.scrfx = set.sfx_kick = set.sfx_drop = set.sfx_len = 50u;   /* (their AMOUNT and the rest: half) */
    set.wzoom = 3u;                      /* (the scrolling wave: a bar across, as it was) */
    set.wstyle = set.bta_codec = set.ezoom = set.kfocus = 0u;   /* (the waves and the strip RGB) */
    led_defaults();                      /* (0.9.57: SYSTEM › LIGHTS) */
}
static void def_keys(void)               /* the black keys, ARP's sixteen, the white keys */
{
    uint32_t k;
    bk_defaults();                       /* (LOAF BREAKER: the black keys: CHOPPAH) */
    set.half_mt_off = set.vinyl = set.ovl_pad = set.ovl_latch = set.rsv6[0] = 0u;
    memset(set.rsv2, 0, sizeof set.rsv2);   /* (every ARP key one effect, ovl_pad's) */
    brk_padset_defaults(&set.pads);
    for (k = 0; k < BRK_KEYS; k++) {
        brk_keyset_defaults(&set.keys[k]);
        brk_slicefx_defaults(&set.slx[k]);
    }
    for (k = 0; k < 16u; k++)            /* the overlays: full, the sweeps and the dirt a little less */
        set.ovl_amt[k] = k == OV_DIVE || k == OV_RISE || k == OV_CRUSH || k == OV_DIST || k == OV_BOOM || k == OV_SMASH || k == OV_LCUT ? 70u : 100u;
    set.ovl_rate = 2u;                   /* 1/16 */
    set.ovl_sweep = 2u | 1u << 4;        /* a bar; RISE's RETURN 1/4 BAR (0.9.95; an older save's bits 4-6: 0, CUT) */
}
static void def_mix(void)                /* FX's four slots and LFO's tabs, but the kick's level */
{
    perc_t d;
    uint32_t k;
    brk_fx_defaults(&set.fx);
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_mbc_defaults(&set.mbc[k]);
        brk_fxx_defaults(&set.fxx[k], set.fx.slot[k].type);
    }
    set.brk_level = 100u;
    perc_defaults(&d);
    set.perc.volume = d.volume;
    set.drums_chain = 0u;                /* (0.9.2, FLEXOR: AROUND the FX chain by default, any mode) */
    set.comp = set.duck = set.duck_what = set.max_out = set.click_gone = set.rsv = 0u;
    set.duck_att = 19u;                  /* (LOAF BREAKER: DUCK ~0.3 ms in, ~75 ms back; COMP 4:1, ~3 ms, ~150 ms) */
    set.duck_rel = 36u;
    set.comp_ratio = 3u;
    set.comp_att = 59u;
    set.comp_rel = 55u;
}
static void def_kfx(void)                /* the kick in hand: FX1, FX2 empty */
{
    uint32_t k;
    for (k = 0; k < BRK_KFX_SLOTS; k++) {
        brk_fx_slot_defaults(&set.kfx[k], FXT_EMPTY);
        set.kfx[k].on = 0u;
        brk_fxx_defaults(&set.kfxx[k], FXT_EMPTY);
        brk_mbc_defaults(&set.kmbc[k]);
    }
}
static void settings_defaults(void)
{
    uint32_t k;
    uint8_t *z = (uint8_t *)&set;
    for (k = 0; k < sizeof set; k++)     /* (every field: no leftovers from a save that didn't load) */
        z[k] = 0u;
    set.magic = SET_MAGIC;
    set.kbass[2] = set.kbass[3] = 50u;
    def_look();
    def_keys();
    def_mix();
    def_kfx();
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
    set.novice = 0u;                     /* (TEST: the simulator's scenarios and the manual's screens see it all: EXPERT;
                                          * a scenario turns GLO MORE's K1 for BEGINNER) */
#else
    set.novice = 1u;                     /* (TEST: BEGINNER to start, on the FM-1 and the web emulator) */
    set.tut = 0xFDu;                     /* (a first start: ui/screen.c TUT_ASK, the question) */
#endif
    set.tempo_x10 = 1700u;               /* jungle tempo */
    set.swing = 50u;
    set.gen.anchor = 0.7f;
    set.gen.roll = 0.3f;
    set.gen.fill = 0.5f;
    set.gen.phrase_bars = 4u;
    set.pitch_keep = 1u;
    set.grain_ms = 30u;
    set.gate = 100u;
    set.snap = 5u;                       /* 1 slice */
    kick_defaults(&set.kick);
    for (k = 0; k < KICK_MEMS; k++) {    /* LOAF BREAKER: the kick memories begin as the built-in kicks (0.9.33: the eight in order, round; the
                                          * first four again) */
        kick_preset(kmem_at(k), kmem_pre(k));   /* (0.9.33, FLEXOR: KICK 7 TERROR, KICK 8 SPINE; 0.9.39 the eleven) */
        (*kmem_at(k)).volume = set.kick.volume;
    }
    set.kslot = 3u;                      /* (ROTTERDAM's, set.kick's) */
    for (k = 0; k < 8u; k++)
        set.keq[k] = 0.5f;               /* (LOAF BREAKER: the KICK EQ flat) */
    {                                    /* (the snare and the hat where saves have them, the rest in pmore) */
        perc_t d;
        perc_defaults(&d);
        set.perc.v[0] = d.v[0];
        set.perc.v[1] = d.v[1];
        set.pmore[0] = d.v[PV_CLAP];
        for (k = 0; k < PERC_VOICES * PERC_MEMS; k++)   /* (the memories begin as the presets, again and again) */
            perc_preset(perc_mem(k / PERC_MEMS, k % PERC_MEMS), k / PERC_MEMS,
                        (k % PERC_MEMS + PERC_DEF[k / PERC_MEMS]) % PERC_PRESETS);   /* (0.9.97: the first the 909) */
    }
    memset(set.smem, 0, sizeof set.smem);   /* (LOAF BREAKER: the drums' extras: none, as they always sounded) */
    for (k = 0; k < 3u * PERC_MEMS; k++)   /* (0.9.97: each memory's PRESET named as it is, the first the 909) */
        perc_xm(k / PERC_MEMS, k % PERC_MEMS)[PX_PRE] = (uint8_t)((k % PERC_MEMS + PERC_DEF[k / PERC_MEMS]) % PERC_PRESETS);
    set.pxv = PX_OK;
    set.brkv = BRKV_TAG | 2u;            /* (LOAF BREAKER: the break's 32 steps on SEQ's grid) */
    set.drop_bars = 3u;                  /* (LOAF BREAKER: DROP: a 4-bar build, into the next pattern, the crash full) */
    set.drop_crash = 100u;
    set.drop_riser = 50u;
}

static int pitch_keeps(void) { return set.pitch_keep != 2u; }   /* KEEP LENGTH unless SPEED was chosen */

/* the snap: where a white key pressed while playing lands, in slices (GLOBAL, second half, K3) */
#define SNAPS 7u
static const float SNAP_SL[SNAPS] = {0.0f, 0.125f, 0.25f, 0.5f, 1.0f, 2.0f, 4.0f};
static const char *const SNAP_NAME[SNAPS] = {"OFF", "1/8 SLICE", "1/4 SLICE", "1/2 SLICE", "1 SLICE", "2 SLICES",
                                             "4 SLICES"};
static uint32_t snap_index(void) { return set.snap && set.snap <= SNAPS ? set.snap - 1u : 4u; }

static void skin_apply(uint32_t s);    /* (ui/common.c) */
static void pg_load(void);              /* (ui/page.c: the settings read again: each page told) */
static uint32_t skin_old(uint32_t s); /* (ui/common.c: an older save's skin, 0..17, to the 1.0's) */
/* LOAF BREAKER: the FX chain's part of settings_apply (its four slots and the kick's two, their extras), and the
 * kick's (its layers, SYNTH, MORPH, CLEAN SUB, BASS, EQ, the ARP's REESE in its key): a knob of theirs applies them
 * alone (changed_fx, changed_kick) */
static volatile uint8_t kick_hold;       /* LOAF BREAKER: KIL (the tenth black key) held: the sequencer's kicks quiet */
static uint8_t bmix_kq;                  /* (the kicks quiet when the chain was last applied: BREAK MIX's ACTIVE) */   /* (5 Dec 2026: BREAK MIX's gains as sent: the probes) */
static uint32_t bmx_lv(uint32_t j) { return bmx_b[j] ? (bmx_b[j] - 1u) % 101u : 50u; }   /* (BREAK MIX: 0..100) */
static uint32_t bmx_act(void) { return MFX_NOBMX ? 0u : bmx_b[3] <= 5u ? bmx_b[3] : 0u; }   /* (4 ON KICK, 5 Dec 2026; 5 ON 5+13, 6 Dec
                                          * 2026: an older firmware reads it OFF) */
static int bmx_heard(void)               /* (ACTIVE now: ALWAYS, WITH KICK with the kicks, NO KICK without; FLEXOR: "qu'il
                                          * soit actif que quand il y a un kick") */
{
    uint32_t w = bmx_act();
    return w == 3u || w == 4u || ((w == 1u || w == 5u) && !bmix_kq) || (w == 2u && bmix_kq);   /* (ON KICK: the engine
                                          * picks the slices; 7 Dec 2026, FLEXOR: "que le réglage 5 plus 13 dépende des
                                          * kicks ... ça monte pas le volume quand les kicks sont tués": ON 5+13 heard
                                          * only while the kicks play, as WITH KICK) */
}
static float bmx_gain(uint32_t j)        /* (a role's gain as heard now) */
{
#if MFX_NOBMX
    (void)j;
    return 1.0f;
#endif
    float v = (float)bmx_lv(j) * 0.01f, db = v < 0.5f ? (v - 0.5f) * 48.0f : (v - 0.5f) * 24.0f;
    return !bmx_heard() ? 1.0f : v <= 0.001f ? 0.0f : brk_exp2f_c(db * 0.16609640f);
}
static void bmx_from_fx(void)            /* (5 Dec 2026: 0.9.123's BREAK MIX was an effect of the chain: a saved one moves
                                          * to MIX › BRK MIX, its slot EMPTY) */
{
    uint32_t k, j;
    bmx_tag();
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_fxslot_t *sl = &set.fx.slot[k];
        if (sl->type != FXT_BMIX)
            continue;
        if (!bmx_b[3] && sl->on) {
            for (j = 0; j < 3u; j++)
                bmx_b[j] = (uint8_t)(1u + (uint32_t)(brk_clampf(sl->p[j], 0.0f, 1.0f) * 100.0f + 0.5f));
            bmx_b[3] = (uint8_t)(sl->mix < 0.25f ? 3u : sl->mix < 0.75f ? 1u : 2u);
        }
        brk_fx_slot_defaults(sl, FXT_EMPTY);
        sl->on = 0u;
    }
}
static uint8_t kil_linked;               /* (3 Dec 2026) the slot KIL's LINK TO bypasses now, 1 + its number; 0 none; 0x10
                                          * with it: that slot on (LINK FX ON, the kicks out) */
#define KIL_LON 0x80u                    /* (5 Dec 2026, FLEXOR: "sur K3 ... link effect ... éteindre, allumer"): set2.kil_link
                                          * bit 7, KIL's K3 LINK FX ON: the linked slot on while KIL holds the kicks out,
                                          * bypassed while they play; clear (as before): bypassed while they are out */
static uint32_t kil_link_n(void) { uint32_t v = set2.kil_link & 7u; return v <= BRK_FX_SLOTS ? v : 0u; }
static uint8_t kil_link_now(void)        /* (the state fx_apply gives the linked slot, as kil_linked) */
{
    uint32_t n = MFX_NOKLINK ? 0u : kil_link_n();
    if (!n)
        return 0u;
    if (set2.kil_link & KIL_LON)
        return (uint8_t)(kick_hold ? n | 0x10u : n);
    return (uint8_t)(kick_hold ? n : 0u);
}
static uint8_t fx_mute;                  /* (24 Dec 2026: SEL + FX off FX's page: the whole chain silent, where its fader is sent, never the
                                          * fader itself, which AUTO SAVE would keep at 0; the gesture again or the fader turned ends it) */
static void spc_push(void);              /* (SPACE: ui/fx.c) */
static void fx_apply(void)
{
    static float wet;
    uint32_t k;
    brk_fx_t f = set.fx;
    if (f.wet != wet)
        fx_mute = 0u;
    wet = f.wet;
    if (fx_mute)
        f.wet = 0.0f;
    if (!LB_CUSTOM && set.novice)    /* (a save of BEGINNER's, 0.229: its effects 3 and 4 stay quiet, as there, until one
                                      * is touched, ui/fx.c fx_wake: that one alone) */
        for (k = 2u; k < BRK_FX_SLOTS; k++)
            f.slot[k].on = 0u;
    kil_linked = kil_link_now();
    if (kil_linked)                      /* (3 Dec 2026, FLEXOR: KIL's LINK TO: the kicks out, that slot bypassed with them;
                                          * 5 Dec 2026, LINK FX ON: on with them out, bypassed while they play) */
        f.slot[(kil_linked & 7u) - 1u].on = (uint8_t)(kil_linked >> 4 & 1u);
    brk_fx_set(&f);
    spc_push();
    {                                    /* (5 Dec 2026, FLEXOR: BREAK MIX, MIX › BRK MIX and the BMX key: the break's
                                          * kicks, snares and hats louder or quieter; OFF, or ACTIVE not met: as they are) */
        bmix_kq = (uint8_t)(kick_hold && (set.half_mt_off >> 6 & 3u) != 1u);   /* (the kicks quiet: KIL holds them out) */
#if !MFX_NOBMX
        brk_role_gain(bmx_gain(0u), bmx_gain(1u), bmx_gain(2u));
#endif
    }
#if !MFX_NOFTHRU
    brk_fx_flt_thru(bk_fthru());
#endif
    for (k = 0; k < BRK_FX_SLOTS; k++) {
        brk_fx_set_mbc(k, &set.mbc[k]);
        brk_fx_set_fxx(k, &set.fxx[k]);
    }
    for (k = 0; k < BRK_KFX_SLOTS; k++) {   /* (LOAF BREAKER: KICK FX: slots 4, 5) */
#if !MFX_NOKFX
        brk_fx_set_kick_slot(k, &set.kfx[k]);
        brk_fx_set_mbc(BRK_FX_SLOTS + k, &set.kmbc[k]);
        brk_fx_set_fxx(BRK_FX_SLOTS + k, &set.kfxx[k]);
#endif
    }
    brk_fx_tempo((float)set.tempo_x10 * 0.1f);
}
#define keq_flat 0u
                 /* LOAF BREAKER (0.9.57, FLEXOR): SYSTEM › SETUP K2 KICK EQ OFF: every kick's EQ
                                          * left out (flat), the EQs themselves untouched; never saved: ON at every start */
static void kick_apply(void)
{
    static const float FLAT[8] = {0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f, 0.5f};
    brk_fx_set_kick_eq(keq_flat ? FLAT : set.keq);
    brk_fx_set_kick_eq_q(set2.kps[ks_now()].keq_q[0], set2.kps[ks_now()].keq_q[1]);   /* (2 Dec
                                          * 2026: its shelves' Q, each kick's) */
    kick_send();                         /* (LOAF BREAKER: the kick, its SYNTH, MORPH and CLEAN SUB) */
    kick_set_bass((float)set.kbass[0] * (float)set.kbass[0] * 0.04f, (float)set.kbass[1] * 0.01f,
                  (float)set.kbass[2] * 0.01f, (float)set.kbass[3] * 0.01f);   /* (TEST: its BASS) */
}
/* LOAF BREAKER (30 Nov 2026, FLEXOR: "ok pour les deux coeurs et le mode de secours"): the drums a job for the FM-1's
 * second core (fm1.toml cpu2, cpu2_fallback; fm1-base's plat_cpu2_*, Melodee's and X0X's start), made while this core
 * makes the kick; handed back, or done here when it is off, gave up or dropped the job. Off: SYSTEM › SETUP PRESETS
 * 2ND CORE (set2.cpu1), at the next power-on */
#if defined(FM1B_CPU2) && FM1B_CPU2 && (!LB_CUT_DRUMS || LB_CPU2K)   /* (the CUSTOMs: no drums for the second core, the
                                          * FX chain's first pass instead, LB_CPU2K) */
#define CPU2_ON 1
#else
#define CPU2_ON 0
#endif
static struct {
    float *out;
    const uint16_t *at;
    const uint8_t *who;
    uint32_t n, nat;
    const float *gate;                   /* (the GATE key's gain on the drums, 0 none) */
} pj;
#if LB_KD
static void kd_made(float *x, uint32_t m, const float *gate);   /* (dsp/drum_keys.h) */
#endif
static uint8_t pj_on;
static void perc_job(uint32_t a)
{
    (void)a;
#if LB_CUT_DRUMS                            /* (the CUSTOM: no snare, hat or clap: the drums' buffer silent) */
    {
        uint32_t i;
        for (i = 0; i < pj.n; i++)
            pj.out[i] = 0.0f;
    }
#else
    perc_render(pj.out, pj.n, pj.at, pj.who, pj.nat);
#if LB_KD
    kd_made(pj.out, pj.n, pj.gate);
#endif
#endif
}
#if LB_CPU2K
/* (21 Dec 2026, FLEXOR, on the ideas page: "Le 2e cœur au travail dans tes CUSTOMs") the CUSTOMs have no drums for the
 * second core: it makes the FX chain's first pass on the break (brk_fx_pre) while this one makes the kick, its last
 * pass after (brk_fx_post, the kick joining); handed back, or made here when it is off, gave up or dropped the job */
static struct {
    float *in, *echo, *verb, *room, *l, *r;   /* (brk_fx_pre's share kept in them for brk_fx_post) */
    uint32_t n, pads;
} cj;
static uint32_t cj_pre;                  /* (the blocks it was handed over in: the probe cjpre) */
static void chain_job(uint32_t a)
{
    (void)a;
    brk_fx_pre(cj.in, cj.echo, cj.verb, cj.room, cj.l, cj.r, cj.n, cj.pads);
}
#if LB_CUT_DRUMS
#define CPU2_JOB chain_job
#else
#define CPU2_JOB pub_job                 /* (23 Dec 2026: the public's, before app_render, the DUCK's own state above it) */
static void pub_job(uint32_t a);
#endif
static float gap_gk = 1.0f;              /* (the GAP's gain, smoothed: app_render's GAP block's gk) */
/* the CUSTOMs' GAP, app_render's GAP block in two: its gain over the block worked out as there (the same sums), on the
 * break and its throws (a, b, c) before the kick, then on the kick and the drums (a, b; c 0) once it is made, kept
 * (keep) after that one; a 0: the gain alone */
static void gap_run(uint32_t m, uint32_t on, uint32_t ngev, const uint16_t *at, const uint8_t *v, float *a, float *b,
                    float *c, int keep)
{
    float gk = gap_gk;
    uint32_t i, j = 0u;
    for (i = 0; i < m; i++) {
        while (j < ngev && at[j] <= i)
            on = v[j++];
        gk += ((on ? 0.0f : 1.0f) - gk) * 0.02f;
        if (a) {
            a[i] *= gk;
            b[i] *= gk;
            if (c)
                c[i] *= gk;
        }
    }
    if (keep)
        gap_gk = gk;
}
#else
#define CPU2_JOB perc_job
#endif
static int cpu2_go(void)                 /* 1: the second core has the drums (the CUSTOMs: the chain's first pass) */
{
#if CPU2_ON
    return plat_cpu2_on() && plat_cpu2_run(CPU2_JOB, 0u) == 1;
#else
    return 0;
#endif
}
static int cpu2_done(void)               /* 1: its job done; 0: dropped (the fallback), to do here */
{
#if CPU2_ON
    return plat_cpu2_wait() == 0;
#else
    return 0;
#endif
}
static const char *cpu2_state(void)      /* (the METER, SETUP) */
{
#if CPU2_ON
    if (plat_cpu2_on())
        return "2 CORES";
    if (set2.cpu1)
        return "1 CORE: OFF";
    return plat_cpu2_gave_up() == 1 ? "1 CORE: BAD READS" : plat_cpu2_gave_up() == 2 ? "1 CORE: LATE JOB"
           : plat_cpu2_gave_up() == 3 ? "1 CORE: BARRED" : plat_cpu2_gave_up() == 4 ? "1 CORE: FAULT"
           : plat_cpu2_gave_up() == 5 ? "1 CORE: NO START" : "1 CORE";
#else
    return "1 CORE";
#endif
}
static void perc_apply(void)             /* all the drums' voices for the engine (LOAF BREAKER: the MELODY's too) */
{
    perc_t pa;
    uint32_t k;
    if (LB_CUT_DRUMS)
        return;
    for (k = 0; k < PERC_VOICES; k++)
        pa.v[k] = *perc_voice(k);
    pa.v[PV_STAB] = pa.v[PV_HAT];        /* (0.9.97: the hat open, OH: the hat's sound, its own DECAY and LEVEL) */
    pa.v[PV_STAB].decay = (float)oh_dec() * 0.01f;
    pa.v[PV_STAB].level = pa.v[PV_HAT].level * (float)oh_lvl() * 0.01f;
    pa.volume = set.perc.volume;
    perc_set(&pa);
    for (k = 0; k < 3u; k++)             /* (LOAF BREAKER: their extras) */
        perc_set_x(k, perc_x(k));
#if !LAY_NO_LAB
    for (k = 0; k < 3u; k++)             /* (what a LAB of 0.9.138 made of them: dsp/perc_lab.h) */
        perc_set_lab(k, lab_cur(k));
#endif
}
static void settings_apply(void)
{
    brk_tempo((float)set.tempo_x10 * 0.1f);
    brk_half_time(set.bkeys.bk[BK_BHALF] & 3u);   /* (LOAF BREAKER, 0.256: SYSTEM › MIDI K4 BREAK TIME) */
    brk_pitch((float)(set.pitch + nte_bs));   /* (8 Dec 2026: an NTE key's TARGET BREAK on top) */
    brk_swing((float)set.swing * 0.01f);
    brk_gen(&set.gen);
    fx_apply();
    set.pads.roll_pitch = 0.0f;          /* LOAF BREAKER: the rolls' pitch gone (an older save's: off) */
    brk_padset(&set.pads);
    brk_pitch_mode(pitch_keeps(), (float)(set.grain_ms ? set.grain_ms : 30u));
    brk_half_master(!(set.half_mt_off & 1u));
    brk_vinyl((set.vinyl & 3u) != TK_KICK);
    brk_gate((float)(set.gate ? set.gate : 100u) * 0.01f);
    brk_snap(SNAP_SL[snap_index()]);
    kick_apply();
    perc_apply();
    skin_apply(set.skin & 0x7Fu);
    {
        uint32_t k;
        for (k = 0; k < BRK_KEYS; k++) {
            brk_keyset(k, &set.keys[k]);
            brk_slicefx(k, &set.slx[k]);
        }
    }
}

static uint8_t apply_due, apply_kick, apply_fx;   /* LOAF BREAKER: a change waiting for settings_apply, or for the
                                          * kick's or the FX chain's part alone (apply_flush) */
static void changed(void)
{
    dirty();
    foot_dirty = 1u;
    apply_due = 1u;                      /* (TEST: applied once a pass, after the input: a knob turned fast, its many
                                          * detents one settings_apply, not one each) */
}
static void changed_kick(void)          /* (a change to the kick alone: its part applied) */
{
    dirty();
    foot_dirty = 1u;
    apply_kick = 1u;
}
static void changed_fx(void)            /* (a change to the FX chain alone: its part applied) */
{
    dirty();
    foot_dirty = 1u;
    apply_fx = 1u;
}
static void apply_flush(void)
{
    if (apply_due)
        settings_apply();
    else {
        if (apply_kick)
            kick_apply();
        if (apply_fx)
            fx_apply();
    }
    apply_due = apply_kick = apply_fx = 0u;
}

/* ------------------------------------------------------------------ patterns --- */
/* the pattern sequencer (PRD B-20..B-22): 16 patterns, each 32 steps of the break (2 bars: slice or follow, pitch,
 * ratchet, reverse; the engine plays them, brk_step_set) and 16-step lanes for the kick, the snare and the hat (each
 * bar). Saved with SAVE in their own store object. PRESETS picks one: while playing it takes over at the end of the
 * loop */
#define NPAT 16u
#define PAT_STEPS 32u
#define PAT_MAGIC 0x33544150u            /* "PAT3" (GLOUPI BREAKS: the kick over four bars) */
#define PAT2_MAGIC 0x32544150u           /* "PAT2": the kick two bars; loaded with them twice */
#define PAT1_MAGIC 0x31544150u           /* "PAT1": the kick one bar; loaded with it four times */
enum { LANE_KICK, LANE_SNARE, LANE_HAT, NLANES };
/* LOAF BREAKER: the drums the pattern plays (LANE_* the first three, pat_t's lane[]), DR_SNARE.. the PV_* voices + 1 */
enum { DR_KICK, DR_SNARE, DR_HAT, DR_CLAP, NDRUMS };   /* (LOAF BREAKER, 0.209: the MELODY's out: kicks and drums only) */
#define NDRUMS_SAVED 5u                  /* (pats.hits' layout in the saves: the MELODY's place kept) */
typedef struct {
    uint8_t st[PAT_STEPS][4];            /* per step: slice + 2 (0 off, 1 follow the loop, 2.. slice 1..), pitch
                                          * (int8), flags (bit 0 reverse, bits 1-2 ratchet - 1), spare (GLOUPI
                                          * BREAKS: steps 0-3's the kick's bars 3 and 4, kick_bar; 4-5's the
                                          * snare's bar 2, snare_bar; 6's the lanes' lengths, PAT_LEN) */
    uint16_t lane[NLANES];               /* bit n: the drum hits on step n of each bar (the kick: of its first) */
    uint16_t kick2;                      /* GLOUPI BREAKS: the kick's second bar (steps 17-32); was PAT1's rsv */
} pat_t;                                 /* 136 bytes */
/* LOAF BREAKER: the TRACKS (ENV): each a list of patterns, each played its loops (a loop: the pattern's length), and
 * DROPs between them (the build, then the drop into the pattern after it), to its END; then from its start again,
 * a stop, or the last pattern held. Saved with the patterns (after them: an older save, its patterns alone, loads) */
#define NTRACKS 8u
#define TRK_ITEMS 32u
#define TI_END 0u                        /* it[]: 0 the end, 1..NPAT that pattern, TI_DROP a drop */
#define TI_DROP 0xFEu
#define TI_GAP 0xFDu                     /* LOAF BREAKER: a gap (ENV held on TRACKS): to be filled, played past */
typedef struct {
    uint8_t it[TRK_ITEMS];
    uint8_t rep[TRK_ITEMS];              /* a pattern's loops, 1..16 */
    uint8_t end;                         /* at its end: 0 LOOP, 1 STOP, 2 HOLD */
    uint8_t rsv[3];
} track_t;
/* LOAF BREAKER: each effect's settings as last left, kept when a slot turns to another effect and back (FX's
 * PRESETS; EDIT KICK's FX, each layer's); saved after the tracks. 0..65535 for 0..1 */
#define FXM_N (4u + BRK_FXX)             /* an effect's P1-P3, MIX, then its extras (MORE, MOD) */
typedef struct {
    uint16_t fx[BRK_NFXT][FXM_N];
    uint16_t kfx[KICK_LAYERS][KICK_FX - 1u][3];   /* a kick layer's effect (KFX_DRIVE..): its two settings, its mix */
    uint16_t fx_ok;                      /* bit t: fx[t] holds them (none: the effect's starting settings) */
    uint16_t kfx_ok;                     /* bit layer * 4 + effect - 1 */
} fxmem_t;
typedef struct {
    uint32_t magic;
    pat_t p[NPAT];
    track_t trk[NTRACKS];
    fxmem_t mem;
    uint16_t kfm[BRK_NFXT][FXM_N];       /* KICK FX's effects as left (its own: not the chain's) */
    uint16_t kfm_ok, kfm_rsv;
    uint8_t kn[NPAT][13];                /* LOAF BREAKER: the kick's notes past its 38th step (kick_note) */
    uint8_t hits[NPAT][NDRUMS_SAVED];    /* LOAF BREAKER: each drum's HITS in the pattern (SEQ's K2): 0, 1 once a step
                                          * (as ever), 2..4 that many times in its step */
} pats_t;
static pats_t pats PLAT_POOL;            /* (LOAF BREAKER: in the pool, 3.7 KB of RAM freed) */
#define PATS_SIZE_OLD offsetof(pats_t, trk)   /* (a save before the tracks) */
#define PATS_SIZE_TRK offsetof(pats_t, mem)   /* (one before the effects' memory) */
#define PATS_SIZE_MEM offsetof(pats_t, kfm)   /* (one before KICK FX's) */
#define PATS_SIZE_KFM offsetof(pats_t, kn)    /* (one before the kick's notes on every step) */
#define PATS_SIZE_KN offsetof(pats_t, hits)   /* (one before the drums' HITS) */
/* LOAF BREAKER: each drum step's own settings (SEQ: a step held, K2-K4), a byte each: bits 0-1 HITS - 1 (it taps 1..4
 * times in its step), bits 2-4 CHANCE (0: always .. 7: one time in eight), bits 5-7 NUDGE (0 on the step .. 7 that
 * many 16ths of it late). The kick's 64 steps, then the others' 32 each; their own store object (OBJ_STEP). An older
 * save: none, and the pattern's HITS a drum (pats.hits) on each of its steps */
#define STEPB_N 192u
#define STEPS_MAGIC 0x31505453u           /* "STP1" */
typedef struct {
    uint32_t magic;
    uint8_t b[NPAT][STEPB_N];
    uint8_t tb[8][32];                   /* LOAF BREAKER: each track item's break (TRACKS K4): 0 the one playing, 1..
                                          * that break + 1 (NTRACKS x TRK_ITEMS; an older save: none) */
    uint8_t kx[KMEM_A][KX_N];            /* (appended) each kick memory's knobs, kx_put's order: ENV KNOB's choices,
                                          * CLEAN SUB, BASS (GLIDE, REV BASS, START, CURVE), MORPH and its target; the
                                          * kick playing's in set (selk_asg ..), here when another is picked */
    uint8_t tk[8][32];                   /* (appended) each track item's kick: 0 the one playing, 1.. KICK n (TRACKS K1;
                                          * NTRACKS x TRK_ITEMS; an older save: none) */
    uint8_t kxh[KMEM_A];                 /* (appended) each kick memory's selk_hi (kx's, as kx_put) */
    uint8_t kpre[4][9];                  /* (appended) LOAF BREAKER: STYLE's PRESET 1-4, the same for every kick: the
                                          * four knobs' codes (sk_code's), their values (0..200, sk_norm's), 1 stored */
#define NDROPS 8u
#define DM_N 12u
    uint8_t dm[NDROPS][DM_N];            /* (appended, 0.9.58, FLEXOR) DROP 1-8, each a whole drop: dm_put's order; the
                                          * one selected's live in set (drop_*), here when another is picked */
    uint8_t dsel;                        /* the drop selected (SEL + ENV's, SONG's pages'), 0..7 */
    uint8_t dtag;                        /* DM_TAG: dm and dsel set (an older save: every drop as its settings) */
} steps_t;
#define STEPS_SIZE_OLD offsetof(steps_t, tb)
#define STEPS_SIZE_TB offsetof(steps_t, kx)   /* (one before the kicks' own knobs) */
#define STEPS_SIZE_KX offsetof(steps_t, tk)   /* (one before the track items' kicks) */
#define STEPS_SIZE_TK offsetof(steps_t, kxh)  /* (one before the knobs' fifth bits) */
#define STEPS_SIZE_KXH offsetof(steps_t, kpre)   /* (one before STYLE's presets) */
#define STEPS_SIZE_KPRE offsetof(steps_t, dm)   /* (one before the drops, 0.9.58) */
_Static_assert(sizeof(steps_t) <= 3840u, "a store object holds 3840 bytes");

static steps_t steps PLAT_POOL;
/* LOAF BREAKER (0.9.58, FLEXOR: "customiser des drops comme si j'avais des patterns de drop ... en assigner des
 * différents dans les tracks"): DROP 1-8, each a whole drop: DROP's BUILD, AFTER, DROP BREAK, CRASH, BUILD KICK; BUILD's
 * STYLE, SWEEP, RISER, GAP, TEMPO RISE; BREAK's STILL / ROLL and ROLL FROM, and (11) what its GAP keeps. The one selected
 * plays SEL + ENV's drops and is what SONG's pages edit, in set; a track's DROP item may pick its own (TRACKS K2) */
#define DM_TAG 0xD7u
static void dm_put(uint8_t *m)           /* the drop set, into a memory (its GAP KEEPS, [11], is the memory's own) */
{
    m[0] = set.drop_bars, m[1] = set.drop_after, m[2] = set.drop_brk, m[3] = set.drop_crash, m[4] = set.drop_kick;
    m[5] = set.drop_style, m[6] = set.drop_sweep, m[7] = set.drop_riser, m[8] = set.drop_gap, m[9] = set.drop_accel;
    m[10] = set.bkeys.bk[BK_BROLL];
}
static void dm_get(const uint8_t *m)
{
    set.drop_bars = m[0], set.drop_after = m[1], set.drop_brk = m[2], set.drop_crash = m[3], set.drop_kick = m[4];
    set.drop_style = m[5], set.drop_sweep = m[6], set.drop_riser = m[7], set.drop_gap = m[8], set.drop_accel = m[9];
    set.bkeys.bk[BK_BROLL] = m[10];
}
static void drops_init(void)             /* every drop as the drop set, DROP 1 selected (an older save, RESET ALL) */
{
    uint32_t n;
    for (n = 0; n < NDROPS; n++) {
        dm_put(steps.dm[n]);
        steps.dm[n][11] = 0u;
    }
    steps.dsel = 0u;
    steps.dtag = DM_TAG;
}
static uint32_t drop_sel(void) { return steps.dsel % NDROPS; }

/* LOAF BREAKER (0.9.2, FLEXOR): KICK 11..20, as KICK 1..10 are kept elsewhere: the kick, its SYNTH, its knobs (kx, kxh)
 * and its KICK LAB; their own store object (OBJ_KMEM2, the hoover notes' old room), saved with the rest. An older save
 * has none: they begin as the built-in kicks (settings_defaults' order), the knobs as the ones playing, no LAB */
#define KM2_MAGIC 0x324D4B4Bu            /* "KKM2" */
typedef struct {
    uint32_t magic;
    kick_t kmem[KICK_MEMS - KMEM_A];
    int8_t ksmem[KICK_MEMS - KMEM_A][KS_N];
    uint8_t kx[KICK_MEMS - KMEM_A][KX_N];
    uint8_t kxh[KICK_MEMS - KMEM_A];
    kick_lab_t lab[KICK_MEMS - KMEM_A];
} km2_t;
_Static_assert(sizeof(km2_t) <= 3840u, "a store object holds 3840 bytes");
/* LOAF BREAKER (26 Nov 2026, 0.9.85, a TEST, FLEXOR, from issue #5: "motion control recording"; his choices: SEL + K1-K4
 * and BRK FLT, four motions, each pattern its own, "utiliser un motion sur l'étendue d'un pattern de 64 steps"): MOTION.
 * A motion: four lanes (SEL + K1..K4 as they were when recorded: the function each lane holds, 1 + SK_*), 64 steps
 * each (the pattern's bar64), a step 0..254 (the function's place, sk_norm) or MO_NONE (nothing there: the value
 * before holds). Each pattern (0..63) plays one, OFF or M1-M4 (`pat`). RAM (1.1 KB: the pool has no room), saved after
 * km2 in its object (OBJ_KMEM2 had 2 KB free; an older save's object is km2 alone: no motion) */
#define MO_N 8u                          /* (0.9.99, FLEXOR: "ok pour + de motion": M1-M8; 4 until 0.9.98) */
#define MO_N_OLD 4u
#define MO_LANES 4u
#define MO_STEPS 64u
#define MO_NONE 0xFFu
#define MO_TAG 0x4Du
typedef struct {
    uint8_t tag, rsv[3];
    uint8_t fn[MO_N][MO_LANES];          /* (each lane's function, 1 + SK_*; 0 empty) */
    uint8_t pat[64];                     /* (each pattern (NPAT_ALL, asserted below)'s motion: 0 OFF, a code of
                                          * motion.c's MO_KIND_NAME: 1..4 M1-M4, 8..11 M5-M8, the others chains) */
    uint8_t v[MO_N][MO_LANES][MO_STEPS];
} motion_t;
_Static_assert(sizeof(km2_t) + sizeof(motion_t) <= 3840u, "km2 and the motions share a store object");
#define MO_OLD_SIZE (4u + MO_N_OLD * MO_LANES + 64u + MO_N_OLD * MO_LANES * MO_STEPS)   /* (0.9.85-0.9.98's motion_t) */
static struct {                         /* (5 Dec 2026: km2 and the motions one after the other, as in OBJ_KMEM2: km2_save
                                          * writes them as they are, no copy; the pool's) */
    km2_t k;
#if !LB_CUT_MOTION
    motion_t m;
#endif
} kmo PLAT_POOL;
#define km2 kmo.k
#if LB_CUT_MOTION                        /* (no motion in RAM: nothing reads mo there; the object's bytes kept, km2_save) */
#define mo (*(motion_t *)(void *)lb_bu_buf)
#else
#define mo kmo.m
_Static_assert(offsetof(__typeof__(kmo), m) == sizeof(km2_t), "the motions right after km2, as saved");
#endif

extern uint8_t lb_bu_buf[];
static void mo_defaults(void)
{
    memset(&mo, 0, sizeof mo);
    memset(mo.v, MO_NONE, sizeof mo.v);
    mo.tag = MO_TAG;
}
static kick_t *kmem_at(uint32_t n)
{
    n %= KICK_MEMS;
    return n < KMEM_A ? &set.kmem[n] : &km2.kmem[n - KMEM_A];
}
static int8_t *ksmem_at(uint32_t n)
{
    n %= KICK_MEMS;
    return n < KMEM_A ? set.ksmem[n] : km2.ksmem[n - KMEM_A];
}
static uint8_t *kx_at(uint32_t n)
{
    n %= KICK_MEMS;
    return n < KMEM_A ? steps.kx[n] : km2.kx[n - KMEM_A];
}
static uint8_t *kxh_at(uint32_t n)
{
    n %= KICK_MEMS;
    return n < KMEM_A ? &steps.kxh[n] : &km2.kxh[n - KMEM_A];
}
static kick_lab_t *klmem_at(uint32_t n)
{
    n %= KICK_MEMS;
    return n < KMEM_A ? &klab.mem[n] : &km2.lab[n - KMEM_A];
}
static void km2_lab_clear(void)
{
    memset(km2.lab, 0, sizeof km2.lab);
}

/* LOAF BREAKER: 64 patterns, four groups of 16 (P1-16, P17-32, P33-48, P49-64). The group in RAM is pats.p, pats.kn,
 * pats.hits and steps.b (set.pattern its slot, set.pgrp the group); each group has its own three store objects
 * (OBJ_PG0, OBJ_KG0, OBJ_SG0 + g). A save writes the group in RAM to its own (OBJ_PAT and OBJ_STEP keep the tracks and
 * the rest, and the group in RAM: an older firmware reads that one as P1-16); another group comes in from its own (a
 * read: the sound plays on). Leaving a group whose patterns changed since: saved first while stopped, refused while
 * playing (a write stops the sound for a moment): SAVE or STOP first */
#define NGRP (MS_GRP1 ? 1u : 4u)
#define NPAT_ALL (NPAT * NGRP)
_Static_assert(sizeof(((motion_t *)0)->pat) == NPAT_ALL, "a motion for each pattern");
#define KH_SIZE (sizeof pats.kn + sizeof pats.hits)
/* (0.9.30: the snare's, hat's, clap's bars 3 and 4, every group's: dx_of below) */
#define DX_MAGIC 0x31435844u             /* "DXC1" */
#define DP2_N 9u
/* (31 Dec 2026, VERSION 45) what may come, by chance among chosen things: ui/drop2.c. A list's boxes a bit each (0: never touched), the place that came last
 * + 1; ord bits 0-1 the lists' ORDER (0 never said), bit 7 (the DROPS' record) in rotation; VARY's four as they came */
#define RT_N 10u
#define RT_KICK 4u
#define RT_BRK 5u
typedef struct { uint32_t m[RT_N]; uint8_t last[RT_N]; int8_t dv[4]; uint8_t ord; } drop_rt_t;
typedef struct {
    uint32_t magic;
    uint16_t b[NGRP][NPAT][6];           /* the snare's bars 3, 4, the hat's, the clap's */
#if LB_KM2
    /* (22 Dec 2026, MOTEUR 2) KICK 1..20's modes and settings (kick.h kick_src_t) after the drums' bars, in the same
     * object: a firmware without them reads its first part and lets the rest go (the store cuts it); a save before them, or
     * untagged: all 0, every kick as it sounded */
    uint32_t tag;                        /* K2_TAG */
    kick_src_t k[KICK_MEMS];
    uint8_t air, airl;                   /* the AIR key's amount (0: 60) and its LATCH (bit 0 on), every kick's */
    uint8_t crk, crkt;          /* the CRACK key's AMOUNT (0: 50), 1 + its LENGTH (0: 60); its LATCH OFF airl bit 1;
                                          * airl bits 2, 3: AIR, CRACK latched on at the SAVE, as KIL and X2 (sw_put) */
    uint8_t rs, rsa, mof[8], mofn, rsv;  /* (23 Dec 2026) the RSB key, every kick's: 0 not pressed yet, each kick's ROLL SUB
                                          * as set; RS_ON heard: a kick's own, or rsa (0: 100) where it has none; RS_OFF none */
    uint8_t dp[NDROPS][DP2_N];           /* (29 Dec 2026) DROP 1-8's EFFECT, LENGTH, FAKE, ENTRY, VARY: ui/drop2.c; a save before them: 0, as they were */
    drop_rt_t rt[NDROPS + 1u];           /* (31 Dec 2026) what may come in each, then which of the eight; a save before them: 0 */
#endif
} dx_t;
static dx_t dx PLAT_POOL;
#if LB_KM2
static __attribute__((noinline)) void dx_drops_from(uint32_t at)   /* (DROP 1-8's EFFECT and all that came with it, or what may come alone: none) */
{
    memset((uint8_t *)&dx + at, 0, sizeof dx - at);
}
#define K2_TAG 0x5332324Bu               /* "K22S" */
#define DX_OLD __builtin_offsetof(dx_t, tag)
_Static_assert(sizeof dx <= PLAT_STORE_MAX, "a store object holds 3840 bytes");
static kick_src_t *k2_at(uint32_t k) { return &dx.k[k % KICK_MEMS]; }
static uint32_t k2_air_key(void) { return dx.air && dx.air <= 100u ? dx.air : 60u; }   /* (the AIR key's amount) */
static uint32_t k2_crk_key(void) { return dx.crk && dx.crk <= 100u ? dx.crk : 50u; }   /* (the CRACK key's) */
static uint32_t k2_crk_time(void) { return dx.crkt && dx.crkt <= 101u ? (uint32_t)dx.crkt - 1u : 60u; }   /* (the CRACK key's LENGTH) */
enum { RS_OWN, RS_ON, RS_OFF };
static uint32_t k2_roll(void)
{
    uint32_t r = k2_now()->roll, s = bk_has(BKF_RSB) ? dx.rs : RS_OWN;
    return s == RS_OFF ? 0u : s == RS_ON && !r ? (dx.rsa && dx.rsa <= 100u ? dx.rsa : 100u) : r;
}
static void k2_keys_clear(void)          /* (RESET: AIR, CRACK and RSB let go, their settings as they come) */
{
    k2_air = k2_crk = dx.air = dx.airl = dx.crk = dx.crkt = dx.rs = dx.rsa = 0u;
}
/* the kicks' modes as last saved (or read): a group of patterns written on its own, left while stopped or parked then
 * PLAY stopped, writes this object for its drums' bars 3 and 4, never a mode only tried out: that waits for SAVE, as the
 * rest of its kick (dx_all, store_all's) */
#define DX_TAIL (sizeof dx - DX_OLD)
static uint8_t dx_kept[DX_TAIL], dx_all;
static void dx_swap(void)
{
    uint8_t *t = (uint8_t *)&dx.tag;
    uint32_t i;
    for (i = 0; i < DX_TAIL; i++) {
        uint8_t v = t[i];
        t[i] = dx_kept[i];
        dx_kept[i] = v;
    }
}
static int dx_save(void)
{
    int r;
    if (dx_all)
        memcpy(dx_kept, &dx.tag, DX_TAIL);
    dx_swap();
    r = plat_store_save(OBJ_DX, &dx, sizeof dx);
    dx_swap();
    return r;
}
#else
#define DX_OLD sizeof dx
#define dx_save() plat_store_save(OBJ_DX, &dx, sizeof dx)
#endif
#if LB_KM2 && !LB_CUT_MOTION
/* (23 Dec 2026) a motion's lane of a function a firmware before MOTEUR 2 hasn't (DARK RAW, COLOUR, AIR, ROLL SUB: SK_* 34
 * .. 37, in mo.fn 35 .. 38): that firmware takes any number and turns the kick's PRE EQ Q and its switches by it. So the
 * lane is saved empty, its values there, and its function in dx.mof, two bits a lane (mofn 1: they are ours).
 * op 0: dx.mof from the lanes (before dx_save); 1: those lanes empty; 2: back (an empty lane with values is one); 3: the
 * empty lanes' values out (that firmware has SAVEd since: it keeps the values, not dx.mof; our next SAVE made them all
 * DARK RAW's) */
#define MO_FN_OLD 34u
static void mo_new(uint32_t op)
{
    uint8_t *f = &mo.fn[0][0], *q = dx.mof, *v = &mo.v[0][0][0];
    uint32_t i, s;
    dx.mofn = 1u;
    for (i = 0; i < MO_N * MO_LANES; i++, f++, v += MO_STEPS) {
        uint32_t sh = (i & 3u) * 2u;
        if (*f > MO_FN_OLD) {
            if (op == 1u)
                *f = 0u;
            else if (!op)
                q[i >> 2] = (uint8_t)((q[i >> 2] & ~(3u << sh)) | (*f - MO_FN_OLD - 1u) << sh);
        } else if (!*f && op == 3u)
            memset(v, MO_NONE, MO_STEPS);
        else if (!*f && op == 2u) {
            for (s = 0; s < MO_STEPS && v[s] == MO_NONE; s++)
                ;
            if (s < MO_STEPS)
                *f = (uint8_t)(MO_FN_OLD + 1u + (q[i >> 2] >> sh & 3u));
        }
    }
}
#endif
static uint8_t dx_old;                   /* (a save before it: bits 5-7 of the lengths cleared as a group comes in) */
static const pat_t *dx_tp;
static uint8_t dx_tg, dx_ts;
static void dx_lens(void);
_Static_assert(offsetof(pats_t, hits) == offsetof(pats_t, kn) + sizeof(((pats_t *)0)->kn), "kn, hits: one run");
static uint32_t grp_sum;                 /* the group's hash as it came in or was saved */
static uint8_t grp_new;                  /* the group has none of its own objects yet (an older save's P1-16) */
static uint32_t pat_cur(void) { return set.pgrp % NGRP * NPAT + set.pattern % NPAT; }   /* 0..63 */
/* a pattern's own BRK SEQ pattern, set2.pbp[p] (0 none, 1 + its code, 0xFF THE BREAK): read and written here only (24 Dec
 * 2026). w: a code of the wheel, 0..PL_WHEEL - 1; PL_THEBREAK (0.9.138 reads it as none); PL_SAME, none */
static uint32_t pl_own_get(uint32_t p)
{
    uint32_t b = set2.pbp[p % 64u];
    return b == 0xFFu ? PL_THEBREAK : b && b <= PL_WHEEL ? b - 1u : PL_SAME;
}
static void pl_own_put(uint32_t p, uint32_t w)
{
    set2.pbp[p % 64u] = (uint8_t)(w == PL_THEBREAK ? 0xFFu : w < PL_WHEEL ? w + 1u : 0u);
}
static void pl_assign(void) { if (!pl_free) pl_own_put(pat_cur(), pl_in()); }   /* (the BRK SEQ pattern playing now the
                                          * pattern's own) */
static uint32_t grp_hash(void)
{
    const uint8_t *r[4] = {(const uint8_t *)pats.p, pats.kn[0], steps.b[0], (const uint8_t *)dx.b[set.pgrp % NGRP]};
    const uint32_t n[4] = {sizeof pats.p, KH_SIZE, sizeof steps.b, sizeof dx.b[0]};
    uint32_t h = 2166136261u, i, k;
    for (k = 0; k < 4u; k++)
        for (i = 0; i < n[k]; i++)
            h = (h ^ r[k][i]) * 16777619u;
    return h;
}
/* LOAF BREAKER (0.9.99, FLEXOR: "changer de groupe de patterns en jouant, sans SAVE OR STOP"): a group whose patterns
 * changed, left while playing, is kept here in RAM (its patterns, notes and hits, step bytes; its drums' bars 3-4 are
 * dx's, every group's) instead of being written (a write stops the sound): written once the FM-1 stops (park_poll), or
 * at SAVE; back to it, it comes from here (swapped with the group in RAM). One group parked at a time: leaving a
 * changed group while another is parked is refused as before, SAVE OR STOP */
typedef struct {
    pat_t p[NPAT];
    uint8_t kh[KH_SIZE];
    uint8_t sb[NPAT][STEPB_N];
} park_d_t;
/* (5 Dec 2026, FLEXOR: the RAM "grapillée") the parked group's place is also lb_bu_buf, app.h's APP_BACKUP_BUF: the
 * scratch the power-on reads go through and a USB restore's (backup.c). Neither while a group is parked: at power-on
 * none is, and a restore asked writes it first (app_backup_playing); park.on stays outside it. 3.8 KB of RAM back */
uint8_t lb_bu_buf[sizeof(park_d_t) > 3840u ? sizeof(park_d_t) : 3840u] __attribute__((aligned(8)));
#define parkd (*(park_d_t *)(void *)lb_bu_buf)
static struct {
    uint8_t on, g;
} park;
#if LB_AG
#define lu_free_bu() ((void)0)           /* (LEVEL measures nothing in lb_bu_buf nor in the pictures' words any more) */
#define lu_cancel() ((void)0)
#define lu_all ag.roll                   /* (LEVEL's kicks heard in silence, where MATCH ALL's were) */
#else
static void lu_free_bu(void);            /* (ui/kick.c: KICK › MORE › LEVEL's measure out of lb_bu_buf) */
#endif
static void lu_all_stop(void);           /* (ui/kick.c: LEVEL's MATCH ALL stopped, back on the kick it began on; AUTO GAIN's
                                          * kicks heard in silence, ui/autogain.c, the same) */
static uint8_t grp_unsaved;              /* (the group in RAM came back from park: changed whatever its hash) */
static int grp_changed(void) { return grp_new || grp_unsaved || grp_hash() != grp_sum; }
static uint8_t wiped;                    /* LOAF BREAKER (0.263): SYSTEM › RESET WIPE MEMORY done: nothing saved until a
                                          * restart (reset.c wipe_step) */
static int klab_save(void);
static int grp_save(void)                /* the group in RAM to its objects: 1 done */
{
    uint32_t g = set.pgrp % NGRP;
    int ok;
    if (wiped)
        return 0;
    ok = plat_store_save(OBJ_PG0 + g, pats.p, sizeof pats.p) == 0 &&
             plat_store_save(OBJ_KG0 + g, pats.kn, KH_SIZE) == 0 &&
             plat_store_save(OBJ_SG0 + g, steps.b, sizeof steps.b) == 0 &&   /* (LOAF BREAKER, 0.209: OBJ_NG0 + g, the
                                          * MELODY's notes, no more) */
             dx_save() == 0;             /* (0.9.30: the drums' bars 3 and 4, every group's) */
    if (ok) {
        if (set2.lgrp >> g & 1u) {       /* (3 Dec 2026: LOAF BREAKER's now, and set2 says so at once: a group saved
                                          * on its own, leaving it stopped, read back after a power-off) */
            set2.lgrp = (uint8_t)(set2.lgrp & ~(1u << g));
            (void)klab_save();
        }
        grp_sum = grp_hash();
        grp_new = 0u;
        grp_unsaved = 0u;
        dx_old = 0u;                     /* (OBJ_DX written: lengths of 64 kept from now on) */
    }
    return ok;
}
static int park_save(void)               /* (0.9.99) the parked group to its objects: 1 done (none parked: 1) */
{
    uint32_t g = park.g % NGRP;
    if (!park.on)
        return 1;
    if (wiped)
        return 0;
    if (plat_store_save(OBJ_PG0 + g, parkd.p, sizeof parkd.p) == 0 &&
        plat_store_save(OBJ_KG0 + g, parkd.kh, KH_SIZE) == 0 &&
        plat_store_save(OBJ_SG0 + g, parkd.sb, sizeof parkd.sb) == 0 && dx_save() == 0) {
        park.on = 0u;
        if (set2.lgrp >> g & 1u) {
            set2.lgrp = (uint8_t)(set2.lgrp & ~(1u << g));
            (void)klab_save();
        }
        return 1;
    }
    return 0;
}
static void park_swap(void)              /* (0.9.99) the group in RAM and the parked one, byte for byte */
{
    uint8_t *a[3] = {(uint8_t *)pats.p, pats.kn[0], steps.b[0]}, *b[3] = {(uint8_t *)parkd.p, parkd.kh, parkd.sb[0]};
    const uint32_t n[3] = {sizeof pats.p, KH_SIZE, sizeof steps.b};
    uint32_t k, i;
    for (k = 0; k < 3u; k++)
        for (i = 0; i < n[k]; i++) {
            uint8_t t = a[k][i];
            a[k][i] = b[k][i];
            b[k][i] = t;
        }
}
static const pat_t *grp_parked(uint32_t g)   /* (0.9.99: group g's patterns when parked, else 0: read from its objects) */
{
    return park.on && park.g == g % NGRP ? parkd.p : 0;
}
static int grp_has(uint32_t g)           /* the group's own objects there, whole */
{
    return lbs_size(OBJ_PG0 + g) == (int)sizeof pats.p && lbs_size(OBJ_KG0 + g) == (int)KH_SIZE &&
           lbs_size(OBJ_SG0 + g) == (int)sizeof steps.b;
}
static void grp_blank(void)              /* the group in RAM: 16 empty patterns (pat_defaults' own) */
{
    uint32_t i, k;
    for (i = 0; i < NPAT; i++) {
        for (k = 0; k < PAT_STEPS; k++) {
            pats.p[i].st[k][0] = 1u;
            pats.p[i].st[k][1] = pats.p[i].st[k][2] = pats.p[i].st[k][3] = 0u;
        }
        pats.p[i].lane[LANE_KICK] = pats.p[i].lane[LANE_SNARE] = pats.p[i].lane[LANE_HAT] = 0u;
        pats.p[i].kick2 = 0u;
        pats.p[i].st[6][3] = 27u;        /* (0.9.32, FLEXOR: every drum 32 steps, whatever the mode: PAT_ALL32) */
    }
    memset(pats.kn, 0, KH_SIZE);
    memset(steps.b, 0, sizeof steps.b);
}
static void grp_load(uint32_t g)         /* group g into RAM (none saved yet: empty) */
{
    g %= NGRP;
    if (!grp_has(g) || lbs_load(OBJ_PG0 + g, pats.p, sizeof pats.p) != (int)sizeof pats.p ||
        lbs_load(OBJ_KG0 + g, pats.kn, KH_SIZE) != (int)KH_SIZE ||
        lbs_load(OBJ_SG0 + g, steps.b, sizeof steps.b) != (int)sizeof steps.b) {
        grp_blank();
        memset(dx.b[g], 0, sizeof dx.b[g]);
    }
    set.pgrp = (uint8_t)g;
    dx_lens();
    grp_sum = grp_hash();
    grp_new = 0u;
    grp_unsaved = 0u;
}
/* LOAF BREAKER (0.9.26, FLEXOR): each kick's own FX section (EQ B, EQ S, FX1, FX2: set.keq, set.kfx, kfxx, kmbc),
 * KICK 1..20, kept here packed (every setting 0..1 as 16 bits) while another kick plays; set.* hold the kick playing's.
 * Its own store object (OBJ_KFXM); a save from before it: every kick with the FX section the kicks shared then */
#define KFXM_MAGIC 0x4D58464Bu           /* "KFXM" */
#define KFX_NF 31u                       /* (a slot's settings: p[3], mix, x[8], an MB COMP's 19) */
typedef struct {
    uint8_t b[4];                        /* type, on, the extras' type, the MB COMP's solo */
    uint16_t v[KFX_NF];
} kfxp_t;
typedef struct {
    uint32_t magic;
    struct {
        kfxp_t s[BRK_KFX_SLOTS];
        uint16_t eq[8];
    } k[KICK_MEMS];
    uint8_t bchn[8][8];                  /* (8 Dec 2026, FLEXOR: "des chains de break pattern ... B1 jusqu'à B8") SONG › BRK
                                          * CHAIN: 8 chains of BRK SEQ patterns, each 1 + a BRK SEQ code, 0 none (here: the
                                          * room set2's object no longer had); an older object, shorter: none */
    uint32_t spg[WK_NB];                 /* (8 Dec 2026, FLEXOR: the split redone) each break A's GRID: a bit a 16th, 1 B */
    uint8_t spd[WK_NB];                  /* its DISPO (bits 0-3, SPD_*), bit 4 B at its own pitch */
    uint8_t spl[WK_NB];                  /* B's LEVEL: 1 + %, 0 100 % */
    uint8_t spc;                         /* SPLIT+ K4 CHANGE: 0 CUT, 1 BY SPLIT (one loop old + new, then the new) */
    kick_wv_t kwv[KICK_MEMS];            /* (9 Dec 2026, FLEXOR: "une wavetable de distorsion") each kick memory's WAVE
                                          * (kick.h kick_wv_t); an older object: off */
    kick_me_t kme[KICK_MEMS];            /* (19 Dec 2026, FLEXOR: "le moteur de kick ultime", GABBERKIX's ideas in LOAF's
                                          * own code) each kick memory's MID EQ (four bells between DISTO and TERROR 2)
                                          * and GLUE (a clip of the whole kick); an older object: off */
#if MS_SCENE
    uint8_t sck[NPAT_ALL], scb[NPAT_ALL], cth[8];   /* PROTOTYPE: each pattern's own KICK and BREAK (0 SAME, 1 + n) */
#endif
#if LB_MYK
    uint16_t myk[18];                    /* (27 Dec 2026) HOME > MY KEYS: a word a white key, MY_TAG, one spare (ui/mykeys.c); an older object: as
                                          * they start. A SAVE on a firmware without it keeps none */
#endif
#if LB_BK4 || LB_BIG                     /* (the VST keeps the CUSTOM's whatever it plays of it: an FM-1's save there and back loses nothing) */
    uint8_t bk4[16];                     /* (27 Dec 2026) the black keys' fourth row: the eleven, OCT-, OCT+, 1 + BKF_*, 0 none; three spare. An older
                                          * object: none */
#endif
#if LB_FX2 || LB_BIG
    uint8_t o2k[16];                     /* (27 Dec 2026, VERSION 28) EFFECTS 2's K3, 1 + its place (dsp/ovl2.h), 0: the two bits it had (ui/ovl2.c). An
                                          * older object: none; a firmware before it keeps none, and plays those two bits, the nearest of its four */
#endif
#if LB_BIG
    uint8_t rtb[29];                     /* (31 Dec 2026, VERSION 45) the VST alone: the breaks (+ 1, 0 none) the boxes of a drop's BREAK are, after SAME and NEXT: 29 at
                                          * most, of the whole library, the same for the eight drops (ui/drop2.c rt_place). Which: the VST's core writes them */
    uint32_t rtd;                        /* (those a drop on RANDOM draws from while nobody chose: the FM-1's own; an older object: none yet) */
#endif
} kfxm_t;
#define KFXM_SPL offsetof(kfxm_t, spg)
#define KFXM_OLD offsetof(kfxm_t, bchn)
#define KFXM_WV offsetof(kfxm_t, kwv)
#define KFXM_ME offsetof(kfxm_t, kme)
#if LB_MYK
#define MY_TAG 0x4D59u
#if LB_MYOPT
#define MY_THERE (kfxm.myk[17] >> 1 & 3u)   /* (GLO, SETUP: bit 1 the slices' place everywhere, bit 2 HOME's tab alone; none: not in sight) */
#else
#define MY_THERE 1u
#endif
#define KFXM_END offsetof(kfxm_t, myk)
#else
#define KFXM_END sizeof(kfxm_t)
#endif
static kfxm_t kfxm PLAT_POOL;
#if LB_MYK
#define MY_B 6u                          /* (ui/mykeys.c MY_BLACK: 1 + BKF_* from bit 3) */
static int my_has(uint32_t f)
{
    uint32_t i;
    for (i = 0; i < 16u && MY_THERE; i++)
        if ((kfxm.myk[i] & 0x3FFu) == ((f + 1u) << 3 | MY_B))
            return 1;
    return 0;
}
#endif
#if LB_BK4
static uint32_t b4_fn(uint32_t j) { return j < 13u && BK_THERE1(kfxm.bk4[j]) ? kfxm.bk4[j] : 0u; }
#endif
                                         /* (in the pool, for the RAM; in RAM 0.9.99-0.9.103, the dub line longer) */
#if LB_BIG
/* (the VST, 9 Dec 2026: its 128 breaks' splits and the WAVE pass PLAT_STORE_MAX: the rest in OBJ_KFXMB) */
_Static_assert(sizeof(kfxm_t) <= 2u * PLAT_STORE_MAX, "kfxm fits its objects");
static int kfxm_save(void)
{
    return plat_store_save(OBJ_KFXM, &kfxm, PLAT_STORE_MAX) == 0 &&
                   plat_store_save(OBJ_KFXMB, (uint8_t *)&kfxm + PLAT_STORE_MAX, sizeof kfxm - PLAT_STORE_MAX) == 0
               ? 0 : -1;
}
static int kfxm_load(void)               /* (15 Dec 2026: an object of WK_OLD breaks' splits remapped, as kx2_load) */
{
    int n = lbs_load(OBJ_KFXM, lb_old, PLAT_STORE_MAX), m;
    uint32_t t;
    if (n < (int)PLAT_STORE_MAX)
        m = 0;
    else
        m = lbs_load(OBJ_KFXMB, lb_old + PLAT_STORE_MAX, sizeof kfxm - PLAT_STORE_MAX);
    if (n <= 0)
        return n;
    t = (uint32_t)n + (m > 0 ? (uint32_t)m : 0u);
    if (t >= KFXM_ME || t <= KFXM_SPL) { /* (from KFXM_ME: WK_NB breaks already, whole or, 0.9.134 .. 0.9.136, ending with the WAVE) */
        memcpy(&kfxm, lb_old, t);
        return (int)t;
    }
    {
        const uint32_t S = (uint32_t)KFXM_SPL, D = (uint32_t)offsetof(kfxm_t, spd), L = (uint32_t)offsetof(kfxm_t, spl),
                       C = (uint32_t)offsetof(kfxm_t, spc);
        const lb_seg_t g[] = {{0, 0, S}, {S, S, 4u * WK_OLD}, {S + 4u * WK_OLD, D, WK_OLD}, {S + 5u * WK_OLD, L, WK_OLD},
                              {S + 6u * WK_OLD, C, (uint32_t)sizeof kfxm - C}};
        memset(kfxm.spg, 0, KFXM_WV - KFXM_SPL);
        return (int)lb_remap((uint8_t *)&kfxm, g, sizeof g / sizeof g[0], t);
    }
}
#else
_Static_assert(sizeof(kfxm_t) <= 3840u, "a store object holds 3840 bytes");
#define kfxm_save() plat_store_save(OBJ_KFXM, &kfxm, sizeof kfxm)
#define kfxm_load() lbs_load(OBJ_KFXM, &kfxm, sizeof kfxm)
#endif
static float *kfx_f(uint32_t j, uint32_t i)   /* the kick FX slot j's setting i (KFX_NF of them) */
{
    brk_fxslot_t *s = &set.kfx[j % BRK_KFX_SLOTS];
    brk_fxx_t *x = &set.kfxx[j % BRK_KFX_SLOTS];
    brk_mbc_t *m = &set.kmbc[j % BRK_KFX_SLOTS];
    if (i < 3u)
        return &s->p[i];
    if (i == 3u)
        return &s->mix;
    if (i < 12u)
        return &x->x[i - 4u];
    i -= 12u;
    if (i < 15u) {
        float *b[5] = {m->thr, m->ratio, m->att, m->rel, m->gain};
        return &b[i / 3u][i % 3u];
    }
    return i == 15u ? &m->xlo : i == 16u ? &m->xhi : i == 17u ? &m->knee : &m->out;
}
static uint16_t kfx_q(float v) { return (uint16_t)(brk_clampf(v, 0.0f, 1.0f) * 65535.0f + 0.5f); }
static void kfx_put(uint32_t n)          /* the kick playing's FX section into kick n's place */
{
    uint32_t j, i;
    n %= KICK_MEMS;
    for (j = 0; j < BRK_KFX_SLOTS; j++) {
        kfxp_t *p = &kfxm.k[n].s[j];
        p->b[0] = set.kfx[j].type;
        p->b[1] = set.kfx[j].on;
        p->b[2] = set.kfxx[j].type;
        p->b[3] = set.kmbc[j].solo;
        for (i = 0; i < KFX_NF; i++)
            p->v[i] = kfx_q(*kfx_f(j, i));
    }
    for (i = 0; i < 8u; i++)
        kfxm.k[n].eq[i] = kfx_q(set.keq[i]);
}
static void kfx_get(uint32_t n)          /* kick n's FX section, the one playing's now */
{
    uint32_t j, i;
    n %= KICK_MEMS;
    for (j = 0; j < BRK_KFX_SLOTS; j++) {
        const kfxp_t *p = &kfxm.k[n].s[j];
        set.kfx[j].type = p->b[0] < BRK_NFXT ? p->b[0] : FXT_EMPTY;
        set.kfx[j].on = p->b[1];
        set.kfxx[j].type = p->b[2];
        set.kmbc[j].solo = p->b[3];
        for (i = 0; i < KFX_NF; i++)
            *kfx_f(j, i) = (float)p->v[i] * (1.0f / 65535.0f);
    }
    for (i = 0; i < 8u; i++)
        set.keq[i] = (float)kfxm.k[n].eq[i] * (1.0f / 65535.0f);
}
static kick_wv_t *kwv_at(uint32_t k) { return &kfxm.kwv[k % KICK_MEMS]; }
static kick_me_t *kme_at(uint32_t k) { return &kfxm.kme[k % KICK_MEMS]; }
/* (9 Dec 2026, FLEXOR: "dans la Wavetable ... tous les types de disto qu'il y a déjà dans Disto Plus ... remplacer
 * complètement cet endroit"; "plusieurs [tables] sélectionnables") D+ TYPE is DISTO's place in a wavetable: the kick
 * playing's table (0 CLASSIC: D+'s nine types) and POSITION (0..KICK_WV_POS, ten a curve); an untagged kwv (an older
 * save, a built-in PRESET) reads D+ TYPE n as CLASSIC's curve n. dt_set tags it and writes KICK_T_TYPE the nearest old
 * type (an older firmware, the VST until it follows) */
static uint32_t dt_table(void)
{
    const kick_wv_t *w = kwv_now();
#if LB_CUT_WT
    return 0u * (uint32_t)KICK_WV_ON(w);  /* (the CUSTOM: CLASSIC alone) */
#else
    return KICK_WV_ON(w) ? (uint32_t)(w->tag & 15u) : 0u;
#endif
}
static uint32_t dt_pos(void)
{
    const kick_wv_t *w = kwv_now();
    uint32_t t = KICK_T_TYPE(&set.kick);
    if (KICK_WV_ON(w))
        return w->pos > KICK_WV_POS ? KICK_WV_POS : w->pos;
    return t < KICK_T_TYPES ? t * 10u : 0u;
}
static void dt_set(uint32_t table, uint32_t pos)
{
    static const uint8_t LEG[KICK_WT_TABLES * KICK_WT_CURVES] = KICK_WT_LEGS;
    kick_wv_t *w = kwv_now();
    if (!KICK_WV_ON(w))
        w->scan = 0;
    table %= KICK_WT_TABLES;
    pos = pos > KICK_WV_POS ? KICK_WV_POS : pos;
    w->tag = (uint8_t)(KICK_WV_TAG | table);
    w->pos = (uint8_t)pos;
    KICK_T_TYPE(&set.kick) = LEG[table * KICK_WT_CURVES + (pos + 5u) / 10u];
}
static void kfx_all(void)                /* every kick with the FX section playing (an older save, a reset) */
{
    uint32_t k;
    kfxm.magic = KFXM_MAGIC;
    for (k = 0; k < KICK_MEMS; k++)
        kfx_put(k);
}
/* LOAF BREAKER (0.9.32, FLEXOR): TERROR's and SPINE's part outside kick_t: their SYNTH (DROP +20, TIME 167 ms, SHAPE
 * -50: a pure sine), TAIL + DRIVE 100 and the KICK EQ's gains (LOW +6.2 dB until 0.9.46, +5 dB since); ui/kick.c kpre_extra
 * on the kick playing, kmem_extra on a kick memory as it begins */
/* LOAF BREAKER: a built-in kick's part outside kick_t (0.9.32 TERROR and SPINE; 0.9.39 every preset but ROTTERDAM and
 * DISTORTO, FLEXOR): its SYNTH (KS_*), its LAB (TAIL MODE, NOTE, CURVE, TAIL FILTER, its time, TAIL + DRIVE) and its
 * KICK EQ (LOW, MID, HIGH: 0.5 + dB / 24; 0.9.47, FLEXOR: flat but TERROR's and SPINE's LOW +5 dB, and never a band
 * above +5 dB, KT_EQ_MAX); 0: none, the SYNTH and the LAB cleared, the EQ as it was */
typedef struct {
    uint8_t on;
    int8_t syn[KS_N];
    uint8_t mode, note, curve, filt, ftime, drive;
    float eq[3];
} kt_x_t;
#define KT_DB(d) (0.5f + (d) / 24.0f)
#define KT_EQ_MAX KT_DB(5.0f)            /* (0.9.47, FLEXOR: no built-in kick's EQ band above +5 dB, now or later) */
static const kt_x_t KT_X[KICK_PRESETS] = {
    {1, {10, 0, -50, 0, 0, 0, 0, 0}, 1, 0, 0, 0, 0, 0, {0.5f, 0.5f, 0.5f}},           /* 909 */
    {1, {0, 0, -30, 0, 25, 10, 0, 0}, 1, 0, 0, 0, 0, 0, {0.5f, 0.5f, 0.5f}},          /* TECHNO */
    {1, {15, 0, 0, 0, 0, 0, 30, 0}, 1, 0, 0, 20, 60, 0, {0.5f, 0.5f, 0.5f}},   /* EARLY HC */
    {0, {0}, 0, 0, 0, 0, 0, 0, {0.5f, 0.5f, 0.5f}},                                          /* ROTTERDAM */
    {1, {0}, 1, 0, 0, 35, 60, 0, {0.5f, 0.5f, 0.5f}},                         /* INDUSTRIAL */
    {0, {0}, 0, 0, 0, 0, 0, 0, {0.5f, 0.5f, 0.5f}},                                          /* DISTORTO */
    {1, {20, 12, -50, 0, 0, 0, 0, 0}, 1, 0, 0, 0, 0, 100, {KT_DB(5.0f), 0.5f, 0.5f}},              /* TERROR (TIME 12:
                                          * 120 ms x 2^0.48, 167 ms) */
    {1, {20, 12, -50, 0, 0, 0, 0, 0}, 0, 0, 0, 0, 0, 100, {KT_DB(5.0f), 0.5f, 0.5f}},              /* SPINE (CLASSIC) */
    {1, {10, 0, -40, 0, 0, 0, 0, 0}, 1, 0, 0, 20, 60, 40, {0.5f, 0.5f, 0.5f}},   /* 909 DRIVE */
    {1, {0}, 1, 0, 0, 15, 60, 70, {0.5f, 0.5f, 0.5f}},                        /* GABBER */
    {1, {15, 10, -40, 0, 0, 0, 0, 0}, 1, 8, 0, 15, 60, 85, {0.5f, 0.5f, 0.5f}},   /* MILLENNIUM */
    {1, {0, 0, 0, 0, 20, 0, 0, 0}, 1, 0, 0, 45, 55, 0, {0.5f, 0.5f, 0.5f}},   /* DOOMCORE */
};
static int kt_extra(uint32_t p, int8_t *syn, kick_lab_t *lab, float *eq)   /* (after the SYNTH and the LAB cleared;
                                          * 1: it has its own, the EQ set) */
{
    const kt_x_t *x = &KT_X[p % KICK_PRESETS];
    uint32_t j;
    if (!x->on)
        return 0;
    for (j = 0; j < KS_N; j++)
        syn[j] = x->syn[j];
    lab->mode = x->mode;
    lab->note = x->note;
    lab->curve = x->curve;
    lab->filt = x->filt;
    lab->ftime = x->ftime;
    lab->drive = x->drive;
    for (j = 0; j < 3u; j++)
        eq[j] = x->eq[j] > KT_EQ_MAX ? KT_EQ_MAX : x->eq[j];   /* (never above +5 dB) */
    return 1;
}
static void kmem_extra(uint32_t k)       /* (0.9.33, FLEXOR: kick memory k as it begins, its built-in (kmem_pre: KICK 7
                                          * TERROR, KICK 8 SPINE): its PRESET stored, its rest (kt_extra); after
                                          * the LAB cleared and the FX sections set) */
{
    uint32_t p = kmem_pre(k), i;
    float e[3];
    klmem_at(k)->pre = (uint8_t)(p + 1u);
    memset(ksmem_at(k), 0, KS_N);        /* (24 Dec 2026: here, for whoever calls: RESET ALL left KICK 15 the SYNTH it had) */
    if (kt_extra(p, ksmem_at(k), klmem_at(k), e))
        for (i = 0; i < 3u; i++)
            kfxm.k[k % KICK_MEMS].eq[i] = kfx_q(e[i]);
}
static void kmem_extras(void)            /* (every memory: a new FM-1, RESET ALL, RESET's ALL KICKS) */
{
    uint32_t k;
    for (k = 0; k < KICK_MEMS; k++)
        kmem_extra(k);
    klab.cur = *klmem_at(ks_now());   /* (the kick playing's LAB: its memory's) */
    for (k = 0; k < KS_N; k++)
        set.ksyn[k] = ksmem_at(ks_now())[k];
}
static uint8_t bu_held;                  /* (a backup streaming over USB: no saving meanwhile, backup.c) */
static int km2_save(void)                /* (KICK 11-20; the motions behind them in the same object: no longer played,
                                          * read back and written again as they were, for 0.9.138; the parked group is
                                          * saved first, store_all: lb_bu_buf is free) */
{
#if !LB_CUT_MOTION                       /* (km2, then the motions, one object: kmo as it is) */
    int r;
#if LB_KM2
    mo_new(1u);                          /* (its lanes of a new function: saved empty, then back) */
#endif
    r = plat_store_save(OBJ_KMEM2, &kmo, sizeof kmo);
#if LB_KM2
    mo_new(2u);
#endif
    return r;
#else
    int n;
    lu_free_bu();
    n = lbs_load(OBJ_KMEM2, lb_bu_buf, 3840u);
    if (n < (int)sizeof km2)
        n = (int)sizeof km2;
    memcpy(lb_bu_buf, &km2, sizeof km2);
    return plat_store_save(OBJ_KMEM2, lb_bu_buf, (uint32_t)n);
#endif
}
_Static_assert(sizeof kls <= 3840u, "the KICK LAB and set2 fit one object");
static int klab_save(void)               /* (0.9.95: the KICK LAB and set2 after it, one object: kls as it is) */
{
    return plat_store_save(OBJ_KLAB, &kls, sizeof kls);
}
static void sw_put(void);              /* (2 Dec 2026: the latched switches into set2.sw) */
static void un_put(void);              /* (4 Dec 2026: the player's breaks' names into set2) */
static void un_fix(void);              /* (24 Dec 2026: the sixth break's number, after the player's own) */
static uint8_t sc_b0;                    /* (25 Dec 2026, scene.c: + 1, the break there was before patterns to come asked for theirs: turned past, stopped,
                                          * they give it back) */
static int set_save(void)                /* (the settings; the break in them, and its keys, the one there is, not the one of a pattern to come: a chain
                                          * kept while its second played came back on it with the third's break) */
{
    uint8_t b = set.brk;
    int r;
    if (sc_b0) {
        set.brk = (uint8_t)(sc_b0 - 1u);
        (void)wk_take();
    }
    r = plat_store_save(OBJ_SETTINGS, &set, sizeof set) == 0;
    if (sc_b0) {
        set.brk = b;
        (void)wk_take();
    }
    return r;
}
static uint8_t drop_kick_back;           /* (track.c, main.c: + 1, the kick there was before a build's own; 0 none) */
static void kick_mem_go(uint32_t n);     /* (kick.c) */
static int chs_held(void);               /* (ui/main.c: CHAOS on only while its key is down) */
static int store_all(void)               /* SAVE: the settings, the patterns (the group in RAM too), the steps: 1 done */
{
    int r;
    uint8_t bk, cs = kx2.ch_sw;
    if (wiped || bu_held)                /* (LOAF BREAKER, 0.263: WIPE MEMORY done: nothing saved until a restart) */
        return 0;
    lu_all_stop();                       /* (18 Dec 2026: KICK › MORE › LEVEL's MATCH ALL going on: stopped, its kick
                                          * back, the one saved) */
    bk = drop_kick_back ? set.kslot : 255u;
    if (bk < 255u)                       /* (28 Dec 2026: in a build that has a kick of its own: the player's back in hand to be saved, as `sc_b0` the
                                          * break, then the build's again; the engine hears of neither, apply_flush comes after) */
        kick_mem_go(drop_kick_back - 1u);
    if (chs_held())                      /* (28 Dec 2026: CHAOS on for as long as CHS, LATCH OFF, is down came back by itself at power-on) */
        kx2.ch_sw = CH_SW | 1u;
    un_fix();                            /* (a bank of the player's half written: the numbers saved are this one's) */
    dm_put(steps.dm[drop_sel()]);        /* (0.9.58: the drop selected, as set, into its memory) */
    if (set2.ltok[0] < 0x10u) {          /* (3 Dec 2026, issue #6: LOAF BREAKER's mark, made once, then the same) */
        uint32_t r = (plat_ticks24() ^ plat_ms() * 2654435761u) >> 7;
        set2.ltok[0] = (uint8_t)(0x10u + r % 0xF0u);
        set2.ltok[1] = (uint8_t)(r >> 8);
    }
    set.bta_on = set2.ltok[0];
    set.mel_vol = set2.ltok[1];
#if LB_KM2
    dx.airl = (uint8_t)((dx.airl & 3u) | (k2_air && dx.airl & 1u ? 4u : 0u) | (k2_crk && !(dx.airl & 2u) ? 8u : 0u));
#if !LB_CUT_MOTION
    mo_new(0u);
#endif
    dx_all = 1u;                         /* (the kicks' modes too: dx_save) */
    r = set_save() && plat_store_save(OBJ_PAT, &pats, sizeof pats) == 0 &&
        plat_store_save(OBJ_STEP, &steps, sizeof steps) == 0 && grp_save() && park_save();
    dx_all = 0u;
    r = r &&
#else
    r = set_save() && plat_store_save(OBJ_PAT, &pats, sizeof pats) == 0 &&
        plat_store_save(OBJ_STEP, &steps, sizeof steps) == 0 && grp_save() && park_save() &&
#endif
        (sw_put(), un_put(), klab_save() == 0) &&
        km2_save() == 0 &&               /* (KICK 11..20, 0.9.2; 0.9.85 the motions after them) */
        (kfx_put(set.kslot), kfxm_save() == 0) &&   /* (each kick's FX, 0.9.26) */
        (wk_store(), kx2_save() == 0);   /* (each kick's TOK and TAIL GATE, 0.9.45; each
                                          * break's white keys, 0.9.71) */
    kx2.ch_sw = cs;
    if (bk < 255u)
        kick_mem_go(bk);
    return r;
}
static int save_now(void)                /* (SAVE, AUTO SAVE, the Studio's: store_all; 28 Dec 2026: refused, SAVE stays lit and AUTO SAVE tries again) */
{
    int r = store_all();
    set_dirty = !(r || wiped);
    return r;
}
/* LOAF BREAKER (24 Nov 2026): fm1-base's backup and restore (app.h APP_BACKUP_*; the VST sends and fetches through it) */
static int playing_now(void);          /* (seq.c) */
static int park_save(void);
int app_backup_playing(void)             /* (a backup or a restore asked: playing, refused; 5 Dec 2026: stopped, a parked
                                          * group written first, its place a restore's scratch) */
{
    if (playing_now())
        return 1;
    (void)park_save();
    lu_free_bu();                        /* (18 Dec 2026: a restore's scratch, not LEVEL's measure's) */
    return 0;
}
void app_backup_flush(void) { (void)save_now(); }   /* (stopped: everything as it is now, saved first) */
void app_backup_hold(int on) { bu_held = (uint8_t)(on != 0); }
void app_backup_restored(void) { plat_restart(); }   /* (everything read again, as at power-on) */
/* LOAF BREAKER: the kick memory k's knobs from the ones playing (kx_put), the ones playing from k's (kx_get); kx_all:
 * every memory's as the ones playing (an older save, RESET ALL) */
static void kx_put(uint32_t k)
{
    uint8_t *x = kx_at(k % KICK_MEMS);
    x[0] = set.selk_asg;
    x[1] = set.selk_asg2;
    x[2] = set.csub;
    memcpy(x + 3, set.kbass, 4);
    x[7] = set.kmorph;
    x[8] = set.kmorph_to;
    (*kxh_at(k % KICK_MEMS)) = set.selk_hi;
    memcpy(set2.skxm[k % KICK_MEMS], set2.skx, 4u);   /* (0.9.95: the codes' bits past five) */
}
static void kx_get(uint32_t k)
{
    const uint8_t *x = kx_at(k % KICK_MEMS);
    set.selk_asg = x[0];
    set.selk_asg2 = x[1];
    set.csub = x[2];
    memcpy(set.kbass, x + 3, 4);
    set.kmorph = x[7];
    set.kmorph_to = x[8];
    set.selk_hi = (*kxh_at(k % KICK_MEMS));
    memcpy(set2.skx, set2.skxm[k % KICK_MEMS], 4u);
}
static void kx_all(void)
{
    uint32_t k;
    for (k = 0; k < KICK_MEMS; k++)
        kx_put(k);
}
static void km2_defaults(void)           /* (KICK 11..20 as they begin: a save from before them, 0.9.2) */
{
    uint32_t k;
    km2.magic = KM2_MAGIC;
    for (k = KMEM_A; k < KICK_MEMS; k++) {
        kick_preset(kmem_at(k), kmem_pre(k));
        kmem_at(k)->volume = set.kick.volume;
        kx_put(k);
    }
    km2_lab_clear();
    for (k = KMEM_A; k < KICK_MEMS; k++)   /* (their PRESET, TERROR's and SPINE's rest: KICK 15, 16) */
        kmem_extra(k);
}
static uint8_t *stepb(uint32_t pi, uint32_t d, uint32_t s)   /* pattern pi, drum d (DR_*), its step s */
{
    d %= NDRUMS;
    return &steps.b[pi % NPAT][d == DR_KICK ? (s & 63u) : 64u + (d - 1u) * 32u + (s & 31u)];
}
/* LOAF BREAKER (0.9.97, FLEXOR: "pouvoir choisir entre OH et HH"): each hat step closed (HH) or open (OH), a bit a
 * step (1-32; 33-64 share them, as stepb), in steps.b's spare bytes 160..163 (the MELODY's old place, 0.198-0.208),
 * 164-165 'O' 'H' a tag (an older save's leftovers: all closed); with the patterns, their groups and the backup */
#define HO_AT 160u
static int hat_open(uint32_t pi, uint32_t s)
{
    const uint8_t *b = steps.b[pi % NPAT];
    s &= 31u;
    return b[HO_AT + 4u] == 'O' && b[HO_AT + 5u] == 'H' && (b[HO_AT + s / 8u] >> (s & 7u) & 1u);
}
static void hat_open_set(uint32_t pi, uint32_t s, int on)
{
    uint8_t *b = steps.b[pi % NPAT];
    s &= 31u;
    if (b[HO_AT + 4u] != 'O' || b[HO_AT + 5u] != 'H') {
        b[HO_AT] = b[HO_AT + 1u] = b[HO_AT + 2u] = b[HO_AT + 3u] = 0u;
        b[HO_AT + 4u] = 'O';
        b[HO_AT + 5u] = 'H';
    }
    if (on)
        b[HO_AT + s / 8u] |= (uint8_t)(1u << (s & 7u));
    else
        b[HO_AT + s / 8u] &= (uint8_t)~(1u << (s & 7u));
}
/* (29 Nov 2026, FLEXOR: "un roll 3/16 assigné à un step"): each break step's ROLL (BRK_SROLL_*, 0 none), a nibble a
 * step in steps.b's spare bytes 168..183 (the MELODY's old place too), 166-167 'R' 'L' the tag (an older save's
 * leftovers: none); with the patterns, their groups, undo and copy as steps.b */
#define SR_AT 166u
static uint32_t sroll_of(uint32_t pi, uint32_t s)
{
    const uint8_t *b = steps.b[pi % NPAT];
    uint32_t v;
    s &= 31u;
    if (b[SR_AT] != 'R' || b[SR_AT + 1u] != 'L')
        return 0u;
    v = (uint32_t)(b[SR_AT + 2u + s / 2u] >> (s & 1u) * 4u) & 15u;
    return v < BRK_SROLL_N ? v : 0u;
}
static void sroll_set(uint32_t pi, uint32_t s, uint32_t v)
{
    uint8_t *b = steps.b[pi % NPAT];
    s &= 31u;
    if (b[SR_AT] != 'R' || b[SR_AT + 1u] != 'L') {
        memset(&b[SR_AT + 2u], 0, 16u);
        b[SR_AT] = 'R';
        b[SR_AT + 1u] = 'L';
    }
    b[SR_AT + 2u + s / 2u] = (uint8_t)((b[SR_AT + 2u + s / 2u] & (s & 1u ? 0x0Fu : 0xF0u)) |
                                       (v % BRK_SROLL_N) << (s & 1u) * 4u);
}
static void steps_defaults(void)          /* (none: from the patterns' HITS) */
{
    uint32_t pi, d, s;
    steps.magic = STEPS_MAGIC;
    memset(steps.tk, 0, sizeof steps.tk);
    memset(steps.tb, 0, sizeof steps.tb);
    for (pi = 0; pi < NPAT; pi++)
        for (d = 0; d < NDRUMS; d++)
            for (s = 0; s < (d == DR_KICK ? 64u : 32u); s++) {
                uint32_t h = pats.hits[pi][d];
                *stepb(pi, d, s) = (uint8_t)(h >= 2u && h <= 4u ? h - 1u : 0u);
            }
}
_Static_assert(sizeof pats <= 3840u, "a store object holds 3840 bytes");
/* LOAF BREAKER: BUILD and DROP. SEL clicked three times, playing (build_n, the main loop): from the next bar the
 * drums' steps give way to a snare roll that speeds up (quarters, eighths, 16ths, then 32nds, a quarter of the build
 * each), louder and louder, the whole mix high-passed higher and higher under a rising noise; after its bars (DROP's
 * BUILD: 1, 2, 4, 8; none: the bar playing ends in the drop; or three clicks again: at the next bar),
 * the DROP: everything back at once, the next pattern's drums from its first step (drum_next, ready from the main
 * loop), a crash on it (drop_n counts them: the screen flashes and moves to that pattern) */
static const uint8_t DROP_BARS[5] = {0u, 1u, 2u, 4u, 8u};   /* the build's bars (DROP's K1) */
/* (29 Nov 2026, FLEXOR: "le moment où il s'active c'est toujours à la fin d'un break, jamais au milieu, donc après le
 * 16ème pas"): the drop comes at the break's loop end, never after its first bar: the loop in 16ths since the pattern
 * began (the break's two bars; BREAK TIME HALF four); a build starts so that it ends there */
static uint32_t loop_len16(void) { return set.bkeys.bk[BK_BHALF] & 1u ? 64u : (set.bkeys.bk[BK_BHALF] & 3u) == 2u ? 16u : 32u; }   /* (DOUBLE: 16) */
static volatile uint8_t build_bars = 4u; /* the next build's (the main loop's, as it asks for it) */
static volatile uint32_t build_len;      /* the build's steps (the render's) */
static volatile uint8_t build_wait;      /* asked for: it starts at the next bar (none: the drop at this bar's end) */
static volatile uint8_t ch_dm;           /* (15 Dec 2026, FLEXOR: "si je suis dans une chaîne ... le drop ... tombera
                                          * toujours ... sur le pattern 5 ou sur le pattern 1"): a chain's drop, the
                                          * drop's step ch_dt (since PLAY, as play_pos: a place of the chain's start or
                                          * half) instead of the loop's end; the build ends on it */
static volatile uint16_t ch_dt;
static int8_t ch_drow = -1;              /* (the place the chain's drop lands on, -1 none; BRK CHAIN's 8 + it) */
static volatile float drop_gain = 1.0f;  /* the crash's level */
static volatile uint8_t b_gapm;          /* (0.9.26, FLEXOR: what the GAP keeps: 0 nothing, 1 the break, 2 the drums, 3
                                          * the echoes (the sources quiet, the FX ringing on); a track's DROP item's K4) */
static volatile uint8_t b_style, b_sweep, b_gap;   /* (the main loop's, as it asks: this build's style (DS_*, chance
                                          * picked), its filter (0 HP, 1 LP, 2 none), its gap (steps)) */
static volatile float b_riser = 1.0f;    /* its noise's level (1: as it always was) */
/* (29 Dec 2026) DROP's EFFECT (ui/drop2.c): what the build holds for b_fxl 16ths, up to the GAP (from b_fxn before the drop), black keys (bit PAD_*) or ARP's (bit OV_*); the
 * FAKE: a kick, the crash and the break open for half of the GAP, a beat at most, then its silence; the ENTRY: b_in bits 0-6 the 16ths the
 * kick (bit 7: all but the kick) plays alone from the drop */
static volatile uint16_t b_fxp, b_fxo;
static volatile uint8_t b_fxn, b_fxl, b_fake, b_in, b_fkd;   /* (b_fake: the FAKE's 16ths, of the GAP's; b_fkd, the render's: the FAKE has come, the sweep and the effect over) */
static uint8_t b_left, in_left, in_brk, nx16;         /* (the render's: 16ths left of the build; of the ENTRY, and who is alone; the next 16th in
                                          * the next block, or nearly: the break goes and comes a hair ahead) */
#define DP_FX (b_on && build_len && !b_fkd && !gap_now && b_left < b_fxn)
/* LOAF BREAKER: THE KICK'S ROLLS. kroll what asks for one: the roll pad held + 1 (its THRU KICK or BOTH); 0 none: the main loop's. KR_TRI the render's own (0.9.55: TRI, KICK KEYS' triplet key): 1/8T from the
 * next beat, at the last kick's note, the pattern's kicks out from the press. The render hits the kick at that rate, in place of the pattern's
 * kicks, from the step START says (25 Dec 2026: the break's roll alone waited), the one before going on till then; let go before it, that one step
 * all the same (the break's since 3 Dec) */
#define KR_TRI 4u
static volatile uint16_t drum_now[NDRUMS][4];
static volatile uint8_t kroll, droll;     /* (28 Dec 2026, FLEXOR: "une option break + drums ... les rolls": droll, the same of the snare, the hat and the clap) */
static uint32_t roll_tk(void) { return set.pads.rsv[0] < 5u ? set.pads.rsv[0] : 0u; }   /* (0 BREAK, 1 KICK, 2 BRK+KICK, 3 BRK+DRUMS, 4 ALL: ui/pads.c) */
typedef struct {
    int32_t next;                        /* its next hit, samples from this block's start; -1 none before a step */
    uint8_t seen, play;                  /* what asked, whether it was playing, a block ago */
    uint8_t on, want, wait;              /* the roll heard; the one waiting, for a step it can begin on: any (1), an 8th's (2), a beat's (4) */
    uint8_t tap;                         /* 1 let go while it waited, 2 its one step playing */
    uint8_t got;                         /* (the drums': which of them roll, a bit each; 0 not known yet) */
} kr_t;
static kr_t krl = {.next = -1}, krd = {.next = -1};   /* (the kick's, the drums') */
static int32_t kr_per(const kr_t *r)     /* the roll heard: its time, in samples */
{
    return (int32_t)(BRK_ROLL_STEPS[(r->on == KR_TRI ? 5u : set.pads.roll_div[(r->on - 1u) % 3u]) % BRK_ROLL_DIVS] * (float)BRK_SR * 15.0f / brk_get_tempo());
}
static void kr_go(kr_t *o, uint32_t q, int32_t at)   /* roll q heard from there; 0, none */
{
    o->on = (uint8_t)q;
    o->next = at;
    o->want = o->tap = o->got = 0u;
}
static void kr_ask(kr_t *o, uint32_t q, uint32_t play)   /* (once a block) q what asks for a roll now, 0 nothing */
{
    static const uint8_t G[BRK_RS_N] = {1u, 0u, 2u, 4u};
    uint32_t r = set.pads.rsv[1];
    if (o->play != play) {                /* (PLAY: a key held rolls from the first step; STOP: nothing goes on by itself) */
        o->play = (uint8_t)play;
        kr_go(o, 0u, -1);
        o->seen = (uint8_t)(play ? 0u : q);
    }
    if (q == o->seen)
        return;
    o->seen = (uint8_t)q;
    if (q == KR_TRI)
        kr_go(o, q, -1);
    else if (q && play) {
        o->want = (uint8_t)q;
        o->tap = 0u;
        o->wait = G[(r & 0xC0u) == BRK_RS_TAG ? r >> (2u * (q - 1u)) & 3u : BRK_RS_GRID];
        if (!o->wait)
            kr_go(o, q, 0);
    } else if (o->want && !o->on)
        o->tap = 1u;
    else
        kr_go(o, 0u, -1);
}
static void kr_step(kr_t *o, uint32_t s, uint32_t at)   /* the step s of the bar, at that sample of the block */
{
    uint32_t t = o->tap;
    if (t == 2u)
        kr_go(o, 0u, -1);
    if (o->want && (t == 1u || !(s & (o->wait - 1u)))) {
        kr_go(o, o->want, (int32_t)at);
        o->tap = (uint8_t)(t == 1u ? 2u : 0u);
    } else if (o->on == KR_TRI && o->next < 0 && !(s & 3u))
        o->next = (int32_t)at;
}
static uint32_t kr_due(kr_t *o, uint32_t m, uint32_t n)   /* its next hit, when it is in this block (it has n of them): the sample; else m */
{
    int32_t at = o->next, per = kr_per(o);
    if (at < 0 || at >= (int32_t)m || n >= 8u || per <= 0)
        return m;
    o->next += per;
    return (uint32_t)at;
}
/* the drums' roll (28 Dec 2026): in place of the pattern's snare, hat and clap, those of the step it begins on, else the last that were heard (a slice of the
 * break rolls whatever the step; a snare roll begun just after the snare is one); none yet: the pattern's go on, the first of them rolls */
static uint32_t kr_drums(uint16_t *at, uint8_t *who, uint32_t n, uint32_t m, uint32_t play)
{
    static uint8_t was;                  /* the last heard */
    uint32_t a, w = 0u, k = 0u, d;
    for (a = 0; a < n; a++)
        w |= who[a];
    if (!play)
        was = 0u;
    if (krd.on && play && !krd.got) {
        for (d = DR_SNARE; d < NDRUMS; d++)   /* (a drum this pattern hasn't: not that one) */
            k |= (drum_now[d][0] | drum_now[d][1] | drum_now[d][2] | drum_now[d][3] ? 1u : 0u) << (d - 1u);
        k |= k >> PV_HAT & 1u ? 1u << PV_STAB : 0u;
        krd.got = (uint8_t)(w ? w : was & k);
    }
    if (krd.on && play && krd.got) {
        for (n = 0u; (a = kr_due(&krd, m, n)) < m; n++) {
            at[n] = (uint16_t)a;
            who[n] = krd.got;
        }
    } else if (w)
        was = (uint8_t)w;
    if (krd.on && krd.next >= (int32_t)m)
        krd.next -= (int32_t)m;
    return n;
}
#define KSC_W 232u                       /* LOAF BREAKER TEST: the kick as it sounds, its last hit's first 250 ms, a peak a
                                          * column (KICK menu's picture, x1000) */
#define KSC_N 11025u
static volatile int16_t kscope[KSC_W];
static volatile uint32_t kscope_hit;
static volatile uint8_t drum_mute;       /* LOAF BREAKER (0.9.96, FLEXOR): the KDR KSN KHH KCP keys' switches, a bit a drum
                                          * (1u << PV_SNARE, PV_HAT, PV_CLAP): its hits quiet, the sequencer's, the MIDI
                                          * notes' and the KCK..CLP keys' alike; kept with SAVE since 2 Dec 2026 (set2.sw) */
static uint8_t drum_lat, drum_was, drum_dn;   /* (28 Dec 2026: drum_mute is what is out; of it, what the switches keep out, the rest a key down with LATCH OFF, a bit
                                          * a key in drum_dn (ovl.c drum_out); drum_was: the switches before the last press) */
/* (0.9.85, FLEXOR, from issue #5: "mute the entire drum section"): KIL's K2 MUTES, what it quiets: KICKS (0: as before,
 * older saves), DRUMS (snare, hat, clap), ALL; set.half_mt_off bits 6-7 (3 read as KICKS) */
enum { KIL_KICKS, KIL_DRUMS, KIL_ALL };
static const char *const KIL_NAME[3] = {"KICKS", "DRUMS", "ALL"};
static uint32_t kil_what(void) { uint32_t w = MFX_NOKILW ? 0u : set.half_mt_off >> 6 & 3u; return w > KIL_ALL ? KIL_KICKS : w; }
static volatile float kbrk_g = 1.0f;     /* (0.9.58: KILL BREAK's gain on the break now, the render's) */
static volatile uint8_t kbrk_hold, kbrk_mode, kbrk_t16, kbrk_rev, kbrk_echo;   /* (0.9.58: KILL BREAK on, its MODE, its fade in
                                          * 16ths, its REVERB %: the main loop's, for the render) */
static volatile uint8_t kick_x2;         /* LOAF BREAKER (0.9.48, FLEXOR): bit 0 X2 on: the kicks doubled, a kick on every odd
                                          * step (1, 3, 5 .. 15) of a bar that has kicks: four to the floor becomes eight;
                                          * 0.9.55, FLEXOR: bit 1 X4, a kick on every step of such a bar; bit 2 TRI, the
                                          * kicks in 8th-note triplets (three a beat, from the next beat) instead */
static volatile uint16_t kick_rhy;       /* (18 Dec 2026, a TEST, issue #10, FLEXOR: "j'aimerais faire un test"): a white key
                                          * held on the KICK menu, playing: the kicks this rhythm instead of the pattern's,
                                          * a bit a 16th of the bar (main.c's KR_MASK); 0 none */
static volatile uint8_t kick_rtri;       /* (the same, its 8th-note triplets: TRI's roll) */
static volatile uint8_t kick_rmode;      /* (the same: 0 a held key's rhythm replaces the pattern's kicks, 1 the pattern's
                                          * kicks out while HOME › KICKS is shown (KEYS ONLY), 2 added to them; 3 as
                                          * 0, KIL quieting it: R KILL) */
/* (18 Dec 2026, FLEXOR: "avec K2 ... activer ou non la fonction"; then "par défaut kick keys soit sur replace, ou sur
 * le paramètre sauvegardé"): HOME › KICKS's K2, 0 OFF (the keys the slices), 1 REPLACE, 2 KEYS ONLY, 3 ADD; saved in
 * kx2.kkb_rsv[0] (KKM_TAG | it; untagged, a new FM-1, an older save, RESET ALL: REPLACE) */
#define KKM_TAG 0xC0u
static uint32_t kk_mode_of(void)
{
    uint32_t m = (kx2.kkb_rsv[0] & 0xF8u) == KKM_TAG ? kx2.kkb_rsv[0] & 7u : 1u;   /* (4 CHAIN, 18 Dec 2026: bit 2;
                                          * an older firmware reads it as REPLACE) */
    m = m > 4u ? 1u : m;
#if LB_NOBRK                             /* (LOAF KICKER: the white keys always the kicks, never OFF) */
    m = m ? m : 1u;
#endif
    return m;
}
#define kk_mode kk_mode_of()
static const char *const KK_NAME[5] = {"OFF", "REPLACE", "KEYS ONLY", "ADD", "CHAIN"};
#if LB_KRK
static const uint8_t KK_ORD[5] = {0u, 1u, 3u, 2u, 4u};   /* (R KILL is REPLACE there) */
#else
static const uint8_t KK_ORD[6] = {0u, 1u, 5u, 3u, 2u, 4u};   /* (18 Dec 2026, FLEXOR: K2's order OFF, REPLACE, (R KILL,) ADD,
                                          * KEYS ONLY, CHAIN) */
#endif
/* (19 Dec 2026, FLEXOR: "mets Replace et R KILL ... Replace de base ... ne sera pas affecté par les kills ... R kill sera
 * affecté par le kill ... à part sur le play qui est sur la 16e touche blanche ... dès que j'enlève le kill kick, ça commence
 * à jouer selon les mesures de la white keys"; the CUSTOMs' until 24 Dec 2026): K2's R KILL, code 5 (kk_mode, and an older
 * firmware, read it as REPLACE): a held key's rhythm replaces the pattern's kicks as REPLACE's does, but KIL quiets it, its
 * 1/8T too; key 16 and its REPEAT never */
#if LB_KRK
#define kk_rkil() 0
#else
static uint32_t kk_rkil(void) { return kx2.kkb_rsv[0] == (KKM_TAG | 5u); }
#endif
/* (18 Dec 2026, FLEXOR: "une fonction qui permette ... de chain les patterns ... si j'appuie sur 1, 3, 5, 7 ... ces
 * patterns à la suite ... le premier qui joue, ou le carré ... clignote, et ensuite les autres ... dans l'ordre dans
 * lequel je les ai appuyés ... que 4 en même temps"): K2 CHAIN, keys 1-15 pressed join the chain (up to KK_CN 4, a key
 * again leaves it); playing, each a bar in turn, round, from the first's next 16th, in place of the pattern's kicks, on
 * every page. RAM only (kept across a stop: it starts again from its first at PLAY) */
#define KK_CN 4u
static int8_t kk_chn[KK_CN];             /* (the chain's keys 0..14 in the order pressed) */
static uint8_t kk_cn;                    /* (how many) */
static volatile uint16_t kick_rch[KK_CN];   /* (the render's: their rhythms, a bit a 16th) */
static volatile uint8_t kick_rcn;        /* (how many the render plays, 0 none: stopped, or not CHAIN) */
static volatile uint8_t kick_rcg;        /* (bumped to start the chain again from its first) */
static volatile uint8_t kick_rci;        /* (the render's: the one playing, 0..kick_rcn - 1) */
/* (18 Dec 2026, FLEXOR: "la touche 16 ... toujours une touche pour jouer le kick ... quand je reste appuyé dessus ...
 * un menu contextuel ... le fameux on grid"): HOME › KICKS's key 16, the kick once; held, K1 TIMING (FREE at once, or
 * on the next 1/16, 1/8, beat), K2 REPEAT (while held: a kick every 1/4, 1/8, 1/16, on the grid, added), K4 PITCH
 * (-12 .. +12, its kicks' note); K3 the page's. Kept with SAVE in kx2.rsv[29..31] (SEL WHITE's old bytes, unread since
 * 0.9.71): [29] K16_TAG, [30] TIMING bits 0-1 | REPEAT bits 2-3, [31] PITCH + 12; untagged FREE, OFF, 0. */
static volatile uint8_t k16_n;           /* (key 16's presses: the render plays each once, on its TIMING) */
static volatile uint8_t k16_q;           /* (its TIMING in 16ths: 0 at once, 1, 2, 4) */
static volatile uint8_t k16_rep;         /* (its REPEAT in 16ths while held and playing: 0 none, 4, 2, 1) */
static volatile float k16_pf = 1.0f;     /* (its PITCH, a factor) */
static uint8_t kk_lat;                   /* (18 Dec 2026, FLEXOR: "une fonction pour latcher sur les touches blanches"):
                                          * HOME › KICKS's K1 LATCH, RAM only (the TEST): on, a key 1-15 pressed keeps its
                                          * rhythm once let go (on every page, as a latched X2), the same key again or
                                          * another key that one instead; LATCH OFF, K2 OFF or STOP end it */
static int8_t kr_lat = -1;               /* (the latched key 0..14, -1 none) */
static int8_t kr_key = -1;               /* (the key 0..14 held on HOME › KICKS, -1 none; kkeys.c) */
/* (18 Dec 2026, a TEST, issue #10) the white keys' kick rhythms, a bit a 16th of the bar; 0: TRI's triplets */
static const uint16_t KR_MASK[15] = {0x1111u, 0x5555u, 0xFFFFu, 0u, 0x0101u, 0x0041u, 0x0441u, 0x0445u, 0x4441u,
                                     0x0401u, 0x1249u, 0x4949u, 0x4444u, 0x1113u, 0xD111u};
static const char *const KR_NAME[15] = {"4/4", "1/8", "1/16", "1/8T", "HALF", "1 7", "1 7 11", "1 3 7 11",
                                        "1 7 11 15", "1 11", "1 4 7 10 13", "1 4 7 9 12 15", "OFFBEAT", "1 2 5 9 13",
                                        "4/4 + FILL"};
#define KKB_TAG 0xA5u
#define KKB_N 4u
static void kkb_base(kk_bank_t *b)       /* (a bank as BASE: KR_MASK, key 4 the triplets, key 16 HOME › KICKS's) */
{
    uint32_t k;
    for (k = 0; k < 15u; k++)
        b->m[k] = KR_MASK[k];
    b->tri = 1u << 3;
    b->k16[0] = (uint8_t)(kx2.rsv[K16_RSV] == K16_TAG ? kx2.rsv[K16_RSV + 1u] & 15u : 0u);
    b->k16[1] = (uint8_t)(kx2.rsv[K16_RSV] == K16_TAG && kx2.rsv[K16_RSV + 2u] <= 24u ? kx2.rsv[K16_RSV + 2u] : 12u);
}
static void kkb_fix(void)                /* (the banks made from BASE, the first time: kx2 untagged) */
{
    uint32_t b;
    if (kx2.kkb_tag == KKB_TAG)
        return;
    for (b = 0; b < KKB_N; b++)
        kkb_base(&kx2.kkb[b]);
    kx2.kkb_sel = 0u;
    kx2.kkb_tag = KKB_TAG;
}
static uint32_t kkb_sel(void) { return kx2.kkb_tag == KKB_TAG && kx2.kkb_sel <= KKB_N ? kx2.kkb_sel : 0u; }
static uint32_t kr_tri(uint32_t k)       /* (key k 0..14 plays the triplets) */
{
    uint32_t b = kkb_sel();
    return b ? kx2.kkb[b - 1u].tri >> (k % 15u) & 1u : k == 3u;
}
static uint32_t kr_mask(uint32_t k)      /* (key k's rhythm in the bank played: a bit a 16th; 0 with the triplets) */
{
    uint32_t b = kkb_sel();
    return kr_tri(k) ? 0u : b ? kx2.kkb[b - 1u].m[k % 15u] : KR_MASK[k % 15u];
}
/* (14 Dec 2026, FLEXOR: "il peut y en avoir qu'un seul latché à la fois"): X2, X4 or TRI latched on turns off the other
 * two that were latched on (their LATCH setting kept, as if the keys were swapped); one held without LATCH untouched */
static void x2_solo(uint32_t q)
{
    uint32_t lat = ~(uint32_t)set.half_mt_off >> 3 & 7u;   /* (half_mt_off bits 3-5: LATCH OFF) */
    kick_x2 = (uint8_t)(kick_x2 & ~(lat & ~(1u << q)));
}
/* (2 Dec 2026, FLEXOR: "quand je met des paramètres en on ou en off genre kill kick etc, quand je sauvegarde et que je
 * rallume la machine le kick ou les drums se sont unmute"): the black keys' latched switches kept with SAVE (set2.sw)
 * and as they were at power-on: KIL, KBR, X2 X4 TRI (each with its LATCH on: one held is never kept), the drums KDR
 * KSN KHH KCP switched off */
#define SW_TAG 0x80u
static void sw_put(void)
{
    uint8_t x = (uint8_t)(kick_x2 & 7u & ~(set.half_mt_off >> 3 & 7u));   /* (half_mt_off bits 3-5: X2 X4 TRI's LATCH OFF) */
    set2.sw[0] = (uint8_t)(SW_TAG | (kick_hold && set.half_mt_off & 4u ? 1u : 0u) | (kbrk_hold && kb_latch() ? 2u : 0u) |
                           (uint32_t)x << 2);
    set2.sw[1] = drum_lat;               /* (28 Dec 2026: what a key held keeps out stayed out for good after a power-on) */
    set2.pl_off = (uint8_t)((set2.pl_off & ~2u) | (pl_in() == PL_THEBREAK ? 2u : 0u));
}
static void sw_get(void)                 /* (at power-on, set2 read) */
{
    if ((set2.sw[0] & 0xE0u) != SW_TAG)
        return;
    kick_hold = (uint8_t)(set2.sw[0] & 1u);
    kbrk_hold = (uint8_t)(set2.sw[0] >> 1 & 1u);
    kick_x2 = (uint8_t)(set2.sw[0] >> 2 & 7u);
    drum_mute = drum_lat = set2.sw[1];
}
#define LIM_LA 64u                       /* LOAF BREAKER: the output limiter's look-ahead, samples (1.5 ms) */
static inline __attribute__((always_inline)) float lim_soft(float x)   /* over 0.95: rounded off, never reaching 1
                                          * (always inlined, 18 Dec 2026: app.c is built for size on the FM-1, where it
                                          * stayed a call, twice a sample) */
{
    float a = x < 0.0f ? -x : x;
    if (a <= 0.95f)
        return x;
    a = 0.95f + 0.05f * (1.0f - 1.0f / (1.0f + (a - 0.95f) * 20.0f));
    return x < 0.0f ? -a : a;
}         /* LOAF BREAKER TEST: ARP held: FILL (the steps' FILL / NOT FILL, the snare's
                                          * roll on the bar's last beat) */
static volatile uint32_t kick_hit_n;     /* (the kick's hits so far: the simulator's checks) */
static volatile uint32_t perc_hit_n;     /* (the drums' hits so far, 0.9.85: the same) */
/* LOAF BREAKER: the drums' HITS (pats.hits): a hit's repeats still to come, samples from this block's start */
#define HQ_N 16u
static struct { int32_t at; uint8_t kick, who; float pm; } hq[HQ_N];
static uint32_t hq_n;
static void hq_push(int32_t at, uint8_t kick, uint8_t who, float pm);
/* a drum's hit on step si of pattern pi, at off (len: a 16th): its step's CHANCE (0: skipped), its NUDGE (later) and
 * its HITS (the repeats in its step) queued; 1: it sounds at off itself */
static uint32_t step_rng = 0x9E3779B9u;
static uint32_t pat_cycle;               /* LOAF BREAKER TEST: the pattern's loops (its first step), for 1:2 and 2:2 */
static int step_hit(uint32_t pi, uint32_t d, uint32_t si, int32_t off, int32_t len, uint8_t kick, uint8_t who, float pm)
{
    uint32_t b = *stepb(pi, d, si), hn = (b & 3u) + 1u, ch = (b >> 2) & 7u, nd = b >> 5, j;
    int32_t at;
    if (MS_NOCOND) ch = 0u;
    if (MS_NONUDGE) nd = 0u;
    if (MS_NOHITS) hn = 1u;
    if (ch >= 1u && ch <= 3u) {
        step_rng = step_rng * 1664525u + 1013904223u;
        if ((step_rng >> 30) < ch)
            return 0;
    } else if ((ch == 4u && (pat_cycle & 1u)) || (ch == 5u && !(pat_cycle & 1u)))   /* (1:2 the first loop of two,
                                          * 2:2 the second; FILL, NOT FILL: always, FILL gone in 0.244) */
        return 0;
    at = off + (int32_t)nd * len / 16;
    if (nd)
        hq_push(at, kick, who, pm);
    for (j = 1; j < hn; j++)
        hq_push(at + len * (int32_t)j / (int32_t)hn, kick, who, pm);
    return !nd;
}
static void hq_push(int32_t at, uint8_t kick, uint8_t who, float pm)
{
    if (hq_n < HQ_N) {
        hq[hq_n].at = at;
        hq[hq_n].kick = kick;
        hq[hq_n].who = who;
        hq[hq_n].pm = pm;
        hq_n++;
    }
}
static volatile uint8_t build_n;         /* three clicks: a build, or (building) the drop */
static volatile uint16_t drum_next[NDRUMS][4];   /* the next pattern's drums, for the drop */
static volatile uint8_t drop_to = 0xFFu; /* the pattern the drop brings in (its break's steps, at the bar before) */
static volatile uint8_t drum_next_ok;
static volatile uint8_t drop_n;
static volatile float comp_gr;           /* LOAF BREAKER: COMP's reduction now, dB (the KNOB page's meter) */
/* LOAF BREAKER: what leaves the mix (before MASTER), a column a 15th of a step (44100 / BPM samples): its lows (under
 * ~200 Hz), mids, highs (over ~2.5 kHz) and peak, 0..255, for HOME's CDJ view (cdj.c); a ring, scope_w the columns
 * written so far */
#define SCOPE_N 480u                     /* (LOAF BREAKER: two bars, for WAVE ZOOM's widest) */
static uint8_t scope[SCOPE_N][4] PLAT_POOL;   /* (in the pool since 0.9.43: the RAM for the screen mirror) */
static volatile uint8_t scope_on = 1u;   /* (LOAF BREAKER, 0.226: the main loop's: the CDJ view on screen; else the
                                          * render spares the scope's work) */
static volatile uint32_t scope_w;
static volatile uint8_t gap_live;        /* (the render: the GAP before the drop sounding, the break quiet in it) */
static volatile float build_p = -1.0f;   /* the build's progress 0..1, -1 none (the screen's and the lights') */
static volatile uint16_t drum_now[NDRUMS][4];   /* the pattern playing's drums, bar by bar of four (their lengths
                                          * played out: pat_lanes_out), for the render */
static int8_t pat_next = -1;             /* a pattern picked while playing: it starts at the loop's end */
static uint8_t pat_next_full;            /* (2 Dec 2026, FLEXOR: "si le pattern en cours fait un certain nombre de step, aller
                                          * au bout des steps pour changer de pattern") picked by hand (PRESETS, SEL +
                                          * PRESETS, the Studio): in at the end of the pattern playing's longest lane
                                          * (pat_full16), not the break's loop; a track's item keeps the loop's end */

static void trk_defaults(void)          /* every track empty; the first a start: P1, P2, a drop, P3 */
{
    static const uint8_t T1[5] = {1u, 2u, TI_DROP, 3u, TI_END}, R1[5] = {4u, 4u, 1u, 8u, 1u};
    uint32_t t, i;
    for (t = 0; t < NTRACKS; t++)
        for (i = 0; i < TRK_ITEMS; i++) {
            pats.trk[t].it[i] = t == 0u && i < 5u ? T1[i] : TI_END;
            pats.trk[t].rep[i] = t == 0u && i < 5u ? R1[i] : 1u;
            pats.trk[t].end = 0u;
        }
}
static void pat_defaults(void)
{
    uint32_t i, k;
    pats.magic = PAT_MAGIC;
    memset(dx.b[set.pgrp % NGRP], 0, sizeof dx.b[0]);
    for (i = 0; i < NPAT; i++) {
        pat_t *p = &pats.p[i];
        for (k = 0; k < PAT_STEPS; k++) {
            p->st[k][0] = 1u;            /* follow the loop */
            p->st[k][1] = p->st[k][2] = p->st[k][3] = 0u;
        }
        p->lane[LANE_KICK] = p->lane[LANE_SNARE] = p->lane[LANE_HAT] = 0u;   /* the drums start empty */
        p->kick2 = 0u;
#if LB_NOBRK                             /* (LOAF KICKER: no break to carry it: a new pattern starts four to the floor) */
        p->lane[LANE_KICK] = p->kick2 = 0x1111u;
#endif
        p->st[6][3] = 27u;               /* (0.9.32, FLEXOR: the kick, the snare, the hat and the clap 32 steps, whatever
                                          * the mode: PAT_ALL32, below; BEGINNER's kick 16 in 0.246-0.9.31, 32 before) */
    }
    trk_defaults();
    pats.mem.fx_ok = pats.mem.kfx_ok = pats.kfm_ok = 0u;
    for (i = 0; i < NPAT; i++) {
        for (k = 0; k < 13u; k++)
            pats.kn[i][k] = 0u;
        for (k = 0; k < NDRUMS_SAVED; k++)
            pats.hits[i][k] = 0u;
    }
}
/* GLOUPI BREAKS: the kick over four bars (64 steps), bar b (0..3) 16 bits: lane[LANE_KICK], kick2, and bars 3 and 4
 * in the spare bytes of steps 0-3 (st[0..3][3], low byte first) */
static uint32_t kick_bar(const pat_t *p, uint32_t b)
{
    b &= 3u;
    if (b < 2u)
        return b ? p->kick2 : p->lane[LANE_KICK];
    return (uint32_t)p->st[(b - 2u) * 2u][3] | (uint32_t)p->st[(b - 2u) * 2u + 1u][3] << 8;
}
static void kick_bar_set(pat_t *p, uint32_t b, uint32_t m)
{
    b &= 3u;
    if (b == 0u)
        p->lane[LANE_KICK] = (uint16_t)m;
    else if (b == 1u)
        p->kick2 = (uint16_t)m;
    else {
        p->st[(b - 2u) * 2u][3] = (uint8_t)m;
        p->st[(b - 2u) * 2u + 1u][3] = (uint8_t)(m >> 8);
    }
}
/* the snare over two bars: bar 1 lane[LANE_SNARE], bar 2 in the spare bytes of steps 4-5 */
static uint32_t snare_bar(const pat_t *p, uint32_t b)
{
    return b & 1u ? (uint32_t)p->st[4][3] | (uint32_t)p->st[5][3] << 8 : p->lane[LANE_SNARE];
}
static void snare_bar_set(pat_t *p, uint32_t b, uint32_t m)
{
    if (b & 1u) {
        p->st[4][3] = (uint8_t)m;
        p->st[5][3] = (uint8_t)(m >> 8);
    } else
        p->lane[LANE_SNARE] = (uint16_t)m;
}
/* the lanes' lengths (step 6's spare byte; 0, an older save's: the kick 64 steps, the snare 16) */
#define PAT_LEN(p) ((p)->st[6][3])
#define PAT_KICK32 1u                    /* the kick 32 steps (bars 1-2 again and again), else 64 */
#define PAT_SNARE32 2u                   /* the snare 32 steps (bars 1-2), else 16 (bar 1 every bar) */
#define PAT_KICK16 4u                    /* LOAF BREAKER: the kick 16 steps (bar 1 every bar), over PAT_KICK32 */
#define PAT_ALL32 27u                    /* (0.9.32, FLEXOR: every drum 32 steps, a new pattern's: the kick, the snare 2, the
                                          * hat 8, the clap 16) */
static uint32_t kick_bars(const pat_t *p)   /* the kick's bars played: 1, 2 or 4 */
{
    return PAT_LEN(p) & PAT_KICK16 ? 1u : PAT_LEN(p) & PAT_KICK32 ? 2u : 4u;
}
/* LOAF BREAKER: every drum, bar b of its two (the kick's four): the hat's second in the spare bytes of steps 7-8, the
 * clap's two in 9-12; 32 steps or 16: step 6's spare byte, bit 3 the hat, bit 4 the clap */
static const uint8_t LEN_BIT[NDRUMS] = {0u, PAT_SNARE32, 8u, 16u};   /* (bit 5: the MELODY's, 0.200-0.208) */
/* LOAF BREAKER (0.9.30, FLEXOR): the snare, the hat and the clap over four bars too (64 steps: step 6's spare byte, bits
 * 5-7); their bars 3 and 4, every group's, in their own store object (OBJ_DX); a step's HITS, CHANCE, NUDGE there:
 * steps 33-64 share those of 1-32 (stepb). dx_tp: another group's pattern read in for a drop (track.c), its place */
static const uint8_t LEN64[NDRUMS] = {0u, 32u, 64u, 128u};
static uint16_t *dx_of(const pat_t *p, uint32_t d, uint32_t b)
{
    uint32_t i = (d - 1u) % 3u * 2u + (b & 1u);
    if (p >= pats.p && p < pats.p + NPAT)
        return &dx.b[set.pgrp % NGRP][p - pats.p][i];
    return p && p == dx_tp ? &dx.b[dx_tg % NGRP][dx_ts % NPAT][i] : 0;
}
static void dx_lens(void)                /* (a save from before them: no drum 64 steps long) */
{
    uint32_t i;
    if (dx_old)
        for (i = 0; i < NPAT; i++)
            PAT_LEN(&pats.p[i]) &= 0x1Fu;
}
static uint32_t drum_at(uint32_t d, uint32_t b) { return d == DR_HAT ? 7u : 9u + (b & 1u) * 2u; }
static uint32_t drum_bar(const pat_t *p, uint32_t d, uint32_t b)
{
    uint32_t k;
    if (d == DR_KICK)
        return kick_bar(p, b);
    if (b & 2u) {                        /* (bars 3 and 4: OBJ_DX's) */
        const uint16_t *x = dx_of(p, d, b);
        return x ? *x : 0u;
    }
    if (d == DR_SNARE)
        return snare_bar(p, b);
    if (d == DR_HAT && !(b & 1u))
        return p->lane[LANE_HAT];
    k = drum_at(d, b);
    return (uint32_t)p->st[k][3] | (uint32_t)p->st[k + 1u][3] << 8;
}
static void drum_bar_set(pat_t *p, uint32_t d, uint32_t b, uint32_t m)
{
    uint32_t k;
    if (d == DR_KICK)
        kick_bar_set(p, b, m);
    else if (b & 2u) {
        uint16_t *x = dx_of(p, d, b);
        if (x)
            *x = (uint16_t)m;
    } else if (d == DR_SNARE)
        snare_bar_set(p, b, m);
    else if (d == DR_HAT && !(b & 1u))
        p->lane[LANE_HAT] = (uint16_t)m;
    else {
        k = drum_at(d, b);
        p->st[k][3] = (uint8_t)m;
        p->st[k + 1u][3] = (uint8_t)(m >> 8);
    }
}
/* LOAF BREAKER (crossbreed): the kick's notes, one a step of its four bars (s 0..63), -8 .. +7 semitones, four bits
 * each: steps 1-38 in the spare bytes of steps 14-32 (st[13..31][3]), the rest in pats.kn (a pattern of pats.p only:
 * another copy keeps its own, kick_notes_copy) */
static uint8_t *kick_note_byte(const pat_t *p, uint32_t s)
{
    uint32_t pi = (uint32_t)(p - pats.p);
    s &= 63u;
    if (s < 38u)
        return (uint8_t *)&p->st[13u + s / 2u][3];
    return p >= pats.p && pi < NPAT ? &pats.kn[pi][(s - 38u) / 2u] : 0;
}
static int32_t kick_note(const pat_t *p, uint32_t s)
{
    const uint8_t *b = kick_note_byte(p, s);
    uint32_t v = b ? (s & 1u ? *b >> 4 : *b & 15u) : 0u;
    return v >= 8u ? (int32_t)v - 16 : (int32_t)v;
}
static void kick_note_set(pat_t *p, uint32_t s, int32_t v)
{
    uint8_t *b = kick_note_byte(p, s);
    uint32_t n = (uint32_t)(v < -8 ? -8 : v > 7 ? 7 : v) & 15u;
    if (b)
        *b = (uint8_t)(s & 1u ? (*b & 0x0Fu) | n << 4 : (*b & 0xF0u) | n);
}
static uint32_t drum_bars(const pat_t *p, uint32_t d)   /* its bars played: 1, 2 or 4 */
{
    if (d == DR_KICK)
        return kick_bars(p);
    return PAT_LEN(p) & LEN64[d] ? 4u : PAT_LEN(p) & LEN_BIT[d] ? 2u : 1u;
}
static void pat_step_of(uint32_t pi, uint32_t k)   /* step k of pattern pi, to the engine */
{
    const uint8_t *b = pats.p[pi % NPAT].st[k];
    brk_step_t s;
    s.slice = (int8_t)(b[0] >= 2u ? (int32_t)b[0] - 2 : BRK_NO_SLICE);
    s.on = (uint8_t)(b[0] != 0u);
    s.pitch = (int8_t)b[1];
    s.flags = (uint8_t)(b[2] & 1u ? STEP_REVERSE : 0u);
    s.ratchet = (uint8_t)(((b[2] >> 1) & 3u) + 1u);
    s.prob = 100u;
    s.rsv[0] = (uint8_t)sroll_of(pi, k);  /* (29 Nov 2026: its ROLL) */
    s.rsv[1] = 0u;
    brk_step_set(k, &s);
}
static void pat_step_out(uint32_t k) { pat_step_of(set.pattern, k); }   /* step k of the pattern playing */
static void pat_lanes_out(void)
{
    const pat_t *p = &pats.p[set.pattern % NPAT];
    uint32_t l, d;
    for (d = 0; d < NDRUMS; d++)
        for (l = 0; l < 4u; l++)
            drum_now[d][l] = (uint16_t)drum_bar(p, d, l % drum_bars(p, d));
}
static void pat_apply(void)              /* the pattern playing, all of it to the engine */
{
    uint32_t k;
    for (k = 0; k < PAT_STEPS; k++)
        pat_step_out(k);
    pat_lanes_out();
}

/* ------------------------------------------------------------------- engine --- */
static int16_t pcm_a[CH_PCM_MAX] PLAT_POOL;
#if LB_BIG
#define CH_DUB_LEN 176400u               /* (LOAF BREAKER's VST: 2 s a side, every time at every tempo) */
#else
#define CH_DUB_LEN 24224u                /* the dub delay's line: 0.55 s a side, 3/8 down to 123 BPM, 1/4 to 82 (9 Dec 2026:
                                          * 32 samples less, 0.13 %, for the RAM DISTO's CLASSIC formulas take; 0.9.71,
                                          * FLEXOR, for the RAM; 0.65 s in 0.9.99-0.9.103, the drums' room and the kicks'
                                          * FX sections in RAM then; back to 0.55 s on 30 Nov 2026, FLEXOR, for the RAM the
                                          * drums from RAM take; 0.70 s before 0.9.71) */
#endif
#if MFX_DUB11 || MFX_DUBMONO
#undef CH_DUB_LEN
#define CH_DUB_LEN 12112u
#endif
#if MFX_DUBLEN
#undef CH_DUB_LEN
#define CH_DUB_LEN MFX_DUBLEN
#endif
static int16_t dub_line[CH_DUB_LEN] PLAT_POOL;
static int16_t ovl_line[2u * OVL_LINE] PLAT_POOL;   /* the overlays' JET (848 B; 4 KB with WOBBLE until 0.9.57) */
static brk_break_t brk0;
static brk_break_t brk_cur[2];           /* the bank's break playing (pcm_a holds it), and the next one's: the render
                                          * keeps its own while the next is written */
static uint32_t n_synth;                 /* 0; 1 in a build with no bank: a synthesised break (brk_synth.c) */
static uint32_t n_breaks;                /* then the bank's valid slots */
static int32_t brk_next = -1;            /* a break chosen, waiting for the next bar (break_ask), or -1 */
static uint8_t brk_again;                /* (26 Dec 2026: asked since break_poll took it up: the keys are read as it is written) */
static int16_t brk_pick = -1;            /* (9 Dec 2026, FLEXOR: "scroller sur les noms des breaks sans que ça refresh au bout
                                          * d'un cran ... attendre un peu après une sélection") playing, the break ALGORITHM
                                          * is on, asked once it rests BRK_PICK_MS: main.c break_turn / break_poll; -1 none */
static uint32_t brk_pick_t;
#define BRK_PICK_MS 700u
static uint8_t wave_px[240];             /* the waveform's height per column, for the screen */
static uint8_t wave_b[240][4] PLAT_POOL; /* (0.9.70, FLEXOR: the strip's colours) each column's height by its level as
                                          * heard (0..20) and its lows, mids, highs (0..255, against the break's loudest) */
#define WVF_N 480u                       /* (25 Dec 2026, FLEXOR: "Les waveform grisées doivent être dans le même format que la waveform du mode
                                          * perform") the break in the scope's columns, 15 a 16th, two bars: its lows, mids, highs and peak as scope[]
                                          * has the mix's, for a held key's picture */
static uint8_t wave_f[WVF_N][4] PLAT_POOL;
static void wvf_put(uint8_t *c, float *p)   /* a column's peaks as the scope writes them; the next one's from nothing */
{
    static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        c[i] = (uint8_t)brk_clampf(p[i] * G[i], 0.0f, 255.0f);
        p[i] = 0.0f;
    }
}
#define BLK_N 16u                        /* the slicer view's blocks: one per white key */
#define BLK_W 26u                        /* columns of waveform in a block */
static uint8_t blk_px[BLK_N][BLK_W];     /* each slice's waveform, 0..19 */
static uint8_t blk_n;                    /* blocks with a slice behind them */
static volatile uint8_t muted;
/* LOAF BREAKER (0.9.79, FLEXOR: "contrôler les touches du clavier et les knobs du VST avec la machine ... les touches
 * actionnées visibles ... sur la machine (rétroéclairage) ... le mode contrôleur avec toutes les optimisations
 * possibles"): CONTROLLER, the FM-1 as the VST's hands over USB, channel 16 both ways (short messages: a DAW routes
 * them to and from a plugin, which SysEx it would not). In: CC 127 1 (on, and every second while it lasts), 0 (off);
 * notes, the LEDs as the VST's firmware lights them (note 0-13 a button B_*, 14 PLAY's green, 16-42 key 0-26;
 * velocity 0 off, 1 the glow, 2 mid, 3 lit). Out: notes 0-13 the buttons, 16-42 the keys (127 down, off up); CC 16-22
 * an encoder EN_* (64 + its detents); CC 25 then 24 MASTER (0..1023: its low 3 bits, then the rest); CC 127 1 each
 * time the VST says on. Meanwhile silent (the render computes nothing), its screen still (drawn once), no clock out,
 * no MIDI in played, nothing saved; 3 s without a word from the VST (unplugged, closed): the FM-1 again (main.c ctl_*) */
static volatile uint8_t ctl_on;
static void ctl_midi(uint32_t pkt);
static volatile float meter_brk, meter_kick, meter_perc;   /* the MIXER's channels: the break, the kick, the snare
                                                           * and hat, before the chain */
static volatile float meter_in;          /* (25 Dec 2026: the mix as it reaches the last limiter, 1 its ceiling: MASTER's picture) */
static volatile float meter_l, meter_r;  /* the output's peaks as it leaves (after MASTER: 1 = full scale), falling
                                          * ~20 dB a second: the render writes, the header's meter reads */
static volatile uint8_t out_sound;       /* LOAF BREAKER: a block was heard (over -60 dB, after MASTER): the render sets
                                          * it, AUTO SAVE clears it (no save while a tail, an echo, still sounds) */

/* (9 Dec 2026, FLEXOR: "quand le break change et que je lance un kick ça loupe l'input": the whole of it in the frame
 * the new break came in held the main loop, the keys read late) the strip's pictures worked out a column at a time:
 * wave_later starts it, wave_poll goes on each frame for a few ms (main.c), wave_build at once */
static struct {
    const brk_break_t *b;
    uint32_t x;
    uint8_t p;                           /* 0 idle, 2 / 3 the bands' two passes (the peaks in the first), 4 the blocks */
    float l1, l2, k1, k2, top, tb;
} wv;
static void wave_later(const brk_break_t *b)
{
    float r = (float)(b->rate ? b->rate : 22050u);
    wv.b = b;
    wv.x = 0u;
    wv.p = 2u;                           /* (10 Dec 2026: the peaks in the bands' first pass, one read fewer) */
    wv.k1 = 1.0f - brk_exp2f_c(-9.0647f * 200.0f / r);
    wv.k2 = 1.0f - brk_exp2f_c(-9.0647f * 2500.0f / r);
    wv.top = wv.tb = 1e-9f;
    wv.l1 = wv.l2 = 0.0f;
}
static int wave_step(void)               /* one column (a block in the last pass); 1: done */
{
    const brk_break_t *b = wv.b;
    uint32_t x = wv.x, i;
    if (!wv.p)
        return 1;
    if (wv.p <= 3u) {             /* (0.9.70) the strip's colours: each column's mean level and its three bands, a
                                          * one-pole split at ~200 Hz and ~2.5 kHz (the CDJ view's); the height the mean's
                                          * 0.8th power against the loudest (the hits stand out of a squashed break). Two
                                          * passes, the loudest first */
        uint32_t a = b->len * x / 240u, z = b->len * (x + 1u) / 240u, pk = 0u;
        float s[4] = {0.0f, 0.0f, 0.0f, 0.0f}, n = (float)(z > a ? z - a : 1u), f[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        uint32_t half = b->len * (2u * x + 1u) / WVF_N;
        for (i = a; i < z; i++) {
            float v = (float)b->pcm[i] * (1.0f / 32768.0f), e[4];
            if (wv.p == 2u) {
                uint32_t m = (uint32_t)(b->pcm[i] < 0 ? -b->pcm[i] : b->pcm[i]);
                pk = m > pk ? m : pk;
            }
            wv.l1 += (v - wv.l1) * wv.k1;
            wv.l2 += (v - wv.l2) * wv.k2;
            s[0] += e[3] = brk_absf(v);
            s[1] += e[0] = brk_absf(wv.l1);
            s[2] += e[1] = brk_absf(wv.l2 - wv.l1);
            s[3] += e[2] = brk_absf(v - wv.l2);
            if (wv.p == 2u) {            /* (wave_f's two columns of this one) */
                uint32_t j;
                if (i == half)
                    wvf_put(wave_f[2u * x], f);
                for (j = 0; j < 4u; j++)
                    f[j] = e[j] > f[j] ? e[j] : f[j];
            }
        }
        if (wv.p == 2u)
            wvf_put(wave_f[2u * x + 1u], f);
        for (i = 0; i < 4u; i++)
            s[i] /= n;
        if (wv.p == 2u) {
            wave_px[x] = (uint8_t)(pk * 24u / 32768u);
            wv.top = s[0] > wv.top ? s[0] : wv.top;
            for (i = 1u; i < 4u; i++)
                wv.tb = s[i] > wv.tb ? s[i] : wv.tb;
        } else
            for (i = 0; i < 4u; i++) {
                float q = s[i] / (i ? wv.tb : wv.top);
                q = q > 1e-4f ? brk_exp2f_c(0.8f * brk_log2f_c(q)) : 0.0f;
                wave_b[x][i] = (uint8_t)((i ? 255.0f : 20.0f) * (q > 1.0f ? 1.0f : q) + 0.5f);
            }
    } else {
        uint32_t a, z, c;
        blk_n = (uint8_t)(b->nslices < BLK_N ? b->nslices : BLK_N);
        a = x < blk_n ? b->slice[x] : 0u;
        z = x < blk_n ? b->slice[x + 1] : 0u;
        for (c = 0; c < BLK_W; c++) {
            uint32_t i0 = a + (z - a) * c / BLK_W, i1 = a + (z - a) * (c + 1u) / BLK_W, pk = 0u;
            for (i = i0; i < i1; i++) {
                int32_t v = b->pcm[i] < 0 ? -b->pcm[i] : b->pcm[i];
                if ((uint32_t)v > pk)
                    pk = (uint32_t)v;
            }
            blk_px[x][c] = (uint8_t)(pk * 19u / 32768u);
        }
    }
    if (++wv.x >= (wv.p == 4u ? BLK_N : 240u)) {
        wv.x = 0u;
        wv.l1 = wv.l2 = 0.0f;
        wv.p = (uint8_t)(wv.p == 4u ? 0u : wv.p + 1u);
    }
    return !wv.p;
}
static void wave_build(const brk_break_t *b)
{
    wave_later(b);
    while (!wave_step())
        ;
}

/* (17 Dec 2026) slot s of bank bk coded (brk_bank.h BANK_CODED): only in the bank built into the image, whose odds
 * CH_ODDS are; any other bank's slots plain, as they always were read */
static int bank_coded(const uint8_t *bk, const bank_slot_t *s)
{
#if CH_HAVE_BANK
    return bk == CH_BANK && (s->rsv & BANK_CODED) != 0u;
#else
    (void)bk;
    (void)s;
    return 0;
#endif
}
/* where a slot's slice j begins (its last one + 1: the break's length). The built-in bank's slots have no slice[] (CH_BANK_SLOT 36): an even
 * grid, worked out */
#ifndef CH_BANK_SLOT
#define CH_BANK_SLOT 168u
#endif
static uint32_t slot_cut(const bank_slot_t *s, uint32_t j)
{
#if CH_HAVE_BANK
    if (CH_BANK_SLOT < sizeof *s && (uintptr_t)s - (uintptr_t)CH_BANK < CH_BANK_SIZE)
        return s->len * j / s->nslices;
#endif
    return s->slice[j];
}
/* a bank's slot i (0..), or 0 when absent or not sane (size: the bytes the bank may span; CHOPPAH 1.4's) */
static const bank_slot_t *bank_check(const uint8_t *bank, uint32_t size, uint32_t i)
{
    const bank_header_t *h = (const bank_header_t *)bank;
    const bank_slot_t *s;
#if CH_HAVE_BANK
    const uint32_t sz = bank == CH_BANK ? CH_BANK_SLOT : 168u;
#else
    const uint32_t sz = 168u;
#endif
    if (!bank || h->magic != BANK_MAGIC || h->version != BANK_VERSION || i >= h->nslots || i >= BANK_NSLOTS ||
        16u + sz * (i + 1u) > size)
        return 0;
    s = (const bank_slot_t *)(bank + 16u + sz * i);
    if (s->data_off > size || s->data_len > size - s->data_off || s->len > CH_PCM_MAX ||   /* (no sum: it could wrap) */
        s->data_len < (BANK_PCM16(s) ? s->len * 2u : bank_coded(bank, s) ? 4u : (s->len + 1u) / 2u) ||
        !s->nslices || s->nslices > BANK_SLICES || !s->bars || slot_cut(s, s->nslices) != s->len || !s->bpm_x100)
        return 0;
    return s;
}

/* LOAF BREAKER (0.9.32, from CHOPPAH 1.4, FLEXOR: the site's BREAKS page): the player's own breaks, in two banks
 * (zones) of up to CU_MAX each, outside the store's objects, written whole over USB from the site's break manager
 * (app_sysex, ui/studio.c). Present, they come after the bank's, zone 0's then zone 1's (the breaks saved by number
 * keep theirs); a RESET ALL and WIPE MEMORY leave them (not in the store map).
 * Zone 0: PLAT_XDATA0 (16 KB) and the data area's start up to the KICK LAB's object (0xB6000), one run of 140 KB;
 * zone 1: PLAT_XDATA1 (92 KB, up to the settings). In the two XDATA windows the update loader takes a sector whose
 * bytes 0xF06..0xF07 read "AT" for an update record (plat.h): the page never sends one so (it nudges a nibble), and a
 * write that makes one is undone (cu_at_ok). A 0.9.32 TEST's zone 0 started at 0x97000 (CU_OLD, 124 KB): read there
 * while zone 0 holds none, until zone 0 is written again */
#define CU_MAX 4u                        /* breaks in a zone */
#define CU_NZ 2u
#define CU_OLD 0x97000u
static const uint32_t CU_ZB[CU_NZ] = {0x93000u, 0xE5000u};   /* each zone's start */
static const uint32_t CU_ZS[CU_NZ] = {35u, 23u};               /* and its sectors */
#define CU_CAP(z) (CU_ZS[z] * 4096u)
static uint32_t n_user, n_bank;          /* the player's breaks (each zone checked whole: cu_scan); the bank's */
static uint32_t n_uz[CU_NZ], cu_at[CU_NZ], cu_cap[CU_NZ];   /* each zone's breaks, where its bank is read, its room */
static uint32_t crc32_of(const uint8_t *p, uint32_t n)   /* zlib's */
{
    uint32_t c = ~0u, k;
    while (n--) {
        c ^= *p++;
        for (k = 0; k < 8u; k++)
            c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u)));
    }
    return ~c;
}
static uint32_t cu_check(uint32_t at, uint32_t cap)   /* the breaks of a bank at at, every one sane, or 0 */
{
    const uint8_t *p = plat_data(at);
    const bank_header_t *h = (const bank_header_t *)p;
    uint32_t k;
    if (!p || h->magic != BANK_MAGIC || !h->nslots || h->nslots > CU_MAX || h->data_size > cap - 16u ||
        crc32_of(p + 16, h->data_size) != h->crc32)
        return 0u;
    for (k = 0; k < h->nslots; k++) {
        const bank_slot_t *s = bank_check(p, cap, k);
        uint32_t j;
        if (!s)
            return 0u;
        for (j = 0; j < s->nslices; j++) /* (16 Dec 2026: the slices in order, so none past the break, the last being
                                          * its length: any tool's upload, its CRC no proof; checked here, once a scan,
                                          * not in bank_check, which every name and the order call) */
            if (s->slice[j] > s->slice[j + 1u])
                return 0u;
    }
    return h->nslots;
}
static void cu_scan(void)
{
    uint32_t z;
    n_user = 0u;
    for (z = 0; z < CU_NZ; z++) {
        cu_at[z] = CU_ZB[z];
        cu_cap[z] = CU_CAP(z);
        n_uz[z] = cu_check(cu_at[z], cu_cap[z]);
        if (!z && !n_uz[z] && (n_uz[z] = cu_check(CU_OLD, 31u * 4096u)) != 0u) {   /* (a 0.9.32 TEST's) */
            cu_at[z] = CU_OLD;
            cu_cap[z] = 31u * 4096u;
        }
        n_user += n_uz[z];
    }
}
/* bytes 0xF06..0xF07 of the sectors [at, at + n) that lie in an XDATA window: none "AT" (an update record's mark) */
static int cu_at_ok(uint32_t at, uint32_t n)
{
    uint32_t s;
    for (s = at & ~0xFFFu; s < at + n; s += 4096u) {
        const uint8_t *q = plat_data(s + 0xF06u);
        if ((s < PLAT_DATA_LO || s >= PLAT_DATA_HI) && q && q[0] == 'A' && q[1] == 'T')
            return 0;
    }
    return 1;
}
/* LOAF BREAKER (0.9.45, FLEXOR: the site's IMPORT page): the player's drum samples, a kit of three (the snare, the hat,
 * the clap), IMA ADPCM, in the two sectors of OBJ_BLE (0xDE000, 8 KB: no Bluetooth in LOAF BREAKER, nothing else
 * writes there), written whole over USB SysEx (zone 2, ui/studio.c kit_sysex) and read where they lie as they play
 * (perc_set_sample). A 16-byte header {KIT_MAGIC, the crc32 of what follows it, its size, 0}, then for each drum
 * {offset from the kit's start, its samples, its rate, its name (12)}, 24 bytes, then the data. WIPE MEMORY erases it
 * (the store map's), RESET ALL leaves it */
#define KIT_AT 0xDE000u
#define KIT_CAP 8192u
#define KIT_MAGIC 0x314B5244u               /* "DRK1" */
#define KIT_HEAD (16u + 3u * 24u)
typedef struct {
    uint32_t off, len, rate;
    char name[12];
} kit_ent_t;
static uint8_t kit_has;                  /* (bit v: drum v has its sample) */
static const kit_ent_t *kit_ent(uint32_t v)   /* (drum v's, or 0) */
{
    const uint8_t *p = plat_data(KIT_AT);
    return p && kit_has >> (v % 3u) & 1u ? (const kit_ent_t *)(const void *)(p + 16u + (v % 3u) * 24u) : 0;
}
static void kit_scan(void)
{
    const uint8_t *p = plat_data(KIT_AT);
    const uint32_t *h = (const uint32_t *)(const void *)p;
    uint32_t v;
    kit_has = 0u;
    if (p && h[0] == KIT_MAGIC && h[2] >= KIT_HEAD - 16u && h[2] <= KIT_CAP - 16u && crc32_of(p + 16, h[2]) == h[1])
        for (v = 0; v < 3u; v++) {
            const kit_ent_t *e = (const kit_ent_t *)(const void *)(p + 16u + v * 24u);
            if (e->len && e->off >= KIT_HEAD && e->off <= KIT_CAP && e->rate >= 8000u && e->rate <= 48000u &&
                e->len <= 2u * KIT_CAP && e->off + (e->len + 1u) / 2u <= 16u + h[2])   /* (off bounded first: the sum
                                          * could wrap past 4 GB, 15 Dec 2026) */
                kit_has |= (uint8_t)(1u << v);
        }
    for (v = 0; v < 3u && !LB_CUT_DRUMS; v++) {
        const kit_ent_t *e = kit_ent(v);
        perc_set_sample(v, e ? p + e->off : 0, e ? e->len : 0u, e ? e->rate : 0u);
    }
}
static void kit_name(uint32_t v, char *t)  /* (drum v's sample, its name; "" none) */
{
    const kit_ent_t *e = kit_ent(v);
    uint32_t k;
    for (k = 0; k < 12u; k++)
        t[k] = e && e->name[k] >= ' ' && e->name[k] <= 'z' ? e->name[k] : 0;
    t[12] = 0;
}
/* (24 Dec 2026, judge-builder) a break's number is what a pattern, a split, a drop, a break's own keys are saved by: the bank's
 * first BK_FIRST (the five of 0.9.138, the slowest), then the player's own, as every save of today has them, then what the
 * bank got since (POLYCHR 190): before the player's own it would have moved each of them by one. The CUSTOMs and the VST: their
 * whole bank first, as ever */
#ifndef BK_FIRST
#if LB_CUSTOM || LB_BIG
#define BK_FIRST 255u
#else
#define BK_FIRST 5u
#endif
#endif
static uint32_t own_at(void) { return n_synth + (n_bank < BK_FIRST ? n_bank : BK_FIRST); }   /* (the player's first) */
/* break i's slot and its bank: the bank built into the image (or a synthesised Amen), the player's among it (above) */
static const bank_slot_t *slot_of(uint32_t i, const uint8_t **bank)
{
    uint32_t z, f = own_at();
    *bank = 0;
    if (i >= f && i < f + n_user) {
        i -= f;
        for (z = 0; z < CU_NZ; i -= n_uz[z++])
            if (i < n_uz[z]) {
                *bank = plat_data(cu_at[z]);
                return bank_check(*bank, cu_cap[z], i);
            }
        return 0;
    }
#if CH_HAVE_BANK
    if (i >= f + n_user)                 /* (its place in the bank) */
        i -= n_user;
    if (i >= n_synth && i - n_synth < n_bank) {
        *bank = BANK_PTR;
        return bank_check(BANK_PTR, BANK_LEN, i - n_synth);
    }
#endif
    return 0;
}
#if LB_BHIT
static void bh_stale(void);              /* (ui/perchit.c) */
#endif
static void breaks_count(void)
{
    cu_scan();
    n_synth = n_bank = 0u;
#if CH_HAVE_BANK
    while (n_bank < BANK_NSLOTS && bank_check(BANK_PTR, BANK_LEN, n_bank))
        n_bank++;
#endif
    if (!n_bank)                         /* a build without a bank still has a break: a synthesised Amen */
        n_synth = 1u;
    n_breaks = n_synth + n_bank + n_user;
#if LB_BHIT
    bh_stale();                          /* (another bank of the player's: the drums' hits taken again) */
#endif
}

/* (4 Dec 2026) the player's breaks' names into set2 (un_*), for a backup read by the VST: its own breaks found there by
 * name, not by number */
static void un_put(void)
{
    uint32_t i, k, b = own_at();
    const uint8_t *bk;
    memset(set2.uname, 0, sizeof set2.uname);
    set2.un_tag = (uint8_t)UN_TAG;
    set2.un_base = (uint8_t)b;
    set2.un_n = (uint8_t)(n_user < 8u ? n_user : 8u);
    if (BK_FIRST < 255u)
        set2.chp |= UN_SIX;
    for (i = 0; i < set2.un_n; i++) {
        const bank_slot_t *sl = slot_of(b + i, &bk);
        for (k = 0; sl && k < 12u; k++)
            set2.uname[i][k] = sl->name[k];
    }
}

/* (24 Dec 2026) the bank's sixth stands after the player's own: its number moves the day they add one or take one out. Every number
 * saved as the sixth's becomes the new one (the break playing, a pattern's, a drop's, a split's B), with that break's own keys, split
 * and GRID; whoever had the new number has the old: a break taken out reads SAME, as ever, and is back where it was the day it is
 * put back. Only in a save made by a firmware with the sixth (UN_SIX): in 0.9.138's, every number past the fifth is the player's.
 * In RAM, kept at the next SAVE */
static uint8_t un_at;                    /* (how many of the player's stand before the sixth in the numbers in RAM) */
static uint8_t un_no(uint32_t v, uint32_t a, uint32_t b) { return (uint8_t)(v == a ? b : v == b ? a : v); }
static void un_two(void *v, uint32_t size, uint32_t a, uint32_t b)   /* (rows a and b of a table, one for the other) */
{
    uint8_t *p = (uint8_t *)v + a * size, *q = (uint8_t *)v + b * size;
    while (size--) {
        uint8_t t = *p;
        *p++ = *q;
        *q++ = t;
    }
}
static void un_swap(uint32_t a, uint32_t b)   /* (breaks a and b, one for the other, in everything that is saved by a number) */
{
    uint32_t i;
    wk_store();
    set.brk = un_no(set.brk, a, b);
    set.drop_brk = un_no(set.drop_brk, a + 1u, b + 1u);
    for (i = 0; i < NPAT_ALL; i++)
        kfxm.scb[i] = un_no(kfxm.scb[i], a + 1u, b + 1u);
    for (i = 0; i < NDROPS; i++) {
        const uint32_t w = 1u << (a + 2u) | 1u << (b + 2u);
        drop_rt_t *r = &dx.rt[i];
        steps.dm[i][2] = un_no(steps.dm[i][2], a + 1u, b + 1u);
#if LB_BIG
        (void)w;                         /* (the boxes stay: their breaks' numbers, kfxm.rtb, below) */
#else
        if (r->m[RT_BRK] & w && ~r->m[RT_BRK] & w)   /* (31 Dec 2026: a drop's chosen breaks, SAME and NEXT before them) */
            r->m[RT_BRK] ^= w;
#endif
        r->last[RT_BRK] = un_no(r->last[RT_BRK], a + 3u, b + 3u);
    }
    for (i = 0; i < WK_NB; i++)
        kx2.sp[i] = (sp_t)((kx2.sp[i] & ~SP_BMASK) | un_no(kx2.sp[i] & SP_BMASK, a + 1u, b + 1u));
#if LB_BIG
    for (i = 0; i < sizeof kfxm.rtb; i++)
        kfxm.rtb[i] = un_no(kfxm.rtb[i], a + 1u, b + 1u);
#endif
    un_two(kx2.sp, sizeof kx2.sp[0], a, b);
    un_two(kx2.wk, sizeof kx2.wk[0], a, b);
    un_two(kx2.wks, sizeof kx2.wks[0], a, b);
    un_two(kfxm.spg, sizeof kfxm.spg[0], a, b);
    un_two(kfxm.spd, 1u, a, b);
    un_two(kfxm.spl, 1u, a, b);
#if LB_BHIT
    for (i = 0; i < 2u * PERC_MEMS; i++) {   /* (28 Dec 2026: a SNARE's, a HAT's hit out of a break) */
        uint8_t *x = perc_xm(i / PERC_MEMS, i);
        if (x[PX_RSV] == PX_HIT)
            x[PX_DTIME] = un_no(x[PX_DTIME], a + 1u, b + 1u);
    }
#endif
    wk_brk = (wkrow_t)wk_idx();
}
static void un_fix(void)
{
    uint32_t a = BK_FIRST + un_at, b = BK_FIRST + n_user;
    un_at = (uint8_t)n_user;
    if (BK_FIRST == 255u || a == b || n_bank <= BK_FIRST)   /* (255: a CUSTOM, the VST: their whole bank first) */
        return;
    un_swap(a, b);
}
static void un_load(void)                /* (a power-on, a restore: what the save read says of its numbers) */
{
    int tag = set2.un_tag == UN_TAG, own = set2.un_base == own_at();
    un_at = (uint8_t)(tag && own && set2.chp & UN_SIX && set2.un_n <= CU_NZ * CU_MAX ? set2.un_n : n_user);
    un_fix();
#if LB_CUSTOM && !LB_BIG                 /* (26 Dec 2026: the BLACK's last break out for the drums: the player's own came after it: each keeps what is
                                          * saved for it, its number one less; the break gone is past the last: SAME) */
    if (tag && set2.un_base > own_at() && set2.un_base < WK_NB) {
        uint32_t i, d;
        for (d = set2.un_base; d > own_at(); d--)
            for (i = 0; i < n_user && d + i < WK_NB; i++)
                un_swap(d + i - 1u, d + i);
        set2.un_base = (uint8_t)own_at();
        drum_mute = drum_lat = 0u;       /* (and it had no drums: their switch, off since before, on: no key of the layers there to do it) */
    }
#endif
    if (set.brk >= n_breaks) {           /* (the break it was on gone: the first, with its own keys) */
        set.brk = 0u;
        wk_follow();
    }
}

/* break i's name, for the screen before it is in */
static const char *break_name(uint32_t i)
{
    static char t[13];
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    uint32_t k;
    for (k = 0; k < 12u; k++)
        t[k] = s ? s->name[k] : 0;
    t[12] = 0;
    return s ? t : LB_BHIT && i >= n_breaks ? "GONE" : brk0.name;   /* (GONE, 28 Dec 2026: a SNARE's or a HAT's own, deleted from the site) */
}

/* (1 Dec 2026, FLEXOR: "un système d'ordre afin de pouvoir les mettre et les ranger comme on le souhaite ... mieux régler
 * l'enchaînement des breaks souhaités dans le live") the breaks in the player's order, ALGORITHM's: set2.bord's names
 * first (each the first break of that name not yet placed), then the others in the FM-1's own order (the bank's by
 * tempo, then the player's). None set (or more breaks than it holds: the VST's bank): the FM-1's own order */
#define BORD_TAG 0xB0u
#define BORD_N 24u
static int brk_named(uint32_t i, const char *nm)
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    uint32_t k;
    if (!s)
        return 0;
    for (k = 0; k < 12u; k++)
        if (s->name[k] != nm[k])
            return 0;
        else if (!nm[k])
            break;
    return 1;
}
static uint32_t bk_nth(uint32_t i)       /* (24 Dec 2026) the FM-1's own order: the bank's, the sixth after its fifth, then the player's */
{
    uint32_t f = own_at(), six = n_breaks - n_user - f;
    return i < f ? i : i < f + six ? i + n_user : i - six;
}
static uint32_t bord_list(uint8_t *o)    /* o[n_breaks] the play order (BORD_N at most): its length */
{
    uint32_t n = n_breaks, k = 0u, i, b;
    uint32_t used = 0u;
    if (n > BORD_N || set2.bord_tag != BORD_TAG) {
        for (i = 0; i < n && i < BORD_N; i++)
            o[i] = (uint8_t)bk_nth(i);
        return n < BORD_N ? n : BORD_N;
    }
    for (i = 0; i < set2.bord_n && i < BORD_N; i++)
        for (b = n_synth; b < n; b++)
            if (!(used >> b & 1u) && brk_named(b, set2.bord[i])) {
                used |= 1u << b;
                o[k++] = (uint8_t)b;
                break;
            }
    for (i = 0; i < n; i++)
        if (!(used >> (b = bk_nth(i)) & 1u))
            o[k++] = (uint8_t)b;
    return k;
}
static uint32_t bord_step(uint32_t cur, int32_t d)   /* the break d (±1) after cur in that order, round */
{
    uint8_t o[BORD_N];
    uint32_t n, i;
    if (n_breaks > BORD_N || (set2.bord_tag != BORD_TAG && own_at() + n_user == n_breaks))
        return n_breaks ? (cur + (d > 0 ? 1u : n_breaks - 1u)) % n_breaks : 0u;
    n = bord_list(o);
    for (i = 0; i < n && o[i] != cur; i++)
        ;
    if (i >= n)
        return o[0];
    return o[(i + (d > 0 ? 1u : n - 1u)) % n];
}

/* break i into pcm_a and the descriptor the render isn't using (whatever plays from pcm_a meanwhile is muted, see
 * break_poll); hand it to the render after */
/* LOAF BREAKER (0.9.71, FLEXOR, from CHOPPAH 1.5, PRD S-030): the split, break B's number */
static uint32_t split_b_of(uint32_t a)
{
    uint32_t v = sp_get(a) & SP_BMASK, b = v ? v - 1u : bord_step(a, 1);
    return b < n_breaks ? b : n_synth;
}
/* (8 Dec 2026, FLEXOR: "demi, quart, 8e, 16e, et ensuite tes dispositions"): the split's DISPO, a bit a 16th of the
 * loop, 1 B; HALF the loop as it lies (A's bar, then B's); GRID the break's own (kfxm.spg, SPLIT's PRESETS) */
/* (20 Dec 2026, FLEXOR: "des variations avec 8th avec les snares de A sur 5 et 13, puis ceux de B et pareil pour
 * 16th ... il me faut les A et B pour 8 et A et B pour 16"): 8TH SN A (the 8TH, A's snares on 5 and 13: AAAA ABBB),
 * 8TH SN B its mirror (BBBB BAAA), 16TH SN B (the 16TH, B's: AABB BABB), 16TH SN A its mirror (BBAA ABAA); the 8TH's
 * own 5 and 13 are B's already, the 16TH's A's. After GRID as saved (an older firmware reads them HALF), turned beside
 * their 8TH / 16TH (global.c SPD_ORD) */
enum { SPD_HALF, SPD_QTR, SPD_8TH, SPD_16TH, SPD_BA, SPD_LASTQ, SPD_BAREND, SPD_ALT, SPD_SNARE, SPD_KICK, SPD_GRID,
       SPD_8SA, SPD_16SB, SPD_8SB, SPD_16SA, SPD_N };
static const uint32_t SPD_MASK[SPD_N] = {0xFFFF0000u, 0xFF00FF00u, 0xF0F0F0F0u, 0xCCCCCCCCu, 0x0000FFFFu,
                                         0xFF000000u, 0xF000F000u, 0xAAAAAAAAu, 0x10101010u, 0xFAFEFAFEu, 0u,
                                         0xE0E0E0E0u, 0xDCDCDCDCu, 0x1F1F1F1Fu, 0x23232323u};
static uint32_t spd_of(uint32_t a) { return a < WK_NB && (kfxm.spd[a] & 15u) < SPD_N ? kfxm.spd[a] & 15u : 0u; }
static uint32_t sp_mask(uint32_t a) { return spd_of(a) == SPD_GRID ? kfxm.spg[a] : SPD_MASK[spd_of(a)]; }
static uint8_t spv_a, spv_on, spv_hold;  /* (CHANGE BY SPLIT: 1 + the old break, asked; the loop old + new playing;
                                          * the new one waiting for that loop's second bar) */
static uint8_t spv_l, spv_j, spv_ps;     /* (20 Dec 2026, FLEXOR: "un changement progressif ... oui a mettre quelque
                                          * part": CHANGE BLEND 2 / 4 / 8, the change over that many loops: the loops
                                          * old + new, the new break's share growing a loop at a time (each bar's last
                                          * 16 j / L 16ths, j the loop), then the new. spv_l L (0 BY SPLIT's halves),
                                          * spv_j the loop playing, spv_ps the step last seen) */
#define SPC_N 5u                         /* (CHANGE: 0 CUT, 1 BY SPLIT, 2 BLEND 2, 3 BLEND 4, 4 BLEND 8; an older
                                          * firmware reads the blends BY SPLIT) */
static uint32_t spv_mask(void)           /* the blend's loop j of L: the new break's 16ths of each bar */
{
    uint32_t k = 16u * spv_j / spv_l, b = k ? (0xFFFFu << (16u - k)) & 0xFFFFu : 0u;
    return b | b << 16;
}
static void spv_begin(void)              /* (the loops old + new beginning: CHANGE as it is then) */
{
    spv_l = (uint8_t)(spv_on && kfxm.spc >= 2u && kfxm.spc < SPC_N ? 2u << (kfxm.spc - 2u) : 0u);
    spv_j = 1u;
    spv_ps = 0u;
}
static void split_push(void)
{
    uint32_t a = set.brk;
    if (spv_on && spv_l) {               /* (a blend: its share of the new, at full level) */
        brk_split_disp(1, spv_mask(), 1.0f);
        return;
    }
    brk_split_disp(!spv_on && a < WK_NB && spd_of(a) ? 1 : 0, a < WK_NB ? sp_mask(a) : 0u,
                   a < WK_NB && kfxm.spl[a] && !spv_on ? (float)(kfxm.spl[a] - 1u) * 0.01f : 1.0f);
}
/* (10 Dec 2026, FLEXOR: "le split ... comment est-ce qu'on peut alléger ça sans impacter la qualité"): IMA ADPCM only
 * reads forwards, so a bar past the first was reached by decoding the bars before it and throwing them away (the
 * split's A and B on bar 2: up to twice the decode). The bank's breaks carry their reader as it is where their second bar
 * begins, bar_from(s, 1) (tools/prep_breaks.py: bank_data.h CH_BANK_MID, flash, no RAM): the bar decoded from there, the
 * same samples bit for bit. The player's own breaks the old way.
 * (17 Dec 2026) every read of a slot's samples is a reader, adpcm_read's (the bank built into the image coded, any other
 * plain). rd_set puts one on slot s of bank bk at sample at (0 or its second bar's first) when the bank knows how it is
 * there, else at the slot's start; returns the sample it is on (the caller decodes and lets go the rest: a coded slot has
 * none, and its bar's samples stay where they were written until the bar is whole, the reader goes back to them) */
static uint32_t rd_set(const uint8_t *bk, const bank_slot_t *s, uint32_t at, adpcm_reader_t *r)
{
    memset(r, 0, sizeof *r);
    r->p = bk + s->data_off;
#if CH_HAVE_BANK
    if (bank_coded(bk, s)) {
        uint32_t k;
        for (k = 0; at && k < (uint32_t)CH_BANK_NMID; k++)
            if ((uint32_t)(CH_BANK_MID[k].p - r->p) < s->data_len) {
                *r = CH_BANK_MID[k];
                return at;
            }
        r->x = *(const uint32_t *)(const void *)r->p;
        r->p += 4;
    }
#else
    (void)at;
#endif
    return 0u;
}
/* the split's half of a slot: its slices in the bar, re-based to `base` and scaled from the bar's n samples to m, at
 * most 16; into d->slice from k. Returns the count */
static uint32_t split_slices(const bank_slot_t *s, uint32_t bar, uint32_t from, uint32_t n, uint32_t m,
                             uint32_t base, brk_break_t *d, uint32_t k)
{
    uint32_t bars = s->bars ? s->bars : 1u, j0, j1, st, j, c = 0u;
    if (bar >= bars)
        bar = bars - 1u;
    j0 = s->nslices * bar / bars;
    j1 = s->nslices * (bar + 1u) / bars;
    st = (j1 - j0 + 15u) / 16u;          /* (a 32-slice bar: every other marker) */
    for (j = j0; j < j1; j += st) {
        const uint32_t y = slot_cut(s, j);
        uint32_t x = c && y > from ? (uint32_t)((float)(y - from) * (float)m / (float)n) : 0u;
        x += base;
        if (c && x <= d->slice[k + c - 1u])
            continue;                    /* (markers that met when scaled) */
        if (x >= base + m)
            break;
        d->slice[k + c++] = x;
    }
    return c;
}
/* the split: bar 1 of break a (as it is), then bar 2 of break b repitched to a's bar's length (it plays at a's
 * tempo), in pcm_a. b's bar decoded to pcm_a's end, then read forwards into place behind a's: the reads stay ahead
 * of the writes. 0: one isn't there */
/* (9 Dec 2026, FLEXOR: "plus fluide") the split centred in pcm_a as every break, A's bar ending at pcm_a's middle and
 * B's from it: a split comes in as any break does, written beside the one playing (glide_*), no mute. split_head
 * has A's bar to read (bar_a) and the descriptor, split_tail_begin B's bar (the glide's second stage, once the old break's
 * second bar is no longer played; break_begin both, one after the other) */
#define SP_MID (CH_PCM_MAX / 2u)
static struct {
    uint32_t b, la, lb, m, o;            /* (o: B's samples repitched so far) */
    uint8_t own, barb;
} spx;
static uint32_t bar_from(const bank_slot_t *s, uint32_t bar)
{
    uint32_t bars = s->bars ? s->bars : 1u;
    return (s->len / bars * (bar < bars ? bar : bars - 1u)) & ~1u;
}
/* (26 Dec 2026: one for the glide, the split's A and its B, each of which had its own) samples of a slot on their way into pcm_a, some at a time: from
 * `from` up to `end`, the reader on `i`; before `from`, the bars before it, decoded and let go (none when the bank knows its reader there: rd_set) */
typedef struct {
    adpcm_reader_t r;                    /* (a 16-bit slot's p: its start) */
    int16_t *dst;
    uint32_t i, from, end;
#if LB_BIG
    uint8_t p16;                         /* (the VST's 16-bit bank, read in place: 1, 2 a split's bar, at once) */
#endif
} bar_rd_t;
static bar_rd_t bar_a, bar_b;            /* a break's two bars, one after the other, or a split's A; its B */
static void bar_set(bar_rd_t *b, const uint8_t *bk, const bank_slot_t *s, uint32_t from, uint32_t n, int16_t *dst, int split)
{
    b->i = rd_set(bk, s, from, &b->r);   /* (10 Dec 2026: from the bar's start when known) */
    b->from = from;
    b->end = from + n;
    b->dst = dst;
#if LB_BIG
    b->p16 = (uint8_t)(BANK_PCM16(s) ? 1 + split : 0);
#else
    (void)split;
#endif
}
static uint32_t bar_read(bar_rd_t *b, uint32_t n)   /* n samples' worth more; what is left of n */
{
#if LB_BIG
    if (b->p16) {
        const int16_t *x = (const int16_t *)(const void *)b->r.p;
        uint32_t k = b->end - b->i;
        if (b->p16 == 2u) {
            if (k)
                memcpy(b->dst, x + b->from, 2u * (b->end - b->from));
            b->i = b->end;
            return n;
        }
        k = k < n ? k : n;
        memcpy(b->dst + b->i, x + b->i, 2u * k);
        b->i += k;
        return n - k;
    }
#endif
    while (n && b->i < b->end) {
        int out = b->i >= b->from;
        uint32_t k = (out ? b->end : b->from) - b->i;
        k = k < n ? k : n;
        adpcm_read(&b->r, CH_ODDS, out ? b->dst + (b->i - b->from) : 0, k);
        b->i += k;
        n -= k;
    }
    return n;
}
static const brk_break_t *split_head(uint32_t a, uint32_t b, brk_break_t *d)
{
    const uint8_t *ka;
    const bank_slot_t *sa = slot_of(a, &ka), *sb = slot_of(b, &ka);
    uint32_t la, lb, fa, o, k, na, nb, m;
    if (!sa || !sb)
        return 0;
    la = sa->len / (sa->bars ? sa->bars : 1u);
    lb = sb->len / (sb->bars ? sb->bars : 1u);
    la = la < SP_MID - 8u ? la : SP_MID - 8u;
    lb = lb < SP_MID - 8u ? lb : SP_MID - 8u;
    if (la < 64u || lb < 64u || lb > 7u * la)
        return 0;
    sa = slot_of(a, &ka);
    fa = bar_from(sa, split_bars_of(a) & 1u);
    bar_set(&bar_a, ka, sa, fa, la, pcm_a + SP_MID - la, 1);
    spx.own = (uint8_t)(a < WK_NB && kfxm.spd[a] >> 4 & 1u && !spv_a);   /* (8 Dec 2026: B at its own pitch: its bar as
                                          * it is, its slices where they fall) */
    m = spx.own ? lb : la;
    spx.b = b;
    spx.la = la;
    spx.lb = lb;
    spx.m = m;
    spx.barb = (uint8_t)((split_bars_of(a) >> 1) & 1u);
    na = split_slices(sa, split_bars_of(a) & 1u, fa, la, la, 0u, d, 0u);
    nb = split_slices(sb, spx.barb, bar_from(sb, spx.barb), lb, m, la, d, na);
    d->pcm = pcm_a + SP_MID - la;
    d->wr = 0u;
    d->len = la + m;
    d->rate = sa->rate;
    d->bpm_x100 = sa->bpm_x100;          /* (two bars of a's: its tempo) */
    d->bars = 2u;
    d->nslices = na + nb;
    d->slice[na + nb] = la + m;
    d->split = na;
    for (k = o = 0; o < 5u && sa->name[o] && sa->name[o] != ' '; o++)   /* "AMEN10+FOCUZ" */
        d->name[k++] = sa->name[o];
    d->name[k++] = '+';
    for (o = 0; k < 12u && o < 12u && sb->name[o] && sb->name[o] != ' '; o++)
        d->name[k++] = sb->name[o];
    d->name[k] = 0;
    return d;
}
/* B's bar from pcm_a's middle: as it is (ITS OWN), or repitched to A's bar, decoded to pcm_a's end and read forwards
 * into place (the reads ahead). In steps (9 Dec 2026): split_tail_begin, then split_tail_step(n) n samples' worth a call
 * (the glide's: a frame each, its reads guarded up to split_tail_done), 1 when whole */
static void split_tail_begin(void)
{
    const uint8_t *kb;
    const bank_slot_t *s = slot_of(spx.b, &kb);
    spx.o = s ? 0u : spx.la;             /* (gone since: nothing to write) */
    bar_b.i = bar_b.from = bar_b.end = 0u;
    if (s)
        bar_set(&bar_b, kb, s, bar_from(s, spx.barb), spx.lb, spx.own ? pcm_a + SP_MID : pcm_a + CH_PCM_MAX - spx.lb, 1);
}
static uint32_t split_tail_done(void)    /* B's samples in place so far */
{
    return spx.own ? (bar_b.i > bar_b.from ? bar_b.i - bar_b.from : 0u) : spx.o;
}
static int split_tail_step(uint32_t n)
{
    uint32_t la = spx.la, lb = spx.lb;
    int16_t *raw = bar_b.dst, *dst = pcm_a + SP_MID;
    n = bar_read(&bar_b, n);
    if (bar_b.i < bar_b.end)
        return 0;
    if (spx.own)
        return 1;
    for (n = n ? n / 4u + 1u : 0u; spx.o < la && n; spx.o++, n--) {   /* 4-point Hermite, as the voices read */
        float pos = (float)spx.o * ((float)lb / (float)la);
        int32_t i = (int32_t)pos, y;
        float t = pos - (float)i, xm = (float)raw[i > 0 ? i - 1 : 0], x0 = (float)raw[i];
        float x1 = (float)raw[(uint32_t)i + 1u < lb ? i + 1 : i], x2 = (float)raw[(uint32_t)i + 2u < lb ? i + 2 : i];
        float c1 = 0.5f * (x1 - xm), c2 = xm - 2.5f * x0 + 2.0f * x1 - 0.5f * x2, c3 = 0.5f * (x2 - xm) + 1.5f * (x0 - x1);
        y = (int32_t)(((c3 * t + c2) * t + c1) * t + x0);
        dst[spx.o] = (int16_t)(y > 32767 ? 32767 : y < -32768 ? -32768 : y);
    }
    return spx.o >= la;
}
/* (8 Dec 2026) every break from the bank centred in pcm_a, its second bar from pcm_a's middle: the next one's first bar
 * then goes beside the bar playing, never over it (glide_*, break_poll) */
static int16_t *pcm_mid(uint32_t len) { return pcm_a + (CH_PCM_MAX / 2u - (len < CH_PCM_MAX ? len : CH_PCM_MAX) / 2u); }
static void break_hdr(brk_break_t *d, const bank_slot_t *s)   /* (a bank slot's break, its PCM in pcm_a) */
{
    uint32_t k;
    d->pcm = pcm_mid(s->len);
    d->wr = 0u;
    d->len = s->len;
    d->rate = s->rate;
    d->bpm_x100 = s->bpm_x100;
    d->bars = s->bars;
    d->nslices = s->nslices;
    d->split = 0u;
    for (k = 0; k <= s->nslices; k++)
        d->slice[k] = slot_cut(s, k);
    for (k = 0; k < 12u; k++)
        d->name[k] = s->name[k];
    d->name[12] = 0;
}
/* (8 Dec 2026, FLEXOR: "que le break soit effectif à la fin du break en cours ... qu'il n'y ait pas cette micro-coupure
 * ... quitte à ce que changer de break peut mettre plus de temps"): the next break written beside the one playing, never
 * over it. Both centred in pcm_a (pcm_mid), so while the old one plays its second bar (from pcm_a's middle on), the new
 * one's first bar goes before the middle, where nothing is read but the old first bar's slices a sequence may still
 * call (they hear the new break a step early); the render takes it at the loop's first step (brk_swap_at_loop: no mute,
 * the voices carried over); its second bar is written next, over the old second bar no longer played (brk_guard keeps
 * the new break's reads before it meanwhile). gl.stage 1: the first bar in place, waiting for the loop; 2: in, the
 * second bar to write */
#define GL_CHUNK 12288u                  /* (samples written a frame: a few ms on the FM-1) */
#define GL_BIT 2048u                     /* (of them, those written between two looks at the keys: bar_keys) */
static struct {
    uint8_t stage, sp, in;               /* (in: its second bar begun) */
    uint32_t brk, len, mid, left;        /* (left: of this frame's GL_CHUNK, what is still to write) */
    brk_break_t *d;
} gl;
static int glide_ok(uint32_t i)          /* (a bank or player's break, two bars, or a split (9 Dec 2026), after one whose
                                          * second half starts at pcm_a's middle) */
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    const brk_break_t *c = brk_get_break();
    return s && (spv_a || split_on_of(i) || (s->len <= CH_PCM_MAX && s->bars == 2u)) && c && c->bars == 2u &&
           c->pcm + (c->split ? c->slice[c->split] : c->len / 2u) == pcm_a + SP_MID;
}
static const brk_break_t *glide_begin(uint32_t i)   /* the first bar written, the break handed over for the loop */
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    gl.d = brk_get_break() == &brk_cur[0] ? &brk_cur[1] : &brk_cur[0];
    gl.brk = i;
    gl.sp = gl.in = 0u;
    gl.left = GL_CHUNK;
    if (spv_a || split_on_of(i)) {       /* (9 Dec 2026: a split, its A's bar now, B's once in: split_tail_begin) */
        if (!split_head(spv_a ? spv_a - 1u : i, spv_a ? i : split_b_of(i), gl.d))
            return 0;
        gl.sp = 1u;
        gl.mid = spx.la;
        memcpy(gl.d->roles, brk_get_break()->roles, sizeof gl.d->roles);
        gl.stage = 3u;                   /* (9 Dec 2026: its first bar written a frame at a time: glide_poll) */
        return gl.d;
    }
    gl.len = s->len;
    gl.mid = s->len / 2u;
    bar_set(&bar_a, bk, s, 0u, gl.mid, pcm_mid(s->len), 0);
    break_hdr(gl.d, s);
    memcpy(gl.d->roles, brk_get_break()->roles, sizeof gl.d->roles);   /* (the old roles meanwhile, CHAOS's; the new
                                          * ones once whole: break_after) */
    gl.stage = 3u;                       /* (9 Dec 2026: its first bar written a frame at a time: glide_poll) */
    return gl.d;
}
static uint32_t glide_need(uint32_t i)   /* (9 Dec 2026: break_poll's lead: the first bar's samples to decode, the
                                          * bars before it in the slot too: ADPCM reads forwards) */
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(spv_a ? spv_a - 1u : i, &bk);
    uint32_t bars;
    if (!s)
        return 0u;
    bars = s->bars ? s->bars : 1u;
    if (!spv_a && !split_on_of(i))
        return s->len / 2u;
    {
        uint32_t b = (spv_a ? split_bars_of(spv_a - 1u) : split_bars_of(i)) & 1u;
        if (bank_coded(bk, s))           /* (10 Dec 2026: its bar's start known, rd_set: that bar alone) */
            b = 0u;
        return s->len / bars * (1u + b);
    }
}
static uint16_t glide_wr(uint32_t n)     /* (brk_break_t.wr: n samples written, in its unit; never 0, which is whole) */
{
    n >>= BRK_WR_SH;
    return (uint16_t)(n < 1u ? 1u : n > 0xFFFFu ? 0xFFFFu : n);
}
static void glide_hand(int at_loop)      /* (16 Dec 2026: its first bar written, handed over, its second bar to write
                                          * after the swap: the render knows it from wr, the samples written so far, and
                                          * takes a slice there a bar earlier meanwhile, never silence; 0 once whole) */
{
    gl.d->wr = glide_wr(gl.mid);
    if (at_loop)
        brk_swap_at_loop(gl.d);
    else
        brk_swap_break(gl.d);
}
/* (26 Dec 2026) what a frame writes, GL_CHUNK, goes GL_BIT samples at a time as it begins (main.c app_frame), the keys read between; the frame's own
 * glide_poll writes what may be left and does the rest as it always did: the render sees the same steps. 1: some written, more may be to write */
static int glide_ahead(void)
{
    uint32_t n = gl.left < GL_BIT ? gl.left : GL_BIT, k;
    if (gl.stage == 1u && !brk_swap_waiting() && brk_get_break() == gl.d)
        gl.stage = 2u;
    if (gl.stage < 2u)
        return 0;
    if (gl.stage == 2u && !gl.in) {      /* (its second bar, over the old one's) */
        if (brk_get_break() != gl.d)
            return 0;                    /* (16 Dec 2026: glide_cancel's, in at the next step: the old break's second bar
                                          * left as it is until then, its voices may still read it; guarded, they were
                                          * silent) */
        gl.in = 1u;
        brk_guard(0, (int32_t)gl.mid);   /* (not written yet: its reads there a bar earlier, pcm_twin) */
        bar_a.end = gl.len;
        if (gl.sp)
            split_tail_begin();
    }
    k = bar_read(gl.in && gl.sp ? &bar_b : &bar_a, n);
    gl.left -= n - k;
    return k < n;
}
static int glide_poll(void)              /* 1: the new break whole (set.brk, its roles and wave to do) */
{
    uint32_t n;
    while (glide_ahead())
        ;
    n = gl.left;
    gl.left = GL_CHUNK;
    if (gl.stage == 3u) {                /* (its first bar a frame's worth at a time, then handed over for the loop) */
        if (bar_a.i >= bar_a.end) {
            gl.stage = 1u;
            glide_hand(1);
        }
        return 0;
    }
    if (!gl.in)
        return 0;
    if (gl.sp ? !split_tail_step(n) : bar_a.i < bar_a.end) {   /* (9 Dec 2026: a frame's worth at a time, the keys read between: its
                                          * reads up to what is written, the rest silent meanwhile) */
        n = gl.sp ? gl.mid + split_tail_done() : bar_a.i;
        brk_guard(0, (int32_t)n);
        gl.d->wr = glide_wr(n);          /* (after brk_guard's call: after the writes) */
        return 0;
    }
    brk_guard(0, 0x7FFFFFFF);
    gl.d->wr = 0u;
    gl.stage = gl.in = 0u;
    return 1;
}
/* (26 Dec 2026) the coded bank takes four times as long to read as before (adpcm.c rd_coded): written GL_BIT samples at a time, the keys read between,
 * so that one pressed meanwhile waits about a millisecond, never the whole of it: a frame's share of a change (glide_ahead), and what break_poll
 * writes at once as the break plays (in a drop's GAP, or asked as the loop ends: bar_keys). Stopped, or as the FM-1 starts, without a stop: PLAY then
 * finds the break whole, as it did. Only break_poll's: a break loaded from inside the input reads no keys (tools/stack_calls.py: no way round) */
static uint32_t brk_fr_at;               /* (when main.c's break_poll was last begun: brk_fr_ms, the slowest frame lately; what is written at once is no frame) */
static void bar_keys(void)
{
    if (playing_now())
        app_input_only();
    brk_fr_at = plat_ms();
}
static void glide_bar1(void)             /* (what is left of its first bar, at once) */
{
    while (bar_a.i < bar_a.end) {
        (void)bar_read(&bar_a, GL_BIT);
        bar_keys();
    }
    gl.stage = 1u;
}
static void glide_now(void)             /* (asked too late to write a frame at a time: the first bar at once, in at the
                                          * loop's end all the same) */
{
    glide_bar1();
    glide_hand(1);
}
static void glide_cancel(void)           /* (the loop passed before it was asked: in at the next step instead) */
{
    if (gl.stage == 3u)                  /* (its first bar not whole yet: now, at once) */
        glide_bar1();
    brk_swap_at_loop(0);
    brk_split_disp(0, 0u, 1.0f);         /* (no DISPO until B is written: glide_poll, then split_push) */
    if (gl.stage == 1u && brk_get_break() != gl.d) {
        glide_hand(0);
        gl.stage = 2u;
    }
}
/* break i written whole, no glide on its way: break_begin what to read and its header, then break_more n samples' worth at a time, 1 when whole
 * (26 Dec 2026: apart, for break_poll to read the keys between); its roles and the strip's wave the caller's */
static const brk_break_t *break_begin(uint32_t i)
{
    const uint8_t *bk;
    const bank_slot_t *s = slot_of(i, &bk);
    brk_break_t *d = brk_get_break() == &brk_cur[0] ? &brk_cur[1] : &brk_cur[0];
    const brk_break_t *b = &brk0;
    gl.sp = 0u;
    if (s && ((spv_a && split_head(spv_a - 1u, i, d)) ||   /* (8 Dec 2026: CHANGE BY SPLIT, a loop of the old as A, the new as B) */
              (split_on_of(i) && split_head(i, split_b_of(i), d)))) {   /* (0.9.71: the split, A and B) */
        split_tail_begin();
        gl.sp = 1u;
        b = d;
    } else if (s) {
        bar_set(&bar_a, bk, s, 0u, s->len, pcm_mid(s->len), 0);   /* (8 Dec 2026: centred, pcm_mid) */
        break_hdr(d, s);
        b = d;
    } else {                             /* a built-in style, played into RAM now */
        bar_a.i = bar_a.end = 0u;
        if (i >= n_synth)
            i = 0u;
#if !CH_HAVE_BANK                        /* (a bank build has no synthesised breaks: their code stays out) */
        if (brk_synth_style_len(i, CH_RATE) <= CH_PCM_MAX)
            brk_synth_style(pcm_a, CH_RATE, i, &brk0);
#endif
    }
    set.brk = (uint8_t)i;
    return b;
}
static int break_more(uint32_t n)
{
    n = bar_read(&bar_a, n);
    return bar_a.i >= bar_a.end && (!gl.sp || split_tail_step(n));
}
static const brk_break_t *break_load(uint32_t i)   /* (as the FM-1 starts: the audio isn't running yet) */
{
    const brk_break_t *b = break_begin(i);
    while (!break_more(0xFFFFFFFFu))
        ;
    brk_auto_roles((brk_break_t *)b);    /* (0.9.75: the Slice Map heard, for HOME › CHAOS) */
#if LB_FX2
    brk_fol_roles((brk_break_t *)b);
#endif
    wave_build(b);
    return b;
}

/* what a new FM-1 has in it, over the defaults (ui/factory.c): written once every save has been looked for, and on RESET, EVERYTHING; in
 * the simulator at the start with LOAF_FRESH=1 alone (its scenarios start from 0.9.138's defaults) */
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
#define FACT_RUN (getenv("LOAF_FRESH") != 0)
#else
#define FACT_RUN 1
#endif
static uint8_t fact_new;                 /* (no patterns saved, nor settings: a new FM-1) */
static void fact_kicks(void);            /* (RESET's items call them one by one: ui/reset.c) */
#if LB_KM2 && LB_AG
static void fact_kick(uint32_t k);       /* (KICK 1 + k alone, then in hand; its volume, FX1, FX2 and knobs' functions kept) */
#endif
static void fact_drums(void);
static void fact_mix(void);
static void fact_knobs(void);
static void fact_keys(void);
static void fact_look(void);
static void fact_break(void);
static void fact_drops(void);
static void fact_rest(void);
static void fact_all(void);
void app_init(void)
{
    int fresh = 0;                       /* (0.9.33: no settings saved: a new FM-1) */
    st_alien = 0u;                       /* (3 Dec 2026: the simulator's reboot runs this again, statics kept) */
    set2.ltok[0] = set2.ltok[1] = 0u;
    memset(kick_rum_line, 0, sizeof kick_rum_line);   /* (23 Dec 2026: in the SRAM's top; the simulator's reboot zeroes nothing) */
    kick_rumble_buf(kick_rum_line, KICK_RUM_LEN);
    brk_init();
    brk_fx_init();
    brk_fx_delay_buffer(dub_line, CH_DUB_LEN);
#if LB_FX2
    keep_buffer(dub_line, CH_DUB_LEN);
    keep_takes(0u);
    keep_key(0u, 0u, 0u, 0u);            /* (the main loop's words: a key held, let go) */
#endif
    kick_init();
    if (!LB_CUT_DRUMS)
        perc_init();
    ovl_init(ovl_line);
    breaks_count();                      /* the bank's (breaks/breaks.txt), then the player's own (0.9.32) */
    kit_scan();                          /* (0.9.45: the player's drum samples) */
    settings_defaults();                 /* (what a shorter, older save doesn't reach keeps these) */
    {
        int sz = lbs_size(OBJ_SETTINGS);
        if (sz < (int)SET_SIZE_MIN || sz > (int)sizeof set || lbs_load(OBJ_SETTINGS, &set, (uint32_t)sz) != sz) {
            set.magic = 0u;
            st_alien = (uint8_t)(sz > (int)sizeof set);   /* (longer than LOAF BREAKER ever wrote: another firmware's, as below) */
        } else if (set.magic == SET_MAGIC && (sz != (int)sizeof set || set.pxv != PX_OK)) {   /* (26 Dec 2026, a player's
                                          * FM-1: LOAF BREAKER installed for the first time after CHOPPAH: no mark yet to
                                          * tell its settings by (below), read as LOAF BREAKER's: its slices' levels, the
                                          * break's first half silent, no TUTORIAL window. Every release since the first,
                                          * 0.9.1, writes them whole, PX_OK at their end: without it, another
                                          * firmware's) */
            set.magic = 0u;
            st_alien = 1u;
        } else if (sz <= (int)offsetof(settings_t, novice))
            set.novice = 0u;             /* (TEST: a save from before the MODE: its owner knows the way, EXPERT) */
        if (set.magic == SET_MAGIC && sz <= (int)offsetof(settings_t, tut))
            set.tut = 0u;
        if (set.magic == SET_MAGIC && !(set.skin & 0x80u))   /* (LOAF BREAKER, 0.237: a save from before the 1.0's
                                          * skins: its place in the 18 before, the nearest kept) */
            set.skin = (uint8_t)(0x80u | skin_old(set.skin));
        if (set.pxv != PX_OK) {          /* (LOAF BREAKER: a save from before the drums' extras: smem the MELODY's
                                          * leftovers, cleared) */
            memset(set.smem, 0, sizeof set.smem);
            set.pxv = PX_OK;
        }
        if (set.bkeys.bk[0] != BK_TAG || set.bkeys.bk[1] >= BKP_N)
            bk_defaults();               /* (LOAF BREAKER: a save from before the BLACK KEYS: the STAB's leftovers) */
    }
    if (set.magic == SET_MAGIC || st_alien) {   /* (3 Dec 2026, issue #6) LOAF BREAKER's mark in set2 (after the KICK LAB) and
                                          * another in the settings: they are another firmware's (CHOPPAH's, its magic
                                          * the same): none of the store read, a new FM-1's start */
        int n = plat_store_load(OBJ_KLAB, lb_bu_buf, sizeof lb_bu_buf);
        uint32_t m = sizeof klab, at = m + (uint32_t)offsetof(set2_t, ltok);
        uint32_t mg = S2_MAGIC;
        if (n >= (int)(at + 2u) && !memcmp(lb_bu_buf + m, &mg, 4u) && lb_bu_buf[at] >= 0x10u &&
            (st_alien || set.bta_on != lb_bu_buf[at] || set.mel_vol != lb_bu_buf[at + 1u])) {
            set2.ltok[0] = lb_bu_buf[at];    /* (the mark kept: the next SAVE's settings agree with the set2 there) */
            set2.ltok[1] = lb_bu_buf[at + 1u];
            set.magic = 0u;
            st_alien = 1u;
        }
    }
    if (set.magic != SET_MAGIC || set.tempo_x10 < 400u || set.tempo_x10 > 3000u || set.swing < 50u ||
        set.swing > 75u) {
        settings_defaults();
        fresh = 1;                       /* (0.9.33: a new FM-1: its kick memories' rest, below) */
        if (n_bank)
            set.brk = (uint8_t)n_synth;  /* the bank's first break */
    }
    set.pitch = 0;                       /* (0.9.73, FLEXOR: "a chaque démarrage, remettre le pitch de tous les breaks a
                                          * zero": the breaks' PITCH (SOUNDS › BREAK K1, OCT- / OCT+) 0 at every start,
                                          * the one saved setting a start puts back, his rule's exception) */
    fact_new = 0u;
    trk_defaults();
    pats.mem.fx_ok = pats.mem.kfx_ok = pats.kfm_ok = 0u;   /* (an older save: no effect remembered) */
    {
        int sz = lbs_size(OBJ_PAT);   /* (LOAF BREAKER: a save from before the tracks: its patterns) */
        if ((sz != (int)sizeof pats && sz != (int)PATS_SIZE_OLD && sz != (int)PATS_SIZE_TRK &&
             sz != (int)PATS_SIZE_MEM && sz != (int)PATS_SIZE_KFM && sz != (int)PATS_SIZE_KN) ||
            lbs_load(OBJ_PAT, &pats, (uint32_t)sz) != sz)
            pats.magic = 0u;
    }
    if (pats.magic != PAT_MAGIC && pats.magic != PAT2_MAGIC && pats.magic != PAT1_MAGIC) {
        pat_defaults();
        fact_new = fresh && FACT_RUN;
#if defined(PLAT_HOST) && !defined(PLAT_WEB) && LAY_REC1
        if (fresh && !FACT_RUN)          /* (its scenarios: FLEXOR's REC + black keys, `recmode 0` for a new FM-1's) */
            rec_bk_put(1);
#endif
    }
    {                                    /* (0.9.95: the KICK LAB, set2 after it) */
        int n = lbs_load(OBJ_KLAB, lb_bu_buf, sizeof lb_bu_buf);
        set2_defaults();
        if (n >= (int)sizeof klab) {
            memcpy(&klab, lb_bu_buf, sizeof klab);
#if LB_AG
            set2.agm = 0u;               /* (a save that ends before it: ag_fix clears its bytes in kps all the same) */
#endif
            if (n >= (int)(sizeof klab + 4u) && !memcmp(lb_bu_buf + sizeof klab, &set2.magic, 4u))
                memcpy(&set2, lb_bu_buf + sizeof klab,
                       (uint32_t)n - sizeof klab < sizeof set2 ? (uint32_t)n - sizeof klab : sizeof set2);
            if (n < (int)(sizeof klab + offsetof(set2_t, space) + sizeof set2.space))
                set2.space[0] = 0u;      /* (a SAVE of 0.9.138 ends after the first of SPACE's four: the ECHO alone came back, no REVERB; never
                                          * sizeof set2: a field added after them would put out the SPACE of today's saves) */
#if LB_AG
            ag_fix();
#endif
            bc_fix();
            pl_norm();
            bc_to_poly();
            sw_get();
        }
        if (n < (int)sizeof klab || klab.magic != KLAB_MAGIC)
            klab_defaults();
        if (st_alien)
            set2.lgrp = 0x0Fu;           /* (every group's objects another firmware's until saved) */
        bmx_from_fx();
    }
    {                                    /* (0.9.45: a save before TOK and the TAIL GATE: none on any kick; 0.9.49: a
                                          * shorter one, before the SEL layer: none) */
        int sz = kx2_size();
        uint8_t oc[sizeof set2.oct];     /* (5 Dec 2026, FLEXOR: "quand j'éteins et je rallume la machine, les raccourcis
                                          * que j'ai enregistrés sur Select, Rec et Octave+ ... ne sont plus à jour":
                                          * selk_clear clears SEL / REC + OCT- / OCT+ too, set2's, read just before: kept) */
        memcpy(oc, set2.oct, sizeof oc);
        selk_clear();
        if (sz < (int)offsetof(kx2_t, selk) || sz > (int)sizeof kx2 ||   /* (kx2_load: the length read, or as it stands
                                          * now for the VST's saves of 128 breaks) */
            (sz = kx2_load((uint32_t)sz)) < (int)offsetof(kx2_t, selk) || kx2.magic != KX2_MAGIC) {
            kx2_defaults();
            selk_clear();
            sz = 0;
        }
        memcpy(set2.oct, oc, sizeof oc);
        if (sz < (int)(offsetof(kx2_t, wk) + sizeof kx2.wk))   /* (0.9.71: a save before each break's white keys:
                                          * every break as the keys were) */
            wk_fill();
        else if (sz < (int)(offsetof(kx2_t, wks) + sizeof kx2.wks)) {   /* (0.9.71's release: one split's keys, now
                                          * each split's) */
            uint32_t b;
            for (b = 0; b < WK_NB; b++)
                memcpy(kx2.wks[b], kx2.wk[WK_SPLIT], sizeof kx2.wks[b]);
        }
        if (sz < (int)(offsetof(kx2_t, px) + sizeof kx2.px) || kx2.px_tag != PX_TAG) {   /* (0.9.82: a save before
                                          * the PRE EQ and SUB SPLIT: off on every kick) */
            memset(kx2.px, 0, sizeof kx2.px);
            kx2.px_tag = PX_TAG;
        }
        if (kx2.ch_tag != CH_TAG) {      /* (0.9.75: a save before CHAOS: off) */
            kx2.ch_tag = CH_TAG;
            memset(kx2.chaos, 0, sizeof kx2.chaos);
            kx2.ch_sw = CH_SW;           /* (0.9.76: the CHS key's switch on) */
        }
        chaos_push();
        if (kx2.sp_tag != SP_TAG2) {     /* (a save before each break's split: KITS' bytes there, or 0.9.71's one split,
                                          * which goes to the break it was saved on) */
            uint32_t was = kx2.sp_tag == SP_TAG && kx2.split ?
                SP_ON | (kx2.split_b & 31u) | (uint32_t)(kx2.split_bars & 3u) << SP_BARS : 0u;
            memset(kx2.sp, 0, sizeof kx2.sp);
            kx2.split = kx2.split_b = kx2.split_bars = 0u;
            kx2.sp_tag = SP_TAG2;
            if (was)
                sp_put(set.brk, was);
        }
        wk_brk = (wkrow_t)wk_idx();
    }                 /* (LOAF BREAKER: a save before the KICK LAB: every kick as it sounded) */
    {                                    /* (LOAF BREAKER, 0.9.2: KICK 11..20; a save before them: as they begin; the
                                          * KICK LAB's line above may have cleared their LAB: theirs read after) */
        km2_lab_clear();
        int kn = lbs_load(OBJ_KMEM2, lb_bu_buf, sizeof lb_bu_buf);
#if !LB_CUT_MOTION
        mo_defaults();                   /* (0.9.85: the motions; a save before them: none) */
        if (kn == (int)(sizeof km2 + sizeof mo) && lb_bu_buf[sizeof km2] == MO_TAG)
            memcpy(&mo, lb_bu_buf + sizeof km2, sizeof mo);
        else if (kn == (int)(sizeof km2 + MO_OLD_SIZE) && lb_bu_buf[sizeof km2] == MO_TAG) {
            const uint8_t *o = lb_bu_buf + sizeof km2;   /* (0.9.85-0.9.98: four motions; M1-M4 kept, M5-M8 empty) */
            memcpy(&mo, o, 4u);
            memcpy(mo.fn, o + 4u, MO_N_OLD * MO_LANES);
            memcpy(mo.pat, o + 4u + MO_N_OLD * MO_LANES, sizeof mo.pat);
            memcpy(mo.v, o + 4u + MO_N_OLD * MO_LANES + sizeof mo.pat, MO_N_OLD * MO_LANES * MO_STEPS);
        }
#endif
        if (kn >= (int)sizeof km2)       /* (fewer: MOTION out: its bytes stay in the object, km2_save) */
            memcpy(&km2, lb_bu_buf, sizeof km2);
        if (kn < (int)sizeof km2 || km2.magic != KM2_MAGIC)
            km2_defaults();
        {
            int kn2 = kfxm_load();
            if (kn2 < (int)KFXM_OLD || kfxm.magic != KFXM_MAGIC)
                kfx_all();               /* (0.9.26: each kick's FX section; before, the one they shared) */
            if (kn2 < (int)KFXM_SPL)    /* (8 Dec 2026: an object from before BRK CHAIN: no chain) */
                memset(kfxm.bchn, 0, sizeof kfxm.bchn);
            if (kn2 < (int)KFXM_WV)      /* (before the split's DISPO: HALF, B as it was) */
                memset(kfxm.spg, 0, KFXM_WV - KFXM_SPL);
            if (kn2 < (int)KFXM_ME)      /* (9 Dec 2026: before WAVE: off) */
                memset(kfxm.kwv, 0, sizeof kfxm.kwv);
#if MS_SCENE
            if (kn2 < (int)offsetof(kfxm_t, sck))
                memset(kfxm.kme, 0, sizeof kfxm.kme);
            if (kn2 < (int)KFXM_END)
                memset(kfxm.sck, 0, sizeof kfxm.sck + sizeof kfxm.scb + sizeof kfxm.cth);
#else
            if (kn2 < (int)KFXM_END)     /* (19 Dec 2026: before MID EQ and GLUE: off) */
                memset(kfxm.kme, 0, sizeof kfxm.kme);
#endif
#if LB_MYK
            if (kn2 < (int)(KFXM_END + sizeof kfxm.myk))
                memset(kfxm.myk, 0, sizeof kfxm.myk);
#endif
#if LB_BK4 || LB_BIG
            if (kn2 < (int)offsetof(kfxm_t, o2k))
                memset(kfxm.bk4, 0, sizeof kfxm.bk4);
#endif
#if LB_FX2 || LB_BIG
            if (kn2 < (int)sizeof kfxm)
                memset(kfxm.o2k, 0, sizeof kfxm.o2k);
#endif
        }
        if (fresh) {
            kmem_extras();               /* (0.9.33: KICK 1-20 as they begin, TERROR's and SPINE's whole) */
            set2.news = NEWS_SAID;       /* (24 Dec 2026: nothing moved for a new owner: no WHAT'S NEW) */
        }
        dx_old = 0u;
        {
            int n = lbs_load(OBJ_DX, &dx, sizeof dx);
#if LB_KM2
            if (n < (int)sizeof dx)
                dx_drops_from(n < (int)offsetof(dx_t, rt) ? offsetof(dx_t, dp) : offsetof(dx_t, rt));
            if (n < (int)offsetof(dx_t, dp) || dx.magic != DX_MAGIC || dx.tag != K2_TAG) {
                memset(&dx.tag, 0, DX_TAIL);   /* (22 Dec 2026: a save without MOTEUR 2: every kick as it was) */
                dx.tag = K2_TAG;
            }
            memcpy(dx_kept, &dx.tag, DX_TAIL);
#if !LB_CUT_MOTION
            mo_new(dx.mofn == 1u ? 2u : 3u);   /* (the motions' lanes of the new functions, read above as empty) */
#endif
            k2_air = dx.airl & 4u ? (uint8_t)k2_air_key() : 0u;   /* (the AIR, CRACK keys latched as saved) */
            k2_crk = dx.airl & 8u ? (uint8_t)k2_crk_key() : 0u;
#endif
            if ((LB_KM2 ? n < (int)DX_OLD : n != (int)DX_OLD) || dx.magic != DX_MAGIC) {
                memset(&dx, 0, DX_OLD);  /* (0.9.30: the drums' bars 3 and 4; a save before them: none) */
                dx.magic = DX_MAGIC;
                dx_old = 1u;
                dx_lens();
            }
        }
    }
    int ssz = lbs_load(OBJ_STEP, &steps, sizeof steps), sok;
    sok = (ssz == (int)sizeof steps || ssz == (int)STEPS_SIZE_KPRE || ssz == (int)STEPS_SIZE_KXH || ssz == (int)STEPS_SIZE_TK || ssz == (int)STEPS_SIZE_KX ||
           ssz == (int)STEPS_SIZE_TB ||
           ssz == (int)STEPS_SIZE_OLD) && steps.magic == STEPS_MAGIC;
    if (!sok)
        steps_defaults();                /* (LOAF BREAKER: the drum steps' own settings) */
    else if (ssz == (int)STEPS_SIZE_OLD)
        memset(steps.tb, 0, sizeof steps.tb);   /* (a save before the tracks' breaks) */
    if (!sok || ssz < (int)STEPS_SIZE_KX)
        kx_all();                        /* (a save before the kicks' own knobs: every kick with the ones it had) */
    if (!sok || ssz < (int)STEPS_SIZE_TK)
        memset(steps.tk, 0, sizeof steps.tk);   /* (a save before the items' kicks: the one playing) */
    if (!sok || ssz < (int)STEPS_SIZE_KXH)
        memset(steps.kxh, 0, sizeof steps.kxh);   /* (a save before the knobs past 15: none) */
    if (!sok || ssz < (int)STEPS_SIZE_KPRE)
        memset(steps.kpre, 0, sizeof steps.kpre);   /* (a save before STYLE's presets: none stored) */
    if (!sok || ssz != (int)sizeof steps || steps.dtag != DM_TAG)
        drops_init();                    /* (0.9.58: a save before the drops: each of the eight as the drop set) */
    if (sok && pats.magic != PAT_MAGIC) {   /* an older save: its kick again over four bars, as it played */
        uint32_t i;
        for (i = 0; i < NPAT; i++) {
            pat_t *p = &pats.p[i];
            if (pats.magic == PAT1_MAGIC)    /* CHOPPAH: one bar */
                p->kick2 = p->lane[LANE_KICK];
            kick_bar_set(p, 2u, kick_bar(p, 0u));
            kick_bar_set(p, 3u, kick_bar(p, 1u));
        }
        pats.magic = PAT_MAGIC;
    }
    set.pgrp %= NGRP;                    /* LOAF BREAKER: the group saved with its own objects: those; none (a save from
                                          * before the 64): OBJ_PAT's, written to its own now (the sound not started) */
    if (grp_has(set.pgrp))
        grp_load(set.pgrp);
    else {
        grp_sum = grp_hash();
        grp_new = (uint8_t)(lbs_size(OBJ_PAT) > 0);
        if (grp_new)
            (void)grp_save();
    }
    ovl_order_fix();                     /* (0.9.55: an older save's ARP effects in their new places) */
    if (fact_new)                        /* (24 Dec 2026: after the last loader: those that follow OBJ_KMEM2's wiped half of it; and
                                          * after grp_sum: P1-16 then differ from what is saved, and are kept when they are left) */
        fact_all();
    un_load();                           /* (24 Dec 2026: every number read: the sixth break's, after the player's own) */
    brk_set_break(break_load(set.brk));  /* boot: the audio isn't running yet */
    split_push();                        /* (19 Dec 2026, FLEXOR: "les splits sont mal remis quand je sauvegarde et que
                                          * j'éteins"): the break's saved DISPO, GRID and B LEVEL to the engine too; it
                                          * played HALF until a split setting was touched */
    settings_apply();
    pat_apply();
    pg_load();                           /* (ui/page.h: each page's own, the saves read) */
#if CPU2_ON
    if (!set2.cpu1)                      /* (30 Nov 2026, FLEXOR: "ok pour les deux coeurs et le mode de secours"): the
                                          * second core, here only (before the audio); fm1.toml cpu2_fallback: a failed
                                          * start, a misread, a fault or a late job, one core until power-off */
        (void)plat_cpu2_set(1);
#endif
}

/* ------------------------------------------------------- MIDI clock, Bluetooth --- */
#define PKT_RT(b) (0x0Fu | (uint32_t)(b) << 8)   /* a real-time byte as a USB-MIDI packet (CIN 0xF) */
#define MIDI_SLICE0 48u                  /* C3: slice 1 */
static void midi_slice(int s, int on);   /* (with the UI: they play as the keys, and REC records them) */
static void midi_drum(uint32_t lane);
static void midi_ohat(void);
#define MS_PER_SAMPLE (1000.0f / (float)BRK_SR)
#define CLKQ 64u
/* (times in plat_ms: the 1 kHz tick sends at that grain anyway, a beat of ticks averages the tempo, and the host
 * simulator keeps plat_ms in its own time) */
static volatile uint32_t clkq_due[CLKQ]; /* clock out: when each tick is due (plat_ms); the render writes them */
static volatile uint32_t clkq_w, clkq_r; /* and the 1 kHz tick sends them */
#if LB_BIG
/* (3 Dec 2026, FLEXOR: "sur ableton mac le bpm ne se synchronise pas et ne s'actualise pas correctement avec la vst")
 * the VST's core: its host's tempo handed over as it is (lbcore lb_host_tempo; 0 none), playing or stopped, and each
 * clock tick's place in the core's own samples (lbcore's lb_midi_in pushes the frame it came in at, lb_audio counts
 * them): the ticks' wall-clock stamps, bunched by the host's blocks and meaningless in a bounce, no longer measure the
 * tempo nor time the loop */
float lb_hbpm;
float lb_stem[3][APP_BLOCK];             /* (3 Dec 2026, FLEXOR: "met tout") the VST's own outputs: KICK, DRUMS, BREAK, each as
                                          * it goes into the chain (the kick with its EQ and FX, the drums with their filter,
                                          * the break after HOME's filter), before the chain and the master, at the main's
                                          * scale; the main output untouched */
uint64_t lb_frames, lb_tk_ring[64];
uint32_t lb_tk_w, lb_tk_r;
static uint64_t sync_fr, tk_last_fr;
#endif
static volatile uint32_t sync_n16, sync_t24, sync_c;  /* clock in: the outside 16th begun, when (plat_ticks24's clock: the
                                          * line through the ticks, not one tick's jitter), and a count */
static uint32_t sync_seen;
#define EXT_FIT 96u                      /* GLOUPI BREAKS: the ticks the tempo is fitted over, four beats */
static struct {
    uint32_t ring[EXT_FIT], i;           /* the last ticks' stamps (plat_ticks24's); ticks in the ring's run */
    uint32_t last, n;                    /* the last tick; ticks since the start (FA) */
    float bpm, used;                     /* the tempo they give, smoothed; the one the engine has */
    uint8_t run, port;                   /* started (FA / FB, not yet FC); where they come from */
    uint8_t pend;                        /* (2 Dec 2026) PLAY pressed while a clock came without its Start: the start
                                          * at the next tick, as if one had come */
} ext;

/* GLOUPI BREAKS: the clock's tempo and the newest tick's time, from a straight line through the ring's ticks (least
 * squares). The ticks are read in the main loop, late now and then by a screen drawn meanwhile (several at once): one
 * tick's time against another's a beat before swung the tempo by 2 BPM; the line through four beats of them barely
 * moves. LOAF BREAKER: the ring holds where each tick landed (plat_midi_in_t24, fm1.toml midi_stamp: 24 MHz, within
 * 0.05 ms of its landing), the line through them steadier still. Returns 0 until there are two beats' worth; *at: the
 * newest tick as the line has it (ms, from t24, the newest's own stamp) */
/* (3 Dec 2026, issue #7, FLEXOR: "ok go pour le X2 et /2"): CLOCK IN FOLLOW X2 (an outside clock at 85, the FM-1 at
 * 170) and FOLLOW /2: the tempo the clock's times clk_mul(), and clk_tp() of its ticks a 16th (24 a beat: 6, X2 3, /2
 * 12): the loop held to its beats as ever, twice or half as many 16ths a beat */
static float clk_mul(void) { return set.clk_in == 2u ? 2.0f : set.clk_in == 3u ? 0.5f : 1.0f; }
static uint32_t clk_tp(void) { return set.clk_in == 2u ? 3u : set.clk_in == 3u ? 12u : 6u; }
static int ext_fit(uint32_t t24, float *bpm, float *at)
{
    uint32_t m = ext.i < EXT_FIT ? ext.i : EXT_FIT, k;
    float sx = 0.0f, sy = 0.0f, sxx = 0.0f, sxy = 0.0f, n, per;
    if (m < 48u)
        return 0;
    for (k = 0; k < m; k++) {            /* x: the tick, oldest 0; y: its time, ms before the newest */
        float x = (float)k, y = -(float)(t24 - ext.ring[(ext.i - m + k) % EXT_FIT]) * (1.0f / 24000.0f);
        sx += x;
        sy += y;
        sxx += x * x;
        sxy += x * y;
    }
    n = (float)m;
    per = (sxy - sx * sy / n) / (sxx - sx * sx / n);   /* ms a tick */
    if (per <= 0.0f)
        return 0;
    *bpm = 2500.0f / per;                /* 24 ticks a beat: 60000 / (24 per) */
    *at = sy / n + per * ((n - 1.0f) - sx / n);   /* (3 Dec 2026: kept in ms, unrounded) */
    return 1;
}

static uint32_t midi_dest(void)
{
    return set.midi_to == 1u ? TO_USB : set.midi_to == 2u ? TO_BLE : TO_USB | TO_BLE;
}

static int ext_active(void)              /* following an outside clock: on, and ticks in the last half second */
{
    return set.clk_in && ext.i && plat_ms() - ext.last < 500u;
}

/* PLAY: the transport, and with clock out on, MIDI start / stop after it. HOME + PLAY (restart): back to bar 1,
 * and while playing a start again */
static int ext_active(void);
static int track_ext_start(void);       /* (ui/track.c: a MIDI Start on SONG › TRACKS / PLAY plays the track) */
static void transport(int on, int restart)
{
    if (on)
        lu_all_stop();                   /* (18 Dec 2026: PLAY: KICK › MORE › LEVEL's MATCH ALL stopped, its kick back,
                                          * before the first hit) */
    if (on && !restart && !ext.run && ext_active()) {   /* (2 Dec 2026, issue #6: a clock coming without its Start
                                          * (the FM-1's own PLAY while the clock runs, an app that sends none): the
                                          * start at the next tick, the loop held to the ticks from it, as a Start) */
        ext.pend = 1u;
        if (set.clk_out)
            plat_midi_send(PKT_RT(0xFAu), midi_dest());
        return;
    }
    ext.pend = 0u;
    if (restart)
        brk_reset();
    else
        brk_play(on);
    if (set.clk_out && (on || !restart))
        plat_midi_send(PKT_RT(on ? 0xFAu : 0xFCu), midi_dest());
}

int app_ble_at_boot(void) { return !set.ble_off; }

/* main loop, every pass: MIDI in. With clock in on, ticks set the tempo (a beat's worth, smoothed) and every beat
 * the loop's phase (brk_sync, in the render); start, continue and stop drive the transport */
void app_loop(void)
{
    uint32_t pkt;
    int port;
#if LB_BIG
    if (set.clk_in && lb_hbpm * clk_mul() >= 40.0f && lb_hbpm * clk_mul() <= 300.0f) {   /* the host's tempo, as it
                                          * is (X2, /2: times clk_mul) */
        float hb = lb_hbpm * clk_mul(), d = hb - ext.used;
        if (d > 0.0005f || d < -0.0005f) {
            ext.bpm = ext.used = hb;
            brk_tempo(hb);
            brk_fx_tempo(hb);
            set.tempo_x10 = (uint16_t)(hb * 10.0f + 0.5f);
        }
    }
#endif
    while (plat_midi_in(&pkt, &port)) {
        uint32_t st = pkt >> 8 & 0xFFu, t = plat_ms(), t24 = plat_midi_in_t24();   /* (t24: where it landed) */
        if (ctl_on || (st == 0xBFu && (pkt >> 16 & 0x7Fu) == 127u)) {   /* (0.9.79: CONTROLLER's, and all of it while on) */
            if (port == PORT_USB)        /* (the VST's, over USB alone, where the FM-1 answers it: a CC 127 on
                                          * channel 16 from the TRS jack, a drum machine's or a knob's, stopped the
                                          * FM-1 and held it silent 3 s) */
                ctl_midi(pkt);
            continue;
        }
        if ((st & 0xE0u) == 0x80u) {     /* notes, any channel: 48..63 (C3..D#4) the slices, held as the white keys;
                                          * 36 the kick, 38 the snare, 42 / 44 / 46 the hat (a drum machine's) */
            static uint16_t mid_held;    /* (the slices a note holds: their note-off whatever NOTES IN says now) */
            uint32_t note = pkt >> 16 & 0x7Fu, on = (st & 0xF0u) == 0x90u && (pkt >> 24 & 0x7Fu), ni = notes_in();
#if !LB_BIG
            if (notes_ch() && (st & 15u) + 1u != notes_ch())
                on = 0u;                 /* (another channel: no note on; its note-offs still let a held slice go) */
#endif
            if (note >= MIDI_SLICE0 && note < MIDI_SLICE0 + 16u) {
                uint32_t b = 1u << (note - MIDI_SLICE0);
                if (on && ni == NI_ALL) {
                    mid_held = (uint16_t)(mid_held | b);
                    midi_slice((int)(note - MIDI_SLICE0), 1);
                } else if (!on && mid_held & b) {
                    mid_held = (uint16_t)(mid_held & ~b);
                    midi_slice((int)(note - MIDI_SLICE0), 0);
                }
            } else if (on && ni != NI_OFF && note == 46u)
                midi_ohat();             /* (0.9.97: 46 the hat open, OH) */
            else if (on && ni != NI_OFF && (note == 36u || note == 38u || note == 39u || note == 42u || note == 44u))
                midi_drum(note == 36u ? DR_KICK : note == 38u ? DR_SNARE : note == 39u ? DR_CLAP : DR_HAT);   /* (LOAF
                                          * BREAKER: 39 the clap) */
            continue;
        }
        if (!set.clk_in)
            continue;
        if (st == 0xF8u) {
            float bpm, at = 0.0f;
#if LB_BIG
            uint64_t tf = lb_tk_r != lb_tk_w ? lb_tk_ring[lb_tk_r++ % 64u] : lb_frames;   /* (the frame it came in at) */
            int hb = lb_hbpm * clk_mul() >= 40.0f && lb_hbpm * clk_mul() <= 300.0f;
            if (hb) {                    /* (the tempo is the host's, set above: no fit) */
                if (ext.i && tf - tk_last_fr > (uint64_t)(BRK_SR / 4)) {   /* (a gap of a quarter second, in samples) */
                    ext.i = 0u;
                    ext.run = 0u;
                }
                ext.i++;
                ext.last = t;
                ext.port = (uint8_t)port;
            } else
#endif
            {
            if (ext.i && (t24 - ext.ring[(ext.i - 1u) % EXT_FIT] > 250u * 24000u || t - ext.last > 2000u)) {
                                         /* the clock gone a while (stopped, unplugged): a fresh fit; and (2 Dec 2026)
                                          * its beats taken again from where the loop is, not its old count. (3 Dec
                                          * 2026, issue #6: the gap between the ticks' landings, not their reads: a
                                          * main loop held 250 ms (a page drawn, a break loaded) while the clock ran
                                          * started it all again, the loop then held to a 16th rounded) */
                ext.i = 0u;
                ext.run = 0u;
            }
            ext.ring[ext.i % EXT_FIT] = t24;
            ext.i++;
            ext.last = t;
            ext.port = (uint8_t)port;
            if (ext_fit(t24, &bpm, &at) && (bpm *= clk_mul()) >= 40.0f && bpm <= 300.0f) {   /* (X2, /2: the FM-1's
                                          * tempo, not the clock's) */
                float d = bpm - ext.bpm;     /* eased; a real change (over 2 BPM) followed at once */
                ext.bpm = ext.bpm > 0.0f ? ext.bpm + d * (d > 2.0f || d < -2.0f ? 0.5f : 0.05f) : bpm;
                d = ext.bpm - ext.used;
                if (d >= 0.05f || d <= -0.05f) {   /* the engine's tempo moved only past a twentieth of a BPM */
                    ext.used = ext.bpm;
                    brk_tempo(ext.bpm);
                    brk_fx_tempo(ext.bpm);
                    set.tempo_x10 = (uint16_t)(ext.bpm * 10.0f + 0.5f);   /* (shown; not a change to save) */
                }
            } else
                at = 0.0f;
            }
#if LB_BIG
            tk_last_fr = tf;
#endif
            if (!ext.run && ext.i >= 2u) {   /* (2 Dec 2026, issue #6: no Start came, a clock followed all the same:
                                          * without it the loop took the clock's tempo but never its beats, and drifted
                                          * off in a minute) */
                brk_status_t bs;
                brk_status(&bs);
                if (ext.pend) {          /* PLAY pressed meanwhile: it starts on this tick, its first beat */
                    lu_all_stop();       /* (18 Dec 2026: MATCH ALL begun meanwhile: stopped, as PLAY) */
                    ext.pend = 0u;
                    ext.n = 0u;
                    ext.run = 1u;
                    brk_play(0);
                    brk_play(1);
                    muted = 0u;
                } else if (bs.playing && bs.bar64 >= 0) {   /* already playing (FOLLOW turned on, the cable
                                          * plugged in): the ticks from where the loop is, nothing restarted */
                    uint32_t pn = brk_play_n();   /* (16 Dec 2026: the count's 32 bits, play_pos its low 16: after 65,536
                                          * 16ths the clock's count fell back by 65,536 and the loop jumped with it,
                                          * BRK SEQ's odd lanes off their step; as bs has it, a render since or not) */
                    pn -= (uint16_t)((uint16_t)pn - bs.play_pos);
                    ext.n = pn * clk_tp() + (uint32_t)(bs.phase16 * (float)clk_tp() + 0.5f);   /* (3 Dec 2026:
                                          * where in its 16th, not its middle) */
                    ext.run = 1u;
                }
            }
            if (ext.run) {               /* each 8th (3 Dec 2026, issue #6: each beat before; an 8th, not a 16th:
                                          * the swing moves the odd ones): where the outside clock is, for the render */
                if (ext.n % (2u * clk_tp()) == 0u) {   /* (an 8th of the FM-1's: 12 ticks, X2 6, /2 24) */
                    sync_n16 = ext.n / clk_tp();
                    sync_t24 = t24 + (uint32_t)(int32_t)(at * 24000.0f);   /* (the 8th's time as the line through
                                          * the ticks has it, from where it landed: not when it was read) */
#if LB_BIG
                    sync_fr = hb ? tf : 0u;   /* (the VST: the frame it came in at, exactly) */
#endif
                    sync_c++;
                }
                ext.n++;
            }
        } else if (st == 0xFAu || st == 0xFBu) {   /* start (continue starts again too: no song position yet) */
            lu_all_stop();               /* (18 Dec 2026: KICK › MORE › LEVEL's MATCH ALL stopped, as PLAY) */
            ext.n = 0u;
            ext.run = 1u;
            ext.pend = 0u;               /* (16 Dec 2026: a PLAY waiting for a tick is answered by the Start; left set,
                                          * the clock's next pause and its ticks started the loop again from bar 1) */
            if (!track_ext_start()) {    /* (10 Dec 2026, issue #9: on SONG › TRACKS / PLAY, the track) */
                brk_play(0);
                brk_play(1);
            }
            muted = 0u;
        } else if (st == 0xFCu) {
            ext.run = 0u;
            ext.pend = 0u;               /* (16 Dec 2026: a PLAY waiting for a tick: the Stop after it wins) */
            brk_play(0);
        }
    }
}

/* 1 kHz: the clock ticks the render marked, each sent at its moment */
void app_tick(void)
{
    uint32_t now = plat_ms();
    while (clkq_r != clkq_w && (int32_t)(now - clkq_due[clkq_r % CLKQ]) >= 0) {
        plat_midi_send(PKT_RT(0xF8u), midi_dest());
        clkq_r++;
    }
}

#if defined(PLAT_HOST) && !defined(PLAT_WEB)
static void host_out(const float *l, const float *r, uint32_t n, float g);   /* (what leaves, x g: a scenario's ear, ui/factory.c) */
#endif
/* a meter: this block's peak, or the last one falling (about 20 dB a second) */
static float meter(const float *x, uint32_t n, float last)
{
    float pk = 0.0f, p1 = 0.0f;          /* (two peaks, every other sample each, then the higher: the same peak, the
                                          * loop half as long; |x| by its sign bit cleared: -0 and NaN are never above
                                          * a peak, as before, 17 Dec 2026) */
    union { float f; uint32_t u; } a, b;
    uint32_t i;
    for (i = 0; i + 2u <= n; i += 2u) {
        a.f = x[i];
        b.f = x[i + 1u];
        a.u &= 0x7fffffffu;
        b.u &= 0x7fffffffu;
        if (a.f > pk)
            pk = a.f;
        if (b.f > p1)
            p1 = b.f;
    }
    if (i < n) {
        a.f = x[i];
        a.u &= 0x7fffffffu;
        if (a.f > pk)
            pk = a.f;
    }
    if (p1 > pk)
        pk = p1;
    last *= 0.987f;
    return pk > last ? pk : last;
}

#if defined(PLAT_HOST) && defined(LB_SOAK_CHECK)
/* (the host simulator built with -DLB_SOAK_CHECK only: tools/soak_wide.py's endurance runs) every stage of the render
 * checked a block at a time: a sample not finite, or past SOAK_BIG, counted (a failure of the run) and told */
#include <stdio.h>
#include <string.h>
enum { SK_BRK, SK_KICK, SK_KFX, SK_PERC, SK_CHAIN, SK_OVL, SK_OUT, SK_N_ };
static const char *const SK_NAME_[SK_N_] = {"break", "kick", "kick_fx", "drums", "chain", "overlays", "out"};
static float soak_max[SK_N_];
static uint32_t soak_nf[SK_N_], soak_big[SK_N_];
#define SOAK_BIG 1000.0f
static void soak_chk(uint32_t w, const float *x, uint32_t n)
{
    uint32_t i;
    for (i = 0; i < n; i++) {
        float v = x[i], a = v < 0.0f ? -v : v;
        if (!(v - v == 0.0f)) {             /* (NaN or inf) */
            uint32_t b;
            memcpy(&b, &v, 4);
            if (soak_nf[w]++ < 8u)
                fprintf(stderr, "SOAKCHK %s: sample %u of %u not finite (%08x) at %u ms\n", SK_NAME_[w], (unsigned)i,
                        (unsigned)n, (unsigned)b, (unsigned)plat_ms());
            return;
        }
        if (a > soak_max[w])
            soak_max[w] = a;
        if (a > SOAK_BIG) {
            if (soak_big[w]++ < 8u)
                fprintf(stderr, "SOAKCHK %s: sample %u of %u is %d at %u ms\n", SK_NAME_[w], (unsigned)i, (unsigned)n,
                        (int)(v > 1e9f ? 1e9f : v < -1e9f ? -1e9f : v), (unsigned)plat_ms());
            return;
        }
    }
}
static int soak_report(void)
{
    uint32_t w;
    int bad = 0;
    for (w = 0; w < SK_N_; w++) {
        fprintf(stderr, "SOAKSTAT %-8s max %d.%03d nonfinite %u big %u\n", SK_NAME_[w], (int)soak_max[w],
                (int)((soak_max[w] - (float)(int)soak_max[w]) * 1000.0f), (unsigned)soak_nf[w], (unsigned)soak_big[w]);
        bad += (int)(soak_nf[w] + soak_big[w]);
    }
    return bad;
}
#define SOAK_CHK(w, x, n) soak_chk(w, x, n)
#else
#define SOAK_CHK(w, x, n) ((void)0)
#endif
static volatile uint32_t xb_hits;        /* (5 Dec 2026: the kicks CROSS lowered: the probe xbhits) */
static volatile uint32_t xb_skips;       /* (the first kick after KIL, left whole: the probe xbskip) */
#if LB_KM2
static volatile uint32_t ck_hits;        /* (22 Dec 2026: the kicks that took the break's snare: the probe crhits) */
static uint8_t ck_was;                   /* (one still rings) */
#endif
#if !MFX_NOSPARE
static float duck_pt[APP_BLOCK];
#endif
                                        /* (5 Dec 2026: the break's share the DUCK spares, brk_duck_part; 0 when off) */
static float lw1, lw2;                  /* (20 Dec 2026: D SPARE's LOW: the split's low-pass, its state) */
static uint8_t lw_on, dsp_blk;          /* (its state live; D SPARE as this block read it) */
/* (27 Dec 2026, for room) the block's hits as they are found, 8 at most of each: the kicks (at, their note, key: a white key's, a bit each, KIL
 * leaves them), the drums (at, who) */
typedef struct { uint16_t at[8]; float pm[8]; uint32_t n, key; } khits_t;
typedef struct { uint16_t at[8]; uint8_t who[8]; uint32_t n; } phits_t;
#if LB_KD
static __attribute__((noinline)) void ph_put(phits_t *h, uint32_t at, uint32_t who);
#include "dsp/drum_keys.h"
#endif
#if LB_CPU2K && !LB_CUT_DRUMS
/* (23 Dec 2026, MOTEUR 2 in the public firmware) the second core's whole job there, while this one makes the kick: the
 * drums, then what follows them on the break: the DUCK (the break, its throws, the drums), a GAP's share of the break,
 * the FX chain's first pass (the drums around the chain; through it, the chain waits for the kick: all of it after, on
 * the first core). Each in the order app_render had them, on the same buffers: the same samples bit for bit. Handed
 * back, or done here, whole, when the second core is off, gave up or dropped it */
static struct {
    const uint16_t *ka, *gev_at;
    const uint8_t *gev_v;
    uint32_t nk, ngev;
    uint8_t gap, gap_was, split;
#if LB_FX2
    uint32_t hush;                       /* (SWAP: the kicks not heard, a bit each: fx2_hits.h kx_duck; how much they push) */
    float lo;
#endif
} pu;
#if LB_FX2
#define DK_T(j) (pu.hush >> (j) & 1u ? pu.lo : 1.0f)
#endif
static void duck_run(float *mono, float *echo, float *verb, float *perc, uint32_t m, const uint16_t *ka, uint32_t nk)
{
    uint32_t i;
#include "render_duck.inc"
}
static void pub_job(uint32_t a)
{
    perc_job(a);
    duck_run(cj.in, cj.echo, cj.verb, pj.out, pj.n, pu.ka, pu.nk);
#if LB_KD
    if (pu.split)                        /* (THRU the chain: in it with the break) */
        kd_dub(cj.echo, pj.out, pj.n);
#endif
    if (pu.gap)
        gap_run(pj.n, pu.gap_was, pu.ngev, pu.gev_at, pu.gev_v, cj.in, cj.echo, cj.verb, 0);
    if (pu.split)
        chain_job(a);
}
#endif
#if LB_FX2                               /* (26 Dec 2026, dsp/keep.c: the live effects on the echo's line) */
static uint16_t kp_at[8];                /* where the pattern's 16ths begin in this block, and their places */
static uint8_t kp_ix[8];
static volatile uint32_t o2_nodr;        /* (28 Dec 2026: of DOUBLE and SWAP, a bit each: the BREAK alone, not the drums: ui/ovl.c ovl_push) */
static uint32_t kp_ne, kp_t, kp_off;     /* how many; what they take: 0 the whole mix, 1 the kick, 2 the break, 3 the break and the drums; 2: the transport is stopped */
static __attribute__((noinline)) void kp_run(float *l, float *r, uint32_t m)
{
    keep_run(l, r, m, kp_at, kp_ix, kp_ne, (float)BRK_SR * 60.0f / brk_get_tempo(), brk_fx_line_busy() | kp_off);
}
/* the break as it leaves its fader and KILL BREAK: the DUCK, the filter and the chain come after; its throws and what the DUCK spares of it quiet
 * meanwhile, the hits they come from aren't heard */
static __attribute__((noinline)) void kp_break(float *mono, float *echo, float *verb, uint32_t m)
{
    float g = 1.0f - keep_share(), d;
    uint32_t i;
    kp_run(mono, mono, m);
    d = 1.0f - keep_share();
    if (g >= 1.0f && d >= 1.0f)
        return;
    d = (d - g) / (float)m;
    for (i = 0; i < m; i++, g += d) {
#if !MFX_NOSPARE
        duck_pt[i] *= g;
#endif
        echo[i] *= g;
        verb[i] *= g;
    }
}
#endif
#if LB_FX2
static volatile uint32_t ov_stay;        /* (bit OV_*: latched: it does not end by itself on the 1) */
#include "dsp/fx2_hits.h"
#endif
static __attribute__((noinline)) void kh_put(khits_t *h, uint32_t at, float pm, uint32_t key)
{
    uint32_t n = h->n;
    if (n >= 8u)
        return;
    h->at[n] = (uint16_t)at;
    h->pm[n] = pm;
    h->key |= key << n;
    h->n = n + 1u;
}
static __attribute__((noinline)) int kh_key(khits_t *h, uint32_t at)   /* (the last one there already: the key's too) */
{
    if (!h->n || h->at[h->n - 1u] != at)
        return 0;
    h->key |= 1u << (h->n - 1u);
    return 1;
}
static __attribute__((noinline)) void ph_put(phits_t *h, uint32_t at, uint32_t who)
{
    uint32_t n = h->n;
    if (n >= 8u)
        return;
    h->at[n] = (uint16_t)at;
    h->who[n] = (uint8_t)who;
    h->n = n + 1u;
}
static __attribute__((noinline)) void drop_rewind(void)   /* (the drop is next: its pattern's break's steps in, from the first) */
{
    uint32_t q;
    brk_rewind();
    if (drop_to < NPAT)
        for (q = 0; q < PAT_STEPS; q++)
            pat_step_of(drop_to, q);
}
/* (31 Dec 2026: a kick to play alone, DROP's ENTRY: in the first bar of the pattern playing, or of the drop's to come, or a white key's rhythm; none: the
 * drop plays whole, no silence) */
static uint32_t in_kick(uint32_t next)   /* (KIL, KEYS ONLY, its level at 0: none either) */
{
    return set.kick.volume > 0.0f && (kick_rhy || (kick_rmode != 1u && !(kick_hold && kil_what() != KIL_DRUMS) && (next && drum_next_ok ? drum_next : drum_now)[DR_KICK][0]));
}
static uint32_t in_rest(void)            /* (ENTRY's BRK: a break or drums to be heard without the kick) */
{
    return (set.brk_level && !kbrk_hold) || (set.perc.volume > 0.0f && !(kick_hold && kil_what() != KIL_KICKS) &&
                                             (drum_now[DR_SNARE][0] | drum_now[DR_HAT][0] | drum_now[DR_CLAP][0]));
}
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    if (!MFX_NOSPK && app_spk_cut) {
        uint32_t mp = plat_master();
        master_q12 = mp * mp >> 12;
    }
    /* (LOAF BREAKER: the block's buffers in the pool, 10 KB of RAM freed: the pool is RAM as fast) */
    static float mono[APP_BLOCK] PLAT_POOL, l[APP_BLOCK] PLAT_POOL, r[APP_BLOCK] PLAT_POOL, echo[APP_BLOCK] PLAT_POOL,
                 verb[APP_BLOCK] PLAT_POOL;
    static float kick[APP_BLOCK] PLAT_POOL, perc[APP_BLOCK] PLAT_POOL;
    static float kl[APP_BLOCK] PLAT_POOL, kr[APP_BLOCK] PLAT_POOL;   /* LOAF BREAKER: the kick through the overlays
                                          * alone (THRU KICK) */
    static float spd[APP_BLOCK] PLAT_POOL, tape0 = 1.0f;   /* LOAF BREAKER: the VINYL BREAK's speed on the drums */
    static float x2_pm = 1.0f;           /* (0.9.48: X2's kicks, the last kick's note) */
    static uint8_t b_on, b_drop, b_rew;  /* LOAF BREAKER: building; the drop asked; the drop armed for the next
                                          * step (the engine rewound to the pattern's first: brk_rewind) */
    static uint32_t b_steps;             /* steps built */
    static int32_t half_due = -1;        /* the roll's 32nd between two steps: samples from this block's start */
    static float crash;                  /* the drop's crash, its level */
    static uint8_t gap_now;              /* LOAF BREAKER: the GAP before the drop: silent now */
    int vin = !(MFX_PADOFF >> 6 & 1) && (set.vinyl & 3u) != TK_BRK, vik = (set.vinyl & 3u) != TK_BD;    /* (THRU ALL or KICK+DRUMS: the drums
                                          * slow too; BRK+DRUMS, 28 Dec 2026: not the kick) */
    uint32_t mb = MFX_NOTHRU ? 0u : arp_mask(TK_BD), mk = MFX_NOTHRU ? 0u : arp_mask(TK_KICK), mbo = MFX_NOTHRU ? 0u : arp_mask(TK_BRK);   /* (0.9.50, FLEXOR: each ARP effect its own THRU: the
                                          * break's, the kick's, the rest on the whole mix) */
#if MFX_NOTHRU
    const int kick_dry = 0;
    (void)mb, (void)mk;
#else
    int kick_dry = (mb | mk | mbo) != 0u;
#endif
    int dr_dry = 0;                      /* (28 Dec 2026: the snare, the hat and the clap apart too, for what takes the break alone: they join after it) */
#if LB_FX2
    kp_t = keep_block();
    kick_dry |= ovl_live(OV_SWAP, LV_ANY) || sw_g[0] != 1.0f || sw_g[1] != 1.0f || kp_t == 3u;
    if (ovl_live(OV_SWAP, LV_BREAK))
        sw_alone = (uint8_t)(o2_nodr >> OV_SWAP & 1u);
    else if (sw_g[0] == 1.0f)
        sw_alone = 0u;
    dr_dry = sw_alone;
    brk_fx_line_lend(keep_on(), !kp_off);
#endif
         /* the kick apart from the chain (as the ARP's THRU BREAK or KICK was) */
    dr_dry |= mbo != 0u;
    if (set.drums_chain)                 /* (the drums through the FX chain with the break: one with it from there on) */
        mb |= mbo, mbo = 0u, dr_dry = 0;
    float gain = muted ? 0.0f : (float)master_q12 * (1.0f / 4096.0f) * 8300000.0f *
                 brk_exp2f_c(-(float)max_out_db() * 0.16610f);   /* (LOAF BREAKER: MAX OUT's headroom) */
    brk_status_t st;
    uint32_t t0 = plat_ms(), done = 0u, total = n;
    const float s16 = (float)BRK_SR * 15.0f / brk_get_tempo();   /* (a 16th, in samples) */
    if (ctl_on) {                        /* (0.9.79: CONTROLLER: the VST sounds, the FM-1 computes nothing) */
        for (done = 0u; done < 2u * n; done++)
            lr[done] = 0;
        meter_l = meter_r = 0.0f;
        return;
    }
    if (sync_c != sync_seen) {           /* the outside clock's 8th, and how long ago it came */
        int32_t d = (int32_t)(plat_ticks24() - sync_t24);   /* (3 Dec 2026, issue #6: signed, in the stamps' own
                                          * clock: plat_ms's whole ms, unsigned, made an 8th the line put a ms ahead of
                                          * now some 4 billion ms old, and that correction was dropped: USB's ticks,
                                          * less even than the jack's, lost many, and the loop drifted off) */
        float age = (float)d * ((float)BRK_SR / 24000000.0f);
#if LB_BIG
        if (sync_fr)                     /* (the VST: in the core's own samples, exactly) */
            age = (float)(int32_t)(int64_t)(lb_frames - sync_fr);
#endif
        sync_seen = sync_c;
        if (age > -(float)BRK_SR * 0.05f && age < (float)BRK_SR * 0.25f)
            brk_sync(sync_n16, age);
    }
    while (n) {
        uint32_t m = n < APP_BLOCK ? n : APP_BLOCK, i, ngev = 0u, lim_at = ~0u;
#if LB_BIG
        const uint32_t lb_at = total - n;   /* (this piece's place in the block, for the VST's outputs) */
        for (i = 0; i < m && lb_at + i < APP_BLOCK; i++)
            lb_stem[0][lb_at + i] = lb_stem[1][lb_at + i] = lb_stem[2][lb_at + i] = 0.0f;
#endif
        uint32_t ahit = 0u;              /* (a kick begins in this block, the sequencer's or by hand) */
#if LB_AG
        int ev = 0;                      /* (AUTO GAIN heard: the limiter then after the chain, as for the ARP's THRU, the
                                          * kick told apart there: brk_fx_even_out) */
        float agr = set.drums_chain ? 1.0f : ag_rest;   /* (the rest's gain; the drums THRU the chain: no telling the
                                          * kick there, no gain at all) */
#endif
        uint16_t gev_at[4];              /* (the GAP: where it begins or ends in this block) */
        uint8_t gev_v[4], gap_was = gap_now;
#if LB_CPU2K
        int cj_split = 0, gap_cut = 0;   /* (the CUSTOMs: the chain in two passes, its first on the second core; the
                                          * GAP's two parts) */
#endif
        brk_sends(echo, verb);           /* the slices' throws into the delay and the reverb */
#if !MFX_NOBMX
        {                                /* (5 Dec 2026, FLEXOR: "on kick ... seuls les snares qui se joueront sur des kicks
                                          * qui sont placés dans les steps du séquenceur seront plus forts"): BREAK MIX's
                                          * ON KICK, the pattern's kick steps (X2, X4 as they add; KIL holding: none) */
            uint32_t km[2] = {0u, 0u}, b4, kx = (uint32_t)kick_x2;
            if (bmx_act() == 4u && !(kick_hold && kil_what() != KIL_DRUMS))
                for (b4 = 0; b4 < 4u; b4++) {
                    uint32_t w = drum_now[DR_KICK][b4];
                    if (w && kx & 2u)
                        w = 0xFFFFu;
                    else if (w && kx & 1u)
                        w |= 0x5555u;
                    km[b4 >> 1] |= w << (b4 & 1u ? 16u : 0u);
                }
            brk_role_onkick(bmx_act() == 4u ? 1u : bmx_act() == 5u ? 2u : 0u, km[0], km[1]);
        }
#endif
#if MFX_NOLOW && MFX_NOSPARE
        dsp_blk = 0u;
#else
        dsp_blk = (uint8_t)dspare();
#endif     /* (20 Dec 2026: read once a block, the DUCK below follows the same) */
#if !MFX_NOSPARE
        brk_duck_part(set.duck && set.duck_what != 2u && dsp_blk < DSP_LOW ? duck_pt : 0,
                      dsp_blk < DSP_LOW ? dsp_blk : 0u);   /* (5 Dec 2026: what the DUCK spares, D SPARE; its LOW
                                          * modes split the break below instead) */
#endif
#if LB_KD
        const uint32_t kdo = kd_opt();
        brk_gate_to(kdo ? kr : 0);       /* (kr: nobody's before the overlays) */
#endif
        const int in_mute = b_rew && nx16 ? b_in && !(b_in & 128u) && in_kick(1u) : in_left && !in_brk && !(in_left == 1u && nx16);
        brk_pads_also(DP_FX || (b_on && b_left == b_fxn && nx16) ? b_fxp : 0u, (float)b_fxl, b_rew || b_left == b_gap);
        brk_render(mono, m);
#if LB_FX2
        kp_ne = brk_step_events(kp_at, kp_ix, 8u);
#endif
#if LB_NOBRK                             /* (LOAF KICKER: the break's engine kept as the clock, never heard) */
        memset(mono, 0, sizeof(float) * m);
#endif
        SOAK_CHK(SK_BRK, mono, m);
        brk_status(&st);
        nx16 = st.playing && (1.0f - st.phase16) * s16 * (float)(100u - set.swing) < 70.0f * (float)m;   /* (1.4 blocks of a pair's second 16th,
                                          * SWING's short one: what comes at a beat or a bar follows it) */
#if LB_FX2
        kp_off = st.playing ? 0u : 2u;
#endif
        {                                /* (16 Dec 2026) a restart playing (HOME + PLAY, a MIDI Start, a track from its
                                          * start): the steps since PLAY count again from the pattern's first, so a
                                          * chain's drop step moves with them. The pattern playing starts again whole (a
                                          * BRK CHAIN's place: the bar playing), the chain's places after it as they were:
                                          * the drop still on its place, in its time (it came a half chain late, on the old
                                          * count) */
            static uint16_t lp_play = 0xFFFFu, lp_pat = 0xFFFFu;
            static uint8_t lp_rs;
            if (st.bar64 >= 0) {         /* (a place: 0xFFFF is one too, the 65,536th 16th's) */
                if (!MS_NOCHAIN && !MS_NOLAND && ch_dm && st.resets != lp_rs) {   /* (a restart: the engine's count of them; not the count gone
                                          * back alone, which the outside clock's far-off fix does too, a few 16ths back
                                          * where the loop is: taken for a restart, that chain drop never came, its
                                          * build rolling on. A drop asked only playing, gone at a stop: lp_* this
                                          * play's) */
                    uint32_t bh = set.bkeys.bk[BK_BHALF], bar = bh & 1u ? (bh & 2u ? 16u : 32u) : (bh & 3u) == 2u ? 8u : 16u;
                    ch_dt = (uint16_t)(ch_dt - (uint32_t)lp_play +
                                       (ch_drow >= 8 ? (uint32_t)lp_pat % bar : (uint32_t)lp_pat));
                }
                lp_play = st.play_pos;
                lp_pat = st.pat_pos;
                lp_rs = st.resets;
            }
        }
        {                                /* the MIXER's BREAK fader (eased: no zipper), on the break and its throws */
            static float lvl = 1.0f;
            float want = (float)set.brk_level * 0.01f;
            uint32_t mf = lvl != 1.0f || want != 1.0f ? m : 0u;   /* (at 1 and staying there: x 1, the block skipped;
                                          * asked once a block, not a sample: its glide, once moved, stalls a few ulps
                                          * under 1, and the loop then runs as it always did, at no extra cost) */
            for (i = 0; i < mf; i++) {
                lvl += (want - lvl) * 0.002f;
                mono[i] *= lvl;
#if !MFX_NOSPARE
                duck_pt[i] *= lvl;
#endif
                echo[i] *= lvl;
                verb[i] *= lvl;
            }
        }
#if !MFX_NOKBR
        {                                /* LOAF BREAKER (0.9.58, FLEXOR): KILL BREAK: the break (and its throws) out,
                                          * faded, cut, or cut at the bar's end with its last 8th into the reverb */
            float kg = kbrk_g;
            static int32_t kcut = -1;    /* (BAR END: where in this block the bar ends, -1 not in it) */
            static uint8_t kdone;        /* (BAR END: cut) */
            static uint32_t ktail;       /* (blocks the reverb's tail still rings, the plate alone) */
            static uint8_t kend;         /* (END FADE: the break's loop has ended, the fade begun) */
            static int32_t kstep = -1;   /* (END FADE: the step the block before ended on) */
            float sp16 = s16, fstep = 1.0f / ((float)(kbrk_t16 ? kbrk_t16 : 1u) * sp16);
            const uint32_t khold = in_mute ? 1u : kbrk_hold;   /* (DROP's ENTRY: the kick alone) */
            uint32_t mode = MFX_KBR1 || in_mute ? KB_CUT : kbrk_mode;
            int send = khold && mode == KB_BAR && !kdone && st.playing && st.bar16 >= 14;
            uint32_t mk = khold || kg != 1.0f ? m : 0u;   /* (not held and at 1: x 1, the block skipped; asked once
                                          * a block: after a KILL BREAK kg stalls a few ulps under 1, the loop as before) */
            if (!khold)
                kdone = kend = 0u;
            if (khold && mode == KB_BAR && !st.playing)
                kdone = 1u;
            if (khold && mode == KB_ENDF && (!st.playing || (kstep >= 0 && st.step >= 0 &&
                                                                 st.step % 32 < kstep % 32)))
                kend = 1u;               /* (END FADE: the break round to its start, or stopped: the fade from here) */
            kstep = st.playing ? st.step : -1;
            if (send)
                ktail = (uint32_t)(8.0f * (float)BRK_SR / (float)APP_BLOCK);   /* (8 s) */
            for (i = 0; i < mk; i++) {
                if (send) {              /* (its last 8th thrown into the reverb before the cut, and the echo, 0.9.60) */
                    verb[i] += mono[i] * (float)kbrk_rev * 0.015f;
                    if (kbrk_echo)
                        echo[i] += mono[i] * 0.9f;
                }
                if (kcut >= 0 && (int32_t)i == kcut && khold && mode == KB_BAR)
                    kdone = 1u;
                if (!khold)
                    kg += (1.0f - kg) * 0.01f;   /* (back: in ~2 ms) */
                else if (mode == KB_FADE || (mode == KB_ENDF && kend))
                    kg = kg > fstep ? kg - fstep : 0.0f;
                else if (mode == KB_CUT || kdone)
                    kg *= 0.97f;         /* (out in ~1.5 ms: no click) */
                mono[i] *= kg;
#if !MFX_NOSPARE
                duck_pt[i] *= kg;
#endif
                if (!send) {
                    echo[i] *= kg;
                    verb[i] *= kg;
                }
            }
            kbrk_g = kg;
            kcut = -1;                   /* (the next block: where its bar ends, if it does) */
            if (khold && mode == KB_BAR && !kdone && st.playing && st.bar16 == 15) {
                float rem = (1.0f - st.phase16) * sp16;   /* (the tempo's 16th, as bar16's) */
                if (rem < (float)APP_BLOCK)
                    kcut = (int32_t)rem;
            }
#if !MFX_KBR1
            brk_fx_tail(ktail > 0u);
            brk_fx_kill_echo(ktail && kbrk_echo ? kbrk_echo : 0u);
#endif
            if (ktail)
                ktail--;
            meter_brk = meter(mono, m, meter_brk);
        }
#else
        meter_brk = meter(mono, m, meter_brk);
#endif
#if LB_FX2
        if (kp_t == 2u)
            kp_break(mono, echo, verb, m);
#endif
        if (set.clk_out) {               /* clock out: each tick due as its sample plays (a block from now) */
            uint16_t off[16];
            uint32_t k, nt = brk_clock_ticks(off, 16u);
            for (k = 0; k < nt && clkq_w - clkq_r < CLKQ; k++) {
                clkq_due[clkq_w % CLKQ] = t0 + (uint32_t)((float)(done + off[k] + total) * MS_PER_SAMPLE + 0.5f);
                clkq_w++;
            }
        }
        done += m;
        {                                /* the drums: on the steps of the bar their lanes have, at their samples */
            uint16_t off[8];
            khits_t kh;
            phits_t ph;
            uint16_t *const ka = kh.at, *const pa = ph.at;
            float *const kpm = kh.pm;    /* (crossbreed: each kick's note, a factor) */
            uint8_t idx[8], *const who = ph.who;
            uint32_t k, ne = brk_step_events(off, idx, 8u), nk, np;
            kh.n = kh.key = ph.n = 0u;
            uint32_t kxm = kick_x2;
            const uint32_t krq = kroll;
#if !MFX_NOTHRU && !MFX_NOFTHRU
            if (bk_fthru() && (st.pads >> PAD_FILTER & 1u || brk_fx_flt_away()))
                kick_dry = 1;            /* (the FILTER key's THRU: the kick apart from the drums; it always was, but with every ARP effect on ALL) */
#endif
            const uint32_t krm0 = kick_rhy, kmo = kick_rmode;   /* (18 Dec 2026, issue #10: a white key's rhythm; HOME ›
                                          * KICKS's K2: replacing the pattern's kicks, alone, or added) */
            static uint8_t k16_seen;     /* (HOME › KICKS's key 16: its presses played) */
            const uint32_t k16q = k16_q, k16r = k16_rep;
                                         /* (kh.key: 18 Dec 2026, FLEXOR: "même si le kick est tué ... cette page bypass ce
                                          * truc-là": the kicks the white keys play (KICK KEYS' rhythms, key 16), a bit
                                          * each in ka's order: KIL leaves them) */
            {                            /* LOAF BREAKER: three clicks: a build from the next bar (none: the drop
                                          * at this bar's end), or (building) the drop at the bar */
                static uint8_t seen;
                if (build_n != seen) {
                    seen = build_n;
                    if (b_on)
                        b_drop = 1u;
                    else if (st.playing)
                        build_wait = 1u;
                }
            }
            if (!st.playing)
                b_on = b_drop = b_rew = build_wait = gap_now = ch_dm = 0u;   /* (stopped: no build) */
            if (!st.playing)
                in_left = b_fkd = 0u;
            if (b_on && half_due >= 0 && half_due < (int32_t)m)     /* (the 32nd between two steps) */
                ph_put(&ph, (uint32_t)half_due, 1u << PV_SNARE);
            if (half_due >= 0 && (half_due -= (int32_t)m) < 0)
                half_due = -1;
            kr_ask(&krl, krq ? krq : (kxm & 4u || kick_rtri) ? KR_TRI : 0u, st.playing);   /* (the rolls: their comment, above) */
            kr_ask(&krd, droll, st.playing);
#if LB_KD
            kd_begin(&ph, kdo && !b_on ? st.pads & ~(uint32_t)MFX_PADOFF : 0u, st.playing, s16);
#endif
            uint32_t lp = loop_len16();
            for (k = 0; k < ne; k++) {
                uint32_t s = idx[k] & 15u;   /* the step's place in the bar (idx: in four bars, the kick's) */
                kr_step(&krl, s, off[k]);
                kr_step(&krd, s, off[k]);
                uint32_t lpos = idx[k] % lp, lend = lpos == lp - 1u;   /* (the break loop's place, its last 16th) */
                uint16_t ab = brk_step_abs(k);   /* (its place since PLAY: a chain's drop) */
                if (!MS_NOCHAIN && !MS_NOLAND && ch_dm)               /* (a chain: the drop on its step, the loop's end no matter) */
                    lend = (uint16_t)(ab + 1u) == ch_dt;
                if (!idx[k])
                    pat_cycle = brk_play_n() ? pat_cycle + 1u : 0u;   /* (28 Dec 2026: PLAY, HOME + PLAY: the first of the two, 1:2 is heard) */
                if (build_wait && s == 0u && build_bars && (!MS_NOCHAIN && !MS_NOLAND && ch_dm ? (uint16_t)(ab + 16u * build_bars) == ch_dt
                                                                  : (lpos + 16u * build_bars) % lp == 0u)) {   /* the build
                                          * asked for: from the bar that makes it end with the loop */
                    build_wait = 0u;
                    b_on = 1u;
                    b_drop = b_rew = 0u;
                    b_steps = 0u;
                    build_len = 16u * build_bars;
                    half_due = -1;
                    in_left = b_fkd = 0u;
                }
                if (in_left) in_left--;
                if (b_on) {              /* LOAF BREAKER: the build's roll in the drums' place */
                    if (b_rew && s == 0u) {   /* the drop: the new pattern's first step (rewound at the bar's
                                          * last), everything back, its drums at once */
                        uint32_t dd, bb;
                        if (!MS_NOGAP && gap_now && ngev < 4u) {
                            gev_at[ngev] = off[k];
                            gev_v[ngev++] = 0u;
                            gap_now = 0u;
                        }
                        b_on = b_drop = b_rew = ch_dm = 0u;
                        half_due = -1;
                        if (drum_next_ok)
                            for (dd = 0; dd < NDRUMS; dd++)
                                for (bb = 0; bb < 4u; bb++)
                                    drum_now[dd][bb] = drum_next[dd][bb];
                        drum_next_ok = 0u;
                        drop_n++;
                        crash = MS_NOCRASH ? 0.0f : drop_gain;
                        b_fkd = 0u; in_left = (b_in & 128u ? in_rest() : in_kick(0u)) ? b_in & 127u : 0u; in_brk = b_in >> 7; if (b_fxp >> PAD_TAPESTOP & 1u) tape0 = st.tape;
                        if (in_left > 16u && !in_brk && !kick_rhy && !drum_now[DR_KICK][1])
                            in_left = 16u;   /* (no kick in its second bar: one bar alone) */
                        if (b_riser > 2.0f)
                            lim_at = off[k];
                    } else if (build_len) {
                        uint32_t q4 = b_steps * 4u / build_len, div = q4 < 1u ? 4u : q4 < 2u ? 2u : 1u;
                        uint32_t sty = MS_NOSTYLES ? DS_SNARE : b_style, rem = !MS_NOCHAIN && !MS_NOLAND && ch_dm ? (uint16_t)(ch_dt - ab) : b_drop ? lp - lpos
                                                                                    : build_len - b_steps;
                        const uint32_t fk = b_fake;
                        b_left = (uint8_t)(rem - 1u);
                        if (fk && rem <= b_gap && !b_fkd) {   /* (the false drop) */
                            b_fkd = 1u;
                            half_due = -1;
                            kh_put(&kh, off[k], 1.0f, 0u);
                            crash = MS_NOCRASH ? 0.0f : drop_gain;
                            if (b_fxp >> PAD_TAPESTOP & 1u)
                                tape0 = st.tape;   /* (out of the EFFECT's VINYL: whole at once) */
                        }
                        if (!MS_NOGAP && b_gap && rem <= b_gap - fk && !gap_now && ngev < 4u) {   /* (LOAF BREAKER: the GAP: silence
                                          * till the drop) */
                            gev_at[ngev] = off[k];
                            gev_v[ngev++] = 1u;
                            gap_now = 1u;
                        }
                        if (!(b_steps % div) && (sty <= DS_BOTH || sty == DS_CLIMB) && !(fk && rem <= b_gap && rem > b_gap - fk)) {   /* (quarters, eighths, 16ths, 32nds: a quarter
                                          * each; LOAF BREAKER: the snare's, the kick's, or the two in turn) */
                            int kick = sty == DS_KICK || sty == DS_CLIMB || (sty == DS_BOTH && !((b_steps / div) & 1u));
                            if (kick)
                                kh_put(&kh, off[k], sty == DS_CLIMB ? brk_exp2f_c((float)b_steps / (float)build_len) : 1.0f, 0u);
                            else {
                                ph_put(&ph, off[k], 1u << PV_SNARE);
                                if (q4 >= 3u)
                                    half_due = (int32_t)off[k] + (int32_t)(s16 * 0.5f);
                            }
                        }
                        if (b_steps < build_len)
                            b_steps++;
                        if (lend && (b_drop || b_steps >= build_len || (!MS_NOCHAIN && !MS_NOLAND && ch_dm))) {   /* the loop's last step: the next
                                          * is the drop, the new pattern's step 1 (its break's steps in now) */
                            b_rew = 1u;
                            drop_rewind();
                        }
                        if (sty != DS_SWEEP)     /* (SWEEP: the drums play on under it) */
                            continue;
                    }
                } else if (build_wait && !build_bars && lend) {   /* no build: the loop plays out, the drop
                                          * on the next step (the new pattern's first) */
                    build_wait = 0u;
                    b_on = b_rew = 1u;
                    b_drop = 0u;
                    build_len = 0u;
                    drop_rewind();
                }
                const uint32_t krp = krl.on;   /* (a roll: its hits instead of the pattern's) */
                uint32_t w = 0u, d, bar = idx[k] >> 4 & 3u, krm = krm0;
                if (kick_rcn) {          /* (18 Dec 2026: K2 CHAIN, a bar each in turn, from the first) */
                    static uint8_t rc_i, rc_go, rc_g;
                    if (kick_rcg != rc_g) {
                        rc_g = kick_rcg;
                        rc_i = rc_go = 0u;
                    } else if (!s && rc_go)
                        rc_i++;
                    if (rc_i >= kick_rcn)
                        rc_i = 0u;
                    rc_go = 1u;
                    kick_rci = rc_i;
                    krm = kick_rch[rc_i];
                }
#if LB_FX2                                /* (ARP's DOUBLE: a bit each lane it plays, two or four steps in this one; FOLLOW: the pattern's kicks out) */
                const uint32_t dbt = ovl_live(OV_DOUBLE, LV_ANY) ? dbl_hits(idx[k], (int32_t)off[k], krp, krm, kmo, &x2_pm) : 0u,
                               fol = dbt & 1u || ovl_live(OV_FOLLOW, LV_KICK);
                krm = dbt & 1u ? 0u : krm;
#else
                const uint32_t dbt = 0u, fol = 0u;
#endif
#if LB_KD
                const uint32_t di = kd_src(idx[k]), db = di >> 4, dsx = di & 15u;   /* (REVERSE, RANDOM: another 16th of the pattern) */
#else
                const uint32_t db = bar, dsx = s;
#endif
                for (d = DR_SNARE; d < NDRUMS; d++)   /* (LOAF BREAKER: every drum, its bar) */
                    w |= (uint32_t)(drum_now[d][db] >> dsx & 1u) << (d - 1u);
                w &= ~(dbt >> 1);
                krm = krm >> s & 1u ? 2u : krm ? 1u : 0u;   /* (from here: 0 no rhythm held, 1 one, 2 its hit on this step) */
                const uint32_t dk = drum_now[DR_KICK][bar];
                if (krm == 2u && kmo == 2u && (fol || !(dk >> s & 1u)) && !krp)
                    kh_put(&kh, off[k], x2_pm, !LB_KRK);   /* (ADD: the key's kick where the pattern has none) */
                if (krm && kmo != 2u) {  /* (18 Dec 2026, issue #10: the held key's rhythm, the last kick's note; R KILL: KIL quiets it) */
                    if (krm == 2u && !krp)
                        kh_put(&kh, off[k], x2_pm, !LB_KRK && kmo != 3u);
                } else if (kmo == 1u || fol)    /* (KEYS ONLY: no key held, no kick) */
                    ;
                else if (dk >> s & 1u && !krp) {   /* (a KICK ROLL: its hits instead) */
                    const pat_t *pp = &pats.p[set.pattern % NPAT];   /* (its note: this step of its bar) */
                    uint32_t ks = (bar % drum_bars(pp, DR_KICK)) * 16u + s;
                    int32_t kn = kick_note(pp, ks);
                    float f = kn ? brk_exp2f_c((float)kn * (1.0f / 12.0f)) : 1.0f;
                    x2_pm = f;           /* (0.9.48: X2's added kicks take the last one's note) */
                    if (step_hit(set.pattern, DR_KICK, ks, (int32_t)off[k], (int32_t)s16, 1u, 0u, f))   /* (the step's CHANCE, NUDGE, HITS) */
                        kh_put(&kh, off[k], f, 0u);
                } else if ((kxm & 2u || (kxm & 1u && !(s & 1u))) && !krp && dk)
                    kh_put(&kh, off[k], x2_pm, 0u);   /* (0.9.48, FLEXOR: X2, a kick on this odd step (1, 3 .. 15) of a bar with
                                          * kicks: four to the floor, eight; 0.9.55 X4: on every step, sixteen) */
                if (!LB_KRK && krm == 2u && kmo == 2u)
                    (void)kh_key(&kh, off[k]);   /* (ADD: the pattern's kick on the key's step, the key's too: KIL leaves it) */
                if (k16_n != k16_seen && k16q && !(s % k16q)) {   /* (HOME › KICKS's key 16 on its TIMING's grid; a kick there already: that one,
                                          * the key's too) */
                    k16_seen = k16_n;
                    if (!kh_key(&kh, off[k]))   /* (MOTEUR 2: live: below 0, by hand) */
                        kh_put(&kh, off[k], LB_KM2 ? -k16_pf : k16_pf, 1u);
                } else if (k16r && k16_n == k16_seen && !(s % k16r) && !kh_key(&kh, off[k]))
                    kh_put(&kh, off[k], k16_pf, 1u);   /* (its REPEAT, held: on the grid, after its first) */
                if (w && ph.n < 8u) {    /* (LOAF BREAKER: each drum's step, its CHANCE, NUDGE, HITS) */
                    uint32_t dd2, now = 0u;
                    const pat_t *pp = &pats.p[set.pattern % NPAT];
                    for (dd2 = DR_SNARE; dd2 < NDRUMS; dd2++) {
                        uint32_t ds = (db % drum_bars(pp, dd2)) * 16u + dsx;
                        uint8_t wb = (uint8_t)(1u << (dd2 - 1u) |   /* (0.9.97: the hat's step open: bit PV_STAB) */
                                               (dd2 == DR_HAT && hat_open(set.pattern, ds) ? 1u << PV_STAB : 0u));
                        if (w >> (dd2 - 1u) & 1u &&
                            step_hit(set.pattern, dd2, ds, (int32_t)off[k], (int32_t)s16, 0u, wb, 1.0f))
                            now |= wb;
                    }
                    if (now)
                        ph_put(&ph, off[k], now);
                }
            }
            {                            /* LOAF BREAKER: the HITS due in this block, in with the steps' (in order) */
                uint32_t q = 0u, a, b;
                if (!st.playing)
                    hq_n = 0u;
                while (q < hq_n) {
                    if (hq[q].at < (int32_t)m) {
#if LB_FX2
                        if (hq[q].kick && hq[q].who & 2u && !ovl_live(OV_DOUBLE, LV_KICK))
                            ;            /* (DOUBLE let go in this 16th: no more of its hits) */
                        else
#endif
                        {
                            uint32_t at = (uint32_t)(hq[q].at < 0 ? 0 : hq[q].at);
                            if (hq[q].kick)
                                kh_put(&kh, at, hq[q].pm, LB_FX2 ? hq[q].who & 1u : 0u);   /* (a key's rhythm under DOUBLE) */
                            else
                                ph_put(&ph, at, hq[q].who);
                        }
                        hq[q] = hq[--hq_n];
                    } else {
                        hq[q].at -= (int32_t)m;
                        q++;
                    }
                }
#if LB_KD
                kd_hits(&ph, off, idx, ne, m, s16);
#endif
                nk = kh.n;
                np = ph.n;
#if LB_FX2
                if (ovl_live(OV_FOLLOW, LV_KICK) && st.playing && (!b_on || b_style == DS_SWEEP))   /* (a build's own kicks: those) */
                    nk = kx_follow(ka, kpm, nk, x2_pm);
#endif
                for (a = 1; a < nk; a++)         /* (the kick's hits rising) */
                    for (b = a; b > 0u && ka[b - 1u] > ka[b]; b--) {
                        uint16_t to = ka[b];
                        float tp = kpm[b];
                        ka[b] = ka[b - 1u];
                        kpm[b] = kpm[b - 1u];
                        ka[b - 1u] = to;
                        kpm[b - 1u] = tp;
                    }
                for (a = 1; a < np; a++)         /* (the others' rising) */
                    for (b = a; b > 0u && pa[b - 1u] > pa[b]; b--) {
                        uint16_t to = pa[b];
                        uint8_t tw = who[b];
                        pa[b] = pa[b - 1u];
                        who[b] = who[b - 1u];
                        pa[b - 1u] = to;
                        who[b - 1u] = tw;
                    }
            }
            const uint32_t kil_k = (kick_hold && kil_what() != KIL_DRUMS) || (in_left && in_brk), kil_d = (kick_hold && kil_what() != KIL_KICKS) || (in_left && !in_brk);
            if (kil_k) {                 /* LOAF BREAKER: KIL held: the sequencer's kicks quiet (a roll still plays); the
                                          * white keys' (KICK KEYS, key 16) play on, 18 Dec 2026 */
                uint32_t a, b = 0u;
                for (a = 0; a < nk; a++)
                    if (kh.key >> a & 1u) {
                        ka[b] = ka[a];
                        kpm[b++] = kpm[a];
                    }
                nk = b;
            }
            if (kil_d)
                np = 0u;                 /* (0.9.85: KIL's MUTES DRUMS or ALL: the snare, the hat, the clap too) */
#if !LB_CUT_DRUMS
            np = kr_drums(pa, who, np, m, st.playing);   /* (held by hand: over KIL, as the kick's) */
#if LB_KD
            kd_rolls(pa, np);
#endif
#endif
            if (krl.on && st.playing) {   /* the roll's hits in this block, at its rate */
                uint32_t a;
                for (nk = 0u; (a = kr_due(&krl, m, nk)) < m; nk++) {   /* (the roll, alone, in order) */
                    kpm[nk] = krl.on == KR_TRI ? x2_pm : 1.0f;   /* (TRI: the last kick's note) */
                    ka[nk] = (uint16_t)a;
                }
                if (krl.next >= (int32_t)m)
                    krl.next -= (int32_t)m;
                if (kil_k && krl.on == KR_TRI && (LB_KRK || krq || kxm & 4u || !kick_rtri || kmo == 3u))   /* (R KILL: its 1/8T too) */
                    nk = 0u;             /* (18 Dec 2026: KICK KEYS' 1/8T, a white key's, plays on) */             /* (0.9.57, FLEXOR: KIL quiets the triplets too, the ARP's KICK TRI as well;
                                          * a roll pad's KICK ROLL still plays) */
            }
            int vs = vin && (tape0 < 1.0f || st.tape < 1.0f);
            if (vs)
                for (i = 0; i < m; i++)  /* (the engine's ramp, this block's end; between, straight) */
                    spd[i] = tape0 + (st.tape - tape0) * (float)(i + 1u) / (float)m;
            {                            /* the vinyl held: the drums' own steps quiet, as the break's; 0.9.67, FLEXOR
                                          * ("le vinyl stop coupe le kick plutôt que de le ralentir"): the record's steps
                                          * instead, a step clock that slows with it, so the kicks and the drums come on,
                                          * further and further apart, down to the stop */
                static uint8_t v_on, v_idx;
                static uint32_t v_since;
                static float v_pos;
                static int32_t v_last;
                if (vin && (st.pads >> PAD_TAPESTOP & 1u) && st.playing
                    && !(b_on && build_len && b_fxp >> PAD_TAPESTOP & 1u && (b_style != DS_SWEEP || b_fkd))) {   /* (a build's own VINYL: its roll goes on, lower and
                                          * lower, not the pattern's kicks back) */
                    float sl = s16;
                    if (!v_on) {
                        v_on = 1u;
                        v_pos = (float)v_idx + (float)v_since / sl;
                        v_last = (int32_t)v_pos;
                    }
                    np = 0u;
                    nk = vik ? 0u : nk;
                    for (i = 0; i < m; i++) {
                        int32_t q;
                        v_pos += (vs ? spd[i] : 1.0f) / sl;
                        q = (int32_t)v_pos;
                        if (q != v_last) {
                            uint32_t n = (uint32_t)q & 63u, s = n & 15u, bar = n >> 4 & 3u, d, w = 0u;
                            v_last = q;
                            if (drum_now[DR_KICK][bar] >> s & 1u && !kil_k && vik && nk < 8u) {
                                kpm[nk] = x2_pm;
                                ka[nk++] = (uint16_t)i;
                            }
                            for (d = DR_SNARE; d < NDRUMS; d++)
                                w |= (uint32_t)(drum_now[d][bar] >> s & 1u) << (d - 1u);
                            if (w && np < 8u && !kil_d) {
                                pa[np] = (uint16_t)i;
                                who[np++] = (uint8_t)w;
                            }
                        }
                    }
                } else
                    v_on = 0u;
                if (ne) {                /* (where the pattern is, for the next vinyl) */
                    v_idx = idx[ne - 1u];
                    v_since = m - off[ne - 1u];
                } else
                    v_since += m;
            }
            tape0 = st.tape;
            kick_speed(vs && vik ? spd : 0);
            if (!LB_CUT_DRUMS)
                perc_speed(vs ? spd : 0);
#if LB_KD
            if (KD_ON(PAD_HALF) && set.half_mt_off & 1u) {   /* (HALF SPEED, its MASTER TEMPO off: the drums lower too; kl: nobody's before the chain) */
                const float hs = brk_clampf(set.pads.half_speed, 0.25f, 0.75f);
                for (i = 0; i < m; i++)
                    kl[i] = hs * (vs ? spd[i] : 1.0f);
                perc_speed(kl);
            }
#endif
            if (k16_n != k16_seen && (!st.playing || !k16q) && nk < 8u) {   /* (key 16 FREE, or stopped: at once,
                                          * first in the block) */
                for (i = nk; i > 0u; i--) {
                    ka[i] = ka[i - 1u];
                    kpm[i] = kpm[i - 1u];
                }
                ka[0] = 0u;
                kpm[0] = LB_KM2 ? -k16_pf : k16_pf;
                nk++;
                k16_seen = k16_n;
            }
#if LB_NOKICK                             /* (LOAF BREAKER BREAK v2, 19 Dec 2026, FLEXOR: "enlève tout ce qui sert au
                                          * kick": no kick hit at all, not even a silent lane for DUCK or CROSS) */
            nk = 0u;
#endif
            if (b_rew && nx16 && gap_now && !ngev && b_gapm != 2u && b_in >> 7) {   /* (ENTRY, the BREAK first: the build's last kick, still
                                          * ringing under the GAP's silence, doesn't come back at the drop) */
                nk = 0u;
                kick_gone();
                if (b_gapm != 3u)
                    brk_fx_kick_gone();
            }
            kick_hit_n += nk;
            const float kpf = nte_kf * dv_pm;   /* (DROP's VARY: PITCH) */
            if (kpf != 1.0f)            /* (8 Dec 2026: an NTE key held or latched, its TARGET the kick: every hit its
                                          * note) */
                for (i = 0; i < nk; i++)
                    kpm[i] *= kpf;
#if LB_FX2
            nk = kx_hits(ka, kpm, nk, m, s16 * 4.0f, kil_k);
#endif
            kick_pitches(kpm);
            kick_set_beat(s16 * 4.0f);   /* (TEST: the REVERSE BASS's beat) */
#if LB_KM2
            for (i = 0; i < ne; i++)     /* (MOTEUR 2: live: the beat in this block, for ROLL SUB and AIR) */
                if (!(idx[i] & 3u))
                    kick_beat(off[i]);
#endif
            if (drum_mute) {             /* (0.9.96: KDR KSN KHH KCP: the drums switched off quiet) */
                uint32_t a, b = 0u;
                for (a = 0; a < np; a++) {
                    uint8_t wv = (uint8_t)(who[a] & ~drum_mute);
                    if (!(wv & 1u << PV_HAT))    /* (0.9.97: the hat quiet, its OPEN mark with it) */
                        wv &= (uint8_t)~(1u << PV_STAB);
                    if ((who[a] = wv) != 0u) {
                        pa[b] = pa[a];
                        who[b++] = who[a];
                    }
                }
                np = b;
            }
            perc_hit_n += np;
#if LB_KM2
            if (k2_crk || ck_was) {      /* (22 Dec 2026, FLEXOR: "oui, a voir a l'application") CRACK: the kicks that fall
                                          * with a snare slice of the break (CROSS's own test) take that snare into their
                                          * dirt, the break as it is now, before the DUCK and the FX; never two in a row (a
                                          * beat and a half after one, the kicks whole) */
                static int32_t ck_sn = -0x40000000, ck_gap;
                static uint8_t ck_first;
                uint16_t ho[8];
                uint8_t hr[8];
                uint32_t a, k, nh = brk_hit_events(ho, hr, 8u), mask = 0u;
                uint32_t heard = set.brk_level && kbrk_g > 0.5f && !gap_now && bmx_gain(1u) > 0.06f;
                int32_t sn[9], ns = 0, q, near = (int32_t)(BRK_SR / 80);
                if (ck_sn > -0x40000000)
                    sn[ns++] = ck_sn;
                for (a = 0; a < nh && heard; a++)
                    if (hr[a] >> BRK_ROLE_SNARE & 1u)
                        sn[ns++] = ck_sn = (int32_t)ho[a];
                if (kil_k)
                    ck_first = 1u;       /* (the first kick back from KIL: whole) */
                for (k = 0; k < nk; k++) {
                    uint32_t hit = 0u;
                    for (q = 0; q < ns; q++)
                        hit |= sn[q] - (int32_t)ka[k] <= near && (int32_t)ka[k] - sn[q] <= near;
                    if ((int32_t)ka[k] < ck_gap)
                        hit = 0u;
                    if (ck_first && !kil_k)
                        hit = ck_first = 0u;
                    if (hit) {
                        mask |= 1u << k;
                        ck_gap = (int32_t)ka[k] + (int32_t)(1.5f * 600.0f * (float)BRK_SR / (float)set.tempo_x10);
                        ck_hits++;
                    }
                }
                ck_gap = ck_gap > (int32_t)m ? ck_gap - (int32_t)m : 0;
                ck_sn = ck_sn > -0x40000000 + (int32_t)m ? ck_sn - (int32_t)m : -0x40000000;
                ck_was = (uint8_t)kick_crack(mono, kick, m, ka, nk, mask, heard);
            }
#endif
#if LB_AG
            {
                static float gk = 1.0f;
                static uint32_t kh_n;
                uint32_t kh = kick_hits();
                ahit = nk | (kh ^ kh_n);
                kh_n = kh;
                if (!ag_at || ahit) {    /* (at its next hit: lu_poll) */
                    ag_at = 0u;
                    gk = ag_kick;
                }
                ev = (int)brk_fx_even(set.drums_chain ? 1.0f : gk, agr, !kick_dry && !set.drums_chain);
                if (ahit && ag_hush == 2u) {   /* (LEVEL's kicks heard in silence are over: nothing of them under this one) */
                    kick_gone();
                    brk_fx_kick_gone();
                }
            }
#endif
            pj.out = perc;               /* (30 Nov 2026: the drums on the second core while this one makes the kick) */
            pj.at = pa;
            pj.who = who;
            pj.n = m;
            pj.nat = np;
#if LB_KD
            pj.gate = kdo && brk_gate_on() ? kr : 0;
#endif
#if LB_CPU2K && !LB_CUT_DRUMS            /* (23 Dec 2026, the public: pub_job, the kinds and the limiter's place before) */
            brk_fx_drum_type(dft_kind());
            brk_fx_brk_type(set2.bft < BRK_DFTS ? set2.bft : BRK_DFT_CLASSIC);
            brk_fx_reso(set2.freso);
            brk_fx_late_limit((uint32_t)kick_dry);
            gap_cut = (gap_was || ngev) && b_gapm;
            cj_split = !set.drums_chain;
            cj.in = mono;
            cj.echo = echo;
            cj.verb = verb;
            cj.room = kl;                /* (nobody's before the overlays, after brk_fx_post) */
            cj.l = l;
            cj.r = r;
            cj.n = m;
            cj.pads = st.pads;
            pu.ka = ka;
            pu.nk = nk;
#if LB_FX2
            pu.hush = kx_duck(ka, nk, s16 * 4.0f, &pu.lo);
#endif
            pu.gev_at = gev_at;
            pu.gev_v = gev_v;
            pu.ngev = ngev;
            pu.gap_was = gap_was;
            pu.gap = gap_cut && b_gapm != 1u;
            pu.split = (uint8_t)cj_split;
#if LB_BIG
            brk_fx_tap(lb_at + m <= APP_BLOCK ? &lb_stem[2][lb_at] : 0);   /* (the VST's BREAK output, after HOME's filter: the first pass has it) */
#endif
            pj_on = (uint8_t)cpu2_go();
            cj_pre += pj_on & (uint32_t)cj_split;
#elif LB_CPU2K                           /* (21 Dec 2026, the CUSTOMs: the drums' buffer silent, the DUCK, the filters'
                                          * kinds, the GAP's break share and the limiter's place now, before the kick: the
                                          * chain's first pass goes to the second core while this one makes the kick,
                                          * the drums (the kick) around the chain; through it, all of it after the kick as
                                          * ever) */
            pj_on = 0u;
            perc_job(0u);
#include "render_duck.inc"
            brk_fx_drum_type(dft_kind());
            brk_fx_brk_type(set2.bft < BRK_DFTS ? set2.bft : BRK_DFT_CLASSIC);
            brk_fx_reso(set2.freso);
            gap_cut = (gap_was || ngev) && b_gapm;
            if (gap_cut && b_gapm != 1u) /* (DRUMS, ECHOES: the break and its throws) */
                gap_run(m, gap_was, ngev, gev_at, gev_v, mono, echo, verb, 0);
            brk_fx_late_limit((uint32_t)kick_dry);
            if ((cj_split = !set.drums_chain) != 0) {
                cj.in = mono;
                cj.echo = echo;
                cj.verb = verb;
                cj.room = kl;            /* (nobody's before the overlays, after brk_fx_post) */
                cj.l = l;
                cj.r = r;
                cj.n = m;
                cj.pads = st.pads;
                pj_on = (uint8_t)cpu2_go();
                cj_pre += pj_on;
            }
#else
            pj_on = cpu2_go();
#endif
            {                            /* (10 Dec 2026: KICK › MORE › CPU, the kick's time measured, a block at a time) */
                uint32_t t0 = plat_ticks24(), dt;
#if LB_NOKICK                             /* (LOAF BREAKER BREAK: the kick's lane kept, its hits (ka) what DUCK, BREAK MIX's
                                          * ON KICK follow, never heard) */
                memset(kick, 0, sizeof(float) * m);
#else
                kick_render(kick, m, ka, nk);
#endif
                SOAK_CHK(SK_KICK, kick, m);
                dt = plat_ticks24() - t0;
                kick_t24 += dt;
                kick_pk24 = dt > kick_pk24 ? dt : kick_pk24;
                kick_nb++;
            }
#if !MFX_NOCROSS
            {                            /* (5 Dec 2026, FLEXOR: crossbreed) MIX › CROSS: a kick that falls with a snare
                                          * slice the break begins (within XB_NEAR) has its attack lowered by AMOUNT,
                                          * held LENGTH, back over RETURN (smooth), its tail untouched; OFF: nothing */
#define XB_NEAR ((int32_t)(BRK_SR / 80))   /* (12.5 ms: a NUDGE's kick still the snare's; signed: BRK_SR's 44100u
                                          * made the two differences below unsigned, only a kick on the snare's
                                          * very sample was near until 16 Dec 2026) */
                static int32_t xb_t = -1, xb_sn = -0x40000000;   /* (samples since the attack lowered; the last
                                          * snare's start, from this block's start) */
                static float xb_a;
                uint16_t ho[8];
                uint8_t hr[8];
                uint32_t a, h = 0u, nh = brk_hit_events(ho, hr, 8u), amt = xb_amt(), on = xb_on();
                int32_t sn[17], ns = 0, L = (int32_t)XB_MS[xb_len()] * (BRK_SR / 1000), R = (int32_t)XB_MS[xb_ret()] *
                        (BRK_SR / 1000), D = BRK_SR / 1000;
                float g0 = bmx_gain(0u), g1 = bmx_gain(1u), g2 = bmx_gain(2u);
                int heard = set.brk_level && kbrk_g > 0.5f && !gap_now;
                if (xb_sn > -0x40000000)
                    sn[ns++] = xb_sn;
                for (a = 0; a < nh && heard; a++) {
                    uint32_t r = hr[a];
                    float g = r >> BRK_ROLE_SNARE & 1u ? g1 : r >> BRK_ROLE_KICK & 1u ? g0 : r >> BRK_ROLE_HAT & 1u ? g2
                              : 1.0f;
                    int take = on == 2u ? 1 : on == 4u ? 0 : on == 3u ? (r >> BRK_ROLE_SNARE & 1u) && g1 > 1.01f :
                               (r >> BRK_ROLE_SNARE & 1u) || (on == 1u && r >> BRK_ROLE_PERC & 1u);
                    if (take && g > 0.06f)
                        sn[ns++] = xb_sn = (int32_t)ho[a];
                }
#if !LB_CUT_DRUMS
                if (on >= 4u && set.perc.volume > 0.0f)   /* (28 Dec 2026: the drums' snare, whoever plays it: SEQ, a key, a roll) */
                    for (a = 0; a < np && ns < 17; a++)
                        if (who[a] >> PV_SNARE & 1u) {
                            sn[ns++] = (int32_t)pa[a];
                            xb_sn = (int32_t)pa[a] > xb_sn ? (int32_t)pa[a] : xb_sn;
                        }
#endif
                static uint8_t xb_first;  /* (5 Dec 2026, FLEXOR: "si je joue avec le kill kick ... à la première
                                          * activation et au premier kick, le kick passe avant le snare et même
                                          * l'attaque": the kicks back from KIL, their first hit never lowered) */
                if (kil_k)
                    xb_first = 1u;
                if (!amt)
                    xb_t = -1, xb_first = 0u;
                for (i = 0; i < m && (amt || xb_t >= 0); i++) {
                    while (h < nk && ka[h] <= i) {   /* (a kick: lowered when a snare is near, else as it is) */
                        int32_t q, near = 0;
                        for (q = 0; q < ns; q++)
                            near |= sn[q] - (int32_t)ka[h] <= XB_NEAR && (int32_t)ka[h] - sn[q] <= XB_NEAR;
                        xb_t = near && amt ? 0 : -1;
                        if (xb_first && !kil_k) {   /* (the first kick after KIL: whole, its attack over the snare) */
                            xb_skips += xb_t == 0;
                            xb_t = -1;
                            xb_first = 0u;
                        }
                        xb_hits += xb_t == 0;
                        xb_a = (float)amt * 0.05f;
                        h++;
                    }
                    if (xb_t >= 0) {
                        float g;
                        if (xb_t < D)
                            g = 1.0f - xb_a * (float)xb_t / (float)D;   /* (1 ms in: no click on the tail before) */
                        else if (xb_t < L)
                            g = 1.0f - xb_a;
                        else {
                            float x = (float)(xb_t - L) / (float)R;
                            g = 1.0f - xb_a * (1.0f - x * x * (3.0f - 2.0f * x));
                        }
                        kick[i] *= g;
                        if (++xb_t >= L + R)
                            xb_t = -1;
                    }
                }
                xb_sn = xb_sn > -0x40000000 + (int32_t)m ? xb_sn - (int32_t)m : -0x40000000;
            }
#endif
            {                            /* (TEST: the kick's scope: from its hit, 250 ms) */
                static uint32_t ki = KSC_N;
                uint32_t i0 = 0u, c;
                if (nk) {
                    ki = 0u;
                    i0 = ka[nk - 1u];
                    for (c = 0; c < KSC_W; c++)
                        kscope[c] = 0;
                    kscope_hit++;
                }
                if (i0 < m && ki < KSC_N) {      /* (a column at a time, its peak in a local: put back as the column
                                                  * ends and at the block's end, where the UI reads it, 17 Dec 2026) */
                    uint32_t e = m - i0 < KSC_N - ki ? m : i0 + (KSC_N - ki), j;
                    int32_t p, a;
                    c = ki * KSC_W / KSC_N;
                    p = kscope[c];
                    a = p < 0 ? -p : p;
                    for (i = i0; i < e; ) {
                        j = ((c + 1u) * KSC_N + KSC_W - 1u) / KSC_W - ki;   /* (to the next column's first sample) */
                        j = j < e - i ? i + j : e;
                        ki += j - i;
                        for (; i < j; i++) {
                            int32_t v = (int32_t)(kick[i] * 1000.0f);
                            if ((v < 0 ? -v : v) > a) {
                                p = v > 32000 ? 32000 : v < -32000 ? -32000 : v;
                                a = p < 0 ? -p : p;
                            }
                        }
                        kscope[c] = (int16_t)p;
                        if (i < e) {
                            p = kscope[++c];
                            a = p < 0 ? -p : p;
                        }
                    }
                }
            }
            brk_fx_kick_eq(kick, m);    /* LOAF BREAKER: HOME's KICK EQ */
#if LB_KM2
            kick_last(kick, m, brk_fx_kick_eq_gain(), ka, nk);   /* (MOTEUR 2: dirt: GLUE's LAST) */
#endif
#if !MFX_NOKFX
            brk_fx_kick(kick, m, nk ? ka[nk - 1u] + 1u : ahit != 0u);   /* and its KICK FX */
#endif
#if LB_CPU2K && !LB_CUT_DRUMS
            if (!pj_on || !cpu2_done())  /* (its job back, or none handed over or dropped: all of it here) */
                pub_job(0u);
#elif LB_CPU2K
            if (cj_split && (!pj_on || !cpu2_done()))   /* (the chain's first pass back, or made here) */
                chain_job(0u);
#else
            if (!pj_on || !cpu2_done())  /* (its job back, or none handed over or dropped: the drums here) */
                perc_job(0u);
#endif
            SOAK_CHK(SK_KFX, kick, m);
            SOAK_CHK(SK_PERC, perc, m);
#if LB_AG
            {                            /* (AUTO GAIN hears it here) */
                static uint32_t xb_n;
                uint32_t bad = (uint32_t)vs | (xb_hits ^ xb_n) | brk_fx_shed_kick() | keq_flat;
                for (i = 0; i < nk; i++) {   /* (a note of its own: not the kick as it is, a semitone or two still is) */
                    float q = brk_absf(kpm[i]);
                    bad |= q < 0.88f || q > 1.13f;
                }
#if LB_KM2
                bad |= ck_was | dv_k;   /* (DROP's VARY: not the kick as it is) */
#if LB_FX2
                bad |= ovl_live(OV_TCUT, LV_KICK) | ovl_live(OV_THROW, LV_KICK) | ovl_live(OV_DOUBLE, LV_KICK) | ovl_live(OV_FOLLOW, LV_KICK) | kx.one;
#endif
#endif
                ag_hear(kick, m, ahit, bad);
                xb_n = xb_hits;
            }
#endif
#if LB_FX2
            kx_out(kick, m);
            if (kp_t == 1u)              /* (the kick whole, its EQ and FX in it: before the drums' filter and the chain) */
                kp_run(kick, kick, m);
#endif
#if !LB_CPU2K                            /* (the CUSTOMs: before the kick, above) */
#include "render_duck.inc"
#if !MFX_FLT1
            brk_fx_drum_type(dft_kind());
            brk_fx_brk_type(set2.bft < BRK_DFTS ? set2.bft : BRK_DFT_CLASSIC);
            brk_fx_reso(set2.freso);
#endif
#endif
            brk_fx_drums_dj(kick, perc, m, (float)set.kick_dj * 0.01f);   /* HOME's DRUM FLT (LOAF BREAKER: every drum,
                                          * not the break) */
            build_p = b_on ? (build_len ? (float)b_steps / (float)build_len : 1.0f) : -1.0f;
            gap_live = (uint8_t)(!MS_NOGAP && b_on && gap_now && (MS_NOGAPM || b_gapm != 1u));   /* (29 Nov 2026: the GAP's silence, the break
                                          * quiet: a break asked during the build goes in then) */
            if (b_on && build_len) {     /* (the roll louder as it builds) */
                float g = 0.35f + 0.65f * build_p;
                for (i = 0; i < m; i++)
                    perc[i] *= g;
            }
            meter_kick = meter(kick, m, meter_kick);
            meter_perc = meter(perc, m, meter_perc);
#if LB_BIG
            for (i = 0; i < m && lb_at + i < APP_BLOCK; i++) {   /* (the VST's KICK and DRUMS outputs) */
                lb_stem[0][lb_at + i] = kick[i];
                lb_stem[1][lb_at + i] = perc[i];
            }
#endif
            if (!kick_dry)               /* (LOAF BREAKER: THRU BREAK or KICK, the kick joins after the chain) */
                for (i = 0; i < m; i++)
                    kick[i] += perc[i];
        }
#if LB_CPU2K
#if LB_BIG
        if (gap_cut && b_gapm != 2u && lb_at + m <= APP_BLOCK)   /* (the VST's KICK and DRUMS outputs, as the kick and the drums right below) */
            gap_run(m, gap_was, ngev, gev_at, gev_v, &lb_stem[0][lb_at], &lb_stem[1][lb_at], 0, 0);
#endif
        if (gap_cut)                     /* (the CUSTOMs: the kick and the drums; the break's share before the kick) */
            gap_run(m, gap_was, ngev, gev_at, gev_v, b_gapm != 2u ? kick : 0, perc, 0, 1);
#else
        if (!MS_NOGAP && !MS_NOGAPM && (gap_was || ngev) && b_gapm) {   /* (0.9.26: a GAP that keeps something: the others quiet here, before
                                          * the chain, in ~1 ms, as the whole mix below otherwise) */
            static float gk = 1.0f;
            uint32_t j = 0u, on = gap_was, km = b_gapm;
            for (i = 0; i < m; i++) {
                while (j < ngev && gev_at[j] <= i)
                    on = gev_v[j++];
                gk += ((on ? 0.0f : 1.0f) - gk) * 0.02f;
                if (km != 1u) {          /* (DRUMS, ECHOES: the break and its throws) */
                    mono[i] *= gk;
                    echo[i] *= gk;
                    verb[i] *= gk;
                }
                if (km != 2u) {          /* (BREAK, ECHOES: the kick and the drums) */
                    kick[i] *= gk;
                    perc[i] *= gk;
#if LB_BIG
                    if (lb_at + i < APP_BLOCK)
                        lb_stem[0][lb_at + i] *= gk, lb_stem[1][lb_at + i] *= gk;
#endif
                }
            }
        }
#endif
        /* the break through the DJ filter, the drums joining it into the chain (or around it) */
        {
            const float *drums = kick_dry ? perc : kick;   /* (the kick apart: the snare and the hat alone here) */
#if LB_BIG
            brk_fx_tap(lb_at + m <= APP_BLOCK ? &lb_stem[2][lb_at] : 0);   /* (the VST's BREAK output, after HOME's filter) */
#endif
#if LB_CPU2K
            if (cj_split)                /* (the CUSTOMs: the chain's last pass, the drums around it) */
                brk_fx_post(mono, echo, verb, dr_dry ? 0 : drums, l, r, m);
            else {
                brk_fx_late_limit((uint32_t)kick_dry);
                brk_fx_process(mono, drums, echo, verb, 0, l, r, m, st.pads);
            }
#else
#if LB_KD
            if (MFX_NODRCH || !set.drums_chain)
                kd_dub(echo, perc, m);
#endif
            brk_fx_late_limit((uint32_t)kick_dry);   /* (0.9.31: then the limiter after the kick joins, brk_fx_add_dry) */
            brk_fx_process(mono, !MFX_NODRCH && set.drums_chain ? drums : 0, echo, verb, !MFX_NODRCH && set.drums_chain ? 0 : drums, l, r, m,
                           st.pads);
#endif
            SOAK_CHK(SK_CHAIN, l, m);
            SOAK_CHK(SK_CHAIN, r, m);
#if LB_BIG
            brk_fx_tap(0);
#endif
#if LB_AG
            if (ev)                      /* (AUTO GAIN: the limiter, then the kick's gain and the rest's; the kick is what
                                          * joined, without the snare, the hat and the clap) */
                brk_fx_even_out(l, r, kick, kick, perc, m);
#if LB_BIG
            {                            /* (and on the VST's own outputs) */
                static float gk = 1.0f, gr = 1.0f;
                for (i = 0; i < m && lb_at + i < APP_BLOCK; i++) {
                    gk += ((set.drums_chain ? 1.0f : ag_kick) - gk) * 0.02f;
                    gr += (agr - gr) * 0.001f;
                    lb_stem[0][lb_at + i] *= gk;
                    lb_stem[1][lb_at + i] *= gr;
                    lb_stem[2][lb_at + i] *= gr;
                }
            }
#endif
#endif
        }
        {                                /* the overlays (ARP's white keys), on the whole mix: on the engine's beat while
                                          * playing, a clock of their own stopped */
            static float beat;
            float spb = (float)BRK_SR * 600.0f / (float)(set.tempo_x10 ? set.tempo_x10 : 1700u);
            if (st.playing)
                beat = (float)(st.bar % 64u) * 4.0f + ((float)(st.bar16 < 0 ? 0 : st.bar16) + st.phase16) * 0.25f;   /* (16 Dec
                                          * 2026: the tempo's 16th's phase, as bar16's: the break's step's ran the ARP's
                                          * grid at half speed with a jump each two 16ths in HALF, twice as fast and back
                                          * each 16th in DOUBLE: CHOP, GATE, DUCK, PAN off the beat, DUCK and PAN clicking) */
            ovl_also(DP_FX ? b_fxo : 0u, b_fxl);
            if (kick_dry) {              /* (0.9.50: the break's effects on the break and the drums, the kick's on the
                                          * kick alone, the kick joining, then the THRU ones on the whole mix) */
                if (dr_dry) {            /* (28 Dec 2026: those on the break alone, then the drums join it) */
#if LB_FX2
                    if (sw_alone)
                        kx_swap(l, r, m, beat, spb, 0u);
#endif
                    ovl_process(l, r, m, beat, spb, mbo);
#if LB_CPU2K
                    brk_fx_late_flt(perc, m, 0u);
#endif
                    for (i = 0; i < m; i++) {
                        l[i] += perc[i];
                        r[i] += perc[i];
                    }
                }
#if LB_FX2
                if (kp_t == 3u)
                    kp_run(l, r, m);
                if (!sw_alone)
                    kx_swap(l, r, m, beat, spb, 0u);
#endif
                ovl_process(l, r, m, beat, spb, mb);
#if LB_CPU2K && !MFX_NOFTHRU
                if (bk_fthru() == 3u)
                    brk_fx_late_flt(kick, m, 1u);
#endif
                for (i = 0; i < m; i++)
                    kl[i] = kr[i] = kick[i];
#if LB_FX2
                kx_swap(kl, kr, m, beat, spb, 1u);
#endif
                ovl_process(kl, kr, m, beat, spb, mk);
                brk_fx_add_dry(l, r, kl, kr, m);
#if LB_FX2
                if (!kp_t)               /* (before those on the whole mix, as on the kick's and the break's: a DIVE over a REPEAT is heard, live) */
                    kp_run(l, r, m);
#endif
                ovl_process(l, r, m, beat, spb, OVL_ALL & ~(mb | mk | mbo));
            } else {
#if LB_FX2
                if (!kp_t)
                    kp_run(l, r, m);
#endif
                ovl_process(l, r, m, beat, spb, OVL_ALL);
            }
            SOAK_CHK(SK_OVL, l, m);
            SOAK_CHK(SK_OVL, r, m);
            if (!st.playing) {
                beat += (float)m / spb;
                if (beat >= 256.0f)
                    beat -= 256.0f;
            }
        }
        if ((b_on && build_len) || (!MS_NOCRASH && crash > 1e-4f)) {   /* LOAF BREAKER: the build's high-pass and riser over
                                          * everything; the drop's crash */
            static float h1l, h1r, h2l, h2r, cl;
            static uint32_t nz = 0x1234567u;
            int bu = b_on && build_len && !b_fkd && !(!MS_NOGAP && !MS_NOGAPM && gap_now && b_gapm), sw = MS_NOSWEEP ? 0 : b_sweep;   /* (LOAF BREAKER: its filter: 0 HP, 1 LP, 2
                                          * none; 0.9.26: a GAP that keeps something, heard open) */
            float p = bu ? build_p : 0.0f, rz = MS_NORISER || (!MS_NOGAP && gap_now) ? 0.0f : 0.22f * p * p * b_riser;   /* (0.9.26: the riser quiet in
                                          * the GAP whatever it keeps) */
#if LB_AG
            const float cg = 0.3f * agr; /* (AUTO GAIN: the riser and the crash with the rest) */
            rz *= agr;
#else
            const float cg = 0.3f;
#endif
            float kk = brk_clampf(sw == 1 ? 6.2832f * 18000.0f * brk_exp2f_c(-p * 5.5f) / (float)BRK_SR
                                          : 6.2832f * 30.0f * brk_exp2f_c(p * 6.5f) / (float)BRK_SR, 0.0f, 0.9f);
            for (i = 0; i < m; i++) {
                float n;
                nz = nz * 1664525u + 1013904223u;
                n = (float)(int32_t)nz * (1.0f / 2147483648.0f);
                if (bu && sw == 0) {     /* (30 Hz up to ~2.7 kHz, two poles) */
                    float xl = l[i] + n * rz, xr = r[i] + n * rz;
                    h1l += (xl - h1l) * kk;
                    xl -= h1l;
                    h2l += (xl - h2l) * kk;
                    l[i] = xl - h2l;
                    h1r += (xr - h1r) * kk;
                    xr -= h1r;
                    h2r += (xr - h2r) * kk;
                    r[i] = xr - h2r;
                } else if (bu && sw == 1) {   /* (LOW-PASS: 18 kHz down to ~400 Hz, two poles) */
                    h1l += (l[i] + n * rz - h1l) * kk;
                    h2l += (h1l - h2l) * kk;
                    l[i] = h2l;
                    h1r += (r[i] + n * rz - h1r) * kk;
                    h2r += (h1r - h2r) * kk;
                    r[i] = h2r;
                } else if (bu) {         /* (no filter: the noise alone) */
                    l[i] += n * rz;
                    r[i] += n * rz;
                }
                if (!MS_NOCRASH && crash > 1e-4f) {     /* the crash: noise above ~4 kHz, a long fall */
                    cl += (n - cl) * 0.45f;
                    l[i] += (n - cl) * crash * cg;
                    r[i] += (n - cl) * crash * cg;
                    crash *= 0.99993f;
                }
            }
        }
        if (!MS_NOGAP && (gap_was || ngev) && (MS_NOGAPM || !b_gapm)) {   /* LOAF BREAKER: the GAP, silence (in ~1 ms) till the drop, the crash on it */
            static float gg = 1.0f;
            uint32_t j = 0u, on = gap_was;
            for (i = 0; i < m; i++) {
                while (j < ngev && gev_at[j] <= i)
                    on = gev_v[j++];
                gg += ((on ? 0.0f : 1.0f) - gg) * 0.02f;
                l[i] *= gg;
                r[i] *= gg;
            }
        }
#if !MFX_NOCOMP
        if (set.comp) {                  /* LOAF BREAKER: COMP (SEL + K3, ENV's KNOB): the whole mix over its threshold
                                          * (0 .. -36 dB) brought down by its ratio, the level followed both sides at
                                          * once (its attack, its release), half the reduction made up; then held
                                          * under full scale */
            static float cenv;
            float thr = -0.36f * (float)(set.comp > 100u ? 100u : set.comp), sl = 1.0f - 1.0f / COMP_RATIO[set.comp_ratio & 7u];
            float ck[2], ce = cenv;      /* (18 Dec 2026: the level held through the block; the release's and the
                                          * attack's factors read from a pair, as the compiler made the choice of the two
                                          * a division a sample; |l|, |r| by their sign bits: the same values) */
            float mk = -thr * sl * 0.5f, gmax = 0.0f;
#if LB_AG
            thr += 6.0206f * brk_log2f_c(agr);   /* (AUTO GAIN: the mix that much lower, COMP's threshold with it) */
#endif
            ck[0] = 1.0f / (1.0f + rel_ms(set.comp_rel) * 44.1f);
            ck[1] = 1.0f / (1.0f + att_ms(set.comp_att) * 44.1f);
            for (i = 0; i < m; i++) {
                float al = brk_fabsf(l[i]), ar = brk_fabsf(r[i]), a = al > ar ? al : ar, over, gr, g;
                ce += (a - ce) * ck[a > ce];
                over = ce > 1e-5f ? 6.0206f * brk_log2f(ce) - thr : -1.0f;
                gr = over > 0.0f ? over * sl : 0.0f;
                if (gr > gmax)
                    gmax = gr;
                g = brk_exp2f((mk - gr) * 0.16610f);
                l[i] *= g;               /* (held under full scale by the limiter after) */
                r[i] *= g;
            }
            cenv = ce;
            comp_gr = gmax > comp_gr * 0.97f ? gmax : comp_gr * 0.97f;
        } else
            comp_gr = 0.0f;
#else
        comp_gr = 0.0f;
#endif
#if !MFX_NOLAL
        {                                /* LOAF BREAKER: the last guard, a look-ahead limiter: the mix delayed 64 samples
                                          * (1.5 ms) while its level, seen ahead, sets the gain, which comes down smoothly
                                          * before a peak reaches the output (no sudden steps: they were the distortion
                                          * heard with many sounds at once) and goes back up over ~150 ms (slow enough
                                          * not to wobble the bass); what still passes 0.95 rounded off softly under 1 */
            static float ll[LIM_LA], lr[LIM_LA], lenv, lg = 1.0f;
            static uint32_t lw;
            float e = lenv, g = lg;      /* (held through the block, 18 Dec 2026: not the statics read and written a
                                          * sample; the same values) */
            uint32_t w = lw;
            for (i = 0; i < m; i++) {
                if (i == lim_at)         /* (a drop out of a RISER over 200 %: its first kick whole, the noise held it 3 dB down) */
                    e = 0.0f, g = 1.0f;
                float al = brk_fabsf(l[i]), ar = brk_fabsf(r[i]);   /* (|l| and |r| by their sign bits, 17 Dec
                                          * 2026: lenv the same, -0 adding nothing and NaN never above it, as before;
                                          * as values, not a union, 18 Dec 2026: the FM-1's max then in registers, not
                                          * through the stack) */
                float a, tgt, dl, dr;
                a = al > ar ? al : ar;
                if (a > e)
                    e = a;               /* (seen ahead: at once) */
                else
                    e += (a - e) * 0.00015f;   /* (~150 ms back) */
                tgt = e > 0.95f ? 0.95f / e : 1.0f;
                g += (tgt - g) * (tgt < g ? 0.078f : 0.0003f);   /* (down within the look-ahead, up slowly) */
                dl = ll[w];
                dr = lr[w];
                ll[w] = l[i];
                lr[w] = r[i];
                w = (w + 1u) % LIM_LA;
                l[i] = lim_soft(dl * g);
                r[i] = lim_soft(dr * g);
            }
            lenv = meter_in = e;
            lg = g;
            lw = w;
        }
#else
        for (i = 0; i < m; i++) {
            l[i] = lim_soft(l[i]);
            r[i] = lim_soft(r[i]);
        }
#endif
        if (scope_on) {                  /* LOAF BREAKER: the CDJ view's columns (scope), from what leaves */
            static float l1, l2, pk[4];
            static uint32_t sn;
            uint32_t len = 441000u / (set.tempo_x10 >= 400u ? set.tempo_x10 : 1700u), s = sn;
            float a1 = l1, a2 = l2, p0 = pk[0], p1 = pk[1], p2 = pk[2], p3 = pk[3];   /* (17 Dec 2026: held through
                                          * the block, not the statics read and written a sample: the same sums) */
            for (i = 0; i < m; i++) {
                float x = 0.5f * (l[i] + r[i]), v;
                a1 += (x - a1) * 0.0285f;        /* (~200 Hz) */
                a2 += (x - a2) * 0.356f;         /* (~2.5 kHz) */
                v = brk_fabsf(a1);       /* (|x| by its sign bit, 18 Dec 2026: no call a sample on the FM-1, whose
                                          * app.c is built for size; the peaks the same, from +0 up, -0 and NaN never
                                          * above them) */
                p0 = v > p0 ? v : p0;
                v = brk_fabsf(a2 - a1);
                p1 = v > p1 ? v : p1;
                v = brk_fabsf(x - a2);
                p2 = v > p2 ? v : p2;
                v = brk_fabsf(l[i]) > brk_fabsf(r[i]) ? brk_fabsf(l[i]) : brk_fabsf(r[i]);
                p3 = v > p3 ? v : p3;
                if (++s >= len) {
                    static const float G[4] = {300.0f, 380.0f, 520.0f, 255.0f};   /* (the bands as heard: the highs
                                          * up, they are quieter) */
                    uint8_t *c = scope[scope_w % SCOPE_N];
                    c[0] = (uint8_t)brk_clampf(p0 * G[0], 0.0f, 255.0f);
                    c[1] = (uint8_t)brk_clampf(p1 * G[1], 0.0f, 255.0f);
                    c[2] = (uint8_t)brk_clampf(p2 * G[2], 0.0f, 255.0f);
                    c[3] = (uint8_t)brk_clampf(p3 * G[3], 0.0f, 255.0f);
                    p0 = p1 = p2 = p3 = 0.0f;
                    s = 0u;
                    scope_w++;
                }
            }
            l1 = a1;
            l2 = a2;
            pk[0] = p0;
            pk[1] = p1;
            pk[2] = p2;
            pk[3] = p3;
            sn = s;
        }
        {                                /* the header's meter: as it leaves, after MASTER */
            float out = gain * (1.0f / 8388608.0f), a = meter(l, m, 0.0f) * out, b = meter(r, m, 0.0f) * out;
            meter_l = a > meter_l * 0.987f ? a : meter_l * 0.987f;
            meter_r = b > meter_r * 0.987f ? b : meter_r * 0.987f;
            if (a > 0.001f || b > 0.001f)
                out_sound = 1u;
        }
        SOAK_CHK(SK_OUT, l, m);
        SOAK_CHK(SK_OUT, r, m);
#if defined(PLAT_HOST) && !defined(PLAT_WEB)
        host_out(l, r, m, gain * (1.0f / 8388608.0f));
#endif
        for (i = 0; i < m; i++) {
            lr[2u * i] = (int32_t)(l[i] * gain);
            lr[2u * i + 1u] = (int32_t)(r[i] * gain);
        }
#if LB_BIG
        for (i = 0; i < m && lb_at + i < APP_BLOCK; i++) {   /* (the VST's outputs at the main's scale, -1..1) */
            const float sg = gain * (1.0f / 8388608.0f);
            lb_stem[0][lb_at + i] *= sg;
            lb_stem[1][lb_at + i] *= sg;
            lb_stem[2][lb_at + i] *= sg;
        }
#endif
        lr += 2u * m;
        n -= m;
    }
}

/* (the audio interrupt, right after a render that took over 90 % of its time: PRD E-7) */
void app_overload(void) { brk_fx_overload(); }

void app_panic(void)
{
    muted = 1u;
    brk_play(0);
}

/* ----------------------------------------------------------------------- UI --- */
#include "ui/page.h"                   /* (24 Dec 2026: the lines of the tabs, their doors; ui/page.c, last) */
#include "ui/words.c"                  /* (24 Dec 2026: the sentences, tables only) */
#include "ui/common.c"
#include "ui/fx.c"
#include "ui/ovl2.c"                   /* (26 Dec 2026: ARP's effects past the sixteenth, LB_FX2; without it, names alone) */
#include "ui/pads.c"
#include "ui/keys.c"
#include "ui/global.c"
#include "ui/ovl.c"
#include "ui/seq.c"
#include "ui/kick.c"
#include "ui/perc.c"
#include "ui/brkpage.c"                /* (24 Dec 2026: EDIT's BREAK) */
#include "ui/mixer.c"
#include "ui/track.c"                 /* (LOAF BREAKER: ENV's TRACKS, PLAY, DROP) */
#include "ui/factory.c"               /* (24 Dec 2026: what a new FM-1 has in it) */
#include "ui/screen.c"
#include "ui/cdj.c"                   /* (LOAF BREAKER: HOME held: the break scrolling, as on a CDJ) */
#include "ui/main.c"
#include "ui/page.c"
#undef C_WHITE                           /* (gfx.c's white again after the UI: skins, common.c) */
#define C_WHITE 0xFFFFu
