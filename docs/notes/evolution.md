# The next LOAF BREAKER (the session begun on 23 Dec 2026)

(Notes for Claude sessions: CLAUDE.md has the rules and the index.)

- **VERSION 45** (30 Dec 2026, FLEXOR: "fais un drop mode overhaul en gardant le corps"): ENV › DROP in five parts, everything a drop brings drawn among chosen things (ROTATION), KICK CLIMB, RISER to 400 % (seq-song.md, first entry); six readers, some forty findings repaired before it went out. In the simulator.
- **VERSION 44** (30 Dec 2026): twenty faults of 43's drops, found by reading it again (seq-song.md, first entry). In the simulator.
- **VERSION 43** (29 Dec 2026, FLEXOR: "cherche aussi une bonne façon d'améliorer le système de drop"): ENV › DROP's EFFECT, BANK, VARY, RANDOM on its other wheels (seq-song.md, first entry). In the simulator.
- **VERSION 42** (29 Dec 2026, FLEXOR: "une option pour traiter les drums comme le break pour les black keys"): ARP › KEYS, K4 TAKES (drums.md, first entry). In the simulator.
- **VERSION 41** (29 Dec 2026, FLEXOR: "juste j'appuie sur rolls et puis ça fait le taf"): the rolls play BRK SEQ, its last hit, never the recording behind it (brkseq-chaos.md, *THE ROLLS PLAY BRK SEQ*). In the simulator; nobody has heard it on an FM-1 yet.
- **VERSION 40** (28 Dec 2026, FLEXOR: "POUSSE la modification du lettrage partout"): the name in LOAF LORD's own face, everywhere it is a picture (ui.md, *THE NAME*). Everybody's and the BLACK's.
- **VERSION 39** (28 Dec 2026): CROSS takes the drums' snare, WHEN DRUM SN and BOTH SN (mix-fx.md).
- **VERSION 38** (28 Dec 2026): BRK SEQ shows BP1-BP4, all sixteen once three are written (brkseq-chaos.md).
- **VERSION 37** (28 Dec 2026): a new FM-1's LEVELS, BREAK 80, KICK 100, DRUMS 100; its FX were empty already (mix-fx.md); BRK SEQ's sixteen BP all on the wheel (brkseq-chaos.md).
- **VERSION 36, WHAT FLEXOR TICKED IS IN THE PUBLIC VERSION** (28 Dec 2026, in the simulator; their page below filled: "Artefact rempli", not a word beside it). Now every firmware's, on by itself:
  the kick's second and third rounds (`LB_KM3`, `LB_KM4`: LAST's TYPE and EVOLVE, REESE and GRAVEL in the tempo, MOVE), the EQs (`LB_KEQ`: PRE EQ to 30 dB, SHELF, CLIP, PHASE), the pictures of held keys (`LB_VIS`),
  the drums' LABs (`LAY_NO_LABPG` 0), a break's snares and hats (`LB_BHIT`); and what VERSION 34 and 35 had already put there. **Not ticked, the BLACK's alone**: EFFECTS 2 (`LB_FX2`), KIL quieting the white keys (`LB_KRK`), the fourth row (`LB_BK4`), HQ (`LB_HQ`), SYSTEM (`LAY_CPU`).
  - *Measured*: the public image 566,456 B (15,108 free; 545,896 before), SRAM 19,408 free, stacks 4,344 (main) and 4,904 (interrupt). The render of a kick as saved +31 to +55 host instructions a sample; the heaviest kick tried 578k a block (the guard: 747k).
  - *Nothing saved changes*: five saves (0.9.137 to 1.0), their break, rolls, twenty kicks and three drums, sample for sample VERSION 35's; everything new is at 0 (kx2's last four bytes, perc's PX_HIT).
  - *What moved for a player*: DIST › LAST K2 to K4 (the CLIP's PUSH and OUT are in PRESET › MORE, CLIP), KICK EQ is EQ's fourth part, the drums' SHAPE comes after BREAK, the hat's OH DECAY is on ROOM (K1), its DIRT on SHAPE (K4).
  - *A drum on the bank's sixth break* (it stands after the player's own ones): its number follows when theirs come or go, as patterns' do (app.c un_swap; scenario hitsix).
  - *Tests*: seventeen of the public's scenarios brought to the new pages, eleven more in tests/ci_list.txt; tests/edxall.lst kept again (82 lines, each looked at). The sanitizer's simulator draws a millisecond later: its sound can differ from the plain one's where a turn falls, so compare like with like.
- **FROM THE CUSTOM TO THE PUBLIC, FLEXOR'S PAGE TO TICK** (28 Dec 2026; FLEXOR: "on va doucement pousser des fonctions qui sont sur la custom sur la publique pour les choses qui sont pertinentes"): their private page
  https://claude.ai/artifact/RPtqbyRbhJihVrmr36vrVC (choix/tout, `c` an id a function, `mot`); nothing passes before it is read. Never proposed: their kicks, layouts, settings, SELECT on HOME's tabs.
  - *Measured, the public FM-1 image of VERSION 35 (545,896 B, 35,668 free) with each alone*: EFFECTS 2 +20,204 (`LB_FX2`; MYOPT must not ask for it at 0), its pictures +3,736 (`LB_VIS`, wants it), the fourth row +1,032 (`LB_BK4`; its place o2k is in FX2's
    save), KIL +0 (`LB_KRK`), the kick's second round +3,180 (`LB_KM3`), the third +2,384 (`LB_KM4`), the EQs +868 (`LB_KEQ`), SYSTEM +2,592 (`LAY_CPU`), HQ +1,852 over it (`LB_HQ`), the LABs +7,416, a break's hits +2,752. All: 591,508, 9,944 too many.
  - *To settle if they pass*: `LB_KEQ` and `LB_HQ` alone leave the interrupt's stack under its margin (5,756 and 5,780 B; `LB_KM3` brings it to 4,848). The switches settable one by one: branch kl2/pick (local).
