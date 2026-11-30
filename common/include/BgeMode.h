#ifndef __BGE_MODE_H__
#define __BGE_MODE_H__

/*
 * Beyond Good & Evil USA (GGEE41, DOL size 4232096, entry 0x80003140) draws its picture 16:9 inside the 4:3 frame of the
 * 640 by 480 mode: the XFB scan of the console log (gameplay) shows 58 black lines at the top and 57 at the bottom of the
 * 480 (the scan counts dark edge lines of the picture too), so the picture is about 365 lines. The scan overcounts the black in dark scenes, and console tests
 * showed that 360 and 375 lines (5 lines of margin, as Resident Evil 4 has) still stretched the picture too much and cut it:
 * the copy takes 390 lines from line 45. The width is already filled by the table fill of Patch.c (left and right edges 0 in the same scan).
 * Disassembly of the dump /bge_dol.bin of the diagnostic build 74139d7f944d (see the CHANGELOG).
 *
 * The game links the Dolphin SDK GX code. GXSetDispCopySrc at 0x8021D418(left, top, width, height) is only called with
 * left 0 and top 0 (0x8017AF94 and 0x8021ACF4), and GXSetDispCopyYScale at 0x8021D758 turns the scale 256 / (xfbHeight /
 * efbHeight) into a 9 bit field. The copy from the EFB to the XFB is told to take 390 lines from line 45 (top and height
 * minus 1 are fixed in the first function) and the scale is fixed to 208 (256 times 390 over 480), so the hardware
 * stretches them to exactly the 480 lines. Every word is checked first, so another region or version is left alone. The
 * words are PPC (big endian) values, which the ARM kernel reads. `w` starts at the game address 0x80003100. Returns how
 * many places were changed.
 */
#define BGE_BASE		0x80003100u
#define BGE_RLWINM_R4_R4_10	0x548451AAu	/* 0x8021D438 top of the copy shifted into its field */
#define BGE_ORI_R4_R4_B400	0x6084B400u	/* top 45: 45 << 10 (the callers pass top 0) */
#define BGE_ADDI_R0_R5_M1	0x3805FFFFu	/* 0x8021D42C height of the copy minus 1 */
#define BGE_LI_R0_389		0x38000185u
#define BGE_CLRLWI_R6_R3_23	0x546605FEu	/* 0x8021D770 scale of the copy */
#define BGE_LI_R6_208		0x38C000D0u

static inline unsigned NinPatchBgeMode(volatile unsigned *w, unsigned count)
{
	const unsigned c1 = (0x8021D438u - BGE_BASE) / 4, c2 = (0x8021D42Cu - BGE_BASE) / 4, c3 = (0x8021D770u - BGE_BASE) / 4;
	if(count <= c3)
		return 0;
	if(w[c1] != BGE_RLWINM_R4_R4_10 || w[c2] != BGE_ADDI_R0_R5_M1 || w[c3] != BGE_CLRLWI_R6_R3_23)
		return 0;
	w[c1] = BGE_ORI_R4_R4_B400;
	w[c2] = BGE_LI_R0_389;
	w[c3] = BGE_LI_R6_208;
	return 3;
}

#endif
