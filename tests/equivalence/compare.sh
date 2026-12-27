#!/bin/bash
# Run both builds on the same inputs and summarise the differences.
#   tests/equivalence/compare.sh SEEDS [network files...]
# Environment: ISO_WORK (where build.sh put the builds), ISO_MAXN, ISO_MAXR, ISO_SEED0.
# Raw outputs stay in $ISO_WORK/orig.txt and $ISO_WORK/cur.txt. Exit status 1 when a hard
# failure is found (tree/leaf/vista difference, duplicate labels, a check line on lseed/cseed).
set -euo pipefail
WORK="${ISO_WORK:-/tmp/iso}"
SEEDS="${1:-500}"; shift || true
if [ $# -eq 0 ]; then set -- "$WORK"/cur/networks/*.txt; fi

node "$WORK/orig/iso.js" "$SEEDS" "$@" > "$WORK/orig.txt"
node "$WORK/cur/iso.js" "$SEEDS" "$@" > "$WORK/cur.txt"
# per-build check lines appear only when nonzero, so drop them before lining the files up
CHECKS='^  (wrongCounted|badGuess|notConverged|boundMiss|boundWorst) '
grep -vE "$CHECKS" "$WORK/orig.txt" > "$WORK/orig.main.txt"
grep -vE "$CHECKS" "$WORK/cur.txt" > "$WORK/cur.main.txt"
fail=0

echo "== problems (duplicate canonical labels inside a level; must be 0)"
grep '^problems' "$WORK/orig.txt" "$WORK/cur.txt"
grep -q '^problems 0' "$WORK/orig.txt" && grep -q '^problems 0' "$WORK/cur.txt" || fail=1
if [ "$(wc -l < "$WORK/orig.main.txt")" != "$(wc -l < "$WORK/cur.main.txt")" ]; then
  echo "!! the two outputs have different line counts; compare $WORK/orig.main.txt and $WORK/cur.main.txt by hand"
  exit 2
fi
echo "== coverage"
awk '/^[^ ]/ && / n=/{nets++; for(i=1;i<=NF;i++){if($i~/^n=/){split($i,a,"=");n=a[2]} if($i~/^R=/){split($i,b,"=");R=b[2]}} ag+=n; ar+=n*R; if(n>mn)mn=n; if(R>mr)mr=R}
     END{print "networks", nets, "agents", ag, "agent-rounds", ar, "max n", mn, "max R", mr}' "$WORK/orig.txt"
echo "== differing lines by batch and kind (tree/leaf/vista must be 0 everywhere)"
paste -d'|' "$WORK/orig.main.txt" "$WORK/cur.main.txt" | awk -F'|' '
  /^(seed|lseed|cseed) /{split($1,h," "); b=h[1]} /^[^ ].*\.txt /{b="file"}
  $1!=$2 && $1~/^  /{split($1,o," "); k=b" "o[1]; if(o[1]=="counted")k=k" "o[2];
    if(o[1]~/^algo/){split(o[4],x,"="); split($2,c," "); split(c[4],y,"="); k=k (x[2]==y[2]?" sameRoot":" diffRoot")}
    n[k]++}
  END{for(k in n)print n[k], k}' | sort -k2 | tee "$WORK/diffs.txt"
grep -qE ' (tree|leaf|vista)$' "$WORK/diffs.txt" && fail=1
grep -qE '^[0-9]+ (lseed|cseed) algo[12] diffRoot' "$WORK/diffs.txt" && fail=1
echo "== check lines per build, batch and kind (wrongCounted/badGuess/notConverged must be 0 on lseed and cseed)"
for v in orig cur; do
  awk -v v=$v '/^(seed|lseed|cseed) /{b=$1} /^[^ ].*\.txt /{b="file"} /^  (wrongCounted|badGuess|notConverged|boundMiss) /{n[b" "$1" "$2]++} END{for(k in n)print v, k, n[k]}' "$WORK/$v.txt" | sort | tee -a "$WORK/checks.txt"
done
grep -qE '^(orig|cur) (lseed|cseed) ' "$WORK/checks.txt" 2>/dev/null && fail=1
rm -f "$WORK/checks.txt"
echo "== root output vs n on lseed/cseed networks (algo2 must be n or -1)"
for v in orig cur; do
  awk -v v=$v '/^[^ ]/{s=""} /^(lseed|cseed) /{split($3,a,"=");n=a[2];s=$1}
    s!="" && /^  algo[12] /{split($4,r,"="); k=s" "$1" "(r[2]==n?"=n":(r[2]==-1?"-1":"other")); c[k]++}
    END{for(k in c)print v, k, c[k]}' "$WORK/$v.txt" | sort
done
echo "== cseed: latest round from which the output stays n, vs the stated bound (max over networks of boundWorst - limit; <= 0 is within the bound)"
for v in orig cur; do
  awk -v v=$v '/^  boundWorst /{split($4,l,"="); d=$3-l[2]; if(!($2 in m) || d>m[$2])m[$2]=d; c[$2]++; if(d>0)o[$2]++}
    END{for(k in m)print v, k, "networks", c[k], "max(first-limit)", m[k], "over the bound", o[k]+0}' "$WORK/$v.txt" | sort
done
[ $fail = 0 ] && echo "RESULT equivalence PASS" || echo "RESULT equivalence FAIL"
exit $fail
