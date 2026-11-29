#ifndef __RE4_MODE_H__
#define __RE4_MODE_H__

/*
 * Resident Evil 4 USA (G4BE, DOL size 2168516) keeps its video mode in the table at 0x8020716C (fbWidth 512, efbHeight 448,
 * xfbHeight 448, viYOrigin 16, viHeight 448). The function at 0x8012405C(width, height) writes the two arguments into
 * fbWidth (+4) and efbHeight (+6) and calls VIConfigure; the rest of the table is static. Disassembly of the dump of
 * fork.46 (see the CHANGELOG). Filling only the table to 480 lines hangs the game (fork.42 log), so the game has to
 * be given a whole 640 by 480 mode: that function always gets 640 by 480 (`mr r8,r3` and `mr r0,r4` become `li`),
 * the viewport call at 0x801181A8 (r6 512, r7 448) gets 640 by 480 too, and then the table is filled by the table loop
 * of Patch.c. Every word is checked first, so another region or version is left alone. The words are PPC (big endian)
 * values, which the ARM kernel reads. `w` starts at the game address 0x80003100. Returns how many places were changed.
 *
 * The game also has a fixed memory map (table at 0x80122EA0): GX FIFO at 0x803B0000 (size 0x90000, code at 0x80123A40) and
 * the two frame buffers from 0x80440000 to 0x80558000, exactly the size of two 640 by 448 frame buffers. The second buffer starts width*height*2
 * after the first, with the width of the table (688 once filled), so two 688 by 480 ones take 0x142800 bytes and the
 * fork.51 ones (from 0x80420000) overran the next region by 0xA800: the hang when Start loads the next scene. The frame
 * buffers now start at 0x80410000 and end at 0x80552800 (the FIFO gives up the room, size 0x60000), in the three places
 * that hold the address.
 *
 * The game draws its picture 16:9 inside the 4:3 frame: 1/8 of the height is black at the top and at the bottom (XFB scan of
 * fork.50: 59 of 480 lines, fork.43: 55 of 448; the scan counts dark edge lines of the picture too). The GX copy from the
 * EFB to the XFB is told to take 375 lines from line 52 (GXSetDispCopySrc at 0x80095DC8: top and height instead of the
 * arguments; fork.52 took 360 from line 60 and cut a little of the picture) and the copy scale (GXSetDispCopyYScale at
 * 0x800960A0) is fixed to 200 (256 times 375 over 480), so the hardware stretches them to exactly the 480 lines.
 */
#define RE4_BASE		0x80003100u
#define RE4_MR_R8_R3		0x7C681B78u	/* 0x8012406C */
#define RE4_MR_R0_R4		0x7C802378u	/* 0x80124074 */
#define RE4_LI_R8_640		0x39000280u
#define RE4_LI_R0_480		0x380001E0u
#define RE4_LI_R6_512		0x38C00200u	/* 0x801181A8 */
#define RE4_LI_R7_448		0x38E001C0u	/* 0x801181AC */
#define RE4_LI_R6_640		0x38C00280u
#define RE4_LI_R7_480		0x38E001E0u
#define RE4_LIS_R30_8044	0x3FC08044u	/* 0x80122ED4 memory map */
#define RE4_LIS_R30_8041	0x3FC08041u
#define RE4_LIS_R0_8044		0x3C008044u	/* 0x80123A04 first frame buffer */
#define RE4_LIS_R0_8041		0x3C008041u
#define RE4_ADDIS_R9_8044	0x3D298044u	/* 0x80123A2C second frame buffer */
#define RE4_ADDIS_R9_8041	0x3D298041u
#define RE4_LIS_R4_9		0x3C800009u	/* 0x80123A40 FIFO size 0x90000 */
#define RE4_LIS_R4_6		0x3C800006u
#define RE4_CLRLWI_R0_R4	0x5480043Eu	/* 0x80095DE8 top of the copy */
#define RE4_LI_R0_52		0x38000034u
#define RE4_ADDI_R3_R5_M1	0x3865FFFFu	/* 0x80095E00 height of the copy minus 1 */
#define RE4_LI_R3_374		0x38600176u
#define RE4_CLRLWI_R7_R3_23	0x546705FEu	/* 0x800960B8 scale of the copy */
#define RE4_LI_R7_200		0x38E000C8u

static inline unsigned NinPatchRe4Mode(volatile unsigned *w, unsigned count)
{
	const unsigned f1 = (0x8012406Cu - RE4_BASE) / 4, f2 = (0x80124074u - RE4_BASE) / 4, v1 = (0x801181A8u - RE4_BASE) / 4;
	const unsigned m1 = (0x80122ED4u - RE4_BASE) / 4, m2 = (0x80123A04u - RE4_BASE) / 4, m3 = (0x80123A2Cu - RE4_BASE) / 4,
		m4 = (0x80123A40u - RE4_BASE) / 4,
		c1 = (0x80095DE8u - RE4_BASE) / 4, c2 = (0x80095E00u - RE4_BASE) / 4, c3 = (0x800960B8u - RE4_BASE) / 4;
	if(count <= m3 || count <= v1 + 1)
		return 0;
	if(w[f1] != RE4_MR_R8_R3 || w[f2] != RE4_MR_R0_R4 || w[v1] != RE4_LI_R6_512 || w[v1 + 1] != RE4_LI_R7_448
		|| w[m1] != RE4_LIS_R30_8044 || w[m2] != RE4_LIS_R0_8044 || w[m3] != RE4_ADDIS_R9_8044 || w[m4] != RE4_LIS_R4_9
		|| w[c1] != RE4_CLRLWI_R0_R4 || w[c2] != RE4_ADDI_R3_R5_M1 || w[c3] != RE4_CLRLWI_R7_R3_23)
		return 0;
	w[f2] = RE4_LI_R0_480;	/* the width stays the one the game asks for (512 or 640): the VI stretches it to 688 anyway */
	w[v1 + 1] = RE4_LI_R7_480;
	w[m1] = RE4_LIS_R30_8041;
	w[m2] = RE4_LIS_R0_8041;
	w[m3] = RE4_ADDIS_R9_8041;
	w[m4] = RE4_LIS_R4_6;
	w[c1] = RE4_LI_R0_52;
	w[c2] = RE4_LI_R3_374;
	w[c3] = RE4_LI_R7_200;
	return 8;
}

#endif
