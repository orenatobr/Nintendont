#!/bin/sh
# The Gecko code handler writes code (32 bit writes, string writes, hooks): every one of those stores must be followed by
# dcbst, sync and icbi, or the CPU may fetch the old word (or the zeroes of a routine written to low memory).
set -e
cd "$(dirname "$0")/.."
awk '
/#write word to address|stbx\tr5,r9,r12|#store opcode|#stores b at the hook place|#stores b at the last word of the hook1 code/ {
	stores++; getline a; getline b; getline c
	if (a !~ /dcbst/ || b !~ /sync/ || c !~ /icbi/) { print "no cache sync after: " $0; bad = 1 }
}
END { if (stores != 5) { print "expected 5 code stores, found " stores; bad = 1 } exit bad }
' codehandler/codehandleronly.s
echo "codehandler sync: ok"
