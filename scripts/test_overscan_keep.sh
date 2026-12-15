#!/bin/sh
# Compiles and runs the host test of the keep hook of GXAdjustForOverscan (the logic of kernel/asm/VIOverscanKeepHook.S).
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -o "$OUT/test_overscan_keep" scripts/test_overscan_keep.c
"$OUT/test_overscan_keep"
