# The black keys: functions, layers (SEL, REC, OCT), layouts, switches, what a held key's knobs do; the white keys' own settings

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **X2 X4 TRI, SPL, CHS, SHR, BSQ held: the waveform, no picture** (28 Dec 2026, VERSION 35, the CUSTOM BLACK's; FLEXOR: "pour triolet, 2x kick et 4x kick c'est pas utile je préfère la waveform", then their page "Images des effets, le tri").
  The others keep theirs, and none of the thirty-two effects goes. pads.c `VIS_K`: a line gives one back.
- **The roll keys, VINYL, FILTER: BRK+DRUMS** (28 Dec 2026, VERSION 35): drums.md, first entry.
- **A white key held has its effect's picture too** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (28 Dec 2026, VERSION 34, the CUSTOM BLACK's alone, `LB_VIS`; FLEXOR: "Pourquoi il n'y a pas d'effets visuels pour les effets 2 de ARP ? Il me faudrait la même chose pour ceux la"). The black
  keys had all thirty-two already; the white keys of ARP had none, on EFFECTS nor EFFECTS 2. Held 300 ms (a tap leaves the sixteen tiles), on EFFECTS, EFFECTS 2 and an effect's key of MY KEYS, over PERFORM and the others too when MY KEYS takes
  the slices' place: the same picture (`fx_bar_of`), in the tiles' place; let go, the tiles at once. The cards stay the page's (AMOUNT TAKES RATE LATCH). Of several down the last pressed, then one still down. LATCH: while the finger is down and the
  effect on. A black key's picture comes over it. Another page opened while it is down: that page. Code: pads.c `VIS_WH` (ui.shown 99), `vw_press`; ovl.c `vw_on`; scenario whitepics.
- **The black key TRICK (TRK) is out, with TRICKS** (28 Dec 2026, VERSION 34; custom.md): its number stays reserved (`BKF_GONE`), a saved one reads as none. MYK is in the public firmware too, listed on ARP › KEYS only while GLO › SETUP has MY KEYS on (`KY_OFF`, ovl.c).
- **THE DRUMS A HELD KEY KEEPS OUT AREN'T SAVED** (28 Dec 2026, both editions, in the simulator, #98): KDR KSN KHH KCP with K1 LATCH OFF: SAVE pressed with the key down kept its drums switched off for good after a power-on, no key held.
  `sw_put` (app.c) saves the switches alone (`drum_lat`; LATCH turned on under the finger is one). A save already stuck: press the key once, SAVE. Scenario drumheld.
