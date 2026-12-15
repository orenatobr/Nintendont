
#ifndef __COMMON_CONFIG_H__
#define __COMMON_CONFIG_H__

#include "NintendontVersion.h"
#include "Metadata.h"

#define NIN_CFG_VERSION		0x0000000B

#define NIN_CFG_MAXPAD 4

typedef struct NIN_CFG
{
	unsigned int		Magicbytes;		// 0x01070CF6
	unsigned int		Version;		// 0x00000001
	unsigned int		Config;
	unsigned int		VideoMode;
	unsigned int		Language;
	char	GamePath[255];
	char	CheatPath[255];
	unsigned int		MaxPads;
	unsigned int		GameID;
	unsigned char		MemCardBlocks;
	signed char			VideoScale;
	signed char			VideoOffset;
	unsigned char		NetworkProfile;
	unsigned int		WiiUGamepadSlot;
} NIN_CFG;

enum ninconfigbitpos
{
	NIN_CFG_BIT_CHEATS	= (0),
	NIN_CFG_BIT_DEBUGGER	= (1),	// Only for Wii Version
	NIN_CFG_BIT_DEBUGWAIT	= (2),	// Only for Wii Version
	NIN_CFG_BIT_MEMCARDEMU	= (3),
	NIN_CFG_BIT_CHEAT_PATH	= (4),
	NIN_CFG_BIT_FORCE_WIDE	= (5),
	NIN_CFG_BIT_FORCE_PROG	= (6),
	NIN_CFG_BIT_AUTO_BOOT	= (7),
	NIN_CFG_BIT_HID		= (8),	// Old Versions
	NIN_CFG_BIT_REMLIMIT	= (8),	// New Versions
	NIN_CFG_BIT_OSREPORT	= (9),
	NIN_CFG_BIT_USB		= (10),
	NIN_CFG_BIT_LED		= (11),
	NIN_CFG_BIT_LOG		= (12),
	NIN_CFG_BIT_LAST	= (13),

	NIN_CFG_BIT_MC_MULTI	= (13),
	NIN_CFG_BIT_NATIVE_SI	= (14),
	NIN_CFG_BIT_WIIU_WIDE	= (15),
	NIN_CFG_BIT_ARCADE_MODE = (16),
	NIN_CFG_BIT_CC_RUMBLE	= (17),
	NIN_CFG_BIT_SKIP_IPL	= (18),
	NIN_CFG_BIT_BBA_EMU		= (19),
	NIN_CFG_BIT_HYBRID_EXI	= (20),
	NIN_CFG_BIT_XFB_SCAN	= (21),	// Experimental: log black bars of the picture
	NIN_CFG_BIT_BT_PROBE	= (23),	// Experimental: ask the Bluetooth stack what it can see at start (GamePad rumble investigation)
	NIN_CFG_BIT_NO_SHARP	= (22),	// Leave the vertical filter of the video mode tables of the game as it is (the sharp one is the default, see SharpFilter.h)
	NIN_CFG_BIT_KEEP_HEIGHT	= (24),	// Keep the render height of the game and give the video output its 480 lines (AdjustOverscan.h)
	NIN_CFG_BIT_RUNTIME_FILL	= (25),	// The game builds a 448 line mode with a letterbox at run time: the VIConfigure hook fills its height (VIWidthHook.S)
	NIN_CFG_BIT_NO_OVERSCAN_HOOK	= (26),	// Leave the GXAdjustForOverscan call of the game alone (no ver 0 hook, no keep hook)
	NIN_CFG_BIT_CROP_LO	= (27),	// the two bits CROP_LO and CROP_HI: the columns the video interface reads, see NinCropColumns
	NIN_CFG_BIT_CROP_HI	= (28),
	NIN_CFG_BIT_FILL_WINDOW	= (29),	// RuntimeFill = Window: the fill changes only the video window (viYOrigin, viHeight), not the render and frame buffer heights
	NIN_CFG_BIT_FILL_COPY	= (30),	// RuntimeFill = Copy: the fill changes only the render and frame buffer heights (efb, xfb), not the video window

	// Internal kernel settings.
	NIN_CFG_BIT_MC_SLOTB	= (31),	// Slot B image is loaded
};

