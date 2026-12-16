#!/bin/sh
# Compiles and runs the host test of the Geist settings.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Iloader/source -Icommon/include -o "$OUT/test_geist_ini" scripts/test_geist_ini.c loader/source/GameSettings.c
"$OUT/test_geist_ini"
