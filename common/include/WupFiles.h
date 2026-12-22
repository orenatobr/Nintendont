#ifndef __WUP_FILES_H__
#define __WUP_FILES_H__

#include <stdio.h>
#include "WupCodesDir.h"

/*
 * Teconmoon: files a Wii U Virtual Console package (WUP) carries next to game.iso, so a game needs nothing copied to the card.
 * They sit in the same folders as on the card, relative to the root of the virtual disc:
 *
 *   teconmoon/<id4>.ini        settings of the game (see GameSettings.h), under the card's file of the same name
 *   teconmoon/<id3>_.ini       the family of the game, any region, under the card's family file
 *   codes/<id6>.gct            the Gecko file of the game
 *   codes/<id6>.static.gct     constant writes applied when the game loads (see StaticGct.h)
 *
 * The loader copies the two codes files to NIN_WUP_CODES_DIR on the card at every start, so a changed package never meets a stale copy,
 * and a file of the user in /codes/ wins over the package's.
 */

/* The names are filled in from the first 6 characters of the disc header (game id and maker code). 0 when they are not letters or digits. */
static inline int NinWupName(char *out, unsigned size, const char *kind, const char *header)
{
	unsigned i;
	for(i = 0; i < 6; i++)
		if(!((header[i] >= '0' && header[i] <= '9') || (header[i] >= 'A' && header[i] <= 'Z') || (header[i] >= 'a' && header[i] <= 'z')))
			return 0;
	if(kind[0] == 'i')		/* ini of the game id: id4 */
		return snprintf(out, size, "teconmoon/%.4s.ini", header) < (int)size;
	if(kind[0] == 'f')		/* family ini: id3 and an underscore */
		return snprintf(out, size, "teconmoon/%.3s_.ini", header) < (int)size;
	if(kind[0] == 'g')		/* gecko file */
		return snprintf(out, size, "codes/%.6s.gct", header) < (int)size;
	if(kind[0] == 's')		/* static gecko file */
		return snprintf(out, size, "codes/%.6s.static.gct", header) < (int)size;
	return 0;
}

/* Where the loader puts the copy of a codes file of the package on the card ("gct" or "static.gct") and, for the Gecko file, what the kernel is told. */
static inline int NinWupCardPath(char *out, unsigned size, const char *header, const char *ext)
{
	return snprintf(out, size, NIN_WUP_CODES_DIR "/%.6s.%s", header, ext) < (int)size;
}

/* The package's Gecko file is used unless the user has one of their own in /codes/ (the kernel looks there before it). */
static inline int NinWupUseGct(int packageHasGct, int cardHasOwnGct)
{
	return packageHasGct && !cardHasOwnGct;
}

#endif
