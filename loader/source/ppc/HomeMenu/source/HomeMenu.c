#include "HomeMenu.h"
#include "HomeMenuAssets.h"
#include "WiiUAspect.h"

typedef struct { int y, cb, cr; } Col;

/* colors in YCbCr */
static const Col C_WHITE = {235, 128, 128};
static const Col C_BLACK = {16, 128, 128};
static const Col C_NAVY = {53, 152, 118};	/* text on the buttons */
static const Col C_GRAY = {77, 130, 128};	/* text on Close */
static const Col C_BLUE = {109, 173, 104};	/* ring and house of the icon */
static const Col C_LINE = {171, 128, 128};	/* thin line between a bar and the picture */
static const Col C_RING = {114, 185, 94};	/* outer ring of the lit button */

/* vertical gradient of a button: stops at 0, 128, 230 and 256 (of 256) down the button; the last one is the shadowed rim */
static const int STOPS[4] = {0, 128, 230, 256};
static const Col BIG[4] = {{224, 133, 124}, {205, 141, 119}, {174, 152, 113}, {135, 161, 110}};
static const Col CLOSE[4] = {{236, 128, 126}, {226, 130, 125}, {206, 134, 122}, {168, 141, 118}};

static int lerp(int a, int b, int t)
{
	return a + (((b - a) * t) >> 8);
}

static Col gradient(int t, int lit, const Col *stops)
{
	Col c;
	int k = 0;
	while (k < 2 && t > STOPS[k + 1])
		k++;
	c.y = lerp(stops[k].y, stops[k + 1].y, ((t - STOPS[k]) * 256) / (STOPS[k + 1] - STOPS[k]));
	c.cb = lerp(stops[k].cb, stops[k + 1].cb, ((t - STOPS[k]) * 256) / (STOPS[k + 1] - STOPS[k]));
	c.cr = lerp(stops[k].cr, stops[k + 1].cr, ((t - STOPS[k]) * 256) / (STOPS[k + 1] - STOPS[k]));
	if (lit) /* the lit button is brighter and a little less blue */
	{
		c.y = lerp(c.y, 245, 90);
		c.cb = lerp(c.cb, 128, 70);
		c.cr = lerp(c.cr, 128, 70);
	}
	return c;
}

void HomeMenuPicture(unsigned hsw, int interlaced, int field_lines, int *width, int *height, unsigned *pitch)
{
	const unsigned read = (hsw >> 8) & 0xFF, stride = hsw & 0xFF;
	/* double field: an interlaced frame buffer with both fields, so the stride steps over the line of the other one. The
	   pixels read can be fewer than the line holds (right edge cut, see CropRight.h), so they do not give its length. */
	const int doubled = interlaced && stride >= 2 * read;
	*width = (int)(read * 16);
	*height = doubled ? 2 * field_lines : field_lines;
	*pitch = (doubled ? stride / 2 : stride) * 32;
}

