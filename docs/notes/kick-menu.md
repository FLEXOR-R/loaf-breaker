# The KICK menu: its pages, the twenty memories, the pictures, CPU, LEVEL

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **The KICK's picture follows the tempo** (28 Dec 2026, both editions, in the simulator): MOTOR, REESE and GRAVEL in the tempo, GATE: the picture kept the waves of the tempo it was made at until a setting was turned. `kv_sig_now` has the tempo in it (`kv_tx`, in a hole of `ag`: a
  static of its own moved the compiler's block of variables, app_render + 278 B), taken again past 0.8 BPM only (an outside clock wobbles a tenth or two), and the picture begins a frame later, once the render has the new beat. Every kick is worked out again when the tempo moves, a slice a frame,
  the page shown alone. Scenario pictempo.
- **EQ, THE BLACK'S** (27 Dec 2026, `LB_KEQ`; what it does: kick-sound.md, first entry). PRE EQ: K1 DB to +-30 (MID EQ's 24 as before). Both: K3 Q, turned down, stops at the widest bell (0.20), and after a pause of 0.3 s goes on into SHELF 0.50 .. SHELF 4.00 (`kq_step`, as X FREQ at 40 HZ: a quick turn to the widest would else end in a SHELF of Q 4); up again
  there is no stop. The knob functions PRE LOW Q .. turn the same way (selk.c). One picture for the three EQs (`kq_picture`): +-18 dB as before until a band, or two on one place, passes it, then +-36 whole with a dotted line at 18; the KICK EQ's always +-18. Scenario eqshelf (the CUSTOMs' list).
