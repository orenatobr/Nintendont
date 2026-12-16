# Changelog

All notable changes of this fork are listed here. The fork follows
[FIX94/Nintendont](https://github.com/FIX94/Nintendont) at commit `7a18345`; changes before that are in
[NEWS.md](NEWS.md) and the upstream history. The format follows [Keep a Changelog](https://keepachangelog.com/en/1.1.0/).

## [Unreleased]

### Notes
- GamePad rumble in vWii: not possible with what we have. The plugin route (`wiiu-plugin/ninrumble`) is archived: no Cafe OS code runs while a vWii game runs, and reading IOSU memory to look for the motor path hung the console. Details in `wiiu-plugin/ninrumble/README.md`. The kernel keeps the rumble words for the other controllers.

### Added
- Settings of Resident Evil Code Veronica X (US) for the card, `teconmoon/GCDE.ini`: `ProgressiveScan = True`. Copy it to `/teconmoon/`. Confirmed on a console with 6.529 (Wii U): the alternating lines of the 480i picture are gone and the image is clean. It stays an ini, not a default of the loader, because Force Progressive changes the video mode of every game that uses it. The same setting may help the other regions of the game (not tried).

## [6.551] - 2026-12-16

The strategy of Super Mario Sunshine, for Wario World. Sunshine got its 480 lines by changing the 448 in the game code that builds the mode, so that everything the game derives from it agrees. For Wario World only the runtime hook of VIConfigure was tried (`RuntimeFill`), and that hook changes the mode after the game has built it: the game builds its mode at 0x80042080 (efb, xfb and view height 448 from one `li r5,448`, vertical origin 16 from `li r3,16`) and takes its floats (the viewport and the aspect, read by 11 places of the game) from those fields before VIConfigure runs, so with the hook they stay 448 while the mode says 480, and the game stops after its first frame.

### Added
- `teconmoon/codes/GWWE01.static.gct`: two writes at load, `li r5,480` at 0x800420E0 and `li r3,0` at 0x800420EC. Run on the real mode function in Unicorn: the mode becomes fb 512, efb 480, xfb 480, yorig 0, height 480 (it was 448 and 16). Not run on a console yet. To undo, delete the file from `/codes/`. `scripts/test_static_gct.c` checks the file.

## [6.550] - 2026-12-16

Console run of 6.549 (Wario World, baseline): the game works with the side bars gone and the thin 16 line bars at the top and at the bottom, as before. The only thing between the game and a 480 line frame buffer is the stop after its first frame (`RuntimeFill = True`, `Window` aside, and `Xfb`), whose cause the static analysis could not prove. This version reads it on the console.

### Added
- With the XFB Scan on, the PPC side hook now also leaves, about every 2 seconds, the interrupt cause and mask of the PI, the status and control of the command processor, the interrupt status and token of the pixel engine, the display interrupt 0 and the line count of the VI, and the threads of the game (state, priority, the queue each one waits on, SRR0, LR and four return addresses of its stack). The kernel logs them as `XFB diag:` and `XFB thread` lines. The game reads them in its own context, so the caches agree with the game. A frozen game then shows which thread waits on what, and whether the PE finish or the retrace interrupt is pending, masked or never raised.

## [6.549] - 2026-12-16

### Changed
- `RuntimeFill = Native` (what `Xfb` was; `Xfb` stays as an alias): the fill makes the mode of a game that builds a 448 line letterbox a real 480 line mode (efb 480, xfb 480, yorig 0, viHeight 480; the copy scale is 1.0 and the 449 render lines of the copy scale trick are gone). The hangs of Wario World with `True` and `Xfb` had xfb 480 in common, but the 449 or the 448 render height were different in each; this is the one left (efb 480 with xfb 480), the decisive case that the analysis of the code asked for. The Star Fox Assault fill (`True`) is unchanged. The log says `Game settings: Runtime fill native 480`. Offered as a separate ini of the card (`GWWE.native.ini`) next to the one that works.

## [6.548] - 2026-12-16

Console run of 6.547: Star Fox Assault 100% (`RuntimeFill = True`: the video window of 448 lines of the game, the Wario World kind, is filled to 480; confirmed by the user). Wario World with `RuntimeFill = True` and `VideoScale = 0` opened normally but with the side bars and the thin bars of the 640 wide mode: the log says `game video patches=0` and no `[VIConfigure] applied`, so the fill never ran.

### Fixed
- `RuntimeFill` alone installs the VIConfigure hook. The hook was only searched for when a video width, an offset or a forced mode was set (`videoPatches`), so `RuntimeFill = True` with `VideoScale = 0` (the width of the game) did nothing. Now `RuntimeFill` turns on the VIConfigure patch (not the table patches). It lets the fill of Wario World be tried without the 688 pixel window that gave a black television with the 480 line frame buffer (6.546).

## [6.547] - 2026-12-16

Console run of 6.546 with the XFB Scan on.

### Findings
- Star Fox Assault: `[SFA 448 copy] 3 place(s) changed` and the same bars. The scan shows `VTR/DCR=1c0c0005` (448 active lines of the video window in the 480 line signal) and the picture in the first 448 rows of the frame buffer (black rows only below): the bars are the VI window of the game, the Wario World and Mario Sunshine kind, not rows inside the EFB (the Sphinx kind). The copy patch of 6.545 is removed (`SfaMode.h` and its test): it changes what the game copies, not the window.
- Wario World with `RuntimeFill = Xfb`: the two frame buffers are allocated (`xfb0=80322360 xfb1=80399f80`, 479 lines apart), the game draws (the scan sees the picture of its screen) and the television is black. So it is not a failed allocation and not a hang of the game: the video registers (`VTR/DCR=0f060001`, `HSR=204010bf`, fbWidth 512 stretched to the 688 pixel window) of the 480 line frame buffer give no picture on the Wii U.

### Changed
- `teconmoon/GF7E.ini`: `RuntimeFill = True` (the fill of the VIConfigure hook, as tried for Wario World). To test on a console: if the picture is black, delete the line.

## [6.546] - 2026-12-15

### Added
- With the XFB Scan on, Wario World logs the two frame buffer pointers and the heap it takes them from (`Wario XFB: xfb0=... xfb1=... heap=... alloc=...`, the words -0x7CC8, -0x7CC4, -0x7DF8 and -0x7DF0 of its small data area). The 480 line frame buffer hangs the game (`RuntimeFill = True` and `Xfb`) and the allocation has no NULL check: a pointer of 0 in the run with `RuntimeFill = Xfb`, against two real pointers in the run without it, shows that the allocation failed. It is a diagnostic: nothing else changes.

## [6.545] - 2026-12-15

### Fixed
- Star Fox Assault thin bars (16 rows at the top and at the bottom), the same case as Sphinx and Beyond Good & Evil: the 3D area of the game is 448 lines inside a 480 line EFB (the game mode is 640 by 480 in the state of the ver 0 hook), so the bars are black rows the game draws inside the EFB, not the video mode or the frame buffer size. `common/include/SfaMode.h` (`NinPatchSfaMode`, 3 words checked first) changes the copy from the EFB to the XFB to take the 448 lines from row 16 and the scale to 239 (256 * 449 / 480), so they go out as 479.87 lines of the 480 line XFB. Nothing about the mode object, the viewport or the memory changes. Real code in Unicorn, default ver 0 state: BP 0x49 top 0 to 16, BP 0x4A 640 by 480 to 640 by 448, BP 0x4E 0x100 to 0xEF. The log says `[SFA 448 copy] 3 place(s) changed`. Not seen on a console: the row of the picture inside the EFB (16 to 463) is inferred from what the console showed; if the picture is cut, the top and height words are the ones to change. Host test `scripts/test_sfa_mode.sh`.
- The earlier tries for the same bars were wrong for this game and are gone: `KeepHeight` (the hook ran and changed nothing) and the static gct that set the render size to 480 (it moved the two 16 row bars into one 32 row bar at the bottom).

## [6.544] - 2026-12-15

Console run of 6.543 (Wario World, `RuntimeFill = Window`): the game did not hang. `VI mode: efb=448 xfb=448 yorig=0 h=480` in the interlaced and then in the progressive mode, the game read the disc and left with `Game Exit`. The video window is not what kills it: the cause is in the heights of the render and of the frame buffer (449 and 480).

### Added
- `RuntimeFill = Xfb` (game ini): only the frame buffer height becomes 480; the render height stays 448 (the copy scale then writes 479 lines, one black line at the bottom) and the video window is untouched. It tells whether the odd render height 449 is what Wario World does not take, against the 480 line frame buffer. The log says `Game settings: Runtime fill xfb only`.
- `teconmoon/codes/GF7E01.static.gct` (Star Fox Assault): on a console (6.543) `KeepHeight` was installed (`render height kept`) and changed nothing: the thin bars are the 448 lines the game renders in a 480 line frame, not the mode. The file (15 words, applied at load by the static gct mechanism) sets the render size of the game to 480 at 11 sites, the viewport height float 448.0 to 480.0 and the overscan adjust of 16 lines to 0 at the 3 `GXAdjustForOverscan` sites. Emulation of the boot function: copy 640x480, EFB 480, VI 480 lines, origin 0. Not verified: the other 448.0 constants of the game (HUD, pause, cutscene letterbox), the memory margin, and the viewport transform. About 35% sure it fills the picture cleanly; delete the file to undo. `teconmoon/GF7E.ini` has no `KeepHeight` any more.
- WITHDRAWN after the console run of 6.544: with the file the picture of Star Fox Assault had one 32 line black bar at the bottom (the 3D still renders 448 lines, now at the top of a 480 line window), worse than the two 16 line bars. The file is removed from the repository and the card; the thin bars stay. Wario World with `RuntimeFill = Xfb` (frame buffer 480, render 448) hung like the full fill, so the 480 line frame buffer is what that game does not take; its thin bars stay too.

## [6.543] - 2026-12-15

Console run of 6.542: Final Fantasy Crystal Chronicles has no black screen and no bars (confirmed). Wario World with `ProgressiveScan = True` and `RuntimeFill` still hangs at the progressive scan question, so the hang is not the interlaced mode, not a heap (the whole arena is one 23 MB heap), not the YScale search, not a division, and the emulation of the real boot could not reach the first `VIConfigure` (the OS and DVD layers that Nintendont replaces on a console are not modelled).

### Added
- `RuntimeFill = Window` and `RuntimeFill = Copy` (game ini): the fill of the mode of a game that builds a 448 line letterbox at run time (Wario World) changes only the video window (`viYOrigin` 0, `viHeight` 480) or only the render and frame buffer heights (`efbHeight` 449, `xfbHeight` 480). Two console runs tell which half the game does not take: the one that hangs holds the cause. The log says `Game settings: Runtime fill window only` or `copy only`. `True` is both, as before.
- `teconmoon/GF7E.ini`: `KeepHeight = True` for Star Fox Assault. Emulation of the real code: the video output is 480 lines already, the thin bars come from the 448 line copy, and `KeepHeight` only lowers the render height from 480 to 449 (the frame buffer is 480 lines in both states, so no more memory is needed, unlike Crystal Chronicles). Not run on a console: if the picture is wrong, remove the line.

## [6.542] - 2026-12-15

Debug of the black screen of Final Fantasy Crystal Chronicles with `KeepHeight` (one `VI mode` line in the log, then silence), with a differential emulation of the real game code (state without the hook against the hook state).

### Fixed
- Root cause of the black screen (heap exhaustion, found by emulation, not yet seen on a console): the game builds its render heap with `HeapCreate(parent, 0x19C000)` and takes from it the frame buffer (2 x 640 x xfbHeight), the EFB buffer (2 x 640 x efbHeight) and the 512 KB GX FIFO, in this order, with 16 KB of slack at 448 lines. With the keep hook the frame buffer is 480 lines (+40960 bytes) and the EFB buffer 449 lines (+1280): 25856 bytes over, the FIFO request gets NULL and the GX FIFO is set at address 0, so the first frame never completes. The two refuted hypotheses (double call of the hook, interlaced mode) are in the 6.541 notes.
- A game can now carry a fix that is data: `/codes/<id6>.static.gct` (constant 32 bit and string writes only, see `common/include/StaticGct.h`) is written into the game when it is loaded, for any game, with or without Cheats ticked, and the log says `Static codes of ... written into the game`. No title list and no code per game.
- `teconmoon/codes/GCCE01.static.gct`: `lis r4,0x1b` at `0x80019958` (the heap becomes 0x1AC000 bytes, 64 KB more, which holds the taller frame buffer with 38 KB to spare). `teconmoon/GCCE.ini` turns `KeepHeight` on and the overscan hook skip off. Checked by `scripts/test_static_gct.sh` (the file applies, the room is enough) and by running the real render setup of the game in Unicorn with a capacity model of the heap: GX FIFO base 0x00000000 with the keep hook and the old size, 0x81022500 (valid) with the new size. Wario World (runtime fill) may be the same kind of failure (its XFB allocation has no NULL check) but its heap size is not a constant, so no file for it: not proven. If the game is still black, the log line `Static codes ... 1 word(s)` shows whether the patch was written; remove `KeepHeight` and copy `GCCE.ini` back (a `.bak` stays on the card of the user).

## [6.541] - 2026-12-15

Console run of 6.540 (debug of the report "Killer 7 starts in 16:9 and goes to 4:3 after about two seconds").

### Fixed
- Loading screen of a Wii U Virtual Console launch (the WUP games). The 6.539 change did not reach it: a WUP launches Nintendont as an autoboot (`argsboot`), whose Loading screen was started at the very top of `main`, long before the game was known, and the aspect of the game can only be set after the loader opens the disc and the kernel (the only one that can write the DMCU register) takes `SendEarlyAspect`. The autoboot Loading screen on a Wii U now starts right after `SendEarlyAspect` (`StartAutobootLoading`), so the first picture is already in the aspect of the game. Until then the screen is black (a few seconds), as it was before the Loading screen existed. A console that is not a Wii U keeps the start at the top. `scripts/test_loading_order.sh` checks the order (and was seen to fail when the Loading screen is started before the aspect).
- Not changed: Wario World and Crystal Chronicles keep the thin bars. The 6.540 log of Crystal Chronicles with `KeepHeight` shows one `VI mode` line with `tv=0` (480i, `xfbmode=1`, efb 449, xfb 480) and then silence, and the working games with the same hook (Baten Kaitos, Metroid Prime, Hobbit) all run with `ProgressiveScan = True` (`tv=2`, `xfbmode=0`). Hypothesis, not proven: the filled mode hangs in the interlaced double field mode only. The ini files of the user's card carry the test (`ProgressiveScan = True` with `KeepHeight` for Crystal Chronicles, with `RuntimeFill` for Wario World); the repository ini files are unchanged until a console run says so.

## [6.540] - 2026-12-15

### Fixed
- The keep hook (`KeepHeight = True`) is idempotent. A game that calls `GXAdjustForOverscan` twice on the same mode object (Final Fantasy Crystal Chronicles switches back to its first mode table after the second one) made the SDK function take 2 x 16 of the 449 lines a second time: efbHeight 420 with the frame buffer at 480 lines, a copy scale nobody expects. The hook now starts again from the 480 lines when the mode already has the values it sets (efb 449, xfb 480, origin 0, viHeight 480), so every call gives 449 render lines. A mode the hook did not fill is not touched, so Baten Kaitos, Metroid Prime and The Hobbit (one call) behave as before. Verified by running the assembled hook inside the game's own `GXAdjustForOverscan` in Unicorn (the switch sequence gives efb 420 before and 449 after) and by `scripts/test_overscan_keep.sh`.
- Not proven: that this double call is the cause of the black screen of Crystal Chronicles with `KeepHeight` (the clean run with `NoOverscanHook` shows 16 line bars, which argues against a switch back in that run). To settle it on a console: `KeepHeight = True` and `XfbScan = True` in `GCCE.ini`; the `VI mode:` lines print the efb of each mode the game passes to VIConfigure (`efb=420` means the double call happened; `efb=449` everywhere with a black screen means the cause is elsewhere).

## [6.539] - 2026-12-15

Console run of 6.538: Wario World and Final Fantasy Crystal Chronicles work (Wario with the video width of 688 and no `RuntimeFill`); both keep a thin black bar at the top and at the bottom. Killer 7 (4:3) still started its Loading screen in 16:9 and went to 4:3 about two seconds later.

### Fixed
- Loading screen of a 4:3 game on a Virtual Console launch (the games of the user's WUPs): the game id, and with it the aspect of the game (its ini `AspectRatio`), is only known after the loader has opened the disc, about two seconds after the launch, and the Loading screen was drawn before that, with the aspect of the console. The loader now draws the Loading screen after it has told the kernel the aspect (`SendEarlyAspect`, which also waits 400 ms for a 4:3 game, the time the Wii U takes to change), so the first picture is already in the aspect of the game. During those two seconds the screen is black, as it was for a launch with no Loading screen. The disc and SD paths are unchanged (their game id is known at once).
- The kernel prints in its log, after the config is read, whether the loader had asked for the aspect (`the loader had asked: 4:3`), because the log of the SD card is not up yet in the selection loop where the request arrives (6.536 and 6.538 printed nothing there, so a log could not tell whether the request got through).
- `teconmoon/GWWE.ini` is the state that worked: no `RuntimeFill`, no `VideoScale` line (688 wide video). Both Wario World runs that died on the progressive scan question had the fill of the 448 line mode; the width was innocent. `RuntimeFill` stays a setting; the host test checks that the Wario ini does not set it.

### Not changed, by decision
- The thin bars at the top and at the bottom of Wario World, Final Fantasy Crystal Chronicles and Star Fox Assault are the 16 line letterbox of the 448 line mode the game itself builds. Every way found to remove it rewrites the mode of the game (the fill for Wario World, the keep hook for Crystal Chronicles) and killed the game on a console. They stay.

## [6.538] - 2026-12-15

### Added
- The family ini of a game: `/teconmoon/<id3>_.ini` (the first three letters of the game id and an underscore, for instance `GKB_.ini`) holds what the game needs whatever its region, and the ini of the game id (`GKBE.ini`) goes over it with the settings it mentions (`GameSettingsMerge`). The loader reads both. This gives back the coverage of every region that the old lists of title ids had and 6.537 narrowed to the US ids. New: `GKB_`, `GK4_`, `GM8_`, `GHB_` (`KeepHeight`), `GCC_` (`NoOverscanHook`), `GCD_` (`CropRight = 608`), `GXP_` (`Sharp = False`); the compat keys left the id ini files of the repo (they keep the user preferences). The host test `scripts/test_game_inis.sh` reads the settings as the loader does (id ini over family ini) for the US, PAL and Japanese ids of every game the old lists named, so a family file that loses its key fails.
- Not in this version, by decision: the `RuntimeFill`-only gate for Wario World (analysis `fix.patch`) waits for the console result of the card experiment (width 688 without the fill), which says which of the two kills the game on its progressive scan question.

## [6.537] - 2026-12-15

The user asked for generic solutions: no more game after game reported, no tangle of hard coded titles. The five lists of title ids that the kernel carried are keys of the game ini now.

### Changed
- `KeepHeight = True` (was `NinKeepRenderHeight`: Baten Kaitos, Baten Kaitos Origins, The Hobbit, Metroid Prime), `NoOverscanHook = True` (was `NinSkipOverscanHook`: Crystal Chronicles), `RuntimeFill = True` (was `NinRuntimeFill`: Wario World), `CropRight = 608` (was `NinPanWidth`: Code Veronica X; two bits of the Config word, values 0, 624, 608 or 592) and `Sharp = False` (was `NinSharpAllowed`: Sphinx) are read from `/teconmoon/<id>.ini` and reach the kernel as bits of the Config word (`NIN_CFG_KEEP_HEIGHT`, `NIN_CFG_NO_OVERSCAN_HOOK`, `NIN_CFG_RUNTIME_FILL`, `NIN_CFG_CROP_MASK`; `NIN_CFG_NO_SHARP` was already there). `kernel/Patch.c` no longer knows a title id for any of them. The ini files are in `teconmoon/` (new: `GKBE`, `GK4E`, `GM8E`, `GHBE`; the keys added to `GCDE`, `GCCE`, `GWWE`) and the card needs them. Host test `scripts/test_game_inis.sh` checks that every shipped ini carries the key its game needs.
- Behaviour change: the old lists covered every region of a game (the first three letters of the id); an ini is per region id. The shipped ini files are the US ones (the ones of the user's card); another region needs the same keys in its own `<id>.ini`.
- What is left per game in the kernel are the patches of the executable itself (Evolution Worlds viewport and scissor, the Sphinx copy, the Beyond Good and Evil copy, Resident Evil 4): they are instruction patches found by pattern in one executable and cannot be a setting.

## [6.536] - 2026-12-15

Console run of 6.535 (the user did not test everything): the Loading screen of a 4:3 game still starts in 16:9, Final Fantasy Crystal Chronicles goes black again after the Loading screen, Wario World still dies on the progressive scan question.

### Changed
- The aspect of the game goes to the kernel as soon as the loader knows the game (after the game id is read, before the multi-game and region check), by the status words `NIN_STATUS_EARLY_WIDE_ON` and `_OFF` (0xADEA, 0xBDEA in `common/include/WiiUAspect.h`): the loader reads the ini `AspectRatio` of the game (else the menu option Wii U Widescreen) and the kernel writes the DMCU register at once, in its game selection loop. In 6.535 the kernel only had the config at 0x0DEA, at the end of the loader's preparation, so the Loading screen spent that whole time with the aspect of the console. Generic: no game list. The kernel writes it again from the full config later (the Resident Evil 4 rule).

### Removed
- The Wario World hook that gave VIConfigure a copy of the mode (`VIWidthScratchHook.S`, 6.535): the game still died with the width 688 on the copy, so the cause is the video registers with that width, not a read of the mode by the game. The VI width hook is as in 6.534.
- `KeepHeight = True` from the ini of Crystal Chronicles (the game went black with it: the keep hook of the overscan call is what blacked it in 6.529 too) and from the card ini of Star Fox Assault. The setting stays for games that want it.

## [6.535] - 2026-12-15

Console run of 6.534 (Wii U). Evolution Worlds: 100%. HOME: 100%, but the Loading screen of a 4:3 game came in 16:9 and then went to 4:3. Final Fantasy Crystal Chronicles and Star Fox Assault: a thin black bar at the top and at the bottom (like the Sphinx one). Star Fox Assault: no flicker with `ProgressiveScan = False`. Wario World: dies on the progressive scan question again with the 688 wide video (it works with `VideoScale = 0`, with vertical borders).

### Changed
- The aspect of the game is written as soon as the kernel has the config (right after `ConfigInit`), not at the end of its start, which took about four seconds, so the Loading screen of a 4:3 game spends much less time in 16:9. The value of the console is kept and given back on exit as before.

### Added
- `KeepHeight = True` in the game ini (`NIN_CFG_KEEP_HEIGHT`): the game keeps its render height and the video output gets its 480 lines, the way Baten Kaitos, The Hobbit and Metroid Prime are handled by title (`kernel/asm/VIOverscanKeepHook.S`). It fills the bars of a game that renders 448 lines in a 480 line frame (the render size table of Star Fox Assault holds 448: found in the executable). In `teconmoon/GCCE.ini`; Star Fox Assault has `KeepHeight = True` in the card ini for a test. If a game goes black with it, delete the line.
- `teconmoon/GF7E.ini` (Star Fox Assault): `ProgressiveScan = False`, the flicker was the 480p rewrite on a game whose video code follows the field.

### Fixed
- Wario World with the 688 wide video: VIConfigure gets a copy of the mode of the game with the width and origin (`kernel/asm/VIWidthScratchHook.S`, 64 words, 56 of code), the game's own mode object and its tables keep 640 and 40. The card run with `VideoScale = 0` worked and the one with 688 died on the progressive scan question, which fits a read of the width of the mode by the game itself (Evolution Worlds does that with the same field). The video interface still gets 688; if the game still dies, the cause is the VI register state. Only for the runtime fill title (Wario World); other games unchanged. Verified with the real VIConfigure in an emulator (shadow state 688 and 16, object 640 and 40). Host test `scripts/test_video_scratch.sh`.

## [6.534] - 2026-12-14

Console run of 6.533 (Wii U). Evolution Worlds: the black bar on the right grew to more than half of the screen (`XFB scan ... right=400`). Crystal Chronicles and Wario World work but show vertical black borders (the game window of 640 pixels in the 720 of the video interface: `VideoScale = 0` in their ini). Star Fox Assault still flickers.

### Fixed
- Evolution Worlds: the scissor patch of 6.533 read the unscaled width from `f7`, which is not the frame width there: the call to `GXSetViewportJitter` before the scissor overwrites it (`fmuls f7,f4,f11` at 0x8020BE64, 480 * 0.5 = 240), so the 3D was clipped at 240 columns. It now reads `f2`, the `x1` of the camera rect that the original instruction already used (`fmr f0,f2`, 0xFC001090). Verified with the real callee bodies in the emulator: `f7` = 240 (as the console shows), `f2` = 640, scissor 0 to 640. The viewport patch stays: it is before that call, where `f7` is still the frame width.

## [6.533] - 2026-12-14

Console run of 6.531 and 6.532 (Wii U). Worked: Final Fantasy Crystal Chronicles and Wario World with the ini lines below, and Sphinx without any black bar. Not right: the HOME menu "regressed absurdly" (the game was shown stretched while it closed, and a sound glitch on close), HOME did not close the menu, and the black bar of Evolution Worlds is still there (45 columns of 640 now, see `XFB scan` lines `right=45`).

### Changed
- The Loading screen and the HOME menu have the aspect of the game: 16:9 for a 16:9 game, 4:3 for a 4:3 one (the game ini `AspectRatio`, from the start of the kernel). This replaces the 16:9 screens of 6.5xx and all the aspect switches around the menu (the black frame, the 330 ms waits of 6.531 and 6.530's delayed switch are gone, and so is the sound glitch they caused: the audio of the game was switched on again before the waits).

### Fixed
- The HOME button closes the HOME menu (it did nothing). The menu read "HOME is held" from bit 31 of the PADRead result, which is also the rumble mask of player 1 and has been always set since 6.523 for a GamePad player, so HOME never looked pressed again; it is bit 0 now. The same bug made the wait after closing last up to two seconds. Host test `scripts/test_home_flow.sh` (bit 31 set all the time, HOME held, released, pressed).

- Evolution Worlds: the 45 black columns that remained on the right after 6.531 (`XFB scan ... right=45`). They are the scissor of the 3D (0 to 595 = 640 * 640/688, the same fbWidth / viWidth scale as the viewport): one more instruction of the camera apply function (`fmuls f0,f2,f31` at 0x8018E178 becomes `fmr f0,f7`) puts the right edge of the scissor at the frame width. Emulated: scissor width 0x253 before, 0x280 after. The log has a second line, `Patch:[EW scissor] 1 place(s) changed`.

### Added
- `teconmoon/GCCE.ini` and `teconmoon/GWWE.ini` (Crystal Chronicles, Wario World): `ProgressiveScan = False`, `Sharp = False`, `VideoScale = 0`. Both games ran with these lines on a console (6.531), and not with the defaults. `teconmoon/codes/GCCE01.gct` and `GWWE01.gct` are their 16:9 Gecko files (they were off during that run: the next run has them on).

## [6.532] - 2026-12-14

Diagnostics for the two games with no verified cause, Wario World (dies on the progressive scan question) and Final Fantasy Crystal Chronicles (black screen).

### Added
- With `XfbScan = True` in the game ini the kernel also logs the first 200 disc reads of the game (`DI read N: offset 0x... length 0x... to 0x...`). A log of a game that stops now shows how far it loaded; together with the XFB scan lines (is the picture black, or does it show something) it tells whether the game is stuck loading, drawing or waiting. Nothing changes for a game without `XfbScan`.

## [6.531] - 2026-12-14

Console run of 6.530 (Wii U). HOME: the game was shown stretched to 16:9 in the background and jumped back to 4:3 when the menu closed ("feio demais"); Sphinx: the picture is bright again with `Sharp = False` and the thin bars remain; Evolution Worlds: the bar remains; Wario World: crashes already at the progressive scan question; Final Fantasy Crystal Chronicles: still a black screen. Five offline analyses (the game executables run in a PPC emulator) are behind this version; Wario World and Crystal Chronicles have no verified cause yet.

### Fixed
- Final Fantasy Crystal Chronicles: no `GXAdjustForOverscan` hook for this game, so it keeps the 448 line mode its own call builds (`ver` 16, the mode of the builds before `fork.15`). The black screen stayed with the keep hook of 6.529 although its heap holds those sizes (0xD2500 of 0xD6000), so the heap is not the cause the log shows (static analysis and a PPC emulator; no verified cause). Not confirmed on a console: the log line is `Patch:[GXAdjustForOverscan] ... not hooked for this title`. If it is still black, the next suspect is the 688 wide VI hook (`VideoScale = 0` in `/teconmoon/GCCE.ini` turns it off with the table width), which came with `fork.15` too.
- The HOME menu of a 4:3 game: when it closes, the picture is painted black first, the game aspect is asked for and the game stays stopped 330 ms, so the stretched 16:9 game never shows; when it opens, nothing is drawn for 330 ms after the aspect is asked for, so the menu never shows at 4:3 first. Host test: `scripts/test_home_flow.sh` (both waits).
- Sphinx and the Cursed Mummy (GXPE): the picture was dark with Sharp on, and it had 16 black rows at the top and at the bottom. The sharp vertical filter is now never applied to this title (`NinSharpAllowed`, `teconmoon/GXPE.ini` has `Sharp = False`). The dark picture comes from the copy filter of its render mode, which reads the sharpened taps (mechanism not proven, see `SharpFilter.h`). The GX copy takes the 448 lines from line 16 with scale 239 (`SphinxMode.h`), so the 448 lines of the picture fill the 480 line frame. Verified in Unicorn with the game's own mode builder (copy top 0 and height 480 before, 16 and 448 after, BP 0x4E 0x100 before, 0xEF after). Not tried on a console when this entry was written.
- Star Fox Assault still shaking with the 16:9 file of 6.530 (200 bytes): the camera hook at `0x80018400` and `0x80018410` gave the sin and cos of the camera's half angle 2.5 times the game's angle, so the camera rotates 5 times as much as the game intends (with a camera angle of 5 degrees, the sine goes from 0.0436 to 0.2164). The hook is dropped. The 0.75 horizontal scale of both perspectives stays (the C2 inserts now load it into `f13` from the game's constant, instead of storing it to `0(r2)`, which is inside the main stack, and loading it back through `r14` and `f17`). The four culling nops stay. Host test: `scripts/test_gf7e_gct.py`. Copy the file to `/codes/GF7E01.gct`. Not confirmed on a console.
- Evolution Worlds: the black bar on the right of the 3D picture. The camera of the game draws its 3D in a window that is 480 pixels wide in the 640 pixel frame (native: columns 80 to 560). The window is scaled by the width of the video mode (fbWidth / viWidth) about the left edge, so the Widescreen width of 688 moved it to columns 74 to 521 and left 119 black columns on the right. The apply function of the camera (0x8018E000 in GEWE41) now takes the window from 0 to the frame width, so the 3D fills the whole picture. Two instructions changed, found by their pattern (`kernel/Patch.c`, `common/include/EwViewport.h`, log `Patch:[EW viewport]`). The aspect of the projection is not changed. Not tried on a console when this entry was written.
- The crop of 624 columns that was set for Evolution Worlds (`NinPanWidth`) is removed: it cut 16 columns of picture and did not touch the bar.

## [6.530] - 2026-12-14

Console run of 6.529 (Wii U), nine games. Confirmed by the user: Baten Kaitos 2, Geist (16:9), Killer 7 and Metal Gear Solid are right; the save of Sphinx works. Still open after that run: the HOME menu of a 4:3 game, Evolution Worlds, Final Fantasy Crystal Chronicles (black screen), Sphinx (dark picture, thin bars) and Wario World (crash on Yes at the progressive scan question).

### Fixed
- The HOME menu of a 4:3 game: when it was closed, the picture went to 4:3 while the menu was still on screen and only then did the game come back. The loader now asks the kernel for the game aspect as its last step, and the kernel applies it a quarter of a second after that request, so the game draws its own picture first. The Reset choice of the menu takes the same delayed path. The quarter of a second is a guess (named `ASPECT_DELAY_MENU` in `kernel/main.c`) and needs a console test. Not fixed here: a 4:3 game that "starts in 4:3 and quickly goes to 16:9" (the log of 6.529 shows the kernel writing 4:3 once at the start and the Loading screen 16:9, so the moment it happens is not known). The 60 second fallback only applies to the first start now (it would have applied the aspect at once on a menu closed late in a long game).

## [6.529] - 2026-12-13

Console run of 6.528 with the NinRumble plugin (Code Veronica): black screen right after the Loading screen, two sessions, no `Rumble:` line. Cause: the signature of 6.528 was written at `0x13003068` and `0x1300306C`, which hold `PADForceConnected` and `drcAddress` (set in `kernel/Patch.c`, read by `PADReadGC.c`); the kernel rewrote them about 20 times a second, so `drcAddress` became `0x4D424C31` and the GamePad code read from that address. Not tried on a console when this entry was written.

### Fixed
- The signature moved to `0x130030A0`, a line of its own that nothing else uses; `mem_map.txt` now lists `PADForceConnected`, `drcAddress` and the signature.

### Changed
- `wiiu-plugin/ninrumble` v0.3.0 logs the time of each of the first probes of the scan and calls `VPADInit` only when it first buzzes.

## [6.528] - 2026-12-13

Console run of 6.527 (Code Veronica): the game asks for rumble correctly (`Rumble: the game asks 1 0 0 0`), but the GamePad has no motor path inside vWii: the Bluetooth probe finds no device and the vWii firmware only forwards video I2C to the GamePad. The Wii U side can reach the motor (VPADControlMotor), so this version starts a bridge: the kernel leaves a signature next to the motor words and the new Aroma plugin `wiiu-plugin/ninrumble` (v0.2.0, not on a console yet) finds them in the physical memory and drives the GamePad. Not tried on a console when this entry was written.

### Added
- The kernel writes the signature `NINRMBL1` at `0x13003068`, rewritten about 20 times a second, so the Wii U side plugin can find the base of the vWii MEM2 and read the four motor words at `0x13003010`.
- `wiiu-plugin/ninrumble` v0.2.0: scans the physical memory for the signature with `Mocha_IOSUMemoryRead`, then follows the motor word of player 1 and calls `VPADControlMotor` or `VPADStopMotor`. It logs to `wiiu/ninrumble.log` and buzzes the GamePad shortly every 10 seconds until it finds the signature (a test behaviour).

## [6.527] - 2026-12-12

Console run of 6.526 (Code Veronica): the lines of every other row were already there and come from the 480i of the game, not from Sharp (the game calls `GXSetCopyFilter` with the vertical filter off, so the filter of the table is not used). Force Progressive in the game ini turns it into 480p. Not tried on a console when this entry was written.

### Added
- The `BtProbe = True` game setting also asks for a connection to the paired device (the Wii U GamePad, an emulated Wiimote of the firmware) and logs the answer (`BT probe: connect answer result 0 status 0`), then gives up after 8 seconds. Until now the stack only waited for the device to connect and the log never showed a connection. The firmware of the WUP (`fw.img`) forwards commands either to the TV or to the DRH (the GamePad side), `OHCI1: ERROR %x while forwarding command 0x%02x of size %d DRH.`, so a connection started from the console is the way to find out if the GamePad takes one and could take the rumble report of a Wiimote. Off unless a game ini asks for it.

## [6.526] - 2026-12-12

Console run of 6.525 (Code Veronica): the game asked for rumble (`Rumble: the game asks 1 0 0 0` and back), but no controller took it and the Bluetooth probe found no device in 1.8 seconds (`inquiry done, result 0`), so the GamePad cannot be reached through Bluetooth. The picture showed every other line, which Sharp caused on interlaced modes; fixed here. Not tried on a console when this entry was written.

### Fixed
- Sharp (6.519 on) showed every other line of the picture in Code Veronica ("a line of image and a missing one"): the game runs in 480i, and its interlaced tables (`mode=00`, `04`, `08`, `14`) hold the deflicker filter `8 8 10 12 10 8 8`, which hides the twitter of the lines; Sharp replaced it. Sharp now leaves every interlaced mode as the game has it and only sharpens the double strike and progressive ones (the tables with `0 0 21 22 21 0 0`, or the interlaced ones turned progressive by Force Progressive), and it runs after the video mode of the table is final. The 6.525 log of that run shows the `Patch:[sharp]` line on all 7 tables. Host test: `scripts/test_sharp_filter.sh`.

## [6.525] - 2026-12-12

Fixes the freeze of 6.524 on the Loading screen of Code Veronica, caused by the Bluetooth probe of `/teconmoon/GCDE.ini`. Not tried on a console when this entry was written.

### Fixed
- `BtProbe = True` (6.524) left Code Veronica on its Loading screen: the inquiry it asked of the Bluetooth stack never finished on a Wii U, and `bte_inquiry_ex` waits for ever, so the kernel stopped at `BT probe: inquiry starts` (found in the log). The probe now sends the inquiry itself and gives up after 8 seconds, logging `BT probe: no answer in 8 seconds` or the devices that answer. It stays off unless a game ini asks for it. That the inquiry never completes is itself a finding: the Bluetooth stack of the vWii does not take part in a normal device search, which makes the GamePad (an emulated Wiimote of the firmware) hard to reach this way.

## [6.524] - 2026-12-12

An experimental Bluetooth probe for the GamePad rumble investigation, off unless a game ini asks for it. Not tried on a console when this entry was written.

### Added
- `BtProbe = True` in `/teconmoon/<game id>.ini` (experimental, off by default): at start the kernel asks the Bluetooth stack for an inquiry and logs what answers (`BT probe: found[0] 18:2A:7B:... class 002504`). The Wii U GamePad is an emulated Wiimote to the Wii firmware, but the paired device of the log never connected (no `BT: connect` line), so this checks whether it can be reached through Bluetooth at all and with which address and class. Found while looking for a way to vibrate the GamePad: after `CMD_LAUNCH_EXEC` the Wii U side app (`frisbiiU.rpx` of the WUP, only a launcher with `CMD_LAUNCH_PREPARE`, `CMD_COMPANION_CREATE`) is gone, so only the firmware in `fw.img` talks to the GamePad while a game runs, and its Wiimote output report handler drops the report ids 0x10 to 0x1A, rumble included. Host test: `scripts/test_gamesettings.sh`.

## [6.523] - 2026-12-12

The cause of Rumble not switching on in Code Veronica with the GamePad. Not tried on a console when this entry was written.

### Fixed
- Rumble could not be switched on in Code Veronica (and games that do the same) when the Wii U GamePad is the player: the value `PADRead` returns is the mask of the controllers that have a motor, the game keeps it (`GCDE08` stores it at `r13-30128` and tests it before it starts a vibration effect) and only lets Rumble be switched on for those. The GamePad branch of the PPC hook never marked its player in that mask, so the game saw a controller with no motor whatever else was connected; it does now. The log of 6.522 (Code Veronica) had no `Rumble:` line because the game never asked. The GamePad itself still has no motor in this mode: the request goes to the first other controller (6.518). This also corrects the entry of 6.522 that said the game does not check the controller there.

## [6.522] - 2026-12-12

Log only, for the GamePad rumble investigation. The log of 6.521 has no `BT: connect` line, so the paired device (`Nintendo RVL-CNT-01-TR`) never connected: the Bluetooth route does not reach the GamePad. Not tried on a console when this entry was written.

### Added
- The log shows every change of what the game asks the motors of the 4 controllers (`Rumble: the game asks 1 0 0 0 (pads 1 to 4)`; 0 off, 1 on, 2 stop at once), and the PPC hook writes that request back to memory so the kernel sees it. The 6.521 log (Code Veronica) had no way to tell a game that never asks for rumble from one whose request is lost on the way. The user could not even switch Rumble on in the options of Code Veronica; the game code (`GCDE08`) drives the motor only through `PADControlMotor` from its effect updater, with no check of the controller type there.

## [6.521] - 2026-12-12

Log lines only, for the GamePad rumble investigation. Not tried on a console when this entry was written.

### Added
- The log also shows when a paired Bluetooth device connects or disconnects and each change of its rumble (`BT: connect`, `BT: disconnect`, `BT: pad ... rumble`). The log of 6.520 (Code Veronica) lists one paired device, `18:2A:7B:35:20:13` named `Nintendo RVL-CNT-01-TR` (a Wiimote Plus), probably the Wii U GamePad that the Wii firmware shows as an emulated Wiimote. If it connects, the rumble that 6.518 sends to the first other controller reaches the GamePad itself.

## [6.520] - 2026-12-12

Console run of 6.519: Code Veronica looked right (the log shows the light bar starting exactly at column 608 of the picture, so the 608 column cut hides it) and the Sharp filter was applied to all 7 video mode tables. This one only adds a log line.

### Added
- The log lists the paired Bluetooth devices the kernel will connect to (`BT: paired[0] 00:11:22:33:44:55 name '...'`). The Wii U GamePad is a Bluetooth Wiimote to the Wii firmware (`emuWiimote.c` in `fw.img`, found in the package of a WUP), so if it shows up in this list the normal Wiimote rumble report could reach it; the next console run tells if it does.

## [6.519] - 2026-12-12

Sharper picture for every game. Not tried on a console when this entry was written.

### Added
- Sharper picture for every game (global, on by default). The vertical filter of the copy to the frame buffer (GXSetCopyFilter) in the video mode tables of the game blurs 3 lines (`0 0 21 22 21 0 0`, also what Force without deflicker leaves) or 7 lines (deflicker on, `8 8 10 12 10 8 8`); it now becomes `0 0 1 62 1 0 0` (the weights are 6 bits, so 64 does not fit; the sum stays 64 and nothing gets darker). Tables that use anti-aliasing are left alone. Games that call GXSetCopyFilter with a filter of their own, and not from a table, are not changed. Interlaced games may flicker more. `Sharp = False` in `/teconmoon/<game id>.ini` turns it off for one game. The log shows the filter of each table (`Patch:VI table ... vertical filter`) and `Patch:[sharp]` for each one changed. Host tests: `scripts/test_sharp_filter.sh`, `scripts/test_gamesettings.sh`. Not yet tried on a console.

## [6.518] - 2026-12-12

Code Veronica bar and rumble. Not tried on a console when this entry was written.

### Fixed
- Resident Evil Code: Veronica X, light bar on the right: the 624 columns of 6.512 did not hide it (the log of 6.515 shows the cut applied, 1 place, and the bar still there), so the picture now reads 608 of its 640 columns. A guess: the real position of the bar is not known until the new XFB Scan lines are read. Host tests: `scripts/test_crop_right.sh`, `scripts/test_home_menu.sh` (HOME menu at 608 columns).

### Added
- Rumble with the Wii U GamePad as player 1: the GamePad has no motor in Wii VC mode (nothing can change that), so the rumble the game asks for its player now also goes to the first other controller (Pro Controller, Wiimote, USB pad) when that controller's own player asks for none. Host test: `scripts/test_pad_rumble.sh`. Not yet tried on a console.
- XFB Scan logs the brightness of the whole picture width, 10 columns per value ("Y per 10 columns from 0"), to find a bar that is not at the edge.

## [6.517] - 2026-12-07

After the console runs of 6.515, where Phantasy Star Online (without its cheat file), Metroid Prime, Baten Kaitos 1 and The Hobbit worked and Code Veronica still showed its bar and a broken HOME menu. Not tried on a console when this entry was written.

### Fixed
- HOME menu broken (every line shifted) in Code Veronica and Evolution Worlds: since 6.512 these two read 624 of their 640 columns, and the menu took the pixels read per line as the length of a line. It now uses the stride, and only treats a picture as two fields when the output is interlaced and the stride says so (a single field picture of 240 lines is no longer drawn as 480). Register values taken from running the VIConfigure of Code Veronica; host test: `scripts/test_home_menu.sh`. Not yet confirmed on a console.

### Added
- XFB Scan also logs the mean brightness of the 48 right-most columns of the picture, to measure a bar that is light and not black (the one still seen in Code Veronica). Host test: `scripts/test_bar_scan.sh`.

## [6.516] - 2026-12-07

Sphinx green screen; not tried on a console when this entry was written.

### Fixed
- Sphinx and the Cursed Mummy, green screen at "Manage Memory Card": the button asks for the memory card screen of the GameCube menu (`OPSTATE_GOTO_IPL_START`, then `OSResetSystem` with the menu flag), which Nintendont does not have. It now does what Retry does. Found in the executable and reproduced by running its button dispatch in an emulator; not confirmed on a console. Host test: `scripts/test_sphinx_card.sh`.

## [6.515] - 2026-12-07

Second Phantasy Star Online fix after the console run of 6.514, which got past the loading screen and into the game; not tried on a console when this entry was written. Still open from that run: white glitches on screen, not seen before. The widescreen cheat file matches the executable (it widens the aspect, the saved aspect and what is derived from it together), so nothing found offline explains them.

### Fixed
- Phantasy Star Online Episode I & II, black screen at the date and time screen of the first start: the prompt asks "Would you like to return to the Calendar Screen?", and YES asks for the GameCube menu (`OSResetSystem` hot reset with the menu flag), which Nintendont does not have. Both answers now go on with the game; the date comes from the console clock. This fixes the black screen if the prompt was answered YES. The cursor starts on NO and which answer the console test used is not known, but the evidence points at YES: the screen went black (it did not freeze), the exit path of YES blanks the video before the reset, no direct call from the NO path reaches that or the reset, and the memory card of the game was never written. Found in the executable and reproduced by running its answer handlers in an emulator (without the patch YES leaves for the menu, with it the game goes on); the creation of the System file that follows is not emulated, and nothing is confirmed on a console. The "Manage Memory Card" choice of the full card screen leaves for the same menu and is not patched; the own card of the game keeps that screen away. Host test: `scripts/test_pso_calendar.sh`.

## [6.514] - 2026-12-04

Fix for Phantasy Star Online after the first console run of 6.513; not tried on a console when this entry was written.

### Fixed
- Phantasy Star Online Episode I & II, black screen of 6.513: the widescreen routine of `/codes/GPOE8P.gct` lives at `0x80000088`. The switcher clears `0x80000040`-`0xCB` through the data cache right before it jumps to the main executable, and the entry stub does not flush low memory, so the routine the kernel wrote there stayed hidden and was then overwritten by zeros, while the branch to it was in place. A flush of `0x80000000`-`0xFF` now runs before the kernel patches (this launch only). Reproduced and fixed in an emulation of the real executables with a model of the data cache; not yet confirmed on a console. The black screen after confirming the date and time reported before 6.513 still has no established cause.

## [6.513] - 2026-12-03

Follow-up of 6.512 for Phantasy Star Online and the cheat files of other discs; nothing in this version has run on a console yet.

### Fixed
- Phantasy Star Online Episode I & II (black screen right after confirming the date and time): on a Virtual Console launch the Gecko code handler is no longer installed for it, and its card file (constant writes behind one condition) is written into the game at load time. The cause of the black screen is not established: this takes the handler out of the path. The first text of this entry said the game uses the memory of the handler, which is wrong: Nintendont already moves the game's 0x80001800 buffer, and 0x80001600 and 0x80002000 are network adapter commands. Host test with the card's file: `scripts/test_static_gct.sh`. Not yet confirmed on a console.
- The disc revision guard of 6.512 now covers Metroid Prime only: the revisions of the other discs with a cheat file were not checked, and a working file could have been skipped.

## [6.512] - 2026-12-03

Game fixes found from the executables in the WUP packages and the console log; nothing in this version has run on a console yet.

### Fixed
- The "Loading" screen is always 16:9, whatever the aspect of the game: the kernel used to write the 4:3 value of a game with the Wii U Widescreen option off at "Kernel Start", while the screen was still up. It now keeps the 16:9 value for the screens of Nintendont and writes the value of the game half a second after the game is loaded (or after a minute in any case). Host test: `scripts/test_wiiu_aspect.sh`. Not yet confirmed on a console.
- The HOME menu is 16:9 whatever the aspect of the game: opening it asks the kernel for the 16:9 value of the screens of Nintendont, closing it (Close or Reset) gives the game its own value back; the Wii U Menu button leaves as before (the kernel restores the value of the console). Host test of the whole menu flow with a faked console: `scripts/test_home_flow.sh`. Not yet confirmed on a console.
- The HOME menu is silent (Killer7 made a noise on it): the game is stopped while the menu is open, so its audio DMA played the last block over and over. The menu stops the audio DMA while it is open (also when the audio interrupt of the game starts a block again) and starts it again when the game goes on. Host test: `scripts/test_home_flow.sh`. Not yet confirmed on a console.
- Baten Kaitos (Eternal Wings) no longer leaves a black line at the bottom. `fork.15` sets the `ver` of `GXAdjustForOverscan` to 0, which makes the mode render 480 lines; Baten Kaitos draws a fixed 448, so the bottom 32 lines stayed black. For games like this a second hook (`kernel/asm/VIOverscanKeepHook.S`) calls the function as the game does and gives only the video output its lines back (frame buffer 480 lines, origin 0), and the game copies its picture to 480 lines with the scale it computes from the mode. The render height is 449: with 448 a game that divides 480 by 448 would copy 481 lines, one past its frame buffer. Verified by running the game's own functions in a PPC emulator; not yet confirmed on a console. Log: `video output only, render height kept`.
- Baten Kaitos Origins gets the same fix as Eternal Wings (it builds its mode the same way): no black line at the bottom. Verified by emulation of its `GXAdjustForOverscan`; not yet confirmed on a console.
- Final Fantasy Crystal Chronicles no longer goes to a black screen (since `fork.15`): with the `ver` of `GXAdjustForOverscan` at 0 the game renders 480 lines, and it allocates its buffers from a heap of 0xD6000 bytes that holds 448 (0xD2000) but not 480 (0xDC000, read from the game executable and checked in a PPC emulator). It now keeps its render height and only the video output gets 480 lines. Not yet confirmed on a console.
- The Hobbit (freeze on the first credits screen) keeps its render height too: it asks `GXAdjustForOverscan` for `ver` 16 and `fork.15` made it render 480 lines, which the game was not built for. This is a hypothesis. The hook restores the render height only: the frame buffer stays at 480 lines, as since `fork.15` (40 KB more than with `ver` 16), so if the freeze comes from its size it stays, and the next step is to leave `GXAdjustForOverscan` of this game untouched. Not yet confirmed on a console.
- Metroid Prime no longer black screens with the cheat file on the card: the disc of the WUP is revision 2 (1.02) and `/codes/GM8E01.gct` was made for 1.00, so it wrote `li r3,1; blr` into the middle of its functions. A `.gct` loaded without Cheats ticked on a disc of a revision above 0 must now be named `/codes/<id6>r<revision>.gct` or check the game itself (first code a Gecko conditional, as the Phantasy Star Online one does); otherwise it is skipped and the log says so. Metroid Prime also keeps its 448 render lines. Host test: `scripts/test_cheat_revision.sh`. Not yet confirmed on a console.
- Metal Gear Solid: The Twin Snakes no longer shows the thin bars at the top and the bottom: its mode tables are 448 lines from line 16 and the vertical fill only ran with Force Widescreen. It now runs for this game, with 449 render lines so its copy (xfbHeight / efbHeight) writes exactly 480. Not yet confirmed on a console.
- Wario World no longer shows black bars at the sides (and the 16 line bars at the top and bottom): it builds its mode at run time with a 512 pixel frame buffer shown in a 640 window from line 16, and the width hook at `VIConfigure` only took modes with a 640 pixel frame buffer. It now takes any mode shown 640 wide, and fills the height of this game (449 render lines, 480 on screen). Verified by running the hook and the game's own copy scale in a PPC emulator; not yet confirmed on a console.
- Phantasy Star Online Episode I & II (black screen right after confirming the date and time): its widescreen code on the card writes a small routine to 0x80000088 and jumps to it, and the Gecko code handler never synced the instruction cache, so the CPU could jump into the zeroes still in memory. The handler now writes back and invalidates the cache line after every code write (32 bit writes, strings and hooks); this helps every cheat file. Checked in a PPC emulator with the card's file; likely cause, not yet confirmed on a console.
- Sphinx and the Cursed Mummy can create its save: the shared memory card of all games (`/saves/ninmem.raw`) had 3 free blocks of 251 on the card. A game with no save on the shared card now gets a card of its own (`/saves/<id4>.raw`) when the shared one has less than 64 free blocks or already has one, and Sphinx always (its card screen crashed with the shared card). Games with a save on the shared card keep using it; nothing is moved or deleted. Host test: `scripts/test_memcard_choice.sh`. The thin top and bottom bar of Sphinx is not fixed by this: its executable renders 640x480 and no static cause was found. Not yet confirmed on a console.
- Evolution Worlds: cuts the vertical black bar on the right. The video interface now reads 624 of the 640 columns of its picture and stretches them over the 688 shown (the frame buffer stride is unchanged), which removes a bar of up to 16 columns left by the game. Verified by running the game's `VIConfigure` in a PPC emulator; how wide the bar is has not been measured, and nothing is confirmed on a console yet.
- Resident Evil Code: Veronica X: cuts the light vertical bar on the right the same way as Evolution Worlds (624 columns read, both discs match). Not measured; not yet confirmed on a console.
- Star Fox Assault shaking: `/codes/GF7E01.gct` on the card had the "60 FPS" code besides the 16:9 one, and it writes 2.0 to 0x80001550, inside the Gecko code handler of Nintendont (0x800010A0 to 0x80002FFF holds it and the codes). `teconmoon/codes/GF7E01.gct` is the same file without it (16:9 only): copy it to `/codes/`. `scripts/check_gct.py` flags codes that use that area (the card had no other). Not yet confirmed on a console.

### Added
- Settings of Geist for the card, `teconmoon/GITE.ini`: 16:9 with Force Widescreen (the game has the SDK function Nintendont widens, C_MTXPerspective, at 0x8030D114), progressive. Copy it to `/teconmoon/`. Host test: `scripts/test_geist_ini.sh`.

## [6.511] - 2026-12-01

### Changed
- Version 6.511 (was 6.510): the menu, the kernel log and the version string of the launchers say it. The code is the one of `6.510-fork.58`, which ran on a console (the Loading screen and the HOME menu of a Wii U Virtual Console launch), with only the version number changed. The update check compares with the upstream version (6.510) and does not offer an update.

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
