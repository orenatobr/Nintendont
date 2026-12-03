/* Host test: teconmoon/GITE.ini (the settings of Geist for the card) is read as widescreen by the parser of the loader. */
#include <assert.h>
#include <stdio.h>
#include "GameSettings.h"

int main(void)
{
	static char text[4096];
	FILE *f = fopen("teconmoon/GITE.ini", "rb");
	assert(f);
	size_t n = fread(text, 1, sizeof(text) - 1, f);
	fclose(f);
	text[n] = 0;
	signed char set[GS_COUNT];
	assert(GameSettingsParse(text, set) == 4);
	assert(set[GS_WIIU_WIDE] == 1 && set[GS_FORCE_WIDE] == 1 && set[GS_FORCE_PROG] == 1 && set[GS_DEFLICKER] == 1);
	puts("geist ini: ok");
	return 0;
}
