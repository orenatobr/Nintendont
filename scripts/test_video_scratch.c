/* Host test of common/include/VideoScratch.h: the width of a runtime fill title reaches VIConfigure, not the game's mode.
 * Run: scripts/test_video_scratch.sh */
#include <assert.h>
#include <stdio.h>
#include "VideoScratch.h"

static NinVideoMode wario(void)
{
	NinVideoMode m = {2, 512, 448, 448, 40, 16, 640, 448};	/* the 448 line letterbox Wario World builds at run time */
	return m;
}

int main(void)
{
	NinVideoMode obj = wario(), copy;
	const NinVideoMode *v = NinScratchMode(&obj, &copy, 688, 16);
	assert(v == &copy);
	/* the game's object keeps its width and origin, only the fill fields change */
	assert(obj.vw == 640 && obj.xo == 40);
	assert(obj.xfb == 480 && obj.vh == 480 && obj.efb == 449 && obj.yo == 0);
	/* VIConfigure gets the user's width and origin */
	assert(copy.vw == 688 && copy.xo == 16);
	assert(copy.xfb == 480 && copy.efb == 449);
	/* Video Width 0: the copy keeps the game's width */
	obj = wario();
	v = NinScratchMode(&obj, &copy, 0, 0);
	assert(v == &copy && copy.vw == 640 && copy.xo == 40);
	/* a mode 640 wide by fbWidth, not a letterbox: copy, no fill */
	{
		NinVideoMode s = {2, 640, 480, 480, 40, 0, 640, 480};
		v = NinScratchMode(&s, &copy, 688, 16);
		assert(v == &copy && copy.vw == 688 && copy.yo == 0 && s.vw == 640 && s.xo == 40);
	}
	/* a mode that is not 640 wide is VIConfigure's own: the object itself, untouched */
	{
		NinVideoMode n = {2, 512, 448, 448, 40, 16, 512, 448};
		v = NinScratchMode(&n, &copy, 688, 16);
		assert(v == &n && n.vw == 512 && n.xo == 40 && n.yo == 16 && n.vh == 448);
	}
	puts("test_video_scratch: OK");
	return 0;
}
