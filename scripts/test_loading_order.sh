#!/bin/sh
# Checks the order of the autoboot Loading screen in loader/source/main.c: on a Wii U it must not start before the aspect of the game is sent to
# the kernel (SendEarlyAspect), because it would show in the aspect of the console and change a few seconds later (Killer 7, 4:3).
set -e
cd "$(dirname "$0")/.."
f=loader/source/main.c
# the only direct start of the Loading screen of an autoboot is the one for a console that is not a Wii U
n=$(grep -c "LoadingStart();" "$f")
[ "$n" -eq 2 ] || { echo "LoadingStart() calls: $n, expected 2 (not a Wii U, and StartAutobootLoading)"; exit 1; }
awk '
/if\(argsboot && !IsWiiU\(\)\)/ { guard = 1 }
/LoadingStart\(\);/ { if (!guard && !infn) { print "LoadingStart outside the not-a-Wii-U guard and StartAutobootLoading"; bad = 1 } guard = 0 }
/^static void StartAutobootLoading/ { infn = 1 }
/^}/ { infn = 0 }
END { exit bad }' "$f"
# StartAutobootLoading is called right after SendEarlyAspect, in both places
c=$(grep -c "StartAutobootLoading();" "$f")
[ "$c" -eq 2 ] || { echo "StartAutobootLoading() calls: $c, expected 2"; exit 1; }
grep -n -B3 "StartAutobootLoading();" "$f" | grep -q "SendEarlyAspect();" || { echo "StartAutobootLoading must follow SendEarlyAspect"; exit 1; }
echo "test_loading_order: OK"
