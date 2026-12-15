/*
 * Host test for NinPatchSfaMode (common/include/SfaMode.h). The addresses and words are the ones of the real Star Fox
 * Assault code (GF7E, DOL of the WUP). The copy numbers are the ones the Unicorn run of the boot render setup gave
 * (analysis GF7E, gx.py): BP 0x4E 0x100 before the patch, 0xEF after it.
 * Run: scripts/test_sfa_mode.sh
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "SfaMode.h"

#define IDX(a) (((a) - 0x80003100u) / 4)

int main(void)
{
	unsigned count = 0x388580 / 4;
	unsigned *w = calloc(count, sizeof(unsigned));
	double scale, lines;
	assert(w);
	w[IDX(0x80174014u)] = 0x38800000u;	/* li r4,0: copy top */
	w[IDX(0x8017401Cu)] = 0xA0C60006u;	/* lhz r6,6(r6): copy height */
	w[IDX(0x80156544u)] = 0xA01E0006u;	/* lhz r0,6(r30): efb of the copy scale */
	assert(NinPatchSfaMode(w, count) == 3);
	assert(w[IDX(0x80174014u)] == 0x38800010u);	/* li r4,16: copy top */
	assert(w[IDX(0x8017401Cu)] == 0x38C001C0u);	/* li r6,448: copy height */
	assert(w[IDX(0x80156544u)] == 0x380001C1u);	/* li r0,449: efb of the scale */
	assert(NinPatchSfaMode(w, count) == 0);		/* already patched: left alone */
	/* the numbers: scale = (u32)(256 / (xfb / efb)) with efb 449, xfb 480 */
	scale = 256.0 / (480.0 / 449.0);
	assert((unsigned)scale == 239);
	lines = 448.0 * 256.0 / 239.0;			/* lines written to the XFB by the copy */
	assert(lines <= 480.0 && lines > 479.0);
	assert(16 + 448 <= 480);			/* the copy reads inside the 480 line EFB */
	assert(448.0 * 256.0 / 238.0 > 480.0);		/* efb 448 would give 238 and overrun the frame */
	/* another version: one word differs, nothing is changed */
	w[IDX(0x80174014u)] = 0x38800000u;
	w[IDX(0x8017401Cu)] = 0xA0C60006u;
	w[IDX(0x80156544u)] = 0xA01E0007u;
	assert(NinPatchSfaMode(w, count) == 0 && w[IDX(0x80174014u)] == 0x38800000u);
	/* a buffer too short to hold the sites */
	assert(NinPatchSfaMode(w, 100) == 0);
	free(w);
	puts("test_sfa_mode: OK");
	return 0;
}
