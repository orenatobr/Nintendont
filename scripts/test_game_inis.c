/*
 * Host test of the game ini files shipped in teconmoon/: the settings that games used to get from lists of title ids in C
 * (NinKeepRenderHeight, NinSkipOverscanHook, NinRuntimeFill, NinPanWidth, NinSharpAllowed) are keys of their ini now, so a ini that
 * loses its key would bring the old bug back (a black bar, a dark picture, a black screen). Run with the repo root as the directory.
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "GameSettings.h"

static int load(const char *id, signed char out[GS_COUNT])
{
	char path[64], text[8192];
	snprintf(path, sizeof(path), "teconmoon/%s.ini", id);
	FILE *f = fopen(path, "rb");
	if (!f)
	{
		fprintf(stderr, "missing %s\n", path);
		exit(1);
	}
	size_t n = fread(text, 1, sizeof(text) - 1, f);
	fclose(f);
	text[n] = 0;
	return GameSettingsParse(text, out);
}

int main(void)
{
	signed char s[GS_COUNT];
	/* the games that keep their render height: Baten Kaitos, Baten Kaitos Origins, Metroid Prime, The Hobbit (all US) */
	const char *keep[] = { "GKBE", "GK4E", "GM8E", "GHBE" };
	for (unsigned i = 0; i < sizeof(keep) / sizeof(keep[0]); i++)
	{
		assert(load(keep[i], s) > 0);
		assert(s[GS_KEEP_HEIGHT] == 1);
		assert(s[GS_NO_OVERSCAN_HOOK] != 1);
	}
	/* Crystal Chronicles leaves the overscan call alone (it goes black with the keep hook) */
	assert(load("GCCE", s) > 0 && s[GS_NO_OVERSCAN_HOOK] == 1 && s[GS_KEEP_HEIGHT] != 1);
	/* Wario World: runtime filled 448 line mode, and the video width of the game (688 kills it on its progressive scan question) */
	assert(load("GWWE", s) > 0 && s[GS_RUNTIME_FILL] == 1 && s[GS_VIDEO_SCALE] == 0);
	/* Code Veronica X: the video interface reads 608 columns (index 2) */
	assert(load("GCDE", s) > 0 && s[GS_CROP_RIGHT] == 2);
	/* Sphinx: no sharp filter (it darkens the picture) */
	assert(load("GXPE", s) > 0 && s[GS_SHARP] == 0);
	/* Star Fox Assault: no 480p rewrite (it flickers) */
	assert(load("GF7E", s) > 0 && s[GS_FORCE_PROG] == 0);
	puts("test_game_inis: ok");
	return 0;
}
