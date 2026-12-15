#ifndef __VIDEO_SCRATCH_H__
#define __VIDEO_SCRATCH_H__

/*
 * The VIConfigure copy of a runtime fill title (kernel/asm/VIWidthScratchHook.S, Wario World). The game's own
 * render mode object keeps the width it built (viWidth, viXOrigin); VIConfigure gets a copy with the width chosen
 * by the user, so the video output shows it and the game never reads a width it did not build. The vertical fill of
 * a 448 line letterbox (NinRuntimeFill) still changes the object, as before. The mode is 0x20 bytes: the fields
 * VIConfigure reads (viTVmode, fbWidth, efbHeight, xfbHeight, viXOrigin, viYOrigin, viWidth, viHeight).
 */
typedef struct
{
	unsigned int tv;
	unsigned short fb, efb, xfb, xo, yo, vw, vh;
} NinVideoMode;

/* the mode VIConfigure receives: the copy for a mode 640 wide (fbWidth or viWidth), the object otherwise.
 * width 0 (Video Width 0) leaves the copy at the game's width. */
static inline const NinVideoMode *NinScratchMode(NinVideoMode *obj, NinVideoMode *scratch, unsigned int width, unsigned int origin)
{
	if(obj->fb != 640 && obj->vw != 640)
		return obj;
	if(obj->yo == 16 && obj->vh == 448 && obj->xfb == 448)	/* letterbox fill, on the object */
	{
		obj->xfb = 480;
		obj->vh = 480;
		obj->efb = 449;
		obj->yo = 0;
	}
	*scratch = *obj;
	if(width != 0)
	{
		scratch->vw = (unsigned short)width;
		scratch->xo = (unsigned short)origin;
	}
	return scratch;
}

#endif
