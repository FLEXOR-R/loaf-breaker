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
- **No BEGINNER mode: settled** (25 Dec 2026, FLEXOR: "Pèse le pour et le contre de l'existence du mode begginer ou non", then "Ok on laisse sans mode débutant"). For it: 39 pages against EXPERT's
  ~146 (the next one has 62), and what most players may be used to (FLEXOR's impression, no measure). Against: its kick menu has no SUB, PUNCH, HIT nor dice, it hides SPLIT, CHAOS and the black keys'
  choice but shows nearly all of SYSTEM, the step up to EXPERT is a cliff, everything is decided twice (78 places of the UI), 5,704 B on 0.9.138. In its place: the first start's window, the
  TUTORIAL's eighteen steps, each button's first page. Not proved: nobody new to the FM-1 has tried it; said to FLEXOR: ten minutes, version 7, somebody who never touched one, no help; where
  they are stuck, mend that page.
