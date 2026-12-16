#!/usr/bin/env python3
"""Splits a shared GameCube memory card image (Nintendont /saves/ninmem.raw) into one card per game.

Nintendont keeps one card per game (/saves/<game id>.raw) when the config bit "Multi" is off. A card that was shared until then holds
the saves of every game; this tool copies the files of each game to a card of its own, with the same size and the same block numbers,
so that the game finds its save where it left it. The shared card is only read.

    scripts/memcard_split.py ninmem.raw out_dir [--skip GPOE GM8E ...]

A game in --skip already has a card of its own and is left out. Run `--check card.raw` to verify the checksums of a card.
"""
import struct
import sys
from pathlib import Path

BLOCK = 0x2000
FIRST_DATA_BLOCK = 5
ENTRY = 64


def u16(b, o):
    return (b[o] << 8) | b[o + 1]


def checksum(words):
    """The two checksums of a directory or block table block: the sum of its 16 bit words and the sum of their complements."""
    c1 = c2 = 0
    for w in words:
        c1 = (c1 + w) & 0xFFFF
        c2 = (c2 + (w ^ 0xFFFF)) & 0xFFFF
    return (0 if c1 == 0xFFFF else c1), (0 if c2 == 0xFFFF else c2)


def words(block, start, end):
    return struct.unpack(">%dH" % ((end - start) // 2), block[start:end])


def dir_ok(b):
    return checksum(words(b, 0, 0x1FFC)) == (u16(b, 0x1FFC), u16(b, 0x1FFE))


def bat_ok(b):
    return checksum(words(b, 4, BLOCK)) == (u16(b, 0), u16(b, 2))


def newest(a, b, counter_at):
    return b if u16(b, counter_at) > u16(a, counter_at) else a


class Card:
    def __init__(self, data):
        if len(data) % BLOCK or len(data) < 0x40000:
            raise ValueError("not a memory card image")
        self.data = bytes(data)
        self.blocks = len(data) // BLOCK
        d = [self.data[BLOCK * i:BLOCK * (i + 1)] for i in (1, 2)]
        t = [self.data[BLOCK * i:BLOCK * (i + 1)] for i in (3, 4)]
        self.dir = newest(d[0], d[1], 0x1FFA)
        self.bat = newest(t[0], t[1], 4)

    def checksums_ok(self):
        return dir_ok(self.dir) and bat_ok(self.bat)

    def files(self):
        out = []
        for i in range(127):
            e = self.dir[i * ENTRY:(i + 1) * ENTRY]
            if e[0] == 0xFF:
                continue
            out.append((i, e, u16(e, 0x36), u16(e, 0x38)))
        return out

    def chain(self, first, length):
        blocks, b = [], first
        for _ in range(length):
            if b < FIRST_DATA_BLOCK or b >= self.blocks:
                raise ValueError("block %d out of range" % b)
            blocks.append(b)
            b = u16(self.bat, 0xA + (blocks[-1] - FIRST_DATA_BLOCK) * 2)
        return blocks


def split_one(card, game):
    """A card image with only the files of `game` (4 characters), their blocks where they were."""
    out = bytearray(len(card.data))
    out[:BLOCK] = card.data[:BLOCK]  # header: serial, size, encoding
    entries, used = [], []
    for _, e, first, length in card.files():
        if e[:4].decode("latin1") == game:
            entries.append(e)
            for b in card.chain(first, length):
                out[BLOCK * b:BLOCK * (b + 1)] = card.data[BLOCK * b:BLOCK * (b + 1)]
                used.append((b, u16(card.bat, 0xA + (b - FIRST_DATA_BLOCK) * 2)))
    directory = bytearray(BLOCK)
    for i in range(127):
        directory[i * ENTRY:(i + 1) * ENTRY] = b"\xff" * ENTRY
    for i, e in enumerate(entries):
        directory[i * ENTRY:(i + 1) * ENTRY] = e
    directory[0x1FC0:0x1FFA] = b"\x00" * 0x3A
    struct.pack_into(">H", directory, 0x1FFA, u16(card.dir, 0x1FFA))
    c1, c2 = checksum(words(bytes(directory), 0, 0x1FFC))
    struct.pack_into(">HH", directory, 0x1FFC, c1, c2)
    bat = bytearray(BLOCK)
    fat_blocks = card.blocks - FIRST_DATA_BLOCK
    for b, nxt in used:
        struct.pack_into(">H", bat, 0xA + (b - FIRST_DATA_BLOCK) * 2, nxt)
    struct.pack_into(">H", bat, 4, u16(card.bat, 4))
    struct.pack_into(">H", bat, 6, fat_blocks - len(used))
    struct.pack_into(">H", bat, 8, max([b for b, _ in used], default=FIRST_DATA_BLOCK - 1))
    c1, c2 = checksum(words(bytes(bat), 4, BLOCK))
    struct.pack_into(">HH", bat, 0, c1, c2)
    for i in (1, 2):
        out[BLOCK * i:BLOCK * (i + 1)] = directory
    for i in (3, 4):
        out[BLOCK * i:BLOCK * (i + 1)] = bat
    return bytes(out), len(entries), len(used)


def main(argv):
    if len(argv) >= 3 and argv[1] == "--check":
        card = Card(Path(argv[2]).read_bytes())
        print("checksums", "ok" if card.checksums_ok() else "BAD", "free blocks", u16(card.bat, 6))
        return 0 if card.checksums_ok() else 1
    if len(argv) < 3:
        print(__doc__)
        return 2
    card = Card(Path(argv[1]).read_bytes())
    out_dir = Path(argv[2])
    out_dir.mkdir(parents=True, exist_ok=True)
    skip = set(argv[4:]) if len(argv) > 3 and argv[3] == "--skip" else set()
    if not card.checksums_ok():
        print("the shared card fails its checksums, nothing written")
        return 1
    for game in sorted({e[:4].decode("latin1") for _, e, _, _ in card.files()}):
        if game in skip:
            print(game, "skipped (has a card of its own)")
            continue
        image, files, blocks = split_one(card, game)
        if not Card(image).checksums_ok():
            raise SystemExit("internal error: the card of %s fails its checksums" % game)
        (out_dir / (game + ".raw")).write_bytes(image)
        print(game, "%d file(s), %d block(s), %d free" % (files, blocks, card.blocks - FIRST_DATA_BLOCK - blocks))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
