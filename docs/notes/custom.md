# The CUSTOMs (BLACK, ORANGE, GK) and the editions (KICKER, BREAK)

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **TRICKS, MY KEYS, EFFECTS, KICKS: WHAT THE SCREEN SAYS, REPAIRED** (28 Dec 2026, in the simulator; the BLACK alone, `LB_MYK` / `LB_FX2`; no sound moves):
  - *Two rhythms latched, one on MY KEYS, one on KICKS*: MY KEYS' is heard (`my_rhy`, as before) and a key pressed on KICKS says MY KEYS, ITS RHYTHM PLAYS in place of its own steps (`kk_press`; its tile still lights: it is held, or latched); MY KEYS' let go names the one of KICKS that is heard again,
    OFF when there is none, or KICK KEYS at OFF (`my_down`). Scenario tworhythms.
  - *Stopped, a trick's key tapped* left the strip as if the trick still came, and *after STOP* its line stayed where the break was: `ts_poll` asks for the strip when the trick heard, the one waiting or PLAY / STOP changes; `ts_strip` stopped has no line, a trick that waits stands at the 1. Scenarios trickrest, trickstop.
  - *KBR holding the break out*: a trick's white key says THE BREAK IS KILLED: KBR (`ts_press`), as a TRK black key. Scenario trickkbr.
  - *An effect at AMOUNT 0*: a white key says ITS AMOUNT IS AT 0 (`WY_ARP0`), no knob: AMOUNT is K1 on EFFECTS and MY KEYS' SETTINGS, K3 on ASSIGN; an ARP black key keeps AMOUNT IS AT 0: K2. Scenario arpzero.
  - *An empty key of MY KEYS* says ASSIGN K1: ITS PAGE on both parts. K1 giving the page on SETTINGS too was not taken: at the first detent the key has a page and K1 becomes that page's first setting (a slice's LENGTH, PERFORM's own): the next detent of the same turn would change it. Scenario myempty.
  - *SEL's card* says REC X3: CLEAR THIS KEY on MY KEYS, nothing on its PERFORM part (`sel_own`). Scenario mycard.
  - *A TRK black key's picture* follows K2 for FREEZE (PIECE), HALF SPEED and REVERSE (SPEED) (`fx_bar_of`'s SP; as they start, the picture of before). Not SLICE LOOP: its LENGTH says after how many 16ths its row of eight begins again, not how long a piece is (AUTO, 1/2 and 1 BAR are the
    same hits, brk.c `tk_tok`): a period drawn from it would be false. Scenario trkpic.
- **TRICKS' keys and the public version** (28 Dec 2026, public; in the simulator): HOME K4 turned there, then SAVE, wrote its byte for older firmwares over TRICKS' mark (`HK4_RSV`, 0xD2 or VERSION 14's 0xD1): back on the BLACK, the sixteen keys were at
  their first. `home_k4_set` leaves those two alone; its own are 0xA0-0xBF and 0xC0-0xC2, and set2.hk4 is what is read. Scenario hk4keep. MY KEYS are still lost by a SAVE on a firmware without them.
- **MY KEYS' SLICE GOES ON WHEN PERFORM IS LEFT** (28 Dec 2026, in the simulator, #96; scenario myslicego): as PERFORM is left, the slices of the white keys down are let go; those of keys held from another page were too (main.c, `input`'s end), so a slice held
  on MY KEYS stopped under the finger. Only a key pressed on the slices (`ui.pgw` 0) ends its own. In the public version the same line spares a MIDI note's slice (scenario midisame).
- **MY KEYS: TWO MORE REPAIRS** (28 Dec 2026, in the simulator; the BLACK alone; scenario myhand):
  - *A black key's function latched on a white key, the key then changed or emptied*: it stayed on with nothing to stop it. `my_put` lets go of what is latched (`bk_release_all`, as ARP's KEYS at each change) when no key at all does that function any more; one that
    another black key still does, on any layer, stays.
  - *ONE KICK held on PERFORM's part* took K1, K2 and K4 (TIMING, REPEAT, PITCH, saved with KICKS): `held_nth` gives them on KICKS, ASSIGN and SETTINGS alone.
