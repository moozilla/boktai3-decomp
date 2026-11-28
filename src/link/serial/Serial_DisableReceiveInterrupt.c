#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"

void InterruptsAndVideo_OnUnusedInterrupt(void);

void Serial_DisableReceiveInterrupt(void)
{
    u16 ie;
    REG_IME = 0;
    // concession-ok(literal-local): saves the live REG_IE value to restore it, not a constant
    ie = REG_IE;
    REG_IE = 0;
    gSerialInterruptState[1] = InterruptsAndVideo_OnUnusedInterrupt;
    REG_SIOCNT &= ~0x4000;
    REG_IE = ie & ~INTR_FLAG_SERIAL;
    REG_IME = 1;
    REG_IF = INTR_FLAG_SERIAL;
}
