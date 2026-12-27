# The CUSTOMs (BLACK, ORANGE, GK) and the editions (KICKER, BREAK)

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **The BLACK's drums are back, SATAN 200 out** (26 Dec 2026, VERSION 20; FLEXOR: "Est-ce qu'on a la place de remettre les drums, donc vraiment le drum lab et tout le bordel, snare, hi-hat, clap, dans la version custom?", told that it fits with a
  break less: "Oui, enlève SATAN 200"). `LB_CUSTOM_DRUMS` (lb_custom.h; 0 on dev), the word DRUMS of tools/custom_commit.py: LB_CUT_DRUMS 0, LAY_NO_LABPG 0, the second core's job the public's (pub_job). **Where an entry below says that the BLACK has no
  drums, it is of before.** ORANGE, made without the word, still has none; its scenarios would be the old ones.
  - *What it has*: EDIT's SNARE HAT CLAP with ten, nine and nine pages (SOUND SHAPE ROOM, the LAB's, MAKE: ui/perclab.c), SEQ's tabs SNARE HAT CLAP, DRUMS on LFO's LEVELS, THE DRUMS in RESET, the tutorial's and SEQ's ways the public's, the Studio's
    parts 4 to 10. Six breaks: BANGPHS 155, TOAFIRE 160, PANTHER 170, TOASLEEP175, TOASPC 175, POLYCHR 190.
  - *The LAB's pages in today's menu*: their row shows the half the page is in, > or < on the side of the other one (page.c `pg_chips`: ten names ran into each other); the hat's SHAPE has DIRT in the open hat's place, ROOM has OH DECAY and OH LEVEL; RESET is
    grey with no LAB in the sound and nothing to go back to (`lp_wait`); a turn plays nothing by itself, as everywhere in EDIT.
  - *A save of the BLACK of seven breaks* (`un_load`, set2.un_base past own_at()): the player's own breaks came after SATAN: their number is one less, with their keys, splits and what patterns say of them; what was on SATAN reads SAME, the break playing the first.
    And the drums' switch (KDR, set2.sw[1]) is put on once: FLEXOR's save of 23 Dec had the three off since before they were taken out, and no KDR on any of the three layers to put them on: a snare written would never have been heard. After a SAVE there, what a hand switches off stays off.
  - **FLEXOR's P5, P6, P7, P8 and P11 had drum steps from before**: silent until VERSION 19, they are heard again, DRUMS at 28 %. A pattern without any is the same to the sample as VERSION 19's.
  - *Room*: 570,416 B, 11,148 free; SRAM 23,952 free. The LAB's pages are about 7,500 of it, the drums 18,500, SATAN 200 24,300.
  - *CPU* (callgrind, as in room-cores.md; FLEXOR's save, P6): the first core 482,000 instructions at worst, as before; the second 157,000 with their drums, 342,000 with three drums of MAKE and ROOM; a block is about 830,000 or more.
  - *Tests*: scenario labpages, and eleven of the public list's now in tests/ci_custom.txt; custom, reccustom, homecustom, resetcustom, turnfreecustom, tutcustom follow. tools/san_sc.sh on this build: clean.
- **TRICKS, HOME's tab after KICKS** (26 Dec 2026, VERSION 14; the CUSTOMs alone, `LB_TRICKS`; FLEXOR: "à la place de cette page de roles, j'aimerais une page avec le même principe, mais avec ... les effets de fil ... tout ce qui est pitch dive, gate chop ...
  un menu où je peux les jouer avec les touches blanches ... comme ARP, c'est-à-dire choisir que sur telle touche ... je peux mettre un tape stop, sur l'autre ... un drill burst ... je puisse ... les régler individuellement"; "pour l'instant, tu vas la mettre
  seulement dans la custom"; the name is Claude's, asked for: "il faut que tu trouves un nom plus pertinent que fil"; not confirmed yet).
  - Each of the 16 white keys has one little effect on the break. As new: SNARE RUSH, KICK RUSH, DRILL BURST, SLICE LOOP, PITCH RISE, PITCH DIVE, OCTAVES, TAPE STOP, GATE CHOP, STABS, SHUFFLE, REVERSE, FREEZE, HALF SPEED, RANDOM, DUB; REV SNARE and 7/8 BAR
    are on the wheel too. ALGORITHM or a press picks the key in hand; K1 EFFECT, K2 its own setting (LENGTH AUTO to 1 BAR, FREEZE's PIECE, HALF's SPEED, RANDOM's PITCH, none for DUB), K3 START (1/16, 1/8, BEAT, BAR, BAR END, BREAK END), K4 PLAYS (HELD, ONCE, LATCH).
  - **ONCE to start, and START's two ends** (26 Dec 2026, VERSION 16; FLEXOR: "si on l'intègre ... pour le nouvel onglet Tricks, le paramètre par défaut c'est [ONCE dans PLAYS] ... il me faudrait un paramètre pour que ça se joue comme quand j'utilise le [FILL], à la fin
    en fait du break ... c'est comme ça que j'utilise en général"): BAR END (the FILL's LANDS) and BREAK END (the break's two bars): it begins as long before as its LENGTH and is over with it; a black key's kind (REVERSE to DUB) takes the last beat. Pressed too late, it waits for
    the next end. HELD and let go while it waits: it plays once. START is still 1/16 as new. A key of VERSION 14 or 15 no hand had turned takes ONCE; the others keep theirs (HELD). In the public firmware: not decided ("si on l'intègre").
  - One is heard at a time: the last pressed, then the one still held, then the one latched. ONCE plays its LENGTH; the kinds that are a black key's (SHUFFLE to DUB) to the bar's end. STOP ends a latch. Lit: 2 4 .. 16, KICKS' other way round.
  - The tiles of the lit white keys (2 4 .. 16) have a lighter ground, their number too (26 Dec 2026, FLEXOR: "de la même façon que les white keys sont allumés par intermittence, il faudrait qu'il y ait une légère différence de couleur sur l'écran aussi").
  - Code: app/ui/tricks.c (the page; saved in kx2.rsv[0..26], TS_TAG and 13 bits a key, TS_OLD VERSION 14's; RESET, KEYS AND KNOBS puts them back), dsp/brk.c tk_* (`brk_trick`, BRK_TK_*, dsp/brk.h). It plays the same slices and black-key pads as CHAOS's FILL and the keys, so it adds
    no voice; a black key's own settings aren't changed by a trick of the same kind (`ts_padset`). ui.hkick: 1 KICKS, 2 TRICKS (`ON_HKICK`).
  - Tests: tests/engine/test_tricks.c (each one begins on its step, no click, the break as if it had never been once let go, ONCE's length, a short tap, every LENGTH), scenario `tricks`; `homeflipcustom` is homeflip with this tab. 3.7 KB of the BLACK's flash.
- **The CUSTOMs' FLEXOR is FLEXOR's own three layers still** (26 Dec 2026: "dans la custom, je vais me faire un layout qui sera que dans la custom ... Pour l'instant, on en reste là"): LAYOUT's wheel there is FLEXOR, YOURS; the public's new FLEXOR isn't on it.
- What the CUSTOMs have that the public build doesn't yet (24 Dec 2026), each a switch of app/lb_custom.h: MOTEUR 2
  (`LB_KM2`, kick-sound.md), HQ 2X (`LB_HQ`, kick-sound.md), AUTO GAIN on KICK › MORE › LEVEL (`LB_AG`, kick-menu.md),
  the FX chain's first pass on the second core (`LB_CPU2K`, room-cores.md); each with its own scenarios
  (tests/ci_custom.txt, 24 Dec 2026: custom hq kickmodes kickmake kickmod kickcrack kickkeep kickstudio autogain, and
  kickcpu, whose page the CUSTOMs alone have).
- **CUSTOM** (14 Dec 2026, FLEXOR: "si je te dis publie tout et fais-moi une custom ... tu me sors un fichier que
  j'installerai sur ma machine avec des breaks personnalisés ... si je te redis custom et que je te dis pas que j'ai
  envie de changer les breaks, eh ben tu remets les mêmes breaks que sur le custom d'avant"): on "custom", after the
  release (or alone), a PERSO build of the released commit with FLEXOR's own built-in breaks instead of the site's:
  the branch `perso/custom` = the release's commit + one commit changing breaks/breaks.txt's `*` marks to his list (the
  same order, BPM sorted as ever; within the 400 KB bank and the flash: check ./build.sh's image line), pushed (force:
  the branch is rebuilt each time) -> the draft "LOAF BREAKER PERSO CUSTOM", its .fwsc's link given (the site's atelier/
  installs it). His list lives in breaks/CUSTOM.txt on dev (one breaks.txt path a line, as breaks.txt names them):
  not chosen yet (14 Dec 2026, "les breaks sont à déterminer"): ask him for them the first time; then the same list
  every time until he says to change it. Never on loaf, the site or the VST.
  His breaks alone (15 Dec 2026, FLEXOR: "un artefact pour changer juste les breaks du firmware custom"):
  https://claude.ai/artifact/WPKGthZ9Kxb3MYwaNqCvc4 (store `custom/breaks`: files (breaks.txt paths), names, bytes;
  read it at every "custom": a newer save there replaces CUSTOM.txt's list, committed to dev), the library heard, a
  flash gauge from the CUSTOM's core measured that day (331,567 B + 180 B a break; rebuild its lib.json when the
  library changes, re-measure the core when the room gets tight). Sorted by the library's order, newest, oldest or tempo
  (15 Dec 2026, FLEXOR: "une option de tri au plus ancien et au plus récent"): lib.json's `ad` each break's first
  commit (git log --follow --diff-filter=A), `o` its breaks.txt line.
  What it leaves out (14 Dec 2026, FLEXOR: "le but va être d'enlever des parties du firmware pour gagner en place pour
  les breaks"; "enlève le mode débutant et le tutoriel, l'image de démarrage ... le snare, le hat et le clap ... leur
  lab, leur emplacement dans le séquenceur ... tracks et play mais garde ... les chains ... les autres tables de disto
  que la classique ... le motion ... les screen FX ... le lien avec le studio"; "probablement important de le garder
  pour la version pour le public"): one switch, app/lb_custom.h `LB_CUSTOM` (0 on dev and loaf: never change it there;
  perso/custom's commit sets it 1, with the breaks' marks), the code out behind `#if !LB_CUSTOM` / `!LB_CUSTOM &&`
  (unreferenced functions then dropped; dsp/ reads it through "../lb_custom.h": kick_wt.h, perc.c `PERC_RAM`, as
  .ram_text is KEEP), no saved field moved (the public firmware and the CUSTOM read each other's saves). Measured on the
  image (568,380 B public): the drums 32.4 KB (IS_PERC / NOT_PERC 0 / 1, NDR_UI 1, SEQ's lanes the kick's, EDIT the
  kick, SEL + EDIT the break, CPU2_ON 0, kit_sysex none, BK_GRID's drum keys empty), the Studio 13.0 KB, BEGINNER and
  the TUTORIAL 11.2 KB (NOVICE 0), the WT's FAT FOLD DIGITAL 7.7 KB, the splash 5.9 KB (CH_LOGO 0, screen.c `txt_logo`:
  CUSTOM over LOAF BREAKER), TRACKS and PLAY 5.6 KB (TORDER from DROP), SCREEN FX 4.6 KB (SCREEN SET gone, ROLL VIEW
  kept), MOTION 3.9 KB: 484,100 B with the five public breaks. The public build must stay byte for byte the same (its
  .text / .ram_text / .data against the last one, the build id apart): a macro's form can change the code (`!IS_PERC ?`
  did: hence NOT_PERC). Kept for the tools: the installer and OTA, the BREAKS page's SysEx and order, backup, the mirror
  and LIVE, CONTROLLER, MIDI (tests custom_break break_order page_parity lib_same live_page order_page pass on it). Its CI
  (loaf.yml, lb_custom.h at 1): tests/scenarios/custom.txt alone, no Studio / kit / IMPORT tests. FLEXOR's choosing
  page: https://claude.ai/artifact/8GoxJ1sTWrnLWschKcswGR (store `custom/choix`: names, breaks (breaks.txt paths), back,
  cut (functions to put back / take out), free), the slot gauge, every function's room (measured or estimated), every
  break heard; rebuild its data (scratchpad gen_breaks.py, data.json) when the library or the sizes change. His first choice (14 Dec 2026): breaks/CUSTOM.txt's nine, the
  splash put back (lb_custom.h `LB_CUSTOM_SPLASH` 1 on perso/custom: a function put back is such a switch, 0 on dev):
  572,840 B, ~8.7 KB left. The atelier/ installs it (its family FM-1_2623, checked), its draft "LOAF BREAKER PERSO custom".
  Then (14 Dec 2026, FLEXOR: "remet les screen fx et enlève l'image du vinyl break ... enlève aussi le métronome"):
  `LB_CUSTOM_SFX` 1 on perso/custom (SCREEN FX back: the guards read `LB_CUT_SFX`), and two more out, each its own
  keep-switch (`LB_CUT_x` = LB_CUSTOM && !LB_CUSTOM_x): `LB_CUSTOM_VINYL` (VINYL BREAK's platter and face, pads.c
  draw_fx: the plain band instead, 2,316 B) and `LB_CUSTOM_METRO` (FLEXOR: "tout ce qui a été ajouté avec ... le tap bpm":
  SYSTEM › MIDI's page of 0.9.83, draw_midi, the metronome and its cards, the white keys' TAP and their beat, K4 BPM
  FINE TUNE: draw_global's text page of before then, K4 empty; common.c `MIDI_TAP`, its own macro as IS_PERC, the
  public expression as it was, 2,504 B): 572,408 B, ~9.2 KB left. The commit for
  perso/custom: tools/custom_commit.py SPLASH SFX VINYL (lb_custom.h's switches, breaks.txt's marks from CUSTOM.txt;
  VINYL put back the same day, FLEXOR: "remet le disque de vinyl break": 574,724 B, ~6.8 KB left).
  tests/custom_break.sh and break_order.sh count the built-in breaks from breaks.txt (they assumed five).
  The atelier serves the latest (14 Dec 2026, FLEXOR: "pouvoir télécharger le dernier build custom depuis la page
  atelier"): loaf.yml, PERSO custom, force-pushes the branch `custom-build` (one commit: loaf-breaker-custom.fwsc and
  custom.json, version / file / commit / date; no release, so the hub never sees it); atelier.js `atCustomInfo` reads it
  at the branch's commit (api.github.com, else by name) from raw.githubusercontent.com: CHARGER POUR INSTALLER (into
  atTake) and TÉLÉCHARGER LE .FWSC. The file is public by its URL (the repository is), linked from the atelier alone.
  His breaks in memory too (15 Dec 2026, FLEXOR: "les breaks que je veux déjà inclus dans la mémoire"): up to eight
  more, in the player's breaks (the BREAKS page's two flash places; never in the .fwsc, which writes the app alone),
  chosen on the CUSTOM breaks page (its `mem`, the same store doc), listed in breaks/CUSTOM_MEM.txt on dev; the site's
  breaks/#custom (linked from the atelier's CUSTOM card) reads that file from dev and, once the FM-1 is read, makes them
  the list (those already there kept in place): Send writes them. At every "custom": CUSTOM_MEM.txt from `mem` too.
  The BREAKS page's library chips (15 Dec 2026, FLEXOR): FLEXOR (shown first), BUILT IN, CLASSICS, CYBERWORM AMENS,
  HUGE AMEN PACK, ALL.
  A CUSTOM on dev instead of the release (15 Dec 2026, FLEXOR: "pousse tout sur la custom", for HOME's coloured slice
  boxes): perso/custom = dev's commit + the one commit, when he asks for what dev has; otherwise the release's.
  Two CUSTOMs, BLACK and ORANGE (16 Dec 2026, FLEXOR: "j'ai 2 machines, donc il me faudra 2 customs ... custom 1 c'est
  custom black et custom 2 c'est custom orange ... avoir toujours un setup avec deux FM1"; his Teenage Engineering
  mixer, two FM-1s; the CUSTOMs updated often): the same functions out and in (SPLASH SFX VINYL STUDIO kept), only the breaks
  differ. BLACK: breaks/CUSTOM.txt and CUSTOM_MEM.txt (store custom/breaks), perso/custom-black, tools/custom_commit.py
  BLACK SPLASH SFX VINYL STUDIO, its splash "A.B.C BLACK"; ORANGE: breaks/CUSTOM_ORANGE.txt and CUSTOM_ORANGE_MEM.txt (store
  custom/orange: the breaks page's ORANGE button), perso/custom-orange, custom_commit.py ORANGE SPLASH SFX VINYL STUDIO, its
  splash "A.B.C ORANGE" (loaf.yml's SHOW). Installed in one go (16 Dec 2026, FLEXOR: "que ça me mette tous les breaks que j'ai
  choisis en firmware et en mémoire ... fluide"): a CUSTOM card's file installed, atelier.js's after hook (chained after
  install_app's LOAF LORD confetti on the installer's APP) opens ../breaks/#custom-black-auto / -orange-auto, which finds the
  restarting FM-1 (every 3 s, a minute), fills the list and asks (Oui, envoyer / Pas maintenant, 18 Dec 2026, FLEXOR:
  "une invite de confirmation"); none chosen, nothing asked. Only with the card's
  box ticked (18 Dec 2026, FLEXOR: "si j'ai pas coché ce truc ... ça ne me redirige pas"): atelier.js `atcauto-K`, off
  to start, kept in that browser (localStorage lb.at.auto.black / .orange). Each its draft (LOAF BREAKER PERSO custom-black / custom-orange) and its
  atelier branch (custom-build-black / custom-build-orange, loaf.yml `CB`; the atelier's two cards, atelier.js AT_CU:
  BLACK falls back on custom-build, perso/custom's), its memory breaks on breaks/#custom-black / #custom-orange
  (#custom the BLACK's). There (17 Dec 2026, FLEXOR: "si je suis sur le lien custom auto black ... que ça me note les breaks qui
  sont installés sur la custom orange aussi"), the other machine's lists (its CUSTOM*.txt and *_MEM.txt on dev) are
  boxed under Send ("Déjà sur la CUSTOM ORANGE / BLACK") and tagged in the library and the list (SUR ORANGE · FIRMWARE
  / MÉMOIRE, orange; BLACK's in black), breaks.html `customOther` / `othOf` / `renderOther`. What each FM-1 really holds (17 Dec 2026, FLEXOR: "si j'installe
  la custom black ... que ça enregistre les breaks en mémoire ... et que ça les mette à jour pour la contrepartie orange
  ... et inversement"): on a CUSTOM link, once the FM-1 is read (a Send reads it again) its firmware breaks (ORDER's
  names) and memory breaks are kept in that browser, localStorage lb.cu.black / lb.cu.orange (`cuSave`); the other
  link shows them before dev's lists, dated ("Lu sur la FM-1 ... (ce navigateur)"), live across tabs (storage event).
  An FM-1 whose firmware breaks are the other CUSTOM's: nothing kept or sent (the wrong link), said on the page. The breaks page tags a break "déjà sur BLACK / ORANGE" (the other machine's choice, unsaved
  too). On "custom" (or "custom black" / "custom orange"): read both docs, rebuild the one(s) asked, or both when he
  says custom alone and both lists changed; ask which when unclear. perso/custom no longer built.
  Room (19 Dec 2026, FLEXOR: "enlève detest", "enleve faecr"; the BLACK had 16 B left): DETEST 175 out of the BLACK,
  FACECR 170 out of the ORANGE, seven built-in breaks each: BLACK 553,804 B (~27.1 KB left), ORANGE 549,336 B (~31.5 KB).
  Every TEST goes out on both CUSTOMs too (18 Dec 2026, FLEXOR: "quand tu fais une modification en test ... tu la
  poussais en même temps ... le test, tu le sors en même temps que les customs qui serviront en fait de test pour moi"):
  each firmware change pushed to dev, perso/custom-black and perso/custom-orange (and perso/custom-gabberkix, LOAF
  BREAKER GK, since 20 Dec 2026: see CUSTOM GABBERKIX) rebuilt on dev's commit at once
  (both store docs read, custom_commit.py BLACK / ORANGE SPLASH SFX VINYL STUDIO, force-pushed), without waiting to be asked;
  the reply gives the two CUSTOM links (he tests on them) and the TEST's. A dev push of notes or site files alone: no
  CUSTOM rebuild.
  ORANGE on hold (23 Dec 2026, FLEXOR: "j'utilise plus trop la custom orange ... je mets la custom black sur les deux ...
  parce que pour l'instant, trop de complexité ... on se focus sur la custom black"): both his FM-1s run the BLACK. A
  TEST rebuilds the BLACK (and the GK) alone, and the reply gives the BLACK's link and the TEST's; perso/custom-orange,
  its lists, its atelier card and its store doc stay as they are until he takes it up again.
  The Studio back in the CUSTOMs (19 Dec 2026, FLEXOR: "remets dans les customs le lien avec le studio et enlève dans le
  studio quand il repère qu'il est connecté à une custom tout ce qui est déjà enlevé dans la custom"): app/lb_custom.h
  `LB_CUSTOM_STUDIO` (1 on perso/custom-*, `LB_CUT_STUDIO` its cut), main.c's SysEx 7-13 back; what the CUSTOM leaves
  out stays out of it (ed_enter refuses a drum, ED_ACT plays the kick alone, ED_KNOB / ED_SEQ / ED_STEP / ED_X 7 no
  drum, ED_X 3/4/5 tracks and ED_X 10 kind 3 MOTION refused, code 2: the drum engine, MOTION and TRACKS not pulled
  back in). ED_INFO ends {0xC5, a bit each: 1 drums, 2 FAT FOLD DIGITAL, 4 MOTION, 8 TRACKS and PLAY, 16 SCREEN FX, 32
  metronome and TAP, 64 BEGINNER and the TUTORIAL} on a CUSTOM; editor.js `readInfo` .cu, `CU`, `cuSet` (body.cu-drums,
  cu-trk, cu-motion; the CUSTOM tag by Connect), `cuOff` (the views drums, trk, motion), `DRN()` (the sequencer's and
  Studio X's lanes: the kick's alone), SOUNDS' sources without DRUMS, the pads and keys 1-3 without the drums, the
  live view and the header without the track. Its cost: ~11.3 KB of flash (BLACK 581,324 B with it, 240 B under the
  slot; ORANGE 577,768 B). The public build byte for byte the same. CI: the CUSTOM's run still skips the public Studio
  tests (they expect the drums, MOTION, TRACKS).
  One page for both (17 Dec 2026, FLEXOR: "tout sélectionner sur une seule page ... cliquer sur orange ou black. On va
  d'abord faire les breaks du firmware ... la mémoire, je la gérerai sur la page break"): the artifact
  WPKGthZ9Kxb3MYwaNqCvc4 is the firmware's breaks alone, BLACK and ORANGE side by side (each its strip and gauge, core
  329,060 B + 180 B a break; since the bank is coded, 17 Dec 2026, a break takes ~0.92 of its plain bytes (~0.8 since 26 Dec 2026, prep_breaks.py CODED) and
  the core is about 332,400 B: the CUSTOM BLACK's eight 555,832 B, the gauge on plain bytes showing ~17 KB less room
  than there is, to set again on the page), each library break a BLACK and an ORANGE button (both allowed, tagged), its gauge since 23 Dec 2026
  the build's own sum: lib.json's `h` each break's 16 nibble counts, the page's `pack` prep_breaks.py's huf_bank to the byte, CORE
  384,352 B (the image less CH_BANK and 16 B a break: set it again whenever the CUSTOM's code grows), one save writing
  each changed doc by `update` (files, names, bytes, machine, at): its `mem` / `memNames` left as they were. The memory
  breaks are FLEXOR's, step by step on the BREAKS page (BLACK first, then he gives the data, then ORANGE): at a
  "custom", CUSTOM*_MEM.txt from what he gives, not from the store's `mem`.
- **CUSTOM GABBERKIX** (19 Dec 2026, FLEXOR: "prends gabberkix et crée une custom test gabberkix basée sur la custom
  black avec le moteur de kick remplacé par celui de gabberkix"): the branch perso/custom-gabberkix = a dev commit + the
  BLACK's commit (custom_commit.py BLACK SPLASH SFX VINYL STUDIO) + one commit "CUSTOM GABBERKIX" (cherry-picked again
  onto a new base; since 20 Dec 2026 with every TEST, as the CUSTOMs: FLEXOR, "pousse sur gabberkix les mêmes tests que
  sur les customs ... tous les tests seront pour l'instant à jour sur GK aussi": its commits, those after the BLACK's on
  perso/custom-gabberkix, cherry-picked onto dev's + the BLACK's, force-pushed, its link given with the TEST's): GABBERKIX 1.1.0's kick engine (Presethead,
  github.com/ejtb76/gabberkix, GPL-3.0-only) as app/dsp/gk_kick.c / .h (names prefixed gk_, GKKP_ ..; gk_README.md,
  gk_LICENSE), app/lb_custom.h LB_GABBER 1, app.c gk_render_block in app_render's kick_render place (LOAF BREAKER's hits,
  GABBERKIX's limiter, then VOLUME), gk_cook_poll from kv_poll, ui/gk_ui.c the KICK menu (KSECTS 14: P 909 EQ D1 EQ2 D2
  PST PN PEQ A SUB TOT ENV PRF; ALGORITHM the band or the second row; P K1 DICE, K4 NEW KICK: 20 Dec 2026, FLEXOR: "2 fois à tourner K4 plutôt que
  tourner 5 fois K2", GKU_NEW_N 2), the twenty memories in
  OBJ_DX's tail (1-13) and OBJ_BLE (14-20; the drum samples' sectors), as they begin tools/gk_presets.c's gk_presets.h
  (gk_randomize at start-up was ~1 G host instructions: the watchdog). The DICE (20 Dec 2026, FLEXOR: "le générateur aléatoire de kick ne
  fonctionne pas très bien"): GABBERKIX's gk_randomize rendered the whole kick up to four times a throw (4.1 beats a dice,
  up to 16: seconds of the main loop) for DIST 2's OUT, which hardly moved the level (the clippers after it); now dsp
  gk_dice_begin / gk_dice_step, a slice of GKU_DICE_MS 8 a frame on the picture's kit (gku_poll waits): one beat of the
  midbody (tap D2) sets DIST 2's OUT to a new kick's midbody level, one beat of the whole kick TOTAL's OUT to -11 dB
  (+-0.3; a third of the work); left during it stops it. The picture in colour (FLEXOR: "toutes les waveforms par
  défaut ... sur les kicks ... en couleur. RGB Record Box"): kick_rgb's bands and gains, wave_col in WAVE TYPE's style, CI tests/scenarios/gabberkix.txt, its splash
  "A.B.C GK", the draft "LOAF BREAKER PERSO custom-gabberkix". On the atelier as LOAF BREAKER GK (20 Dec 2026, FLEXOR:
  "met la version gabberkix sur l'atelier, nommée loaf breaker GK"): loaf.yml's atelier step for PERSO custom-gabberkix,
  the branch custom-build-gabberkix, atelier.js AT_CU / AT_NM `gk`, site_style.py its card (GPL-3.0 said, its sources
  that branch's); the card a link to the build only, no GPL code on dev, loaf or the site. Its code GPL: never on dev, loaf, the site or the
  VST (the note above on GABBERKIX's ideas still holds for them); a firmware from that branch is GPL-3.0 as a whole.
  Measured: image 570,924 B, SRAM free 3,484 B; the kick ~290 host instructions a sample playing (LOAF's default ~550),
  but from flash; LOAF's kick voice kept out of .ram_text there (kick.c, LB_NOKICK || LB_GABBER: on dev 5ab757e SRAM
  free 10,124 B, image 577,900 B). Not in it (FLEXOR to say): SOURCE / RESAMPLE (an 88 KB buffer), the black keys that sculpt LOAF's
  kick (DST DRV PEQ XSB HRM ...: nothing heard), LEVEL, CPU, the Studio's kick pages.
- **The second core in the CUSTOMs** (21 Dec 2026, FLEXOR's OUI on the ideas page: "Le 2e cœur au travail dans tes
  CUSTOMs"): no drums for it there, so app/lb_custom.h `LB_CPU2K` (LB_CUT_DRUMS: BLACK, ORANGE, GK; never the public
  build) gives it the FX chain's first pass while the first core makes the kick (app.c `chain_job` through cpu2_go, CPU2_ON
  then; `cj` its buffers). dsp brk_fx.c `brk_fx_pre` (the block's settings, the DJ filter, the throws, the slots:
  fx_samples' stage 1, its share kept in its own buffers, the dry in mono, the throws in echo and verb, the chain in l and
  r: none read after the chain) and `brk_fx_post` (stage 2: the wet mix, the drums (the kick) around the chain, the delay
  after it, the tail, the limiter), `pre_q` the settings between; shed_k published by brk_fx_post (`shed_kn`: the kick's FX
  read the last block's, as before). Moved before the hand-over in the CUSTOMs: the drums' buffer silent (perc_job), the
  DUCK (app/render_duck.inc, included there, after the kick elsewhere), the filters' kinds, the GAP's break share (`gap_run`,
  its gain worked out twice, the same), the limiter's place. Not split (all of it after the kick, as ever) with the drums
  through the chain (set.drums_chain) or the FILTER pad's THRU (q.fmode). Bit for bit: nothing shared (a kick FX slot is
  never the reverb nor the delay: slot_block; their flags rv_taken / dl_taken the chain's), the 250 scenarios' wavs and logs
  the same on BLACK and GK, the job before the kick (the host's stand-in) and after it (FM1B_CPU2=0); SETUP's PRESETS CORE
  line says 2 CORES. Every fx_q_t sets `stage` (brk_fx_kick's left it once: the kick's FX through a pass at random, a
  crash; valgrind on 16 scenarios clean since). Gain (host instructions, the first core's): a heavy kick with CRUNCH,
  REVERB, FLANGER, MB COMP in the chain -24 %, the chain empty -2.6 % (its end, the limiter, stays on the first core); the
  job 1,480 B of stack at most (cpu2_stack 4096). BLACK image 560,476 -> 562,124 B (fm1-base's second core ~1 KB of it),
  SRAM free 19,016 -> 18,664 B; GK 579,112 -> 581,344 B (220 B left), SRAM free 10,108 -> 9,708 B. The public build byte
  for byte the same. Probe cjpre (the blocks handed over); custom.txt expects cores 2 and cjpre > 0. SYSTEM › SETUP
  PRESETS 2ND CORE turns it off (set2.cpu1), as in the public firmware.
  Since then: both editions make the drums and the chain's first pass on the second core (`pub_job`), and since 26 Dec 2026 `brk_fx_pre` makes the wet mix, the delay after the chain and the plate too (SPACE, DUB, KILL BREAK's tail: room-cores.md); `brk_fx_post` is left the drums (the
  FILTER pad's THRU on them), the sums and the limiter, and what the first pass keeps for it is the chain, the echoes and the plate, no more the dry and the throws.
- **LOAF KICKER and LOAF BREAKER BREAK** (18 Dec 2026, FLEXOR: "le but va être de me créer un workflow de live ... de
  pouvoir d'un côté profiter de toutes les touches noires et blanches et pareil de l'autre côté ... ce qui sert uniquement
  au break devra être enlevé dans la partie kick"; "LOAF BREAKER sera l'expérience complète ... la seule ... disponible
  publiquement"; "pousser le moteur de kick ... le transformer ... LOAF KICKER servira à ça"): FLEXOR's two personal
  editions, one FM-1 a mixer channel, both extensions of the CUSTOM (LB_CUSTOM 1 too: what it leaves out stays out),
  never on loaf, the site or the VST. app/lb_custom.h `LB_KICKER` / `LB_BREAK` (0 on dev), `LB_NOBRK` / `LB_NOKICK`;
  the CUSTOM's cuts by kind `LB_CUT_DRUMS` / `LB_CUT_WT` / `LB_CUT_MOTION` (CUSTOM && !KICKER: KICKER keeps the
  drums, the WT tables and MOTION). tools/custom_commit.py KICKER SPLASH SFX (no break built in: build.sh then makes no
  bank_data.h, the synthesised break the clock, never heard) and BREAK SPLASH SFX VINYL (CUSTOM.txt's breaks, the
  BLACK's); branches perso/kicker, perso/break (force-pushed, the draft "LOAF BREAKER PERSO kicker / break", the splash
  "A.B.C KICKER / BREAK", the atelier's cards from custom-build-kicker / -break; loaf.yml SHOW, CB), their CI
  tests/scenarios/kicker.txt / break.txt and LC_SC=kicker / break tools/layout_check.sh. Their own start-up pictures (18 Dec 2026,
  FLEXOR: "refais l'image ... un LOAF KICKER pour l'image d'accueil, le press play"): art/loaf_kicker.webp (LOAF KICKER:
  the I K's stem, the C E without its arm) and art/loaf_breaker_break.webp (LOAF BREAKER, BREAK under it), their LOAF LORD darker, frowning, cracked and grainy (FLEXOR: "agressif, sombre, gritty"; `grit`), BREAK's shattered into shards from a blow in the middle of the face, each moved out and turned a little, every pixel kept (FLEXOR: "un shattered loaf lord", "si je reconstituais les morceaux je reconstitue l'image"; `shatter`), made by
  tools/make_edition_splash.py from art/loaf_breaker.webp's letters, app/splash_kicker.h / splash_break.h by make_egg.py
  as the splash (app.c picks by LB_KICKER / LB_BREAK; screen.c SPLASH_LOGO_ROW 162 on BREAK, its 66 rows: the script prints it); the start
  screen names KICKER's kick, not its unheard break. The public splash_data.h untouched. KICKER's CI skips custom_break, break_order, lib_same, live_page (no bank: the
  synthesised clock is break 1, their counts don't hold); page_parity runs. Rebuilt with each TEST when
  it adds something to them (FLEXOR). LOAF KICKER v1: the break muted after brk_render (app_render), HOME is KICKS
  (and DISPLAY; pb_note forces ui.hkick), opens there, its white keys the kicks wherever they'd be the slices
  (main.c kick_keys_page; the KICK menu and drums stopped hear the drums first), KICK KEYS never OFF, ALGORITHM the
  kick memory (break_turn), the header the kick (hdr_brk_name), the strip the mix's scope as HOME's CDJ view
  (screen.c draw_wave, scope_on always), a new pattern four to the floor (pat_defaults), no STEP, BUILD BRK, BRK CHAIN,
  BRK MIX, CROSS, SEQ's break row, BP in the header; the black keys (app.c BK_LAY / FLX_SEL / FLX_RL under LB_NOBRK)
  KIL X2 X4 TRI DRV DST SDR XSB PEQ NTE ARP (BOOM), SEL HRM SCR SCK D+ WRK DEN PNC GRT CLK SUB MOT, REC KCK SNR HAT CLP
  KDR KSN KHH KCP; BK_GRID without the break's row. Image 390,000 B (~190 KB for the kick to grow). LOAF BREAKER BREAK
  v1: kick_render skipped (its lane, ka, still what DUCK, BREAK MIX's ON KICK / ON 5+13 / KICK PLAYS follow: a silent
  "ghost" kick), EDIT the break's page, no KICKS, KICK KEYS, CROSS (main.c ed_out filters pb_list, pb_tabs,
  home_next; pb_has: a page left empty, no 1/2 mark, no flip); black keys R8 R16 R32 DUB ARP REV FRZ HLF ARP CHS KBR,
  SEL GAT FLT RND VNL SPL SHR BSQ BTM BMX, REC KCK KIL X2 X4 TRI (the ghost lane); BK_GRID without SCULPT and the kick's
  sound switches. Image 568,088 B. No WHAT'S NEW in either (news_up). Next (FLEXOR): the ghost kick's options, the
  kick engine pushed further in KICKER, the two talking over USB (his report).
  LOAF BREAKER BREAK v2 (19 Dec 2026, FLEXOR: "enlève ... les fonctions ARP qui servent pour les kicks x2, x4,
  triplets ... tout ce qui sert au kick ... remettre les drums. Donc, snare, hi-hat, clap. Et donc, dans Edit, le moteur
  qui va avec"): the ghost kick gone too (app.c app_render `nk = 0`: no kick hit, so DUCK, CROSS, ON KICK follow none);
  the drums back (lb_custom.h LB_CUT_DRUMS CUSTOM && !KICKER && !BREAK: engine, labs, pages, SEQ lanes, keys); EDIT the
  drums, SNARE HAT CLAP round, SEL + EDIT the BREAK (kick.c kick_open opens the SNARE under LB_NOKICK; the KICK menu's
  functions return at once, so the linker drops them; dsp kick.c kv_run_ram out of .ram_text); SEQ without the kick's
  lanes (seq.c sl_active, DR_UI0 the first drum shown, SL_FIRST the first lane); ARP without KICK X2 X4 TRI (ovl.c
  ovl_ok / ovl_next; an effect's THRU BREAK / THRU); BK_GRID no KICK row, the DRUMS row without KCK; REC FLEXOR
  LAYOUT's SNR HAT CLP KDR KSN KHH KCP (FLX_RL); the knob functions HOME's three alone (track.c sk_brk: SEL + K's
  others read GATE BRK FLT DRUM FLT BRK FLT, REC + K's none, ARP › ASSIGN / HOME K4 the HOME family, HOME K4 blank
  unless given one of them); main.c nk_cut blanks MIX LEVELS' KICK, ROUTING's DUCKS and ROLL, MASTER's DUCK, DYNAMICS'
  D RELEASE and D SPARE, FILTERS' KICK SW, SETUP's KICK EQ, DROP's AFTER DROP KICK (mixer.c, global.c, track.c the
  pictures alike); BUILD's PRESETS (BUILD KICK) and SEL + PRESETS (the kick memory) nothing; the Studio's kick wave
  flat. Every such change under LB_NOKICK in a form that folds away elsewhere (`#if` where a call would stay, ovl_next a
  macro there): the public build byte for byte the same (.text but the build id, .ram_text, .data). Image 566,992 B
  (~14.6 KB left). tests/scenarios/break.txt (khits 0, EDIT round, SEL + EDIT, SEQ, ARP).
- **On hold: the editions** (19 Dec 2026, FLEXOR: "pour l'instant, on va se focus sur [LOAF BREAKER] et les customs ...
  plus simple d'être sur une seule machine et d'arriver à faire les deux choses ... une machine qui sort le break et le
  kick, ça permet aussi de les faire se chevaucher ... si je dois mixer correctement, ça rajoute une étape"): LOAF KICKER
  and LOAF BREAKER BREAK are kept as they are (code, switches, CI, branches, atelier cards) but no longer rebuilt with
  the TESTs and not worked on; the two-FM-1 ideas (a break machine and a kick machine, USB between them) wait too. Work
  goes to LOAF BREAKER (dev, its TEST) and the CUSTOMs BLACK and ORANGE (each a whole LOAF BREAKER, kick and break on one
  FM-1). Something else only once he says these are mastered.
- LOAF KICKER 2 (19 Dec 2026, a TEST: LOAF KICKER with a new kick engine, dsp/kx.c, its own KICK menu, perso/kicker2
  and a fifth atelier card) taken out whole the same day (FLEXOR: "on est complètement à côté de la plaque. C'est pas du
  tout ce que je recherche ... tu peux tout supprimer"): its code, switch, CI, atelier card, branches and draft gone;
  its commit 1a45871 in the history. Don't bring it back unless he asks.
- **The BLACK of 24 Dec 2026 (a test: the five new SUBs, kick-sound.md)**: FLEXOR: "pour la black, si jamais tu veux pousser des fonctions de test et qu'il
  n'y a pas assez de place, pour le coup, sur la black, on peut enlever un, même deux breaks sans aucun problème, le temps que qu'on teste des fonctions".
  `python3 tools/custom_commit.py BLACK SPLASH SFX VINYL STUDIO TOASPC=TOASLEEP175`: OUT=IN leaves OUT's samples out of the image and keeps its number, which
  plays IN's (the same tempo) under the name "=TOASLEEP" (prep_breaks.py keeps the same samples once). Nothing is renumbered: the player's own breaks come
  after the built-in ones, and patterns, splits, drops and keys are saved by number; a built-in one simply taken out would move the seven of their memory by
  one. TOASPC 175 because FLEXOR's splits use it least (B of POLYCHR's alone; TOASLEEP is B of three). To put it back: the same line without the last word.
  GK keeps the seven (gk.sh, no OUT=IN: its kick engine isn't ours, the SUBs aren't there).
