#!/bin/sh
# Compiles and runs the host test of the Sphinx card dialog patch.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_sphinx_card" scripts/test_sphinx_card.c
"$OUT/test_sphinx_card"
