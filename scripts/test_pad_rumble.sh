#!/bin/sh
# Compiles and runs the host test of the GamePad rumble.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_pad_rumble" scripts/test_pad_rumble.c
"$OUT/test_pad_rumble"
