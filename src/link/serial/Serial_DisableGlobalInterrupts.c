#include "global.h"
#include "gba/io_reg.h"

void Serial_DisableGlobalInterrupts(void)
{
    REG_IME = 0;
}
