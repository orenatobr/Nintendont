#ifndef __CROP_RIGHT_H__
#define __CROP_RIGHT_H__

/*
 * Some games (ports from the Dreamcast) leave a bar in the last columns of their 640 pixel picture, hidden by the
 * overscan of a CRT and visible when the Wii U shows the whole width. The VIConfigure of the SDK copies the frame buffer
 * width (FBSizeX) into the width the video interface reads (PanSizeX):
 *
 *   lhz rX,0x102(rY)    FBSizeX
 *   sth rX,0x10A(rY)    PanSizeX
 *
 * Reading fewer columns with the same frame buffer stride cuts the right edge and stretches the rest over the whole
 * output (checked by running VIConfigure of both games: horizontal scale 0x10EF becomes 0x10E9 with 624 columns).
 */

/* the columns the video interface reads, by game ID without its region letter; 0 leaves the game as it is */
static inline unsigned NinPanWidth(unsigned titleId)
{
	if(titleId == 0x474557)	/* GEW Evolution Worlds: black bar on the right */
		return 624;
	if(titleId == 0x474344)	/* GCD Resident Evil Code: Veronica X: light bar on the right, 624 columns did not hide it */
		return 608;
	return 0;
}

/* Changes the one such pair in an array of instruction words to read `width` columns. Returns the number of places changed
 * (0 when there is not exactly one). */
static inline unsigned NinCropRight(volatile unsigned *w, unsigned count, unsigned width)
{
	unsigned i, found = 0, at = 0;
	for(i = 0; i + 1 < count; i++)
	{
		if((w[i] & 0xFC00FFFF) == 0xA0000102 && (w[i + 1] & 0xFC00FFFF) == 0xB000010A
			&& (w[i] & 0x03FF0000) == (w[i + 1] & 0x03FF0000))
		{
			found++;
			at = i;
		}
	}
	if(found != 1)
		return 0;
	w[at] = 0x38000000 | (w[at] & 0x03E00000) | width;	/* li rX,width */
	return 1;
}

#endif
