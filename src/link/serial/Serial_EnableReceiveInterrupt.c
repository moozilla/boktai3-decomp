#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"

void Serial_OnReceiveInterrupt(void);

void Serial_EnableReceiveInterrupt(void)
{
    u16 ie;
    REG_IME = 0;
    ie = REG_IE;
    REG_IE = 0;
    gSerialInterruptState[1] = Serial_OnReceiveInterrupt;
    REG_SIOCNT |= 0x4000;
    ie |= INTR_FLAG_SERIAL;
    REG_IE = ie;
    REG_IME = 1;
    REG_IF = INTR_FLAG_SERIAL;
}
