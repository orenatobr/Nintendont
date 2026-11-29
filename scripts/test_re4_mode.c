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
	assert(NinPatchRe4Mode(w, count) == 3);
	assert(w[IDX(0x8012406Cu)] == 0x39000280u);	/* li r8,640 */
	assert(w[IDX(0x80124074u)] == 0x380001E0u);	/* li r0,480 */
	assert(w[IDX(0x801181A8u)] == 0x38C00280u);	/* li r6,640 */
	assert(w[IDX(0x801181ACu)] == 0x38E001E0u);	/* li r7,480 */
	assert(NinPatchRe4Mode(w, count) == 0);	/* already patched: left alone */
	/* another version: one word differs, nothing is changed */
	w[IDX(0x8012406Cu)] = 0x7C681B78u;
	w[IDX(0x80124074u)] = 0x7C802378u;
	w[IDX(0x801181A8u)] = 0x38C00200u;
	w[IDX(0x801181ACu)] = 0x38E001C1u;
	assert(NinPatchRe4Mode(w, count) == 0 && w[IDX(0x8012406Cu)] == 0x7C681B78u);
	/* a buffer too short to hold the sites */
	assert(NinPatchRe4Mode(w, 100) == 0);
	free(w);
	puts("test_re4_mode: OK");
	return 0;
}
