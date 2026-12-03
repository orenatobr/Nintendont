#!/bin/sh
# Compiles and runs the host test of the right edge crop.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_crop_right" scripts/test_crop_right.c
"$OUT/test_crop_right"
