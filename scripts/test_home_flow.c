/*
 * Host test of the console part of the HOME menu (what it asks of the kernel and of the hardware while it is open), with the
 * console faked: the pad, the status word the kernel polls, the video registers (all zero, so nothing is drawn) and the time base.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <string.h>
#include "HomeMenu.h"
#include "WiiUAspect.h"

volatile uint32_t fake_status, fake_vi[0x80];
volatile uint16_t fake_dsp[0x40];
volatile uint8_t fake_pads[48];
static uint32_t ticks, calls, requests[16], nrequests, press, dsp_open[8], nopen, home_script;

/* the kernel: takes every request it knows from the status word */
static void kernel(void)
{
	if (fake_status == NIN_STATUS_ASPECT_SCREEN || fake_status == NIN_STATUS_ASPECT_GAME || fake_status == 0x3DEA)
	{
		requests[nrequests++] = fake_status;
		if (fake_status != 0x3DEA)
			fake_status = 0;
		else
			fake_status = 0xAAAA; /* the reset status stays until the menu clears it */
	}
}

uint32_t fake_now(void)
{
	kernel();
	assert(ticks < 20000u * 60750u); /* a menu that never closes would loop here for ever */
	return ticks += 60750;
}

/* the PADRead hook: nothing held at first, then the button of this run */
uint32_t fake_padread(uint32_t calledByGame)
{
	(void)calledByGame;
	calls++;
	if (nopen < 8)
		dsp_open[nopen++] = fake_dsp[27];
	if (calls == 2)
		fake_dsp[27] |= 0x8000; /* the audio interrupt of the game starts the next block again */
	*(volatile uint16_t *)fake_pads = (calls == 4) ? press : 0;
	/* the HOME held bit (bit 0) and the rumble mask of player 1 (bit 31, always set for a GamePad player): the script gives the HOME
	   bit per call, from the 1st call: held (the press that opened the menu), released, then pressed again at the call 6 */
	return 0x80000000u | (home_script ? ((calls == 1 || calls == 6 || calls == 7) ? 1u : 0u) : 0u);
}

static uint32_t run(uint32_t button)
{
	calls = nrequests = nopen = ticks = 0;
	press = button;
	home_script = (button == 0);
	fake_status = 0;
	return HomeMenu();
}

int main(void)
{
	/* A on the first button leaves to the Wii U. The menu has the aspect of the game, so it asks the kernel for nothing */
	assert(run(HOME_BTN_A) == HOME_EXIT);
	assert(nrequests == 0);

	/* B closes */
	fake_dsp[27] = 0x8123;
	assert(run(HOME_BTN_B) == HOME_CONTINUE);
	assert(nrequests == 0);


	/* the audio of the game is silent while the menu is open, also after the game starts a block again, and plays after it */
	assert(nopen >= 3 && !(dsp_open[0] & 0x8000) && !(dsp_open[2] & 0x8000));
	assert(fake_dsp[27] == 0x8123);

	/* audio that was off stays off */
	fake_dsp[27] = 0x0123;
	assert(run(HOME_BTN_B) == HOME_CONTINUE);
	assert(!(fake_dsp[27] & 0x8000));


	/* HOME closes the menu too: it is held when the menu opens (the press that opened it), released, pressed again. The result of PADRead
	   has bit 31 set all the time (rumble mask of the GamePad player), that must not read as HOME held */
	fake_dsp[27] = 0x0123;
	assert(run(0) == HOME_CONTINUE);
	assert(calls >= 6 && calls < 40);

	puts("home flow: ok");
	return 0;
}
