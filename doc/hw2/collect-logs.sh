#!/usr/bin/env bash

set -eu

mode="${1:-Release}"
build="${BUILD_DIR:-build}"
out="doc/hw2/logs"

lama="$PWD/third_party/Lama"
vm="$build/app/lama-vm"
src="$PWD/tests/examples/condition/condition.lama"
bc="$out/condition.bc"

export LAMA="$lama/runtime"

mkdir -p "$out"

make all MODE="$mode"

# Compile example
(cd "$out" && "$lama/src/lamac" -b "$src")

# Disassembly
"$lama/byterun/byterun" "$bc" > "$out/condition.byterun.logs"
"$vm" --disassemble "$bc" > "$out/condition.lama-vm-disassemble.logs"

# Execution
for x in 5 -1; do
    echo "Input: $x"
    "$vm" "$bc" <<< "$x"
done > "$out/condition.lama-vm-run.logs"

# Regression
make test-regression MODE="$mode" > "$out/regression.log" 2>&1 || true

# Benchmark
{
    echo "Build type: $mode"
    grep -m1 "model name" /proc/cpuinfo
    make run-benchmark MODE="$mode"
} > "$out/benchmark.log" 2>&1