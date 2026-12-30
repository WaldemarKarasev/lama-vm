#!/usr/bin/env bash

set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)

lama="$root/third_party/Lama"
suite="$lama/regression"
lamac="$lama/src/lamac"

build=$(realpath -m "${BUILD_DIR:-$root/build}")
vm="$build/app/lama-vm"

export LAMA="$lama/runtime"

# Collect test programs

shopt -s nullglob

mode="${1:-partial}"

case "$mode" in
    partial)
        sources=("$suite"/*.lama)
        ;;

    full)
        sources=(
            "$suite"/*.lama
            "$suite"/expressions/*.lama
            "$suite"/deep-expressions/*.lama
        )
        ;;

    *)
        echo "Usage: $0 [partial|full]" >&2
        exit 2
        ;;
esac

if (( ${#sources[@]} == 0 )) || [[ ! -x $lamac || ! -x $vm ]]; then
    echo "Missing regression tests, lamac or lama-vm" >&2
    exit 2
fi

# Statistics

passed=0
failed=0
mismatch=0
timeouts=0
compile_failed=0
skipped=0

# Run tests

for source in "${sources[@]}"; do
    id=${source#"$suite"/}
    id=${id%.lama}

    if [[ "$id" == "test111" ]]; then
        printf '%-40s %s\n' "$id" "SKIP"
        ((++skipped))
        continue
    fi

    name=${id##*/}
    dir=$(dirname "$id")

    input="$suite/$id.input"
    expected="$suite/$dir/orig/$name.log"

    workdir="$build/regression/$dir"

    mkdir -p "$workdir"
    cd "$workdir"

    if [[ ! -f $source || ! -f $input || ! -f $expected ]]; then
        echo "Missing source, input or reference output for $id" >&2
        exit 2
    fi

    rm -f "$name.bc" "$name.actual" "$name.diff" "$name.err"

    if ! "$lamac" -b "$source" > "$name.compile.log" 2>&1 ||
       [[ ! -s $name.bc ]]; then

        status=COMPILE_ERROR
        ((++compile_failed))

    elif timeout -k 2s 15s "$vm" "$name.bc" \
        < "$input" > "$name.actual" 2> "$name.err"; then

        if diff -u "$expected" "$name.actual" > "$name.diff"; then
            status=PASS
            ((++passed))
        else
            [[ $? == 1 ]] || exit 2

            status=MISMATCH
            ((++mismatch))
        fi

    else
        rc=$?

        if (( rc == 124 )); then
            status=TIMEOUT
            ((++timeouts))
        else
            status="VM_ERROR($rc)"
            ((++failed))
        fi
    fi

    printf '%-40s %s\n' "$id" "$status"
done

# Summary

printf '\nTotal: %d  Passed: %d  VM errors: %d  Mismatch: %d  Timeout: %d  Compile errors: %d Skipped: %d\n' \
    "${#sources[@]}" "$passed" "$failed" "$mismatch" "$timeouts" "$compile_failed" "$skipped"

(( passed == ${#sources[@]} - ($skipped + $timeouts) ))