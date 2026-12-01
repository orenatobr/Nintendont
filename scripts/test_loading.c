/*
 * Host test for the Loading screen (loader/source/Loading.c): where the text goes, that only luma is written,
 * that nothing outside the frame buffer is touched, and how many dots show after a given time.
 * Run: scripts/test_loading.sh
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "Loading.h"

#define W 640
#define H 480
#define GUARD 64	/* words of 0x5A5A5A5A before and after the frame buffer, they must stay as they are */
#define BLACK 0x00800080u	/* Y0 Cb Y1 Cr of libogc COLOR_BLACK */

static int white_pixels(const uint32_t *fb)
{
	int n = 0, x, y;
	for (y = 0; y < H; y++)
		for (x = 0; x < W; x++)
		{
			uint32_t w = fb[y * (W / 2) + x / 2];
			uint8_t luma = (x & 1) ? (w >> 8) : (w >> 24);
			n += luma == 235;
		}
	return n;
}

int main(void)
{
	size_t words = (size_t)W / 2 * H, i;
	uint32_t *mem = malloc((words + 2 * GUARD) * sizeof(uint32_t));
	uint32_t *fb = mem + GUARD;
	assert(mem);
	for (i = 0; i < words + 2 * GUARD; i++)
		mem[i] = (i < GUARD || i >= GUARD + words) ? 0x5A5A5A5Au : BLACK;

	/* five dots: text and dots are drawn, inside the area, as white luma */
	LoadingDraw(fb, W, H, LOADING_DOTS);
	assert(white_pixels(fb) > 200);
	for (i = 0; i < words; i++)
	{
		int x = (int)(i % (W / 2)) * 2, y = (int)(i / (W / 2));
		int inside = x + 1 >= LOADING_X0(W) && x < LOADING_X0(W) + LOADING_W && y >= LOADING_Y0(H) && y < LOADING_Y0(H) + LOADING_H;
		if (!inside)
			assert(fb[i] == BLACK);	/* untouched outside the area */
		assert((fb[i] & 0x00FF00FFu) == 0x00800080u);	/* chroma is never written: Y0 Cb Y1 Cr, the chroma bytes sit at 16 and 0 */
	}
	for (i = 0; i < GUARD; i++)
		assert(mem[i] == 0x5A5A5A5Au && mem[GUARD + words + i] == 0x5A5A5A5Au);	/* nothing outside the buffer */

	/* fewer dots draw less, none draws only the text */
	int with5 = white_pixels(fb);
	LoadingDraw(fb, W, H, 0);
	int with0 = white_pixels(fb);
	LoadingDraw(fb, W, H, 2);
	int with2 = white_pixels(fb);
	assert(with0 > 0 && with0 < with2 && with2 < with5);

	/* a negative count wipes the area back to the black around it */
	LoadingDraw(fb, W, H, -1);
	assert(white_pixels(fb) == 0);
	for (i = 0; i < words; i++)
		assert(fb[i] == BLACK);

	/* the dots go up by one every LOADING_STEP_MS, from none to LOADING_DOTS and round again */
	assert(LoadingDotsAt(0) == 0);
	assert(LoadingDotsAt(LOADING_STEP_MS - 1) == 0);
	assert(LoadingDotsAt(LOADING_STEP_MS) == 1);
	assert(LoadingDotsAt(LOADING_STEP_MS * LOADING_DOTS) == LOADING_DOTS);
	assert(LoadingDotsAt(LOADING_STEP_MS * (LOADING_DOTS + 1)) == 0);

	/* a PAL 576 line mode and a 480 line mode both stay inside their buffer */
	uint32_t *pal = calloc((size_t)W / 2 * 574 + 2 * GUARD, sizeof(uint32_t));
	assert(pal);
	for (i = 0; i < GUARD; i++)
		pal[i] = pal[GUARD + (size_t)W / 2 * 574 + i] = 0x5A5A5A5Au;
	LoadingDraw(pal + GUARD, W, 574, LOADING_DOTS);
	for (i = 0; i < GUARD; i++)
		assert(pal[i] == 0x5A5A5A5Au && pal[GUARD + (size_t)W / 2 * 574 + i] == 0x5A5A5A5Au);
	free(pal);
	free(mem);
	puts("test_loading: OK");
	return 0;
}
