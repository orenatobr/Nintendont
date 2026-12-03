#!/bin/sh
# Compiles and runs the host test of the cheat file revision guard.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_cheat_revision" scripts/test_cheat_revision.c
"$OUT/test_cheat_revision"
