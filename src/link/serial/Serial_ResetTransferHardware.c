#include "global.h"
#include "engine/ram.h"
#include "gba/io_reg.h"

void InterruptsAndVideo_OnUnusedInterrupt(void);

void Serial_ResetTransferHardware(void)
{
    REG_IME = 0;
    REG_IE &= 0xFF7F;
    gSerialInterruptState[1] = InterruptsAndVideo_OnUnusedInterrupt;
    REG_IME = 1;
    REG_SIOCNT = 0x2003;
    REG_IF = 0x80;
}
