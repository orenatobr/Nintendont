/*

Nintendont (Kernel) - Playing Gamecubes in Wii mode on a Wii U

Copyright (C) 2013  crediar

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation version 2.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License
along with this program; if not, write to the Free Software
Foundation, Inc., 51 Franklin Street, Fifth Floor, Boston, MA  02110-1301, USA.

*/
#include "string.h"
#include "global.h"
#include "common.h"
#include "alloc.h"
#include "DI.h"
#include "RealDI.h"
#include "ES.h"
#include "SI.h"
#include "BT.h"
#include "lwbt/bte.h"
#include "Stream.h"
#include "HID.h"
#include "EXI.h"
#include "sock.h"
#include "GCNCard.h"
#include "debug.h"
#include "../common/include/BarScan.h"
#include "../common/include/WiiUAspect.h"
#include "GCAM.h"
#include "TRI.h"
#include "Patch.h"

#include "diskio.h"
#include "usbstorage.h"
#include "SDI.h"
#include "ff_utf8.h"

//#define USE_OSREPORTDM 1

//#undef DEBUG
bool access_led = false;
u32 USBReadTimer = 0;
extern u32 s_size;
extern u32 s_cnt;

static FATFS *fatfs = NULL;
//this is just a single / as u16, easier to write in hex
static const WCHAR fatDevName[2] = { 0x002F, 0x0000 };

extern u32 SI_IRQ;
extern bool DI_IRQ, EXI_IRQ;
extern u32 WaitForRealDisc;
extern struct ipcmessage DI_CallbackMsg;
extern u32 DI_MessageQueue;
extern vu32 DisableSIPatch;
extern vu32 bbaEmuWanted;
extern char __bss_start, __bss_end;
extern char __di_stack_addr, __di_stack_size;

u32 virtentry = 0;
u32 drcAddress = 0;
u32 drcAddressAligned = 0;
bool isWiiVC = false;
bool wiiVCInternal = false;
bool isWidescreen = false;

/* Teconmoon: the aspect of the game waits until the game is loaded, so the Loading screen of the loader stays 16:9 (see WiiUAspect.h) */
/* HW_TIMER ticks (1898437 a second): half a second after the game is loaded, a quarter of a second after the HOME menu is closed.
   Both are guesses for how long the game needs to draw its own picture, to be tuned on a console. */
#define ASPECT_DELAY_LOAD	949219
#define ASPECT_DELAY_MENU	474609
static u32 earlyFromLoader = 0, oriWideSetting = 0, oriWideCaptured = 0, screenAspect = 0, gameAspect = 0, aspectPending = 0, aspectLoaded = 0, aspectTimer = 0, aspectDelay = ASPECT_DELAY_LOAD, menuOpen = 0;

static void WriteAspect(u32 value)
{
	if(read32(0xd8006a0) == value)
		return;
	dbgprintf("WiiU aspect: writing 0xd8006a0=%08x\r\n", value);
	write32(0xd8006a0, value), mask32(0xd8006a8, 0, 2);
}

/* The value of the console is read once, before the first write, and given back on exit. */
static void CaptureWideSetting(void)
{
	if(!oriWideCaptured)
	{
		oriWideSetting = read32(0xd8006a0);
		oriWideCaptured = 1;
	}
}

/* The loader knows the game before the kernel gets the config: the Loading screen takes the aspect of the game at once (Wii U Widescreen on or off). */
static void EarlyAspect(u32 wide)
{
	if(!IsWiiU())
		return;
	CaptureWideSetting();
	const u32 value = NinGameAspect(wide, isWidescreen, oriWideSetting);
	WriteAspect(value);
	earlyFromLoader = 1 + (wide != 0);	//the log of the SD card is not up yet in the selection loop: this is printed after ConfigInit
	dbgprintf("WiiU aspect: early from the loader, Wii U Widescreen=%d, console 16:9=%d, now %08x\r\n", (int)wide, isWidescreen, value);
}

/* Applies the aspect of the game half a second after it is loaded (the video is black then), or after a minute in any case. */
static void ApplyGameAspect(u32 kernelStart)
{
	if(!aspectPending || menuOpen)
		return;
	if(aspectLoaded ? (TimerDiffTicks(aspectTimer) > aspectDelay) : (TimerDiffSeconds(kernelStart) > 60))
	{
		aspectPending = 0;
		WriteAspect(gameAspect);
	}
}

/* the game code is patched, the game starts now */
static void GameLoaded(void)
{
	if(!aspectLoaded)
	{
		aspectLoaded = 1;
		aspectDelay = ASPECT_DELAY_LOAD;
		aspectTimer = read32(HW_TIMER);
	}
}
/*
 * Experimental (Config > XFB Scan): logs the black bars of the picture. The PPC hook (PADReadGC.c) can read the
 * video registers, the ARM kernel cannot (it crashed the console), so the hook leaves the XFB address and the
 * raw registers at 0x13003F00 and the kernel reads the XFB from main memory, which is safe. The XFB is read as
 * 640x480 YUY2.
 */
