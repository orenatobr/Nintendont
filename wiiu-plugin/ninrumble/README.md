# NinRumble (archived)

Research on making the Wii U GamePad vibrate for Nintendont in vWii. **Archived: there is no working solution, and the experimental builds hung the console. Do not install a build with the IOSU dump.** Version 0.6.0 is inert (it only forwards `MCP_CompatLoadAVFile`); the dump is compiled in only with `-DNINRUMBLE_IOSU_DUMP`.

## What works
The Nintendont kernel side (6.529): the game asks for rumble (`Rumble: the game asks 1 0 0 0` in `ndebug.log`) and the kernel keeps the four motor words at `0x13003010` and the signature `NINRMBL1` at `0x130030A0` of the vWii MEM2. Pro Controller, Wiimote and GameCube pads vibrate through the normal paths.

## Why the GamePad cannot be reached
1. No Cafe OS code runs during a vWii game. The hook of `MCP_CompatLoadAVFile` runs once in the forwarder process (UPID 15, title `0005000247434445`); right after it returns the Espresso cores switch to vWii mode ([cafe2wii](https://wiiubrew.org/wiki/cafe2wii)). The thread of v0.3.0 stopped 0.3 s after its start (12 probes logged) and, with v0.4.1, `VPADRead` was never called again during minutes of play. So `VPADControlMotor` is not available.
2. Bluetooth does not reach the GamePad, and the `fw.img` DRC module forwards only the video I2C writes (see `CHANGELOG.md`, 6.527).
3. Only the IOSU stays alive. According to the [libdrc notes](https://garyodernichts.github.io/libdrc/docs/re/gpio.html) the motor is a GPIO of the GamePad itself (`GPIO4`, register `F0005114`), not a documented command of the wireless protocol; nothing documents which IOSU module sends it, so it would take reverse engineering of the IOSU firmware, which is not available here.

## What went wrong with the dumper
v0.5.0 and v0.5.1 copied IOSU physical ranges (`0x05000000`, `0x08000000`, `0x10000000`) to the SD card through `Mocha_IOSUMemoryRead`. The first run ended on a black screen with no file written; the second hung on the launch of a game and then at the boot. The SD card was clean (`fsck_msdos`). Removing the plugin and the flag file `wiiu/iosudump.on` is the recovery. Reads of 8 bytes at `0x50000000` and up were fine, reads of large ranges at the IOSU addresses were not.

## Build
```
docker build . -t ninrumble_builder
docker run --rm -v "$PWD":/project ninrumble_builder make
```
`source/logic.h` and `tests/logic_test.cpp` hold the memory scan of the abandoned Cafe side bridge; the host test still runs: `c++ -std=c++17 tests/logic_test.cpp -o /tmp/lt && /tmp/lt`.
