#pragma once
// Decision logic of NinRumble, kept free of Wii U headers so a host test can run it.
#include <cstdint>

// The Nintendont kernel writes this signature at 0x130030A0 of the vWii MEM2 (offset 0x30A0 from its base, alone in its cache line).
constexpr uint32_t kSigOffset = 0x30A0;
// MotorCommand of the 4 pads, written by the PPC side hook of PADRead (0 off, 1 on, 2 stop at once).
constexpr uint32_t kMotorOffset = 0x3010;

inline bool magicOk(const uint8_t *b)
{
    return b[0] == 'N' && b[1] == 'I' && b[2] == 'N' && b[3] == 'R' && b[4] == 'M' && b[5] == 'B' && b[6] == 'L' && b[7] == '1';
}

// Player 1 is the GamePad: only "on" (1) makes it vibrate, 0 and 2 stop it.
inline bool motorWanted(uint32_t word)
{
    return (word & 3) == 1;
}

// Scan plan: three granularities over the ranges where the vWii memory can sit.
struct Range {
    uint32_t begin, end;
};
constexpr Range kRanges[] = {{0x50000000u, 0x90000000u}, {0x00000000u, 0x02000000u}, {0x28000000u, 0x50000000u}};
constexpr uint32_t kSteps[] = {0x100000u, 0x10000u, 0x1000u};

// Moves the cursor to the next probe address. Returns false when the whole plan is done.
inline bool nextProbe(uint32_t &level, uint32_t &range, uint32_t &addr)
{
    addr += kSteps[level];
    if (addr < kRanges[range].end && addr >= kRanges[range].begin)
        return true;
    if (++range < sizeof(kRanges) / sizeof(kRanges[0])) {
        addr = kRanges[range].begin;
        return true;
    }
    if (++level < sizeof(kSteps) / sizeof(kSteps[0])) {
        range = 0;
        addr = kRanges[0].begin;
        return true;
    }
    return false;
}