#define NIN_XFB_SCAN_MEM	(0x13003F00)
#define NIN_XFB_W		(640)
#define NIN_XFB_H		(480)
extern u32 XfbScanBase, XfbScanLen;
/*
 * Who touches a video mode in memory: looks in the game code for `lis rD,hi(mode)` followed within 12 words by an
 * instruction whose base register is rD and whose offset is in the mode (the mode address + 0 to 0x3F), which is
 * how the code that fills the mode reaches it (sth rS,6|8|0x10(rD) etc.). Logs up to 24 of them.
 */
static void XfbLogModeRefs(u32 ptr)
{
	u32 lo = ptr & 0xFFFF, hi = (((ptr >> 16) + ((lo & 0x8000) ? 1 : 0)) & 0xFFFF), a, k, hits = 0, end = XfbScanBase + XfbScanLen;
	for(a = XfbScanBase; a + 52 < end && hits < 24; a += 4)
	{
		u32 w = read32(a);
		if((w & 0xFC1F0000) != 0x3C000000 || (w & 0xFFFF) != hi)
			continue;
		u32 rD = (w >> 21) & 31;
		for(k = 1; k <= 12; k++)
		{
			u32 x = read32(a + 4 * k), off = x & 0xFFFF, op = x >> 26;
			if(((x >> 16) & 31) == rD && (op == 44 || op == 36 || op == 14 || op == 38 || op == 40 || op == 32) && off >= lo && off < lo + 0x40)
			{
				dbgprintf("ModeRef: 0x%08X: lis %08X ... [0x%08X] %08X | %08X %08X %08X %08X %08X %08X\r\n", a, w, a + 4 * k, x,
					read32(a + 4 * k - 8), read32(a + 4 * k - 4), read32(a + 4 * k + 4), read32(a + 4 * k + 8), read32(a + 4 * k + 12), read32(a + 4 * k + 16));
				hits++;
			}
		}
	}
	dbgprintf("ModeRef: %d reference(s) to 0x%08X in 0x%08X, length 0x%X\r\n", hits, ptr, XfbScanBase, XfbScanLen);
	{	//the small data register r13: a global reached as offset(r13). Its value is set at the start of the game (lis r13 + addi/ori r13)
		u32 r13 = 0, n;
		for(a = XfbScanBase; a < XfbScanBase + 0x2000 && a + 28 < end && !r13; a += 4)
		{
			if(read32(a) == 0x3DA00000 + 0 || (read32(a) & 0xFFFF0000) == 0x3DA00000)
			{
				for(n = 1; n <= 6; n++)
				{
					u32 y = read32(a + 4 * n);
					if((y & 0xFFFF0000) == 0x39AD0000)
						r13 = ((read32(a) & 0xFFFF) << 16) + (u32)(s32)(s16)(y & 0xFFFF);
					else if((y & 0xFFFF0000) == 0x61AD0000)
						r13 = ((read32(a) & 0xFFFF) << 16) | (y & 0xFFFF);
					if(r13)
						break;
				}
			}
		}
		dbgprintf("ModeRef: r13 = 0x%08X\r\n", r13);
		if(r13)
		{
			s32 lo13 = (s32)ptr - (s32)r13;
			hits = 0;
			for(a = XfbScanBase; a + 20 < end && hits < 24; a += 4)
			{
				u32 x = read32(a), op = x >> 26;
				s32 off = (s32)(s16)(x & 0xFFFF);
				if(((x >> 16) & 31) == 13 && (op == 44 || op == 36 || op == 14 || op == 38 || op == 40 || op == 32) && off >= lo13 && off < lo13 + 0x40)
				{
					dbgprintf("ModeRef13: 0x%08X: %08X %08X [%08X] %08X %08X %08X off %d\r\n", a, read32(a - 8), read32(a - 4), x,
						read32(a + 4), read32(a + 8), read32(a + 12), off - lo13);
					hits++;
				}
			}
			dbgprintf("ModeRef13: %d reference(s), r13 offset 0x%X\r\n", hits, lo13);
		}
	}
}

/* the video mode the game passes to VIConfigure, left by the hook at 0x13003F20 (see VIWidthHook.S) */
static void XfbLogViMode(void)
{
	static u32 lastPtr = 0, lastSum = 0;
	u32 ptr, p, sum;
	sync_before_read((void*)NIN_XFB_SCAN_MEM, 0x40);
	ptr = read32(NIN_XFB_SCAN_MEM + 0x20);
	p = ptr & 0x017FFFFF;
	if(ptr < 0x80000000 || ptr >= 0x81800000)
		return;
	sync_before_read((void*)(p & ~31u), 0x60);
	sum = read32(p) ^ read32(p + 4) ^ read32(p + 8) ^ read32(p + 0xC) ^ read32(p + 0x10) ^ read32(p + 0x14);
	if(ptr == lastPtr && sum == lastSum)
		return;
	lastPtr = ptr;
	lastSum = sum;
	if(read16(p + 4) == 640 && XfbScanLen != 0)
		XfbLogModeRefs(ptr);
	dbgprintf("VI mode: 0x%08X tv=%08x fb=%d efb=%d xfb=%d xorig=%d yorig=%d w=%d h=%d xfbmode=%d\r\n", ptr, read32(p),
		read16(p + 4), read16(p + 6), read16(p + 8), read16(p + 0xA), read16(p + 0xC), read16(p + 0xE), read16(p + 0x10), read32(p + 0x14));
}

