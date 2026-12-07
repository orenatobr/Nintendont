#ifndef __SPHINX_CARD_H__
#define __SPHINX_CARD_H__

/*
 * Sphinx and the Cursed Mummy: the memory card dialog (not enough space) has a "Manage Memory Card" button. It asks for
 * the card screen of the GameCube menu (state OPSTATE_GOTO_IPL_START, then OSResetSystem with forceMenu). Nintendont has
 * no GameCube menu and the game ends on a green screen. The button now does what Retry does: unmount and check again.
 *
 * Button dispatch of the dialog (GXPE78 0x8023DE0C, r9 = button bit): 0x20000000 is Manage, 0x80000000 is Retry.
 */

/* Patches the dispatch in an array of instruction words. Returns the number of places changed. */
static inline unsigned NinSphinxCard(volatile unsigned *w, unsigned count)
{
	static const unsigned code[] = {
		0x3C002000, 0x7C090000, 0x418200FC, 0x7C090040, 0x41810014, 0x3C001000, 0x7C090000, 0x418200F4,
		0x48000270, 0x3C004000, 0x7C090000, 0x41820014, 0x3C008000, 0x7C090000, 0x4182008C, 0x48000254,
	};
	const unsigned n = sizeof(code) / sizeof(code[0]);
	unsigned i, k, found = 0;
	for(i = 0; i + n <= count; i++)
	{
		for(k = 0; k < n && w[i + k] == code[k]; k++)
			;
		if(k == n)
		{
			w[i + 2] = 0x418200BC;	/* beq Retry */
			found++;
		}
	}
	return found;
}

#endif
