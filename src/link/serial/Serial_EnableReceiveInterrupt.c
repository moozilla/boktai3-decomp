#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"

void sub_082227D8(void);

void Serial_EnableReceiveInterrupt(void)
{
    u16 ie;
    REG_IME = 0;
    ie = REG_IE;
    REG_IE = 0;
    gSerialInterruptState[1] = sub_082227D8;
    REG_SIOCNT |= 0x4000;
    ie |= INTR_FLAG_SERIAL;
    REG_IE = ie;
    REG_IME = 1;
    REG_IF = INTR_FLAG_SERIAL;
}
