/*
 * Host test for the keep hook of GXAdjustForOverscan (kernel/asm/VIOverscanKeepHook.S). The hook is PPC code, so the
 * words of its logic are mirrored here: the SDK function (fields as in the mode of the game, ver 16, in place) and the
 * hook around it. Run: scripts/test_overscan_keep.sh
 * A game that calls GXAdjustForOverscan(mode, mode, 0, 16) twice on the same mode object (Final Fantasy Crystal
 * Chronicles switches back to its first mode) gets efbHeight 420 with the old hook (449 - 2 * 16 * 449 / 480), and 449
 * with the hook that starts again from the 480 lines of the game when it finds its own result (the first lines of the
 * hook).
 */
#include <assert.h>
#include <stdio.h>

typedef struct { unsigned efb, xfb, yo, vh; } Mode;

/* GXAdjustForOverscan(rmin, rmout, hor 0, ver 16) in place: efb = efb - 2 * ver * efb / xfb, xfb, viHeight - 2 * ver, yo + ver */
static void sdkAdjust(Mode *m)
{
	unsigned ver = 16;
	m->efb = m->efb - (2 * ver * m->efb) / m->xfb;
	m->xfb = m->xfb - 2 * ver;
	m->vh = m->vh - 2 * ver;
	m->yo = m->yo + ver;
}

/* the hook: fix = 0 is the hook of 6.539 and before, fix = 1 the idempotent hook */
static void keepHook(Mode *m, int fix)
{
	Mode rmin;
	if(fix && m->efb == 449 && m->xfb == 480 && m->yo == 0 && m->vh == 480)
		m->efb = 480;			/* already filled by this hook: start again from the game's 480 lines */
	rmin = *m;				/* rmin == rmout: the video fields are saved before the call */
	sdkAdjust(m);
	m->xfb = rmin.xfb;			/* the video output keeps the frame buffer of the game */
	m->yo = rmin.yo;
	m->vh = rmin.vh;
	if(m->efb == 448 && m->xfb == 480)	/* 449 render lines give exactly 480 (copy scale 480 / 449) */
		m->efb = 449;
}

static Mode table(void)
{
	Mode m = {480, 480, 0, 480};		/* the 480 line table of the game (efb 480, xfb 480, origin 0, viHeight 480) */
	return m;
}

int main(void)
{
	Mode m, once;

	/* one call (Baten Kaitos, Metroid Prime and the first call of Crystal Chronicles): both hooks give 449 */
	m = table();
	keepHook(&m, 0);
	assert(m.efb == 449 && m.xfb == 480 && m.yo == 0 && m.vh == 480);
	once = m;
	m = table();
	keepHook(&m, 1);
	assert(m.efb == 449 && m.xfb == 480 && m.yo == 0 && m.vh == 480);
	assert(m.efb == once.efb && m.xfb == once.xfb && m.yo == once.yo && m.vh == once.vh);

	/* the second call on the same mode: the old hook leaves efb at 420, the idempotent hook gives the same 449 */
	m = table();
	keepHook(&m, 0);
	keepHook(&m, 0);
	assert(m.efb == 420 && m.xfb == 480 && m.yo == 0 && m.vh == 480);
	m = table();
	keepHook(&m, 1);
	keepHook(&m, 1);
	assert(m.efb == 449 && m.xfb == 480 && m.yo == 0 && m.vh == 480);
	m = table();
	for(int i = 0; i < 5; i++)
		keepHook(&m, 1);
	assert(m.efb == 449 && m.xfb == 480 && m.yo == 0 && m.vh == 480);

	/* the frame buffer of the game (xfb 480) and the render height of a 448 line table (xfb 448) do not take the fix */
	m = table();
	keepHook(&m, 1);
	m.xfb = 448;
	m.vh = 448;
	m.efb = 448;
	keepHook(&m, 1);
	assert(m.efb != 449);

	puts("test_overscan_keep: OK");
	return 0;
}
