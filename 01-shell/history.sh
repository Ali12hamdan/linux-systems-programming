#!/usr/bin/env bash
set -euo pipefail

# Keep the demonstration separate from the user's interactive shell history.
unset HISTFILE
set -o history
history -c
hostname
whoami
pwd
date
history
