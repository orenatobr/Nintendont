#!/bin/sh
# Renders the HOME menu on the host into PPM files, one per lit button: scripts/preview_home_menu.sh [out_prefix] [width height]
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -DHOME_MENU_HOST_TEST -Iloader/source/ppc/HomeMenu/include -Icommon/include -o "$OUT/preview" scripts/preview_home_menu.c loader/source/ppc/HomeMenu/source/HomeMenu.c
"$OUT/preview" "$@"
