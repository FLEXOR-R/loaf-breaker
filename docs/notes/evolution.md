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
