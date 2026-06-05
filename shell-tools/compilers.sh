#!/usr/bin/env bash
set -euo pipefail

# The last five matches in descending order, using a stable byte ordering.
export LC_ALL=C
find /usr/bin -maxdepth 1 -name '*gcc*' | sort -r | tail -n 5
