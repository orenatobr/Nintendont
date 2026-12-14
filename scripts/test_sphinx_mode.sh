#!/bin/sh
# Compiles and runs the host test of the Sphinx and the Cursed Mummy copy patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_sphinx_mode" scripts/test_sphinx_mode.c -lm
"$OUT/test_sphinx_mode"
