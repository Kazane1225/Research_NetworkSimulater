#!/bin/bash
# Run both builds on the same inputs and summarise the differences.
#
#   tools/iso_compare/compare.sh SEEDS [network files...]
#
# Environment: ISO_WORK (where build.sh put the builds), ISO_MAXN, ISO_MAXR, ISO_SEED0.
# Prints a summary; the raw outputs stay in $ISO_WORK/orig.txt and $ISO_WORK/cur.txt.
set -euo pipefail
WORK="${ISO_WORK:-/tmp/iso}"
SEEDS="${1:-500}"; shift || true
if [ $# -eq 0 ]; then set -- "$WORK"/cur/networks/*.txt; fi

node "$WORK/orig/iso.js" "$SEEDS" "$@" > "$WORK/orig.txt"
node "$WORK/cur/iso.js" "$SEEDS" "$@" > "$WORK/cur.txt"
# wrongCounted lines appear only when nonzero, so drop them before lining the files up
grep -v wrongCounted "$WORK/orig.txt" > "$WORK/orig.main.txt"
grep -v wrongCounted "$WORK/cur.txt" > "$WORK/cur.main.txt"

echo "== problems (duplicate canonical labels inside a level; must be 0)"
grep '^problems' "$WORK/orig.txt" "$WORK/cur.txt"
if [ "$(wc -l < "$WORK/orig.main.txt")" != "$(wc -l < "$WORK/cur.main.txt")" ]; then
  echo "!! the two outputs have different line counts; compare $WORK/orig.main.txt and $WORK/cur.main.txt by hand"
  exit 2
fi
echo "== coverage"
awk '/^(seed|lseed|[^ ].*\.txt)/{nets++; for(i=1;i<=NF;i++){if($i~/^n=/){split($i,a,"=");n=a[2]} if($i~/^R=/){split($i,b,"=");R=b[2]}} ag+=n; ar+=n*R}
     END{print "networks", nets, "agents", ag, "agent-rounds", ar}' "$WORK/orig.txt"
echo "== differing lines by batch and kind (tree/leaf/vista must be 0 everywhere)"
paste -d'|' "$WORK/orig.main.txt" "$WORK/cur.main.txt" | awk -F'|' '
  /^(seed|lseed)/{split($1,h," "); b=h[1]} /^[^ ].*\.txt /{b="file"}
  $1!=$2 && $1~/^  /{split($1,o," "); k=b" "o[1]; if(o[1]=="counted")k=k" "o[2];
    if(o[1]~/^algo/){split(o[4],x,"="); split($2,c," "); split(c[4],y,"="); k=k (x[2]==y[2]?" sameRoot":" diffRoot")}
    n[k]++}
  END{for(k in n)print n[k], k}' | sort -k2
echo "== wrongCounted lines (counted with a wrong value), per build and batch"
for v in orig cur; do
  awk -v v=$v '/^seed/{b="seed"} /^lseed/{b="lseed"} /^[^ ].*\.txt /{b="file"} /wrongCounted/{n[b]++} END{for(k in n)print v, k, n[k]}' "$WORK/$v.txt"
done
echo "== root guess vs n on lseed networks (algo2 must be n or -1)"
for v in orig cur; do
  awk -v v=$v '/^(seed|[^ l].*\.txt)/{s=0} /^lseed/{split($3,a,"=");n=a[2];s=1}
    s && /^  algo[12]/{split($4,r,"="); k=$1" "(r[2]==n?"=n":(r[2]==-1?"-1":"other")); c[k]++}
    END{for(k in c)print v, k, c[k]}' "$WORK/$v.txt" | sort
done
