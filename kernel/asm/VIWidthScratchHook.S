/*
VIWidthScratchHook.S for Nintendont (Kernel), Teconmoon

Put at the start of the game's VIConfigure(rmode), for the titles of NinRuntimeFill (Wario World). Same role as
VIWidthHook.S, with one difference: the picture width and origin (viWidth +0xE, viXOrigin +0xA) go to a copy of the
mode, and the game's own mode object keeps the width it built (640 and 40 for Wario World).
1. It leaves the pointer in shared memory (0xD3003F20) so that the kernel can log the video mode the game uses.
2. For a mode 640 wide (fbWidth or viWidth) the vertical fill of a 448 line letterbox is applied to the game's mode
   object (as VIWidthHook.S does, a 480 line mode in the video interface and a 449 line render).
3. The mode fields VIConfigure reads (the first 0x20 bytes) are copied to the scratch area after the template, and
   the copy gets the width and origin chosen by the user (the patcher writes them, or turns them into nops when the
   video width is 0). VIConfigure is then run on the copy (r3 = scratch), as its first instruction and the jump back
   are unchanged. VIConfigure copies the fields into its own state and reads the mode object only at its start,
   so the video output gets the width and the game does not see it.
The first instruction, the lis/ori of the scratch address, the two li values and the jump back (word 55) are written
by the patcher (kernel/Patch.c). Word 55 is the jump to VIConfigure + 4 for the wide and the other modes alike.
*/
#include <asm.h>

VIWidthScratchHook:
	nop		#0: original instruction, replaced by the patcher
	lis		r5,	0xD300	#1
	ori		r5,	r5,	0x3F20	#2
	stw		r3,	0(r5)		#3: the mode, for the kernel log
	lis		r4,	0x8000	#4
	cmplw	r3,	r4		#5
	blt		pass		#6
	lis		r4,	0x8180	#7
	cmplw	r3,	r4		#8
	bge		pass		#9
	lhz		r4,	4(r3)		#10: fbWidth
	cmpwi	r4,	640		#11
	beq		fill		#12
	lhz		r4,	0xE(r3)	#13: viWidth
	cmpwi	r4,	640		#14
	bne		pass		#15
fill:
	lhz		r4,	0xC(r3)	#16: viYOrigin 16 of a 448 line letterbox
	cmpwi	r4,	16		#17
	bne		copy		#18
	lhz		r4,	0x10(r3)	#19: viHeight 448
	cmpwi	r4,	448		#20
	bne		copy		#21
	lhz		r4,	0x08(r3)	#22: xfbHeight 448
	cmpwi	r4,	448		#23
	bne		copy		#24
	li		r4,	480		#25
	sth		r4,	0x08(r3)	#26
	sth		r4,	0x10(r3)	#27
	li		r4,	449		#28: render lines, the copy scale 480 / 449 writes exactly 480 lines
	sth		r4,	0x06(r3)	#29
	li		r4,	0		#30
	sth		r4,	0x0C(r3)	#31
copy:
	lis		r5,	0		#32: scratch address (high), replaced by the patcher
	ori		r5,	r5,	0		#33: scratch address (low), replaced by the patcher
	lwz		r4,	0x00(r3)	#34
	stw		r4,	0x00(r5)	#35
	lwz		r4,	0x04(r3)	#36
	stw		r4,	0x04(r5)	#37
	lwz		r4,	0x08(r3)	#38
	stw		r4,	0x08(r5)	#39
	lwz		r4,	0x0C(r3)	#40
	stw		r4,	0x0C(r5)	#41
	lwz		r4,	0x10(r3)	#42
	stw		r4,	0x10(r5)	#43
	lwz		r4,	0x14(r3)	#44
	stw		r4,	0x14(r5)	#45
	lwz		r4,	0x18(r3)	#46
	stw		r4,	0x18(r5)	#47
	lwz		r4,	0x1C(r3)	#48
	stw		r4,	0x1C(r5)	#49
	li		r4,	0		#50: viWidth of the copy, replaced by the patcher (or nop)
	sth		r4,	0x0E(r5)	#51
	li		r4,	0		#52: viXOrigin of the copy, replaced by the patcher (or nop)
	sth		r4,	0x0A(r5)	#53
	mr		r3,	r5		#54: VIConfigure gets the copy
pass:
	nop		#55: jump back to VIConfigure + 4, replaced by the patcher
	.long	0, 0, 0, 0, 0, 0, 0, 0	#56-63: scratch area of the copy (32 bytes)
