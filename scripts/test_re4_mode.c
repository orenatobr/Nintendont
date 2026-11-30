/*
 * Host test for NinPatchRe4Mode (common/include/Re4Mode.h). The words and addresses are the ones of the real
 * Resident Evil 4 USA code (disassembly of the dump of fork.46).
 * Run: scripts/test_re4_mode.sh
 */
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "Re4Mode.h"

#define IDX(a) (((a) - 0x80003100u) / 4)

int main(void)
{
	unsigned count = 0x2B1180 / 4;
	unsigned *w = calloc(count, sizeof(unsigned));
	assert(w);
	w[IDX(0x8012406Cu)] = 0x7C681B78u;
	w[IDX(0x80124074u)] = 0x7C802378u;
	w[IDX(0x801181A8u)] = 0x38C00200u;
	w[IDX(0x801181ACu)] = 0x38E001C0u;
	w[IDX(0x80122ED4u)] = 0x3FC08044u;
	w[IDX(0x80123A04u)] = 0x3C008044u;
	w[IDX(0x80123A2Cu)] = 0x3D298044u;
	w[IDX(0x80123A40u)] = 0x3C800009u;
	w[IDX(0x80095DE8u)] = 0x5480043Eu;
	w[IDX(0x80095E00u)] = 0x3865FFFFu;
	w[IDX(0x800960B8u)] = 0x546705FEu;
	assert(NinPatchRe4Mode(w, count) == 8);
	assert(w[IDX(0x8012406Cu)] == 0x7C681B78u);	/* the width is the game one */
	assert(w[IDX(0x80124074u)] == 0x7C802378u);	/* EFB height left to the game (448) */
	assert(w[IDX(0x801181A8u)] == 0x38C00200u);	/* viewport width unchanged */
	assert(w[IDX(0x801181ACu)] == 0x38E001E0u);	/* li r7,480 */
	assert(w[IDX(0x80122ED4u)] == 0x3FC08041u && w[IDX(0x80123A04u)] == 0x3C008041u);	/* frame buffers from 0x80410000 */
	assert(w[IDX(0x80123A2Cu)] == 0x3D298041u && w[IDX(0x80123A40u)] == 0x3C800006u);	/* FIFO size 0x60000 */
	assert(w[IDX(0x80095DE8u)] == 0x38000038u && w[IDX(0x80095E00u)] == 0x3860014Fu);	/* copy top 56, height 336 */
	assert(w[IDX(0x800960B8u)] == 0x38E000B3u);	/* copy scale 179 */
	assert(NinPatchRe4Mode(w, count) == 0);	/* already patched: left alone */
	/* another version: one word differs, nothing is changed */
	w[IDX(0x8012406Cu)] = 0x7C681B78u;
	w[IDX(0x80124074u)] = 0x7C802378u;
	w[IDX(0x801181A8u)] = 0x38C00200u;
	w[IDX(0x801181ACu)] = 0x38E001C1u;
	w[IDX(0x80122ED4u)] = 0x3FC08044u;
	w[IDX(0x80123A04u)] = 0x3C008044u;
	w[IDX(0x80123A2Cu)] = 0x3D298044u;
	w[IDX(0x80123A40u)] = 0x3C800009u;
	w[IDX(0x80095DE8u)] = 0x5480043Eu;
	w[IDX(0x80095E00u)] = 0x3865FFFFu;
	w[IDX(0x800960B8u)] = 0x546705FEu;
	assert(NinPatchRe4Mode(w, count) == 0 && w[IDX(0x8012406Cu)] == 0x7C681B78u);
	/* a buffer too short to hold the sites */
	assert(NinPatchRe4Mode(w, 100) == 0);
	free(w);
	puts("test_re4_mode: OK");
	return 0;
}
