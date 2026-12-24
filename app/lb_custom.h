/* SPDX-License-Identifier: MPL-2.0 */
/* LOAF BREAKER CUSTOM (14 Dec 2026, FLEXOR: "la version CUSTOM qui sera ma version personnelle ... enlever des parties
 * du firmware pour gagner en place pour les breaks"): 1 only on the branch perso/custom (its one commit sets it, with
 * breaks.txt's marks), never on dev or loaf. Every part it takes out is under #if !LB_CUSTOM (app.h, the UI, and the
 * engine where it must: dsp/kick_wt.h, dsp/kick.c); the saves stay the same (no field moved), so the public firmware
 * and the CUSTOM read each other's. A plain header: the engine (dsp/) includes it too */
#pragma once
#ifndef LB_CUSTOM
#define LB_CUSTOM 0
#endif
#ifndef LB_CUSTOM_SPLASH                 /* (the CUSTOM with the start picture kept: FLEXOR, 14 Dec 2026, on his choosing page) */
#define LB_CUSTOM_SPLASH 0
#endif
#ifndef LB_CUSTOM_SFX                    /* (SCREEN FX kept in the CUSTOM: FLEXOR, 14 Dec 2026, "remet les screen fx") */
#define LB_CUSTOM_SFX 0
#endif
#ifndef LB_CUSTOM_VINYL                  /* (VINYL BREAK's picture kept: 0, the CUSTOM without it, FLEXOR, 14 Dec 2026) */
#define LB_CUSTOM_VINYL 0
#endif
#ifndef LB_CUSTOM_METRO                  /* (SYSTEM › MIDI's page of 0.9.83, TAP, BPM FINE kept: 0, the CUSTOM without them, FLEXOR, 14 Dec 2026) */
#define LB_CUSTOM_METRO 0
#endif
#ifndef LB_CUSTOM_STUDIO                 /* (the Studio's link kept: 19 Dec 2026, FLEXOR: "remets dans les customs le lien avec le
                                          * studio"; it hides what the CUSTOM leaves out, told by ED_INFO's last bytes) */
#define LB_CUSTOM_STUDIO 0
#endif
#ifndef LB_KICKER                       /* (18 Dec 2026, FLEXOR: LOAF KICKER, his kick machine: LB_CUSTOM 1 too, the drums,
                                          * the WT tables and MOTION put back, the break out; perso/kicker) */
#define LB_KICKER 0
#endif
#ifndef LB_BREAK                         /* (18 Dec 2026, FLEXOR: LOAF BREAKER BREAK, his break machine: LB_CUSTOM 1 too, the
                                          * kick out, its lane kept silent; perso/break) */
#define LB_BREAK 0
#endif
#define LB_CUT_DRUMS (LB_CUSTOM && !LB_KICKER && !LB_BREAK)   /* (the snare, hat, clap: the CUSTOM's out, KICKER's and
                                          * BREAK's kept: BREAK v2, 19 Dec 2026, FLEXOR: "remettre les drums") */
#define LB_CUT_WT (LB_CUSTOM && !LB_KICKER)   /* (the public firmware keeps the tables a saved kick may be on, no page) */
#define LB_CUT_MOTION 1  /* (MOTION, M SET, the MOT key) */
#define LB_NOBRK (LB_CUSTOM && LB_KICKER)        /* (KICKER: no break heard, nor its pages) */
#define LB_NOKICK (LB_CUSTOM && LB_BREAK)        /* (BREAK: no kick heard, nor its pages) */
#define LB_CUT_SFX (LB_CUSTOM && !LB_CUSTOM_SFX)       /* (what the CUSTOM leaves out, each switch put back on its own) */
#define LB_CUT_VINYL (LB_CUSTOM && !LB_CUSTOM_VINYL)
#define LB_CUT_METRO (LB_CUSTOM && !LB_CUSTOM_METRO)
#define LB_CUT_STUDIO (LB_CUSTOM && !LB_CUSTOM_STUDIO)
#ifndef LB_AG
#if !LB_NOKICK && !LB_GABBER
#define LB_AG 1                          /* (23 Dec 2026, FLEXOR: "un système pour que les niveaux soient automatiquement un
                                          * peu plus égaux ... pas quelque chose qui au final me dessert") KICK › MORE ›
                                          * LEVEL's AUTO GAIN (app.c ag_*, ui/autogain.c, dsp brk_ear, brk_fx_even) in place
                                          * of its TARGET and MATCH in LUFS: every firmware with LOAF's kick */
