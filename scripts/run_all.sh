#!/bin/bash
# Run every suite against the current refs and print one RESULT line per suite.
#   scripts/run_all.sh [quick|full]
#     quick (default): equivalence 2000 seeds (n<=9, R<=30), incremental 300+40 sequences,
#                      static locale check, e2e page test
#     full:            also the heavy equivalence batch (n<=40, R<=100, 300 seeds)
# Refs: ORIG_REF (origin/main), CUR_REF (origin/feature/improve_algorithm). Work dir: $TEST_WORK.
# Exit status: number of failed suites. Compare the summaries with baseline/ (see README).
set -uo pipefail
ROOT="$(cd "$(dirname "$0")/.." && pwd)"
LEVEL="${1:-quick}"
ORIG_REF="${ORIG_REF:-origin/main}"; CUR_REF="${CUR_REF:-origin/feature/improve_algorithm}"
WORK="${TEST_WORK:-/tmp/history-tree-tests}"; mkdir -p "$WORK"
source "$ROOT/scripts/setup.sh" > /dev/null
git -C "$ROOT" fetch -q origin 2>/dev/null || true
failed=0
run(){ local name="$1"; shift; echo "### $name"; "$@" 2>&1 | tee "$WORK/$name.log" | tail -n 60; [ "${PIPESTATUS[0]}" = 0 ] || failed=$((failed+1)); }

export ISO_WORK="$WORK/equivalence"
run build-equivalence "$ROOT/tests/equivalence/build.sh" "$ORIG_REF" "$CUR_REF"
run equivalence "$ROOT/tests/equivalence/compare.sh" 2000
if [ "$LEVEL" = full ]; then
  ISO_MAXN=40 ISO_MAXR=100 ISO_SEED0=100000 run equivalence-heavy "$ROOT/tests/equivalence/compare.sh" 300
fi
EDIT_WORK="$WORK/incremental" run incremental "$ROOT/tests/incremental/run.sh" 300 40 "$CUR_REF"
rm -rf "$WORK/site"; mkdir -p "$WORK/site"
git -C "$ROOT" archive "$CUR_REF" website src | tar -x -C "$WORK/site"
run locales node "$ROOT/tests/static/check_locales.js" "$WORK/site/website" "$WORK/site/src"
run e2e node "$ROOT/tests/e2e/page.test.js" "$WORK/site/website"
echo "### summary"; grep -h '^RESULT' "$WORK"/*.log
exit $failed
