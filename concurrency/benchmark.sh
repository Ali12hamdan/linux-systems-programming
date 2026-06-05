#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
export LC_ALL=C
TIMEFORMAT='elapsed %3R seconds'
for strategy in static mutex; do
    for threads in 1 2 4 10 100; do
        printf '%-6s %3d threads  ' "$strategy" "$threads"
        { time "$root/build/primes_$strategy" "${1:-10000000}" "$threads"; } 2>&1
    done
done
