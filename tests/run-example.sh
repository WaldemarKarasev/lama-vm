#!/usr/bin/env bash

set -euo pipefail

VM="$1"
BYTECODE="$2"
INPUT="$3"
EXPECTED="$4"

ACTUAL=$(mktemp)

trap 'rm -f "$ACTUAL"' EXIT

"$VM" "$BYTECODE" < "$INPUT" > "$ACTUAL"

diff -u "$EXPECTED" "$ACTUAL"