#!/bin/sh
# Compiles and runs the host test of the sharp vertical filter.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_sharp_filter" scripts/test_sharp_filter.c
"$OUT/test_sharp_filter"
