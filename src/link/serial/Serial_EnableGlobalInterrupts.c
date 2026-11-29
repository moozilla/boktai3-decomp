#include "global.h"
#include "gba/io_reg.h"

void Serial_EnableGlobalInterrupts(void)
{
    REG_IME = 1;
}
