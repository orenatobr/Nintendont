#ifndef __SFA_MODE_H__
#define __SFA_MODE_H__

/*
 * Star Fox Assault (GF7E, title 0x474637) draws its picture in the 480 line frame with 16 black rows at the top and
 * at the bottom. The game's mode is 640 by 480 (efb 480, xfb 480, yo 0, the state of the ver 0 hook), and the
 * 3D area of the game is 448 lines inside it: the copy from the EFB to the XFB takes all 480 lines, so the bars are
 * in the EFB as well (the same case as Sphinx, see SphinxMode.h).
 *
 * The copy of the render setup (0x80174010: li r3,0 left, li r4,0 top, lhz r5 width, lhz r6,6(r6) height, then the
 * SDK copy source at 0x801587BC) takes the 448 lines from line 16 (top 16, height 448). The copy scale is computed at
 * 0x80156530 as xfbHeight / efbHeight (lhz r0,6(r30) at 0x80156544 is the efb): with the efb argument 449 the scale is
 * 256 * 449 / 480 = 239, so the EFB lines go out at 448 * 256 / 239 = 479.87 XFB lines, inside the 480 (448 would give
 * 238 and 481.9 lines, past the frame).
 *
 * Unicorn run of the real code (analysis GF7E, emu.py and gx.py, with the default ver 0 hook): before the patch BP 0x49
 * 0, BP 0x4A 640 by 480, BP 0x4E 0x100 (256); after it BP 0x49 16 lines (0x4000), BP 0x4A 640 by 448 (0x06FE7F),
 * BP 0x4E 0xEF (239).
 *
 * Every word is checked first, so another region or version is left alone (the caller only runs it for title
 * 0x474637). The words are PPC (big endian) values, which the ARM kernel reads. `w` starts at the game address
 * 0x80003100. Returns how many places were changed (3 for a match, 0 when a word differs or the buffer is too short).
 */
#define SFA_BASE		0x80003100u
#define SFA_LI_R4_0		0x38800000u	/* 0x80174014: li r4,0, the copy top */
#define SFA_LHZ_R6_6_R6		0xA0C60006u	/* 0x8017401C: lhz r6,6(r6), the copy height (efb) */
#define SFA_LHZ_R0_6_R30	0xA01E0006u	/* 0x80156544: lhz r0,6(r30), the efb of the copy scale */
#define SFA_LI_R4_16		0x38800010u	/* li r4,16 */
#define SFA_LI_R6_448		0x38C001C0u	/* li r6,448 */
#define SFA_LI_R0_449		0x380001C1u	/* li r0,449 */

static inline unsigned NinPatchSfaMode(volatile unsigned *w, unsigned count)
{
	const unsigned top = (0x80174014u - SFA_BASE) / 4, height = (0x8017401Cu - SFA_BASE) / 4, scale = (0x80156544u - SFA_BASE) / 4;
	if(count <= (scale > height ? scale : height) || count <= top)
		return 0;
	if(w[top] != SFA_LI_R4_0 || w[height] != SFA_LHZ_R6_6_R6 || w[scale] != SFA_LHZ_R0_6_R30)
		return 0;
	w[top] = SFA_LI_R4_16;
	w[height] = SFA_LI_R6_448;
	w[scale] = SFA_LI_R0_449;
	return 3;
}

#endif