#else
#define LB_AG 0                          /* (GK, BREAK) */
#endif
#endif
#define LB_HQ (LB_CUSTOM && !LB_NOKICK && !LB_GABBER)   /* (20 Dec 2026, FLEXOR, after the HQ listening page: "pousse
                                          * dans les customs pour l'instant avec un interrupteur") DISTO and SCREAM worked
                                          * out at twice the rate, each kick's switch (KICK › MORE › CPU K4): the CUSTOMs'
                                          * (not GK's, its kick GABBERKIX's; not BREAK's, no kick) */
#if !LB_NOKICK && !LB_GABBER
#define LB_KM2 1                         /* (22 Dec 2026, FLEXOR: "différents modes de punch ... différents modes de kick ...
                                          * pouvoir changer ... comment fonctionne le sub, comment est-ce que c'est généré
                                          * à la base ... qui gardent aussi les sonorités de base") MOTEUR 2: how the
                                          * kick's layers are made (dsp kick.h kick_src_t, ui/kick2.c, ui/make2.c): the
                                          * CUSTOMs' (not GK's, its kick GABBERKIX's; not BREAK's, no kick) */
#else
#define LB_KM2 0
#endif
#define LB_CPU2K (LB_CUT_DRUMS || (!LB_CUSTOM && !LB_BIG))   /* (21 Dec 2026, FLEXOR, on the ideas page: "Le 2e cœur au travail
                                          * dans tes CUSTOMs") no snare, hat or clap for the FM-1's second core: it makes
                                          * the FX chain's first pass on the break while the first core makes the kick
                                          * (app.c chain_job, dsp brk_fx_pre / brk_fx_post): BLACK, ORANGE, GK; the same
                                          * samples bit for bit. Since 23 Dec 2026 the public firmware's too (never the
                                          * VST's core, nor KICKER and BREAK): the drums first, then the DUCK, the GAP's
                                          * break share and the chain's first pass, app.c pub_job */

#include "ms.h"


/* mfx: the measuring switches (evo, map-mix-fx) */
#include "mfx_cfg.h"
#ifndef MFX_OFF
#define MFX_OFF 0u
#endif
#ifndef MFX_NOFL
#define MFX_NOFL ((MFX_OFF >> 5 & 1) && (MFX_OFF >> 11 & 1))
#endif
#ifndef MFX_FLT
#define MFX_FLT float
#endif

#ifndef MFX_PADOFF
#define MFX_PADOFF 0u
#endif
#ifndef MFX_OVOFF
#define MFX_OVOFF 0u
#endif
#ifndef MFX_NOMORE
#define MFX_NOMORE 0
#endif
#ifndef MFX_NOMOD
#define MFX_NOMOD 0
#endif
#ifndef MFX_NOMODE
#define MFX_NOMODE 0                     /* (the MOD's engine out too: never, a saved chain's movement is its sound) */
#endif
#ifndef MFX_NOCROSS
#define MFX_NOCROSS 0
#endif
#ifndef MFX_NOBMX
#define MFX_NOBMX 0
#endif
#ifndef MFX_NOSPARE
#define MFX_NOSPARE 0
#endif
#ifndef MFX_NOLOW
#define MFX_NOLOW 0
#endif
#ifndef MFX_NOCOMP
#define MFX_NOCOMP 0
#endif
#ifndef MFX_NOLAL
#define MFX_NOLAL 0
#endif
#ifndef MFX_NOCHLIM
#define MFX_NOCHLIM 0
#endif
#ifndef MFX_NOTHRU
#define MFX_NOTHRU 0
#endif
#ifndef MFX_NOKBR
#define MFX_NOKBR 0
#endif
#ifndef MFX_KBR1
#define MFX_KBR1 0
#endif
#ifndef MFX_NOSPK
#define MFX_NOSPK 0
#endif
#ifndef MFX_NODRCH
#define MFX_NODRCH 0
#endif
#ifndef MFX_FLT1
#define MFX_FLT1 0
#endif
#ifndef MFX_NOKLINK
#define MFX_NOKLINK 0
#endif
#ifndef MFX_NODUCK
#define MFX_NODUCK 0
#endif
#ifndef MFX_NOKFX
#define MFX_NOKFX 0
#endif
#ifndef MFX_LAY
#define MFX_LAY 0
#endif
#ifndef MFX_FLT2
#define MFX_FLT2 0
#endif
#ifndef MFX_TAKES
#define MFX_TAKES 0
#endif
#ifndef MFX_NOSLX
#define MFX_NOSLX 0
#endif
#ifndef MFX_ONELINE
#define MFX_ONELINE 0
#endif
#ifndef MFX_NOROLLTHRU
#define MFX_NOROLLTHRU 0
#endif
#ifndef MFX_NOKSW
#define MFX_NOKSW 0
#endif
#ifndef MFX_NOKILW
#define MFX_NOKILW 0
#endif
#ifndef MFX_NORSTART
#define MFX_NORSTART 0
#endif
#ifndef MFX_NOFTHRU
#define MFX_NOFTHRU 0
#endif
#ifndef MFX_MIXOFF
#define MFX_MIXOFF 0u
#endif
#ifndef MFX_DUBLEN
#define MFX_DUBLEN 0
#endif
#ifndef MFX_DUB11
#define MFX_DUB11 0
#endif
#ifndef MFX_DUBMONO
#define MFX_DUBMONO 0
#endif
