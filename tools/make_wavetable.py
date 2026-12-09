#!/usr/bin/env python3
"""LOAF BREAKER (9 Dec 2026, FLEXOR: "une wavetable de distorsion"): the kick's WAVE stage's table, app/dsp/kick_wt.h.
Eight transfer curves over the input -8 .. 8 (KICK_WT_N points, 1/16 apart), as 16-bit values of KICK_WT_ONE: SOFT,
WARM, THICK, HARD, FOLD, SINE, STEPS, FOLD 3 (heard on the Sub Lab, https://claude.ai/artifact/3N7zfUqCkXvr9oENW8YSJS).
python3 tools/make_wavetable.py > app/dsp/kick_wt.h"""
import math

N, U, ONE = 257, 8.0, 20000
NAMES = ["SOFT", "WARM", "THICK", "HARD", "FOLD", "SINE", "STEPS", "FOLD 3"]


def clip(u):
    return max(-1.0, min(1.0, u))


def frame(i, u):
    if i == 0:
        return math.tanh(u)
    if i == 1:                           # the 2nd: the sub's octave
        s = math.tanh(u)
        return s + 0.55 * s * s
    if i == 2:
        s = clip(u)
        return 1.5 * s - 0.5 * s * s * s
    if i == 3:
        return clip(u)
    if i == 4:                           # a triangle fold: within +-1 untouched, beyond it back and forth
        t = u * 0.25 + 0.25
        t -= math.floor(t)
        return 1.0 - 4.0 * abs(t - 0.5)
    if i == 5:
        return math.sin(u * math.pi / 2)
    if i == 6:                           # rounded steps
        s = math.tanh(u) * 3.0
        return (s - math.sin(2 * math.pi * s) / (2 * math.pi)) / 3.0
    return math.sin(u * 3 * math.pi / 2)


rows = []
for i in range(8):
    v = [int(round(frame(i, -U + 2 * U * j / (N - 1)) * ONE)) for j in range(N)]
    assert max(abs(x) for x in v) < 32768
    rows.append(v)
print("/* SPDX-License-Identifier: MPL-2.0 */")
print("/* LOAF BREAKER: the kick's WAVE stage's table, made by tools/make_wavetable.py (never edit it by hand): eight")
print(" * transfer curves (" + ", ".join(NAMES) + ") over the input -8 .. 8, KICK_WT_N points, as")
print(" * values of KICK_WT_ONE */")
print("#pragma once")
print("#include <stdint.h>")
print("#define KICK_WT_N %du" % N)
print("#define KICK_WT_ONE %d.0f" % ONE)
print("static const int16_t KICK_WT[8][KICK_WT_N] = {")
for i, v in enumerate(rows):
    print("    {  /* %s */" % NAMES[i])
    for j in range(0, N, 16):
        print("        " + ", ".join(str(x) for x in v[j:j + 16]) + ",")
    print("    },")
print("};")
