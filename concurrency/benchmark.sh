#!/usr/bin/env bash
set -euo pipefail

cd "$(dirname "$0")/.."
python3 concurrency/benchmark.py "${1:-10000000}" --runs "${2:-5}"
python3 concurrency/chart.py build/primes.csv build/prime-times.svg
echo 'Wrote build/primes.csv and build/prime-times.svg'
