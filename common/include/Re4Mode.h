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

static inline unsigned NinPatchRe4Mode(volatile unsigned *w, unsigned count)
{
	const unsigned f1 = (0x8012406Cu - RE4_BASE) / 4, f2 = (0x80124074u - RE4_BASE) / 4, v1 = (0x801181A8u - RE4_BASE) / 4;
	if(count <= f2 || count <= v1 + 1)
		return 0;
	if(w[f1] != RE4_MR_R8_R3 || w[f2] != RE4_MR_R0_R4 || w[v1] != RE4_LI_R6_512 || w[v1 + 1] != RE4_LI_R7_448)
		return 0;
	w[f1] = RE4_LI_R8_640;
	w[f2] = RE4_LI_R0_480;
	w[v1] = RE4_LI_R6_640;
	w[v1 + 1] = RE4_LI_R7_480;
	return 3;
}

#endif
