/* Host test of common/include/CheatRevision.h: which cheat files an automatic load may use on a disc of a revision above 0. */
#include <assert.h>
#include <stdio.h>
#include "CheatRevision.h"

int main(void)
{
	/* the first 16 bytes of the card's files: Metroid Prime (made for revision 0) writes at once, Phantasy Star Online
	   checks the game code before it writes (a Gecko conditional) */
	const unsigned metroid[4] = { 0x00D0C0DE, 0x00D0C0DE, 0xC237D530, 0x00000005 };
	const unsigned pso[4] = { 0x00D0C0DE, 0x00D0C0DE, 0x203D684C, 0xFC200818 };
	const unsigned notGct[4] = { 0x12345678, 0x00D0C0DE, 0x203D684C, 0xFC200818 };

	assert(!NinGctGuarded(metroid, 4));
	assert(NinGctGuarded(pso, 4));
	assert(!NinGctGuarded(pso, 2));
	assert(!NinGctGuarded(notGct, 4));

	/* only the games whose card file is known to be of another revision are guarded: Metroid Prime */
	assert(NinGuardsRevision(0x474D38));
	assert(!NinGuardsRevision(0x474541));

	puts("cheat revision: ok");
	return 0;
}
