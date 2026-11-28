#include "global.h"
#include "gba/io_reg.h"

void Serial_StartTransfer(void)
{
    REG_SIOCNT |= 0x80;
}
