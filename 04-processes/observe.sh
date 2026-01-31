#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
for depth in 3 5; do
    echo "Depth $depth"
    "$root/build/fork_tree" "$depth" 1 &
    pid=$!
    for ((i=0; i<depth; ++i)); do
        sleep 0.5
        pstree -p "$pid" || break
        sleep 0.5
    done
    wait "$pid"
done
