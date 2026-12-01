/*
 * Draws the HOME menu over a test picture on the host and writes it as a PPM, to look at the layout without a console.
 * Run: scripts/preview_home_menu.sh [out_prefix] [width height]
 */
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include "HomeMenu.h"

static int clamp(int v) { return v < 0 ? 0 : (v > 255 ? 255 : v); }

static void write_ppm(const char *name, const uint32_t *fb, int w, int h)
{
	FILE *f = fopen(name, "wb");
	int x, y;
	fprintf(f, "P6\n%d %d\n255\n", w, h);
	for (y = 0; y < h; y++)
		for (x = 0; x < w; x++)
		{
			const uint32_t v = fb[y * (w / 2) + x / 2];
			const int Y = (x & 1) ? (int)((v >> 8) & 255) : (int)(v >> 24), cb = (int)((v >> 16) & 255) - 128, cr = (int)(v & 255) - 128;
			const int c = Y - 16;
			fputc(clamp((298 * c + 409 * cr + 128) >> 8), f);
			fputc(clamp((298 * c - 100 * cb - 208 * cr + 128) >> 8), f);
			fputc(clamp((298 * c + 516 * cb + 128) >> 8), f);
		}
	fclose(f);
}

int main(int argc, char **argv)
{
	const char *prefix = argc > 1 ? argv[1] : "home_menu";
	const int w = argc > 3 ? atoi(argv[2]) : 640, h = argc > 3 ? atoi(argv[3]) : 480;
	uint32_t *fb = malloc((size_t)w / 2 * h * 4);
	int sel, x, y;
	for (sel = 0; sel < HOME_ITEMS; sel++)
	{
		char name[256];
		for (y = 0; y < h; y++) /* a bright test picture: a sky, hills and a sun */
			for (x = 0; x < w; x += 2)
			{
				int Y = 110 + (y * 80) / h + ((x / 40 + y / 40) & 1) * 30, cb = 150 - y * 40 / h, cr = 110 + x * 40 / w;
				fb[y * (w / 2) + x / 2] = ((uint32_t)Y << 24) | ((uint32_t)cb << 16) | ((uint32_t)Y << 8) | (uint32_t)cr;
			}
		HomeMenuDim((hm_addr)(uintptr_t)fb, w * 2, w, h);
		HomeMenuDraw((hm_addr)(uintptr_t)fb, w * 2, w, h, sel);
		snprintf(name, sizeof name, "%s_%d.ppm", prefix, sel);
		write_ppm(name, fb, w, h);
	}
	free(fb);
	return 0;
}
