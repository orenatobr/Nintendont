#!/bin/sh
# Compiles and runs the host test of the Beyond Good & Evil mode patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_bge_mode" scripts/test_bge_mode.c
"$OUT/test_bge_mode"