enum ninconfig
{
	NIN_CFG_CHEATS		= (1<<NIN_CFG_BIT_CHEATS),
	NIN_CFG_DEBUGGER	= (1<<NIN_CFG_BIT_DEBUGGER),	// Only for Wii Version
	NIN_CFG_DEBUGWAIT	= (1<<NIN_CFG_BIT_DEBUGWAIT),	// Only for Wii Version
	NIN_CFG_MEMCARDEMU	= (1<<NIN_CFG_BIT_MEMCARDEMU),
	NIN_CFG_CHEAT_PATH	= (1<<NIN_CFG_BIT_CHEAT_PATH),
	NIN_CFG_FORCE_WIDE	= (1<<NIN_CFG_BIT_FORCE_WIDE),
	NIN_CFG_FORCE_PROG	= (1<<NIN_CFG_BIT_FORCE_PROG),
	NIN_CFG_AUTO_BOOT	= (1<<NIN_CFG_BIT_AUTO_BOOT),
	NIN_CFG_HID		= (1<<NIN_CFG_BIT_HID),
	NIN_CFG_REMLIMIT	= (1<<NIN_CFG_BIT_REMLIMIT),
	NIN_CFG_OSREPORT	= (1<<NIN_CFG_BIT_OSREPORT),
	NIN_CFG_USB		= (1<<NIN_CFG_BIT_USB),
	NIN_CFG_LED		= (1<<NIN_CFG_BIT_LED),		// Only for Wii Version
	NIN_CFG_LOG		= (1<<NIN_CFG_BIT_LOG),

	NIN_CFG_MC_MULTI	= (1<<NIN_CFG_BIT_MC_MULTI),
	NIN_CFG_NATIVE_SI	= (1<<NIN_CFG_BIT_NATIVE_SI),	// Only for Wii Version
	NIN_CFG_WIIU_WIDE	= (1<<NIN_CFG_BIT_WIIU_WIDE),	// Only for Wii U Version
	NIN_CFG_ARCADE_MODE	= (1<<NIN_CFG_BIT_ARCADE_MODE),
	NIN_CFG_CC_RUMBLE	= (1<<NIN_CFG_BIT_CC_RUMBLE),
	NIN_CFG_SKIP_IPL	= (1<<NIN_CFG_BIT_SKIP_IPL),
	NIN_CFG_BBA_EMU		= (1<<NIN_CFG_BIT_BBA_EMU),
	NIN_CFG_HYBRID_EXI	= (1<<NIN_CFG_BIT_HYBRID_EXI),
	NIN_CFG_XFB_SCAN	= (1<<NIN_CFG_BIT_XFB_SCAN),
	NIN_CFG_NO_SHARP	= (1<<NIN_CFG_BIT_NO_SHARP),
	NIN_CFG_BT_PROBE	= (1<<NIN_CFG_BIT_BT_PROBE),
	NIN_CFG_KEEP_HEIGHT	= (1<<NIN_CFG_BIT_KEEP_HEIGHT),
	NIN_CFG_RUNTIME_FILL	= (1<<NIN_CFG_BIT_RUNTIME_FILL),
	NIN_CFG_NO_OVERSCAN_HOOK	= (1<<NIN_CFG_BIT_NO_OVERSCAN_HOOK),
	NIN_CFG_CROP_MASK	= (3<<NIN_CFG_BIT_CROP_LO),
	NIN_CFG_FILL_WINDOW	= (1<<NIN_CFG_BIT_FILL_WINDOW),
	NIN_CFG_FILL_COPY	= (1<<NIN_CFG_BIT_FILL_COPY),

	NIN_CFG_MC_SLOTB	= (1<<NIN_CFG_BIT_MC_SLOTB),
};

#define NIN_CFG_HYBRID_EXI_ACTIVE(config, wiiu, triforce) \
	(!(wiiu) && !(triforce) && \
	 (((config) & (NIN_CFG_MEMCARDEMU | NIN_CFG_HYBRID_EXI)) == \
	  (NIN_CFG_MEMCARDEMU | NIN_CFG_HYBRID_EXI)))

enum ninextrasettings
{
	NIN_SETTINGS_MAX_PADS	= NIN_CFG_BIT_LAST,
	NIN_SETTINGS_LANGUAGE,
	NIN_SETTINGS_VIDEO,
	NIN_SETTINGS_VIDEOMODE,
	NIN_SETTINGS_MEMCARDBLOCKS,
	NIN_SETTINGS_MEMCARDMULTI,
	NIN_SETTINGS_NATIVE_SI,
	NIN_SETTINGS_LAST,
};

