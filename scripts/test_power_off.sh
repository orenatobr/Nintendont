#!/bin/sh
# Compiles and runs the host test of the power button signals of the controllers.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_power_off" scripts/test_power_off.c
"$OUT/test_power_off"
