#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Every scenario of the CI's list under the address and undefined behaviour sanitizers (23 Dec 2026; the list tests/ci_list.txt, the CUSTOMs'
# tests/ci_custom.txt, read by tools/ci.py: an empty one is an error). The simulator is built twice: with them in
# app/build/host_san, the plain one put back in its place.
#   tools/san_sc.sh [TREE] [JOBS] [build]     ("build": built again even if it is there)
# A line a scenario in app/build/san/_res: name, exit code, AddressSanitizer's reports, UBSan's. Exit 1: a report, or a crash.
set -u
T=$(cd "${1:-.}" && pwd) || exit 2
J=${2:-2}
cd "$T" || exit 2
L0=$(python3 tools/ci.py list) || exit 2
O=app/build/san
mkdir -p "$O/o"; rm -f "$O"/*.log "$O/_res"
export H="$T/app/build/host_san"
if [ ! -x "$H" ] || [ "${3:-}" = build ]; then
    P=$(ls app/build/host/*_host 2>/dev/null | head -1)
    [ -n "$P" ] && cp "$P" "$O/plain_host"
    printf '#!/bin/sh\nexec cc "$@" -fsanitize=address,undefined -fno-sanitize-recover=address -g -fno-omit-frame-pointer\n' > "$O/cc"
    chmod +x "$O/cc"
    CC="$T/$O/cc" nice ./build.sh --host > "$O/build.log" 2>&1 || { tail -5 "$O/build.log"; exit 2; }
    P=$(ls app/build/host/*_host | head -1)
    mv "$P" "$H"
    [ -f "$O/plain_host" ] && mv "$O/plain_host" "$P"
    [ "$(nm "$H" | grep -c __asan)" -gt 0 ] || { echo "san_sc: no sanitizer in it" >&2; exit 2; }
fi
export O ASAN_OPTIONS=detect_leaks=0:halt_on_error=0:detect_stack_use_after_return=0 UBSAN_OPTIONS=print_stacktrace=1
one() {                                  # NAME [VAR=VALUE ..]
    s=$1; shift
    env "$@" nice timeout -k 5 600 "$H" "tests/scenarios/$s.txt" "$O/o" > "$O/$s.log" 2>&1
    echo "$s $? $(grep -c 'ERROR: AddressSanitizer' "$O/$s.log") $(grep -c 'runtime error' "$O/$s.log")" >> "$O/_res"
}
export -f one
printf '%s\n' "$L0" | xargs -P "$J" -d '\n' -I{} bash -c 'one {}'
rm -rf "$O/o"
awk '{n++; if ($2 > 1) c = c " " $1 "(" $2 ")"; if ($3) a = a " " $1; if ($4) u = u " " $1}
     END {printf "san_sc: %d scenarios; address:%s; undefined:%s; crashed:%s\n", n, a ? a : " none", u ? u : " none", c ? c : " none"
          exit a || u || c ? 1 : 0}' "$O/_res"
