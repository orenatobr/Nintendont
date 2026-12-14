/* Host test of common/include/SharpFilter.h with the vertical filters of the libogc video mode tables. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "SharpFilter.h"

static void make(unsigned char *t, const unsigned char *filter, unsigned char aa)
{
	memset(t, 0, 0x40);
	t[3] = 2;		/* tv mode */
	t[0x19] = aa;
	t[0x31] = 0x7F;		/* last byte of the sample pattern: must stay */
	memcpy(t + 0x32, filter, 7);
	t[0x39] = 0x55;		/* the byte after the filter: must stay */
}

int main(void)
{
	static const unsigned char deflicker[7] = { 8, 8, 10, 12, 10, 8, 8 };	/* GXNtsc480IntDf */
	static const unsigned char plain[7] = { 0, 0, 21, 22, 21, 0, 0 };	/* GXNtsc480Prog */
	static const unsigned char aa[7] = { 4, 8, 12, 16, 12, 8, 4 };		/* GXNtsc480IntAa */
	static const unsigned char sharp[7] = { 0, 0, 1, 62, 1, 0, 0 };
	unsigned char t[0x40];
	unsigned k, sum = 0;

	make(t, deflicker, 0);
	assert(NinSharpFilter(t) == 1 && memcmp(t + 0x32, sharp, 7) == 0 && t[0x31] == 0x7F && t[0x39] == 0x55);
	make(t, plain, 0);
	assert(NinSharpFilter(t) == 1 && memcmp(t + 0x32, sharp, 7) == 0);
	assert(NinSharpFilter(t) == 0);				/* already sharp: nothing to do */
	make(t, aa, 0);					/* an unknown filter stays */
	assert(NinSharpFilter(t) == 0 && memcmp(t + 0x32, aa, 7) == 0);
	make(t, deflicker, 1);				/* anti-aliasing on: the filter blends the samples */
	assert(NinSharpFilter(t) == 0 && memcmp(t + 0x32, deflicker, 7) == 0);
	/* interlaced modes (tv mode low bits 0) keep their filter, double strike and progressive ones are sharpened */
	make(t, deflicker, 0);
	t[3] = 0;
	assert(NinSharpFilter(t) == 0 && memcmp(t + 0x32, deflicker, 7) == 0);
	make(t, plain, 0);
	t[3] = 0x14;				/* EURGB60 interlaced */
	assert(NinSharpFilter(t) == 0 && memcmp(t + 0x32, plain, 7) == 0);
	make(t, plain, 0);
	t[3] = 1;				/* NTSC double strike */
	assert(NinSharpFilter(t) == 1 && memcmp(t + 0x32, sharp, 7) == 0);
	make(t, deflicker, 0);
	t[3] = 0x16;				/* EURGB60 progressive (Force Progressive of a PAL60 table) */
	assert(NinSharpFilter(t) == 1 && memcmp(t + 0x32, sharp, 7) == 0);
	for(k = 0; k < 7; k++)
	{
		assert(sharp[k] < 64);				/* 6 bits */
		sum += sharp[k];
	}
	assert(sum == 64);					/* same brightness */
	/* Sphinx (GXPE) keeps its filter whatever the card says, the other titles may be sharpened */
	assert(NinSharpAllowed(0x475850) == 0);
	assert(NinSharpAllowed(0x474C5A) == 1 && NinSharpAllowed(0x474353) == 1 && NinSharpAllowed(0) == 1);
	puts("sharp filter: ok");
	return 0;
}
