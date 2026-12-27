# Sourced by the suites' build scripts. Never changes the simulator: sources are copied out of
# a git ref with git archive.
#   extract_ref REF DIR          src/ and networks/ of REF into DIR (records the commit in DIR/ref.txt)
#   build_node_js SRCDIR OUT.js test.c...   compile the tree code of SRCDIR/src with the test files
#                                and tests/lib for node (no window; SDL calls are stubbed)
LIB_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
REPO="$(git -C "$LIB_DIR" rev-parse --show-toplevel)"
: "${SDL3_INCLUDE:?set SDL3_INCLUDE to a directory containing SDL3/SDL.h (scripts/setup.sh)}"

extract_ref(){
  local ref="$1" dir="$2"
  rm -rf "$dir"; mkdir -p "$dir"
  git -C "$REPO" archive "$ref" src $(git -C "$REPO" ls-tree --name-only "$ref" networks) | tar -x -C "$dir"
  echo "$ref $(git -C "$REPO" rev-parse --short "$ref")" > "$dir/ref.txt"
}

build_node_js(){
  local srcdir="$1" out="$2"; shift 2
  local srcs=()
  for f in queue vector history_tree entity examples network auxdata stabilizing_algo terminating_algo; do
    [ -f "$srcdir/src/$f.c" ] && srcs+=("$srcdir/src/$f.c")
  done
  emcc -O2 -I "$SDL3_INCLUDE" -I "$srcdir/src" -I "$LIB_DIR" -sENVIRONMENT=node -sALLOW_MEMORY_GROWTH=1 \
    -sMAXIMUM_MEMORY=4gb -sSTACK_SIZE=8mb -sEXIT_RUNTIME=1 -sERROR_ON_UNDEFINED_SYMBOLS=0 -sNODERAWFS=1 \
    "$@" "$LIB_DIR/stubs.c" "$LIB_DIR/canon.c" "$LIB_DIR/netgen.c" "${srcs[@]}" -o "$out" 2>&1 \
    | grep -iE "error" || true
  [ -f "$out" ] || { echo "build of $out failed"; return 1; }
}
