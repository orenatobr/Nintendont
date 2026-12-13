#include "../source/logic.h"
#include <cassert>
#include <cstdio>

int main()
{
    const uint8_t good[8] = {'N', 'I', 'N', 'R', 'M', 'B', 'L', '1'};
    const uint8_t bad[8] = {'N', 'I', 'N', 'R', 'M', 'B', 'L', '2'};
    assert(magicOk(good) && !magicOk(bad));
    assert(!motorWanted(0) && motorWanted(1) && !motorWanted(2) && !motorWanted(3));
    assert(motorWanted(0x80000001) && !motorWanted(0x80000002));
    // the plan visits every range at the three granularities and then ends
    uint32_t level = 0, range = 0, addr = kRanges[0].begin, n = 0, first1 = 0;
    while (nextProbe(level, range, addr)) {
        n++;
        if (level == 1 && !first1)
            first1 = addr;
    }
    assert(level == 3);
    assert(first1 == kRanges[0].begin);
    // 1 MiB: 1024 + 32 + 640 probes; 64 KiB and 4 KiB add the rest
    assert(n > 1024 + 32 + 640);
    printf("logic_test ok, %u probes\n", (unsigned) n);
    return 0;
}
