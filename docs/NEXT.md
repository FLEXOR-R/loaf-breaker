<!-- What the next release adds, in a few lines for the players: the release workflow (loaf.yml) puts it at the top of
the release's notes. Emptied (this comment kept) once the release is out. -->
- SYSTEM › DISPLAY: ALGORITHM sets BRK SEQ's view, 32 STEPS (two bars side by side, as now) or 16 STEPS (one bar across
  the screen, MIX after each bar's rows).
- MIX › BRK MIX: ACTIVE's six choices each in a box of its own, their names centred; the page goes down to the knob cards
  (no black keys' row there), the faders taller.
- MIX › BRK MIX's ACTIVE ON 5+13 now works only while the kicks play, as WITH KICK: KIL holding the kicks out, the
  snares are back at their own level.
- Fixed: HLF (HALF SPEED) now really slows the break down: held, it crawls on from where it is at half speed (or the
  speed set on K1), the sequencer quiet; let go, the break is back on the beat. Before, each 16th still started its
  slice, only played slower, so the break never slowed.
- The header shows BRK SEQ's pattern next to the pattern (P1 BP1, or the preset's name), in EXPERT: grey while heard,
  dim while BRK SEQ is off or empty, amber with > when the next one is waiting for the bar's end.
- SEQ: an empty step held now comes on as soon as you turn one of its settings (the kick's NOTE, the hat's HH / OH,
  HITS, COND, NUDGE): before, the setting changed but the step stayed off, so nothing seemed to happen.
- SEQ › BAR and LANE: a step that is off still shows what you set on it, dimmed (the kick's note, HITS, COND, NUDGE,
  OH), so you see what it will play once it is on.
- New black-key function NTE (NOTE), the last of ARP › BLACK's grid: held, the kick plays another note (K1 NOTE, -24 to
  +24 semitones, +12 to start); K2 TARGET puts it on the kick, the break (its PITCH) or both; K4 LATCH keeps it on with
  a press, the same key again takes it off. Several NTE keys, each its own note, as several ARP keys: the one pressed
  last sounds, and a latched one comes back when the key held over it is let go. Saved with SAVE.
- Changing break while playing: the new break now comes in at the end of the loop playing (the break's 32 steps, so
  up to two bars later), not at the next bar, and with no gap at all: the new break is written beside the old one
  while its second bar plays, then takes over on the loop's first step, the last hit of the old one ringing into it.
  Before, the break went silent for about 35 ms at each change. (Splits and one-bar breaks still change the old way,
  at the loop's end too.)
- SONG › CHAIN and BRK CHAIN, two new tabs after DROP BANK: eight chains of up to eight patterns (C1-C8) and eight
  chains of BRK SEQ patterns (B1-B8), each an 8 x 8 grid (K1 the chain, K2 the place, K3 what is there; ALGORITHM moves
  along the places). Pick a chain on its wheel: PRESETS goes P1 ... P64, then C1 ... C8, then P1 again; on BRK SEQ,
  PRESETS goes through its patterns and presets, then B1 ... B8. Each place plays to its own end, then the next, round:
  up to 512 steps in a row. Picking a pattern ends the chain; stopping goes back to the chain's first place, so PLAY
  starts it again. The header shows C1 P3 and B2 BP4.
- HOME › SPLIT redone, with a second tab SPLIT+ (FLEXOR's pick on the Split Lab): SPLIT K1 ON, K2 BREAK B, K3 DISPO,
  which 16ths of the loop are A's and which B's: HALF (as before), QUARTER, 8TH, 16TH, B | A, LAST QTR B, BAR END B,
  EVERY 2ND, B SNARES, A KICKS, GRID; K4 B PITCH, LOCKED (B in A's tempo, as before) or ITS OWN. SPLIT+ K1 BAR OF A,
  K2 BAR OF B, K3 B LEVEL, K4 CHANGE: CUT, or BY SPLIT (a new break first plays a loop as B under the old one as A).
  PRESETS on SPLIT opens the GRID: the white keys are a bar's 16ths, each A or B (lit: B), K3 the bar. Each break keeps
  its own. The page shows the loop's 32 16ths as boxes, each with the wave that plays there, framed grey for A and red
  for B. HOME's tabs now PERFORM GEN SPLIT SPL+ CHAOS CHS+ SHRED BRK SEQ.
- DETEST 175 leaves the built-in breaks for room (five now: AMEN10 135, UPDOWN 165, AMEN19 172, FOCUZ 175, AMEN14 175);
  it stays in the site's Breaks library, to put on your FM-1 as one of your own breaks.
- EFFECTS: an MB COMP's page simpler (for room in the firmware): the three bands across the spectrum at their splits,
  each dipping as it is pressed, then each band's level, reduction, ratio, threshold and gain; the spectrum's curve and
  each band's in / out curve are gone.
- A split now changes with no gap either: switching it on or off, its B, its bars or B's pitch, and CHANGE BY SPLIT,
  all come in at the loop's end without the short cut they had, a roll held going on through it. DISPO goes round
  (after GRID, HALF again). A roll started where nothing plays takes the half the DISPO gives that 16th.
- Playing, ALGORITHM now browses the breaks: turn through the names (shown grey in the header, NEXT BREAK?) without
  anything changing; once you stop turning for 0.7 s, the break shown is asked and comes in at the loop's end.
- A break change no longer holds the FM-1 up on the loop's first beat (the moment you play a kick): writing the new break,
  working out its hits and its coloured wave are spread over the frames that follow, a few ms each. And the black keys'
  functions are looked up once a frame instead of thousands of times: the keys and knobs answer quicker everywhere.
