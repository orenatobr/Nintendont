	# HOME_MENU_MAGIC first, so the hook can tell the blob is there, then the entry
	.extern HomeMenu

	.globl __start
__start:
	.long 0x484F4D45
	b HomeMenu
