#!/bin/bash
# SPDX-License-Identifier: MPL-2.0
# A VERSION for FLEXOR's two FM-1s (25 Dec 2026, docs/notes/publishing.md): dev, the public one (perso/next, which is dev), the BLACK
# (perso/next-black: dev and tools/custom_commit.py's one commit). From a tree whose changes are committed on dev (or on a branch dev
# moves forward to).
#   tools/version.sh check [quick]   everything that can fall, on this commit, three things at a time, in copies of their own (nothing is
#                                    built in base/ twice at once): engine, scenarios, both FM-1 builds, the BLACK's scenarios and texts, the
#                                    site's tests; quick: without the site's tests and the framing of every page. A line a row, exit 1 one falls
#   tools/version.sh push            docs/TEST_NO one more, dev, perso/next, perso/next-black pushed (nothing on loaf, ever)
#   tools/version.sh links           the drafts' direct links, and which commit's runs have finished
#   tools/version.sh rehearse        the release's own steps (loaf.yml, on loaf) on a copy of this commit, with the number the next one will have:
#                                    the package, the pictures, the browser emulator (emcc in PATH, EM_CONFIG), the site walked through. Nothing is
#                                    sent; the site stays in W/rel/site
# OWNERS=.../owners.py: other players' saves too (not in the repository). W: where the copies go (deleted after; KEEP=1 keeps them).
set -u
T=$(git rev-parse --show-toplevel) || exit 2
cd "$T" || exit 2
R=https://github.com/FLEXOR-R/loaf-breaker
W=${W:-$(dirname "$T")/version-check}
export JIELI_TOOLCHAIN=${JIELI_TOOLCHAIN:-$HOME/.jieli/toolchain} AC79_SDK=${AC79_SDK:-$HOME/fw-AC79_AIoT_SDK}
BLACK="BLACK SPLASH SFX VINYL STUDIO DRUMS"
copy() {                                 # a copy of this commit, its own base/ (tests/*.sh ask git: a repository of its own)
    rm -rf "$1"; mkdir -p "$1/base"
    git archive HEAD | tar -C "$1" -xf - && (cd base && tar --exclude=.git -cf - .) | tar -C "$1/base" -xf - &&
        (cd "$1" && git init -q && git add -A . && git -c user.name=c -c user.email=c commit -q -m c)
}
row() { printf '%s  %s\n' "$(date +%H:%M:%S)" "$*"; }
sc() { nice tools/ci_sc.sh . 2 "" 2>&1 | grep '^scenarios\|FALLS\|TAKE\|DIDN' | cut -c1-200; return "${PIPESTATUS[0]}"; }
image() { nice ./build.sh > fm1.log 2>&1 || { row "$1: THE FM-1 BUILD FALLS"; tail -4 fm1.log; return 1; }
          row "$1: $(grep 'ok    image' fm1.log | sed 's/^ *ok *//' | cut -c1-150)"; }
lane_public() { cd "$W/public" || return 2; local b=0 r
    nice ./build.sh test > engine.log 2>&1 && row "engine: good" || { b=1; row "ENGINE FALLS"; tail -3 engine.log; }
    r=$(sc) || b=1; row "public, $r"     # (27 Dec 2026: the row's own exit was asked: GOOD with a scenario fallen)
    [ -z "${OWNERS:-}" ] || { nice python3 "$OWNERS" app/build/host/loaf-breaker_host > owners.log 2>&1; row "owners' saves: $(tail -1 owners.log)"; }
    return $b; }
lane_fm1() { cd "$W/fm1" || return 2; local b=0 r
    image public || b=1
    cd "$W/black" || return 2
    image BLACK || b=1
    nice ./build.sh test > engine.log 2>&1 && row "BLACK, engine: good" || { b=1; row "BLACK, ENGINE FALLS"; tail -3 engine.log; }   # (28 Dec 2026: GitHub alone built it)
    r=$(sc) || b=1; row "BLACK, $r"
    JOBS=2 nice tools/layout_check.sh > layout.log 2>&1 && row "BLACK, its texts: 0 left" || { b=1; row "BLACK, ITS TEXTS: $(grep ' left$' layout.log)"; }   # (26 Dec 2026: GitHub alone looked)
    return $b; }
lane_rest() { cd "$W/rest" || return 2
    # (the atelier's test takes the fm1 lane's package, made minutes before it gets there: without one it was skipped, here as on GitHub,
    # where no page is tried at all: no browser. 26 Dec 2026)
    AT_PKG="$W/fm1/app/build/loaf-breaker.fwsc" JOBS=2 nice tools/ci_rest.sh . all > rest.log 2>&1; local b=$?
    row "$(grep '^tests\|FALLS\|TAKE\|DIDN' rest.log | cut -c1-240)"; return $b; }
case ${1:-} in
check)
    git diff --quiet HEAD || { echo "version.sh: changes not committed"; exit 2; }
    row "$(git log --oneline -1 | cut -c1-90)"
    [ "${2:-}" = quick ] && L="public fm1 black" || L="public fm1 black rest"
    for d in $L; do copy "$W/$d" || exit 2; done
    (cd "$W/black" && python3 tools/custom_commit.py $BLACK > cu.log 2>&1) || { echo "custom_commit falls"; exit 2; }
    for d in $L; do                      # (the simulators, all at once: 15 s)
        [ "$d" = fm1 ] || (cd "$W/$d" && nice ./build.sh --host > host.log 2>&1 || echo "$d: THE SIMULATOR FALLS") &
    done; wait
    bad=0; p=()
    lane_public & p+=($!); lane_fm1 & p+=($!)
    [ "${2:-}" = quick ] || { lane_rest & p+=($!); }
    for i in "${p[@]}"; do wait "$i" || bad=1; done
    [ -n "${KEEP:-}" ] || rm -rf "$W"
    [ $bad = 0 ] && row "GOOD" || row "TO LOOK AT (KEEP=1: the logs in $W)"; exit $bad ;;
