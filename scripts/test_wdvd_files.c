/*
 * Host test of WDVD_FST_ReadFile (loader/source/wdvd.c): reads the small files a Wii U package carries next to game.iso out of a virtual disc, by
 * path, with the real wdvd.c on top of a fake disc. The fake partition has the layout wit builds (checked once against a real wit image):
 * the boot.bin pointers at 0x420, the FST, and files whose data sits at fileoffset * 4. The last file ends exactly at the end of the image, so
 * a read rounded up to 32 bytes is refused and the exact-length retry has to work. See test_wdvd_files.sh for the host adaptations.
 */
#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "wdvd.h"

static uint8_t part[0x1000];
static unsigned reads, refused;

s32 IOS_Open(const char *p, u32 m) { (void)p; (void)m; return 3; }
s32 IOS_Close(s32 f) { (void)f; return 0; }
s32 IOS_Ioctlv(s32 f, u32 c, u32 i, u32 o, ioctlv *v) { (void)f; (void)c; (void)i; (void)o; (void)v; return 0; }
s32 IOS_Ioctl(s32 fd, u32 cmd, void *in, u32 il, void *out, u32 ol)
{
	(void)fd; (void)il;
	if (cmd == 0x71)	/* IOCTL_DI_READ: length, offset / 4 */
	{
		const u32 *ib = in;
		const uint64_t off = (uint64_t)ib[2] << 2;
		assert(ib[1] == ol);
		reads++;
		if (off + ol > sizeof(part))
		{
			refused++;
			return -1;
		}
		memcpy(out, part + off, ol);
		return 1;
	}
	return 1;
}

struct node { int dir; const char *name; uint32_t a, b; };

int main(void)
{
	/* 0 root, 1 codes/, 2 GCCE01.gct, 3 game.iso, 4 teconmoon/, 5 GCCE.ini, 6 GCC_.ini */
	static const uint8_t gct[24] = { 0x00, 0xD0, 0xC0, 0xDE, 0x00, 0xD0, 0xC0, 0xDE, 0x04, 0x00, 0x31, 0x04, 0x3F, 0x40, 0, 0, 0xF0, 0, 0, 0, 0, 0, 0, 0 };
	static const char ini[] = "[Video_Settings]\nAspectRatio = 1\n";
	static const char fam[] = "x\n";
	const uint32_t fstOff = 0x440, gctOff = 0x600, isoOff = 0x620, iniOff = 0x800, famOff = sizeof(part) - 4;
	struct node n[7] = {
		{ 1, "", 0, 7 }, { 1, "codes", 0, 3 }, { 0, "GCCE01.gct", gctOff >> 2, sizeof(gct) }, { 0, "game.iso", isoOff >> 2, 0x1000000 },
		{ 1, "teconmoon", 0, 7 }, { 0, "GCCE.ini", iniOff >> 2, sizeof(ini) - 1 }, { 0, "GCC_.ini", famOff >> 2, 2 },
	};
	/* the FST of a big endian disc read by a little endian host: the name offset keeps its 3 bytes, the two words are native */
	uint8_t *fst = part + fstOff;
	const uint32_t names = 7 * 12;
	uint32_t no = 0;
	for (int i = 0; i < 7; i++)
	{
		fst[i * 12] = (uint8_t)n[i].dir;
		fst[i * 12 + 1] = (uint8_t)(no >> 16); fst[i * 12 + 2] = (uint8_t)(no >> 8); fst[i * 12 + 3] = (uint8_t)no;
		memcpy(fst + i * 12 + 4, &n[i].a, 4);
		memcpy(fst + i * 12 + 8, &n[i].b, 4);
		if (i)
		{
			strcpy((char*)fst + names + no, n[i].name);
			no += (uint32_t)strlen(n[i].name) + 1;
		}
	}
	const uint32_t fstSize = names + no, w[4] = { 0x1030 >> 2, fstOff >> 2, (fstSize + 3) >> 2, (fstSize + 3) >> 2 };
	memcpy(part + 0x420, w, sizeof(w));
	memcpy(part + gctOff, gct, sizeof(gct));
	memcpy(part + iniOff, ini, sizeof(ini) - 1);
	memcpy(part + famOff, fam, 2);
	memset(part + isoOff, 0xAB, 0x20);

	uint8_t buf[0x4000] __attribute__((aligned(32)));
	assert(WDVD_FST_Mount());

	assert(WDVD_FST_ReadFile("codes/GCCE01.gct", buf, sizeof(buf)) == (s32)sizeof(gct) && !memcmp(buf, gct, sizeof(gct)));
	assert(WDVD_FST_ReadFile("teconmoon/GCCE.ini", buf, sizeof(buf)) == (s32)sizeof(ini) - 1 && !memcmp(buf, ini, sizeof(ini) - 1));
	/* the last file of the disc: the read rounded up to 32 bytes runs off the end, the exact one does not */
	refused = 0;
	assert(WDVD_FST_ReadFile("teconmoon/GCC_.ini", buf, sizeof(buf)) == 2 && !memcmp(buf, fam, 2));
	assert(refused == 1);

	assert(WDVD_FST_ReadFile("codes/NOPE01.gct", buf, sizeof(buf)) == -1);		/* no such file */
	assert(WDVD_FST_ReadFile("nope/GCCE01.gct", buf, sizeof(buf)) == -1);		/* no such folder */
	assert(WDVD_FST_ReadFile("codes", buf, sizeof(buf)) == -1);			/* a folder */
	assert(WDVD_FST_ReadFile("codes/GCCE01.gct/x", buf, sizeof(buf)) == -1);	/* a file used as a folder */
	assert(WDVD_FST_ReadFile("teconmoon/GCCE.ini", buf, 8) == -1);			/* bigger than the buffer */
	assert(WDVD_FST_ReadFile("game.iso", buf, sizeof(buf)) == -1);			/* the disc image is not a small file */

	/* it does not touch the open file: game.iso is still opened and read the way the loader does it */
	assert(WDVD_FST_OpenDisc(0) == 0);
	assert(WDVD_FST_ReadFile("codes/GCCE01.gct", buf, sizeof(buf)) == (s32)sizeof(gct));
	assert(WDVD_FST_Read(buf, 0x20) == 0x20 && buf[0] == 0xAB);
	assert(WDVD_FST_Close() == 0);
	WDVD_FST_Unmount();
	assert(WDVD_FST_ReadFile("codes/GCCE01.gct", buf, sizeof(buf)) == -1);		/* nothing mounted */

	puts("wdvd files: ok");
	return 0;
}
