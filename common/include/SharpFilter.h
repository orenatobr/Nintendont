#ifndef __SHARP_FILTER_H__
#define __SHARP_FILTER_H__

/*
 * The vertical filter of the copy from the render buffer to the frame buffer (GXSetCopyFilter) blurs the picture:
 * the video mode tables of the games hold {8,8,10,12,10,8,8} (deflicker on, 7 lines) or {0,0,21,22,21,0,0} (deflicker "off",
 * still 3 lines). The weights are in 1/64 and each one has 6 bits, so 64 for the middle line does not fit; {0,0,1,62,1,0,0}
 * is the sharpest set that keeps the sum at 64 (nothing gets darker).
 *
 * Layout of a GXRModeObj: tv mode (4), fbWidth, efbHeight, xfbHeight, viXOrigin, viYOrigin, viWidth, viHeight (2 each),
 * xfbMode (4), field_rendering (1) at 0x18, aa (1) at 0x19, sample_pattern (24), vfilter (7) at 0x32.
 * Modes with aa on use their filter to blend the samples and are left as they are. So are the interlaced modes (the low two bits of the tv mode are 0,
 * 1 is a double strike and 2 a progressive one): there the deflicker filter hides the twitter of the lines, and without it every other line of the picture
 * shows (found on a console with 6.525, Code Veronica, whose game runs in 480i).
 */
#define NIN_VFILTER_OFFSET	(0x32)
#define NIN_VFILTER_AA		(0x19)

/*
 * Sphinx and the Cursed Mummy (GXPE, title 0x475850) goes dark with the sharp filter: its render mode is copied with
 * GXSetCopyFilter(vf TRUE) from the table (0x80248C98, the copy filter reads the table's vfilter at +0x32), and the
 * picture drops to video black (XFB scan luma 0x10 to 0x12 across the whole width, console 6.529). Not proven whether the
 * hardware reads the 6 bit taps as signed (62 = -2, {1,-2,1} would sum to 0). So the game keeps its filter.
 */
#define NIN_SHARP_OFF_TITLE	(0x475850u)

/* Returns 0 for the titles where the sharp filter must stay off, whatever the card setting says. */
static inline unsigned NinSharpAllowed(unsigned titleId)
{
	return titleId != NIN_SHARP_OFF_TITLE;
}

/* Sets the sharp filter in a video mode table when it holds one of the two blurring filters. Returns 1 when it changed it. */
static inline unsigned NinSharpFilter(unsigned char *table)
{
	static const unsigned char deflicker[7] = { 8, 8, 10, 12, 10, 8, 8 };
	static const unsigned char plain[7] = { 0, 0, 21, 22, 21, 0, 0 };
	static const unsigned char sharp[7] = { 0, 0, 1, 62, 1, 0, 0 };
	unsigned char *f = table + NIN_VFILTER_OFFSET;
	unsigned k, isDeflicker = 1, isPlain = 1;
	if(table[NIN_VFILTER_AA] != 0 || (table[3] & 3) == 0)
		return 0;
	for(k = 0; k < 7; k++)
	{
		if(f[k] != deflicker[k])
			isDeflicker = 0;
		if(f[k] != plain[k])
			isPlain = 0;
	}
	if(!isDeflicker && !isPlain)
		return 0;
	for(k = 0; k < 7; k++)
		f[k] = sharp[k];
	return 1;
}

#endif
