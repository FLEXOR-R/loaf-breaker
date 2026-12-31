# SEQ, patterns, STEP, the drop and its build, chains

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **THE KICK A DROP BRINGS STAYS** (31 Dec 2026, VERSION 46; FLEXOR: "parfois après un drop, quand j'appuie sur play pause, ça change le kick que le drop avait mis, et il faut pas que ce soit le cas. Si un kick a été induit par un drop, il faut que ce
  kick reste. Enfin, qu'il reste jusqu'à ce qu'il soit changé"). Two causes: a STOP took VARY off (`vary_in(0)`, decided in VERSION 43, over now: it only gives a build's draws back); a chain stopped goes back to its first pattern, whose own KICK came over the drop's (`drop_kk`, set by
  drop_word when AFTER, a hand or VARY made the kick; `chain_stop_poll` then sets `drop_left`). VARY PITCH and VARY SOUND both turned OFF: the kick as it was made (`dp_put`). Left as they were: a KICK of the pattern's own, brought by a drop on SAME, goes with its pattern when a chain stops; a chain's
  next pattern brings its own; a BUILD KICK, stopped in its build, gives back the drop's kick without its VARY; so does KICK › LEVEL's listening. 120 random drops, STOP and PLAY three times: scenarios dropbank, dropckick.
