#!/usr/bin/env bash
set -euo pipefail

out=$(mktemp -d)
echo "Writing snapshots under $out"
step() {
    date
    sleep "${DELAY:-3}"
}
for name in root home; do
    step
    mkdir "$out/$name"
    step
    source_dir=/
    if [[ $name == home ]]; then source_dir=$HOME; fi
    ls -latr -- "$source_dir" > "$out/$name/$name.txt"
    cat "$out/$name/$name.txt"
    ls -l "$out/$name"
done
