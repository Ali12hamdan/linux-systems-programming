#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
work=$(mktemp -d)
trap 'rm -rf -- "$work"' EXIT

echo '1. Count primes with four threads'
for strategy in static mutex; do
    printf '   %-7s ' "$strategy"
    "./build/primes_$strategy" 10000 4
done

printf '\n2. Replay seven jobs on one CPU\n'
for policy in fcfs sjf rr; do
    args=("$policy" 06-scheduling/data.txt)
    if [[ $policy == rr ]]; then args+=(2); fi
    printf '   %-7s ' "$policy"
    ./build/scheduler "${args[@]}" | tail -n 1
done

printf '\n3. Evict a dirty page with only one frame\n'
./build/pager 5 1 aging --tlb W0 R0 R1

printf '\n4. Open a filesystem image in two separate processes\n'
./build/tinyfs "$work/disk.img" < 11-filesystems/commands.txt
echo 'Reopening the image'
printf 'L\nR notes 1\n' | ./build/tinyfs "$work/disk.img"
