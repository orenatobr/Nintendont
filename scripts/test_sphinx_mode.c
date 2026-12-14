/*
 * Host test for NinPatchSphinxMode (common/include/SphinxMode.h). The addresses and words are the ones of the real
 * Sphinx and the Cursed Mummy code (GXPE, DOL of the WUP). The copy numbers are the ones the Unicorn run of the mode
 * builder gave (analysis GXPE, t7/t8).
 * Run: scripts/test_sphinx_mode.sh
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "SphinxMode.h"

#define IDX(a) (((a) - 0x80003100u) / 4)

int main(void)
{
	unsigned count = 0x3A7C00 / 4;
	unsigned *w = calloc(count, sizeof(unsigned));
	double scale, lines;
	assert(w);
	w[IDX(0x80248C60u)] = 0xA0DE0006u;	/* lhz r6,6(r30) */
	w[IDX(0x80248C64u)] = 0x38800000u;	/* li r4,0 */
	w[IDX(0x80248C7Cu)] = 0xA07E0006u;	/* lhz r3,6(r30) */
	w[IDX(0x802652F0u)] = 0xA0DE0006u;	/* lhz r6,6(r30) */
	w[IDX(0x802652F4u)] = 0x38800000u;	/* li r4,0 */
	w[IDX(0x80265310u)] = 0xA01E0006u;	/* lhz r0,6(r30) */
	assert(NinPatchSphinxMode(w, count) == 6);
	assert(w[IDX(0x80248C60u)] == 0x38C001C0u);	/* li r6,448: copy height */
	assert(w[IDX(0x80248C64u)] == 0x38800010u);	/* li r4,16: copy top */
	assert(w[IDX(0x80248C7Cu)] == 0x386001C1u);	/* li r3,449: scale efb */
	assert(w[IDX(0x802652F0u)] == 0x38C001C0u && w[IDX(0x802652F4u)] == 0x38800010u);
	assert(w[IDX(0x80265310u)] == 0x380001C1u);
	assert(NinPatchSphinxMode(w, count) == 0);	/* already patched: left alone */
	/* the numbers: scale = (u32)(256 / (xfb / efb)) with efb 449, xfb 480 */
	scale = 256.0 / (480.0 / 449.0);
	assert((unsigned)scale == 239);
	lines = 448.0 * 256.0 / 239.0;			/* lines written to the XFB by the copy */
	assert(lines <= 480.0 && lines > 479.0);
	assert(16 + 448 <= 480);			/* the copy reads inside the 480 line EFB */
	assert(448.0 * 256.0 / 238.0 > 480.0);		/* efb 448 would give 238 and overrun the frame: the reason for 449 */
	/* another version: one word differs, nothing is changed */
	w[IDX(0x80248C60u)] = 0xA0DE0006u;
	w[IDX(0x80248C64u)] = 0x38800000u;
	w[IDX(0x80248C7Cu)] = 0xA07E0006u;
	w[IDX(0x802652F0u)] = 0xA0DE0006u;
	w[IDX(0x802652F4u)] = 0x38800000u;
	w[IDX(0x80265310u)] = 0xA01E0007u;
	assert(NinPatchSphinxMode(w, count) == 0 && w[IDX(0x80248C60u)] == 0xA0DE0006u);
	/* a buffer too short to hold the sites */
	assert(NinPatchSphinxMode(w, 100) == 0);
	free(w);
	puts("test_sphinx_mode: OK");
	return 0;
}
