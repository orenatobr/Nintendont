/* Host test of common/include/SphinxCard.h. The words are the button dispatch of the Sphinx card dialog (GXPE78). */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "SphinxCard.h"

static const unsigned dispatch[] = {
	0x3C002000, 0x7C090000, 0x418200FC, 0x7C090040, 0x41810014, 0x3C001000, 0x7C090000, 0x418200F4,
	0x48000270, 0x3C004000, 0x7C090000, 0x41820014, 0x3C008000, 0x7C090000, 0x4182008C, 0x48000254,
};
#define N (sizeof(dispatch) / sizeof(dispatch[0]))

int main(void)
{
	unsigned w[N], i;

	/* "Manage Memory Card" (bit 0x20000000) now branches to the same place as Retry (bit 0x80000000) */
	memcpy(w, dispatch, sizeof(dispatch));
	assert(NinSphinxCard(w, N) == 1);
	assert(w[2] == 0x418200BC);
	assert(2 * 4 + (w[2] & 0xFFFC) == 14 * 4 + (w[14] & 0xFFFC));
	for(i = 0; i < N; i++)
		assert(i == 2 || w[i] == dispatch[i]);
	/* a second pass finds nothing */
	assert(NinSphinxCard(w, N) == 0);

	/* anything else is left alone */
	memcpy(w, dispatch, sizeof(dispatch));
	w[15] = 0x48000250;
	assert(NinSphinxCard(w, N) == 0 && w[2] == dispatch[2]);
	assert(NinSphinxCard(w, N - 1) == 0);
	assert(NinSphinxCard(w, 0) == 0);

	puts("SphinxCard: ok");
	return 0;
}
