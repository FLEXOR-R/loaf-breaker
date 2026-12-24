#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Every scenario of the CI's list in the host simulator (24 Dec 2026: loaf.yml's own step, and by hand; tools/ci.py reads
# tests/ci_list.txt, the CUSTOMs' tests/ci_custom.txt), JOBS at a time. One that falls and is in tests/ci_falls.txt is a
# warning, one that falls and isn't is the error: read its log, OUT/NAME.log, before a word is said of it. ./build.sh --host first.
#   tools/ci_sc.sh [TREE] [JOBS] [SHOTS] [NAME ..]    (TREE . ; JOBS 2; SHOTS, the pictures' folder: app/build/shots, emptied
#                                                    after; named: kept. NAME ..: these alone)
# OUT: app/build/sclog (_res: a line each, name, exit code, seconds). Exit 1: something new falls. HOST: another simulator.
set -u
T=$(cd "${1:-.}" && pwd) || exit 2
J=${2:-2}
cd "$T" || exit 2
S=${3:-}
[ $# -ge 3 ] && shift 3 || set --
export H=${HOST:-$(ls app/build/host/*_host 2>/dev/null | head -1)}
[ -x "$H" ] || { echo "ci_sc: no simulator (./build.sh --host first)" >&2; exit 2; }
export L=app/build/sclog D=${S:-app/build/shots}
L0=$(python3 tools/ci.py list) || exit 2                          # (an empty list, a name without its scenario: said, exit 2)
[ $# -eq 0 ] || { L0=$(for n in "$@"; do printf '%s\n' "$L0" | grep -E "^$n( |$)" || echo "$n"; done); }
rm -rf "$L"; mkdir -p "$L" "$D"
one() {                                  # NAME [VAR=VALUE ..]
    s=$1; shift; t0=$(date +%s.%N)
    env "$@" nice timeout -k 5 300 "$H" "tests/scenarios/$s.txt" "$D" > "$L/$s.log" 2>&1
    r=$?; echo "$s $r $(date +%s.%N | awk -v a="$t0" '{printf "%.2f", $1 - a}')" >> "$L/_res"
}
export -f one
printf '%s\n' "$L0" | xargs -P "$J" -d '\n' -I{} bash -c 'one {}'
[ "$(wc -l < "$L/_res")" = "$(printf '%s\n' "$L0" | wc -l)" ] || { echo "ci_sc: $(printf '%s\n' "$L0" | wc -l) to run, $(wc -l < "$L/_res") ran" >&2; exit 2; }
[ -n "$S" ] || rm -rf "$D"
python3 tools/ci.py judge scenarios "$L/_res" "$L"
