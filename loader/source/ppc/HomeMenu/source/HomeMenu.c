#include "HomeMenu.h"

/* YCbYCr words: two pixels each (Y0 Cb Y1 Cr) */
#define BLACK 0x10801080u
#define WHITE 0xEB80EB80u
#define BTN 0xA088A078u		/* light blue, the buttons */
#define BTN_ON 0xEB80EB80u	/* the lit button */
#define RING 0x60B86070u	/* blue ring round the lit button */
#define INK 0x30A03080u		/* dark blue text on the buttons */

/* 5 x 7 glyphs, one byte per row (top first), the left column is bit 4. The index is the place of the character in `charset`. */
static const char charset[] = "HOMECRWUNonutelisd ";
static const unsigned char glyphs[19][7] = {
	{0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* H */
	{0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O */
	{0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M */
	{0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E */
	{0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C */
	{0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R */
	{0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, /* W */
	{0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U */
	{0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11}, /* N */
	{0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E}, /* o */
	{0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11}, /* n */
	{0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D}, /* u */
	{0x04, 0x04, 0x1F, 0x04, 0x04, 0x04, 0x03}, /* t */
	{0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E}, /* e */
	{0x0C, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0E}, /* l */
	{0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E}, /* i */
	{0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E}, /* s */
	{0x01, 0x01, 0x0F, 0x11, 0x11, 0x13, 0x0D}, /* d */
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* space */
};

int HomeMenuScale(int width, int height)
{
	if (width >= (HOME_BIG_W * 2 + HOME_BIG_GAP) * 4 + 8 && height >= 63 * 4)
		return 4;
	if (width >= (HOME_BIG_W * 2 + HOME_BIG_GAP) * 2 + 8 && height >= 63 * 2)
		return 2;
	return 0;
}

int HomeMenuMove(int sel, unsigned edges)
{
	int prev = (edges & (HOME_BTN_LEFT | HOME_BTN_UP)) != 0, next = (edges & (HOME_BTN_RIGHT | HOME_BTN_DOWN)) != 0;
	if (prev == next)
		return sel;
	if (next)
		return (sel + 1) % HOME_ITEMS;
	return (sel + HOME_ITEMS - 1) % HOME_ITEMS;
}

int HomeMenuChoice(int sel, unsigned edges)
{
	if (edges & HOME_BTN_B)
		return HOME_ITEM_CLOSE;
	if (edges & HOME_BTN_A)
		return sel;
	return -1;
}

/* x and w stay even: the pixels go two at a time */
static void fill(hm_addr base, unsigned pitch, int x, int y, int w, int h, unsigned word)
{
	int i, j;
	for (j = y; j < y + h; j++)
	{
		volatile unsigned *p = (volatile unsigned *)(base + (hm_addr)j * pitch + (hm_addr)x * 2);
		for (i = 0; i < w / 2; i++)
			p[i] = word;
	}
}

static int text_w(const char *str, int s)
{
	int n = 0;
	while (str[n])
		n++;
	return n ? n * 6 * s - s : 0;
}

static void text(hm_addr base, unsigned pitch, int x, int y, int s, const char *str, unsigned color)
{
	for (; *str; str++, x += 6 * s)
	{
		int g = 0, r, c;
		while (charset[g] && charset[g] != *str)
			g++;
		if (!charset[g])
			continue;
		for (r = 0; r < 7; r++)
			for (c = 0; c < 5; c++)
				if (glyphs[g][r] & (0x10 >> c))
					fill(base, pitch, x + c * s, y + r * s, s, s, color);
	}
}

/* A button with rounded ends: the rows of the first three units are drawn shorter. w and h are multiples of s. */
static void pill(hm_addr base, unsigned pitch, int x, int y, int w, int h, int s, unsigned color)
{
	const int rows = h / s;
	int b;
	for (b = 0; b < rows; b++)
	{
		const int d = (b < rows - 1 - b) ? b : rows - 1 - b;
		const int inset = (d == 0) ? 3 * s : (d == 1) ? 2 * s : (d == 2) ? s : 0;
		fill(base, pitch, x + inset, y + b * s, w - 2 * inset, s, color);
	}
}

static void button(hm_addr base, unsigned pitch, int x, int y, int w, int h, int s, const char *label, int on)
{
	if (on)
	{
		pill(base, pitch, x, y, w, h, s, RING);
		pill(base, pitch, x + s, y + s, w - 2 * s, h - 2 * s, s, BTN_ON);
	}
	else
		pill(base, pitch, x, y, w, h, s, BTN);
	text(base, pitch, x + (((w - text_w(label, s)) / 2) & ~1), y + (((h - 7 * s) / 2) & ~1), s, label, INK);
}

int HomeMenuDim(hm_addr base, unsigned pitch, int width, int height)
{
	const int s = HomeMenuScale(width, height);
	int x, y;
	if (!s)
		return 0;
	for (y = HOME_TOP_H * s; y < height - HOME_BOTTOM_H * s; y++)
	{
		volatile unsigned *p = (volatile unsigned *)(base + (hm_addr)y * pitch);
		for (x = 0; x < width / 2; x++)
		{
			const unsigned w = p[x];
			unsigned y0 = w >> 24, y1 = (w >> 8) & 0xFF;
			y0 = (y0 > 16) ? 16 + (((y0 - 16) * 3) >> 3) : 16; /* 3/8 of the light above black */
			y1 = (y1 > 16) ? 16 + (((y1 - 16) * 3) >> 3) : 16;
			p[x] = (w & 0x00FF00FFu) | (y0 << 24) | (y1 << 8);
		}
	}
	return 1;
}

int HomeMenuDraw(hm_addr base, unsigned pitch, int width, int height, int sel)
{
	const int s = HomeMenuScale(width, height);
	int x0, y0;
	if (!s)
		return 0;
	/* the bars: black, full width */
	fill(base, pitch, 0, 0, width, HOME_TOP_H * s, BLACK);
	fill(base, pitch, 0, height - HOME_BOTTOM_H * s, width, HOME_BOTTOM_H * s, BLACK);
	text(base, pitch, 8 * s, 4 * s, s, "HOME Menu", WHITE);
	text(base, pitch, 8 * s, height - HOME_BOTTOM_H * s + ((HOME_BOTTOM_H - 7) / 2) * s, s, "Nintendont", WHITE);
	button(base, pitch, width - 8 * s - HOME_CLOSE_W * s, 2 * s, HOME_CLOSE_W * s, HOME_CLOSE_H * s, s, "Close", sel == HOME_ITEM_CLOSE);
	/* the two big buttons, side by side in the middle */
	x0 = ((width - (HOME_BIG_W * 2 + HOME_BIG_GAP) * s) / 2) & ~1;
	y0 = HOME_TOP_H * s + (height - (HOME_TOP_H + HOME_BOTTOM_H) * s - HOME_BIG_H * s) / 2;
	button(base, pitch, x0, y0, HOME_BIG_W * s, HOME_BIG_H * s, s, "Wii U Menu", sel == HOME_ITEM_EXIT);
	button(base, pitch, x0 + (HOME_BIG_W + HOME_BIG_GAP) * s, y0, HOME_BIG_W * s, HOME_BIG_H * s, s, "Reset", sel == HOME_ITEM_RESET);
	return 1;
}

#ifndef HOME_MENU_HOST_TEST
/* ---- the part that only runs on the console, in the context of the game ---- */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#define PADREAD ((u32 (*)(u32))0x93000000)
#define PAD_BUFF ((volatile u8 *)0x93003100) /* 4 PADStatus of 12 bytes: u16 button, 4 sticks, 2 triggers, 2 analog, s8 err */
#define RESET_STATUS ((volatile u32 *)0xD3003420)
#define VI ((volatile u32 *)0xCC002000)

static u32 now(void)
{
	u32 t;
	asm volatile("mftb %0" : "=r"(t));
	return t;
}

/* the time base runs at 60750 ticks per millisecond */
static void wait_ms(u32 ms)
{
	const u32 start = now();
	while ((u32)(now() - start) < ms * 60750u)
		;
}

static u32 buttons(void)
{
	u32 b = 0;
	int c;
	for (c = 0; c < 4; c++)
		b |= *(volatile u16 *)(PAD_BUFF + c * 12);
	return b;
}

/* the game must not see the buttons used in the menu */
static void neutral_pads(void)
{
	int c, i;
	for (c = 0; c < 4; c++)
		for (i = 0; i < 10; i++)
			PAD_BUFF[c * 12 + i] = 0;
}

/* The frame buffer the video interface scans now, as an uncached address, and its size. 0 when it cannot be told. */
static int screen(hm_addr *base, u32 *pitch, int *width, int *height)
{
	const u32 tfbl = VI[0x1C / 4];
	const u32 phys = (tfbl & 0x10000000) ? ((tfbl & 0x00FFFFFF) << 5) : (tfbl & 0x00FFFFFF);
	const u32 vtr_dcr = VI[0];
	const u32 picconf = VI[0x48 / 4] >> 16; /* words per line << 8 | stride, in 32 byte units */
	int h = (int)((vtr_dcr >> 20) & 0x3FF);
	if (!(vtr_dcr & 4)) /* interlaced: the lines count is per field */
		h *= 2;
	*width = (int)(((picconf >> 8) & 0xFF) * 16);
	*pitch = ((picconf >> 8) & 0xFF) * 32;
	*height = h;
	*base = 0xC0000000 + phys;
	return *width && h && phys + *pitch * h <= 0x01800000;
}

/* Returns when no button and no HOME is held, so the press that closed the menu does not reach the game. */
static void wait_released(void)
{
	u32 i;
	for (i = 0; i < 120; i++)
	{
		const u32 r = PADREAD(1);
		if (!(r & 0x80000000) && !buttons())
			return;
		wait_ms(16);
	}
}

u32 HomeMenu(void)
{
	int sel = HOME_ITEM_EXIT, choice = -1, shown_sel = -1;
	u32 prev = 0, home_prev = 1; /* HOME is down: the press that opened the menu */
	u32 shown_tfbl = 0, dimmed_tfbl = 0, frames = 0;
	{
		const u32 r = PADREAD(1);
		prev = buttons();
		home_prev = (r >> 31);
	}
	while (choice < 0)
	{
		const u32 r = PADREAD(1);
		const u32 b = buttons();
		const u32 home = r >> 31;
		const u32 edges = b & ~prev;
		const u32 tfbl = VI[0x1C / 4];
		prev = b;
		sel = HomeMenuMove(sel, edges);
		choice = HomeMenuChoice(sel, edges);
		if (home && !home_prev)
			choice = HOME_ITEM_CLOSE;
		home_prev = home;
		/* only when something changed: the game is stopped, so the picture stays. A pass at about 100 ms redraws the
		   buttons over a copy of the GPU that was still running when the menu opened. The dimming goes once per frame buffer, because
		   it darkens what it finds. */
		if (sel != shown_sel || tfbl != shown_tfbl || frames == 3)
		{
			hm_addr base;
			u32 pitch;
			int w, h;
			if (screen(&base, &pitch, &w, &h))
			{
				if (tfbl != dimmed_tfbl)
				{
					HomeMenuDim(base, pitch, w, h);
					dimmed_tfbl = tfbl;
				}
				HomeMenuDraw(base, pitch, w, h, sel);
			}
			shown_sel = sel;
			shown_tfbl = tfbl;
		}
		frames++;
		if (choice < 0)
			wait_ms(33);
	}
	if (choice == HOME_ITEM_RESET)
	{
		/* the same status as the reset combo: the kernel raises the reset interrupt and sends the button */
		*RESET_STATUS = 0x3DEA;
		wait_ms(300);
		*RESET_STATUS = 0;
	}
	wait_released();
	neutral_pads();
	return (choice == HOME_ITEM_EXIT) ? HOME_EXIT : HOME_CONTINUE;
}
#endif