- **VERSION 35** (28 Dec 2026): BRK+DRUMS beside BREAK and KICK, both editions (drums.md); seven held keys leave the waveform in the BLACK (keys.md); the bug hunt since 1.0.1 merged (kl2/bugs, 85 repairs, a test each: custom.md,
  kick-keys.md, seq-song.md and the others; the players' ones in docs/NEXT.md).
- **VERSION 34** (28 Dec 2026): MY KEYS in the public version, an option of GLO › SETUP, OFF to start; TRICKS out of the BLACK (custom.md, first entries); in the BLACK, a white key held on
  EFFECTS and EFFECTS 2 has its effect's picture (keys.md), and KIL quiets the white keys' kick rhythms (kick-keys.md).
- **1.0.0** (26 Dec 2026): VERSION 21's firmware, released on FLEXOR's "publie" (publishing.md, first entry).
- **VERSION 21** (26 Dec 2026): BANGPHS 155 in AMEN05 158's place, TOASPC 175 in UPDOWN 165's, in the public version (breaks.md). The BLACK: the same.
- **VERSION 20** (26 Dec 2026): the BLACK has its drums again, SNARE HAT CLAP, their LABs and MAKE, for SATAN 200 (custom.md, first entry). The public version: the same image but for the build's number.
- **VERSION 19** (26 Dec 2026, FLEXOR: "Je vais dans Setup à droite et de suite ça crash", with a photo of the crash screen): GLO › SETUP crashed at once on an FM-1 with breaks of the player's own, both
  versions, since the line "VERSION ..: 5 BREAKS AND 3 OF YOURS" is there: 46 letters with a TEST's name in a place of 40 (`gl_draw`), so the registers it gives back were spoiled. 1.0.0's name would have
  fitted by one letter. The place now follows the version's name; the line is shorter (", 3 OF YOURS"), 4 px higher, clear of REC MODE's boxes. No test had both a real name and own breaks: tools/san_sc.sh
  builds with a long name and plays tests/custom_break.sh too, which opens SETUP. *Reading the red screen*: vec, pc, emu, dbg, rets; build each version told to FLEXOR and look pc and rets up in its
  objdump: rets must follow a call (here `lcd_data` after `lcd_sync`, pc in the page loop just after the door's draw: the public VERSION 17).
- **VERSION 18** (26 Dec 2026, FLEXOR's dump on a new FM-1): the tutorial's GLO question and reminder out, EDIT plays nothing by itself (ui.md); FX's slots empty as new, tabs FX1 to FX4 (mix-fx.md); X2 X4 TRI while held, REVERSE's arrows without
  their black box (keys.md); TRACKS stay out (seq-song.md).
- **VERSION 17** (26 Dec 2026): the tiles of the lit white keys a little lighter: KICKS (everybody, kick-keys.md), TRICKS (the BLACK, custom.md).
- **VERSION 16** (26 Dec 2026): the BLACK's TRICKS: PLAYS ONCE to start, START BAR END and BREAK END (custom.md). The public version: the same.
- **VERSION 15** (26 Dec 2026): the skin CHOPPAH is AMBER; no CHOPPAH on the screen but at power-on (ui.md).
- **VERSION 14** (26 Dec 2026, begun; FLEXOR is still giving what follows, "on va affiner tout ça tout doucement"): LAYOUT's CHOPPAH out, LOAF in its place, the two layouts as FLEXOR chose them, nothing on SEL + K1-K4 of a new FM-1 (keys.md); OCTAVE, SMASH, LOW CUT
  where ARP's effects had KICK X2, X4, TRI (mix-fx.md). In the BLACK alone, TRICKS on HOME (custom.md).
- **What FLEXOR asked** (23 Dec 2026, 12:42): "Lance une session ultra code qui peut durer longtemps ... prendre des décisions radicales, à couper
  des fonctions qui servent pas à grand chose et à essayer de transformer le firmware pour faire rentrer en fait un moteur de kick plus conséquent
  ... toutes les fonctions qu'il n'y a pas sur la custom, c'est des fonctions que moi je n'utilise pas ... quitte à ce que certaines personnes ne
  soient pas contentes ... orienter certaines personnes qui sont là juste pour le break chopping sur [CHOPPAH] ... globalement, c'est un peu
  brouillon, parce qu'il y a beaucoup d'options ... essayer de trouver des compromis, vraiment faire évoluer, faire une session longue et intense".
  In this order: MOTEUR 2 whole in the public firmware; five built-in breaks at least; room to grow; a firmware less messy, fun from the first
  minute; radical decisions where they are right, each with what it costs the players and what replaces it. Nothing on `loaf` before "publie", nothing
  removed from the public without their yes; dev stays publishable meanwhile.
- **The foundation: MOTEUR 2 whole in the public firmware, nothing removed** (24 Dec 2026): branch `evo/a` (pushed as perso/evo: the draft LOAF BREAKER
  PERSO evo), on dev 5f50097. 577,588 B (3,976 left), 25,404 B of SRAM free. How it fits: LB_KM2 and the second core's chain (app.c `pub_job`: the
  drums, the DUCK, the GAP's break share, the chain's first pass while the first core makes the kick) in the public build too; the stacks at their
  measured need (fm1.toml main_stack 10240, irq_stack 6400, cpu2_stack 2880), two buffers in the SRAM above them (BRK_SPARE); **tools/outline_pass.py**
  (fm1.toml ir_pass, tools/size_pass.py inside it): each cold function from the smallest of four compilations, the instruction sequences that come back
  in cold code kept once (-23 KB); **tools/outline_check.py** proves it at every build (each shared body put back, the image compared with the same
  code sharing nothing); **tools/stack_calls.py** the stacks' static worst with every call counted (fm1-base's own check misses about a hundred calls,
  those inside a conditional block: VINYL BREAK's picture was 140 B from the end of a 6,656 B stack while the build said 1,500): any of the two not
  passing, no package. The same sound as dev: 232 scenarios, FLEXOR's twenty kicks and four minutes of their set sample for sample.
- **Where the three branches stand** (24 Dec 2026, 06:00 UTC, all on dev 90cfe36: the repairs of 23-24 Dec and AUTO GAIN in): `evo/a` 580,212 B with the
  meter below (1,352 left), 25,388 B of SRAM free, 243 scenarios of 243. LB_AG is 0 in its public build: AUTO GAIN goes on there with the next pages
  (kick-menu.md; the room comes from what the design folds). `evo/a-test`: evo/a + SYSTEM › MIDI's METER says "STK a b c" one second in two (bytes the
  main, interrupt and second-core stacks never used since the power-on; on paper never under 3,700 / 3,000 / 1,000) and `crash_history`. For the first
  plays on an FM-1. `evo/b0`: evo/a on the newer fm1-base (866a900 of 23 Dec 2026, felucca-bsp c29b169; irq_stack 7168; an update loader over 20,000 B
  refused), 580,128 B: a second step, after evo/a has lived on an FM-1; the next public firmware is built from it.
- **The CUSTOM BLACK on the new base**: branch perso/evo-black (evo/a-test + the BLACK's switches and seven breaks), the draft LOAF BREAKER PERSO
  evo-black: 564,784 B, 16,780 B left (1,076 on dev), 35,136 B of SRAM free (9,904). FLEXOR's backup of 23 Dec on it and on dev's BLACK: the same samples,
  the twenty kicks and 238 s of a set (every black key of the three layers, patterns, breaks, chain). The one to try on FLEXOR's machines first (over a
  BLACK, the public build's five breaks put splits, white keys and the break picked on other breaks). GK needs patches of its own there (kept with
  perso/custom-gabberkix: GPL).
- The knobs MOTEUR 2 repairs mark the kick from a hand's turn (`kick_src_t.fix`): CLEAN SUB from the moment it leaves 0 alone (24 Dec 2026: a kick that
  used it already jumped 3 to 8 dB at the first detent, and turning back didn't undo it). An older firmware's SAVE keeps everything but the new part.
- Three whole designs of the reorganised public firmware are written (24 Dec 2026), one to be made of them; they agree on: one firmware without
  BEGINNER, EXPERT, the first question or the TUTORIAL, a few hints that erase themselves; one row of tabs a button, SELECT the tabs, SEL + SELECT the
  tempo; four effects and SPACE; one DROP page, one CHAIN; TRACKS and PLAY out; fewer kick parts (what a save uses stays in sight); nothing renumbered,
  every save still played; about 25 KB kept free; a sixth break. Not decided: FLEXOR chooses, on at most eight questions.
- **The specification is written** (24 Dec 2026, 11:20 UTC): one design made of the three (the scratchpad's evo/design/SPEC.md, judged from three seats, attacked
  twice, repaired; to be put into docs/ with the first step that goes to dev). One LOAF BREAKER for everybody: no BEGINNER, EXPERT, question or TUTORIAL,
  six hints that erase themselves; eight buttons, each ONE row of tabs that SELECT walks (37 tabs and 62 pages against EXPERT's 83 and 148; counted on VERSION 10, 25 Dec: 38 tabs, 74 pages with every part a kick, the GENERATOR or a motion brings); the kick's
  seven tabs kept, its 49 pages made 25, what a kick doesn't use waits in PRESET, MORE; a pattern brings its kick, break and BRK SEQ; chains with THEN in
  the place of TRACKS; the first PLAY of a new FM-1 is music with a kick; no saved field moves. Three things sound otherwise and are said by name: a drum
  built in a LAB, a drum with ROOM, a written TRACK. Room at the end: about 26,000 B free (25,600 the aim, 22,500 the floor once the new SUBs are in).
  Two sentences settle what it doesn't: what a finger plays does not move, what a save sounds like does not move; everything else may.
- **Built by steps, each a version FLEXOR can play** (local branch `next` from evo/b0 73f8236 + the start tree; drafts perso/next and perso/next-black, the
  second their BLACK with the new pages): TEST 1 = S1 (the ground, HOME, SEQ, ENV, header, tabs, cards), TEST 2 = S2 (the kick) with the repaired SPLIT
  and the SUBs they keep, TEST 3 = S3 S4 S5 (drums and BREAK, mix, keys), TEST 4 = S6 (a new FM-1), then the site and "publie", or not. Eight questions at
  most, each asked with the TEST where it can be tried, each with a default already built; the drums' LABs and ROOM with TEST 1 (no switch brings them back).
- FLEXOR on the plan (24 Dec 2026): "la façon que j'ai de me balader avec Select et Algorithme [...] dans les menus de kick [...] Select pour les onglets du haut,
  Algorithme pour les onglets du bas, c'est un truc que j'aime bien, donc si on pouvait garder ce genre de navigation et un truc logique et uniforme partout, ce
  serait bien". The plan's rule 8: SELECT what is on top, ALGORITHM what is under it, one drawing of the lower row for every page that has parts; the break only
  where there is no lower row.
- **Faster** (24 Dec 2026, FLEXOR: "En échange de plus de tokens serait il possible d'accélérer le processus ?"): since 16:18 UTC the ground's check, HOME, SEQ, what
  every page has and ENV are built at once, each in its own tree (tag `next-ground`, 931ca9c, is where all of them start), then merged, attacked, played by three
  strangers: TEST 1. The kick (S2) starts as soon as those five are done, without waiting for TEST 1.
- **S1a, the ground, is done** (931ca9c): the shared tables of pages, doors and probes (ui/page.h, page.c), words.c, factory.c, brkpage.c, lb_layout.h; 242 scenarios:
  125 pass, 117 are known to change with the pages, none is a new failure; FM-1 551,024 B, SRAM 34,960 B free. Nothing sounds otherwise.
- What FLEXOR found by hearing the kicks bare (kick-sound.md, "judged twice") goes into the kick's pages (S2) and the keys (S5): the stages off and on under the
  hand, all at once too; the new FM-1's kicks chosen bare and dressed.
- FLEXOR on how it goes from here (24 Dec 2026, 16:46 UTC): "Le but, ça va être de plus trop prompter et d'attendre que tu aies un résultat, de faire des tests
  et avant que j'ai un truc sous la main et que je puisse essayer, on va pas forcément pousser plus de trucs. [...] Le but, ça va être d'aller vers les tests
  machines le plus relativement rapidement possible. Et ensuite, on verra pour les étapes d'après". So: nothing new is started or pushed meanwhile but
  what brings a version to install; questions wait for the version that lets them be tried.
- **Branch `next`** (24 Dec 2026; nothing pushed): the next LOAF BREAKER being built, one design made of those three, on evo/b0 (73f8236). Its first
  commit is their merge: one row of tabs a button, four effects and SPACE, one DROP page, the drums' LABs and ROOM out, the sixth break (SATAN 200, its
  number after the player's own breaks: nobody's move). Then, before any page moves: the CI's lists as files (publishing.md), main.c and track.c cut
  into files, the simulator starting as the FM-1 does, the defaults 0.9.138's again with a new FM-1's written over them, R KILL for everybody (ui.md,
  kick-keys.md). app/lb_layout.h: what left the pages, a switch a line.
- **The ground of `next` is done** (24 Dec 2026): MOTION's engine back (its tabs where a motion is, knobs-motion.md),
  the TUTORIAL, the first question and the modes out with six hints in their place, a new FM-1's things in ui/factory.c a function an object, every text
  of the new screen in ui/words.c, and **the interface the pages are built on: a line of ROW[] and a door a page** (ui.md, page.h's head): with the doors
  empty the machine is the same, line for line and picture for picture. From there the steps don't open one another's files: HOME, SEQ, then ENV
  and the header; EDIT's kick; the drums and BREAK; FX and LFO; HOME's SPLIT and CHAOS, ARP, GLO; a new FM-1 last. What falls meanwhile is
  tests/ci_falls.txt, a line a fall and the step that repairs it: 117 of the 242 scenarios here, each one's log read: a page that moved or went, none a
  function broken. A scenario "to drop" leaves with its function; what it checks of a save goes into `oldsave` first. What the older walk was: `git show
  73f8236:tests/scenarios/NAME.txt` (a `go TAB` in polybar and hometabs stands where SELECT turned a bar or the tempo).
- Its room, on the FM-1's build: 540,392 B at the start, 551,424 now (30,140 left); 34,960 B of SRAM free; the main stack 6,216 of 10,240 B with every
  call counted, the interrupt's 5,608 of 7,168, the second core's 1,592 of 2,624. MOTION is 4,200 of the 10,600, the doors 6,550 where 2,500 were counted
  (their 21 structs 1,680, the three tables 918, BREAK's page 820, the places that ask them 1,250, page.c 1,300). About 1,000 come back when the code of
  before goes (AT[], the two lists of cards; the branches by ui.page themselves come on top): until then each step says its size against what the plan gave it.
  Tried in a copy: every one of the 21 doors filled with today's own functions (`home_turn`, `kick_knob_turn`, `track_turn` ..), the FM-1 builds, its
  main stack is the same 6,216 B and no call goes round; 850 B for the forty small functions between.
- What an owner of 0.9.137 or 0.9.138 gets on it, measured in the simulator (24 Dec 2026): random evenings SAVEd there, opened and SAVEd here, hold the
  same bytes but PITCH (0 at every start), the save's mark, WHAT'S NEW seen and AUTO GAIN's tag; ten seconds of PLAY are the same samples, but for a drum
  made in a LAB or with ROOM (0.9.138 with those two silenced plays it sample for sample as here); the player's own breaks keep their numbers.
  FLEXOR's BLACK save: its twenty kicks, 22 gestures and 6 mixes the same samples (C1, the chain, is one detent left of P1 instead of eight: the wheel
  skips what is empty), and put back into today's BLACK after two SAVEs here, all twenty again.
- **The ground checked by somebody who hadn't written it** (24 Dec 2026): every function, table and struct held against the merge's (71 blocks gone, 362 new,
  132 changed, all read), PERFORM written as a door in home.c alone with main.c closed (17 pictures the same). Six repairs: a filled door drawn at its
  line's rate; a white key it took let go for it everywhere; the Studio's asks for a drum that wait; EFFECTS' keys not answered behind its door
  (tests/doors_alone.sh); the door looked up once a pass; the press that ends RESET ALL's screen. Nine more saves of 0.9.137 (five random evenings, a motion,
  a track, the LABs with ROOM), opened and SAVEd here, then taken back to 0.9.137: the same samples there, nine of nine. The merge's simulator had shown
  other values than 0.9.138 (SUB DECAY 614 MS for 578, the snares' last bit): here they are 0.9.138's again.
- **HOME's three first pages on their doors** (24 Dec 2026, step S1b, branch `next-s1b`): PERFORM (ui/home.c), KICKS (ui/kkeys.c), BRK SEQ (ui/global.c); SPLIT and
  CHAOS are S5's. What changed for a hand is in kick-keys.md and brkseq-chaos.md; what a hand has where it was: every knob but BRK SEQ's K4 (LOAD and COPY
  went, CLEAR stayed), the white and the black keys, PRESETS and ALGORITHM. What moved: SELECT is the tabs (the tempo with SEL), SEL + HOME the other view.
  1.3 KB of the FM-1's room for the three with the old branches out of main.c, 32 B of SRAM; the stacks the same.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: THE BREAK's flag is saved in a spare bit for the power-on on a pattern that says
  SAME; on THE BREAK and on an empty BP a knob with no step to work on waits instead of writing something; LATCH waits on CHAIN; MIX's white keys do nothing;
  the BSQ key on THE BREAK gives the BP of before for as long as one doesn't press it again.
  0.9.138 opens a save with THE BREAK as SAME, a SAVE there keeps the byte, and here it is THE BREAK again (measured both ways).
  Seen and left: with the FM-1 stopped a new FM-1's PERFORM is black until something plays (WAVEFORM, `bk[BK_VIEW]` 0), where the slices would show
  what the page is for (S6: the slices, `fact_rest`); KICKS while KICK KEYS is OFF has its numbers nearly out of sight, as before.
- **SEQ on its doors** (24 Dec 2026, step S1c, branch `next-s1c`): PATTERN, a whole pattern on one page with what it brings (its kick, its break, its BRK SEQ),
  and KICK KEYS. All of it is in seq-song.md's first entry and kick-keys.md's; the plan's 2.3 word for word but for what follows.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: a held step's settings and a paste write their own bar, only steps go on to the
  next bars; a pattern that has only a kick or a break of its own counts as written on PRESETS' wheel; RESET on KICK KEYS can be taken back too; step by
  step, the writing starts from the step in hand, not from step 1; the P row has no copy of its own (the screen says SEL + SEQ). A name for a pattern
  (the plan's "P3 ROTTERDAM") is kept nowhere yet: the P row says P3 and what it brings. On the CUSTOMs, where the kick is the one drum, PATTERN shows its four
  bars, a line each, in the three other drums' place.
  On the CUSTOM BLACK, REC tapped never records (their REC MODE), so the break step by step couldn't be reached there: since TEST 2 REC does it on a break's row, stopped.
- **ENV on its doors, and what a pattern, a drop, a chain bring** (24 Dec 2026, step S1e, branch `next-s1e`): DROP in three parts, CHAIN with C1-C8 then B1-B8 (ui/track.c);
  a drop that lands on something, a pattern picked in a build, a hand's pick that stays (ui/scene.c, seq-song.md); the chain picked kept by SAVE; the sixth break's
  number (`un_fix`, midi-saves.md); a new FM-1's P1 with KICK 1 (KICK 14 since S2) on every beat of its two bars and that kick its own (ui/factory.c `fact_scenes`: the stand-in for S6's
  eight tracks; PLAY is heard from the first press). Every value has the byte it had; what a hand finds elsewhere: BUILD BRK's two knobs are BUILD's K3 in one (PLAYS ON,
  ROLLS, ROLLS 1/2, ROLLS 1/4), PRESETS is DROP 1-8 (CRASH and BUILD KICK are cards), DROP BANK's K2-K4 are the parts' own.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: with BARS NONE the four of SOUND wait too, the RISER and the SWEEP having no build to
  rise in; a pattern counts as written with a kick, a break or a BRK SEQ pattern of its own, without a step; a chain kept that can't play any more is forgotten only
  when another is picked; YOUR TRACKS WERE SONGS is said once for ever, not at each power-on.
- **What every page has** (24 Dec 2026, step S1d, branch `next-s1d`): the frame the pages stand in. The tabs, the lower row (one drawing for the machine), the four cards and those that wait, the header's
  name and sentence, SEL's and REC's cards and their one rule, a button pressed again, SEL + FX, a key held over a page that goes on, a PLAY that says why, what is turned is heard, another
  version's save said. All of it is in ui.md's first entry, keys.md's and midi-saves.md's. FLEXOR's rule of 24 Dec (SELECT on top, ALGORITHM under it) is proved on the thirty-eight tabs by
  the scenario `stage`: what ALGORITHM moved is what the lower row, the row or the line lit says.
  Found by the old walks and by looking, repaired: FX2 of the KICK out of ALGORITHM's reach, SEL + PRESETS there the pattern where it is the kick, SEL + REC there a layer's effect instead of the
  slot's; SEL's card opened over REC's; an empty frame where a knob has nothing to do.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: on SYNC, ALGORITHM and PRESETS keep turning the notes' channel and NOTES IN until S5 gives them K3; PRESETS does nothing on SETUP, so 2ND CORE
  has no knob any more nor its line there (on the CUSTOMs MORE's SYSTEM takes it, S2; in the public RESET's KEYS AND KNOBS puts it back on, S5: until then a save that has it off keeps it off); ROLL VIEW's card
  is out of SCREEN, METER's of SYNC (the CUSTOMs' SYSTEM too), KICK EQ's of SETUP: they turned nothing any more; a knob without a card turns nothing on today's pages too; SEL and REC held longer than a tap open no card.
  Thirty-two scenarios of functions that are gone went with them (what they checked of a save is in `oldsave`), forty-four were walked again, seven are new.
  Left for the pages to come: the KICK's own chips and SEL + REC's sentence on its parts (S2), LAYOUT reading LOAF so that KEYS: THE BREAK / THE KICK say so (S5), KEYS without
  its two accepted texts (S5); `as_fam_turn`, `hk_fam_turn` (assign.c) are no longer called; LB_BORROW's code waits for S8.
- **S1 IS WHOLE: the two versions of TEST 1** (24 Dec 2026, 19:00 UTC, step merge1). Branch `next`, local tag `next-test1a`: the public one. Branch `next-black`: that tree and one commit, `python3
  tools/custom_commit.py BLACK SPLASH SFX VINYL STUDIO` (the BLACK's seven breaks, TOASPC 175's samples in), made again on every new `next`, never put on perso/custom-black. Nothing is pushed. The four entries above say
  what each part changed; this one, what they are together, for whoever comes next.
  - *The machine now*: eight buttons, one row of tabs each, forty-three tabs (ui/page.c `ROW[]`): HOME: PERFORM KICKS SPLIT BRK SEQ CHAOS (ROLLS in VERSION 11 alone). SEQ since VERSION 12: PATTERN KICK SNARE HAT CLAP BREAK KICK KEYS. EDIT: the kick's PRESET ATTACK BODY TAIL DIST EQ FX, then SNARE HAT CLAP, then BREAK. SEQ:
    PATTERN, KICK KEYS. ENV: DROP, CHAIN. FX: the four effects by their names, SPACE. LFO: LEVELS BRK MIX DUCK CROSS MASTER. ARP: EFFECTS KEYS KNOBS, MOTION where one is recorded. GLO: SYNC SETUP SCREEN RESET.
    PERFORM, KICKS, BRK SEQ, PATTERN, KICK KEYS, DROP, CHAIN and EDIT's BREAK are the plan's pages, each behind its door. The others have the new frame (tabs, lower row, header, cards) round today's page, whose old
    branches answer as long as its door is empty: the KICK is S2's, the drums S3's, FX and LFO S4's, SPLIT CHAOS ARP GLO S5's, a new FM-1 S6's.
  - *Who has a say on what plays* (ui/scene.c): the hand first, then the drop's AFTER, then the pattern's own; it is one order for the kick, the break and BRK SEQ, in a build, in a chain and out of them. What is asked and not
    in yet is in the header, amber; a pattern picked says what it brings, once (seq.c `pat_said`; found and mended at the merge: stopped, the kick's and the break's names covered the pattern's, and PASTED, UNDO, CHAIN).
  - *RESET, EVERYTHING is a new FM-1*, byte for byte (compared save against save over FLEXOR's of 23 Dec; mended at the merge: KICK KEYS' mode and banks, FLEXOR LAYOUT's RISE and CHOP keys, KICK 15's SYNTH stayed: ui.md).
  - *GLO, SCREEN* (mended at the merge) names its eight effects, each with the number of its white key, lit when on (global.c, in `sfx_cards`' place: +364 B, scenario effects): their pictures left with the start tree and the page's middle was black. S5's page
    (SKIN, WAVES, ZOOM, EFFECT, a small page in that skin) takes its place.
  - *A save*: no field moved, none reads otherwise. New meanings, in spare places alone, which 0.9.138 ignores and keeps: set2.chp (the chain picked; `UN_SIX`; the word on TRACKS said), set2.pbp 0xFF and pl_off bit 1 (THE BREAK),
    steps.dm[][11] bit 2 (NEXT never into silence). What sounds otherwise than 0.9.138: a drum made in a LAB, a drum with ROOM, a written TRACK. Nothing else (on a BLACK of before 24 Dec, a kick on the SUB called SPLIT too: repaired on dev, with the five new SUBs).
  - *Room*, the FM-1's builds: public 553,512 B of 581,564, 32,912 B of SRAM free; BLACK 553,600 B, 34,016 B free (1,076 and 9,904 on the BLACK of 23 Dec). Main stack 6,148 B of 10,240 at most with every call counted, interrupts 5,652 of 7,168, the
    second core 1,592 of 2,624. The plan's sum for the end of S1, dev's five SUBs added, is 554,508: 996 B under it.
  - *Proved*, in the simulator: the whole table of the plan (engine; 232 scenarios, 31 of them falling, each for a page a later step makes: tests/ci_falls.txt; the site's tests; every text of the thirty-eight tabs in its box; five owners'
    evenings of 0.9.137 opened, SAVEd and played, the same samples; sanitizers; two evenings of ten minutes at random), then on the BLACK FLEXOR's save of 23 Dec and the one with the twelve kicks, there and back: the same samples, kick by kick, gesture by gesture.
  - *Crossings to play again after a merge*, where two parts meet: a chain kept by SAVE whose first pattern has its own kick, break and THE BREAK, at the power-on; the kick, the break, the BRK SEQ and the pattern all picked in one build; a pattern
    copied whole onto another group, undone, redone, SAVEd. All three hold.
  - *Asked of FLEXOR with TEST 1*, one at a time, when they have it in hand: the drums' LABs and ROOM (no switch brings them back: before S3 is merged); MOTION shown only where one is; TRACKS gone into chains; and on the BLACK, where REC tapped never
    records ("REC alone nothing", 27 Nov), the break written a step at a time with the white keys, today's SEQ › STEP, which had no way in there (since TEST 2: REC on a break's row, stopped).
  - *Not finished, on purpose*: some of the older pages have no way in, what was saved there playing: the kick's LEVEL (AUTO GAIN, THIS KICK) and, on the CUSTOMs, CPU (HQ 2X), METER, 2ND CORE until S2; LFO's ROUTING and FILTERS until S4; CHAOS+, SHRED's (the
    SHR key held has its knobs), the GENERATOR's, SPLIT+, DISPLAY, LIGHTS, SCREEN SET until S5; WHAT'S NEW said the older version's news until S6; RESET's list still draws TRACK, which its wheel jumps over (S5: eight lines); a new FM-1's PERFORM was black until PLAY (the slices since S6); SPEAKER's knob is still on LFO, MASTER, and the header sends there (words.c `MU_SPK`; S5
    takes both to GLO, SETUP); some pictures of the kick's section of the manual are the older pages' (S2); the site's README and
    Studio speak of the older map (S9a); LANE's and FULL's pictures, `as_fam_turn`, `hk_fam_turn`, LB_BORROW's code wait for the last commit of S6, or S8; `sfx_cards` (global.c), which nothing calls since the start tree, goes with S5's SCREEN.
  - *Before this goes to dev*: the plan (SPEC.md) and the checkers that live beside the repository only (the acceptance in one command, FLEXOR's backup there and back, the five owners, the random tests of SEQ against small models, every card turned both
    ways) go in with it; CLAUDE.md's line on scenarios should name tests/ci_list.txt, no longer loaf.yml's list.
- **TEST 1B: TEST 1 played by three, and repaired** (24 Dec 2026, step last1; local tag `next-test1`; docs/TEST_NO says 1B, the number FLEXOR is told). The same gestures as TEST 1: nothing a hand had learnt
  there moved but HOME, SPLIT's K1. Somebody who plays FLEXOR's evenings (branch next-p1), a stranger with a new FM-1 (next-p2) and an owner of 0.9.137 (next-p3) played it for ten minutes to an hour each, repaired
  what fell, and each repair was read against the plan before it was taken; none was refused, for none changes what the plan decided. What was found is in seq-song.md (chains that bring each pattern's own break with it,
  THEN's STOP and DROP, a hand's break on a chain, PRESETS turned fast and what it stops at, SAVE's light, the break's name in a build, a new FM-1's P2), brkseq-chaos.md (the SHR key held), ui.md (hints, meter, the
  16 squares, EDIT's BODY MACRO and DIST WT that had no knob) and breaks.md (SPLIT).
  - *Moved since TEST 1*: HOME, SPLIT K1 is SPLIT, OFF or ON, as on every version before it (TEST 1 had BREAK TIME there, which REC + SELECT turns) and K2 reaches every break; the SHR key held is FILL, EVERY, LANDS.
  - *Texts* (last1): SEL + SAVE a second time says REDO (seq.c `undo_say`, `undo_re`); SEL + REC names every bar it empties (KICK 1-64); C2 1 PATTERN; the chain being written keeps a readable name; PERFORM's bar and beat on black.
  - *Decided where the plan is silent*: a break turned by hand on a chain plays for one pattern, the one it comes in with, and the next brings its own; without a chain, a break then a pattern in the same loop: the
    pattern's own, a pattern then a break: that break; a chain picked while its first pattern is in hand doesn't bring that pattern's kick and break back over what the hand turned (they come at its next round); a drop
    asked too late for its build in a chain waits for the next round, never without its build; a drop by hand on its way when THEN STOP comes lands first, and STOP is at the end after it.
  - *A save of TEST 1 opened on 1B*: the same state, 24 s of PLAY the same samples, and a SAVE on each writes the same megabyte of flash, byte for byte.
  - *Room*, the FM-1's builds: public 555,576 B of 581,564, 32,896 B of SRAM free; BLACK 557,724 B, 34,000 B free. Main stack 6,240 B of 10,240 at most with every call counted, interrupts 5,652 of 7,168, the second core 1,592 of 2,624 (the public
    one, the larger of the two). 1,068 B over the plan's sum for the end of S1 (554,508): MACRO's and WT's pages, that the plan counts with S2 (816 B), are in, for two pages were dead without them, and the repairs are the rest.
  - *What it costs to play* (callgrind, instructions, FLEXOR's save of 23 Dec on today's BLACK and on this one): a block of sound 468k and 474k at the mean, 524k and 530k at the worst (a drop), +1.2 %; a frame of PERFORM 1,299k and 716k at the worst.
  - *Proved*, in the simulator: the whole table of the plan on the tip (244 scenarios, 31 of them falling, each for a page a later step makes; every text of the thirty-eight tabs in its box; the site's tests; five owners' evenings; sanitizers; two evenings
    of ten minutes at random); FLEXOR's two backups on the BLACK there and back, kick by kick, gesture by gesture, the same samples; two sets of ten minutes with their hands; a chain whose patterns bring their own kicks and breaks on an outside
    MIDI clock, 43 s without a hole. Nothing of it on an FM-1.
  - *Left to the plan's owner* (test1.md, proposals): the undo doesn't take a BRK SEQ pattern's paste back; HOME held + PLAY is called RESET as the page that wipes is; BRK SEQ's name in the header by two letters; nothing counts down to a drop asked in a chain.
- **The KICK on its door** (24 Dec 2026, step S2a, branch `next-s2a`, the makers' `next-s2b` merged in): the whole of kick-menu.md's first entry; the makers' (OWN, MAKE, LEVEL, the twenty kicks of
  a new FM-1) in the next ones and in kick-sound.md.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: an EQ's SEL + REC flattens the band's DB and keeps its FREQ and Q; a layer's effect waits for its layer; a stage turned off
  keeps its chip until one leaves the page; a stage held off by a key comes back by any knob of its own page, from the value it had, and until then its cards show what comes back; the short name of
  its key says it whichever hand did it; the length of picture somebody has set (their 750 MS) stays, "the part edited" doesn't; a TYPE the wheel no longer offers (WRECK's SUB OCT, RING, BIAS, the
  first GABBER) is shown by its name and found again past the wheel's end; SYSTEM's ON is to the right; the CPU page's GO TO is gone, METER and 2ND CORE are a setting of MORE after SYSTEM (CUSTOMs).
  Left, on purpose: the README and the site's start page still tell the menu of before (S9a); the knobs' functions (selk.c SK_NAME, SK_SHORT, SKN_NAME, pads.c PK_NAME) still say D+ DRIVE,
  D+ TYPE, D+ SCRCH, GLUE where the kick's cards say GAIN, TYPE, SCREECH, LAST (words.c `WORD_NEW` is the memo: S5a); main.c's branches of the old KICK menu, never reached now, wait for the last commit of S6.
