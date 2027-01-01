#!/usr/bin/env bash

set -eu

build="${BUILD_DIR:-build}"
out="$build/analysis"

lama="$PWD/third_party/Lama"
vm="$build/app/lama-vm"

export LAMA="$lama/runtime"

mkdir -p "$out"

for src in "$lama"/performance/*.lama; do
    name=$(basename "$src" .lama)

    echo "Analyzing $name"

    (cd "$out" && "$lama/src/lamac" -b "$src")

    "$vm" --disassemble "$out/$name.bc" > "$out/$name.disassembly"
    "$vm" --analyze "$out/$name.bc" > "$out/$name.analysis"

    head -n 10 "$out/$name.analysis"
done