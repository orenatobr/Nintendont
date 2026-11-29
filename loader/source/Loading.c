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
	for (int j = y; j < y + h; j++)
		for (int i = x; i < x + w; i++)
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
	int x = x0;

	rect(fb, stride, x0, y0, LOADING_W, LOADING_H, bg);
	if (dots < 0)
		return;
	for (int g = 0; g < 7; g++, x += 6 * s)
		for (int r = 0; r < 9; r++)
			for (int c = 0; c < 5; c++)
				if (glyphs[g][r] & (0x10 >> c))
					rect(fb, stride, x + c * s, y0 + r * s, s, s, 235);
	for (int d = 0; d < dots && d < LOADING_DOTS; d++, x += 4 * s)
		rect(fb, stride, x, y0 + 5 * s, 2 * s, 2 * s, 235);
}

#ifndef LOADING_HOST_TEST
#include <gccore.h>

extern GXRModeObj *rmode;

static volatile int active;
static void *drawn_on;
static int drawn_dots, ticks;

static void draw(void *fb, int dots)
{
	LoadingDraw(fb, rmode->fbWidth, rmode->xfbHeight, dots);
	DCFlushRange((uint8_t*)fb + LOADING_Y0(rmode->xfbHeight) * rmode->fbWidth * 2, LOADING_H * rmode->fbWidth * 2);
	drawn_on = fb;
	drawn_dots = dots;
}

//Every 20 retraces (a third of a second) the number of dots goes up by one, from none to LOADING_DOTS and round again.
static void retrace(u32 count)
{
	void *fb = VIDEO_GetCurrentFramebuffer();
	if (!active || fb == NULL)
		return;
	const int dots = (++ticks / 20) % (LOADING_DOTS + 1);
	if (fb != drawn_on || dots != drawn_dots)
		draw(fb, dots);
}

void LoadingStart(void)
{
	void *fb = VIDEO_GetCurrentFramebuffer();
	if (active || fb == NULL)
		return;
	ticks = 0;
	draw(fb, 0);
	active = 1;
	VIDEO_SetPostRetraceCallback(retrace);
}

void LoadingStop(void)
{
	if (!active)
		return;
	active = 0;
	VIDEO_SetPostRetraceCallback(NULL);
	if (drawn_on != NULL)
		draw(drawn_on, -1);
}
#endif