- **DROP: WHAT IS LIT MAY COME** (30 Dec 2026, VERSION 45; FLEXOR, after playing 44: "pour les drops, c'est bien, il y a une bonne base, mais il y a des paramètres qui servent pas forcément ou qui sont pas super utiles dans la construction
  des drops. [...] pouvoir mettre un mode aléatoire, c'est bien, mais ce serait encore mieux de pouvoir choisir exactement tout ce qui est en rotation avec un mode aléatoire, mais des choses choisies comme par exemple pour les kicks. [...] pousse le
  concept encore plus loin [...] et fais un drop mode overhaul en gardant le corps"). Three plans drawn and played in the simulator, three judges; the one kept has one rule for everything. It replaces what the next entry says of BANK, VARY, RANDOM and GAP KEEPS.
  - *Five parts, 20 cards for 23* (ALGORITHM): BUILD (BARS ROLL SWEEP GAP), AFTER (PATTERN KICK BREAK CRASH), SOUND (RISER, BUILD KICK, VARY PITCH, VARY SOUND), EFFECT (EFFECT LENGTH IN GAP ENTRY), ROTATION (LIST, the box, ROTATION, ORDER).
  - *The rule*: ten lists (L_*, ui/drop2.c), each a row of boxes, a mask in the drop. One box lit: always that one, and the card's wheel picks it as before. Several: a draw among those alone; the wheel's last place, RANDOM 4 / IN TURN 4 / AGAIN (the ORDER's word, how many).
    There is no RANDOM to switch on: a second box put IN on ROTATION is what makes it. Leaving the last place keeps the set. NONE, SAME, ALL, NOTHING are what is lit when nothing else is: the first thing put in takes their place, the last taken out brings them back; ROLL, SWEEP, DROPS have none:
    their last one stays (ONE STAYS IN). A pattern nobody wrote refuses (EMPTY PATTERN).
  - *ORDER*, one for the whole drop: RANDOM is a bag (each once before one comes twice, never the one playing), IN TURN the boxes' order, AGAIN what came last. DROPS (which of the eight SEL + ENV plays, drawn at the press) has its own. PRESETS past DROP 8 is that rotation; a hand on PRESETS wins; a chain's THEN DROP draws among the DROPS too, once a drop (`th_got`).
    "Never the one that came last" holds for PATTERN, KICK, BREAK and for a list of more than two boxes: two rolls, two effects, a FAKE or none would only alternate.
  - *A set never touched* (`rt_set`): ROLL its five of 1.0.1 (the nine when the break rolled by chance), SWEEP 3, GAP 1/16 to 1/2 BAR, PATTERN the written ones, KICK VERSION 43's bank or all twenty, BREAK all, EFFECT twelve (0x87D5E: without DUB, RISE, CRUSH, the softest three; VERSION 44's RANDOM had them), ENTRY its five. Nobody's saved drop changes its sound: 332 scenarios of 337 the same sample for sample as VERSION 44,
    four of the others under an outside clock (they differ between two runs of 44 too).
  - *Kept*: `dx.rt[9]` (drop_rt_t, 56 B each, OBJ_DX's end: 1,344 -> 1,848 B): m[10] the masks (0: never touched), last[10] what came last, ord (bits 0-1 the ORDER), dv[4] VARY's last draw. The loader clears `rt` on a shorter save, `dp` too on 1.0.1's. `un_swap` moves the BREAK lists' bits with the player's own breaks. The bag itself isn't saved. A list whose every box is gone (breaks taken out, patterns cleared) plays SAME; the patterns of another group stay in, unseen.
    An older firmware reads ROLL's KICK CLIMB (6) as RANDOM, GAP's 6 as NONE, KICK's 21 as SAME.
  - *New sounds*: KICK CLIMB (the kick roll's hits up to an octave higher at the drop: `kh_put`'s pitch follows b_steps / build_len; the low centroid goes 108 to 159 Hz where KICK ROLL stays at 130), RISER to 400 % (a byte to 200), the FAKE as four of IN GAP's boxes. ENTRY's KICK with no kick in the pattern's first bar plays as ALL (`in_kick`): a drop never lands in silence.
  - *What left as a card and what replaces it*: BREAK in BUILD -> ROLL's SNARE+BRK, KICK+BRK, ALL ROLL, BRK ROLLS (ROLLS 1/2 and 1/4 can't be picked any more, a drop that has them plays them until ROLL is turned); FAKE DROP and GAP KEEPS -> IN GAP; BANK -> ROTATION; VARY's LENGTH DRIVE TONE -> VARY SOUND (the three together; it shows the largest saved, a turn sets all three).
  - *`LB_DP2` is gone*: one DROP for everybody. Host commands: `lits L N`, `kbar P BITS`, `old_save 2` (as VERSION 44), `drop_byte I V`. Scenarios droplit, dropread, drophand, dropstop, dropsturn, dropckick, droponly, dropentry, dropbank, dropedges, dropold. A scenario that went to a drop's knob by its part's number (`turnall DROP 1`) starts at 0 now.
  - *SEL + REC on ROTATION* (`dp_clear`; the BLACK: REC three times): the box in hand alone, the same press again: those that were lit back, as they were (the mask itself: a list nobody chose for still takes what comes later). SEL's card says CLEAR THIS ALL BUT THIS.
  - *Read by five readers, one more for the room* (31 Dec 2026: some forty findings, about 2,000 drops played by chance: all land right, none silent, the peak 0.957; the render's time as VERSION 44's). What it taught: what the header, the cards and the picture say of a build
    comes from what was drawn for it (`b_say[]`), not from the last draw kept; the DROP changed by a hand in a build gives the first one's KICK and BREAK their turn back, not what plays, its roll and effect (`rt_io`: rt_was[0] the row of the DROP asked, whole, for a STOP; [1] the KICK and BREAK of the one in hand); a kick or a break picked by a hand is what the picture says and what AGAIN brings;
    a chain's DROP drawn a bar ahead is drawn again if it is no longer lit, and a STOP gives it back; ENTRY's KICK looks at KIL, LEVELS and the second bar too (`in_kick`, `in_left`), its BRK at what is left without the kick (`in_rest`); a chain's drop starts on the DROP's own kick, varied, not on its pattern's, which came back over it on the last 16th (scene_poll, `drop_kearly`; so since THEN › DROP); a VARY kept by AGAIN is drawn again once its knob no longer fits it;
    out of a RISER over 200 % with no SWEEP nor GAP the last limiter held the drop's first kick 3 dB down: it forgets the noise there (`lim_at`; measured: the same level as without a RISER, to 0.1 dB); a turn of K3 that changes nothing writes nothing.
    DUB held by a build is 8 to 14 dB under the sound over ALL OF IT, hardly there over 1/2 BAR: it wants a long LENGTH.
  - *Room*: `dp2()`, `dm11()`, one row of words (`WORD`, `W_AT`), `rt_now` and `rt_draw` one function, the cards' bytes by a table: 1,016 B less, the same sound and screen. The BLACK as it goes out: 581,324 B of 581,564, 240 left: the next thing of any size needs room made first.
  - *The VST's BREAK list* (31 Dec 2026, asked by the VST's session, `LB_BIG` alone; the FM-1's code is the same to the byte, preprocessed): its library has more breaks than a list has boxes, so `kfxm.rtb[29]` says which break each box after
    SAME and NEXT is, `kfxm.rtd` which ones an untouched list draws; the VST's core fills both (`rt_bigs`, `rt_place`, `rt_bit`, `rt_all`, `un_swap`, drop_word). On the FM-1 a box is the break of its number: a save that goes from one to the other has its BREAK
    bits (`dx.rt[].m[RT_BRK]`, `last`) to translate, the VST's affair.
  - *Left, to offer only if it is asked*: the next drop shown and dealt again before SEL + ENV (524 B); ENTRY in half time; triplet rolls. The Studio shows BUILD, AFTER, SOUND; EFFECT and ROTATION are the FM-1's alone.
- **DROP HAS SIX PARTS: EFFECT, BANK AND VARY** (29 Dec 2026, VERSION 43; FLEXOR: "cherche aussi une bonne façon d'améliorer le système de drop. je veux pouvoir régler des paramètres aléatoires ou mettre plusieurs kicks possibles dans une
  banque pour avoir des kicks nouveaux mais choisis a chaque drop, il faudrait intégrer ça de façon digeste, garder le coeur mais tout améliorer et pousser plus loin. aussi les effets et les possibilités des drops, inspire toi de ce qui se fait
  déjà et garde l'ame du firmware dans le mélange entre accessibilité et power tool"). ui/drop2.c (included twice by track.c: what a drop draws, then the pages), `LB_DP2` (= LB_KM2). The three parts of before are where they were, all new things off:
  a drop nobody touched sounds the same, sample for sample.
  - *Kept*: `dx.dp[8][9]` (OBJ_DX's end, a save before it: 0): [0] EFFECT (0 none, 1-5 `DF_PAD`: VINYL REVERSE HALF FREEZE DUB, 6-21 ARP's sixteen, 22 RANDOM), [1] LENGTH bits 0-2, FAKE 3-4, ENTRY 5-7, [2..4] the bank's twenty bits (0: all twenty), bit 23
    IN TURN, [5..8] VARY's PITCH LENGTH DRIVE TONE. In the old bytes: AFTER › KICK's BANK is `drop_accel` tag | 21 (`AKICK_BANK`; an older firmware reads SAME), BREAK's RANDOM `drop_brk` 0xFE, PATTERN's on `dm[11]` (below), GAP's 6, the build's BREAK 13.
  - *Drawn* by `drop_draw` as the drop is asked for (`drop_start_k`), so all that came ahead still does: `drop_akick()` says the bank's kick (`bank_k`), the header names it (BUILD 40% > KICK 7), a hand's pick in the build wins. RANDOM in the bank
    is a bag: all of them once before one twice, never the one playing.
  - *VARY* (`kick_vary`, app.c): laid over the kick in `kick_now`, never in set.kick nor its memory; from half to all of what the knob says, up or down, so each drop is heard as another; PITCH is a factor on its hits (`dv_pm`, 100 %: 5 semitones). In with
    the drop's kick (`vary_in`), gone when another kick comes by a hand (at STOP too until VERSION 46, below).
  - *EFFECT* (render): `brk_pads_also`, `ovl_also`: held beside the fingers, `b_fxl` 16ths up to the GAP's start; the engine lets go of the pads on the rewind's own sample, so the drop's first slice is whole (REVERSE, HALF: from the drop on the same
    samples as without). VINYL and the sweeps (DIVE, RISE) take the LENGTH, not their own settings; in a build VINYL lowers the roll, it doesn't bring the pattern's kicks back.
  - *FAKE DROP*: the GAP's first half (a beat at most) is a kick, the crash, the break open, sweep and effect over (`b_fkd`); then its silence. *ENTRY*: `b_in`, `in_left`: from the drop the kick alone (the break out as KILL BREAK's CUT, a hair ahead of the step; the
    drums quiet) or all but the kick, 16 or 32 16ths.
  - *Read again by five reviewers, each finding tried by another* (30 Dec 2026, VERSION 44: 22 faults with the repairs read again, all in 43's new things but one). What it taught:
    the build's pads are let go of when the app says so (`brk_pads_also`'s end: the drop, its GAP, its FAKE), not at any rewind (a chain changes its pattern in the middle of a
    build); FREEZE let go takes the voice's loop, so HALF SPEED still held must take its own again (`pads_changed`; two fingers did it too: the break stayed silent); a sweep a finger
    holds keeps its own SWEEP, only the build's own takes the LENGTH; what rings under the GAP's silence comes back at the drop (ENTRY BREAK: `kick_gone` in its last block); the
    drop's kick, brought in ahead, waits for the end of the FAKE; AUTO GAIN never measures a varied kick (`dv_k` in its `bad`); a kick put in the same slot (`ag_came`) ends
    VARY; BANK and BREAK RANDOM are drawn too when AFTER or the DROP in hand changes while it builds (`drop_late`); a STOP before the drop gives its turn back; a FAKE in 1/16 makes the
    GAP 1/8; PAN held by the build is never louder than the sound (its +6 dB held the limiter down on the drop's first kick).
    "The next 16th in the next block" (`nx16`) counts SWING: the 16th before a beat is the pair's short one.
    PATTERN's RANDOM is kept as SAME and bit 3 of `dm[11]` (`drop_prnd`; 0xFE, VERSION 43's, still read): 1.0.1 read 0xFE as P62. Scenario dropedges.
    Left as they are: ENTRY BREAK with GAP NONE lets the last kick ring out; DUB in a build is as soft as under a finger (its MIX, ARP › KEYS).
  - Not done, to offer if it is asked: BARS and GAP KEEPS by chance, a varied kick kept into a memory. The Studio's DROP panel shows the first three parts.
  - A new FM-1's DROP 8 (and RESET's) is by chance: ROLL, BREAK, GAP, SWEEP, EFFECT 1/2 BAR, KICK BANK of all twenty. Room: 4.4 KB of flash, 230 B of SRAM (the BLACK, VERSION 44: about 579,100 B of 581,564, 2.4 KB left: something has to be made smaller before the next big thing). Scenarios dropbank, dropold (a save of 1.0.1: `old_save 1`), dropsfresh, dropscustom.
    A scenario that turned ALGORITHM past SOUND to come back to BUILD now lands on EFFECT: turn it back (gapkeep, stage, doors).
