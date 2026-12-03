#ifndef __MEMCARD_CHOICE_H__
#define __MEMCARD_CHOICE_H__

/*
 * With one memory card for all games (/saves/ninmem.raw) a full card leaves a game without saves. A game with no save on
 * the shared card gets a card of its own (/saves/<id4>.raw) when the shared one is nearly full, when it already has
 * its own card, or when it is Sphinx and the Cursed Mummy, which crashed in its memory card screen with the shared card.
 * A game with a save on the shared card stays on it. Memory card words are big endian.
 */
#define NIN_CARD_LOW_BLOCKS 64

/* the copy of a directory (update counter at 0x1FFA) or block table (at 4) with the higher update counter */
static inline const unsigned char *NinNewerCopy(const unsigned char *a, const unsigned char *b, unsigned counterAt)
{
	unsigned ca = (a[counterAt] << 8) | a[counterAt + 1], cb = (b[counterAt] << 8) | b[counterAt + 1];
	return cb > ca ? b : a;
}

/* whether a file of the game (4 character id) is in the directory block: 127 entries of 64 bytes that start with the id */
static inline int NinCardHasGame(const unsigned char *dir, const unsigned char *id4)
{
	unsigned i;
	for(i = 0; i < 127; i++)
	{
		const unsigned char *e = dir + i * 64;
		if(e[0] == id4[0] && e[1] == id4[1] && e[2] == id4[2] && e[3] == id4[3])
			return 1;
	}
	return 0;
}

static inline unsigned NinCardFreeBlocks(const unsigned char *bat)
{
	return (bat[6] << 8) | bat[7];
}

static inline int NinUseOwnCard(const char *id4, int sharedHasGame, int ownExists, unsigned sharedFree)
{
	if(sharedHasGame)
		return 0;
	if(id4[0] == 'G' && id4[1] == 'X' && id4[2] == 'P')	/* Sphinx and the Cursed Mummy */
		return 1;
	return ownExists || sharedFree < NIN_CARD_LOW_BLOCKS;
}

#endif
