/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER: the layout's switches (24 Dec 2026): what left the pages, a line each. Included by lb_custom.h, so by every
 * file, the engine's too. A line put back to 0 (a mask to the value said) and a build bring its pages back, the saved bytes
 * never went; "evo/b0": its code is no longer here, it comes back from that branch by hand. The code behind a switch is
 * deleted once FLEXOR has played the version two weeks. A name is never changed by a search: ui/make2.c has an enum of its
 * own whose names begin with MS_ too. "S1d", "S5" ..: the step that writes what the switch leaves out (docs/notes/evolution.md) */
#pragma once

/* ---- SEQ and ENV */
#define MS_NOTRK 1        /* TRACKS and PLAY: chains with THEN instead; pats.trk, steps.tb, steps.tk unread. The track's playing is here behind it (the
                           * VST's arranger); its pages are out of the source: git show 60771380:app/ui/track.c */
#define MS_NOLANE 1       /* SEQ's LANE */
#define MS_NOFULL 1       /* SEQ's FULL */
#define MS_NOSTEP 1       /* SEQ's STEP (its heir: REC on, stopped, on the BRK row, S1c) */
#define MS_NOGRV 1        /* SEQ's GROOVE (SWING: the P row) */
#define MS_NOSEQBRK 1     /* SEQ's BREAK entry above the lanes */
#define MS_NOGRIDBRK 1    /* the grid's own break rows */
#define MS_NEW 1          /* ENV's tabs DROP, CHAIN: BUILD, BUILD BRK, DROP BANK, BRK CHAIN in DROP's three parts and CHAIN's K1
                           * (track.c TORDER; their pages as they were: evo/b0) */
#define MS_THEN 1         /* CHAIN's K4 THEN */
#define MS_SCENE 1        /* a pattern brings its KICK, its BREAK, its BRK SEQ */
#define MS_FACT 1         /* a new FM-1's drops (ui/factory.c) */

/* ---- FX and LFO */
#define MFX_LAY 1         /* LFO: LEVELS BRK MIX DUCK CROSS MASTER (ROUTING, DYNAMICS, FILTERS in them); FX: its four slots, SPACE.
                           * Written again on 25 Dec 2026 (S4): the pages of before come back by hand, git show next-test2a:app/ui/mixer.c, fx.c */
#define MFX_HID 0u         /* effects off PRESETS' wheel, a bit a FXT_*, a saved one plays; 0: all thirteen on it (26 Dec 2026; 0x2BF2 in VERSION 4 to 12:
                           * FILTER PUNCH FLANGER RING TREMOLO REVERB DELAY TAPE CLIP off; ui/fx.c fx_type_turn) */
#define MFX_NOMORE 1      /* an effect's MORE page, COMP's bands (set.fxx, set.mbc read; at 0 ALGORITHM walks the parts) */
#define MFX_NOMOD 1       /* an effect's MOD page */
#define MFX_NOSLXUI 1     /* FX on a white key held: its slice's own effect (set.slx plays) */
#define MFX_TAKES 1       /* SPACE's TAKES: ALL SNARE KICK HAT */
#define LAY_FX_ORDER 1    /* FX held + ALGORITHM, an effect along the chain (ui/fx.c fx_move, called by nobody) */

/* ---- the kick */
#define KCM0 0x00045800u  /* the kick's pages out, a bit a KP_* (ui/kick.c): 0..31: KNOBS and its four PRESETs (steps.kpre), K1-K4 SET,
                           * STYLE, TOOLS (MACRO is in: DIST's DRIVE, KICK EQ's HIGH, 24 Dec 2026); 0: all in but STYLE, whose code is out
                           * (git show 60771380:app/ui/selk.c) */
