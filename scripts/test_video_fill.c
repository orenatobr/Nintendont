/*
 * Host test for NinEffectiveVideoScale (common/include/CommonConfig.h).
 * Run: scripts/test_video_fill.sh
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "CommonConfig.h"

static signed char scale_for(signed char scale, unsigned int config)
{
	NIN_CFG cfg;
	memset(&cfg, 0, sizeof(cfg));
	cfg.VideoScale = scale;
	cfg.Config = config;
	return NinEffectiveVideoScale(&cfg);
}

int main(void)
{
	/* 4:3 window: Force Widescreen off and no width chosen leaves the game's own table alone (0 = auto) */
	assert(scale_for(0, 0) == 0);
	/* Force Widescreen on and no width chosen fills the screen: 600 + 88 = 688 pixels */
	assert(scale_for(0, NIN_CFG_FORCE_WIDE) == NIN_FILL_VIDEO_SCALE);
	assert(NIN_FILL_VIDEO_SCALE + 600 == 688);
	/* the 4:3 window: a width of 640 (scale 40) is kept as chosen with Force Widescreen off, and fills nothing more */
	assert(scale_for(40, 0) == 40);
	assert(scale_for(40, 0) + 600 == 640);
	/* a width the user chose always wins, with or without Force Widescreen */
	assert(scale_for(100, 0) == 100);
	assert(scale_for(100, NIN_CFG_FORCE_WIDE) == 100);
	assert(scale_for(40, NIN_CFG_FORCE_WIDE) == 40);
	assert(scale_for(120, 0) == 120);
	/* values outside 40..120 are not a chosen width */
	assert(scale_for(39, 0) == 0);
	assert(scale_for(121, 0) == 0);
	assert(scale_for(-5, NIN_CFG_FORCE_WIDE) == NIN_FILL_VIDEO_SCALE);
	assert(scale_for(39, NIN_CFG_FORCE_WIDE) == NIN_FILL_VIDEO_SCALE);
	/* other option bits do not matter */
	assert(scale_for(0, NIN_CFG_FORCE_PROG) == 0);
	/* the VI only scales up: with Wii U Widescreen on and no width chosen, the width stays auto (never under 640) */
	assert(scale_for(0, NIN_CFG_WIIU_WIDE) == 0);
	assert(scale_for(0, NIN_CFG_WIIU_WIDE | NIN_CFG_FORCE_WIDE) == NIN_FILL_VIDEO_SCALE);
	assert(scale_for(40, NIN_CFG_WIIU_WIDE) == 40);
	/* vertical: a letterboxed table (448 lines starting at line 16) is stretched to all 480 lines */
	{
		unsigned short xfb = 448, yorig = 16, vh = 448;
		assert(NinFillVertical(&xfb, &yorig, &vh) == 1);
		assert(xfb == 480 && yorig == 0 && vh == 480);
	}
	/* a table that already uses all 480 lines is left alone */
	{
		unsigned short xfb = 480, yorig = 0, vh = 480;
		assert(NinFillVertical(&xfb, &yorig, &vh) == 0);
		assert(xfb == 480 && yorig == 0 && vh == 480);
	}
	/* PAL 528 lines, tall tables and tables whose xfb differs from the VI height are left alone */
	{
		unsigned short xfb = 528, yorig = 23, vh = 528;
		assert(NinFillVertical(&xfb, &yorig, &vh) == 0);
		xfb = 240; yorig = 8; vh = 480;
		assert(NinFillVertical(&xfb, &yorig, &vh) == 0);
		assert(xfb == 240 && yorig == 8 && vh == 480);
	}
	/* OwnVideoWidth (Resident Evil 4, the ini of every region) hangs at start with any width but its own (upstream issues 589 and 1176) */
	{
		NIN_CFG cfg;
		memset(&cfg, 0, sizeof(cfg));
		cfg.VideoMode = NIN_VID_OWN_WIDTH;
		cfg.VideoScale = 88;
		assert(NinEffectiveVideoScale(&cfg) == 0);
		cfg.Config = NIN_CFG_FORCE_WIDE;
		assert(NinEffectiveVideoScale(&cfg) == 0);
		cfg.VideoMode = 0; /* Sunshine keeps its width */
		assert(NinEffectiveVideoScale(&cfg) == 88);
	}
	/* the ini keys ForceWiiUWide and VerticalFill (Resident Evil 4 has both, Beyond Good & Evil the first, Metal Gear Solid the second); other games need the options */
	{
		NIN_CFG cfg;
		memset(&cfg, 0, sizeof(cfg));
		cfg.VideoMode = NIN_VID_FORCE_WIIU_WIDE | NIN_VID_VERTICAL_FILL | NIN_VID_OWN_WIDTH;
		assert(NinWiiUWide(&cfg) && NinWantsVerticalFill(&cfg));
		cfg.VideoMode = 0;
		assert(!NinWiiUWide(&cfg) && !NinWantsVerticalFill(&cfg));
		cfg.VideoMode = NIN_VID_FORCE_WIIU_WIDE; /* Beyond Good & Evil: Wii U Widescreen always on, no vertical table fill */
		assert(NinWiiUWide(&cfg) && !NinWantsVerticalFill(&cfg));
		cfg.VideoMode = 0;
		cfg.Config = NIN_CFG_WIIU_WIDE;
		assert(NinWiiUWide(&cfg) && !NinWantsVerticalFill(&cfg));
		cfg.Config = NIN_CFG_FORCE_WIDE;
		assert(!NinWiiUWide(&cfg) && NinWantsVerticalFill(&cfg));
		/* Metal Gear Solid: The Twin Snakes has a 448 line letterbox table and gets the vertical fill without Force Widescreen */
		cfg.Config = 0;
		cfg.VideoMode = NIN_VID_VERTICAL_FILL;
		assert(NinWantsVerticalFill(&cfg) && !NinWiiUWide(&cfg));
		/* the video mode of the video setting is untouched by these bits */
		cfg.VideoMode |= NIN_VID_FORCE | NIN_VID_PROG;
		assert((cfg.VideoMode & NIN_VID_MASK) == NIN_VID_FORCE && (cfg.VideoMode & NIN_VID_FORCE_MASK) == 0);
		/* 448 render lines on 480 would make a game copy 481 lines: 449 copy 480 */
		assert(NinRenderLines(448, 480) == 449);
		assert(NinRenderLines(448, 448) == 448);
		assert(NinRenderLines(480, 480) == 480);
	}
	puts("test_video_fill: OK");
	return 0;
}
