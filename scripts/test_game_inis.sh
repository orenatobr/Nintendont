#!/bin/sh
# Compiles and runs the host test of the game ini files shipped in teconmoon/.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Iloader/source -Icommon/include -o "$OUT/test_game_inis" scripts/test_game_inis.c loader/source/GameSettings.c
"$OUT/test_game_inis"
