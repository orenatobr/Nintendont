#ifndef __CHEAT_REVISION_H__
#define __CHEAT_REVISION_H__

/*
 * Gecko codes are written for one revision of a disc, and the file name /codes/<id6>.gct does not say which. A WUP loads
 * it without Cheats ticked, so on a disc of a revision above 0 the plain name is used only when the file guards itself: its
 * first code is a Gecko conditional (type 2x), which checks the game code before it writes. A file named for the revision,
 * /codes/<id6>r<revision>.gct (the naming of Dolphin), is always used. Metroid Prime 1.02 black screened with the file of
 * 1.00, which wrote into the middle of its functions.
 */
static inline int NinGctGuarded(const unsigned *words, unsigned count)
{
	return count >= 4 && words[0] == 0x00D0C0DE && words[1] == 0x00D0C0DE && (words[2] >> 28) == 2;
}

#endif
