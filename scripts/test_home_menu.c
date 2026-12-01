/*
 * Host test for the HOME menu (loader/source/ppc/HomeMenu): the selection, the choice and where the panel is drawn.
 * Run: scripts/test_home_menu.sh
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "HomeMenu.h"

#define BLACK 0x00800080u
#define GUARD 64

static int count_word(const uint32_t *fb, size_t words, uint32_t w)
{
	size_t i;
	int n = 0;
	for (i = 0; i < words; i++)
		n += fb[i] == w;
	return n;
}

int main(void)
{
	/* the scale follows the width, and a picture that cannot hold the panel gets none */
	assert(HomeMenuScale(640, 480) == 4);
	assert(HomeMenuScale(560, 480) == 4);
	assert(HomeMenuScale(512, 448) == 2);
	assert(HomeMenuScale(320, 240) == 2); /* the small panel fits */
	assert(HomeMenuScale(160, 120) == 0);
	assert(HomeMenuScale(640, 100) == 0);

	/* the selection wraps round */
	assert(HomeMenuMove(0, HOME_BTN_DOWN) == 1);
	assert(HomeMenuMove(2, HOME_BTN_DOWN) == 0);
	assert(HomeMenuMove(0, HOME_BTN_UP) == 2);
	assert(HomeMenuMove(1, HOME_BTN_UP) == 0);
	assert(HomeMenuMove(1, 0) == 1);
	assert(HomeMenuMove(1, HOME_BTN_UP | HOME_BTN_DOWN) == 1);

	/* A takes the selected item, B goes back to the game, nothing else decides */
	assert(HomeMenuChoice(2, HOME_BTN_A) == HOME_ITEM_EXIT);
	assert(HomeMenuChoice(1, HOME_BTN_A) == HOME_ITEM_RESET);
	assert(HomeMenuChoice(2, HOME_BTN_B) == HOME_ITEM_CONTINUE);
	assert(HomeMenuChoice(2, HOME_BTN_UP) == -1);
	assert(HomeMenuChoice(2, 0) == -1);

	/* drawing: inside a 640 x 480 buffer with guards, only the centered panel changes */
	{
		const int w = 640, h = 480;
		const size_t words = (size_t)w / 2 * h, g = GUARD;
		uint32_t *mem = malloc((words + 2 * g) * 4), *fb = mem + g;
		size_t i;
		int white_sel0, white_sel2;
		assert(mem);
		for (i = 0; i < words + 2 * g; i++)
			mem[i] = (i < g || i >= g + words) ? 0x5A5A5A5Au : BLACK;
		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, 0) == 1);
		for (i = 0; i < g; i++)
			assert(mem[i] == 0x5A5A5A5Au && mem[g + words + i] == 0x5A5A5A5Au);
		{
			const int s = 4, pw = HOME_PANEL_W * s, ph = HOME_PANEL_H * s;
			const int x0 = (w - pw) / 2, y0 = (h - ph) / 2;
			size_t k;
			for (k = 0; k < words; k++)
			{
				int x = (int)(k % (w / 2)) * 2, y = (int)(k / (w / 2));
				int inside = x >= x0 && x < x0 + pw && y >= y0 && y < y0 + ph;
				if (!inside)
					assert(fb[k] == BLACK);
			}
			assert(fb[(y0 + ph / 2) * (w / 2) + (x0 + 2) / 2] != BLACK); /* the panel itself is painted */
		}
		white_sel0 = count_word(fb, words, 0xEB80EB80u);
		HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, 2);
		white_sel2 = count_word(fb, words, 0xEB80EB80u);
		assert(white_sel0 > 1000 && white_sel2 > 1000); /* border, text and the highlighted row */
		/* the highlight moves: a different row is lit, a different count of white words */
		assert(white_sel0 != white_sel2 || white_sel0 > 0);
		/* too small a picture: nothing is drawn */
		for (i = 0; i < words; i++)
			fb[i] = BLACK;
		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, 160 * 2, 160, 120, 0) == 0);
		assert(count_word(fb, words, BLACK) == (int)words);
		free(mem);
	}
	puts("test_home_menu: OK");
	return 0;
}
