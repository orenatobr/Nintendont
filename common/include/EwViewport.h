#ifndef __EW_VIEWPORT_H__
#define __EW_VIEWPORT_H__

/*
 * Evolution Worlds (0x474557): the 3D picture is drawn in a window that is not the whole EFB width. The camera apply
 * function (0x8018E000 in GEWE41) turns the camera rect into the GX viewport and the GX scissor, and scales both by
 * k = fbWidth / viWidth about the origin. The kernel widens the video mode to viWidth 688, so k = 640 / 688 and the
 * window moves left and shrinks: the viewport is x 74.4 to 520.9 and the scissor is 0 to 595 of the 640 pixel EFB.
 * The black columns on the right (119 and 45 of them) come from these two.
 *
 * Two places use k for the width, both are changed to use an unscaled value instead:
 *
 *   viewport  0x8018E0A0  fmuls f3,f3,f31   left  = x0 * k   ->  fsubs f3,f3,f3   left = 0
 *   viewport  0x8018E0A4  fmuls f1,f1,f31   right = x1 * k   ->  fmr f1,f7        right = fbWidth
 *   scissor   0x8018E178  fmuls f0,f2,f31   right = x1 * k   ->  fmr f0,f2        right = x1 (the rect of the game, 640)
 *
 * The scissor must not use f7: f7 is a volatile register that the call to GXSetViewportJitter before the scissor overwrites. 6.533
 * did, and the console log showed `right=400` (a scissor 240 wide) instead of `right=0`. f2 is the x1 the original instruction reads,
 * so it holds the right value at that point. The viewport patch is before that call, where f7 (fbWidth) is still set.
 *
 * The scissor left (x0 * k) is left alone: x0 is 0 in the native rect (mode 0 of the game), so it stays 0. The top and
 * the height are not changed. The rest of the function (the projection) is not touched.
 */

/* the three words of each pattern and the words that replace the first two (viewport) or the second (scissor) */
static const unsigned NinEwViewportPattern[3] = { 0xEC6307F2, 0xEC2107F2, 0xECA54028 };	/* fmuls f3,f3,f31; fmuls f1,f1,f31; fsubs f5,f5,f8 */
static const unsigned NinEwViewportFill[2] = { 0xEC631828, 0xFC203890 };	/* fsubs f3,f3,f3; fmr f1,f7 */
static const unsigned NinEwScissorPattern[3] = { 0xEFC307F2, 0xEC0207F2, 0xEFE0F028 };	/* fmuls f30,f3,f31; fmuls f0,f2,f31; fsubs f31,f0,f30 */
static const unsigned NinEwScissorFill = 0xFC001090;	/* fmr f0,f2 */

/* Changes the one such place in an array of instruction words. Returns the number of places changed (0 when there is
 * not exactly one). */
static inline unsigned NinEwViewport(volatile unsigned *w, unsigned count)
{
	unsigned i, found = 0, at = 0;
	for(i = 0; i + 3 <= count; i++)
	{
		if(w[i] == NinEwViewportPattern[0] && w[i + 1] == NinEwViewportPattern[1] && w[i + 2] == NinEwViewportPattern[2])
		{
			found++;
			at = i;
		}
	}
	if(found != 1)
		return 0;
	w[at] = NinEwViewportFill[0];
	w[at + 1] = NinEwViewportFill[1];
	return 1;
}

/* the same for the scissor: one word changed (the second of the pattern) */
static inline unsigned NinEwScissor(volatile unsigned *w, unsigned count)
{
	unsigned i, found = 0, at = 0;
	for(i = 0; i + 3 <= count; i++)
	{
		if(w[i] == NinEwScissorPattern[0] && w[i + 1] == NinEwScissorPattern[1] && w[i + 2] == NinEwScissorPattern[2])
		{
			found++;
			at = i;
		}
	}
	if(found != 1)
		return 0;
	w[at + 1] = NinEwScissorFill;
	return 1;
}

#endif
