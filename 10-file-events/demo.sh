#!/usr/bin/env bash
set -euo pipefail

root=$(cd "$(dirname "$0")/.." && pwd)
work=$(mktemp -d)
pid=
cleanup() {
    if [[ -n $pid ]]; then
        kill -TERM "$pid" 2>/dev/null || true
        wait "$pid" || true
    fi
    rm -rf -- "$work"
}
trap cleanup EXIT
trap 'exit 130' INT TERM
mkdir "$work/watched"
"$root/build/monitor" "$work/watched" > "$work/log" &
pid=$!
for ((i=0; i<200; ++i)); do
    if grep -q '^Watching ' "$work/log"; then break; fi
    kill -0 "$pid"
    sleep 0.01
done
grep -q '^Watching ' "$work/log" || { echo 'Monitor failed to start' >&2; exit 1; }

"$root/build/links" "$work/watched"
mkdir "$work/watched/subdir"
chmod 700 "$work/watched/subdir"
rmdir "$work/watched/subdir"
kill -INT "$pid"
wait "$pid"
pid=
cat "$work/log"
