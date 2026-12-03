/* Host test of common/include/WiiUAspect.h: the aspect of the screens of Nintendont and of the game. */
#include <assert.h>
#include <stdio.h>
#include "WiiUAspect.h"

int main(void)
{
	const unsigned boot169 = 0x30000004, boot43 = 0x30000002;

	/* console set to 16:9: the screens of Nintendont keep what the console booted with */
	assert(NinScreenAspect(1, boot169) == boot169);
	/* a 4:3 game (Wii U Widescreen off) gets 4:3, a widescreen game keeps the console value */
	assert(NinGameAspect(0, 1, boot169) == NIN_ASPECT_4_3);
	assert(NinGameAspect(1, 1, boot169) == boot169);

	/* console set to 4:3: the screens of Nintendont are 16:9 all the same */
	assert(NinScreenAspect(0, boot43) == NIN_ASPECT_16_9);
	assert(NinGameAspect(1, 0, boot43) == NIN_ASPECT_16_9);
	assert(NinGameAspect(0, 0, boot43) == boot43);

	puts("wiiu aspect: ok");
	return 0;
}
