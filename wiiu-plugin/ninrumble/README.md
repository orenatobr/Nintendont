# NinRumble

Aroma (WUPS) plugin for the research on GamePad rumble of Nintendont in vWii. Version 0.5.0 is a read-only IOSU memory dumper; it does not vibrate anything yet.

## What the console logs showed
- The kernel side works: the Nintendont log has `Rumble: the game asks 1 0 0 0` and the kernel keeps the motor words and the `NINRMBL1` signature at `0x13003010` / `0x130030A0` of the vWii MEM2 (6.529).
- v0.3.0 (thread) logged 12 probes and stopped 0.3 s after its start. v0.4.1 (hook of `VPADRead`) logged only the four calls of the loader hook (`MCP_CompatLoadAVFile`, UPID 15, title `0005000247434445`) and never saw a `VPADRead` call during minutes of play.
- Reason: after `MCP_CompatLoadAVFile` returns, the Espresso cores are switched to vWii mode ([cafe2wii](https://wiiubrew.org/wiki/cafe2wii)), so no Cafe OS code (thread, `VPADRead`, `VPADControlMotor`) runs while a vWii game runs. Only the IOSU (the ARM side of the Wii U) stays alive, so the rumble needs code there.

## What v0.5.0 does
When the file `wiiu/iosudump.on` exists on the SD card, the first call of the hook copies the IOSU physical ranges `0x05000000` (3 MiB), `0x08000000` (3 MiB) and `0x10000000` (24 MiB) to `wiiu/iosu/XXXXXXXX.bin` (1 MiB per file), deletes the flag file and logs to `wiiu/ninrumble.log`. Without the flag file it only logs the call. It reads physical memory through `Mocha_IOSUMemoryRead` and writes nothing to the console memory or the NAND. The dump is then searched offline for the IOSU module that handles the GamePad motor.

## Use
1. Copy `ninrumble.wps` to `wiiu/environments/aroma/plugins/`, create an empty file `wiiu/iosudump.on`, reboot.
2. Launch any GameCube game once (the dump runs before vWii starts, so the launch takes a few seconds longer).
3. Read `wiiu/ninrumble.log` and copy the `wiiu/iosu` folder to the computer.

## Remove
Delete `ninrumble.wps` from that folder (and `wiiu/ninrumble.log`, `wiiu/iosu`).

## Build
```
docker build . -t ninrumble_builder
docker run --rm -v "$PWD":/project ninrumble_builder make
```
`source/logic.h` and `tests/logic_test.cpp` hold the memory scan of the abandoned Cafe side bridge; the host test still runs: `c++ -std=c++17 tests/logic_test.cpp -o /tmp/lt && /tmp/lt`.