- **A DRUM SWITCHED OFF BY ANOTHER KEY STAYS OFF** (28 Dec 2026, both editions, in the simulator, #100): one byte said what was out, whoever had it out: KSN's switch off, KDR with LATCH OFF held and let go, the snare played again. Now `drum_lat` is
  the switches (LATCH ON), `drum_dn` the keys down with LATCH OFF (a bit a key), `drum_mute` the two together (ovl.c `drum_out`, each pass), what the render and the lights read. K1 LATCH turned with the key down (`drum_latch`, main.c) moves no
  drum: to OFF, what the press took out is the key's, the switches as before that press (`drum_was`); to ON, what the key holds is its switch's. A drum off that no key switches any more (LATCH OFF, or no key: an older save) comes back when a LATCH OFF
  key is let go, or as the layout changes (`drum_reach`). Scenarios drumtwo, drumheld, latchfree. +100 B in the BLACK.
- **CHS WITH LATCH OFF, SAVE PRESSED WITH IT DOWN** (28 Dec 2026, both editions, in the simulator, #99): CHAOS was on by itself after a power-on. `store_all` saves `ch_sw` as the key let go leaves it (`chs_held`, main.c), the live one as it is. Not
  read as off at power-on because LATCH is OFF: a style picked puts CHAOS on with no key down, and that is saved on. Scenario chaosheld.
- **WHAT A KEY LATCHES CAN ALWAYS BE UNDONE** (28 Dec 2026, in the simulator; both editions but where said). app.c `bk_does(j, f)`: key j (11 OCT-, 12 OCT+) does f, alone or on a layer in use (REC's with REC MODE on BLACK KEYS, the
  BLACK's fourth); `bk_has`, the NTE keys (`ntk_is` before) and the ARP keys ask it.
  - *An ARP key on SEL +, REC + or SEL + REC* never latched: its effect stopped with the finger, every other press was silent; a plain one latched went out under its own SEL function. `arpk_on`. Its light is still the layer's in sight, as an NTE key's. Scenario arplayer.
  - *KILL BREAK or the drums' switches latched, then no key left to undo them* (FUNCTION, LAYOUT): out for good, on SAVE too. `bk_release_all`, now called once the keys are written, lets KILL BREAK go as it does KIL (any FUNCTION turned
    brings a latched one back), and each drum that neither KDR nor its own key can switch. A save already stuck stays so until a FUNCTION or LAYOUT is turned. Scenario latchfree.
  - *DST, DRV, HRM .. on SEL or REC + OCT- / OCT+ and on no other key* said ON at each press and switched nothing: `bk_has` counted the eleven. The same scenario.
  - *Two rolls held, ROLLS on KICK or BOTH*: the second let go stopped the kick's roll. `roll_dn`, the rolls down: the fastest left takes the kick back, as the engine does the break. Scenario rolltwo.
  - *A white key held from EFFECTS, MY KEYS ..* became the slice in hand on PERFORM once a slice was let go (K1-K4 its loop, saved): only a key no door took (`ui.pgw` 0) can. Scenario heldkey.
  - *SEL + REC with REC first, REC MODE on RECORD* (the BLACK): the record had begun with REC's press and stayed on: SEL puts it back as it was before that press (rk_mod 3). Scenario row4rec.
  - *REC MODE turned to RECORD* (GLO, SETUP) with KIL, KILL BREAK, a REVERSE .. latched by REC + a key: no key stopped them any more, on SAVE too. `gl_algo` lets go of what is latched (`bk_release_all`), as FUNCTION and LAYOUT do, only when the mode really changes. Scenario recmodeoff.
  - *RESET, EVERYTHING* left an effect latched on ARP, EFFECTS over everything, LATCH shown OFF (`ovl_latched`; KEYS AND KNOBS cleared it already). Scenario resetovl. *REC locked, then either RESET*: with REC MODE back on RECORD, REC could not free its layer: `rec_layer_off`. Scenario reclockreset.
- **THE ELEVEN NAMES OVER THE CARDS ARE `strip_l`'S ALONE** (28 Dec 2026, both editions, in the simulator): on ARP, KEYS with SEL +, REC + or SEL + REC shown, a SEL or REC under 0.3 s with something drawn under it (a knob, a key) left its own names there until the next redraw. They change
  0.3 s after SEL or REC goes down, as on every page; the fourth row at once. Scenario keystrip.
- **AN ARP KEY LATCHED KEEPS ITS EFFECT** (28 Dec 2026, both editions, in the simulator): on ARP, EFFECTS the effect touched becomes the ARP key's (0.9.45), but not while that key is latched (`ov_hand`): the white key tapped to hear RISE changed what the latch
  was playing and stayed on, finger off. ALGORITHM there changes nothing heard either. Let go, the key takes the effect touched next, as ever. Scenario arpwhite.
- **TWO KEYS OF THE SAME FUNCTION** (28 Dec 2026, both editions, in the simulator): two ARP or two NTE keys, one held, the other tapped over it: K1-K4 are the one still held's again (`bk_down`, pads.c); they turned the one let go, saved, unheard. Nothing held: the one touched
  last, EFFECTS writes to it. Whoever asks for an NTE key's knobs asks `ntk_focus()`, never `nte_foc`. Scenario twoheld.
- **A WHITE KEY HELD WHILE THE BREAK CHANGES** (28 Dec 2026, both editions, in the simulator): its cards stayed the break before's until the key was let go: `wk_follow` asks for the foot; SPLIT's four cards after a change too. Scenario keycards.
  *Seen again from SPLIT's side* (its cards the break before's, one pattern late in a chain, BREAK B late under the SPL key): the same repair; scenario splitcards.
- **ARP STANDS OUT IN THE CHOICE OF A BLACK KEY** (28 Dec 2026, VERSION 32, both editions; FLEXOR, 27 Dec: "Il faudrait faire ressortir ARP dans les sélections de touche noire (fais le plus tard) car
  ce n'est pas un simple effet, c'est 32 effets différents"): ARP › KEYS' grid (ui/ovl.c ky_draw): ARP's cell on violet, and the BLACK's TRICK's; at the right of the line, which of how many (`ky_of`): "1 OF 32 EFFECTS", "3 OF 18 TRICKS", the public's of 16.
- **A black key's function on a white key of MY KEYS** (27 Dec 2026, VERSION 29, the BLACK): custom.md, first entry. `bkf_mask`, `bk_has`, `bk_knobs_held` and `held_nth` know of them.
- **THE HEADER AFTER A BLACK KEY THAT ISN'T HEARD** (28 Dec 2026, both editions, in the simulator): stopped, a knob's message (RATE 1/16) stayed in the header until PLAY when a key that says why it does nothing was pressed within its 1.3 s: `held_press` ended the message (`ui.msg_until = 0`) without asking for the header (RG_HEAD).
  Whoever ends a message so asks for the header too (`head_say` does). Scenario headback.
- REC + PRESETS on BRK SEQ loads a ready one into the BP again (27 Dec 2026: brkseq-chaos.md, first entry).
- **DECIDED, FOR THE BLACK'S VERSION 24: HOME › TRICKS' NEW PAGE** (27 Dec 2026, FLEXOR: "Mets cette page", after its screens, before and after, and a short text of what each part does). What they saw and said yes to: the strip
  showing where the trick lands (purple coming, orange heard), the keys eight by two with a sign, a colour a family and three letters, ALL KEYS (START and PLAYS of the sixteen together), KICK OUT off to start, a lit key pressed again: OFF. The CUSTOM alone. How KICK OUT sounds
  hasn't been judged by any ear. Then a doubt about the tiles of three letters ("Je suis pas hyper sûr pour en fait la version où on voit que quelques lettres"); shown VERSION 23's, this page and a mix (VERSION 23's sixteen tiles with their whole names, a
  colour a family, under the new strip: branch kl2/tk-noms, not pushed, built and checked but for tricks.txt's three pixels): "On va tester celui avec les 3 lettres pour commencer". The mix is the way back if the letters don't do. They were told GATE CHOP and OCTAVES on AUTO last longer than in VERSION 23.
- **ASKED, FOR THE BLACK'S VERSION 24: ARP'S TWO EFFECTS PAGES LIT AND COLOURED ONE KEY IN TWO, AS TRICKS** (27 Dec 2026, FLEXOR: "Aussi il faudra mettre des cases avec une différence de couleur et appliquer le même traitement des White keys allumées pour
  différencier les effets sur les touches blanches pour effets 1 et 2"). Not begun. Today every tile has one ground (ovl.c `ov_draw`, C_BLOCK) and a white key is lit only while its effect is held or latched (`ov_lit`). As TRICKS does (tricks.c `ts_lit`, `ts_draw`): keys 2 4 .. 16 lit, their
  tiles on the lighter ground with a lighter number; the one heard must still stand out (TRICKS blinks it), a latched one too; an empty place (`ov_there`) stays dark. EFFECTS is the public firmware's page too: the public build isn't touched without their word. If TRICKS' tiles change (its new page), these follow the same look.
- **THE BLACK KEYS' FOURTH ROW, SEL AND REC HELD TOGETHER; THE CLEAR IN THREE PRESSES** (27 Dec 2026, VERSION 26, in the simulator; the BLACK alone, `LB_BK4`; FLEXOR: "on va rajouter dans la custom un 4ème row de touches noires en appuyant sur
  SEL + REC (il faut vraiment que ce soit un appui simultané sur les deux, ça ne compte pas si l'un est latché)", then "fais le 4ème rang de touches noires quand j'appuie sur REC + SEL en simultané, je n'utilise pas le clear sur ma machine. on a qu'a dire que pour
  le clear il faudra appuyer 3x sur rec + sel").
  - *Held*: both buttons under a finger, either first (`b4_two`, main.c input, from the buttons as read, never a lock): the eleven keys, OCT- and OCT+ play the fourth row and no other; a key with nothing there is as alone; a key keeps what it began until let go,
    whatever becomes of the two buttons (`bk_b4_dn`, `bk_fn`). The strip and the lights show the row at once. K1-K4 stay SEL's. SEL locked and REC pressed: SEL is freed, REC's row; the other way round, SEL's. No click, card, lock or recording is left after it.
  - *Set* on ARP, KEYS, its fourth part SEL + REC; empty to start; one row, the same on every layout; ARP or TRICK keys too (their settings are the key's, as on the other rows).
  - *The clear* (and its undo, the same gesture): three presses of the two in a row, less than 800 ms apart; the second says CLEAR, ONCE MORE where the page has one; a black key, OCT- or OCT+ played there: the count starts again. The BLACK's texts say X3 (words.c `CLR_BTN`).
  - *Saved* in kfxm, `bk4[16]` after myk (eleven, OCT-, OCT+, 1 + BKF_*, 0 none; three spare): 3,764 of 3,840 B. An older save: none. A SAVE made on VERSION 25 loses the row alone, MY KEYS stays; on VERSION 24 or the public firmware, both (checked 24, 25, 26 both ways,
    with `flash_dump`: the simulator doesn't write FM1B_FLASH's file back by itself). RESET ALL, KEYS AND KNOBS clear it. Not in the Studio's list of layers.
  - 600 B of flash with the tabs' move. Scenario row4 (`bkput B3 GAT` puts one there). LB_CLEAR1=1 in the simulator (tests/ci_custom.txt): one press clears, for the scenarios the public has too.
- **THE SEVENTEEN LIVE EFFECTS OF THE CUSTOM BLACK** (27 Dec 2026, `LB_FX2` and `LB_TRK`, app/lb_custom.h; in the simulator alone, heard by no ear; what a player is told: custom.md). Sixteen are ARP's effects 16 to 31 (EFFECTS 2's white keys 1 to 16, and any black key set to
  ARP); the seventeenth is a black key's function, TRK. K1 AMOUNT, K2 TAKES, K3 below, K4 LATCH
  (EFFECTS 2's white keys: one LATCH for the page, its own, OFF to start; a black key its own. RUSH and BACKSPIN play once a press, latched or not: custom.md, *Repaired after three attacks*).

  | key | name, label | what it does | starts | K3 | made in |
  |---|---|---|---|---|---|
  | 1 | REPEAT, RPT | the piece just played goes round | 100 ALL | RATE 1/8 | keep.c |
  | 2 | RUSH, RUS | repeats faster and faster up to the bar's end, the lows out | 50 ALL | BARS 1 BAR | keep.c |
  | 3 | ROLL UP, RLU | a roll that climbs, a semitone a repeat at 50 | 50 ALL | RATE 1/16 | keep.c |
  | 4 | DOUBLE, DBL | the break and the kick twice as many in the bar, at their own pitch, while held (K1 is LENGTH: of each piece) | 100 ALL | TIMES X2 (X2 X4 FILL PAIRS) | ovl.c `dbl_n`, brk.c, fx2_hits.h |
  | 5 | HALF ALL, HAL | half speed, kick and break | 100 ALL | HALVES 1/2 BAR | keep.c |
  | 6 | STRETCH, STR | an old sampler's grains, the pitch kept | 100 ALL | FINE 1/32 | keep.c |
  | 7 | SCRATCH, SKR | the record back and forth | 50 ALL | RATE 1/4 | keep.c |
  | 8 | BACKSPIN, SPN | the record thrown backwards, once a press | 100 ALL | none | keep.c |
  | 9 | ECHO OUT, ECH | what plays is cut, its echo goes on, the lows out (130 Hz) | 50 ALL | RATE 1/4 | keep.c |
  | 10 | FOLLOW, FOL (MUTE ALL in VERSION 23, the same number) | the kick on the break's own kicks, while held (K1 is LENGTH: of each kick) | 100 KICK, always | ONTO + CUT (KICKS, + CUT) | brk.c `hs_put`, fx2_hits.h |
  | 11 | SWAP, SWP | the kick and the break take turns | 100 ALL | HALVES 1/4 BAR | app.c, fx2_hits.h |
  | 12 | DUB ALL, DBA | one hit thrown in the echo, the kick cut to a 16th while held | 50 ALL | DUBS 1/8 (3/16 1/8 1/12 1/16) | keep.c |
  | 13 | REV TAIL, RVT | the kick's tail sucked back into the next hit | 100 KICK | HALVES 1/4 BAR | keep.c |
  | 14 | TAIL CUT, TCT | short, dry kicks: now, or little by little | 40 KICK | OVER NOW | brk.c, fx2_hits.h |
  | 15 | CLIMB, CLM | each kick a step higher, or lower | 100 KICK, always | STEP +2 | fx2_hits.h |
  | 16 | SUB DROP, SBD | the sub falls or rises, one octave or two, home on the 1 | 100 KICK, always | WAY DOWN 1 | fx2_hits.h |
  | a black key | TRICK, TRK, its label the trick's (words.c TK_LAB) | one of TRICKS' eighteen on the break | HELD, START 1/16 | the trick's own | brk.c tk_*, ui/tricks.c |

  - **Three letters on every one of them** (27 Dec 2026, after VERSION 23, where DUBA, RLUP, CLMB, SCRA were squeezed and said little; LB_FX2 alone, the public's sixteen keep their four: ui/ovl.c `bk_nm`, dsp/ovl2.h, ui/words.c `TK_LAB`): no two alike, none a black key's own function's (`BKF_NAME`: REV, FRZ, DUB, SCR, GAT, RND, HLF, KSN ...),
    18 px at most of the box's 22, so none is squeezed. tools/words_check.py holds them to it. The full names are where there is room: the tile, the header, the cards, the picture.
    - EFFECTS: DIV RIS RAD CRU / LFI DIS RIN CHP / GTE DUK PAN BOM / JET OCT SMA LCT (DIVE RISE RADIO CRUSH, LO-FI DIST RING CHOP, GATE DUCK PAN BOOM, JET OCTAVE SMASH LOW CUT).
    - EFFECTS 2: the table's.
    - TRICK, its trick's: SRS KRS DRI LOP PUP PDN OCS STO CUT STA RSN 7/8 SHU RVS FZE SLO RDM DLY (SNARE RUSH, KICK RUSH, DRILL BURST, SLICE LOOP, PITCH RISE, PITCH DIVE, OCTAVES, TAPE STOP, GATE CHOP, STABS, REV SNARE, 7/8 BAR, SHUFFLE, REVERSE, FREEZE, HALF SPEED, RANDOM, DUB).
  - *TRK* (app.c `BKF_TRK`, the last number before BKF_N: **dev's next function takes the number after it**, or a save of the BLACK would read one as the other): cell 37 of KEYS, K4 EFFECT there; plain, SEL + and REC +, never OCT- OCT+ (a tap only). Held: EFFECT, its own setting (LENGTH,
    PIECE, SPEED, PITCH; none for DUB), START, PLAYS HELD ONCE LATCH. New: black key j as TRICKS' white key j, but HELD. One choice a key for its three layers, as an ARP key its effect. ui/tricks.c counts them 16 + j after the page's sixteen (`TS_BK`, `tkk_*`); the engine's word has the key in
    bits 20-23 and 31. It lets go when the layout or the function changes (`tkk_off`); a latched one plays on through the pages, STOP ends it.
  - *Saved*: TRK: kx2's rsv4[14], selrec, rsv3, sixteen bytes in a row that no firmware reads now (0.9.54's KITS, 0.9.92's REC key) and that every SAVE and backup keeps: 11 bits a key, ((effect - 1) * 5 + setting) * 18 + START * 3 + PLAYS, then the tag 0x5A in the last seven bits;
    without it, or with a number that can't be, the key starts as new. The sixteen: `kx2.wk`'s row WK_SPLIT (custom.md). Nothing in set2, no new magic.
  - *Such a save in the public firmware* (tried, 27 Dec 2026, simulator to simulator by `flash_dump`, both ways): a plain key on TRK is CHOPPAH's key of that place (key 1 R8, key 5 FRZ), one on SEL + or REC + does its own; an ARP key past 15 plays the effect of the same white key on
    EFFECTS (SUB DROP: LOW CUT). Saved there and back in the BLACK: each trick and each effect as they were.
  - *Their times, K3* (27 Dec 2026, VERSION 28, FLEXOR: "Il me faudrait aussi plus de réglages de temps ... la page effet 2. J'aimerais que certains aillent plus loin, plus loin dans les
    deux sens, quand c'est pertinent"). A place is one of keep.h's KP_* (8 BARS .. 1/96, NOW; `KP_48` how long, in 48ths of a beat), or a word of dsp/ovl2.h `OVL2_WORDS`; the knob stops on
    those of `OVL2_PLACES` (a bit each), longest at the left, but TAIL CUT's (NOW at the left, as before). In bold what is new: REPEAT 1/4 **3/16** 1/8 **1/12** 1/16 **1/24** 1/32 **1/64
    1/96**; RUSH **4 BARS 2 BARS** 1 BAR 1/2 BAR 1/4 1/8 (over a long way: beats till half of it is left, eighths till a quarter .. the last beats in 1/32: keep.c `rush_q`); ROLL UP 1/4 **3/16** 1/8
    **1/12** 1/16 **1/24** 1/32 **1/64**; HALF ALL 1/2 BAR 1/4 1/8 **1/12** 1/16 **1/32**; STRETCH 1/8 **1/12** 1/16 **1/24** 1/32 1/64 **1/96**; SCRATCH **1 BAR 1/2 BAR** 1/4 1/8 **1/12** 1/16 1/32;
    BACKSPIN (none before) **1 BAR** 1/2 BAR **1/4**; ECHO OUT 1/4 **3/16** 1/8 **1/12** 1/16 **1/24** 1/32; SWAP **2 BARS 1 BAR** 1/2 BAR 1/4 1/8 **1/12** 1/16 **1/32**; DUB ALL **1/4** 3/16 1/8 1/12 1/16 **1/24 1/32**;
    REV TAIL 1/2 BAR 1/4 1/8 **1/12** 1/16 **1/32**; TAIL CUT NOW **1/2 BAR** 1 2 4 **8 BARS**; SUB DROP **DOWN 4** 2 1 **1/2, UP 1/2** 1 2 **4**. DOUBLE, CLIMB, FOLLOW: no times. **A piece that goes round is
    1/4 at most** (REPEAT, ROLL UP, ECHO OUT): the line holds 0.55 s, half a bar needs 218 BPM. ECHO OUT stays off 1/64: a comb, refused.
    *Saved* in kfxm.o2k (1 + the place), sixteen bytes at the object's end; kx2.wk keeps in its two bits the nearest of VERSION 27's four, which is all an older firmware reads (and a SAVE there drops
    the new byte). Every place of before is sample for sample VERSION 27's at 160 BPM (under 110 BPM RUSH's 1 BAR, SCRATCH's 1/4 and BACKSPIN are no longer halved in silence). Scenario arptimes.
  - *Held, their picture* (pads.c `fx_bar`, `fx_bar_of`, FP_*): one bar, a white line on it: the pieces that go round, the way through the record (BACKSPIN, SCRATCH, STRETCH, HALF ALL), the pitch (CLIMB, SUB DROP, PITCH RISE), what is cut left dark (TAIL CUT, GATE CHOP), the break as DOUBLE reads it, a kick on each of the break's own (FOLLOW), the playhead; its
    name left, K3's word right. A new line of ovl2.h needs its own in `fx_bar_of`. It costs a frame what REV's does (callgrind over 1.5 s held: 15.7 to 17.4 million instructions against REV's 15.9).
    Over on its 1 with the finger still down, the bar as it plays and OVER (words.c `OV_OVER`), the key dark.
  - **Every black key that has something to show has its picture** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (27 Dec 2026, `LB_VIS`, the CUSTOM BLACK's alone; FLEXOR: "rajouter des visuels sur les effets de touche noires quand c'est pertinent"). One family: PERFORM's wave, one bar 15 px a
    16th, one white line where it is, the name left, one word or number right. One loop, pads.c `fx_bar`, a case each (a column is a `fx_px_t`: what of the break or of a kick, how high, a white line, a violet mark at the foot); a new key: a line in
    `VIS_K`, a case there. **When** (`vis_of`): GAT, RND and an ARP key without LATCH at once; the switches and the kick's keys 300 ms after their own press (`vis_t`: a tap, the page stays), only while on and doing something (held.c
    `pad_mute_why`), never over their own page (SPLIT, CHAOS, BRK SEQ), none on ARP, KEYS; SHR and KBR only while it plays. With LATCH: a tap shows none, held 300 ms it does (ARP, EFFECTS 2's too, GAT, RND); pressed off, the page (ARP: the
    bar as it plays). **A key held keeps its picture through a tap of one that has none** (X2 held, DST on each beat: the page flashed on each before; K1-K4 are the tapped one's for as long); one that has its own shows it, then the first is back at once.
    Of X2 X4 TRI, one let go gives the picture to another still down. TRICKS, MY KEYS: a picture gone, the white keys are drawn first (one or two frames of black before).
    - *The white line* is where the bar is at the tempo; the break under it, everywhere, is as it is heard (BRK SEQ's and CHAOS's slices, BREAK TIME): `bb_set`, `fx_bb`, `brk_look` for ARP's sixteen and the kick's keys too. Stopped: no line, the bar's start.
    - *ARP's first sixteen* (`fx_ov`; their box, a name and ON WHILE HELD, gone; what it said is on the cards): from what dsp/ovl.c does with AMOUNT, RATE, SWEEP, read each frame. DIVE RISE RADIO LOW CUT JET: the colour of what is left, a white line the
      cutoff (JET its notch), 20 Hz at the foot, 18 kHz at the top, DIVE's and RISE's from the press (`ovl_since`). CHOP GATE DUCK the gaps, PAN left up, right down, CRUSH steps, LO-FI blocks, DIST SMASH the tops, RING its beating, BOOM the lows,
      OCTAVE each 16th stretched, how far down at the right (-12 ST). TAKES KICK alone: the kicks as they play, none while KIL holds them. RING (34 times), CRUSH and LO-FI (4 px at most) are drawn larger than they are: a column is 6 ms. A height is
      what is heard, not what is left of the numbers: measured on the sound, SMASH, DIVE, RADIO, DIST, BOOM.
    - *The kick's*, X2 X4 TRI, AIR (`kk_set`, `fx_kk`): the bar's kicks as they come (KICK KEYS' rhythm, KIL, the others held too), how many at the right (8 HITS); ROLL SUB narrows the orange on the kicks the engine changes; AIR each kick over where
      `live_make` ends it, the break in the hole. Not in it: a step's CHANCE, NUDGE, HITS, note, BUILD, ARP's DOUBLE and FOLLOW, the kick's true length.
    - *The break's*, SPL CHS BSQ (SCH, PLY) SHR BTM, and GAT RND KBR made again (`bb_set`, `fx_bb`): the break as it is heard, a violet mark under the 16ths the key acts on (SPL's: break B). From the engine's own functions and dice, dsp/brk.c `brk_look`
      (main loop); RND's is what was heard. SHR's move is marked where it lands, once, unless EVERY brings it back. GAT's gaps are
      the engine's (from each step of the break's; at DOUBLE, 1/8 and 1/16, it never closes: the engine's own way, not the picture's). KBR: the break going out as MODE and TIME say (END FADE: the whole loop, then its fade). Not in it: a
      pitch, a roll in 6 (4 shown), BAR END's REVERB as long as it rings. For it `sp_map`, `bc_pick`, `ch_apply` take parameters they read by themselves before: every scenario's
      sound is the same sample for sample.
    - **Refused, the page's wave stays**: NTE (it had one for a day: AIR's picture with a line, and no wave can show a note; its cards say it), KBR's CUT (over before the 300 ms: an empty bar), KIL, KDR KSN KHH KCP, MOT (on or off, the header says it), CRK (the snares it takes depend on what BRK SEQ and CHAOS play then), RSB (seen in X2's), MOD, KCK SNR HAT CLP (played), DST SUB SDR DRV XSB PEQ MEQ HRM SCR
      SCK D+ WRK DEN PNC GRT HIT CLK (switches, tapped; the kick with and without would be two of kick.c's pictures, 3 ms a frame, and PERFORM shows the real one at the next kick). BMX and FLT keep theirs.
    - Flash: 3,612 B for them all, 578,588 B in all, 2,976 left (577,960 before them: the room made on the same day, room-cores.md), SRAM as it was.
      A whole picture (callgrind on the PC, both bands, thousands of instructions): 592 (GAT) to 681 (DIVE), JET 713; of those of before, DUB 440, SCRATCH 566. **More than BACKSPIN's 523, the
      limit asked for**: the band sent to the screen and its 240 columns are 400 of it whatever is drawn. So the picture and the strip over it are drawn turn about (main.c), one a frame: the dearest frame is 646 to 755 (SPL X4 JET BACKSPIN) where it was 782 to 1,276,
      the strip at some 30 a second. Not timed on an FM-1. If the flash runs short: BOOM and DIST first (the nearest to PERFORM's own wave), then BTM.
    - Scenario keypics2 (its end: a key held and another tapped, LATCH, stopped, TRICKS and MY KEYS); heldpage's `pix page`: the page there too, or on the BLACK a picture.
  - Scenarios arpfx2, arpheard, arpover, trickkey (tests/ci_custom.txt).
- **X2 X4 TRI LAST AS LONG AS THEY ARE HELD, ON A NEW FM-1** (26 Dec 2026, VERSION 18, FLEXOR: "Par défaut, le kick x2, x4 et le triolet ne sont pas en latch ... On appuie et quand on lâche, ça désactive"): VERSION 12's `set.half_mt_off = 4`
  (KIL a switch) had made the three switches too; factory.c 0x3C. KIL stays a switch in the public version. A saved FM-1 keeps its own (K1 LATCH, the key held). Scenario x2held.
- **REVERSE'S ARROWS HAVE NO BLACK BOX** (26 Dec 2026, VERSION 18, FLEXOR: "un gros carré noir tout moche ... du blanc un petit peu détouré"): pads.c, two larger white chevrons with a dark edge of 2, on the wave. No other effect's picture had one (VINYL
  BREAK's black column holds its figures).
- **THE TWO LAYOUTS AS FLEXOR CHOSE THEM** (26 Dec 2026, VERSION 14, their page's database, `layouts/loaf` and `layouts/flexor`; "Tout ce qui va changer, c'est vraiment le layout de base avec les touches seules ... Je peux carrément vider ... tout le
  choix de SEL et de REC pour le layout flexor. Et pareil pour les knobs, ils ne font rien en SEL ni en REC"). LOAF: R8 R16 R32 REV DUB HLF GAT RND ARP(DIVE) VNL KIL. FLEXOR: R8 R16 R32 ARP(DIVE) ARP(RISE) TRI X4 X2 GAT DUB KIL, nothing on SEL + nor REC +
  (`ky_all3`: given one there, YOURS starts as its copy). It is a place of its own, `BKP_FLEX2` 4; the FLEXOR of before, three layers, is `BKP_FLEXOR` 1, card FLEXOR 1, off the wheel as CHOPPAH: a save on it plays on. Effects of ARP keys 4, 5, 9: YOURS's three
  wait in kx2.px_rsv (tag 0x9C; 0x9B two alone) while a ready layout is read; `lay_fx` gives the ready one's. **SEL + K1-K4 can be given nothing**: `SK_NO` (code 255), ITS OWN in KNOBS, the knob does what it does alone (REC +'s way); a new FM-1's four, and after
  RESET; a kick saved with its own four keeps them; the CUSTOMs keep FLEXOR's. A firmware of before reads 255 as the knob's own.
- **FLEXOR'S OWN LAYOUT LIVES IN THE CUSTOM, AND SIMPLE COMES FIRST** (26 Dec 2026): "moi, dans la custom, je vais me faire un layout qui sera que dans la custom, qui sera mon layout de base, qui va évoluer"; "pour l'instant, un layout simple vaut mieux que trop de
  layout compliqués. Donc aller droit au but et l'affiner plus tard". No third layout, no layers written for the player, until they say.
- **An ARP key's effect may go past 15 in the CUSTOM BLACK** (26 Dec 2026, `LB_FX2`, custom.md, *ARP's second sixteen*): read it with `arpk_fx(j)`, the one touched last with `ovl_last`, an AMOUNT with `ov_amt(e)`, never a nibble by itself; write with `arpk_set_fx`,
  `ovl_last_put`, `ov_amt_put` (app/ui/ovl2.c; without the switch they are the bytes of before).
- **X2 X4 TRI LEFT ARP'S EFFECTS** (26 Dec 2026, FLEXOR: "il ne faut plus qu'ils soient dans les ARP FX et qu'ils soient remplacés par 3 ARP FX différents"; no second page: "la place c'est quelque chose donc ... on va affiner la première"): white keys 14-16 are OCTAVE,
  SMASH, LOW CUT (mix-fx.md). Black keys still. ARPR_TAG 0x7E; a save of before (0x7D): an ARP key that had one is that function's own key from the first start, on each layer that had it (ovl.c `ovl_kick_out`; scenario keysloaf's end, `arpold`), a MOTION's not looked at
  ("dans une motion, on s'en fout").
- **The layout of before is called LOAF 1 on the card** (26 Dec 2026, VERSION 15: no CHOPPAH on the screen but at power-on, ui.md), as FLEXOR 1 is FLEXOR's of before: place 0, off the wheel, its keys and its saves the same.
- **LAYOUT: LOAF, FLEXOR, YOURS; CHOPPAH IS OFF THE WHEEL** (26 Dec 2026, VERSION 14, FLEXOR: "tu peux enlever le layout Chopa, tu peux le supprimer. À la place, on met le layout l'autre, qui sera le layout de
  départ et de base, quoi. Et puis, on va affiner tout ça tout doucement"). LOAF is a place of its own now, `BKP_LOAF` 3 (saved in bk[1]; 0.9.137 reads it as CHOPPAH), its eleven BK_LAY's third row (`bk_lay(p)`), read only; YOURS says YOURS,
  LOAF's keys in it or not. A new FM-1 and RESET, KEYS AND KNOBS: LOAF, YOURS starting as its copy. The wheel is ovl.c `KY_W`. **An FM-1 saved on CHOPPAH (0.9.137's start, so most players) keeps it**: DUB on the last, its card CHOPPAH, until
  LAYOUT is turned; then it isn't met again. SEL + and REC + on LOAF are the player's own bytes, as they were on CHOPPAH. The CUSTOMs: FLEXOR, YOURS (the word LOAF there still is YOURS as a new one has it: FLEXOR's three layers). Asked at the same
  time: whether FLEXOR's own stays on the public wheel (not answered: it stays). Scenario command `bklay N`.
- **THE PAGE THEY WERE CHOSEN ON** (26 Dec 2026: "On va bosser sur le layout flexor et on va bosser sur les layouts. Fais-moi un artefact pour le layout loaf et pour le layout flexor"): their private page
  https://claude.ai/artifact/PvQscfWx19ZaEs16vt5PNK (slug b99e2eb0-d57c-4ca4-bc05-6f44e277ea1c), database `layouts/loaf` and `layouts/flexor`: keys (PLAIN 11, SEL 13, REC 13; BKF_NAME's words, "" its own), fx (an ARP key's effect), sel and rec
  (K1-K4), note. No document: as the firmware has them today. FLEXOR's SEL layer has FLT twice, keys 6 and 7. LAYOUT turns no knob today: SEL + K1-K4 are each kick's.
- **A NEW FM-1'S KEYS ARE CHOPPAH'S, KIL ON THE LAST, A LATCH** (26 Dec 2026, VERSION 12, after FLEXOR tried the public version on an empty FM-1: "J'aimerais garder le layout par défaut comme étant celui de Chopa ... on va le
  modifier un petit peu", "garder l'interrupteur de kick tout à droite sur la dernière touche noire, mais il faut que ce soit un latch"; "mon layout ne doit pas du tout être le layout qu'il y a sur la version publique"): R8 R16 R32
  REV FRZ HLF VNL GAT RND FLT KIL, nothing with SEL nor REC (the player's to give), OCT- and OCT+ the pitch. ovl.c `KY_FACT`, factory.c `fact_keys`; `set.half_mt_off` bit 2 is KIL's LATCH. DUB is off it (still in the
  forty-four). The CUSTOMs keep FLEXOR's three layers (`#if LB_CUSTOM`). LAYOUT keeps CHOPPAH, FLEXOR, YOURS: a save's own never changes. The layers SEL + and REC + are named nowhere a newcomer looks (the TUTORIAL,
  Start in 5 minutes): "il faut pas mentionner ça parce qu'en fait, les gens vont faire ce qu'ils veulent avec les black keys".
- **REC MODE IS BACK, RECORD UNLESS THE PLAYER TURNS IT** (26 Dec 2026, VERSION 12; FLEXOR: "rec soit un mode qui est allumable mais pas de base ... Il faut que j'ai un endroit où régler ça. Activer, désactiver justement
  le mode rec Black Keys. C'est important parce qu'il y a des gens qui vont utiliser rec pour d'autres trucs"): GLO, SETUP, **ALGORITHM**: RECORD, BLACK KEYS (`rec_bk()`, the same saved bit as 0.9.137's, kx2.rsv[RL_RSV] bit 0).
  RECORD: REC records as it is pressed, on any page, and is no layer: its wheels, K1-K4, black keys and parts (KEYS and KNOBS REC +, `ky_here`, `kn_here`) aren't there. BLACK KEYS: the layer held, twice locked, tapped on SEQ it
  records. The CUSTOMs' new machine: BLACK KEYS. Scenario recmode.
- **ARP, KEYS: one tab for the three layers** (25 Dec 2026, the next LOAF BREAKER, SPEC 2.7, 3.1, 3.2; ovl.c `ky_*`, KY_DOOR; the pages BLACK, SEL BLK, REC BLK and their `bk_turn`, `BK_GRID`,
  `BKG_*` are gone). A part a layer: 0 PLAIN, 1 SEL +, 2 REC +; key j 0..10, 11 OCT-, 12 OCT+ (parts 1 and 2). `ky_raw(p, j)` what it does as written in the layout in use, 1 + BKF_*, 0 its own;
  `ky_fn` what it plays; `ky_at` its byte in YOURS (set.bkeys.bk[2 + j], one less than the others; kx2.selk; rl_at; set2.oct, the player's own on every layout). Nothing saved moved, no new value.
  - **A key pressed plays the part shown** (25 Dec 2026, after TEST 3 played as a stranger; pads.c `bk_layer`): on SEL + or REC +, nothing held, its function of that part (its own where it has none), OCT- and
    OCT+ alike, the lights and the strip with it; until then it played its plain one, so BSQ switched BRK SEQ off where BRK TIME had just been chosen. SEL or REC held or locked: theirs, on any part. Scenario keysgrid.
  - LAYOUT (`ky_layout`) writes bk[1] and no more: 0 CHOPPAH, 1 FLEXOR, 2 YOURS (CUSTOM until then). FLEXOR LAYOUT has two ARP effects of its own (keys 5 RISE, 9 CHOP) and a key's effect is one for
    every layout: YOURS's two are put aside as it is picked and given back as it is left (kx2.px_rsv[0] FLAY_PTAG 0x9B, [1] a nibble each: bytes no version has written; kx2.rsv[50..51], the REC button's function until 0.9.92, still hold 0x86 on FLEXOR's save). Until then
    LAYOUT walked end to end left key 9 on CHOP. Scenario keysloaf, and the three layers of FLEXOR's backup, walked twice: the same bytes.
  - FUNCTION on a ready layout makes YOURS its copy (`bk_custom_of`, its three layers on FLEXOR's), only while YOURS holds nobody's keys (`ky_yours`: CHOPPAH's start, or LOAF); else the card waits:
    YOURS FIRST: K1 (`ky_keep`). Until then one detent of K3 on CHOPPAH wrote over the player's layout.
  - The grid is `KY_FN`: BREAK 20, KICK 17, DRUMS 7 (`KY_FAM`, the Studio's table 6: a row's family; ten a row, edx_view kind 1). HRM SCK D+ DEN PNC GRT HIT SUB, MOT SCH MBD are off it: a key that has one plays it,
    shows its name, and FUNCTION finds it again past the end (`wheel_step`). BKF_* never move. K4: EFFECT, NOTE, or ROLLS (what R8 R16 R32 roll: set.pads.rsv[0], LFO, ROUTING until then); TAKES on GAT DUB REV FRZ HLF RND since VERSION 42 (drums.md, first entry).
  - A black key pressed there picks itself and does its job (it was swallowed); OCT- and OCT+ too, on the two layers. `bkto NAME`, `bkput K NAME` (S3, R3: with SEL, REC; S12 R13 the OCT) for a scenario.
  - LOAF is a word, never a place of the wheel: `ky_loaf()`, YOURS holding `KY_FACT` (SPEC 3.1's table, FLEXOR's three layers of 23 Dec key for key) and `KY_ARP`'s four effects. factory.c `fact_keys` writes them
    (a new FM-1; RESET, EVERYTHING and KEYS AND KNOBS), REC + K1-K4 PRE MID, its FREQ, DRUM FLT, X FREQ, set.half_mt_off 0x38 (X2 X4 TRI and KIL stop with the finger), LO-FI TAKES BREAK, REC MODE's bit for
    0.9.138, which plays them all; `fact_chaos` what waits behind CHS and SHR. SEL's card says KEYS: THE BREAK, REC's KEYS: THE KICK only on LOAF.
  - **The strip shows the layer in hand, a key of it held too** (25 Dec 2026): main.c `strip_l` (0 the plain keys, 1 SEL's, 2 REC's, held or locked), its names `bk_fn_shown`'s, as the lights. `ui.sel_foot` says whose
    K1-K4 are: a held key's take them back (`bk_knobs_held`), and the strip, which read it, went back to the plain keys' names while SEL's went on playing. Scenario striplayer.
  - An ARP key says its effect on the strip (`bk_nm`: LOFI CHOP JET ..).
  - CRUSH, EFFECTS' white key 4, comes at 100 % on a new FM-1 (factory.c `fact_keys`; 25 Dec 2026, TEST 3 played as a stranger): at the 70 of `def_keys`, 0.9.138's, what it adds is 37 dB under
    the kick and the break, a key that does nothing; at 100, 17. DIVE RISE DIST BOOM keep 70: heard. ROLL SUB's key (REC + 5) alone changes not a sample until the kicks roll (X2 X4 TRI, 40 to 56 %).
- **A black key held, and one that does nothing** (25 Dec 2026, the next LOAF BREAKER, SPEC 3.3, 3.4; held.c, pads.c PAD_KNOB). R8 R16 R32 leave K3 to the page (`pad_sk` gone); an ARP key's K3 is RATE or SWEEP where its
  effect has one, else the page's, KICK X2 X4 TRI have no AMOUNT; SPL BREAK B, BARS (SPT_BARS), B PITCH; BMX's K4 WHEN; KIL's LINK TO `kil_link_text` (FX1 EQ). FX with a key held is nothing any more (`ui.pad_more` gone): a key
  saved OFF there (set.ovl_pad bit 5) stays OFF until its K1 or K2 is turned, that detent says ARP / ON and does no more. `pad_mute_why(f)` has SPEC 3.4's table, read from what the key's own code tests, asked once as
  the key goes down (`held_press`): the line in the cards' place, the header's message taken away (DRIVE ON over DRIVE IS OFF said two things), the strip and its lights drawn over it. `no_kick_why`: no kick in the four bars of the
  pattern, nor a rhythm of KICK KEYS; not for a KIL that mutes the drums or is linked to an effect. SCR is silent only with HIT, FADE and TAME at 0 too. The CHS key wrote CHAOS 40 when nothing was set (0.9.76): no more.
  `PAD_TITLE` is gone: BKF_LONG says the same, TRI is TRIPLETS, SHR CHAOS FILL, SCH BRK SEQ. Scenarios bkheld (every key's cards), silentkey, silentdrum (the public list's: the CUSTOMs have no drums), held, chskey, kill, arp;
  `foot TEXT`, `hcard K2 NAME=VALUE`, `yours keep|same|other`, `arpfx K NAME`, `arpoff 1`, `ksw N`.
- **REC MODE is gone, REC has one rule; a key held keeps its page** (24 Dec 2026, the next LOAF BREAKER, SPEC 1.1, 2.0, 2.3). main.c `input()`: held, REC is its layer (K1-K4, the three wheels,
  the eleven keys, OCT- and OCT+) on every page; twice within 400 ms, it stays, blinking, until pressed again; tapped on SEQ, the record goes on or off and it goes on over the other
  pages (SEQ, REC, HOME), lit steady, the header saying REC; tapped elsewhere, it stops a record or opens its card and writes nothing; SEL held + REC is the clear. A tap under a locked
  SEL frees SEL and says HOLD SEL. The CUSTOMs: `LAY_REC_TAP` 0, REC tapped opens its card everywhere (FLEXOR has had REC MODE BLACK KEYS since November) but on PATTERN with a row of the BREAK in hand, stopped: there it starts and ends the break step by step (TEST 2, seq-song.md; `rm_sel`'s bit 1 is `step_row()` there). The saved bit (kx2.rsv) is left as it is and read by nobody.
  A tap means what it means on the page where the finger went down (`rm_sel`'s bit 1), whatever comes before it is up: REC, HOME in one roll on SEQ records, REC, SEQ from another page
  doesn't; a slice played while REC goes down on SEQ doesn't take the record away; and REC's card, as SEL's, never opens over a hand that has gone on (a key or a button meanwhile). Scenario recrule.
  One locked at a time, SEL or REC; a press of one lets go of the other. FLEXOR's older words below on REC MODE say how it came: the gesture they asked for is now everybody's.
  A key held, any page: its picture over the page where it has one (25 Dec 2026, back: ui.md, *A black key held*), its settings are the cards, and they turn as a page's do (25 Dec 2026, ui.md, *A knob turns*: lit whatever is
  off, NOT HEARD: said by the header, grey where the page's own card refuses: held.c `bk_card`; SHR's LANDS with a SHUFFLE, BSQ's row on THE BREAK). Scenarios recrule, reclayer, heldpage (the
  forty-four functions on five pages: the same pixels with the finger down).
- **A slice's own effect has no page any more** (24 Dec 2026, the next LOAF BREAKER, the plan's 5.3; lb_layout.h
  `MFX_NOSLXUI` 1, back with 0: 840 B): a white key held + FX opens EFFECTS and K1-K4 stay that key's loop (until 0.9.138: EFFECT,
  AMOUNT, TONE, LEVEL). What a save holds plays on as it did (`set.slx`, `brk_slicefx`) and keeps its tag on PERFORM's slices, at
  the top right of its block now (at the foot it ran into a two-figure number and under a loop's dot); RESET › WHITE KEYS
  empties it. Scenario slicekeep: a LO-PASS saved on every slice (`bad_slx 1`), heard and shown, and FX with the key held.
  **Its key says it, SEL takes it off** (25 Dec 2026, FLEXOR, with a photo of HOME: "c'est quoi le LV sur la 3ème step": in their save slice 3 is at 44 %, set on 0.9.138 with the key held + FX, K4, by accident surely, "effectivement le volume est plus bas mais je ne sais pas comment j'ai fais ça",
  heard each time slice 3 plays; here nothing but RESET took it off). A white key held whose slice has a level under 100 % or an effect of its own says it in amber on its title's line, KEY 3 3/16 LOOP **LEVEL 44%**, or the
  effect's name with its level, RING MOD 44% (keys.c `slx_own`; where the line is full the mode's name gives its place, K1's card has it). SEL while that key is held puts back its loop AND its slice's own effect and
  level (`brk_keyset_defaults`, `brk_slicefx_defaults`): the tag on HOME goes, the header says KEY 3 / AS NEW. A save plays as it did until then. Scenario keylevel; `slx K TYPE,LEVEL` sets one, `slx K = TYPE,LEVEL` asks.
- SPL (25 Nov 2026, 0.9.78, FLEXOR: "rajoute une touche noire split on / off"): `BKF_SPL`, last in BKF_* (after CHS): a press, the break playing's split (HOME › SPLIT K1, kx2.sp SP_ON) on or off, its B and bars kept (no B yet: the next break, as SPLIT shows it), the break again at the next bar (break_ask); lit while on (`split_on`); a break past WK_NB: NOT ON THIS BREAK. CUSTOM / SEL BLACK / REC; scenario splkey (and the scenarios turning K3 left of R8, or REC's list, one more). FLEXOR LAYOUT remade (0.9.78, FLEXOR, on https://claude.ai/artifact/DVMkj5gTUY7xE9uHSZwkiV, store `layout/flexor`: keys[12], sel[12], arp[12], note): R8 R16 R32 DUB ARP(RISE) TRI X4 X2 ARP(CHOP) CHS KIL, REC VNL; its own SEL layer, key 4 ARP, 5 GAT, 6 FLT, 7 RND, 8 FRZ, 9 SUB, 10 DST, REC KBR: app.c `FLX_SEL` / `FLX_REC`, read by selb_fn / rec_fn / rec_key_on while FLEXOR LAYOUT is in use (nothing of the player's overwritten: his SEL BLACK and REC stay for the other layouts; K1 passing over FLEXOR LAYOUT changes nothing); edited there (SEL BLACK, the REC key, K3), ovl.c `bk_custom_of` makes a CUSTOM of all of it first; flexor_lay_fix sets keys 5 and 9's ARP effects once (FLAY_TAG 0x5C) and when picked. Scenarios on the 0.9.61-0.9.77 layout start with the host's `layout_0961`; flexlay checks the new one. On FLEXOR LAYOUT REC plays VINYL BREAK: it no longer records (his choice).
- KCK SNR HAT CLP (26 Nov 2026, 0.9.81, FLEXOR, from issue #4: "map them to the Kick, Snare, Hi-Hat, and Clap ... to finger-drum and live-record"; his choice: four assignable black-key functions, "il pourra le configurer lui-même"): `BKF_KCK`..`BKF_CLP`, last in BKF_* (after SPL; KCK + d = DR_*); main.c a press each `midi_drum(d)` (REC playing: written into the lane), bkf_lit while held; CUSTOM / SEL BLACK / REC; in no preset layout. Scenario drumkeys; the scenarios turning K3 left of R8 (or REC's list) four more.
- KIL MUTES (26 Nov 2026, 0.9.85, FLEXOR, from issue #5 (a player: a toggle kill, "mute the entire drum section"; the
  toggle was there already, KIL's K1 LATCH and KBR's K4): KIL's K2 MUTES KICKS (as before) / DRUMS (snare, hat, clap) /
  ALL, `kil_what()` (set.half_mt_off bits 6-7, 3 read as KICKS), `KIL_NAME`; the render's `kil_k` / `kil_d` (np = 0: every
  drum hit, the black keys' KCK..CLP too while it holds); pads.c `kil_what_turn`; main.c kil_focus K2 and its foot card.
  Probes phits (the drums' hits since the last look, `perc_hit_n`) kilwhat; scenario kilmutes. K3 LINK TO (3 Dec 2026,
  FLEXOR: "quand je coupe le kick ... ça coupe l'égaliseur qui était sur le break ... avoir des basses sur les breaks"):
  OFF / FX1-FX4, set2.kil_link (appended after lgrp), pads.c `kil_link_turn` (PAD_KNOB, pad_knob_value / turn, main.c's
  kil_focus K4 and its card; K3 until the same day, then FLEXOR: "garder le filtre dj de k3 sur les touches noires le plus
  souvent possible en utilisant k4 à la place": HLF's LATCH, KIL's LINK TO, SPL's BAR OF B, PEQ's PRE HIGH on K4, K3
  the page's, HOME's DRUM FLT; a new key's settings leave K3 free when they can); app.c fx_apply bypasses that slot of the chain (a copy of set.fx, `kil_linked`) while
  kick_hold, main.c `kil_link_poll` each frame applies the chain again when it changes (no set_dirty: a bypass, not a
  setting). Probes killink kilfx; scenario kilmutes (kil_link.png). K3 LINK FX (5 Dec 2026, FLEXOR: "sur K3 ... link effect ...
  éteindre, allumer"; K3 no longer HOME's DRUM FLT while KIL is held: its LATCH on, KIL let go, HOME's K3 turns it):
  OFF as before (the linked slot bypassed while the kicks are out), ON the slot on while they are out and bypassed while
  they play; set2.kil_link bit 7 (app.c `KIL_LON`, `kil_link_n`, `kil_link_now`: kil_linked 1 + slot, | 0x10 forced on;
  an older firmware reads it as OFF); pads.c `kil_lfx_turn`. Scenarios kilmutes (kil_linkfx.png), kill (LATCH).
  Bluetooth (the same issue):
  still FLEXOR's no, but he gave the player his blessing to add it in his own fork or custom build (26 Nov 2026).
- XSB (26 Nov 2026, 0.9.86, FLEXOR: "une touche noire assignable pour le ON/OFF xsub freq afin de jouer en live"):
  `BKF_XSB`, last in BKF_* (after CLP): a press, the kick's SUB SPLIT muted or back (kick_px_t `xoff` toggled, its old
  rsv[0]; app.c klab_send hands kick_set_px xo 0 then; FLEXOR: "comme un mute", X FREQ never touched); lit while heard; X FREQ turned on its page (kpx_turn) clears xoff; the knob
  function SK_XO (29 Nov 2026, FLEXOR: "il fonctionne dépendamment du mute ou du unmute") the frequency alone, 1..KICK_XO_N
  (40-300 Hz, never OFF), xoff untouched, its value "M " before the Hz while muted; the XSB key held, its K1 (9 Dec
  2026, FLEXOR: "mettre à 0 (off) le xsub sur la touche noire") goes on to OFF after X FREQ's 300 ms pause at 40 Hz
  (track.c `xo_key`, set by main.c bk_more_turn: xo_turn), OFF mutes it too (xoff bit 0), and while X FREQ is OFF a
  press switches nothing (X FREQ OFF: K1 UP); K1 up from OFF 40 Hz, still muted, the next press brings it back; each kick's (kx2.px), COPY copies it, a built-in PRESET clears it. CUSTOM / SEL BLACK / REC; probe
  xoff; scenario xsbkey; the scenarios turning K3 left of R8 one more (recsel kickx2 kickx4 kiltri killbreak reckey chskey
  splkey drumkeys).
- RISE's RETURN (27 Nov 2026, 0.9.95, FLEXOR: "un fondu paramétrable sur le retour, enlève le latch de rise et
  remplace le par un sweep dans l'autre sens"): set.ovl_sweep bits 4-6 (0 CUT: older saves; 1..4 1/4 BAR .. 2 BARS; 5 1/16, 6 1/8 since 1 Dec 2026, FLEXOR: "un cut possible plus
  bas, style 1/8 ou 1/16", turned in pads.c RET_ORD's order CUT 1/16 1/8 1/4 BAR ..;
  defaults 1/4 BAR), pads.c `rise_ret` / `rise_ret_turn` / `sweep_turn` (SWEEP's writes keep those bits); RISE never
  latches (`arpk_latch` 0, the ARP page's keys held); K4 RETURN on the ARP page and an ARP key on RISE; dsp/ovl.c
  `p_ret`, `rise_tr`: let go, RISE stays on while rise_tr comes down to 0 over RETURN, then its 5 ms fade. Probe rret,
  scenario risereturn, engine test.
- PEQ (27 Nov 2026, 0.9.93, FLEXOR: "un setting touche noire on / off pour la totalité des eq pré disto (qui ne modifie
  rien a l'allumage comme le setting touche noir xsub)"): `BKF_PEQ`, last in BKF_* (after MOT): a press, the kick's PRE
  EQ (PRE L / M / H) flat or back, `xoff` bit 1 (XSB's bit 0; X FREQ turned clears bit 0 alone), klab_send hands
  kick_set_px eq_g 0 then, the bands' DB / FREQ / Q never touched; lit while heard (a band's DB set, bit 1 clear); a band
  edited on its page (kpx_turn) clears bit 1, the knob functions (SK_PRE.., motions) don't. Probe peqoff; scenario
  peqkey; the scenarios turning K3 left of R8 one more (and mset's R8 to MOT, -2).
- NTE (8 Dec 2026, FLEXOR: "une touche noire qui me permette de changer la hauteur des notes pour jouer une autre note,
  donc avec un latch ou pas, et avec des notes assignables ... plusieurs black keys avec ... plusieurs notes
  différentes. Tout comme je peux mettre plusieurs harpes"): `BKF_NTE` last in BKF_* (BKF_N 50; BK_GRID's last cell,
  DRUMS row after BMX; the K3 left-of-R8 scenarios one more: sculptkeys octkeys drumkeys xsbkey peqkey drumkill). Each
  key its own, as the ARP keys: set2.nte[14] (appended after uname; [0] NTE_TAG 0xE7, [1 + j] NOTE + 24 in bits 0-5,
  TARGET bits 6-7 NT_KICK / NT_BREAK / NT_BOTH, [12..13] LATCH a bit a key; untagged +12 KICK no LATCH): app.c
  `ntk_note` / `ntk_tgt` / `ntk_latch` / `ntk_set` / `ntk_set_latch`. pads.c `nte_held` / `nte_lat` (one latched at a
  time) / `nte_ord` (the last pressed held sounds, else the latched one), `ntk_key`, `nte_poll` each frame (main.c's
  key loop): `nte_cur`, app.c `nte_kf` (the render multiplies every kick hit's kpm by it before kick_pitches) and
  `nte_bs` (brk_pitch(set.pitch + nte_bs), settings_apply too); `ntk_is` (any layer: a key no longer NTE drops its
  latch). Held: K1 NOTE, K2 TARGET, K4 LATCH (K3 the page's); lit by key (`ntk_on`, the four lit loops). Probes ntcur
  ntkf ntbs ntfoc; scenario notekeys. In the VST (lbcore lb_key_knobs: the key's NOTE, TARGET, LATCH); not yet in
  VST-X.
- SEL / REC + OCT- / OCT+ (2 Dec 2026, FLEXOR: "pour sel + octaves et rec + octaves tu peux les rajouter a gauche dans
  SEL black et SEL rec"): set2.oct[4] (SEL OCT-, SEL OCT+, REC OCT-, REC OCT+; 1 + BKF_*, 0 none), app.c selb_fn /
  recb_fn / bk_fn's keys 11 and 12, common.c `OCT_KBIT` 27 (bkf_mask over 13), main.c input(): OCT- / OCT+ pressed with
  SEL (or REC as SEL) and a function there: bit 27 / 28 among the keys and bk_sel_dn / bk_rec_dn's 11 / 12 until let go,
  the OCT button stripped (no pitch); ovl.c SEL BLK / REC BLK: O- O+ left of key 1 (BK_SL_PAGE, bk_slpos / bk_slsel: K2's
  order OCT- OCT+ 1..11; bk_sel_fix), every layout's own (no CUSTOM copy); RESET's SEL KEYS clears them. On SEL BLK
  and REC BLK (5 Dec 2026, FLEXOR: "que les octaves fonctionnent de la même façon sur sel black et rec"), OCT- / OCT+
  pressed pick themselves (ui.bk_sel 11 / 12, main.c's OCT block), as a black key there does: no pitch, no function.
  Scenario octkeys.
- ROLL VIEW (the next LOAF BREAKER, 25 Dec 2026: on GLO › SCREEN's ALGORITHM, ROLL or PAGE, every held key's wave PERFORM's: ui.md, *A held key's wave is PERFORM's*; what follows is 0.9.138's) (2 Dec 2026, FLEXOR: "quand j'appuie sur les rolls des touches noires j'ai la waveform quand même ... la
  même vue du roll mais avec une waveform custom"): SYSTEM › SCREEN FX K3 (empty since 0.9.97), set2.rollv, common.c
  `RV_*` / `rv_mode`: ROLL the grey picture (as ever), COLOR pads.c `fx_slice_col` (wave_col over wave_b's columns of the
  slice's span, WAVE TYPE's style, the hit playing a white mark under it), WAVE main.c `foot_pad_hidden` (a roll held
  sets no ui.shown: the page and its strip stay) and `foot_pad` (the foot, fc_ctx and draw_foot's EDIT branch read the
  hidden roll's knobs). Probes rollv shown; scenario rollview. (The next LOAF BREAKER: GLO, SCREEN, ALGORITHM, since 25 Dec 2026.)
- The black keys held, their settings (3 Dec 2026, FLEXOR: "quand je maintiens la touche noire de move de shred ...
  utiliser le knob K1 ... où que je sois pour changer les moves de shred ... comme par exemple je peux naviguer dans le
  menu arp à partir de la touche noire, tous les paramètres où c'est pertinent"): pads.c PAD_KNOB DST DISTO, DRV DRIVE,
  SDR SUB DRIVE, XSB X FREQ, PEQ K1 K2 K4 PRE LOW / MID / HIGH (the knob functions SK 3, 5, 21, SK_XO, SK_PRE + b through
  selk_turn / selk_value), SPL K1 BREAK B, K2 BAR OF A, K4 BAR OF B (global.c split_*), CHS K3 CHAOS / K4 ROLLS
  (chaos_* with ui.chpg 0), SHR (BKF_BRC) FILL / EVERY / LANDS (chaos_* 2, 4, 5), SCH and BSQ PATTERN (poly_preset_turn) / PICK / VARY /
  GAPS (poly_* with chpg 3 and ui.plane PL_MIX, put back after); main.c `bk_more` / `bk_more_sk` / `bk_more_value` /
  `bk_more_turn` (after every page; pads.c's pad_knob_value / turn hand them over), `HF[]` the keys whose press sets
  ui.pad_focus, the let-go loop over every key with knobs (not the first twelve alone). Scenario bkheld.
- The kick sculpted by black keys (4 Dec 2026, FLEXOR: "des touches noires pour les harmoniques ... le scream et le
  screech ... le disto plus ... sculpter le kick en live en rajoutant des layers, d'effets"): `BKF_HRM` SCR SCK DPL (D+)
  WRK MBD DEN PNC GRT `BKF_CLK` last in BKF_* (BKF_N 48; the K3 left-of-R8 scenarios ten more): switches of the kick
  playing, each kick its own in kx2.px: xoff bits 2-7 (app.c KO_HRM .. KO_MBD), xoff2 (the old rsv[0]: KO2_DEN, PNC, GRT,
  CLK), heard only with a key of the layout (or SEL / REC layer) doing it (`ko_off` / `ko2_off`, bk_has as DST's);
  applied on copies: kick_send's `kick_sw` (SCREAM, SCREECH, D+ DRIVE / TYPE / SCREECH / TAIL plain, the layers' level
  0, with DST DRV SUB), klab_send (WRECK's type, MB DRIVE's and HARMONICS' bytes, DRIVE ENV's MODE). Lit while heard
  (pads.c bkf_lit). Held (main.c HF, bk_more, `bk_kick_knob`: the pages' ps_* / wr_* with ui.kpage put back, selk 4 for
  D+, a layer's LEVEL): HRM 2ND-5TH, SCR SCREAM, SCK SCREECH, D+ DRIVE TYPE · TAIL, WRK TYPE AMOUNT · MIX, MBD LOW MID ·
  HIGH, DEN MODE DEPTH · TIME (K3 the page's), PNC GRT CLK LEVEL. Host `kset sw.hrm|scr|sck|d+|wrk|mbd|den|pnc|grt|clk`;
  probes sculpt (xoff | xoff2 << 8), sculit (lit, a bit each from HRM); scenario sculptkeys.
- The black keys' pages as a grid (4 Dec 2026, FLEXOR: "refaire les pages de sélection pour les touches noires ... une
  vue globale ... comme une liste déroulante, mais ... garder les touches noires en visuel"): ARP › BLACK, SEL BLK, REC
  BLK (common.c `BK_PAGE`, `TALL_PAGE` with BRK SEQ's PL_PAGE: the wave 20 rows, the page 64..205, the cards alone from
  206); ovl.c `bk_draw_at`: the keys (28 rows), the key, its family and its function, then `BK_GRID` 5 x 10 (BREAK, LIVE
  from the second row's fourth, KICK, SCULPT, DRUMS; `BKG_OWN` ITS OWN on SEL / REC BLK, `BKG_FAM`, `BKG_COL`), the
  key's lit, those on another key of the layer white. K3 walks the grid (`bkg_step`; SCH not in it), so the scenarios'
  K3 counts follow the grid (recounted from a log of the old order's starts and ends). Scenario sculptkeys
  (sculpt_black.png, sculpt_selblk.png).
- A safety detent at OFF (4 Dec 2026, FLEXOR: "un petit cran de sécurité qui dure quelques millisecondes pour que je
  puisse retourner à off rapidement"; "tous les paramètres comme ça ... quand je reparte, ça me le mette à fond"; it
  replaced the same day's back-from-OFF recall, his choice on https://claude.ai/artifact/QqsnQVPqKBTPwEUtjMnJeG, which
  jumped to the value before OFF, often the top): common.c `off_turn` (a setting whose text is OFF or CLEAN): turned
  onto OFF, it stays OFF `OFF_GUARD_MS` 300 whatever comes (off_gk / off_gt: the setting and when), then a detent at a
  time. Hooked in track.c selk_turn (every knob function, SEL / REC + K, the held keys', HOME's GATE, HOME K4; not DRUM
  FLT / BRK FLT, whose OFF is their middle swept live, nor `sk_quiet`), kick.c ps_turn (HARMONICS, MB DRIVE; HARMONICS
  -100..100 stops at OFF turned across it), kpx_turn (X FREQ, SUB DIRT), global.c chaos_turn (CHAOS, ROLLS). `off_hold`
  (the VST's lb_scan / lb_options / lb_set) skips it. Scenarios offback, kickpost (HARMONICS), prexsub (X FREQ).
- KDR KSN KHH KCP (27 Nov 2026, 0.9.96, FLEXOR: "une touche noire pour kill all drum, kill snare, kill clap, kill hh
  pour pouvoir les activer ou désactiver"): `BKF_KDR`..`BKF_KCP`, last in BKF_* (after PEQ; BKF_N 34: PAD_BIT is a
  mask of keys, not of functions, so BKF_N may pass 32; a function a byte, 1 + BKF_*, up to 254): switches, app.c
  `drum_mute` (kept with SAVE since 2 Dec 2026, set2.sw below; a bit a drum, 1u << PV_SNARE / PV_HAT / PV_CLAP, common.c
  `KDR_BIT`, `KDR_ALL`), the render's hits filtered before perc_render (the sequencer's, MIDI's, KCK..CLP's); KDR any
  on: all off, else all on; lit while off. CUSTOM / SEL BLACK / REC; probe dmute; scenario drumkill; the scenarios
  turning K3 left of R8 four more. Held, K1 LATCH (1 Dec 2026, FLEXOR: "un latch contextuel"): OFF the drum off only while
  held (set2.ch[4] bits 2-5 LATCH OFF, KDR KSN KHH KCP; common.c `KDR_LAT_OFF`; main.c ui.pad_focus, kup clears it).
  A held key's empty knobs (1 Dec 2026, FLEXOR: "plutôt que mettre une case vide"): every pad, a knob pad_knob_name
  leaves 0 stays the page's (main.c draw_foot's pad branch and enc_one's pad_knob_turn only for a named knob; drumkill
  K3 DRUM FLT with KSN held). Their cards framed (1 Dec 2026, FLEXOR: "ok pour le cadre", of four mock-ups): main.c `fc_ctx` (1 a
  key held, black or white but BEGINNER's blank, 2 SEL, 3 REC) set in draw_foot's loop, foot_card a 1 px frame in the
  skin's C_WHITE / C_AMB / C_HI; the page's cards none. The cards' look (2 Dec 2026, FLEXOR, on his Knob Cards Lab https://claude.ai/artifact/898f4vJ3wqqEf6VtXhsD4n, store
  `cartes/choix`: "un mix de bandeau et contour"): main.c foot_card every card outlined (C_LINE), its name centred in a
  band on top, the value centred under it, the fader at its foot; a context's card a 2 px frame and its band in the
  context's colour, the name black; common.c `big_card` the same for kick_cards / perc_cards (the band holds STYLE's
  value too). Not framed when the context's knob is the page's own in that place (2 Dec 2026, FLEXOR: "si ça
  fait doublon superposé ... pour l'utilisateur il n'a pas bougé. Fais ça pour tous les cas de figure similaire"):
  main.c `page_sk` (HOME's four as SK_*: GATE, BRK FLT, DRUM FLT, home_k4()) against SEL + K's / REC + K's function or a
  held key's (`pad_sk`: the rolls' BRK FLT, DRUM FLT only, a roll's DECAY is not the SUB's); probe fctx (the cards framed),
  scenario rollview. HOME's K2 named BRK FLT (FILTER until then).
- REC MODE, REC as a second SEL (27 Nov 2026, 0.9.93, FLEXOR: "une toute nouvelle section de touches noires grâce à la
  touche REC qui fonctionnera comme SEL ... si je reste appuyé sur rec, et il se bloquera lui aussi si je double clique
  ... rec + K1 jusqu'à K4 avec une page d'assignation ... les onglets relatifs à rec dans Arp s'afficheront seulement si
  le mode rec est sur black keys"; his choices: REC MODE on SEL BLK's K4, REC alone nothing, AMEN06 169 out for the
  room): app.c `rec_bk`, `rl_ok`, `rl_at`, `recb_fn` (1 + BKF_*), `reck_fn` (1 + SK_*), kx2.rsv[32] RL_TAG 0xB0 | bit 0
  BLACK KEYS (the KITS' old tempo bytes: untagged CLASSIC, cleared when tagged), rsv[33..43] the keys', rsv[44..47] the
  knobs'; `bk_rec_dn` (bk_fn after SEL's); main.c `rm_hold` / `rm_lock` / `rec_mod()` (the REC button stripped from
  btn, two clicks within 400 ms lock, a press frees, a key or knob with it no click), REC + K1-K4 before SEL's (none:
  the page's knob), ui.sel_foot 2 the REC foot, the REC LED lit held / blinking locked; ARP's tabs `OP_ORD` / `op_at`
  / `op_n` (7 REC BLK "REC", 8 REC ASN "REC K", after SEL BLK, BLACK KEYS only, pad 1 to fit nine), ovl.c's SEL BLK
  code for 7, track.c's ASSIGN for 8 (`as_rec`, `as_kf`, `AS_NONE`, -1 the NONE place). RESET's SEL KEYS clears the
  layer (mode kept), RESET ALL all. REC is no longer a black key (FLEXOR, the same day: "enlever la touche REC qui
  fonctionne comme une touche noire ... rec sera utilisé comme SEL"): app.c `rec_key_on` always 0, `nbk` 11, selb_fn
  no key 11 (kx2.rsv[50..51], kx2.selrec, FLX_REC, FLX_SEL[11] kept, unread; the REC_KEY code paths unreached), main.c's
  rk_key never; SEL + REC as ever (the clear, an effect back), REC not the modifier then; scenarios reckey and recsel
  gone, flexlay without its REC. REC + K1-K4 the same for every kick (FLEXOR: "généraux et ne dépendent pas d'un
  kick"; kx2.rsv, not kx_put's per-kick selk_asg as SEL + K1-K4's): reclayer checks it across a kick change. One
  locked at a time (0.9.94, FLEXOR: "les deux ne pourront pas clignoter comme si elles étaient activées en même temps"):
  SEL x2 frees REC's lock, REC x2 frees SEL's; then (FLEXOR: "les deux ne peuvent pas se croiser") a
  single press of one frees the other, locked or held (REC held: no longer the modifier, its release no click); REC is the modifier unless SEL is physically held (`sel_now`), so REC x2
  works with SEL locked. REC + ALGORITHM (1 Dec 2026, FLEXOR: "ok pour rec plus algorithme"; REC + SELECT and PRESETS left free for
  him to fill): BRK SEQ's pattern from any page (main.c enc_one, poly_preset_turn; SELECT / ALGORITHM / PRESETS with
  REC a combo, rm_combo, no click); scenario reclayer. REC + PRESETS (3 Dec 2026, FLEXOR: "sur mon pattern 1 le pattern
  de break jungle ... avec une combinaison"; "uniquement sur le BRK SEQ"): on BRK SEQ (PL_PAGE) only, the FX row's LOAD
  (global.c pl_load_turn), a preset or scheme into the BP pattern picked, OWN at the left end; on a preset played: LOAD ON
  BP1-BP16; elsewhere PRESETS as without REC. REC + SELECT BREAK TIME (4 Dec 2026). SEL + REC clears on SEQ only (the lane shown; 0.9.94, FLEXOR: "sur le séquenceur, pas sur
  le reste": elsewhere nothing, the pattern never wiped; the FX pages' effect reset kept). Probes recmode reclock recb
  reck1 bkfn0; scenario reclayer. Image 550,488 B
  (AMEN06 169 out, seven breaks: ~31 KB left; Break Lab 4's eight then: 573,380 B, ~8 KB left).
- FLEXOR LAYOUT's three layers (27 Nov 2026, 0.9.94, FLEXOR, on https://claude.ai/artifact/DXWx8YDeebqUcxRAc3PwRG, store
  `preset/flexor`: "le premier ... le live de base ... le deuxième ... chop le break à la CHOPPAH ... le dernier ... quand
  je sculpte des kicks"): alone as 0.9.78; app.c `FLX_SEL` key 4 ARP, 5 REV, 6 FLT, 7 FLT, 8 RND, 9 GAT, 10 VNL; `FLX_RL`
  (recb_fn while FLEXOR LAYOUT is in use) key 4 SPL, 5 CHS, 6 PEQ, 7 XSB, 8 DRV, 9 DST, 10 KBR; REC + K1-K4 the
  player's own (FLEXOR: "tout à assigner soi-même"). ovl.c flexor_lay_fix: the preset picked (force), or an FM-1 on it
  whose REC MODE was never set (untagged), REC MODE BLACK KEYS; bk_custom_of copies FLX_RL into the REC layer; REC BLK
  edited on FLEXOR LAYOUT makes a CUSTOM first. The host simulator tags REC MODE CLASSIC at app_ui_init (its scenarios
  record with REC); flexlay picks the preset again for the REC layer. Image 573,492 B.
- Black keys over the pictures (26 Nov 2026, 0.9.86, FLEXOR: "utiliser des touches noires par dessus la waveform, les eq,
  ou le xsub fait un flickering bizarre"): a held key's picture (ui.shown != -1) holds the strip; main.c drops RG_BLOCKS
  again right before drawing (kv_poll and the kick's live scope set it after the frame's first clear: the page drew over
  the key's picture a frame in two). Probe blkdraws (`blk_draws`), scenario bkflicker (8 draws in 1.5 s before, 0 now).
- White keys per break; SEL WHITE and KITS gone (20 Nov 2026, 0.9.71, FLEXOR: "assigner des réglages de length de white key pour chaque break afin de mieux chopper ... tu peux supprimer la fonction d'assignation des white keys"; KITS too, his choice): set.keys is the break playing's, every break's in kx2.wk (24 x 16, packed 2 bytes: LENGTH, DECAY, MODE, PITCH, bit 15 set; appended to OBJ_KX2 after `selrec`), app.c `wk_follow` (break_ask), `wk_store` (store_all), `wk_fill` (an older save, RESET WHITE KEYS, RESET ALL); slice effects (set.slx) still shared. ARP's tabs ARP, BLACK, SEL BLACK (`ui.opage` 0..2); SETUP's PRESETS the skin again; RESET's KITS gone; kx2.kit and kx2.rsv[0..47] unused now (kept for the layout), set.rsv6[2] bit 3 free; the notes on SEL WHITE, KITS and the TRACK shortcut below are history. Scenario wkbreak.
- BLACK KEYS (11 Nov 2026, 0.244, FLEXOR): each black key a function (app.c `BKF_*`: PAD_* 0-10, FREEZE and DUB
  back from CHOPPAH, then BKF_ARP, KIL (0.9.50, FLEXOR: the kicks back, the drums' filter `kick_dj` OFF at once, `kil_back_flt`; 0.9.64, FLEXOR: SYSTEM › EFFECTS K4 KICK SWITCH, app.c `ksw_mode` in set.rsv 0x50 | it: SMART (the start) keeps it when turned while the kicks were quiet, pads.c `kdj_quiet`; FLT OFF always; FLT KEEP never), DST, SUB (0.9.43, FLEXOR: a switch, the kick's SUB FX off / on whichever effect, selk_hi bit 6, `subfx_off`, its name SUB FX; never SUB DRIVE itself any more), DRV: 0.9.43, FLEXOR, the kick's DRIVE switch, selk_hi bit 5, `drive_off`, as DST; X2: 0.9.48, FLEXOR, the kicks doubled, a kick on every odd step of a bar with kicks, `kick_x2` bit 0, its LATCH on K1, on at first, half_mt_off bit 3 = LATCH OFF; X4 and TRI: 0.9.55, FLEXOR, a kick on every step (bit 1, LATCH OFF bit 4) and the kicks in 8th-note triplets from the next beat (bit 2, the render's KICK ROLL with krp 4 at 4/3 of a 16th, the pattern's kicks out; LATCH OFF bit 5; 0.9.57-0.9.66 KIL turned TRI off and refused it; 0.9.67, FLEXOR: TRI exactly as X2 and X4, KIL only quiets its roll in the render while held), main.c's loop over the three; 14 Dec 2026, FLEXOR ("il peut y en avoir qu'un seul latché à la fois"): one of the three latched on at a time (app.c `x2_solo`: latching one on, by a press or K1, turns off the other latched ones, their LATCH kept; one held without LATCH leaves them; scenario x2solo); 0.9.80, FLEXOR ("le kill n'a pas de
  latch"): KIL, X2, X4, TRI's K1 LATCH in pads.c's PAD_KNOB / pad_knob_value / pad_knob_turn like the others' (main.c's
  kil_focus / x2_focus branches kept, the same bits); REC KEY: 0.9.58, FLEXOR, the REC button a twelfth black key (`REC_KEY`, bit 27 among the keys, injected in input(); `bk_fn(11)` = `rec_fn`, kx2.rsv[50] 0x80 | fn (untagged KILL BREAK), rsv[51] 0xA0 | assigned (`rec_key_on`); any function but ARP; ARP › BLACK its last key, right, `nbk()` 12 always); 0.9.70, FLEXOR: no SYSTEM › MIDI K4 REC KEY any more: NONE on BLACK (the start) REC records, a function there REC is that key whatever the layout (no CUSTOM copy); a SEL function alone (`kx2.selrec`), SEL + REC plays it, routed as REC goes down (main.c `rk_key`), REC alone records; KBR: 0.9.58, FLEXOR, KILL BREAK, the break out while held (LATCH: a press each), K1 MODE FADE (K2 TIME) / CUT / END FADE (0.9.60, FLEXOR: to the break's loop end, st.step % 32 round, then the fade, `kend`) / BAR END (its last 8th into the reverb, K3 REVERB, and (0.9.60, FLEXOR) into an echo, K2 ECHO OFF / 1/8 / 3/16 / 1/4 / 3/8 in set.rsv6 (0xE5 tag, `kb_echo`), the dub delay set by `brk_fx_kill_echo` while it rings; no REVERB in the chain: brk_fx.c's plate alone, `brk_fx_tail`, q.tail, 8 s), the render's gain `kbrk_g`, kx2.rsv[48..49] (`KB_TAG`, `kb_*`); SDR: 0.9.57, FLEXOR, SUB DRIVE on / off again as before 0.9.43, the SUB layer's effect DRIVE (its mix up from nothing, the SUB FX switch on) then OFF, `BKF_SDR`, last in BKF_*; DRV, SDR, KBR in no preset layout, CUSTOM only (X2, X4, TRI on FLEXOR LAYOUT since 0.9.58)); `bk_fn(j)`, `bkf_mask(f)` (= `PAD_BIT`) follow the layout in use:
  presets CHOPPAH (a new FM-1's and RESET ALL's; BEGINNER keeps the layout in use since 0.9.23, FLEXOR: `bk_preset` no longer forces it; DST's
  switch (`terror_off`: selk_hi bit 4 and a DST key in the layout, `bk_has`; 0.9.71, FLEXOR: a SEL BLACK function or the REC key's counts too, DRV and SUB alike, scenario seldst) and SUB's are each kick's own, FLEXOR 0.9.24), FLEXOR LAYOUT (FLEXOR's, 0.9.26:
  R8 R16 R32 DUB ARP TRI X4 X2 ARP CHS KIL since 0.9.78 (with its SEL layer and REC VNL: see SPL above; R8 R16 R32 ARP ARP TRI X4 X2 SUB DST KIL in 0.9.61-0.9.77, FLEXOR: KIL and SUB swapped; 0.9.58-0.9.60 KIL DST SUB) (FLEXOR: key 5's ARP effect RISE, ovl.c `flexor_lay_fix`, once (kx2.rsv[52] FLAY_TAG) and whenever the preset is picked; REC KILL BREAK; scenarios written on the one before start with the host's `layout_0953`; VNL GAT FLT ARP ARP from key 4 in 0.9.53-0.9.57, FLEXOR's page https://claude.ai/artifact/7m1HPizdCWv5PoPb7JjbgR, store `layout/choix`; RND HLF FLT ARP VNL from key 4 in 0.9.26-0.9.52); keep it exactly; on BLACK KEYS ALGORITHM moves along the keys as K2), CUSTOM (0.9.45, FLEXOR: several ARP keys, each its own effect and LATCH, together: pads.c `arpk_*` in settings' `rsv2`, tagged 0xA7; BLACK KEYS K4 ARP FX; the knobs and the OVERLAY page the one pressed last, `arpk_focus`); stored in `set.bkeys.bk` (the STAB's old 24 bytes: BK_TAG, preset, eleven functions; bk[15]
  BK_PLAT 0xA0 | the K4 LATCH bits of REVERSE, FREEZE, GATE, RANDOM, bk[16] BK_FTHRU 0xC0 | FILTER's K4 THRU BREAK / DRUMS /
  BOTH, 0.9.26, FLEXOR: no LATCH on FILTER; bk[18] BK_BROLL 0xE0 (0.9.50), bk[19..23] the ARP effects' THRU (0.9.51), none free now: older saves hold the STAB's leftovers there). ARP's
  tabs in EXPERT (`ui.opage`, ovl.c; SELECT both ways, 0.9.52): ARP EFFECTS (ALGORITHM the 16 effects in order, `ovl_step`, 0.9.52, FLEXOR; SEL + ALGORITHM the break there), BLACK KEYS (bk_turn, draw_bk), SEL BLK (0.9.49, FLEXOR, SEL KEYS at first: each black key a second function pressed with SEL held or locked, `kx2.selk` (1 + BKF_*, 0 its own) appended to OBJ_KX2; 0.9.70, FLEXOR: the REC key's too, `kx2.selrec` appended after `kit`, any function but ARP, bk_sel_dn bit 11), SEL WHITE (0.9.50, FLEXOR: each white key a shortcut with SEL, any kind on any key: NONE, KICK, PATTERN, BREAK, EFFECT, DROP, KIT, TRACK (0.9.63, FLEXOR: the whole track, stopped at once, playing at the break's loop end: main.c `trk_want`, track.c `trk_seam`, no restart; on the KICK and drum pages, stopped, keys 1-4 hear the drums first, SEL or not: `drum_hear_key`) and its value, `kx2.rsv` two bytes a key, ovl.c `sw_*`, main.c `sw_do` / `sw_held`; the tabs' names short, FLEXOR: ARP, BLK, SEL BLK, SEL WHITE (BLACK and SEL BLACK in full since 0.9.53, FLEXOR: there is room), KITS (0.9.54, FLEXOR: sixteen kits, a kick, a break, a tempo, a pattern each, 0 KEEP, `kx2.kit[16]` (kick, break, pattern) appended to OBJ_KX2 and their tempo in `kx2.rsv[32..47]` (`kit_bpm`: BPM - 49; for the pool, whose margin is then 3,076 B of the 3,072 the build wants; a shorter save: all KEEP), ovl.c `kit_*` / `draw_kits`, main.c `kit_apply`; SEL WHITE's kind SW_KIT loads one; RESET's KITS) (a fifth, SETTINGS, every white key at once, 0.9.50-0.9.51: gone, FLEXOR: the white keys set held, as ever, RESET's WHITE KEYS for all), no OVERLAY label; a white key held: K1 LENGTH, K2 PITCH, K3 MODE, K4 DECAY (0.9.50, FLEXOR: START gone, brk_keyset_t.start bits 4-7, each repeat fading, `brk_key_decay_ms`); 0.9.56, FLEXOR: SEL + a key with nothing assigned (white or black) plays as without SEL, SEL let go after it no tap; SEL + a roll no longer the kick alone; `bk_sel_dn` holds a key's SEL function until let go, app.c `bk_fn`; `bk_fn_shown` for the lights and the strip; 0.9.57, FLEXOR: SEL held or locked and a black key with knobs held, its knobs win over SEL + K1-K4, foot and knobs, main.c `bk_knobs_held`); MORE gone for now (0.259, FLEXOR; its idea: new black-key
  settings, e.g. the ARP effects one a key). SYSTEM › MIDI shows USB and TRS only (no BT box, 0.259). The simulator starts on FLEXOR LAYOUT (its scenarios).
