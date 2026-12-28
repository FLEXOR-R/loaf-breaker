#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# CHOPPAH's engine tests: app/dsp/ built with the computer's own C compiler (no FM-1 toolchain, no fm1-base).
#   tests/engine/run.sh [OUTDIR]     WAV renders go to OUTDIR (default build/engine)
set -e
cd "$(dirname "$0")/../.."
OUT="${1:-build/engine}"
mkdir -p "$OUT"
CC="${CC:-cc}"
# the device build rejects double precision: warn here on any float that gets promoted
"$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -Wno-unused-parameter \
    -Iapp/dsp -c app/dsp/brk.c -o "$OUT/brk.o"
for f in brk_fx brk_synth adpcm kick perc ovl brk_math; do
    "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -Iapp/dsp -c app/dsp/$f.c -o "$OUT/$f.o"
done
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/test_engine.c "$OUT"/brk.o "$OUT"/brk_fx.o "$OUT"/brk_synth.o \
    "$OUT"/adpcm.o "$OUT"/kick.o "$OUT"/perc.o "$OUT"/ovl.o "$OUT"/brk_math.o -lm -o "$OUT/test_engine"
"$OUT/test_engine" "$OUT"
# (26 Dec 2026, app/lb_custom.h LB_FX2, the CUSTOM BLACK's: brk.c and kick.c ask ovl.c which of ARP's second sixteen are on, ovl.h ovl_live)
FX2="$OUT/ovl.o"
# the rolls never cut the break (15 Dec 2026): taps, GATE, BRK SEQ's STOP, the break's change at the loop
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/test_rolls.c "$OUT"/brk.o "$OUT"/brk_synth.o "$OUT"/brk_math.o $FX2 -lm -o "$OUT/test_rolls"
"$OUT/test_rolls"
# a gapless break change never plays a silence (16 Dec 2026): whatever calls the new break's second bar while written
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/test_glide.c "$OUT"/brk.o "$OUT"/brk_synth.o "$OUT"/brk_math.o $FX2 -lm -o "$OUT/test_glide"
"$OUT/test_glide"
# the kick from hit to hit (24 Dec 2026): every hit the first one, whatever the kick before left; a key as it sounds, no tick
"$CC" -std=c99 -O2 -Wall -Iapp/dsp tests/engine/test_hits.c "$OUT"/brk_fx.o "$OUT"/kick.o "$OUT"/brk_math.o $FX2 -lm -o "$OUT/test_hits"
"$OUT/test_hits"
# the FX chain in two passes, the second core's with SPACE and the first's (26 Dec 2026): the samples of the chain in one, bit for bit
"$CC" -std=c99 -O2 -Wall -D_POSIX_C_SOURCE=200809L -Iapp/dsp tests/engine/test_passes.c "$OUT"/brk_fx.o "$OUT"/brk_math.o -lm -o "$OUT/test_passes"
"$OUT/test_passes"
# KICK › MORE › LEVEL's AUTO GAIN (23 Dec 2026), built in whatever the edition (app/lb_custom.h LB_AG)
for f in brk_fx kick brk_math; do
    "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -DLB_AG=1 -Iapp/dsp -c app/dsp/$f.c -o "$OUT/ag_$f.o"
done
"$CC" -std=c99 -O2 -Wall -DLB_AG=1 -Iapp/dsp tests/engine/test_autogain.c "$OUT"/ag_brk_fx.o "$OUT"/ag_kick.o "$OUT"/ag_brk_math.o $FX2 -lm -o "$OUT/test_autogain"
"$OUT/test_autogain"
# the kick's second round (27 Dec 2026), the CUSTOM BLACK's alone (app/lb_custom.h LB_KM3): LAST's EVOLVE and TYPE, REESE in a tempo that moves, MOVE and TORN, RIPS (LB_KM4)
for f in kick brk_math; do
    "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -DLB_KM3=1 -DLB_KM4=1 -Iapp/dsp -c app/dsp/$f.c -o "$OUT/km3_$f.o"
done
"$CC" -std=c99 -O2 -Wall -DLB_KM3=1 -DLB_KM4=1 -Iapp/dsp tests/engine/test_second.c "$OUT"/km3_kick.o "$OUT"/km3_brk_math.o $FX2 -lm -o "$OUT/test_second"
"$OUT/test_second"
# the kick's EQs, further (27 Dec 2026), the CUSTOM BLACK's alone (app/lb_custom.h LB_KEQ): inside the ranges of before, bells alone, the engine without it, sample for sample
for q in 0 1; do
    for f in kick brk_math; do
        "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -DLB_KM3=1 -DLB_KEQ=$q -Iapp/dsp -c app/dsp/$f.c -o "$OUT/keq${q}_$f.o"
    done
    for t in eqband eqkinds; do
        "$CC" -std=c99 -O2 -Wall -DLB_KM3=1 -DLB_KEQ=$q -Iapp/dsp tests/engine/test_$t.c "$OUT"/keq${q}_kick.o "$OUT"/keq${q}_brk_math.o $FX2 -lm -o "$OUT/test_$t$q"
        "$OUT/test_$t$q" rest > "$OUT/$t$q.txt"
    done
done
for t in eqband eqkinds; do
    cmp "$OUT/${t}0.txt" "$OUT/${t}1.txt" || { echo "FAIL test_$t: another kick than without LB_KEQ"; exit 1; }
    "$OUT/test_${t}1"
done
# HOME's TRICKS (26 Dec 2026), the CUSTOMs' alone (app/lb_custom.h LB_TRICKS)
for f in brk brk_math; do
    "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -Wno-unused-parameter -DLB_CUSTOM=1 -Iapp/dsp -c app/dsp/$f.c -o "$OUT/tk_$f.o"
done
"$CC" -std=c99 -O2 -Wall -DLB_CUSTOM=1 -Iapp/dsp tests/engine/test_tricks.c "$OUT"/tk_brk.o "$OUT"/tk_brk_math.o $FX2 -lm -o "$OUT/test_tricks"
"$OUT/test_tricks"
# ARP's second sixteen on the echo's line (27 Dec 2026), the CUSTOM BLACK's alone (app/lb_custom.h LB_FX2): on the beat, no old sound, no step
for f in keep brk_math; do
    "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -DLB_FX2=1 -Iapp/dsp -c app/dsp/$f.c -o "$OUT/kp_$f.o"
done
"$CC" -std=c99 -O2 -Wall -DLB_FX2=1 -Iapp/dsp tests/engine/test_keep.c "$OUT"/kp_keep.o "$OUT"/kp_brk_math.o -lm -o "$OUT/test_keep"
# a drum on the break's own hit while the break's second bar is written over (28 Dec 2026), the CUSTOM BLACK's alone (app/lb_custom.h LB_BHIT)
for f in perc brk_math adpcm; do
    "$CC" -std=c99 -O2 -Wall -Wextra -Werror -Wdouble-promotion -Wfloat-conversion -DLB_CUSTOM=1 -DLB_CUSTOM_DRUMS=1 -DLB_FX2=1 -Iapp/dsp -c app/dsp/$f.c -o "$OUT/bh_$f.o"
done
"$CC" -std=c99 -O2 -Wall -DLB_CUSTOM=1 -DLB_CUSTOM_DRUMS=1 -DLB_FX2=1 -Iapp/dsp tests/engine/test_brkhit.c "$OUT"/bh_perc.o "$OUT"/bh_brk_math.o "$OUT"/bh_adpcm.o -lm -o "$OUT/test_brkhit"
"$OUT/test_brkhit"
"$OUT/test_keep"
