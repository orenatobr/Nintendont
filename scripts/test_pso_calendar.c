/* Host test of common/include/PsoCalendar.h. The words are the answer handler of the PSO calendar prompt (GPOE8P). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "PsoCalendar.h"

static const unsigned handler[] = {
	0x2C030001, 0x4182002C, 0x40800034, 0x2C030000, 0x40800008, 0x48000028, 0x38000001, 0x7FE3FB78,
	0x901F005C, 0x38800018, 0x4BFFF811, 0x48000010, 0x7FE3FB78, 0x3880000C,
};
#define N (sizeof(handler) / sizeof(handler[0]))

int main(void)
{
	unsigned w[2 * N], i;

	/* YES (result 0) takes the same branch as NO */
	memcpy(w, handler, sizeof(handler));
	assert(NinPsoCalendar(w, N) == 1);
	assert(w[4] == 0x40800020);
	for(i = 0; i < N; i++)
		assert(i == 4 || w[i] == handler[i]);
	/* a second pass finds nothing */
	assert(NinPsoCalendar(w, N) == 0);

	/* the call target differs between builds of the game */
	memcpy(w, handler, sizeof(handler));
	w[10] = 0x4BFFF001;
	assert(NinPsoCalendar(w, N) == 1);

	/* anything else is left alone */
	memcpy(w, handler, sizeof(handler));
	w[13] = 0x3880000D;
	assert(NinPsoCalendar(w, N) == 0 && w[4] == handler[4]);
	assert(NinPsoCalendar(w, N - 1) == 0);
	assert(NinPsoCalendar(w, 0) == 0);

	/* two matches are patched, one per place */
	memcpy(w, handler, sizeof(handler));
	memcpy(w + N, handler, sizeof(handler));
	assert(NinPsoCalendar(w, 2 * N) == 2);

	puts("PsoCalendar: ok");
	return 0;
}
