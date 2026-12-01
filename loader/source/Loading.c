#include "Loading.h"

//5 x 9 glyphs of "Loading" (rows 0 to 6 sit on the baseline, rows 7 and 8 are the tail of the g), one bit per column, the left one is bit 4.
static const uint8_t glyphs[7][9] = {
	{0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1F, 0, 0}, //L
	{0, 0, 0x0E, 0x11, 0x11, 0x11, 0x0E, 0, 0},       //o
	{0, 0, 0x0E, 0x01, 0x0F, 0x11, 0x0F, 0, 0},       //a
	{0x01, 0x01, 0x0F, 0x11, 0x11, 0x11, 0x0F, 0, 0}, //d
	{0x04, 0, 0x0C, 0x04, 0x04, 0x04, 0x0E, 0, 0},    //i
	{0, 0, 0x16, 0x19, 0x11, 0x11, 0x11, 0, 0},       //n
	{0, 0, 0x0F, 0x11, 0x11, 0x11, 0x0F, 0x01, 0x0E}, //g
};

static void rect(uint32_t *fb, int stride, int x, int y, int w, int h, uint8_t luma)
{
	int i, j;
	for (j = y; j < y + h; j++)
		for (i = x; i < x + w; i++)
		{
			uint32_t *p = &fb[j * stride + i / 2]; //two pixels per word: Y0 Cb Y1 Cr, only the luma changes
			const int sh = (i & 1) ? 8 : 24;
			*p = (*p & ~(0xFFu << sh)) | ((uint32_t)luma << sh);
		}
}

void LoadingDraw(uint32_t *fb, int width, int height, int dots)
{
	const int stride = width / 2, s = LOADING_SCALE;
	const int x0 = LOADING_X0(width), y0 = LOADING_Y0(height);
	const uint8_t bg = fb[0] >> 24;
	int x = x0, g, r, c, d;

	rect(fb, stride, x0, y0, LOADING_W, LOADING_H, bg);
	if (dots < 0)
		return;
	for (g = 0; g < 7; g++, x += 6 * s)
		for (r = 0; r < 9; r++)
			for (c = 0; c < 5; c++)
				if (glyphs[g][r] & (0x10 >> c))
					rect(fb, stride, x + c * s, y0 + r * s, s, s, 235);
	for (d = 0; d < dots && d < LOADING_DOTS; d++, x += 4 * s)
		rect(fb, stride, x, y0 + 5 * s, 2 * s, 2 * s, 235);
}

int LoadingDotsAt(uint32_t ms)
{
	return (ms / LOADING_STEP_MS) % (LOADING_DOTS + 1);
}

#ifndef LOADING_HOST_TEST
#include <gccore.h>
#include <ogc/lwp_watchdog.h>
#include "grrlib.h"

extern GXRModeObj *rmode;

static volatile int active;
static uint32_t *shown; //the frame buffer the text is in
static u64 started;
static int drawn_dots;

//The frame buffer is an uncached (0xC0000000) address, so there is nothing to flush.
static void draw(int dots)
{
	LoadingDraw(shown, rmode->fbWidth, rmode->xfbHeight, dots);
	drawn_dots = dots;
}

void LoadingStart(void)
{
	void *fb = GRRLIB_GetFrontXFB();
	if (active || fb == NULL || rmode == NULL)
		return;
	shown = fb;
	started = gettime();
	draw(0);
	active = 1;
	//a Virtual Console launch leaves the video black (0 active lines): turn it on, the loader frame buffer is black but for the text
	VIDEO_SetBlack(FALSE);
	VIDEO_Flush();
}

void LoadingTick(void)
{
	int dots;
	if (!active)
		return;
	dots = LoadingDotsAt((uint32_t)ticks_to_millisecs(gettime() - started));
	if (dots != drawn_dots)
		draw(dots);
}

void LoadingStop(void)
{
	if (!active)
		return;
	active = 0;
	draw(-1);
	VIDEO_SetBlack(TRUE);
	VIDEO_Flush();
	VIDEO_WaitVSync();
}
#endif
