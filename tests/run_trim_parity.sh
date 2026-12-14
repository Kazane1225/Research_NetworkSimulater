#!/usr/bin/env bash
# Builds tests/trim_parity.c against src/ with Emscripten for node, then checks that the
# incremental edit paths produce the same state as rebuilding from round 0 after every edit.
#   tests/run_trim_parity.sh [SEEDS]          parity check on the working tree
#   OUT=dir tests/run_trim_parity.sh          keep the build in dir (default: a temp dir)
set -euo pipefail

root="$(cd "$(dirname "$0")/.." && pwd)"
seeds="${1:-400}"
out="${OUT:-$(mktemp -d)}"
mkdir -p "$out"

emcc -O2 -sUSE_SDL=3 -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=2gb \
  -sSTACK_SIZE=1mb -sEXIT_RUNTIME=1 \
  "$root/tests/trim_parity.c" \
  "$root/src/queue.c" "$root/src/vector.c" "$root/src/history_tree.c" "$root/src/entity.c" \
  "$root/src/examples.c" "$root/src/network.c" "$root/src/auxdata.c" \
  "$root/src/stabilizing_algo.c" "$root/src/terminating_algo.c" "$root/src/compute_job.c" \
  -o "$out/trim_parity.js"

node "$out/trim_parity.js" inc "$seeds" > "$out/inc.txt"
node "$out/trim_parity.js" full "$seeds" > "$out/full.txt"

tail -n 1 "$out/inc.txt"
if diff -q "$out/inc.txt" "$out/full.txt" > /dev/null; then
  echo "PASS: incremental edits match a rebuild from round 0 ($seeds seeds)"
else
  echo "FAIL: incremental edits differ from a rebuild from round 0; first differences:"
  diff "$out/inc.txt" "$out/full.txt" | head -n 20
  exit 1
fi
