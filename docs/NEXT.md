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
- SONG › CHAIN, a new tab after DROP BANK: eight chains of up to eight patterns each (an 8 x 8 grid). Pick a chain's
  first pattern and the others follow on their own, each played to its end, then round to the first: up to 512 steps
  of patterns in a row. K1 the chain, K2 the place, K3 its pattern, K4 CHAINS ON / OFF; ALGORITHM moves along the
  places. Picking another pattern by hand takes over at the end of the one playing.
