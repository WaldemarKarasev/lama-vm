#!/usr/bin/env bash

set -euo pipefail

ROOT=$(cd "$(dirname "$0")/.." && pwd)

LAMA_DIR="$ROOT/third_party/Lama"
LAMAC="$LAMA_DIR/src/lamac"
BYTERUN="$LAMA_DIR/byterun/byterun"

export LAMA="$LAMA_DIR/runtime"

SOURCE=$(realpath "$1")
NAME=$(basename "$SOURCE" .lama)
SOURCE_DIR=$(dirname "$SOURCE")

BUILD_DIR="$ROOT/build/examples/$NAME"

mkdir -p "$BUILD_DIR"
cd "$BUILD_DIR"

echo "=== Source ==="
cat "$SOURCE"
echo

shopt -s nullglob
INPUTS=("$SOURCE_DIR"/*.input)

if (( ${#INPUTS[@]} == 0 )); then
    INPUTS=(/dev/null)
fi

for input in "${INPUTS[@]}"; do
    echo "=== AST interpreter: $(basename "$input") ==="
    "$LAMAC" -i "$SOURCE" < "$input"

    echo "=== Stack machine interpreter ==="
    "$LAMAC" -s "$SOURCE" < "$input"
done

echo "=== Stack machine instructions ==="
"$LAMAC" -ds -s "$SOURCE" < "${INPUTS[0]}" > /dev/null
cat "$NAME.sm"

echo "=== Bytecode ==="
"$LAMAC" -b "$SOURCE"

xxd -g 1 "$NAME.bc"

echo "=== Disassembly ==="
"$BYTERUN" "$NAME.bc"

if [[ "${2:-}" == "--save" ]]; then
    cp "$NAME.bc" "$SOURCE_DIR/"

    for input in "${INPUTS[@]}"; do
        if [[ "$input" == /dev/null ]]; then
            expected="$SOURCE_DIR/$NAME.expected"
        else
            expected="${input%.input}.expected"
        fi

        "$LAMAC" -i "$SOURCE" < "$input" > "$expected"
    done

    echo "Saved test fixtures to $SOURCE_DIR"
fi