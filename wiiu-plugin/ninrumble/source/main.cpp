// NinRumble probe 1: does a thread started on the way into vWii keep running while a Wii game runs,
// and can it make the GamePad motor buzz? The thread buzzes the GamePad every 4 seconds and logs
// every step to /vol/external01/wiiu/ninrumble.log (read it after leaving the game).
#include <coreinit/filesystem.h>
#include <coreinit/mcp.h>
#include <coreinit/thread.h>
#include <coreinit/time.h>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mocha/mocha.h>
#include <vpad/input.h>
#include <wups.h>

WUPS_PLUGIN_NAME("NinRumble");
WUPS_PLUGIN_DESCRIPTION("GamePad rumble for Nintendont in vWii (probe)");
WUPS_PLUGIN_VERSION("v0.1.0");
WUPS_PLUGIN_AUTHOR("orenatobr");
WUPS_PLUGIN_LICENSE("GPLv2");

static FSClient sFs;
static FSCmdBlock sCmd;
static bool sFsReady = false;
static OSThread sThread;
alignas(16) static uint8_t sStack[0x8000];
static volatile bool sStarted = false;

static void logLine(const char *fmt, ...) __attribute__((format(printf, 1, 2)));
static void logLine(const char *fmt, ...)
{
    if (!sFsReady)
        return;
    static char io[256] __attribute__((aligned(0x40)));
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

static int threadMain(int, const char **)
{
    VPADInit();
    for (uint32_t i = 0;; i++) {
        static uint8_t pattern[4] __attribute__((aligned(0x40))) = {0xFF, 0xFF, 0xFF, 0xFF};
        int32_t res = VPADControlMotor(VPAD_CHAN_0, pattern, sizeof(pattern));
        logLine("tick %u t=%llu motor=%d", (unsigned) i, (unsigned long long) OSGetTime(), (int) res);
        OSSleepTicks(OSMillisecondsToTicks(4000));
    }
    return 0;
}

static void startOnce()
{
    if (sStarted)
        return;
    sStarted = true;
    FSInit();
    FSAddClient(&sFs, FS_ERROR_FLAG_NONE);
    FSInitCmdBlock(&sCmd);
    if (Mocha_InitLibrary() == MOCHA_RESULT_SUCCESS)
        Mocha_UnlockFSClient(&sFs);
    sFsReady = true;
    logLine("---- hook: starting thread");
    OSCreateThread(&sThread, threadMain, 0, nullptr, sStack + sizeof(sStack), sizeof(sStack), 16, OS_THREAD_ATTRIB_AFFINITY_ANY);
    OSSetThreadName(&sThread, "NinRumble");
    OSResumeThread(&sThread);
}

DECL_FUNCTION(MCPError, MCP_CompatLoadAVFile, int32_t handle, void *ptr, uint32_t *size, MCPCompatAVFile file)
{
    startOnce();
    return real_MCP_CompatLoadAVFile(handle, ptr, size, file);
}

WUPS_MUST_REPLACE(MCP_CompatLoadAVFile, WUPS_LOADER_LIBRARY_COREINIT, MCP_CompatLoadAVFile);