#define KCM1 (LB_CUSTOM || LAY_CPU ? 0u : 0x00000004u)   /* 32..: CPU (the CUSTOMs keep it: MORE's SYSTEM); WAVE is in again; 0: all in */
#define CUT_VIEWS 1       /* EDIT VIEW, WAVE, CLASSIC, DRUM ZOOM: one picture, in colour (draw_drums: evo/b0) */
#define LAY_EQ_BAND 1     /* PRE EQ and KICK EQ a page each, BAND on K4, for a page a band (S2) */
#ifndef LAY_CPU
#define LAY_CPU ((LB_CUSTOM || LB_BIGX) && !LB_NOKICK)   /* the kick's CPU page, METER and 2ND CORE: the CUSTOMs' (MORE's SYSTEM, S2) */
#endif

/* ---- the drums (S3). Their LABs' twenty-two pages, MAKE and ROOM's knob are out; what a save holds of them plays as it was, until FLEXOR has said
 * whether it goes (SPEC 12, question 4): 1, a line each, a drum of a LAB plays its base sound, a drum with ROOM is dry */
#define LAY_NO_LAB LB_CUT_DRUMS    /* dsp/perc_lab.inc's first half; set2.slab, hlab, clab stay in the save either way */
#define LAY_NO_ROOM LB_CUT_DRUMS   /* its second; set.smem's PX_ROOM */
#define LAY_NO_LABPG LB_CUT_DRUMS  /* their pages, MAKE's and SPACE's with them (ui/perclab.c): back in the public firmware too since 28 Dec 2026 (FLEXOR's page to tick) */

/* ---- HOME, ARP, GLO, what every page has */
#define LAY_NO_MODES 1    /* BEGINNER: set.novice unread (app.h NOVICE). The question at the first start and the TUTORIAL are out
                           * of the source: git show 250c5d5:app/ui/tutor.c, the last commit that has them and their calls */
/* (the GENERATOR, CHAOS+, SHRED and SPLIT+, pages of HOME: CHAOS's parts and SPLIT's PRESETS since S5, ui/global.c. Of them, gone from the
 * source: CHAOS+'s PRINT, MATH and SHIFT by hand, SPLIT+'s B LEVEL (the Studio's); git show 73f8236:app/ui/global.c has them) */
#define LAY_NO_LOAD 1     /* BRK SEQ's BEGINNER page, LOAD, COPY's knob (S1b; evo/b0: pl_load_turn, pl_load_name) */
#define LAY_NO_PG2 1      /* the second pages, 1/2, HOME held, a page's button as a flip, FOLLOW's knob (S1d; HOME held: evo/b0) */
#define LAY_SEL_TABS 1    /* SELECT walks the tabs on HOME too, SEL + SELECT the tempo (S1d) */
#define LAY_REC1 1        /* REC's one rule, REC MODE and its two modes out (S1d; kx2.rsv[RL_RSV]) */
#define LAY_REC_TAP (!LB_CUSTOM)   /* a tap of REC on SEQ records; 0: only the break step by step, its row in hand, stopped; else its card (the CUSTOMs, S1d) */
#define LAY_NO_HOLD 1     /* SEQ, REC, FX, EDIT, ENV held: what a long press did (S1d, S1c; LFO held + K1-K4 stays) */
#define LAY_HEAR 0        /* what EDIT's knobs turn played by itself as they rest (page.c hear_ask, perc.c dr_hear): out, 26 Dec 2026, FLEXOR: "je ne
                           * souhaite pas que ... ça joue le kick à chaque fois"; the first white keys play it */
#define LAY_MO_TAB 1      /* MOTION's tab only where one is recorded, no MOT on the keys' grid (S1d, S5) */
/* (ARP's BLACK, SEL BLK, REC BLK, ASSIGN, REC ASN and HOME K4, and FX with the ARP key held, its MORE: KEYS' and KNOBS' parts and EFFECTS' TAKES
 * since S5a, ui/ovl.c, ui/assign.c. Gone from the source: git show 587802b4:app/ui/ovl.c, assign.c, and main.c for MORE) */
