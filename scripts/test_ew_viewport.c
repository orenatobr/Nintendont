/*
 * Host test of common/include/EwViewport.h with the words of the camera apply of Evolution Worlds (GEWE41, 0x8018E000):
 * the two fmuls that scale the left and right of the viewport by fbWidth / viWidth, and the fsubs that follows them.
 * The excerpt is the only part of the game copied here. The pattern was searched in the whole main.dol of GEWE41 and
 * found once (at 0x8018E0A0).
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "EwViewport.h"

/* 0x8018E09C .. 0x8018E0AC of the game: lfs f0; fmuls f3,f3,f31; fmuls f1,f1,f31; fsubs f5,f5,f8; fsubs f4,f4,f8 */
static const unsigned apply[5] = { 0xC01E0018, 0xEC6307F2, 0xEC2107F2, 0xECA54028, 0xEC844028 };
/* the pattern twice: not exactly one place, so nothing changes */
static const unsigned twice[8] = { 0xEC6307F2, 0xEC2107F2, 0xECA54028, 0x60000000, 0xEC6307F2, 0xEC2107F2, 0xECA54028, 0x60000000 };
static const unsigned none[4] = { 0xEC6307F2, 0xEC2107F2, 0x60000000, 0x60000000 };

int main(void)
{
	unsigned w[5];
	memcpy(w, apply, sizeof(w));
	assert(NinEwViewport(w, 5) == 1);
	assert(w[1] == 0xEC631828);	/* fsubs f3,f3,f3: left = 0 */
	assert(w[2] == 0xFC203890);	/* fmr f1,f7: right = fbWidth */
	assert(w[0] == 0xC01E0018 && w[3] == 0xECA54028 && w[4] == 0xEC844028);	/* the rest is untouched */

	unsigned t[8];
	memcpy(t, twice, sizeof(t));
	assert(NinEwViewport(t, 8) == 0 && t[0] == 0xEC6307F2);

	unsigned n[4];
	memcpy(n, none, sizeof(n));
	assert(NinEwViewport(n, 4) == 0 && n[0] == 0xEC6307F2);

	assert(NinEwViewport(w, 2) == 0);	/* too short to hold the pattern */
	printf("test_ew_viewport: ok\n");
	return 0;
}
