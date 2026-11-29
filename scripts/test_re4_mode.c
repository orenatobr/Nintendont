/*
 * Host test for NinPatchRe4Mode (common/include/Re4Mode.h). The words are the ones of the Scan448 log of
 * Resident Evil 4 USA (ndebug.log of fork.44, e.g. 0x3FDB4: 40820020 38600200 [388001C0] ...).
 * Run: scripts/test_re4_mode.sh
 */
#include <assert.h>
#include <stdio.h>
#include "Re4Mode.h"

int main(void)
{
	/* li r3,512; li r4,448 and li r3,640; li r4,448 become li r3,640; li r4,480 */
	unsigned a[] = {0x40820020, 0x38600200, 0x388001C0, 0x480E42A5};
	assert(NinPatchRe4Mode(a, 4) == 1 && a[1] == 0x38600280 && a[2] == 0x388001E0 && a[3] == 0x480E42A5);
	unsigned b[] = {0xC00B8904, 0x38600280, 0x388001C0, 0xFDA0001E};
	assert(NinPatchRe4Mode(b, 4) == 1 && b[1] == 0x38600280 && b[2] == 0x388001E0);
	/* li r4,448 with another word before it (the 640 comes after), or li r7,448, are left alone */
	unsigned c[] = {0x38600001, 0x480CA395, 0x388001C0, 0x38600280};
	assert(NinPatchRe4Mode(c, 4) == 0 && c[2] == 0x388001C0);
	unsigned d[] = {0x38A00000, 0x38C00200, 0x38E001C0, 0x4800C5F1};
	assert(NinPatchRe4Mode(d, 4) == 0 && d[2] == 0x38E001C0);
	/* two sites in one buffer */
	unsigned e[] = {0x38600200, 0x388001C0, 0x00000000, 0x38600280, 0x388001C0};
	assert(NinPatchRe4Mode(e, 5) == 2);
	puts("test_re4_mode: OK");
	return 0;
}
