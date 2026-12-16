#ifndef __GAME_PATCH_H__
#define __GAME_PATCH_H__

/*
 * Teconmoon: the code patches that a game needs and that look for an exact shape of instructions in its code. Each one used to run for
 * a list of title ids written in kernel/Patch.c. They are a key of the game ini now (the ini of the game id over the ini of its family,
 * see GameSettings.h):
 *
 *   GamePatch = Sunshine480, Re4Mode, PsoCalendar, SphinxCard, EwViewport, BgeMode, SphinxMode   (any of them, separated by commas)
 *   FillRender = True    the vertical fill of Force Widescreen also changes the render height (a game that divides the frame buffer
 *                        height by the render height for its copy scale)
 *
 * The loader puts the bits in the high byte of NIN_CFG.VideoMode, which nothing else uses (the video mode takes bits 0 to 5 and 16 to 18),
 * and the kernel reads them with ConfigGetGamePatch, so no game id is left in the patch code.
 */
enum ninGamePatch
{
	NIN_GP_SUNSHINE480	= (1 << 0),	/* Sunshine480.h: the 448 line mode becomes 480 lines */
	NIN_GP_RE4MODE		= (1 << 1),	/* Re4Mode.h: a whole 640 by 480 mode */
	NIN_GP_PSOCALENDAR	= (1 << 2),	/* PsoCalendar.h: the first start calendar prompt goes on */
	NIN_GP_SPHINXCARD	= (1 << 3),	/* SphinxCard.h: Manage Memory Card retries */
	NIN_GP_EWVIEWPORT	= (1 << 4),	/* EwViewport.h: the 3D fills the width of the EFB */
	NIN_GP_BGEMODE		= (1 << 5),	/* BgeMode.h: the GX copy takes the 16:9 picture only */
	NIN_GP_SPHINXMODE	= (1 << 6),	/* SphinxMode.h: the copy takes the 448 lines of a 480 line frame */
};

#define NIN_VID_GAMEPATCH_SHIFT	24
#define NIN_VID_GAMEPATCH_MASK	(0x7Fu << NIN_VID_GAMEPATCH_SHIFT)
#define NIN_VID_FILL_RENDER	(1u << 31)

/* Three more keys of the game ini, also bits of the video mode word (replace the title checks of Resident Evil 4, Beyond Good & Evil, Metal Gear Solid):
 *   ForceWiiUWide = True   the game counts the Wii U Widescreen option as on, whatever the menu and the ini AspectRatio say
 *   VerticalFill  = True   the tables of 448 lines with a letterbox are filled to 480 lines without Force Widescreen
 *   OwnVideoWidth = True   the game keeps its own video width (it hangs at start with any other, Resident Evil 4) */
#define NIN_VID_FORCE_WIIU_WIDE	(1u << 8)
#define NIN_VID_VERTICAL_FILL	(1u << 9)
#define NIN_VID_OWN_WIDTH	(1u << 10)

/* the names of the ini key, in the order of the bits */
#define NIN_GAME_PATCH_NAMES { "Sunshine480", "Re4Mode", "PsoCalendar", "SphinxCard", "EwViewport", "BgeMode", "SphinxMode" }
#define NIN_GAME_PATCH_COUNT	7

#endif
