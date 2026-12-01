#include "HomeMenu.h"

/* YCbYCr words: two pixels each */
#define PANEL_COLOR 0x30803080u
#define WHITE 0xEB80EB80u
#define DARK 0x10801080u

/* 5 x 7 glyphs, one byte per row (top first), the left column is bit 4. The index is the place of the character in `charset`. */
static const char charset[] = "HOMECRWUonuteis ";
static const unsigned char glyphs[16][7] = {
	{0x11, 0x11, 0x11, 0x1F, 0x11, 0x11, 0x11}, /* H */
	{0x0E, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* O */
	{0x11, 0x1B, 0x15, 0x15, 0x11, 0x11, 0x11}, /* M */
	{0x1F, 0x10, 0x10, 0x1E, 0x10, 0x10, 0x1F}, /* E */
	{0x0E, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0E}, /* C */
	{0x1E, 0x11, 0x11, 0x1E, 0x14, 0x12, 0x11}, /* R */
	{0x11, 0x11, 0x11, 0x15, 0x15, 0x1B, 0x11}, /* W */
	{0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0E}, /* U */
	{0x00, 0x00, 0x0E, 0x11, 0x11, 0x11, 0x0E}, /* o */
	{0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11}, /* n */
	{0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0D}, /* u */
	{0x04, 0x04, 0x1F, 0x04, 0x04, 0x04, 0x03}, /* t */
	{0x00, 0x00, 0x0E, 0x11, 0x1F, 0x10, 0x0E}, /* e */
	{0x04, 0x00, 0x0C, 0x04, 0x04, 0x04, 0x0E}, /* i */
	{0x00, 0x00, 0x0F, 0x10, 0x0E, 0x01, 0x1E}, /* s */
	{0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00}, /* space */
};
static const char *const items[HOME_ITEMS] = {"Continue", "Reset", "Wii U Menu"};

int HomeMenuScale(int width, int height)
{
	int s = (width >= 560) ? 4 : 2;
	if (width < HOME_PANEL_W * s || height < HOME_PANEL_H * s)
		return 0;
	return s;
}

int HomeMenuMove(int sel, unsigned edges)
{
	int up = (edges & HOME_BTN_UP) != 0, down = (edges & HOME_BTN_DOWN) != 0;
	if (up == down)
		return sel;
	if (down)
		return (sel + 1) % HOME_ITEMS;
	return (sel + HOME_ITEMS - 1) % HOME_ITEMS;
}

int HomeMenuChoice(int sel, unsigned edges)
{
	if (edges & HOME_BTN_B)
		return HOME_ITEM_CONTINUE;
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

int HomeMenuDraw(hm_addr base, unsigned pitch, int width, int height, int sel)
{
	const int s = HomeMenuScale(width, height);
	int x0, y0, i;
	if (!s)
		return 0;
	x0 = ((width - HOME_PANEL_W * s) / 2) & ~1;
	y0 = (height - HOME_PANEL_H * s) / 2;
	/* the border in four strips and the inside once: no pixel is painted twice, the video interface scans them while they are written */
	fill(base, pitch, x0, y0, HOME_PANEL_W * s, s, WHITE);
	fill(base, pitch, x0, y0 + (HOME_PANEL_H - 1) * s, HOME_PANEL_W * s, s, WHITE);
	fill(base, pitch, x0, y0 + s, s, (HOME_PANEL_H - 2) * s, WHITE);
	fill(base, pitch, x0 + (HOME_PANEL_W - 1) * s, y0 + s, s, (HOME_PANEL_H - 2) * s, WHITE);
	fill(base, pitch, x0 + s, y0 + s, (HOME_PANEL_W - 2) * s, (HOME_PANEL_H - 2) * s, PANEL_COLOR);
	text(base, pitch, x0 + 6 * s, y0 + 5 * s, s, "HOME", WHITE);
	for (i = 0; i < HOME_ITEMS; i++)
	{
		const int row = y0 + 17 * s + i * 11 * s;
		const int on = (i == sel);
		if (on)
			fill(base, pitch, x0 + 4 * s, row, (HOME_PANEL_W - 8) * s, 11 * s, WHITE);
		text(base, pitch, x0 + 6 * s, row + 2 * s, s, items[i], on ? DARK : WHITE);
	}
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

/* Draws on the frame buffer the video interface scans now (tfbl is the base register that was read). */
static void draw(int sel, u32 tfbl)
{
	const u32 phys = (tfbl & 0x10000000) ? ((tfbl & 0x00FFFFFF) << 5) : (tfbl & 0x00FFFFFF);
	const u32 vtr_dcr = VI[0];
	const u32 picconf = VI[0x48 / 4] >> 16; /* words per line << 8 | stride, in 32 byte units */
	const int width = (int)(((picconf >> 8) & 0xFF) * 16);
	const u32 pitch = ((picconf >> 8) & 0xFF) * 32;
	int height = (int)((vtr_dcr >> 20) & 0x3FF);
	if (!(vtr_dcr & 4)) /* interlaced: the lines count is per field */
		height *= 2;
	if (!width || !height || phys + pitch * height > 0x01800000)
		return;
	HomeMenuDraw(0xC0000000 + phys, pitch, width, height, sel);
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
	int sel = 0, choice = -1, shown_sel = -1;
	u32 prev = 0, home_prev = 1; /* HOME is down: the press that opened the menu */
	u32 shown_tfbl = 0, frames = 0;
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
		prev = b;
		sel = HomeMenuMove(sel, edges);
		choice = HomeMenuChoice(sel, edges);
		if (home && !home_prev)
			choice = HOME_ITEM_CONTINUE;
		home_prev = home;
		/* only when something changed: the game is stopped, so the picture stays. A pass at about 100 ms covers a copy of the GPU
		   that was still running when the menu opened. */
		if (sel != shown_sel || VI[0x1C / 4] != shown_tfbl || frames == 3)
		{
			shown_sel = sel;
			shown_tfbl = VI[0x1C / 4];
			draw(sel, shown_tfbl);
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
