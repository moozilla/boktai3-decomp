#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"
extern void Serial_ServiceInterrupt(void);
void Serial_EnableInterrupt(void)
{
    REG_IME = 0;
    REG_IE &= 0xFF7F;
    gSerialInterruptState[1] = Serial_ServiceInterrupt;
    REG_IME = 1;
    REG_IF = 0x80;
    REG_SIOCNT |= 0x4000;
    REG_IME = 0;
    REG_IE |= 0x80;
    REG_IME = 1;
}
