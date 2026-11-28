#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
void InterruptsAndVideo_WaitForVBlank(void);
void Serial_ReinitializeMultiplayerLines(void)
{
    gSerialTransferStatus = 0;
    gSerialConnectionRole = -1;
    REG_IME = 0;
    REG_IE &= 0xFF7F;
    REG_IME = 1;
    REG_IF = 0x80;
    REG_RCNT = 0x8000;
    REG_SIOCNT = 0;
    InterruptsAndVideo_WaitForVBlank();
    InterruptsAndVideo_WaitForVBlank();
    REG_RCNT = 0;
    REG_SIOCNT = 0x2000;
    REG_SIOCNT |= 3;
    InterruptsAndVideo_WaitForVBlank();
}
