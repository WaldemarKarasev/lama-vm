#!/usr/bin/env bash

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)

lama="$root/third_party/Lama"
suite="$lama/regression"
lamac="$lama/src/lamac"

build=$(realpath -m "${BUILD_DIR:-$root/build}")
vm="$build/app/lama-vm"

export LAMA="$lama/runtime"

mkdir -p "$build/benchmark"
cd "$build/benchmark"

TIMEFORMAT='%3R s'

measure() {
    local input="$1"
    shift

    if { time timeout 10s "$@" < "$input" > /dev/null 2>/dev/null; } 2> time.log; then
        cat time.log
    else
        local rc=$?

        if (( rc == 124 )); then
            echo "TIMEOUT"
        else
            echo "ERROR($rc)"
        fi
    fi
}

printf '%-25s %15s %15s\n' "Program" "lamac -i" "lama-vm"
printf '%s\n' "---------------------------------------------------------"

for source in "$suite"/*.lama; do
    name=$(basename "$source" .lama)
    input="$suite/$name.input"

    ast_time=$(measure "$input" "$lamac" -i "$source")

    rm -f "$name.bc"

    if "$lamac" -b "$source" > /dev/null 2>&1 && [[ -s "$name.bc" ]]; then
        vm_time=$(measure "$input" "$vm" "$name.bc")
    else
        vm_time="COMPILE_ERROR"
    fi

    printf '%-25s %15s %15s\n' "$name" "$ast_time" "$vm_time"
done

rm -f time.log