- **TEST 2: the KICK's pages, and its engine mended** (24 Dec 2026, step merge2; local tag `next-test2a`; docs/TEST_NO says 2). Branch `next`: TEST 1B, then next-s2a (step S2, the KICK on its door; next-s2b, the makers, in it),
  then next-s7 (step S7, the engine's repairs), two merges; what they made is kick-menu.md's first entries and kick-sound.md's. Branch `next-black`: that tree and one commit, `python3 tools/custom_commit.py BLACK SPLASH SFX VINYL STUDIO`.
  Nothing pushed. The steps after it (S3 the drums and the BREAK's page, S4 the mix, S5 the keys and the machine) begin from that tag.
  - *REC tapped on the CUSTOMs* starts the break written step by step, where it is written: SEQ's bars, a BREAK row in hand, stopped (main.c `step_row`, `step_entry`; seq-song.md, keys.md; FLEXOR's function of 29 Nov had no way in
    there since TEST 1, REC alone doing nothing by their own wish of 27 Nov). The foot says it once, as such a row comes in hand: REC: STEP BY STEP. A tap, PLAY, another row or another page ends it. Everywhere else REC tapped is its card.
    On both builds the last black key is a REST while the writing goes on, unless SEL or REC is held: then their layer's function.
  - *Mended as the two came together*: the PUNCH's DRIVE on a kick in MODE CLEAN said CLEAN SETS IT and is heard (kickpage.c `kp_wait`; FLEXOR's KICK 9 and 12); `kick_pic_start` asks only for what it reads. Scenario editparts went: kickpages, stagekick
    and stageoff do its work.
  - *Looked for where S2 and S7 meet*: the nine kicks a new FM-1 gets from MAKE move by 0.08 LU at most under the mended engine and stay as far from one another; every setting of 42 kicks (FLEXOR's twenty, the twelve, the second series, the
    built-in ones) is on a card or in MORE; every card of KICK 8, 12 and 16 turned both ways says the truth (333 of them); a chain whose patterns bring KICK 12 and KICK 16 while PRESET is turned: each keeps its own OWN, to the
    last byte; LEVEL listens stopped, gives the kick in hand back at PLAY and goes on at the next stop; the KICK's pages open or not, a chain plays the same samples.
  - *Known, and left there*: PLAY pressed while LEVEL listens in silence: the first hit begins on the last sample of the kick that wasn't heard (6 ms, -13 dBFS at most), as in 0.9.138 (mended the next day, below).
  - *Room*, the FM-1's builds: public 558,048 B of 581,564 (23,516 free), 33,504 B of SRAM free; BLACK 560,800 B (20,764 free), 34,576 B of SRAM free. Main stack 6,080 B of 10,240 at most with every call counted, interrupts 5,648 of 7,168, the second core
    1,592 of 2,624 (the public one, the larger of the two). Since TEST 1B: S2 2,372 B (its line in the plan 2,400, 816 of which 1B had: 788 over, most of it what is off said on every part of the kick), S7 180 (600), REC on the
    CUSTOMs 12, `kick_pic_start` 92 less. The plan's sum here, S7's lines counted, is 557,508 B: 540 over. What S3 to S6 are to add and S6's last commit to take out (4,200 and 2,500 B) would leave 21,800 B free, 700 under the plan's floor of 22,500:
    each step under its line, and that commit past its 2,500 (the plan says 2,500 to 4,000).
  - *Proved*, in the simulator: the whole table of the plan on the tip (engine; 255 scenarios, 25 of them falling, each for a page a later step makes; every text of the thirty-eight tabs in its box; the site's tests; the owners' evenings; sanitizers on
    both builds; two evenings of random play); the CUSTOM BLACK's 24 scenarios and its texts; FLEXOR's save of 23 Dec and the one with the twelve kicks, there and back: the same samples as the BLACK of today with S7's repairs alone; a save made on TEST 1B,
    byte for byte; ten minutes of a set with their hands beside that same BLACK: apart only while the script's hand turns K1 on DIST's first part (DISTO there, DRIVE here); ten more, without a hole.
  - *What the next steps owe the KICK*: S5a, the knobs' and keys' names that say otherwise than its cards (selk.c SK_NAME SK_SHORT SKN_NAME, pads.c PK_NAME, common.c: DARK RAW, D+ DRIVE, D+ TYPE, D+ SCRCH, GLUE, SUB SPLIT, HARMONICS; words.c
    `WORD_NEW`); S5b, RESET's THIS KICK is `fact_kick(set.kslot)`, ALL KICKS `fact_kicks()` then the kick that played; S6, WHAT'S NEW: SCREAM turned from 12 or less, D+ TAIL and CLEAN SUB turned for the first time on a kick sound otherwise than on 0.9.137
    from that turn, P1's and P7's kicks (all of it done, 25 Dec: P7's is GRIT + HARD), then the old KICK menu's branches in main.c and its eight marked functions out (S6b); S9a, README, start.html and editor_opts.js tell the menu of before.
  - *After any change of the kick's sound*: the two simulators the shared acceptance compares with (beside the repository, tools/hosts: 0.9.138 and the BLACK with S7's repairs alone) are to be made again, factkicks run again, and the nine kicks measured.
