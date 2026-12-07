#ifndef HOME_MENU_H
#define HOME_MENU_H

/*
 * Teconmoon: the HOME menu of Nintendont, shown when HOME is pressed during a Wii U Virtual Console game, instead of leaving
 * to the Wii U menu at once. It follows the HOME menu of the Wii: a black bar on top with "HOME Menu" and a Close button, the
 * game dimmed in the middle with two big buttons, and a black bar at the bottom. The first button goes back to the Wii U.
 * The PPC hook (PADReadGC.c) calls it in the game's own context, so the game stops while it is open. It is a separate blob
 * because the 12 KB of the hook are full. The loader copies it to HOME_MENU_ADDR on a Virtual Console launch only: a word
 * that is not HOME_MENU_MAGIC there means "no menu" and HOME leaves as before.
 */
#define HOME_MENU_ADDR 0x93014000
#define HOME_MENU_MAGIC 0x484F4D45 /* "HOME" */
#define HOME_MENU_SIZE 0x8000

/* an address of the frame buffer: 32 bits on the console, a pointer on the host */
typedef unsigned long hm_addr;

/* what the menu returns to the hook */
#define HOME_CONTINUE 0	/* back to the game */
#define HOME_EXIT 1	/* leave Nintendont (the Wii U menu on a Virtual Console launch) */

/* the buttons: the two big ones left to right, then Close at the top right */
#define HOME_ITEMS 3
#define HOME_ITEM_EXIT 0	/* Wii U Menu */
#define HOME_ITEM_RESET 1	/* Reset */
#define HOME_ITEM_CLOSE 2	/* Close */

/* GameCube pad button bits the menu reads */
#define HOME_BTN_LEFT 0x0001
#define HOME_BTN_RIGHT 0x0002
#define HOME_BTN_DOWN 0x0004
#define HOME_BTN_UP 0x0008
#define HOME_BTN_A 0x0100
#define HOME_BTN_B 0x0200

/* The layout is drawn for a 640 x 480 picture (the sizes below are its pixels) and scaled to the real one. */
#define HOME_TOP_H 80		/* black bar on top */
#define HOME_BOTTOM_H 96	/* black bar at the bottom */
#define HOME_BIG_W 202
#define HOME_BIG_H 108
#define HOME_BIG_GAP 88
#define HOME_CLOSE_W 158
#define HOME_CLOSE_H 48

/* The menu itself, run in the context of the game: returns HOME_CONTINUE or HOME_EXIT. */
unsigned HomeMenu(void);

/* Scale of the layout for a `width` x `height` picture, in 8.8 fixed point (256 is 640 pixels wide). 0 when it does not fit. */
int HomeMenuScale(int width, int height);

/* Moves the selection: LEFT and UP go to the previous button, RIGHT and DOWN to the next, both ways wrap round. */
int HomeMenuMove(int sel, unsigned edges);

/* What the edges decide: -1 nothing yet, A takes the selected button, B closes the menu (HOME_ITEM_CLOSE). */
int HomeMenuChoice(int sel, unsigned edges);

/* The picture in the frame buffer, from the horizontal step register of the video interface (HSW, offset 0x48: pixels read
 * per line / 16 in the high byte, stride in 32 byte units in the low one), whether the output is interlaced, and the lines
 * the interface shows per field. */
void HomeMenuPicture(unsigned hsw, int interlaced, int field_lines, int *width, int *height, unsigned *pitch);

/* Dims the game between the two bars, with a scan line look (once: it darkens what it finds). Returns 0 when it does not fit. */
int HomeMenuDim(hm_addr base, unsigned pitch, int width, int height);

/* Draws the two bars, the title, the hint and the buttons with the button `sel` lit, over a picture of `width` x `height`
 * pixels (YCbYCr, `pitch` bytes per line). Returns 0 when it does not fit and nothing was drawn. */
int HomeMenuDraw(hm_addr base, unsigned pitch, int width, int height, int sel);

#endif
