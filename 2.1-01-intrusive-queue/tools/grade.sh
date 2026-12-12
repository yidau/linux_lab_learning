#!/usr/bin/env bash
set -u
cd "$(dirname "$0")/.." || exit 2
total=0
passed=0

check() {
    local label=$1
    shift
    ((total++))
    if timeout -k 2s 10s "$@"; then
        ((passed++))
        printf '  ok  %s\n' "$label"
    else
        printf 'FAIL  %s  (exit %d)\n' "$label" "$?"
    fi
}

for group in owner flags fifo edges batch; do
    check "$group" ./build/check "$group"
done
check 'changed layout' ./build/check-wide
check 'ASan + UBSan' env ASAN_OPTIONS=detect_leaks=1 ./build/check-san
check 'dispatch' ./build/demo
check 'dispatch (wide)' ./build/demo-wide
printf '\nAutomated checks: %d/%d. See LAB.md for the evidence review.\n' "$passed" "$total"
(( passed == total ))
