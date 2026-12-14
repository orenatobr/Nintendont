#!/bin/sh
# Compiles and runs the host test of the Evolution Worlds viewport patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_ew_viewport" scripts/test_ew_viewport.c
"$OUT/test_ew_viewport"
