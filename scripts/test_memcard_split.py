#!/usr/bin/env python3
"""Host test of scripts/memcard_split.py on a synthetic shared card: two games, chained blocks, valid checksums."""
import os
import struct
import sys
import tempfile

sys.path.insert(0, os.path.dirname(__file__))
import memcard_split as ms  # noqa: E402

BLOCKS = 256


def build_card():
    data = bytearray(BLOCKS * ms.BLOCK)
    data[:ms.BLOCK] = bytes(range(256)) * (ms.BLOCK // 256)
    files = {"GAAE": [(6, 7, 8)], "GBBE": [(9,), (12, 11)]}  # game -> files, each a chain of blocks
    directory = bytearray(b"\xff" * ms.BLOCK)
    bat = bytearray(ms.BLOCK)
    n = used = 0
    for game, chains in files.items():
        for chain in chains:
            e = bytearray(ms.ENTRY)
            e[0:4], e[4:6] = game.encode(), b"01"
            struct.pack_into(">HH", e, 0x36, chain[0], len(chain))
            directory[n * ms.ENTRY:(n + 1) * ms.ENTRY] = e
            n += 1
            for i, b in enumerate(chain):
                nxt = chain[i + 1] if i + 1 < len(chain) else 0xFFFF
                struct.pack_into(">H", bat, 0xA + (b - 5) * 2, nxt)
                data[b * ms.BLOCK:(b + 1) * ms.BLOCK] = bytes([b]) * ms.BLOCK
                used += 1
    directory[0x1FC0:0x1FFA] = b"\x00" * 0x3A
    struct.pack_into(">H", directory, 0x1FFA, 7)
    struct.pack_into(">HH", directory, 0x1FFC, *ms.checksum(ms.words(bytes(directory), 0, 0x1FFC)))
    struct.pack_into(">H", bat, 4, 9)
    struct.pack_into(">H", bat, 6, BLOCKS - 5 - used)
    struct.pack_into(">HH", bat, 0, *ms.checksum(ms.words(bytes(bat), 4, ms.BLOCK)))
    for i in (1, 2):
        data[i * ms.BLOCK:(i + 1) * ms.BLOCK] = directory
    for i in (3, 4):
        data[i * ms.BLOCK:(i + 1) * ms.BLOCK] = bat
    return bytes(data), files


def main():
    src, files = build_card()
    card = ms.Card(src)
    assert card.checksums_ok() and ms.u16(card.bat, 6) == BLOCKS - 5 - 6
    for game, chains in files.items():
        image, nfiles, nblocks = ms.split_one(card, game)
        out = ms.Card(image)
        assert out.checksums_ok(), game
        assert nfiles == len(chains) and nblocks == sum(len(c) for c in chains)
        assert len(image) == len(src) and ms.u16(out.bat, 6) == BLOCKS - 5 - nblocks
        assert {e[:4].decode() for _, e, _, _ in out.files()} == {game}
        for _, e, first, length in out.files():
            for b in out.chain(first, length):  # the data of every block is where it was
                assert image[b * ms.BLOCK:(b + 1) * ms.BLOCK] == bytes([b]) * ms.BLOCK
        other = {b for g, cs in files.items() if g != game for c in cs for b in c}
        for b in other:  # nothing of the other game
            assert image[b * ms.BLOCK:(b + 1) * ms.BLOCK] == bytes(ms.BLOCK)
    with tempfile.TemporaryDirectory() as d:
        path = os.path.join(d, "shared.raw")
        open(path, "wb").write(src)
        assert ms.main(["x", path, d, "--skip", "GBBE"]) == 0
        assert os.path.exists(os.path.join(d, "GAAE.raw")) and not os.path.exists(os.path.join(d, "GBBE.raw"))
    print("test_memcard_split: OK")


main()
