/* Host test of common/include/MemCardChoice.h: when a game gets its own memory card instead of the shared one. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "MemCardChoice.h"

static unsigned char dir[0x2000], bat[0x2000];

static void be16(unsigned char *p, unsigned v)
{
	p[0] = v >> 8;
	p[1] = v & 0xFF;
}

int main(void)
{
	memset(dir, 0xFF, sizeof(dir));
	memcpy(dir, "G8ME01", 6);
	memcpy(dir + 64, "GITE01", 6);
	memset(bat, 0, sizeof(bat));
	be16(bat + 6, 3); /* free blocks */

	assert(NinCardHasGame(dir, (const unsigned char *)"G8ME"));
	assert(NinCardHasGame(dir, (const unsigned char *)"GITE"));
	assert(!NinCardHasGame(dir, (const unsigned char *)"GXPE"));
	assert(NinCardFreeBlocks(bat) == 3);

	/* a game with its save on the shared card stays there, whatever the space */
	assert(!NinUseOwnCard("G8ME", 1, 0, 3));
	/* no save there and the shared card nearly full: its own card */
	assert(NinUseOwnCard("GPOE", 0, 0, 3));
	/* room on the shared card: stays there */
	assert(!NinUseOwnCard("GPOE", 0, 0, 120));
	/* a card of its own made before is used again, also after room frees up */
	assert(NinUseOwnCard("GPOE", 0, 1, 120));
	/* Sphinx and the Cursed Mummy always gets its own card */
	assert(NinUseOwnCard("GXPE", 0, 0, 200));

	/* the newer copy of a block pair is the one with the higher update counter */
	unsigned char a[0x2000] = {0}, b[0x2000] = {0};
	be16(a + 4, 7);
	be16(b + 4, 8);
	assert(NinNewerCopy(a, b, 4) == b);
	be16(a + 4, 9);
	assert(NinNewerCopy(a, b, 4) == a);

	puts("memcard choice: ok");
	return 0;
}