int HomeMenuScale(int width, int height)
{
	const int sc = (width * 256) / 640;
	if (sc < 128 || width < 320 || height < ((HOME_TOP_H + HOME_BOTTOM_H + HOME_BIG_H + 24) * sc + 255) / 256)
		return 0;
	return sc;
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

#define S(v) ((((v) * sc) + 128) >> 8)
#define EVEN(v) ((v) & ~1)

static unsigned word(Col c)
{
	return ((unsigned)c.y << 24) | ((unsigned)c.cb << 16) | ((unsigned)c.y << 8) | (unsigned)c.cr;
}

/* x and w stay even: the pixels go two at a time */
static void fill(hm_addr base, unsigned pitch, int x, int y, int w, int h, Col c)
{
	const unsigned wd = word(c);
	int i, j;
	for (j = y; j < y + h; j++)
	{
		volatile unsigned *p = (volatile unsigned *)(base + (hm_addr)j * pitch + (hm_addr)x * 2);
		for (i = 0; i < w / 2; i++)
			p[i] = wd;
	}
}

/* Two pixels at x (even) take the color c with the coverage aA and aB (0 to 256) over what is there. */
static void put2(hm_addr base, unsigned pitch, int x, int y, Col c, int aA, int aB)
{
	volatile unsigned *p = (volatile unsigned *)(base + (hm_addr)y * pitch + (hm_addr)x * 2);
	const unsigned w = *p;
	int y0 = (int)(w >> 24), cb = (int)((w >> 16) & 0xFF), y1 = (int)((w >> 8) & 0xFF), cr = (int)(w & 0xFF);
	const int am = (aA + aB) >> 1;
	y0 += ((c.y - y0) * aA) >> 8;
	y1 += ((c.y - y1) * aB) >> 8;
	cb += ((c.cb - cb) * am) >> 8;
	cr += ((c.cr - cr) * am) >> 8;
	*p = ((unsigned)y0 << 24) | ((unsigned)cb << 16) | ((unsigned)y1 << 8) | (unsigned)cr;
}

static unsigned isqrt(unsigned v)
{
	unsigned r = 0, b = 1u << 30;
	while (b > v)
		b >>= 2;
	while (b)
	{
		if (v >= r + b)
		{
			v -= r + b;
			r = (r >> 1) + b;
		}
		else
			r >>= 1;
		b >>= 2;
	}
	return r;
}

/* coverage (0 to 256) of the pixel x of a stadium w wide whose rounded end begins xl (8.8) inside the row */
static int cover(int x, int xl, int w)
{
	int l = (x + 1) * 256 - xl, r = (w - x) * 256 - xl;
	l = l < 0 ? 0 : (l > 256 ? 256 : l);
	r = r < 0 ? 0 : (r > 256 ? 256 : r);
	return l < r ? l : r;
}

/*
 * A stadium (a rectangle with ends that are half circles) w x h at x, y with antialiased edges. Painted with `flat` when it
 * is not NULL, else with the gradient of `stops` (`lit` brightens it); `alpha` (0 to 256) is how much of it shows.
 */
static void stadium_ex(hm_addr base, unsigned pitch, int x, int y, int w, int h, const Col *flat, const Col *stops, int lit, int alpha, int hard)
{
	const int r = h * 128; /* the radius, 8.8 */
	int i, j;
	for (j = 0; j < h; j++)
	{
		const int dy = (2 * j + 1 - h) * 128;
		const int xl = r - (int)isqrt((unsigned)(r * r - dy * dy));
		const Col c = flat ? *flat : gradient(h > 1 ? (j * 256) / (h - 1) : 0, lit, stops);
		for (i = 0; i < w; i += 2)
		{
			int a0 = (cover(i, xl, w) * alpha) >> 8, a1 = (cover(i + 1, xl, w) * alpha) >> 8;
			if (hard && (a0 | a1)) /* both pixels of a pair it touches, in full: the pair shares one chroma, which a half cover would mix with what was there */
				a0 = a1 = 256;
			if (a0 | a1)
				put2(base, pitch, x + i, y + j, c, a0, a1);
		}
	}
}

static void stadium(hm_addr base, unsigned pitch, int x, int y, int w, int h, const Col *flat, const Col *stops, int lit, int alpha)
{
	stadium_ex(base, pitch, x, y, w, h, flat, stops, lit, alpha, 0);
}

static int nibble(const unsigned char *row, int x)
{
	return (x & 1) ? (row[x >> 1] & 15) : (row[x >> 1] >> 4);
}

static int bmp_w(const HomeBitmap *b, int sc)
{
	return (b->w * sc + 128) >> 8;
}

/* A label: the alpha bitmap b in color c with its left edge at x and its vertical center at cy, scaled by sc. */
static void blit(hm_addr base, unsigned pitch, int x, int cy, int sc, const HomeBitmap *b, Col c)
{
	const int dw = bmp_w(b, sc), dh = (b->h * sc + 128) >> 8, rowbytes = (b->w + 1) / 2;
	const unsigned inv = 16777216u / (unsigned)sc; /* 65536 * 256 / sc: the step in the bitmap for a pixel of the picture */
	const int x0 = EVEN(x), y0 = cy - dh / 2;
	int i, j;
	for (j = 0; j < dh; j++)
	{
		int sy = (int)(((unsigned)j * inv) >> 16);
		const unsigned char *row;
		if (sy >= b->h)
			sy = b->h - 1;
		row = b->data + sy * rowbytes;
		for (i = 0; i < dw; i += 2)
		{
			const int sx0 = (int)(((unsigned)i * inv) >> 16), sx1 = (int)(((unsigned)(i + 1) * inv) >> 16);
			const int a0 = sx0 < b->w ? nibble(row, sx0) * 17 : 0, a1 = sx1 < b->w ? nibble(row, sx1) * 17 : 0;
			if (a0 | a1)
				put2(base, pitch, x0 + i, y0 + j, c, a0 + (a0 >> 7), a1 + (a1 >> 7));
		}
	}
}

/*
 * A pill (a stadium that is a button) w x h at x, y. It paints inside its own w x h and over an opaque base each time: first every pixel it can touch
 * in the rim color of the button, then, when it is lit, a blue ring and a white one inside the edge (rb and rw wide, rw in all), then the face inside
 * the rings. So a button that is not lit any more shows nothing of the ring (a ring outside the edge, over the game, could not be taken off again),
 * and drawing the same state twice gives the same picture. Returns how far the face is inside the edge.
 */
static int pill(hm_addr base, unsigned pitch, int x, int y, int w, int h, const Col *stops, int lit, int rb, int rw)
{
	const int in = lit ? rw : 0;
	stadium_ex(base, pitch, x, y, w, h, &stops[3], 0, 0, 256, 1);
	if (lit)
	{
		stadium(base, pitch, x, y, w, h, &C_RING, 0, 0, 256);
		stadium(base, pitch, x + rb, y + rb, w - 2 * rb, h - 2 * rb, &C_WHITE, 0, 0, 256);
	}
	stadium(base, pitch, x + in, y + in, w - 2 * in, h - 2 * in, 0, stops, lit, 256);
	return in;
}

/* A button with a gloss, its label and, when it is lit, a ring inside its edge. */
static void button(hm_addr base, unsigned pitch, int x, int y, int w, int h, int sc, const Col *stops, const HomeBitmap *label, Col ink, int lit)
{
	const int in = pill(base, pitch, x, y, w, h, stops, lit, EVEN(S(4)), EVEN(S(7)));
	{ /* the gloss: a lighter stadium in the upper half of the face */
		const int fx = x + in, fy = y + in, fw = w - 2 * in, fh = h - 2 * in;
		const int gx = EVEN(fx + fw / 14), gw = EVEN(fw - fw / 7), gy = fy + fh / 14, gh = (fh * 46) / 100;
		stadium(base, pitch, gx, gy, gw, gh, &C_WHITE, 0, 0, 78);
	}
	blit(base, pitch, x + (w - bmp_w(label, sc)) / 2, y + h / 2, sc, label, ink);
}

int HomeMenuDim(hm_addr base, unsigned pitch, int width, int height)
{
	const int sc = HomeMenuScale(width, height);
	int x, y;
	if (!sc)
		return 0;
	for (y = S(HOME_TOP_H); y < height - S(HOME_BOTTOM_H); y++)
	{
		volatile unsigned *p = (volatile unsigned *)(base + (hm_addr)y * pitch);
		const int k = (y & 1) ? 44 : 70; /* a quarter of the light on one line, a sixth on the next: scan lines */
		for (x = 0; x < width / 2; x++)
		{
			const unsigned w = p[x];
			int y0 = (int)(w >> 24), y1 = (int)((w >> 8) & 0xFF);
			y0 = (y0 > 16) ? 16 + (((y0 - 16) * k) >> 8) : 16;
			y1 = (y1 > 16) ? 16 + (((y1 - 16) * k) >> 8) : 16;
			p[x] = (w & 0x00FF00FFu) | ((unsigned)y0 << 24) | ((unsigned)y1 << 8);
		}
	}
	return 1;
}

int HomeMenuDraw(hm_addr base, unsigned pitch, int width, int height, int sel)
{
	const int sc = HomeMenuScale(width, height);
	int top, bot, line, pw, ph, gap, x0, y0, cw, ch, cx, cy;
	if (!sc)
		return 0;
	top = S(HOME_TOP_H);
	bot = S(HOME_BOTTOM_H);
	line = S(2) < 2 ? 2 : S(2);
	/* the bars, black, with a thin line where they meet the picture */
	fill(base, pitch, 0, 0, width, top - line, C_BLACK);
	fill(base, pitch, 0, top - line, width, line, C_LINE);
	fill(base, pitch, 0, height - bot, width, line, C_LINE);
	fill(base, pitch, 0, height - bot + line, width, bot - line, C_BLACK);
	blit(base, pitch, S(28), S(50), sc, &HM_TITLE, C_WHITE);
	blit(base, pitch, (width - bmp_w(&HM_HINT, sc)) / 2, height - bot / 2 + S(4), sc, &HM_HINT, C_WHITE);
	/* Close: a pale button at the top right with a house in a circle */
	cw = EVEN(S(HOME_CLOSE_W));
	ch = S(HOME_CLOSE_H);
	cx = EVEN(width - S(12) - cw);
	cy = S(26);
	pill(base, pitch, cx, cy, cw, ch, CLOSE, sel == HOME_ITEM_CLOSE, EVEN(S(3)), EVEN(S(6)));
	{
		const int ix = cx + S(8);
		blit(base, pitch, ix, cy + ch / 2, sc, &HM_ICON_DISC, C_WHITE);
		blit(base, pitch, ix, cy + ch / 2, sc, &HM_ICON_INK, C_BLUE);
		{ /* the label in the space right of the icon, a little to the left of the middle like the Wii one */
			const int ir = ix + bmp_w(&HM_ICON_DISC, sc);
			blit(base, pitch, ir + (cx + cw - S(10) - ir - bmp_w(&HM_CLOSE, sc)) / 2, cy + ch / 2, sc, &HM_CLOSE, C_GRAY);
		}
	}
	/* the two big buttons, side by side in the middle of the picture */
	pw = EVEN(S(HOME_BIG_W));
	ph = S(HOME_BIG_H);
	gap = EVEN(S(HOME_BIG_GAP));
	x0 = EVEN((width - (2 * pw + gap)) / 2);
	y0 = top + (height - top - bot - ph) / 2;
	button(base, pitch, x0, y0, pw, ph, sc, BIG, &HM_WIIU, C_NAVY, sel == HOME_ITEM_EXIT);
	button(base, pitch, x0 + pw + gap, y0, pw, ph, sc, BIG, &HM_RESET, C_NAVY, sel == HOME_ITEM_RESET);
	return 1;
}

#if !defined(HOME_MENU_HOST_TEST) || defined(HOME_MENU_FAKE_CONSOLE)
/* ---- the part that only runs on the console, in the context of the game (a host test fakes the console) ---- */
typedef unsigned char u8;
typedef unsigned short u16;
typedef unsigned int u32;

#ifdef HOME_MENU_FAKE_CONSOLE
extern u32 fake_padread(u32), fake_now(void);
extern volatile u32 fake_status, fake_vi[];
extern volatile u8 fake_pads[];
extern volatile u16 fake_dsp[];
#define DSP fake_dsp
#define PADREAD fake_padread
#define PAD_BUFF fake_pads
#define RESET_STATUS (&fake_status)
#define VI fake_vi
#else
#define PADREAD ((u32 (*)(u32))0x93000000)
#define PAD_BUFF ((volatile u8 *)0x93003100) /* 4 PADStatus of 12 bytes: u16 button, 4 sticks, 2 triggers, 2 analog, s8 err */
#define RESET_STATUS ((volatile u32 *)0xD3003420)
#define VI ((volatile u32 *)0xCC002000)
#define DSP ((volatile u16 *)0xCC005000)
#endif

/* how long the game stays stopped after it asked for its aspect: the kernel writes it after 250 ms, the picture needs a moment to settle */
#define HOME_ASPECT_SETTLE_MS 330

/* the audio DMA of the game: DSP register 0xCC005036 (index 27), bit 15 plays */
#define AUDIO_DMA 27
#define AUDIO_PLAY 0x8000

/* The game is stopped, so its audio DMA would play the last block over and over (the HOME noise of Killer7). */
static void silence(void)
{
	if (DSP[AUDIO_DMA] & AUDIO_PLAY)
		DSP[AUDIO_DMA] &= (u16)~AUDIO_PLAY;
}

static u32 now(void)
{
#ifdef HOME_MENU_FAKE_CONSOLE
	return fake_now();
#else
	u32 t;
	asm volatile("mftb %0" : "=r"(t));
	return t;
#endif
}

/* the time base runs at 60750 ticks per millisecond */
static void wait_ms(u32 ms)
{
	const u32 start = now();
	while ((u32)(now() - start) < ms * 60750u)
		;
}

/* Leaves a request in the status word and waits (up to 100 ms) for the kernel to take it. */
static void ask_kernel(u32 status)
{
	u32 i;
	*RESET_STATUS = status;
	for (i = 0; i < 100 && *RESET_STATUS == status; i++)
		wait_ms(1);
	if (*RESET_STATUS == status)
		*RESET_STATUS = 0;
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
	HomeMenuPicture(VI[0x48 / 4] >> 16, !(vtr_dcr & 4), (int)((vtr_dcr >> 20) & 0x3FF), width, height, pitch);
	*base = 0xC0000000 + phys;
	return *width && *height && phys + *pitch * *height <= 0x01800000;
}

/* Paints the frame buffer the video interface scans black (YCbYCr: Y 16, Cb and Cr 128). The game is stopped, so nothing draws over it
   until the game runs again. */
static void black(void)
{
	hm_addr base;
	u32 pitch;
	int w, h, x, y;
	if (!screen(&base, &pitch, &w, &h))
		return;
	for (y = 0; y < h; y++)
	{
		volatile u32 *p = (volatile u32 *)(base + (hm_addr)y * pitch);
		for (x = 0; x < w / 2; x++)
			p[x] = 0x10801080u;
	}
}

/* Returns when no button and no HOME is held, so the press that closed the menu does not reach the game. */
static void wait_released(void)
{
	u32 i;
	for (i = 0; i < 120; i++)
	{
		u32 r;
		silence();
		r = PADREAD(1);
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
	const u32 playing = DSP[AUDIO_DMA] & AUDIO_PLAY;
	silence();
	ask_kernel(NIN_STATUS_ASPECT_SCREEN); /* the menu is 16:9 whatever the game asks for */
	wait_ms(HOME_ASPECT_SETTLE_MS); /* the Wii U needs a moment to change the aspect: nothing is drawn before, or the menu would show 4:3 first */
	{
		const u32 r = PADREAD(1);
		prev = buttons();
		home_prev = (r >> 31);
	}
	while (choice < 0)
	{
		silence(); /* the audio interrupt of the game may start a block again */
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
	/* on exit the kernel restores the value of the console by itself */
	if (choice == HOME_ITEM_RESET)
	{
		ask_kernel(NIN_STATUS_ASPECT_GAME); /* the game restarts: nothing of the menu is left to hide */
		/* the same status as the reset combo: the kernel raises the reset interrupt and sends the button */
		*RESET_STATUS = 0x3DEA;
		wait_ms(300);
		*RESET_STATUS = 0;
	}
	wait_released();
	neutral_pads();
	if (playing && choice != HOME_ITEM_EXIT)
		DSP[AUDIO_DMA] |= AUDIO_PLAY;
	/* last: the picture goes black first, then the aspect of the game is asked for (the kernel writes it a quarter of a second later) and
	   the game stays stopped until it is in place, so the stretched 16:9 picture of a 4:3 game never shows when the menu closes */
	if (choice != HOME_ITEM_EXIT && choice != HOME_ITEM_RESET)
	{
		black();
		ask_kernel(NIN_STATUS_ASPECT_GAME);
		wait_ms(HOME_ASPECT_SETTLE_MS);
	}
	return (choice == HOME_ITEM_EXIT) ? HOME_EXIT : HOME_CONTINUE;
}
#endif
