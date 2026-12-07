#!/bin/sh
# Compiles and runs the host test of the PSO calendar prompt patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_pso_calendar" scripts/test_pso_calendar.c
"$OUT/test_pso_calendar"
