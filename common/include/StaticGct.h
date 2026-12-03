#ifndef __STATIC_GCT_H__
#define __STATIC_GCT_H__

/*
 * Phantasy Star Online Episode I & II uses the low memory where the Gecko code handler and its codes live
 * (0x80001600, 0x80001800 and 0x80002000 in PsoV3.dol): with a cheat file loaded the handler is overwritten. Its cheat
 * file holds only constant writes behind one condition, so on an automatic load they are written into the game when it
 * is loaded, and the handler is not installed. titleId is the game ID without its region letter.
 */
static inline int NinGctWithoutHandler(unsigned titleId)
{
	return titleId == 0x47504F;	/* GPO Phantasy Star Online Episode I & II */
}

/*
 * Applies a gct (its words) made of 32 bit writes (04), string writes (06), at most one open "32 bits equal" condition
 * (20) closed by a terminator (E0 or E2) before the end, and the end marker (F0). read and write take physical MEM1
 * addresses. Returns the number of words written, or -1 (nothing written) when the file holds anything else.
 */
static inline int NinApplyStaticGct(const unsigned *gct, unsigned words, unsigned (*read)(unsigned), void (*write)(unsigned, unsigned))
{
	int pass, written = 0;
	if(words < 2 || gct[0] != 0x00D0C0DE || gct[1] != 0x00D0C0DE)
		return -1;
	for(pass = 0; pass < 2; pass++)	/* first pass: is every code supported; second: write */
	{
		unsigned i = 2, inCondition = 0, closed = 0, run = 1;
		while(i + 1 < words)
		{
			const unsigned head = gct[i], value = gct[i + 1], type = head >> 24, addr = head & 0x01FFFFFC;
			i += 2;
			if(head == 0xF0000000)
				break;
			if((type & 0xFE) == 0xE0 || (type & 0xFE) == 0xE2)
			{
				inCondition = 0;
				closed = 1;
				run = 1;
				continue;
			}
			if(closed)	/* codes after a terminator (an else) are not supported */
				return -1;
			if((type & 0xFE) == 0x20 && !inCondition)
			{
				inCondition = 1;
				run = pass && read(addr) == value;
			}
			else if((type & 0xFE) == 0x04)
			{
				if(pass && run)
				{
					write(addr, value);
					written++;
				}
			}
			else if((type & 0xFE) == 0x06 && (value & 3) == 0)
			{
				const unsigned n = value / 4, pad = (n + 1) / 2 * 2;
				unsigned k;
				if(i + pad > words)
					return -1;
				for(k = 0; pass && run && k < n; k++)
				{
					write(addr + 4 * k, gct[i + k]);
					written++;
				}
				i += pad;
			}
			else
				return -1;
		}
	}
	return written;
}

#endif
