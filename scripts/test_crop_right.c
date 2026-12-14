/*
 * Host test of common/include/CropRight.h with the words of the VIConfigure of Evolution Worlds (GEWE41, 0x801F5C94) and
 * Resident Evil Code: Veronica X (GCDE08, 0x8019E538) around the store of PanSizeX.
 */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "CropRight.h"

static const unsigned evolution[6] = { 0x807F0014, 0x907D0110, 0xA07D0102, 0xB07D010A, 0xA07D0104, 0xB07D010C };
static const unsigned veronica[6] = { 0x807F0014, 0x907D0110, 0xA07D0102, 0xB07D010A, 0xA07D0104, 0xB07D010C };

int main(void)
{
	unsigned w[6];
	memcpy(w, evolution, sizeof(w));
	assert(NinCropRight(w, 6, 624) == 1);
	assert(w[2] == 0x38600270); /* li r3,624 instead of lhz r3,0x102(r29) */
	assert(w[3] == evolution[3] && w[0] == evolution[0] && w[4] == evolution[4]);
	memcpy(w, veronica, sizeof(w));
	assert(NinCropRight(w, 6, 624) == 1 && w[2] == 0x38600270);
	/* two places: nothing is changed, the shape is not the one expected */
	unsigned two[8] = { 0xA07D0102, 0xB07D010A, 0, 0xA07D0102, 0xB07D010A, 0, 0, 0 };
	assert(NinCropRight(two, 8, 624) == 0 && two[0] == 0xA07D0102);
	/* a different register in the store is not the copy of FBSizeX */
	unsigned other[2] = { 0xA07D0102, 0xB09D010A };
	assert(NinCropRight(other, 2, 624) == 0);

	assert(NinPanWidth(0x474557) == 0);	/* Evolution Worlds: no crop, the bar is in the 3D viewport (see EwViewport.h) */
	assert(NinPanWidth(0x474344) == 608);	/* Resident Evil Code: Veronica X */
	assert(NinPanWidth(0x474D53) == 0);

	puts("crop right: ok");
	return 0;
}
