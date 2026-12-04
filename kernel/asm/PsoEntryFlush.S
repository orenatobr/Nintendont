#include <asm.h>

/* Teconmoon: Phantasy Star Online, switcher to main DOL. Right before the entry the OSResetSystem of the switcher clears
   0x80000040-0xCB through the data cache, and FakeEntryLoad does not flush low memory. Cheat code the kernel writes there
   while it patches (see StaticGct.h) stayed hidden behind those cache lines. Write 0x80000000-0xFF back and drop it from
   the cache before the kernel is asked to patch. The last word is replaced by a branch to FakeEntryLoad. */
PsoEntryFlush:
	lis		r3,	0x8000
	li		r0,	8
	mtctr	r0
flush_line:
	dcbf	0,	r3
	addi	r3,	r3,	0x20
	bdnz	flush_line

	sync
	nop