- **The next LOAF BREAKER runs on a real FM-1** (FLEXOR, the evening of 24 Dec 2026: "Mes 40 minutes c'était sur le cadre vert, le nouveau loaf breaker", TEST 1B's BLACK, the first card of the atelier): the newer fm1-base, the
  stacks at their measured need, the update loader built again and the two cores hold there. Of its kicks: "c'est très bien en terme de diversité de kick y'a encore des choses a creuser mais on va dans la bonne direction"; of the pictures
  of the kick's menu, shown the same night: "Ok c'est super on continue comme ça et la 1.0 sortira bien assez tôt".
- **TEST 2 played by three, and mended** (25 Dec 2026, step last2; local tags `next-test2`, `next-test2-black`; docs/TEST_NO says 2 still: FLEXOR hadn't had it). As its owner of 0.9.137 (next-p3), as FLEXOR making kicks (next-p1), as somebody who had
  never seen it (next-p2): twenty-seven commits, every one read again and taken, none changes what the plan decided. What a player would have met:
  - *A stage turned to 0 stays on the screen* (GRIT, STACK, DRIVE ENV, TOK, WAVE): `pg_press` is out. PLAY, a key or SAVE to hear the kick without it had put the tab's first part under the hand, and the knob turned back moved the SUB's
    LEVEL: the plan's "goes at the next press" is to be read "goes when it is left" (SELECT, ALGORITHM, a page's button). The parts S5b adds (GENERATOR, MOTION's tab) have the rule by it.
  - *What a save has past a knob's end is found again* (`k2_end`): the nine knobs MOTEUR 2 shortened, SCREAM and SCREECH.
  - *What the screen says*: bars that were empty on TAIL, END, STACK, bars from the middle; FX1 and FX2 draw their effect; LEVEL keeps the name and the figures of the kick in hand while it listens to the others; SEL's card says PASTE ON THIS KICK while a copy waits;
    an effect switched off on 0.9.138 is named and can be woken; a card that did nothing over an 808 PUNCH at 100 % is dim; MORE's words come at once, SYSTEM and METER are always its last two.
  - *Mended in this step*: the kick struck over LEVEL's silent listening is a first one (`kick_gone`: kick-menu.md, AUTO GAIN; the ear lets it go); LEVEL listens to nothing while SEL, REC, a key or a card is in hand (their four figures
    were the heard kick's, another one each 0.7 s); SEL + ARP a moment after a tap of SEL: its card came over the kick just copied (`pg_sel`). Each has its scenario (agsilent, kickcopy), which falls on TEST 2a.
    And one that this step made and the acceptance caught: LEVEL's clock was even where `input`'s is odd, a key held on its page was mute on every even millisecond, never in the plain simulator (tools/san_sc.sh; kick-menu.md).
    **A time read with `plat_ms()` alone is never compared with one kept `| 1u`**: the whole app was gone through, nothing else decides by one.
  - *The proof itself*: the shared tools that compare a set (abl/set.py, mix.py, beside the repository) played each black key one too far to the right: KIL was R8, TRI never came. Played again right: the same samples, 22 acts of 22 and 6
    sets of 6. Scenario autogain's bounds for KICK 4 were one build's luck: a hearing in silence says 81 to 84 half dB, 83 as it plays (thirty-two hearings).
  - *Room*, the FM-1's builds: public 559,220 B (22,344 free), 33,424 B of SRAM free; BLACK 562,116 B (19,448 free), 34,480 B of SRAM free; stacks 6,088 / 5,648 / 1,592 B at most of 10,240 / 7,168 / 2,624.
    1,172 B more than TEST 2a: about 960 of the players' repairs, 210 of this step's. The image is 1,712 B over the plan's sum at this step; with what S3 to S6 are to add and S6's last commit to take out 20,600 B would be left, 1,900
    under the plan's floor (the LABs' and the ROOM's sound, in until FLEXOR says, not counted). That commit has to find them: the old KICK menu's branches in main.c first.
  - *Proofs* (the simulator): the whole of 11.3 on 9a5904bd: 257 scenarios, 25 known falls (S3 S4 S5 S6), the same lines as on the players' trees; the CUSTOM BLACK's 26; both of FLEXOR's saves there and back; the sanitizers with the even
    milliseconds on all of it and on twenty minutes of random play: nothing, no new fall. Beside it: a save of TEST 1B byte for byte; ten minutes of a set with FLEXOR's hands, the same samples as TEST 2a's BLACK, and on even milliseconds
    every value read on the way the same; LEVEL's listening cut by thirty-nine gestures, the kick in hand each time.
- **The DRUMS and the BREAK's page on their doors** (25 Dec 2026, step S3, branch `next-s3`, on next-test2a with next-s5b merged in for SPLIT's CHANGE): SNARE HAT CLAP, two parts each, OWN on SOUND's
  wheel, ten KITS as loud as one another, the Studio's old part numbers right again (drums.md's first entries); EDIT, BREAK whole (breaks.md's last). What it decided, the plan silent:
  - *PRESETS is the KIT, whole*: a save whose three drums stand on three numbers comes together at the wheel's first detent, on the next number of the drum shown. One drum's memory alone: the Studio's SEQ.
  - *OWN* sits at the wheel's left end, and the wheel stops at its two ends (the kick's PRESET does); it is forgotten with the page, with the memory, with a paste. A sound picked takes the memory's LAB away, as on 0.9.138; OWN brings it back.
  - *The LABs and ROOM*: the plan (5.1) lets their sound go, a drum of a LAB on its base sound, one with ROOM dry. FLEXOR hasn't said yes: their sound is back, and the screen says PLAYS AS BEFORE. lb_layout.h: `LAY_NO_LAB`, `LAY_NO_ROOM` at 1 take
    it out (one line each), `LAY_NO_LABPG` at 0 brings their pages, MAKE's and the old SPACE's back (ui/perclab.c, 0.9.138's functions word for word: parts after SHAPE; built and looked at, not in the CI's lists).
    WHAT'S NEW's two lines for a save with such drums (words.c `NEWS_SAVE`: A LAB DRUM PLAYS ITS BASE SOUND, DRUMS WITH ROOM ARE DRY NOW) are in a build, and shown, with those two at 1 only.
  - *Next to somebody's lines*: main.c's `knob_value` has a drums' branch no page reaches, and `perc_cards()` is empty: S6's last commit takes both (they touch lines S4 takes out). `next-s4` and this branch meet in the manual, the control map and
    tools/site_shots.sh: both sides' lines, each for its own pages.
