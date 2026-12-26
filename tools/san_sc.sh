#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# Every scenario of the CI's list under the address and undefined behaviour sanitizers (23 Dec 2026; the list tests/ci_list.txt, the CUSTOMs'
# tests/ci_custom.txt, read by tools/ci.py: an empty one is an error). The simulator is built twice: with them in
# app/build/host_san, the plain one put back in its place.
# Its frames fall on EVEN milliseconds (24 Dec 2026): the plain simulator draws every 16 ms from its first one on, so always on an odd one, and
# `t = now | 1u` (0: none) compared with the same pass's `now` is -1, "long ago", one pass in two on the FM-1 and never there. So what falls here
# and not in tools/ci_sc.sh is a fault of that kind, or a check that hangs on a millisecond.
#   tools/san_sc.sh [TREE] [JOBS] [build]     ("build": built again even if it is there)
# A line a scenario in app/build/san/_res: name, exit code, AddressSanitizer's reports, UBSan's. Exit 1: a report, a crash, or a scenario that
# falls and isn't in tests/ci_falls.txt.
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
    sed 's/^static uint32_t ui_due;/static uint32_t ui_due = 2u;/' base/host/plat_host.c > "$O/plat_host.c"
    grep -q '^static uint32_t ui_due = 2u;' "$O/plat_host.c" || { echo "san_sc: base/host/plat_host.c's ui_due isn't written so any more" >&2; exit 2; }
    cat > "$O/cc" <<EOF
#!/bin/bash
a=()
for x in "\$@"; do
    case \$x in */host/plat_host.c) a+=("$T/$O/plat_host.c" "-I\$(dirname "\$x")") ;; *) a+=("\$x") ;; esac
done
exec cc "\${a[@]}" '-DLOAF_VERSION="1.0.100 NEW 100"' -fsanitize=address,undefined -fno-sanitize-recover=address -g -fno-omit-frame-pointer
EOF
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
# (26 Dec 2026) breaks of one's own and a long name for the version (above): SETUP's line ran past its place with both, a crash on the FM-1
mkdir -p app/build/scenarios
if HOST_BIN="$H" sh tests/custom_break.sh > "$O/custom_break.log" 2>&1; then x=0; else x=9; fi
echo "custom_break $x $(cat "$O/custom_break.log" app/build/custom/run.log | grep -c 'ERROR: AddressSanitizer') $(grep -c 'runtime error' app/build/custom/run.log)" >> "$O/_res"
awk '{n++; if ($2 > 1) c = c " " $1 "(" $2 ")"; if ($3) a = a " " $1; if ($4) u = u " " $1}
     END {printf "san_sc: %d scenarios; address:%s; undefined:%s; crashed:%s\n", n, a ? a : " none", u ? u : " none", c ? c : " none"
          exit a || u || c ? 1 : 0}' "$O/_res" > "$O/_said"
R=$?
python3 tools/ci.py judge scenarios "$O/_res" "$O" || R=1
cat "$O/_said"
exit $R
