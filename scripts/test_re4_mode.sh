#!/bin/sh
# Compiles and runs the host test of the Resident Evil 4 mode patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_re4_mode" scripts/test_re4_mode.c
"$OUT/test_re4_mode"