- **TEST 3: every page of the plan stands, but a new FM-1's first start** (25 Dec 2026, step merge3; local tags `next-test3a`, `next-test3a-black`; docs/TEST_NO says 3). Branch `next`: TEST 2, then four merges, in this order: next-s4 (THE MIX),
  next-s5b (THE MACHINE), next-s5a (ARP AND THE KEYS), next-s3 (THE DRUMS, EDIT's BREAK), then this step's repairs. Branch `next-black`: that tree and one commit, `python3 tools/custom_commit.py BLACK SPLASH SFX VINYL STUDIO`. Nothing pushed. S6
  begins from `next-test3a`. Where each is told: S4 mix-fx.md's first three entries; S5b ui.md (GLO, RESET), brkseq-chaos.md (CHAOS), breaks.md (SPLIT); S5a keys.md (KEYS, a key held, a key that does nothing), knobs-motion.md; S3 drums.md, breaks.md
  (EDIT, BREAK) and the entry above.
  - *The machine now*: twenty-one doors, all filled (ui/page.c `DOOR[]`; `sh tests/doors_alone.sh`), thirty-eight tabs (thirty-seven until a motion is recorded: MOTION alone still draws 0.9.138's two pages, behind its door). What a door doesn't show,
    a save still plays: RATIO, COMP's and DUCK's ATTACK, KICK SWITCH, the drums' THRU, SPLIT's level of B, the screen effects' AMOUNT KICK DROP LENGTH, the strip's GREY, the LABs and the ROOM of a drum, **MORE, MOD and COMP's three bands** (these
    three S9a's: the Studio takes them, or a part of the effect's page).
  - *What a hand of 0.9.138 finds changed*, to say whenever a TEST goes out: the CHS key writes nothing (it wrote CHAOS 40 when nothing was set); the key layout CUSTOM is called YOURS; FX held with the ARP key is gone, what it takes is EFFECTS'
    TAKES; KNOBS' ready styles and PRESET 1-4 are out; BRK MIX's levels wait for WHEN on its page, while the BMX key held turns them; the eight keys off KEYS' grid (HRM SCK D+ DEN PNC GRT HIT SUB) stay on a key that has one.
  - *Mended where two of them meet* (this step). **KIL held with its LINK TO on a slot whose effect this version hasn't** (another version's save; S4's EMPTY, S5a's `kil_link_text`): the name was read past the table, the simulator crashed (pads.c,
    held.c: `fx_ty`, as every other reader; scenario bkheld, `fxold 1 73`). **One name for one thing**: BRK MIX on its page, its key, its foot and the Studio (it was BREAK MIX on the key), COMP wherever the compressor of three bands is (it was MB
    COMP in the kick's FX1 and FX2). The four steps' pages told once in NEXT.md, the manual, the control map and the PRD (four lines were said twice, two said otherwise).
  - *Looked for and good*: every conflict of the four merges read again beside its two sides; RESET's seven things put back what the other three steps save (SPACE, the layout's two effects put aside, the kits: reset.c `rw_item`); SEL's and REC's card
    on the thirty-seven tabs; three skins on the new pages; FLEXOR's save on the BLACK, every tab and part, every black key held, stopped and playing; eighty-two saves with 60 to 2,000 bytes of their eight objects spoiled at random, then every page
    walked, every knob turned under the sanitizers: no crash (a float spoiled can overflow the cast that writes its digits, as on 0.9.138).
  - *Room* (the FM-1's builds): public **563,944 B** of 581,564 (17,620 free), SRAM 30,040 B free (3,072 kept), main stack 5,952 of 10,240, interrupts 5,652 of 7,168, second core 1,596 of 2,624; BLACK **558,064 B** (23,500 free), 33,584, 5,988,
    5,628, 1,500. By merge, each built: S4 -344 (its line of the plan's section 10: +200), S5b -1,956 and S5a -832 (S5: +2,150), S3 +7,888, of which 7,000 (and 2,264 B of SRAM) are the LABs' and the ROOM's sound (+888 for its pages, line +700), these
    repairs -32. 3,386 B over the plan's sum here (560,558); 3,614 under with `LAY_NO_LAB` and `LAY_NO_ROOM` at 1 (556,944 B, SRAM 32,304). S6's last commit finds its 2,500 B: with a yes the end of S6 is 3,470 B over the plan's floor, without it
    3,530 under.
  - *Proved*, in the simulator: the whole table of the plan on the tip (engine; 273 scenarios, 2 of them falling, S6's; every text of the thirty-eight tabs in its box; the site's tests but S9a's studio_page; the owners' evenings; sanitizers on the
    clock's even milliseconds on all of it and on twenty minutes of random play: nothing). The BLACK: its own 33 scenarios, FLEXOR's save and the one with the twelve kicks there and back, the same sound, the sanitizers. An evening of TEST 2's BLACK
    opened here: 0 bytes apart; ten minutes of a set with FLEXOR's hands: the same samples as TEST 2. A frame at most 1.96 M instructions (SCREEN, the skin turned), 1.76 on TEST 2. The two files put through the update loader's own code. Nothing has
    run on an FM-1.
  - *What S6 owed*, beside its own pages: tests/ci_falls.txt's two (firstplay and hints in their place), READY SCENES, GLOW 7, JUNGLE behind the BSQ key, WHAT'S NEW: done (the entry
    below). S6b: what nothing reaches any more: page.c's empty `pg_algo0` and `pg_presets0`, studio.c's ED_WAIT, main.c's drums branch of `knob_value` and the empty `perc_cards`, `kstyle_*` and `kpre_*`,
    `selk_assign_k`, host.c's v[51].
  - *What S9a owes*: the README, the site's start page and home.html still say the menu of before and BREAK MIX; the site's Studio (editor.js, editor_opts.js) has the drums' four parts of 0.9.138 and its fallback names; the manual's pictures once
    more after S6.
  - *A new saved byte* goes in reset.c twice (`rw_item`, `rw_play`), or the reset that should put it back is only hoped for. **Whoever reads what is in an effect's slot asks `fx_ty(k)`**, never the byte. **Whoever compares a time asks which clock it
    was kept with** (`| 1u`): only the sanitizers' run plays even milliseconds.
- **S6b, the old code out: every page answers by its door alone** (25 Dec 2026, branch `next-s6b` from `next-test3a`, beside S6a; nothing pushed; the room it makes: room-cores.md's first entry, 11,392 B). Not a picture, a sample nor a saved byte
  moves. ui/ is 1,250 lines shorter.
  - *Gone*: main.c's branches of every page, it names none now (the first steps' hints in one line, S6a's); page.c's `pg_algo0`, `pg_presets0`; studio.c's ED_WAIT and its pages' own ways; the KICK's old names, views and cards (`KCLS_R` `KVIEW_R` `PBIG_R`
    `perc_cards` `kick_cards`); knob_value's drums branch; `kstyle_*`, `selk_assign_k`; what only TRACKS' and PLAY's pages, a held key's old pictures and BEGINNER named. Each proved by its callers, the linker's map and a coverage of the whole list, never by
    its name.
  - *Stays, and why*: the track's engine (behind `MS_NOTRK`); `KSECTS` `KSECT_NAME` `KPQ` `kick_part_name` and what turns them, the Studio lists the KICK's parts by them (2.0: their numbers never move); `kpre_*`, MAKE's PRESETS; `kick_easy` and `fx_part_name`
    under LB_BIG, the VST names them; the LEVEL of before AUTO GAIN behind `LB_AG` 0 (the GK and BREAK editions); what stands behind lb_layout.h's switches, until two weeks after FLEXOR has played it; host.c's `v[51]`, a probe's, no byte of the FM-1's.
  - *An old part of the KICK asked by its number* (the Studio's 0 to 60, a scenario's `kick_part`) has a door too: `KO_DOOR`, at no line of ROW[] (`PG_NONE`); on the FM-1 it is never on the screen, the Studio's look alone goes through it.
  - *The CI*: tests/doors_grep.sh, tests/ci_falls.txt read again: firstboot, resetask (S6a's), studio_page (S9a's), nothing else.
  - *Proved*: hashes of every picture as it changes, every block of sound, the lights, MIDI and SysEx out and every write of the store, on the starting tree and on this one: 291 runs of the public version (its whole list, each page and part turned and played, ten
    minutes of a set, an evening of random play with a fixed seed) and 76 of the BLACK with FLEXOR's save. What differs, each read: `doors` and `reclayer` (a scenario's stand-in door; a picture drawn once more, the same), four runs that put an old part of the KICK
    on the screen by its number, and the page of the drums forced on the BLACK, which has none (black now): no hand gets to these.
  - *Two mistakes of this step, found by it, so by nobody else*: an edition's empty door was called (the simulator crashed): hence `no_name`, `no_draw`; the faces had lost the # of a note's name: hence the build that looks for the letters it lacks.
  - *At the merges*: a new text's sign or small letter goes in tools/font_cut.py's KEEP (the build says which); doors_grep.sh's `HINT` line goes with S6a's hints, its numbers only go down; then `tools/size_tune.py` once on the whole.
  - *Not this step's, found on the way*: the GK and BREAK editions don't build since S2 (32 errors, the KICK's pages need MOTEUR 2), nor page.c under the VST's flags (`lc_trial`, `lc_txt`): S9b's.
- **A NEW FM-1: eight tracks, six hints, and what an owner is told** (25 Dec 2026, step S6a, branch `next-s6a`, on next-test3a; PRD A-168, A-169). ui/factory.c whole, `fact_all` called at the power-on of an FM-1 that has
  neither settings nor patterns, once the last loader is through, and in RESET, EVERYTHING; nowhere else. The defaults a shorter save is completed with stay 0.9.138's. In the simulator LOAF_FRESH=1 is that FM-1; without it, an owner who has
  made nothing. Where each is told: the tracks' names and what a pattern leaves behind it, seq-song.md; the hints, WHAT'S NEW, READY SCENES, ui.md; KICK 15 and FLEXOR's five, kick-sound.md.
  - *The eight, heard and measured* (each eight bars, then its drop; the plan's table was a start), rms over ten seconds / AUTO GAIN's ear: P1 GABBER -20.7 / -13.8, P2 JUNGLE -21.9 / -12.5, P3 ROTTERDAM -22.0 / -12.8, P4 BREAKCORE -18.2 / -12.3,
    P5 TERROR -22.0 / -13.1, P6 CROSSBREED -21.0 / -13.5, P7 DOOM -21.7 / -12.7, P8 SPEEDCORE -21.4 / -12.3 (0.9.138's first PLAY: -28, no kick). As the plan's
    table had them six were under -22 and they stood 4.9 dB apart to the ear, 1.5 now. Changed for it: every ready kick 1 dB louder, KICK 15 GRIT + HARD (its SUB there up to the next kick of a half-time track), P1 on UPDOWN, P2 and P6 a kick more, P3 on
    FOCUZ, P5 cut by DRILL, P6 on AMEN14, P8 on SATAN: the six breaks are all heard, and the two tracks nearest one another are 3 dB apart in the band they differ most in. Its cost, 0.88 to 1.07 of FLEXOR's own evening.
  - *Decided where the plan was silent*, to be told to FLEXOR if they meet it: a pattern whose BREAK is SAME has no name; READY SCENES keeps nothing before a SAVE (the plan saved the group: a restart then left eight patterns of bare steps, without kick,
    break nor name), a pattern a chain or a drop names is somebody's, a kick a MORPH or a STACK uses too, THEN X2 DROP only when the second new chain comes next; the hint apart waits for the tempo to have been read; WHAT'S NEW has a fifth line for a kick with
    SCREAM or D+ TAIL, before READY SCENES, and none of it for a new FM-1; PERFORM opens on the slices; CHAIN's READY TO PLAY is PRESETS PLAYS IT; a break asked ahead by a pattern turned past, stopped or SAVEd before it came goes back.
  - *The ten-minute test* (11.3), as somebody who has only the names on the buttons; here / 0.9.138 in BEGINNER. Music: PLAY, a kick from its first step / a mode to choose, then PLAY, a break alone. Another kick: EDIT, K1 / the same. A dirtier one: K1
    further, or ALGORITHM one detent and K2 DIRT / DIRT on EDIT's first page (the one thing that takes a detent more). Another break: ALGORITHM / the same. A slice held and bent: the key, then K2, its four settings on the screen at once / not there. A pattern of
    one's own: SEQ, PRESETS to P9 (eight detents, the ready ones before it), three keys, ALGORITHM to the P row, K1 its kick, K2 its break / one detent, three keys, neither kick nor break. A drop: ENV, whose page says SEL + ENV / the same, said nowhere. Two patterns in a
    chain: ENV, SELECT, K1 to an empty chain, K3 and K2 four times, PRESETS / the same, nothing saying that it takes four or eight, nor how it is played. SAVE: one press. Mended on the way: P9 came in with P8's break, a chain picked past P9 ended at once, a
    chain stopped or SAVEd kept the next pattern's break, READY TO PLAY didn't say how. Left as on 0.9.138: SEQ's white keys write in the bar that plays, so three kicks written while it plays come every other bar.
  - *Seen and left*, S3's to say: a chain playing, the header says KICK n for 0.9 s at each pattern that brings its kick, over the name and the tempo, and has the next break in amber all through a pattern of 32 steps.
  - *Waiting for a word of FLEXOR's*, a switch each in app/lb_layout.h: (`LAY_HIS_KICKS`, their five kicks for everybody: no, 25 Dec, and out of the code: kick-sound.md, *NO KICK OF FLEXOR'S*) `LAY_NO_LAB` and `LAY_NO_ROOM` (-7,000 B, two lines of WHAT'S NEW), AUTO GAIN at A BIT on a new FM-1 (question 7: THIS
    KICK's twenty values are then to be set again).
  - *Room* (the FM-1's builds): public 563,944 -> **567,264 B**, BLACK 558,064 -> **562,268 B**, SRAM 16 and 32 B, the stacks where they were (5,952 / 5,652 / 1,596; 6,000 / 5,628 / 1,500). By part: the eight tracks, the drops, the chains 800, their
    names, levels and MAKE's half 320, READY SCENES 1,692 (the plan had 120: it looks for places nobody uses and touches no kick that isn't as it came), the hints and WHAT'S NEW 450. The plan's line for S6 is +1,150: 2,170 over. With S6b's cut and TEST 3's
    repairs (`next` at caadfc22), merged for a trial, built and played: **557,164 B**, 24,400 free (the plan's line 555,964, its floor 22,500 free); 283 scenarios, the BLACK's 44, the eight tracks the same samples.
  - *Proved*, in the simulator (EVO/out/next/tools/accept.sh whole): the engine's tests; 278 scenarios of 278 and the BLACK's 40 of 40, plain and under the sanitizers, which say nothing; two random plays of ten minutes, clean; the texts of 276
    scenarios and of the 38 tabs in their boxes; the site's tests but studio_page (S9a's); thirteen evenings of 0.9.137 and 0.9.138, SAVEd here, the same bytes and samples but for the repairs of S7 and S3 told above; FLEXOR's two saves on the BLACK, the
    twenty kicks, twenty-two gestures, the mix and the way back, the same samples as today's BLACK (abl/run.py lets WHAT'S NEW go first now, on a CUSTOM that has it); 84 true cold starts, another process on the flash written: each pattern its own
    kick, break and BRK SEQ. LAY_HIS_KICKS at 1: nine scenarios of nine, each of the five the same samples as on the BLACK with FLEXOR's save.
  - *For whoever comes next*: the next news begin at 9 (`set2.news`: 5 this one's, 6 to 8 SELECT's three turns); a scenario on an older save meets WHAT'S NEW first (any button lets it go, and does nothing else); `LOAF_FRESH=1` on a scenario's line of tests/ci_list.txt.
- **TEST 3 played by three hands, and finished** (25 Dec 2026, step last3; local tags `next-test3`, `next-test3-black`; it is the one FLEXOR gets, not `next-test3a`). Three players had the merge's build, none of whom had written it: one on stage with FLEXOR's hands and save beside
  today's BLACK, sample by sample; one who had never seen the machine, on a new FM-1; one with the saves of 0.9.137 and 0.9.138. The twenty-eight faults they mended, each with its scenario, are in the file of its subject; every line was read again and all of them are in (next-p3, next-p1, next-p2):
  none changes what the plan decided.
  - *What they refused it for, mended*: **LFO held** (mix-fx.md: with SEL locked the hand stayed on LEVELS, a white key played a slice where KICKS has a rhythm, a rhythm held under the other hand stopped, a held key showed its own cards while K1-K4 were the levels);
    PRESETS on CHAOS wrote a style over what the knobs had made (brkseq-chaos.md: **YOURS** has a place on that wheel); SPACE came back half from a save 0.9.138 had made over it (mix-fx.md); RESET's WIPE MEMORY and EVERYTHING didn't name the kicks and the patterns they erase (ui.md); the strip of black
    keys named the wrong layer with a key of SEL's or REC's held (keys.md); a new FM-1's CRUSH, the fourth white key of EFFECTS, wasn't heard; and pictures that didn't move when their knob did (TWIST, ZOOM, a drum's DECAY).
  - *Mended here, on the three together*: with SEL or REC locked the four cards under LFO held stayed that layer's while K1-K4 turned the levels (app_frame's `sf`); a boxed name (PRESETS, K4) hid half of the colon after it, or touched the next word (common.c `cv_text_pr`).
    And **the overload guard never took SPACE off** (mix-fx.md): 12 to 17 % of a block of sound for as long as a room is on, which nobody had measured; it goes first now, SPACE BYPASSED. A block of FLEXOR's set is 477,000 instructions here, 471,000 on today's BLACK; with KICK 2, the heaviest of the twenty, 717,000 at worst beside
    703,000; with DUB over it 796,000: counted on a PC, never timed on the FM-1. **What runs in the render for good is measured before it is merged, and the guard must be able to take it off.**
  - *Left to FLEXOR or to a later step, nothing changed*: **SPACE is hardly heard under a new FM-1's kick** (six rooms of seven; a louder table, measured, is ready: `EVO/out/next/p2/space-louder.patch`), theirs to judge by ear; a black key pressed on KEYS' SEL + or REC + part is chosen there but plays its plain function; SPACE's wheel goes round once
    YOURS is in it, so OFF is no longer at its left end; COMP's ratios move by a tenth where a detent moves less (its page is S9a's); XSB's M 40HZ stays (M is muted, keys.md); **the site's Studio of today must not be used with this version: 150 of its 254 questions have another answer** (S9a rebuilds it).
  - *Room* (the FM-1's builds): public **565,128 B** of 581,564 (16,436 free), SRAM 30,024 B free, main stack 5,952, interrupts 5,652, second core 1,596; BLACK **559,048 B** (22,516 free), 33,584, 5,988, 5,628, 1,500. The players' repairs +996 B together,
    this step's +188 (+984 on the BLACK in all), SRAM -16. 4,570 B over the plan's sum here (560,558); with `LAY_NO_LAB` and `LAY_NO_ROOM` at 1, built: 558,124 B, SRAM 32,288, 2,434 under it. The end of S6 by its lines (+1,150, and -2,500 for the old
    code out): 17,786 B free, 4,714 under the plan's floor of 22,500; with a yes 24,790, 2,290 over it.
  - *Proved*, in the simulator, the whole table of the plan once more on ee7684c9 (what comes after it is notes alone): engine; 279 scenarios, S6's two falling with the same lines as before; every text of the thirty-eight tabs in its box; the site's
    tests but S9a's studio_page; the owners' evenings; the BLACK's own 38 scenarios, FLEXOR's save and the one with the twelve kicks there and back, the same sound; the sanitizers on the clock's even milliseconds on all of it and on twenty more
    minutes of random play (seeds 35, 36; 33 and 34 before the guard's repair): nothing. Ten minutes of a set with FLEXOR's hands: the same samples as TEST 2; ten more, alone: no silence, no sample at full scale. Twenty one-minute sets of two hurried hands: the same samples as the three branches together. An evening of TEST 2's BLACK opened here: 0 bytes apart. The guard alone: one core and two, the same samples; SPACE's going and its coming back add a jump of 900 of 32,768 at most (a DRIVE slot's, as ever: 15,000).
    The two files put through the update loader's own code. Nothing has run on an FM-1.
  - *For S6 and S9a*, whose branches started from `next-test3a` (their merges with this tip tried on 25 Dec, 08:42 UTC): next-s6b this file's end alone (each its own entry); next-s6a that, and words.c's `RS_TELL` (its eight lines; the last two say here what they erase, the kicks and the
    patterns named: both together) and ui.md; next-s9a the manual and NEXT.md (its new text stands, it says this step's facts already). The manual's OVERLOAD line (S9a) wants SPACE BYPASSED before the two it names, CPU FULL: FEWER SOUNDS after. What they owe is the entry above.
- **VERSION 4: the reorganisation is whole** (25 Dec 2026, by the lead alone, FLEXOR: "avance en grande priorité sur la fin de la réorganisation de la nouvelle version de loaf breaker et optimise le temps passé dessus" ; "Comme ça quand c'est fini on coupe max et ultracode"; docs/TEST_NO says 4).
  Branch `next` = dab6919c, branch `next-black` = 777a9bb1 (that tree and one commit, `python3 tools/custom_commit.py BLACK SPLASH SFX VINYL STUDIO`). TEST 3's tip, then: S6a, S6b and S9a in one merge (7109b9dc: FLEXOR's own five kicks and their settings are NOT in it nor in its history, only the way to put
  them in), the three changes below (99c3c3f6), the kick's old part names out (73fd0588), next-free (be91d91b, 800d4c56: every knob turns), the pictures again. Every step of the plan but S8 (a page borrowed, `LB_BORROW`, built and off) and S9b (the CUSTOMs for good, the VST, VST-X): both after FLEXOR's "publie".
  - *The lead's three*: on ARP › KEYS, part SEL + or REC +, a black key with nothing held plays the function shown (pads.c `bk_layer`; it played the plain layer's); SPACE's PRESETS has two ends, OFF at the left, YOURS last at the right (fx.c `spd_presets`; it went round); SEL + REC and
    SEL + ENV on a page with nothing to copy or to clear say NOTHING HERE (page.c `pg_sel`).
  - *Settled where next-free met the rest*: page_turn answers nothing (S6b), a card is dim on a refusal alone (`page_wait`), the Studio is told the value of a knob that isn't heard, never a dash (tests/edxall.lst, kick 84, 86, 88, 98).
  - *Room* (the FM-1's builds): public **559,432 B** of 581,564 (22,132 free), SRAM 29,896 B free (3,072 kept), stacks 5,944, 5,652, 1,596; BLACK **554,240 B** (27,324 free), 33,424. 368 B under the plan's floor of 22,500 free, the LABs' and the ROOM's sound still in (≈ 7,000 B, `LAY_NO_LAB` and `LAY_NO_ROOM` at 1).
  - *Proved*, in the simulator and by machine alone (EVO/out/next/tools/accept.sh; no player this time, FLEXOR asked for speed): engine, 288 of 288 scenarios, the site's tests, the owners' evenings, the CUSTOM's list, FLEXOR's save there and back on the BLACK. Nothing has run on an FM-1.
  - *Left, small, for a lighter session* (seen again, 25 Dec, late: KICK n at each pattern of a chain is mended, seq-song.md; the header's cut name is FLEXOR's of 7 Dec, and COMP's bar moves at each detent, its words by tenths as any compressor's: both stay): the header cuts a BRK SEQ's name before the meter; COMP's RATIO moves by tenths where a detent moves less; KICK n shows 0.9 s at each pattern of a chain; on the CUSTOMs most READY SCENES say SAME; tools/size_tune.py not run again; the editions KICKER, BREAK
    and GK don't build here since S2; the old Studio of the live site must not be used with this version (its own comes with it).
- **A knob turns: no more greyed settings** (25 Dec 2026, branch `next-free` from TEST 3's tip 57586075, for TEST 3B). FLEXOR, after playing TEST 3 on their FM-1: "il y a des trucs dont je suis pas fan [...] les paramètres grisés, je suis pas sûr que ce soit une bonne idée,
  parce que même si ça ne sert à rien de les bouger, si les paramètres de base ne sont pas activés, je pense que ce serait quand même mieux de pouvoir y toucher. Voilà, de pouvoir les bouger. J'aime pas trop le délire des paramètres grisés. Après, s'il y a des paramètres qui sont pas
  disponibles parce qu'il y a un sub qui fonctionne pas avec et tout, pourquoi pas, ça peut être intéressant. Mais il y a des cas où c'est pas pertinent."
  It ends SPEC 2.0's "a knob that waits has its card dimmed; turned, nothing moves", and every older line here that says a card waits. **The rule, its how and its tests are in ui.md, *A knob turns***: the value moves, is shown and is saved whatever else is off; a turn switches nothing
  on or off by itself; what isn't heard says so in the header while it turns (NOT HEARD: DISTO IS OFF); grey only where something else decides in its place. What each page says: kick-menu.md, mix-fx.md, brkseq-chaos.md, seq-song.md, kick-keys.md, keys.md.
  - *Decided where their words were silent*: a stage held off by its black key, an FX slot, CHAOS and BRK SEQ off by theirs, KICK KEYS OFF: the turn moves the value and leaves the switch, as 0.9.138 did for the first two; only what no key can put back, a turn does (the CPU page's switches, PEQ and XSB without a
    key, a kick's own FX1 and FX2). A key held with its own knobs still puts its function on, as 0.9.138 (CHS, BSQ). On EDIT, stopped, a knob that isn't heard doesn't play the kick. The SUB's PITCH with a NOTE set turns that note. The DISTOs' knobs, turned while OFF, move from what the stage takes as it is picked
    (WRECK's 50 % 50 % 100 %).
  - *Found by listening* (`turnall`, ui.md): every card of every page turned both ways, in 64 ways of making a kick, and the KICK's cards compared by ear, sample for sample: MORPH plays another kick's layers and nothing said so (NOT HEARD: MORPH PLAYS KICK 12); the WAVE said DISTO IS OFF where STACK's attack plays it;
    on the CUSTOMs SYSTEM's ON / OFF did nothing on the VOICE, unsaid (THE VOICE ALWAYS PLAYS: K4).
  - *The LV on a slice* (a photo of HOME: "c'est quoi le LV sur la 3ème step"): that slice's own LEVEL, 44 %, set on 0.9.138 with the key held + FX, K4; nothing but RESET took it off here. The key held says it now, SEL while it is held takes it off (keys.md).
  - *To feel on the FM-1*: a new FM-1 has CHAOS at 40 % and its key's switch off: CHAOS turned on its page says NOT HEARD: OFF BY THE CHS KEY, where TEST 3 let it be heard at once. If a stranger stumbles on it, the start is what should change (CHAOS ON), not the rule.
  - *Proved, in the simulator*: on 96942fbc (accept.sh): public 566,684 B (+1,556), SRAM 29,912 B free, 281 scenarios (the two of S6 fall there), engine good; the kick's 64 states swept 384
    times, nothing that says NOT HEARD was heard, nothing that says nothing was silent (scenario turnfree); then in version 4's merge, where the whole list passes.
- **DEV TAKES IT** (25 Dec 2026, evening, FLEXOR: "Ok donc tout est refait autour du nouveau loaf breaker et c'est désormais le firmware principal"): VERSION 10 merged into dev, whose
  own commits since the split were notes alone, so the code is VERSION 10's byte for byte. The 312 commits since 6b0dfc03^ came in as copies in which tests/scenarios/kickreach.txt never held a
  kick of FLEXOR's (its versions of 24 and 25 Dec did, on perso/next and perso/next-black; dev's history has only MAKE's old DIRT made from their kick 12, 22 Dec: a purge if they ask). Not
  released: players have 0.9.137 until "publie". After it: S8, S9b (the BLACK for good, GK, the VST, VST-X), the atelier's two cards out.
- **VERSION 13** (26 Dec 2026, afternoon; FLEXOR, after VERSION 12 on an empty FM-1: "Le tutoriel est bien ... visuellement, ça va"; "tu peux faire les modifs dont on a parlé"): SEQ's instrument tabs write a line by itself (seq-song.md); the thirteen effects back on FX's PRESETS,
  MAGIC EQ and MAGIC MBC out (mix-fx.md). PERFORM's wave instead of its slices is SEL + HOME (they asked; a new FM-1 opens on the slices unless they say otherwise).
- **VERSION 12: what FLEXOR found on an empty FM-1** (26 Dec 2026, morning; the public version on a wiped machine, the BLACK on the other). The rule it gave: **no setting of FLEXOR's in the public version** ("il y a des paramètres à moi que tu as laissés, et ça, il faut
  absolument pas le faire. Il faut revenir au même principe que les paramètres de base"). factory.c had their mix, knobs, keys, CHAOS and lights of 23 Dec for everybody: they are the CUSTOMs' alone now (`FACT_HIS`), the public one starts on 0.9.137's.
  Compared byte by byte with a new FM-1 on 0.9.137. *What still differs, on purpose*: the twenty kicks and the ten kits, DROP 2 to 8 ready (DROP 1 is 0.9.137's), the FX slots DRIVE CRUNCH EQ COMP (all off; empty since VERSION 18), the black keys (KIL on the last, latched, for DUB), AUTO SAVE on,
  ARP's CRUSH at 100 (70 before), the first break AMEN10 135 at 170 BPM. Every level, DUCK, BRK MIX, CROSS, MASTER, CHAOS, FILTERS: as 0.9.137's. Scenarios fresh, freshkeys (public), freshcustom, freshkeyscustom.
  The rest, each in its subject: the tutorial and SELECT (ui.md), the keys and REC MODE (keys.md), SEQ's tabs (seq-song.md), BRK SEQ (brkseq-chaos.md), ROLLS out (breaks.md), a new FM-1's FX (mix-fx.md). SAVE after WIPE MEMORY says SWITCH OFF, ON FIRST.
  FLEXOR on who it is for: "trouver, même s'il n'y a plus de mode débutant, une contrepartie entre l'utilisateur qui démarre ... et le mec qui sait déjà ce qu'il fait ... pas non plus trop difficile et trop cryptique".
- **VERSION 11: HOME › ROLLS** (25 Dec 2026, night; out in VERSION 12: breaks.md). With it, and kept: a chain's patterns bring their kicks unsaid (seq-song.md), REV BASS's START and CURVE right on a kick made by MAKE (kick-menu.md), PLAY with a roll key held.
- **VERSION 10: no kick of FLEXOR's in it** (25 Dec 2026, FLEXOR: "Il ne faut pas que mes kicks soient dans les versions publiques ce sont mes kicks"): kick-sound.md, *NO KICK OF
  FLEXOR'S IN ANYTHING PUBLIC*. MAKE's DIRTs made again without their kick 12 (LIVE out, DRIVEN in its place), a new FM-1's KICK 13 and 14 with them. On both, the public one and
  the BLACK.
  Checked in the simulator: 287 public scenarios, the BLACK's 46, the engine, the texts, the site's 21 tests; public image 567,268 B (14,296 free), SRAM 28,152 B free; BLACK
  558,128 B (23,436 free), SRAM 31,680 B free. Nobody has listened to the new DIRTs yet. VST-X's preset FLEXOR 12 is out of its TEST (0.1.4, not released: FLEXOR asked).
- **VERSION 9: FX's PRESETS wheel has two ends** (25 Dec 2026, FLEXOR: "si je remonte tout en haut, je sois sur off et que ça revienne pas, que ce soit pas une roue infinie"): OFF first, a slot's older effect
  last; mix-fx.md, *The wheel has two ends*. On both, the public one and the BLACK.
- **VERSION 8: the black keys' pictures are back** (25 Dec 2026, FLEXOR: "On a perdu en chemin les effets visuels des touches noires"): ui.md, *A black key held*; and their waves, a white key's too, are PERFORM's ("Les waveform grisées doivent être dans le même format que la waveform du mode perform"): ui.md, *A held key's
  wave is PERFORM's*. On both, the public one and the BLACK (VERSION 8 too). The public one 567,316 B (14,248 free), SRAM 28,152 B free, the six breaks in it; the BLACK
  558,176 B (23,388 free), SRAM 31,680 B free. In the simulator: every scenario of both, FLEXOR's save of 23 Dec in the BLACK (its rolls keep the page, the other keys show theirs).
- **VERSION 7: FLEXOR's six breaks** (25 Dec 2026): breaks.md, *THE SIX, FLEXOR'S*. The BLACK keeps its own breaks and stays VERSION 6.
- **VERSION 6: HOME's SELECT is the tempo again, and a drum turned is heard** (25 Dec 2026): ui.md, *HOME'S THREE WHEELS*; drums.md, *A drum turned is heard*.
- **VERSION 5: a window at the first start, a TUTORIAL of eighteen steps, and no pattern written on a new FM-1** (25 Dec 2026; FLEXOR's words and the whole of it: ui.md, *THE FIRST
  START'S WINDOW AND THE TUTORIAL*). READY SCENES is out of RESET (six things on the CUSTOMs, seven on the public one). A kick row with nothing in it, written while it plays, goes in every
  bar (seq-song.md): with no pattern ready, the first one is written so. The site's Start in 5 minutes makes its patterns itself.
- **No BEGINNER mode: settled** (25 Dec 2026, FLEXOR: "Pèse le pour et le contre de l'existence du mode begginer ou non", then "Ok on laisse sans mode débutant"). For it: 39 pages against EXPERT's
  ~146 (the next one has 62), and what most players may be used to (FLEXOR's impression, no measure). Against: its kick menu has no SUB, PUNCH, HIT nor dice, it hides SPLIT, CHAOS and the black keys'
  choice but shows nearly all of SYSTEM, the step up to EXPERT is a cliff, everything is decided twice (78 places of the UI), 5,704 B on 0.9.138. In its place: the first start's window, the
  TUTORIAL's eighteen steps, each button's first page. Not proved: nobody new to the FM-1 has tried it; said to FLEXOR: ten minutes, version 7, somebody who never touched one, no help; where
  they are stuck, mend that page.
