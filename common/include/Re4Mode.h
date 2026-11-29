#ifndef __RE4_MODE_H__
#define __RE4_MODE_H__

/*
 * Resident Evil 4 (G4B*) picks its video mode with a call that passes the size, `li r3,512` or `li r3,640` followed by
 * `li r4,448` (11 sites in the Scan448 log of the USA DOL). The mode with 512 by 448 has a letterbox (448 of 480 lines)
 * and a narrower picture. Changing the call to 640 by 480 makes the game pick its own standard 640 by 480 table, so the
 * game sizes its frame buffers for 480 lines itself. Filling the 448 line table to 480 lines instead hangs the game
 * (fork.42 log). The words are PPC (big endian) values, which the ARM kernel reads.
 * Returns how many calls were changed.
 */
#define RE4_LI_R3_512	0x38600200u
#define RE4_LI_R3_640	0x38600280u
#define RE4_LI_R4_448	0x388001C0u
#define RE4_LI_R4_480	0x388001E0u

static inline unsigned NinPatchRe4Mode(volatile unsigned *w, unsigned count)
{
	unsigned i, changed = 0;
	for(i = 1; i < count; i++)
	{
		if(w[i] == RE4_LI_R4_448 && (w[i - 1] == RE4_LI_R3_512 || w[i - 1] == RE4_LI_R3_640))
		{
			w[i - 1] = RE4_LI_R3_640;
			w[i] = RE4_LI_R4_480;
			changed++;
		}
	}
	return changed;
}

#endif
