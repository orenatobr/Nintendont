#ifndef LOADING_MODULE_H
#define LOADING_MODULE_H

#include <stdint.h>

//Teconmoon: "Loading" with up to LOADING_DOTS moving dots at the bottom right of the screen, so a Virtual Console launch (a black screen for
//several seconds) does not look like a crash. Drawn by the CPU straight into the frame buffer from the video retrace callback, so it keeps
//moving while the loader waits and needs no GX.
#define LOADING_DOTS 5
#define LOADING_SCALE 3
#define LOADING_W (7 * 6 * LOADING_SCALE + LOADING_DOTS * 4 * LOADING_SCALE)
#define LOADING_H (9 * LOADING_SCALE)
#define LOADING_X0(width) ((width) - 40 - LOADING_W)
#define LOADING_Y0(height) ((height) - 30 - LOADING_H)

//Draws the text and `dots` dots (a negative number only wipes the area) into a YCbYCr frame buffer of width x height pixels.
//The area is painted with the luma of the top left pixel, so any black that is already on the screen matches.
void LoadingDraw(uint32_t *fb, int width, int height, int dots);

//Draws it on the frame buffer that is shown now and animates it. Stops by itself nowhere: call LoadingStop before anything else draws.
void LoadingStart(void);
//Removes it. Safe to call more than once and without LoadingStart.
void LoadingStop(void);

#endif