enum ninvideomodeindex
{
//high bits
	NIN_VID_INDEX_AUTO			= (0),
	NIN_VID_INDEX_FORCE			= (1),
	NIN_VID_INDEX_NONE			= (2),
	NIN_VID_INDEX_FORCE_DF		= (4),
//low bits
	NIN_VID_INDEX_FORCE_PAL50	= (0),
	NIN_VID_INDEX_FORCE_PAL60	= (1),
	NIN_VID_INDEX_FORCE_NTSC	= (2),
	NIN_VID_INDEX_FORCE_MPAL	= (3),

	NIN_VID_INDEX_PROG			= (4),
	NIN_VID_INDEX_PATCH_PAL50	= (5),
};

enum ninvideomode
{
	NIN_VID_AUTO		= (NIN_VID_INDEX_AUTO		<<16),
	NIN_VID_FORCE		= (NIN_VID_INDEX_FORCE   	<<16),
	NIN_VID_NONE		= (NIN_VID_INDEX_NONE    	<<16),
	NIN_VID_FORCE_DF	= (NIN_VID_INDEX_FORCE_DF	<<16),

	NIN_VID_MASK		= NIN_VID_AUTO|NIN_VID_FORCE|NIN_VID_NONE|NIN_VID_FORCE_DF,

	NIN_VID_FORCE_PAL50	= (1<<NIN_VID_INDEX_FORCE_PAL50),
	NIN_VID_FORCE_PAL60	= (1<<NIN_VID_INDEX_FORCE_PAL60),
	NIN_VID_FORCE_NTSC	= (1<<NIN_VID_INDEX_FORCE_NTSC),
	NIN_VID_FORCE_MPAL	= (1<<NIN_VID_INDEX_FORCE_MPAL),

	NIN_VID_FORCE_MASK	= NIN_VID_FORCE_PAL50|NIN_VID_FORCE_PAL60|NIN_VID_FORCE_NTSC|NIN_VID_FORCE_MPAL,

	NIN_VID_PROG		= (1<<NIN_VID_INDEX_PROG),	//important to prevent blackscreens
	NIN_VID_PATCH_PAL50	= (1<<NIN_VID_INDEX_PATCH_PAL50), //different force behaviour
};

enum ninlanguage
{
	NIN_LAN_ENGLISH		= 0,
	NIN_LAN_GERMAN		= 1,
	NIN_LAN_FRENCH		= 2,
	NIN_LAN_SPANISH		= 3,
	NIN_LAN_ITALIAN		= 4,
	NIN_LAN_DUTCH		= 5,

	NIN_LAN_FIRST		= 0,
	NIN_LAN_LAST		= 6, 
/* Auto will use English for E/P region codes and 
   only other languages when these region codes are used: D/F/S/I/J  */

	NIN_LAN_AUTO		= -1, 
};

enum VideoModes
{
	GCVideoModeNone		= 0,
	GCVideoModePAL60	= 1,
	GCVideoModeNTSC		= 2,
	GCVideoModePROG		= 3,
};


//Mem0059 = 0, 0x04, 0x0080000
//Mem0123 = 1, 0x08, 0x0100000
//Mem0251 = 2, 0x10, 0x0200000
//Mem0507 = 3, 0x20, 0x0400000
//Mem1019 = 4, 0x40, 0x0800000
//Mem2043 = 5, 0x80, 0x1000000
#define MEM_CARD_MAX (5)
#define MEM_CARD_CODE(x) (1<<(x+2))
#define MEM_CARD_SIZE(x) (1<<(x+19))
#define MEM_CARD_BLOCKS(x) ((1<<(x+6))-5)

// bi2.bin region codes. (0x458)
enum BI2region_codes
{
	BI2_REGION_JAPAN	= 0,
	BI2_REGION_USA		= 1,
	BI2_REGION_PAL		= 2,
	BI2_REGION_SOUTH_KOREA	= 4,
};

/*
 * Video width option in use (the menu's Video Width, 40 to 120 = 640 + value - 40 pixels, 0 = auto).
 * A width the user chose always wins. Without one, Force Widescreen fills the screen: 600 + 88 = 688 pixels,
 * the widest picture that still starts on the Wii U (720 pixels gave a black screen on Super Mario Sunshine).
 * Without Force Widescreen the game keeps its own table (0 = auto). A picture narrower than 640 pixels is not possible:
 * the VI can only scale a picture up, so a 540 pixel width left the Wii U on a green screen (fork.17). The 4:3 window
 * comes from the Wii U Widescreen option turned off (ini AspectRatio = 2), which makes the Wii U center a 4:3 picture.
 */
