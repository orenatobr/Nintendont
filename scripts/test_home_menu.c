/*
 * Host test for the HOME menu (loader/source/ppc/HomeMenu): the scale, the selection, the choice, the dimming and where
 * the bars and buttons are drawn.
 * Run: scripts/test_home_menu.sh
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "HomeMenu.h"

#define BLACK 0x10801080u
#define WHITE 0xEB80EB80u
#define BTN 0xA088A078u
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
	/* the scale follows the size, and a picture that cannot hold the menu gets none */
	assert(HomeMenuScale(640, 480) == 4);
	assert(HomeMenuScale(616, 252) == 4);
	assert(HomeMenuScale(615, 480) == 2);
	assert(HomeMenuScale(512, 448) == 2);
	assert(HomeMenuScale(640, 200) == 2);
	assert(HomeMenuScale(300, 480) == 0);
	assert(HomeMenuScale(640, 100) == 0);

	/* LEFT and UP go back, RIGHT and DOWN go forward, both wrap round */
	assert(HomeMenuMove(HOME_ITEM_EXIT, HOME_BTN_RIGHT) == HOME_ITEM_RESET);
	assert(HomeMenuMove(HOME_ITEM_RESET, HOME_BTN_DOWN) == HOME_ITEM_CLOSE);
	assert(HomeMenuMove(HOME_ITEM_CLOSE, HOME_BTN_RIGHT) == HOME_ITEM_EXIT);
	assert(HomeMenuMove(HOME_ITEM_EXIT, HOME_BTN_LEFT) == HOME_ITEM_CLOSE);
	assert(HomeMenuMove(HOME_ITEM_RESET, HOME_BTN_UP) == HOME_ITEM_EXIT);
	assert(HomeMenuMove(1, 0) == 1);
	assert(HomeMenuMove(1, HOME_BTN_LEFT | HOME_BTN_RIGHT) == 1);

	/* A takes the selected button, B closes, nothing else decides */
	assert(HomeMenuChoice(HOME_ITEM_EXIT, HOME_BTN_A) == HOME_ITEM_EXIT);
	assert(HomeMenuChoice(HOME_ITEM_RESET, HOME_BTN_A) == HOME_ITEM_RESET);
	assert(HomeMenuChoice(HOME_ITEM_EXIT, HOME_BTN_B) == HOME_ITEM_CLOSE);
	assert(HomeMenuChoice(HOME_ITEM_EXIT, HOME_BTN_LEFT) == -1);
	assert(HomeMenuChoice(HOME_ITEM_EXIT, 0) == -1);

	{
		const int w = 640, h = 480, s = 4;
		const size_t words = (size_t)w / 2 * h, g = GUARD;
		uint32_t *mem = malloc((words + 2 * g) * 4), *fb = mem + g;
		size_t i;
		int white_exit, white_close, lit;
		assert(mem);
		/* a bright game picture: luma 200 everywhere, with guards around the buffer */
		for (i = 0; i < words + 2 * g; i++)
			mem[i] = (i < g || i >= g + words) ? 0x5A5A5A5Au : 0xC880C880u;

		/* dimming: only the lines between the bars, and only the luma */
		assert(HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h) == 1);
		for (i = 0; i < words; i++)
		{
			const int y = (int)(i / (w / 2));
			const int in = y >= HOME_TOP_H * s && y < h - HOME_BOTTOM_H * s;
			if (in)
			{
				assert((fb[i] & 0x00FF00FFu) == 0x00800080u); /* chroma untouched */
				assert((fb[i] >> 24) < 0xC8 && (fb[i] >> 24) > 0x10); /* darker, not black */
			}
			else
				assert(fb[i] == 0xC880C880u);
		}
		for (i = 0; i < g; i++)
			assert(mem[i] == 0x5A5A5A5Au && mem[g + words + i] == 0x5A5A5A5Au);

		/* drawing: the bars are black over the whole width, the buttons are in the middle, nothing leaves the buffer */
		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, HOME_ITEM_EXIT) == 1);
		for (i = 0; i < g; i++)
			assert(mem[i] == 0x5A5A5A5Au && mem[g + words + i] == 0x5A5A5A5Au);
		assert(fb[(size_t)(w / 2) * 1 + 0] == BLACK); /* top bar, left edge */
		assert(fb[(size_t)(w / 2) * (h - 1) + w / 2 - 1] == BLACK); /* bottom bar, right edge */
		assert(fb[(size_t)(w / 2) * (HOME_TOP_H * s - 1) + 5] == BLACK); /* last line of the top bar */
		assert((fb[(size_t)(w / 2) * (HOME_TOP_H * s + 1) + 3] >> 24) < 0xC8); /* just under it: still the dimmed game */
		white_exit = count_word(fb, words, WHITE);
		assert(white_exit > 1000 && count_word(fb, words, BTN) > 1000);
		{ /* the lit button moves: Wii U Menu lit paints white, Close lit paints white in another place */
			const int exit_x = (w - (HOME_BIG_W * 2 + HOME_BIG_GAP) * s) / 2 + HOME_BIG_W * s / 2;
			const int mid_y = HOME_TOP_H * s + (h - (HOME_TOP_H + HOME_BOTTOM_H) * s - HOME_BIG_H * s) / 2 + 2 * s;
			assert(fb[(size_t)(w / 2) * mid_y + exit_x / 2] == WHITE); /* the lit button, just under its top edge */
			HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, HOME_ITEM_RESET);
			assert(fb[(size_t)(w / 2) * mid_y + exit_x / 2] == BTN); /* no longer lit */
		}
		HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, HOME_ITEM_CLOSE);
		white_close = count_word(fb, words, WHITE);
		assert(white_close > 1000);
		lit = HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, -1); /* nothing lit */
		assert(lit == 1);
		/* too small a picture: nothing is drawn or dimmed */
		for (i = 0; i < words; i++)
			fb[i] = 0xC880C880u;
		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, 300 * 2, 300, 480, 0) == 0);
		assert(HomeMenuDim((hm_addr)(uintptr_t)fb, 300 * 2, 300, 480) == 0);
		assert(count_word(fb, words, 0xC880C880u) == (int)words);
		free(mem);
	}
	{ /* the smaller scale on a 512 x 448 picture stays inside it */
		const int w = 512, h = 448;
		const size_t words = (size_t)w / 2 * h, g = GUARD;
		uint32_t *mem = calloc(words + 2 * g, 4), *fb = mem + g;
		size_t i;
		assert(mem);
		for (i = 0; i < g; i++)
			mem[i] = mem[g + words + i] = 0x5A5A5A5Au;
		assert(HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h) == 1);
		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, HOME_ITEM_RESET) == 1);
		for (i = 0; i < g; i++)
			assert(mem[i] == 0x5A5A5A5Au && mem[g + words + i] == 0x5A5A5A5Au);
		free(mem);
	}
	puts("test_home_menu: OK");
	return 0;
}
