/* Host test of common/include/PadRumble.h */
#include <assert.h>
#include <stdio.h>
#include "PadRumble.h"

int main(void)
{
	assert(NinRumbleOf(0, 1) == 1);		/* the GamePad player rumbles, the other controller follows */
	assert(NinRumbleOf(0, 2) == 2);		/* and stops with it */
	assert(NinRumbleOf(0, 0) == 0);
	assert(NinRumbleOf(1, 0) == 1);		/* its own player wins */
	assert(NinRumbleOf(2, 1) == 2);
	assert(NinRumbleOf(1, 1) == 1);
	assert(NinRumbleOf(0x101, 0) == 1);	/* only the two low bits count */
	puts("pad rumble: ok");
	return 0;
}