/* Wario World (GWWE, title 0x475757) with the XFB Scan: the game keeps the two frame buffer pointers and the heap it takes them from in its small data
   area (r13 = 0x802056E0: -0x7CC8, -0x7CC4, -0x7DF8 and -0x7DF0). A pointer of 0 after the mode with a 480 line frame buffer means the allocation failed
   (the game does not check it). Logged when one of the four words changes. */
extern u32 TITLE_ID;
static void XfbLogWario(void)
{
	static u32 last[4] = { 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF, 0xFFFFFFFF };
	u32 v[4], i, changed = 0;
	if(TITLE_ID != 0x475757)
		return;
	sync_before_read((void*)0x1FDA00, 0x20);
	sync_before_read((void*)0x1FDEE0, 0x20);
	v[0] = read32(0x1FDA18);
	v[1] = read32(0x1FDA1C);
	v[2] = read32(0x1FDEE8);
	v[3] = read32(0x1FDEF0);
	for(i = 0; i < 4; i++)
		if(v[i] != last[i])
			changed = 1, last[i] = v[i];
	if(changed)
		dbgprintf("Wario XFB: xfb0=%08x xfb1=%08x heap=%08x alloc=%08x\r\n", v[0], v[1], v[2], v[3]);
}

/* A word of the PPC memory (the PPC side wrote the caches back, see XfbDiag in PADReadGC.c); 0 for an address outside the 24 MB of the game. */
static u32 PpcWord(u32 va)
{
	u32 p = va & 0x017FFFFF;
	if(va < 0x80000000 || va >= 0x81800000 || (va & 3))
		return 0;
	sync_before_read((void*)(p & ~31u), 32);
	return read32(p);
}

/* What the PPC left for a game that stops after its first frame: the interrupt state, and what each thread of the game waits on, walked here
   from the OS active thread queue (0x800000DC, linkActive at 0x2FC of the OSThread). Logged when it changes and then every tenth time. */
static void XfbLogDiag(void)
{
	static u32 lastKey = 0, quiet = 0;
	u32 key = 0, n, i, th;
	u32 w[10];
	sync_before_read((void*)(NIN_XFB_SCAN_MEM + 0x20), 0x20);
	for(i = 9; i < 13; i++)
		key = key * 31 + read32(NIN_XFB_SCAN_MEM + 4 * i);
	if(read32(NIN_XFB_SCAN_MEM + 0x24) == 0)
		return; //the PPC side has not run it yet
	for(th = PpcWord(0x800000DC), n = 0; n < 8 && th; th = PpcWord(th + 0x2FC), n++)
		key = key * 31 + PpcWord(th + 0x2C8) + PpcWord(th + 0x2DC) + PpcWord(th + 0x198);
	if(key == lastKey && quiet++ % 10 != 0)
		return;
	lastKey = key;
	dbgprintf("XFB diag: PI intsr=%08x intmr=%08x CP status/PE isr=%08x VI di0=%08x current thread=%08x\r\n",
		read32(NIN_XFB_SCAN_MEM + 0x24), read32(NIN_XFB_SCAN_MEM + 0x28), read32(NIN_XFB_SCAN_MEM + 0x2C), read32(NIN_XFB_SCAN_MEM + 0x30),
		PpcWord(0x800000E4));
	for(th = PpcWord(0x800000DC), n = 0; n < 8 && th; th = PpcWord(th + 0x2FC), n++)
	{
		u32 sp = PpcWord(th + 4);
		w[0] = PpcWord(th + 0x2C8);
		w[1] = PpcWord(th + 0x2D0);
		w[2] = PpcWord(th + 0x2DC);
		w[3] = PpcWord(th + 0x198);
		w[4] = PpcWord(th + 0x84);
		for(i = 0; i < 4; i++)
		{
			sp = PpcWord(sp);
			w[5 + i] = PpcWord(sp + 4);
		}
		dbgprintf("XFB thread %08x state/attr=%08x pri=%d queue=%08x srr0=%08x lr=%08x back=%08x %08x %08x %08x\r\n",
			th, w[0], w[1], w[2], w[3], w[4], w[5], w[6], w[7], w[8]);
	}
}

