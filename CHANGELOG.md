# Changelog

All notable changes of this fork are listed here, newest first. The fork follows
[FIX94/Nintendont](https://github.com/FIX94/Nintendont) at commit `7a18345`; changes before that are in
[NEWS.md](NEWS.md) and the upstream history. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## At a glance

### Games fixed by this fork (Wii U vWii, all confirmed on a console)

| Game | What was wrong | Fix | Since | Where it lives |
|---|---|---|---|---|
| Loading screen (all games) | always 16:9, a 4:3 game started in 16:9 and jumped | takes the aspect of the game from the first picture, also on a Virtual Console launch | 6.533, 6.541 | game ini `AspectRatio` |
| HOME menu (all games) | stretched the game, did not close, sound glitch | aspect of the game, HOME closes the menu, audio DMA stopped while it is open | 6.512, 6.533 | built in |
| Baten Kaitos, Baten Kaitos Origins | black line at the bottom | keeps the render height, the video output gets 480 lines | 6.512 | `KeepHeight` in `GKB_.ini`, `GK4_.ini` |
| Evolution Worlds | black bar on the right | 3D viewport and scissor use the EFB width | 6.531, 6.533, 6.534 | `GamePatch = EwViewport` in `GEW_.ini` |
| Final Fantasy Crystal Chronicles | black screen, then thin bars | heap of the render buffers is 64 KB bigger | 6.542 | `codes/GCCE01.static.gct`, `GCCE.ini` |
| Geist | 4:3 picture | 16:9 with Force Widescreen | 6.512 | `GITE.ini` |
| The Hobbit | freeze on the first credits screen | keeps the render height | 6.512 | `KeepHeight` in `GHB_.ini` |
| Killer 7 | sound glitch on the HOME menu | audio DMA stopped while the menu is open | 6.512 | built in |
| Metal Gear Solid: The Twin Snakes | thin bars at the top and the bottom | vertical fill of the 448 line tables, 449 render lines | 6.512 | `VerticalFill`, `FillRender` in `GGS_.ini` |
| Metroid Prime | black screen | the 1.00 cheat file is skipped on the 1.02 disc | 6.512 | `GM8_.ini`, built in |
| Phantasy Star Online I & II | black screen after the date and time | cache flush for the cheat routine, calendar prompt goes on | 6.512 to 6.515 | `GamePatch = PsoCalendar` in `GPO_.ini` |
| Resident Evil Code: Veronica X | light bar on the right, rumble | cuts 16 columns, rumble also goes to another controller | 6.518, 6.523 | `CropRight = 608` in `GCD_.ini` |
| Sphinx and the Cursed Mummy | bars, dark picture, no memory card, crash at Manage Memory Card | copy takes the 448 lines, no sharp filter, own card, retry | 6.512, 6.516, 6.531 | `GamePatch = SphinxCard, SphinxMode` and `Sharp = False` in `GXP_.ini` |
| Skies of Arcadia Legends (GEAE8P) | blurry band just ahead of the characters | textures are loaded without mip maps | 6.554 | `codes/GEAE8P.static.gct` |
| Star Fox Adventures (GSAE01, revision 1) | subtitles ahead of the voice | the first line waits for the voice, time stamps keep their fraction | 6.553, 6.555 | `codes/GSAE01.static.gct` |
| Star Fox Assault | shaking, thin bars | 16:9 file without the 60 FPS code, runtime fill of the video window | 6.512, 6.531, 6.547 | `RuntimeFill = True` in `GF7E.ini`, `codes/GF7E01.gct` |
| Wario World | black bars on the sides, thin bars at the top and the bottom | video width 688, then the mode is built with 480 lines | 6.538, 6.551 | `codes/GWWE01.static.gct`, `GWWE.ini` |
| Super Mario Sunshine, Resident Evil 4, Beyond Good & Evil | bars, hangs | 480 line mode, 640 by 480 mode, 16:9 copy | earlier | `GamePatch`, `ForceWiiUWide`, `VerticalFill`, `OwnVideoWidth` (6.552) |

### Game ini keys (`/teconmoon/<id4>.ini` over `/teconmoon/<id3>_.ini`, the family file for every region)

| Key | Values | Effect |
|---|---|---|
| `AspectRatio` | 1 (16:9), 2 (4:3) | Wii U Widescreen on or off for this game |
| `wideScreenHack`, `ProgressiveScan`, `SkipIPL`, `PatchPAL50` | True or False | Force Widescreen, Force Progressive, Skip IPL, Patch PAL50 |
| `VideoMode`, `Deflicker` | Auto, PAL50, PAL60, NTSC, MPAL; True or False | forced video mode and its GX deflicker filter |
| `VideoScale`, `VideoOffset` | 40 to 120 or 0; -20 to 20 | width and position of the picture |
| `Sharp` | True or False | sharper vertical copy filter (on unless False) |
| `KeepHeight`, `NoOverscanHook` | True or False | keep the render height of a 448 line game; leave `GXAdjustForOverscan` alone |
| `RuntimeFill` | True or False | fill the 448 line video window a game builds at run time to 480 lines |
| `CropRight` | 0, 624, 608, 592 | columns read by the video interface |
| `GamePatch` | `Sunshine480`, `Re4Mode`, `PsoCalendar`, `SphinxCard`, `EwViewport`, `BgeMode`, `SphinxMode` | code patches found by shape in the executable (6.552) |
| `FillRender`, `ForceWiiUWide`, `VerticalFill`, `OwnVideoWidth` | True or False | see `common/include/GamePatch.h` (6.552) |
| `XfbScan`, `BtProbe` | True or False | diagnostics written to `ndebug.log` |

Per game fixes that are data go to the card: `/codes/<id6>.gct` (Gecko codes), `/codes/<id6>.static.gct` (constant writes applied at load) and `/teconmoon/*.ini`. Every release ships them next to `boot.dol`.

## [Unreleased]

### Notes
- GamePad rumble in vWii: not possible with what we have. The plugin route (`wiiu-plugin/ninrumble`) is archived: no Cafe OS code runs while a vWii game runs, and reading IOSU memory to look for the motor path hung the console. Details in `wiiu-plugin/ninrumble/README.md`. The kernel keeps the rumble words for the other controllers.

### Added
- One memory card of 251 blocks per game. `nincfg.bin` of the repository is the default config with the memory card emulation on, 251 blocks and the "Multi" option off (Nintendont then keeps `/saves/<game id>.raw` for every game). A game that shared `/saves/ninmem.raw` found it full (Resident Evil 4: "not enough space on the memory card"). `scripts/memcard_split.py ninmem.raw out_dir --skip <ids>` copies the saves of each game of a shared card to a card of its own, with the same blocks, and checks the checksums (`scripts/test_memcard_split.sh`); the shared card is only read. Done on the console: 18 games got their own card, `ninmem.raw` stays as a backup.
- Settings of Resident Evil Code Veronica X (US) for the card, `teconmoon/GCDE.ini`: `ProgressiveScan = True`. Copy it to `/teconmoon/`. Confirmed on a console with 6.529 (Wii U): the alternating lines of the 480i picture are gone and the image is clean. It stays an ini, not a default of the loader, because Force Progressive changes the video mode of every game that uses it. The same setting may help the other regions of the game (not tried).

## [6.557] - 2026-12-30

Holding POWER on a GamePad, a Wiimote or a Pro Controller turns the console off in a game.

### Fixed
- **Holding POWER on a controller turns the console off in a game, as the console button does.** Four buttons, three signals. The console front button was already read by the kernel (`HW_GPIO_IN`). The GamePad POWER bit (`WiiDRC_ShutdownRequested`) was only read when the GamePad had a player slot, so with `WiiUGamepadSlot = None` it did nothing: it is now read always. A Wiimote and a Wii U Pro Controller have no power bit in the input report: the pad closes its Bluetooth link with the HCI reason "about to power off" (0x15, what libogc calls `WPAD_DISCON_POWER_OFF`), the kernel now listens for it and shuts the console down, for a paired pad only (the stack accepts any incoming link). A battery that dies (0x14), a pad out of range (0x08) or a link Nintendont closes (0x16) are left alone. Every link closed by a pad is logged with its HCI reason in `ndebug.log` (`BT: link of ... HCI reason 0x..`), to check what a Pro Controller really sends. The reasons and the GamePad bit are in `common/include/PowerOff.h`, tested by `scripts/test_power_off.sh`. Not tried on a console yet.

## [6.556] - 2026-12-22

The loader and the kernel change: a Virtual Console package can carry its own settings and Gecko files.

### Added
- **Files inside a Virtual Console package.** The package (WUP) of a GameCube game can carry `teconmoon/<id4>.ini`, `teconmoon/<id3>_.ini`,
  `codes/<id6>.gct` and `codes/<id6>.static.gct` next to `game.iso`, and nothing has to be copied to the card. The loader reads them from the virtual
  disc (`WDVD_FST_ReadFile`, by path, the disc stays closed) once the game id is known: the ini of the package goes under the one on the card, key by key, in
  the early aspect and in the game settings. The two codes files are copied to `/teconmoon/wup/<id6>.gct` and `.static.gct` at every start (an older copy
  is emptied when the package has none). The Gecko file is handed to the kernel as the cheat file of the game (`NIN_CFG_CHEAT_PATH`), unless there is a
  `/codes/<id6>.gct` on the card; the kernel looks for `/codes/<id6>.static.gct` and then for the copy in `/teconmoon/wup/` (a Virtual Console start only).
  The names are in `common/include/WupFiles.h`, tested by `scripts/test_wup_files.sh`. Written by the TeconMoonWiiVCInjector app. Not tried on a console yet.

## [6.555] - 2026-12-21

The code of the kernel and of the loader does not change: the version number, a rebuild of the loader and a card file.

### Fixed
- **Star Fox Adventures (USA, revision 1), subtitles ahead of the voice** (`codes/GSAE01.static.gct`). A recording of
  the console showed that the file of 6.553 starts subtitle and voice together, and that the later lines still came
  early. The time stamps of the game are minutes, seconds and frames, and `subtitleBuildLineTable` divides the frames by
  60 as an integer, so the fraction of a second is lost. It now keeps it and adds 6 frames (19 instructions in place at
  `0x8001B940`). Over 14 cut scenes (44 lines) the median difference between the voice and the stamp with its fraction
  is 0.02 s. In the recorded scene (the shop) the mean difference goes from 0.58 s to 0.31 s by the same rule the game
  uses. Lines without a stamp are still estimated by the game from their number of characters and can be off by up to
  1 s. Confirmed on a console.

## [6.554] - 2026-12-21

The code of the kernel and of the loader does not change: the version number, a rebuild of the loader and a card file.

### Fixed
- **Skies of Arcadia Legends (USA), blurry band ahead of the characters** (`codes/GEAE8P.static.gct`). The file of
  6.553 (LOD bias of -1.0) had no visible effect on a console. A test file that loaded every texture with point
  filtering and no mip maps removed the band on the console, so it is the mip mapping of the game. The new file clears
  the mip bits of the minification filter where every texture is loaded (`GXLoadTexObjPreLoaded`, `0x80250358`), with
  the routine in the body of an empty debug print (`0x801DBE1C`). Magnification stays as the game asks. Without mip maps
  far surfaces may shimmer, and it may cost frames. Confirmed on a console: the band is gone, the picture is sharp and
  no frames are dropped.

## [6.553] - 2026-12-21

Two fixes that are data for the card. The code of the kernel and of the loader does not change. The Skies of Arcadia
one did not work on a console (replaced in 6.554), the Star Fox Adventures one only fixed the first line (completed in 6.555). Both files check an instruction of the executable first, so another region or revision is left alone.

### Fixed

- **Skies of Arcadia Legends (USA), blurry band ahead of the characters** (`codes/GEAE8P.static.gct`). The band is in
  the retail game too ([GameSpot](https://www.gamespot.com/reviews/skies-of-arcadia-legends-review/1900-2909788/),
  [Nintendo World Report](http://www.nintendoworldreport.com/review/4059/skies-of-arcadia-legends-gamecube)): the game
  passes a LOD bias of 0 to `GXInitTexObjLOD`, so the mip levels change close to the character. The two texture setups
  (`0x80299BA4`, `0x8029D65C`) now load -1.0, which doubles that distance. Textures of one material path (`0x80299AC8`)
  go from bilinear with the nearest mip to trilinear, which softens the edge between levels; palette textures keep
  their filter. Watch for shimmer far away and for dropped frames.
- **Star Fox Adventures (USA, revision 1), voice and subtitles** (`codes/GSAE01.static.gct`). The game starts the
  subtitle when the disc has prepared the voice, and starts the voice later at a command of the cutscene. A disc takes
  time to prepare, Nintendont does it at once. `subtitleUpdateAndDraw` (`0x8001B538`) now holds the first line, with
  its clock, while a prepared voice has not started, for 120 frames at most. The routine sits in the body of the
  `OSReport` of the game (`0x8007D858`), which does nothing and is now a `blr`. This fixes subtitles that show before
  the voice; subtitles that come after it have another cause. Addresses from the
  [decompiled game](https://github.com/zcanann/SFA-Decomp) (GSAE01 revision 1, the hash of `main.dol` matches).

## [6.552] - 2026-12-16

Wario World confirmed on a console with 6.551. Cleanup release: the game specific code is data now.

### Changed
- The code patches that ran for lists of title ids in `kernel/Patch.c` are the `GamePatch` key of the game ini (`common/include/GamePatch.h`). The loader stores the bits in the high byte of `NIN_CFG.VideoMode`, which nothing else uses, so `nincfg.bin` keeps its format. New family inis: `GMS_`, `G4B_`, `GPO_`, `GEW_`, `GGE_`, `GGS_`; `GXP_` gets the Sphinx patches.
- The title checks of `CommonConfig.h` (Resident Evil 4, Beyond Good & Evil, Metal Gear Solid) are the keys `ForceWiiUWide`, `VerticalFill` and `OwnVideoWidth`; the copy scale of Metal Gear Solid is `FillRender`.
- The XFB Scan saves the executable of any game once as `/dol_<id6>.bin` (it was a diagnostic of one title).
- A game whose ini is not on the card no longer gets its patch: copy `teconmoon/*` and `codes/*` of the release.

### Removed
- `RuntimeFill = Window`, `Copy`, `Native` and `Xfb`, the experiments of the Wario World investigation. `RuntimeFill = True` stays.
- The Wario World frame buffer log and the config bits 29 and 30.

## [6.551] - 2026-12-16

### Fixed
- Wario World: the thin bars at the top and the bottom are gone. The game builds its mode at `0x80042080` with 448 lines and derives the floats of its viewport and aspect from those fields before `VIConfigure`, so the runtime hook left them at 448 while the mode said 480 and the game stopped after its first frame. The strategy of Super Mario Sunshine fixes it: `codes/GWWE01.static.gct` changes the `448` and the vertical origin `16` where the mode is built (`li r5,480` at `0x800420E0`, `li r3,0` at `0x800420EC`). Console log: the VI window goes from 448 to 480 lines, no stop.

## [6.550] - 2026-12-16

### Added
- With the XFB Scan on, the PPC hook logs the interrupt state of the PI, the CP, the PE and the VI and the threads of the game (what each one waits on, SRR0, LR, four return addresses). It showed that the game keeps running with the 480 line mode of 6.551.

## [6.549] - 2026-12-16

### Added
- `RuntimeFill = Native`, a real 480 line mode (efb 480, xfb 480). Experiment of the Wario World investigation, removed in 6.552.

## [6.548] - 2026-12-16

### Fixed
- `RuntimeFill` alone installs the `VIConfigure` hook (it was only searched for with a video width, an offset or a forced mode).

## [6.547] - 2026-12-16

### Fixed
- Star Fox Assault: the thin bars are the 448 line video window of the game, not rows inside the EFB, so the runtime fill of the `VIConfigure` hook removes them (`RuntimeFill = True` in `GF7E.ini`). The copy patch of 6.545 is removed.

## [6.546] - 2026-12-15

### Added
- XFB Scan: log of the two frame buffer pointers of Wario World (diagnostic, removed in 6.552).

## [6.543] to [6.545] - 2026-12-15

Investigation of the thin bars of Star Fox Assault and Wario World. All of it was replaced by 6.547 and 6.551: a copy patch (6.545), a static gct for the render size (6.543, withdrawn after it made one 32 line bar) and the `RuntimeFill = Window`, `Copy` and `Xfb` variants. What was learned: read the XFB scan first (`VTR/DCR`), a window of 448 lines is a video window problem, rows inside a 480 line EFB are a copy problem.

## [6.542] - 2026-12-15

### Fixed
- Final Fantasy Crystal Chronicles: black screen with `KeepHeight`. The game builds its render heap with `HeapCreate(parent, 0x19C000)` and the taller frame buffer exhausted it, so the GX FIFO was set at address 0. `codes/GCCE01.static.gct` (`lis r4,0x1b` at `0x80019958`) makes the heap 64 KB bigger.

### Added
- `/codes/<id6>.static.gct`: constant writes applied into the game at load, with or without Cheats (`common/include/StaticGct.h`). A fix that is data needs no code and no title list.

## [6.541] - 2026-12-15

### Fixed
- Loading screen of a Wii U Virtual Console launch starts in the aspect of the game: the autoboot Loading screen waits until the kernel has written the aspect (black for a few seconds before).

## [6.540] - 2026-12-15

### Fixed
- The keep hook (`KeepHeight`) is idempotent for a game that calls `GXAdjustForOverscan` twice on the same mode.

## [6.539] - 2026-12-15

### Fixed
- Loading screen of a 4:3 game on a Virtual Console launch is drawn after the aspect is known (the first attempt, completed by 6.541). The log says whether the loader had asked for the aspect.

## [6.538] - 2026-12-15

### Added
- The family ini of a game, `/teconmoon/<id3>_.ini` (every region), under the ini of the game id: `GKB_`, `GK4_`, `GM8_`, `GHB_` (`KeepHeight`), `GCC_` (`NoOverscanHook`), `GCD_` (`CropRight = 608`), `GXP_` (`Sharp = False`).

## [6.537] - 2026-12-15

### Changed
- The five lists of title ids of the kernel (keep height, overscan hook, runtime fill, right crop, sharp filter) are the keys `KeepHeight`, `NoOverscanHook`, `RuntimeFill`, `CropRight` and `Sharp` of the game ini.

## [6.536] - 2026-12-15

### Changed
- The aspect of the game reaches the kernel as soon as the loader knows the game (`NIN_STATUS_EARLY_WIDE_ON` and `_OFF`), so the Loading screen starts in it.

### Removed
- The Wario World mode copy hook and `KeepHeight` of Crystal Chronicles (a black screen).

## [6.535] - 2026-12-15

### Added
- `KeepHeight = True` in the game ini; `teconmoon/GF7E.ini` (Star Fox Assault) with `ProgressiveScan = False`, which stops the flicker.

### Changed
- The aspect of the game is written right after the config is read.

## [6.534] - 2026-12-14

### Fixed
- Evolution Worlds: the 3D scissor reads the right register, the bar on the right is gone (100% on a console).

## [6.533] - 2026-12-14

### Changed
- The Loading screen and the HOME menu have the aspect of the game (game ini `AspectRatio`).

### Fixed
- The HOME button closes the HOME menu (it read the rumble mask bit as "HOME held").
- Evolution Worlds: the scissor of the 3D is the EFB width too.

### Added
- `GCCE.ini`, `GWWE.ini` and the 16:9 Gecko files of Crystal Chronicles and Wario World.

## [6.532] - 2026-12-14

### Added
- With `XfbScan = True` the kernel logs the first 200 disc reads of the game.

## [6.531] - 2026-12-14

### Fixed
- Evolution Worlds: the 3D viewport fills the EFB width (the 688 wide video mode had moved it left).
- Sphinx: no sharp filter (the picture was dark), the copy takes the 448 lines.
- Star Fox Assault: the camera hook of the 16:9 file is dropped (the camera rotated five times too much).
- HOME menu of a 4:3 game: no stretched picture while it closes.

## [6.530] - 2026-12-14

### Fixed
- HOME menu of a 4:3 game: the aspect of the game comes back after the game draws again.

## [6.528] to [6.529] - 2026-12-13

GamePad rumble in vWii, not possible: the Bluetooth probe finds no device and the plugin route (`wiiu-plugin/ninrumble`) is archived (see Notes). 6.529 moved the plugin signature to `0x130030A0` because 6.528 overwrote `drcAddress` (black screen).

## [6.519] to [6.527] - 2026-12-12

- Sharper picture for every game: the vertical copy filter keeps 62 of 64 parts of the line (6.519), but interlaced modes keep their deflicker filter (6.526).
- Rumble: the player mask of `PADRead` includes the GamePad player (6.523), the rumble of the GamePad player goes to the first other controller (6.518); logs of the motor request and of the paired Bluetooth devices (6.520 to 6.522); `BtProbe` (6.524, 6.525, 6.527).

## [6.518] - 2026-12-12

### Fixed
- Resident Evil Code: Veronica X: the picture reads 608 of its 640 columns (`CropRight`), which hides the light bar.

## [6.517] - 2026-12-07

### Fixed
- HOME menu of Code Veronica and Evolution Worlds (every line shifted): it uses the stride of the cropped picture.

## [6.516] - 2026-12-07

### Fixed
- Sphinx: Manage Memory Card no longer ends on a green screen, it retries (`GamePatch = SphinxCard`).

## [6.515] - 2026-12-07

### Fixed
- Phantasy Star Online I & II: the first start calendar prompt goes on with the game (`GamePatch = PsoCalendar`).

## [6.512] to [6.514] - 2026-12-03 to 2026-12-04

### Fixed
- Baten Kaitos, Baten Kaitos Origins, The Hobbit, Final Fantasy Crystal Chronicles: render height kept, the video output gets the 480 lines (`KeepHeight`).
- Metal Gear Solid: vertical fill of its 448 line tables, with 449 render lines.
- Metroid Prime: no black screen, the 1.00 cheat file is not used on the 1.02 disc (`/codes/<id6>r<revision>.gct`).
- Phantasy Star Online: cache flush after every cheat write (6.512) and of low memory before the main executable (6.514), widescreen file applied without the code handler (6.513).
- Sphinx: its own memory card, so it can create its save.
- Star Fox Assault: 16:9 file without the 60 FPS code that overwrote the code handler (the shaking).
- Evolution Worlds and Code Veronica: the video interface reads 624 columns (first try against their right bar).
- Loading screen and HOME menu 16:9, HOME menu silent (superseded by 6.533).
- Wario World: side bars, with a 688 pixel video width.

### Added
- `teconmoon/GITE.ini` (Geist, 16:9).

## [6.511] - 2026-12-01

### Changed
- Version 6.511 (was 6.510), the code of `6.510-fork.58`.

## Earlier versions

The entries below are the `6.510-fork.N` builds, kept as they were written.

## [6.510-fork.58] - 2026-12-01

### Added
- A HOME menu on a Wii U Virtual Console launch, in the layout of the HOME menu of a Wii: a black bar on top with "HOME Menu" and a Close button, the game dimmed in the middle with two big buttons (Wii U Menu and Reset), and a black bar at the bottom. HOME (GamePad, Wiimote or Classic Controller) used to leave for the Wii U menu at once.
  - Why Nintendont draws its own: the HOME menu of a Wii is not part of the system, it is part of the SDK of each game or channel (the HBM library), which draws it and decides what the buttons do (https://wiibrew.org/wiki/HOME_Menu, https://wii.fandom.com/wiki/HOME_Menu). A GameCube game has none, and the Wii U does not take the HOME button of the GamePad in Wii mode (https://en-americas-support.nintendo.com/app/answers/detail/a_id/1377). So there is no vWii HOME screen to call: the menu is code of Nintendont, with a Wii U Menu button that does what the old HOME did.
  - How it works: a separate blob (`loader/source/ppc/HomeMenu`, loaded at 0x93014000 on a Virtual Console launch only) because the 12 KB of the PADRead hook are full; the hook calls it where HOME was seen, in the context of the game, so the game stops while it is open. LEFT and RIGHT move, A chooses, B or HOME again closes. Reset sends the same status as the reset combo. The B+Z+R+Down combo and the power buttons still leave at once.
  - The lit button has a blue and a white ring inside its edge, over an opaque base repainted each time. The first layout drew the ring outside the button, and a ring was left round every button that had been lit, so after moving the selection all of them looked selected (seen on a console); `scripts/test_home_menu.sh` now draws every run of three selections and compares it with a fresh draw of the last one.
  - Confirmed on a console: HOME opens the menu, the arrows move the ring, A and B work. Audio while the game is stopped is unverified.

### Fixed
- The "Loading" screen of `fork.57` left the console on a black screen on a Wii U Virtual Console launch, with the kernel never started (no session in `ndebug.log`). A probe build that only drew the text into the loader frame buffer with the CPU (no video switch, no animation) hung the same way on the console, so the CPU access to the frame buffer is what breaks the boot. The Loading screen now uses the GPU path of `fork.23`, which ran games on a console: `nin_keep_black` is off on a Virtual Console launch too, and the text is the stock `ShowMessageScreen`, drawn by GX. That build started the game but showed nothing: the log lines `Loader VI step` had `VTR/DCR=000c0005` (0 active lines) all the way, because `GRRLIB_Render` turns the video on with `VIDEO_SetBlack(false)` after its `VIDEO_Flush`, an autoboot renders only once, and nothing flushed the change. `LoadingStart` now flushes and waits two vertical syncs after the message screen. Two more `Loader VI step` lines (4, right after the screen, and 5, right before it goes) show in `ndebug.log` whether the video came on. The screen is confirmed on a console (the log shows `VTR/DCR=1e0c0005` at steps 4 and 5), but it went away early: it now stays until the video mode switch of the launch (`GRRLIB_Exit` no longer wipes it with two black frames while it is on, `LoadingStop` runs right before `SnapVI(3)`), and the dots count up ("Loading" to "Loading...") so it can be told from a frozen screen. The screen now also stays on while the kernel loads the game (about 4 s on the console log): on an autoboot the loader frame buffers sit at 14 MB (`nin_xfb_high`), out of the reach of the game, which the kernel writes from 0x3100 up (the allocator had put them at 0x343xxx, and the loader frame buffer was overwritten); with the Loading screen on, the loader leaves the video alone (no blanking, no `ReconfigVideo`) and the game turns the video on in its own mode. The text is drawn once more with the three dots before GX is shut down (`LoadingHold`). The first build of this showed a green screen for those 4 s instead of the picture: `RAMInit` of the multidol loader clears all of MEM1 right after the jump, and zeroed memory is green on the video interface, so the loader now sets a flag (`0x93003FD8`) and `RAMInit` leaves the frame buffer window alone when it is set (without the flag the clear is the same as before). Confirmed on a console: the picture stays on to the end of the load. It then closed with a short green flash, because the VIInit of the game ran with the video still on. The stub the game enters (`FakeEntryLoad`) now puts the black state of the launcher back in the VI (VTR, VTO, VTE, saved by the loader in its first `Loader VI step` snapshot) when the load is done, the state a launch had before the Loading screen existed; it takes 44 bytes of the low memory (the cheat area is 44 bytes smaller). The Loading screen was drawn at the 640 pixels of the loader mode while the game gets the Nintendont width (688 with Force Widescreen); it is now drawn at that width too (`ReconfigVideo(rmode)` before `LoadingStart`, while the video is still black, so the change of the VI timing is written with the black state and the unblank comes after it). Confirmed on a console: no stripe. The game itself still starts black until its first picture: that is the game booting after the jump, which the Loading screen cannot cover (keeping the screen on longer before the jump only delays the game by the same time). Confirmed on a console (`loader.dol` sha256 `b0bcf6d70a72`): no green screen, no green flash and no noise.

## [6.510-fork.57] - 2026-12-01

### Added
- The "Loading" screen is back on a Wii U Virtual Console launch (autoboot): the word "Loading" with up to five dots that count up every 350 ms, at the bottom right. It shows from the start of the loader until just before the kernel loads the game, then the video goes black again as before. Not yet confirmed on a console.

### Fixed
- The first Loading screens (fork.43 to fork.54) drew with a video retrace callback and never turned the video on: a Virtual Console launch leaves the video black with 0 active lines (SnapVI step 0) and `nin_keep_black` keeps it that way, so nothing could be seen, and on the console the callback was suspected of leaving a black screen with the kernel never started (cause never proven; the draw once version was never tried on a console). The new screen has no callback and no GX: the main thread writes the luma of a few pixels into the loader frame buffer (`GRRLIB_GetFrontXFB`, an uncached address, so no cache flush), moves the dots from the kernel wait loops, turns the video on once and turns it black before the kernel starts to load the game (the game DOL is loaded over the memory of this frame buffer, which would show as noise), so the last stretch (kernel start and game load) stays black as it was.
- Every error path of an autoboot (`ExitToLoader`, `ShowMessageScreenAndExit`, no FAT device, kernel load failure) calls `LoadingStop` first, so the video is black again before anything else draws.

## [6.510-fork.56] - 2026-11-30

### Fixed
- Beyond Good & Evil (USA) fills the whole 16:9 screen: the game draws its picture inside the 4:3 frame with about 58 black lines at the top and at the bottom (XFB scan of the console). The GX copy now takes 396 lines from line 44 (more than the picture, console tests showed that 360, 375 and 390 lines still stretched too much and cut the image, the last one the tails of p and q in the subtitles) with a copy scale of 211 (256 times 396 over 480), so the hardware stretches the picture to the 480 lines. The game always counts the Wii U Widescreen option as on (its ini had `AspectRatio = 2`, which centered a 4:3 picture with bars on the sides). Three places are patched, only if every word matches; log: `Patch:[BGE 16:9 copy] 3 place(s) changed`.

## [6.510-fork.55] - 2026-11-30

### Fixed
- The "Loading" screen is removed (`Loading.c` and `Loading.h` deleted): on the console it gave a black screen on a WUP autoboot of RE4 and the kernel never started (ndebug.log untouched).
- Resident Evil 4 shows its menu text and starts the game again, and fills the full height. The EFB height of the video mode (table +6) stays the 448 lines the game asks for: forcing it to 480 hid the Start, Load and
  Options text and gave a black screen when Start was pressed (confirmed on a console by turning only that word off). The GX copy now takes 350 lines from line 50 (the game leaves 55 dark lines on each side of the
  448 line EFB) with a copy scale of 187, so the hardware stretches them to the 480 line XFB. Eight places are patched; log: `Patch:[RE4 640x480 mode] 8 place(s) changed`.

## [6.510-fork.54] - 2026-11-29

### Fixed
- Resident Evil 4 hung when Start was pressed on the title screen (fork.51 to fork.53). The second frame buffer sits width*height*2 bytes after the first, with the 688 wide table, so two buffers took 0x142800 bytes and
  ended at 0x80562800, 0xA800 past the memory region of the game. The frame buffers now start at 0x80410000 (the GX FIFO is 0x60000 bytes) and end at 0x80552800. Not yet confirmed on a console.

## [6.510-fork.53] - 2026-11-29

### Added
- Resident Evil 4 fills the full height. The game draws its picture 16:9 inside the 4:3 frame, with 1/8 of the height black at the top and at the bottom. Three more words of the game code are patched
  (10 places in all): the GX copy from the EFB to the XFB takes 375 lines from line 52 and its copy scale is fixed to 200, so the hardware stretches them to exactly the 480 lines (the first try took 360 from line 60 and cut a little of the picture).
  Log: `Patch:[RE4 640x480 mode] 10 place(s) changed`. Not yet confirmed on a console. Go back to `fork.51` if the picture is cut or wrong.

## [6.510-fork.51] - 2026-11-29

Latest. Same game patches as `fork.50`; the width is confirmed on a console, the height is not done yet.

### Added
- Resident Evil 4 gets a whole 640 by 480 video mode and a video width of 688 (as Super Mario Sunshine). Seven words of the game code are patched: the mode function takes 640 and 480 whatever the callers pass,
  the frame buffer region of its fixed memory map moves to `0x80420000` and the GX FIFO shrinks to `0x70000`, so two 480 line buffers fit (the `fork.47` hang was the buffers overrunning the old map).
  Log: `Patch:[RE4 640x480 mode] 7 place(s) changed`. The picture now fills the full width (confirmed on a console).

### Known
- The black bars above and below are drawn by the game inside its own frame buffer (XFB scan of `fork.50`: 59 black lines at the top and 59 at the bottom of 480, 12.3 percent of the height as with 55 of 448 in `fork.43`).
  The video mode and the memory map cannot remove them.

## [6.510-fork.43] - 2026-11-28

Latest. Same `loader.dol` as `fork.41` (sha256 `a8021d8f...`).

### Fixed
- Resident Evil 4 hangs with the vertical fill (`fork.40` and `fork.42`). The console log of `fork.42` (width option 0, so the width was untouched) shows the table that the fill changed:
  `VI table 0x0020716C before: fb=512 efb=448 xfb=448 yorig=16 h=448`, then `filled vertically to 480 lines`, then the log ends after `Jumping to 0x80003100`. The game keeps its frame buffers
  sized for 448 lines, so 480 lines overruns them. The fill is removed for good for this game: `fork.43` has the sideways stretch only (the Wii U Widescreen option counts as on) and
  the "-" button no longer swaps A, B, X and Y. The bars above and below stay: removing them needs the game's own frame buffer size or its GX copy scale, not the table.

## [6.510-fork.42] - 2026-11-28

Latest. Same `loader.dol` as `fork.40` (sha256 `ba431fe2...`), not yet confirmed on a console.

### Fixed
- The vertical fill for Resident Evil 4 is back (removed in `fork.41`). The crash that led to its removal was most likely the 288 byte test `boot.dol` of the green band diagnostics, still on the SD
  card: the `ndebug.log` was older than `fork.40`, so `fork.40` had never run. Resident Evil 4 is stretched sideways and its letterbox tables are filled to 480 lines, with no setting.
  If it hangs, `fork.41` (sideways stretch only) is the build to go back to.

## [6.510-fork.41] - 2026-11-28

Latest (loader.dol sha256 `a8021d8f...`). Not yet confirmed on a console.

### Fixed
- `fork.40` crashed on a Wii U (the log could not be read, the cause is not confirmed). The vertical fill of letterboxed video tables for Resident Evil 4 is removed again, the most likely
  cause (video mode table changes already hung this game in `fork.20`). Resident Evil 4 keeps the sideways stretch (the Wii U Widescreen option counts as on), so it fills the width of a 16:9
  screen but the bars above and below stay until the game's own log (`VI mode` lines) shows where they come from. The "-" button no longer swaps A, B, X and Y (also in `fork.40`).
  If `fork.41` still crashes, the next suspects are the Select swap removal in `kernel/BT.c` and the Wii U Widescreen flag for `G4B*`.

## [6.510-fork.40] - 2026-11-28

Latest (loader.dol sha256 `ba431fe2...`).

### Changed
- Resident Evil 4 (game ID `G4B*`, any region) now fills the whole 16:9 screen with no setting. Its video width cannot change (the game hangs, see `fork.22`), so the kernel
  treats the Wii U Widescreen option as on for this game (the Wii U stretches the 4:3 picture sideways, no 4:3 write to the DMCU) and the vertical fill of letterboxed video
  mode tables runs for it without Force Widescreen. Check `scripts/test_video_fill.sh`. Not yet confirmed on a console.
- The "-" button no longer swaps the A, B, X and Y buttons: the Wii U GamePad "-" and the Select button of Bluetooth pads do nothing now. The Wiimote "-" still toggles rumble and
  the Nunchuk C button still swaps (not asked to change).

## [6.510-fork.39] - 2026-11-28

Latest, built from `main`: the loader of `fork.32` (`loader.dol` sha256 `c10de00b...`). It runs games on the console like `fork.23` and has no fix for the green band before a Virtual Console game,
which is not made by this loader (see Documentation below and the README). The experiment pre-releases `fork.24` to `fork.37` stay as pre-releases, none of them is a fix.

### Documentation
- The green band before a Virtual Console game (upstream issue 1301) is not made by this loader or kernel: it still shows with a 288 byte `boot.dol` that only loops forever. See the README. `fork.24` to `fork.37`
  were experiments, none removes it, and `main` carries the `fork.32` loader. The Latest stays `fork.23`.

## [6.510-fork.33] - 2026-11-28

Withdrawn. The diagnostic build froze the console: the kernel reads the VI registers at `0x0D002000` from the ARM and that access hangs, so the first sample never ran.
The sampler is reverted, `main` is back to the fork.32 loader.dol. Lesson: the VI state has to be read by the PPC loader (as SnapVI does), not by the kernel.

## [6.510-fork.32] - 2026-11-28

Pre-release (Latest is fork.23): an experiment, pass or fail on the green band. fork.31 (no audio init) did not remove it and is reverted.
A Virtual Console (autoboot) launch no longer runs `GX_Init` and the GPU setup in `GRRLIB_Init`, and `GRRLIB_Exit` no longer draws black frames.
Not yet confirmed on a console.

## [6.510-fork.31] - 2026-11-27

Pre-release (Latest is fork.23): an experiment, pass or fail on the green band; loader.dol sha256 `323433aa...`).

### Changed
- The fork.30 log settled two things: `HW_PPCSPEED` is written with the value it already has (`PPCSPEED: now=0000a9e0 wanted=0000a9e0`), so that hypothesis is dead, and the glitch
  does not move with a pause after the first kernel signal, so it comes from before it. `WiiDRC_Init` (libwiidrc) only reads memory of IOS and the VI registers never changed, which leaves what only
  Nintendont does early on a Virtual Console launch. A Virtual Console (autoboot) launch no longer calls `AUDIO_Init`, `DSP_Init`, `AUDIO_StopDMA` and `AUDIO_RegisterDMACallback` in the loader (`NIN_VC_NO_AUDIO_INIT`):
  the kernel emulates the audio for the game, and the audio clock change may make a TV on HDMI resync. The fork.30 pause and the `HW_PPCSPEED` skip are removed (the log line stays).
  `scripts/test_xfb_size.sh` checks it. If the band is gone the audio init was the cause; if the game has no sound, this change is the first suspect. Not a confirmed fix.

## [6.510-fork.30] - 2026-11-27

Pre-release (Latest is fork.23): an experiment that answers three questions with one console test (loader.dol sha256 `f7a5d185...`). It contains fork.29 (no `HW_PPCSPEED` write on a Virtual Console launch).

### Changed
- A Virtual Console launch now waits 8 seconds in the loader right after the kernel tells it that it is ready (`NIN_BISECT_PAUSE`), and the kernel logs `Kernel ready, telling the loader`.
  Compare a video of the launch with the old one (green band 27 seconds after the launch screen): the band gone means `HW_PPCSPEED` was the cause; the band at the same time means it comes from the
  kernel or from before the ready signal; the band 8 seconds later means it comes from the loader after that point. The pause is temporary and goes away with the fix.
  `scripts/test_xfb_size.sh` checks it. Not a fix.

## [6.510-fork.29] - 2026-11-27

Pre-release (Latest is fork.23): an experiment, with a measurement that settles it; loader.dol sha256 `635331af...`).

### Fixed
- Green band before a game (upstream issue 1301). The fork.28 log shows the VI black from the launcher to the jump (`Loader VI step 3` VTR 000c) and the band still there, so the loader
  VI registers are not the cause: this removes the unblank theory. The remaining step of the boot that the Wii U can see is the kernel start: after it tells the loader it is ready, waits two seconds and logs
  `Kernel Start`, the kernel writes hardware registers, among them `HW_PPCSPEED` (the PPC clock bit, set or cleared by the region of the game). On a Wii U Virtual Console launch that write is now skipped, and the kernel
  logs `PPCSPEED: now=... wanted=... skipped on Wii VC`: if now and wanted are equal the write changed nothing and this hypothesis is dead; if they differ and the band is gone, it is confirmed.
  `scripts/test_xfb_size.sh` checks it. Not yet confirmed on a console.

## [6.510-fork.28] - 2026-11-27

Pre-release (Latest is fork.23): the first change aimed at the VI registers that the fork.27 log measured; loader.dol sha256 `e1859ebc...`).

### Fixed
- Green band before a game (upstream issue 1301), now from data. The fork.27 log of a Virtual Console launch (`Loader VI step 0..3`) shows the launcher leaving the VI black (VTR 000c, 0 active lines), the loader
  keeping the same timing through `GRRLIB_Init` and the menu setup (steps 1 and 2), and the VI at 480 active lines (VTR 1e0c) by step 3. The only code that unblanks the VI there is the first `GRRLIB_Render`, which on an
  autoboot launch happens in `GRRLIB_Exit` at the end of the loader, about 15 seconds before the first screen of the game, where the video of the user places the glitch. An autoboot launch now keeps the VI black
  until the game starts (`nin_keep_black`). fork.23 also switched the VI off before the jump, so the game turned it on again: that switch is removed, because it is a candidate for the short vertical glitch
  the user saw with fork.26 and fork.27. The VI registers are still logged (step 3 should now show VTR 000c). `scripts/test_xfb_size.sh` checks both. Not yet confirmed on a console.

## [6.510-fork.27] - 2026-11-27

Pre-release, an experiment and a measurement (Latest is fork.23; loader.dol sha256 `5d2022f9...`).

### Changed
- Green band before a game (upstream issue 1301), the next step after six refuted guesses. The user reports that Wii games that are not Nintendont do not have it, so the loader
  changes something that they do not, and a second glitch, short and vertical, was seen. A video of a Virtual Console launch places the first one in the loader, before the kernel logs.
  An autoboot (Virtual Console) launch draws nothing, so it no longer calls `ReconfigVideo(rmode)` in the menu video setup: that call changes the VI width (640 to 688 with a saved Video Width
  of 88), a candidate for the vertical stripe. The loader also copies the VI registers (VTR, DCR, HTR0, HTR1, VTO, VTE, TFBL, HSR, PICCONF) at four steps (start of main, after `Initialise`,
  after the menu video setup, before the launch mode switch) and the kernel logs them as `Loader VI step N: ...`, so the next step can see which call changes the VI timing. Check
  `scripts/test_xfb_size.sh`. Not yet confirmed on a console.

## [6.510-fork.26] - 2026-11-27

Pre-release, a diagnostic build with no change of behavior (Latest is fork.23; loader.dol sha256 `eaa114bd...`).

### Changed
- Every line of `ndebug.log` now starts with the Starlet timer in seconds (`[12.345] Kernel Start`). The green band before a game (upstream issue 1301) survived six
  attempts that guessed its cause. A console video of the user shows a Wii U Virtual Console launch: about 14 s of black, the glitch for 1.3 s, about 15 s of black, then the
  first screen of the game. The timestamps let the log be matched with that timeline and show which step of the kernel start, the device init or the game load falls on the glitch.

## [6.510-fork.25] - 2026-11-27

Pre-release until a console run confirms it (Latest is fork.23; loader.dol sha256 `6e13ea23...`).

### Fixed
- The green band and noise before a game, fifth attempt, with the cause finally placed in time. The fork.24 run hung the loader after `Kernel Start`, and the user saw the glitch
  BEFORE that hang, so it happens in the loader while it waits for the kernel (`DVDStartCache`, about a second), not in the game init. `GRRLIB_Exit` freed the two frame
  buffers while the VI kept scanning them, and the next allocations reused that memory: zeros (green in YUV), then data (noise). fork.19, fork.21 and fork.23 acted too early or too
  late for that. `GRRLIB_Exit` no longer frees the frame buffers (marker `NIN_KEEP_XFB`); they stay black until the game starts. The fork.24 black buffer is removed.
  `scripts/test_xfb_size.sh` checks it. Not yet confirmed on a console.

## [6.510-fork.24] - 2026-11-27

SUPERSEDED, do not use: the loader hangs before the game starts (kernel log ends at `Kernel Start`, no `DIP:Apploader`; the new code called `VIDEO_WaitVSync` after `__lwp_thread_closeall`, so the thread never wakes). Rolled back to fork.23; fixed in fork.25.

Latest (loader.dol sha256 `2af2d1d6...`). Includes the Resident Evil 4 fix of fork.22.

### Fixed
- The green flash before a game, fourth attempt, now from a console video of fork.23 (the flash was still there). The video shows a green band about 7% of the
  screen high at the bottom, for about 1.3 seconds: first solid green (zeroed memory), then colored noise (the game writing). Switching the VI off was not
  enough: the game turns the VI on in its own init while TFBL and BFBL still point at the frame buffer of the loader, which lives in the loader heap
  (`fb=c0343860` in the fork.23 log), the same memory the game loads its code and data into. The loader now parks the VI on a black buffer carved from the top of
  MEM1 (`SYS_SetArena1Hi`), outside the loader heap and away from the game code. `scripts/test_xfb_size.sh` checks it. Not yet confirmed on a console.

## [6.510-fork.23] - 2026-11-27

Latest (loader.dol sha256 `44c9694c...`). Includes the Resident Evil 4 fix of fork.22.

### Fixed
- Third attempt at the green block before a game (upstream issue 1301; fork.19 and fork.21 did not remove it). The user test shows black, a green
  block about a tenth of the screen high and nearly as wide as the screen, black, then the game. The loader now switches the VI off (clears the enable bit of
  DCR) right before it jumps to the game, the power-on state of a GameCube, instead of relying on the black mode of libogc, which still scans the frame buffer
  on a Wii U. One line of the kernel log, `Loader VI at launch: marker=... fb=... TFBL=... BFBL=... DCR before=... after=...`, records the video state the loader
  left, so the next step does not have to guess where the frame buffer lives. Check `scripts/test_xfb_size.sh`. Not yet confirmed on a console.

## [6.510-fork.22] - 2026-11-27

Latest (loader.dol sha256 `e8c30e80...`). The green flash before a game is still open (fork.21 did not remove it).

### Fixed
- Resident Evil 4 hung right after `Jumping to 0x80003100` on fork.20 and fork.21 as well (the fork.20 vertical fill was not the cause). The
  console log shows `video width option 88` and `VIConfigure hook ... width 688` applied to its tables: upstream issues 589 and 1176 say the game
  hangs at start with any Video Width other than Auto or 640. The video width (menu, game ini, Force Widescreen fill) is now ignored for the
  game ID `G4B*`, so the game keeps its own 640 pixel tables. Host test `scripts/test_video_fill.sh`. Not yet confirmed on a console.

## [6.510-fork.21] - 2026-11-27

Latest. Includes the fork.20 fix (Resident Evil 4) (loader.dol sha256 `d2dc4bb0...`).

### Fixed
- The green block that flashed between two black screens after choosing a game (upstream issue 1301; fork.19 did not remove it,
  a console test showed black, a green block about a tenth of the screen high, black, then the game). After the video mode switch the loader
  turned the video back on for a few frames before the game took over. It now stays black from the mode switch until the game starts.
  The game sets its own video mode, so the loader picture is not needed. Check `scripts/test_xfb_size.sh`. Not yet confirmed on a console.

## [6.510-fork.20] - 2026-11-27

Fixes Resident Evil 4 hanging at start. Not yet confirmed on a console.

### Fixed
- Resident Evil 4 (USA) hung right after `Jumping to 0x80003100`. Its console log was the first one ever to show
  `Patch:VI table ... filled vertically to 480 lines`: the vertical fill of letterboxed static tables, which
  fork.9 made run without Force Widescreen, had never run on a console (Sunshine and Tales of Symphonia do not
  use it). It changes the xfb height of the table to 480 while the game still draws 448 lines, and the game
  may size its own frame buffers for 448. The fill only runs again with Force Widescreen on, as in fork.2.

## [6.510-fork.19] - 2026-11-27

Fixes the loader frame buffer size for tall video modes (loader.dol sha256 `42d31340...`). It did not remove the green block, see fork.21.

### Fixed
- Green stripe at the bottom of the screen right before a game starts (upstream issue 1301, seen on a PAL Wii U with
  GameCube VC injections). The loader frame buffers were allocated and cleared for the menu video mode only. When the
  game mode is taller (for example the menu runs 480 lines with PAL60 and the game starts in PAL50, 528 lines), the VI
  scans the extra lines past the cleared area, and zeroed YUV memory is green. The two frame buffers are now sized and
  cleared for the tallest mode (574 lines), and the buffer shown during the mode switch is cleared in full. Check
  `scripts/test_xfb_size.sh`. Not yet confirmed on a console.

## [6.510-fork.18] - 2026-11-27

Latest. Confirmed on a Wii U by the owner on this build: Super Mario Sunshine and Tales of Symphonia fill the whole
screen, and Sunshine shows the 4:3 picture with Wii U Widescreen off (`AspectRatio = 2`). It holds everything from
fork.16 and fork.17 except the 540 pixel window. Not tried on a console: games other than these two.

### Fixed
- Removed the 540 pixel "4:3 window" of fork.16 and fork.17. On a Wii U it left a green screen (the console log of
  the run ends right after `Patch:[VIConfigure hook] ... width 540 origin 90` and `Jumping to 0x8000522C`): the VI
  can only scale a picture up, and the game picture is 640 pixels wide, so a 540 pixel picture is not valid. The
  4:3 window comes from the Wii U Widescreen option turned off (game ini `AspectRatio = 2`): the Wii U then
  centers the 4:3 picture with bars on the sides, and the Sunshine 480 line patch still fills it vertically.
  Without Force Widescreen and without a chosen Video Width the game keeps its own table again. Host test
  `scripts/test_video_fill.sh`. Confirmed: 4:3 picture on a Wii U with `AspectRatio = 2`.
- The 4:3 window test still showed the picture over the whole screen on fork.16. The log of that run showed
  `video width option 88` and the `nincfg.bin` on the card holds `VideoScale = 88` (the Video Width of the menu, 688)
  while the game `.ini` has no `VideoScale`, and a chosen
  width always wins, so the 540 pixel window never applied. A game `.ini` only replaces the keys it has, and
  `VideoScale` could not say "Auto". Now `VideoScale = 0` (or `Auto`) in the game `.ini` undoes the menu width for
  that start, so Force Widescreen fills the screen (688) and the game keeps its own 640 pixel table. Host test
  `scripts/test_gamesettings.sh`.

## [6.510-fork.15] - 2026-11-27

Confirmed on a Wii U by the owner: Tales of Symphonia fills the whole screen. The log of the run: one
`GXAdjustForOverscan` candidate (`0x00113828`), `ver is 0 now`, and the game mode went from `efb=448 xfb=448
yorig=16 h=448` to `efb=480 xfb=480 yorig=0 w=688 h=480` (`VTR` 480 lines). This release is the Latest. It also holds
everything from fork.9 to fork.14 (the entries below): the Sunshine 480 line patch without Force Widescreen (the 4:3
window, not tried on a console), the real video mode log, and the static letterbox table rule. Not tried on a
console: Sunshine on this build, Sunshine without Force Widescreen, and other games.

### Added
- `GXAdjustForOverscan` fix for games that build a 448 line letterbox mode from a 480 line one. The mode of
  Tales of Symphonia in the console log (`efb=448 xfb=448 yorig=16 h=448` out of 480 line tables, no 448 anywhere
  in the game) is what the SDK function `GXAdjustForOverscan(rmin, rmout, hor, ver)` gives with `ver = 16`. The
  kernel finds that function by its shape (`NinFindOverscanFuncs`, `common/include/AdjustOverscan.h`, host test
  `scripts/test_adjust_overscan.sh`) and a hook (`kernel/asm/VIAdjustHook.S`) sets `ver` to 0, so the mode keeps 480
  lines and everything built from it stays consistent. Log lines `Patch:[GXAdjustForOverscan]`, with the near
  misses listed when there is no single match. Applies to every game, with or without Force Widescreen.
  Experimental, not tried on a console; if the game draws at a fixed 448 lines the bottom may stay black.

### Added
- The mode reference search also looks for accesses through the small data register r13 (`ModeRef13:` lines):
  it finds the value of r13 where the game sets it (`lis r13` plus `addi` or `ori`) and lists the instructions
  that use r13 with an offset inside the video mode. The first search of Tales of Symphonia
  (6.510-fork.13) found 0 references through `lis`, which points to a global reached as `offset(r13)`.

### Added
- With XFB Scan on, when the kernel sees a new 640 pixel video mode, it searches the game code for the
  instructions that reach that mode (`lis rD,hi(mode)` followed by a load, store or add with that base register
  and an offset inside the mode) and logs them (`ModeRef:` lines), to find the code that fills a mode. The
  Tales of Symphonia log (6.510-fork.12) had no 640 by 448 word and no 448 stored by `sth`, so its 448 line
  mode at `0x802CAC8C` is computed.

### Added
- With XFB Scan on, the kernel also lists every word that is `fbWidth 640, efbHeight 448` with the words around
  it (`Tmpl448:` lines), to see the real fields of a 448 line mode table whatever they are. The `Mode448:` list of
  Tales of Symphonia (6.510-fork.11) was empty and its mode at `0x2CAC8C` lies inside the data that the game
  file fills, so it is a static table that the `NinPatchLetterboxTables` shape missed.

### Added
- With XFB Scan on, the kernel also lists the 448s that are stored into the efbHeight, xfbHeight or viHeight
  field of a video mode (`Mode448:` lines: `li rD,448` followed by `sth rD,6|8|0x10(rX)` within 8 words), to find
  the code that builds a run time mode. The console log of Tales of Symphonia (6.510-fork.10) showed its 448
  line mode in memory the file does not fill (built at run time), a game drawn at 640x448 everywhere, and two
  XFB buffers exactly 448 lines apart, so the height has to be changed where the mode is built.

### Added
- 448 line letterbox video tables that the table scanner does not recognize are found by the shape of their
  fields (`NinPatchLetterboxTables`, `common/include/LetterboxTables.h`, `scripts/test_letterbox_tables.sh`) and
  changed to 480 lines, for any game, with or without Force Widescreen (log line `Patch:[448 line tables]`). The
  console log of Tales of Symphonia showed such a table: `efb=448 xfb=448 yorig=16 h=448` at `0x802CAC8C`, next
  to four standard 480 line tables that were already handled. efbHeight stays 448, so the game scales its EFB
  copy by xfbHeight / efbHeight. Experimental, not tried on a console.

### Status (2026-11-26)
- Latest is `v6.510-fork.8`. fork.9 to fork.13 are pre-releases (diagnostics, the Sunshine 4:3 window path and the
  static letterbox table rule). The 4:3 window (Force Widescreen off) is not tried on a console. Tales of Symphonia
  is a follow-up with a stopping rule: if the `ModeRef` log does not show the code that builds its 448 line mode,
  it stays documented and does not block the Sunshine work.
- Source consulted: the [Dolphin wiki page of Super Mario Sunshine](https://wiki.dolphin-emu.org/index.php?title=Super_Mario_Sunshine)
  (section 2.8) gives the 16:9 Gecko codes, which only change aspect constants and HUD positions. It says nothing
  about the video mode, which is why the cause of the bars was found with the console logs, not from the wiki.
- Confirmed on a console by the owner with `v6.510-fork.8`: Super Mario Sunshine fills 100% of the screen.
- Process rule since fork.3 and fork.4 crashed a Wii U: a build that touches the PPC hook or the video registers is
  a pre-release until a console run confirms it, then it becomes Latest. fork.3 and fork.4 are pre-releases now.
- Not generalized yet: Tales of Symphonia still has thin horizontal bars. The real video mode of any game can be
  logged with XFB Scan (`VI mode:` lines, `v6.510-fork.9` pre-release).

### Added
- With XFB Scan on, the VIConfigure hook also leaves the video mode pointer of the game in shared memory and the
  kernel logs the real mode (`VI mode: ... efb= xfb= xorig= yorig= w= h=`), which shows modes built at run time
  in any game. The hook is installed when XFB Scan is on even if no width is wanted.

### Changed
- The vertical fill of letterboxed static tables (448 lines from line 16 to 480 from line 0) no longer needs
  Force Widescreen; it follows the rule for Sunshine (a full height picture in both modes).

### Changed
- The Super Mario Sunshine 448 to 480 line patch no longer needs Force Widescreen. Without Force Widescreen the
  game now also fills the 480 lines (no bars above and below) and keeps its own 4:3 window width, so only
  bars at the sides remain; with Force Widescreen on the width fills 688 pixels as before.

### Added
- A hook at the start of the game's `VIConfigure` (`kernel/asm/VIWidthHook.S`, applied in `kernel/Patch.c`; log
  line `Patch:[VIConfigure width hook]`) sets the picture width and origin of a video mode the game builds at
  run time, with the same rule as the static tables (the Video Width in use: the one chosen, or 688 with Force
  Widescreen on, and the Video Offset). Found by the console log of fork.7: Super Mario Sunshine output width
  came out near 658 pixels (`HSR=0x10f9`), not the 688 the tables set, so thin side bars stayed. Only the video
  output reads those two fields. Experimental, not tried on a console.

### Added
- Super Mario Sunshine, Force Widescreen on: the 448 line video mode is changed to 480 lines (`NinPatch448Lines` in
  `common/include/Sunshine480.h`, applied in `kernel/Patch.c`; log line `Patch:[Sunshine 480 lines] N site(s)`).
  It changes the 448 in the game's width/height getter functions and in its NTSC height branches, found by their
  exact instruction shape from the `Scan448:` log of the console (17 uses of 448 in the game, 7 match). The other
  uses are not touched. `scripts/test_sunshine_480.sh` tests the matcher with words from that log. Experimental:
  not tried on a console, and the game's own viewport may still draw 448 lines.

### Found
- First console log of XFB Scan (6.510-fork.5, Super Mario Sunshine): the video registers and the XFB read are
  right, and the game runs a **448 line** video mode (`VTR` active lines `0x1C0`; the XFB has 448 valid lines
  and 32 empty ones, `bottom=32`). Its static tables are all 480 lines, so the mode is built at run time. The
  bars are the 32 missing lines of the 480 line signal; the video interface cannot scale vertically, so the
  fix has to make the game draw and copy 480 lines.

### Added
- With XFB Scan on, the kernel lists where a game loads the number 448 (`Scan448:` lines in `ndebug.log`),
  to find where Super Mario Sunshine builds its 448 line mode. Diagnostic only.

### Added
- `NinPlanStretch` (`common/include/StretchPlan.h`) with `scripts/test_stretch_plan.sh`: from the bars found, it
  plans what to show and where. Force Widescreen on cuts every bar and fills the screen (688 px, origin 16);
  off keeps a 4:3 window (bars above and below cut, side bars kept, 640 px at origin 40). Dark scenes and
  bars that leave less than half of the picture are not trusted. It is not connected to the console yet.

### Status of the stretch (what exists and what does not)
- Exists: the bar detector, the XFB Scan log (6.510-fork.5, not tried on a console yet), the width rule for
  Force Widescreen (688 px) and the letterbox table rule (448 to 480 lines), and the stretch plan above (host
  tests only).
- Does not exist: the stretch itself. Nothing crops or scales the picture of a game yet, so the black bars of
  Super Mario Sunshine are still there. Phase 2 (side bars, through the video interface) and phase 3 (top and
  bottom bars, through the EFB copy) need the XFB Scan log from a console first.
- The video register layout used by XFB Scan matches libogc `video.c`: base `0xCC002000`, top field base in
  registers 14 and 15 (bytes `0x1C` and `0x1E`), bit 28 set means the address is stored shifted right by 5,
  `PICCONF` at `0x48` and `HSR` at `0x4A`.

## [6.510-fork.5] - 2026-11-26

### Fixed
- XFB Scan crashed the Wii U to a black screen (6.510-fork.3 and 6.510-fork.4): the kernel (ARM) read the video
  registers at an assumed address `0x0d002000`, which is not valid for it. The PPC hook of the game
  (`PADReadGC.c`) now reads the video registers, where `0xCC002000` is real, and leaves the XFB address and the
  raw registers at `0x13003F00`. The kernel reads the XFB from main memory, which is safe, measures the bars and
  writes the log line. The detector (`NinScanBars`) no longer needs work buffers: it scans from the edges
  inwards and stops at the first row or column that is not black. The first attempt to measure inside the hook
  did not fit: that hook has only 12 KB.

## [6.510-fork.4] - 2026-11-26

### Added
- `XfbScan = True` (or `False`) in a game's `/teconmoon/<id4>.ini` switches the experimental XFB Scan on or
  off for that game. A game started from a WUP ignores the settings menu, so this is the only way to use the
  scan there. `scripts/test_gamesettings.sh` covers the parser.

## [6.510-fork.3] - 2026-11-26

### Added
- Automatic black bar detection, phase 1 of 3. A new setting, **XFB Scan (exp.)** (right column of the settings
  menu, off by default), makes the kernel look at the picture the game shows every 2 seconds and write the bars
  it finds to `ndebug.log` (`XFB scan: xfb=... left=.. right=.. top=.. bottom=..`, with the raw video
  registers). It changes nothing on screen and needs Log on. The detector is `NinScanBars` in
  `common/include/BarScan.h`, covered by `scripts/test_bar_scan.sh`.
- The video registers are read at `0x0d002000`, which is an assumption (the Flipper registers as the Starlet
  sees them). The raw registers are logged so that it can be checked; a line `no usable XFB` means it was wrong.

### Planned (target behavior, from the owner)
- Force Widescreen on in the game's settings: stretch the picture over the whole screen, horizontally and
  vertically, using the detected bars (phases 2 and 3).
- Force Widescreen off: stretch a 4:3 window with no bars above and below, only at the sides.
- Phase 2 crops side bars and scales through the horizontal scaler of the video interface. Phase 3 changes the
  EFB copy for top and bottom bars, because the video interface cannot scale vertically.

## [6.510-fork.2] - 2026-11-26

### Added
- Force Widescreen also fills the height of a letterboxed video mode table: a table whose picture is
  `xfbHeight == viHeight` lines, fewer than 480, starting below line 0 (for example 448 lines from line 16) is
  changed to 480 lines from line 0 (`NinFillVertical` in `common/include/CommonConfig.h`, applied in
  `kernel/Patch.c`, logged as `filled vertically` in `ndebug.log`). The game scales its EFB copy by
  `xfbHeight / efbHeight`, so the picture grows to the full height. Tables that already use 480 lines or more
  are left alone.

### Known limits
- Super Mario Sunshine's static tables already use 480 lines, so this rule changes nothing for them. It helps
  only if the game's table is letterboxed. Bars the game draws inside its own picture are still not removed.
- Not tried on a console when this entry was written.

## [6.510-fork.1] - 2026-11-26

### Added
- Force Widescreen fills the screen. With it on and no Video Width chosen, the game's video mode tables are
  patched to 688 pixels wide, centered, and the loader uses the same width (`NinEffectiveVideoScale` in
  `common/include/CommonConfig.h`). A Video Width set in the menu or in the game's ini always wins; with Force
  Widescreen off the game keeps its own 4:3 window. 688 is the widest width that works on the Wii U: 720 gave a
  black screen on Super Mario Sunshine.
- `scripts/test_video_fill.sh`, a host test of that width rule, and `scripts/build_docker.sh`, which builds
  `loader/loader.dol` with the pinned toolchain (devkitARM r53-1, devkitPPC r35-1, libOGC 1.8.23-1) in Docker.
- The fork changes brought in from the `teconmoon` branch (pull request #1):
  - Per-game settings in `/teconmoon/<id4>.ini` (aspect, Force Widescreen, Force Progressive, Skip IPL,
    Patch PAL50, video mode, deflicker, Video Width, Video Offset).
  - Cheats load for games started from a WUP when `/codes/<game id>.gct` exists.
  - `ndebug.log` lists each video mode table before and after patching.

### Changed
- The default branch is `main` instead of `master`, protected by a pull request that needs one approval.
- PAL discs stay at 50 Hz unless the game's own settings say otherwise.
- The loader keeps the screen black while it switches to the game's video mode.
- README describes the fork and its differences.

### Known limits
- The video hardware has no vertical scaler. Black bars that a game draws inside its own picture, such as the
  ones Super Mario Sunshine shows with a widescreen Gecko code, are not removed by the width change. The
  static video tables of Super Mario Sunshine already fill all 480 lines (`ndebug.log`, `Patch:VI table`).
- Not tried on a console when this entry was written.

[Unreleased]: https://github.com/orenatobr/Nintendont/compare/v6.510-fork.5...HEAD
[6.510-fork.5]: https://github.com/orenatobr/Nintendont/compare/v6.510-fork.4...v6.510-fork.5
[6.510-fork.4]: https://github.com/orenatobr/Nintendont/compare/v6.510-fork.3...v6.510-fork.4
[6.510-fork.3]: https://github.com/orenatobr/Nintendont/compare/v6.510-fork.2...v6.510-fork.3
[6.510-fork.2]: https://github.com/orenatobr/Nintendont/compare/v6.510-fork.1...v6.510-fork.2
[6.510-fork.1]: https://github.com/orenatobr/Nintendont/releases/tag/v6.510-fork.1
