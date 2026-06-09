#!/usr/bin/env python3
"""Render elapsed-time medians and ranges from benchmark.py's CSV, offline."""

import argparse
from collections import defaultdict
import csv
from pathlib import Path
from statistics import median


def render(source):
    groups = defaultdict(list)
    workloads = set()
    with source.open(newline="") as stream:
        for row in csv.DictReader(stream):
            workloads.add((int(row["limit"]), int(row["primes"])))
            groups[int(row["threads"]), row["method"]].append(float(row["seconds"]))
    if len(workloads) != 1 or len({len(v) for v in groups.values()}) != 1:
        raise ValueError("Expected one workload and equal numbers of runs")
    limit, count = workloads.pop()
    runs = len(next(iter(groups.values())))
    workers = sorted({n for n, _ in groups})
    maximum = max(max(times) for times in groups.values())
    scale, unit = (1000, "ms") if maximum < 0.1 else (1, "s")
    height = 124 + len(workers) * 70
    parts = [
        f'<svg xmlns="http://www.w3.org/2000/svg" width="960" height="{height}" '
        f'viewBox="0 0 960 {height}" role="img" aria-labelledby="title description">',
        f'<title id="title">Time to count primes below {limit:,}</title>',
        f'<desc id="description">Median elapsed time over {runs} runs, with minimum '
        'and maximum marked. Shorter bars are faster.</desc>',
        '<style>text { font-family: system-ui, sans-serif; font-variant-numeric: tabular-nums; }'
        '.number { font-family: monospace; font-size: 17px; }</style>',
        '<rect width="100%" height="100%" rx="14" fill="#101c2c"/>',
        f'<text x="34" y="46" font-size="25" font-weight="bold" fill="#f3f7ff">'
        f'Counting {count:,} primes below {limit:,}</text>',
        f'<text x="34" y="78" fill="#bdcada" font-size="17">Median elapsed time · '
        f'{runs} runs per setting · whiskers show the full range</text>',
    ]
    colors = {"static": "#57dcbe", "mutex": "#a5b4ff"}
    for i, method in enumerate(colors):
        x = 706 + 113 * i
        parts.append(f'<rect x="{x}" y="32" width="15" height="15" rx="3" fill="{colors[method]}"/>'
                     f'<text x="{x + 23}" y="46" fill="#f1f5ff" font-size="17">{method.title()}</text>')

    def x(seconds):
        return 149 + 642 * seconds / maximum

    for row, threads in enumerate(workers):
        y = 124 + row * 70
        label = "thread" if threads == 1 else "threads"
        parts.append(f'<path d="M34 {y - 22}H926" stroke="#304053"/>'
                     f'<text x="34" y="{y + 18}" fill="#f1f5ff" font-size="17">{threads} {label}</text>')
        for method, color in colors.items():
            samples = groups[threads, method]
            low, mid, high = map(x, (min(samples), median(samples), max(samples)))
            parts.append(
                f'<rect x="149" y="{y - 8}" width="{mid - 149:.2f}" height="16" rx="3" fill="{color}"/>'
                f'<path d="M{low:.2f} {y}H{high:.2f}M{low:.2f} {y - 5}v10M{high:.2f} {y - 5}v10" '
                'stroke="#e8eef9" stroke-width="2"/>'
                f'<circle cx="{mid:.2f}" cy="{y}" r="4" fill="#101c2c" stroke="{color}" stroke-width="2"/>'
                f'<text class="number" x="926" y="{y + 6}" text-anchor="end" fill="{color}">'
                f'{median(samples) * scale:.3f} {unit}</text>')
            y += 24
    return "\n".join(parts + ["</svg>", ""])


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("source", type=Path)
    parser.add_argument("destination", type=Path)
    args = parser.parse_args()
    args.destination.write_text(render(args.source), encoding="utf-8")
