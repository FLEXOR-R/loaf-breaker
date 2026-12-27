#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# What the CI runs beside the scenarios (24 Dec 2026: loaf.yml's own steps, and by hand):
#   sim    the texts' framing (tools/layout_check.sh), a break change's holes, a page's door alone on its page (tests/glide_holes.sh,
#          doors_alone.sh; not on an edition), the update loader's screen on a stand-in panel
#   tests  the site's pages and links, tests/*.sh (an edition runs those that hold for it)
# Judged as the scenarios are (tools/ci.py): one that falls and is in tests/ci_falls.txt is a warning, one that falls and isn't is the
# error. JOBS: layout_check's scenarios at a time. ./build.sh --host first (atelier_page: the package too).
#   tools/ci_rest.sh [TREE] [sim|tests|all] [SHOTS]     logs: app/build/tlog
set -u
T=$(cd "${1:-.}" && pwd) || exit 2
P=${2:-all}
cd "$T" || exit 2
S=${3:-app/build/shots}
L=app/build/tlog
E=$(python3 tools/ci.py edition) || exit 2
if [ -z "${PYTHON:-}" ]; then PYTHON=python3; /usr/bin/python3 -c 'import PIL' 2>/dev/null && PYTHON=/usr/bin/python3; fi
export PYTHON
rm -rf "$L"; mkdir -p "$L" "$S"
run() {                                  # NAME COMMAND ..
    n=$1; shift; t0=$(date +%s)
    nice "$@" > "$L/$n.log" 2>&1; r=$?
    [ $r = 0 ] && grep -q "here, skipped$" "$L/$n.log" && r=-          # (no Playwright here: it says so and passes)
    k=$(sed -n 's/^\([0-9][0-9]*\) left$/\1/p' "$L/$n.log" | tail -1)   # (layout_check's count: what it may leave for now)
    echo "$n $r $(( $(date +%s) - t0 )) $k" >> "$L/_res"
}
loader() {
    cc -std=c99 -Wall -I tests/loader/src tests/loader/src/preview.c -o app/build/ldr_preview && (cd "$S" && "$T/app/build/ldr_preview") || return 1
    "$PYTHON" -c 'import sys; from PIL import Image; [Image.open(f"{sys.argv[1]}/{n}.ppm").save(f"{sys.argv[1]}/{n}.png") for n in sys.argv[2:]]' \
        "$S" ldr_wait ldr_0 ldr_50 ldr_lost ldr_100 ldr_done && rm -f "$S"/*.ppm
}
export -f loader; export S T
if [ "$P" != tests ]; then
    run layout tools/layout_check.sh app/build/layout
    [ "$E" != public ] || run glide_holes sh tests/glide_holes.sh
    [ "$E" != public ] || run doors_alone sh tests/doors_alone.sh
    run loader bash -c loader
fi
if [ "$P" != sim ]; then
    case $E in                           # (KICKER: no bank, the synthesised clock counts as a break; a CUSTOM: no drum kit, its
        kicker) W="doors_grep page_parity" ;;   # Studio hides what it leaves out: the public's checks of them don't hold)
        public) W="doors_grep bank_same custom_break break_order page_parity lib_same editor_link drum_kit import_page studio_page live_page order_page atelier_page" ;;
        *)      W="doors_grep bank_same custom_break break_order page_parity lib_same live_page order_page atelier_page" ;;
    esac
    [ "$E" != public ] || W="$W map_page moved_page site_words backup_page web_build"   # (the site's map, "What moved" and the manual's names, held to the public version's pages; its emulator)
    for t in $W; do run "$t" sh "tests/$t.sh"; done
fi
[ -n "${3:-}" ] || rm -rf "$S"
python3 tools/ci.py judge tests "$L/_res" "$L"
