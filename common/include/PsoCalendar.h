#ifndef __PSO_CALENDAR_H__
#define __PSO_CALENDAR_H__

/*
 * Phantasy Star Online, first start without its System file: "Please set the date and time correctly [...] Would you like
 * to return to the Calendar Screen?" YES asks for the GameCube menu (OSResetSystem, hot reset with forceMenu). Nintendont
 * has no GameCube menu, so the screen stays black. The date comes from the console clock; both answers go on with the game.
 *
 * Answer handler of the prompt (GPOE8P psov3.dol 0x802E25C0):
 *   cmpwi r3,1 ; beq NO ; bge end ; cmpwi r3,0 ; bge YES ; b end
 *   YES: li r0,1 ; mr r3,r31 ; stw r0,92(r31) ; li r4,24 (leave) ; bl SetState ; b end
 *   NO:  mr r3,r31 ; li r4,12 (create the System file)
 * The patch points "bge YES" at NO.
 */

/* Patches the handler in an array of instruction words. Returns the number of places changed. */
static inline unsigned NinPsoCalendar(volatile unsigned *w, unsigned count)
{
	static const unsigned code[] = {
		0x2C030001, 0x4182002C, 0x40800034, 0x2C030000, 0x40800008, 0x48000028, 0x38000001, 0x7FE3FB78,
		0x901F005C, 0x38800018, 0, 0x48000010, 0x7FE3FB78, 0x3880000C,
	};
	const unsigned n = sizeof(code) / sizeof(code[0]), call = 10;
	unsigned i, k, found = 0;
	for(i = 0; i + n <= count; i++)
	{
		for(k = 0; k < n; k++)
			if(k == call ? (w[i + k] & 0xFC000003) != 0x48000001 : w[i + k] != code[k])
				break;
		if(k == n)
		{
			w[i + 4] = 0x40800020;	/* bge NO */
			found++;
		}
	}
	return found;
}

#endif
