/*
VIOverscanKeepHook.S for Nintendont (Kernel), Teconmoon

Put at the start of the game's GXAdjustForOverscan(rmin, rmout, hor, ver). It runs the function as the game
calls it, so the render height (efbHeight) stays the one the game expects, then gives the video output of rmout
the values of rmin: xfbHeight (+8), viYOrigin (+0xC) and viHeight (+0x10). The game copies its lines to the
taller frame buffer with the copy scale it computes from xfbHeight / efbHeight. rmin may be rmout (the
values are saved before the call). The word before the last one is the original first instruction and the
last one jumps back, both written by the patcher.
A second call on the same mode (rmin == rmout, already filled by this hook: efb 449, xfb 480, origin 0, viHeight 480)
starts again from the 480 lines of the game, so the SDK function does not take 2 * ver of the 449 lines a second time.
*/
#include <asm.h>

VIOverscanKeepHook:
	stwu	r1,	-0x20(r1)
	mflr	r0
	stw		r0,	0x24(r1)
	cmpw	r3,	r4	#in place (rmin == rmout) and already filled by this hook (480 lines, 449 render, origin 0):
	bne		save	#a second call on the same mode starts again from the 480 lines of the game, so the
	lhz		r0,	0x06(r3)	#render height is not left at 449 - 2 * 16 * 449 / 480 = 420 by the SDK function
	cmpwi	r0,	449
	bne		save
	lhz		r0,	0x08(r3)
	cmpwi	r0,	480
	bne		save
	lhz		r0,	0x0C(r3)
	cmpwi	r0,	0
	bne		save
	lhz		r0,	0x10(r3)
	cmpwi	r0,	480
	bne		save
	li		r0,	480
	sth		r0,	0x06(r3)
save:
	stw		r4,	0x08(r1)	#rmout
	lhz		r0,	0x08(r3)	#xfbHeight of rmin
	sth		r0,	0x0C(r1)
	lhz		r0,	0x0C(r3)	#viYOrigin
	sth		r0,	0x0E(r1)
	lhz		r0,	0x10(r3)	#viHeight
	sth		r0,	0x10(r1)
	bl		original
	lwz		r4,	0x08(r1)
	lhz		r0,	0x0C(r1)
	sth		r0,	0x08(r4)
	lhz		r0,	0x0E(r1)
	sth		r0,	0x0C(r4)
	lhz		r0,	0x10(r1)
	sth		r0,	0x10(r4)
	lhz		r0,	0x06(r4)	#448 render lines on 480: a game that divides 480 by 448 for the copy scale would copy 481
	cmpwi	r0,	448		#lines, one past its frame buffer; 449 render lines give exactly 480 (the extra line is the
	bne		done			#clear color of the render buffer)
	lhz		r0,	0x08(r4)
	cmpwi	r0,	480
	bne		done
	li		r0,	449
	sth		r0,	0x06(r4)
done:
	lwz		r0,	0x24(r1)
	mtlr	r0
	addi	r1,	r1,	0x20
	blr
original:
	nop		#original instruction, replaced by the patcher
	nop		#jump back to the function + 4, replaced by the patcher
