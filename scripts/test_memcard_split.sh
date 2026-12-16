#!/bin/sh
# Host test of the memory card splitter.
set -e
cd "$(dirname "$0")/.."
python3 scripts/test_memcard_split.py
