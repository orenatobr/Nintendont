#ifndef LOADING_MODULE_H
#define LOADING_MODULE_H

#include <stdint.h>

//Teconmoon: "Loading" with up to LOADING_DOTS moving dots at the bottom right of the screen, so a Virtual Console launch (a black screen for
//several seconds) does not look like a crash. The CPU writes the luma of the pixels straight into the loader frame buffer: no GX, no video
//interrupt callback (a retrace callback gave a black screen on the console). The dots move only when the loader main thread calls LoadingTick.
#define LOADING_DOTS 5
#define LOADING_STEP_MS 350
#define LOADING_SCALE 3
#define LOADING_W (7 * 6 * LOADING_SCALE + LOADING_DOTS * 4 * LOADING_SCALE)
#define LOADING_H (9 * LOADING_SCALE)
#define LOADING_X0(width) ((width) - 40 - LOADING_W)
#define LOADING_Y0(height) ((height) - 30 - LOADING_H)

//Draws the text and `dots` dots (a negative number only wipes the area) into a YCbYCr frame buffer of width x height pixels.
//The area is painted with the luma of the top left pixel, so any black that is already on the screen matches.
void LoadingDraw(uint32_t *fb, int width, int height, int dots);

//How many dots show `ms` milliseconds after the start: one more every LOADING_STEP_MS, from none to LOADING_DOTS and round again.
int LoadingDotsAt(uint32_t ms);

//Draws it on the loader frame buffer and turns the video on. A Virtual Console launch leaves the video black, so nothing shows without this.
void LoadingStart(void);
//Moves the dots when the time for the next one has come. Does nothing before LoadingStart and after LoadingStop.
void LoadingTick(void);
//Removes it and turns the video black again. Safe to call more than once and without LoadingStart. Call it before anything else draws
//and before the kernel loads the game: the game takes the memory this frame buffer is in.
void LoadingStop(void);
//Draws the full text once more and leaves the screen on: the video stays on through the launch, the game takes it over. Call it while GX still works.
void LoadingHold(void);

#endif
