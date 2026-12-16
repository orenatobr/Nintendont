#ifndef GAMESETTINGS_H
#define GAMESETTINGS_H

/*
 * Teconmoon: per game settings. /teconmoon/<game id>.ini holds a few keys of Dolphin's GameINI format.
 * Section names are ignored and every other line is skipped, so a Dolphin GameSettings file can be used as it is.
 *
 *   AspectRatio     = 1 (16:9) or 2 (4:3)   Wii U Widescreen on or off (0 or anything else: leave it)
 *   wideScreenHack  = True or False         Force Widescreen
 *   ProgressiveScan = True or False         Force Progressive
 *   SkipIPL         = True or False         Skip IPL
 *   PatchPAL50      = True or False         Patch PAL50 (Teconmoon key, Dolphin has none)
 *   VideoMode       = Auto, PAL50, PAL60, NTSC or MPAL   force that video mode, or leave it to the game (Teconmoon key)
 *   Deflicker       = True or False         with a forced VideoMode: the GX deflicker filter on or off (Teconmoon key)
 *
 *   KeepHeight      = True or False         the game keeps its render height and the video output gets 480 lines (448 line letterbox games, Teconmoon key)
 *   NoOverscanHook  = True or False         leave the GXAdjustForOverscan call of the game alone (Teconmoon key; Final Fantasy Crystal Chronicles)
 *   RuntimeFill     = True or False         the game builds a 448 line letterbox mode at run time: fill its height at VIConfigure (Teconmoon key; Star Fox Assault).
 *   CropRight       = 0, 624, 608 or 592    the columns the video interface reads, which cuts a bar at the right edge (Teconmoon key; Code Veronica X)
 *   GamePatch       = Sunshine480, Re4Mode, PsoCalendar, SphinxCard, EwViewport, BgeMode, SphinxMode   the code patches this game needs (see GamePatch.h), one or more
 *   FillRender      = True or False         the vertical fill of Force Widescreen also changes the render height (Teconmoon key; Metal Gear Solid)
 *   ForceWiiUWide   = True or False         the game counts the Wii U Widescreen option as on, whatever the menu and AspectRatio say (Teconmoon key; Resident Evil 4, Beyond Good & Evil)
 *   VerticalFill    = True or False         fill the letterbox tables of 448 lines to 480 without Force Widescreen (Teconmoon key; Resident Evil 4, Metal Gear Solid)
 *   OwnVideoWidth   = True or False         the game keeps its own video width, it hangs with any other (Teconmoon key; Resident Evil 4)
 *
 *   VideoScale      = 40 to 120 or 0/Auto   horizontal size of the picture: 640 + the value - 40 pixels of the 720 wide signal (Teconmoon key; the menu's Video Width).
 *                                           0 or Auto undoes a Video Width set in the menu, so Force Widescreen fills the screen (688 pixels) and the game keeps its own 640 pixel table
 *   VideoOffset     = -20 to 20             moves the picture left (negative) or right (Teconmoon key; the menu's Video Offset)
 *   XfbScan         = True or False         the experimental XFB Scan: logs the black bars of the picture to ndebug.log (Teconmoon key)
 *   BtProbe         = True or False         the experimental Bluetooth probe: an inquiry at start, logged to ndebug.log (Teconmoon key)
 *   Sharp           = True or False         sharper picture, on for every game unless this says False: the vertical filter of the copy to the
 *                                           frame buffer keeps 62 of 64 parts of the line (3 or 7 lines blurred before), for the games whose
 *                                           video mode table has one and is not interlaced (an interlaced mode keeps its deflicker filter) (Teconmoon key)
 *
 * ProgressiveScan = True, PatchPAL50 = True and a forced VideoMode other than Auto also switch off the PAL guard of this loader for that
 * game: it is the user's choice. VideoMode = PAL50 keeps a PAL game at 50 Hz, so with Deflicker = False it only turns the filter off.
 */
enum GameSetting
{
	GS_WIIU_WIDE,
	GS_FORCE_WIDE,
	GS_FORCE_PROG,
	GS_SKIP_IPL,
	GS_PATCH_PAL50,
	GS_VIDEO_MODE,		/* 0 Auto, 1 PAL50, 2 PAL60, 3 NTSC, 4 MPAL */
	GS_DEFLICKER,
	GS_VIDEO_SCALE,		/* 40 to 120 as is, 0 for Auto */
	GS_VIDEO_OFFSET,	/* -20 to 20, stored as the value + 64 */
	GS_XFB_SCAN,		/* True or False: the experimental XFB Scan (bar detection log) */
	GS_SHARP,		/* True or False: sharp vertical filter (on unless False) */
	GS_BT_PROBE,		/* True or False: the experimental Bluetooth inquiry probe */
	GS_KEEP_HEIGHT,		/* True or False: keep the render height, video output of 480 lines */
	GS_RUNTIME_FILL,	/* True or False: the game builds a 448 line letterbox mode at run time, fill its height */
	GS_NO_OVERSCAN_HOOK,	/* True or False: leave the GXAdjustForOverscan call of the game alone */
	GS_CROP_RIGHT,		/* 0, 1 (624), 2 (608) or 3 (592) columns read by the video interface */
	GS_GAME_PATCH,		/* the code patches of the game, the bits of GamePatch.h (0 to 127) */
	GS_FILL_RENDER,		/* True or False: the vertical fill also changes the render height */
	GS_FORCE_WIIU_WIDE,	/* True or False: the game counts the Wii U Widescreen option as on */
	GS_VERTICAL_FILL,	/* True or False: fill the letterbox tables of 448 lines to 480 without Force Widescreen */
	GS_OWN_WIDTH,		/* True or False: the game keeps its own video width */
	GS_COUNT
};

/* Reads the text (modified in place) and sets out[i] to 1 (on), 0 (off) or -1 (not mentioned). Returns how many are set. */
int GameSettingsParse(char *text, signed char out[GS_COUNT]);

/* Fills what `dst` does not mention (-1) from `base`. Returns how many settings `dst` has after that. The ini of a game id (GKBE.ini) goes
 * over the ini of its family (GKB_.ini: the first three letters, any region), which holds what the game needs whatever its region. */
int GameSettingsMerge(signed char dst[GS_COUNT], const signed char base[GS_COUNT]);

#endif
