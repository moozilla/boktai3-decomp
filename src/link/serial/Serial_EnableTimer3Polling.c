#include "global.h"
#include "gba/io_reg.h"
#include "engine/ram.h"

void Serial_OnTimer3Interrupt(void);

void Serial_EnableTimer3Polling(void)
{
    u16 ie;
    REG_IME = 0;
    ie = REG_IE;
    REG_IE = 0;
    REG_TM3CNT_L = 0xF5D8;
    REG_TM3CNT_H = 0xC1;
    gSerialInterruptState[2] = Serial_OnTimer3Interrupt;
    ie |= INTR_FLAG_TIMER3;
    REG_IE = ie;
    REG_IME = 1;
    REG_IF = INTR_FLAG_TIMER3;
}