static void XfbBarScan(void)
{
	static u32 lastSeq = 0, lastKey = 0xFFFFFFFF, quiet = 0;
	u32 seq, xfb, key;
	NinBars b;
	XfbLogWario();
	XfbLogViMode();
	sync_before_read((void*)NIN_XFB_SCAN_MEM, 0x20);
	seq = read32(NIN_XFB_SCAN_MEM);
	if(seq == lastSeq)
		return;
	lastSeq = seq;
	XfbLogDiag();
	xfb = read32(NIN_XFB_SCAN_MEM + 4);
	if(xfb == 0 || xfb + NIN_XFB_W * 2 * NIN_XFB_H > 0x01800000)
	{
		if(quiet++ % 10 == 0)
			dbgprintf("XFB scan: no usable XFB, xfb=%08x TFBL=%08x VTR/DCR=%08x PICCONF/HSR=%08x\r\n",
				xfb, read32(NIN_XFB_SCAN_MEM + 16), read32(NIN_XFB_SCAN_MEM + 8), read32(NIN_XFB_SCAN_MEM + 12));
		return;
	}
	sync_before_read_align32((void*)xfb, NIN_XFB_W * 2 * NIN_XFB_H);
	b = NinScanBars((const unsigned char*)xfb, NIN_XFB_W, NIN_XFB_H, NIN_XFB_W * 2);
	key = (b.left << 24) ^ (b.right << 16) ^ (b.top << 8) ^ b.bottom ^ (b.all_black << 31);
	if(key == lastKey && quiet++ % 10 != 0)
		return;
	lastKey = key;
	dbgprintf("XFB scan: xfb=%08x left=%d right=%d top=%d bottom=%d all_black=%d (VTR/DCR=%08x PICCONF/HSR=%08x TFBL=%08x)\r\n",
		xfb, b.left, b.right, b.top, b.bottom, b.all_black,
		read32(NIN_XFB_SCAN_MEM + 8), read32(NIN_XFB_SCAN_MEM + 12), read32(NIN_XFB_SCAN_MEM + 16));
	{	//Teconmoon: how bright each column of the right edge is, for a bar that is not black (Code Veronica)
		u8 edge[48];
		char text[48 * 3 + 1];
		u32 i;
		NinColumnLuma((const unsigned char*)xfb, NIN_XFB_H, NIN_XFB_W * 2, NIN_XFB_W - 48, 48, edge);
		for(i = 0; i < 48; i++)
			_sprintf(text + 3 * i, "%02x ", edge[i]);
		dbgprintf("XFB scan: Y of columns %d to %d: %s\r\n", NIN_XFB_W - 48, NIN_XFB_W - 1, text);
	}
	{	//Teconmoon: the same for the whole width, 10 columns per value, to find a bar that is not at the edge
		char text[64 * 3 + 1];
		u8 part[10];
		u32 i, k, sum;
		for(i = 0; i < 64; i++)
		{
			NinColumnLuma((const unsigned char*)xfb, NIN_XFB_H, NIN_XFB_W * 2, i * 10, 10, part);
			for(sum = 0, k = 0; k < 10; k++)
				sum += part[k];
			_sprintf(text + 3 * i, "%02x ", sum / 10);
		}
		dbgprintf("XFB scan: Y per 10 columns from 0: %s\r\n", text);
	}
}

