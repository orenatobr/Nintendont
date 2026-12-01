#!/bin/sh
# Compiles and runs the host test of the Loading screen.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -DLOADING_HOST_TEST -Iloader/source -o "$OUT/test_loading" scripts/test_loading.c loader/source/Loading.c
"$OUT/test_loading"