- **EQ › MID TYPE** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (27 Dec 2026, `LB_KEQ`, the CUSTOM BLACK's alone; what it does: kick-sound.md, first entry). A page after MID EQ: BAND 1 to BAND 4 = EQ (as MID EQ has it, a bell or a SHELF), CLIP or PHASE, a detent each; the KICK EQ becomes the row's fourth. A turn puts that band in hand, so MID EQ opens on it, and its number
  on the picture says CLIP or PHASE, C or P for the bands not in hand (whole, they ran into each other). A PHASE band at 0 DB is heard, so it is never NOT HEARD; a CLIP band at 0 DB still cuts what is over 1. SEL + REC on MID EQ or here: the band flat and an EQ again, the same press within 4 s takes it back. The key MEQ off: all of it off. kickpage.c KD_MTY, K_MT; kset `me.t0` to `me.t3` 0 to 2.
  Scenarios name the row's last page `pg EQ LAST` (the KICK EQ in both builds), `kpsame EQ.9`. Scenario eqkinds.
- **THE BLACK'S CARDS OF 27 DEC 2026** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (`LB_KM3`, the CUSTOM BLACK's alone; what they do: kick-sound.md, first entry). No page more, no chip more:
  - *DIST › LAST*: LAST, TYPE (ROUND PULSE; TORN RIPS since 28 Dec, `LB_KM4`), EVOLVE (TAIL n right, HIT n left, OFF), CLIP. TYPE and EVOLVE turn with LAST at OFF, the header says NOT HEARD: LAST IS OFF. The CLIP before the KICK EQ keeps its card here; its PUSH and OUT are in PRESET › MORE, *CLIP* {50.1 50.2 50.3}, first in the list while the clip is on; the page's own
    sentence says so. The public's page as it was: LAST CLIP PUSH OUT (scenario lastpage: its lines stood in kickpages, kickwait and eqband, which both lists play).
  - *TAIL › END*, K4 MOVE (28 Dec 2026, `LB_KM4`): a list, OFF, SLAM 1/2, SLAM 3/4, STROKES 3, STROKES 4, SWELL, 3+3+2, each saying what it plays (SLAM on a kick over before its dirt is back: THE KICK ENDS TOO SOON) (kick2.c `K2_LIST`, TYPE's too); a number it doesn't know is OFF and kept.
  - *BODY › SUB*, K4 COLOUR of REESE and GRAVEL: left of 0 % a stop (LEFT: IN THE TEMPO), then six places, a detent each; a note under the picture says it is in time.
  - EVOLVE and MOVE are one hand: two-sided, 2 a detent, a moment at OFF, a bar from the middle, a sentence of 23 letters at most in the header (kick2.c `k2_two`, `k2_way`, `k2_way_say`). They, and TYPE, are on no old part: kickpage.c K_EVO 0xD0, K_LCH, K_MOVE, for which `ka_in` gives MOTEUR 2's id. On no black key; the Studio, the VST don't know them. The picture shows all of it.
- **The KICK's pages, all of them** (24 Dec 2026, the next LOAF BREAKER's S2, branch `next-s2a`; the plan's 2.2; FLEXOR: "Select pour les
  onglets du haut, Algorithme pour les onglets du bas ... un truc logique et uniforme partout"). **Where an entry below names a page, a tab or a
  part, it is of the menu before**: what it says of the engine, of what is saved, of a knob's steps holds; its KSECT, P, SOUND / DIRT / OUT rows, KNOBS,
  MORE's tabs, BEGINNER's pages, EDIT VIEW don't.
  - *The map*: seven tabs (SELECT), twenty-five parts (ALGORITHM, both round, each tab as it was left), PRESETS the kick (on FX1, FX2 the effect; SEL +
    PRESETS the kick there). PRESET: SOUND MAKE LEVEL MORE. ATTACK: HIT PUNCH. BODY: SUB PITCH SHAPE BASS. TAIL: TAIL END GATE. DIST: DRIVE DISTO SCREAM
    HARM WRECK XSUB LAST. EQ: PRE EQ, MID EQ, KICK EQ. FX: FX1 FX2. And five stages at their row's end while the kick uses them: TOK, GRIT, STACK, WAVE,
    DRIVE ENV (its chip says ENV, as on 0.9.138: DIST's eight then stand in the larger letters, FLEXOR of that row on 20 Dec: "c'est pas très lisible"; WAVE's
    says WT with both there). White keys, stopped: 1 the kick, 2 3 4 the drums (kkeys.c `drum_hear`); playing, the slices. SEL + ARP copies the kick; SEL + REC, below.
  - *How it is written*: ui/kickpage.c (included at the end of ui/kick.c), the door `KP_DOOR` (ui/page.h says what each of its functions is for;
    never `page_turn` nor `pg_go` from a door). Nothing of a sound is kept or worked out there. **A card is an address**, {old part, its knob}
    (`K_(p, k)`): the number the Studio, the VST, the scenarios and these notes know a setting by; it never moves. `KN[]` is the whole menu, a line a
    part, four addresses; `kp_addr` follows a BAND, a PUNCH mode's fourth knob, MORE. `ka_name ka_value ka_norm ka_turn` ask the old part (`pos_get`,
    `kp_by_number`, `pos_put`): so a value reads and turns as in 0.9.138, whose functions these are. Words that weren't plain have ours (`KW_A`, `KW`);
    the Studio keeps the old ones (KN_KICK). Tabs, parts, sentences: ui/words.c (`KP_TAB KP_PART KP_SAY MR_NAME MR_SAY K_*`), ROW[] in ui/page.c. `kp_where`,
    `kp_go`: ui.ksect the tab, ui.kpos[] each one's part. `kick_part N` (scenarios, Studio): the page whose four knobs are that old part's, else the old part
    by its number, its cards as before.
  - *The picture* (`kick_picture`, `kv_poll`): one view, the kick in time and in colour, **as the engine gets it** (app.c `kick_now`: its keys, its modes, its
    KICK EQ and FX aside), the SUB's note over it, END and STACK's marks, its note at the right; EQ, XSUB and WAVE have their own. The note's line is the one
    the voice made (`kv_hz`, dsp `kick_pic_note`) on every kick, 30 Hz at the bottom, 4 kHz at the top, a black edge to it: the guessed one of before (909 SUBs) went
    unseen over a white and yellow kick (FLEXOR's KICK 1 6 8 20) and was 320 B more. The WAVE view's words are out too (464 B of SRAM). Worked out a slice a
    frame, drawn again as soon as a knob or a key changes the kick, playing too. A save's length of picture (`ezoom`, 750 MS on FLEXOR's) is kept and said at
    the bottom right, never over the Hz again; the "part edited" view (kfocus) isn't read. The knob in hand is said by the header alone.
    **FX1 and FX2 draw their effect** (`kfx_picture`, 25 Dec 2026: fx.c `x_plot`, as the FX button's pages, its MIX in it): the kick's picture has no effect in it, so
    nothing turned there moved a pixel, where 0.9.138 had the curve. EMPTY, MB COMP (its three bands: with S4's COMP page) and switched off: the kick. Not in the picture either, as before:
    STACK's attacker (an amber line where it hands over), RUMBLE, REV BASS.
  - *A card that isn't heard* (`kp_wait`, `KF[]`: from this address, so many, because of this one): it is lit and turns, and the header says `NOT HEARD: DISTO IS OFF` (25 Dec 2026, FLEXOR: no more greyed
    settings, "je pense que ce serait quand même mieux de pouvoir y toucher"; the whole rule is in ui.md, *A knob turns*; until TEST 3 it was dim, and turned nothing). Each one was
    turned both ways and its samples compared (FLEXOR's KICK 4 9 12 17, a new FM-1's 4 and 6; then by `turnall`, which listens, in the sixty-four ways of making a kick: each SUB, PUNCH, HIT and TAIL mode, all
    its stages on and all off). SCREAM's HIT FADE TAME and D+ TAIL are heard with SCREAM or DISTO at OFF: nothing is said. GLIDE: `NO NOTE IN SEQ`. The PUNCH's DRIVE hangs on its LEVEL alone (in MODE CLEAN
    it is heard). D+ TAIL turned right is heard only once SUSTAIN is well under 0: its left half is what FADE was.
    **MORPH** (MORE, CLEAN) plays another kick's in their place (`kp_morph`, 25 Dec 2026): all its layers, DRIVE, DISTOs and SYNTH at 100 %, a layer's effect from 50 % where the two kicks' differ (SUB DRIVE and the PUNCH's
    DRIVE among them): `NOT HEARD: MORPH PLAYS KICK 12`. And with it on, what is at 0 here may come from there (`kp_there`): nothing is said. With DISTO off the WAVE's cards and TYPE are still heard in STACK's attack
    when that kick has a DISTO of its own: nothing is said either.
    *Grey* (refused, the foot says which): DROP, TIME and MORE's CURVE while the PUNCH is an 808 at DEPTH 100 %, which is the SUB's whole fall then (`808 SETS IT: ATTACK, PUNCH`; a new FM-1's KICK 13 had them
    dead and lit: 25 Dec 2026); the 909 PUNCH's and the GRIT's PITCH in MODE CLEAN (`kp_clean`: an octave over the SUB; it shows the pitch heard, no bar: `CLEAN SETS IT: TAIL`; lit until 25 Dec 2026).
  - *The SUB's PITCH with a NOTE set* (thirteen of FLEXOR's kicks; 25 Dec 2026): it turns that NOTE, a semitone a detent, NOTE's own field and way on BODY, PITCH, from the lowest to the highest, never to OFF
    from here; its text is the Hz and the note, its bar the note's place. Until then it showed the note heard and refused the turn.
  - *What is off* (`OF[]`: its key's function and bit, its bit on 0.9.138's CPU page, the cards it takes out; FLEXOR plays a kick by taking its stages off and
    putting them back, "à nu, il y a des kicks qui sont très bien"): beside KICK n, on every part, `OFF: DRV DST PEQ`, nothing when nothing is; on the stage's
    own page `OFF BY THE DST KEY`, or `SWITCHED OFF: TURN A KNOB` for the CPU page's. **Its cards are lit and turn, and the key's switch stays as the hand left it** (25 Dec 2026, as 0.9.138, the Studio too): the
    header says `NOT HEARD: OFF BY THE DST KEY`, the key puts the stage back with what was turned in between. Only what no key of the three layers can put back, a turn does (`of_on`: the CPU page's switches, PEQ's
    and XSB's bits without a key of theirs), and there alone the picture says SWITCHED OFF: TURN A KNOB. A key's bit counts only where a key of the layout does that function
    (`bk_has`, as in the engine), PEQ's and XSB's always. An effect of FX1 or FX2 whose slot is off (`set.kfx[].on` 0: 0.9.138's SEL + FX on
    its page, the Studio's switch) is a line of `OF[]` too, OFF: FX1 (25 Dec 2026: it read MIX 100 %, lit, unheard, and the first detent woke it: a turn still puts it on, nothing else can). MOD takes the SUB's, PUNCH's and HIT's modes away: their own knobs say so wherever they stand.
  - *The EQs*: K1 DB, K2 FREQ, K3 Q of the band K4 has in hand (`kq_b`, me_band; not saved; the one in hand white on the curve); KICK EQ's ALL: its LEVEL alone. SEL + REC: the band
    in hand flat, its FREQ and Q kept, again within 4 s: back (FX1, FX2: the effect as it came). A whole kick has no such clear: no undo covers it.
  - *LAST* {50.4 50.1 50.2 50.3}: LAST, the clip of the end; CLIP (GLUE's), before the KICK EQ; its PUSH, its OUT, not heard without it.
  - *A layer's DRIVE* on a card (SUB DRIVE on DRIVE, DRIVE on PUNCH: the layer's effect when that effect is DRIVE, `ld_at ld_on ld_turn`): WET at 0 reads OFF;
    turned from OFF it comes back as it was left; another effect in its place is named, MORE has it.
  - *MORE*: K1 the setting, those the kick uses first (`mr_on`, `mr_ord`), then the others, lit alike (25 Dec 2026: they were dim); K2-K4 its own. GRIT STACK DRIVE ENV TOK WAVE (their page is
    there while they are used), SUB FX, GRIT FX, HIT FX, PUNCH FX, SUSTAIN, PITCH (CURVE GLIDE), REV BASS, PUNCH, CLEAN, SCREAM, SUB (the makers', below). A
    stage turned off keeps its chip until the page is left (`pg_row_has`: never gone from under the hand; 25 Dec 2026: SELECT, ALGORITHM and a page's button leave it, nothing else. Any
    key, PLAY or SAVE did before: GRIT at 0, PLAY to hear the kick bare, and the same K1 was the SUB's LEVEL). The GRIT that
    909 DRIVE, TECHNO, EARLY HC, GABBER, MILLENNIUM, DOOMCORE bring and nobody hears isn't in use as long as its four values are theirs (`mr_grit`); nor is a layer's effect or TONE
    whose layer is at LEVEL 0 (the PUNCH on FLEXOR's KICK 16 and 20);
    ROTTERDAM's is.
  - *The CUSTOMs' SYSTEM* (MORE's last but one, `LAY_CPU`): HQ 2X, ON / OFF (right: ON; it was left), STAGE, over the CPU's picture; then METER (METER, 2ND CORE): these two last in K1's row, lit or not (25 Dec 2026: HQ 2X on had moved SYSTEM among the first, and METER wasn't one step after it). GO TO went:
    a stage's page is two turns away. In the public build the picture and the readings are out of the image; part 47's knobs still answer the Studio.
    WAVE's TABLE has no card there: they have CLASSIC alone.
  - *A bar from the middle* for what goes both ways: DROP SHAPE HOLD TUNE TONE, DISTO's GAIN and FIZZ, HARM's four, the EQs' DB, WAVE's scan and GAIN: at rest nothing is lit
    (main.c, common.c `card_bar`; `kp_norm`'s MID[]). TAIL's, END's and STACK's bars were empty whatever the knob until 25 Dec 2026 (their case fell through a cut page's line in
    kick.c `kick_knob_f`, F TIME's and CROSS's travel with them): `kpbars` (kickpages) turns every card that has one and looks at its bar.
  - *Out of the source*: BEGINNER's KICK (KEASY, KE_*, KEP_*, ke_*, `keasy_pg`), KP_ADV, the STYLE part's cards. TOOLS' A/B keeps no copy of the kick any more
    while its page is out (`ab_take`: 300 B of SRAM). The Studio's picture of the kick is the page's, worked out whole (studio.c `edx_rgb`: `kick_pic_*`, no `kick_rgb`:
    the same bytes), and the page's own begins again after it. SEL + K1-K4's functions and their styles are ARP › KNOBS' (S1d).
    Kept for the last commit of S6, marked: KCLS_R KPQ PBIG_R KVIEW_R kick_easy. (KSECTS, KSECT_NAME, KP_LIST, kick_part_name, KPAGE_NAME, KP_MORE_NAME went on
    25 Dec 2026, after S9a: the Studio asks for the tabs of ROW[], nobody named them; not a byte on the FM-1.)
  - *Found on the way and repaired*: DISTO's TYPE wiped the kick's own table of WAVE (selk.c); HZ and MS written over one another; the simulator's `waits` leaves
    the knob it asks a detent away. After `restore` the simulator is
    silent until PLAY (app_panic's `muted`, which its restart doesn't forget; an FM-1's does): to hear a key stopped on a save, `flash_dump`, then a new run that begins with
    `flash_load`, `reboot`.
  - *Proof*: scenarios kickpages (each part's knobs turn the very bytes the old part's did, both ways), kickwait, eqband, kickmore, kickreach (every setting of
    a kick that isn't at its start is on a page or in MORE: 42 kicks), stageoff, stagekick, site_kick (the manual's chapter 9 in its order), hq and kickcpu on the CUSTOMs. Commands
    of the simulator (kickpage.c `kp_cmd`): `card K2 NAME=VALUE`, `nh K2 WORDS|-` (turned, not heard, and why), `waits K2 WORDS|-` (refused), `turnall LINE` and `ear keep` (ui.md), `kpsame DIST.0.2 16.2`, `more NAME`, `use A,B`, `offs DST,PEQ`, `coff DISTO 1`,
    `pic keep|same|other`, `kpkick N`, `kpreach`; probes mrat kdim kmid0-3 kqb0-1 kfxt kfxp lfx lfa. No sound changed: FLEXOR's twenty and the twelve of 24
    December, sample for sample.
- **Kick pictures in colour** (20 Dec 2026, FLEXOR: "toutes les waveforms par défaut de tous les firmware ... sur les
  kicks, quand j'arrive sur un nouveau truc comme GaberKick ... soient les waveforms en couleur. RGB Record Box"): every
  firmware, edition and CUSTOM opens its kick's (and drums') picture in colour, WAVE TYPE's style, RGB to start (LOAF's
  ui.kview 0, the GK's gku_strip); a new kick engine or edition draws its kick the same way (lows, mids, highs: kick_rgb's
  bands, wave_col).
- The kick's picture follows CLEAN SUB and MORPH (24 Dec 2026, `kv_sig_now`): it stood still while they turned.
- X FREQ's floor (27 Nov 2026, 0.9.95, FLEXOR: "descendre sur 40hz rapidement sans couper"): ui/kick.c `xo_turn`
  (the page's X FREQ and SK_XO alike): down, it stops at 40 Hz; OFF only a detent XO_GUARD_MS 300 after the one
  before. Scenarios prexsub, xsbkey.
- COPY K n (29 Nov 2026, FLEXOR: "si je copie le kick 12 et que j'ai des paramètres de subsplit et de pré-EQ ... ils ne
  reviennent pas"): OUT K4's COPY K n is ui/kick.c `kick_copy_from` now, as SEL + ARP's paste (kpx PRE EQ / SUB SPLIT and
  kx2 TOK / TAIL GATE with the rest; before, COPY K n left those two). Scenario kickcopy (pxlow, xo).
- PRESET turned from a COPY K n to a built-in kick (24 Dec 2026): ui/track.c `kick_fresh` first (RST_KTONE, RST_KICK):
  the copied kick's KICK EQ (its LEVEL, frequencies), FX1, FX2, CLEAN SUB, BASS, MORPH and switches stayed under the
  built-in's name. From a built-in to the next, the player's own FX section stays, as ever. Scenario presetcopy.
- RESET › KICK TONE (24 Dec 2026): the GAINs of the kick's three EQs (PRE EQ, MID EQ, KICK EQ) at 0, their FREQ and Q,
  the SUB SPLIT and GLUE kept, FX1 and FX2 empty (only the KICK EQ went flat). Scenario kicktone.
- SOUND's PRESET, MAKE's BASE, DIRT, DICE start from OWN (24 Dec 2026, the next LOAF BREAKER's S2, SPEC 2.2): each wheel's left end is the
  kick as it was before THAT wheel was turned. PRESET: OWN, then the eleven built-in ones (KICK_PRESET_ORD), an end each side; COPY K1-K20, past
  them till then, went (SEL + ARP copies). ui/make2.c `kpre_turn kpre_text kpre_norm`; the kick is kept whole in MAKE's place (`mk_t`: its fourteen
  stores and its switches, `mk_whole`; `pre` the built-in over it; the six kicks touched last, RAM only: a power-off, a copy, RESET KICK: its own),
  so one place serves both: a BASE turned over a built-in makes that one its OWN, a PRESET over a kick made keeps the kick made. A built-in is
  itself on whatever kick it is put: every store it doesn't set at rest, the KICK EQ's LEVEL and FREQ, CLEAN SUB, BASS, MORPH with them (they
  stayed under its name while there was no way back); kept: the volume, the steps, FX1, FX2, the knobs' functions. The card says OWN until the
  wheel is turned: the built-in a kick came from (0.9.2, `kick_lab_t.pre`) is no longer on the page, `kpre_mem` still knows it (S6: is that
  memory still as built?). TONE is DARK / RAW's name on the screen (the Studio still reads DARK RAW, `K2_NAME`), its middle 0, where it stops a
  moment as at an OFF. Its first bar was the VOLUME's. Scenarios kickown, presetcopy, kick20, kickkeep; probe mkpre, commands kfn, mkmake, memhash.
- **COPY K1 to K20 are back on SOUND's PRESET** (27 Dec 2026, VERSION 31, every firmware; FLEXOR: "Il y a un problème, dans les presets de kick je n'ai
  plus copy kick***"): past the eleven built-in kicks, the kick in hand skipped, an end at COPY K20 (COPY K19 on KICK 20). `mk_t.pre` is the wheel's place:
  1-11 built-in, `KPRE_CP` + n COPY K 1 + n. The copy is `kick_copy_from`, whole as SEL + ARP's paste (its FX1, FX2 and its knobs' functions too, the
  volume kept), but OWN stays: this kick's FX section and functions, which no built-in touches, are put by in `mk_t.rest` before the first copy and come
  back on the way to a built-in or OWN (`kpre_rest`; 972 B of SRAM). RAM only, as OWN is: a power-off, and the copy is the kick. SEL + ARP copies as
  before. Scenario presetk.
- The names of the sounds (24 Dec 2026, FLEXOR: "On va quand même trouver des noms un petit peu moins bizarres"): plain words, SUB, PUNCH, HIT and the few words each
  says, a list a line in ui/kick2.c (`K2_MODE K2_SAY K2_MOTOR`); BASE, DIRT the first two lines of tools/make_kicks.json (then `python3 tools/make_kicks.py
  app/ui/make2_tab.h`: 8 letters, none twice). Working names until FLEXOR says; what is saved is a place in the list, never moved. BASE 909 OLDSKOOL
  TERROR LOW GRIT KNOCK 808 DEEP REESE MOTOR GROWL GRAVEL (were GRONDE BETON HAMMER BOMB), DIRT CLEAN BLAST FAT SOLID HAVEN HEAVY ROAR ROUGH LIVE HARD
  FILTH SHORT (were GRAS BETON SLEDGE BRUT KICK 12 TERROR SHOT); COLOUR's STALL is SLOWING.
- MORE's SCREAM and SUB (24 Dec 2026, S2): what MOTEUR 2's knobs took the cards of. SCREAM's HIT, FADE and TAME stand where LOW, TONE and FIZZ
  did (`sk_byte(1, 1..3)`), and COLOUR where the SUB's TONE did, on the types that have one; the old values still sound: read byte by byte, on
  FLEXOR's twenty (KICK 10 14 15 16 19) and on the twelve and the second series made for them (K02 K04 K07 L01 S01 S02), SCREAM's three move the
  kick by up to 20 to 25 dB in a third of an octave with SCREAM turned up, 0.9 at most with it at 0; the SUB's TONE up to 10 dB, bare, on GROWL to
  GRIND (SAW, DEEP and REESE don't read it). So nobody could turn them any more: MORE has them, SCREAM: KEEP SUB (Hz kept out of it), FROM (Hz), PUSH,
  not heard while SCREAM is at 0 (they turn, and say so); SUB: TONE, on a type that has COLOUR on its card. ui/kickpage.c `K_O` (four addresses that aren't a part's:
  17.2-17.4 and 1.4 as they were before MOTEUR 2), `ka_in ka_out`, kick2.c `k2_old`. Left hidden, as decided: a layer effect's second setting (the
  Studio has it; 0.9 dB at most on the one kick that uses it). Proof: `kreach` (host.c) walks every card and every row of MORE and says each setting
  of the kick in hand that nothing moves; scenarios kickreach (on both lists), kickmore.
- A PRESET tab first (29 Nov 2026, FLEXOR: "le même principe du préset qui prend le premier carré du premier onglet ...
  un onglet uniquement préset ... si pas de place dans les onglets de kick, mettre juste un p"): ui/kick.c KSECTS 8, the
  first section "P" {KP_PRESET} (ATTACK from CLICK: 7 8 3 4 30 33; ui.kpos[8]); EXPERT's drums the first section
  "PRESET" (ui/perc.c PSECT_*, pg 3 = BEGINNER's page PRESET FX LEVEL DECAY, ui.ppage `PP_PRESET_PAGE` 10, `perc_algo`
  every part in the sections' order), app_ui_init opens the drums on it; the snare's eight tabs pad 1 gap 1. The kick
  scenarios' SELECT counts from the opening one more (P), the drums' ALGORITHM counts one more (PRESET).
- PRE EQ anywhere, K4 RESET (27 Nov 2026, 0.9.92, FLEXOR: "placer les 3 points des EQ absolument où je veux ... une
  option reset, avec 5 tours de potard"): each PRE band's FREQ 20 Hz .. 12 kHz (ui/kick.c KPX_FLO / KPX_FHI {-24,-59,-87}
  .. {86,51,24} semitones from 80 / 600 / 3000 Hz, kick.c FLO / FHI the same; the knob functions' frequencies follow), K4
  RESET on PRE L / M / H (KN_KICK "RESET"; `kpx_rn` / `kpx_rt`: five detents right within 2 s, a detent left starts
  again, the foot TURN 5X > / n MORE >): the band's DB, FREQ and Q back to 0. Room: the splash's near-black dither
  specks smoothed (tools/make_egg.py `--smooth`, greys 0-2 only, nothing seen; regenerate it with `--fit 240x228
  --smooth`): 1,205 B; image 580,524 B (~1 KB left). Scenario prereset.
- PRL PRM PRH; the layers' effects beside their layer (26 Nov 2026, 0.9.87, FLEXOR: "PRL PRM PRH comme onglets avec
  chacun ... DB, FREQ, et Q ... faire des pics comme je veux"; "SFX, PFX, GFX et CFX après leur paramètre ... afin de
  libérer de la place dans DIST"): KICK › DIST's PRE EQ a part a band, KP_PREQ (PRE LOW, PRL), KP_PREQ2 (PRE MID, PRM),
  KP_PREQ3 (PRE HIGH, PRH; after KP_XSUB in the enum, its part KP_PART_PREQ + 3 = 38, KPARTS KP_BASE + 28), each K1 DB,
  K2 FREQ, K3 Q (ui/kick.c `kpx_knob`, `kpx_q`, `kpx_qv`); LOW's and HIGH's Q `kick_px_t.eq_qe[2]` (rsv[0..1]: 0.8 x
  2^(q / 4), -8 .. 12, 0 as always, bit for bit). KSECT rows of 11: ATTACK PRESET CLICK CFX PUNCH PFX STACK TOK, BODY MIX
  SUB SFX GRIT GFX SYNTH SYN+ MACRO OUT, DIST DIST D+ SCR PRE L PRE M PRE H XSUB (the chips; FLEXOR: "PRE L PRE M ET pre h", PRL PRM PRH at first). Host `kset px.ql / px.qh`; probes pxql pxqh;
  scenario prexsub (fxmem synth kpreset kickcopy klab kicklab2 encfast's ALGORITHM counts moved). Image 580,800 B (764 B
  left). The VST's PRE EQ card (eqPreFor) reads the new names (PRE LOW ..). 0.9.91 (FLEXOR: "la fréquence qui bouge ... le son reste
  pareil"): kick.c read the band's Q into the frequency's variable (`fs`), so FREQ did nothing in 0.9.87-0.9.90; its own
  `qs` now, and the engine test moves MID's FREQ and Q (each must change the kick).
- PRE EQ and SUB SPLIT (26 Nov 2026, 0.9.82, FLEXOR: "l'eq avant la disto ... et le sub séparé"; GABBERKIX's ideas
  only, its code GPL: never copied): KICK › DIST's last three parts (DIST: DIRT until 0.9.81, FLEXOR) (KP_PREQ, KP_PREQ2, KP_XSUB; parts KP_PART_PREQ
  35..37, KSECT rows of 10 now): PRE EQ K1 LOW, K2 LO FREQ, K3 MID, K4 MID FREQ; PRE EQ + HIGH, HI FREQ, MID Q (0.9.83,
  FLEXOR: each band beside its frequency, ui/kick.c `KPX_KNOB`; the KICK EQ's names: the VST draws its curve); SUB SPLIT X FREQ (OFF, 40..300 Hz), SUB LEVEL, SUB DIRT, SUB DECAY. kick.h
  `kick_px_t`, `kick_set_px` (klab_send); kick.c: bells on the layers' sum before `d = y * c->g`, an LR4 crossover
  (two Butterworth SVFs each side) whose lows come back after TERROR 2; all 0 bit for bit. Each kick's in `kx2.px`
  (appended to kx2_t, `kpx_at`, PX_TAG 0x82), copied with COPY, cleared as TOK. Drawn in frequency (ui/kick.c
  `kpx_picture`). The KICK and drum pages' layout (FLEXOR: "priorité à la forme d'onde et aux visuels ludiques"; gauges
  alone went too far, "remets les carrés d'avant mais optimise leur place", "n'affiche pas les effets des black
  keys", "remplacer la ligne de knob du bas par les carrés"): main.c `edit_page()` (the KICK menu but CLASSIC,
  the drums' big view): draw_foot draws the cards there (kick_cards, perc_cards: name, value in FONT_B, bar; 48 rows
  from y 192), no black keys' row; a key held or SEL (sel_foot, shown, x2_focus, kil_focus) its knobs as before;
  the picture KV_PH 148 rows (KV_MID, KV_AMP; perc.c PW_MID, PW_AMP). Every other page's foot (FLEXOR: "garder le
  carré sans la barre quand ce n'est pas pertinent"): main.c `foot_card`, each knob a card under the black keys'
  row, a fader where `foot_norm` (HOME, GENERATOR, CHAOS, ARP's AMOUNT, MIX, the FX slots) or `sk_norm` (SEL) knows
  it, from the middle for the DJ filters (`foot_bip`); the knobs' arc gone; GATE OFF at the top (0.9.83, FLEXOR: no jump to 95 %). A new
  continuous knob: give foot_norm it. DIST's chips short (DIST D+ SCR SFX .. CFX PRE PRE+ XSUB, FLEXOR). Host `kset px.*`; probes pxlow ..
  xdec; engine test; scenario prexsub. Image 567,556 B, RAM 94,892, pool 337,816.
- KICK menu by anatomy (10 Nov 2026, 0.205, FLEXOR's choice): KSECT ATTACK, BODY, TAIL, DIST (DIRT until 0.9.81), FX1, FX2, MORE (kick.c;
  0.9.29, FLEXOR: FX1 and FX2 sections of one part each, ALGORITHM there the effect's parts (`fx_part_turn`, the FX page's chips), no ksect_row on them; MORE (KNOBS until 0.9.28) 21 27 22-25 31 11 12: KNOBS, ASSIGN, K1-K4 SET, TOOLS, EQ B, EQ S, nine parts (KSECT rows of 9; `ksect_row` narrows its margins to fit); KNOBS' STYLE named ASSIGN in 0.9.2);
  app_ui_init opens it on ATTACK's PRESET (0.253, FLEXOR: KP_PRESET, part KP_PART_PRESET, K1 the built-in kicks alone; ui.ksect 0; 0.205-0.252 on BODY's MIX); the parts in a row at the
  picture's foot (0.264, FLEXOR: SELECT the tabs at the top, its sections, kick_sect_turn; ALGORITHM those at the
  bottom, its parts; EXPERT's drums: SELECT round SN HH CP, the KICK by SEL + EDIT; 0.266: EXPERT's EDIT goes round the sounds, KICK SN HH CP) (kick_chip; 0.207: a full-width bar of tabs, FONT_T if it fits, the wave up: its middle y 45, 29
  px each way). Views (ui.kview, EDIT held): RGB (kick_rgb, 500 ms), WAVE, then CLASSIC (ui.kclassic); 0.231 the drums'
  big view too (perc_rgb into kv_rgb, shared: kv_sig / pw_sig say whose), one state for all.
- KICK 1-20 (0.9.2, FLEXOR): `KICK_MEMS` 20, `KMEM_A` 10 (the first ten's arrays as saved before); 11-20 in `km2`
  (OBJ_KMEM2 = OBJ_NG0, pool RAM); always reach a memory through `kmem_at`, `ksmem_at`, `kx_at`, `kxh_at`, `klmem_at`.
  Each kick's PRESET name: `kick_lab_t.pre` (1 + OUT K4's place; 0 the memory's own built-in, `kpre_mem`).
  Each kick's FX section (EQ B/S, FX1, FX2: set.keq, kfx, kfxx, kmbc) is its own since 0.9.26 (FLEXOR): `kfxm`, 16-bit
  packed, OBJ_KFXM = OBJ_NG0 + 1 (0xBA000), `kfx_put` / `kfx_get` in kick_mem_go and COPY; SAVE writes 9 objects. In the
  KICK menu PRESETS is the kick; SEL + PRESETS K1-K4 SET's function, ASSIGN's style; in its FX section (0.9.29, FLEXOR) PRESETS the effect (FX1, FX2; nothing on EQ B, EQ S), SEL + PRESETS the kick. SEL + ARP there (and on a drum's page) copies, then on another kick pastes (`kick_clip`, `perc_clip` in main.c; `kick_copy_from`), GROOVE elsewhere. SEL + ALGORITHM where ALGORITHM is the break: BREAK TIME (`sel_bt_page`); SEL + PRESETS the kick on HOME, PATTERN, BREAK, MIX, OVERLAY, SYSTEM but SETUP / EFFECTS; SETUP's PRESETS SEL WHITE on / off (0.9.70, FLEXOR: off for every mode, EXPERT only; app.c `swk_on`, set.rsv6[2] bit 3, untagged OFF; off, ARP's SEL WHITE tab is gone, SELECT passes over it; the skin before); SEQ's ALGORITHM every lane top to bottom, round (`seq_lane_step`), SELECT the views FULL, DRUMS, SETTINGS (`seq_view_turn`; SETTINGS is GP_FILL: SWING, BREAK ROWS, FOLLOW in bk[17] `BK_SEQ`; 0.9.31, FLEXOR). SONG › DROP K2 AFTER: SAME (0.9.55, FLEXOR: `DROP_SAME` 0xFF, the pattern playing again), NEXT, P1-64. TRACKS: a DROP item's K1 its build's kick, K3 its STUTTER (`b_stut`, bit 0 of its `trk_brk` byte), K4 GAP KEEPS (`b_gapm`, bits 1-2: NOTHING, BREAK, DRUMS, ECHOES); FLEXOR wants more drop settings later. SONG › DROPS (0.9.58, FLEXOR, tpage 7, last): DROP 1-8, each a whole drop (`steps.dm[8][12]`, dm_put's order: DROP's, BUILD's, BREAK's bk[18], [11] its GAP KEEPS, BREAK K3), the one selected in set (`steps.dsel`, `drop_go` swaps as kick_mem_go; store_all puts it back first; DM_TAG, an older save every drop as its settings, `drops_init`, RESET ALL too); keys 1-8 / K1 pick, K2-K4 BUILD, STYLE, AFTER; SEL + ARP copy / paste (`drop_clip`); a track's DROP item: K2 END, EMPTY, DROP 1-8, DROP, P1.. (its drop in bits 3-6 of its byte, `trk_dropn_of`, selected as its build begins; `trk_dbars` its bars); JET's line OVL_LINE 256 (it reads 208 at most) freed 3 KB of pool for it. SONG › BREAK (0.9.50, FLEXOR, tpage 6 after BUILD, TORDER): K1 the break in a build STILL / ROLL (main.c `build_stut`: the STUTTER style's R8 R16 R32 roll, over any style), K2 ROLL FROM (start, half way, last quarter); bk[18] `BK_BROLL` 0xE0 | bits.
- WAVE TYPE (`set.wstyle`: REKORDBOX / SERATO; HOME › SETTINGS K2 alone since 0.9.25, GLO EFFECTS' K3 before; SYSTEM shows
  none of HOME's SETTINGS any more, FLEXOR; common.c serato_col; the kick's RGB and cdj.c) and EDIT
  VIEW (KICK › KNOBS › TOOLS K3 since 0.9.29, SYSTEM › EFFECTS K4 before; `set.kfocus`: the whole kick / the part edited: kick.c kv_ms, kv_kick) (10 Nov 2026, 0.206).
- EDIT ZOOM (0.216, FLEXOR: "a wider view"): `set.ezoom` (appended after `tut`; 0 AUTO), KICK › KNOBS › TOOLS K4 "DRUM ZOOM" (0.9.29; SYSTEM › EFFECTS PRESETS before),
  EZ_MS[] in common.c (250, 500, 750 (0.257), 1000, 1500, 2000 ms; read with `ez_idx()`: EZ_TAG | index, an older save's 3.. one on): kick.c kv_ms() and perc.c draw_perc_big's pw_ms; the time drawn under the HZ.
  The picture's cost grows with its time (kick_rgb ticks the kick: 2 s = 88,200 samples a redraw, main loop only).
  (25 Dec 2026, the next LOAF BREAKER: its card went with TOOLS, and a save that held 250 MS or 2 S kept the kick's and the drums' pictures at it with no hand
  able to put them back. With CUT_VIEWS `ez_idx()` says AUTO; the byte stays in the save, unread, as the plan's section 5 has it. Scenario oldsave.)
- KICK › MORE › CPU (10 Dec 2026, FLEXOR: "un onglet avec une vision d'ensemble des paramètres et de leur pourcentage
  ... pour pouvoir en éteindre un ou deux si jamais ils changent pas grand chose au son, mais que ils prennent de la
  place sur le CPU"): MORE's last part (KP_CPU, KP_PART_CPU KP_BASE + 36, chip CPU; kickknobs / klab's ALGORITHM counts
  one more). dsp kick.c `kick_cost` / `kc_cost` (kick.h KICK_CO_*): kc_make on the kick as the engine has it, each
  stage's weight a sample when on, host instructions measured 10 Dec 2026 (VOICE 476, DISTO 167 + SCAN 24, SCREAM 87,
  SCREECH 33, PRE EQ 28 a band, SUB SPLIT 80, HARMONICS 60, WRECK 61, DRIVE ENV 16, RUMBLE 64, CLEAN SUB 19, TAIL SPLIT
  55, a layer's FX 21, TAIL FILTER 21, ASYM 19; STACK its second voice's sum): re-measure (the scratch ablation, a
  stage taken out of a kick with all on) when the voice changes. app.c `kick_t24` / `kick_pk24` / `kick_nb` (plat_ticks24
  round kick_render each block); ui/kick.c `co_poll` (kv_poll, a second: the mean and longest block as tenths of % of the
  block, playing only), `co_picture` (two columns of eight in CO_ORD's order: bar against the kick's whole, the share
  of the CPU playing, of the kick stopped; "-" unused, OFF), K1 STAGE (`co_sel`), K2 ON / OFF, K3 GO TO (`co_go`: the
  stage's page), K4 nothing (ALL ON taken out the same day, FLEXOR: "dangereux"). The switches: each kick's set2.kps[].co (kick_ps_t's first test bytes: co_tag CO_TAG 0xC9,
  co[2] a bit a stage from DISTO; COPY, PRESET, RESET KICK as kps), app.c `co_mask` / `co_off` / `co_put`, applied on the
  copies handed to the engine (kick_sw, `kick_syn_sw`, klab_send, the CLEAN SUB): heard whatever the layout; a stage's own
  page turned clears it (`co_touch` in kick_knob_turn). Probes comask cosel codisto cotot; scenario kickcpu. Image 567,944 B.
- KICK › MORE › LEVEL (17 Dec 2026, FLEXOR: "les kicks souvent sonnent avec des volumes différents ... un procédé fiable
  pour avoir un volume similaire sur mes kicks"; his live: two FM-1s alike but their breaks, into a Teenage Engineering
  mixer at fixed levels, "il faudrait vraiment que le kick soit l'élément principal"; "Go mesure et MATCH"): MORE's
  last part (KP_LOUD, KP_PART_LOUD KP_BASE + 37, chip LEVEL; kickknobs / klab's ALGORITHM counts one more). The kick as
  heard measured on the FM-1 itself: one beat at the tempo (150-600 ms; a RUMBLE: the second beat, its line fed by the
  first), its KICK EQ (brk_fx.c `brk_fx_kick_eq_on`, on a state of its own), K-weighted as the breaks' -12 LUFS
  (`brk_fx_kweight`, BS.1770's). A slice a frame, playing or not, since 18 Dec 2026 (it was whole in one frame, its
  RUMBLE's 8 KB line on the stack, MATCH ALL a kick a frame): dsp kick.c `kick_hear_make` (the engine's kick at VOLUME
  1 into a kick_hc_t on the caller's stack, made again each slice, hashed; its RUMBLE's line in samples |
  KICK_HEAR_RUM), `kick_hear_start` (the voice in brk_pic_mem), `kick_hear` (n samples, the line in the caller's pieces:
  kick_line_t, up to KICK_LN_N 8), `kick_hear_hit`, `kick_hear_room` (brk_pic_mem past the voice); kc_make takes the
  beat (the render's p_spb, LEVEL's own). ui/kick.c `lu_run` (`lu_poll`, from kv_poll each frame): 128 samples at a
  time within KV_BUDGET_MS, its state `lu_job_t` in brk_pic_mem; the line (1,024-4,096 samples) in memory idle
  meanwhile (`lu_line`): brk_pic_mem's rest, the pictures' kv_*_n, then lb_bu_buf unless a group is parked (seq.c
  pat_go and a restore's scratch take it back: `lu_free_bu` drops the measure), then the view not shown's words (kv_rgb,
  or kv_px + kv_wave; `lu_cancel` clears what it took); not enough (a group parked, a long RUMBLE): `LU_WAIT`, MEASURED
  AT THE NEXT STOP. brk_pic_mem one user at a time: the measure waits while a picture shown is worked out
  (`lu_pic_busy`) and drops the others' jobs as it begins; a picture begun drops the measure (`lu_cancel`: kick.c
  draw_kick, perc.c draw_perc_big). Measured again when `lu_hash` changes (the kick, its KICK EQ, the beat: `lu_win`,
  `lu_tx`; under ext_active() the clock's fit moving the tempo less than `LU_HYST`, a BPM, changes nothing), the page
  shown or MATCH asked (`LU_PEND`, the Studio's headless too); until whole the reading grey, MEASURING ... (`LU_OLD`),
  K2's card WAIT. `lu_heard` (+ VOLUME + TRIM as dB). The RUMBLE's line pointer is kc_t `rbuf` and its place kv_t
  `rpos` (rum_pos gone: the voice's own; bit for bit). Each kick's LEVEL TRIM (app.c `lu_trim`, set2.kps[].old[0..1]:
  LU_TAG 0xD8, half dBs -48..24) on the kick handed to the engine (kick_sw: volume x it; kc_make's vol clamp 0..4 now),
  the TARGET set2.chn_off (`lu_target`: LU_TTAG 0x80 | (-4 - LUFS) x 2, untagged LU_TDEF -9.0; its name boxed within
  2 .. 238 px at either end). K1 TARGET, K2 MATCH (`lu_res`: LU_OK, LU_SILENT and LU_VOL0 no TRIM touched, LU_HIGH /
  LU_LOW the TRIM at +12 / -24 dB and the kick still under / over; `lu_say` two lines of 23 at most; a MATCH waiting,
  LU_PEND, is its kick's alone, `lu_back`: another kick picked or K4 TRIM turned drops it), K3 MATCH ALL (five right,
  stopped; `LU_ASK`, begun in lu_run where the page is the FM-1's own, else OPEN LEVEL ON THE FM-1, in BEGINNER (no
  LEVEL on its KICK menu) easy_no's IN EXPERT: SETUP K3; `lu_all` the kick + 1, `lu_back` the one it began on, `lu_cnt`
  those silent + 32 x those at a limit, told at its end; kick_mem_go takes no A/B meanwhile; `lu_all_end` /
  `lu_all_stop` back on its kick, MATCH ALL STOPPED: the page left, PLAY, a MIDI Start, SAVE (store_all; AUTO SAVE
  waits), a kick picked, the kick changed elsewhere; and first of all any press, any turn but LEVEL's own K1-K4 alone
  (main.c input(): `lus`, then the press or turn acts on the player's kick, never the one measured; one that leaves
  LEVEL says MATCH ALL STOPPED last, one that stays its own message), any Studio edit but LEVEL's own knobs
  (app_sysex's ed_turned); LEVEL's knobs wait), K4 TRIM. Its state one object, `lu_st` (in .data: its bytes merged
  among the others' cost 16 B of SRAM), cleared whole by `lu_reset` (app_ui_init). Measured on the host: the kicks
  matched at -12 come out within ~0.5 LU of each other (5 LU apart before), at -9 within 0.5 but the 909 (~1 LU under:
  the limiter, its peaks); breaks and kick share the scale (a kick at -12 about as loud as a break). Probes klu klu1
  klutrim klutgt kluall luon lubegun kabsig luclash luneed lufreed; host commands expect_msg, lu_step N, ext_tempo X10,
  kick_part P; scenarios kickloud levelslice levelall; tests/engine/fuzz_engine.c's level part (the line in pieces
  against one piece, bit for bit); tools/soak_wide.py's LEVEL (--no-level: the script as before). Image 572,680 B on
  c10bf64 (+2,896 B: lu_run 902, lu_done 376, lu_line 210, kick_hear 200, input() 188 ...), 559,240 B with the
  Huffman-coded bank (merged 18 Dec 2026), SRAM free 3,284 B (the CUSTOM BLACK SPLASH SFX VINYL 578,748 B, 558,668 B
  merged). Not in VST-X (its own engine).
- AUTO GAIN, PRESET › LEVEL (24 Dec 2026, KICK › MORE › LEVEL in the CUSTOMs first; every firmware with LOAF's kick since the next
  LOAF BREAKER's S2, OFF until it is turned; FLEXOR: "il y a des kicks que je tords beaucoup et donc qui
  ont des différences de volume qui sont assez élevées. J'ai eu du mal pour l'instant à utiliser le système de LUF"; "si
  je passe d'un kick de 909 basique ... à un kick sur lequel j'ai mis des EQ de fou ... je veux garder les sonorités de
  l'un et de l'autre ... un système pour que les niveaux soient automatiquement un peu plus égaux ... pas quelque chose
  qui au final me dessert"): one setting in place of TARGET, MATCH, MATCH ALL and the LUFS. app/lb_custom.h `LB_AG`: 1
  on every firmware with LOAF's kick, 0 on the GK and BREAK (LEVEL as in the entry above; dev / loaf had it until 0.9.138). Why LUFS failed: a twisted kick is heard 6 to 15 dB over the plain 909
  (their twenty, over the beat; 3 to 14 by its loudest moment) while the meter, after the limiter, says about the same.
  - The page (ui/autogain.c, included by ui/kick.c): the twenty as bars, as loud as each comes out to an ear, the plain
    909's line, a tick over a bar without AUTO GAIN; K1 ALL KICKS (VOLUME), K2 AUTO GAIN OFF / A BIT / HALF / MOST (a
    third, half, two thirds of what a kick has over the plain 909 taken off it; HALF the one to try first; OFF to start
    and after an update, bit for bit as before), K3 TRIM only on a kick that has one (a MATCH of before, MAKE), K4 THIS
    KICK -12..+6 dB, the player's own say, whatever K2 is on. Page shown and stopped, the kicks not heard yet are heard
    one after the other in silence (`lu_poll`, `ag_go`: the twenty in 12 s at 230, 17 s at 160); anything done stops it
    (`lu_all_stop`, where MATCH ALL's was; `lu_all` is `ag.roll`).
    What is struck over it (PLAY, a white key, a note) is a first kick (25 Dec 2026: dsp `kick_gone`, `brk_fx_kick_gone`, in the block of that hit: the voice, RUMBLE's line,
    LAST, the KICK EQ and the KICK FX as when the power comes on): it faded out of a sample nobody had heard, 6 ms of another attack, and was a roll's; 0.9.138 too. The same
    samples as PLAY from another page, on FLEXOR's KICK 9-20. The ear lets that one go too (`ag_hear`: up to 5 dB off). Scenario agsilent (both lists), tests/engine/test_hits.c
    `test_gone`. A key, a button or SEL or REC (held, locked, their card up) keeps it from listening (main.c `input`): the layer's figures were those of the kick being heard,
    another one each 0.7 s. Its clock is odd as `input`'s (`lu_poll`, `| 1u`): even, a key held began the listening in its own pass and was mute, on every even millisecond of
    the FM-1; the plain simulator draws on odd ones only (tools/san_sc.sh doesn't: agsilent falls there without it). One hearing in silence, KICK 4 of a new FM-1: 81 to 84 half dB, 83 as it plays (thirty-two hearings): how far a hit is from the one before moves it.
  - The ear: dsp `brk_ear`, on the kick's bus after its FX1 / FX2 (app.c `ag_hear`), one sample in four: a limiter of
    its own, two splits (300 Hz, 3 kHz), (0.304 lows^(1/8) + 0.654 mids^(1/8) + highs^(1/8))^8; a beat from each hit,
    the first let go, four averaged, then no work until the kick changes. About 1 dB (sd) from three models of the ear,
    K-weighting 3 dB. Not counted: a beat cut short (a roll, X2 ..), the vinyl, a note of its own over two semitones,
    CROSS, CRACK, an effect shed, KICK EQ OFF.
  - The gains: dsp `brk_fx_even`, `brk_fx_even_out`, after limiter 1 (before it a twisted kick, far over it, hardly
    moved): the kick's (`ag_db`, over `AG_REF` -8.4 dB, downwards only) in ~2 ms; the rest's (break, drums, throws,
    echoes, crash, COMP's threshold: `AG_REST` -8 dB x the same share, constant: the kick keeps its place over the
    break) in ~70 ms. Taken as another kick comes in, held while it stays: no knob, no black key moves it. A kick never
    heard: the rest's gain. Drums THRU the chain: no gain at all (NOT WITH DRUMS THRU FX), the kick not told apart
    there. The public's snare, hat and clap share its bus: `less` tells them apart.
  - Saved: set2.agm 0x80 | 0..3 (in set2's padding: the object still 3,800 of 3,840 B; untagged, `ag_fix` clears the
    three below once); kps[].old[3] (1 + half dBs from -40, bit 7 to hear again), old[4] THIS KICK, old[5] heard in
    silence (a save from before 18 Dec 2026 starts with none known: app_init): COPY copies them, a built-in PRESET
    takes its table's (`ag_made`), RESET KICK clears them; a reading alone is never a change to save. An older firmware
    carries them all unread; the TARGET (set2.chn_off) stays, unread. MAKE sets its TRIM by this ear (make2.c MK_EAR
    70: over its pairs, a kick made within 2 dB of its own 60-66 % of the time, 57-59 % by the LUFS; ~2.5 dB lower than
    before from their kicks); a TRIM already saved does what it did.
  - The Studio's card: editor.js (its lists, SUBTITLE). Probes agread agold agsil agown klutrim agm agroll aggain agrest
    agnext aghush agon; scenario autogain (the CUSTOMs' CI; kickloud levelslice levelall the public's), test_autogain.c,
    fuzz_engine.c, soak_wide.py --autogain. BLACK 580,504 B (1,060 left, 704 before), SRAM free 9,904 B (10,112); KICK 9's
    block +0.5 % on OFF, +3.6 % on (host). On, the whole is 3 to 5 dB quieter: MASTER up, or MAX OUT (-3 to 0: 3.0 dB
    back); two FM-1s, the same K2 on both.
  - Checked by a second pair of eyes (24 Dec 2026, the simulator only): on OFF the sound is the same to the sample, on
    FLEXOR's whole set and on every scenario, but for the TRIM that MAKE gives a kick made from now on. FLEXOR's twenty,
    from the quietest to the loudest: 6 dB today at 230, 4 on A BIT, 3 on HALF, 2 on MOST. 59 other twisted kicks, five
    models of the ear: the plain 909 under the middle one 8 to 12 dB today, 3 to 7 on HALF. The kicks keep their place
    over the break and the 909 gains 6 dB of it. What stays: a kick turned quieter than the 909 is not raised (THIS KICK,
    up to +6 dB); the black keys are never made up for (FLEXOR's choice); MIX › ROUTING K2 to THRU while it plays jumps
    by 5 dB. The before and after on FLEXOR's own kicks: a private artifact, "Volumes avant après" (BgqFYriMhvMzYiuNxzngpq).
  - A new FM-1's twenty have their readings before they have played (24 Dec 2026, S2): KICK 1-11 `ag_made`'s table, KICK
    12-20 `fact_kick`'s FR (ui/factory.c): LEVEL's twenty bars are there, and AUTO GAIN is right from the first hit.
  - Not in the VST (its path, LB_BIG, compiles, never run) nor VST-X (FLEXOR to say).
- **MAKE leaves REV BASS's START and CURVE where they rest** (25 Dec 2026, for VERSION 11): a BASE put every field of its half at 0, `set.kbass[2..3]`
  too: 12 % BEAT and SLOW on every kick made by MAKE (KICK 12-20 of a new FM-1 among them), instead of 37 % and SHARP; not heard while REV BASS is OFF,
  it was found there the day it was turned on. ui/make2.c `mk_half`'s last lines; probe `kbrest` (5050), scenario kickmake. No kick sounds otherwise.
