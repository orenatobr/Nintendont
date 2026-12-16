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
#include "GamePatch.h"

static int read_one(const char *path, signed char out[GS_COUNT])
{
	char text[8192];
	FILE *f = fopen(path, "rb");
	if (!f)
		return -1;
	size_t n = fread(text, 1, sizeof(text) - 1, f);
	fclose(f);
	text[n] = 0;
	return GameSettingsParse(text, out);
}

/* the settings of a game id as the loader reads them: teconmoon/<id4>.ini over teconmoon/<id3>_.ini */
static int load(const char *id, signed char out[GS_COUNT])
{
	char path[64];
	signed char fam[GS_COUNT];
	snprintf(path, sizeof(path), "teconmoon/%c%c%c_.ini", id[0], id[1], id[2]);
	int nFam = read_one(path, fam);
	snprintf(path, sizeof(path), "teconmoon/%s.ini", id);
	int nId = read_one(path, out);
	if (nFam < 0 && nId < 0)
	{
		fprintf(stderr, "no ini for %s\n", id);
		exit(1);
	}
	if (nId < 0)
		for (int i = 0; i < GS_COUNT; i++)
			out[i] = -1;
	if (nFam >= 0)
		return GameSettingsMerge(out, fam);
	return nId;
}

int main(void)
{
	signed char s[GS_COUNT];
	/* the games that keep their render height (the old NinKeepRenderHeight list): Baten Kaitos, Baten Kaitos Origins, Metroid Prime, The
	   Hobbit, in every region (the ids of the US, PAL and Japanese discs) */
	const char *keep[] = { "GKBE", "GKBP", "GKBJ", "GK4E", "GK4P", "GK4J", "GM8E", "GM8P", "GM8J", "GHBE", "GHBP", "GHBJ" };
	for (unsigned i = 0; i < sizeof(keep) / sizeof(keep[0]); i++)
	{
		assert(load(keep[i], s) > 0);
		assert(s[GS_KEEP_HEIGHT] == 1);
		assert(s[GS_NO_OVERSCAN_HOOK] != 1);
	}
	/* Crystal Chronicles (US): the keep hook with the bigger heap of /codes/GCCE01.static.gct; the other regions keep the overscan call alone */
	assert(load("GCCE", s) > 0 && s[GS_NO_OVERSCAN_HOOK] == 0 && s[GS_KEEP_HEIGHT] == 1);
	assert(load("GCCP", s) > 0 && s[GS_NO_OVERSCAN_HOOK] == 1);
	/* Wario World: no runtime fill (it kills the game on its progressive scan question) and the default video width of 688 */
	assert(load("GWWE", s) > 0 && s[GS_RUNTIME_FILL] != 1 && s[GS_VIDEO_SCALE] == -1);
	/* Code Veronica X: the video interface reads 608 columns (index 2) */
	assert(load("GCDE", s) > 0 && s[GS_CROP_RIGHT] == 2);
	assert(load("GCDP", s) > 0 && s[GS_CROP_RIGHT] == 2);
	/* Sphinx: no sharp filter (it darkens the picture) */
	assert(load("GXPE", s) > 0 && s[GS_SHARP] == 0);
	assert(load("GXPP", s) > 0 && s[GS_SHARP] == 0);
	/* Star Fox Assault: no 480p rewrite (it flickers) */
	assert(load("GF7E", s) > 0 && s[GS_FORCE_PROG] == 0);
	/* Star Fox Assault: 448 line render in a 480 line frame, the keep hook fills the bars */
	assert(load("GF7E", s) > 0 && s[GS_KEEP_HEIGHT] != 1 && s[GS_RUNTIME_FILL] == 1);
	puts("test_game_inis: ok");
	/* the code patches that used to run for a list of title ids (NIN_GP_*): every region through the family ini */
	{
		static const struct { const char *id; int bits; } gp[] = {
			{ "GMSE", NIN_GP_SUNSHINE480 }, { "GMSP", NIN_GP_SUNSHINE480 }, { "GMSJ", NIN_GP_SUNSHINE480 },
			{ "G4BE", NIN_GP_RE4MODE }, { "G4BP", NIN_GP_RE4MODE },
			{ "GPOE", NIN_GP_PSOCALENDAR }, { "GPOP", NIN_GP_PSOCALENDAR },
			{ "GXPE", NIN_GP_SPHINXCARD | NIN_GP_SPHINXMODE }, { "GXPP", NIN_GP_SPHINXCARD | NIN_GP_SPHINXMODE },
			{ "GEWE", NIN_GP_EWVIEWPORT }, { "GEWP", NIN_GP_EWVIEWPORT },
			{ "GGEE", NIN_GP_BGEMODE }, { "GGEP", NIN_GP_BGEMODE },
		};
		unsigned k;
		for (k = 0; k < sizeof(gp) / sizeof(gp[0]); k++)
		{
			load(gp[k].id, s);
			assert(s[GS_GAME_PATCH] == gp[k].bits);
		}
		assert(load("GGSE", s) > 0 && s[GS_FILL_RENDER] == 1 && s[GS_VERTICAL_FILL] == 1 && s[GS_FORCE_WIIU_WIDE] == -1);
		assert(load("GGSP", s) > 0 && s[GS_FILL_RENDER] == 1 && s[GS_VERTICAL_FILL] == 1);
		/* Resident Evil 4: Wii U Widescreen always on, vertical fill, its own video width (every region) */
		assert(load("G4BE", s) > 0 && s[GS_FORCE_WIIU_WIDE] == 1 && s[GS_VERTICAL_FILL] == 1 && s[GS_OWN_WIDTH] == 1);
		assert(load("G4BJ", s) > 0 && s[GS_FORCE_WIIU_WIDE] == 1 && s[GS_VERTICAL_FILL] == 1 && s[GS_OWN_WIDTH] == 1);
		/* Beyond Good & Evil: Wii U Widescreen always on, no vertical fill */
		assert(load("GGEE", s) > 0 && s[GS_FORCE_WIIU_WIDE] == 1 && s[GS_VERTICAL_FILL] == -1);
		/* a game that needs none of them has none */
		assert(load("GWWE", s) > 0 && s[GS_GAME_PATCH] == -1);
	}
	return 0;
}
