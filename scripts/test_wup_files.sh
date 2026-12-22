#!/bin/sh
# Compiles and runs the host test of the files of a Wii U package.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_wup_files" scripts/test_wup_files.c
"$OUT/test_wup_files"
