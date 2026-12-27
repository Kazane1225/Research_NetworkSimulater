#!/bin/bash
# One-time setup of the tools the suites need. Idempotent.
#   source scripts/setup.sh      (sourcing keeps emcc and SDL3_INCLUDE in your shell)
# - emsdk (latest) in ${EMSDK_DIR:-/tmp/emsdk}
# - SDL3 headers (only headers are used) in ${SDL_DIR:-/tmp/SDL}; exports SDL3_INCLUDE
# - Playwright with Chromium for tests/e2e (a preinstalled global playwright is used if present)
EMSDK_DIR="${EMSDK_DIR:-/tmp/emsdk}"; SDL_DIR="${SDL_DIR:-/tmp/SDL}"
if [ ! -x "$EMSDK_DIR/emsdk" ]; then git clone -q https://github.com/emscripten-core/emsdk "$EMSDK_DIR"; fi
if [ ! -f "$EMSDK_DIR/.emscripten" ]; then (cd "$EMSDK_DIR" && ./emsdk install latest && ./emsdk activate latest) > /dev/null; fi
source "$EMSDK_DIR/emsdk_env.sh" > /dev/null 2>&1
[ -f "$SDL_DIR/include/SDL3/SDL.h" ] || git clone -q --depth 1 https://github.com/libsdl-org/SDL "$SDL_DIR"
export SDL3_INCLUDE="$SDL_DIR/include"
if ! NODE_PATH="$(npm root -g)" node -e "require('playwright')" 2>/dev/null; then
  npm install -g playwright > /dev/null && npx playwright install chromium > /dev/null
fi
export NODE_PATH="$(npm root -g)"
echo "emcc $(emcc --version | head -1 | awk '{print $NF}' ) ; SDL3_INCLUDE=$SDL3_INCLUDE ; playwright ok"