int _main( int argc, char *argv[] )
{
	//BSS is in DATA section so IOS doesnt touch it, we need to manually clear it
	//dbgprintf("memset32(%08x, 0, %08x)\n", &__bss_start, &__bss_end - &__bss_start);
	memset32(&__bss_start, 0, &__bss_end - &__bss_start);
	sync_after_write(&__bss_start, &__bss_end - &__bss_start);

	//Important to do this as early as possible
	if(read32(0x20109740) == 0xE59F1004)
		virtentry = 0x20109740; //Address on Wii 
	else if(read32(0x2010999C) == 0xE59F1004)
		virtentry = 0x2010999C; //Address on WiiU

	//Use libwiidrc values to detect Wii VC
	sync_before_read((void*)0x12FFFFC0, 0x20);
	isWiiVC = read32(0x12FFFFC0);
	if(isWiiVC)
	{
		drcAddress = read32(0x12FFFFC4); //used in PADReadGC.c
		drcAddressAligned = ALIGN_BACKWARD(drcAddress,0x20);
	}

	isWidescreen = read32(0x132C0498);

	s32 ret = 0;
	u32 DI_Thread = 0;

	BootStatus(0, 0, 0);

	if(!isWiiVC)
	{
		//Enable DVD Access
		write32(HW_DIFLAGS, read32(HW_DIFLAGS) & ~DI_DISABLEDVD);
	}

	thread_set_priority( 0, 0x50 );

	//Early HID for loader
	HIDInit();

	dbgprintf("Sending signal to loader\r\n");
	BootStatus(1, 0, 0);
	mdelay(10);

	//give power button to loader
	set32(HW_GPIO_ENABLE, GPIO_POWER);
	clear32(HW_GPIO_DIR, GPIO_POWER);
	set32(HW_GPIO_OWNER, GPIO_POWER);

	//Loader running, selects games
	while(1)
	{
		_ahbMemFlush(1);
		sync_before_read((void*)RESET_STATUS, 0x20);
		vu32 reset_status = read32(RESET_STATUS);
		if(reset_status != 0)
		{
			if(reset_status == 0x0DEA)
				break; //game selected
			else if(reset_status == 0x1DEA)
			{	//leaving before a game: give the aspect of the console back if the early aspect changed it
				if(oriWideCaptured && IsWiiU())
				{
					write32(0xd8006a0, oriWideSetting);
					mask32(0xd8006a8, 0, 2);
				}
				goto WaitForExit;
			}
			else if(reset_status == NIN_STATUS_EARLY_WIDE_ON || reset_status == NIN_STATUS_EARLY_WIDE_OFF)
				EarlyAspect(reset_status == NIN_STATUS_EARLY_WIDE_ON);
			write32(RESET_STATUS, 0);
			sync_after_write((void*)RESET_STATUS, 0x20);
		}
		HIDUpdateRegisters(1);
		udelay(20);
		cc_ahbMemFlush(1);
	}
	//get time from loader
	InitCurrentTime();
	//get config from loader
	ConfigSyncBeforeRead();

	u32 UseUSB = ConfigGetConfig(NIN_CFG_USB);
	SetDiskFunctions(UseUSB);

	BootStatus(2, 0, 0);
	if(UseUSB)
	{
		ret = USBStorage_Startup();
		dbgprintf("USB:Drive size: %dMB SectorSize:%d\r\n", s_cnt / 1024 * s_size / 1024, s_size);
	}
	else
	{
		s_size = PAGE_SIZE512; //manually set s_size
		ret = SDHCInit();
	}
	if(ret != 1)
	{
		dbgprintf("Device Init failed:%d\r\n", ret );
		BootStatusError(-2, ret);
		mdelay(4000);
		Shutdown();
	}

	//Verification if we can read from disc
	if(memcmp(ConfigGetGamePath(), "di", 3) == 0)
	{
		if(isWiiVC) //will be inited later
			wiiVCInternal = true;
		else //will shutdown on fail
			RealDI_Init();
	}
	BootStatus(3, 0, 0);
	fatfs = (FATFS*)malloca( sizeof(FATFS), 32 );

	s32 res = f_mount( fatfs, fatDevName, 1 );
	if( res != FR_OK )
	{
		dbgprintf("ES:f_mount() failed:%d\r\n", res );
		BootStatusError(-3, res);
		mdelay(4000);
		Shutdown();
	}
	
	BootStatus(4, 0, 0);

	BootStatus(5, 0, 0);

	FIL fp;
	s32 fres = f_open_char(&fp, "/bladie", FA_READ|FA_OPEN_EXISTING);
	switch (fres)
	{
		case FR_OK:
			f_close(&fp);
			break;

		case FR_NO_PATH:
		case FR_NO_FILE:
			fres = FR_OK;
			break;

		default:
		case FR_DISK_ERR:
			BootStatusError(-5, fres);
			mdelay(4000);
			Shutdown();
			break;
	}

	if(!UseUSB) //Use FAT values for SD
		s_cnt = fatfs->n_fatent * fatfs->csize;

	BootStatus(6, s_size, s_cnt);

	BootStatus(7, s_size, s_cnt);
	ConfigInit();

	if (ConfigGetConfig(NIN_CFG_LOG))
		SDisInit = 1;  // Looks okay after threading fix
	dbgprintf("Game path: %s\r\n", ConfigGetGamePath());

	//Teconmoon: the Loading screen has the aspect of the game, so it is written as soon as the config is known (the rest of the start takes
	//seconds, during which a 4:3 game showed its Loading screen in 16:9 first). The value of the console is kept to give it back on exit.
	if (IsWiiU())
	{
		CaptureWideSetting();
		gameAspect = NinGameAspect(ConfigGetWiiUWide(), isWidescreen, oriWideSetting);
		screenAspect = gameAspect;
		WriteAspect(screenAspect);
		dbgprintf("WiiU aspect: early, console 16:9=%d, Wii U Widescreen option=%d, DMCU register was %08x, now %08x, the loader had asked: %s\r\n",
			isWidescreen, ConfigGetWiiUWide(), oriWideSetting, gameAspect, earlyFromLoader == 0 ? "no" : earlyFromLoader == 2 ? "16:9" : "4:3");
	}

	BootStatus(8, s_size, s_cnt);

	memset32((void*)RESET_STATUS, 0, 0x20);
	sync_after_write((void*)RESET_STATUS, 0x20);

	memset32((void*)0x13003100, 0, 0x30);
	sync_after_write((void*)0x13003100, 0x30);
	memset32((void*)0x13160000, 0, 0x20);
	sync_after_write((void*)0x13160000, 0x20);

	memset32((void*)0x13026500, 0, 0x100);
	sync_after_write((void*)0x13026500, 0x100);

	BootStatus(9, s_size, s_cnt);

	DIRegister();
	DI_Thread = do_thread_create(DIReadThread, ((u32*)&__di_stack_addr), ((u32)(&__di_stack_size)), 0x78);
	thread_continue(DI_Thread);

	DIinit(true);

	BootStatus(10, s_size, s_cnt);

	TRIInit();

	EXIInit();

	BootStatus(11, s_size, s_cnt);

	SIInit();
	StreamInit();

	PatchInit();

	SOCKInit();
//Tell PPC side we are ready!
	cc_ahbMemFlush(1);
	mdelay(1000);
	dbgprintf("Kernel ready, telling the loader\r\n");
	BootStatus(0xdeadbeef, s_size, s_cnt);
	mdelay(1000); //wait before hw flag changes
	dbgprintf("Kernel Start\r\n");
#ifdef USE_OSREPORTDM
	write32( 0x1860, 0xdeadbeef );	// Clear OSReport area
	sync_after_write((void*)0x1860, 0x20);
#endif
	u32 Now = read32(HW_TIMER);
	u32 PADTimer = Now;
	u32 DiscChangeTimer = Now;
	u32 ResetTimer = Now;
	u32 InterruptTimer = Now;
	u32 XfbScanTimer = Now;
	u32 RumbleLogTimer = Now;
	if(ConfigGetConfig(NIN_CFG_XFB_SCAN))
	{	//clear what the PPC hook reports, the memory can hold old data
		memset((void*)NIN_XFB_SCAN_MEM, 0, 0x40);
		sync_after_write((void*)NIN_XFB_SCAN_MEM, 0x40);
	}
#ifdef PERFMON
	u32 loopCnt = 0;
	u32 loopPrintTimer = Now;
#endif
	USBReadTimer = Now;
	u32 Reset = 0;
	bool SaveCard = false;

	//enable ios led use
	access_led = ConfigGetConfig(NIN_CFG_LED);
	if(access_led)
	{
		set32(HW_GPIO_ENABLE, GPIO_SLOT_LED);
		clear32(HW_GPIO_DIR, GPIO_SLOT_LED);
		clear32(HW_GPIO_OWNER, GPIO_SLOT_LED);
	}

	set32(HW_GPIO_ENABLE, GPIO_SENSOR_BAR);
	clear32(HW_GPIO_DIR, GPIO_SENSOR_BAR);
	clear32(HW_GPIO_OWNER, GPIO_SENSOR_BAR);
	set32(HW_GPIO_OUT, GPIO_SENSOR_BAR);	//turn on sensor bar

	clear32(HW_GPIO_OWNER, GPIO_POWER); //take back power button

	write32( HW_PPCIRQMASK, (1<<30) ); //only allow IPC IRQ
	write32( HW_PPCIRQFLAG, read32(HW_PPCIRQFLAG) );

	//This bit seems to be different on japanese consoles
	u32 ori_ppcspeed = read32(HW_PPCSPEED);
	//Teconmoon: the value this write would give, and whether it was written. On a Wii U Virtual Console launch the write is skipped: the PPC clock bit changes
	//while the video is running, a candidate for the green band before a game (upstream issue 1301) that the VI registers of the loader did not explain.
	u32 want_ppcspeed;
	switch (BI2region)
	{
		case BI2_REGION_JAPAN:
		case BI2_REGION_SOUTH_KOREA:
		default:
			// JPN games.
			want_ppcspeed = ori_ppcspeed | (1<<17);
			break;

		case BI2_REGION_USA:
		case BI2_REGION_PAL:
			// USA/PAL games.
			want_ppcspeed = ori_ppcspeed & ~(1<<17);
			break;
	}
	write32(HW_PPCSPEED, want_ppcspeed);
	dbgprintf("PPCSPEED: now=%08x wanted=%08x written\r\n", ori_ppcspeed, want_ppcspeed); //fork.30 log: now == wanted on a Wii U VC launch, the write changes nothing

	// Set the Wii U widescreen setting
	if (IsWiiU())
	{
		//Teconmoon: log what is decided, the DMCU registers also matter to plugins that patch the GamePad display
		dbgprintf("WiiU aspect: console 16:9=%d, Wii U Widescreen option=%d (Resident Evil 4 counts as on), DMCU register 0xd8006a0=%08x, config=%08x\r\n",
			isWidescreen, ConfigGetWiiUWide(), oriWideSetting, ncfg->Config);
		//the Loading screen and the HOME menu have the aspect of the game (its ini: 16:9 for a 16:9 game, 4:3 for a 4:3 one), written early above
		WriteAspect(screenAspect);
		aspectPending = (gameAspect != screenAspect);
		dbgprintf("WiiU aspect: screens=%08x game=%08x, the game value %s\r\n", screenAspect, gameAspect, aspectPending ? "waits for the game" : "is the same");
	}
	const u32 kernelStart = read32(HW_TIMER);

	while (1)
	{
		_ahbMemFlush(0);
#ifdef PERFMON
		loopCnt++;
		if(TimerDiffTicks(loopPrintTimer) > 1898437)
		{
			dbgprintf("%08i\r\n",loopCnt);
			loopPrintTimer = read32(HW_TIMER);
			loopCnt = 0;
		}
#endif
		if(ConfigGetConfig(NIN_CFG_XFB_SCAN) && TimerDiffTicks(XfbScanTimer) > 1898437) //about every second
		{
			XfbBarScan();
			XfbScanTimer = read32(HW_TIMER);
		}
		//Teconmoon: log every change of what the game asks the motors of the 4 controllers (0 off, 1 on, 2 stop at once), so the log
		//tells if a game asks for rumble at all (6.521 could not tell a game that never asks from one whose request is lost)
		if(TimerDiffTicks(RumbleLogTimer) > 94922) //about 20 times a second
		{
			static u32 lastAsk[4];
			u32 ask[4], k, changed = 0;
			sync_before_read((void*)0x13003010, 0x10);
			for(k = 0; k < 4; k++)
			{
				ask[k] = read32(0x13003010 + 4 * k) & 3;
				if(ask[k] != lastAsk[k])
					changed = 1;
				lastAsk[k] = ask[k];
			}
			//Teconmoon: signature for the Wii U side NinRumble plugin, it scans the physical memory for it to find the base of the vWii MEM2
			//and then reads the 4 words at 0x13003010 to vibrate the GamePad. Rewritten here in case the PPC side cleared the page.
			//0x130030A0 is free: the page is shared with the PPC side (see mem_map.txt) and 6.528 wrote the signature at 0x13003068 and
			//0x1300306C, which hold PADForceConnected and drcAddress, so the GamePad code read the address 0x4D424C31 (black screen).
			//Layout of the page shared with the PPC side, kernel writes must stay out of the words the PPC side owns:
			//0x13003010-0x1300301C pad motor commands (PPC writes), 0x13003020-0x13003024 HID motor and game setting (PPC),
			//0x13003040-0x13003060 BT motor and channel free, 0x13003060-0x13003070 SIInited, PADSwitchRequired, PADForceConnected,
			//drcAddress, drcAddressAligned (kernel writes them once in Patch.c, the PPC side reads them), 0x13003080 Triforce test menu,
			//0x130030A0-0x130030A8 this signature (kernel only), 0x13003100 and up PadBuff and the rest (mem_map.txt).
			write32(0x130030A0, 0x4E494E52); //NINR
			write32(0x130030A4, 0x4D424C31); //MBL1
			sync_after_write((void*)0x130030A0, 0x20);
			if(changed)
				dbgprintf("Rumble: the game asks %d %d %d %d (pads 1 to 4)\r\n", (int)ask[0], (int)ask[1], (int)ask[2], (int)ask[3]);
			RumbleLogTimer = read32(HW_TIMER);
		}
		//Does interrupts again if needed
		if(TimerDiffTicks(InterruptTimer) > 15820) //about 120 times a second
		{
			sync_before_read((void*)INT_BASE, 0x80);
			if((read32(RSW_INT) & 2) || (read32(DI_INT) & 4) || 
				(read32(SI_INT) & 8) || (read32(EXI_INT) & 0x10))
				write32(HW_IPC_ARMCTRL, 8); //throw irq
			InterruptTimer = read32(HW_TIMER);
		}
		#ifdef PATCHALL
		if (EXI_IRQ == true)
		{
			if(EXICheckTimer())
				EXIInterrupt();
		}
		#endif
		if (SI_IRQ != 0)
		{
			if ((TimerDiffTicks(PADTimer) > 7910) || (SI_IRQ & 0x2))	// about 240 times a second
			{
				SIInterrupt();
				PADTimer = read32(HW_TIMER);
			}
		}
		if(DI_IRQ == true)
		{
			if(DiscCheckAsync())
				DIInterrupt();
			else if(!bbaEmuWanted)
				udelay(200); //let the driver load data
		}
		else if(SaveCard == true) /* DI IRQ indicates we might read async, so dont write at the same time */
		{
			if(TimerDiffSeconds(Now) > 2) /* after 3 second earliest */
			{
				GCNCard_Save();
				SaveCard = false;
			}
		}
		else if(UseUSB && TimerDiffSeconds(USBReadTimer) > 149) /* Read random sector every 2 mins 30 secs */
		{
			DIFinishAsync(); //if something is still running
			DI_CallbackMsg.result = -1;
			sync_after_write(&DI_CallbackMsg, 0x20);
			IOS_IoctlAsync( DI_Handle, 2, NULL, 0, NULL, 0, DI_MessageQueue, &DI_CallbackMsg );
			DIFinishAsync();
			USBReadTimer = read32(HW_TIMER);
		}
		else /* No device I/O so make sure this stays updated */
			GetCurrentTime();
		udelay(20); //wait for other threads

		if( WaitForRealDisc == 1 )
		{
			if(RealDI_NewDisc())
			{
				DiscChangeTimer = read32(HW_TIMER);
				WaitForRealDisc = 2; //do another flush round, safety!
			}
		}
		else if( WaitForRealDisc == 2 )
		{
			if(TimerDiffSeconds(DiscChangeTimer))
			{
				//identify disc after flushing everything
				RealDI_Identify(false);
				//clear our fake regs again
				sync_before_read((void*)DI_BASE, 0x40);
				write32(DI_IMM, 0);
				write32(DI_COVER, 0);
				sync_after_write((void*)DI_BASE, 0x40);
				//mask and clear interrupts
				write32( DIP_STATUS, 0x54 );
				//disable cover irq which DIP enabled
				write32( DIP_COVER, 4 );
				DIInterrupt();
				WaitForRealDisc = 0;
			}
		}

		if ( DiscChangeIRQ == 1 )
		{
			DiscChangeTimer = read32(HW_TIMER);
			DiscChangeIRQ = 2;
		}
		else if ( DiscChangeIRQ == 2 )
		{
			if ( TimerDiffSeconds(DiscChangeTimer) > 2 )
			{
				DIInterrupt();
				DiscChangeIRQ = 0;
			}
		}
		_ahbMemFlush(1);
		DIUpdateRegisters();
		#ifdef PATCHALL
		EXIUpdateRegistersNEW();
		GCAMUpdateRegisters();
		BTUpdateRegisters();
		HIDUpdateRegisters(0);
		if(DisableSIPatch == 0) SIUpdateRegisters();
		#endif
		if(bbaEmuWanted)
		{
			SOCKUpdateRegisters();
			udelay(200);
		}
		StreamUpdateRegisters();
		CheckOSReport();
		if(GCNCard_CheckChanges())
		{
			Now = read32(HW_TIMER);
			SaveCard = true;
		}
		sync_before_read((void*)RESET_STATUS, 0x20);
		vu32 reset_status = read32(RESET_STATUS);
		if (reset_status == 0x1DEA)
		{
			dbgprintf("Game Exit\r\n");
			DIFinishAsync();
			break;
		}
		if (reset_status == 0x3DEA)
		{
			if (Reset == 0)
			{
				dbgprintf("Fake Reset IRQ\r\n");
				write32( RSW_INT, 0x2 ); // Reset irq
				sync_after_write( (void*)RSW_INT, 0x20 );
				write32(HW_IPC_ARMCTRL, 8); //throw irq
				Reset = 1;
			}
		}
		else if (Reset == 1)
		{
			write32( RSW_INT, 0x10000 ); // send pressed
			sync_after_write( (void*)RSW_INT, 0x20 );
			ResetTimer = read32(HW_TIMER);
			Reset = 2;
		}
		/* The cleanup is not connected to the button press */
		if (Reset == 2)
		{
			if (TimerDiffTicks(ResetTimer) > 949219) //free after half a second
			{
				write32( RSW_INT, 0 ); // done, clear
				sync_after_write( (void*)RSW_INT, 0x20 );
				Reset = 0;
			}
		}
		if(reset_status == 0x4DEA)
		{
			PatchGame();
			GameLoaded();
		}
		if(reset_status == 0x5DEA)
		{
			SetIPL();
			PatchGame();
			GameLoaded();
		}
		if(reset_status == NIN_STATUS_ASPECT_SCREEN || reset_status == NIN_STATUS_ASPECT_GAME)
		{	//Teconmoon: the HOME menu is 16:9 while it is open, the game gets its aspect back
			menuOpen = (reset_status == NIN_STATUS_ASPECT_SCREEN);
			if(menuOpen)
			{
				if(IsWiiU())
					WriteAspect(screenAspect);
			}
			else if(IsWiiU() && gameAspect != screenAspect)
			{
				if(aspectLoaded)
				{	//the menu is still on screen when it asks for the game: the game aspect waits a quarter of a second so the game draws its own picture first
					aspectPending = 1;
					aspectDelay = ASPECT_DELAY_MENU;
					aspectTimer = read32(HW_TIMER);
				}
				else if(!aspectPending)	//never loaded and the 60 second fallback already wrote the game value, the menu replaced it
					WriteAspect(gameAspect);
				//else the menu closed during the Loading screen: the first start rule keeps going
			}
			write32(RESET_STATUS, 0);
			sync_after_write((void*)RESET_STATUS, 0x20);
		}
		ApplyGameAspect(kernelStart);
		if(reset_status == 0x6DEA)
		{
			SetIPL_TRI();
			write32(RESET_STATUS, 0);
			sync_after_write((void*)RESET_STATUS, 0x20);
		}
		if(reset_status == 0x7DEA || (read32(HW_GPIO_IN) & GPIO_POWER))
		{
			DIFinishAsync();
			#ifdef PATCHALL
			BTE_Shutdown();
			#endif
			Shutdown();
		}
		#ifdef USE_OSREPORTDM
		sync_before_read( (void*)0x1860, 0x20 );
		if( read32(0x1860) != 0xdeadbeef )
		{
			if( read32(0x1860) != 0 )
			{
				dbgprintf(	(char*)(P2C(read32(0x1860))),
							(char*)(P2C(read32(0x1864))),
							(char*)(P2C(read32(0x1868))),
							(char*)(P2C(read32(0x186C))),
							(char*)(P2C(read32(0x1870))),
							(char*)(P2C(read32(0x1874)))
						);
			}
			write32(0x1860, 0xdeadbeef);
			sync_after_write( (void*)0x1860, 0x20 );
		}
		#endif
		cc_ahbMemFlush(1);
	}
	HIDClose();
	IOS_Close(DI_Handle); //close game
	thread_cancel(DI_Thread, 0);
	DIUnregister();

	if( ConfigGetConfig(NIN_CFG_MEMCARDEMU) )
		EXIShutdown();

	if (ConfigGetConfig(NIN_CFG_LOG))
		closeLog();

#ifdef PATCHALL
	BTE_Shutdown();
#endif

	//unmount FAT device
	f_mount(NULL, fatDevName, 1);
	free(fatfs);
	fatfs = NULL;

	if(UseUSB)
		USBStorage_Shutdown();
	else
		SDHCShutdown();

//make sure drive led is off before quitting
	if( access_led ) clear32(HW_GPIO_OUT, GPIO_SLOT_LED);

//make sure we set that back to the original
	write32(HW_PPCSPEED, ori_ppcspeed);

	if (IsWiiU())
	{
		write32(0xd8006a0, oriWideSetting);
		mask32(0xd8006a8, 0, 2);
	}
WaitForExit:
	/* Allow all IOS IRQs again */
	write32(HW_IPC_ARMCTRL, 0x36);
	/* Wii VC is unable to cleanly use ES */
	if(isWiiVC)
	{
		dbgprintf("Force reboot into WiiU Menu\n");
		WiiUResetToMenu();
	}
	else
	{
		dbgprintf("Kernel done, waiting for IOS Reload\n");
		write32(RESET_STATUS, 0);
		sync_after_write((void*)RESET_STATUS, 0x20);
	}
	while(1) mdelay(100);
	return 0;
}
