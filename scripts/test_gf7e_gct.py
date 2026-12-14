#!/usr/bin/env python3
"""Test of teconmoon/codes/GF7E01.gct (Star Fox Assault, 16:9 only).

The file scales the horizontal projection by 0.75 in the two perspectives of the game (a 32 bit write at 0x801804A8 with a
stub, and a C2 insert at 0x8018030C and 0x8018068C), nops the early returns of the culling function 0x80068C7C, and has no
camera hook: the shipped 200 byte file had one at 0x80018400 and 0x80018410 that gave the camera 2.5 times its half angle.
The C2 bodies keep 0.75 in f13 instead of storing it to 0(r2) (inside the main stack) and loading it through r14 and f17.
"""

import glob
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_gct  # noqa: E402

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
PATH = os.path.join(ROOT, "teconmoon", "codes", "GF7E01.gct")

WRITES = {
    0x80003D00: 0xC3A2BCE0,  # lfs f29, -0x4320(r2): 0.75 from the game's constant at 0x8038A900
    0x80003D04: 0xEC441024,  # fdivs f2, f4, f2 (the displaced instruction)
    0x80003D08: 0xEC420772,  # fmuls f2, f2, f29
    0x80003D0C: 0x4817C7A0,  # b 0x801804AC
    0x801804A8: 0x4BE83858,  # b 0x80003D00
    0x80068D2C: 0x60000000,  # nop (early return of the culling function 0x80068C7C)
    0x80068D7C: 0x60000000,
    0x80068E60: 0x60000000,
    0x80068ED0: 0x60000000,
}
# C2 (insert ASM) at the store of f2 to 0(r4); the last word is the return slot the code handler fills in
C2 = {
    0x8018030C: [0xC1A2BCE0, 0xEC4D00B2, 0xD0440000, 0x00000000],  # lfs f13; fmuls f2, f13, f2; stfs f2, 0(r4)
    0x8018068C: [0xC1A2BCE0, 0xEC4D00B2, 0xD0440000, 0x00000000],
}


def parse(data: bytes) -> tuple[dict[int, int], dict[int, list[int]]]:
    """The 32 bit writes and the C2 bodies of a .gct."""
    writes: dict[int, int] = {}
    inserts: dict[int, list[int]] = {}
    i = 8
    while i + 8 <= len(data):
        head, value = struct.unpack_from(">II", data, i)
        i += 8
        if head == 0xF0000000:
            break
        address = 0x80000000 | (head & 0x00FFFFFF)
        if head >> 24 == 0x04:
            writes[address] = value
        elif head >> 24 == 0xC2:
            inserts[address] = list(struct.unpack_from(f">{2 * value}I", data, i))
            i += 8 * value
        else:
            raise AssertionError(f"code {head:08X} not used by this file")
    return writes, inserts


def main() -> None:
    """Runs the assertions."""
    with open(PATH, "rb") as f:
        data = f.read()
    assert data[:8] == bytes.fromhex("00d0c0de00d0c0de"), "header"
    assert check_gct.problems(data) == [], check_gct.problems(data)
    writes, inserts = parse(data)
    assert writes == WRITES, sorted(f"{a:08X}" for a in set(writes) ^ set(WRITES))
    assert inserts == C2, sorted(f"{a:08X}" for a in set(inserts) ^ set(C2))
    touched = set(writes) | {a + 4 * k for a, body in inserts.items() for k in range(len(body))}
    assert not touched & {0x80018400, 0x80018410}, "camera hook"
    assert not any(0x8038EC20 <= a < 0x8038EC24 for a in touched), "scratch word in the stack"
    for path in glob.glob(os.path.join(ROOT, "teconmoon", "codes", "*.gct")):
        with open(path, "rb") as f:
            assert check_gct.problems(f.read()) == [], path
    print("gct GF7E01: ok")


if __name__ == "__main__":
    main()
