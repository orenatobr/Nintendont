#ifndef HOME_MENU_H
#define HOME_MENU_H

/*
 * Teconmoon: the HOME menu of Nintendont, shown when HOME is pressed during a Wii U Virtual Console game, instead of leaving
 * to the Wii U menu at once. The PPC hook (PADReadGC.c) calls it in the game's own context, so the game stops while it is open.
 * It is a separate blob because the 12 KB of the hook are full. The loader copies it to HOME_MENU_ADDR on a Virtual Console
 * launch only: a word that is not HOME_MENU_MAGIC there means "no menu" and HOME leaves as before.
 */
#define HOME_MENU_ADDR 0x93014000
#define HOME_MENU_MAGIC 0x484F4D45 /* "HOME" */
#define HOME_MENU_SIZE 0x2000

/* an address of the frame buffer: 32 bits on the console, a pointer on the host */
typedef unsigned long hm_addr;

/* what the menu returns to the hook */
#define HOME_CONTINUE 0	/* back to the game */
#define HOME_EXIT 1	/* leave Nintendont (the Wii U menu on a Virtual Console launch) */

#define HOME_ITEMS 3	/* Continue, Reset, Wii U Menu */
#define HOME_ITEM_CONTINUE 0
#define HOME_ITEM_RESET 1
#define HOME_ITEM_EXIT 2

/* GameCube pad button bits the menu reads */
#define HOME_BTN_DOWN 0x0004
#define HOME_BTN_UP 0x0008
#define HOME_BTN_A 0x0100
#define HOME_BTN_B 0x0200

/* The panel is 90 x 56 units wide and high, one unit is `scale` pixels (4 on a 640 pixel picture, 2 below 560). */
#define HOME_PANEL_W 90
#define HOME_PANEL_H 56

/* Picture scale for a frame buffer `width` pixels wide: 4 from 560 pixels, 2 below. 0 when the panel does not fit in `width` x `height`. */
int HomeMenuScale(int width, int height);

/* Moves the selection for the button edges (UP and DOWN wrap round). */
int HomeMenuMove(int sel, unsigned edges);

/* What the edges decide: -1 nothing yet, else the item (A on the selected one, B asks for HOME_ITEM_CONTINUE). */
int HomeMenuChoice(int sel, unsigned edges);

/*
 * Draws the panel into a YCbYCr frame buffer at `base` (bytes per line `pitch`, `width` x `height` pixels), centered, with the
 * item `sel` highlighted. Returns 0 when the picture is too small for it and nothing was drawn.
 */
int HomeMenuDraw(hm_addr base, unsigned pitch, int width, int height, int sel);

#endif