#define LAY_NO_DISP 1     /* DISPLAY, SCREEN SET, LIGHTS: in SCREEN and SETUP (S5; set.sfx_*, set.leds read) */
#define LAY_NO_METRO 1    /* the metronome's arm on SYNC's page (ui/global.c gl_draw), SETUP's KICK EQ */
#define LAY_RST8 1        /* RESET's eight for its twenty-one (S5) */

#define LB_HANDS 1        /* the hands' gestures (24 Dec 2026): PRESETS off SEQ walks the patterns written, REC + PRESETS the pattern; 0: as on 0.9.138 */
#define LB_BORROW 0       /* a page borrowed while its button is held, then a knob or a key (S8); 0: LFO held + K1-K4 alone */

/* ---- what was weighed and stays: a 1 (a bit of a mask) takes the part out, a build says its size; never in a firmware */
#define MS_NOPLAY 0
#define MS_NOBBRK 0
#define MS_NOCHAIN 0
#define MS_NOBCH 0
#define MS_NOCOND 0
#define MS_NONUDGE 0
#define MS_NOHITS 0
#define MS_NOKKPAGE 0
#define MS_NOSTYLES 0
#define MS_NORISER 0
#define MS_NOSWEEP 0
#define MS_NOGAP 0
#define MS_NOGAPM 0
#define MS_NOCRASH 0
#define MS_NOBROLL 0
#define MS_NOBUILDPG 0
#define MS_NODROPPG 0
#define MS_NOFILL 0
#define MS_NOCLR 0
#define MS_NOSOUND 0
#define MS_NOLEN 0
#define MS_NOLAND 0
#define MS_NOBANDS 0
#define MS_GRP1 0
#define MS_UINOCOND 0
#define MS_UINONUDGE 0
#define MS_UINOHITS 0
#define MS_UINONOTE 0
#define MFX_OFF 0u        /* (an effect's code, a bit a FXT_*) */
#define MFX_NOFL ((MFX_OFF >> 5 & 1) && (MFX_OFF >> 11 & 1))
#define MFX_PADOFF 0u     /* (a black key's effect, a bit a PAD_*) */
#define MFX_OVOFF 0u      /* (an ARP effect, a bit an OV_*) */
#define MFX_FLT float
#define MFX_NOMODE 0      /* (the MOD's engine: never, a saved chain's movement is its sound) */
#define MFX_NOCROSS 0
#define MFX_NOBMX 0
#define MFX_NOSPARE 0
#define MFX_NOLOW 0
#define MFX_NOCOMP 0
#define MFX_NOLAL 0
#define MFX_NOCHLIM 0
#define MFX_NOTHRU 0
#define MFX_NOKBR 0
#define MFX_KBR1 0
#define MFX_NOSPK 0
#define MFX_NODRCH 0
#define MFX_FLT1 0
#define MFX_FLT2 0
#define MFX_NOKLINK 0
#define MFX_NOKFX 0
#define MFX_NOSLX 0
#define MFX_ONELINE 0
#define MFX_NOROLLTHRU 0
#define MFX_NOKSW 0
#define MFX_NOKILW 0
#define MFX_NORSTART 0
#define MFX_NOFTHRU 0
#define MFX_DUBLEN 0
#define MFX_DUB11 0
#define MFX_DUBMONO 0

/* ---- the VST's core (LB_BIG; never a firmware): it has the room, and settings of a player's saves no page here turns any more stay in its hands (S9b) */
#if LB_BIG
#undef MS_NOTRK
#define MS_NOTRK 0        /* its arranger (the VST's own window; no page here) */
#undef MFX_NOMORE
#define MFX_NOMORE 0      /* their MORE, COMP's bands */
#undef MFX_NOMOD
#define MFX_NOMOD 0       /* their MOD */
#undef LAY_NO_LABPG
#define LAY_NO_LABPG 0    /* the drums' LABs and SPACE */
#endif
