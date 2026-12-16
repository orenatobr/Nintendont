/*
 * Host test for the per-game ini parser (loader/source/GameSettings.c).
 * Run: scripts/test_gamesettings.sh
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "GameSettings.h"
#include "GamePatch.h"

static int parse(const char *text, signed char out[GS_COUNT])
{
	char buf[512];
	strncpy(buf, text, sizeof(buf) - 1);
	buf[sizeof(buf) - 1] = 0;
	return GameSettingsParse(buf, out);
}

int main(void)
{
	signed char s[GS_COUNT];
	/* XfbScan switches the experimental bar scan on or off for this game; missing means leave it */
	assert(parse("[Teconmoon]\nXfbScan = True\n", s) == 1 && s[GS_XFB_SCAN] == 1);
	assert(parse("XfbScan = False\n", s) == 1 && s[GS_XFB_SCAN] == 0);
	assert(parse("wideScreenHack = True\n", s) == 1 && s[GS_XFB_SCAN] == -1);
	/* the existing keys keep working next to it */
	assert(parse("wideScreenHack = True\nVideoScale = 88\nXfbScan = 1\n", s) == 3);
	assert(s[GS_FORCE_WIDE] == 1 && s[GS_VIDEO_SCALE] == 88 && s[GS_XFB_SCAN] == 1);
	/* Sharp switches the sharp vertical filter on or off for this game; missing means leave it */
	assert(parse("[Teconmoon]\nSharp = True\n", s) == 1 && s[GS_SHARP] == 1);
	assert(parse("Sharp = False\n", s) == 1 && s[GS_SHARP] == 0);
	assert(parse("XfbScan = True\n", s) == 1 && s[GS_SHARP] == -1);
	/* BtProbe switches the experimental Bluetooth inquiry on or off for this game; missing means leave it */
	assert(parse("BtProbe = True\n", s) == 1 && s[GS_BT_PROBE] == 1);
	assert(parse("BtProbe = False\n", s) == 1 && s[GS_BT_PROBE] == 0);
	assert(parse("KeepHeight = True\n", s) == 1 && s[GS_KEEP_HEIGHT] == 1 && s[GS_BT_PROBE] == -1);
	assert(parse("KeepHeight = False\n", s) == 1 && s[GS_KEEP_HEIGHT] == 0);
	assert(parse("NoOverscanHook = True\n", s) == 1 && s[GS_NO_OVERSCAN_HOOK] == 1);
	assert(parse("RuntimeFill = True\n", s) == 1 && s[GS_RUNTIME_FILL] == 1 && s[GS_KEEP_HEIGHT] == -1);
	assert(parse("RuntimeFill = Window\n", s) == 0 && s[GS_RUNTIME_FILL] == -1);	/* the experiments are gone */
	assert(parse("GamePatch = Sunshine480\n", s) == 1 && s[GS_GAME_PATCH] == NIN_GP_SUNSHINE480);
	assert(parse("GamePatch = SphinxCard, sphinxmode\n", s) == 1 && s[GS_GAME_PATCH] == (NIN_GP_SPHINXCARD | NIN_GP_SPHINXMODE));
	assert(parse("GamePatch = Re4Mode|BgeMode EwViewport\n", s) == 1 && s[GS_GAME_PATCH] == (NIN_GP_RE4MODE | NIN_GP_BGEMODE | NIN_GP_EWVIEWPORT));
	assert(parse("GamePatch = PsoCalendar,Unknown\n", s) == 1 && s[GS_GAME_PATCH] == NIN_GP_PSOCALENDAR);
	assert(parse("GamePatch = None\n", s) == 1 && s[GS_GAME_PATCH] == 0);
	assert(parse("GamePatch = Unknown\n", s) == 0 && s[GS_GAME_PATCH] == -1);
	assert(parse("FillRender = True\n", s) == 1 && s[GS_FILL_RENDER] == 1);
	assert(parse("RuntimeFill = False\n", s) == 1 && s[GS_RUNTIME_FILL] == 0);
	assert(parse("CropRight = 608\n", s) == 1 && s[GS_CROP_RIGHT] == 2);
	assert(parse("CropRight = 624\n", s) == 1 && s[GS_CROP_RIGHT] == 1);
	assert(parse("CropRight = 592\n", s) == 1 && s[GS_CROP_RIGHT] == 3);
	assert(parse("CropRight = 0\n", s) == 1 && s[GS_CROP_RIGHT] == 0);
	assert(parse("CropRight = 500\n", s) == 0 && s[GS_CROP_RIGHT] == -1);
	/* the ini of a game id goes over the ini of its family: what it mentions wins, what it does not comes from the family */
	{
		signed char fam[GS_COUNT], id[GS_COUNT];
		assert(parse("KeepHeight = True\nSharp = False\n", fam) == 2);
		assert(parse("Sharp = True\nProgressiveScan = False\n", id) == 2);
		assert(GameSettingsMerge(id, fam) == 3);
		assert(id[GS_SHARP] == 1 && id[GS_KEEP_HEIGHT] == 1 && id[GS_FORCE_PROG] == 0 && id[GS_XFB_SCAN] == -1);
		assert(parse("", id) == 0);
		assert(GameSettingsMerge(id, fam) == 2 && id[GS_KEEP_HEIGHT] == 1 && id[GS_SHARP] == 0);
	}
	assert(parse("Sharp = False\n", s) == 1 && s[GS_BT_PROBE] == -1);
	/* VideoScale = 0 or Auto is a mentioned value (0), so it can undo a width set in the menu; 39 and 121 are not */
	assert(parse("VideoScale = 0\n", s) == 1 && s[GS_VIDEO_SCALE] == 0);
	assert(parse("VideoScale = Auto\n", s) == 1 && s[GS_VIDEO_SCALE] == 0);
	assert(parse("VideoScale = 39\n", s) == 0 && s[GS_VIDEO_SCALE] == -1);
	assert(parse("VideoScale = 121\n", s) == 0 && s[GS_VIDEO_SCALE] == -1);
	assert(parse("VideoScale = 40\n", s) == 1 && s[GS_VIDEO_SCALE] == 40);
	puts("test_gamesettings: OK");
	return 0;
}
