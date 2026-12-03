#!/usr/bin/env python3
"""Flags Gecko codes that use the low memory of the Nintendont code handler (0x80001000 to 0x80002FFF).

Codes written for Dolphin may use that area as scratch space (the "60 FPS" code of Star Fox Assault writes 0x80001550);
on Nintendont it holds the code handler and the code list, and writing there made the picture shake.

Usage: check_gct.py FILE.gct [FILE.gct ...]   exits 1 when a file uses the area.
"""

from __future__ import annotations

import struct
import sys

LOW, HIGH = 0x80001000, 0x80003000


def problems(data: bytes) -> list[str]:
    """Returns one line for every code of a .gct that touches the code handler area.

    Args:
        data: the bytes of the .gct file.

    Returns:
        Descriptions of the offending codes, empty when there are none.
    """
    words = [struct.unpack_from(">I", data, i)[0] for i in range(0, len(data) - 3, 4)]
    found: list[str] = []
    i = 2  # the 00D0C0DE header
    while i + 1 < len(words):
        head, value = words[i], words[i + 1]
        i += 2
        if head == 0xF0000000:
            break
        kind = head >> 24
        address = 0x80000000 | (head & 0x01FFFFFF)
        if kind & 0xFE in (0x00, 0x02, 0x04, 0x06) and LOW <= address < HIGH:
            found.append(f"write to {address:08X}")
        if kind & 0xFE == 0x06:
            i += ((value + 7) // 8) * 2
        elif kind & 0xFE == 0xC2:
            found.extend(_asm_problems(words[i:i + value * 2], address))
            i += value * 2
    return found


def _asm_problems(asm: list[int], hook: int) -> list[str]:
    """Loads and stores of an inserted routine through a register set to 0x80000000 plus an offset in the area."""
    base: set[int] = set()
    found: list[str] = []
    for word in asm:
        op, rd, ra, low = word >> 26, (word >> 21) & 31, (word >> 16) & 31, word & 0xFFFF
        if op == 15 and ra == 0:  # lis rd
            base.discard(rd)
            if low == 0x8000:
                base.add(rd)
        elif 32 <= op <= 55 and ra in base and LOW <= 0x80000000 + low < HIGH:
            found.append(f"the routine inserted at {hook:08X} uses {0x80000000 + low:08X}")
    return found


def main(argv: list[str]) -> int:
    """Checks every file given; returns 1 when one uses the code handler area."""
    bad = 0
    for path in argv[1:]:
        with open(path, "rb") as f:
            for line in problems(f.read()):
                print(f"{path}: {line}")
                bad = 1
    return bad


if __name__ == "__main__":
    sys.exit(main(sys.argv))
