#!/bin/sh
# Compiles loader/source/wdvd.c for the host, with stand-ins for libogc and the IOS calls, and runs the test of WDVD_FST_ReadFile on it.
# One line of wdvd.c is changed in the host copy: FstName reads the name offset with a native 32 bit load, which is the big endian
# layout of the console; the host copy reads the three bytes.
set -e
cd "$(dirname "$0")/.."
OUT="$(mktemp -d)"
trap 'rm -rf "$OUT"' EXIT
mkdir -p "$OUT/stubs/ogc" "$OUT/stubs/sys"
cat > "$OUT/stubs/gccore.h" <<'STUB'
#include <stdint.h>
#include <stdbool.h>
#include <stdlib.h>
#include <string.h>
typedef uint8_t u8; typedef uint16_t u16; typedef uint32_t u32; typedef uint64_t u64;
typedef int8_t s8; typedef int16_t s16; typedef int32_t s32; typedef int64_t s64;
typedef volatile uint32_t vu32;
#define ATTRIBUTE_ALIGN(n) __attribute__((aligned(n)))
typedef struct { char b[32]; } dvddiskid;
typedef struct { void *data; u32 len; } ioctlv;
s32 IOS_Open(const char *, u32); s32 IOS_Close(s32);
s32 IOS_Ioctl(s32, u32, void *, u32, void *, u32);
s32 IOS_Ioctlv(s32, u32, u32, u32, ioctlv *);
STUB
: > "$OUT/stubs/ogc/es.h"; : > "$OUT/stubs/ogc/lwp_watchdog.h"; : > "$OUT/stubs/sys/dir.h"; : > "$OUT/stubs/sys/iosupport.h"
cat > "$OUT/stubs/malloc.h" <<'STUB'
#include <stdlib.h>
static inline void *memalign(size_t a, size_t n) { void *p = 0; posix_memalign(&p, a, n); return p; }
STUB
python3 - "$OUT/wdvd_host.c" <<'PY'
import sys
s = open("loader/source/wdvd.c").read()
old = "( *((u32 *)entry) & 0x00ffffff )"
if old not in s:
    sys.exit("FstName of wdvd.c changed: adapt this test")
open(sys.argv[1], "w").write(s.replace(old, "(((u8)entry->name_offset[0]<<16)|((u8)entry->name_offset[1]<<8)|(u8)entry->name_offset[2])"))
PY
cc -Wno-everything -g -I"$OUT/stubs" -Iloader/include -include stdio.h -o "$OUT/test_wdvd_files" "$OUT/wdvd_host.c" scripts/test_wdvd_files.c
"$OUT/test_wdvd_files"
