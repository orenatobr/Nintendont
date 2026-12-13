// NinRumble: GamePad rumble for Nintendont in vWii.
//
// The Nintendont kernel keeps what the game asks of the motors of the 4 pads in 4 words at 0x13003010 of the vWii MEM2 and a
// signature at 0x130030A0. v0.3.0 ran a thread started from MCP_CompatLoadAVFile, but its log stopped 0.3 s after the start
// (the thread or its process did not survive the switch to vWii). From v0.4.0 there is no thread: the work runs inside a hook
// of VPADRead, which the process that owns the GamePad calls every frame while vWii runs. Each call (at most every 8 ms)
//   1. looks for the signature in the physical memory (Mocha_IOSUMemoryRead) within a time budget of 1.5 ms, logging progress;
//   2. once found (one long buzz), reads the motor word of player 1 and drives the GamePad with VPADControlMotor / VPADStopMotor.
// Everything goes to /vol/external01/wiiu/ninrumble.log, including a heartbeat every 5 s that says how many times VPADRead and
// the loader hook were called, so a silent log can be told apart from a hook that never ran.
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
#include <vpad/input.h>
#include <wups.h>
#include "logic.h"

WUPS_PLUGIN_NAME("NinRumble");
WUPS_PLUGIN_DESCRIPTION("GamePad rumble for Nintendont in vWii");
WUPS_PLUGIN_VERSION("v0.4.1");
WUPS_PLUGIN_AUTHOR("orenatobr");
WUPS_PLUGIN_LICENSE("GPLv2");

static FSClient sFs;
static FSCmdBlock sCmd;
static bool sFsReady = false;
static uint32_t sUpid = 0xFFFFFFFF; // process the state below belongs to: it is rebuilt when the process changes
static volatile uint32_t sVwiiUpid = 0xFFFFFFFF; // process that called MCP_CompatLoadAVFile: the only one where the hooks do anything
alignas(0x40) static uint8_t sRead[0x40];
alignas(0x40) static uint8_t sPattern[16];

// scan and follow state
static uint32_t sLevel, sRange, sAddr, sProbes, sBase, sBad, sTick;
static bool sFound, sScanDone, sMotorOn;
static uint32_t sLastWord;
static OSTime sLastPump, sLastRefresh, sLastBeat;
static uint32_t sVpadCalls, sMcpCalls, sPumps;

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

static void restartScan()
{
    sLevel = sRange = sProbes = sBad = 0;
    sAddr = kRanges[0].begin;
    sFound = sScanDone = sMotorOn = false;
    sLastWord = 0xFFFFFFFF;
}

// FS and Mocha are per process: set them up again whenever the process changed since the last call.
static void ensureProcess()
{
    uint32_t upid = OSGetUPID();
    if (upid == sUpid)
        return;
    sUpid = upid;
    sFsReady = false;
    FSInit();
    FSAddClient(&sFs, FS_ERROR_FLAG_NONE);
    FSInitCmdBlock(&sCmd);
    MochaUtilsStatus mocha = Mocha_InitLibrary();
    if (mocha == MOCHA_RESULT_SUCCESS)
        Mocha_UnlockFSClient(&sFs);
    sFsReady = true;
    restartScan();
    sLastBeat = sLastRefresh = sLastPump = OSGetTime();
    logLine("---- process UPID %u title %016llX: mocha init %d, scan starts at 0x%08X step 0x%X", (unsigned) upid,
            (unsigned long long) OSGetTitleID(), (int) mocha, (unsigned) sAddr, (unsigned) kSteps[0]);
}

