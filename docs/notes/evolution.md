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
- `evo/a-test`: evo/a + SYSTEM › MIDI's METER says "STK a b c" one second in two (bytes the main, interrupt and second-core stacks never used since the
  power-on; on paper never under 3,700 / 3,000 / 1,000) and `crash_history`. For the first plays on an FM-1. `evo/b0`: evo/a on the newer fm1-base
  (866a900 of 23 Dec 2026, felucca-bsp c29b169; irq_stack 7168; an update loader over 20,000 B refused), 580,028 B: a second step, after evo/a has
  lived on an FM-1. The CUSTOM BLACK built on evo/a-test: 565,084 B, 16,480 B left (704 on dev): the one to try on FLEXOR's machines (seven breaks:
  over a BLACK, the public build's five put splits, white keys and the break picked on other breaks). GK needs patches of its own there (kept with
  perso/custom-gabberkix: GPL).
- The knobs MOTEUR 2 repairs mark the kick from a hand's turn (`kick_src_t.fix`): CLEAN SUB from the moment it leaves 0 alone (24 Dec 2026: a kick that
  used it already jumped 3 to 8 dB at the first detent, and turning back didn't undo it). An older firmware's SAVE keeps everything but the new part.
- Three whole designs of the reorganised public firmware are written (24 Dec 2026), one to be made of them; they agree on: one firmware without
  BEGINNER, EXPERT, the first question or the TUTORIAL, a few hints that erase themselves; one row of tabs a button, SELECT the tabs, SEL + SELECT the
  tempo; four effects and SPACE; one DROP page, one CHAIN; TRACKS and PLAY out; fewer kick parts (what a save uses stays in sight); nothing renumbered,
  every save still played; about 25 KB kept free; a sixth break. Not decided: FLEXOR chooses, on at most eight questions.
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
- **ENV on its doors, and what a pattern, a drop, a chain bring** (24 Dec 2026, step S1e, branch `next-s1e`): DROP in three parts, CHAIN with C1-C8 then B1-B8 (ui/track.c);
  a drop that lands on something, a pattern picked in a build, a hand's pick that stays (ui/scene.c, seq-song.md); the chain picked kept by SAVE; the sixth break's
  number (`un_fix`, midi-saves.md); a new FM-1's P1 with KICK 1 on every beat of its two bars and KICK 1 its own (ui/factory.c `fact_scenes`: the stand-in for S6's
  eight tracks; PLAY is heard from the first press). Every value has the byte it had; what a hand finds elsewhere: BUILD BRK's two knobs are BUILD's K3 in one (PLAYS ON,
  ROLLS, ROLLS 1/2, ROLLS 1/4), PRESETS is DROP 1-8 (CRASH and BUILD KICK are cards), DROP BANK's K2-K4 are the parts' own.
  Decided where the plan was silent, to be told to FLEXOR if they meet it: with BARS NONE the four of SOUND wait too, the RISER and the SWEEP having no build to
  rise in; a pattern counts as written with a kick, a break or a BRK SEQ pattern of its own, without a step; a chain kept that can't play any more is forgotten only
  when another is picked; YOUR TRACKS WERE SONGS is said once for ever, not at each power-on.
