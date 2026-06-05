#!/usr/bin/env bash
set -euo pipefail

if [[ $# != 1 || ! $1 =~ ^[1-3]$ ]]; then
    echo "Usage: $0 SUBSCRIBERS (1-3)" >&2
    exit 1
fi
root=$(cd "$(dirname "$0")/.." && pwd)
[[ -x $root/build/publisher && -x $root/build/subscriber ]] || {
    echo 'Build publisher and subscriber with make first.' >&2
    exit 1
}
dir=$(mktemp -d)
pids=()
pipes=()
cleanup() {
    for pid in "${pids[@]}"; do kill "$pid" 2>/dev/null || true; done
    wait
    rm -rf -- "$dir"
}
trap cleanup EXIT
trap 'exit 130' INT TERM
for ((i=1; i<=$1; ++i)); do
    fifo="$dir/s$i"
    mkfifo "$fifo"
    pipes+=("$fifo")
    "$root/build/subscriber" "$i" "$fifo" &
    pids+=("$!")
done
"$root/build/publisher" "${pipes[@]}"
for pid in "${pids[@]}"; do wait "$pid"; done
pids=()
