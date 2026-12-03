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
static uint32_t ticks, calls, requests[16], nrequests, press, dsp_open[4], nopen;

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
	return ticks += 60750;
}

/* the PADRead hook: nothing held at first, then the button of this run */
uint32_t fake_padread(uint32_t calledByGame)
{
	(void)calledByGame;
	calls++;
	if (nopen < 4)
		dsp_open[nopen++] = fake_dsp[27];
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
	assert(run(HOME_BTN_B) == HOME_CONTINUE);
	assert(nrequests == 2 && requests[0] == NIN_STATUS_ASPECT_SCREEN && requests[1] == NIN_STATUS_ASPECT_GAME);

	puts("home flow: ok");
	return 0;
}
