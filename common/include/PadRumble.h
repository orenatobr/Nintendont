#ifndef __PAD_RUMBLE_H__
#define __PAD_RUMBLE_H__

/*
 * The GamePad of the Wii U has no motor in Wii VC mode, so the rumble the game asks for its player (usually player 1)
 * is lost. The first other controller (Pro Controller, Wiimote, USB pad) takes it when its own player asks for none.
 * Motor values: 0 off, 1 on, 2 stop at once.
 */
static inline unsigned NinRumbleOf(unsigned own, unsigned gamepad)
{
	own &= 3;
	return own ? own : (gamepad & 3);
}

#endif
