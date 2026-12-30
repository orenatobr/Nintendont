#ifndef __POWER_OFF_H__
#define __POWER_OFF_H__

/*
 * What a held POWER button looks like to the code, per device. The console button is the GPIO the kernel polls. The other three
 * come with a different signal and each one needs its own check:
 *  - Wii U GamePad: bit 7 of byte 1 of the DRC data the PPC reads (libwiidrc WiiDRC_ShutdownRequested), set by the Wii U side.
 *  - Wiimote and Wii U Pro Controller: no bit in the input report. The pad closes its Bluetooth link and gives the HCI reason
 *    "other end terminated the connection, about to power off" (0x15, libogc WPAD_DISCON_POWER_OFF). A battery that dies (0x14),
 *    a pad out of range (0x08), a link closed by Nintendont (0x16) and "remote user terminated" (0x13) are not power off.
 */
#define NIN_HCI_REASON_POWER_OFF 0x15

static inline int NinPowerOffHciReason(unsigned reason)
{
	return reason == NIN_HCI_REASON_POWER_OFF;
}

static inline int NinPowerOffDrcByte(unsigned byte1)
{
	return (byte1 & 0x80) != 0;
}

#endif
