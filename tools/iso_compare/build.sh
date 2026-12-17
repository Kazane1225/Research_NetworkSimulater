#!/bin/bash
# Build iso_compare against two versions of the simulator's src/.
#
#   tools/iso_compare/build.sh [ORIG_REF] [CUR_REF]
#
# ORIG_REF defaults to origin/main (Original: per-agent views merged with MergeHistoryTrees),
# CUR_REF to origin/feature/improve_algorithm (Current: direct construction).
# Needs emcc on PATH and SDL3_INCLUDE pointing at a directory that contains SDL3/SDL.h
# (only the headers are used; SDL functions the simulator calls are stubbed or left undefined).
# Output goes to $ISO_WORK (default /tmp/iso): orig/iso.js and cur/iso.js, run with node.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
REPO="$(git -C "$HERE" rev-parse --show-toplevel)"
ORIG_REF="${1:-origin/main}"
CUR_REF="${2:-origin/feature/improve_algorithm}"
WORK="${ISO_WORK:-/tmp/iso}"
: "${SDL3_INCLUDE:?set SDL3_INCLUDE to a directory containing SDL3/SDL.h}"

rm -rf "$WORK"; mkdir -p "$WORK/orig" "$WORK/cur"
git -C "$REPO" archive "$ORIG_REF" src | tar -x -C "$WORK/orig"
git -C "$REPO" archive "$CUR_REF" src networks | tar -x -C "$WORK/cur"
echo "orig = $ORIG_REF ($(git -C "$REPO" rev-parse --short "$ORIG_REF"))" > "$WORK/refs.txt"
echo "cur  = $CUR_REF ($(git -C "$REPO" rev-parse --short "$CUR_REF"))" >> "$WORK/refs.txt"
cat "$WORK/refs.txt"

for v in orig cur; do
  srcs=()
  for f in queue vector history_tree entity examples network auxdata stabilizing_algo terminating_algo; do
    [ -f "$WORK/$v/src/$f.c" ] && srcs+=("$WORK/$v/src/$f.c")
  done
  emcc -O2 -I "$SDL3_INCLUDE" -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4gb \
    -sSTACK_SIZE=4mb -sEXIT_RUNTIME=1 -sERROR_ON_UNDEFINED_SYMBOLS=0 -sNODERAWFS=1 \
    -I "$WORK/$v/src" "$HERE/iso_compare.c" "${srcs[@]}" -o "$WORK/$v/iso.js" 2>&1 \
    | grep -iE "error" || true
  [ -f "$WORK/$v/iso.js" ] || { echo "build $v failed"; exit 1; }
  echo "built $v"
done
