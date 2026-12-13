# NinRumble (probe)

Aroma (WUPS) plugin that explores GamePad rumble for Nintendont in vWii. This is probe 1, a test build, not the final feature.

## What it does
It hooks `MCP_CompatLoadAVFile` (the call the OS makes while it prepares vWii, the same point evWii and WiiScreenOff use), starts a thread, and from then on:
- buzzes the GamePad motor every 4 seconds with `VPADControlMotor` (this is intrusive on purpose, it is how you see that the thread is alive inside a Wii game);
- appends one line per buzz, with the return value of `VPADControlMotor`, to `wiiu/ninrumble.log` on the SD card.

## Install
Copy `ninrumble.wps` to `wiiu/environments/aroma/plugins/` and reboot the console.

## Remove
Delete `ninrumble.wps` from that folder (and `wiiu/ninrumble.log` if you want). Nothing else is written to the console.

## Build
```
docker build . -t ninrumble_builder
docker run --rm -v "$PWD":/project ninrumble_builder make
```

## Next steps
1. Confirm the thread keeps running while a Wii game runs (buzz every 4 s, lines in the log).
2. Find the physical base of the vWii memory with `Mocha_IOSUMemoryRead`, using a signature written by the Nintendont kernel.
3. Poll the `MotorCommand` word the kernel keeps for player 1 and call `VPADControlMotor` on change.
