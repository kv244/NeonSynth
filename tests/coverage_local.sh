#!/usr/bin/env bash
# NeonSynth - Copyright (C) 2026 Razvan Julian Petrescu
# SPDX-License-Identifier: AGPL-3.0-only
# Licensed under the GNU Affero General Public License v3; see LICENSE.
#
# Line coverage of src/ by the unit tests, built and measured the way CI's coverage job does
# (Clang source-based coverage, Debug), then checked by tests/coverage_gate.py.
#
#   bash tests/coverage_local.sh [--write-baseline] [--keep-stale] [--dry-run]
#
# First it clears stale builds, so a coverage build (about 3 GB) does not run the disk full
# (it did on 29 Nov 2026): every build*/ directory in another worktree of this repository whose
# branch is already merged into origin/master. The latest release's worktree (v1.13.0 -> v113)
# keeps its build/, the local reference for tests/compare_versions.py; its other build
# directories go. This worktree's own build-cov/ is kept (ccache and Ninja make the rebuild
# incremental), only its old profiles are removed. --keep-stale skips the clearing; --dry-run
# lists what would be cleared and stops.
#
# Needs clang, llvm-profdata and llvm-cov, and JUCE_DIR set (as for any build). With
# --write-baseline, tests/coverage-baseline.json is rewritten from this run (do that at each
# release, from the tagged source).
set -euo pipefail

ROOT=$(git rev-parse --show-toplevel)
cd "$ROOT"
WRITE_BASELINE=0; KEEP_STALE=0; DRY_RUN=0
for arg in "$@"; do
    case $arg in
        --write-baseline) WRITE_BASELINE=1 ;;
        --keep-stale)     KEEP_STALE=1 ;;
        --dry-run)        DRY_RUN=1 ;;
        *) echo "unknown option: $arg"; exit 2 ;;
    esac
done
: "${JUCE_DIR:?set JUCE_DIR to your JUCE checkout}"

clear_stale_builds() {
    git fetch -q origin "+refs/heads/master:refs/remotes/origin/master"   # origin/master as it is now
    local tag latest   # the newest release tag on GitHub (local tags can be stale)
    tag=$(git ls-remote --tags --refs origin 'v*' | sed 's|.*refs/tags/||' | sort -V | tail -1)   # v1.13.0
    latest=$(echo "$tag" | sed -E 's/^v([0-9]+)\.([0-9]+)\..*/v\1\2/')              # v113
    local before; before=$(df -Pk "$ROOT" | awk 'NR==2 {print $4}')
    # Each worktree with a branch: "<path> refs/heads/<branch>" (detached ones are skipped).
    git worktree list --porcelain | awk '/^worktree /{p=$2} /^branch /{print p" "$2}' |
    while read -r path ref; do
        branch=${ref#refs/heads/}
        [ "$path" = "$ROOT" ] && continue
        git merge-base --is-ancestor "$ref" origin/master 2>/dev/null || continue
        for dir in "$path"/build*/; do
            [ -d "$dir" ] || continue
            if [ "$branch" = "$latest" ] && [ "$(basename "$dir")" = "build" ]; then
                continue                                   # the latest release's reference build
            fi
            echo "clearing stale build: $dir ($(du -sh "$dir" | cut -f1); $branch is merged)"
            [ "$DRY_RUN" = 1 ] || rm -rf "$dir"
        done
    done
    local after; after=$(df -Pk "$ROOT" | awk 'NR==2 {print $4}')
    echo "stale builds cleared: $(( (after - before) / 1024 )) MB freed, $(( after / 1024 )) MB free"
}

[ "$KEEP_STALE" = 1 ] || clear_stale_builds
[ "$DRY_RUN" = 0 ] || exit 0

BUILD=build-cov
cmake -S . -B "$BUILD" -G Ninja \
    -DCMAKE_C_COMPILER=clang -DCMAKE_CXX_COMPILER=clang++ \
    -DJUCE_DIR="$JUCE_DIR" -DCMAKE_BUILD_TYPE=Debug \
    -DNEONSYNTH_BUILD_TESTS=ON -DNEONSYNTH_COVERAGE=ON > /dev/null
cmake --build "$BUILD" --target unit_tests
rm -rf "$BUILD/profiles"
LLVM_PROFILE_FILE="$ROOT/$BUILD/profiles/%p.profraw" ctest --test-dir "$BUILD" --output-on-failure -j2

llvm-profdata merge -sparse "$BUILD"/profiles/*.profraw -o "$BUILD/coverage.profdata"
objects=()
for exe in "$BUILD"/*_artefacts/Debug/*; do
    [ -f "$exe" ] && [ -x "$exe" ] && objects+=(-object "$exe")   # test programs, not plugin folders
done
ignore="(/JUCE/|$JUCE_DIR|/usr/|$BUILD/|tests/)"
llvm-cov export "${objects[@]}" -instr-profile="$BUILD/coverage.profdata" -ignore-filename-regex="$ignore" \
    -summary-only > "$BUILD/coverage-summary.json"

if [ "$WRITE_BASELINE" = 1 ]; then
    python3 tests/coverage_gate.py "$BUILD/coverage-summary.json" --write-baseline
fi
python3 tests/coverage_gate.py "$BUILD/coverage-summary.json"
