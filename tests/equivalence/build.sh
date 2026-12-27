#!/bin/bash
# Build iso_compare against two versions of the simulator's src/.
#   tests/equivalence/build.sh [ORIG_REF] [CUR_REF]
# ORIG_REF defaults to origin/main (Original: per-agent views merged with MergeHistoryTrees),
# CUR_REF to origin/feature/improve_algorithm (Current: direct construction).
# Output in $ISO_WORK (default /tmp/iso): orig/iso.js and cur/iso.js, run with node.
set -euo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
source "$HERE/../lib/build.sh"
WORK="${ISO_WORK:-/tmp/iso}"
extract_ref "${1:-origin/main}" "$WORK/orig"
extract_ref "${2:-origin/feature/improve_algorithm}" "$WORK/cur"
cat "$WORK/orig/ref.txt" "$WORK/cur/ref.txt" | tee "$WORK/refs.txt"
for v in orig cur; do build_node_js "$WORK/$v" "$WORK/$v/iso.js" "$HERE/iso_compare.c"; echo "built $v"; done
