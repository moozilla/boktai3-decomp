#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"

void InterruptsAndVideo_OnUnusedInterrupt(void);

void Serial_DisableTimer3Polling(void)
{
    u16 ie;
    REG_IME = 0;
    // concession-ok(literal-local): saves the live REG_IE value to restore it, not a constant
    ie = REG_IE;
    REG_IE = 0;
    REG_TM3CNT_H = 0;
    REG_TM3CNT_L = 0;
    gSerialInterruptState[2] = InterruptsAndVideo_OnUnusedInterrupt;
    REG_IE = ie & ~INTR_FLAG_TIMER3;
    REG_IME = 1;
    REG_IF = INTR_FLAG_TIMER3;
}
