#ifndef __WIIU_ASPECT_H__
#define __WIIU_ASPECT_H__

/*
 * The aspect of the picture the Wii U makes out of the vWii signal, set with the DMCU register 0xd8006a0.
 * The screens of Nintendont (Loading, HOME menu) have the aspect of the game: what its Wii U Widescreen
 * option asks for (the game ini AspectRatio), from the start of the kernel. `boot` is the value the console booted with, `consoleWide` says whether it is set to 16:9.
 */
#define NIN_ASPECT_16_9 0x30000004
#define NIN_ASPECT_4_3 0x30000002

/* words the HOME menu leaves in the status word the kernel polls (0xD3003420); the kernel writes the aspect and clears it */
#define NIN_STATUS_ASPECT_SCREEN 0x8DEA	/* a screen of Nintendont is on */
#define NIN_STATUS_ASPECT_GAME 0x9DEA	/* back to the game */

/* words the loader leaves for the kernel as soon as it knows the game, before the kernel has the config (0x0DEA): the aspect of the game */
#define NIN_STATUS_EARLY_WIDE_ON 0xADEA		/* Wii U Widescreen on: 16:9 for the Loading screen */
#define NIN_STATUS_EARLY_WIDE_OFF 0xBDEA	/* Wii U Widescreen off: 4:3 */

/* the value for the screens of Nintendont */
static inline unsigned NinScreenAspect(int consoleWide, unsigned boot)
{
	return consoleWide ? boot : NIN_ASPECT_16_9;
}

/* the value for the game */
static inline unsigned NinGameAspect(int wiiuWide, int consoleWide, unsigned boot)
{
	if(wiiuWide)
		return consoleWide ? boot : NIN_ASPECT_16_9;
	return consoleWide ? NIN_ASPECT_4_3 : boot;
}

#endif
