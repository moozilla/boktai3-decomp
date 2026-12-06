#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
// Clears status and role and disables the serial IRQ and waits a VBlank then sets RCNT 0 and SIOCNT multiplayer mode at 115200 baud; shared by SerialLin
void InterruptsAndVideo_WaitForVBlank(void);
void SerialLink_ConfigureMultiplayerMode(void)
{
    gSerialTransferStatus = 0;
    gSerialConnectionRole = -1;
    REG_IME = 0;
    REG_IE &= 0xFF7F;
    REG_IME = 1;
    REG_IF = 0x80;
    InterruptsAndVideo_WaitForVBlank();
    REG_RCNT = 0;
    REG_SIOCNT = 0x2000;
    REG_SIOCNT |= 3;
}
