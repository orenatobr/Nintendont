#!/bin/sh
# Compiles and runs the host test of the static cheat writes.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_static_gct" scripts/test_static_gct.c
"$OUT/test_static_gct"
