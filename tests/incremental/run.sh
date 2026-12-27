#!/bin/bash
# Incremental-edit parity of Current. See edit_parity.c.
#   tests/incremental/run.sh [SEEDS] [BIG_SEEDS] [REF]
# Three batches: small (n<=9, R<=30, any edits), assume (one leader, edits that keep the
# algorithms' assumptions), big (n<=40, R<=100). Each runs in inc and full mode; then a short
# AddressSanitizer run of the small batch.
# Hard failures (exit 1): a tree/leaf/vista/order-siblings difference, duplicate labels,
# a check line (wrongCounted/badGuess/notConverged) on a step marked assume=1, a different root
# output on assume=1, a crash or an ASan report. Algorithm differences that come with a different
# red-edge order are reported as "soft" (see baseline/known_differences.md, K3).
set -uo pipefail
HERE="$(cd "$(dirname "$0")" && pwd)"
source "$HERE/../lib/build.sh"
SEEDS="${1:-300}"; BIG="${2:-40}"; REF="${3:-origin/feature/improve_algorithm}"
WORK="${EDIT_WORK:-/tmp/edit_parity}"
extract_ref "$REF" "$WORK/src"; cat "$WORK/src/ref.txt"
build_node_js "$WORK/src" "$WORK/ep.js" "$HERE/edit_parity.c" || exit 1
build_node_js "$WORK/src" "$WORK/ep_asan.js" -g -fsanitize=address -sINITIAL_MEMORY=512mb "$HERE/edit_parity.c" || exit 1
fail=0
for batch in small assume big; do
  s=$SEEDS; extra=""
  [ $batch = big ] && { s=$BIG; extra=big; }
  [ $batch = assume ] && extra=assume
  for mode in inc full; do
    node "$WORK/ep.js" $mode "$s" $extra > "$WORK/$mode.$batch.txt" 2> "$WORK/$mode.$batch.err" \
      || { echo "!! $batch/$mode crashed:"; grep -v '^    at' "$WORK/$mode.$batch.err" | head -5; fail=1; }
  done
  echo "== $batch: $(tail -n1 "$WORK/inc.$batch.txt")"
  grep '^RESTORE_DIFF' "$WORK/inc.$batch.txt" | awk '{print $NF}' | sort | uniq -c | sed 's/^/   restore-from-scratch differences by kind: /'
  # check lines appear only when nonzero; drop them (and RESTORE_DIFF) before lining the outputs up
  CHECKS='^(RESTORE_DIFF|  (wrongCounted|badGuess|notConverged) )'
  sed '$d' "$WORK/inc.$batch.txt" | grep -vE "$CHECKS" > "$WORK/a"; sed '$d' "$WORK/full.$batch.txt" | grep -vE "$CHECKS" > "$WORK/b"
  [ "$(wc -l < "$WORK/a")" = "$(wc -l < "$WORK/b")" ] || { echo "!! $batch: inc and full have different line counts"; fail=1; }
  paste -d'|' "$WORK/a" "$WORK/b" | awk -F'|' -v batch=$batch '
    /^step/{h=$0} $1!=$2 && $1~/^  /{split($1,o," "); split($2,c," "); a=(h~/assume=1/)?"assume=1":"assume=0";
      k=o[1]; if(k=="order")k=(o[3]!=c[3])?"order-siblings":"order-redEdges";
      if(k~/^algo/)k=k (o[4]==c[4]?" sameRoot":" diffRoot");
      n[k" "a]++}
    END{for(k in n)print "   inc vs full:", n[k], k}' | sort -k4 | tee "$WORK/diff.$batch.txt"
  grep -qE ' (tree|leaf|vista|order-siblings) |diffRoot assume=1' "$WORK/diff.$batch.txt" && fail=1
  awk '/^step/{a=($0~/assume=1/)} /^  (wrongCounted|badGuess|notConverged) /{print "   check lines (inc):", $1, a?"assume=1":"assume=0"}' "$WORK/inc.$batch.txt" | sort | uniq -c | sed 's/^ */   /'
  awk '/^step/{a=($0~/assume=1/)} a && /^  (wrongCounted|badGuess|notConverged) /{f=1} END{exit !f}' "$WORK/inc.$batch.txt" && fail=1
  grep -q '^PROBLEM' "$WORK/inc.$batch.txt" && fail=1
done
node "$WORK/ep_asan.js" inc "$(( SEEDS / 3 + 1 ))" > "$WORK/asan.txt" 2> "$WORK/asan.err" \
  || { echo "!! ASan run failed:"; grep -v '^    #' "$WORK/asan.err" | head -20; fail=1; }
echo "== asan: $(tail -n1 "$WORK/asan.txt")"
[ $fail = 0 ] && echo "RESULT incremental PASS" || echo "RESULT incremental FAIL"
exit $fail
