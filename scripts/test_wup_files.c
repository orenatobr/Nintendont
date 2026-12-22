/* Host test of common/include/WupFiles.h: the names of the files a Wii U package carries and where the loader puts them. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "WupFiles.h"

int main(void)
{
	char out[48];

	/* the first 6 bytes of the disc header: Final Fantasy Crystal Chronicles (USA) */
	assert(NinWupName(out, sizeof(out), "ini", "GCCE01") && !strcmp(out, "teconmoon/GCCE.ini"));
	assert(NinWupName(out, sizeof(out), "family", "GCCE01") && !strcmp(out, "teconmoon/GCC_.ini"));
	assert(NinWupName(out, sizeof(out), "gct", "GCCE01") && !strcmp(out, "codes/GCCE01.gct"));
	assert(NinWupName(out, sizeof(out), "static", "GCCE01") && !strcmp(out, "codes/GCCE01.static.gct"));

	/* a header that is not a game id (a blank or corrupt read) never makes a name; the header is longer than 6 bytes, only 6 count */
	assert(!NinWupName(out, sizeof(out), "gct", "GC\0E01"));
	assert(!NinWupName(out, sizeof(out), "gct", "GC/E01"));
	assert(!NinWupName(out, sizeof(out), "gct", "../etc"));
	assert(NinWupName(out, sizeof(out), "gct", "GCCE01\0\0") && !strcmp(out, "codes/GCCE01.gct"));

	/* an unknown kind and a buffer that is too small */
	assert(!NinWupName(out, sizeof(out), "other", "GCCE01"));
	assert(!NinWupName(out, 10, "static", "GCCE01"));

	/* the copy on the card sits in the loader's own folder, the kernel's path has no device */
	assert(NinWupCardPath(out, sizeof(out), "GCCE01", "gct") && !strcmp(out, "/teconmoon/wup/GCCE01.gct"));
	assert(NinWupCardPath(out, sizeof(out), "GCCE01", "static.gct") && !strcmp(out, "/teconmoon/wup/GCCE01.static.gct"));
	assert(!NinWupCardPath(out, 12, "GCCE01", "gct"));

	/* the package's Gecko file is used unless the user has one of their own in /codes/ */
	assert(NinWupUseGct(1, 0));
	assert(!NinWupUseGct(1, 1));
	assert(!NinWupUseGct(0, 0));
	assert(!NinWupUseGct(0, 1));

	puts("wup files: ok");
	return 0;
}