- **MY KEYS, TRICKS: REPAIRS** (28 Dec 2026, in the simulator; the BLACK alone):
  - *A key of MY KEYS once a rhythm* went on playing a kick rhythm, the pattern's kicks out, when pressed as an effect, a slice or a trick; and on LATCH, on the press that puts it off while the finger was
    down: `my_up` lets `my_kr` go. Scenario mykeysghost.
  - *One press in 64 did nothing* while the same trick was heard: the words' count gave the same number twice. `ts_n` goes round 1 to 63. Scenario trickcount (probe tkmiss counts it).
  - *A ONCE played again by itself* when another trick was over, its finger still on the key: `ts_else` takes a key down only if it PLAYS HELD. (A ONCE put off by another key before it was heard doesn't come
    back either: as a tap already did.) Scenario trickonce.
  - *A trick latched at the BAR's or BREAK's END, another taken back over it, START turned meanwhile*: the engine began again from the last word it had been given, one without an effect; the trick was lost and
    TRICKS' picture read TK_LAB[-1] (the simulator crashed). brk.c keeps each word as it was asked (`tk_req` the one waiting's, `tk_own` the one playing's) and begins again from that. Scenario trickback, test_tricks.
  - *A trick heard lost its own setting (HALF SPEED's and REVERSE's SPEED, RANDOM's PITCH) as another key was pressed that waits*: `ts_pads` puts both on the pads, `ts_set` the one asked last, `ts_hrd` the one heard over
    it (FREEZE takes its PIECE as it begins, so there the one asked has the last word). The same effect on both keys: the second's setting comes a pass of the main loop after it begins. Scenario trickset.
  - *A HELD trick let go while another waits* went on, nobody holding it, until that one began (two bars at most): `brk_trick_end` ends the word heard and leaves what waits. Only when the other's START is over a BEAT:
    to a BEAT or less it goes on to it, from one finger to the next, no hole. Scenario trickheld, test_tricks.
- **MY KEYS, SETTINGS, NOTHING HELD: A TURN SWITCHES NOTHING ON** (28 Dec 2026, in the simulator; the BLACK alone): a CHAOS, BRK SEQ, KICK MODES or ROLL SUB key in hand, off by its own key: its knob put it on, on the break playing (held.c, "its own key held: heard").
  `held_turn`, nothing down: what has a card of its page is turned as on that page (`on_page`), the kick's modes and ROLL SUB have their switch put back; held, white or black, the knob still switches on. ROLL SUB's card is its amount, its key off or not (it said 0% while the knob moved it). Scenario myquiet.
- **WHITE KEYS: SLICES or MY KEYS, everywhere** (27 Dec 2026, VERSION 30, in the simulator; the BLACK alone, `LB_MYK`; FLEXOR: "mets un setting pour remplacer carrément
  les White keys qui slicent par my keys, absolument partout ou les White keys peuvent servir a slice comme dans perform"): GLO › SETUP, the PRESETS wheel (REC MODE's
  neighbour, `gl_two`), SLICES on a new FM-1, kept with SAVE: `kfxm.myk[17]` bit 1 (bit 0 PERFORM's long wave). RESET puts SLICES back.
  - *One place decides*: ui/page.c `my_over()`: the setting on, the page's door has no white keys of its own (`white(PG_ASK)`), and no break written step by step (SEQ, REC,
    stopped: its slices stay). There `pg_white` hands the key to `my_white` and notes R_MY for its release, so a key let go on another page still lets go. `pg_slices` is then
    false: no slice's knobs, no KEYS click. The lights: `my_lit`. PERFORM's sentence: MY_OVER.
  - A page with its own white keys keeps them: KICKS, TRICKS, EFFECTS, EFFECTS 2, SPLIT's GRID, BRK SEQ, SEQ's steps, GLO's SYNC and SCREEN; EDIT stopped, keys 1 to 4 the
    drums (the others MY KEYS). Notes coming in by MIDI stay the slices.
  - The knobs stay the page's while a BLACK KEYS function is down on a white key (`my_free`, every page but MY KEYS). SEL picks a key without playing it on MY KEYS alone.
  - *A black key too* (the same evening; FLEXOR: "Mets en place une black key qui s'appelle my keys, qui sert a changer les White keys en slice ou my keys en on off"): MYK,
    `BKF_MYK`, the number after TRK's, the cell after it on ARP › KEYS, any of the four rows: a press each, lit while on, the same setting as GLO's (saved with it). Not offered
    on a white key of MY KEYS. No layout has it: K3 puts it on a key.
  - Probe myall, scenario mywhite.
- **A BREAK'S SNARES AND HATS AS DRUMS** (VERSION 30): drums.md, first entry.
- **MY KEYS: BLACK KEYS, and the third part, PERFORM** (27 Dec 2026, VERSION 29, in the simulator; the BLACK alone, `LB_MYK`; FLEXOR: "j'ai besoin rapidement d'une version ou je peux aussi mettre les black keys dans les my keys de la custom"; "après assign et
  setting sur les onglets du bas, il y a un troisième onglet qui s'appelle perform, qui me permet d'avoir en fait les 4 knobs de perform au lieu d'avoir les réglages des différentes touches blanches"; "que je ne puisse en sortir que en appuyant sur Home ... il
  faut que le knob algorithme puisse changer les breaks, que le knob select puisse avoir l'effet qu'il a d'habitude ... C'est l'équivalent de si j'étais sur le menu perform, mais avec les white keys changés par my keys"; "Quand j'aurai glissé sur ce mode-là,
  et que j'y serai resté suffisamment longtemps, donc trouve un timing pertinent, je ne pourrai pas revenir sur les autres onglets en utilisant algorithme avant d'avoir appuyé sur Home").
  - *BLACK KEYS*, K1 PAGE's last: K2 FUNCTION, ARP › KEYS' list in its order but ARP, NOTE and TRICK (each black key's own; EFFECTS and TRICKS are pages here; **NOTE has no way in yet**). The key is pressed as a black key is: input() asks `PAD_BIT(f)`, and
    common.c `bkf_mask` answers for these keys too (`my_bkm`, `my_bf[16]`: what each white key pressed, kept for the pass its release is seen in). So LATCH, KIL's ways, X2's one-at-a-time and the picture held are the function's own, the same as on a black key;
    `bk_has` counts them (a DST or an XSB switched off stays so with no black key left for it). Held on ASSIGN and SETTINGS, the knobs are the function's; SETTINGS shows those four with nothing held (held.c `held_nth`, `my_hset`: as while held, since a key's knob may turn another page's card and a door never calls a door). Changed under the hand: the old one goes on
    until let go, the new one begins at the next press.
  - *Lights and tiles*: violet, a black key between two white ones, its three letters, no line under. Lit while the function is on, out when off (not the 2 4 .. 16 of the others); blinks while held.
  - *PERFORM*, ui.hkick 5: the cards, their turns and faders are home.c's; the picture the sixteen, taller. A second on it (`MY_STAY` 1000) and it stays (`my_lk`): the two others leave the row (`my_here`), so ALGORITHM is the break by page.c's own rule and the
    chips go; the header says PERFORM, HOME: OUT. A detent past it within the second goes on to ASSIGN. SELECT is HOME's tabs, as on PERFORM in the BLACK, SEL + SELECT the tempo, PRESETS the pattern; it still stays when its tab comes back. From another button HOME
    comes back to it, in PERFORM's place; HOME on it: out, on ASSIGN; HOME held 0.4 s: out, on PERFORM. Never kept past a power-off.
  - *There* a white key's function never takes the knobs (`my_free`; a real black key held does), SEL + a key plays it, SEL + REC does nothing. SEL + HOME: PERFORM's long wave in place of the sixteen, for this part alone, kept (myk[17] bit 0).
  - *Saved*: page 6 of the word, 1 + BKF_* from bit 3. An older BLACK reads those keys as empty. Scenario myperform; probes mybk, mylk.
- **What a player of the BLACK is told of the EQs** (27 Dec 2026, `LB_KEQ`; all five kept by FLEXOR on the listening page, 28 Dec 2026; VERSION 33; kick-sound.md and kick-menu.md, first entries). EDIT, KICK, EQ; a kick already saved plays as before:
  - *PRE EQ, K1 DB*: up to +30 and down to -30 dB (18 before): more room when the three bands are already in use. MID EQ stays at +-24.
  - *PRE EQ, MID EQ, K3 Q*, turned down to 0.20, a moment, then one more: SHELF. The band no longer is a hill, it takes all that is under its FREQ. DB down: the lows leave the dirt, it growls higher, drier, torn, and the kick's own lows go with them (to 10 dB at -18 on some): begin at -6 to -12; DB up: the SUB alone feeds it. Further left the SHELF has a peak at its edge, up to 4.00. PRE EQ is before the DRIVE, MID EQ just before DISTO.
  - *MID TYPE*, a page after MID EQ, a card a band: EQ (as before), CLIP (it cuts flat what it lifts before the next band and DISTO: its DB is how hard; one or two bands, four at +24 only hiss) or PHASE (it turns the wave round at its place without changing the colour: the dirt after it bites elsewhere, even at 0 DB).
  - If one is refused: its line in app/lb_custom.h at 0 (`LB_KEQ_GAIN`, `_SHELF`, `_CLIP`, `_PHASE`), the others stay. Its lines in eqshelf (GAIN, SHELF) or eqkinds (CLIP, PHASE) and in tests/engine/test_eqband.c or test_eqkinds.c go with it; the other scenarios pass with any of them out.
  - The site's Studio doesn't follow it (it is the public firmware's): no card MID TYPE, its PRE EQ graph stops at +-18, its Q at 0.20. Nothing is harmed; set these on the FM-1.
  - To start: MID TYPE, a band the kick doesn't use on PHASE, its FREQ from 50 to 100 HZ; BAND 1 and BAND 2 CLIP, 100 HZ +8 and 300 HZ +12 dB. MID EQ, band 1, 100 HZ, DB -6 to -12, SHELF 0.71. PRE EQ, LOW, 100 HZ, DB -12, SHELF 0.71; or 60 HZ, DB +18, SHELF 4.00. PRE EQ, MID, 300 HZ, DB +27.
- **What a player of the BLACK is told of the kick's third round** (28 Dec 2026, `LB_KM4`; all six kept by FLEXOR on the listening page the same day, of SLAM: "C'est très bien ça fait frenchcore (pas loin style préféré mais stylé)"; VERSION 33; how it works: kick-sound.md, first entry). In EDIT, the KICK's tabs; a kick already saved plays as before (but one saved with the first TORN: it has the new one):
  - *TAIL > END, MOVE*: what the dirt does up to the next kick. SLAM 1/2, SLAM 3/4: the dirt goes, the SUB alone, the dirt slams back. STROKES 3, 4: the dirt in strokes, harder and harder. SWELL: the dirt goes, the SUB breaks up more and more into the next kick. 3+3+2: two more blows between two kicks. OFF: the kick as it was. Best on a kick with DRIVE, DISTO or SCREAM.
  - *DIST > LAST, TYPE*: TORN, the wave sticks, then jumps. RIPS, it cracks closer and closer up to the next kick. LAST is how much of it.
- **What a player of the BLACK is told of the kick's second round** (VERSION 27, 27 Dec 2026, `LB_KM3`; what FLEXOR kept of it on the listening page; how it works: kick-sound.md, first entry). All in EDIT, the KICK's tabs; a kick already saved plays as before:
  - *DIST, LAST*: LAST has two characters now, K2 TYPE: ROUND (the one you know), PULSE (the dirt breathes with the SUB, a breath a wave). K3 EVOLVE makes it move along the kick: right, TAIL, the hit stays as it is and LAST takes the tail; left, HIT, LAST on the hit alone, then the kick is itself again.
    The CLIP's PUSH and OUT are in PRESET, MORE, CLIP.
  - *BODY, SUB*: REESE and GRAVEL in the tempo, as MOTOR: K4 COLOUR, left of 0 %. REESE 1/4 to 1/32: the growl opens and closes on the beat, at the same place on each kick. GRAVEL 1/8, 3+3+2, 1/16, 1/16T, 1/32T, 1/64: its pieces fall as a rhythm. Picked by hand they start there; COLOUR to the right is them as before.
- **TRICKS IS ON ARP, MY KEYS AFTER KICKS** (27 Dec 2026, VERSION 26, the BLACK alone; FLEXOR: "dans la custom range tricks dans ARP après effect 2 et mets my keys après l'onglet kicks"). HOME: PERFORM KICKS MY KEYS SPLIT BRK SEQ CHAOS; ARP: EFFECTS
  EFFECTS 2 TRICKS KEYS KNOBS (page.h's enum is the order, page.c `ROW` the button; TRICKS' page byte is still PG_HOME, hkick 2). "HOME › TRICKS" in older entries is this page. The fourth row of black keys and the clear in three presses: keys.md, first entries.
- **HOME › MY KEYS** (27 Dec 2026, VERSION 25, in the simulator; the BLACK alone, `LB_MYK`; FLEXOR: "Pour la custom, il me faut une nouvelle page sur Home où je peux assigner en fait absolument n'importe lequel des effets sur les white keys de n'importe
  quelle autre page qui joue avec les white keys."). A tab after KICKS: each white key plays what a white key plays on another page: a slice of PERFORM, a rhythm of KICKS (or its ONE KICK), one of TRICKS' eighteen, an effect of EFFECTS or EFFECTS 2. Several
  together, of different pages: one trick at a time and one rhythm at a time, as on their pages, the effects any together. ui/mykeys.c.
  - *The knobs* turn the key in hand, the one pressed last. ASSIGN: K1 PAGE, K2 what of it, K3 the setting most used (START, AMOUNT, PATTERN, PITCH), K4 PLAYS. ALGORITHM: SETTINGS, all it has. SEL held + a white key: in hand, nothing heard. SEL + REC three times: empty.
    K1 or K2 turned under a held key: the old one lets go, the new one begins.
  - *Whose settings*: a trick's are the key's own (its setting, START, PLAYS, KICK OUT), copied from the same TRICKS key when K1 brings it there. An effect's AMOUNT, TAKES, RATE, a slice's four, ONE KICK's TIMING REPEAT PITCH are those of their page: turned
    here, they change there. LATCH, and a rhythm's PATTERN (OUT or PLAYS ON: KICKS' REPLACE or ADD) are the key's. EFFECTS' own LATCH doesn't matter here. RISE never latches.
  - *It starts* with four rhythms, SNARE RUSH PITCH DIVE TAPE STOP GATE CHOP, RISE CHOP LO-FI LOW CUT, REPEAT RUSH SCRATCH ECHO OUT (`my_first`).
  - *The picture*: TRICKS' tiles, less tall (the two parts' chips under them), a colour a page: KICKS red, TRICKS orange, EFFECTS blue, EFFECTS 2 green, slices grey; under the letters a short line HELD, a whole one LATCH, none ONCE. The strip is TRICKS' stage
    while a trick is in hand, waits or plays (`ts_strip(st, hand)`). Lights: 2 4 .. 16 lit, the empty ones out, what is heard blinks.
  - *In the code*: a trick's key number is 32 + i (bit 30 of the engine's word; tricks.c `ts_dn2`, `ts_forget`; its count is six bits now); effects come in through `ovl_pad_bits` and o2_line's latched (ovl.c), a rhythm through `my_rhy` in kick_keys_poll, over KICKS' own.
    ui.hkick 3 ASSIGN, 4 SETTINGS.
  - *Saved* at the end of kfxm, `myk[18]`: a word a key, MY_TAG, one spare: kfxm was then 3,748 of 3,840 B. **A SAVE made on a firmware without it (the public one, VERSION 24) loses MY KEYS**, nothing else; checked both ways. RESET ALL and KEYS AND KNOBS clear it.
  - *Room*: 5,400 B of flash, SRAM 72 B, 36 of the pool. A frame: 783,000 instructions at most while playing, PERFORM's 863,000. Scenario mykeys; homeflipcustom and homeselcustom walk the tabs. Probes mykey mysrc myitem mydn mylat myfx.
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
- **THE SEVENTEEN LIVE EFFECTS: ARP › EFFECTS 2's sixteen white keys, and TRK, a trick on a black key** (27 Dec 2026, VERSION 23, heard by no ear yet, measured in the simulator; the BLACK alone, `LB_FX2`, `LB_TRK`; what each does, its
  knobs, its files, the save's bytes: keys.md, first entry; how the sixteen are wired: the next entry). The manual is the public firmware's: what a player of the BLACK is told is here.
  - *To hear them*: FLEXOR's private page "Les nouveaux effets", https://claude.ai/artifact/SfKaZQ6u4Asubkj6Cqnezq (two clips an effect on three kicks, the simulator's; answers in its store, `choix/NAME`: garde, revoir, non, a word). Given with VERSION 23. **FLEXOR's answers (27 Dec 2026, 07:33 UTC): fifteen kept; MUTE ALL: no, to take out; DOUBLE: to be looked at again, no word with it.** What was made of it the same day: *DOUBLE made again, FOLLOW*, below.
  - *ARP, EFFECTS 2* (ARP again, its second tab): sixteen effects more, a white key each, while held. K1 how much, K2 what it takes (ALL, BREAK, KICK), K3 its own setting, kept for each of them, K4 LATCH: on with a press, off with a press; **EFFECTS 2's LATCH is its own, OFF to start**, whatever EFFECTS' is. Under the keys, left to right:
    REPEAT, RUSH, ROLL UP, DOUBLE / HALF ALL, STRETCH, SCRATCH, BACKSPIN / ECHO OUT, FOLLOW, SWAP, DUB ALL / REV TAIL, TAIL CUT, CLIMB, SUB DROP. The last four start on the KICK; FOLLOW, CLIMB and SUB DROP are on it always. (VERSION 23 had MUTE ALL in FOLLOW's place and another DOUBLE.)
  - *On a black key*: KEYS, K3 FUNCTION: ARP, then K4 EFFECT goes round the thirty-two. TRICK (its label the trick's own): K4 EFFECT one of TRICKS' eighteen. Held, K1 K2 K3 K4 are EFFECT, its own setting, START, PLAYS, as on TRICKS; each black key its own, HELD to start (on
    TRICKS a white key starts on ONCE). One trick is heard at a time, black or white: the last pressed, then the one still held.
  - *They land*: ECHO OUT, SCRATCH, HALF ALL, ROLL UP, RUSH, BACKSPIN end by themselves on the 1, even held on, and play again when pressed again; latched they don't end, but RUSH and BACKSPIN, which play once a press, their latch gone with them. DOUBLE and FOLLOW last as long as they are held. Over, the key and the tile go dark, a black key's picture says OVER. A loop holds what it holds: KIL pressed under REPEAT doesn't take the kick out of it.
  - *One at a time*: ten work in the echo's memory (REPEAT RUSH ROLL UP HALF ALL STRETCH SCRATCH BACKSPIN ECHO OUT DUB ALL REV TAIL): the newest press wins. The six others play under it. **A DUB or SPACE's ECHO uses it too**: pressed while one of those sounds, the effect cuts that tail and has to hear the music first: SCRATCH and HALF ALL come two beats
    late, ECHO OUT one, REPEAT half a beat, DUB ALL at once. A DUB pressed under one of the ten isn't heard. No message says so: the header says the effect's name, as ever.
  - *Two held together* (27 Dec 2026): ARP's first sixteen on ALL play over what one of the echo's ten keeps, live: a DIVE, a RADIO, a CHOP over a REPEAT (app.c, `kp_run` on the whole mix before `ovl_process`; it came after, and nothing of theirs was heard under a loop: 0.0 from it).
    On the BREAK or the KICK alone they are under the loop, with DOUBLE, FOLLOW, SWAP, TAIL CUT, CLIMB, SUB DROP and TRK: it holds what it caught. Scenario arpover.
  - *Room*, the seventeen merged and repaired, weighed on an FM-1 image against the same BLACK with LB_FX2 at 0 (545,740 B): 561,600 B, **15,860 B for the whole** (the frame, the sixteen, TRK 1,056, the pictures 1,180, the repairs 1,500) and 968 of SRAM; 19,964 B left, SRAM 14,440 free. The public image: byte for byte the
    one of before.
  - *Processor* (callgrind, instructions of the host; the save's heaviest kicks with SPACE at DUB, worst block, on the first core's way through a block): one of the line's 40 to 181 a sample, DUB ALL and ROLL UP (176) the dearest, SWAP 54, TAIL CUT 72, CLIMB and SUB DROP under 25; a trick up to 201, JET 168, as before.
    With SWAP up to 227, with CLIMB nothing more, with a trick or JET up to 361: 665,000 a block at most (572,000 with nothing held). ROLL UP, SWAP, CLIMB, a trick, JET and RADIO all held: 742,000. The guard acts from 747,000 at the least (room-cores.md's scale).
  - **Repaired after three attacks** (27 Dec 2026, evening; measured in the simulator, heard by no ear). Scenarios arpheard (new), arpfx2.
    - *LATCH*: with EFFECTS' LATCH ON and shared, RUSH, BACKSPIN, MUTE ALL played one press in two and ECHO OUT, SUB DROP left silence. EFFECTS 2 has its own now (word 15 of WK_SPLIT, bits 10-14, `o2_latch`), off to start; `OVL_ONCE` (ovl2.h) names those
      whose latch goes by itself as they end, RUSH and BACKSPIN now (ovl.c `ov_poll`, each pass; the black keys' too).
    - *Lit is heard* (`ov_heard`, probe ov_heard): the tiles, the lights, a black key's strip and the Studio's follow what sounds: of several latched on the echo's line the newest alone is lit; one that waits keeps its amber name, a press on it brings it back, the next takes it off (`ov_again`).
    - *Why a key does nothing* (`ov_why`): AMOUNT IS AT 0 only for those that do nothing there (`OVL_AT0` names the ten still heard at 0); THE KICKS ARE KILLED: KIL; THE BREAK IS KILLED: KBR (TRK too); on the white keys as well.
    - *RUSH's K3 under the finger*: the way is counted again from where it is (`other_way`); it was up to a second of silence, and a piece begun at every sample. A list of K3's
      of less than four places: 0 in ovl2.h. Under 110 BPM the line is shorter than what SCRATCH reads: it takes the half beat or the quarter; heard from 40 BPM on.
    - *STOP*: under ECHO OUT the last kick's tail doesn't come back, the key let go or not (`under`: hidden until it has died away, 4 s at most, or until a hand plays something). SWAP keeps the turn it had for four beats: it chopped the tail.
    - *Ceilings*: ECHO OUT, RUSH, HALF ALL and DUB ALL (with what plays: the two together) never pass 0.95: the last limiter, let alone, no longer holds the next 1 down (it did, 3.4 dB at DUB ALL's AMOUNT 100).
    - *DUB ALL's K3*: 3/16, 1/8, 1/12, 1/16 (DUBS): at 1/4 its echo fell under the next kick and it was TAIL CUT. From TAIL CUT NOW now 3.6 to 6.2; from one another 2.9 to 4.3.
    - *SUB DROP* let go up to 0.4 beat after a beat: that beat's kick comes at the release (it was swallowed). *CLIMB's AMOUNT* is each step's size and the top, 100 as before (from 40 up nothing changed). *HALF ALL* at 1/2 BAR asks for half as much heard before: late presses are taken.
    - *Pressed again before it had died*: its own end, not the last one's (a latch taken over from a held press ended on its 1).
    - *Cost, two and four held* (the first core's path, worst block, host instructions; the guard from 747,000): ROLL UP or DUB ALL with TRICK 666,000, DUB ALL with JET 661,000, ROLL UP with JET, DIST and TRICK 728,000.
    - *Random hands under sanitizers* (100 runs of 3 minutes, 14 minutes of machine): nothing not finite, no address nor undefined fault of the effects'. One report, the simulator's own: its `reboot` keeps the RAM, so a break change half written (`gl.stage`) goes on over the break
      loaded at the start and reads past the bank (seed 2030; an FM-1's power-on clears it; cleared at the reboot, the same hands end without a report). A silence after PLAY found the same way is FRZ's, held by a key whose function a script rewrites: the same without the effects.
    - *Left*: RUSH at 1/8 is close to dry; AMOUNT in the middle loses level on HALF ALL, STRETCH; TAIL CUT at 100 let go up to 20 ms late costs that 1 its tail; the pictures don't say KEY n; REV TAIL at 1/2 BAR can come a half beat late.
  - **DOUBLE made again, FOLLOW in MUTE ALL's place, the labels in three letters** (27 Dec 2026, after FLEXOR's answers; in VERSION 24, measured in the simulator, heard by no ear yet: DOUBLE's four ways are to be judged on the FM-1, which to keep is their word).
    - *Why DOUBLE could disappoint* (what the measures say; FLEXOR gave no word): VERSION 23's took the last beats from the echo's line and ran them twice or four times as fast: one or two octaves up, the kick's body gone (under 100 Hz -8 dB at X2, -19 at X4), in mono, one beat going round, over on the
      next 1. Too much like another it was not (ROLL UP, the nearest, at 5.1 of distance, REPEAT 6.2).
    - *DOUBLE now*: the break's own slices and the pattern's own kicks, at their own pitch, twice as many in the bar, each cut where the next one begins, for as long as it is held (dsp/ovl.c `dbl_n`, `dbl_at`: how many steps a 16th has, from which one; brk.c `dt_16th`, `dt_play`; fx2_hits.h `dbl_hits`). The loop goes on under it, unheard, and is back in
      its place on the 16th after it is let go. K3 TIMES: **X2**, all of it twice as fast; **X4**; **FILL**, beats 1 and 2 as they are, beat 3 twice as fast, beat 4 four times: a bar that runs up to its 1; **PAIRS**, each eighth's hit twice, a 16th apart. K1 is LENGTH: how much of each piece sounds, 100 whole, down to ticks. TAKES as the others.
      Not on the echo's line any more: it goes with every other effect (`O2_BOTH`). In place after BREAK TIME HALF and DOUBLE, SWING, BRK SEQ, CHAOS, SHRED, the rolls, HOME › KICKS, a trick, a break's or a pattern's change, STOP: tried one by one.
      Measured on four of FLEXOR's patterns against the dry run: level the same within 0.2 LU, under 100 Hz -0.2 to -1.2 dB, distance X2 4.2, X4 5.6, FILL 2.2, PAIRS 3.4 (on the break alone 8.3, 9.0, 4.3, 4.0), 3.1 to 4.8 from one another, no click, nothing before the press.
    - *FOLLOW*: held, the kick leaves its pattern and falls on the break's own kicks, wherever CHAOS, BRK SEQ, a roll, a trick or DOUBLE put them (brk.c `hs_put`, fx2_hits.h `kx_follow`); let go, its pattern again. K1 LENGTH: how much of each kick there is up to the next. K3 ONTO: KICKS, the tails as they are, or **+ CUT** (as it starts): every other hit of the
      break ends the tail that sounds: the kick speaks in the break's rhythm, nothing between. A pattern with no kick has one: the break's. TAKES is the KICK always; under KIL nothing, a KICK ROLL plays itself. Distance from dry: KICKS 3.4 (2.4 to 4.2 by pattern), + CUT 5.9 (4.9 to 6.7), 3.5 from one another; level +0.2 and -0.8 LU.
    - *What made it weak on one of FLEXOR's patterns*: the roles (`roles`, brk_auto_roles) are a slice's, an eighth: a kick on an odd 16th was never one; they are heard over the whole break: of two loops in one (BANGPHS) the quieter had none; and BRK SEQ's KICK row can play a slice that isn't marked as a kick. Now `brk_fol_roles` hears each half of the break by its
      own measure, a 16th fine, two to four kicks a bar (the 134 breaks of the library: 64, 57 and 147 halves with two, three and four; none in a silence) and keeps them in bits 4 and 5 of `roles`, FOLLOW's alone (CHAOS, SHRED, MIX read the low four as before: test_engine masks them); and a step of BRK SEQ's, SHRED's, a trick's KICK counts as one whatever slice it plays.
      A frame of its own at a break's change (main.c `post_poll`, state 3): it lasts as long as brk_auto_roles, and that frame holds the keys' reading (FLEXOR, 9 Dec 2026: "quand le break change et que je lance un kick ça loupe l'input").
    - *Tried and left*: DOUBLE that goes on from two to four times by itself (2.2 from X2, 2.5 from X4); the bar's second half only (2.0 from dry; FILL is it, better); 32nds of each piece; for FOLLOW, SNARES (2.2 from KIL's silence), ALL (1.0 from KICK X2), the break's kicks added to the pattern's (1.2, near KICK X2), + CUT by the snares alone (0.6 from KICKS).
    - *A save of VERSION 23*: FOLLOW has MUTE ALL's number, 25, DOUBLE keeps 19: a key that had MUTE ALL plays FOLLOW. Its knobs never touched: as the list starts them (LENGTH 100, + CUT); touched, AMOUNT is read as LENGTH, BARS 1 BAR as KICKS, a shorter one as + CUT; its TAKES counts no more; latched, it stays on until pressed again (MUTE ALL ended by itself). DOUBLE's
      AMOUNT is read as LENGTH, its K3 as it was, X2 or X4; but a K3 turned one more past X4 there (it kept 2, read as X4) is FILL here. K3 keeps nothing past a short list's end any more (ui/ovl2.c `o2_k3_turn`). No tag, no new byte. Back in VERSION 23 the same key is MUTE ALL again. (Tried with that version's own save, simulator to simulator.)
    - *Attacked and repaired* (27 Dec 2026): a trick held through DOUBLE counted its extra steps and, once DOUBLE was let go, stayed off the bar till it was let go too (brk.c `dt_tk`: what DOUBLE added, taken back); SHRED's tape stop took two or four times too long under it (`DT_F`); let go up to half a 16th late on a 1, X4 still played two more
      pieces in that 16th: its hits left are dropped, the break's and the kick's (app.c, hq's who 2). A trick begun while DOUBLE is held begins on DOUBLE's own grid, up to a 16th sooner than without it. PAIRS was GALLOP till then.
    - *Labels*: on the BLACK, ARP's thirty-two and TRICKS' eighteen have three letters each (ui/ovl.c `bk_nm` under LB_FX2, ovl2.h, ui/words.c TK_LAB; the table in keys.md), at most 18 px of the box's 22: nothing is squeezed any more. tools/words_check.py keeps it so. The public's sixteen keep their four letters (its image is the same); the table is ready for them.
    - *Cost* (callgrind, host instructions a sample while held, a block's worst path): X2 14, 52 on a STACK kick; X4 18 and 60, 102 at 250 BPM; FILL 12, PAIRS 9 and 55; FOLLOW 10 and 15; at rest nothing. Together with ROLL UP, JET and DIST 710,000 a block at the worst (X4 on a STACK kick at 230 BPM; the guard from 747,000).
    - *Checked*: the six (X2, X4, FILL, PAIRS, KICKS, + CUT) held over thirty-nine things that move the break or the kick and the eighteen tricks: back in place after, 342 of 342; eighty hands of three minutes and a fuzz of four hundred seeds under sanitizers without a fault; every scenario of the BLACK; tools/layout_check.sh: nothing left.
  - *A kick with noise in it* never comes back the same to the sample after TAIL CUT, SUB DROP or DUB ALL (some 17 dB under): its noise was not drawn while the tail was cut, so the next hits have another. Same level, same sound (0.5 of distance), and AIR's key does it too.
  - *Repaired on the way*: HOME K4 (ARP, KNOBS) turned wrote a byte of kx2 that is TRICKS' tag since VERSION 14 (`HK4_RSV`): all sixteen tricks went back to their first. selk.c doesn't write it any more in a build with TRICKS (scenario trickkey).
- **ARP's second sixteen, tab EFFECTS 2: how it is wired** (26 Dec 2026; the BLACK alone, `LB_FX2`, 0 on dev, put at 1 by tools/custom_commit.py; FLEXOR: "Et pourquoi pas faire une deuxième page de [ARP FX] si on trouve des trucs qui sont pertinents").
  - *The list*: app/dsp/ovl2.h, a line an effect (number, name, label, AMOUNT, TAKES and K3 to start, where it is made, its place in the order, its function), and K3's lists (a word and its four). The enum, the names, the labels, the order and the settings are made from it. **A number is
    saved: once an FM-1 has had it, a line never moves**; an effect taken out leaves an empty place (`X(OV_FREE20, 0, "", 0, 0, 0, 0, 0, 0)`: its key dark and dead, no wheel stops on it), never the first line. Sixteen lines at most (32 bits of masks). A line's picture is one of ui/pads.c `fx_bar_of`.
  - *Where one is made* (MADE): O2_MIX dsp/ovl.c, over what plays (`ov_x(o)`, `ov2_t`); O2_MEM too, with the memory (`ov2_mem`, 5,512 values, 11 KB of SRAM only if the list has one): one of them sounds at a time, the one pressed last, the other comes back when it is let go
    (`ov2_one`); O2_BREAK brk.c, O2_KICK kick.c or app.c, O2_BOTH the two; O2_LINE dsp/keep.c, on the echo's line, one at a time (ui/ovl2.c `o2_line`: the newest pressed); the first three ask `ovl_live(OV_X, LV_BREAK or LV_KICK)`, 0 or 1 + AMOUNT, and `ovl_k3(OV_X)`, words read from any code. O2_BREAK's and O2_KICK's TAKES is that one always, the card grey (THIS ONE IS ON THE
    BREAK ALONE).
  - *Saved* (app/ui/ovl2.c): set2 had 36 bytes left, so in `kx2.wk`'s row WK_SPLIT, sixteen words nobody had read since 0.9.71 and that every firmware's SAVE and the backup keep whole. Word i: AMOUNT / 2 + 1, TAKES, K3 of effect 16 + i (ten bits; the first six at 0: as the
    list starts them), then one effect's number less 15 (five bits: the eleven ARP keys', the one touched last, YOURS's three put aside); bit 15 set, the whole word is empty. The number's low four bits stay in the nibble of before: a firmware without them plays the effect of
    the same white key on EFFECTS, and one changed there wins here (the nibble differs).
  - *In the render* (app.c `arp_mask`): one of the second sixteen counts for the break's or the kick's pass only while it is heard. As the first sixteen do, one whose TAKES is BREAK or KICK would put the kick after the FX chain even at rest. Their `beat` is on the engine's steps to
    the sample; the first sixteen's grid is a block (5.8 ms) ahead of them since the start, left as it is.
  - *Cost of the frame alone*: 1,712 B of flash, 152 of SRAM (a line 22 and 10 of them). Nothing at rest (callgrind).
  - *Tests*: scenario arpfx2 (27 Dec: the sixteen as they start, their cards, black keys on the three layers, LATCH, the kicks DOUBLE and FOLLOW make, SAVE, RESET), trickkey (TRK), tests/engine (every effect of the list that ovl.c makes: bounded at each K3, heard; the memory's, one at a time), fuzz_engine (all of the list, in the break's and the
    kick's engines too), tools/words_check.py (the list's names, K3's words; the fifty labels: three letters, 18 px at most, no two alike, none a black key's own function's). Scenarios that counted ARP's tabs go straight to KEYS now (`go BLACK`).
  - **The effects on the echo's line gone through one by one** (27 Dec 2026, app/dsp/keep.c; measured in the simulator, not played on an FM-1; twelve then, ten since DOUBLE and MUTE ALL left it): REPEAT RUSH ROLL UP HALF ALL
    STRETCH SCRATCH BACKSPIN ECHO OUT DUB ALL REV TAIL. What the code now holds to, each found by measure:
    - AMOUNT turned under the finger is heard at once where it is "how much of it" (`top_of`); it did nothing before the next press.
    - A press up to 40 ms late on a beat takes that beat's hit (`LATE`, REPEAT, RUSH, ROLL UP); one just before a beat waits for it. SCRATCH reads from the beat's hit (`hit_ago`).
    - SCRATCH: one parabola a piece, full speed on the hit, there and back. ROLL UP at 1/4: shorter and higher each beat, silence between (before, it was REPEAT at 1/4).
    - ECHO OUT: counted in beats whatever K3, its first round the piece with the hit; short times last as long as long ones (`echo_k`). DUB ALL: AMOUNT is also how much goes in, heard
      while held; what comes back stays behind what plays (`DUCK_E`).
    - RUSH and HALF ALL lose lows, so level: `s.sat` rounds the sound up, never over the last limiter's level (a plain gain pulled the next 1 down). REV TAIL's backwards half ends 3
      samples early: it read the start of the next hit, a click.
    - Not a fault, measured: RUSH's hard edges are the hit itself, without its lows.
    - **Faults of theirs repaired** (28 Dec 2026, branch kl2/bugs; measured in the simulator and in tests/engine/test_keep.c, one case a fault, not heard on an FM-1; at a steady tempo, K3 not turned, every
      other sample is as it was: 23,300 presses compared):
      - *The tempo turned under the finger*: the loop's place in the bar (`s.p0`) follows it, so REPEAT, ROLL UP, ECHO OUT stay on the beat (they were 75 ms off for 20 BPM until let go). Turned down, a beat is
        longer than what was kept: that, 2 ms down, then silence (`all`), where the next kick's first moments came as a ghost before each beat. RUSH isn't in this: its pieces come from what is left of its way.
      - *ROLL UP at 1/4, 3/16*: one `go` a piece, so its seam is from what sounded, and which repeat it is counts from the piece's beginning (it changed half way): a click a beat. *At 3/16 over the bar* the
        head fell a sample or two past what was written at a few tempos (6 of 71 measured), and played half a beat of old sound in place of the 1: brought back.
      - *ECHO OUT at 3/16* goes round on its own (it was put back on the beat each time: the rate of 1/4). Its first round, quieter, ends on the sample, not at the end of the block.
      - *K3 turned under REV TAIL, SCRATCH*: no step at the next piece, what is left of the jump goes away in 2 ms (`s.df`); nothing if K3 wasn't turned.
      - *Left*: K3 turned under ECHO OUT, DUB ALL (a step at the next round for a detent in two or so) and, seldom, ROLL UP at 1/4, 3/16: repaired and tried too, some 150 B more of flash, put aside for its cost.
      - *A second pass* (28 Dec 2026, #66 to #73; sines through keep.c alone and the simulator; at a steady tempo with nothing pressed just before, only what clicked has changed; +200 B in all):
        - A seam (`go`) begun inside another one leaves a jump: `s.jump`, carried away in 2 ms, whatever the effect. With the two below, REPEAT and ROLL UP have no step left with the tempo turned either way.
        - ROLL UP, REPEAT at 1/4, 3/16: the rise out of the silence (24 samples, `s.de` > 0) isn't cut by the pattern's 16th; the fade at the end begins from the level it has. It clicked at 29 tempos of 71 at 1/4, more at 3/16.
        - ROLL UP two octaves up reads its seam four times as fast: four seams' room behind what is kept, not one (a tick a repeat from AMOUNT 70).
        - REV TAIL's way back lasts what its way there heard (`s.ok`), however the beat moves; SCRATCH's next stroke leaves from where the head is when that is over 24 samples off.
        - Another effect let go, then: `s.old` says whether the line is whole behind a TAKES just turned, the one case where REV TAIL may begin on what it hasn't counted; else it waits for the next unit.
          ECHO OUT takes the beat's first piece only if it was heard, else what came just before the press.
        - ECHO OUT, DUB ALL: a round whose time moves by less than an eighth is the tempo, not K3: the same round, its end fading into silence.
        - *Left*: REV TAIL let go while the tempo goes down (its fade could pass the hit, once in eight or so; #93 below should hold it there too, not measured again), a small step a round under ECHO OUT, DUB ALL while the tempo turns (0.36 of a 0.8 sine at most).
      - *A third pass* (28 Dec 2026, #90 to #95, #102; the same ways; from 112 BPM up at a steady tempo every other sample as it was; +456 B in all, the others of the day beside: +132):
        - DUB ALL let go: what goes in fades (`s.e`, 2 ms); cut dead, the step came round as a click, half a beat later and at each round.
        - REV TAIL over a held REPEAT under 111 BPM: the line is never written over the 4 ms before the loop, which the seam at the turn reads. So a beat goes round whole from 111 BPM up (110 before); under it
          REPEAT, ROLL UP at 1/4 halve, as they did.
        - REV TAIL let go right as its way back ends: it stays on the hit's first sample while it fades.
        - RUSH, REPEAT, ROLL UP, the tempo turned up in the first beat: the line goes on being written to the end of a seam begun.
        - FOLLOW pressed over a held roll: a repeat with FOLLOW off is forgotten (`hs_new`, brk.c), the press read it at once: a kick under the finger, off the grid. Scenario followroll.
        - SUB DROP, TAIL CUT: the way done and the way left follow the tempo (`kx_tempo`, fx2_hits.h): 30 BPM down, the drop was over a second before its 1. Scenario sdropslow.
        - *After a DUB, SCRATCH, RUSH, ECHO OUT came up to two beats late for 8.5 s*: the line hears nothing for them while the echo has it, and the echo slept at -100 dB only. Playing, it sleeps once under
          -60 dB for one length of the line (`dub_low`, brk_fx_line_lend's `low`): at once from 5 s on after a DUB at 170 BPM. What is cut is at -65 dB at most; stopped, the tail is whole. Sooner than that they
          are still late, and with a DELAY in a slot as long as it is on: the line is one. Scenario dubthen (probe `keepg`).
  - **SWAP, TAIL CUT, CLIMB, SUB DROP, as they were tuned** (27 Dec 2026, dsp/fx2_hits.h and fx2_kick.h; measured in the simulator, not heard on an FM-1 yet). *What ends on a 1* counts the 1s that go by (`kx_land_t`), not the time: the kick of that 1 is
    the pattern's, whole; over, it stays over until pressed again, whatever a knob does; latched, it doesn't end by itself. **CLIMB** goes two octaves up, one down (AMOUNT 100); let go, the kick that sounds goes home in some 25 ms (`kick_bend`), the next is in tune; pressed
    up to a fifth of a beat late, the kick that sounds takes the first step. **SWAP**: the kicks not heard don't push the break down (`kx_duck`, `pu.hush`, render_duck.inc `DK_T`, 1.0 in the public build); on its turn the break comes up near the kick's level, 6 dB at most; TAKES
    is real (BREAK: the break alone comes and goes; KICK: the kick alone). **TAIL CUT**: a part of a beat, or of the gap between the kicks when they come close (X4, TRI, a roll: `kx.run`), the 1 after a short run excepted; over 1, 2 or 4 BARS it is over on the 1, NOW follows
    the finger. **SUB DROP**: the attack is the kick's own, the bend comes in over 50 ms (it was an edge on some kicks); pressed late, it takes the kick that sounds; KIL ends it at once, and it isn't back till pressed again; stopped, it dies away; `kx_out` gives the next kick
    its own first sample, what was heard before fading under it. Latched, SUB DROP leaves no kick until it is let go. Its time to end counts when stopped alone (28 Dec 2026, `kx_landed`; scenario droptempo): playing, it cut SUB DROP and TAIL CUT short of their 1 when the tempo went down. Cost: 63 instructions a sample at most (SWAP), the three others some 10.
- **TAPE STOP, HELD or LATCH, LENGTH 1 BAR** (28 Dec 2026, kl2/bugs): at BAR END the first bar stopped, all after were silent: a trick's own first step now puts `bc_tape` back to 1 whatever it plays (brk.c
  on_step_in, TK_TOK; no step between two of them was left to do it). Any other trick bit for bit. test_tricks.c.
- **TRICKS, THE STAGE** (27 Dec 2026, branch kl2/tkfin; FLEXOR: "réfléchi a comment améliorer la page des tricks". In VERSION 24: FLEXOR said yes to its screens, "Mets cette page", then asked for the version at once:
  "tu peux pas me sortir une version avant que tu finisse certains trucs". Tested in the simulator, heard by no ear yet, KICK OUT first). Nothing moves on the four knobs from VERSION 23.
  - *The strip* (`ts_strip`, tricks.c, in the wave's 44 rows; main.c calls it in draw_wave's place on TRICKS). One scale always, the break's loop over 240 px; the white line runs by the 16th (`st->step`, `st->phase`), not by the slice, so BRK SEQ and CHAOS don't
    make it jump. At rest the break and, when START is an end, two white rules over the place of the key in hand; a knob or ALGORITHM turned, that place whole in white for 1.2 s (`ts_hot`: a press never sets it); coming, C_AMB from the line to the place, a block a
    beat; heard, the same block in C_HI; HELD or LATCH on 1/16 to BAR, the strip whole in C_HI. `ts_place` is brk.c `tk_now`'s rule written again: **if one changes, so does the other** (probes tkseen, how many were heard, tkmiss, begun or over elsewhere than
    `ts_place` says, on any page: 0; `ts_watch`).
  - *The keys* (`ts_draw`): eight by two, `TS_SIGN` a sign a trick (hits amber, pitch blue, cuts red, the break turned green), under it the three letters of the black keys' strip (`TK_LAB`, words.c). Last row: a mark at the right, it ends with the break; two, with the bar;
    H or L when PLAYS is HELD or LATCH. Coming: ground C_AMB; heard: C_HI; the fifteen others stay as they were.
  - *A lit key pressed goes out* (`ts_press`): the latched one, and the one that waits for a BAR or an END ("PITCH RISE OFF", nothing plays); on 1/16 to BEAT a second press is a second press. A knob turned while it waits changes what comes; once heard, a ONCE ends as it
    began (`ts_one`). Pressed late, 1/8 or more before the end: what is left of it, over on the same 1; later than that: the next end. HELD and LATCH with an end: again at each end.
  - *ALL KEYS*, ALGORITHM one left of key 1: START and PLAYS of the sixteen, each a step from where it is (MIXED while they differ), and K2 *KICK*, STAYS or OUT (the BLACK alone, `LB_TRK`). OUT: no kick and no tail while a white key's trick is heard, a KICKS
    rhythm too, back on the first hit after (fx2_hits.h `kx_hits`, `ts_kick`); a TRK black key never touches the kick. STAYS to start. Saved in kx2.rsv[27..28], a bit a white key, so that it can go key by key later without a new save; VERSION 23 keeps those bytes.
    RESET › KEYS AND KNOBS and EVERYTHING put it back. How it sounds, a fill or a hole, isn't known: heard by no ear.
  - *Two sounds change in a save*: AUTO of GATE CHOP is 8 16ths, a cut every two (it was one 16th: at an end nothing at all was heard), AUTO of OCTAVES 4 16ths, a hit down and one up (it only went one way). SNARE RUSH takes the first snare that isn't a kick too, when
    the break has one. **To be said to FLEXOR with the version.**
  - *The line on TRICKS' tab* (`ts_alive`), from HOME's other pages, while one waits, plays or is latched.
  - *A frame*: on TRICKS the strip, the keys and the cards take turns, one a frame (main.c, `turn`). The dearest seen 719 k instructions (VERSION 23: 1,571 k; PERFORM 932 k); mean 193 k, playing. Simulator, callgrind.
  - *Attacked, repaired* (27 Dec 2026, branch kl2/tkfin2, simulator): BREAK TIME HALF, HALF FAST, DOUBLE: START BEAT, BAR and the ends count the break's own 16ths (`tk_now` was given the tempo's: BAR began on 8 when the strip said 16, BAR END wasn't over on the 1;
    VERSION 23 too), and HALF FAST's rolls and TAPE STOP last what they say (`TK_FAC`). HALF SPEED, HLF on a black key too: no click going in and out (what the two heads differ by, faded over about 10 ms). KICK OUT: a kick played by MIDI makes no tick either.
    What is held or latched goes on as it is when another that waits is taken back or let go (`ts_back`, a word that is its bit 19 alone: `tk_poll`): it began again in the middle. A HELD key tapped over it, START an end, comes once all the same. The latched one put off, a
    ONCE that waits still comes. The white place goes by itself when stopped; the header keeps a trick's name until it is over, and no other message (`ts_msg`). The FM-1's build has no strncmp.
  - Room, after it: the BLACK 564,416 B, SRAM free 14,440 B. Before it: with ARP's lit keys below, the BLACK is 564,040 B (VERSION 23: 561,600), SRAM free 14,440 B, the same. The public build: the build number's 8 bytes apart, the same.
  - Tests: engine test_tricks.c (GATE CHOP cut at an end, OCTAVES both ways, SNARE RUSH isn't KICK RUSH, one held under another taken back to the sample, BREAK TIME by START, HALF SPEED's step); scenarios `tricks` (where it lands against where the strip said, late presses, two ends in a row, OFF while it waits, the strip's colours, SPLIT and BREAK TIME),
    `trickout` (KICK), `trickunder` (one under another, the header, BREAK TIME by START), `trickkey`. host.c `expect_ink X Y AMB|HI|WHITE|BLACK|LINE|KEEP|SAME`: a pixel's colour by the skin's name.
- **ARP, EFFECTS and EFFECTS 2: one white key in two lit, one tile in two lighter** (27 Dec 2026, FLEXOR: "Aussi il faudra mettre des cases avec une différence de couleur et appliquer le même traitement des White keys allumées pour différencier les effets sur les touches
  blanches pour effets 1 et 2"; the BLACK alone, `LB_FX2`; built, not seen by them yet). ui/ovl.c `ov_lit`: at rest 2 4 .. 16 lit, 1 3 .. 15 dark, the GLOW too, a place with no effect dark. An effect heard blinks fast (62 ms on, 62 off; it was lit steady), whichever key it is on;
  one latched that waits for the echo's line blinks on the beat. `ov_draw`: the even tiles on C_LINE, their number C_GRAY; heard, the tile whole in C_HI as before; latched and waiting, edge and name in C_AMB. Scenario `arplights`.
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
