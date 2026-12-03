/*
VIWidthHook.S for Nintendont (Kernel), Teconmoon

Put at the start of the game's VIConfigure(rmode). r3 is the render mode object.
1. It leaves the pointer in shared memory (0xD3003F20) so that the kernel can log the video mode the game
   really uses, also when the game builds it at run time.
2. It sets the picture width (viWidth, +0xE) and the start (viXOrigin, +0xA) of that mode, which the patch of
   the static video tables does not reach. Only the video output reads these two fields, so the game's own
   drawing is not affected. The patcher turns the two stores into nops when no width is wanted.
r3 is checked before it is used: it has to point into the first 24 MB of cached memory and be a mode of 640
pixels, rendered or shown. The first and last instruction, the two li values and the jump over the vertical
fill are written by the patcher.
3. For games that build a 448 line mode with a letterbox at run time (Wario World), it fills the height too.
*/
#include <asm.h>

VIWidthHook:
	nop		#0: original instruction, replaced by the patcher
	lis		r5,	0xD300	#1
	ori		r5,	r5,	0x3F20	#2
	stw		r3,	0(r5)		#3: the mode, for the kernel log
	lis		r4,	0x8000	#4
	cmplw	r3,	r4		#5
	blt		skip		#6
	lis		r4,	0x8180	#7
	cmplw	r3,	r4		#8
	bge		skip		#9
	lhz		r4,	4(r3)		#10: fbWidth
	cmpwi	r4,	640		#11
	beq		wide		#12
	lhz		r4,	0xE(r3)	#13: viWidth: a mode that fills a 640 wide window with fewer pixels (Wario World: 512)
	cmpwi	r4,	640		#14
	bne		skip		#15
wide:
	li		r4,	0		#16: viWidth, replaced by the patcher
	sth		r4,	0xE(r3)	#17
	li		r4,	0		#18: viXOrigin, replaced by the patcher
	sth		r4,	0xA(r3)	#19
	lhz		r4,	0xC(r3)	#20: vertical fill of a 448 line letterbox (viYOrigin 16); for the other games the
	cmpwi	r4,	16		#21  patcher replaces #20 with a jump to skip
	bne		skip		#22
	lhz		r4,	0x10(r3)	#23: viHeight
	cmpwi	r4,	448		#24
	bne		skip		#25
	lhz		r4,	0x08(r3)	#26: xfbHeight
	cmpwi	r4,	448		#27
	bne		skip		#28
	li		r4,	480		#29
	sth		r4,	0x08(r3)	#30
	sth		r4,	0x10(r3)	#31
	li		r4,	449		#32: render lines, so that the copy scale 480 / 449 writes exactly 480 lines
	sth		r4,	0x06(r3)	#33
	li		r4,	0		#34
	sth		r4,	0x0C(r3)	#35
skip:
	nop		#36: jump back to VIConfigure + 4, replaced by the patcher
