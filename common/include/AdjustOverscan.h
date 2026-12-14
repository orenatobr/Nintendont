#ifndef __ADJUST_OVERSCAN_H__
#define __ADJUST_OVERSCAN_H__

/*
 * The SDK function GXAdjustForOverscan(rmin, rmout, hor, ver) fills a video mode from another one and takes
 * `ver` lines off the top and the bottom: efbHeight - (2 * ver * efbHeight / xfbHeight), xfbHeight and viHeight
 * - 2 * ver, viYOrigin + ver. With ver = 16 a 480 line mode becomes the 448 line mode with a letterbox that
 * Tales of Symphonia shows in its log (efb 448, xfb 448, yorig 16, height 448, from tables of 480 lines).
 *
 * NinFindOverscanFuncs finds that function by its shape in an array of instruction words: a function (the words
 * between two blr) of 8 to 128 words, with a divwu, that stores with sth the fields at the offsets 4, 6, 8, 0xA,
 * 0xC, 0xE and 0x10 of a mode. A candidate needs at least minOffsets of the seven. Fills starts[] with the index of
 * the first word of each candidate (up to max) and returns how many were found (not capped). The words are the PPC
 * instruction values, which the ARM kernel reads in the PPC's (big endian) order.
 */
static inline unsigned NinFindOverscanFuncs(const volatile unsigned *w, unsigned count, unsigned *starts, unsigned max, unsigned minOffsets)
{
	unsigned i, start = 0, found = 0;
	for(i = 0; i < count; i++)
	{
		if(w[i] != 0x4E800020)	/* blr */
			continue;
		if(i > start + 8 && i - start <= 128)
		{
			unsigned k, mask = 0, hasDiv = 0, n = 0;
			for(k = start; k < i; k++)
			{
				unsigned x = w[k];
				if((x & 0xFC0007FE) == 0x7C000396)	/* divwu */
					hasDiv = 1;
				else if((x >> 26) == 44)		/* sth */
				{
					unsigned off = x & 0xFFFF;
					if(off == 4) mask |= 1; else if(off == 6) mask |= 2; else if(off == 8) mask |= 4;
					else if(off == 0xA) mask |= 8; else if(off == 0xC) mask |= 16; else if(off == 0xE) mask |= 32;
					else if(off == 0x10) mask |= 64;
				}
			}
			for(k = 0; k < 7; k++)
				n += (mask >> k) & 1;
			if(hasDiv && n >= minOffsets)
			{
				if(found < max)
					starts[found] = start;
				found++;
			}
		}
		start = i + 1;
	}
	return found;
}

/*
 * Setting ver to 0 also grows the render height (efbHeight) of the mode from 448 to 480 lines. Games that draw a
 * fixed 448 lines then leave a black line at the bottom (Baten Kaitos), and games that size a heap for 448 lines run
 * out of memory. For these the render height stays as the game asks and only the video output gets its lines back
 * (kernel/asm/VIOverscanKeepHook.S): the game copies its 448 lines to a 480 line frame buffer with the copy scale
 * it computes from xfbHeight / efbHeight. titleId is the game ID without its region letter.
 */
static inline int NinKeepRenderHeight(unsigned titleId)
{
	return titleId == 0x474B42	/* GKB Baten Kaitos: Eternal Wings and the Lost Ocean */
		|| titleId == 0x474B34	/* GK4 Baten Kaitos Origins */
		|| titleId == 0x474842	/* GHB The Hobbit: freezes on its first credits screen; the render height as a cause is a hypothesis */
		|| titleId == 0x474D38;	/* GM8 Metroid Prime: draws 448 lines */
}

/*
 * Final Fantasy Crystal Chronicles (GCC) gets no GXAdjustForOverscan hook at all: it keeps the mode its own call builds
 * (ver 16, 448 lines, as on the last build before fork.15). Since fork.15 it was black on a console, with ver 0 and with
 * the keep hook (kernel/asm/VIOverscanKeepHook.S, 6.529: XFB 480 lines, render 449, video 480). Its heap of 0xD6000
 * bytes does hold the keep hook sizes (0xD2500), so the heap is not the cause shown by the 6.529 log.
 */
static inline int NinSkipOverscanHook(unsigned titleId)
{
	return titleId == 0x474343;	/* GCC Final Fantasy Crystal Chronicles */
}

#endif