// One slice of work, called from the hooks. Cheap when called more often than every 8 ms.
static void pump()
{
    // VPADRead is called by every process of the console, system ones at boot included (v0.4.0 hung the start up by setting up
    // FS and Mocha in all of them): act only in the process that loads the vWii firmware.
    if (OSGetUPID() != sVwiiUpid)
        return;
    ensureProcess();
    OSTime now = OSGetTime();
    if (now - sLastPump < (OSTime) OSMillisecondsToTicks(8))
        return;
    sLastPump = now;
    sPumps++;

    if (now - sLastBeat > (OSTime) OSMillisecondsToTicks(5000)) {
        sLastBeat = now;
        logLine("alive: VPADRead calls %u, loader hook calls %u, pumps %u, found %d, probes %u, level %u", (unsigned) sVpadCalls, (unsigned) sMcpCalls,
                (unsigned) sPumps, (int) sFound, (unsigned) sProbes, (unsigned) sLevel);
    }

    if (!sFound) {
        if (sScanDone)
            return;
        OSTime t0 = OSGetTime();
        while (OSGetTime() - t0 < (OSTime) OSMicrosecondsToTicks(1500)) {
            if (readMem(sAddr + kSigOffset, 8) && magicOk(sRead)) {
                sBase = sAddr;
                sFound = true;
                sBad = 0;
                logLine("FOUND vWii MEM2 base 0x%08X (probe %u, level %u)", (unsigned) sBase, (unsigned) sProbes, (unsigned) sLevel);
                buzz(8);
                return;
            }
            uint32_t oldLevel = sLevel;
            if (!nextProbe(sLevel, sRange, sAddr)) {
                sScanDone = true;
                logLine("scan finished without the signature after %u probes", (unsigned) sProbes);
                return;
            }
            if (sLevel != oldLevel)
                logLine("scan: level %u done, now step 0x%X (%u probes)", (unsigned) oldLevel, (unsigned) kSteps[sLevel], (unsigned) sProbes);
            else if (!(++sProbes & 0x3FFF))
                logLine("scan: %u probes, now 0x%08X (level %u)", (unsigned) sProbes, (unsigned) sAddr, (unsigned) sLevel);
        }
        return;
    }

    if (!readMem(sBase + kMotorOffset, 16)) {
        logLine("read of the motor words failed at base 0x%08X", (unsigned) sBase);
        return;
    }
    uint32_t w = word(sRead);
    bool want = motorWanted(w);
    if (w != sLastWord) {
        logLine("motor word 0x%08X -> %s", (unsigned) w, want ? "on" : "off");
        sLastWord = w;
    }
    if (want && (!sMotorOn || now - sLastRefresh > (OSTime) OSMillisecondsToTicks(250))) {
        int32_t res = buzz(15);
        if (!sMotorOn || res < 0)
            logLine("VPADControlMotor = %d", (int) res);
        sMotorOn = true;
        sLastRefresh = now;
    } else if (!want && sMotorOn) {
        VPADStopMotor(VPAD_CHAN_0);
        sMotorOn = false;
    }
    // the signature must stay valid, otherwise a new game started somewhere else: scan again
    if (!(++sTick % 60)) {
        if (readMem(sBase + kSigOffset, 8) && magicOk(sRead))
            sBad = 0;
        else if (++sBad >= 5) {
            logLine("signature lost at 0x%08X, scanning again", (unsigned) sBase);
            if (sMotorOn)
                VPADStopMotor(VPAD_CHAN_0);
            restartScan();
        }
    }
}

DECL_FUNCTION(int32_t, VPADRead, VPADChan chan, VPADStatus *buffers, uint32_t count, VPADReadError *outError)
{
    int32_t res = real_VPADRead(chan, buffers, count, outError);
    if (OSGetUPID() != sVwiiUpid)
        return res;
    if (!sVpadCalls++)
        logLine("first VPADRead call (UPID %u)", (unsigned) OSGetUPID());
    pump();
    return res;
}

DECL_FUNCTION(MCPError, MCP_CompatLoadAVFile, int32_t handle, void *ptr, uint32_t *size, MCPCompatAVFile file)
{
    sVwiiUpid = OSGetUPID();
    ensureProcess();
    logLine("loader hook call %u, file %d", (unsigned) ++sMcpCalls, (int) file);
    return real_MCP_CompatLoadAVFile(handle, ptr, size, file);
}

WUPS_MUST_REPLACE(VPADRead, WUPS_LOADER_LIBRARY_VPAD, VPADRead);
WUPS_MUST_REPLACE(MCP_CompatLoadAVFile, WUPS_LOADER_LIBRARY_COREINIT, MCP_CompatLoadAVFile);
