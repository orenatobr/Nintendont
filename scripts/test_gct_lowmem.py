#!/usr/bin/env python3
"""Test of scripts/check_gct.py: the 60 FPS code of Star Fox Assault is flagged, the files in teconmoon/codes are clean."""

import glob
import os
import struct
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import check_gct  # noqa: E402

SIXTY_FPS = [0x00385AF7, 0x0000003C, 0xC2071124, 0x00000005, 0x9421FFF0, 0xBF810008, 0x3FE08000, 0x3FC04000,
             0x93DF1550, 0xC01F1550, 0xBB810008, 0x38210010, 0x60000000, 0x00000000]


def gct(*codes: int) -> bytes:
    """A .gct with the header and the end marker around the given words."""
    words = [0x00D0C0DE, 0x00D0C0DE, *codes, 0xF0000000, 0x00000000]
    return struct.pack(f">{len(words)}I", *words)


def main() -> None:
    """Runs the assertions."""
    assert check_gct.problems(gct(*SIXTY_FPS)) == ["the routine inserted at 80071124 uses 80001550"] * 2
    assert check_gct.problems(gct(0x04001550, 0x40000000)) == ["write to 80001550"]
    # the widescreen code of the same game writes its routine to 0x80003D00, outside the area
    assert check_gct.problems(gct(0x04003D00, 0xC3A2BCE0, 0x04018400, 0x4BFEB911)) == []
    files = glob.glob(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", "teconmoon", "codes", "*.gct"))
    assert files, "no .gct in teconmoon/codes"
    for path in files:
        with open(path, "rb") as f:
            assert check_gct.problems(f.read()) == [], path
    print("gct low memory: ok")


if __name__ == "__main__":
    main()
