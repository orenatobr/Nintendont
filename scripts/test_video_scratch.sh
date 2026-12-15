#!/bin/sh
# Compiles and runs the host test of the VIConfigure copy of a runtime fill title (common/include/VideoScratch.h).
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
cc -Wall -Wextra -Werror -Icommon/include -o "$OUT/test_video_scratch" scripts/test_video_scratch.c
"$OUT/test_video_scratch"
