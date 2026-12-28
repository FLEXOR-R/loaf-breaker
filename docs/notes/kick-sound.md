# The kick's sound: the engine stage by stage, MOTEUR 2, the built-in kicks, FLEXOR's own kicks and taste

(Notes for Claude sessions, by subject: CLAUDE.md has the rules and the index. Newest facts win over older ones in the same file.)

- **FAULTS OF THE KICK REPAIRED** (28 Dec 2026, branch kl2/bugs, from the hunt of 27 Dec; measured in the simulator and in the engine's tests, heard on no FM-1). 1,500 random kicks without STACK (rolls,
  GLIDE, the vinyl, every TAIL mode) are the same samples as before, in both builds.
  - *STACK, a tail still sounding at the next kick* (both editions): it was cut in one sample at every hit, its fade (`declick`) being in the kick's own voice, which waits for the hand-over at 0. What was heard
    as the kick is struck (the last sample of the two together, SOLO too) now fades out over both: kick.c `st_hit`, `st_dc`. Only a STACK kick whose tail reaches the next one changes, in its first 10 ms.
  - *STACK, TAIL's END before CROSS* (both): the attack was cut dead with the kick; it goes on to the end of its FADE (kick_render's silence waits for `kv2.last`). Such a kick lasts as long as its attack does.
  - *REV BASS, no kick on the next beat* (both): what the DISTO or the SUB SPLIT made of the swell's last samples was cut (0.7 to 1.0 on eight of the twelve built-ins); down in one block, as MOTEUR 2's offsets.
  - *REV BASS on a TAIL in CLEAN* (both): the swell is in the kick's voice, so CLEAN's fall (the SUB's) is on it. With a SUB over by two thirds of the beat nothing of it is left: the header says NOT HEARD: TAIL IS
    CLEAN (kickpage.c kp_wait; scenario revtail). With a longer one it is under the SUB, a change of tone rather than a swell. **To ask FLEXOR**: to let the swell through CLEAN (its level where it is over the
    SUB's, tried: 0.47 to 0.78, as in CLASSIC) changes any saved kick in CLEAN that has REV BASS up; a mark set by the hand that turns it (as KICK_FIX_CSUB) would spare them. CHOP and END cut the swell too, and say nothing.
  - *CRACK under a VINYL BREAK* (BLACK, LB_KM3): the snare that goes into the kick's drive was whatever the stack held; it is the snare again, as the public engine's.
  - *SYSTEM's figures* (BLACK): VOICE could weigh 47 too much, `ft` never set for a SUB that isn't SAW, DEEP or REESE.
  - Tests: test_hits.c (test_revbass_end, test_stack_end, test_stack_hit), test_second.c (CRACK and the vinyl, SYSTEM's figures, a value put in the stack first).
- **THE EQs AND THE THIRD ROUND TOGETHER: VERSION 33** (28 Dec 2026, the CUSTOM BLACK's alone; the next two entries). FLEXOR: "Ok c'est bon pour moi mets dans la custom on va tester, j'ai validé les kicks aussi": the five of the EQs and the six of the third round
  kept, of SLAM: "C'est très bien ça fait frenchcore (pas loin style préféré mais stylé)": frenchcore is near their taste, not at its middle. The two together: 575,412 B (6,152 free), SRAM 9,640 free. The heaviest tried, a roll at 230 BPM with every band of both EQs in use, 3+3+2 or
  SWELL, RIPS or TORN, three kicks: 535k to 585k a block of 747k, 270 to 344 host instructions a sample over the same kicks without; four held effects over it (some 157k on an earlier kick) come near the guard: effects may go a little sooner there.
- **THE KICK'S EQs, FURTHER: FOUR THINGS** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (27 Dec 2026, branch kl2/eq, `LB_KEQ`, the CUSTOM BLACK's alone, 0 on dev; FLEXOR: "Lance une session ultracode pour améliorer les EQ de l'onglet eq du kick pour me permettre d'aller plus loin en
  terme de sonorités"). **Kept whole by FLEXOR on the listening page (28 Dec 2026), then seen on screens: "Ok c'est bon pour moi mets dans la custom on va tester": in VERSION 33, not heard on an FM-1 yet.** The PRE EQ's GAIN to +-30 dB, SHELF, CLIP, PHASE; K1 DB, K2 FREQ, K3 Q, K4 BAND where they were, one page more (MID TYPE). app/lb_custom.h has a line for each (`LB_KEQ_GAIN` `_SHELF` `_CLIP` `_PHASE`): 0 there takes that one out alone, the page with the last two.
  Together: 1,020 B of flash and 80 B of SRAM in the BLACK; the worst block at 230 BPM in a roll with every band of the two EQs in use, SHELVES, CLIPs and PHASEs among them, 531k of 747k on the heaviest kick measured (+162 host instructions a sample over the kick as saved); the interrupt's stack 4,888 B (4,840 before).
  - *GAIN to +-30 dB*, the PRE EQ's (18 before): `KICK_PX_DB`. What it is (28 Dec 2026, two attackers): room for when the three PRE bands are already in use. Three of today's bells on the same place give +27 on three kicks of six and come close on a fourth; on the two others `near` stays at 12 to 13 with 600 tries.
    At +36 it was tried and taken back: the travel past 30 does little, or takes the lows away, and a middle frequency holds a tone in the tail. **The MID EQ's stays at +-24** (it went to 36 for a day): two bells of today, one of them on a band nobody uses, give the same kick on six of six, bare, dressed, at 230 BPM and in a roll (0 to 10).
    The MID EQ's bound of 4 before DISTO stays: lifted it gives raw peak and little else.
  - *A SHELF under the widest bell* (dsp/kick.h `KICK_EQ_SH`, `KICK_EQ_QLO`): the Q's steps go on, -9 .. -21, the band is then a LOW SHELF, all under its FREQ up or down by its GAIN, its own Q 0.5 x 2^(n / 4) to 4, a hump at its edge (the resonance, by itself another sound: Q 4 against 0.5, 25 to 56 / 25 to 75).
    Down, the drive or DISTO bites on the mids alone, a low cut in all but name; up, the SUB alone rules it. **New on the PRE EQ** (100 Hz -24: three bells of today leave it at 20 to 23 on two or three kicks of six; 60 Hz +18 at Q 4: 25 and 37 on two); **on the MID EQ a shortcut**, one band and two knobs for what two bells reach at 1 to 14 (100 Hz -18; DB up goes further).
    Against the kick, six kicks at 160: PRE 100 Hz -24 dB, 25 to 75 / 28 to 94; MID 100 Hz -18 dB, 33 to 66 / 35 to 82; as far at 230 BPM and in a roll (the MID EQ's with the drive and the DISTO off too, 22 to 61 / 23 to 78). `band_make` (bell_make's and me_make's own sums, and m2, what the
    shelf lays on its lows: +m2 * v2 in the two loops, a bell's 0; +3 host instructions a sample a band in use). `kick_eq_db`: the pictures', one for the three EQs.
  - *Measured, not made* (nothing under 10, the cut at 14): HIGH CUT and high shelves: on four kicks of six 1 to 15, before the drive or before DISTO (the dirt makes the highs again), the two others already helped by a bell. NOTCH: a deep bell. A LOW CUT proper: a deep shelf is it. Narrower than Q 8, or FREQ past 12 kHz: nothing. The KICK EQ past +-12: after the
    distortions, a boost only pushes the master's limiter (+3 to +10 dB of raw peak), and its GAINs are saved over 24 dB.
  - *Watch*: a cut of the lows takes the kick's own lows (to 10 dB under 110 Hz at MID -18 dB) and its loudness (-3.8 LU, -5.8 with DRV and DST off or little SUB) and brings the highs up (7 to 11 dB over 3 kHz): begin at -6 to -12. One or two CLIPs: four at +24 are shrill and hiss.
    On a PHASE band at 0 DB the SHELF's Qs are the bell's again under another name (an all-pass has no shelf).
  - *Where the kick ends* (28 Dec 2026, an attacker's find): the voice stops when its layers are done, whatever the bands still ring: a narrow or a lifted low one was cut at up to 0.8 of full scale, a click. `kq_far` (band_make, me_make: a GAIN past 18 on the PRE EQ, a SHELF, a CLIP, a PHASE sounded) lets kick_render's last block
    bring it down, as it does for MOTEUR 2's repairs. A kick with none of these ends as it did, sample for sample. test_eqband.c: 24 ends.
  - *Measures that weren't*: before this branch `kset px.midf`, `px.hif`, `px.lof` stopped at -24 .. 30, the FM-1's knob goes from 20 Hz to 12 kHz: a `kb.py near` on an older simulator can't lay the bells on one place. Use one built since.
  - *Saves*: the same int8 bytes. VERSION 28 and before play a GAIN past their end at that end, a SHELF as their widest bell (its card reads 0.07), and keep both through a SAVE (turned there, it comes back inside their range). Inside the ranges of before the engine is sample for sample the one without it: tests/engine/test_eqband.c (built both ways, 200 kicks, half of them turned as they sound),
    fuzz_engine's ranges. At 0 dB a band is nothing, whatever its Q. The pages: kick-menu.md, first entry. The switches PEQ, MEQ, SEL + REC, COPY, RESET go with it as they are; MAKE's DICE never throws a SHELF nor a GAIN past the old ends (its lists have none), OWN brings back the kick's.
  - *CLIP and PHASE, what a band of the MID EQ is* (kick.h `KICK_ME_*`, `kick_me_ty`): two bits a band in `kick_me_t.ty` (the byte that was `rsv`, so 0 in every save). 0: the band as it is, a bell or a SHELF ("EQ" on its card), bit for bit. Any number nobody has plays as that.
    1 CLIP: what leaves the band is cut flat at 1 before the next band and DISTO. Four of them are four EQ + clip stages in a row, each biting at its own place; the band's DB is its drive. A mark in kc_t (`me_c`, what the band is held within), no branch in the loop.
    2 PHASE: the band's middle turned over (`me_make`: k + m1 becomes -(k + m1); a SHELF's as well): the same size at each frequency, an all-pass at 0 DB, so the band alone changes no colour; what comes after it (DISTO, SCREAM, the clips) meets another wave of the same colour. It is heard at 0 DB: the one kind a band at 0 keeps on.
    Low (50 to 150 Hz) it does most; from 300 Hz up little. With DRV and DST off it is still another sound at 50 Hz (22 to 35 / 25 to 49).
    *The bench* (kb.py, six of FLEXOR's kicks, 160 and 230 BPM, a roll, dressed and bare; under 10 nothing, 14 heard, 20 another sound): CLIP on two bands 13 to 47, 0.3 to 1.6 LU softer; PHASE at 100 Hz 22 to 39, at 50 Hz 21 to 55, up to 2.1 LU softer: never merely louder. 350 to 450 tries of today's knobs a kick, the same bells to start from, leave PHASE at 16 to 21
    and CLIP at 12 to 25, but for one kick where CLIP is within 10 of today's reach (a kick already clipped hard). Much of a CLIP's distance from the kick is its bells': judge it against the same bells as EQ (10 to 33). Turned while it plays: no click over the kick's own edges, but for one PHASE put on at 100 Hz on one bare kick (+11 dB, as today's knobs reached once).
    The page, its cards, SEL + REC, the Studio's and the light take most of their flash; 8 instructions a sample a band in use on the host.
  - *CLIP and PHASE's kin, refused, tried in the engine*: a FOLD in the band (the farthest of all, but shrill, or the kick hollowed), a SINE and an ASYMMETRIC clip (an offset up to 28 %), a soft clip inside the bell (no better than CLIP), CLEAN (a band taken out before the dirt and laid back clean after: XSUB, DRIVE and the bells reach it, nothing on a kick
    without DISTO, the dearest), CLIP's own offset taken off (nothing changed). tests/engine/test_eqkinds.c; run.sh compares its `rest` built at LB_KEQ 0 and 1: 60 random kicks, the same samples.
  - *The four side by side* (six kicks, dressed, 160 and 230 BPM and a roll; all / char): all is 17 and over from the kick as it is, 21 and over from one another: PRE 300 Hz +27, SHELF at 100 Hz -18, two CLIPs, PHASE at 50 Hz. At rest FLEXOR's twenty kicks, 160 and in a roll at 230, are sample for
    sample VERSION 30's.
  - *Made and measured on kl2/eq-time, left out here* (FLEXOR: a simple layout is better than many complicated ones): PRE TIME, a band of the PRE EQ on the HIT or in the TAIL (nothing new in a roll, slight unless two bands go opposite ways, slight on one kick of six at 160,
    a page and a second curve, about 1 KB), and NOTE, the bells' FREQs with each step's note (it only does by itself what FREQ does by hand, and nothing while every step plays one note). The branch builds: they can come back.
  - *Tests*: test_eqband.c (GAIN, SHELF), test_eqkinds.c (CLIP, PHASE, with the SHELVES and the GAINs of now), run.sh builds both at LB_KEQ 0 and 1 and compares their `rest`; fuzz_engine; scenarios eqshelf, eqkinds (the CUSTOMs' list).
- **THE KICK'S THIRD ROUND: MOVE (SLAM, STROKES, SWELL, 3+3+2), LAST's TORN and RIPS** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (28 Dec 2026; `LB_KM4`, 0 on dev, put at 1 by tools/custom_commit.py, the CUSTOM BLACK's alone; branch kl2/k3). SWELL and TORN done again, as FLEXOR asked; made as seventeen lab versions by five makers, judged by three, six kept.
  **Heard by no ear yet, measured in the simulator.** At OFF, ROUND, or `LB_KM4` 0, today's kick bit for bit (2,000 random kicks, each changed for another while it plays, against VERSION 31).
  - *MOVE*, TAIL > END K4, a list (`mov` = `KICK_MV` 100 + kick.h KMV_*): the first SWELL was a gain, 8 to 11 dB down, then slowly back to what had left: nothing came. Now the dirt leaves at once (15 % of the beat after the hit), the SUB goes on alone as it was, and what comes back is driven into a clip at its own
    followed height: more dirt, no higher peak. SLAM 1/2, SLAM 3/4 (101, 102): the kick's own dirt back at once, 18 dB further into the clip. STROKES 3, 4 (103, 104): three or four strokes of it a beat (the hit is the first), each further than the last, to 27 dB. SWELL (105; CLIMB until the attackers: EFFECTS 2 has a CLIMB): the dirt gone, the SUB alone
    goes into the clip further and further up to the next kick, 36 dB, as the square of the beat, the kick's own dirt never back: over 190 Hz the median of the twenty
    kicks goes from 20 dB under the whole at a quarter of the beat to 14 at its end (the kick as it is: 14 to 18). 3+3+2 (106): two blows between two hits; the note falls again (0.6 of the DROP, 25 ms), so DRIVE, DISTO, SCREAM make the blow's dirt as they made the hit's. One function, `mv_over`, on the finished voice (before HIT, the KICK EQ, LAST), all of it from v->t against the beat.
  - *LAST's TYPE*, DIST > LAST K2 (`lch`): TORN (2): the wave sticks where it is until the kick has gone far enough from it, then jumps past it. RIPS (3): short tears, closer and closer up to the next kick. Both laid on the kick (added, their top closed over 1.4 kHz), not in its place as ROUND and PULSE; LAST's amount
    is how deep; EVOLVE works with them; nothing in the first 20 ms after a hit. A chance of their own, started again at each hit (TORN's at 20 ms, when it is
    first heard: before, what the last kick left moved it, and it tore otherwise at each hit). TORN's wave feeds itself: its height goes down in 9 ms, not 38, or it rang on by itself after AIR, CHOP or a short kick.
  - *How far from the kick as it is* (kb.py's distance, the median of eight kicks bare and dressed at 160, 190, 230; least and most): SLAM 1/2 32 (22 to 43), SLAM 3/4 36 (25 to 46), STROKES 3 32 (25 to 39), STROKES 4 28 (21 to 34), SWELL 32 (20 to 41), 3+3+2 31 (23 to 49), TORN at 60 % 20 (13 to 31), RIPS at 60 % 23 (10 to 35). *From each other* (FLEXOR's twenty,
    dressed, 160 and 200, medians): TORN and RIPS 18, SWELL and SLAM 1/2 21, the two SLAMs 23, SWELL and SLAM 3/4 24, the rest 25 and over; under 10 only the two SLAMs and once SWELL and SLAM 3/4. Loudness over the beat (eight kicks): within 1.3 LU, 3+3+2 up to +1.6; on one clean bare kick at 230 (the twenty) 3+3+2 +3.8, STROKES 4 +3.1: LEVEL takes it back. The SUB keeps its level (1 dB at the most in the middle), but under 3+3+2's blows 8 (18 at the worst): the note falls there.
  - *What the bench still says*: peaks up to 2.4 dB higher before the limiter, SWELL 3.2; on a kick that has LAST already, from ROUND to a tear up to 5 (ROUND's clip goes: they tear, they don't hold); SHRILL: RIPS in 15 cases of 48, SLAM 1/2 and 3+3+2 in 7; a wave held off its middle a little under SLAM (up to 8 % for 5 allowed). 3+3+2 leaves up to 8 % of offset on one kick at 230. In a roll of 1/16 SLAM and STROKES are nearly one sound (the dirt cut short), RIPS
    nothing; at 1/32 MOVE and RIPS nothing. EVOLVE whole to the left leaves RIPS unheard, TORN nearly. LAST at 10: neither heard yet. AUTO GAIN under 150 BPM hears 400 ms: SLAM 3/4 and SWELL read some 1 to 2 dB low there.
  - *Turned by a hand* the shares move a quarter of the way every 32 samples (5 ms): at 0.7 ms turning it on clicked, 11 to 13 dB over the kick's own highs on a clean one. Turned off SLAM at one place of one kick: 13 still, one sample held at the block's edge, as any setting changed there.
  - *Another firmware's save*: -100 .. 100 were the second round's SWELL and KNOCKS: kept, not heard, OFF on the card. A kick saved with the first TORN (lch 2), ROUND since VERSION 27, plays the new one. A save made here goes through a VERSION 27 and back whole (simulator to simulator by `flash_dump`; there OFF and ROUND).
  - *A kick that ends before its dirt is back* (two of the twenty, under 160): turning to SLAM says THE KICK ENDS TOO SOON (kick.c `k2_late`, off the picture, 80 B).
  - *GLIDE* asks the voice a sample at a time: MOVE's two slopes are kept (mv_t sd sg) and worked out once a piece: +35k a block there (60k before; 14k without GLIDE); the worst tried (3+3+2, RIPS, GLIDE, four keys) 715k, the guard at 747k.
  - *Room* (before the attackers; +180 B since, 582,664 B; with kl2/rm-data merged 579,436 of 584,336): the six 2,116 B in the BLACK: MOVE's four 1,308 (each, taken out alone: SLAM 124, STROKES 188, SWELL 88 as CLIMB, 3+3+2 260), the tears 772 (TORN 120, RIPS 176). VERSION 31 has 1,192 left: there MOVE without 3+3+2 (581,424 B) or the two tears (581,180 B) fit (`LB_K4_*` in app/lb_custom.h, one line each), the six want room made elsewhere: with kl2/rm-data merged 579,244 B of 584,336.
    SRAM 192 B, the interrupt's stack 4,860 B (4,840). CPU, host instructions a sample: MOVE 56 to 60, the tears 128 to 138, as much as PULSE.
  - *Not kept*: SNARL (SLAM's twin), BURST (between TORN and RIPS, the dearest), CLOSER (its last blow melts into the next hit, the SUB dips), WIDER (a flam; the growl leaves), REVERSED, SUB FIRST, HELD, OFF-BEAT, ROLLING (one engine, 2.6 KB, holes in the SUB, clicks when turned on), TWO KICKS (a way of playing more than a sound, 1.5 KB), BREAK IN (bright noise in the tail).
  - *tools/outline_pass.py*: the assembler makes one instruction of `[r0+0] = r4`, `r0 += 4`: the pass counted lines and fell ("list index out of range"); it now takes the two
    lines as one where the object has as many fewer (`two`); told otherwise, it leaves that code out and says so.
  - Tests: engine test_second (each sound heard, the hit as it was, every hit the same, no tick, unknown numbers nothing; a tear stops with its kick), the fuzz; scenarios kickmove (new) and lasttype.
- **THE SECOND ROUND JUDGED BY FLEXOR, VERSION 27** (27 Dec 2026, their private page https://claude.ai/artifact/VCC34c2i29pT7aqQSBDR9y, "Artefact rempli"; not a word written beside the answers). **Kept, in the BLACK (`LB_KM3`)**: PULSE, LAST's EVOLVE both ways, REESE and GRAVEL in the tempo.
  **To be done again**: SWELL and TORN. **No answer**: KNOCKS (touched, then taken back). MOVE (SWELL and KNOCKS, one knob) and TORN were off from then on (`LB_KMV`, `LB_KTN`), their code taken out on 28 Dec by the third round (it stays on kl2/fin2);
  *The interrupt's stack*: the round took its margin (5,800 B of 7,168, 7,250 wanted: the BLACK's build fell, which the lab's own build script did not say); STACK's attack's settings (kick_render's `c2`) are static under LB_KM3: 4,836 B, 944 B of SRAM. Look at `stack_calls` after each engine change.
  What the next entry says of MOVE and TORN is how they were built, not what is in a version.
- **THE KICK'S SECOND ROUND: LAST's TYPE and EVOLVE, REESE and GRAVEL in the tempo, MOVE** **In the public version too since VERSION 36** (28 Dec 2026, FLEXOR's page to tick; evolution.md). (27 Dec 2026; `LB_KM3`, the CUSTOM BLACK's alone; FLEXOR: "Go kick ultracode", yes to "Un clip qui évolue pendant le kick, par
  exemple dur sur l'attaque et rond sur la queue, ou l'inverse", "Plusieurs caractères pour LAST, qui n'en a qu'un aujourd'hui", "REESE et GRAVEL calés sur le tempo, comme MOTOR"). Four makers, two attackers, then one hand. **Heard by no ear yet, measured in
  the simulator**: "distance" is the bench's (0 the same, under 10 nothing, 14 heard, 20 another sound; today's LAST from 0 to 60 % is 24 to 36). The four bytes of `kick_src_t` (next entry), each 0: the same samples as before. The cards: kick-menu.md; a player's words: custom.md.
  - **LAST's TYPE** (`lch`, kick.h KLC_*; any other number is ROUND): 0 ROUND, LAST as it ever was. 1 PULSE shuts what is over 100 Hz while the SUB's wave goes down and opens it wide while it comes up: a breath a wave; distance 20 to 26 at LAST 30, 24 to 33 at 45. 2 TORN lets nothing through under
    a share of the wave's own followed height: 10 to 18 at 20, 20 to 39 at 45, then hardly more. Same place (after the KICK EQ, before the KICK FX), same depth. kick.c `last_chr`: then cut flat, then *the difference alone through a low-pass* (PULSE 3 kHz, TORN 1.5, twice) while half of the kick itself goes past
    whole: that keeps it from being shrill whatever the kick; keep it. The offset followed and taken off. TORN's depth begins at 45 of its own scale and fades in over LAST's first 45 %: from 0 it left a nasal bump at 20 to 40 (10 dB; 3 to 7 now, as the kicks' own). Its input is held at 4 times
    the KICK's volume, that volume at 0.01 at the least: the fader taken to 0 and back in a tail made a peak of 12 to 25.
  - **LAST's EVOLVE** (`evo`, an int8_t, -100..100): how much of LAST is heard moves along the beat (kick.c `la_out_of`). Right, TAIL: the hit as it is, then LAST comes in, from 12 % to 57 % of the beat. Left, HIT: LAST on the hit, then gone. OFF: all along. At 100 the two ends are the kick alone and LAST alone, to -60 dB. The
    share slides 0.015 a sample (1.5 ms from end to end): no tick at a hit, nor from the knob. With PULSE or TORN it is another sound (from the kick 18 to 30, from LAST all along 11 to 31); **with ROUND it is little from LAST all along** (12 on a kick already driven): today's knobs come to it (DRIVE ENV, SUB DECAY). HIT's tail is the kick's own, so it too is a new hit, not a new tail. This is FLEXOR's clip that evolves,
    on the last clip; see the one thrown away.
  - **REESE and GRAVEL in the tempo** (`tmp`, 6 .. 1; `col` is 0 meanwhile and not read). REESE 1/4 1/8 1/8T 1/16 1/16T 1/32: its second wave locked to the note, then turned against it 1 to 8 times a beat, and what is over 2.5 times the note swells with it (`tt_swell`, after WRECK): the turn alone is hardly heard after a square clip. The turn is
    *added up sample by sample* (`v->tta`): worked out from the time since the hit, a tempo that moves by 0.2 % (an outside clock) made ticks, 20 to 37 dB over the kick's own. GRAVEL 1/8 3+3+2 1/16 1/16T 1/32T 1/64: how long a piece is, loud and soft in a row of eight (`TT_G`), from the hit's time so the same on every kick; any two of its places are 17 apart at the least
    (four kicks, 160 and 230). A 1/32 of 1 0 0 1 0 1 0 0 read as 3+3+2 (16) and gave its place to 1/8. A SUB just picked by hand starts in the tempo (REESE 1/8T, GRAVEL 1/16); a saved kick, a mode left and found again, a MOTION never go there by themselves.
  - **MOVE, the dirt between the hits** (`mov`, an int8_t). Right, SWELL: the dirt whole for a fifth of the beat, gone at 45 % of it, back at its end, straight in dB; the SUB stays; from 42 (`KICK_MOVE_LOW`) the lows go too, half as far. 15 to 20 at 30, 23 to 30 at 60, 33 to 45 at 100; 0.8 to 2.5 LU quieter over the beat at 100 (the hole). Left, KNOCKS: one of the SUB's waves in 1, 2, 3 .. keeps its dirt, the others
    23 dB down: the growl opens into knocks, further and further apart; 12 to 26 at 30, 16 to 32 at 60, a MOTOR the least (it knocks already). `mv_make` (kc_t mvd mvb mvt mvk), `mv_over`, called by `kv_go` on the finished voice, before HIT, the KICK EQ and LAST. It follows v->t against the beat, so the same at every hit; in an even roll of 1/8 the roll's own time; at 1/16
    the hit alone is left. Not on STACK's attack (nor is REESE's turn in the tempo). What it leaves where END, CHOP or AIR stop the kick dies away as KICK_FIX_* does (`kv.mvo`; it was a step of 2.6 %).
  - *Rules it leaves*: what is new in kv_t and kc_t stands LAST in the struct (earlier, kv_run_ram grows); what follows the beat goes in kc_t only while it is on (else AUTO GAIN hears the kick again at each tempo). `KICK_LAST_ST` floats (9) in three places: la_st, LEVEL's job (ui/kick.c), kickpage.c `kp_ear`; and the picture's, which shows LAST now, its TYPE and EVOLVE (before, it never did).
  - *Room and CPU*: the BLACK 566,128 B (+4,528 over VERSION 23; 15,436 free), SRAM 13,928 B free (14,440 before). Host instructions a sample while on: MOVE 47, REESE in the tempo 47, GRAVEL 0, EVOLVE 43, PULSE 65 and TORN 52 over ROUND; all off, 7 more. The dearest kick with all of it on: 535,000 a block, 48,000 more; under the guard (747,000) with four effects held (692,000); STACK with four effects is over it already (855,000, then 904,000: effects go a little sooner).
    Checked again (the last check, 27 Dec): with two effects held at 200 BPM (JET, DIST) the dearest of FLEXOR's twenty goes from 550,000 to 612,000, in the vinyl 576,000 to 639,000; with STACK at 100 %, its CROSS and FADE long, 782,000 (over the guard before this round), then 833,000 and 870,000.
  - *In time with a kick on every beat* GRAVEL's row begins again at each hit, so only its first pieces are heard: 1/16 is loud, two silent, loud (a long hole, the dirt back just before the next kick), 1/16T three bursts of six, not "four" or "six" a beat; the whole row of eight wants a rarer kick.
  - *Checked*: the same samples with the four at 0, 3,000 random kicks (rolls, tempos and volumes that move, STACK, the vinyl; 1,000 with LAST on) and FLEXOR's twenty, four to the floor and in a roll, with LAST off and on; 600 more with the four bytes turned as they play, under the sanitizers. No click of theirs when they are turned, nor at DST DRV PEQ XSB. The public image the same but for its build number's 8 bytes. tests/engine/test_second.c, test_hits, fuzz_engine's
    `rand_src`; scenarios lasttype, kicktempo, kickmove (the CUSTOMs' list), lastpage (the public's LAST).
  - *Thrown away, with why*: **a clip whose slope is held, rounder and rounder along the tail** (the first EVOLVE, on SHAPE): a tail that only darkens, TAIL FILTER and F TIME come to 8 to 14 of it, its left side a hole at 40 to 100 ms; **FOLD, a third type** (a nasal bump of 10 to 12 dB past half, louder, louder clicks, and DISTO's TYPE has a FOLD); a flat hard clip (EQ and ROUND come to 9 of it); a bias (offset 6 to 14 %); a slow tape-like give (nothing); a
    latch (the offset jumps); an octave; DEEP or SAW turning in the tempo (offset 7 to 10 %); GROWL by turns; CRACKLE on a grid (it becomes MOTOR); the lows pushed in SWELL's hole (only the peak); KNOCKS the other way (near MOTOR UP).
- **The second round's four bytes** (27 Dec 2026, FLEXOR: "Go kick ultracode"; `LB_KM3`, app/lb_custom.h, 0 on dev, put at 1 by tools/custom_commit.py for the
  CUSTOM BLACK: at 0 the image is the same but for its build number). dsp/kick.h `kick_src_t.rsv[4]`, 0 in every save, named: `evo` (LAST's EVOLVE along the
  kick), `lch` (LAST's TYPE), `tmp` (a SUB's movement laid on the tempo), `mov` (the dirt's movement along the kick); the struct stays 24 bytes. What they
  mean: above. *Where they go by themselves*: the save, COPY, PRESET's OWN, A/B, RESET, the picture's signature, `klab_send` to `kick_set_src` (whole, no key masks
  them), and any byte that isn't 0 makes a knob or a key in the middle of a kick fade 1.5 ms (`p_new` bit 0). MAKE knows them: at the end of make2.c's MK[] (`MKD_EVO`
  138, `MKD_LCH`, `MKD_MOV`, `MKB_TMP` 141: the numbers before them never move, the saved lists use them), `tmp` the BASE's, the three others the DIRT's, none moved by
  DICE. *What each still needs when it means something*: dsp (`src_make`, `dirt_make`: its values in kc_t, so that AUTO GAIN hears the kick again; its state cleared
  at a hit), what mutes it (klab_send, pads.c, held.c: MOD, SCR, the CPU page), its card (kick2.c), the fuzz (tests/engine/fuzz_engine.c `rand_src`). Host: `kset
  src.evo|lch|tmp|mov N` (the byte as it is), probes k2evo.., mem12.evo.., kbytes 9 20, kdump, mkput 138..141; scenario kickfour (the CUSTOM's list).
- **MID EQ, GLUE, GABBER** (19 Dec 2026, a TEST, FLEXOR: "mélanger un petit peu les bonnes idées des deux [LOAF et
  GABBERKIX] afin d'arriver à des meilleurs résultats ... le moteur de kick ultime avec de la variation"; "oui pousse ça
  dans le test"): GABBERKIX's ideas rewritten in our own code (its code GPL: never copied into dev), the first three of
  six proposed (next, FLEXOR to say: auto PUNCH, DICE with level matching, PERF peaks). MEQ in KICK › EQ between PRE H
  and EQ L since 20 Dec 2026 (FLEXOR: "que les 3 EQ soient dans l'ordre du premier au dernier à avoir effet": PRE EQ,
  MID EQ, KICK EQ, a rule each side, KS_EQ_SPLIT / KS_EQ_SPLIT2; its chip MID EQ, FLEXOR: "pour un souci de
  cohérence"; the MEQ black key, 20 Dec 2026, FLEXOR: "un mid EQ on-off qui va juste tout kill ou tout rallumer", for his
  REC BLACK KEYS kick layer: BKF_MEQ last in BKF_* (BKF_N 51), as PEQ, kx2.px xoff2 bit 4 KO2_MEQ (klab_send hands
  kick_set_me the bands' GAIN 0; GLUE kept), lit while a band's GAIN is set and on, its MID EQ page's K2-K4 turn it on
  again (kick_knob_turn), held K1 BAND K2 GAIN K4 FREQ (main.c bk_meq), BK_GRID's SCULPT row in MBD's place (the K3
  grid counts past it one more: peqkey xsbkey sculptkeys breakmix); host `kset sw.meq`, probes meqoff meqlit, scenario
  meqkey), GLUE DIST's last after WRECK (KSECT_N
  {.., 9, 7, ..}). The parts' row at the picture's foot (ui/kick.c ksect_row; FLEXOR: "c'est pas très lisible": DIST's
  ten went to no margin and text_fit squeezed the letters) takes the biggest that fits with no letter squeezed (XS
  with room, a pixel between tabs, then FONT_T: its TRY list); DRIVE ENV's chip ENV. MEQ (KP_MEQ, KP_PART_MEQ
  KP_BASE + 38), four Simper bells on `out` after the drive's clip and its DC, before DISTO (TERROR), K1 BAND (ui/kick.c
  `me_band`, RAM), K2 GAIN -24..24 dB, K3 FREQ semitones from 100 / 300 / 1000 / 3000 Hz (-36..36, 20 Hz-16 kHz), K4 Q
  (0.8 x 2^(q / 4), -8..16); its output clamped to +-4 (stacked bells with nothing after them to clip: the fuzz's bound);
  drawn in frequency (`me_picture`, dsp `kick_me_db`); GLUE (KP_GLUE, KP_BASE + 39) before TAIL SPLIT: the whole kick
  (the SUB SPLIT's lows back in) x PUSH (0..36 dB) into a HARD or SOFT clip, x OUT (-24..12 dB), K1 CLIP OFF / HARD /
  SOFT (from OFF PUSH 9, OUT -3). kick.h `kick_me_t` (16 B), `kick_set_me` (app.c klab_send), kc_t me_* / gl_*,
  KICK_HC_BYTES 720. WRECK's tenth type KICK_WR_GABBER: soft(x 4 (1 + 7 AMOUNT)), + 0.9 TONE x its square less its mean
  (the even buzz), x 1.2 clipped. Each kick's in kfxm.kme[20] (appended after kwv: an older object none, `KFXM_ME`;
  `kme_at`; COPY, a built-in PRESET, RESET KICK, ALL KICKS as WRECK); all 0 bit for bit (engine test). Not in KICK ›
  MORE › CPU (its 16 places full). Host `kset me.gN|fN|qN|push|clip|out`; probes meg0 meband glclip glpush; scenario
  kickglue (prexsub's DIST round one more: ALGO 5); engine test; fuzz_engine. Image 576,844 B (+3.6 KB), SRAM free
  3,212 B. Not yet in the VST nor VST-X (ask FLEXOR).
- **HQ 2X, the CUSTOMs'** (20 Dec 2026, FLEXOR after the HQ listening page https://claude.ai/artifact/WwY2YiMJ7oXfDovWomSrkc,
  store `choix/hq`, his kick 12 heard "peu": "pousse dans les customs pour l'instant avec un interrupteur"): KICK › MORE ›
  CPU K4 HQ OFF / 2X, each kick's (set2.kps' unread old[2]: app.c HQ_TAG 0xB5, `hq_on` / `hq_put`; COPY copies it, a
  built-in PRESET and RESET KICK clear it as kps), klab_send `kick_set_hq`. dsp/kick.c `kv_hq`: DISTO (TERROR, its
  SCREECH) and SCREAM (TERROR 2) at 88.2 kHz, the kick up through a half-band (two paths of first-order all-passes, three
  sections each, `hq_p0` / `hq_p1`: transition 0.05, flat to 19.8 kHz, -80 dB from 24.3 kHz), `kv_hq2` on each of its two
  samples, down through the same; kv_hq2 is kv_tick_in's two stages copied with their filters' steps for that rate (kc_make's
  `hq_*` by `hq_half`, 1 - (1 - k)^(1/2); SCREECH's g / (1 + (1 + g^2)^(1/2)); the attacks, the offset's and SCREAM's
  release as constants): a change to DISTO or SCREAM goes in both copies. kv_t `hq_u` / `hq_d`, cleared once as HQ goes
  off (kick_render's `hq_fresh`) and on every voice set field by field, the pictures' (`hq_clear`: a new kv_t field must
  be set there too, or it holds what the stack or brk_pic_mem held). app/lb_custom.h `LB_HQ` (LB_CUSTOM && !LB_NOKICK && !LB_GABBER: the CUSTOMs, KICKER; not
  GK, not BREAK): the public build byte for byte the same, the CUSTOM with HQ off bit for bit (custom.txt's every output);
  the engine as the page's prototype within -86 .. -145 dB. The CPU page: K4 HQ, the rows DISTO 2X, SCREAM 2X, SCREECH 2X,
  their weight twice + KICK_CO_HQ 110 (host: DISTO alone +214 instructions a sample, SCREAM alone +188, both +290). Probe
  hq; scenario hq (the CUSTOM's CI, not GK's). CUSTOM BLACK image 558,900 -> 560,444 B, SRAM free 21,352 -> 19,016 B (RAM
  code +2,148 B). Not in the public firmware, the VST nor VST-X (FLEXOR to say).
- **Kick engine lab** (22 Dec 2026, FLEXOR: "on peut faire quoi pour améliorer le moteur de kick ou pour trouver de
  nouvelles idées"): fifteen ideas prototyped in the real engine, measured, attacked, repaired; nothing in the firmware
  before his answers on the listening page https://claude.ai/artifact/VRvxx2GDqx2xZaRKFSSidj (store `choix/kicklab`:
  picks in words, raw, notes, note, fini). The same store's `labo/*` (owner only) keeps the work: `labo/readme` first
  (each idea, its kset names, its cost, how to rebuild it from the patches on dev d22757b), `labo/notes` (the diagnosis:
  what his kick 12 lacks, his taste in figures), `labo/audit` (105 knobs of the KICK menu: verdict, useful range,
  proposal), `labo/patches1|2`, `labo/ultime-lean4` (the four that go best together), `labo/bench`, `labo/page`. Read
  both when he says he has answered. Order proposed: ROLL SUB (the only one that fits the public firmware, with four
  kicks of today's knobs and the knobs' ranges), LAST, DARK / RAW, SCREAM 2, the repairs; the four together 6.5 KB
  without their pages, +12 % of kick 12's cost while it sounds. Found in today's firmware, measured twice, left as it is
  until he answers: D+ TAIL does nothing, CLEAN SUB takes sub away with the SUB SPLIT on, SCREAM jumps between 16 and 20,
  DISTO past 34 hardly moves, CLICK is swallowed by the distortion, X4 loses 11 dB at 20-60 Hz. In the simulator alone,
  `kset sw.dst` moves DRV's switch (ui/main.c: `a[3] == 's'` must be `a[4]`): with the next firmware push.
- **MOTEUR 2, the CUSTOMs' kick engine** (22 Dec 2026, FLEXOR, after the kick lab's page: "il ne faudrait pas avoir peur de
  changer fondamentalement des trucs tant qu'on peut garder des sonorités qui sont similaires ... vraiment tailler des kicks pour
  aller dans des sonorités ... diverses et variées ... différents modes de punch ... différents modes de kick ... pouvoir changer ...
  comment fonctionne le sub, comment est-ce que c'est généré à la base ... mais qui gardent aussi les sonorités de base"; "il
  faudrait que ce soit pas brouillon"): app/lb_custom.h `LB_KM2` (BLACK, ORANGE, KICKER; never GK, BREAK, the public firmware:
  its build byte for byte the same). Each kick's in `kick_src_t` (kick.h, 24 B: sub punch hit the modes, col, p[4], h[4], sc[3],
  last, roll, air, dark, fix; all 0 today's kick bit for bit), app.c `dx.k[20]` appended after the drums' bars in OBJ_DX (tag
  K2_TAG; an older or public firmware reads the first part and ignores it), `k2_at`; COPY, a built-in PRESET, RESET KICK, ALL KICKS
  as WRECK. Handed to the engine by klab_send (`kick_set_src`).
  - The menu opens on P: K1 PRESET, K2 SUB, K3 PUNCH, K4 HIT: how each source is made (ui/kick2.c: K2_MODE its names, K2_SAY its few
    words, K2_ST a mode's knobs as it is first picked, k2_value their units, `k2_was` a mode's knobs kept in RAM when turned past). At
    the left end 909, 909, CLICK: the kick as it always was. SUB: SAW (waves leaning, long and
    short: fat), DEEP (another wave one time in two: a second SUB an octave under), REESE (a second SUB 4 to 9 % above the first,
    its 3rd and 5th: they turn against each other), made in the source, before the dirt (kick.c src_make: low partials that move the
    wave's zero crossings); GROWL (the finished kick's lows
    clipped between their own tops and bottoms, that grain over the dirt turned down), MOTOR (the dirt let through in pulses in the
    tempo, from the hit, a SUB's wave long: 23 Dec 2026, FLEXOR: "les phases du moteur sont pas vraiment dans les temps"; one wave of
    the SUB in 2, 3, 4 before; its COLOUR 1/32 1/16T 1/16 1/8T 1/8 STALL, a detent each, K2_MOTOR, dsp `kick_motor_rate`, `tn_seek` on
    the grid when turned in a tail; STALL 1/32 for a beat's half, then twice as slow at 2, 4, 8 .. 16ths), GRAVEL (that grain in pieces, by chance, the same at every hit),
    made after the dirt (tn_make, tn_run: torn before it the drive squares the tear away); its COLOUR on BODY › SUB K4. PUNCH: 808 (a long bend),
    WOOD (a short low tone, then let go), WHIP (from very high at once), STAIRS, RIP (torn by chance, the same at every hit),
    DOUBLE (a flam): how the
    SUB's note falls (kick.c `kv_punch`, the same for every SUB mode), DEPTH HEIGHT TIME and the mode's own on ATTACK › PUNCH. HIT:
    KNOCK, SNAP, BRK KICK, BRK SNR: laid OVER the finished kick (`hit_over`, after LAST), LEVEL (0 the kick as it was) PITCH LENGTH DUCK (0 the kick doesn't
    step back) on ATTACK › HIT (CLICK's place, CLICK its first mode); BRK KICK / BRK SNR the break playing's own hits (`kick_hit_load`, from pcm_a by the Slice Map at each break
    change).
  - Why these: after DRIVE's near-square clip only the source's zero crossings are left, so a mode must change WHERE the wave crosses
    zero (kick 12's PUNCH 0 -> 100 moved it by 1 %, CLICK 0.6 %: nothing heard), and an attack that must be heard goes over the
    finished kick.
  - P's second part MAKE (ui/make2.c): K1 BASE, K2 DIRT: two lists (tools/make_kicks.json -> make2_tab.h by tools/make_kicks.py),
    the kick's OWN at the left end, any BASE through any DIRT as loud as the kick it came from (MK_TRIM, measured at 230 BPM; the
    six kicks made last keep their OWN); BASE 909 OLDSKOOL TERROR GRONDE BETON HAMMER BOMB DEEP REESE MOTOR GROWL GRAVEL, DIRT
    CLEAN BLAST GRAS BETON HAVEN SLEDGE ROAR BRUT (FLEXOR's kick 12's: out on 25 Dec) TERROR FILTH SHOT, chosen by measure among 48 and 35 (plain words
    since 24 Dec: LOW GRIT KNOCK 808, FAT SOLID HEAVY ROUGH HARD SHORT, and DRIVEN in the place of the one that was theirs, kick-menu.md; nobody has listened yet: FLEXOR to say; the nearest two of a list 17-22 % apart, 26 on average); K3 DARK / RAW; K4 DICE (a throw is a
    number: left gives back the one before, 0 the kick as it came; FLEXOR: "j'aime pas trop trop la notion de hasard ... mais
    implémente le dans la custom").
  - Freed knobs put to use: DIST › SCREAM K2 HIT, K3 FADE, K4 TAME (its LOW, TONE, FIZZ did nothing); GLUE K4 LAST (the finished
    kick's clip, after the KICK EQ: `kick_last`); TAIL's END left of OFF: AIR (the tail over before the next kick); TAIL › GATE K4 ROLL
    SUB (a roll's kicks fall faster); DIST › WRECK's GABBER redone and DESK (KICK_WR_GAB2, KICK_WR_DESK: a kick saved on the old GABBER
    keeps it); D+ TAIL (it ends at 0: its right half did nothing), CLEAN SUB with the SUB SPLIT, X LEVEL, SCREAM (12 to 60 spread out: even,
    no whistle, HIT FADE TAME at 0 too), HARMONICS (no click at the kick's end) repaired, each from the moment that knob is
    turned on a kick (`fix`, KICK_FIX_*, a bit each: a kick saved before keeps its sound).
  - A key or a knob in the middle of a kick (`kick_last`, `p_new`): the step it makes in the wave fades in 1.5 ms, only on a kick
    that uses something of MOTEUR 2 (DST DRV PEQ XSB on today's kicks step as ever: the test `(i | la_new) & 1u` out would smooth
    those too, FLEXOR to say).
  - Useful travels (FLEXOR: "ça permettra d'être plus précis"): kick2.c's K2_RG, SCREAM and SCREECH stop at 60 (`sk_top`); DISTO, X FREQ,
    GLUE and the EQs whole ("all"); a value saved past a limit stays until turned; since 25 Dec 2026 it is found again by turning back,
    until another kick is picked (kick.c `k2_end`; one detent in lost it for good: FLEXOR's KICK 5 and 8 have a PUNCH DECAY of 0; scenario pastends).
  - Black keys: MOD (the kick's modes off and on, xoff2 KO2_MOD; held K1 SUB K2 PUNCH K4 HIT), AIR (held, or LATCH), CRK (CRACK: a kick
    that falls with a snare slice of the break takes that snare into its dirt, dsp `kick_crack`; K1 AMOUNT K2 LENGTH K4 LATCH; dx.crk,
    crkt, airl), RSB (23 Dec 2026, FLEXOR: "une touche noire roll sub on-off, comme les kills": ROLL SUB on / off for every kick, from
    the next kick on: a kick's own amount, else 100 %; held K1 the amount; its own knob turned: each kick's word again; dx.rs RS_*, rsa,
    app.c `k2_roll`, kept with SAVE; probe k2rsb, scenario kickmod), X2 / X4 / TRI held K2 ROLL SUB; knob functions DARK RAW, COLOUR, AIR, ROLL SUB (SK 34-37), PUNCH's (17) a PUNCH mode's
    DEPTH.
  - The picture's white line the SUB's note as it really falls (kick_pic_note, 30 Hz to 7 octaves over); PUNCH's and HIT's own pages
    150 ms of it (`k2_close`, EDIT ZOOM AUTO).
  - Host: `kset src.* | make.* | sw.mod | crk`, kbytes / mkput / mkdump (a kick whole in and out); probes k2sub k2punch k2hit k2col ...;
    scenarios kickmodes kickmake kickmod kickcrack (the CUSTOM's CI). Never to propose again: vowels, FM / metal, room, width, "wah".
    Image BLACK 580,128 B with RSB and MOTOR in the tempo (1.4 KB left), ORANGE 575,660 B (5.9 KB), GK 577,060 B; SRAM free
    10,048 B (GK 9,740 B); the interrupt's stack 5,104 of 7,936 B at most (4,448 before).
    What a mode costs (host instructions, kick 12's voice against the engine before): nothing on +4 %, a SUB mode +9 to +13 %,
    PUNCH 0 to +2 %, HIT -2 % (CLICK's layer gone), DARK / RAW +9 to +13 %, SCREAM's three +11 %; everything on at once with HQ 2X
    and X4 +6 % at most over that engine's worst.
  - FLEXOR after his first tests (23 Dec 2026): "on va dans la bonne direction ... tout est plus ou moins à garder"; ROLL SUB
    "vraiment excellent", kept. Don't propose taking functions or modes out for want of a good first impression ("enlever des
    fonctions ... c'est pas forcément une bonne idée parce qu'il y a toujours des gens qui trouveront une bonne façon de les
    utiliser ... si on tweak des paramètres, on peut arriver à des trucs ... très bien"): make their settings reach further
    instead. His kick 12 of 2 Dec 2026 is no longer his whole reference (he has played a lot since): ask for a fresh backup.
    What changes his sound most: the clippers and the types of saturation. Ideas not built: LAST with several characters, a
    clip that evolves along the kick, REESE / GRAVEL / DOUBLE in the tempo.
    His second tests (23 Dec 2026, on the TEST with MOTOR in the tempo): MOTOR "très bien" as it is now; the SUB modes "font une
    grosse différence", the way to dig: "trouver vraiment les meilleurs types de subs possibles et qu'on fasse évoluer ça"; MAKE
    liked ("des sonorités bien plus différentes et assez sympas"); PUNCH and HIT "rajoutent pas énormément de choses": kept,
    not the priority, to be made to reach further.
  - **Five more SUBs and SPLIT repaired** (24 Dec 2026; heard by FLEXOR on their page: "Les nouveaux subs sont bien, tu peux les intégrer", then "Si
    jamais ça prend trop de place et qu'il faut en éliminer un ou deux, ça se fait. Mais il faut d'abord passer par des tests"; all five in the CUSTOM BLACK
    since then, `LB_KM2`; made on branch evo/sub, the BLACK on the new base; FLEXOR the 23rd:
    "trouver vraiment les meilleurs types de subs possibles et qu'on fasse évoluer ça"; the 24th, after twelve new kicks: "il y a de
    l'idée, mais ça part pas dans des sonorités trop exotiques non plus [...] s'il n'y a pas de sub et si ça gronde pas derrière, si
    c'est juste une espèce d'attaque et que c'est court, ça a pas trop d'intérêt"): after GRAVEL in K2 SUB, in this order, all made
    after the dirt and, but CRACKLE, on the tempo's grid from the hit (COLOUR six places, a detent each, `k2_grid`, as MOTOR's):
    PITCH DN (at each step the SUB falls onto its note from 2.8 times as high, 4.5 to 20 ms, a lump of dirt with it; STALL), PITCH UP
    (over each step the note climbs a fifth, the dirt opening from none to 2.2 times; RUSH), MOTOR UP (strokes of dirt a wave long
    that close in on the next kick, the note a fifth up at the end; COLOUR 3 4 6 2+2 3+3 2+2+2; in a roll until ITS next kick):
    kick.c `tp_seg`, a line each 32 samples, called from the flash; CRACKLE (the SUB throws a loose part one half wave in so many, by
    a drawn list, up or down whichever evens out: it rings 12 ms at 4 to 8 times the note, the dirt open that long; `kick_knocks` 22
    to 16 a second) and GRIND (two dirts by turns, on the clock: half a step the kick's own dirt, its waves 7 % short, half GROWL's grain,
    darkened, its waves 7 % long; 3+3+2 at the end): `tw_make`, `kv_wave` at every other sample, GRIND's waves short and long in
    `kv_src`. Codes KSM_PITCHDN 7 .. KSM_GRIND 11, TN_* the same order (TN_TP the three of tp_seg). A number
    no mode has (KSM_N and over, another firmware's kick) plays the 909, its bytes kept. MAKE and DICE never pick them.
    - SPLIT (TAIL's MODE) ended in a pure sine whatever the SUB, laid at any angle (it took lows away): `fix` bit KICK_FIX_SPLIT, set
      once a hand picks SPLIT there (its AT turned on a kick that has it: as it was): the sine at the SUB's own angle, the SUB's mode
      growling on over it. Under about 65 ms no better than before (the note still falls).
    - Measured (KICK 9 to 16, BULLDOZER, MOTOR 16 32 8, RAW GROWL; two rulers made apart, 1 = two of the modes before on average,
      MOTOR's own neighbouring COLOURs 0.43 to 0.58): the nearest mode of before 0.78 to 0.94 for PITCH DN, 0.69 to 0.86 PITCH UP, 0.63
      to 0.84 CRACKLE, 0.65 to 0.71 MOTOR UP, 0.67 to 0.82 GRIND (nearly always MOTOR); PITCH UP and MOTOR UP the closest two (0.58 to
      0.66). All growl to the next kick with every key off. Heard on their page in the simulator's sound; not yet on an FM-1.
    - Cost (host instructions a sample, KICK 12): MOTOR of before 948; the tempo's three 960, CRACKLE 980, GRIND 987, every kick 10
      more than before (the 909 894 to 905). The CUSTOM BLACK on the new base 567,892 B (+3,108, 13,672 left); the public one on
      evo/a 580,940 B: 624 B left.
      On dev's base the BLACK with them would be 583,624 B, 2,060 over: TOASPC 175's samples are out of it for the test (custom.md): 555,936 B, 25,628
      left, SRAM 8,032 B free.
    - Offset: with where a tempo cuts the SUB's last wave, up to 5 % at one tempo (MOTOR UP on RAW GROWL, 230), the mean of nine
      tempos within 2.3 %. MAKE's DICE thrown 60 times: never one of the five.
    - Seen on the way, older than these (the 909 too): on BULLDOZER and RAW GROWL a hit that falls near sample 50 of its 256-sample
      block (one in five at 160) has other first 50 ms, up to 46 % of the peak; less with DST off. Not looked into.
    - Refused: NOISE (the air the SUB moves, in gusts: 0.45 to 0.66 from MOTOR with eleven lists of gusts, near GRAVEL when loud);
      GRIND as it was first (each wave of another strength, off the grid: a COLOUR of MOTOR, 0.40 to 0.59); GEARS (the note alone
      shifting), TIDE (two SUBs beating in time), TEETH (a saw's), HOP, LIMP, MORSE, a blade's slap, a firing order: weak or MOTOR;
      BEAST, UNDER, CONE (chaos, undertones, a stiffening cone, in the source): the clip eats them; STICK (stick and slip): GROWL
      with holes.
    - Scenario kickmodes. Today's kicks to the sample (1,200 by chance, FLEXOR's twenty, both tempos).
  - FLEXOR's page to play it (23 Dec 2026): https://claude.ai/artifact/9fP8dRfEny29ohMCAc4Dy5, the CUSTOM BLACK itself in the
    browser (WebAssembly), kick 12 at 230. The kicks he keeps: its store's `kicks/*` (name; kb every byte, as the host's `kbytes`;
    mk MAKE's halves, as `mkdump`; fw the dev commit): read them when he says he has kept some, then presets or MAKE's lists from
    them. `labo/readme`, `labo/outils` there: how to rebuild the page, and the checks' tools. Postponed: LEVEL HOLD (LAST does most
    of it), the built-in kicks remade with the modes ("on verra plus tard"), the Studio's MAKE part.
  - Meant for the public firmware too (23 Dec 2026, FLEXOR: "c'est des trucs qui vont forcément finir dans le public ...
    quand on aura affiné et décidé, ça ira sur les customs et sur le public de la même façon"): the CUSTOMs and the public
    go forward alike; not published before his word. Measured on 0b350cd with LB_KM2 1 in the public build (HQ 2X left out):
    image 602,756 B with five breaks, 21.2 KB over the slot; it fits with one break of 175 out (AMEN14: 571,840 B, ~9.7 KB
    left) if the RAM follows: the drums still run from RAM, MK_SLOTS 4 (6), CH_DUB_LEN 20256 (24224: the DUB's 3/8 down to
    about 147 BPM, 123 before): SRAM free 3,236 B. (The drums from flash instead: the DUB whole, 3,108 B free, but their CPU to
    check on the FM-1.) Engine tests pass; 7 public scenarios to redo for it (arpassign skpre xsbkey: the knob lists longer;
    reorg: SCREECH stops at 60; kickglue: WRECK's DESK; levelslice levelall: to look into). Left to do then: BEGINNER, the
    manual, WHAT'S NEW, the Studio, NEXT.md, the VST's core.
    Then (23 Dec 2026, FLEXOR: "moins de 5 breaks ce serait vraiment contre-productif ... que les gens installent le firmware
    et puissent s'amuser dès le début"): never under five built-in breaks in the public firmware. MOTEUR 2 waits there for a
    big session later, when he says so ("une grosse session en max ultra code"): optimise, and cut functions that hardly
    serve (proposed to him first, with what each frees): 21.2 KB of flash and ~8.4 KB of SRAM to find (0.6 KB with the drums
    from flash). Until then the CUSTOMs go their own way, with more options ("de toute façon le custom c'est pour du perso").
    The session is on (23 Dec 2026, FLEXOR: "Lance une session ultra code qui peut durer longtemps ... prendre des décisions
    radicales, à couper des fonctions qui servent pas à grand chose ... toutes les fonctions qu'il n'y a pas sur la custom, c'est
    des fonctions que moi je n'utilise pas ... quitte à ce que certaines personnes ne soient pas contentes ... orienter certaines
    personnes ... juste pour le break chopping sur CHOPPAH ... c'est un peu brouillon"): its brief, tools and reports in the
    scratchpad's evo/ (evo/tools/cut.sh: what a function really takes, its image without it). dev stays publishable (0.9.138)
    meanwhile: the work goes on a branch of its own, a PERSO draft for him, nothing on loaf before his "publie".
- Names (10 Nov 2026, 0.191): what the code calls TERROR, TERROR 2, TERROR + the screen and the docs call DISTO,
  SCREAM, DISTO + (D+ TYPE: FOLD CLIP CRUSH RECT TUBE, 0.255 HALF SINE WRAP FUZZ, `KICK_T_TYPES`; FILTER MORPH PUNCH FEEDBACK GRIT SLEW STARVE were in 0.9.108 only, 2 Dec 2026, FLEXOR: "toujours aucune différence": at DISTO 16 % and D+ DRIVE -50 every type sounds alike, a new one must change the kick at the levels he plays (his kick 12) to be worth it; a kick saved on one reads as FOLD; D+ SCREECH ..); the black key DST. Keep newcomers' names on the screen; TERROR stays the
  genre (README's tagline: HARDCORE - GABBER - BREAKCORE - TERROR - SPEEDCORE, FLEXOR 11 Nov 2026) and a STYLE.
- KICK LAB (10 Nov 2026, 0.204): the KICK menu's sixth section LAB (TAIL, TAIL +, STACK, TOOLS; kick.c klab_*),
  `kick_lab_t` (kick.h) per kick in its own object `klab` (OBJ_KLAB 0xB6000: cur + mem[10], swapped with the kick in
  kick_mem_go, copied with COPY K n, off with a built-in PRESET / RESET); engine `kick_set_lab`, `kick_set_stack`
  (a second kick voice, kv2, until STACK's hand-over), `kick_set_solo`. All 0 renders bit for bit as 0.203: keep it so.
  The tabs drop the "KICK" label on the KICK menu (six sections).
- END (19 Nov 2026, 0.9.70, FLEXOR: "1000 ms ne suffit pas"): KICK › TAIL K4, kick_lab_t.end 1..49 40 .. 1000 ms by 20 (as saved before), 50..KICK_END_MAX (89) on to 3 s by 50 (kick.c kick_lab_ms KLM_END); scenario kickend.
- WRECK (2 Dec 2026, FLEXOR: "ok pour les distos envoie dans le test et fais une page d'écoute après. N'y a il pas
  d'autres types de drive"; the D+ TYPEs of 0.9.108 changed nothing at his kick 12's levels, D+ DRIVE at its bottom):
  KICK › DIST (KP_WRECK, part KP_PART_WRK = KP_BASE + 28, the chip WRECK; after D ENV since the same day), a stage of its own after TERROR 2, before the SUB SPLIT's lows come back: kick.h `kick_wr_t`
  {type, amt, tone, mix}, `KICK_WR_*` OFF DECIMATE BITS SUB OCT RING STAGES BIAS TAPE DIODE, `kick_set_wr` (app.c
  klab_send); kick.c kc_t wtype / wa / wmix / wg / wk / wk2 / wb / wlev, kv_t w* (kv_hit clears them), if / else (no
  switch: .ram_text); OFF or MIX 0 bit for bit. Each kick memory's in set2.kwr[20] (`KICK_MEMS`; kick_copy_from copies,
  a built-in PRESET, RESET KICK clear, kx2_defaults (ALL KICKS, RESET ALL) clears all); ui/kick.c `wr_value` /
  `wr_norm` / `wr_turn` (`WR_NAME`; from OFF: AMOUNT 50, TONE 50, MIX 100). Host `kset wr.type|wr.amt|wr.tone|wr.mix`;
  probes wrtype wramt; scenario wreck (prexsub's ALGORITHM count); engine test (MIX 0 bit for bit, each type another
  kick). In the VST's .lbkick blobs (sy_kick_t wr). Image 563,824 B, RAM code 35,584 B.
- MB DRIVE out (9 Dec 2026, FLEXOR: "enlève le mb drive"): no DIST part (KSECT's DIST row eight: DIST WT D+ SCR HARM
  XSUB D ENV WRECK), no engine (kick.c kpost gone), set2.kps mb[4] unread; KP_MBD and its part (KP_PART_PS + 3, ed_kpart
  refuses it) kept as numbers; BKF_MBD kept as a code (saved keys): out of BK_GRID (an empty cell), a key still set to it
  does nothing, unlit. Scenarios sculptkeys xsbkey peqkey breakmix (K3 one fewer), kickpost, prexsub recounted. Out of the
  VST (its 0.9.129); VST-X keeps its own (FLEXOR to say).
- HARMONICS, DRIVE ENV, MB DRIVE; KICK › EQ (2 Dec 2026, FLEXOR: "let's go pour les 4", after "les pre eq ... ça a été
  game changer": shape what goes into the distortion and what comes out; then "crée carrément un onglet EQ ... avec le pre
  eq et l'eq basique, en les séparant bien ... tous les réglages d'une fréquence ensemble"): DIST DISTO D+ SCR HARM XSUB
  D ENV WRECK MB DRV. HARMONICS (KP_HARM, part KP_PART_PS + 4: 2ND 3RD 4TH 5TH -100..100, Chebyshev of the input at its
  level followed, kv_tick after the PRE EQ, before the SUB SPLIT; `hen` / `hdc`); DRIVE ENV (KP_DENV, + 5: MODE OFF /
  ATTACK / TAIL, DEPTH, TIME 10 ms .. 1 s, TARGET ALL / DRIVE / DISTO: the drive's factor 1 + 4a down to its inverse or
  back, `dm`, de_d / de_x); MB DRIVE (KP_MBD, + 3: LOW MID HIGH drives, SPLIT 60 .. 600 Hz, MID to 5 x it; kick.c `kpost`,
  after the voices from flash: kick_render and the four pictures, not kv_tick's RAM). The section EQ (KS_EQ 5, KSECTS 9:
  P ATTACK BODY TAIL DIST EQ FX1 FX2 MORE; ui.kpos[9]): PRE L M H, a rule (ksect_row's `gap`, KS_EQ_SPLIT), then the KICK
  EQ (set.keq, brk_fx.c brk_fx_kick_eq) as EQ L / M / H (KP_EQL.., parts KP_PART_PS + 0..2, their names LOW MID HIGH:
  the header KICK EQ LOW): K1 DB (keq 0..2), K2 FREQ (keq 4 3 6), K3 Q (the MID's keq[5]; the shelves' set2.kps
  keq_q[2], 0.707 x 2^(q / 4), `brk_fx_set_kick_eq_q` from kick_apply, 0 as ever), K4 LEVEL (keq[7]); kpx_picture(post)
  their curve (shelves and bell, KICK EQ blue, PRE EQ orange). EQ B / EQ S out of MORE (PG_KEQ kept for the Studio's
  parts 11 / 12). A POST EQ (three bells in kpost) was in the first TEST only (FLEXOR: "si ils eq tous les deux après la
  disto c'est la même chose non ?"): kick_ps_t's `old[9]` its bytes, unread. Each kick's in set2.kps[20] (kick.h kick_ps_t;
  kick_set_ps from klab_send; COPY, a built-in PRESET, RESET KICK, ALL KICKS as WRECK); all 0 bit for bit. The picture's
  sig takes set2.kwr and kps (WRECK did not redraw it before). Host `kset ps.qN|mN|hN|eN`; probes psq0 psmb2 psh0 psde0
  psany keqlo; scenario kickpost (cross reorg kfxkick prereset peqkey prexsub kickknobs klab encfast wreck recounted).
  SRAM: kick.c's kp and perc.c's pp in one `brk_pic_mem` (never at once), OVL_LINE 256 -> 212 (JET reads 209 back):
  free 3,412 B (3,072 spare); image 567,512 B. Untested on the FM-1's CPU: MB DRIVE three soft clips a sample,
  HARMONICS one division.
- TAIL MODE SPLIT, DIRTY (20 Nov 2026, 0.9.71, FLEXOR: "rajoute les deux"; the Disto Lab's five waveshapers, https://claude.ai/artifact/8JWJMGtWgdtF8HrVJj854a, "rien ne rajoute réellement quelque chose": none added): KICK › TAIL K1 CLASSIC, CLEAN, SPLIT, DIRTY (kick.h `KTM_*`, ui/kick.c `ktm_turn`, `KTM_NAME`); SPLIT the body as CLASSIC then a clean sine on the SUB's phase (kick.c kv_tick: `sp_n`, `sp_env`, `sp_g`), DIRTY the drive 0.35x on the hit rising to 3x (`dr_k`, `dirt`, DISTO's `h` too); their setting TAIL + K4 SPLIT AT / DIRT RISE (`kick_lab_t.amt`, its old `rsv`; KLM_SPLIT, KLM_RISE; 50 when picked); host `kset tmode 0..4`, `kset tamt`; probe kl_amt; scenario tailmode. CHOP (25 Nov 2026, 0.9.80, FLEXOR: "un fondu assez brut pour couper le kick plus rapidement sans que ce soit comme s'il était juste coupé"): KTM_CHOP, after DIRTY: as CLASSIC, then from CHOP AT (KLM_CHOP 50 .. 800 ms, TAIL + K4) (1 - x)^2 over KICK_CHOP_MS 35 (kc_t `ch_n`, `ch_k`; END's cut ~10 ms); engine test, the scenario's tailchop.png.
- TERROR and SPINE, the seventh and eighth built-in kicks (0.9.32, FLEXOR, chosen by ear: PRD A-54i; SPINE TERROR with DRIVE 50,
  D+ TYPE RECT, SUB 766 ms): `KICK_PRESET_TERROR`, `KICK_PRESET_SPINE`, their kick_t part in
  kick.c PRESET / kick_preset, the rest (SYNTH, TAIL + DRIVE, KICK EQ LOW; TERROR's TAIL MODE CLEAN, 0.9.35) in app.c `kt_extra` (ui/kick.c `kpre_extra`); the kick memories
  begin as the eight in order, round (0.9.33, FLEXOR: KICK 7 TERROR, KICK 8 SPINE; 0.9.39: the eleven, `KMEM_ORD`; `kmem_extra` / `kmem_extras` their rest and
  their PRESET stored, on a new FM-1, RESET ALL, ALL KICKS; a saved memory never changed: a PRESET never stored is read as
  the first six, round, `KICK_PRESETS_MEM`). Kick listening pages: the host's
  `kset NAME VALUE` (ui/main.c) sets a kick exactly as its knobs show it (`kset sw.dst|sw.drv|sw.peq|sw.xsb 1|0` the
  black keys' switches, 2 Dec 2026). After a `restore` the simulator stays muted until PLAY (app_panic's `muted`): tap
  PLAY twice before recording.
- FLEXOR's kicks as he plays them (2 Dec 2026, his backup of the FM-1 he plays daily, read in the simulator: `restore
  FILE`, then the host's `kdump FILE` a kick at a time; FLEXOR: "le kick 12 est parfait, en live j'active progressivement
  et dans des ordres différents le drive, la distortion, le pre eq et le xsub split et il sonne bien à tous les niveaux,
  il faut que tu te serves de ça ... souvent les kicks dans les tests d'écoute sont complètement à côté de la plaque"):
  his reference is a TERROR-based kick with everything moderate so that DRV, DST, PEQ and XSB stack in any order: a 42 Hz
  SUB with a long CLEAN tail (~1.3 s, SUB layer DRIVE 50 %), PUNCH ~93 Hz short, no GRIT layer, a short CLICK; DRIVE
  (INTENSITY) low (~25 %), DISTO ~16 %, SCREAM ~12 %, D+ TYPE RECT with its DRIVE at the bottom and FIZZ below 0; a
  pitch DROP of ~20 over ~170 ms; the PRE EQ a wide low boost (+6 dB, Q 0.2) and a narrow resonant mid (+5 dB at ~340 Hz,
  Q 8) into the distortion; the SUB SPLIT at 40 Hz, clean; the KICK EQ lifting low, mid ~1.7 kHz and high a few dB. His
  other worked kicks share the PRE EQ's resonant mid (340-400 Hz) and an XSUB at 40-50 Hz. He plays at 230 BPM with BREAK
  TIME HALF, his BUILD KICK a short, dry copy of it (DST and DRV off) and AFTER DROP KICK the long one. Listening pages:
  start from such a kick (moderate, toggles off, then each and all on) rather than a built-in pushed hard.
- FLEXOR's CUSTOM BLACK read whole (23 Dec 2026, his backup of that evening; the 2 Dec kicks above are older): his KICK 9 to 16 count
  (FLEXOR: "le kick 9 ... assez expérimental ... des EQ ... encore un peu brouillon. Mais il y a quelque chose à rechercher"; "le
  kick 10 ... avec Motor ... des sons un peu style industriel ... un sub qui est grondant ... une attaque assez crunchy et un sub rond";
  11 to 16 "l'ancien moteur ... les kicks vers lesquels je m'orientais"; "faut pas prendre ça pour vraiment les références ultimes").
  KICK 9: no DISTO, a PRE EQ of +18 / +10 / +18 dB into DRIVE 100 %, SUB DEEP; KICK 10: SUB MOTOR STALL 35 Hz with ROLL SUB, PUNCH and
  CLICK driven, TOK, SCREECH, the MID EQ's LOW +15. No effect in any kick's FX1 / FX2, a MAGIC EQ alone in the chain (LOW -4.8 dB), LEVEL never
  used, DROP 1 alone, BRK CHAIN empty, GENERATOR never set; ten SPLITs, eight BRK SEQ patterns, KICK KEYS' BANK 1, CHAIN C1, both memory banks
  of breaks full. Black keys: R8 R16 R32 BSQ CHS TRI X4 X2 ARP(LO-FI) SHR KIL; SEL R8 R16 R32 ARP(CHOP) DUB ARP(JET) GAT ARP(DIVE) FLT VNL,
  OCT SPL BMX; REC TRI X4 X2 AIR RSB PEQ XSB DRV DST KBR, OCT SPL BMX ("le layout de base ... les trucs que j'utilise principalement ... rec ...
  par rapport au kick ... SEL ... par rapport au break"). Its file and reading: the scratchpad's evo/bak, evo/out/flexor-backup.md.
- KICK 9 to 16 taken apart, twelve new kicks made from them (24 Dec 2026; FLEXOR: "si je pouvais avoir plus de choix, plus de versatilité";
  "Oui prends 1-8 et 17-20": the new ones in KICK 1 to 8 and 17 to 20, 9 to 16 untouched). In the simulator only, heard by nobody yet.
  - KICK 9: SUB DEEP driven to a square, a growl at 33 Hz. What makes it "brouillon", measured: no hit, its note lands 120 ms late, 71 dB of
    boosts in six bands, its tail cut by the next kick. DST and XSB do nothing on it (DISTO, X FREQ OFF). KICK 10: SCREAM and DISTO make the hit, a
    driven 70 Hz PUNCH the round SUB, MOTOR's STALL the pulses. 12, 13, 14, 16 are one family, 11 and 15 apart. By the study's distance, under
    ~30 % is the same kick turned, over ~40 % another kick.
  - Knobs that do nothing though shown live: PUNCH PITCH and GRIT PITCH in TAIL MODE CLEAN, CLICK on all eight. ASYM 100 doubles DRIVE's dB;
    the limiter gives KICK EQ's LEVEL back; DRIVE is the loudness of KICK 11 (its keys off, up to 9.7 dB quieter).
  - The twelve: 1 BULLDOZER (KICK 9's weight and growl, then a short clean gap), 2 MOTOR 16, 3 MOTOR 32 (31 Hz), 4 MOTOR 8 (the roundest SUB),
    5 OLD GABBER, 6 TWO BURSTS, 7 RAW GROWL, 8 SCHRANZ, 17 CRUNCH SUB, 18 CROSSBREED (the break's own kick over a grinding SUB), 19 TERRORCORE,
    20 FRENCHCORE (no tail in the last two). -3.2 to +0.9 dB of KICK 9 to the ear, no heavier for the core than theirs. The FM-1 keeps no names. For a
    BLACK alone: they are MOTEUR 2's, and a SAVE on the public firmware loses its settings.
  - The page https://claude.ai/artifact/9fP8dRfEny29ohMCAc4Dy5 (private: their whole backup and breaks are in it): the BLACK in the browser, OUI / NON
    kept in `avis/K01..K12`, the kicks they keep in `kicks/*`, and "Sur ta FM-1": a fresh backup opened there comes back with the kicks chosen
    in it (.zip, a page may not save a .bak). Its sources and the backup tools (bk.py, cmpf.py, graft.py) are in its store, `labo/douze`.
  - In a backup, a kick memory's bytes lie in seven objects (0, 4, 17 to 21), some steps sharing a byte with another setting: never whole objects,
    always by the list of its bytes (the page's memoires.json, from the simulator's own structures). Checked: 13 of 20 objects the same, the
    others changed in the twelve memories alone; KICK 9 to 16 and a live on them the same samples, AUTO GAIN and THIS KICK kept.
  - What FLEXOR answered (24 Dec 2026, on the page and in words): OUI to KICK 1 BULLDOZER, 2, 3, 4 (the three MOTORs), 7 RAW GROWL; none to the seven
    others. "S'il n'y a pas de sub et si ça gronde pas derrière, si c'est juste une espèce d'attaque et que c'est court, ça a pas trop d'intérêt.
    Alors qu'il y a des kicks un petit peu ronds, comme tu as fait la moteur"; "il y a de l'idée, mais ça part pas dans des sonorités trop
    exotiques non plus". **So a kick for them: a round low SUB (31 to 44 Hz) that growls behind the hit up to the next kick; never short, never an
    attack alone, no 909 fall; stranger by its movement and its grain, not by harshness.** A second series was made (below),
    and new SUB types in the engine are being tried (branch evo/sub), to be heard on a page first.
  - The second series (24 Dec 2026, 15:00 UTC; made by three, chosen out of 27 by a fourth, tried again by a fifth with measures that tell FLEXOR's
    five OUI from the seven passed over: the SUB held to the next kick, how much each of its waves pushes through the growl, no quiet moment, no
    held drone). KICK 5 MOTOR TRI (F#1, two more blows before the next kick), 6 FULL GROWL (GRAVEL, F1), 8 LOW REESE (B0 31 Hz), 17 RAW PULSE (REESE,
    C#1, a push every 40 ms), 18 RAW GRAVEL (D#1), 19 HARD PULSE (DEEP, B1 62 Hz, dry strokes), 20 DEEP GRIND (GRAVEL, F#1). Spares: MOTOR SKIP, DARK
    PULSE, DEEP PULSE. 8, 18, 20 and 6 are cousins. Refused by the last one: MOTOR 16T, a hollow hum between its strokes. On the same page (title
    Nouveaux kicks; answers `avis/L01..L07`, sources `labo/serie2`); the page leaves alone a memory that FLEXOR changed since. Nobody has heard them yet.
  - Found in the engine while making them, all repaired the same day (below, "Every hit is the first one"): SCREECH's filter not cleared at a hit, the
    kick FX TREMOLO's phase, X FREQ's key that ticked (KICK 12). MOTOR's STALL that "loses its SUB while it hangs" was not the engine's: that kick (M02) has
    its own TAIL GATE at 1/8, shut while the stroke hangs. FLEXOR's own SEL + K3 is SUB DRIVE on KICK 6 and 8, SUB DECAY elsewhere.
  - Faults seen, not repaired: two labels touch on EDIT › BODY's picture ("49 HZ", "750 MS"); HARMONICS show numbers while its stage is off on CPU (KICK 16).
- Kicks' levels (23 Dec 2026, FLEXOR: "un système pour que les niveaux soient automatiquement un peu plus égaux et que ce soit pertinent, que
  ce soit pas quelque chose qui au final me dessert"): LEVEL's LUFS before the limiter is not how loud a distorted kick is heard, and the limiter gives
  its TRIM back; to the ear a plain 909 is ~5 dB under his KICK 9, the two peaking alike. An automatic, partial, cut-only gain after limiter 1 from
  a measure of the kick's own bus is being built (the scratchpad's evo/out/level-*.md).
- Built-in kicks remade (14 Nov 2026, 0.9.39, FLEXOR, by ear on https://claude.ai/artifact/GrjudTKC9s5nDRimcGXYEx, store `choix`;
  PRD A-54k): K1's round `KICK_PRESET_ORD` 909, 909 DRIVE, TECHNO, EARLY HC, ROTTERDAM, INDUSTRIAL, TERROR, SPINE, GABBER,
  MILLENNIUM, DOOMCORE; DISTORTO out of it (table index 5 kept, `KICK_PRESET_DISTORTO`: a kick saved from it keeps its name);
  the table's indices never move (`kick_lab_t.pre` stores them): append new kicks at the end. Each preset: kick.c PRESET +
  PRESET_X, app.c `KT_X` (SYNTH, LAB, KICK EQ: flat since 0.9.47 but TERROR's and SPINE's LOW +5 dB, FLEXOR: never a band above +5 dB on a built-in, now or later, `KT_EQ_MAX`; `on` 0: ROTTERDAM, DISTORTO, the EQ left as it was). The memories `KMEM_ORD`
  (ROTTERDAM KICK 4, the start's `kslot` 3; EARLY HC KICK 5). His taste for new ones: drive and distortion, SUB and tails
  medium to long, TAIL MODE CLEAN, tails not shrill (a page measures above 3 kHz in the tail: TERROR's -40 dB the mark).
  A built-in picked (K1 / OUT K4) turns DST back on when it has DISTO (selk_hi bit 4, 0.9.40, FLEXOR), DRV with a DRIVE,
  SUB with a SUB FX (bit 6, 0.9.43); SUB DRIVE is the SUB layer's effect, so the preset's own.
  The host's `kset LAYER.level|pitch|decay|tone|fx|fa|fb|wet`, `syn.*`, `lab.*`, `t.*`, `t2.*`, `csub` set any of a kick raw.
- WT, DISTO's wavetable (9 Dec 2026, a TEST, FLEXOR: "une wavetable de distorsion ... changerait radicalement la façon
  dont je peux faire des kicks", after his Sub Lab https://claude.ai/artifact/3N7zfUqCkXvr9oENW8YSJS, store
  `sublab/choix`; then "dans la Wavetable ... tous les types de disto qu'il y a déjà dans Disto Plus ... remplacer
  complètement cet endroit par la table d'onde"; "plusieurs [tables] sélectionnables qui soient pertinentes"; "mets
  l'onglet wavetable après disto et avant disto +"): DISTO's shaper (TERROR, kick.c's per-sample type branches gone) is
  a wavetable: four tables of nine curves, CLASSIC (D+'s nine types in their order: FOLD CLIP CRUSH RECT TUBE HALF SINE
  WRAP FUZZ), FAT (SOFT TAPE WARM THICK DIODE HARD BUZZ GRIND SQUARE), FOLD (SINE ROUND FOLD 2 FOLD 3 TWIN SHARP FOLD 5
  RIPPLE FOLD 7), DIGITAL (STEPS BITS CRUSH 8 CRUSH 2 OCTAVE GATE SPIKE GLITCH PULSE); app/dsp/kick_wt.h made by
  tools/make_wavetable.py (27 x 129 int16, FAT FOLD DIGITAL: CLASSIC never read from it, kick.c wt_cls, 16 Dec 2026; periodic curves read over a period of h, the others over h / (1 + |h|);
  KICK_WT_DCB the curves DISTO takes the offset off; KICK_WT_LEGS each curve's nearest D+ TYPE; KICK_WT_NAMES_ONLY the
  names and counts alone, the UI's and the tests'; regenerate it, never edit it), kick.c `wt_one` / `wt_at` (two curves
  blended), `kick_wt_at` (the pictures). D+ TYPE is the place: kfxm.kwv[20] (kick.h kick_wv_t {pos 0..80, tag 0xD0 |
  table, scan}; app.c `kwv_at`, `dt_table` / `dt_pos` / `dt_set`: dt_set tags it and writes KICK_T_TYPE the nearest old
  type, for an older firmware and the VST); untagged (an older save, a built-in PRESET, RESET KICK, COPY of one) reads
  D+ TYPE n as CLASSIC n x 10, as it sounded (CLASSIC worked out by D+'s own formulas, kick.c `wt_cls`, not read from the table: bit for bit as before, every TYPE, checked on 81 kicks against 7b3facc's engine, FLEXOR: "si ... je peux toujours avoir les exacts mêmes résultats publie tout"; the table's 129 points had smoothed CRUSH's steps and WRAP's jump, heard; its RAM: the dub line 32 samples shorter). The DPL key off sends it untagged (D+ TYPE 0: FOLD), as before. KICK › DIST's second part WT (KP_WAVE,
  part KP_PART_WV KP_BASE + 35; DIST WT D+ SCR HARM XSUB D ENV WRECK MB DRV), the header DISTORTION WAVETABLE: K1
  POSITION (ten detents a curve), K2 DRIVE (D+ DRIVE, selk 4 0), K3 SCAN -70..70 (the position at the hit, back as the
  pitch envelope falls; off_turn's safety), K4 TABLE (the same place in another table); DISTO's AMOUNT is how much is
  heard. D+'s K2 TYPE (selk 4 1: the D+ page, the knob functions, BEGINNER's DIST K3, motions) a curve a detent, its
  table kept. ui/kick.c wv_*, `wv_picture` (the curve at DISTO's real drive, the table 3 x 3 (a waterfall, a perspective and curves stacked as on a photo were tried on 9 Dec 2026, FLEXOR: "revient à la wavetable avec les cases comme avant, rien ne me plaît"), the table's name; DISTO
  OFF grey), drawn on WT and D+ (kfq_page). Host `kset wv.pos|table|scan` (dtype: untagged); probes wvpos wvtab;
  scenario wavetable (kickpost wreck reorg prexsub encfast recounted); engine test. The first TEST's WAVE stage (its
  own DRIVE and MIX, after the DISTOs) gone; a kick saved from it reads untagged. The PRE EQ's bells skip a flat band
  (kc_t `pq_on`; bit for bit). Image 564,216 B. The VST (LB_BIG, 128 breaks, 192 since 15 Dec 2026: the library past 128; its saves of 128 remapped by app.c kx2_load / kfxm_load, lb_old): kfxm past PLAT_STORE_MAX, its rest in OBJ_KFXMB (app.c
  kfxm_save / kfxm_load; the FM-1 one object as ever); the VST's fm1sync translates kfxm's splits and kwv to the FM-1's
  24 breaks and back, its .lbkick carry kwv. Not in VST-X yet. Its curves kept whole (17 Dec 2026): half of each
  symmetric one stored (the same values read, -2.6 KB of flash) was tried and left out: on the FM-1 a curve's read
  goes from 28 instructions to 42-52 in every form tried (a sample reads two: +4-7 % of a WT kick's voice, where the
  overload sheds the FX) and kv_run_ram (.ram_text, SRAM) 120 to 418 B longer, with 212 B of SRAM over the spare;
  on the host +0.2 %. FLEXOR to
  say: keep, the curves by ear, and the Sub Lab's GROWL / HIGH TAME and the kick menu audit (the same page).
- The overload and the kick (9 Dec 2026, FLEXOR: "souvent en overload, donc FX bypassed ... beaucoup d'effets sur le
  kick ... le cœur de ce que j'utilise ... ce qui consomme le plus"): measured on the host (callgrind, a kick as his:
  TERROR, PRE EQ, XSUB, HARMONICS, MB DRIVE, WRECK) the kick's voice is ~46 % of the render, the break ~22 %, the FX
  chain ~15 %; a kick FX slot is 2-8 % of the voice. brk_fx.c's shedding (shed_lv up to BRK_FX_ALL) bypasses the chain's
  slots first and the kick's (FX2, then FX1) only once the chain has none left on (`shed_k`, brk_fx_shed_kick; it shed
  the kick's first before); the screen says KICK FX BYPASSED then; engine test test_overload_kick. kick.c: a layer at
  level 0 (KL_ON) computes nothing (its noise still drawn: bit for bit), the SUB SPLIT two SVFs (hi = the all-pass the
  LR4 sums to, y - 2 sqrt2 bp1, less lo; identical to the rounding): -16 % on such a kick's voice. Tried and left: a
  layer faded under -120 dB skipped (they live the whole beat at 230 BPM, and DRIVE's smoothing rings on: no gain).
  The kick's hits come from the break's steps (after brk_render), so it can't go to the second core ahead of the break.
  Then (10 Dec 2026, FLEXOR: "un moteur de kick qui peut difficilement monter et overload le CPU"), bit for bit (200 random
  kicks and 30 with everything on, rendered before and after, identical): kick_render hands the voice the block from hit
  to hit (kick.c `kv_run_ram`, the loop in RAM: one call from the flash a hit, not one a sample; `kv_tick` the pictures',
  STACK's and the vinyl's single sample through it), the SUB's sine once for the SUB and CLEAN SUB (`ss`), the wavetable's
  saturation once for its two curves (`wt_idx`), CLASSIC's fold only for FOLD and CRUSH, block constants in kc_make
  (`sub_k1`, CLEAN's `sg_c`, BIAS's `wbs`: three divisions a sample fewer): the voice -8 % with everything on, -10 % on
  random kicks (host instructions). The stages' cost with everything on (host, instructions a sample, 1,426 in all, a
  default kick ~546): DISTO 200, TERROR 2 87, the layers' effects 85, PRE EQ 85, SUB SPLIT 81, RUMBLE 62, HARMONICS 61,
  WRECK 58, TAIL MODE SPLIT 56, CLEAN SUB 45, SCAN 35, SCREECH 28. Not done (they'd change the sound or need FLEXOR's
  word): divisions by block constants as products (SUB's / sat, CLEAN's), a stage-at-a-time render over the block.
  **STACK in runs too** (26 Dec 2026, bit for bit): a STACK kick was rendered a sample at a time (a call into the RAM's voice for each voice and each sample, kk_tick), 46,000 host instructions a block of nothing but calls. Now `kk_run` renders `KK_N` (16) samples of the kick's voice, then as many of
  the attack's (`kv2`), CRACK's side of the second kept in 16 floats, and splits a run where something changes: the hand-over (x1), the old attack left half way by a new hit, SOLO; GLIDE goes a sample at a time only while the pitch moves, the vinyl always (its speed changes every sample). 32 samples were a little faster
  (-1,800) but took the interrupt's stack past fm1-base's margin (5,752 of 7,168 B with the quarter kept: 5,734 at most); with 16 it is 5,688. Proof: a harness on both engines (random kicks, STACK, SOLO, GLIDE, notes, the vinyl, CRACK, short blocks, the pictures): 600,000 blocks, none differs; six wrong versions all seen.
- Kick Lab 2 (14 Nov 2026, 0.9.45, FLEXOR: "une refonte ou des additions ... qui changent vraiment la donne", by ear on
  https://claude.ai/artifact/DZpTr7uf1rQ1DB1kyH4Dww, store `lab2k/choix`: 11 ideas and 8 whole kicks prototyped in numpy
  over the built-in kicks recorded from the host; he liked HARD 909's dry attack and ROLL's chopped tail, turned down
  vowels, FM, metal, room, width, ZAAG "too acid"; the inventory (keep / merge / remove) not answered yet): ATTACK's TOK
  (part 33, KP_TOK) and TAIL's GATE (part 34, KP_GATE), each last in its section (the parts before kept where they were), kick.h `kick_x2_t` / `kick_set_x2` (kc_make reads p_x2; STACK's
  attack voice has none), each kick's in `kx2` (pool, OBJ_KX2 = OBJ_NG0 + 3, its own object so the KICK LAB's sizes and
  every save stay; a built-in PRESET, RESET KICK, ALL KICKS, RESET ALL clear it; COPY copies it); scenario kicklab2.
- CLEAN SUB's and D+ TAIL's repairs (KICK_FIX_CSUB, KICK_FIX_TAIL; 24 Dec 2026, track.c selk_turn): by a hand alone,
  and CLEAN SUB's only as the knob leaves 0. A kick that used CLEAN SUB already got 3 to 8 dB louder at the knob's
  first detent, and turning back didn't undo it; a motion or a PRESET 1-4 saved before marked the kick at its first
  PLAY. Scenario kickkeep, probe k2fix (public: kickmotion, on evo/a).
- **After forty minutes on the FM-1, with the next LOAF BREAKER** (TEST 1 or 1B, MOTEUR 2 and its five new SUBs; FLEXOR, the evening of 24 Dec 2026): "c'est très bien en terme de diversité de kick y'a encore des choses a creuser mais
  on va dans la bonne direction". The range is right, more of the same direction wanted. In reserve, each to be heard before it goes in, one or two a TEST
  (evo/design/SPEC.md 11.8, S7): SWELL (the dirt goes, and comes back up before the next kick), CLOSE (left, the dirt closes sooner and leaves the SUB),
  REV BASS under CHOP, two more amps.
- **A kick is judged twice: bare, and with its stages on** (FLEXOR, 24 Dec 2026, hearing the twelve new kicks again): "il y a un truc que j'avais pas
  considéré, c'est que j'avais pas enlevé le drive, la disto et tout ce genre de paramètres. Mais effectivement, en les enlevant et en les remettant, par
  exemple, à nu, il y a des kicks qui sont très bien. Donc en fait, ça remet peut-être en question ce que j'ai répondu sur l'ancien. [...] les deux premiers
  là, quand j'enlève tout, bah c'est vrai qu'ils ont déjà une sonorité très intéressante." Then, of the second series: "il y a pas mal de kicks qui, si jamais
  ils sonnent pas bien avec tout activé, avec moins de trucs ou avec rien d'activé, il y a des sonorités intéressantes. Donc en fait, ils sont tous plus ou
  moins validés dans certaines conditions, quoi." What follows from it:
  - they play a kick's stages live, on the REC layer (PEQ, XSB, DRV, DST): a kick is a base and what is thrown on it. Every kick made for them (a listening
    page, a preset, the kicks of a new FM-1) must hold bare (DRV, DST, PEQ, XSB, MEQ off: its SUB, PUNCH, TAIL alone) and with everything on; a page lets them
    cut the stages, and their yes keeps the state it was given in;
  - MOD (MOTEUR 2's modes) is not one of them: it makes the SUB a 909 again, so the growl goes. "À nu" leaves it alone. They asked what it was (16:20 UTC): it is
    on no key of their three layers. It changes nothing on KICK 11 to 16 (909, CLICK), much on 9 (DEEP), 10 (MOTOR) and on what was made for them.
  - Bare, in the simulator (nobody's ear): the second series all hold their SUB to the next kick (-1.3 to +7.8 dB); of the first one TWO BURSTS and CROSSBREED
    hold too, OLD GABBER at 230 only, SCHRANZ holds with little movement, CRUNCH SUB loses its SUB, TERRORCORE and FRENCHCORE stay short.
  - The page "Nouveaux kicks" (artifact 462502f6, its third version, 24 Dec 16:16 UTC): "À nu" (one press for the five, kept from a kick to another), the yes keeps
    the state (`avis/<id>`.sans), the first series' seven without a yes are back, the backup it writes carries each kick's state (xoff, xoff2, selk_hi; MID EQ, on
    no key of theirs, written at 0). Asked, no answer yet: a black key that cuts the five and puts them back (their 11th with REC is free).
- **Every hit is the first one** (24 Dec 2026, S7, the next LOAF BREAKER, for every kick saved or not; found by FLEXOR's kicks' makers: "one hit in five" of
  BULLDOZER and RAW GROWL at 160 another in its first 50 ms, with a 909 too). `kv_hit` kept what the tail before had left in the voice's followers: SCREECH's band
  (sc1, sc2), the offsets an uneven DISTO (rdc) and ASYM (dc) follow, the subs that DISTO, SCREAM and CLEAN SUB keep (tlo, t2lo, clp ..), HQ's half-bands. A beat
  is 16,537 samples and a half at 160: AIR cuts the tail a sample sooner or later against its wave, another leftover each time, and WRECK's SUB OCT (a flip-flop
  on the wave's rising zeros) could turn its octave over. All cleared at the hit now: a run's hits are what the first after a silence always was (the same samples
  as before for that one, 588 kicks and states). **A new state of kv_t that follows the wave: clear it in kv_hit too**; RUMBLE's echoes alone go on, as meant.
  - What it changes on a run at 160, finished kick (heard as a change of volume of so many dB): FLEXOR's KICK 19 0.68, 15 0.59, 16 0.46, 9 0.21, 12 0.17, 5 0.13,
    2 0.10, the others 0 to 0.08; the twelve: MOTOR 16 0.69, MOTOR 8 0.53, RAW GROWL and FRENCHCORE 0.40, BULLDOZER 0.27, the others 0 to 0.18; the second series:
    **LOW REESE (KICK 8) 2.51 and RAW PULSE (KICK 17) 1.12**, HARD PULSE 0.35, RAW GRAVEL 0.22. Those two were heard on the page as they were before: LOW REESE now has
    1 to 2 dB less under 90 Hz and 1 to 3 more over it (what its first kick alone was), RAW PULSE the same balance: to be heard again. Levels within 0.11 dB. The same
    samples: KICK 1, 17, 18 of FLEXOR's save, TERRORCORE. The built-in ones as a new FM-1's KICK 1-11 (0.9.138 with and without the repair, 3 s of kicks):
    1, 3, 4 the same samples, the others 0.07 to 0.44, 0.37 dB louder at most (KICK 10); so AUTO GAIN reads 909 DRIVE a half dB higher (scenario autogain).
  - **SUB SPLIT comes and leaves at a hit** (X FREQ's OFF, the XSB key): its two sides summed are the kick turned round X FREQ, turned over for a SUB on it, so
    leaving it in a tail stepped (14 dB of highs over KICK 12's own, 44 on a clean kick), and a crossfade between the two bursts (13 to 16 dB: tried, left). Off: the
    lows go into the drive over 15 ms as they did ("que ce soit pas brutal"), the summed split stays to the kick's end, the next kick is the plain one; on: from the
    next kick (`lv.xo`, live_hit). X FREQ's travel between 40 and 300 Hz as before, at once.
  - The kick's TREMOLO (KICK FX) starts again at each kick from its open side (SINE, SAW 3/4, TRI 0, SQUARE 1/2), its smoothing there at once: brk_fx.c
    `brk_fx_kick(x, n, hit)`, hit the place of the last kick that begins in the block, + 1 (app.c). The chain's TREMOLO as before.
  - Tests: tests/engine/test_hits.c, in run.sh (798 checks, 11 s: a run's hits against the first; the key in a tail; the TREMOLO; the new SUBs, MOTOR's STALL
    with them); `test_hits all` the SUBs' whole grid (4,050 cases, 2 min). tests/engine/fuzz_engine.c (by hand) builds again and plays MOTEUR 2's sources.
  - Proved to the sample: today's BLACK with the hit's repair and the split's alone in its kick.c plays FLEXOR's whole save (twenty kicks, 22 live acts, 6
    mixes) and the backup with the twelve as this tree does; 0.9.138 with the hit's alone (its drums' LABs and ROOM silent), 13 random evenings of 0.9.137 and
    0.9.138: nothing else moved.
  - Cost: the voice's instructions the same on FLEXOR's twenty; PITCH DN +1 a sample, PITCH UP +5, MOTOR UP +6 (of 1,290 on KICK 20). FM-1, public: +180 B of
    flash, -96 B of SRAM; BLACK +144, -112.
- **The five new SUBs (the bullet after this one) tried where nobody had** (24 Dec 2026, S7): from A#0 to A2, 100 to 280 BPM and a clock that follows, two hits
  a 32nd apart, X2 X4 TRI, a MELODY, each COLOUR, bare, driven, with STACK, each beside a 909 in the same place: never silent, never stuck, no tick, a hit's
  first 25 ms the 909's. Two falls, mended (no kick saved then had these types, so no bit of `fix`): with STACK (KICK 7, 20) PITCH DN, PITCH UP and MOTOR UP
  made a hole of 9 to 16 dB for 40 ms, their note moving off the attack's while the attack's voice was still handing over: their travels come in when it has
  gone (`tp_in`; without STACK, 30 ms after the hit as before); PITCH UP's peaks were up to twice a 909's, so the limiter turned the whole kick down (1.4 dB on
  KICK 8): its dirt takes the wave no higher than it was, or than its lows' tops and a third (kv_tick_in, the TN_TP branch). Left as it is: under RUMBLE
  (SCHRANZ) a note that moves meets its own echoes, dips of 9 to 12 dB for 30 ms. HOME K1's GATE is the break's alone: the kick is the same samples at 100 and
  at 25; the kick's own is TAIL's GATE.
- **Five new SUBs** (24 Dec 2026, all five kept by FLEXOR, heard on the private page "Nouveaux SUB", artifact 55eb5e72; in the next LOAF BREAKER for
  everybody): PITCH DN 7 (at each step of the tempo the note falls onto itself again), PITCH UP 8 (it climbs and gets dirty, then starts over), MOTOR UP 9 (the
  strokes get closer up to the next kick, the note climbs), CRACKLE 10 (a round SUB with dull knocks sown on it, off the tempo), GRIND 11 (two dirts by turns in
  each step). COLOUR is the step (1/32 to STALL), CRACKLE's how many. NOISE was tried and refused. They came of FLEXOR's "si ça gronde pas derrière [...] ça a
  pas trop d'intérêt". Measured (simulator): PITCH DN stands apart, the four others are fair, MOTOR UP near PITCH UP; as even in loudness bare as with the stages
  on (-1.7 to +5.5 dB of the kick as it is, page levels); CPU +1.4 to +4.1 % over MOTOR; the BLACK on the new base 567,892 B with them. SPLIT repaired with it (fix
  bit 32). Repaired on 24 Dec: PITCH DN at STALL went silent for good a few seconds after a stop (`tp_seg`, the exponent under -127); dev and the CUSTOMs never had it.
- **The twenty kicks of a new FM-1** (24 Dec 2026, S2, ui/factory.c `fact_kicks`; a new FM-1 and RESET, EVERYTHING alone: nobody's saved kick moves). KICK 1-11 the
  built-in ones, KICK 12-20 nine that MAKE makes (`mk_make`), KICK 14 playing (P1's). FLEXOR, the same day: "s'il n'y a pas de sub et si ça gronde pas derrière
  [...] ça a pas trop d'intérêt", then the stages taken off (above). So each of the nine had to pass both ways, DRV DST PEQ XSB MEQ on and off, at 160 and at 230
  BPM, in the simulator (nobody's ear): its SUB's weakest wave, from 100 ms after the hit to 40 ms before the next kick, no more than 6.5 dB under the SUB of its
  first 60 ms; the hit within 20 dB of the tail; a tail that moves; no two within 30 % of one another by their pictures (the built-in TERROR and TERROR + HARD:
  8 %, out for it). FLEXOR's kept and own kicks, measured the same way, stay over -1.3 and 16.7 dB, their second series over -4.8.
  - 12 LOW + HARD (34 Hz), 13 808 + FILTH (33), 14 TERROR + SOLID (42), 15 GRIT + HARD (38), 16 REESE + HARD (50), 17 MOTOR + HAVEN (45), 18 GROWL + HARD (41),
    19 GRAVEL + SOLID (41), 20 DEEP + HARD (76 and 38). The SPEC's list had 12 LOW + LIVE (bare at 160 its SUB falls 7 dB), 14 TERROR + ROAR and 15 GRIT + ROAR
    (bare, nothing behind the hit: 22 to 29 dB under it), 20 TERROR + LIVE. The weakest that stay: 18 and 20 bare at 160 (-5.4, -5.0 dB).
  - Each has 6 dB more TRIM than MAKE gives it, taken back by THIS KICK: pushed into the first limiter the hit is held and the SUB behind it comes nearer (at
    THIS KICK -4 alone the hit stood 3 dB higher over it: the mix's last limiter no longer pressed on it).
  - `FL`, THIS KICK by hand: by AUTO GAIN's ear (LEVEL's bars) the twenty are 13 dB apart without it, 1 dB with it at 170 BPM, a new FM-1's tempo, 1.5 to 3 at
    135 to 230 (S7's mended engine; it moved seven of them by 0.5 to 1 dB: after a change of dsp/kick.c, factkicks again). At the FM-1's output, each kick alone, two models of the ear (Zwicker, Moore-Glasberg): eighteen of them 5 to 6.4 dB apart (7.5 to 8.3 without);
    the plain 909 and TECHNO stay 3 to 9 dB under the others whatever THIS KICK says: a round wave has its peak at the last limiter long before it is loud.
    Going further would put every other kick 9 dB down, behind the break.
  - Scenario factkicks (LOAF_FRESH=1); probes memN.sub .punch .hit .col .trim .own .read .lev, levapart; `solo BPM HHHH` plays the kicks alone on those steps.
  - **25 Dec 2026 (S6, the eight tracks measured)**: KICK 15 is GRIT + HARD now, not GRIT + LIVE: P7 DOOM has two kicks a bar and LIVE's SUB was 9 dB down by the
    next one (0.6 s); HARD's is there up to it (37 Hz, hit 7 to 11 dB over the tail, SUB held +0.7 dB at the least, dressed and bare, 160 and 230 BPM; nearest other
    32 %). Every kick 1 dB louder (`FL`; "il faudrait vraiment que le kick soit l'élément principal", 17 Dec): the plain 909 and TECHNO were at THIS KICK's end, +6,
    already, so they have 2 dB more TRIM too (what it changes of them is 27 and 34 dB under them). The twenty: 1 dB apart at 170 BPM, 1.5 at 175, 2 to 2.5 at 180
    to 230. KICK 13 isn't the same at each hit (its reading goes from 85 to 88 with the beats heard): 1 dB under the middle.
- **NO KICK OF FLEXOR'S IN ANYTHING PUBLIC** (25 Dec 2026, FLEXOR: "Il ne faut pas que mes kicks soient dans les versions publiques ce sont mes kicks, on s'est mal compris la
  dessus le but c'était de trouver des sonorités mais pas de les servir toutes prêtes"). Their own twenty, the ones made for them on the listening pages (first and second series,
  the SUBs' examples), whole or nearly: not in the firmware, the site, the VSTs, nor as numbers in this repository, which is public (a test's included). What the listening pages
  were for: the engine's sonorities (a SUB mode, a drive), which everybody has as settings. Never propose one of theirs as a preset again. The page "Kicks en preset" is for
  listening only.
  - *What was found and taken out, VERSION 10*. The released 0.9.137 had none but the two they asked for by name in November (TERROR, "rajoute aux presets le kick que je viens
    juste de ces réglages", and SPINE, its variant: PRD A-54i; they stay unless FLEXOR says otherwise). On this branch: MAKE's DIRT LIVE was their kick 12's dirt (19 of its 22
    settings), so a new FM-1's KICK 14 was nearly that kick; FILTH, SHORT and ROUGH were built over it, FAT, ROAR and BLAST had its PRE EQ; the test kickreach had the settings of
    twenty-two test kicks; the switch LAY_HIS_KICKS (their five for everybody) with its code. All out.
  - *The DIRTs now*: the same places and characters, each on a body of its own (DRIVE, DISTO, PRE EQ, KICK EQ), none with more than two values that only a kick of theirs has;
    LIVE's place is DRIVEN, DRIVE 85 and nothing after it (the built-in ROTTERDAM's), as far from its neighbours as they are from one another. SOLID's PRE EQ widths moved by a
    hair. TRIM measured again for those eight columns at 230 BPM (-8.7 to -5.7 LUFS at the output over the 84 pairs, the old table's spread; ROAR, ROUGH,
    FILTH and SHORT brought down to where AUTO GAIN's ear had the old ones: more TRIM only pressed the limiter). MAKE's recipes are seen by none of FLEXOR's saves: a kick
    made keeps its settings.
  - *KICK 14 is TERROR + SOLID* (nearest of theirs 6.6, where two of theirs are 7.2 apart in the middle; TERROR + DRIVEN was 4.5), KICK 13 808 + the new FILTH (6.1). The nine pass
    the SUB's rule both ways (weakest wave -4.7 dB, KICK 16 bare), the twenty are as loud as one another as before. By measure: nobody has listened yet.
  - *kickreach's kicks* are nobody's now: pairs of MAKE's with settings drawn at random over them, every setting the old ones used in two at least.
  - The git history still has them (perso/next from 24 Dec: the test; dev from 22 Dec: LIVE's recipe, compiled out of the public TEST): purged only if FLEXOR says so.