#define NIN_FILL_VIDEO_SCALE (88)
/* Resident Evil 4 (game ID G4B*, any region). */
static inline int NinIsResidentEvil4(const NIN_CFG *cfg)
{
	return (cfg->GameID >> 8) == 0x473442;
}

/* Beyond Good & Evil (game ID GGE*, any region). */
static inline int NinIsBeyondGoodAndEvil(const NIN_CFG *cfg)
{
	return (cfg->GameID >> 8) == 0x474745;
}

/*
 * Resident Evil 4 and Beyond Good & Evil always count the Wii U Widescreen option as on, with no setting needed (the ini AspectRatio = 2 of a game is overridden). Resident Evil 4 fills the whole 16:9 screen. Its video width cannot change (it hangs, see
 * below), so the Wii U stretches the 4:3 picture sideways (as if the Wii U Widescreen option were on) and the vertical fill
 * below removes the bars above and below.
 */
static inline int NinWiiUWide(const NIN_CFG *cfg)
{
	return (cfg->Config & NIN_CFG_WIIU_WIDE) != 0 || NinIsResidentEvil4(cfg) || NinIsBeyondGoodAndEvil(cfg);
}

/* Metal Gear Solid: The Twin Snakes (game ID GGS*, any region): 448 line mode tables with a 16 line letterbox. */
static inline int NinIsMetalGearSolid(const NIN_CFG *cfg)
{
	return (cfg->GameID >> 8) == 0x474753;
}

/* The columns the video interface reads (CropRight in the game ini): 0 leaves the game as it is, else 624, 608 or 592 (CropRight.h).
 * Two bits of the Config word, so no field of NIN_CFG changes. */
static inline unsigned NinCropColumns(unsigned config)
{
	static const unsigned columns[4] = { 0, 624, 608, 592 };
	return columns[(config & NIN_CFG_CROP_MASK) >> NIN_CFG_BIT_CROP_LO];
}

static inline int NinWantsVerticalFill(const NIN_CFG *cfg)
{
	return (cfg->Config & NIN_CFG_FORCE_WIDE) != 0 || NinIsResidentEvil4(cfg) || NinIsMetalGearSolid(cfg);
}

/*
 * Render lines for a mode filled to 480 lines: a game that computes its copy scale as xfbHeight / efbHeight would copy
 * 481 lines out of 448 render lines, one past the frame buffer; 449 copy exactly 480.
 */
static inline unsigned short NinRenderLines(unsigned short efbHeight, unsigned short xfbHeight)
{
	return (efbHeight == 448 && xfbHeight == 480) ? 449 : efbHeight;
}

static inline signed char NinEffectiveVideoScale(const NIN_CFG *cfg)
{
	//Teconmoon: Resident Evil 4 (G4B, any region) hangs at start with any video width but its own (upstream issues 589 and 1176)
	if(NinIsResidentEvil4(cfg))
		return 0;
	if(cfg->VideoScale >= 40 && cfg->VideoScale <= 120)
		return cfg->VideoScale;
	return (cfg->Config & NIN_CFG_FORCE_WIDE) ? NIN_FILL_VIDEO_SCALE : 0;
}

/*
 * Vertical fill for Force Widescreen. A letterboxed video mode table (the picture is xfbHeight == viHeight lines,
 * fewer than 480, starting at line viYOrigin > 0, for example 448 lines from line 16) is changed to use all 480
 * lines. The game scales its EFB copy by xfbHeight / efbHeight, so the picture grows to the full height.
 * Tables that already use 480 lines or more (NTSC 480, PAL 528) and tables with another shape are left alone.
 * Returns 1 when the values were changed.
 */
static inline int NinFillVertical(unsigned short *xfbHeight, unsigned short *viYOrigin, unsigned short *viHeight)
{
	if(*viYOrigin == 0 || *viHeight >= 480 || *xfbHeight != *viHeight)
		return 0;
	*xfbHeight = 480;
	*viHeight = 480;
	*viYOrigin = 0;
	return 1;
}

#endif
