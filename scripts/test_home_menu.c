/*
 * Host test for the HOME menu (loader/source/ppc/HomeMenu): the scale, the selection, the choice, the dimming and where the
 * bars, the labels and the buttons are drawn, at several picture sizes. To look at it: scripts/preview_home_menu.sh.
 * Run: scripts/test_home_menu.sh
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "HomeMenu.h"

#define GUARD 64
#define BLACKW 0x10801080u
#define LINEW 0xAB80AB80u

static int luma(const uint32_t *fb, int w, int x, int y)
{
	const uint32_t v = fb[(size_t)y * (w / 2) + x / 2];
	return (x & 1) ? (int)((v >> 8) & 255) : (int)(v >> 24);
}

static int count_lit(const uint32_t *fb, int w, int x0, int y0, int x1, int y1, int min_luma)
{
	int n = 0, x, y;
	for (y = y0; y < y1; y++)
		for (x = x0; x < x1; x++)
			n += luma(fb, w, x, y) >= min_luma;
	return n;
}

/* draws on a picture of w x h whose frame buffer has guards around it; returns the picture (inside the allocation) */
static uint32_t *make(int w, int h, uint32_t **mem, uint32_t game_word)
{
	const size_t words = (size_t)w / 2 * h, g = GUARD;
	size_t i;
	*mem = malloc((words + 2 * g) * 4);
	assert(*mem);
	for (i = 0; i < words + 2 * g; i++)
		(*mem)[i] = (i < g || i >= g + words) ? 0x5A5A5A5Au : game_word;
	return *mem + g;
}

static void check_guards(const uint32_t *mem, int w, int h)
{
	const size_t words = (size_t)w / 2 * h;
	size_t i;
	for (i = 0; i < GUARD; i++)
		assert(mem[i] == 0x5A5A5A5Au && mem[GUARD + words + i] == 0x5A5A5A5Au);
}

