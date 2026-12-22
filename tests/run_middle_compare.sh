#!/usr/bin/env bash
# Time one middle-round insert on Prev (origin/main: full view-merge) and on this tree.
#   tests/run_middle_compare.sh [REPS] [network.txt ...]
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
reps="${1:-5}"
shift || true
if [[ $# -eq 0 ]]; then
  set -- \
    "$root/networks/RegularStatic.txt" \
    "$root/networks/NORRIS03.txt" \
    "$root/networks/TerminatingWorstCase.txt" \
    "$root/networks/StabilizingCounterexample.txt"
fi

prev="${PREV_SRC:-}"
if [[ -z "$prev" ]]; then
  prev="$(mktemp -d)"
  git -C "$root" archive origin/main src | tar -x -C "$prev"
  prev="$prev/src"
fi

build(){
  local label="$1" src="$2" flag="$3" out="$4"
  emcc -O2 -sUSE_SDL=3 -sENVIRONMENT=node -sNODERAWFS=1 \
    -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=2gb -sSTACK_SIZE=1mb -sEXIT_RUNTIME=1 \
    -I "$src" $flag \
    "$root/tests/middle_compare.c" \
    "$src/queue.c" "$src/vector.c" "$src/history_tree.c" "$src/entity.c" \
    "$src/examples.c" "$src/network.c" "$src/auxdata.c" \
    "$src/stabilizing_algo.c" "$src/terminating_algo.c" \
    -o "$out/middle_compare.js"
  echo "built $label"
}

out_prev="${OUT_PREV:-/tmp/mid_prev}"
out_cur="${OUT_CUR:-/tmp/mid_cur}"
mkdir -p "$out_prev" "$out_cur"
build prev "$prev" "" "$out_prev"
build current "$root/src" "-DCURRENT" "$out_cur"

for f in "$@"; do
  echo "==== $(basename "$f") ===="
  echo -n "prev    "
  node "$out_prev/middle_compare.js" "$f" "$reps"
  echo -n "current "
  node "$out_cur/middle_compare.js" "$f" "$reps"
done
