#ifndef __EW_VIEWPORT_H__
#define __EW_VIEWPORT_H__

/*
 * Evolution Worlds (0x474557): the 3D picture is drawn in a window that is not the whole EFB width. The camera apply
 * function (0x8018E000 in GEWE41) turns the camera rect into the GX viewport and scales it by fbWidth / viWidth about the
 * origin. The kernel widens the video mode to viWidth 688, so the scale is 640 / 688 and the window moves left:
 * x 74.4 to 520.9 of the 640 pixel EFB, a black bar of 119 columns on the right (80 columns in the native mode).
 *
 * The scale is the only part that uses viWidth. Two instructions of the apply function change it for the width:
 *
 *   fmuls f3,f3,f31      left = x0 * scale        ->  fsubs f3,f3,f3   left = 0
 *   fmuls f1,f1,f31      right = x1 * scale       ->  fmr f1,f7        right = fbWidth (f7 = fbWidth, set before)
 *
 * so the viewport is 0 to fbWidth whatever the video width is. Only the two words after a fixed context are changed,
 * the rest of the function (the scissor and the projection) is not touched.
 */

/* the three words of the pattern (the two fmuls and the fsubs f5,f5,f8 that follows them) and the two replacements */
static const unsigned NinEwViewportPattern[3] = { 0xEC6307F2, 0xEC2107F2, 0xECA54028 };	/* fmuls f3,f3,f31; fmuls f1,f1,f31; fsubs f5,f5,f8 */
static const unsigned NinEwViewportFill[2] = { 0xEC631828, 0xFC203890 };	/* fsubs f3,f3,f3; fmr f1,f7 */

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

#endif
