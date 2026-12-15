#!/bin/sh
# Compiles and runs the host test of the Star Fox Assault copy patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_sfa_mode" scripts/test_sfa_mode.c -lm
"$OUT/test_sfa_mode"
