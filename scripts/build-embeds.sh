#!/usr/bin/env bash
# scripts/build-embeds.sh — CSE 111 dc-bigint
set -euo pipefail

DEST="${EMBED_SOURCE_DIR:-embeds}"
mkdir -p "$DEST"

echo "Build script: cse-111-bigint → $DEST/ (slug=$EMBED_SLUG, version=$EMBED_VERSION)"

if ! command -v emcc >/dev/null 2>&1; then
  echo "::error::emcc not on PATH; the workflow's emsdk setup step must run first"
  exit 1
fi
echo "emcc: $(emcc --version | head -1)"

# Compile the unmodified course bigint/ubigint plus the wasm shim.
# util.cpp is excluded — only main.cpp uses any of its symbols, and
# main.cpp is also excluded (we expose a stack API to JS instead).
emcc \
  src/bigint.cpp \
  src/ubigint.cpp \
  src/libfns.cpp \
  src/scanner.cpp \
  src/debug.cpp \
  embeds-wasm/dc-bigint/dc-bigint-wasm.cpp \
  -I src \
  -I embeds-wasm/dc-bigint \
  -O3 \
  -std=gnu++2a \
  -s MODULARIZE=1 \
  -s EXPORT_NAME='createDcModule' \
  -s ENVIRONMENT='web' \
  -s ALLOW_MEMORY_GROWTH=1 \
  -s INITIAL_MEMORY=4194304 \
  -s STACK_SIZE=1048576 \
  -s EXPORTED_FUNCTIONS='[
    "_dc_push",
    "_dc_op",
    "_dc_dup",
    "_dc_pop",
    "_dc_clear",
    "_dc_size",
    "_dc_get",
    "_dc_top",
    "_dc_last_error",
    "_dc_clear_error",
    "_malloc",
    "_free"
  ]' \
  -s EXPORTED_RUNTIME_METHODS='["UTF8ToString","stringToUTF8","HEAPU8","ccall","cwrap"]' \
  -s SINGLE_FILE=0 \
  --closure 0 \
  -o "$DEST/dc-bigint.js"

cp embeds-wasm/dc-bigint/dc-bigint.html "$DEST/dc-bigint.html"

echo "  ✓ $DEST/dc-bigint.js   ($(stat -c%s "$DEST/dc-bigint.js" 2>/dev/null || stat -f%z "$DEST/dc-bigint.js") bytes)"
echo "  ✓ $DEST/dc-bigint.wasm ($(stat -c%s "$DEST/dc-bigint.wasm" 2>/dev/null || stat -f%z "$DEST/dc-bigint.wasm") bytes)"
echo "  ✓ $DEST/dc-bigint.html"

echo
echo "Build script complete"
ls -la "$DEST"
