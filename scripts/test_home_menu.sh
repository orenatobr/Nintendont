#!/bin/sh
# Compiles and runs the host test of the HOME menu.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -DHOME_MENU_HOST_TEST -Iloader/source/ppc/HomeMenu/include -Icommon/include -o "$OUT/test_home_menu" scripts/test_home_menu.c loader/source/ppc/HomeMenu/source/HomeMenu.c
"$OUT/test_home_menu"
