#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
trace=(R0 R1 W1 R0 R2 W2 R0 R3 W2 R3 R0 R1)
for policy in random nfu aging; do
    "$root/build/pager" 10 2 "$policy" --tlb "${trace[@]}"
done
