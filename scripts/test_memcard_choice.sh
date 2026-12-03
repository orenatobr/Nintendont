#!/bin/sh
# Compiles and runs the host test of the memory card choice.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_memcard_choice" scripts/test_memcard_choice.c
"$OUT/test_memcard_choice"
