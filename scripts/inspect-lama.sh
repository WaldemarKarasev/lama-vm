#!/usr/bin/env bash

set -eu

ROOT=$(cd "$(dirname "$0")/.." && pwd)

LAMA_DIR="$ROOT/third_party/Lama"
LAMAC="$LAMA_DIR/src/lamac"
BYTERUN="$LAMA_DIR/byterun/byterun"

export LAMA="$LAMA_DIR/runtime"

SOURCE=$(realpath "$1")
NAME=$(basename "$SOURCE" .lama)

INPUT="${SOURCE%.lama}.input"

if [[ ! -f "$INPUT" ]]; then
    INPUT=/dev/null
fi

BUILD_DIR="$ROOT/build/examples/$NAME"

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "=== Source ==="
cat "$SOURCE"
echo

echo "=== AST interpreter ==="
"$LAMAC" -i "$SOURCE" < "$INPUT"

echo "=== Stack machine interpreter ==="
"$LAMAC" -ds -s "$SOURCE" < "$INPUT"

echo "=== Stack machine instructions ==="
cat "$NAME.sm"

echo "=== Bytecode ==="
"$LAMAC" -b "$SOURCE"

xxd -g 1 "$NAME.bc"

echo "=== Disassembly ==="
"$BYTERUN" "$NAME.bc"