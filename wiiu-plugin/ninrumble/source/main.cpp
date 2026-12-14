// NinRumble v0.6.0: ARCHIVED. The IOSU memory dumper below is compiled out unless NINRUMBLE_IOSU_DUMP is defined: both console
// runs with it (v0.5.0 and v0.5.1) ended with the console hung on the launch of a game and, after a power cycle, at the boot,
// while the card was clean (fsck_msdos). Do not install a build with the dump. Without it the plugin only logs the hook calls.
// Why the research stopped: see wiiu-plugin/ninrumble/README.md.
//
// (history) v0.5.0: research step, IOSU memory dumper.
//
// What the logs of v0.3.0 and v0.4.1 showed: the plugin hook of MCP_CompatLoadAVFile runs in the forwarder process of the game
// (title 0005000247434445 for Code Veronica) and, right after it returns, the Espresso cores are switched to vWii mode (see
// wiiubrew cafe2wii). No Cafe OS code runs from then on: the thread of v0.3.0 stopped 0.3 s after its start and VPADRead was never
// called again in v0.4.1. So VPADControlMotor cannot be reached while a vWii game runs. The only code that stays alive is the
// IOSU (the ARM side of the Wii U), so a GamePad rumble needs code there.
//
// To find where the IOSU handles the GamePad motor this version only reads: when the file /vol/external01/wiiu/iosudump.on
// exists, the first call of the hook copies some IOSU physical ranges to /vol/external01/wiiu/iosu/XXXXXXXX.bin (1 MiB per file),
// deletes the flag file and logs to wiiu/ninrumble.log. Without the flag file the plugin only logs the call. Nothing is written
// to the console memory or the NAND.
#include <coreinit/debug.h>
#include <coreinit/filesystem.h>
#include <coreinit/mcp.h>
#include <coreinit/time.h>
#include <coreinit/title.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mocha/mocha.h>
#include <wups.h>

WUPS_PLUGIN_NAME("NinRumble");
WUPS_PLUGIN_DESCRIPTION("ARCHIVED research plugin, inert unless built with NINRUMBLE_IOSU_DUMP");
WUPS_PLUGIN_VERSION("v0.6.0");
WUPS_PLUGIN_AUTHOR("orenatobr");
WUPS_PLUGIN_LICENSE("GPLv2");

#ifdef NINRUMBLE_IOSU_DUMP
struct Region {
    uint32_t begin, size;
};
// Physical IOSU ranges: MCP and its neighbours (0x05000000), MEM0 with the IOS kernel (0x08000000), the first 24 MiB of the DDR
// where the IOS processes (FS at 0x10700000 and the others) are loaded.
// v0.5.0 hung on the first range (0x05000000) with a black screen, so the ranges are tried one per boot, the riskiest last.
static const Region kRegions[] = {{0x10000000u, 0x01800000u}, {0x08000000u, 0x00300000u}, {0x05000000u, 0x00300000u}};
constexpr uint32_t kRegionCount = sizeof(kRegions) / sizeof(kRegions[0]);
constexpr uint32_t kFile = 0x100000u; // bytes per output file
constexpr uint32_t kChunk = 0x8000u;  // bytes per Mocha read

static FSClient sFs;
static FSCmdBlock sCmd;
static bool sFsReady = false;
static uint32_t sCalls = 0;
alignas(0x40) static uint8_t sBuf[kChunk];

