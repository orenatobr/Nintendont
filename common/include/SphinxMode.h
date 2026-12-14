#ifndef __SPHINX_MODE_H__
#define __SPHINX_MODE_H__

/*
 * Sphinx and the Cursed Mummy (GXPE, title 0x475850) draws its 448 lines in the 480 line frame: the XFB scan of the console
 * (kernel 6.529) shows 16 black rows at the top and 16 at the bottom of the 480 (left and right 0). The copy from the EFB to
 * the XFB takes all 480 lines of the mode (GXSetDispCopySrc(0, 0, 640, 480) and copy scale 256, no stretch), so the black rows are
 * in the EFB as well. The game builds its mode at 0x80248BC0 (copy source at 0x80248C68, scale at 0x80248C80) and a second setup around 0x802652F0 (copy source at 0x802652F8, scale at 0x8026533C). Both use the same two SDK functions: GXSetDispCopySrc
 * at 0x80267DDC(left, top, width, height) and the scale at 0x802680B4 (returns the number of lines) followed by
 * GXSetDispCopyYScale at 0x802682EC(f1), which writes BP 0x4E = (u32)(256 / f1) & 0x1FF.
 *
 * The copy takes the 448 lines from line 16 (top 16, height 448) and the scale is 239 (256 * 449 / 480 truncated, the
 * 449 is the efb argument of the scale), so the EFB lines go out at 448 * 256 / 239 = 479.87 XFB lines, inside the 480. The
 * second site computes f1 = xfbHeight / efbHeight by itself, so it gets the 449 too (scale 239 for both sites; with 448 it would
 * be 238 and 481.9 lines, past the frame).
 *
 * Verified in Unicorn (scratchpad analysis/GXPE/work/t7.py, t8.py): running the game's real mode builder 0x80248BC0 gives
 * shadow 0x49 top 0 height 480 and BP 0x4E 0x100 before the patch, and top 16, height 448 and BP 0x4E 0xEF after it.
 *
 * Every word is checked first, so another region or version is left alone (the caller only runs it for title 0x475850). The
 * words are PPC (big endian) values, which the ARM kernel reads. `w` starts at the game address 0x80003100. Returns how many
 * places were changed (6 for a match, 0 when a word differs or the buffer is too short).
 */
#define SPHINX_BASE		0x80003100u
#define SPHINX_LHZ_R6_6_R30	0xA0DE0006u	/* 0x80248C60 and 0x802652F0: lhz r6,6(r30), the copy height */
#define SPHINX_LI_R4_0		0x38800000u	/* 0x80248C64 and 0x802652F4: li r4,0, the copy top */
#define SPHINX_LHZ_R3_6_R30	0xA07E0006u	/* 0x80248C7C: lhz r3,6(r30), the efb argument of the scale */
#define SPHINX_LHZ_R0_6_R30	0xA01E0006u	/* 0x80265310: lhz r0,6(r30), the efb of the float scale */
#define SPHINX_LI_R6_448	0x38C001C0u	/* li r6,448 */
#define SPHINX_LI_R4_16		0x38800010u	/* li r4,16 */
#define SPHINX_LI_R3_449	0x386001C1u	/* li r3,449 */
#define SPHINX_LI_R0_449	0x380001C1u	/* li r0,449 */

static inline unsigned NinPatchSphinxMode(volatile unsigned *w, unsigned count)
{
	const unsigned b1 = (0x80248C60u - SPHINX_BASE) / 4, b2 = (0x80248C64u - SPHINX_BASE) / 4, b3 = (0x80248C7Cu - SPHINX_BASE) / 4,
		s1 = (0x802652F0u - SPHINX_BASE) / 4, s2 = (0x802652F4u - SPHINX_BASE) / 4, s3 = (0x80265310u - SPHINX_BASE) / 4;
	if(count <= s3)
		return 0;
	if(w[b1] != SPHINX_LHZ_R6_6_R30 || w[b2] != SPHINX_LI_R4_0 || w[b3] != SPHINX_LHZ_R3_6_R30
		|| w[s1] != SPHINX_LHZ_R6_6_R30 || w[s2] != SPHINX_LI_R4_0 || w[s3] != SPHINX_LHZ_R0_6_R30)
		return 0;
	w[b1] = SPHINX_LI_R6_448;
	w[b2] = SPHINX_LI_R4_16;
	w[b3] = SPHINX_LI_R3_449;
	w[s1] = SPHINX_LI_R6_448;
	w[s2] = SPHINX_LI_R4_16;
	w[s3] = SPHINX_LI_R0_449;
	return 6;
}

#endif
