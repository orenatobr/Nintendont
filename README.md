# Nintendont (orenatobr fork)

A fork of [FIX94/Nintendont](https://github.com/FIX94/Nintendont), a Wii homebrew project that plays GameCube
games on a Wii and on a Wii U in vWii mode. This is not the original project: it follows upstream commit
`7a18345` and adds changes for the Wii U. Everything not listed below works as upstream describes. Report
problems with this fork in this repository, not to the upstream authors.

The default branch is `main`. Every release, with what was tried on a console, is in [CHANGELOG.md](CHANGELOG.md)
and on the [Releases](../../releases) page.

## What this fork changes

* **Force Widescreen fills the screen.** With Force Widescreen on and no Video Width chosen, the picture is 688
  pixels wide, centered, instead of 640. A Video Width you set always wins. With Force Widescreen off, the 4:3
  window comes from the Wii U Widescreen option turned off (game ini `AspectRatio = 2`).
* **Per game fixes.** Super Mario Sunshine and Tales of Symphonia keep 480 lines instead of 448, so the thin black
  bars are gone. Resident Evil 4 and Beyond Good & Evil (USA) fill the whole 16:9 screen. In Resident Evil 4 the
  "-" button no longer swaps A, B, X and Y. Version 6.512 adds fixes for Baten Kaitos 1 and 2, Final Fantasy Crystal
  Chronicles, The Hobbit, Metroid Prime, Metal Gear Solid, Wario World, Phantasy Star Online, Sphinx, Evolution
  Worlds and Code: Veronica X, 6.513 writes the Phantasy Star Online codes without the code handler, and 6.514 keeps the one in low
  memory visible to the game, 6.515 lets the first start calendar prompt of Phantasy Star Online go on, 6.516 does the same for the Manage Memory Card button of Sphinx, 6.517 fixes the HOME menu of Code Veronica and Evolution Worlds, 6.518 cuts Code Veronica to 608 columns and sends the rumble of the GamePad player to the first other controller, 6.519 makes the picture sharper for every game, 6.520 logs the paired Bluetooth devices, 6.521 logs their connects and rumble, 6.522 logs what the game asks the motors, 6.523 lets games switch Rumble on with the GamePad as the player, 6.524 adds the BtProbe setting, 6.525 makes it give up after 8 seconds instead of freezing the start (GamePad rumble investigation), 6.526 keeps the deflicker filter of interlaced modes when Sharp is on, 6.527 makes the BtProbe also ask the paired device for a connection (GamePad rumble investigation), 6.528 leaves a signature for the new Wii U side plugin `wiiu-plugin/ninrumble`, which drives the GamePad motor (its signature overwrote `drcAddress`: black screen on its first console run), 6.529 moves the signature to `0x130030A0`, 6.530 keeps the HOME menu 16:9 until the game draws again after it is closed, and 6.531 paints the picture black while the aspect changes when the HOME menu closes, fills the 3D width of Evolution Worlds, the 480 lines of Sphinx (no sharp filter for it) and fixes the camera of the Star Fox Assault 16:9 cheat file, 6.532 logs the first 200 disc reads of a game with XFB Scan on, and 6.533 gives the Loading screen and the HOME menu the aspect of the game, lets the HOME button close the HOME menu, and adds the settings and cheat files of Crystal Chronicles and Wario World, 6.534 corrects the scissor of Evolution Worlds, and 6.535 writes the aspect of the game as soon as the kernel knows the game (the Loading screen), adds the `KeepHeight` game setting and adds `KeepHeight`, 6.536 tells the kernel the aspect of the game as soon as the loader knows the game, and 6.537 moves the per game lists of the kernel (keep height, overscan hook, runtime fill, right crop, sharp filter) to keys of the game ini, 6.538 adds the family ini of a game (`GKB_.ini`, every region), 6.539 shows the Loading screen of a Virtual Console launch only after the aspect of the game is set, 6.540 makes the keep hook idempotent for games that adjust the same mode twice, 6.541 starts the Loading screen of a Virtual Console launch on a Wii U only after the aspect of the game is set, 6.542 adds the `/codes/<id6>.static.gct` file (writes applied at load) and the heap fix of Crystal Chronicles, 6.543 adds the `RuntimeFill = Window` and `Copy` variants and `KeepHeight` for Star Fox Assault, 6.544 adds `RuntimeFill = Xfb`, 6.545 takes the bars out of Star Fox Assault with the copy patch of Sphinx, 6.546 logs the frame buffer pointers of Wario World with the XFB Scan, 6.547 tries the fill of the VIConfigure hook on Star Fox Assault instead of the copy patch (100% on a console), 6.548 lets RuntimeFill install the hook alone, 6.549 adds `RuntimeFill = Native` (a real 480 line mode), and 6.550 makes the XFB Scan log the interrupt state and what each thread of the game waits on (Wario World stops after its first frame with a 480 line frame buffer), and 6.551 takes the thin bars out of Wario World the way Super Mario Sunshine got its 480 lines, by changing the 448 where the game builds its video mode (`/codes/GWWE01.static.gct`), and 6.552 moves the per game patches that were lists of title ids in the code to keys of the game ini (`GamePatch`, `FillRender`, `ForceWiiUWide`, `VerticalFill`, `OwnVideoWidth`) and drops the `RuntimeFill` experiments, and 6.553 adds a `/codes` file for the subtitle timing of Star Fox Adventures (USA), 6.554 one that takes the blur out of Skies of Arcadia Legends by loading its textures without mip maps (confirmed on a console) and 6.555 keeps the fraction of a second of the subtitle time stamps of Star Fox Adventures (confirmed on a console); what each one does and what is still unconfirmed on a console is in the CHANGELOG.
  Ready made card files are in `teconmoon/` (settings of Geist, cheat file of Star Fox Assault).
* **Memory card.** With one shared card, a game with no save on it gets its own `/saves/<id4>.raw` when the shared
  card has less than 64 free blocks (Sphinx always). Saves that exist stay where they are.
* **Settings for one game.** `/teconmoon/<id4>.ini` on the card holds a few keys of Dolphin's GameINI format:
  `AspectRatio`, `wideScreenHack`, `ProgressiveScan`, `SkipIPL`, `PatchPAL50`, `VideoMode`, `Deflicker`,
  `VideoScale` and `VideoOffset`. The full description is in `loader/source/GameSettings.h`.
* **Games started from a Wii U Virtual Console injection (WUP).** A `Loading` screen shows from the start of the
  loader to the start of the game, at the Video Width of the configuration (688 pixels with Force Widescreen), and
  goes to black when the game starts. HOME opens a menu of Nintendont with Wii U Menu, Reset and Close, instead of
  leaving for the Wii U at once; it is drawn by Nintendont, because a GameCube game has no HOME menu of the vWii to
  call. A `/codes/<game id>.gct` file on the card is loaded without ticking Cheats; for Metroid Prime on a disc of a
  revision above 0 it must be named `/codes/<game id>r<revision>.gct` or start with a Gecko conditional. Phantasy Star
  Online I & II gets the constant writes of its file when it is loaded, without the code handler.
* **Files inside the package.** A Virtual Console package can carry its own game files next to `game.iso`, in the same folders as on
  the card: `teconmoon/<id4>.ini`, `teconmoon/<id3>_.ini`, `codes/<id6>.gct` and `codes/<id6>.static.gct`. The loader reads them from the
  virtual disc at every start. The ini keys of the card go over the package's, key by key. The two codes files are copied to `/teconmoon/wup/`
  on the card, over the copy of the last start, and a `/codes/<id6>.gct` of your own on the card is used instead of the package's Gecko file.
  A package without these files works as before. The TeconMoonWiiVCInjector app puts the files of `teconmoon/` of this repository into the
  package of each game that has some (see `common/include/WupFiles.h`).
* **PAL discs stay at 50 Hz** unless the game's own settings say otherwise, because 60 Hz delays the audio.
* **Diagnostics.** The settings menu has XFB Scan (off by default): it logs the black bars of the picture to
  `ndebug.log`, and the log lists each video mode table of the game, before and after patching.

Release by release notes, what was tried on a console and known limits (such as the green band of upstream issue [#1301](https://github.com/FIX94/Nintendont/issues/1301)) are in [CHANGELOG.md](CHANGELOG.md).

## Installation

1. Download `boot.dol` from the latest [release](../../releases/latest) of this fork. Put it in `/apps/Nintendont/`
   on the SD card or USB drive, next to [meta.xml](nintendont/meta.xml?raw=true) and
   [icon.png](nintendont/icon.png?raw=true).
2. Copy your GameCube games to the `/games/` directory. Subdirectories are optional for 1-disc games in ISO/GCM
   and CISO format.
   * For 2-disc games, create a subdirectory `/games/MYGAME/` (MYGAME can be anything), then name disc 1
     `game.iso` and disc 2 `disc2.iso`.
   * For extracted FST, the FST must be in a subdirectory, for example `/games/FSTgame/sys/boot.bin`.
3. Connect the storage device to your Wii or Wii U and start The Homebrew Channel.
4. Select Nintendont.

Tips: the SD card slot of the Wii and Wii U is slow, so a USB SD reader or a USB hard drive is faster. USB flash
drives are known to be problematic. Format the device with 32 KB clusters (FAT32 or exFAT).

## Building from source

Use exactly these versions of the toolchain; newer ones give many warnings and the build crashes when returning to
the Nintendont menu:

* devkitARM r53-1
* devkitPPC r35-2
* libOGC 1.8.23-1

They can be downloaded [here](https://www.mediafire.com/folder/j0juqb5vvd6z5/devkitPro_archives). Then run
`Build.bat` on Windows or `Build.sh` on Unix. The result is `loader/loader.dol`.

Without installing the toolchain, `scripts/build_docker.sh` builds `loader/loader.dol` with the pinned versions
inside Docker (15 to 40 minutes on Apple silicon, because it runs under emulation).

## Upstream features

* Works on Wii and Wii U (in vWii mode); full-speed loading from a USB device or an SD card
* Loads 1:1 and shrunken .GCM/.ISO images, CISO images and extracted games (FST)
* Memory card emulation, disc audio streaming, disc switching, cheat codes, BBA emulation
  (see the [BBA Emulation Readme](BBA_Readme.md))
* Bluetooth controllers (Classic Controller (Pro), Wii U Pro Controller), HID controllers over USB with a custom
  button layout, and the official Nintendo GameCube controller adapter
* Video mode patching, force progressive and force 16:9 widescreen
* Reset or power off with a button combo (R + Z + Start) or (R + Z + B + D-Pad Down)
* Power off by holding POWER on the console, the GamePad, a Wiimote or a Wii U Pro Controller (Wii U)
* Wii only: retail discs, backups from writable DVD media (old Wii only), real memory cards, GBA-Link cable,
  WiiRd and the GameCube Microphone

Game Boy Player will never be supported.

Experimental microphone support (hybrid EXI with memory card emulation, original Wii only) is described in the settings menu and in `scripts/test_hybrid_exi.py`.
