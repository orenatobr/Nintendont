#include <asm.h>

.set	RESET_STATUS,	0xD3003420
.set	FLUSH_LEN,		0xD3003424
.set	FLUSH_ADDR,		0xD3003428

FakeEntryLoad:
	lis		r3,	RESET_STATUS@h
	li		r0,	0x4DEA
	stw		r0,	RESET_STATUS@l(r3)
wait_loop:
	lwz		r4,	RESET_STATUS@l(r3)
	cmplw	r4,	r0
	beq		wait_loop
	mtlr	r4

	/* Teconmoon: while the kernel patched the game the video interface kept scanning the Loading screen of the loader (the loader sets
	   0x93003FD8 then). The game is about to start: put back the black state the launcher left, saved by the loader at 0x93003E00 (VTR
	   in the first half word, VTO at +0xC, VTE at +0x10), as before the Loading screen existed. Without it the VIInit of the game
	   shows a green flash. 44 bytes, 11 instructions. */
	lis		r5,	0x9300
	lwz		r6,	0x3FD8(r5)
	cmpwi	r6,	0
	beq		no_black
	lis		r8,	0xCC00
	lhz		r9,	0x3E00(r5)
	sth		r9,	0x2000(r8)
	lwz		r9,	0x3E0C(r5)
	stw		r9,	0x200C(r8)
	lwz		r9,	0x3E10(r5)
	stw		r9,	0x2010(r8)
no_black:

	lwz		r4,	FLUSH_LEN@l(r3)
	mtctr	r4

	lwz		r4,	FLUSH_ADDR@l(r3)
InvalidateRange1:
	dcbi	0,	r4
	icbi	0,	r4
	addi	r4,	r4,	0x20
	bdnz	InvalidateRange1

	li		r4,	0x100
	mtctr	r4
	lis		r4,	0x8000
	ori		r4,	r4,	0x1000

InvalidateRange2:
	dcbi	0,	r4
	icbi	0,	r4
	addi	r4,	r4,	0x20
	bdnz	InvalidateRange2

	sync
	isync

	blr