static void logLine(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void logLine(const char *fmt, ...)
{
    if (!sFsReady)
        return;
    alignas(0x40) static char io[256];
    va_list ap;
    va_start(ap, fmt);
    int n = vsnprintf(io, sizeof(io) - 2, fmt, ap);
    va_end(ap);
    if (n <= 0)
        return;
    io[n++] = '\n';
    FSFileHandle fh;
    if (FSOpenFile(&sFs, &sCmd, "/vol/external01/wiiu/ninrumble.log", "a", &fh, FS_ERROR_FLAG_ALL) != FS_STATUS_OK)
        return;
    FSWriteFile(&sFs, &sCmd, (uint8_t *) io, 1, n, fh, 0, FS_ERROR_FLAG_ALL);
    FSCloseFile(&sFs, &sCmd, fh, FS_ERROR_FLAG_ALL);
}

static bool flagPresent()
{
    FSFileHandle fh;
    if (FSOpenFile(&sFs, &sCmd, "/vol/external01/wiiu/iosudump.on", "r", &fh, FS_ERROR_FLAG_ALL) != FS_STATUS_OK)
        return false;
    FSCloseFile(&sFs, &sCmd, fh, FS_ERROR_FLAG_ALL);
    return true;
}

// Copies one 1 MiB piece starting at addr to wiiu/iosu/XXXXXXXX.bin. Returns the number of chunks the IOSU refused to read.
static uint32_t dumpPiece(uint32_t addr, uint32_t size)
{
    char path[64];
    snprintf(path, sizeof(path), "/vol/external01/wiiu/iosu/%08X.bin", (unsigned) addr);
    FSFileHandle fh;
    if (FSOpenFile(&sFs, &sCmd, path, "w", &fh, FS_ERROR_FLAG_ALL) != FS_STATUS_OK) {
        logLine("cannot create %s", path);
        return 0xFFFFFFFF;
    }
    uint32_t failed = 0;
    for (uint32_t off = 0; off < size; off += kChunk) {
        logLine("rd 0x%08X", (unsigned) (addr + off)); // the last line of the log says where a hang happened
        if (Mocha_IOSUMemoryRead(addr + off, sBuf, kChunk) != MOCHA_RESULT_SUCCESS) {
            failed++;
            memset(sBuf, 0, kChunk);
        }
        FSWriteFile(&sFs, &sCmd, sBuf, 1, kChunk, fh, 0, FS_ERROR_FLAG_ALL);
    }
    FSCloseFile(&sFs, &sCmd, fh, FS_ERROR_FLAG_ALL);
    return failed;
}

static uint32_t readProgress()
{
    FSFileHandle fh;
    if (FSOpenFile(&sFs, &sCmd, "/vol/external01/wiiu/iosu/progress", "r", &fh, FS_ERROR_FLAG_ALL) != FS_STATUS_OK)
        return 0;
    alignas(0x40) static uint8_t b[0x40];
    uint32_t v = 0;
    if (FSReadFile(&sFs, &sCmd, b, 1, 1, fh, 0, FS_ERROR_FLAG_ALL) == 1)
        v = b[0];
    FSCloseFile(&sFs, &sCmd, fh, FS_ERROR_FLAG_ALL);
    return v;
}

static void writeProgress(uint32_t v)
{
    FSFileHandle fh;
    if (FSOpenFile(&sFs, &sCmd, "/vol/external01/wiiu/iosu/progress", "w", &fh, FS_ERROR_FLAG_ALL) != FS_STATUS_OK)
        return;
    alignas(0x40) static uint8_t b[0x40];
    b[0] = (uint8_t) v;
    FSWriteFile(&sFs, &sCmd, b, 1, 1, fh, 0, FS_ERROR_FLAG_ALL);
    FSCloseFile(&sFs, &sCmd, fh, FS_ERROR_FLAG_ALL);
}

// One range per boot: the index of the range is stored before the attempt, so a hang in range i is followed by range i+1 on
// the next boot. The flag file stays until every range was tried.
static void dumpNext()
{
    FSMakeDir(&sFs, &sCmd, "/vol/external01/wiiu/iosu", FS_ERROR_FLAG_ALL); // fails if it exists, which is fine
    uint32_t idx = readProgress();
    if (idx >= kRegionCount) {
        FSRemove(&sFs, &sCmd, "/vol/external01/wiiu/iosudump.on", FS_ERROR_FLAG_ALL);
        logLine("all %u ranges were tried, flag removed", (unsigned) kRegionCount);
        return;
    }
    writeProgress(idx + 1);
    const Region &r = kRegions[idx];
    logLine("range %u: 0x%08X, %u bytes", (unsigned) idx, (unsigned) r.begin, (unsigned) r.size);
    OSTime t0 = OSGetTime();
    uint32_t bad = 0;
    for (uint32_t off = 0; off < r.size; off += kFile) {
        uint32_t n = r.size - off < kFile ? r.size - off : kFile;
        uint32_t f = dumpPiece(r.begin + off, n);
        if (f == 0xFFFFFFFF)
            return;
        bad += f;
    }
    logLine("range %u done: %u refused chunks, %lld ms", (unsigned) idx, (unsigned) bad, (long long) OSTicksToMilliseconds(OSGetTime() - t0));
}
#endif

DECL_FUNCTION(MCPError, MCP_CompatLoadAVFile, int32_t handle, void *ptr, uint32_t *size, MCPCompatAVFile file)
{
#ifdef NINRUMBLE_IOSU_DUMP
    if (!sCalls++) {
        FSInit();
        FSAddClient(&sFs, FS_ERROR_FLAG_NONE);
        FSInitCmdBlock(&sCmd);
        MochaUtilsStatus mocha = Mocha_InitLibrary();
        if (mocha == MOCHA_RESULT_SUCCESS)
            Mocha_UnlockFSClient(&sFs);
        sFsReady = true;
        logLine("---- UPID %u title %016llX: mocha init %d", (unsigned) OSGetUPID(), (unsigned long long) OSGetTitleID(), (int) mocha);
        if (mocha == MOCHA_RESULT_SUCCESS && flagPresent()) {
            logLine("iosudump.on found");
            dumpNext();
        }
    }
    logLine("loader hook call %u, file %d", (unsigned) sCalls, (int) file);
#endif
    // default build: no file system, no Mocha, nothing but the original call
    return real_MCP_CompatLoadAVFile(handle, ptr, size, file);
}

WUPS_MUST_REPLACE(MCP_CompatLoadAVFile, WUPS_LOADER_LIBRARY_COREINIT, MCP_CompatLoadAVFile);
