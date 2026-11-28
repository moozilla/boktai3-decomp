#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
void Serial_ResetMultiplayer(void)
{
    gSerialTransferStatus = 0;
    gSerialConnectionRole = -1;
    REG_IME = 0;
    REG_IE &= 0xFF7F;
    REG_IME = 1;
    REG_RCNT = 0;
    REG_SIOCNT = 0x2000;
    REG_SIOCNT |= 3;
}
