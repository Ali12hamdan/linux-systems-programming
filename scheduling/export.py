#!/usr/bin/env python3
"""Regenerate the timeline and SVG from the C scheduler's bundled workload."""

import argparse
import json
from pathlib import Path
import re
import subprocess

HERE = Path(__file__).resolve().parent
SCHEDULER = HERE.parent / "build" / "scheduler"
COLORS = ["#88bcff", "#adadff", "#ffc589", "#f897b3", "#57dcbe", "#f7de83", "#70d5ec"]


def trace(policy, *args):
    command = [SCHEDULER, policy, HERE / "data.txt", *args]
    output = subprocess.check_output(command, text=True)
    segments = []
    jobs = {}
    for line in output.splitlines():
        if line.startswith("["):
            start, end, job = re.fullmatch(r"\[(\d+),(\d+)\) (?:P(\d+)|idle)", line).groups()
            segments.append([int(start), int(end), int(job) if job else -1])
        elif line.lstrip()[0].isdigit():
            job, arrival, burst, finish, turnaround, wait, response = map(int, line.split())
            jobs[job] = [arrival, burst, finish, turnaround, wait, response]
    return {"segments": segments, "jobs": jobs}


def schedule_svg(runs):
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="960" height="302" '
        'viewBox="0 0 960 302" role="img" aria-labelledby="title description">',
        '<title id="title">CPU scheduling for seven jobs on a single core</title>',
        '<desc id="description">Each number identifies a job. First come and shortest job '
        'run each job to completion. Round robin rotates jobs every two ticks.</desc>',
        '<style>text { font-family: system-ui, sans-serif; font-variant-numeric: tabular-nums; }'
        '.id { font-size: 15px; fill: #101c2c; text-anchor: middle; font-weight: bold; }</style>',
        '<rect width="100%" height="100%" rx="14" fill="#101c2c"/>',
        '<text x="30" y="43" fill="#f3f7ff" font-size="24" font-weight="bold">One CPU · seven jobs</text>',
        '<text x="930" y="42" text-anchor="end" fill="#bdcada" font-size="17">'
        'Job ID inside each slice · time in ticks</text>',
    ]
    total = runs["fcfs"]["segments"][-1][1]
    scale = 752 / total
    for tick in range(0, total + 1, 4):
        x = 178 + tick * scale
        svg.append(f'<path d="M{x} 91V278" stroke="#324356"/>'
                   f'<text x="{x}" y="80" fill="#bdcada" text-anchor="middle" font-size="16">{tick}</text>')
    for i, (policy, name) in enumerate([("fcfs", "First come"), ("sjf", "Shortest job"), ("rr2", "RR · 2 ticks")]):
        y = 101 + i * 64
        svg.append(f'<text x="30" y="{y + 27}" fill="#f3f7ff" font-size="18">{name}</text>')
        for start, end, job in runs[policy]["segments"]:
            x, width = 178 + start * scale, (end - start) * scale
            color = COLORS[job % len(COLORS)] if job >= 0 else "#9dadbf"
            label = str(job) if job >= 0 else "idle"
            svg.append(f'<rect x="{x + 1:.1f}" y="{y}" width="{width - 2:.1f}" height="42" rx="4" '
                       f'fill="{color}"><title>{label} from {start} to {end}</title></rect>'
                       f'<text class="id" x="{x + width / 2:.1f}" y="{y + 26}">{label}</text>')
    return "\n".join(svg + ["</svg>", ""])


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("destination", type=Path)
    dest = parser.parse_args().destination
    runs = {"fcfs": trace("fcfs"), "sjf": trace("sjf")}
    longest = max(row[1] for row in runs["fcfs"]["jobs"].values())
    for q in range(1, longest + 1):
        runs[f"rr{q}"] = trace("rr", str(q))

    # Keep one portable HTML file. Only replace the embedded numeric results.
    html = (HERE / "timeline.html").read_text(encoding="utf-8")
    marker = '<script id="traces" type="application/json">'
    before, rest = html.split(marker)
    _, after = rest.split("</script>", 1)
    data = json.dumps({"colors": COLORS, "runs": runs}, separators=(",", ":"))
    dest.mkdir(parents=True, exist_ok=True)
    (dest / "timeline.html").write_text(f"{before}{marker}\n{data}\n</script>{after}", encoding="utf-8")
    (dest / "schedule.svg").write_text(schedule_svg(runs), encoding="utf-8")


if __name__ == "__main__":
    main()
