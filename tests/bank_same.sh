#!/bin/sh
# SPDX-License-Identifier: MPL-2.0
# (26 Dec 2026) The bank built into the firmware is coded (tools/prep_breaks.py, CODED); the firmware's reader (app/dsp/adpcm.c) gives back the
# plain bank's samples, bit for bit: whole, in chunks, from the second bar alone. Needs app/bank_data.h and app/build/bank.bin (./build.sh bank
# makes both). An edition with no break built in has nothing to read.
#   tests/bank_same.sh
set -e
cd "$(dirname "$0")/.."
[ -f app/bank_data.h ] || { echo "bank_same: no break built in"; exit 0; }
mkdir -p app/build
"${CC:-cc}" -std=c99 -O2 -Wall -Wextra ${BANK_SAME_FLAGS:-} -Iapp/dsp -Iapp tests/bank_same.c app/dsp/adpcm.c -o app/build/bank_same
app/build/bank_same app/build/bank.bin
