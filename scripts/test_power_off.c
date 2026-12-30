/* Host test of common/include/PowerOff.h: which signals of a controller mean "power the console off". */
#include <assert.h>
#include "PowerOff.h"

int main(void)
{
	/* Wiimote and Pro Controller: only "about to power off" counts */
	assert(NinPowerOffHciReason(0x15));
	assert(!NinPowerOffHciReason(0x08)); /* connection timeout: out of range or batteries pulled */
	assert(!NinPowerOffHciReason(0x13)); /* remote user terminated */
	assert(!NinPowerOffHciReason(0x14)); /* low resources: batteries died */
	assert(!NinPowerOffHciReason(0x16)); /* terminated by the local host (Nintendont closing a 5th pad) */
	assert(!NinPowerOffHciReason(0x00));

	/* GamePad: bit 7 of byte 1 and nothing else of that byte */
	assert(NinPowerOffDrcByte(0x80));
	assert(NinPowerOffDrcByte(0xFF));
	assert(!NinPowerOffDrcByte(0x7F));
	assert(!NinPowerOffDrcByte(0x00));
	return 0;
}
