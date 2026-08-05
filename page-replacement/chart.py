#!/usr/bin/env python3
"""Plot the actual hits, page loads and dirty evictions from compare.sh."""

from pathlib import Path
import re
import subprocess

HERE = Path(__file__).resolve().parent
STYLES = {
    "hit": ("Hit", "#57dcbe"),
    "read": ("R", "#a5b4ff"),
    "both": ("R+W", "#ffc589"),
}


def read_traces():
    output = subprocess.check_output([HERE / "compare.sh"], text=True)
    traces = {}
    labels = []
    for line in output.splitlines():
        if line.startswith("Policy="):
            policy = line.split()[0].split("=")[1]
            traces[policy] = []
            dirty = False
        elif "(write back)" in line:
            dirty = True
        elif re.match(r"^[RW]\d+ ", line):
            request, status, *_ = line.split()
            idx = len(traces[policy])
            if idx == len(labels):
                labels.append(request)
            if labels[idx] != request:
                raise ValueError("Policies must use the same reference string")
            traces[policy].append("hit" if status == "hit" else "both" if dirty else "read")
            dirty = False
    return labels, traces


def render(labels, traces):
    parts = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="960" height="276" '
        'viewBox="0 0 960 276" role="img" aria-labelledby="title description">',
        '<title id="title">Page replacement with two frames</title>',
        '<desc id="description">Each cell shows a hit, a disk read, or a disk read plus a '
        'dirty writeback. The last column totals disk accesses.</desc>',
        '<style>text { font: 17px system-ui, sans-serif; fill: #f3f7ff }'
        '.id { font: bold 15px monospace; text-anchor: middle; fill: #101c2c }</style>',
        '<rect width="100%" height="100%" rx="14" fill="#101c2c"/>',
        '<text x="30" y="42" style="font-size:23px;font-weight:bold">Page replacement · 2 frames</text>',
        '<text x="484" y="42" style="fill:#57dcbe">Hit</text>',
        '<text x="543" y="42" style="fill:#a5b4ff">R = read</text>',
        '<text x="649" y="42" style="fill:#ffc589">R+W = read and writeback</text>',
        '<text x="882" y="87" text-anchor="middle">Disk I/O</text>',
    ]
    step = 700 / len(labels)
    for i, label in enumerate(labels):
        x = 132 + step * (i + 0.5)
        parts.append(f'<text x="{x:.2f}" y="87" text-anchor="middle">{label}</text>')
    for i, (policy, cells) in enumerate(traces.items()):
        y = 104 + i * 50
        name = "NFU" if policy == "nfu" else policy.title()
        parts.append(f'<text x="30" y="{y + 26}">{name}</text>')
        for col, event in enumerate(cells):
            x = 132 + step * col
            label, color = STYLES[event]
            parts.append(f'<rect x="{x + 2:.2f}" y="{y}" width="{step - 4:.2f}" height="40" '
                         f'rx="4" fill="{color}"/><text class="id" x="{x + step / 2:.2f}" '
                         f'y="{y + 25}">{label}</text>')
        io = cells.count("read") + 2 * cells.count("both")
        parts.append(f'<text x="882" y="{y + 26}" text-anchor="middle">{io}</text>')
    return "\n".join(parts + ["</svg>", ""])


if __name__ == "__main__":
    path = HERE.parent / "build" / "page-requests.svg"
    path.write_text(render(*read_traces()), encoding="utf-8")
