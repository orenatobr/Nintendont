/*
 * Host test for NinPatchBgeMode (common/include/BgeMode.h). The words and addresses are the ones of the real
 * Beyond Good & Evil USA code (disassembly of the dump of the diagnostic build 74139d7f944d).
 * Run: scripts/test_bge_mode.sh
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "BgeMode.h"

#define IDX(a) (((a) - 0x80003100u) / 4)

int main(void)
{
	unsigned count = 0x4093A0 / 4;
	unsigned *w = calloc(count, sizeof(unsigned));
	assert(w);
	w[IDX(0x8021D438u)] = 0x548451AAu;
	w[IDX(0x8021D42Cu)] = 0x3805FFFFu;
	w[IDX(0x8021D770u)] = 0x546605FEu;
	assert(NinPatchBgeMode(w, count) == 3);
	assert(w[IDX(0x8021D438u)] == 0x6084B000u);	/* ori r4,r4,0xB400: top 44 */
	assert(w[IDX(0x8021D42Cu)] == 0x3800018Bu);	/* li r0,395: height 396 minus 1 */
	assert(w[IDX(0x8021D770u)] == 0x38C000D3u);	/* li r6,211: scale 256 * 396 / 480 */
	assert(NinPatchBgeMode(w, count) == 0);	/* already patched: left alone */
	/* another version: one word differs, nothing is changed */
	w[IDX(0x8021D438u)] = 0x548451AAu;
	w[IDX(0x8021D42Cu)] = 0x3805FFFFu;
	w[IDX(0x8021D770u)] = 0x546605FFu;
	assert(NinPatchBgeMode(w, count) == 0 && w[IDX(0x8021D438u)] == 0x548451AAu);
	/* a buffer too short to hold the sites */
	assert(NinPatchBgeMode(w, 100) == 0);
	free(w);
	puts("test_bge_mode: OK");
	return 0;
}
