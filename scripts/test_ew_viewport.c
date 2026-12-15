/*
 * Host test of common/include/EwViewport.h with the words of the camera apply of Evolution Worlds (GEWE41, 0x8018E000):
 * the two fmuls of the viewport that scale the left and right by fbWidth / viWidth, and the fmuls of the scissor right
 * edge. The excerpts are the only part of the game copied here. Each pattern was searched in the whole main.dol of
 * GEWE41 and found once (viewport at 0x8018E0A0, scissor at 0x8018E174).
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "EwViewport.h"

/* 0x8018E09C .. 0x8018E0AC of the game: lfs f0; fmuls f3,f3,f31; fmuls f1,f1,f31; fsubs f5,f5,f8; fsubs f4,f4,f8 */
static const unsigned apply[5] = { 0xC01E0018, 0xEC6307F2, 0xEC2107F2, 0xECA54028, 0xEC844028 };
/* 0x8018E174 .. 0x8018E17C of the game: fmuls f30,f3,f31; fmuls f0,f2,f31; fsubs f31,f0,f30 */
static const unsigned scissor[3] = { 0xEFC307F2, 0xEC0207F2, 0xEFE0F028 };
/* the pattern twice: not exactly one place, so nothing changes */
static const unsigned twice[8] = { 0xEC6307F2, 0xEC2107F2, 0xECA54028, 0x60000000, 0xEC6307F2, 0xEC2107F2, 0xECA54028, 0x60000000 };
static const unsigned none[4] = { 0xEC6307F2, 0xEC2107F2, 0x60000000, 0x60000000 };

int main(void)
{
	unsigned w[5], s[3], t[8], n[4];

	memcpy(w, apply, sizeof(w));
	assert(NinEwViewport(w, 5) == 1);
	assert(w[1] == 0xEC631828);	/* fsubs f3,f3,f3: left = 0 */
	assert(w[2] == 0xFC203890);	/* fmr f1,f7: right = fbWidth */
	assert(w[0] == 0xC01E0018 && w[3] == 0xECA54028 && w[4] == 0xEC844028);	/* the rest is untouched */
	assert(NinEwViewport(w, 5) == 0);	/* the first place is gone */

	memcpy(s, scissor, sizeof(s));
	assert(NinEwScissor(s, 3) == 1);
	assert(s[0] == 0xEFC307F2 && s[1] == 0xFC001090 && s[2] == 0xEFE0F028);	/* fmr f0,f2 for the right edge: not f7, a call clobbers it */
	assert(NinEwScissor(s, 3) == 0);

	memcpy(t, twice, sizeof(t));
	assert(NinEwViewport(t, 8) == 0 && t[0] == 0xEC6307F2);
	assert(NinEwScissor(t, 8) == 0);

	memcpy(n, none, sizeof(n));
	assert(NinEwViewport(n, 4) == 0 && n[0] == 0xEC6307F2);
	assert(NinEwScissor(n, 4) == 0);

	assert(NinEwViewport(w, 2) == 0 && NinEwScissor(s, 2) == 0);	/* too short to hold the pattern */
	printf("test_ew_viewport: ok\n");
	return 0;
}