int main(void)
{
	/* the scale follows the width, and a picture that cannot hold the menu gets none */
	assert(HomeMenuScale(640, 480) == 256);
	assert(HomeMenuScale(688, 480) == 275);
	assert(HomeMenuScale(512, 448) == 204);
	assert(HomeMenuScale(320, 240) == 128);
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

	{ /* a 640 x 480 picture: a bright game (luma 200, chroma 128) */
		const int w = 640, h = 480;
		uint32_t *mem, *fb = make(w, h, &mem, 0xC880C880u);
		int y, x;
		assert(HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h) == 1);
		for (y = 0; y < h; y++)
			for (x = 0; x < w / 2; x++)
			{
				const uint32_t v = fb[(size_t)y * (w / 2) + x];
				if (y >= HOME_TOP_H && y < h - HOME_BOTTOM_H)
				{
					assert((v & 0x00FF00FFu) == 0x00800080u); /* chroma untouched */
					assert((v >> 24) < 0x80 && (v >> 24) >= 16); /* dimmed, never below black */
					if (y & 1)
						assert((int)(v >> 24) < luma(fb, w, 0, y - 1)); /* the odd lines are darker: scan lines */
				}
				else
					assert(v == 0xC880C880u); /* the bars are drawn later, the dimming leaves them */
			}
		check_guards(mem, w, h);

		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, HOME_ITEM_EXIT) == 1);
		check_guards(mem, w, h);
		assert(luma(fb, w, 0, 0) == 16 && luma(fb, w, w - 1, 0) == 16); /* the bars are black */
		assert(luma(fb, w, 3, h - 1) == 16 && luma(fb, w, w - 4, h - 1) == 16);
		assert(fb[(size_t)(HOME_TOP_H - 1) * (w / 2) + 100] == LINEW); /* the line under the top bar */
		assert(fb[(size_t)(h - HOME_BOTTOM_H) * (w / 2) + 100] == LINEW); /* and over the bottom one */
		assert(count_lit(fb, w, 20, 20, 260, 80, 200) > 300); /* the title is white, top left */
		assert(count_lit(fb, w, 480, 16, 640, 70, 200) > 1000); /* Close is a pale button, top right */
		assert(count_lit(fb, w, 100, 380, 540, 480, 200) > 200); /* the hint, bottom */
		/* the big buttons: light, with the lit one brighter and a ring round it */
		{
			const int bx = (w - (2 * HOME_BIG_W + HOME_BIG_GAP)) / 2, by = HOME_TOP_H + (h - HOME_TOP_H - HOME_BOTTOM_H - HOME_BIG_H) / 2;
			const int left_lit = luma(fb, w, bx + 40, by + HOME_BIG_H - 20), right_unlit = luma(fb, w, bx + HOME_BIG_W + HOME_BIG_GAP + 40, by + HOME_BIG_H - 20);
			assert(right_unlit > 150 && left_lit > right_unlit);
			const int mid = by + HOME_BIG_H / 2, rx = bx + HOME_BIG_W + HOME_BIG_GAP;
			assert(luma(fb, w, bx + 3, mid) > 90 && luma(fb, w, bx + 3, mid) < 140); /* the blue ring of the lit button, inside its edge */
			assert(luma(fb, w, rx + 3, mid) > 170); /* the other one has none: its pale face goes to the edge */
			assert(luma(fb, w, bx - 4, mid) <= 66 && luma(fb, w, rx - 4, mid) <= 66); /* nothing outside either: only the dimmed game, at most 16 + 184 * 70 / 256 */
			assert(luma(fb, w, bx + 2, by + 1) < 100); /* the corner of the pill is not painted: the ends are round */
		}
		/* lighting another button moves the ring */
		HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, HOME_ITEM_RESET);
		{
			const int bx = (w - (2 * HOME_BIG_W + HOME_BIG_GAP)) / 2, by = HOME_TOP_H + (h - HOME_TOP_H - HOME_BOTTOM_H - HOME_BIG_H) / 2;
			const int mid = by + HOME_BIG_H / 2, rx = bx + HOME_BIG_W + HOME_BIG_GAP;
			assert(luma(fb, w, rx + 3, mid) > 90 && luma(fb, w, rx + 3, mid) < 140); /* the ring is now on the right one */
			assert(luma(fb, w, bx + 3, mid) > 170); /* and the left one has none left */
		}
		free(mem);
	}
	{ /* the selection leaves nothing of the one before: a run of selections ends as a fresh draw of the last one, over a busy game picture */
		const int sizes[3][2] = {{640, 480}, {688, 480}, {512, 448}};
		int k, a, b, c;
		for (k = 0; k < 3; k++)
			for (a = 0; a < HOME_ITEMS; a++)
				for (b = 0; b < HOME_ITEMS; b++)
					for (c = 0; c < HOME_ITEMS; c++)
					{
						const int w = sizes[k][0], h = sizes[k][1];
						const size_t words = (size_t)w / 2 * h;
						uint32_t *mem, *mem2, *fb = make(w, h, &mem, 0), *ref = make(w, h, &mem2, 0), seed = 12345u + (uint32_t)k;
						size_t i;
						for (i = 0; i < words; i++) /* bright, uneven: a flat picture would hide a ring that is the color of the game */
						{
							seed = seed * 1664525u + 1013904223u;
							fb[i] = ref[i] = 0x80008000u | ((seed & 0x7F00007Fu) ^ 0x50005000u) | 0x40004000u;
						}
						HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h);
						HomeMenuDim((hm_addr)(uintptr_t)ref, w * 2, w, h);
						HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, a);
						HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, b);
						HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, c);
						HomeMenuDraw((hm_addr)(uintptr_t)ref, w * 2, w, h, c);
						if (memcmp(fb, ref, words * 4) != 0)
						{
							fprintf(stderr, "selection %d, %d, %d at %dx%d leaves a trace\n", a, b, c, w, h);
							return 1;
						}
						check_guards(mem, w, h);
						free(mem);
						free(mem2);
					}
	}
	{ /* other sizes stay inside their buffer: a smaller picture, a wider one, a short one, the smallest that fits */
		const int sizes[5][2] = {{512, 448}, {688, 480}, {640, 448}, {320, 240}, {640, 330}};
		int k, sel;
		for (k = 0; k < 5; k++)
			for (sel = 0; sel < HOME_ITEMS; sel++)
			{
				const int w = sizes[k][0], h = sizes[k][1];
				uint32_t *mem, *fb = make(w, h, &mem, 0xC880C880u);
				assert(HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h) == 1);
				assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, sel) == 1);
				check_guards(mem, w, h);
				free(mem);
			}
	}
	{ /* too small a picture: nothing is drawn or dimmed */
		const int w = 300, h = 480;
		uint32_t *mem, *fb = make(w, h, &mem, 0xC880C880u);
		size_t i;
		assert(HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, 0) == 0);
		assert(HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h) == 0);
		for (i = 0; i < (size_t)w / 2 * h; i++)
			assert(fb[i] == 0xC880C880u);
		free(mem);
	}
	{ /* The line length comes from the stride of the video interface, not from the pixels it reads (Code Veronica and
	     Evolution Worlds read 624 of 640). HSW values from their VIConfigure, then two shapes that are not double field. */
		static const struct { unsigned hsw; int interlaced, width, field_lines; unsigned pitch; int height; } c[] = {
			{ 0x2828, 0, 640, 480, 1280, 480 },	/* progressive */
			{ 0x2728, 0, 624, 480, 1280, 480 },	/* progressive, right edge cut */
			{ 0x2850, 1, 640, 240, 1280, 480 },	/* interlaced, double field frame buffer */
			{ 0x2750, 1, 624, 240, 1280, 480 },	/* the same, right edge cut */
			{ 0x2628, 0, 608, 480, 1280, 480 },	/* progressive, 608 columns (Code Veronica) */
			{ 0x2650, 1, 608, 240, 1280, 480 },	/* the same, double field */
			{ 0x2828, 1, 640, 240, 1280, 240 },	/* interlaced, single field: the buffer has 240 lines only */
			{ 0x1428, 0, 320, 480, 1280, 480 },	/* progressive, half the line shown: not double field */
		};
		unsigned k;
		for (k = 0; k < sizeof(c) / sizeof(c[0]); k++)
		{
			unsigned pitch = 0;
			int width = 0, height = 0;
			HomeMenuPicture(c[k].hsw, c[k].interlaced, c[k].field_lines, &width, &height, &pitch);
			assert(width == c[k].width && height == c[k].height && pitch == c[k].pitch);
		}
	}
	puts("test_home_menu: OK");
	return 0;
}
