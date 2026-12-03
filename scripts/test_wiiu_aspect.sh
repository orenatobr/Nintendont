#!/bin/sh
# Compiles and runs the host test of the Wii U aspect helper.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_wiiu_aspect" scripts/test_wiiu_aspect.c
"$OUT/test_wiiu_aspect"
# the kernel must not write the aspect of the game while the Loading screen is up
if tr -d '\r' < kernel/main.c | awk '/dbgprintf\("Kernel Start/,/while \(1\)/' | grep -q 'NinGameAspect([^;]*write32(0xd8006a0'; then
	echo "kernel/main.c writes the aspect of the game before the game is loaded" >&2
	exit 1
fi
grep -q 'ApplyGameAspect' kernel/main.c
