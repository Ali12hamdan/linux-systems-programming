#!/usr/bin/env python3
"""Measure complete prime-counter processes in interleaved rounds."""

import argparse
import csv
from pathlib import Path
import random
import subprocess
import sys
import time

ROOT = Path(__file__).resolve().parents[1]
CONFIGURATIONS = [(name, n) for name in ("static", "mutex") for n in (1, 2, 4, 10, 100)]


def measure(limit, runs):
    order = CONFIGURATIONS.copy()
    rng = random.Random(42)
    expected = 664579 if limit == 10_000_000 else None
    for trial in range(1, runs + 1):
        rng.shuffle(order)
        for method, threads in order:
            cmd = [ROOT / "build" / f"primes_{method}", str(limit), str(threads)]
            start = time.perf_counter_ns()
            output = subprocess.check_output(cmd, text=True)
            seconds = (time.perf_counter_ns() - start) / 1e9
            count = int(output.split()[-1])
            if expected is None:
                expected = count
            if count != expected:
                sys.exit(f"{method} with {threads} threads returned {count}, expected {expected}")
            print(f"Round {trial}/{runs}  {method:6}  {threads:3} threads  "
                  f"{count} primes  {seconds:.6f} s", flush=True)
            yield trial, method, threads, limit, count, f"{seconds:.9f}"


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("limit", nargs="?", type=int, default=10_000_000)
    parser.add_argument("--runs", type=int, default=5)
    parser.add_argument("--output", type=Path, default=ROOT / "build" / "primes.csv")
    args = parser.parse_args()
    if args.runs < 1 or args.limit < 1:
        parser.error("limit and runs must be positive")
    rows = list(measure(args.limit, args.runs))
    with args.output.open("w", newline="") as stream:
        writer = csv.writer(stream, lineterminator="\n")
        writer.writerow(["round", "method", "threads", "limit", "primes", "seconds"])
        writer.writerows(rows)


if __name__ == "__main__":
    main()
