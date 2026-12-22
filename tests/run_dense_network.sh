#!/usr/bin/env bash
# Builds tests/dense_network.c for node against src/ of this tree (cur.js) and src/ of main
# (orig.js), inside the Emscripten 5.0.5 container. Usage: tests/run_dense_network.sh OUTDIR
# Then, for example: node OUTDIR/cur.js time 200 50 100 3   (modes: see dense_network.c)
set -euo pipefail
root="$(cd "$(dirname "$0")/.." && pwd)"
out="${1:?usage: run_dense_network.sh OUTDIR}"
mkdir -p "$out/orig" "$out/cur/src"
out="$(cd "$out" && (pwd -W 2>/dev/null || pwd))"
git -C "$root" archive main src | tar -x -C "$out/orig"
cp "$root"/src/*.[ch] "$out/cur/src/"
cp "$root/tests/dense_network.c" "$out/"
cat > "$out/build.sh" <<'INNER'
set -e; cd /w
b(){ c=""; for f in queue vector history_tree entity examples network auxdata stabilizing_algo terminating_algo; do c="$c $1/src/$f.c"; done
  emcc -O2 -sUSE_SDL=3 -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1 -sMAXIMUM_MEMORY=4gb -sSTACK_SIZE=1mb -sEXIT_RUNTIME=1 \
    $2 -I "$1/src" dense_network.c $c -o "$1.js"; }
b orig -DORIGINAL
b cur ""
INNER
MSYS_NO_PATHCONV=1 docker run --rm -v "$out:/w" emscripten/emsdk:5.0.5 bash /w/build.sh