push)
    git diff --quiet HEAD || { echo "version.sh: changes not committed"; exit 2; }
    git remote set-url origin $R && git fetch -q origin dev || exit 1
    git merge-base --is-ancestor origin/dev HEAD || { echo "version.sh: origin/dev has commits this tree hasn't"; exit 2; }
    n=$(($(cat docs/TEST_NO) + 1)); echo $n > docs/TEST_NO
    M=$'Co-Authored-By: Claude Opus 5.6 <noreply@anthropic.com>'${SESSION:+$'\n'"Claude-Session: $SESSION"}
    C="git -c user.email=noreply@anthropic.com -c user.name=Claude commit -q"
    $C -m "VERSION $n: docs/TEST_NO" -m "$M" docs/TEST_NO || exit 1
    d=$(git rev-parse HEAD); b=$(mktemp -d)/black
    git worktree add -q --detach "$b" "$d" && cd "$b" && python3 tools/custom_commit.py $BLACK > /dev/null &&
        git add app/lb_custom.h breaks/breaks.txt && $C -m "CUSTOM BLACK on VERSION $n" -m "$M" && k=$(git rev-parse HEAD) || exit 1
    cd "$T" && git worktree remove --force "$b"
    git push -q origin "$d:dev" && git push -q -f origin "$d:perso/next" "$k:perso/next-black" || exit 1
    echo "VERSION $n: dev and perso/next $(git rev-parse --short "$d"), perso/next-black $(git rev-parse --short "$k"); then: tools/version.sh links" ;;
rehearse)
    git diff --quiet HEAD || { echo "version.sh: changes not committed"; exit 2; }
    [ -s tests/ci_falls.txt ] && grep -qv '^#' tests/ci_falls.txt && { echo "tests/ci_falls.txt: on loaf nothing may fall"; exit 1; }
    git remote set-url origin $R && git fetch -q origin loaf && git merge-base --is-ancestor FETCH_HEAD HEAD ||
        { echo "loaf isn't behind this commit: no fast-forward"; exit 1; }
    v=$(scripts/loaf_version.sh next) && p=$(scripts/loaf_version.sh pkg "$v") || exit 1   # (asks origin's tags)
    row "$(git log --oneline -1 | cut -c1-60): the next release is $v, package $p"
    export PYTHON=${PYTHON:-/usr/bin/python3}
    copy "$W/rel" && copy "$W/web" || exit 2
    for d in rel web; do printf '#define LOAF_VERSION "%s"\n' "$v" > "$W/$d/app/loaf_version.h"; done   # (as loaf.yml: the number on every screen)
    (cd "$W/web" && nice ./build.sh --web --release "$p" > web.log 2>&1) & e=$!   # (the emulator apart: the two builds share base/)
    cd "$W/rel" || exit 2
    nice ./build.sh --release "$p" > fm1.log 2>&1 || { row "THE FM-1 BUILD FALLS"; tail -4 fm1.log; exit 1; }
    row "firmware: $(grep 'ok    image' fm1.log | sed 's/^ *ok *//' | cut -c1-60)"
    nice ./build.sh --host --release "$p" > host.log 2>&1 && nice sh tools/site_shots.sh > shots.log 2>&1 && row "$(tail -2 shots.log | tr '\n' ';')" ||
        { row "THE PICTURES FALL"; tail -3 shots.log host.log; exit 1; }
    wait $e || { row "THE EMULATOR FALLS"; tail -4 "$W/web/web.log"; exit 1; }
    cp -r "$W/web/app/build/emu" app/build/ && $PYTHON base/tools/make_site.py app "app/build/loaf-breaker-$p.fwsc" "$v" site > site.log 2>&1 &&
        $PYTHON tools/site_style.py site >> site.log 2>&1 || { row "THE SITE FALLS"; tail -4 site.log; exit 1; }
    row "site: $(du -sh site | cut -f1), $(find site -name index.html | wc -l) pages"
    node tests/site_page.mjs site > walk.log 2>&1 && row "walked: $(tail -1 walk.log | cut -c1-150)" || { row "THE WALK FALLS"; tail -4 walk.log; exit 1; }
    row "GOOD: git push origin dev:loaf would make $v" ;;
links)
    for b in dev perso/next perso/next-black; do
        printf '%-17s %s\n' $b "$(gh run list -R FLEXOR-R/loaf-breaker -b $b -L 1 --json headSha,status,conclusion -q '.[0]|"\(.headSha[0:8]) \(.status) \(.conclusion)"')"
    done
    gh api 'repos/FLEXOR-R/loaf-breaker/releases?per_page=30' --jq '.[]|select(.draft)|select(.name|test("TEST|next"))|"\(.name)  \(.created_at)\n  \(.assets[].browser_download_url)"' ;;
*)  sed -n '3,/^set -u/{/^set/d;s/^# \{0,1\}//;p;}' "$0"; exit 2 ;;
esac
