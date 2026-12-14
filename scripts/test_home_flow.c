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
static uint32_t ticks, calls, requests[16], nrequests, press, dsp_open[8], nopen, game_asked, screen_asked, first_pad;

/* the kernel: takes every request it knows from the status word */
static void kernel(void)
{
	if (fake_status == NIN_STATUS_ASPECT_SCREEN || fake_status == NIN_STATUS_ASPECT_GAME || fake_status == 0x3DEA)
	{
		requests[nrequests++] = fake_status;
		if (fake_status == NIN_STATUS_ASPECT_GAME)
			game_asked = ticks;
		if (fake_status == NIN_STATUS_ASPECT_SCREEN)
			screen_asked = ticks;
		if (fake_status != 0x3DEA)
			fake_status = 0;
		else
			fake_status = 0xAAAA; /* the reset status stays until the menu clears it */
	}
}

uint32_t fake_now(void)
{
	kernel();
	return ticks += 60750;
}

/* the PADRead hook: nothing held at first, then the button of this run */
uint32_t fake_padread(uint32_t calledByGame)
{
	(void)calledByGame;
	if (!calls)
		first_pad = ticks;
	calls++;
	if (nopen < 8)
		dsp_open[nopen++] = fake_dsp[27];
	if (calls == 2)
		fake_dsp[27] |= 0x8000; /* the audio interrupt of the game starts the next block again */
	*(volatile uint16_t *)fake_pads = (calls == 4) ? press : 0;
	return 0;
}

static uint32_t run(uint32_t button)
{
	calls = nrequests = nopen = ticks = 0;
	press = button;
	fake_status = 0;
	return HomeMenu();
}

int main(void)
{
	/* A on the first button leaves to the Wii U: the screen aspect is asked for and not given back, the kernel restores it on exit */
	assert(run(HOME_BTN_A) == HOME_EXIT);
	assert(nrequests == 1 && requests[0] == NIN_STATUS_ASPECT_SCREEN);

	/* B closes: the game gets its aspect back */
	fake_dsp[27] = 0x8123;
	assert(run(HOME_BTN_B) == HOME_CONTINUE);
	assert(nrequests == 2 && requests[0] == NIN_STATUS_ASPECT_SCREEN && requests[1] == NIN_STATUS_ASPECT_GAME);

	/* the menu reads the pad (and so draws) only after the Wii U had 330 ms to change to 16:9, or it would show 4:3 first */
	assert(first_pad - screen_asked >= 330u * 60750u);

	/* the game stays stopped for at least 330 ms after it asked for its aspect (the kernel writes it after 250 ms), so the picture
	   of the game never shows stretched while the aspect changes */
	assert(ticks - game_asked >= 330u * 60750u);

	/* the audio of the game is silent while the menu is open, also after the game starts a block again, and plays after it */
	assert(nopen >= 3 && !(dsp_open[0] & 0x8000) && !(dsp_open[2] & 0x8000));
	assert(fake_dsp[27] == 0x8123);

	/* audio that was off stays off */
	fake_dsp[27] = 0x0123;
	assert(run(HOME_BTN_B) == HOME_CONTINUE);
	assert(!(fake_dsp[27] & 0x8000));

	puts("home flow: ok");
	return 0;
}