- **PLAY BEGINS WITH 1:2** (28 Dec 2026, everybody): `pat_cycle` is 0 at PLAY and HOME + PLAY (`brk_play_n`), where it went on from the power-on: one PLAY in two began without the step. What it counts stays
  four bars (64 16ths) whatever the pattern's length, so a 32-step pattern plays twice with it, twice without: saved patterns would play otherwise; FLEXOR's to say. The manual says it. Scenario onetwo.
- **TRACKS STAY OUT** (26 Dec 2026; FLEXOR asked what they would cost so that nobody loses a song: 3,044 B measured for the playing alone, about 4 KB with a way to pick and start them, 7 to 8 KB with their editor, of 9,496 free; then: "on va laisser
  tomber l'onglet tracks pour le profit du nouveau truc"). A save's songs stay in it, unread; their patterns play. Not to propose again.
- **ON AN INSTRUMENT'S TAB EACH LINE IS WRITTEN BY ITSELF** (26 Dec 2026, VERSION 13; FLEXOR, on an empty FM-1: "des fois quand je mets 4 steps sur un étage, ça me met 4 steps sur l'étage juste en dessous aussi"): HITS, BEAT, a step, SEL + REC write the bar in hand
  alone there (`sl_put_on`, `sv_one()`), stopped or playing. *A bar written goes on*, and an empty row written whole while it plays, are PATTERN's alone, where one bar is in sight. One exception, the tutorial's step TURN K1 UP TO 4 / A KICK ON EACH BEAT (`tut_beat`): it fills every line, or the
  kick would play every other bar (a new pattern's rows are 32 steps, FLEXOR's choice of 0.9.32). Scenarios bargoes (its end), tutorial.
- **SEQ HAS A TAB AN INSTRUMENT** (26 Dec 2026, VERSION 12; FLEXOR: "si j'ai des nombres de steps qui ne sont pas égaux sur le kick, le snare, le hi-hat, etc., il est difficile de s'y retrouver ... un autre sous-menu dans
  lequel il y ait les catégories d'instruments seuls"): PATTERN KICK SNARE HAT CLAP BREAK KICK KEYS. `ui.seqv` SV_ONE (8) .. 12, `sv_one()` 1 + DR_*, 5 the break; page.c R_SQ + 1 .. 5 (a scenario says `go SQ_KICK`,
  `at SQ_HAT`). `sv_one_picture`: that instrument's bars one under the other, as large as there are few; ALGORITHM its bars alone; keys, knobs, a step held, copy, clear as on PATTERN (`sv_rows()` is "a page of the pattern's
  rows": test that, never `== SV_BAR`: the keys wrote nothing there until scenario seqtabs said so). Playing, the bar in hand stays (PATTERN follows). The CUSTOMs without drums: PATTERN, KICK KEYS.
  PATTERN's own ALGORITHM goes **a bar at a time** (`sq_next`): P, then BRK K SN HH CP of bar 1, then of bar 2 for those that have one: the snare is one click from the kick whatever the kick's length.
- **SEQ is one page, PATTERN, and KICK KEYS beside it** (24 Dec 2026, the next LOAF BREAKER, step S1c, branch `next`; FLEXOR, 19 Dec: "Algorithme pour les
  onglets du bas"; "rester sur une seule ligne"). seq.c's SQ_DOOR and KQ_DOOR (ui/page.h's doors): SELECT, or SEQ again, the two tabs. What is said below of BAR,
  LANE, FULL, GROOVE, STEP, of SEQ held + a key, K1, REC is what was before.
  PATTERN: ui.seqv SV_SCENE (5) the P row in hand, else SV_BAR (1) and ui.seq_lane the row (SL_*); it opens on the first drum's bar 1 (`sq_in`). ALGORITHM
  (`sq_algo`) P, BRK 1-16, 17-32, each drum's bars, round. The picture `sv_bar_picture`: `sv_scene_line` (the P row in words; all on SAME: "SAME: THE SOUND YOU
  HAVE STAYS"), the four bars' map, `sv_brk_row` (a slice its number, a REST the line of the slice that rings on through it, empty without one or with GATE
  down, LOOP a dot: STEP's picture kept, a REST and a LOOP looked the same), the drums (`sv_cell`); on the CUSTOMs, whose one drum is the kick, its four bars
  instead (1-16 .. 49-64, those a shorter LENGTH plays again dim): what LANE gave them. LANE's and FULL's pictures stay in the source, compiled out (MS_NOLANE, MS_NOFULL).
  - THE P ROW, what a pattern brings with it: `scene_get` / `scene_in` / `scene_put` on kfxm.sck (0 SAME, 1-20), kfxm.scb (0, 1 + the break's saved number),
    the pattern's BRK SEQ (`pl_own_get` / `pl_set`, set2.pbp; PL_SAME, PL_THEBREAK); K4 SWING, one for all ("ALL"). A knob's left end is SAME; the breaks in
    the player's order; a break is asked as ALGORITHM asks it (at rest, playing: the loop's end), a BRK SEQ pattern comes at the bar's end and ends a BRK CHAIN.
    A PATTERN PICKED SAYS WHAT IT BRINGS, ONCE, WITH ITS NUMBER (seq.c `pat_said`; the plan's 2.0): "P2 KICK 9, AMEN19 172", "NEXT P2 .." playing, "PATTERN 2"
    when it has nothing of its own; the Studio's pick too. `msg_keep` (common.c) keeps app_say quiet while its kick and its break come in (scene.c, break_poll):
    each said its own name over the pattern's number, over PASTED, UNDO, CHAIN. A name for a pattern will go there and on the P row.
  - The rows' knobs, the same on every drum: HITS, ROTATE (`seq_rotate`, the row's every bar, its steps' settings with it), BEAT (`LANE_BEAT`: 4X4, 5+13,
    OFFBEAT; left CLEAR), LENGTH. The drum's SOUND left the row: EDIT opens the drum, the kick is P's K1. The break's rows: SLICE (REST LOOP 1-16) PITCH ROLL
    REVERSE; a step's HITS X2-X4 of before still play, shown left of OFF until turned.
  - A BAR WRITTEN GOES ON (`sl_put_on`): HITS, BEAT, a step pressed, SEL + REC write the bar and those after it for as long as they are the same as it was;
    the map frames the bars just written, white, 0.7 s (`put_bars`). Never `sl_set`: the Studio, the live record. A held step's settings, a paste: their bar alone.
  - SEVERAL STEPS HELD: `note_keys` (16 bits, `note_at` the pattern and the row they are of: `sq_held` empties them when either changes), ui.note_key the last
    pressed, its values on the cards; `step_knob` moves its value and gives it to all; as they come up they toggle unless a knob was turned meanwhile.
  - REC, stopped, on a break's row: STEP's heir. `step_entry`; `step_write` at `rec_step` (from the step in hand), then the next, the row following; the last
    black key a REST; OCT+ OCT- a step on, back (`rec_move`: NEXT STEP, STEP BACK); a white key still held: the four cards its step's (`step_tgt`, `brk_at`).
    A slice written is plain: the PITCH, ROLL and REVERSE of what was there go. ALGORITHM, from any row, and a step picked while it plays move the writing there.
    The foot says once a record what STEP's page said: LAST BLACK KEY: A REST; playing, STOP TO WRITE STEP BY STEP (`sq_lit`).
    The CUSTOMs too since TEST 2 (24 Dec 2026; TEST 1 had left them no way in, REC tapped doing nothing there by FLEXOR's own wish of 27 Nov): `step_row` (a row of
    the BREAK in hand, stopped) is the one place where REC tapped records there, `step_entry` = REC on and `step_row`. The foot says REC: STEP BY STEP once as such a
    row comes in hand, or as it stops with it in hand. PLAY, another row, another page end it for good (main.c input, a line under THE ONE RULE), so nothing
    is ever recorded elsewhere. On both builds: two taps lock REC's layer and leave the writing as it was, at its step; with SEL or REC held the last black key
    does that layer's function when it has one, a REST else (it wrote a REST under the strip's other name). Scenarios steprec (both lists), reccustom (theirs).
  - SEL + ARP: `bar_copy_paste`, `clip_bar` (the bar itself, 16 steps with their ROLL CHANCE NUDGE and note; a run-time clip): onto a bar of the same kind of any
    pattern; a kick's onto a key of KICK KEYS (`kq_copy`); one clip with the bank's: the last copied. On P: SEL + SEQ COPIES A PATTERN. SEL + SEQ `pat_copy_paste`
    takes the scene with it, `undo_mark` / `undo_pattern` hold it too (a pattern whole: `pat_whole_t`, `pat_take`, `pat_give`; before, a paste forgot the kick
    and the break). Both make heard only what they change on the P row (`scene_put`): a kick taken by hand since stays when a bar's HITS are undone.
    A paste has its own mark (UNDO_PASTE; it shared the clear's: SEL + REC within 1.5 s of it was one change with it, SEL + SAVE took both back).
    SEL + SAVE takes the last change back and puts it in again: the message says which, UNDO or REDO (24 Dec 2026, TEST 1: UNDO both times; `undo_say(bit, n)`,
    `undo_re` bit 0 a pattern's, bit 1 KICK KEYS'; a new change, `undo_mark` / `kk_mark`, clears its own bit). A paste of a BRK SEQ pattern
    is not in it (NOTHING YET), and a change of group drops it.
    SEL + REC empties the bar in hand and the bars after it that were the same, and names them all: CLEARED KICK 1-64 (it said the first alone). Scenarios bargoes, barcopy.
  - PRESETS stops on a pattern that has only a KICK, a BREAK or a BRK SEQ of its own (`pat_wrote`). FOLLOW has no knob left: ON, a save that holds it OFF is
    respected (bk[BK_SEQ] bit 0; `follow 0` in a scenario).
  - Repaired on the way: SEQ held + K1 on a break's row turned the fourth byte of its steps, the drums' lengths and bars 3-4 (0.9.138 has it still); a step
    of the break written with REC took the key's own settings' knobs first (keys.c `key_tuned`); the Studio's UNDO undid the page the FM-1 showed, a pattern
    now whatever it shows (studio.c op 6, `undo_pattern`).
  - In the scenarios: `go P`, `go BRK1`, `go K2` .., `expect row, held, put, skick, sbrk, bar_K1, note_5, open_5, roll_K5, chance_K5, nudge_K5, slice_5, pitch_5,
    sroll_5, rev_5` (`sq_cmd`, `sq_probe`). scenerow, bargoes, stepsheld, barcopy, stepheir; seqview, seqbsq, seqfollow, seqtools, stepbrk, drumrec, seq,
    lanes, kick64 walked again.
  - Left as it is: a snare's, a hat's, a clap's steps 33-64 share the ROLL CHANCE NUDGE of 1-32 (no room in the saves): a bar pasted on bar 3 gives them to bar 1
    too. LENGTH 32 to 64 shows bars 3-4 as they were, not a copy of 1-2.
- Patterns (10 Nov 2026, 0.197): 64, four groups of 16 (`NGRP`, `NPAT_ALL`); the group in RAM is pats.p/kn/hits and
  steps.b (`set.pgrp`; `set.pattern` its slot; `pat_cur()` 0..63; `pat_go()` brings one in). Each group has its own
  objects (OBJ_PG0/KG0/SG0 + g; NG0's first is KICK 11-20 since 0.9.2, the others unused); SAVE (`store_all`) writes 11 (with OBJ_KLAB, OBJ_KMEM2, OBJ_KFXM, OBJ_DX, OBJ_KX2 since 0.9.45). Every drum 16, 32 or 64 steps (0.9.30, FLEXOR): the snare's, hat's, clap's bars 3-4 of all four groups in `dx` (OBJ_DX = OBJ_NG0 + 2, read through `dx_of`; `dx_tp` for a drop's pattern from another group), 64 = PAT_LEN bits 5-7 (`LEN64`), SEQ lanes S3 S4 H3 H4 C3 C4; their steps 33-64 share 1-32's stepb. Leaving a group with unsaved changes while playing is
  refused ("SAVE OR STOP", FLEXOR's choice: never a cut in the sound). Track items, `drop_after`, `ui.drop_pat` and
  `pat_next` are 0..63 (or 1..64); `drop_to` stays a slot (0xFF: another group's, read in at the drop).
- SONG's white keys (25 Nov 2026, 0.9.80, FLEXOR: "comme les touches blanches ne sont pas numérotées c'est difficile de savoir quelle est la bonne ... plus simple avec les différents knobs"; exceptions like ARP EFFECTS kept): TRACKS' pattern, PLAY's track, DROP BANK's drop by key gone (track.c track_key / track_keys_lit), the keys play the slices on every SONG tab (slices_page); K2 PUT, K1 / PRESETS, K1 instead. The same rule for new pages: pick with knobs, not unnumbered keys.
- SEQ's BAR and LANE views (29 Nov 2026, a TEST, FLEXOR: "Montre moi avec des captures d'écran ce que donnerai le
  séquenceur comme tu l'imagine, tu peux faire une version de Test"): seq.c `SV_GRID` / `SV_BAR` / `SV_LANE` (ui.seqv,
  RAM; app_ui_init opens BAR on the FM-1, the web emulator and the VST, the grid on the host simulator: its scenarios),
  SELECT BAR, LANE, FULL, DRUMS, GROOVE (`seq_view_turn`, `sv_set`; GROOVE on round to BAR); BAR `sv_bar_picture` (the
  map of four bars, the break's half (`sv_brk_row`, editable on bars 1-2), the four drums large in `DR_COL` (the VST's
  layer colours), `sv_cell` each step's HITS / COND / NUDGE / NOTE / OH, the keys' numbers `sv_numbers`), its ALGORITHM
  bar by bar (`sv_bar_order`), FOLLOW the same; LANE `sv_lane_picture` (one drum's four bars, the picked bar's steps'
  settings as rows; ALGORITHM drum by drum, no break). Scenarios domains, brkview, seqfollow recounted for SELECT's five;
  scenario seqview. Image 578,208 B (~3.3 KB left). FLEXOR to say: keep, change, the step cursor and p-locks next.
- A break during a build (29 Nov 2026, FLEXOR: "quand je change de break pendant un drop, le break se mette, mais une
  fois que le drop est parti ... profiter du moment où il y a un silence avant le drop"): main.c break_ask, a player's
  break while `build_on()` (build_p or build_wait) and playing: "AT THE DROP", ui.drop_asked set (the drop's DROP BRK,
  asked through `brk_by_drop`, no longer overrides it); `break_poll` waits for app.c `gap_live` (the render's GAP
  sounding with the break quiet: b_gapm not BREAK; swapped at once) or `build_last_bar` (then the bar's last 16th: on
  the drop). The header (main.c's build say, every 250 ms) says AT THE DROP and brk_next's name while one is waiting,
  not BUILD n% (29 Nov 2026, FLEXOR: "priorité à ça sur le bandeau du haut"). Scenario dropbreak (dropbreak_hdr.png).
- A kick for the drop (29 Nov 2026, FLEXOR: "la même chose avec le kick ... pendant le drop ... de manière prioritaire,
  pour choisir un kick pour un drop ... ça annule l'assignation ... la dernière chose ... changée en dernier qui
  s'affichera en haut"): ui/kick.c kick_mem_turn asks main.c `kick_pick_at_drop` first: while build_on() and playing,
  the turn moves `drop_kpick` (+ 1; from it, else from drop_kick_back, else the kick playing) and says AT THE DROP KICK n
  (`drop_kpick_say`); the build's header every 250 ms names the last turned of the break and the kick (`drop_last`: 1
  break_ask held, 2 the kick); at the drop (drop_n) after the BUILD KICK's return and track_dropped: kick_mem_go(it);
  stopped before: at once; it starts from, and wins over, DROP's K3 AFTER DROP KICK. The drop's kick in ahead (FLEXOR: "le premier kick du
  drop, ce sera quand même le kick du build ... gagner un peu d'avance"): main.c `drop_kick_target` (the pick, AFTER DROP
  KICK, or the one from before) put in at `gap_live` or the build's last beat (build_last_bar, main.c `loop_last_beat`: the last
  four 16ths since 2 Dec 2026, FLEXOR: "priorité au kick du drop pas le kick du build up"; the last 16th alone, 88 ms at 170,
  could be missed by a slow frame on the FM-1, the drop's first hit then the build's kick), `drop_kearly`;
  the drop then changes nothing more but a track item's kick and a later pick. Probes dkpick dkat (the kick as the drop
  came); scenario dropkpick. The BRK SEQ pattern alike (1 Dec 2026, FLEXOR: "le même comportement que le choix d'un kick ou d'un break
  quand j'envoie un drop ... en priorité"): global.c poly_preset_turn asks main.c `poly_pick_at_drop` first (`drop_ppick`,
  pattern + 1; drop_last 3; `drop_ppick_say`), in by `drop_ppick_in` in the GAP or the build's last 16th (else at the
  drop; stopped at once); the header the last turned of the three. Probe dppick; scenario dropppat.
- SEQ's line kept while playing (19 Dec 2026, FLEXOR: "la ligne que j'édite ... se déplace avec la track qui joue ...
  rester sur une seule ligne"): seq.c seq_key (a white key) and seq_turn (a lane's knob) set ui.seq_manual as ALGORITHM
  did: the bar playing no longer followed until STOP (main.c's follow block); GROOVE K2 FOLLOW OFF as before. Scenario
  seqstay.
- SONG › CHAIN and BRK CHAIN (8 Dec 2026, FLEXOR: "un système pour chaîner des patterns ... jusqu'à 256 steps"; "8
  colonnes de 8, comme dans track"; then "de 1 jusqu'à 64 ... et après, il y aura les C1, C2 jusqu'à C8. Et après, ça
  recommencera à 1 ... une grande roue ... des chains de break pattern ... B1 jusqu'à B8"; "quand je mets sur pause ...
  revenir sur le premier pattern"; he doesn't play TRACKS himself, a rework later for other players): SONG's last two
  tabs (track.c TPART / TORDER 8 and 9, NTPART 10; main.c KN_TRK[6], [7]), 8 x 8 grids: set2.chn (1 + a pattern) and
  kfxm.bchn (1 + a BRK SEQ code; appended to kfxm_t: set2's object was full, 3,799 of 3,840 B with chn; KFXM_OLD, the
  load takes the shorter object, no chain), set2.chn_off unread (the first TEST's K4). app.c ch_* / bch_* the state,
  `chain_after`, `chain_name`. The wheels: seq.c pattern_pick P1-P64 then C1-C8 (`chain_pick`), global.c
  poly_preset_turn BRK SEQ's then B1-B8 (`bchain_pick`); a pattern picked on a wheel ends its chain. track.c
  `chain_poll` (the pick's first in: the chain on; a pattern from elsewhere: off), main.c's pattern switch asks the
  next place at the pattern's own end (ch_adv 2: the chain's own, its place moves on, the same pattern twice too);
  global.c poly_frame counts BRK SEQ's bars (`bch_len`, the longest lane), called while a chain runs (main.c); pbp_poll
  leaves a running BRK CHAIN alone and poly_frame never assigns a chain's patterns to the pattern (pl_assign);
  `chain_stop_poll`: stopped mid-chain, back to its first place. K1 CHAIN, K2 STEP, K3 PATTERN / BRK PAT; ALGORITHM
  `chain_algo`; `chain_picture`; the header C1 P3 / C2> and B1 BP3 (screen.c). RESET ALL clears both. Probes chrun chpos
  bchrun bchpos plcur; scenario chain (track, dropkick, droppat recounted for the tabs).
- The chains' edges (24 Dec 2026, found by an ultracode session, played at random against the rules by its two
  fuzzers): a chain stopped on its second place played its first twice at the next PLAY (the step asked already is
  kept with its run: app.c `CH_STEP` = play_pos | resets << 16, `ch_at` 32 bits). In a place's last 16th the chain has
  moved on while the engine still plays the old pattern: track.c `chain_land` counts the place's end from ch_at (a
  drop asked there landed a pattern early; a chain picked beside another pattern never played its first place; a BRK
  CHAIN picked while playing played it a bar short). Chains that go through two groups: `chain_len16` reads each
  pattern's own length (`pat_of`, only as a drop is asked; it counted another group's as long as the break). A wheel
  left on an empty chain (B8, C8) no longer sends the drop out of the chain playing; a BRK SEQ pattern picked for the
  drop ends a BRK CHAIN, as one picked by hand. Scenarios chainstop, chainedge, chainmix. Known, left: a drop asked
  while a chain picked during play has not begun yet goes to the loop's end and ends that chain.
- Room for the chains (8 Dec 2026: the image 582,304 B, 740 over the slot): dsp brk.c `on_step_in` (a step's work,
  once a 16th in the audio interrupt) and `swap_keep` BRK_COLD (built for size: -1,456 B), track.c's frames through
  fx.c `cv_frame`: image 580,560 B (~1 KB left). The local device build works here (scripts/bootstrap.sh, then
  ./build.sh: its image line; llvm-nm --size-sort -S app/build/loaf-breaker.elf for the largest functions).
- SAVE in a build that has a BUILD KICK (28 Dec 2026, both editions): the BUILD KICK was saved as the kick in hand, there at the next power-on. app.c store_all puts the kick of before (`drop_kick_back`) in hand for the
  time of the writing, then the build's again (as `sc_b0` the break's): the engine hears of neither. AUTO SAVE never comes while playing. Scenario buildsave.
- SONG › DROP and BUILD (29 Nov 2026, FLEXOR: "supprime le tempo rise dans ENV > Build, remplace le par Build kick et a
  la place du build kick tu met le crash, et a la place du crash tu mets drop break ... after drop patern ... after drop
  break"): DROP (tpage 2) K1 BUILD, K2 AFTER DROP PATTERN (set.drop_after), K3 AFTER DROP KICK (FLEXOR: "met after drop kick
  sur k3 dans drop"; track.c `drop_akick`, set.drop_accel's byte AKICK_TAG 0xA0 | 0 SAME .. 20, untagged SAME; at the
  drop in place of the BUILD KICK's return, before track_dropped; RESET DROP SAME), K4 AFTER DROP BREAK
  (set.drop_brk), PRESETS CRASH (set.drop_crash, main.c's EN_PRESET); BUILD (tpage 4) PRESETS BUILD KICK
  (set.drop_kick); TEMPO RISE gone (main.c's ramp block removed; its byte AFTER DROP KICK's, in dm_put's m[9]). The foot AFTER PAT / AFTER BRK (KN_TRK), DROP BANK's K4 AFTER PAT. Probe dkick; scenarios dropkick, dropnext,
  loaftest.
- SEQ › STEP (29 Nov 2026, FLEXOR: "à la fin du séquenceur une fonction pour jouer, quand le break est sur pause, une
  séquence de break avec les touches blanches en mode step by step avec la dernière touche noire qui devient une
  fonction REST uniquement dans ce mode"): SELECT's last view, after GROOVE (GROOVE's SELECT right goes there, its
  right round to BAR): common.c `SV_STEP` 3 (ui.seqv; slices_page true there), seq.c `step_entry` (STEP and stopped),
  `step_write` (st[k][0] at `rec_step`, REC's stopped step entry's cursor, then the next; undo UNDO_STEP), `step_value` /
  `step_turn` (K1 STEP, K2 SLICE REST / LOOP / 1-16, K3 ROLL, K4 CLEAR five detents right: every step 1, the loop, no
  roll; a white key still held: K2 / K3 its step, `step_tgt`; keys.c key_tuned leaves the key's own knobs there),
  `sv_step_picture`; main.c: the white keys write while step_entry(), BK[10] a REST (stripped from kdn, lit; a REST is no new hit: the
  slice before rings on, so slice + REST + REST is a 3/16, drawn joined to it while GATE is off), ALGORITHM
  the step. Probes seqv (the old reckey's place) recstep (recfn's) bs4 sroll0; scenario stepbrk. A step's ROLL (FLEXOR:
  "un roll 3/16 assigné à un step"): brk_step_t.rsv[0] BRK_SROLL_* (OFF 1/4 3/16 1/8 3/32 1/8T 1/16 1/16T 1/32 1/64),
  brk.c `sr_slice` / `sr_len` / `sr_left` (step_len() x the rate's 16ths; on through a REST: on_step's `sr_keep`; any
  other step, a key, a stop, VINYL end it), app.c `sroll_of` / `sroll_set` (steps.b[pi][168..183] a nibble a step, 166-167
  'R' 'L'), seq.c SROLL_NAME, a white dot on a step with one (FLEXOR: "un petit point visible ... pour vérifier, passer
  dessus": the outline on it, step_say names its rate; K3 too); engine test test_step_roll. Image 576,868 B (~4.7 KB left).
- A drop with no build (BUILD's BARS NONE) asks for its break in the loop's last beat, where its kick is brought in too, no longer in the last 16th alone (26 Dec 2026, scene.c `drop_near`,
  `build_last_bar`; main.c): the same drop on the same step; the header names the break up to three 16ths sooner. A STOP in that beat leaves the drop's break chosen, as in a build's last bar.
- The drop at the loop's end (29 Nov 2026, FLEXOR: "le moment où il s'active c'est toujours à la fin d'un break, jamais
  au milieu, donc après le 16ème pas"): app.c `loop_len16` (32 16ths, BREAK TIME HALF 64); the render's `lpos` / `lend`
  (the drums' idx, from the pattern's start, as the break's step): build_wait starts a build only on the bar where
  (lpos + 16 x bars) % loop is 0 (a 1-bar build on the loop's second bar), b_rew on `lend` (the build's end, b_drop: SEL
  + ENV again in a build, or no build); main.c `build_last_bar` (pat_pos) and `loop_last16` (the drop's kick in ahead).
  The says: BUILD, DROP AT LOOP END / DROP AT LOOP END. Scenarios dropkick buildroll dropbreak dropkpick tutorial
  re-timed.
- A held step's setting puts the step (8 Dec 2026, FLEXOR: "quand je change de note sur une step et qu'il n'y a pas de
  tuile posée dessus ... poser une note, ça compte comme si j'avais posé une step"): seq.c `held_step_on` in lane_knob's
  NOTE, HH / OH, HITS / COND / NUDGE branches (the step on, its key's release no toggle as ever). The same day (FLEXOR: "qu'on voit les
  notes qu'on a posées même s'il n'y a pas de step dessus"): a step off shows its settings dimmed where they differ
  from the start, sv_cell (BAR) and sv_lane_picture's rows (LANE). Scenario stepnote.
- A pattern picked plays out the one playing (2 Dec 2026, FLEXOR: "si le pattern en cours fait un certain nombre de step,
  aller au bout des steps pour changer de pattern"): app.c `pat_next_full` (set by seq.c pattern_pick and the Studio's
  pick, cleared by a track's item), seq.c `pat_full16` (the break's loop, loop_len16, or the longest drum lane, 16 / 32 /
  64), main.c's pat_next switch on st.pat_pos then; a track keeps the break's loop end (its loops counted so). Scenario
  patfull.
- BUILD's GAP to 1 BAR (29 Nov 2026, FLEXOR: "le max actuellement c'est 1/2 bar, c'est pas assez"): app.c DROP_GAP[6]
  (16 steps last; set.drop_gap 0..5, track.c G[6]; an older firmware reads 5 as NONE).
- SEQ without the black keys' row (26 Nov 2026, 0.9.86, FLEXOR: "enlève la ligne des touches noires au dessus des
  carrés de knob pour gagner de la place pour le séquenceur"): seq.c SQ_H 162 (44..205, 148 before), main.c draw_foot on
  PG_SEQ its cards alone, 34 rows blitted at 206 (cv_oy -15).
- SEQ's rows to the foot (27 Nov 2026, FLEXOR: "les 64 steps ne prennent pas toute la place il y a un écart en bas"):
  seq.c seq_picture spreads the height's remainder over the drum rows (each row's y and pitch from (SQ_H - y0) / nd,
  not one integer pitch); scenario seqfill (the break's two rows, every drum 64).
- DROP BREAK NEXT (20 Nov 2026, 0.9.71, FLEXOR): SONG › DROP K3 SAME, NEXT, then each break; `DBRK_NEXT` 0xFF in set.drop_brk (an older firmware reads it as SAME), track.c `trk_drop_brk` the break after set.brk, round; probe dbrk; scenario dropnext.
- A drop in a chain, HOME's chain bands (15 Dec 2026, FLEXOR: "si je fais une chaîne de 8 patterns ... juste en dessous
  des onglets du haut dans le menu Home ... des carrés ... qui suivent le nombre de patterns sur lesquels je suis ...
  quand je lance un drop ... ça arrive forcément donc sur le premier pattern ou sur le 5e pattern ... à la moitié et dans
  les temps"): screen.c draw_wave on HOME_PG, a chain playing (not a track): a 2-row band a place with a pattern over
  the wave's top rows (track.c `chain_rows`), the one playing C_HI, `chain_landing` places (the first, n / 2 when n is
  even) C_GRAY, the rest C_DIM, the drop's place blinking. A drop by hand (drop_start_k, item < 0) while a chain plays
  (ch_run, no ch_pend): track.c `chain_land(need)` walks the places' lengths (`chain_len16`: pat_full16, another
  group's the loop) from the one playing to the first landing place whose start leaves the build's 16ths (1: none);
  `to` its pattern (DROP's AFTER unused), `ch_drow` its place, app.c `ch_dm` / `ch_dt` the drop's step as play_pos
  (dsp brk.c `brk_step_abs`, each step event's steps_total, no RAM); the render: the build starts at ch_dt - 16 x bars,
  the drop (lend) on ch_dt - 1 whatever the loop's place; SEL + ENV again changes nothing (ON PLACE n); main.c's drop
  puts ch_pos on it (the chain's own advance does too); a start missed (late frame) or the chain left: the loop's end as
  before (chain_poll). Probes chdrop (the place as the drop came, + 1) chland (+ 1); scenario chaindrop. SRAM free 3,076
  of 3,072 kept spare: 4 B left.
  A pattern chain 4 or 8 (15 Dec 2026, FLEXOR: "il faut un nombre pair de patterns qui soit 4 ou 8 pour faire une
  chaîne. Voilà. Nouvelle règle."): seq.c `chain_count` / `chain_ok` (4 or 8 places filled); chain_pick refuses another
  count (4 OR 8 PATTERNS, ch_pend left as the wheel's place), track.c chain_poll starts only a chain_ok one, chain_turn's
  K3 says n PATTERNS, READY TO PLAY (since 25 Dec 2026 PRESETS PLAYS IT) / PLAYS WITH 4 OR 8, chain_picture dims its name (C_LINE) meanwhile. Scenario
  chain (3 refused, 4 plays). BRK CHAIN free, a drop every four places (15 Dec 2026, FLEXOR: "laisser breakchain libre en
  termes de combien de patterns ... quand une chaîne est sur 4 ou sur 8, un drop arrive forcément au bon moment, donc à
  la fin de la chaîne ou tous les 4 patterns"): track.c `chain_landing` every four places (1 and 5 of eight, 1 of four:
  a 4-pattern chain no longer on its 3), both chains; BRK CHAIN any count, a drop on its places only with 4 or 8
  (chain_land, `chain_brk()` when no pattern chain: each place's bars `bch_bars_of` (presets loaded on the stack) times
  BREAK TIME's bar, 32 / 16 / 8 tempo 16ths; the place playing from bch_bars; a landing step a pattern bar's start);
  ch_drow 8 + the place (now in app.c), global.c poly_frame arms that place on the drop's last 16th, the chain on from
  there; DROP's AFTER pattern as ever; chain_rows shows BRK CHAIN's bands on HOME when no pattern chain plays. bch_at by
  play_pos, once a bar's last 16th (two of the tempo's in HALF: its bars were counted twice) and reset at a stop (a stale
  one skipped the first bar). Probes chdrop / chland 9-16 for BRK CHAIN's places. Scenarios chaindrop (four: place 1 to
  1; eight: 1 to 5), brkchaindrop (three: the loop's end; eight: 1 to 5).
- **A chain's patterns bring their kicks unsaid** (25 Dec 2026): each said KICK n for 1.3 s over the break's name and the tempo, most of a pattern of one bar. scene.c `scene_poll`'s `msg_keep` while `ch_run` >= 0; a pattern picked by
  hand says its kick as before. Probe `msgup`, scenario scenechain.
- **ENV, two pages: DROP and CHAIN** (24 Dec 2026, the next LOAF BREAKER, step S1e, branch `next-s1e`; SPEC 2.4). It takes the place of the seven of
  before: DROP, BUILD, BUILD BRK, DROP BANK are DROP's three parts (ALGORITHM; `ui.dp_part`), CHAIN and BRK CHAIN one page (K1 C1-C8 then B1-B8,
  `ui.chn_c` 0..15, `CHN_BRK` from 8), TRACKS and PLAY gone. track.c `DP_DOOR` (`dp_*`; `DP_V[]` each card's byte, `dp_get` its place on its wheel) and
  `CN_DOOR` (`cn_*`), both drawn by `env_draw`. Nothing renumbered: set.drop_bars, drop_style, bk[BK_BROLL], drop_gap; drop_after, drop_accel (its tag),
  drop_brk, drop_crash; drop_sweep, drop_riser, steps.dm[][11] bits 0-1, drop_kick.
  - A card with nothing to work on turns, and the header says why it isn't heard (`dp_wait`, `cn_wait`; 25 Dec 2026, ui.md, *A knob turns*; it waited, dim, until then): BARS NONE: ROLL, BREAK, GAP and all of SOUND
    (NOT HEARD: NO BARS: BUILD, K1); GAP KEEPS without a GAP (NO GAP: BUILD, K4); THEN on a chain without 4 or 8 steps (PLAYS WITH 4 OR 8). Refused, grey: BREAK under STUTTER, which rolls it already (STUTTER ROLLS IT).
    The chain's foot then says 3/4, 5/8.
  - **NEXT lands on something** (`drop_lands`): the pattern after the one playing, or the one playing again if nobody wrote it: a drop never lands in silence.
    Only where steps.dm[][11] bit 2 (`DM_NEXT`) is: a new FM-1's eight, RESET › DROP, a drop whose PATTERN a hand turns to NEXT; a saved drop keeps today's.
    0.9.138 ignores the bit. Every reader of GAP KEEPS masks & 3. The card says NEXT: P4. Scenario dropnextempty.
  - **Written** (`pat_wrote`, seq.c): a step, or a kick, a break or a BRK SEQ pattern of its own: for NEXT and for the wheel off SEQ.
  - **What makes a pattern written** for PRESETS' short wheel (`pat_scan`, `pat_wrote`; 24 Dec 2026, TEST 1 played as an owner of 0.9.137): a break step
    that isn't LOOP, or one with a PITCH, a REVERSE, a ROLL (`steps.b`'s nibbles: `pfull_boot` reads the group's OBJ_SG0 after its OBJ_PG0); any bar of any
    drum, the clap and the bars 2 to 4 with them (the spare bytes of steps 1-13 but the 7th's, the lengths, and `dx.b`); a KICK, a BREAK, a BRK SEQ pattern or a
    MOTION of its own. It looked at the break's steps and the first bar of kick, snare, hat alone (the kick's second too): right on a CUSTOM without drums,
    where it was made; on the public one, a pattern of claps, of rolls or of a motion was jumped over, and with a motion on P1 alone the wheel turned in
    place. A drum's LENGTH plays nothing and isn't counted (an older save's empty patterns have others). Scenario patwrote (13 falls before).
  - **Who has a say at the drop**: a hand's pick in the build, then AFTER, then the pattern's own, then what was there. scene.c `drop_word(0)` as the build
    begins, `(1)` as the drop comes: `drop_left` tells `scene_poll` which of the pattern's own (1 kick, 2 break) to leave alone, that once: before, the
    pattern's own went over the hand's right after the drop. `drop_k0`, `drop_b0`: the kick and the break of before the build.
  - **PRESETS in a build** (any page but DROP; `pat_pick_at_drop`, `drop_aim(to)`): the pattern the drop lands on; AT THE DROP, P3. Another picked: its own kick
    and break take the place of the first one's, or those from before the build come back. It walks the patterns alone, no chain; never for a chain's own drop
    (`ch_dm`). Stopped before the drop: it comes in at once, the other picks over its own. Scenario droppick; probe dakick.
  - **CHAIN: the one picked is kept by SAVE** (`set2.chp` bits 0-3, 1 + C; `chain_keep`, `cn_load`): picked again at the power-on, stopped on its first step, with
    that pattern's own kick and break: PLAY or a MIDI Start plays the set from its beginning. Picking one, or a pattern after it, marks the save as changed.
    One that can't play any more is not picked; its byte stays until something else is. A B chain isn't kept. Scenarios chainwheel, chainboot; probe chp.
  - A save with a written TRACK: CHAIN's first opening says YOUR TRACKS WERE SONGS, once for ever (chp bit 7, kept at the next SAVE; `trk_wrote`: another
    one than the TRACK 1 every FM-1 came with). Their engine is still in (`TRK_ON`), no page starts one: it goes with S6's clearing.
  - The chain in K1's hand keeps its name readable while another one plays (C_GRAY; it was nearly the page's black), and a chain of one says C2 1 PATTERN
    (24 Dec 2026, TEST 1; `chain_picture`). Scenario chainwheel.
  - A drop's message names the chain's step as CHAIN's K2 does: BUILD, CHAIN DROP / STEP 5 > P5 (PLACE until then).
  - Commands for scenarios: `song` (a TRACK written), `scene P K B` (a pattern's own kick and break), `core2`, `thrufx`; `go CHAIN`, `go BRK_CHAIN`.
  - A chain whose patterns have breaks of their own plays them with their kicks (24 Dec 2026, TEST 1 played as a stranger: C1 of a new FM-1, P2 P3 P2 P4,
    had P4's AMEN19 a pattern late, over P2 and P3). Three causes, all in the asking: the change that ended put `set.brk` back over the one asked
    meanwhile, so that pattern asked for its own twice and the next one's came too late (main.c break_poll: `set.brk` stays the one asked); a chain's drop
    asked, every break waited for it, up to a round (scene.c `brk_held`: they wait in the build itself, and before it only where a hand picked one;
    FLEXOR's rule of 29 Nov on a break during a build is as it was: the last pattern before the drop keeps the break playing); a pattern of four bars
    after another had the next one's break from its third bar (scene_poll looked at its place before the pattern had begun). Probe `bheard`: the break
    really playing, 1 + its number, by its name (`brk` is the one asked for). Scenarios scenechain, scenedrop.
  - PRESETS turned fast lost a detent between P1 and C8, and between P64 and C1 (24 Dec 2026, TEST 1 played; 0.9.138 did it too): stopped, two detents
    seen in one frame, the first brings the pattern in, the second picks the chain, and `chain_poll`, a frame later, took that pattern for one come in
    after the pick and let the chain go. `chain_pick` now marks it seen (ch_seen). Scenario wheelfast, at six speeds, both ways.
  - **A pattern turned past leaves nothing behind** (25 Dec 2026, S6, the ten-minute test: P9, empty, SAME: THE SOUND YOU HAVE STAYS, came in with P8's break).
    Playing, a pattern asks for its break ahead of itself. `sc_b0` (app.c, scene.c): 1 + the break there was before the first of them asked. The wheel
    goes on to one that says SAME, or back to the one playing, or PLAY stops before it came: that break is back, with its white keys, its split and its GRID (a break
    asked by a hand first is that one). Stopped, a pattern has its own. `chain_pick`: a chain whose first pattern is the one playing begins there (`pat_next` -1), or a
    chain picked past P9 ended on the spot. **SAVE keeps the break there is** (`set_save`, `wk_take`), never the one a pattern to come has asked for: a chain kept while its
    second pattern played opened on it with the third's break. Counted, scenes and chains turned, stopped, SAVEd at random: another pattern's break 5 times of 84, 6 saves
    of 40; now 0 of 504, 0 of 100; and 84 true cold starts (another run of the simulator on the flash written) open on that pattern's own kick, break and BRK SEQ, which PLAY plays. Scenario wheelpast.
  - A group of patterns a backup hasn't is empty to the short wheel too (25 Dec 2026, S6; `pfull_boot`): after a RESTORE it went on stopping at the patterns of before.
  - THEN with hands on the chain (24 Dec 2026, TEST 1 played as FLEXOR plays, their save of 23 Dec): four things fell. STOP cut a chain a pattern short: its
    last pattern came in on the last 16th of the one before, taken for its own last (`play_pos` compared with `ch_at`, which holds the restarts too: CH_STEP).
    DROP was asked at its last round's first step, so `build_on()` for all of that round, 48 s of their C1: a kick turned waited for the drop, a pattern
    picked too. It is asked in the bar before its build now (chain_poll looks once a bar, on the last 16th before it; `chain_land` says too soon). A drop
    by hand at the end of a chain THEN NEXT brought that chain's first pattern in the next one's first place, with that one's kick: `chain_land` goes along
    the places as they will come, THEN's chain after the last round (`chain_goes`). A chain no longer than its build (8 bars) never had its drop: it goes
    round once more, the build in it. And a drop by hand on its way when STOP comes: it lands, the chain plays on, STOP at its next end. Scenario chainthen.
  - One break turned by hand on a chain whose patterns have their own put every pattern's break a place late, for as long as the chain played: it came in with
    the next pattern, whose own was then asked again, too late, and so on. A hand's break not heard yet stays for the pattern it comes in with (scene.c
    `sc_hand`), the next one brings its own; asked too late for its loop, for the pattern after. Without a chain, a break then a pattern in the same loop: the
    pattern's own; a pattern then a break: that break. The SPEC said nothing of it. Scenario chainhand.
  - What the header reads in a build (24 Dec 2026, TEST 1 played as FLEXOR plays; 0.9.138 too): their rule of 29 Nov ("priorité à ça sur le bandeau du haut":
    the breaks can be turned through and read until the drop takes one) was lost on 9 Dec, when the breaks came to be asked for once ALGORITHM rests: each
    name was wiped by the build's % a quarter of a second later. The % waits while they are browsed (`brk_pick`), and a kick or a BRK SEQ pattern turned
    right after a break keeps the header, the last thing turned (`drop_last` is set at the turn). Scenario buildname.
  - **A new FM-1's eight tracks** (25 Dec 2026, S6; ui/factory.c `SCN`, `fact_scenes`): P1 GABBER, P2 JUNGLE, P3 ROTTERDAM, P4 BREAKCORE, P5 TERROR, P6 CROSSBREED, P7 DOOM,
    P8 SPEEDCORE, each a kick, a break, a BRK SEQ pattern, found by name; what was heard and measured, evolution.md. **The name** (`scene_name`, `scn_is`): P2 JUNGLE on the
    wheel, the P row and, for the pattern playing, the header, in the BRK SEQ's place while that is the pattern's own: its BREAK and its BRK SEQ are the table's, its KICK the table's or
    SAME; nothing is stored, so the steps, the kick's sound, everything else can be anybody's; a break the build hasn't, or a BREAK on SAME: no name. Scenarios scenesfresh, wheelpast.
  - SAVE's light under a chain (24 Dec 2026, TEST 1 played; 0.9.138 did it too): a second after SAVE DONE it came back, lit by the chain's own next pattern,
    its kick, its break, its drop. What a chain or a pattern brings by itself leaves `set_dirty` as it was (scene_poll, main.c's pattern switch and drop,
    a BRK CHAIN's step in poly_frame, break_ask by a chain's drop); a kick or a BRK SEQ pattern picked by a hand for the drop, a break picked by a hand, and
    whatever ends the chain (chain_keep) light it. Scenario chainsave.
- **A row with nothing in it, written while it plays, is written in every bar** (25 Dec 2026, branch next): the bar in sight is then the one playing, nobody chose it, and HITS turned in bar 2
  gave a kick every other bar. ui/seq.c `sl_put_on`, `put_all`: from the first write on an empty row, and as long as its bars are alike and the hand goes on (PUT_ALL_MS, 8 s from
  one write to the next); after that, and stopped, *A BAR WRITTEN GOES ON* as before. Scenario firstplay.
