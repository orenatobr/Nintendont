// NinRumble: GamePad rumble for Nintendont in vWii.
//
// The Nintendont kernel keeps what the game asks of the motors of the 4 pads in 4 words at 0x13003010 of the vWii MEM2 and a
// signature at 0x13003068. This plugin hooks MCP_CompatLoadAVFile (the call the OS makes while it prepares vWii), starts a
// thread there, and the thread
//   1. buzzes the GamePad briefly every 10 seconds while it looks for the signature in the physical memory
//      (Mocha_IOSUMemoryRead), and logs the progress to /vol/external01/wiiu/ninrumble.log;
//   2. once found (one long buzz), reads the motor word of player 1 about 60 times a second and drives the GamePad motor with
//      VPADControlMotor / VPADStopMotor.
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
#include "logic.h"

WUPS_PLUGIN_NAME("NinRumble");
WUPS_PLUGIN_DESCRIPTION("GamePad rumble for Nintendont in vWii");
WUPS_PLUGIN_VERSION("v0.3.0");
WUPS_PLUGIN_AUTHOR("orenatobr");
WUPS_PLUGIN_LICENSE("GPLv2");

static FSClient sFs;
static FSCmdBlock sCmd;
static bool sFsReady = false;
static OSThread sThread;
alignas(16) static uint8_t sStack[0x8000];
static volatile bool sStarted = false;
alignas(0x40) static uint8_t sRead[0x40];
alignas(0x40) static uint8_t sPattern[16];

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

static int32_t buzz(uint8_t bytes)
{
    static bool inited = false;
    if (!inited) {
        VPADInit(); // refcounted, safe if the host process already did it
        inited = true;
    }
    memset(sPattern, 0xFF, sizeof(sPattern));
    return VPADControlMotor(VPAD_CHAN_0, sPattern, bytes);
}

static bool readMem(uint32_t addr, uint32_t size)
{
    return Mocha_IOSUMemoryRead(addr, sRead, size) == MOCHA_RESULT_SUCCESS;
}

static uint32_t word(const uint8_t *p)
{
    return (uint32_t) p[0] << 24 | (uint32_t) p[1] << 16 | (uint32_t) p[2] << 8 | p[3];
}

static int threadMain(int, const char **)
{
    uint32_t level = 0, range = 0, addr = kRanges[0].begin, probes = 0;
    uint32_t base = 0;
    bool found = false, scanDone = false, motorOn = false;
    uint32_t lastWord = 0xFFFFFFFF, tick = 0, bad = 0;
    OSTime lastBuzz = OSGetTime(), lastRefresh = 0;
    logLine("thread: scan starts at 0x%08X, step 0x%X", (unsigned) addr, (unsigned) kSteps[0]);
    for (;;) {
        if (!found && !scanDone) {
            for (int i = 0; i < 64 && !found; i++) {
                OSTime t0 = OSGetTime();
                bool ok = readMem(addr + kSigOffset, 8);
                if (probes < 12)
                    logLine("probe %u at 0x%08X: read %s in %lld us", (unsigned) probes, (unsigned) (addr + kSigOffset), ok ? "ok" : "failed", (long long) OSTicksToMicroseconds(OSGetTime() - t0));
                if (ok && magicOk(sRead)) {
                    base = addr;
                    found = true;
                    bad = 0;
                    logLine("FOUND vWii MEM2 base 0x%08X (probe %u, level %u)", (unsigned) base, (unsigned) probes, (unsigned) level);
                    buzz(8);
                } else if (!nextProbe(level, range, addr)) {
                    scanDone = true;
                    logLine("scan finished without the signature after %u probes", (unsigned) probes);
                    break;
                }
                if (!(++probes & 0x3FF))
                    logLine("scan: %u probes, now 0x%08X (level %u)", (unsigned) probes, (unsigned) addr, (unsigned) level);
            }
            if (!found && !scanDone && OSGetTime() - lastBuzz > (OSTime) OSMillisecondsToTicks(10000)) {
                lastBuzz = OSGetTime();
                logLine("alive: tick %u, motor=%d", (unsigned) ++tick, (int) buzz(2));
            }
            OSSleepTicks(OSMillisecondsToTicks(20));
            continue;
        }
        if (!found) { // scan ended: keep a slow heartbeat so the log shows the thread is still alive
            OSSleepTicks(OSMillisecondsToTicks(10000));
            logLine("alive: scan ended, tick %u, motor=%d", (unsigned) ++tick, (int) buzz(2));
            continue;
        }
        if (!readMem(base + kMotorOffset, 16)) {
            logLine("read of the motor words failed at base 0x%08X", (unsigned) base);
            OSSleepTicks(OSMillisecondsToTicks(500));
            continue;
        }
        uint32_t w = word(sRead);
        bool want = motorWanted(w);
        if (w != lastWord) {
            logLine("motor word 0x%08X -> %s", (unsigned) w, want ? "on" : "off");
            lastWord = w;
        }
        OSTime now = OSGetTime();
        if (want && (!motorOn || now - lastRefresh > (OSTime) OSMillisecondsToTicks(250))) {
            int32_t res = buzz(15);
            if (!motorOn || res < 0)
                logLine("VPADControlMotor = %d", (int) res);
            motorOn = true;
            lastRefresh = now;
        } else if (!want && motorOn) {
            VPADStopMotor(VPAD_CHAN_0);
            motorOn = false;
        }
        // the signature must stay valid, otherwise a new game started somewhere else: scan again
        if (!(++tick % 120)) {
            if (readMem(base + kSigOffset, 8) && magicOk(sRead))
                bad = 0;
            else if (++bad >= 5) {
                logLine("signature lost at 0x%08X, scanning again", (unsigned) base);
                found = scanDone = false;
                level = range = 0;
                addr = kRanges[0].begin;
                if (motorOn)
                    VPADStopMotor(VPAD_CHAN_0);
                motorOn = false;
            }
        }
        OSSleepTicks(OSMillisecondsToTicks(16));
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
    MochaUtilsStatus mocha = Mocha_InitLibrary();
    if (mocha == MOCHA_RESULT_SUCCESS)
        Mocha_UnlockFSClient(&sFs);
    sFsReady = true;
    logLine("---- hook: starting thread (mocha init %d)", (int) mocha);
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
