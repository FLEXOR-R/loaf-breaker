# BRK SEQ (POLY), CHAOS, CHAOS+, SHRED

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **THE ROLLS PLAY BRK SEQ** (29 Dec 2026, VERSION 41, both editions, in the simulator; FLEXOR: "est-ce que les rolls marchent seulement en suivant les steps du break ou peuvent fonctionner que sur l'algorithme du break seq ? j'ai pas
  l'impression de roll le pattern de break mais bien le pattern du break original", then, asked which way: "Il n'y a pas plus simple, je pense juste faire le truc que j'ai envie de faire avec le break-sec, le jouer quand je fais des rolls.
  Sans que ce soit compliqué, juste j'appuie sur rolls et puis ça fait le taf"). No setting, nothing to choose.
  - *What it was*: a roll asked on a step where BRK SEQ has a hit took that hit; on an empty one it took what sounds there: the recording that comes after the last hit (GAPS HOLD) or the break's own step (GAPS BREAK). AMEN: 10 to 16 steps of 32.
  - *Now*: BRK SEQ playing, dsp brk.c `roll_catch` takes **its last hit, from its start** (`pl_hs`, `pl_hr`, `pl_hp`: slice, reversed, pitch, written as a hit of its own begins, a SHRED move's too), whatever GAPS is, NEXT GRID, NOW, 1/8, BEAT, a tap, HALF and
    DOUBLE alike. GAPS BREAK: the break's own step isn't begun when a roll is asked on it. START NOW: a hit begun less than half a repeat ago is the roll's first (never struck twice), its repeats counted from it. A white key held keeps the roll to itself.
  - *Held*: the roll stays on the hit it took until it is let go, as on the plain break; BRK SEQ goes on counting under it and is back in its place.
  - *Everybody's, found on the way*: a roll on a **reversed** hit (FX row, SEQ's step, CHAOS past 50) repeated what comes after it on the record, forwards: reversed now (`roll_rev`); on a **pitched** one it lost its pitch at the next step: kept (`roll_pitch`).
  - Nothing else moves: 200 random evenings without BRK SEQ, 200 with BRK SEQ and no roll key, the same samples as VERSION 40 but for a roll on a reversed hit. Engine test test_rolls 6 (each 16th of its break at a level of its own: which one is heard);
    scenario rollseq, probe rollrole. VST-X has an engine of its own: not there.
- **THREE MORE OF THE SAME FAMILY** (28 Dec 2026, both editions, in the simulator):
  - *A pick made in a build is the drop's pattern's alone* (`drop_ppick_in`, `pbp_poll`): heard from the build's last 16th, it was written as the own of the pattern the build plays on too. Nobody's own while `pbp_drop` is 1; the drop come, the own of the
    pattern it brought, the one playing again too (AFTER SAME, a chain's place); stopped before the drop, or the build gone, of the pattern there is. Scenario droppickown (pbpdrop, dropppat hold).
  - *LINK to PATTERN and back to FREE before the bar's end*: what plays stays; the pattern's own, asked by the first detent, came in all the same. A pick by hand of that very one, still waiting, is dropped with it. Scenario linkfree. LINK to PATTERN in the last
    bar before a pattern change: `pl_leave`, below; scenario linkback.
  - *REC + PRESETS' copy* (AS IT WAS) is forgotten by `pl_load`: after RESET EVERYTHING or a restore it brought back the hits of before. Scenario loadreset.
  - SEL's card on MIX says CLEAR THIS PATTERN, what SEL + REC does there (it said ROW; main.c `sel_own`). Scenario mixcard.
- **A BRK SEQ PATTERN PICKED IN THE LAST BAR BEFORE A PATTERN CHANGE IS THE PATTERN'S IT WAS PICKED ON** (28 Dec 2026, both editions, in the simulator): asked for the bar's end (`pl_next`), it came in with the next pattern and was written over that one's own,
  with no word; the P row's K3 and LINK put back to PATTERN did the same. `pl_leave`, first thing in `pat_go` (the wheel, a chain, a drop, the Studio): the pick becomes the leaving pattern's own, then `pbp_poll` brings the new one's, or the pick plays on if it
  has none. LINK on FREE and a BRK CHAIN: as before. Scenario pickown.
- **LINK: BRK SEQ TIED TO THE PATTERNS, OR FREE** (27 Dec 2026, VERSION 25, every firmware; FLEXOR: "J'aurais besoin que les patterns de break puissent être liés ou non, au patterns et aux chaînes de pattern, afin de pouvoir par exemple
  changer en live le pattern de break sur une chaîne de pattern sans que le pattern de break change a chaque fois"). BRK SEQ's MIX, K4: PATTERN (to start, as ever) or FREE; app.c `pl_free`, set2.pl_off bit 2, saved.
  - *FREE*: `pbp_poll` brings no pattern's own in; a pick (PRESETS, REC + ALGORITHM, a build's drop) plays on and is written in no pattern (`pl_assign`); the P row's K3 turns the pattern's own, NOT HEARD (NH_FREE). SAVE and a power-on keep what was in, THE
    BREAK too (`pl_load`). BRK SEQ's line says FREE in ON's place. A BRK CHAIN wins over the patterns either way.
  - *Back to PATTERN*: the pattern's own comes in, at the bar's end while playing (`scene_in`).
  - **CLEAR has left K4 for SEL + REC on MIX** (`pl_clear`): the whole BP empty, the same press within 4 s puts it back; a ready one: PRESET BACK. An older firmware reading such a save ties it again, nothing lost.
  - The kick and the break of a pattern (the P row's K1, K2) have no such switch: not asked. Scenarios brklink, brklinkchain (a chain of four, tied then free); poly, brkcopy, thebreak, stage follow. About 500 B.
- **PRESETS SHOWS FOUR BP, THEN THE SIXTEEN** (28 Dec 2026, VERSION 38, FLEXOR, told why only BP1 was there: "mets au moins 4 bp et si y'en, a les tros quarts qui sont utilisés ça ddébloque le reste"): on BRK SEQ's page an empty BP past BP4 is passed until three BP are written, any of
  the sixteen (`pl_past`); a written one is always there. It replaces the line below, VERSION 37's. SEQ's P1-P64 off SEQ: as they were (the written ones and the first empty one). Scenario bsqsign.
- **PRESETS SHOWS THE SIXTEEN BP** (28 Dec 2026, VERSION 37, FLEXOR: "dans le séquenceur de break, je ne vois que BP1, je vois pas les autres. Il faut 16 patterns de break"): there were sixteen, but the wheel passed every empty one but the first (26 Dec: THE BREAK
  was sixteen empty ones away; the ready ones come first now, so it isn't). On BRK SEQ's page each BP is a detent, written or not (global.c `pl_past`'s bare); REC + ALGORITHM and the BSQ key held, on another page, live, still pass the empty ones; the empty chains are passed everywhere. The
  BSQ key over THE BREAK plays the last one that had a step in it (app.c `pl_set`, heard), never an empty BP gone by. A plain FM-1 (nothing written) hears the break as recorded on them. Scenarios bsqsign, thebreak, stage.
- **REC + PRESETS IS BACK ON BRK SEQ** (27 Dec 2026, VERSION 25, every firmware; FLEXOR: "Remet le rec +préset comme avant pour mettre des préset dans un pattern"; it had gone on 24 Dec with the FX row's LOAD, REC + PRESETS being the pattern
  everywhere). global.c `pl_load_turn`, the door's `recpre` (page.h; page.c `pg_recpre`): each detent a preset or a scheme, in the wheel's order, into the BP shown, heard at once; at the left end AS IT WAS. The copy it comes back to is taken again after a
  hand's edit (`pl_changed` forgets it), so no edit is lost to it. The BP's PICK stays, an empty one takes the presets'. On THE BREAK or a ready one: PICK A BP FIRST. On every other page REC + PRESETS is the pattern. Needs REC MODE BLACK KEYS, as before. The
  FX row's K4 LOAD isn't back. 250 B. Scenarios brkload, reclayer.
- **BRK SEQ: THE READY ONES FIRST, AND A SIGN THAT ONE PLAYS** (26 Dec 2026, VERSION 12; FLEXOR: "quand on tourne certains potards, on arrive d'abord sur les patterns déjà préétablis ... et ensuite qu'on arrive sur les patterns en
  eux-mêmes"; "le pattern de break, s'il a été mis et que l'utilisateur est perdu, l'utilisateur doit avoir un moyen de savoir qu'il y a un pattern de break allumé"; "le séquenceur de break, c'est quand même une fonction avancée"):
  PRESETS' wheel: THE BREAK, the 12 + 14 ready ones, the 14 schemes, BP1-BP16 (an empty one passed over but the first), the chains. No code moved (a save's numbers are what they were), only the wheel's order.
  While one plays (`poly_heard`): **BSQ** lit in the header of every page (screen.c, PL_CHIP), HOME's BRK SEQ tab in orange with a line under it from the other tabs, the page says OFF: PRESETS, LEFT (PL_HOWOFF) and, as it opens, ON. OFF: PRESETS TO
  THE BREAK (PL_ONSAY). Scenario bsqsign.
- CHAOS (24 Nov 2026, 0.9.75, FLEXOR: "un mathcore lite ... pour rajouter du chaos", the break, not the drums): HOME's last tab (PG_CHAOS, after SPLIT; BEGINNER too; HOME passes over it while the TUTORIAL runs: `tut_on`), global.c `chaos_value` / `chaos_turn` / `draw_chaos`; brk.c `brk_auto_roles` (CHOPPAH's MATHCORE Slice Map, `mc_auto_roles`, MPL: credited) into brk_break_t.roles at every break_load (the split's too), `brk_chaos` (packed: amount, MATH N, rolls, seed) applied in on_step after the generator: `ch_swap` (another slice of the same role), reverse from 50, ratchet ×3 snares / ×2 hats, MATH's q (each bar's first N 16ths), seeded by the loop step (`ch_hash`: the same chaos every loop); kx2.ch_tag / chaos[4] (CH_TAG 0xC4, in rsv4), `chaos_push`; RESET ALL off. Probes chaos cmath crolls cseed rkick rsnare rhat; test_chaos; scenario chaos. Image 555,440 B, RAM 90,172.
- CHS (24 Nov 2026, 0.9.76, FLEXOR: "une nouvelle assignation de touche noire avec un on / off pour le chaos"): `BKF_CHS`, last in BKF_* (a press: HOME › CHAOS off, its settings kept, then on; on with nothing set, CHAOS 40; lit while CHAOS is heard), CUSTOM / SEL BLACK / REC only; kx2.ch_sw (CH_SW 0xE0 | 1 off, rsv4's first byte; anything else on), app.c `chaos_off` in chaos_push; a CHAOS knob turned turns it on; RESET ALL on. Probe chsw; scenario chskey (and the scenarios turning K3 left of R8 one more). Image 555,856 B.
- CHAOS+ (27 Nov 2026, 0.9.95, FLEXOR: "ok pour les presets de chaos mais pas de mention mathcore en gardant l'idée";
  "ok pour la page CHAOS +"; "ok pour le comportement de la touche noire quand elle est maintenue"): HOME › CHAOS's
  second part (`ui.chpg` 1, not a page of its own: HOME on CHAOS goes to CHAOS+, then PERFORM; the tabs narrower in
  EXPERT, pad 2 gap 2, so the five fit), global.c `CH2_NAME`, `CH_EVOLVE` .. `CH_COLOR`, `chaos_turn` both parts,
  `chaos_style` / `CH_STYLE` (PRESETS on CHAOS: LIGHT, ODD METER, BREAKCORE, STUTTER, GLITCH, FILLS; no "mathcore" on
  the screen, FLEXOR), `chaos_preset_turn` (CHAOS+'s PRESETS: PRINT, five detents right within 2 s, `chaos_print`:
  brk_chaos_peek over every step, pat_read_back, undo_mark(UNDO_RANDOM), CHAOS off; CUT isn't kept: st[k][2]'s bits
  3-7 may hold 0.200-0.208's melody). Stored in set2.ch: [0] EVOLVE 0-4, [1] TARGET, [2] WHERE, [3] COLOR, [4] bit 0
  CHS LATCH OFF, bit 1 MATH SHIFT, [5] the style picked last (1 + n). dsp brk.c `brk_chaos2` (packed, brk.h),
  `ch_where`, `ch_mathq`, `ch_apply` (on_step's and `brk_chaos_peek`'s), the big rolls' `rat_dp`, CUT the slice's
  gate a quarter. The CHS key: K1 LATCH, K2 SEED (pads.c), `ui.pad_focus` while held (its knobs win over SEL / REC +
  K, as every held key's with knobs). Probes chpg chev chtg chwh chco chfl chsty pslices; scenario chaosplus; engine
  test (TARGET NO KICK, WHERE BAR 2, EVOLVE). Image 551,412 B.
- BRKCORE, named SHRED on the screen and in the docs (29 Nov 2026, FLEXOR: "trouver un autre nom"; the black keys SHR, the
  move, and SCH, the scheme on / off, POLY's switch since 1 Dec 2026) (29 Nov 2026, a TEST, FLEXOR: "des effets ou des schémas de breaks tout droits venus du breakcore"; after his
  BREAKCORE LAB https://claude.ai/artifact/1XEvCUYkWybAtdshzKz4Sv, store `bclab/choix`, "sans énormément de
  convictions": DRILL BURST and REVERSE kept, SNARE RUSH no; then "envoie un test comme si j'avais dit oui à tout"):
  HOME's tab after CHAOS+, the CHAOS page's third part (ui.chpg 2; HOME: CHAOS, CHAOS+, BRKCORE, PERFORM; the tabs
  PERFORM GEN SPLIT CHAOS CHAOS+ BRKCORE, GENERATOR in full where it fits), global.c `BC_*`, chaos_value / chaos_turn /
  draw_chaos / `bc_print` for chpg 2. dsp brk.c `brk_bcore` (scheme | move << 8 | every << 16, app.c chaos_push from
  set2.bc[4]), `BC_SEG` / `BC_SCH` / `BC_MOVE` (a byte a 16th: kind bits 0-2 hold K S H G L silence stop, code 3-6 a
  BRK_SROLL_* roll or 10 rise, 11 rush, 12 dive, 13 / 14 octave, 15 cut, bit 7 reversed; made by the session's gen.py
  from the lab's patterns; every scheme a whole number of bars: VENETIAN 7 two 7/4 phrases and an 8-step fill, ODD 5/8
  three bars and a 5/8 bar with its fill, 64 steps each, FLEXOR: "les schemes font se décaler le break par rapport au
  kick"), `bc_at` (a move over the bar's last 16ths when fired by `brk_bcore_fire` or EVERY; the
  scheme otherwise, from the pattern's start), `bc_step` (the roles by the Slice Map, `bc_role`), the rolls' `sr_dp` /
  `sr_acc`, the tape stop's `bc_tape` / `bc_tdec` (back to 1 at the pattern's own 16th: a TAPE STOP move
  with the scheme off left the break stopped until the TEST after 0.9.103-test21, FLEXOR: "le son ne suit pas"); `brk_bcore_peek` for PRINT. `BKF_BRC` (SHR) then `BKF_SCH` last in BKF_* (the K3
  left-of-R8 scenarios one more each, and chaos's HOME count). Six schemes (FLEXOR: DRILL, VENETIAN 7, TAPE STOP, EVENT
  128 out): AMEN CUT RUSH ODD 5/8 REVERSE HALF DOUBLE STUTTER, BC_SCH four bars each, every bar 16 16ths (gen.py asserts it: AMEN CUT's last bar was 17 until
  the TEST after 0.9.103-test20, FLEXOR: "le amen cut décalait"); set2.bc[3] `BC_TAG` 0x80 | bit 0
  `bc_off` (SCH: the scheme off, kept; K1 turned or PRINT on again); untagged (a TEST's ten) remapped by app.c `bc_fix`
  at load. Probe bcoff. Image 580,216 B (~1.3 KB left). Probes bcsch bcmove bcmv; engine test test_bcore;
  scenario brkcore. Image 579,936 B (~1.6 KB left). FLEXOR to say what stays.
  Eight more schemes (30 Nov 2026, FLEXOR: "des presets un peu comme amen cut ... un style de break un peu agressif
  qui fait vraiment varier le break de base"), on the loop's own slices (gen.py's L): HARD CUT SKIPPY FLIP STABS DOUBLE
  PITCH JUMP KICK PUSH SNARE SPRAY (BRK_BC_SCHEMES 14; BC_SCH uint16_t, BC_SEG past 255).
  The schemes POLY's presets (1 Dec 2026, FLEXOR: "que la fonction schemes soit retirée et adaptée au séquenceur plutôt
  qu'il y ait deux schemes ... dans l'onglet shred, il n'y ait pas de double"): SHRED K1 MOVE (set2.bc[1]), K2 EVERY
  (bc[2]), PRESETS nothing (PRINT, bc_print, gone); app.c chaos_push sends no scheme (set2.bc[0] kept, unread; a saved
  scheme on became its POLY preset once: `bc_to_poly`, bc[3] bit 1); the engine's scheme code and tables stay (POLY's
  presets read them, `brk_bcore_scheme`). The SCH key POLY off / on as PLY (main.c, pads.c bkf_lit), passed over in
  ovl.c's three pickers (a key set to it keeps working); the K3 left-of-R8 scenarios one fewer.
- POLY (30 Nov 2026, a TEST, FLEXOR: "rajoute le contenu de mathcore ... on appellera ça chaos ... enleve le "live"
  ... dans HOME"; POLY his pick; AMEN20 164 out for the room, his pick: six breaks; the euclidean lanes of that day
  replaced 1 Dec 2026, FLEXOR: "on va aller dans une direction différente de mathcore, dans l'onglet poly tu va mettre
  un séquenceur comme dans SEQ et me laisser placer chaque drum de break sur 16 pas ... longueurs réglables de 16, 32
  et 64 seulement ... une touche noire pour désactiver POLY comme le chaos ... un system de 16 patterns indépendants des
  patterns de SEQ"): the CHAOS page's fourth part (ui.chpg 3, after SHRED; HOME's tabs PERFORM GEN SPLIT CHAOS CHAOS+
  SHRED POLY, no LIVE label: main.c's tab row from x 2 on HOME_PG). Three lanes of steps of the Slice Map's roles, K S
  H (dsp brk.c `brk_poly` length code 0..2 | RATE << 2, `brk_poly_steps` a lane's 64 bits in two words, `brk_poly_mix`
  ON | GAPS << 1 | VARY << 8, `pl_step` in on_step after SHRED's scheme, a SHRED move winning; the snare first, then
  the kick, then the hat; GAPS HOLD a step with on 0, BREAK the pattern's). app.c `pl_pat_t` (32 B: st[3][8], len, rate,
  vary, gaps), set2.pl[PL_PATS 16] / pl_cur / pl_off (bit 0, the PLY key), `poly_now`, `poly_heard`, `pl_empty`,
  `poly_push` (chaos_push calls it); set2's ptest[17] the 30 Nov TEST's bytes, unread. global.c `poly_*`: rows as SEQ's
  lanes (ui.plane lane * 4 + bar, PL_MIX 12; `pl_row`, ALGORITHM `poly_row_turn`), white keys `poly_key` (common.c
  slices_page false there, seq.c keys_lit `poly_keys_lit`), K1 LENGTH (longer: new bars a copy when empty), K2 HITS (the
  lane rewritten evenly), K3 ROTATE, K4 RATE; MIX K1 VARY, K2 GAPS, K3 CLEAR (K4 left since 2 Dec 2026, K3 PICK), K4 COPY (five detents right, to the next
  pattern); PRESETS P1-P16 (`pl_next`, in at the bar's last 16th: `poly_frame`); an edit turns POLY on again.
  CHAOS and CHAOS+ on POLY's hits (1 Dec 2026, FLEXOR: "rendre les paramètres de chaos + effectifs sur le poly ... des
  variations équilibrées pour faire varier le live"): on_step's ch_apply runs on them as on the pattern's (it did from
  the start: CHAOS+ alone does nothing, CHAOS's AMOUNT or ROLLS must be up); MATH (and SHIFT, WHERE) on the lanes'
  position `pp` before pl_step. Engine test test_poly (ROLLS, MATH).
  Built-in presets (1 Dec 2026, FLEXOR: "garder une forme de presets dans le poly, c'est vachement important d'avoir des
  presets fournis ... comme une roue, ça revient à son point de départ"): app.c `PL_PRE[PL_NPRE 12]` (AMEN TWO STEP
  JUNGLE BREAKBEAT HALFTIME GABBER 3:3:2 STUTTER TRIPLETS BROKEN DRILL ROLLER; append, never reorder: pl_cur 16 + n is
  saved), PRESETS' wheel `PL_WHEEL` (P1-P16 then the presets, round both ways), `pl_now` (a preset played from RAM
  `pl_scr`, loaded when picked: edits heard, not saved), `pl_name`; MIX's CLEAR on a preset puts it back, COPY puts it
  in the first empty pattern (none: NO EMPTY PATTERN). Scenario poly (ppat 16 AMEN, 27 ROLLER).
  Every lane 32 steps to start (1 Dec 2026, FLEXOR: "la taille par défaut de tous les patterns et presets de poly sera
  32 steps pour faire l'équivalent d'un break entier"): app.c `pl_norm` (set2_defaults and after the load: a pattern
  with no step and every lane 16, a TEST's zeros or new, 32), `pl_blank` (CLEAR), the presets 32 (PL_PRE's bar 2 0:
  bar 1 again).
  `BKF_PLY` last in BKF_* (after SCH; the K3 left-of-R8 scenarios one more each). Probes plrow ppat plk pls plh (LENGTH *
  1000 + steps on) ploff; scenario poly (chaos's HOME count one more); engine test test_poly. Image 552,864 B. FLEXOR to
  say what next (per-step settings, which slice of a role).
  The LOOP lane and the FX row (1 Dec 2026, with the schemes): dsp brk.c lane 3 LOOP (kind 5, the loop's own slice),
  `brk_poly(4, len)` the FX row's length, `brk_poly_fx(w, 4 bytes)` its 64 bytes (BRKCORE tokens' code bits 3-6 and
  reverse bit 7; bits 0-2 6 REST, 7 STOP); `pl_tok` makes each 16th a token (snare, kick, hat, loop; an effect on an
  empty step on the loop's own; VARY's ghost kind 4, not cut since 5 Dec 2026: FLEXOR heard "des micro-coupures", the cut left the
  rest of the 16th silent; engine test pl_holes); a reversed voice playing runs on backwards too (6 Dec 2026, FLEXOR: "des micro coupures ... chaos, break seq, vary": voice_start_in's wrap on both ways, the end's backwards branch round the break; it stopped at its slice's start, a hole while BRK SEQ held the step or pitched up; engine test pl_rev_holes; CHAOS+ COLOR CUT's quarter is the cut it means) played through `bc_step` with the scheme's REST / STOP handling
  (the BRKCORE block leaves the tape alone while POLY is on). app.c `plx_t` (l[8], fx[64], len[2], rate, tag PLX_TAG)
  in set2.plx[16] after pl_off (an older save's: pl_norm makes them as long as the pattern), `plx_scr`, `plx_now`;
  `PL_NSCH` 14 schemes after PL_PRE (PL_WHEEL 42: ppat 28 AMEN CUT .. 41 SNARE SPRAY; `PL_SCH_NAME`, STUTTER 2), loaded
  64 steps from brk_bcore_scheme (G a SNARE step cut). global.c: lanes 0-4 (K S H L FX), ui.plane lane * 4 + bar,
  PL_MIX 20, ALGORITHM bar by bar (`poly_row_turn`'s order; each bar's MIX after its lanes since 2 Dec 2026, FLEXOR: no scrolling down to reach it, `pl_dbar` the bar it came from; MIX drawn as a stage of its own, FLEXOR: "un autre étage reconnaissable": an amber rule, a band 31 rows high (the lanes 19 each), four framed cells on the four beats' columns, VARY GAPS PICK (PUT on the FX row) CLR / CPY, the name small on top and the value under it, centred; FLEXOR: "rien n'est cadré"), the page one bar of every lane (`pl_dbar`, BAR n/N), the FX
  row's K2 the effect its keys put (`pl_fxsel`, `PL_FX_NAME` / `PL_FX_V`), letters `pl_fx_mark`; `pl_kname` the knobs'
  names. Probes pll plfx; scenario poly (the schemes, the FX row's key); engine test (LOOP + FX rolls). Image 555,344 B.
  Named BRK SEQ on the screen and in the docs (1 Dec 2026, FLEXOR: "Appelle l'onglet poly BRK SEQ"; the code keeps poly /
  pl_*), its black key BSQ (BKF_PLY; SCH the same). Its patterns BP1-BP16 (1 Dec 2026, FLEXOR: "pour break pattern"; app.c pl_name).
  Right after SPLIT (1 Dec 2026, FLEXOR: "Mets l'onglet BRK SEQ juste après SPLIT"): HOME's tabs PERFORM GEN SPLIT BRK
  SEQ CHAOS CHAOS+ SHRED; main.c `home_pos` / `home_go` / `home_next` (HOME's and the VST's SELECT round, BEGINNER
  without SPLIT, the TUTORIAL the first three), ui.chpg unchanged (3 BRK SEQ). The HOME counts in scenarios chaos,
  chaosplus, chskey, backup, brkcore, poly.
  Lanes 1-15 steps too (2 Dec 2026, FLEXOR: "d'autres nombres de step que 16, 32 et 64, mais seulement en dessous de 16
  ... ajusté pour faire toute la longueur de l'écran"): the LENGTH code 0 16, 1 32, 2 64 (as saved), 0x80 | n (app.c
  `pl_steps` / `pl_code`); the engine's brk_poly takes the steps (bits 0-6, 0: 16) | RATE << 8; K1 1 .. 15 16 32 64;
  a lane under 16 drawn across the width (poly_strip), its keys 1 .. n; the copy of the bars only from 16 up.
  The page to see it all (1 Dec 2026, FLEXOR: "le but, c'est de tout voir"): common.c `PL_PAGE`; screen.c draw_wave 20
  rows there (44..63), the grid 64..205 in three strips (draw_poly; the line P1 / ON / NEXT with BAR n/N at the right
  at y 65, above every row's outline, PRESET left out and NEXT as > when it would not fit; lanes 21 rows from y 79, then
  MIX with VARY, GAPS and on the FX row PUT and its effect), the foot its cards alone, no black keys' row: 34 rows at
  206, cv_oy -14 (FLEXOR: the cards down to the screen's bottom, 207..239); main.c redraws wave, blocks and foot when PL_PAGE changes.
  SEL + ALGORITHM the break there (1 Dec 2026, FLEXOR; main.c sel_bt_page leaves PL_PAGE out: no BREAK TIME).
  PICK (2 Dec 2026, FLEXOR: "un break scheme a tendance a jouer seulement les premières mesures du break ... plus de
  versatilité"): a K S H G token took bc_role's slice, the role's first (G its last snare); MIX K3 PICK, brk_poly_mix
  bits 2-3 (brk.h BRK_PL_PICKS), dsp brk.c `bc_pick` in on_step's POLY branch: FIRST (0, as ever, older saves), FOLLOW
  (the role's last at or before the break's own slice at that step), CYCLE (`cyc[]` from the pattern's start), RANDOM
  (ch_hash of the pattern's 16th); app.c `pl_pick` / `pl_pick_put`: BP1-BP16 in pl_pat_t.gaps bits 1-2, the presets'
  one set2.plpk; FOLLOW to start (FLEXOR: "j'aime bien le pick follow": pl_blank, a new pattern in pl_norm, set2_defaults' plpk; a saved one kept). MIX K4 CLEAR five detents left, COPY five right (K3 CLEAR until then). Probe plpick; scenario poly;
  engine test (FIRST one kick slice, the others both).
  More presets (3 Dec 2026, FLEXOR: "des presets de sequence de break et de schemes ... simples et efficaces, des
  classiques"): app.c `PL_NEW[PL_NNEW 14]` (BOOM BAP FOUR FLOOR DEMBOW FOOTWORK SPEEDCORE BREAKCORE, then with an FX row's
  runs: END ROLL REV END TAPE END SNARE BUILD CHOPPED OCT JUMP DIVE OUT STUTTER END; each bar written out, 32 steps),
  saved as codes after the schemes (pl_cur 42 ..: no saved code moves; append, never reorder) but on the wheel after the
  first twelve: `pl_ord` (a place to a code), `pl_pos`, `pl_turn` (PRESETS, REC + ALGORITHM, the drop's pick), LOAD
  walks the same order. Scenario poly (BP1 left 40: AMEN; ppat 42 BOOM BAP, 48 END ROLL).
  LOAD (2 Dec 2026, FLEXOR: "assigner un preset au pattern sur lequel je me trouve ... et ensuite le modifier"): the FX
  row's K4 (PL_NAME[2][3]), global.c `pl_load_turn` / `pl_load_name`: BP1-BP16 only, each detent `pl_pre_load` of preset
  or scheme pl_ld - 1 into set2.pl / plx (its PICK kept), 0 OWN the copy `pl_ld_p` / `pl_ld_x` taken at the first LOAD on
  that pattern (`pl_ld_at`, RAM). RESET › BREAK PATTERNS (track.c RST_BPAT, after SPLITS): BP1-BP16 pl_blank. Scenario
  poly.
  BREAK TIME HALF (2 Dec 2026, FLEXOR: "le séquenceur de break suive son rythme, indépendamment du reste"): its
  place in the break's own 16ths, (steps_total - pat_org) >> 1 (dsp brk.c on_step's `pp`; on_step runs every other
  16th then: the odd steps were never heard), a STOP's fall and every step ROLL (`bl`, SEQ's too) in the break's 16ths;
  global.c pl_step_now and poly_frame the same; the drums keep the tempo's. Engine test (a kick on every odd step).
  HALF FAST, BREAK TIME's third (2 Dec 2026, FLEXOR: "remettre le fonctionnement original avant correction mais comme
  une option"): bk[BK_BHALF] 3 (bit 0 the half time: an older firmware reads HALF), the break as HALF but BRK SEQ, its
  rolls and STOP and a SEQ step's ROLL in the tempo's 16ths as before (brk_half_time(3), brk.c `p_bslow` 0; global.c
  `bt_mode`, `BT_NAME`, `bt_seq_half`, `bt_bpos` since DOUBLE): twice as fast, one step in two heard. Probe bhalf 0 / 1 / 3; scenario breaktime;
  engine test (the odd steps never heard).
  DOUBLE, BREAK TIME's fourth (13 Dec 2026, FLEXOR: "rajoute une 4eme option pour le break time : DOUBLE"): bk[BK_BHALF]
  2 (an older firmware reads NORMAL), turned after HALF FAST (global.c `BT_B` {0, 1, 3, 2}, BT_NAME's fourth, bt_mode 3);
  the break at twice the tempo: dsp brk.c `p_bdbl`, on_step a second time at the 16th's middle (`dbl_p`: to_next <=
  step_in_len, which is half the 16th then; `dbl_h` 1 during it, steps_total the same 16th's), each step's ratio x2 and
  gate half (`bpos` / `bfac`: BRK SEQ's place 2 x the 16th + dbl_h, the rolls, STOP, ON 5+13 in the break's own steps;
  SHRED's moves on the tempo's 16ths); the drums, the clock and the swing at the tempo; brk_sync and the keys' snap read
  the 16th as 2 x step_in_len; app.c loop_len16 16 (the break's loop one bar of the tempo), global.c `bt_bpos` (BRK SEQ's
  place in the UI), main.c break_poll's step half. Probe bhalf 2; scenarios breaktime (g_breaktime_double.wav), btmkey;
  engine test test_double_time (32-33 break steps a bar, none skipped).
- SEQ's tabs and BRK SEQ by pattern (3 Dec 2026, FLEXOR: "dans le séquenceur ... un onglet avec le séquenceur du kick
  synthétisé ... et le séquenceur de break comme dans break seq, tous superposés dans un seul onglet. avec un systeme de
  break patterns assignables a chaque pattern classique. Le haut de l'écran affiche désormais P0 + BP0. Colore le
  séquenceur de l'onglet full ... pareil pour les couleurs du séquenceur de break"; his pick "SEQ + BRK SEQ seulement mais
  tu supprime full et tu le remplace par drum que tu nommera full ... et tu met groove tout a la fin des onglets"; FULL's
  rule "une barre horizontale de deux lignes de pixels, la ligne du haut avec la couleur du drum du haut, et la ligne du
  bas avec la couleur de drum du bas"; CHAOS, CHAOS+, SHRED stay on HOME, FLEXOR: "on change pas le menu home pour
  l'instant"): PATTERN's tabs P1+BP1 BAR LANE FULL STEP BRK SEQ GROOVE (seq.c `pat_tab_pos` / `pat_tab_go` /
  seq_view_turn, SELECT on PG_SEQ, GROOVE and PL_PAGE; main.c draw_tabs: no PATTERN label, the long names when they fit,
  else the first in full and BSQ GRV); FULL the drums alone (seq.c brk_shown always 0: the grid never shows the
  break's rows, set.brkv kept for an older firmware; seq_view_set(1)), each drum in common.c `DR_COL` (moved from
  seq.c), two lines between two drums; BRK SEQ (PG_CHAOS chpg 3) PATTERN's: HOME_PG leaves it out, dom_name PATTERN, the
  SEQ LED, SEQ there goes HOME as on SEQ, home_pos / home_go / home_next six tabs (PERFORM GEN SPLIT CHAOS CHAOS+ SHRED);
  KICK+BRK (the pattern's kick lane over BRK SEQ's, `ui.plk`) in 0.9.117-0.9.118 only (4 Dec 2026, FLEXOR: "enlève le
  kick plus break seq ... on va garder juste le séquenceur de break dans la page SEQ"); then BRK SEQ itself back on
  HOME, its last tab (4 Dec 2026, FLEXOR: "remets le séquenceur de break ... dans le menu home ... tout à la fin"):
  PATTERN's tabs P1+BP1 BAR LANE FULL STEP GROOVE (seq.c PAT_TABS 5), HOME PERFORM GEN SPLIT CHAOS CHAOS+ SHRED BRK SEQ
  (main.c HOME_N 7, home_pos 6 = chpg 3; BEGINNER without SPLIT nor BRK SEQ), HOME_PG all of PG_CHAOS, SEQ there goes to
  SEQ, the HOME LED; the scenarios reach it with six HOME presses from PERFORM; BRK SEQ's K S H in
  DR_COL, L green, FX violet. set2.pbp[64] (1 + the BRK SEQ code, 0 none) each pattern's own: app.c `pl_assign` as one is
  picked (poly_preset_turn, poly_frame, MIX's COPY, drop_ppick_in), main.c `pbp_poll` each frame puts a pattern's back as
  it comes in (none: the one playing stays), `pbp_drop`: a pick for the drop goes on the pattern the drop brings; SEL +
  SEQ copies it (seq.c clip_pbp). GROOVE K1 SWING, K2 FOLLOW (BREAK ROWS gone). BEGINNER (FLEXOR: "le séquenceur de break n'est pas dans le mode
  débutant ... il n'a pas a y être"): no BRK SEQ tab (seq.c `pat_tab_ok`, draw_tabs six), the first tab P1
  alone. FULL's rules across the steps only (FLEXOR: "être de la taille des 16 steps du séquenceur suffit"). SETUP's K3
  MODE lit (FLEXOR: "insister visuellement sur l'endroit dans GLO où changer de mode de complexité (surligner)"): its
  line on C_HI (global.c), its foot card framed (main.c draw_foot, fc_ctx 3). Probe pbp; scenario seqbsq;
  brkview rewritten (FULL, GROOVE); the HOME and SEQ counts in poly reclayer dropppat domains seqfollow chaos chskey
  backup chaosplus stepbrk brkcore recounted. The VST: STEP its own view (lb_view 7), BRK SEQ its grid on
  HOME (lb_bseq), neither a SeqPanel.
- BRK SEQ's SELECT, the bar (4 Dec 2026, FLEXOR: "si je veux bosser sur les 4 bars ... obligé de défiler ... un
  raccourci"; his pick of four: SELECT): on PL_PAGE (EXPERT), SELECT moves the bar and keeps the lane (global.c
  `poly_bar_turn`: ui.plane lane * 4 + bar, round within the lane's own bars; on MIX the bar its page shows, pl_dbar); the
  tempo SEL + SELECT there as everywhere; HOME's other tabs keep SELECT the tempo. In the VST (LB_BIG) only the FM-1's own
  SELECT (lb_hw_sel) does it, the VST's tabs still HOME's tabs. The row ALGORITHM is on framed white, its letter filled
  (poly_strip). Scenario polybar.
- SHRED's EVERY OFF (5 Dec 2026, FLEXOR: "un paramètre OFF à every qui permette d'actionner la touche noire pour avoir
  accès aux paramètres mais sans déclencher le move"; he had first asked for a list of moves chained, then took it back
  for this): set2.bc[2] 7 (global.c BC_EV_OFF, `bc_ev_pos`: turned first, OFF BY KEY 1 BAR .. RANDOM; the engine and an
  older firmware read it as BY KEY), main.c's SHR press then says EVERY OFF and fires nothing; held, its K1 MOVE, K2
  EVERY as ever. Probe bcev; scenario brkcore. Then (FLEXOR: "ok pour lenght et where", of four ideas: LENGTH, WHERE,
  RATE, PITCH): K3 LENGTH AUTO / 1/4 / 1/2 / 1 BAR, K4 WHERE BAR END / BAR START / NEXT BEAT (global.c `BC_LEN_NAME`,
  `BC_WH_NAME`, `bc_lw`; set2.bc[3] bits 2-3, 4-5, 0 as ever), brk_bcore bits 24-25, 26-27; dsp brk.c bc_at: the move's
  first 16th `bc_from` (pattern-relative; forgotten when the pattern starts again), a place it may start BAR END's
  16 - L, BAR START's 0, NEXT BEAT's every beat (EVERY's bars at 0); a token `(i + (len - L % len) % len) % len` (cut
  to its end, or again ending on its end); AUTO at BAR END bit for bit as before. SHR held: K4 WHERE (K3 HOME's DRUM
  FLT). Probe bclw; scenario brkcore; engine test (LENGTH 1 BAR, BAR START, NEXT BEAT).
- BRK SEQ's view 16 / 32 (6 Dec 2026, FLEXOR: "la vue 16/32 de BRK SEQ dans SYSTEM › DISPLAY"; the 16 he had taken out
  the day before back as an option): DISPLAY's ALGORITHM (K1 VIEW's twin until then; main.c glo_algo), set2.ptest[6]
  app.c `PLV_TAG` 0xE0 | 1 16 (`pl_v16`; untagged 32, the start; RESET SCREEN 32); global.c poly_strip's one bar of 16
  across the screen (the row framed white, as before 5 Dec 2026), poly_row_turn MIX after each bar; draw_hset's line
  ALGORITHM: BRK SEQ n STEPS (SELECT: SYSTEM'S PARTS out for it). Probe plv16; scenario plview.
- The header's BRK SEQ pattern (7 Dec 2026, FLEXOR: "à côté de P1 ... BP avec le nom du pattern de break ... pas en mode
  débutant"): screen.c draw_head after P1, EXPERT only, pl_name of pl_next (amber, ">") or set2.pl_cur (grey heard, dim
  off or empty), cut to the room left of the level meter (3 px clear); main.c redraws RG_HEAD when pl_cur / pl_next /
  poly_heard change (by pbp_poll). Scenario hdrbp.
- A preset copied, a preset changed by hand (24 Dec 2026): MIX K4 COPY of a BRK SEQ preset keeps the PICK it is heard
  with (a preset's PICK is set2.plpk, one for them all; ui/global.c poly_turn reads it before and writes it into the
  copy: AMEN heard on FOLLOW was copied as FIRST). What a hand changes on a preset isn't saved: said once, after the
  first edit, the header free (PRESET EDITS NOT SAVED / KEEP THEM: MIX, K4 COPY, 3 s), again after a preset loaded
  afresh; not for PICK (saved), CLEAR, nor in BEGINNER (no such row there). Scenario brkcopy.
- **BRK SEQ on its door** (24 Dec 2026, branch `next`; ui/global.c `PL_DOOR`; what is older than this in this file and says otherwise is history):
  - **ALGORITHM the rows** (`poly_row_turn`: K S H L FX of the left bar, of the right one, MIX, then bars 3-4), SELECT the tabs as on every page: the bar on
    SELECT of 4 Dec 2026 is gone ("SELECT walks the tabs, ALGORITHM what is under them", FLEXOR's rule 8 of 24 Dec); `poly_bar_turn` stays for the Studio.
    SEL + HOME 32 or 16 steps (`pl_view`, set2.ptest[6] bit 0). MIX's white keys do nothing. MIX comes first when ALGORITHM is turned left from K.
  - **THE BREAK** (`PL_THEBREAK` 0xFE, first on PRESETS' wheel, left of BP1; `pl_place` / `pl_at` a place on that wheel and back): the break as it was recorded, no BRK SEQ, while this
    pattern is in. A run-time flag (app.c `pl_bare`), never set2.pl_off (the BSQ key's switch, saved). Saved as set2.pbp[p] = 0xFF, which 0.9.138 reads as
    SAME; `pl_own_get` / `pl_own_put` alone read and write that byte, `pl_in()` says what is in (THE BREAK, else pl_cur), `pl_set(c)` puts a pick in.
    A pattern whose own is SAME keeps what plays, the bare break too; a name wakes BRK SEQ, or the BSQ key (`pl_key`): the BP of before, again THE BREAK; the
    pattern's own byte isn't touched by the key. REC + ALGORITHM, off the page, walks the wheel without THE BREAK: from it, right is BP1, left the wheel's end.
    It isn't a place of a BRK CHAIN. The header has it dim in BRK SEQ's place. SEQ's P row and DROP's AFTER say it by name too.
    SAVE on a pattern that says SAME while the bare break goes on there: noted in set2.pl_off's bit 1 (`sw_put`), read at the power-on alone (`pl_load`), or
    BRK SEQ would have come back by itself; an older firmware reads bit 0 only.
  - **On THE BREAK every knob is refused** (grey: nothing there to turn) but the FX row's EFFECT: WRITE A STEP FIRST. A step pressed: the break's own hits, that step changed, go on as the first
    empty BP (KEPT AS BP1 / THE BREAK), which is the pattern's own then. None empty: NOT KEPT / CLEAR A BP FIRST, nothing changes. On an empty BP, VARY GAPS PICK
    turn since 25 Dec 2026 (`poly_wait`: they are the BP's own bytes, turning them starts nothing and leaves it empty; NOT HEARD: THIS BP IS EMPTY), as LENGTH RATE HITS did; ROTATE on a row without steps is
    refused (WRITE A STEP FIRST; PATTERN's drums' rows and KICK KEYS' the same).
  - **The page's knobs leave the BSQ key's switch alone** (25 Dec 2026, FLEXOR's "de pouvoir les bouger", the plan's "a turn never switches anything on"): held off by its key, the value moves and the header says NOT HEARD: OFF BY
    THE BSQ KEY; CHAOS's page the same with CHS. Where no key of the layout does it, a turn puts it back on, or nothing would. A step written, PRESETS, a copy, a clear still wake it, and so does the key itself held with its
    own knobs (BSQ, CHS, PLY, MOD), as on 0.9.138.
  - **LOAD and COPY's knob are out** (the FX row's K4, MIX's K4 to the right; K4's `pl_load_turn`, the message PRESET EDITS NOT SAVED with them). A ready one
    touched goes on as the first empty BP by itself (`pl_keep`: KEPT AS BP3 / AMEN, its PICK with it; said for 1.3 s while the knob goes on turning,
    `pl_kept`), and the pattern has it; not for PICK (one for them all, saved), nor CLEAR (PRESET BACK). MIX K4 is CLEAR alone, five detents left.
  - **SEL + ARP** (`pl_copy`): the BP shown copied (its number is kept, read as it is pasted), on another BP pasted, steps, FX row and PICK; a ready one or THE
    BREAK is written into the first empty BP. **SEL + REC** (`pl_clear`): the sixteen steps of the row and bar in hand emptied; the same press within 4 s
    puts them back, if nothing was written since; on MIX: THIS BP: K4, LEFT.
  - The state beside the name: ON, EMPTY, AS RECORDED (THE BREAK), OFF BY THE BSQ KEY.
  - B1 is nine to the left of BP1 since THE BREAK is on the wheel (eight before): the walks of the scenarios.
  - Scenarios thebreak (the BSQ key over it, SAME and a name, a build, SAVE and a restart, CLEAR, SEL + ARP, SEL + REC), poly, brkcopy, plview, polybar,
    bchclock, bchrestart, pbpdrop, brkview. Probes ppat (254 THE BREAK), pbp (255).
- **The SHR key held** (24 Dec 2026, TEST 1 played as an owner of 0.9.137): its K4 said WHERE and turned EVERY, since SHRED's page had left the start tree: a
  WHERE saved on 0.9.137 played, but was neither read nor turned. Now FILL, EVERY, LANDS (SPEC 3.3's words; `chaos_value` / `chaos_turn` 5, `BC_WH_NAME`,
  `bc_wh`: evo/b0's `bc_lw(3)`), and pressed with nothing to play it says so in the foot, once a press (held.c `pad_mute_why`: NO FILL PICKED: K1 / EVERY
  IS OFF: K2), in place of NO MOVE, HOME > SHRED: K2, a page that is no more. SHUFFLE, the first fill of the list, comes with the key as the others do (it
  took it for no move at all). SHRED as saved on 0.9.137, every move with seven settings of EVERY, LENGTH and WHERE, the key pressed once: 63 of 63 the same
  samples. LENGTH's knob is S5's (CHAOS, part FILL). Scenario shrheld.
- **HOME, CHAOS, one tab in three parts** (24 Dec 2026, the next LOAF BREAKER, S5; SPEC 2.1), CHAOS, CHAOS+ and SHRED in one: ALGORITHM goes HOW MUCH (CHAOS, TWIST, ROLLS, SEED),
  WHERE (EVOLVE, TARGET, WHERE), FILL (FILL, EVERY, LENGTH, LANDS); a fourth, GENERATOR, only while a save has it (`ch_here`: CMPLX or FILL above 0; both at 0 it
  leaves at the next part, never under the hand). The door `CH_DOOR`, the settings by name (`CHK_*`, one table each: `CH_NAME`, `CH_LIST`, `CH_TOP`, `chk_at`), ui/global.c.
  - TWIST is CHAOS+'s COLOR, FILL is SHRED's MOVE, LANDS its WHERE. TEST 1 had CHAOS ROLLS FILL SEED on one page.
  - **What isn't heard** (`ch_wait`, read out of brk.c `ch_apply`; they turn and say so since 25 Dec 2026: NOT HEARD: CHAOS IS OFF: HOW MUCH, K1, FILL IS OFF: K1, OFF BY THE CHS KEY; ui.md, *A knob turns*): TWIST needs CHAOS above
    0; SEED, EVOLVE, TARGET need CHAOS or ROLLS, or SHUFFLE as the fill (its order is SEED's); WHERE those, or a style's MATH; EVERY, LENGTH, LANDS a FILL. SHUFFLE needs nobody: it is always a whole bar, at the
    bar, so LENGTH and LANDS are refused with it (grey: SHUFFLE IS A WHOLE BAR), on the page and under the SHR key held.
    A new FM-1 has CHAOS at 40 % with its key's switch off (factory.c `fact_chaos`): CHAOS turned there moves, and says OFF BY THE CHS KEY, until CHS is pressed.
  - **SHUFFLE is the same every loop**, not a surprise: the same throw of the dice as CHAOS, so SEED changes it (heard: bar k against bar k + 2 as alike as the bare loop's).
  - MATH and SHIFT have no knob: the styles ODD METER, GLITCH, FILLS, ODD 7, ODD 3 bring them. CHAOS turned to OFF puts them out too, or an odd meter would have been left
    playing with everything at OFF. While it plays the page says so where ON stands: ODD 5, ON (MATH's number: an older save may have it alone, with CHAOS at OFF; one click left
    there puts it out). PRINT is gone.
  - The line under the tabs: PRESETS: the style picked last, ON / OFF / OFF BY THE CHS KEY; on FILL when it comes: COMES: EVERY 4 BARS, COMES: THE SHR KEY, or NEVER: K2, where EVERY is OFF, or
    BY KEY with SHR on no black key (the three layers looked at).
  - TEST 3 played as a stranger (25 Dec 2026): OFF BY THE CHS KEY was in C_DIM, the darkest grey, nobody read it: C_GRAY, as FX's and SPLIT's off lines. TWIST turned changed
    no letter: a hit it pitches or cuts is lit too now, with + or - under it (`ch_draw`). Scenario stranger3, a new FM-1 from its power-on.
  - The GENERATOR breaks its rules one loop in four, not one bar (brk.c's `bar` counts loops): every FM-1 plays it so since the first day, FILL 50 as it came.
  - Scenarios chaos, chaosplus, brkcore (rewritten), chaoswhere, genpart (new). Host probes chmv chmv1 chmvk chsum (what CHAOS changes of the loop), gen0 .. gen3.
- **YOURS on CHAOS's PRESETS** (25 Dec 2026, TEST 3 played by hand on FLEXOR's save: CHAOS 30, TWIST BOTH, SNARES, 2 LOOPS): one detent of PRESETS wrote a style over what the knobs had made, for good (AUTO SAVE on), where FX, SPACE and the kick give
  theirs back. What is in use and is no style's (`ch_yours`: the nine bytes against CH_STYLE's) is kept in RAM as PRESETS leaves it (`ch_own`), just after the style it came from: a detent right the next style as before, a detent left that style as it comes,
  and yours again from either side; CHAOS OFF is kept so too: a style by mistake, one detent back. The page says PRESETS: YOURS while it plays. Forgotten at a power-off, a restore, RESET (`ch_load`). Scenario chaosyours.
