/*
 * Host test of common/include/StaticGct.h with the widescreen file of Phantasy Star Online Episode I & II on the card
 * (GPOE8P.gct): applied at load time, without the code handler.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "StaticGct.h"

static const unsigned pso[] = {
	0x00D0C0DE, 0x00D0C0DE, 0x203D684C, 0xFC200818, 0x06000088, 0x00000010, 0xC0421138, 0xEFBD00B2,
	0xFC40E890, 0x483D67C0, 0x043D6850, 0x4BC29838, 0xE2000001, 0x80008000, 0xF0000000, 0x00000000 };

static unsigned mem[0x400000 / 4], writes;

static unsigned rd(unsigned phys) { return mem[phys / 4]; }
static void wr(unsigned phys, unsigned value) { mem[phys / 4] = value; writes++; }

/* reads a .gct of the card as the big endian words the kernel sees */
static unsigned load(const char *path, unsigned *words, unsigned max)
{
	FILE *f = fopen(path, "rb");
	unsigned char b[4];
	unsigned n = 0;
	assert(f);
	while(n < max && fread(b, 1, 4, f) == 4)
		words[n++] = ((unsigned)b[0] << 24) | (b[1] << 16) | (b[2] << 8) | b[3];
	fclose(f);
	return n;
}

int main(void)
{
	/* the main executable of the game is loaded: its word at 0x803D684C matches, the codes are applied */
	mem[0x3D684C / 4] = 0xFC200818;
	assert(NinApplyStaticGct(pso, sizeof(pso) / 4, rd, wr) == 5);
	assert(mem[0x88 / 4] == 0xC0421138 && mem[0x94 / 4] == 0x483D67C0 && mem[0x3D6850 / 4] == 0x4BC29838);
	/* another executable (the switcher): nothing is written */
	memset(mem, 0, sizeof(mem));
	writes = 0;
	assert(NinApplyStaticGct(pso, sizeof(pso) / 4, rd, wr) == 0 && writes == 0);
	/* a file with a hook (C2) needs the code handler: refused, nothing written */
	const unsigned hook[] = { 0x00D0C0DE, 0x00D0C0DE, 0x04000100, 0x1, 0xC2000200, 0x1, 0x60000000, 0, 0xF0000000, 0 };
	assert(NinApplyStaticGct(hook, sizeof(hook) / 4, rd, wr) == -1 && writes == 0);
	/* writes after an else are refused too */
	const unsigned other[] = { 0x00D0C0DE, 0x00D0C0DE, 0x20000100, 0x0, 0xE2000001, 0, 0x04000100, 0x2, 0xF0000000, 0 };
	assert(NinApplyStaticGct(other, sizeof(other) / 4, rd, wr) == -1 && writes == 0);

	assert(NinGctWithoutHandler(0x47504F) && !NinGctWithoutHandler(0x474643));

	/* /codes/GCCE01.static.gct (Crystal Chronicles): one 32 bit write, lis r4,0x1b instead of lis r4,0x1a at 0x80019958, which makes the
	   render heap of the game 0x1AC000 instead of 0x19C000 bytes: the taller frame buffer of KeepHeight needs 42240 bytes more, its slack is 16384 */
	static const unsigned ffcc[] = { 0x00D0C0DE, 0x00D0C0DE, 0x04019958, 0x3C80001B, 0xF0000000, 0 };
	memset(mem, 0, sizeof(mem));
	writes = 0;
	mem[0x19958 / 4] = 0x3C80001A;
	assert(NinApplyStaticGct(ffcc, sizeof(ffcc) / 4, rd, wr) == 1 && mem[0x19958 / 4] == 0x3C80001B && writes == 1);
	assert((0x1B0000 - 0x1A0000) - (2 * 640 * (480 - 448) + 2 * 640 * (449 - 448)) == 65536 - 42240);
	/* /codes/GWWE01.static.gct (Wario World): the mode of the game is built at 0x80042080 with li r5,448 (the efb, xfb and view height) and li r3,16
	   (the vertical origin) and its floats (the viewport and aspect of 11 consumers) come from those fields before VIConfigure. The same change as the
	   448 to 480 lines of Super Mario Sunshine: 480 and 0, so that everything the game derives from the mode agrees */
	{
		unsigned wario[8];
		FILE *f = fopen("teconmoon/codes/GWWE01.static.gct", "rb");
		unsigned char b[32];
		int i;
		assert(f && fread(b, 1, sizeof(b), f) == 32);
		fclose(f);
		for(i = 0; i < 8; i++)
			wario[i] = (b[4 * i] << 24) | (b[4 * i + 1] << 16) | (b[4 * i + 2] << 8) | b[4 * i + 3];
		memset(mem, 0, sizeof(mem));
		writes = 0;
		mem[0x420E0 / 4] = 0x38A001C0;
		mem[0x420EC / 4] = 0x38600010;
		assert(NinApplyStaticGct(wario, 8, rd, wr) == 2 && mem[0x420E0 / 4] == 0x38A001E0 && mem[0x420EC / 4] == 0x38600000 && writes == 2);
	}
	/* /codes/GSAE01.static.gct (Star Fox Adventures, revision 1): subtitleUpdateAndDraw calls a routine in the body of the empty OSReport,
	   which holds the first subtitle line until the voice of a prepared stream starts (120 frames at most). subtitleBuildLineTable keeps the frames of a time stamp (the game divided them by 60 as an integer)
	   and adds 6 frames. Another revision is left alone. */
	{
		unsigned sfa[128];
		const unsigned n = load("teconmoon/codes/GSAE01.static.gct", sfa, 128);
		memset(mem, 0, sizeof(mem));
		writes = 0;
		mem[0x1B538 / 4] = 0x800D9844;	/* lwz r0,gSubtitleActive */
		assert(NinApplyStaticGct(sfa, n, rd, wr) == 39 && writes == 39);
		assert(mem[0x1B538 / 4] == 0x48062325);	/* bl 0x8007D85C */
		assert(mem[0x7D858 / 4] == 0x4E800020 && mem[0x7D85C / 4] == 0x800D9844 && mem[0x7D8A0 / 4] == 0x4E800020 && mem[0x7D8A4 / 4] == 0);
		assert(mem[0x1B93C / 4] == 0 && mem[0x1B940 / 4] == 0x80610010 && mem[0x1B958 / 4] == 0x38040006);
		assert(mem[0x1B97C / 4] == 0xEC000824 && mem[0x1B988 / 4] == 0x60000000 && mem[0x1B98C / 4] == 0);
		memset(mem, 0, sizeof(mem));
		writes = 0;
		assert(NinApplyStaticGct(sfa, n, rd, wr) == 0 && writes == 0);
	}
	/* /codes/GEAE8P.static.gct (Skies of Arcadia Legends, USA): GXLoadTexObjPreLoaded loads every texture without mip maps, through a
	   routine in the body of an empty debug print. Another region or revision is left alone. */
	{
		unsigned soa[64];
		const unsigned n = load("teconmoon/codes/GEAE8P.static.gct", soa, 64);
		memset(mem, 0, sizeof(mem));
		writes = 0;
		mem[0x250358 / 4] = 0x901C0000;	/* stw r0,0(r28) */
		assert(NinApplyStaticGct(soa, n, rd, wr) == 5 && writes == 5);
		assert(mem[0x250358 / 4] == 0x4BF8BAC9);	/* bl 0x801DBE20 */
		assert(mem[0x1DBE1C / 4] == 0x4E800020 && mem[0x1DBE20 / 4] == 0x540006F0 && mem[0x1DBE28 / 4] == 0x4E800020);
		memset(mem, 0, sizeof(mem));
		writes = 0;
		assert(NinApplyStaticGct(soa, n, rd, wr) == 0 && writes == 0);
	}
	puts("static gct: ok");
	return 0;
}
