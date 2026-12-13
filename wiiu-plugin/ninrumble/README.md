# NinRumble

Aroma (WUPS) plugin that makes the Wii U GamePad vibrate for Nintendont running in vWii. Version 0.4.1, not yet confirmed on a console. The 6.529 kernel side works (the Nintendont log shows `Rumble: the game asks 1 0 0 0`), but with v0.3.0 the plugin log stopped 0.3 s after the start: the thread or its process did not survive the switch to vWii. v0.4.0 has no thread but hung the console start up because the hook ran in every process; v0.4.1 acts only in the process that calls `MCP_CompatLoadAVFile`.

## Why a plugin
Inside vWii there is no path from the Nintendont kernel to the GamePad motor: Bluetooth cannot reach it and the vWii firmware only forwards video I2C to it. The Wii U side can reach the motor with `VPADControlMotor`, so the plugin bridges the two.

## How it works
- The Nintendont kernel (6.529 on) keeps the four motor words of the pads at `0x13003010` of the vWii MEM2 (0 off, 1 on, 2 stop at once) and a signature `NINRMBL1` at `0x130030A0`.
- The plugin hooks `VPADRead`, which the process that owns the GamePad calls every frame while vWii runs, and does a slice of work (at most every 8 ms) inside it. `MCP_CompatLoadAVFile` is hooked only to log.
- The slice scans the physical memory for the signature with `Mocha_IOSUMemoryRead` (1 MiB steps first, then 64 KiB, then 4 KiB), logs the base it finds (one long buzz), and from then on follows the motor word of player 1 about 60 times a second, calling `VPADControlMotor` while it is 1 and `VPADStopMotor` otherwise.
- If the signature disappears (another game), it scans again.

## Test behaviour
Everything goes to `wiiu/ninrumble.log` on the SD card, one line per step, including a heartbeat every 5 seconds (`alive: VPADRead calls N, loader hook calls M, ...`) that tells a hook that never ran from a scan that found nothing, and the return value of every `VPADControlMotor` call that starts the motor. FS and Mocha are set up again whenever the process id changes.

## Install
Copy `ninrumble.wps` to `wiiu/environments/aroma/plugins/` and reboot the console. Use Nintendont 6.529 or newer.

## Remove
Delete `ninrumble.wps` from that folder (and `wiiu/ninrumble.log` if you want). Nothing else is written to the console.

## Build
```
docker build . -t ninrumble_builder
docker run --rm -v "$PWD":/project ninrumble_builder make
```
Host test of the decision logic: `c++ -std=c++17 tests/logic_test.cpp -o /tmp/lt && /tmp/lt`.

## Risks
Reading physical memory through the IOSU can fault if the address is not mapped, which would hang the console until a power cycle (nothing is written to the NAND). The scan only visits MEM1 and the application memory area and logs its progress, so the last line of the log says where it stopped.
