#!/usr/bin/env python3
"""Pace the output of make demo as an asciicast for the README recording."""

import json
from pathlib import Path
import subprocess

ROOT = Path(__file__).resolve().parents[1]
HEADER = "\033[1;38;2;87;220;190m"
GREEN = "\033[1;38;2;168;240;177m"
BLUE = "\033[1;38;2;165;180;255m"
CLEAR = "\033[0m"


def record(output):
    first, second, paging, filesystem = output.strip().split("\n\n")
    screens = [first + "\n\n" + second, paging, filesystem]
    width = max(len(line) for line in output.splitlines()) + 8
    height = max(len(page.splitlines()) for page in screens) + 5
    yield {"version": 2, "width": width, "height": height}
    clock = 0.0
    for index, page in enumerate(screens):
        # Keep the actual output intact. Clear between pages and pause for reading.
        intro = "\033[?25l\033[2J\033[H\r\n   " + GREEN + "$ " + CLEAR + "make demo\r\n\r\n"
        # Include the first results in the poster frame for paused GIFs.
        if index == 0:
            intro += "   " + HEADER + first.splitlines()[0] + CLEAR + "\r\n"
            for result in first.splitlines()[1:]:
                intro += "   " + result + "\r\n"
            page = "\n" + second
        yield [clock, "o", intro]
        for line in page.splitlines():
            if line[:2] in ("1.", "2.", "3.", "4."):
                color = HEADER
            elif line.startswith(("Disk reads", "notes[1]", "Hits=", "TLB entries")):
                color = GREEN
            elif "fault " in line or "Reopening" in line:
                color = BLUE
            else:
                color = CLEAR
            clock = round(clock + 0.14, 2)
            yield [clock, "o", "   " + color + line + CLEAR + "\r\n"]
        clock += 3.4


if __name__ == "__main__":
    output = subprocess.check_output(["make", "-s", "demo"], cwd=ROOT, text=True)
    with (ROOT / "build" / "demo.cast").open("w", encoding="utf-8") as file:
        for event in record(output):
            print(json.dumps(event), file=file)
