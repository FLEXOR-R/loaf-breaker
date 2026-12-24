# The next LOAF BREAKER (the session begun on 23 Dec 2026)

(Notes for Claude sessions: CLAUDE.md has the rules and the index.)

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
  six hints that erase themselves; eight buttons, each ONE row of tabs that SELECT walks (37 tabs and 62 pages against EXPERT's 83 and 148); the kick's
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
  what the page is for: S6's factory to say; KICKS while KICK KEYS is OFF has its numbers nearly out of sight, as before.
- **SEQ on its doors** (24 Dec 2026, step S1c, branch `next-s1c`): PATTERN, a whole pattern on one page with what it brings (its kick, its break, its BRK SEQ),
  and KICK KEYS. All of it is in seq-song.md's first entry and kick-keys.md's; the plan's 2.3 word for word but for what follows.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: a held step's settings and a paste write their own bar, only steps go on to the
  next bars; a pattern that has only a kick or a break of its own counts as written on PRESETS' wheel; RESET on KICK KEYS can be taken back too; step by
  step, the writing starts from the step in hand, not from step 1; the P row has no copy of its own (the screen says SEL + SEQ). A name for a pattern
  (the plan's "P3 ROTTERDAM") is kept nowhere yet: the P row says P3 and what it brings. On the CUSTOMs, where the kick is the one drum, PATTERN shows its four
  bars, a line each, in the three other drums' place.
  On the CUSTOM BLACK, REC tapped never records (their REC MODE), so the break step by step can't be reached there: to be asked, or OCT / a black key for it.
- **ENV on its doors, and what a pattern, a drop, a chain bring** (24 Dec 2026, step S1e, branch `next-s1e`): DROP in three parts, CHAIN with C1-C8 then B1-B8 (ui/track.c);
  a drop that lands on something, a pattern picked in a build, a hand's pick that stays (ui/scene.c, seq-song.md); the chain picked kept by SAVE; the sixth break's
  number (`un_fix`, midi-saves.md); a new FM-1's P1 with KICK 1 on every beat of its two bars and KICK 1 its own (ui/factory.c `fact_scenes`: the stand-in for S6's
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
